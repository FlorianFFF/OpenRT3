"""Byte matching: brute-forces source variants of functions and keeps the best.

    python tools/matchtry.py match/<file>.cpp [0x<addr> ...] [--alt=<file>] [--apply] [--pairs]

Without addresses: every marked function of the file scoring below 1.0. For
each, the variants are every order of each run of simple statements (one-line
declarations / assignments / calls, no control flow, 2..5 lines in a row: the
order of first use decides the registers), and with --alt the bodies in <file>
separated by lines "----". The single text mutations (mutations()) are tried
too, and with --pairs every pair of them. Each variant is compiled with the original compiler
in a scratch copy (out/matchtry) and scored; --apply writes the best one into
the file when it beats the current source. Prints one line per function.
"""
import contextlib
import io
import itertools
import re
import shutil
import sys
from pathlib import Path

import matchbuild

ROOT = Path(__file__).resolve().parents[1]
SIMPLE = re.compile(r"^\s+(?!\s)(?!(?:if|for|while|do|switch|return|else|case|goto)\b)[^{}/]*;\s*$")
ASSIGN = re.compile(r"^\s*(?:[\w:]+[\s*&]+)*\**\(?\**(\w+)[^=;]*?(?<![=!<>+\-*/%&|^])=(?!=)")
IDENT = re.compile(r"\b\w+\b")


def independent(a, b):
    """Whether two simple statements can swap without changing what the code does:
    both assign (or declare), neither's target is named in the other, at most one calls."""
    ma, mb = ASSIGN.match(a), ASSIGN.match(b)
    if not ma or not mb:
        return False
    ta, tb = ma.group(1), mb.group(1)
    if ta in IDENT.findall(b) or tb in IDENT.findall(a):
        return False
    return not ("(" in a[ma.end():] and "(" in b[mb.end():])
TMP = ROOT / "out" / "matchtry"


def function_span(text, addr):
    """The body of the function under addr's marker (after its comment lines), as offsets."""
    m = re.search(rf"^//\s*(?:0x[0-9a-fA-F]+\s+)*0x0*{addr:x}\s.*$", text, re.M | re.I)
    if not m:
        return None
    body = m.end() + 1
    while text[body:].startswith("//"):
        body = text.find("\n", body) + 1
    nxt = re.search(r"^//\s*0x[0-9a-fA-F]+\s", text[body:], re.M)
    end = body + nxt.start() if nxt else len(text)
    return body, end


GET_ARG = re.compile(r"->Get\(([^()]*(?:\([^()]*\))?[^()]*)\)")


def mutations(func):
    """Single text changes the original's shape often needs."""
    out = []
    lines = func.split("\n")
    for n, line in enumerate(lines):
        indent = line[: len(line) - len(line.lstrip())]
        # an argument of ->Get(...) moved into a local first
        m = GET_ARG.search(line)
        if m and m.group(1).strip() and not re.fullmatch(r"\w+", m.group(1).strip()) and SIMPLE.match(line or " ;"):
            new = indent + f"unsigned t_ = {m.group(1)};\n" + line[: m.start(1)] + "t_" + line[m.end(1):]
            out.append("\n".join(lines[:n] + [new] + lines[n + 1:]))
        # Only changes that keep what the code does: no type changes (int / unsigned,
        # float / double change comparisons, truncation and precision), and the
        # ++ / -- forms only where the statement is nothing but the increment
        # (inside an expression x++ and ++x give different values).
        for a, b in ((r"if \(!(\w[\w>\-.\[\]]*)\)", r"if (\1 == 0)"), (r"if \((\w[\w>\-.\[\]]*)\)", r"if (\1 != 0)"),
                     (r"^(\s*)\+\+(\w+);\s*$", r"\1\2++;"), (r"^(\s*)(\w+)\+\+;\s*$", r"\1++\2;"),
                     (r"^(\s*)--(\w+);\s*$", r"\1\2--;"), (r"^(\s*)(\w+)--;\s*$", r"\1--\2;"),
                     (r"^(\s*)(\w+) \+= 1;\s*$", r"\1++\2;"), (r"^(\s*)(\w+) -= 1;\s*$", r"\1--\2;"),
                     (r"\b(\w+(?:->\w+)?) == (\w+(?:->\w+)?)\b", r"\2 == \1"),
                     (r"\b(\w+(?:->\w+)?) != (\w+(?:->\w+)?)\b", r"\2 != \1"),
                     (r"\b(\w+(?:->\w+)?) < (\w+(?:->\w+)?)\b", r"\2 > \1"),
                     (r"\b(\w+(?:->\w+)?) > (\w+(?:->\w+)?)\b", r"\2 < \1"),
                     (r"\b(\w+(?:->\w+)?) <= (\w+(?:->\w+)?)\b", r"\2 >= \1"),
                     (r"\b(\w+(?:->\w+)?) >= (\w+(?:->\w+)?)\b", r"\2 <= \1"),
                     (r"(\w[\w>\-.\[\]]*) \? ([^:;]+) : ([^;]+);", r"!\1 ? \3 : \2;")):
            new = re.sub(a, b, line, count=1)
            if new != line:
                out.append("\n".join(lines[:n] + [new] + lines[n + 1:]))
    return out


def variants(func, pairs=False):
    base = [func] + mutations(func)
    out = list(base[1:])
    for f in base:
        out += orders(f)
    if pairs:  # (--pairs) two mutations together: one mutation applied to each single mutation
        for f in base[1:]:
            out += [g for g in mutations(f) if g != func and g not in base]
    return out


def orders(func):
    lines = func.split("\n")
    out, i = [], 0
    while i < len(lines):
        j = i
        while j < len(lines) and SIMPLE.match(lines[j]):
            j += 1
        if 2 <= j - i <= 5:
            run = lines[i:j]
            for perm in itertools.permutations(run):
                # only orders that keep every dependent pair in place
                if list(perm) != run and all(independent(run[p], run[q]) for p in range(len(run))
                                             for q in range(p + 1, len(run)) if perm.index(run[p]) > perm.index(run[q])):
                    out.append("\n".join(lines[:i] + list(perm) + lines[j:]))
        i = max(j, i + 1)
    return out


def score(text, name, addr):
    f = TMP / name
    for _ in range(20):  # (the compiler or a scanner can still hold the last copy)
        try:
            f.write_text(text)
            break
        except PermissionError:
            import time
            time.sleep(0.2)
    obj = TMP / "t.obj"
    if obj.exists():
        obj.unlink()
    matchbuild.vc7(f'cl {matchbuild.FLAGS} "{f}" /Fo"{obj}"', TMP)
    if not obj.exists():
        return -1.0
    with contextlib.redirect_stdout(io.StringIO()):
        s = matchbuild.score_object(f, obj, only=addr)
    return s[0] if s else -1.0


def try_function(path, text, addr, alts):
    span = function_span(text, addr)
    if not span:
        return text, None
    s, e = span
    func = text[s:e].rstrip("\n")
    tail = text[e:]
    base = score(text, path.name, addr)
    best, best_text = base, text
    seen = set()
    for c in variants(func, "--pairs" in sys.argv) + alts:
        if c in seen:
            continue
        seen.add(c)
        t = text[:s] + c + "\n\n" + tail
        sc = score(t, path.name, addr)
        if sc > best:
            best, best_text = sc, t
            if sc == 1.0:
                break
    return best_text, (base, best)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    path = Path(args[0])
    TMP.mkdir(parents=True, exist_ok=True)
    shutil.copy(path.parent / "types.h", TMP / "types.h")
    text = path.read_text()
    alt = next((a[6:] for a in sys.argv if a.startswith("--alt=")), None)
    alts = [c.strip("\n") for c in Path(alt).read_text().split("\n----\n") if c.strip()] if alt else []
    addrs = [int(a, 16) for a in args[1:]]
    if not addrs:
        for m in matchbuild.MARK.finditer(text):
            a = int(m.group(1).split()[0], 16)
            if score(text, path.name, a) < 1.0:
                addrs.append(a)
    for a in addrs:
        new, r = try_function(path, text, a, alts)
        if r is None:
            print(f"{a:06x}: no marker")
            continue
        base, best = r
        print(f"{a:06x}: {base:.3f} -> {best:.3f}" + (" (applied)" if "--apply" in sys.argv and best > base else ""))
        if "--apply" in sys.argv and best > base:
            text = new
            path.write_text(text)


if __name__ == "__main__":
    main()

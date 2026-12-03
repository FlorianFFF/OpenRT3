"""Whether our code still names game code that has no rewrite.

Lists every address in src/ (comments left out, src/harness.cpp too) that is
the start of a function of the game band (tools/progress.py BANDS) without an
RT3_REPLACE (or a registering macro, or a fragment of a rewritten function).
Library functions the decompile names (_malloc, _AIL_..., not FUN_...) are
listed but marked: they belong to the C runtime and sound libraries, which
stay libraries. Also lists call sites read from the image (hook::CallTarget):
their targets must be rewritten functions.

    python tools/gamecalls.py
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import progress  # noqa: E402
from fragments import FRAGMENTS  # noqa: E402
from replacements import REPLACEMENT_RE  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]


def main():
    funcs = {}
    for line in (ROOT / "decomp" / "index.tsv").read_text().splitlines():
        addr, name, *_ = line.split("\t")
        funcs[int(addr, 16)] = name
    done = set(FRAGMENTS)
    files = [p for p in list((ROOT / "src").rglob("*.cpp")) + list((ROOT / "src").rglob("*.h")) if p.name != "harness.cpp"]
    texts = {p: p.read_text(encoding="utf-8") for p in files}
    for t in texts.values():
        done |= {int(m.group(1), 16) for m in REPLACEMENT_RE.finditer(t)}
        done |= {int(m.group(1), 16) for m in progress.MACRO_RE.finditer(t)}
    game, libs, sites = {}, {}, {}
    for p, t in texts.items():
        code = re.sub(r"//[^\n]*", "", t)
        for m in re.finditer(r"0x([0-9a-fA-F]{6})\b", code):
            a = int(m.group(1), 16)
            if a in funcs and progress.band(a) == "game" and a not in done:
                (libs if progress.is_lib(funcs[a]) else game).setdefault(a, set()).add(p.name)
        for m in re.finditer(r"CallTarget<[^>]*>\(\s*0x([0-9a-fA-F]+)", code):
            sites.setdefault(int(m.group(1), 16), set()).add(p.name)
    for a in sorted(game):
        print(f"GAME CODE WITHOUT A REWRITE: {a:#x} {funcs[a]} ({', '.join(sorted(game[a]))})")
    for a in sorted(libs):
        print(f"library: {a:#x} {funcs[a]} ({', '.join(sorted(libs[a]))})")
    for a in sorted(sites):
        print(f"call site read from the image: {a:#x} ({', '.join(sorted(sites[a]))})")
    print(f"{len(game)} game functions named without a rewrite")
    return 1 if game else 0


if __name__ == "__main__":
    sys.exit(main())

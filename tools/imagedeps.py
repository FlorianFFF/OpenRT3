"""What the rewrite still takes from the original exe image.

    python tools/imagedeps.py [--list=calls|data|globals]

Scans src/ for the three kinds of use of the game's image and writes
docs/imagedeps.md:
- calls to code at an exe address (a cast of an address literal to a function,
  hook::Orig, a "call" in inline asm), split into calls of functions the
  rewrite has itself (RT3_REPLACE: these can become direct calls) and calls of
  code it does not have (the C runtime, D3DX 8, the GameSpy SDK, imports);
- reads of data at an exe address (constants D()/Fl()/..., tables, strings);
- the game's globals (src/core/globals.h, hook::Global).
"""
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

from replacements import REGISTRATION_RE, REPLACEMENT_RE

ROOT = Path(__file__).resolve().parents[1]
BANDS = [(0x401000, 0x56c850, "game"), (0x56c850, 0x58bc30, "D3DX 8"), (0x58bc30, 0x5a1000, "GameSpy SDK"),
         (0x5a1000, 0x5b9000, "C runtime"), (0x5b9000, 0x5c0000, "imports")]

ADDR = r"0x(?:4|5)[0-9a-fA-F]{5}"
CALL_RES = [
    re.compile(r"\)\s*\(?\s*(" + ADDR + r")\s*\)?\s*\)\s*\("),          # ((T(*)(...))0x4.....)(
    re.compile(r"hook::Orig<[^>]*>\s*\(\s*(" + ADDR + r")\s*\)"),          # hook::Orig<T>(0x4.....)
    re.compile(r"mov\s+eax\s*,\s*(" + ADDR + r")\s*\n\s*call\s+eax", re.I),  # inline asm
    re.compile(r"\bcall\s+(?:dword ptr\s*)?\[?\s*(" + ADDR + r")", re.I),
]
DATA_RE = re.compile(r"\b(?:D|Fl|F_?\w*|Fl_\d+|D\w*|BoatF|BoatD|RowD)\s*\(\s*(0x(?:5|6)[0-9a-fA-F]{5})\s*\)|"
                     r"\(\s*const\s+[\w\s\*]+\*\s*\)\s*(0x(?:5|6)[0-9a-fA-F]{5})")
DATAFN_RE = re.compile(r"(?<![\w])(?:rt3::)?Data\s*\(\s*(0x[0-9a-fA-F]{6})\s*\)")
RDATA_RE = re.compile(r"\bRdata\s*\(\s*(0x[0-9a-fA-F]{6})\s*\)")
ACC_DEF_RE = re.compile(r"\b(\w+)\s*\((?:uint32_t|uintptr_t|unsigned) \w+\)\s*\{\s*return \*\s*\(const [\w ]+\*\)\s*rt3::Rdata\(")
RDATA_START, RDATA_END = 0x5c8000, 0x5ecadc  # the exe's .rdata section


# Comments and strings are no code (an address in a comment is no call).
NOISE_RE = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"', re.S)
CODE_RE = re.compile(r"\b0x(?:00)?([45][0-9a-fA-F]{5})u?\b")
# Every other number in the source that lies in the game's code, or in the exe's code
# but in no library function, and what it is. One that is not listed is reported.
NOT_GAME_CODE = {
    0x402ee0: "a number (a buffer's size)",
    0x4c4b40: "a number (5,000,000 dollars)",
    0x5c3a41: "the text `A:\\`",
    0x401010: "limit of the game's code (crash log)",
    0x5c7000: "limit of the game's code (crash log)",
    0x48439d: "a call site read for its target, 0x483f70 (rewritten), which the harness can wrap",
    0x538fbe: "a call site read for its target, 0x54f4d0 (rewritten), which the harness can wrap",
    0x55c163: "a call site read for its target, 0x54f4d0 (rewritten), which the harness can wrap",
    0x53b070: "a jump to the C runtime's malloc",
    0x53b080: "a jump to the C runtime's free",
    0x56c830: "a jump to an imported function",
    0x5c7820: "the C runtime",
    0x5c7831: "the C runtime",
    0x5c7905: "the C runtime",
}


def in_rdata(a):
    return RDATA_START <= a < RDATA_END


GLOBAL_RE =re.compile(r"#define\s+(g_\w+)\s+\(::hook::Global<[^>]*>\((0x[0-9a-fA-F]+)\)\)")


def band(a):
    return next((n for lo, hi, n in BANDS if lo <= a < hi), "data")


def main():
    have, others, where = set(), Counter(), defaultdict(set)
    for p in (ROOT / "src").rglob("*.cpp"):
        t = p.read_text(encoding="utf-8", errors="replace")
        for rx in (REPLACEMENT_RE, REGISTRATION_RE):
            have |= {int(m.group(1), 16) for m in rx.finditer(t)}
    for p in sorted(list((ROOT / "src").rglob("*.cpp")) + list((ROOT / "src").rglob("*.h"))):
        if p.name in ("harness.cpp", "drawtrace.cpp") or "launcher" in p.parts:
            continue
        for m in CODE_RE.finditer(NOISE_RE.sub(" ", p.read_text(encoding="utf-8", errors="replace"))):
            a = int(m.group(1), 16)
            if 0x401000 <= a < RDATA_START and a not in have:
                others[a] += 1
                where[a].add(p.name)
    calls_own, data, own, owndata = Counter(), Counter(), Counter(), Counter()
    for p in sorted((ROOT / "src").rglob("*.cpp")):
        if p.name in ("harness.cpp", "drawtrace.cpp") or "launcher" in p.parts:
            continue
        text = NOISE_RE.sub(" ", p.read_text(encoding="utf-8", errors="replace"))
        seen = set()
        for rx in CALL_RES:
            for m in rx.finditer(text):
                a = int(m.group(1), 16)
                key = (m.start(1), a)
                if key in seen:
                    continue
                seen.add(key)
                if a in have:
                    calls_own[a] += 1
        # Accessors of this file that read through rt3::Rdata (the rewrite's own
        # copy of .rdata, src/core/rdata.cpp): their .rdata reads are not image reads.
        own_acc = set(ACC_DEF_RE.findall(text))
        # Rdata of an address outside .rdata, and rt3::Data, read the game's writable data
        # through the rewrite's own memory (hook.h; with RT3RE_OWNDATA=1 a copy).
        for m in RDATA_RE.finditer(text):
            a = int(m.group(1), 16)
            (own if in_rdata(a) else owndata)[a] += 1
        for m in DATAFN_RE.finditer(text):
            owndata[int(m.group(1), 16)] += 1
        for m in DATA_RE.finditer(text):
            a = int(m.group(1) or m.group(2), 16)
            name = re.match(r"\w+", m.group(0)).group(0) if m.group(1) else None
            if name == "Data":
                continue
            if name in own_acc:
                (own if in_rdata(a) else owndata)[a] += 1
            else:
                data[a] += 1
    globs = GLOBAL_RE.findall((ROOT / "src" / "core" / "globals.h").read_text(encoding="utf-8"))
    lib = {a: n for a, n in others.items() if a not in NOT_GAME_CODE and band(a) not in ("game", "data")}
    unknown = sorted(a for a in others if a not in NOT_GAME_CODE and a not in lib)
    lines = ["# What the rewrite still takes from the exe image", "",
             "Generated by `tools/imagedeps.py` (src/ without the test harness and the launchers).", "",
             "| Use | Places | Distinct addresses |", "|---|---|---|",
             f"| Calls of rewritten functions by exe address (can become direct calls) | {sum(calls_own.values())} | {len(calls_own)} |",
             f"| Game code the source uses that is not rewritten | {sum(others[a] for a in unknown)} | {len(unknown)} |",
             f"| Library functions in the exe that the source uses (below) | {sum(lib.values())} | {len(lib)} |",
             f"| Reads of constants, tables and strings in the image | {sum(data.values())} | {len(data)} |",
             f"| Reads of .rdata constants from the rewrite's own copy (src/core/rdata.cpp) | {sum(own.values())} | {len(own)} |",
             f"| Reads of the game's writable data through `rt3::Data` (own memory with RT3RE_OWNDATA=1) | {sum(owndata.values())} | {len(owndata)} |",
             f"| Game globals, through `rt3::Data` (src/core/globals.h) | | {len(globs)} |", "",
             "Library functions (called, or passed on as callbacks), by part of the exe:", "",
             "| Part | Places | Distinct |", "|---|---|---|"]
    for part in ("D3DX 8", "GameSpy SDK", "C runtime", "imports"):
        d = [a for a in lib if band(a) == part]
        if d:
            lines.append(f"| {part} | {sum(lib[a] for a in d)} | {len(d)} |")
    lines += ["", "The other numbers in the source (comments and texts left out) that lie in the exe's code and",
              "are no rewritten function:", "", "| Number | Where | What it is |", "|---|---|---|"]
    for a in sorted(a for a in others if a not in lib):
        lines.append(f"| {a:06x} | {', '.join(sorted(where[a]))} | {NOT_GAME_CODE.get(a, '**not explained**')} |")
    (ROOT / "docs" / "imagedeps.md").write_text("\n".join(lines) + "\n")
    print("\n".join(lines[6:12]))
    lst = next((a[7:] for a in sys.argv if a.startswith("--list=")), None)
    if lst == "calls":
        for a, n in sorted(calls_own.items()):
            print(f"own {a:06x} {n}")
        for a, n in sorted(lib.items()):
            print(f"lib {a:06x} {n} {band(a)} {'/'.join(sorted(where[a]))}")
    elif lst == "data":
        for a, n in sorted(data.items()):
            print(f"{a:06x} {n}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

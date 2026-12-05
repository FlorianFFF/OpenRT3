"""Which addresses of the game's writable data the libraries in the exe use.

    python tools/libdata.py [--list]

The C runtime, D3DX 8, the GameSpy SDK and the other library functions the
decompile names (not FUN_...) keep running from the exe image, with their own
variables in the exe's .data / .bss (0x5ed000..). When the game's data moves into
memory of our own (goal 5, docs/current_work.md), those variables must stay where
the library code finds them. This disassembles every library function (decomp/
index.tsv, bands of tools/progress.py) and collects each address in the data
section that an instruction uses (a memory operand or an immediate). Writes
out/gen/libdata.txt: one "<hex address> <library> <function>" per address, and
prints counts per library. --list prints the addresses too.

An address found here is the start of what the library touches there; its
extent is not known (an array is indexed from it), so the data mapping keeps
everything from such an address up to the next address the game uses.
"""
import sys
from collections import defaultdict
from pathlib import Path

import capstone

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pe  # noqa: E402
import progress  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
DATA_LO, DATA_HI = 0x5ED000, 0xDBC8E0  # .data (with its zero-filled part) and .data1
RDATA_LO, RDATA_HI = 0x5C8000, 0x5ECADC  # .rdata (--rdata: its addresses instead, into librdata.txt)


def library_functions():
    funcs = []
    for line in (ROOT / "decomp" / "index.tsv").read_text().splitlines():
        addr, name, size, *_ = line.split("\t")
        a, n = int(addr, 16), int(size)
        band = progress.band(a)
        if band in ("d3dx", "gamespy", "crt", "imports") or (band == "game" and progress.is_lib(name)):
            funcs.append((a, name, n, band if band != "game" else "library in game code"))
    return funcs


def main():
    lo, hi = (RDATA_LO, RDATA_HI) if "--rdata" in sys.argv else (DATA_LO, DATA_HI)
    image = pe.PE()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    used = defaultdict(set)
    for a, name, size, band in library_functions():
        if size <= 0:
            continue
        try:
            code = image.read(a, size)
        except ValueError:
            continue
        for ins in md.disasm(code, a):
            for op in ins.operands:
                v = None
                if op.type == capstone.x86.X86_OP_MEM and op.mem.base == 0 and op.mem.disp:
                    v = op.mem.disp & 0xFFFFFFFF
                elif op.type == capstone.x86.X86_OP_MEM and op.mem.disp:
                    v = op.mem.disp & 0xFFFFFFFF  # (an array indexed by a register)
                elif op.type == capstone.x86.X86_OP_IMM:
                    v = op.imm & 0xFFFFFFFF
                if v is not None and lo <= v < hi:
                    used[v].add((band, name))
    out = ROOT / "out" / "gen" / ("librdata.txt" if "--rdata" in sys.argv else "libdata.txt")
    out.parent.mkdir(parents=True, exist_ok=True)
    lines = []
    per = defaultdict(int)
    for v in sorted(used):
        band, name = sorted(used[v])[0]
        per[band] += 1
        lines.append(f"{v:06x} {band.replace(' ', '_')} {name}")
    out.write_text("\n".join(lines) + "\n")
    for band, n in sorted(per.items()):
        print(f"{band}: {n} addresses")
    print(f"{len(used)} data addresses used by library code -> {out.relative_to(ROOT)}")
    if "--list" in sys.argv:
        print("\n".join(lines))


if __name__ == "__main__":
    main()

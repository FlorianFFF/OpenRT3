# Byte matching (phase 2)

The rewrite behaves like the original; phase 2 makes it compile to the same machine code.
The original was built with Visual C++ .NET 2002 (cl 13.00.9466, linker 7.0; Rich header).

## Scoring a function

`python tools/matchdiff.py <addr> [--diff]` compiles the function's source file, takes the
function from the object file's COFF symbols and compares it instruction by instruction
(capstone) with the original's bytes in the exe. Operands the linker fills in (relocations,
addresses of the game image) compare as symbols, branch targets as offsets in the function.
The score is matching instructions over the longer side's count; 1.0 means identical apart from
relocated operands, and `BYTE MATCH` means identical bytes.
`python tools/matchdiff.py --all src/game/Cars.cpp` scores every function of a file;
`out/matching_scores.txt` holds a run over all files.

## Baseline (Visual Studio 2019 as a stand-in compiler)

All 4,276 registered functions: mean score 0.429, 383 at 1.0. With the original compiler the
numbers will differ; `--cl=<path to cl.exe>` and `--flags=...` select it once it is installed.

## What the first diffs show

- `__thiscall` methods are written as `__fastcall(this, int edx, ...)`, so the compiler loads
  EDX (`xor edx, edx`) before each such call; the original never does. Matching needs real
  member functions (classes with the reconstructed layouts) instead of the stand-in convention.
- Field access through `F<T>(p, off)` keeps the offsets but not the types the original
  compiler saw; struct layouts with real types will be needed for its register allocation.
- The original duplicates short function tails (one epilogue per return path); VC2019 merges
  them.

## With the original compiler

The toolchains are next to this repository in `reversing_notes/tools/` (or where `RT3_VC7`
points): Visual C++ .NET 2002 (`msvc700-master`, cl 13.00.9466, the exe's compiler), the
DirectX 8.1 SDK (`dx81sdk-main`) and IGN's 2011 BSD release of the GameSpy SDK
(`GameSpy-master`, newer than the code in the exe).

Matched functions are written in `match/` in that compiler's C++ (C++98: no lambdas,
`constexpr`, `auto`), as real classes with `__thiscall` members (`match/types.h` holds the
layouts). Each function has a marker comment with its exe address(es) and qualified name
(`// 0x4010b0 Collection::GetAt`). `python tools/matchbuild.py [--diff]` compiles every file
with the original compiler (`/O2 /Op /Ob1`, as the exe; `/Gy` so each function is scored alone)
and scores each marked function against the exe.

The original options are `/O2 /Op /Ob1`. Without `/Ob1` the compiler also inlines functions of the same file not marked inline (AI_ConnectCities, 0x404c60, calls City::SizeClass). Without `/Op` (float consistency) the compiler keeps
float temporaries in registers and turns `/ 30.0` into a multiplication, while the exe
stores each float result to memory and divides (City::ServiceValue, 0x4010f0). What
decides the code is the source's shape, e.g. the order of two stores in each branch of an
`if` chain picks the registers, a named local holds a value in a register across a call,
and a small inline member (`Collection::At`, Get(IdAt(pos, 0))) gives the `this` copy an
inlined call has; the rewrite's version (`src/`) gives the behaviour, the diff shows the
shape.

A `__thiscall` member is call-compatible with the rewrite's `__fastcall(this, int edx, ...)`
stand-in (`this` in ECX, arguments on the stack, callee pops), so matched objects can later
replace the rewrite's functions one by one, their calls to other members bound to the
rewrite's functions by the linker.

Progress: 43 functions, 32 at score 1.0 (identical apart from relocated operands). `match/AI.cpp`:
0x401000, 0x401070, 0x4010b0, 0x4010d0 / 0x406bf0 / 0x409e60, 0x4010f0, 0x4013f0, 0x401940,
0x402c00, 0x404c60, 0x407780, 0x4077e0, 0x407850, 0x407870, 0x409720 at 1.0; 0x4014b0 at 0.910,
0x401860 at 0.862, 0x4019e0 at 0.851, 0x404640 at 0.794, 0x401300 at 0.767 and 0x402c90 at 0.600
(one register). `match/Vehicles.cpp`: 0x40a150, 0x40a160, 0x40a590, 0x40a910, 0x40a9c0, 0x40aae0, 0x40af00, 0x40aeb0, 0x40afa0, 0x40b0b0, 0x40b5d0, 0x40b6a0, 0x40b720, 0x40b760, 0x40b7d0, 0x40b830 at 1.0; 0x40b060 at 0.973, 0x40acb0 at 0.941, 0x40b2d0 at 0.940, 0x40b010 at 0.700 and 0x40ab50 at 0.619.

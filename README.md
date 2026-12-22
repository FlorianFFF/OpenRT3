<div align="center">

<img src="docs/assets/banner.gif" width="720" alt="OpenRT3 logo, a rusted iron plate, over an old black-and-white film of a steam train">

# OpenRT3

**A decompilation of Railroad Tycoon 3, rebuilt function by function in C++. It runs on your original game data.**

![Game code rewritten](https://img.shields.io/badge/game%20code-4416%2F4416%20functions-2ea44f)
![Differential tests](https://img.shields.io/badge/difftests-860%20passing-2ea44f)
![Target](https://img.shields.io/badge/target-RT3.exe%201.06-blue)
![Platform](https://img.shields.io/badge/platform-Windows%20x86-lightgrey)
![Language](https://img.shields.io/badge/C%2B%2B-MSVC%202019-00599C)

*Plays like the original, write for write and frame for frame.*

</div>

---

## 🚂 About

OpenRT3 is a decompilation project and reimplementation of `RT3.exe` from Railroad Tycoon 3
(version 1.06, built 2004-09-08), decompiled with Ghidra. This is a *functional* decomp: the
rewrite behaves exactly like the original, but it is not compiled to byte-identical machine
code (see the roadmap). It is built the way [OpenRCT2](https://github.com/OpenRCT2/OpenRCT2) and [re3](https://github.com/GTAmodding/re3)
were built: the rewrite is loaded into the running game and replaces the game's code one
function at a time, so the game stays playable the whole way through.

- 🧮 **Same results as the original.** The game state, the frames drawn and the multiplayer sync
  all match the original game.
- 🗂 **Grouped like the original source.** 69 files, one per original object file, split along
  the address ranges the compiler kept together.
- 🌐 **Multiplayer included.** LAN play between the original and the rewrite stays in sync.
- 🧰 **Original developer menu.** The game's hidden `MNUDFLT` debug menu can be switched back on
  ([docs/developer_menu.md](docs/developer_menu.md)).

> [!IMPORTANT]
> You need your own copy of Railroad Tycoon 3. This repository contains no game data,
> no game binaries and no raw decompiler output (the Ghidra decompile is generated locally from
> your own exe, see *Layout*).

## 📊 Progress

| Area | Status | Details |
|---|---|---|
| Game code (below `0x517c00`) | ✅ | rewritten, one file per original object file |
| Engine code (`Misc.cpp`, `Render.cpp`, …) | ✅ | rewritten |
| All game functions | ✅ | 4,416 of 4,416, all of the game's machine code ([docs/progress.md](docs/progress.md)) |
| Reads of never-written locals | 🟡 | where the original reads stack leftovers, the rewrite uses 0 and counts the path (`g_unwrittenReads`); exact only with byte matching |
| Differential tests | ✅ | 860 tests, plus a generic test of 1,203 leaf functions |
| Save-game, scenario and map-editor runs | ✅ | the same writes and the same Direct3D frames as the original |
| LAN multiplayer, 2 to 4 players | 🟡 | original and rewrite together, in sync in most runs: 2 players (companies, stations, track, a train, players leaving), 3 and 4 players (starting and playing). Five desyncs of the original are fixed. Two need the rewrite on every guest: after the host leaves a 3-player game, and when a client falls more than about 500 game days behind (it lost the month's new buildings). Two need it on every PC: train breakdowns when one company or player has a reliability bonus, and a new track piece that a PC did not count for its company (a stack leftover; 8 of 69 four-player games and 5 of 30 two-player games with the original, 0 of 12 four-player games with the rewrite). Also fixed: after the host leaves, a guest whose game handles "player left" and "new host" together keeps sending its requests (train purchases, building, stock) to the player who left; the rewrite is needed on that guest. The fifth: a bought train took one byte from the stack, so a PC that handled the purchase inside a dialog differed (4 of 48 four-player games with the original; the rewrite needed on every PC). Open: two older desyncs whose logs are gone (every later desync of that check was the track-count bug), and two players leaving close together with 4 players. Also fixed: the game could hang for good after the host left, as the main thread and DirectPlay's thread took the network's two locks in opposite orders (seen once in 92 four-player games with the original; forced, the original hung in 5 of 5 games, the rewrite in 0 of 4; the rewrite is needed on every PC). Long games (30,000 frames, to 1905) in which every player builds and runs a train: in sync with 2 players in all 4 pairings and with 3 players in all 6 mixes tested, one game each, after a mistake of the rewrite in the trains' speed was fixed; 4 players who build are tested in short games. Also fixed: a track preview that failed at its first piece deleted real track on the dragging PC only (a desync of the track, companies and map checks, then a crash of the original; forced in 7 games with the original dragging, all failed, and 9 with the rewrite, all in sync; the rewrite is needed on the PC that drags). Also fixed: when the host chose another map after players joined, a player whose slot the new map does not use was never given one, and the game never started (East Coast, USA with three players: 3 of 3 failed with the original host, 6 of 6 started with the rewrite host; needed on the host). Also fixed: the founding dialog advanced the world's counter of company names on one PC only, so an AI company could get another name on each PC, and a company founded under such a name was made on some PCs only (3 of 3 failed with the original, 5 of 5 in sync with the rewrite; needed on every PC whose player founds). The save transfer works, with one bug of the original fixed ([docs/known_bugs.md](docs/known_bugs.md)) |
| Side-by-side coverage | ✅ | of 4,408 functions, the original of 4,383 ran in game checks against the rewrite; the other 25 have a written reason why a game cannot run them (`docs/unchecked_reasons.txt`): 23 ran in the difftests, 2 never ran (two GameSpy callbacks). Some reasons depend on the data (no shipped animation, add-on or skin uses them) or, in one case, on DirectPlay's order of reporting players ([docs/coverage.md](docs/coverage.md)) |
| Own process (`OpenRT3.exe`) | ✅ | loads the game image itself and runs our code in it |
| Constants, tables and strings in our own code | ✅ | read from our own copy of the game's read-only data, made from your RT3.exe at build time; virtual calls take their entries from the copy too (objects keep the exe vtable address, which saved games hold); string addresses kept in tables are read through the copy; the tables in the game's writable data move with the globals (below). With the game-only pages of the exe's read-only data locked (`RT3RE_LOCKRDATA=2` logs each read), the 42 standard checks and a LAN game with the rewrite on both PCs read nothing from them ([docs/imagedeps.md](docs/imagedeps.md)) |
| Game globals in our own code | ✅ | the game's writable data (globals and tables) lives in memory of our own, a copy made before the game runs, whenever every function is the rewrite's (the normal game; `RT3RE_OWNDATA=0` turns it off); the game image's pages are locked, so a missed address faults at once. The 42 standard checks, the difftests and a LAN game in all four original/rewrite pairings pass this way. Runs with some functions left the original's (the checks' original runs, bisects) keep the exe's addresses, which original code needs |
| D3DX 8, GameSpy SDK, C runtime, libjpeg | 🟡 | in this repository they still run from the game image. A development version replaces them and runs without the original exe (since 2026-12-11); it is to follow here later |
| Internet play through the Railty3Server | 🟡 | host, list, join and play as the launcher does (`-h` / `-c`): all four pairings of original and rewrite in sync with the server's code run locally, and short games of all four pairings listed and played through the live server (2026-12-03: each listed, joined by the guest, 5 of 5 weekly checks in sync, its entry gone after quitting; again 2026-12-05: the rewrite on both PCs and a rewrite host with an original guest through the live server, all four pairings through the server's code run locally, all in sync). Both players were on one PC: joining from another network is not tested yet (it needs a second PC on another connection, e.g. a laptop on a phone's mobile data). The old GameSpy lobby is only tested with a local stand-in for its servers (`tools/gsserver.py`) |

✅ done · 🟡 partial · 🔍 untested · ⏳ planned

## 🧭 Roadmap

```
Phase 1  Replace every game function in the running game ........ ✅
Phase 2  Prove it: difftests, simcheck, mpcheck, coverage ........ 🟡  ← we are here
Phase 3  Run in our own process (OpenRT3.exe) .................... ✅
Phase 4  Move the game's global data into our own code ........... ✅
Phase 5  Replace the linked-in libraries (CRT, D3DX, GameSpy) .... 🟡  works in development, not here yet
Phase 6  Free of the original exe: only the game data is needed .. 🟡  works in development, not here yet
Phase 7  Modernized version (see below) .......................... 🟡  in development, separate from this repository
Later    Matching decomp: byte-identical build with MSVC 7.0 ........ 🟡  started (docs/matching.md)
```

**Modernized version.** Once the game no longer depends on the original exe, a second build
can improve on it while the faithful build stays exactly like the original: modern resolutions
and widescreen, a current graphics API instead of Direct3D 8, a 64-bit build, bug fixes and
quality-of-life changes, and easier modding.

💭 = idea, not planned yet. The original exe was built with MSVC 7.0 (build 9466), so a
byte-matching build would be possible later on top of the functional one.

## 🔧 Building

You need:

- Visual Studio 2019 C++ build tools (x86)
- Python 3, for the tools
- `RT3.exe` version **1.06 without copy protection**, in a game folder next to this repo
  (`..\Railroad Tycoon 3 Full Game\`). The copy-protected exe from the original CD cannot be
  used. The tools check the exe's headers and tell you if they find no suitable one.

The first time you build, generate `src/game/builtin_strings.inc` (text taken from the original
exe, so it is not committed): run the `dump_tables` difftest, then
`python tools/gen_builtin_strings.py`.

```bat
build.bat          :: builds rt3re.dll, rt3re_test.dll, rt3re.exe, OpenRT3.exe into the game folder
build.bat test     :: also runs the differential tests
```

## 🎮 Running

From the game folder:

| Command | What it does |
|---|---|
| `OpenRT3.exe` | runs the game in its own process: maps the image from `RT3.exe` to its original address, connects the imports, loads `rt3re.dll`. Game arguments (`-s2`, …) are passed on. |
| `rt3re.exe` | starts `RT3.exe` and loads `rt3re.dll` into it |
| `rt3re.exe --dev-menu` | the same, with the original developer menu ([docs/developer_menu.md](docs/developer_menu.md)) |

Any rewritten function can be switched back to the original in `rt3re.ini`
(`[replace] Name=0`).

**Multiplayer.** GameSpy's servers are gone.
[RT3Multiplayer](https://github.com/FlorianFFF/RT3Multiplayer/releases) provides a
replacement lobby server, and its launcher starts the game as a host (`-h`) or joins one (`-c` and the
address), without GameSpy's chat servers. The same steps have been tested with OpenRT3 (see the
table above), but not yet from another network or with the launcher's own window.

## 🔬 Methodology

1. **Replace, don't restart.** Each rewrite is tagged `RT3_REPLACE(0xADDRESS, Function)`. At
   startup the DLL writes a `JMP` over the original, so the game calls our code instead.
   Anything not yet rewritten keeps running as original code.
2. **The exe is the reference.** A function counts as done only when it passes a differential
   test against the original, or, for code that only makes sense in a running game (rendering,
   UI, networking), when a recorded in-game check passes.
3. **Compare everything.** Return values, memory, writes to globals, every byte of a save, the
   CRC of every frame and the multiplayer state check all have to match. Even float-to-int
   conversion goes through the exe's own `_ftol`.
4. **Keep the boundaries clean.** The C runtime, libjpeg and the imports are each reached through
   one header (`crt.h`, `jpeglib.h`, `imports.h`), so swapping one out later means changing one
   file. Globals get names from one table (`tools/globals.tsv` → `src/core/globals.h`).

A small differential test:

```cpp
DIFFTEST(text_ToUpper) {
    auto orig = (int(__fastcall*)(char))0x51d660;
    for (int c = 0; c < 256; ++c)
        EXPECT_EQ(orig((char)c), rt3::ToUpper((char)c), "c=%d", c);
}
```

`__thiscall` methods are written as `__fastcall(this, int /*edx*/, ...)`, which gives the same
register layout. The full test setup is described in **[docs/testing.md](docs/testing.md)**:
difftests, the generic leaf test, `simcheck.py` (saves, scenarios, the editor, scripted calls,
drawing), `mpcheck.py` (host and client), coverage, `callcheck.py`, and the mod-free test mirror.
Differences and problems found but not fixed yet are listed in **[docs/known_bugs.md](docs/known_bugs.md)**.

## 🗂 Layout

```
src/game/       rewritten game code (below 0x517c00), one file per original object file
src/engine/     rewritten engine (0x517c00 on: Misc.cpp, MouseCursor.cpp, Render.cpp, …)
src/core/       logging, shared engine types, CRT / libjpeg / import bridges, globals.h
src/hook/       replacement registry and JMP patching
src/assets/     file-format readers (PK4, …)
src/launcher/   rt3re.exe and OpenRT3.exe
tests/          differential tests
tools/          progress, simcheck, mpcheck, coverage, test mirror, format tools, vc.bat
decomp/         full Ghidra decompile, one .c per function (regenerable, not committed)
docs/           progress, coverage, testing, known bugs, fun findings
```

Only `Misc.cpp` and `MouseCursor.cpp` are known original file names, because the exe still
contains those two paths. The other names are reconstructions.

The decompile in `decomp/` is the starting point for every rewrite: one Ghidra pseudo-C file
per original function, plus a call graph. It is generated from your own exe and is never
committed. To regenerate it (Ghidra 11.3.2 headless, about 10 minutes):

```
analyzeHeadless <tmp-proj-dir> RT3H -import RT3.exe -scriptPath reversing_notes/tools ^
    -postScript DecompAll.java OpenRT3/decomp
```

`python tools/progress.py` writes [docs/progress.md](docs/progress.md).

## 🙏 Inspiration

- [OpenRCT2](https://github.com/OpenRCT2/OpenRCT2), [re3](https://github.com/GTAmodding/re3) and
  [OpenTTD](https://github.com/OpenTTD/OpenTTD): reimplementations that run on the original
  game data.
- [RT3Multiplayer](https://github.com/FlorianFFF/RT3Multiplayer): the multiplayer revival this
  project grew out of.

## ⚖ Legal

OpenRT3 is a non-commercial fan project. It is not affiliated with or endorsed by the owners of
Railroad Tycoon 3. Railroad Tycoon is a trademark of its respective owner. The repository
contains only new code, tests and documentation. To use it you need a legitimately obtained copy
of the game.

# Current work (2026-11-29)

**Aim:** no bug may slip in because part of the game was never tested, multiplayer
above all. Every rewritten function should run inside a real game check, where the
rewrite's saved game, drawing and call results are compared with the original's,
not only in a difftest.

## Where things stand

| | Functions | |
|---|---|---|
| Checked against the original (game check or difftest) | 4276 / 4276 | 100% |
| Run inside a real game check | 4145 / 4276 | 96.9% |
| Run only in difftests so far | 131 | see below |

Done this session (all committed, latest `7c259d6`):

- **No function is kept as the original any more.** Commit `ede362c` rewrote the 16
  that were. Where an original reads a stack leftover, the rewrite starts that value
  at 0 and counts the path (`g_unwrittenReads`).
- **Two rewrite bugs fixed**, both found by byte matching:
  - `Map_Contains` treated the map's last row and column as inside.
  - `Building_MoveTo` compared a pinned height with the wrong value.
- **Map load-back terrain heights fixed** (`Grid_AddPoint`): about 4700 differing
  save writes went down to 1–12. Those last few come from the original's own
  run-to-run noise (docs/known_bugs.md).
- **simcheck no longer reports false differences after a rebuild:** its cache of
  the original's runs is now keyed by the DLL's build.
- **New check `tools/actions_models.txt`** (in the standard suite). It runs 15
  functions no script reached before, and all of them match.
- **Phase 2 (byte matching):** 170 functions written, 124 byte-identical to the
  original (docs/matching.md).

Tried and undone: moving 468 string reads from the exe image to the rewrite's own
copy. The difftests compare string pointers by address, and some drawing code
depends on them too. String pointers stay exe addresses for now.

## Now: the multiplayer functions no check has run

44 of the 131 belong to multiplayer:

- **Network message handlers.** Each one runs when the other PC sends its message.
  - Game: `NetMsg_InsertOrder`, `NetMsg_SellTrain`, `NetMsg_MergerRequest`,
    `NetMsg_ProxyFight`.
  - Companies: `NetMsg_CompanyNameRequest`, `NetMsg_RenameEntry`,
    `NetMsg_CompanyColourRequest`, `NetMsg_CompanyColour`.
  - Session: `NetMsg_Seed`, `NetMsg_Store6d1284`, `NetMsg_CopyToWorld`,
    `NetMsg_SaveGame`, `NetMsg_SendLobby`, `NetMsg_ReleaseSlots`.
  - Relays: `Net_Relay34` / `36` / `38` / `7e`, `Net_SendFiled4c`.
- **Resync and save transfer:** `Net_OfferResync`, `NetMsg_SaveGame`,
  `File_GetSize`, `Net_FreePendingList`. The real "transfer to all players" flow
  hangs the client (docs/known_bugs.md).
- **Internet lobby (GameSpy):** about 15 `Lobby_*` / `Peer_*` / `GameList_*`
  functions. Their master server no longer exists, so they need a small fake one
  on localhost.
- **Multiplayer setup dialogs:** `MpScenarioList_Fill`, `MpDialog_Refresh`,
  `Lobby_SetMode`.

Message types of the unreached handlers. These come from the registration
calls `push <handler>; push <type>; call 0x468b10` in the session setup around
0x473400:

| Type | Handler | Notes |
|---|---|---|
| 0x11 | `NetMsg_SendLobby` | known: the client stays in a modal dialog |
| 0x18 | `NetMsg_Seed` | sets the receiver's random seed |
| 0x33 / 0x35 / 0x37 | `Net_Relay34` / `36` / `38` | pass the packet on |
| 0x42 | `NetMsg_InsertOrder` | train order |
| 0x4a | `Net_SendFiled4c` | |
| 0x4b | `NetMsg_ProxyFight` | known: can crash the original host |
| 0x4c | `NetMsg_MergerRequest` | asks the player (30 s) |
| 0x52 | `NetMsg_Store6d1284` | |
| 0x58 | `NetMsg_ReleaseSlots` | lobby slots |
| 0x61 / 0x62 | `NetMsg_CompanyNameRequest` / `NetMsg_RenameEntry` | |
| 0x63 / 0x64 | `NetMsg_CompanyColourRequest` / `NetMsg_CompanyColour` | known: one desync seen |
| 0x66 | `NetMsg_CopyToWorld` | world +0x66be |
| 0x7d / 0x7e | `Net_Relay7e` / `NetMsg_SaveGame` | |

`NetMsg_SellTrain` (0x513050) is called from the train window, not registered here.

### Method

1. Find each handler's message type in the session's handler table.
2. Add a send of that type to the two-player scripts (`tools/mp_host_play.txt` /
   `tools/mp_client_play.txt`), the way they already send chat, bookmarks and
   status. The data comes from the handler's code, with real ids from the running
   game.
3. Run `tools/mpcheck.py` with the original and the rewrite on each side. Both
   PCs' weekly state checks must stay in sync, and the coverage file must show
   the handler ran.
4. Anything that differs or crashes goes to docs/known_bugs.md. A crash of the
   original itself is kept as a QUIRK and left out of the scripts.

Known risks in this area (docs/known_bugs.md):

- A proxy fight answer can crash the original host.
- A company colour request desynced one weekly check.
- The save transfer hangs the client.

These are exactly the paths a real two-player game takes, so each one gets a check
before anything is called done.

### The company rename request

First test: the client asks the host to rename its company to "Zed Rail" (0x61)
and to change its colour (0x63), as the company window does.

| Host / client | Weekly checks | "Zed Rail" in the saves | Rename handler ran |
|---|---|---|---|
| original / original | in sync | nowhere | nowhere |
| original / rewrite | in sync | host only | host |
| rewrite / original | in sync | host only | host |

- In every run the client's handlers never ran, and the weekly state checks
  stayed "in sync" although the company names differ. **The weekly checks do not
  cover company names**, so the two-player check must compare the saves too.
- The requests were sent right before the script's resync request (frame 2730),
  which made the first runs disagree. With the requests at frames 1800 / 1810:

  | Host / client | "Zed Rail" in the saves | Rename handler ran |
  |---|---|---|
  | original / original | host and client | both |
  | original / rewrite | host and client | both |
  | rewrite / original | **nowhere** | both |

  A repeat of "rewrite / original" then renamed on both PCs, so **the rename result
  depends on timing**; it is not shown to be a rewrite bug. (The bisect that
  followed was useless: every run counted as good, see below.)

### Found: the two-player check passed games that had stopped ("Out of Sync")

You saw OUT OF SYNC on both screens. The game shows that status line (string 3879)
while flag 0x6cd91c is set. Two things set it: a failed state check, or
`NetMsg_PauseForSync`, the pause for a requested resync.

- **The script itself asked for a resync** (client frame 2730, message 0x4f). The
  host pauses, but never offers its save (`Net_OfferResync` never ran, **in the
  original as well**). So both PCs stayed paused at "Out of Sync" until the end
  of every run: their worlds stopped about 1300 frames before the save.
- **Some runs stall much earlier.** One run with the original on both sides got
  one weekly check (1900-1-8), stopped on 1900-1-14, and the host never saved.
- **mpcheck still printed "IN SYNC"**, because the few checks that ran matched.
  The bisect's runs (a host mixing original and rewrite functions) stalled like
  that too, and all counted as good.

Fixes:

- The resync request is out of `tools/mp_client_play.txt`. It needs its own check
  once the save transfer works.
- tools/mpcheck.py now also requires both saves, and both worlds still moving in
  the last 300 frames. Otherwise it fails with "STALLED".
- Re-run of the three combinations with that (requests at 1800 / 1810, no resync):

  | Host / client | Result | "Zed Rail" |
  |---|---|---|
  | original / original | failed: the host never saved | client only |
  | original / rewrite | **DESYNC**: 3 weekly checks, 1 with a mismatch | both |
  | rewrite / original | in sync, 13 weekly checks, not stalled | both |

  Next: find the desync with the rewrite as client, and why even the
  all-original run fails at times (the test setup's reliability).
- tools/mpcheck.py: `Net_SendToHost` sends (0x407870) are no longer compared
  between the PCs, like `Net_Send` (0x469d30): they are messages, not results.

## After that

- **Dialogs and windows** (44 functions): scripts that open the windows no
  script reaches yet.
- **Files, devices, textures** (19): JPEG and DXT3 textures, heightmap import,
  poster screenshot.
- **Game logic in situations the saves don't contain** (the rest): more direct
  calls on real objects, as in `tools/actions_models.txt`.
- **Phase 2:** continue matching through Buildings.cpp and the following files.
  Matching also finds rewrite bugs: a function that matches at 1.0 has the
  original's exact conditions.

## The outside review (2026-11-29) and what came of it

Every point was checked against the code before acting on it.

1. **103 functions registered through local macros (`RT3_NETFWD`, `RT3_LEDGER`, ...)
   stayed rewritten in the "original" runs.** simcheck / mpcheck switched off only
   the `RT3_REPLACE` names, and the hook installs anything not named. So those
   checks compared the rewrite with itself for these functions, and coverage did
   not list them. *Confirmed and fixed:*
   - The hook reads `default=0` under `[replace]`, and the checks write it for
     original runs.
   - Coverage counts every registration (`REGISTRATION_RE`), and coverage files
     from before the fix do not count for these 103.
   - `simcheck.names()` takes their real names from the DLL's coverage file, so
     off-lists and bisects reach them.
   - The full suite then matched (24 of 24, after re-running 3 flaky checks
     alone), so this exposed no hidden difference in what the suite covers.
2. **26 game functions were never in Ghidra's index** (callbacks the game only
   reaches through pointers) and still ran from RT3.exe. *Confirmed:*
   - Added to `decomp/index.tsv`: progress is now honest, 4390 / 4416 at first.
   - Rewritten in src/game/Callbacks.cpp and checked in game checks (all match):
     the idle / event / menu / detail callbacks of the app, the sound
     end-of-sample callbacks, the text-link hover, the scene object tint and pose
     load / save.
   - Rewritten but not reached by a game check yet: the save packer's progress
     (0x441e20; the checks save uncompressed).
   - **Still original:** the 12 GameSpy lobby callbacks (they need a stand-in
     master server to be checked, so they stay original until then), and the
     idle frame callback 0x4840d0 (the harness patches a CALL inside it).
3. **Phase 2 tooling.** *Confirmed and fixed:*
   - matchtry had put an off-by-one into match/Sites.cpp `Map_SetHeightsInRect`
     (`values[++k]`). Fixed.
   - matchtry no longer changes types, and moves `++` / `--` only in statements
     that are nothing but the increment.
   - matchdiff now checks what each relocated operand names: constants by their
     bytes, known functions / globals by address ("WRONG SYMBOL"). No 1.0
     function was affected.
   - `g_players` renamed `g_companies` in match/.
4. **The colour-request desync in docs/known_bugs.md.** The reviewer's reading
   fits: a refused request makes the client restore its colour from 0x622094,
   which the scripted call left at -1. To do: set 0x6d10a0 / 0x622094 before
   the scripted requests.

Still open from the review:
- a cap on how much "noise" (differing between the two original runs) simcheck
  accepts;
- the multiplayer handlers sent with id 0 return at once and need real ids;
- four source files show as modified only by line endings.

## Resync and the save transfer (what the code says)

- **The mid-game resync request** (a client's 0x4f): the host answers 0x6f and
  every PC pauses at "Out of Sync" (`NetMsg_PauseForSync`, flag 0x6cd91c). No
  code in the original resumes the world after it. Only a session reset or close
  clears the flag. So a game stays paused there in the original as well, and the
  rewrite does the same. Recovering means the host saves and starts again from
  that save with "transfer saved game to all players".
- **The save transfer** (`Net_OfferResync`, 0x46d640) runs only from the lobby's
  Start button when that option (0x6ce9c8) is ticked. It sends the save in
  0x7f... messages. This is the flow docs/known_bugs.md lists as hanging the
  client. Next step: script the host's lobby to pick a saved game with the
  transfer ticked, and see whether the original on both PCs hangs too.
- **Scripting it (tools/mp_host_load.txt):** the lobby's Load button did not
  open with `clickid 3698`. It opens with a click at its position. The Load
  panel's list of saved games is empty, though: the function that fills it
  (`MpScenarioList_Fill`) has never run in any check. So the earlier
  `mp_host_load` runs never loaded a save, and the transfer was never reached.
  Next: find which files and folder that list reads (the mirror has Game1.gmt),
  then pick a save and tick the transfer.
- **Where the lobby flow stands (2026-11-29):**
  - The lobby's Load button (0xe72) opens a file picker of `.gmt` saves only:
    `FileDialog_Run(file, 0xc)`, where `Save_IsCompatible` mode 0xc requires
    ".gmt" in the name.
  - The mirror's `Game1.gmt` is 40 KB with a 0-byte picture beside it, probably
    an earlier transfer that stopped partway (the known hang).
  - tools/mp_client_play.txt now saves its multiplayer save as `mpsave.gmt`
    (13.6 MB), a valid candidate.
  - Clicking Load runs the button's handler (`Net_AllHaveVersion` ran), but
    `FileDialog_Run` never runs. So the handler stops at the version check
    (`Net_CommonVersion`, cached in 0x6cd96c, falls back to our own 1.05, which
    passes) or at its `hosting` test, and no message shows in the screenshots.
  - Next: log which branch returns (or poke the state it tests), then pick
    `mpsave` and tick the transfer.
- **The transfer reached (2026-11-29):**
  - tools/mp_host_load.txt now sets what the Load picker leaves: the file name
    at 0x6ce630, load 0x6ce9bc, transfer 0x6ce9c8. Clicks in the picker did not
    take.
  - The client runs from a full mirror of its own
    (`--client-mirror=%TEMP%\rt3_stock_1`), so the incoming file does not
    overwrite the host's. That copy of the game needs a firewall allow rule.
  - With the original on both PCs: the host offers the save (`Net_OfferResync`
    ran), but the client never gets `NetMsg_BeginTransfer`. Both games stop
    advancing shortly after Start (harness "STALLED"), and the run times out
    after 30 min.
  - The lobby panel still advertises the map (only the picker's state is set),
    so this may not be exactly the real flow.
  - Open: is this the original's real hang, or the harness's fake clock not
    advancing in a wait loop? A manual test of two plain games (no harness)
    settles it.
- **The transfer works, then the client fails (original on both PCs, 2026-11-30):**
  - The harness's fake clock no longer stalls the wait loop: in a network
    session, 4000 clock reads without a frame move it 16 ms. That change is in
    src/harness.cpp, local only.
  - The host script also calls `MpScenarioPanel_Update(lobby 0x6d1268,
    "mpsave.gmt", "mpsave", 1)`, as the Load picker does. With it, the host
    starts from the save (1900-6-8), and the client receives all of it
    (`NetMsg_BeginTransfer` / `TransferChunk` / `EndTransfer`).
  - The client writes the file into its **maps** folder: `NetMsg_BeginTransfer`
    with flag +0x4c uses `Options_SaveFolder`, and the client's app +0x6c is
    still 1 (maps) from the lobby.
  - The client then loads it from **saved games** (+0x6c 0 by then). Program
    error "File error opening 'saved games\mpsave.gmt'" and the client stops.
  - That is a bug of the original game, and probably the real cause of the
    known transfer "hang". For the rewrite: kept as in the original (identical
    first) unless decided otherwise.


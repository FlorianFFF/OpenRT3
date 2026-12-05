# Current work (2026-11-29)

**Aim:** no bug may slip in because part of the game was never tested, multiplayer
above all. Every rewritten function should run inside a real game check, where the
rewrite's saved game, drawing and call results are compared with the original's,
not only in a difftest.

## Where things stand

| | Functions | |
|---|---|---|
| Checked against the original (game check or difftest) | 4406 / 4408 | 99.95% |
| Run inside a real game check | 4383 / 4408 | 99.4% |
| Run only in difftests so far | 23 (all with a written reason) | see below |

All 4,416 game functions are rewritten (`tools/progress.py`), the 12 GameSpy callbacks and
`AppFrameCb` (0x4840d0) included, and `python tools/gamecalls.py` finds no game function our
code names without a rewrite (only the library functions `_malloc`, `_free` and
`_AIL_shutdown@0`, and three call sites whose targets the harness wraps).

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

Goal 3, 2026-12-05: 19 more functions run in a real game check against the original, and one
has a proven reason. New or extended scripts: `actions_export.txt` (StreamWriteText),
`actions_cityeditor.txt` (CityDialog_SetAmountCb), `actions_options.txt` (a drop-down opened and
closed, the page tree expanded: Dropdown_Open, TreeView_ClosePopup, TreeView_SetExpanded),
`actions_language.txt` (Widget_SetFont), `actions_ledger.txt` (the rename prompts:
DetailDialog_AddHeader), `actions_tutorial.txt` (MapPointers_Destruct), `actions_menus.txt`
(Campaign_RefreshOpen), `actions_calls3.txt` (RLE packing: StreamB_Put, StreamB_Read),
`actions_loadback_jpg.txt` (Texture_LoadJpeg), `actions_soundcache.txt` (TimedQueue_Pop) and the LAN
`actions_dbcs.txt` (the double-byte drawing path for 390 frames: UiList_Draw, Render_DrawFontText),
game with a 1.02 guest (`mp_oldversion.txt`: Route_FindPlain, Sites_SpreadLevel; all four pairings
in sync). ListWidget_Hover is the tree view's vtable slot 14, which the game never calls
(docs/unchecked_reasons.txt). Obj_FreeBuffer4 frees entries of a table that never gets one (docs/unchecked_reasons.txt).
Then: a click into the save dialog's name box (`actions_commands.txt`), the terrain painter's
tool 9 (`actions_editor_paint.txt`: Image_AverageColor), and `actions_menus2.txt` back in the coverage
(its file had been overwritten) and in the standard suite. 12 functions have neither a game run nor a
written reason (`actions_effects.txt` added: EffectObj_Load; `actions_crossing.txt`: a tunnel run turned into a crossing, Group_ReplaceModel, Group_SetObject; `actions_hotkeys.txt`: a key rebound over another, Models_Unlink; `mp_client_shareholder.txt`: a takeover of the host's company, which the host is asked about, Peer_AnswerRequest49, in sync in all four pairings; reasons for Obj_SetTexture (only with user-made train skins) and WorkerA_Delete (a vtable no object has); `actions_longtext.txt`: typing into the long scenario description, Widget_LinesToCaret; proven: no shipped building animation asks for the rocket or fireworks effect or sets the flag 0x800 of ObjFlags_Set (docs/unchecked_reasons.txt); done: `mp_host_pending.txt` (a takeover request still pending when the host closes, its guest dropped: Obj_FreeBuffer4IfSet) and a reason for Net_FreePendingList; was: Obj_FreeBuffer4IfSet and Net_FreePendingList (a session closed with a request or message still pending)).

Tried and undone at first: moving 468 string reads from the exe image to the rewrite's own
copy, because the difftests compare string pointers by address. Done since then the other way
round: the code reads the copy (`rt3::Rdata`) and the difftests compare such pointers as the exe
address they stand for (`rt3::ExeOf`), see goal 5 below.

## Game data in our own code (goal 5)

`python tools/imagedeps.py` counts what the rewrite still takes from the exe image (docs/imagedeps.md).

1. **Constants, tables and strings of `.rdata`** (done 2026-12-03): every cast of a `.rdata` address
   (`(const char*)0x5c87a8` and the like, 1,088 places) reads the rewrite's own copy (`rt3::Rdata`,
   made from your RT3.exe at build time). No code compares those pointers or keeps them in a saved
   game: the 34 checks of the standard suite match. The difftests compare such pointers as the exe
   address they stand for (`rt3::ExeOf`).
2. **Vtables** (done 2026-12-04): every virtual call takes its entry from the copy (`rt3::Vtbl`, about
   400 places). Objects still hold the exe address of their vtable: it is their type, and saved games
   hold it (a record of a vehicle starts with 0x5cb250), so a save stays the original's. The
   difftests, which patch vtables in the image for their stubs, build with `RT3_DIFFTESTS` and read
   the image there. The suite (34 checks) matches.
3. **Writable data: the 968 globals (`src/core/globals.h`), about 213 raw casts and 227 tables of
   `.data`**: into memory of our own, a copy of the exe's initial data. Only the game's own
   addresses move (the C runtime, D3DX and GameSpy keep theirs). A check that switches single
   rewrites off runs original game code, which needs the exe addresses, so this is a switch that is
   on only when every function is our own; the harness reads globals too and needs the same mapping.

   What is known (2026-12-04):
   - `python tools/libdata.py` disassembles the library code (C runtime, D3DX 8, GameSpy, the named
     library functions) and lists the data addresses it uses: 436, none of them a global of
     `globals.h`. The game's own data lies at 0x5ed080..0x625c88 and 0x62b240..0xdb7df0; the
     libraries' blocks lie between (0x625c88.., 0x629840.., 0xdb7df0..). The two hits 0x800000 and
     0x989680 (10,000,000) are numbers, not data.
   - 23 read-only constants that `globals.h` named by exe address now read the copy.
   - Our DLL loads before the exe runs any of its own code (the launcher starts it suspended), so a
     copy of the data made then is the original data. The exe's C++ startup list (0x5ed000..) has
     three game initialisers outside the function list: 0x5c7e80 (clears the table 0x6acd78 and
     registers the exit routine 0x5c7ed0), 0x5c7eb0 (registers 0x5c7ee0) and 0x5c7ec0 (constructs
     the object at 0x6d3ae8 with 0x4b2ba0). They work on exe addresses and need rewrites on the
     moved data, with their exit routines.
   - Done (2026-12-05): `rt3::Data(addr)` maps a game data address to our copy (`g_rt3Data`); the
     968 globals, every raw cast, the address tables and loops, and the harness go through it.
     Without the copy it returns the address itself, so the switch changes nothing when it is
     off. The switch is the environment variable `RT3RE_OWNDATA=1` (`simcheck.py` / `mpcheck.py
     --owndata`): `hook::OwnData` copies the data section when the DLL loads and makes every page
     of the game's blocks in the exe inaccessible, so a read or write that was not moved faults at
     once with its address (`=2` also traps the four pages the game shares with library data,
     slowly, one exception per library access there). The three startup routines above are
     rewritten (`StaticInit_Table6acd78`, `StaticInit_Exit5c7ee0`, `StaticInit_Cursor6d3ae8`; the two exit
     routines are bare returns, now our own).
   - Proof: the 34 checks of the suite match with the switch on and with it off; a LAN game (3,000
     frames, every message script of `mp_host_play` / `mp_client_play`) stays in sync with the
     switch on for a rewrite host with an original guest, the reverse, and rewrite on both sides.
     The multiplayer runs found what the suite does not reach: the send lock 0x6cd960, the
     locks of `Enter` in Network.cpp, the lobby name buffers 0x6d1128 / 0x6d1228 and the file
     transfer table, all given as numbers; fixed. A search for every game address that is not
     mapped (as a number to a helper, in a table, a loop or a cast of a `uint32_t`) found no more.
   - Objects keep the exe address of their vtable and of their static record (0x5ef3e0 +
     k * 0xb0), as saved games hold them; such records are read through `rt3::Data`.
   - On by default since 2026-12-05 whenever every function is our own (`hook::AllOurOwn`), off
     with `RT3RE_OWNDATA=0` and in runs with some rewrites off (original code needs the exe's
     addresses). Proof on that build: difftests 860, the 36 standard checks, a LAN game in all four
     pairings (3,000 frames) and the dropped-guest check.
   - Left: strings and constants that tables of the game's data point to are exe addresses in
     `.rdata`. `RT3RE_LOCKRDATA=1` locks the 16 pages of `.rdata` that only game code uses
     (`tools/libdata.py --rdata` lists what library code uses), so each place that still reads
     through such a pointer faults with its address; `=2` logs each place ("RDATA", code as an
     offset in rt3re.dll) and lets it go on, so one suite run lists them all. The first such run
     found vtables read through typed objects (`c->vtbl->`, now `rt3::VtOf`, 16 places) and raw
     virtual calls (`*(uint8_t**)o + n`, now through `rt3::Vtbl`, 47 places), and strings read
     through pointers in the game's tables (`rt3::Mapped(p)`; BuildNameIndex done).
   - Done (2026-12-05): the string addresses our own source keeps as integers in tables
     (`static const uint32_t names[] = {...}`, about 1,860, mostly Cities, ScenarioText, Commands,
     SysInfo) are read through the copy where they are cast to a text (`(const char*)rt3::Rdata(..)`,
     42 places); the names in `LocalizeName` and the hotkey rows go through `rt3::Mapped`; 13 more
     virtual calls take their entry through `rt3::Vtbl` (among them `Imb_Load` and `Track_Remove`,
     the last two the collecting run found). Proof on that build: difftests 860 (0 of 1,203 leaf
     functions differ), the 36 standard checks, the same 36 with `RT3RE_LOCKRDATA=2` (0 reads of a
     locked page; its sound check is noisy between the two original runs themselves), and the LAN
     game with the original as host and the rewrite as guest, and with the rewrite on both, in sync.
     The rewrite host with an original guest went out of sync once, by the original guest's own
     track-count bug (known_bugs.md, "Desync when a station or track piece is built"); 5 runs of
     that pairing since were in sync.
   - A LAN game with the rewrite on both PCs and `RT3RE_LOCKRDATA=2` found what the suite does not
     reach: the session worker's virtual destructor (`Session_StartWorker_Impl`, and the same in
     NetCore.cpp) and two train-collection calls (TrainWindow.cpp, `Trains_Advance`) read their
     vtable from the image; now through `rt3::Vtbl`. On that build the locked suite and the locked
     LAN game read 0 times from the locked pages; difftests 860 and 1,203 leaves, the 36 checks and
     the LAN pairings pass (the rewrite host with an original guest in 3 of 4 games; the fourth
     differed only in a scripted call's DirectPlay id, known_bugs.md "Problems in the checks").

## The multiplayer functions no check had run

Status on 2026-11-30: all 139 message handlers have run in a real game. The last
13, and how the scripts reach them:

| Messages | How |
|---|---|
| 0x52 (the answer to a join) | `mp_host_ban.txt`: the host bans a guest, which is refused when it joins again |
| 0x11, 0x18 | `mp_*_ban.txt`, in the lobby |
| 0x43, 0x44 (a changed stop of a train) | `mp_client_play.txt`, for the host's train, before it is sold |
| 0x4a to 0x4d (a proxy fight) | `mp_client_play.txt`, sent to the host only |
| 0x1c, 0x66, 0x6a | `mp_client_play.txt`, sent directly: no code that sends them was found |
| 0x58 (session notice) | `mp_client_play.txt`, sent directly. The new host sends it when the host changes. With three players that can fail in the original: "Desync after the host leaves" in [known_bugs.md](known_bugs.md) |

Players leaving works in all four pairings: the guest or the host, by closing the
game or by ending suddenly (16 combinations; `tools/mpcheck.py` with
`--client-frames` / `--host-frames` and `--client-quit` / `--host-quit`). When the
host leaves, the guest becomes the host and plays on.

Three and four players (four is the lobby's limit) start a game and stay in sync:
all 8 mixes of three with the original and the rewrite, and four mixes of four
(`tools/mpcheck.py tools/mp_host.txt tools/mp_client.txt 1500 --players=3`).
Every client made and passed its own weekly checks. These games only start and
run. Three players who each build stations, track and a train (`busy3.py`,
30,000 frames): in sync in 6 mixes, one with the host leaving, after the fix of the
train speed in `Train_Run` (2026-12-02, [known_bugs.md](known_bugs.md)). Still
open: 4 players who build, and trading (shares, buying companies). (The released game has
no mid-game resync, see below.) The internet lobby works
against a local stand-in (docs/testing.md), in all four pairings of the
original and the rewrite: host, list, join and play. Next: the three lobby
functions and the callbacks that have not run yet (docs/known_bugs.md), then
the revived lobby server.

How it was before:

- **Network message handlers.** Each one runs when the other PC sends its message.
  - Game: `NetMsg_InsertOrder`, `NetMsg_SellTrain`, `NetMsg_MergerRequest`,
    `NetMsg_ProxyFight`.
  - Companies: `NetMsg_CompanyNameRequest`, `NetMsg_RenameEntry`,
    `NetMsg_CompanyColourRequest`, `NetMsg_CompanyColour`.
  - Session: `NetMsg_Seed`, `NetMsg_Store6d1284`, `NetMsg_CopyToWorld`,
    `NetMsg_SaveGame`, `NetMsg_SendLobby`, `NetMsg_ReleaseSlots`.
  - Relays: `Net_Relay34` / `36` / `38` / `7e`, `Net_SendFiled4c`.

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

- A company colour request desynced one weekly check.
- The save transfer failed for a client without the save: fixed (docs/known_bugs.md).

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
   - The save packer's progress (0x441e20) now runs in a game check
     (`tools/actions_packed.txt`, a compressed save).
   - **Done on 2026-11-30:** the 12 GameSpy lobby callbacks and the idle frame
     callback 0x4840d0, so 4416 of 4416 are rewritten. Six of the 12 have run
     as the rewrite in a game (docs/known_bugs.md lists the others).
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

- **The mid-game resync** does not exist in the released game, as far as the
  exe's direct uses of its flags show (2026-11-30, every one was listed):
  - The weekly state check needs 0x6cd8ec to be 1. Nothing sets it: `Session_Open`
    only clears it (the test harness sets it). So the released game does not
    notice a desync, and does not send the request (0x4f) that starts the pause.
  - The "Out of Sync" pause (0x6cd91c) is set by `Net_WeeklyCheck` and
    `NetMsg_PauseForSync`, and cleared only by `Session_Open` and `Session_Close`.
    A game paused that way stays paused, as seen in a run of the original on
    both PCs. The rewrite does the same.
  - Recovering means that the host saves and starts again from that save with
    "transfer saved game to all players", which works (docs/known_bugs.md).
- **The save transfer** (`Net_OfferResync`, 0x46d640) runs only from the lobby's
  Start button when that option (0x6ce9c8) is ticked. It sends the save in
  0x7f... messages.
- **How the check drives the lobby** (tools/mp_host_load.txt):
  - The lobby drops every click while its session worker runs (0x6d1274 = 1,
    after Host and after Load), and one event when its one-second refresh is due.
    `waitlobby` waits until a click gets through. Earlier scripts clicked too
    early, and their click for the transfer box was in the wrong place (it hit
    the Easy button while no save was loaded).
  - `filepick` answers the file dialog, so the Load button's own code runs.
  - `waitjoined` waits for the players' profiles (+0x258c). A refused client
    still counts as a player, but has no profile.
  - The client runs from its own mirror (`--client-mirror`), so the incoming file
    cannot overwrite the host's. Windows Firewall has to allow that copy of the game.
- **Result (2026-11-30):** the original only transfers a save to a client that
  already has a file of that name. Fixed in the rewrite; the proof and the
  original code are in docs/known_bugs.md, "Fixed on purpose".
- **Withdrawn:** "the client stores the save in maps" (commit 131d89d). That came
  from a test that set the lobby's state by hand and skipped part of the Load
  button's code (app +0x6c = 0, worker mode 5). In the real flow the file goes
  to *Saved Games*. The fix of the folder and the extra wait are removed.

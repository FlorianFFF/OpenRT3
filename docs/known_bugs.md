# Known bugs

Everything known to be wrong or unexplained, to be fixed later. Three kinds:
the rewrite behaving differently from the original (these break "identical first"),
problems in the checks themselves, and bugs of the original game that the rewrite
keeps on purpose (marked `QUIRK` in the source; listed here only when they crash or
block a check).

When one is fixed, move it to "Fixed" with the commit.

## The rewrite differs from the original

| What | Seen in | Status |
|---|---|---|
| `Grid_RefreshPoints` (0x56b770): a hidden tree spot (`Map_TreeSpot` returns 0 without a position) keeps whatever the position slots held. In the original these are two frame slots (+0x2c / +0x30) that also carry the previous point's position, and before the first point they hold stack residue from earlier calls. The rewrite's uninitialized locals happen to give the same heights in every check. Starting from 0 differs in normal play (`mature.gmc 300`, 116 writes from #305), and so does reading the original's exact slots, because the rewrites called earlier leave other residue there. | matches in every check, but by luck | open: find what the residue is in the original (probably a value an earlier terrain call leaves) |

## Problems in the checks

| What | Seen in | Status |
|---|---|---|
| The difftest `ui_LedgerInit` failed once and then passed four times in a row. | `build.bat test` | open: cause unknown |
| `actions_tour.txt` differed once in one save write (#362404), and `actions_company.txt` once in the drawing of frame 1; both matched in the next four runs. In one `simsuite --jobs=4` run `scenario2.gmc 3000` drew 464 frames differently (from frame 2637) and the two original runs of `ai_owned_lol.gmc 3000` gave different numbers of save writes (356457 / 356289); both matched when run alone. | `simcheck mature.gmc 600 / 400`, `simsuite --jobs=4` | open: flaky, cause unknown (load from parallel runs?) |
| The two-player save transfer: the client hangs when a real transfer starts (the host loading a saved game with "transfer to all players"). The transfer handlers themselves (`NetMsg_BeginTransfer` / `TransferChunk` / `EndTransfer`) run: `tools/mp_host_play.txt` sends a small transfer of its own. `NetMsg_SaveGame` and the real flow do not. | `tools/mpcheck.py` with the host starting from a save it sends | open |
| Two requests tried in `tools/mp_client_play.txt` (original host, rewrite client): message 0x11 (the host's lobby record back as message 2) leaves the client in a modal dialog Enter does not close (frame ~4146, no save); a company colour request 0x63 with company 0's colour (`m62be10.0@37`) desynced one weekly check: the host refuses it with an empty 0x64, and `NetMsg_CompanyColour` then restores the client's colour from 0x622094, which the scripted call (bypassing the colour window) had left at -1 (found by an outside review). The script now asks for a colour no company has, after raising the busy count 0x6d10a0 as the window does; rename and colour then match on both PCs, both ways round. Both left out. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | open: find what message 2 opens in a running game; pass the full colour dword |
| `mature.gmc 300 --do=@tools/actions_calls2.txt --sound`: now and then one run faults reading 0x0EAC4E74 with the same stack (`58abc493 ... 0062a7b8`): once the original (at 0x530c13), once the rewrite (its copy of that code); the saves still match. | `simsuite` | open: find the scripted call (probably an original bug the call reaches with a stale object) |
| `StreamWrite` (0x531030) and `Collection_Save` (0x517d90) can never run as the original in a game check: the harness always installs the rewrite's two (`src/harness.cpp`, to trace the save writes), in the original's runs too. They have difftests. | coverage | by design; counted as "not run in a game" |
| After loading a developer map back (`tools/actions_loadback.txt`), 1 to 12 save writes in one block (from about write #710) differ in some runs and match in others. A run with every replacement switched off (a third run of the original) differs there too: the original writes run-dependent values in that block (probably the stack leftover `Grid_RefreshPoints` reads for a hidden first point, see above), and its two runs only sometimes agree. Not in the standard suite for that reason. | `simcheck mature.gmc 150 --do=@tools/actions_loadback.txt` | open: the original's own noise; needs the leftover's source to be pinned down |
| `Rules_DrawCountCb` (0x4dc0d0) draws only in the train rename prompt (`Train_PromptRename`, 0x4dc540), which needs the train-naming option (+0x273 of 0x6cec74) on; no action sets it. | coverage | open |
| The internet lobby (GameSpy) cannot run: its master server is gone. About 15 `Lobby_` / `Peer_` / `GameList_` functions need a small fake master server on localhost. | coverage, "network flows" group | open |
| `EffectGroup_Rocket` / `EffectGroup_Fireworks` take their flags in EAX, which the harness's `call` cannot set. | coverage | open: needs a harness option |
| `MapEditor_FillPaint` / `Map_FloodFill`: the map editor window's fill shape (+0x8c = 1) is not reached by the editor scripts. | coverage | open: find the button that sets it |
| The train list filter callbacks (`TrainList_FilterCb`, `TrainList_AgeFilterCb`) fault when called with the train list open: they belong to another dialog (children 0x2759 / 0x275a). Same fault in the original. | `tools/actions_windows.txt` (calls removed) | open: find their dialog |

## Bugs of the original game

| What | Effect | Status |
|---|---|---|
| A train order request (multiplayer message 0x41, as the train window sends it) whose stop names station 0: `NetMsg_InsertOrder` inserts it on every PC and the game then reads through a null station record (address 4). The game's own window never sends station 0, but a faulty or hostile client could crash every PC this way. | the original host crashes (seen in `tools/mpcheck.py` with the original on both PCs) | kept as in the original; the two-player script uses station 1 |
| The save transfer (host starts from a saved game with "transfer saved game to all players"): the client receives the whole file but writes it into its *maps* folder (`NetMsg_BeginTransfer`: `Options_SaveFolder` with the lobby's app +0x6c = 1), then loads it from *saved games* (+0x6c = 0 by then): "File error opening 'saved games\mpsave.gmt'" and the client stops. Probably the real cause of the transfer "hang" listed above. | the client cannot join a game started from a saved game | kept as in the original; seen with tools/mp_host_load.txt, `--client-mirror` |
| A proxy fight request (multiplayer message 0x4a): the host can get an answer for a request it already settled and then reads through a null record (`Peer_CollectAnswer4b`). | the original host crashes | kept as in the original; left out of the two-player scripts |

## Fixed

| What | Fix |
|---|---|
| `Terrain_Rec` (0x534f40) returned without the original's EDX (the record base), which callers in the exe go on using. | naked, as the original |
| `Render_FogEnabled` (0x532370) zero-extended its byte; the original sets only AL. | naked, as the original |
| Loading a developer map back gave different terrain point heights (about 4700 save writes). The terrain's point query (`Map_TreeSpot`, 0x4538c0) leaves the position unwritten for a hidden tree spot; the original `Grid_AddPoint` (0x56b580) keeps the position in its x / z argument slots and so takes the integer arguments' bits as floats, while the rewrite read uninitialized locals. | `Grid_AddPoint` starts from those bits |
| `Map_Contains` (0x414bd0) took a point on the map's last row / column (x = w - 1) as inside; the original's bound is `x < w - 1` (`test ah, 5` / `jp`, confirmed by the byte match). Found by phase 2. | the original's bounds |
| `Building_MoveTo` (0x40eba0) kept a pinned height while the pin's height was within half a unit of the `level` argument; the original compares it with the new height. Found by phase 2. | compares with the new height |
| After a new build, simcheck could report 1-2 differing save writes (heap pointers) because it reused the original runs' traces cached by an older build, whose heap layout differs. | the cache key includes the DLL's size and time |
| `Train_AutoName` (0x426f20) was named for trains; it names a company (calling it on a train wrecks the train's orders). | renamed `Company_AutoName` |

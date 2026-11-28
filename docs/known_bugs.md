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
| Loading a developer map back (`World_LoadMap` of a `.smp` the world exported) gives different terrain point heights (about 4700 save writes, the point blocks of `BlockGrid_Save`). Switching off any one of `Grid_AddPoint`, `Grid_SlotPos` or `Terrain_HeightAt` matches; keeping the height on the x87 stack in `StorePoint` (patch tried) matches here but breaks seven ordinary long runs, so the precision difference is more likely in what `Terrain_HeightAt` leaves on the x87 stack. A probe after the load (six `Terrain_HeightAt` calls by script) returns bit-identical doubles in both, so the heights themselves agree: what differs is how `StorePoint` truncates them, which may depend on the FPU precision in force during the load (normal play and the load would then run with different precision control). | `simcheck mature.gmc 300` with `tools/actions_calls3.txt` plus `110 call 446d40 f v g6cec78 n0 scalls3.smp` | open |
| After that load, one more point block (save write #726) differs now and then: one run matches, the next does not. | as above | open |

## Problems in the checks

| What | Seen in | Status |
|---|---|---|
| The difftest `ui_LedgerInit` failed once and then passed four times in a row. | `build.bat test` | open: cause unknown |
| `actions_tour.txt` differed once in one save write (#362404), and `actions_company.txt` once in the drawing of frame 1; both matched in the next four runs. | `simcheck mature.gmc 600 / 400` | open: flaky, cause unknown |
| The two-player save transfer: the client hangs when a real transfer starts (the host loading a saved game with "transfer to all players"). The transfer handlers themselves (`NetMsg_BeginTransfer` / `TransferChunk` / `EndTransfer`) run: `tools/mp_host_play.txt` sends a small transfer of its own. `NetMsg_SaveGame` and the real flow do not. | `tools/mpcheck.py` with the host starting from a save it sends | open |
| Two requests tried in `tools/mp_client_play.txt` (original host, rewrite client): message 0x11 (the host's lobby record back as message 2) leaves the client in a modal dialog Enter does not close (frame ~4146, no save); a company colour request 0x63 with company 0's colour (`m62be10.0@37`) desyncs one weekly check, so the host probably accepted it rather than refusing it. Both left out. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | open: find what message 2 opens in a running game; pass the full colour dword |
| `StreamWrite` (0x531030) and `Collection_Save` (0x517d90) can never run as the original in a game check: the harness always installs the rewrite's two (`src/harness.cpp`, to trace the save writes), in the original's runs too. They have difftests. | coverage | by design; counted as "not run in a game" |
| `Rules_DrawCountCb` (0x4dc0d0) draws only in the train rename prompt (`Train_PromptRename`, 0x4dc540), which needs the train-naming option (+0x273 of 0x6cec74) on; no action sets it. | coverage | open |
| The internet lobby (GameSpy) cannot run: its master server is gone. About 15 `Lobby_` / `Peer_` / `GameList_` functions need a small fake master server on localhost. | coverage, "network flows" group | open |
| `EffectGroup_Rocket` / `EffectGroup_Fireworks` take their flags in EAX, which the harness's `call` cannot set. | coverage | open: needs a harness option |
| `MapEditor_FillPaint` / `Map_FloodFill`: the map editor window's fill shape (+0x8c = 1) is not reached by the editor scripts. | coverage | open: find the button that sets it |
| The train list filter callbacks (`TrainList_FilterCb`, `TrainList_AgeFilterCb`) fault when called with the train list open: they belong to another dialog (children 0x2759 / 0x275a). Same fault in the original. | `tools/actions_windows.txt` (calls removed) | open: find their dialog |

## Bugs of the original game

| What | Effect | Status |
|---|---|---|
| A proxy fight request (multiplayer message 0x4a): the host can get an answer for a request it already settled and then reads through a null record (`Peer_CollectAnswer4b`). | the original host crashes | kept as in the original; left out of the two-player scripts |

## Fixed

| What | Fix |
|---|---|
| `Terrain_Rec` (0x534f40) returned without the original's EDX (the record base), which callers in the exe go on using. | naked, as the original |
| `Render_FogEnabled` (0x532370) zero-extended its byte; the original sets only AL. | naked, as the original |
| `Train_AutoName` (0x426f20) was named for trains; it names a company (calling it on a train wrecks the train's orders). | renamed `Company_AutoName` |

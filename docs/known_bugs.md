# Known bugs

Everything known to be wrong or unexplained, to be fixed later. Three kinds:
the rewrite behaving differently from the original (these break "identical first"),
problems in the checks themselves, and bugs of the original game that the rewrite
keeps on purpose (marked `QUIRK` in the source; listed here only when they crash or
block a check).

When one is fixed, move it to "Fixed" with the commit. A bug of the original game that is fixed in the rewrite
makes the rewrite differ from the original on purpose: it goes under "Fixed on purpose" and its source has a
`BUGFIX` comment (the counterpart of `QUIRK`).

## The rewrite differs from the original

| What | Seen in | Status |
|---|---|---|
| `Sites_CanPlace` (0x4197e0), the check whether a building fits: for a turned footprint some cells fall outside their scratch mask, and the original only clears each mask's own cells, so such a cell reads a stack leftover (whatever ran in that memory before). The leftover decides whether the cell is skipped and goes into the dirty-cell marking, so the saved game changes. The first tutorial (`Data/Tutorial/Tutorial_1.gmp`, 600 frames) hits 5 to 7 such cells. The original's own result there depends on its caller's stack: with only a pass-through wrapper between caller and function (the harness's `cplog=1`), the original's save had 339,664 writes instead of 339,592, with the same arguments and results in all 4,570 calls. No rewrite can match that; the rewrite now starts the block at 0 (the rule for stack leftovers) and counts the path (harness "placement cell ... outside its mask"). With only this function rewritten, the tutorial's save differs from the original's (339,665 writes). | `simcheck ..\Data\Tutorial\Tutorial_1.gmp 600` | explained (undefined in the original). The same leftovers make other rewritten functions look different: with only `SceneObj_Init` (0x52edf0, the same code as the original) rewritten the tutorial differed too, and matched once every run had the wrapper (same leftovers for the original `Sites_CanPlace`). With everything rewritten but `Sites_CanPlace`, and the wrapper in every run, the tutorial matches. A tutorial check therefore runs with `--off=Sites_CanPlace --cplog` |
| `Grid_RefreshPoints` (0x56b770): a hidden tree spot (`Map_TreeSpot` returns 0 without a position) gets the previous point's position, from two frame slots (+0x30 / +0x2c). The rewrite keeps them for the whole call, as the original does. Before the first point sets them they are a stack leftover; there the rewrite happens to give the same heights in every check, while starting from 0 differs in normal play (`mature.gmc 300`, 116 writes from #305). | matches in every check, but by luck before the first point | open: find what the leftover is in the original |

## Problems in the checks

| What | Seen in | Status |
|---|---|---|
| In one run of the 40-check suite (2026-12-05, 4 jobs, started right after waiting about an hour for the run lock), the first four checks (`After_00.gmc 3000`, `ai_owned_lol.gmc 3000`, `mature.gmc 2000`, `messingbeforeai.gmc 3000`, the first batch of jobs) reported "a run produced no save/trace". The DLL was the same build throughout. The same four matched in the locked suite run right after, and again when run on their own. Their logs were overwritten by those runs. | `simsuite.py` | open: cause not found |
| In one run of the suite with `RT3RE_LOCKRDATA=2` (2026-12-05), `mature.gmc 400 --do=@tools/actions_company.txt` drew different frames (493 frames, from frame 2); its game state matched. It matched in the plain suite run before and when run again locked. Logs overwritten. | `simsuite.py` with `RT3RE_LOCKRDATA=2` | open: cause not found |
| Once (2026-12-05), in `mp_host_mapsource.txt` with `mp_client_play.txt`, original on both PCs, 3,000 frames: the host's log stopped at frame 1693 in the lobby, after the "Map" clicks and its widget dump and before its Start click, without a crash line; the guest played on in the lobby for about 100 seconds, and `mpcheck` reported no sync checks. Not seen again: 5 later runs of the same pair (2 of 600 frames, 3 of 3,000) all started the game. | `out/mp_failures/20261205_205120` | open: cause not found (the host's end is not in its log) |
| The scripted call `Net_PlayerIdByName("Guest")` (0x522600, `mp_host_play.txt` frame 3600) returned 0x00bbd9d1 on the host and 0x035909d1 on the client, once (2026-12-05, rewrite host, original guest; the weekly checks were all in sync). It returns the DirectPlay id from the network's player list (0x6d408c, record +4), which the game copies from DirectPlay's own message when a player joins; no game code computes it. Every other kept run got the same id on both PCs (22 of 23, among them 9 more of the same pairing right after, with the player list logged). In that run the client's ids were 0x034909d0 (host) and 0x035909d1 (itself): the host's value does not fit them. The host's list was not logged then. 2026-12-06: 20 more runs of the same pairing with the player list logged on both PCs ("P" lines): the same id on both in all 20 (42 of 43 in all). A lead, not shown: the host's value ends in the same 12 bits (0x9d1) as the client's own id, and the two ids the client had differ by one in their low and their high bits (0x034909d0, 0x035909d1), as if DirectPlay numbers slots in the low bits; the host's record may then be of an earlier player in the same slot, with the same name. 2026-12-06: 40 more runs, all four pairings 10 times each: the same id on both PCs in all 40 (82 of 83 in all). 2026-12-07: 40 more, all four pairings 10 times each: the same id on both PCs in all 40 (122 of 123 in all). What sets that run apart (the lobby's "L" lines): the client's connect took 1,777 frames (from "mode 3" to its result), against 240 to 305 frames in all 80 later runs kept; and the host saw its second player at frame 793, 150 frames after it began hosting, where the others see the guest arrive when its connect ends. So the host had a "Guest" from the start of that long connect, and the client got its id only at its end. A lead, not shown: a connect that DirectPlay retried, the host keeping the record of the first try (same slot, 0x9d1, an older id) ahead of the second; DirectPlay's own messages were not logged then. 2026-12-07: 4 runs (rewrite on both) in which the guest's DirectPlay datagrams were lost on purpose once it began to join (`mpcheck --client-conndrop=<k>:8000`: after its first 2, 4, 6 or 8 datagrams, 8 s; harness, test only): three connects took 9,600 to 14,000 frames instead of about 250 (after 8 datagrams the connect was already through), but in all 4 the host saw the guest only when the connect ended and both had the same id. Lost packets from the guest alone do not make it. 4 more with the host's datagrams lost instead (`--host-conndrop=h<k>:8000`, after its first 1, 2, 4 or 6): the same id on both in all 4, and the host saw the guest when its connect ended (DirectPlay's "created" at the same moment on both PCs). Logs: `out/mp_failures/conndrop_20261207`. 2026-12-07, 40 more pair runs (all four host/guest builds, 10 each, DirectPlay's messages logged): the same id on both in all 40 (162 of 163 in all). Logs: `out/mp_failures/pairs2_20261207`. 40 more the same day: the same id in all 40 (202 of 203). Logs: `out/mp_failures/pairs3_20261207`. 40 more: the same id in all 40 (242 of 243). Logs: `out/mp_failures/pairs4_20261207`. 40 more: the same id in all 40, and all 40 in sync (282 of 283). Logs: `out/mp_failures/pairs5_20261207`. 40 more: the same id in all 40 (322 of 323). Logs: `out/mp_failures/pairs6_20261207`. | `out/mp_failures/20261205_162003` | open: cause not found; not seen again in 300 runs with the player list logged |
| Once (2026-12-03), a short game through the live Railty3Server with the original as host and guest was never listed: the host sent none of its announcements in 47 seconds. The same pairing right after, and twice more, was listed (after about 10 seconds; the test waits 30), joined and in sync, as were the three other pairings: 1 of 4 runs with the original on both. The host's log was overwritten by the next run before it was kept. | the live-server test (four pairings, one game each) | open: cause not known, not seen again. 2026-12-05: four more games with the original on both through the live server were all listed (42 to 49 announcements each), joined, in sync, and gone after the quit: 1 failure in 8 such games. The live test keeps both players' logs when a run fails, so a next one can be explained |
| With water reflections on in screen mode 9 (`simcheck mature.gmc 400 --mode=9 --do=@tools/actions_reflections.txt`), the saved game sometimes holds an ambient flight (one more `Vehicles` header bit, 56 more records: 382,176 writes instead of 382,008), in the original too: of three fresh runs with every function original, one had it in both original runs and not in the third run. The flight roll (`Vehicles_MaybeSpawnFlight`, 0x40b2d0, from `World_AdvanceMinutes`) draws from the game's random generator 0x624324, which the drawing code shares; its value already differs between two original runs from frame 101 on, also in checks whose saves match. The rewrite's save with the flight equals the original's save with the flight in all 382,176 writes but the heap pointers that differ between original runs. | `--mode=9` with reflections (2026-12-03) | explained (the original is not deterministic here); in mode 9 every drawn frame also differs between the original runs. The suite runs the reflections and detail checks in mode 4, where they matched in 3 of 3 and 2 of 2 fresh runs |
| The harness wrote its stall report (`stall_<process id>.txt`) by a relative name. When a run stood in the Windows "Open file" dialog of the debug model commands, the game's current directory was the mirror's `Data\3D`, a junction into the real game folder, and nine such files (2026-12-02) landed in the real game folder's `Data\3D`; no game file was changed. | the debug model trials before `actions_debugmodels.txt` cancelled the dialog | fixed: the harness writes its stall report, save trace, coverage and screenshots by an absolute path in the mirror (fixed at start); the nine files were moved out to `out/stall_files_from_game_Data_3D` |
| The scripted call of `Render_LockVb264b` (0x545ac0) in `actions_calls2.txt` sometimes returned another value in the rewrite's run than in the original's (2026-12-05, twice in parallel suite runs; alone it matched). It returns the address where the Direct3D driver maps the vertex buffer for writing: the driver's own memory, which depends on its allocations in that process, not game data. | `mature.gmc 300 --do=@tools/actions_calls2.txt --sound` | fixed: the call still runs, its result is not compared (`v`) |
| Once (2026-12-02, about 23:34) the mirror `%TEMP%\rt3_stock` had lost the junctions of `Data` (only `Configuration` and `Log` left), and `game_LoadFootprint` failed with "only 0 footprint files". The real game folder was complete. `python tools/stockgame.py` rebuilt them, and the next difftest run kept them. A run with `simcheck --fresh` had just finished; that it removed them is not shown. | difftests | open, narrowed (2026-12-05): no tool of ours removes them: the only folder removal in `tools/` and the harness is `stockgame.unjunction`, which deletes a junction itself (never its target) and only for the private and linked folders, never `Data`'s subfolders. Windows' own clean-ups were checked: Storage Sense (temporary files on) last ran on 2026-11-10; the disk clean-up task (SilentCleanup) last ran on 2026-12-05 07:38 and was refused (0x800710E0), and the junctions were intact afterwards. Every run (`simcheck`, `mpcheck`, `build.bat test`) rebuilds missing junctions first (`stockgame.build`), so a loss can only hit a run in progress; not seen again: the junctions made at 23:44 that day are still there after every run since |
| In a full `simsuite` run (2026-12-03, 28 checks in parallel) one of the original's two runs stalled in `ai_owned_lol.gmc 3000` (frame 2636) and in `scenario2.gmc 3000` (frame 100), each at "a box no action answers" (the harness's Enter not deterministic). The rewrite's runs did not. Both checks matched when run alone right after. Again on 2026-12-03, while another copy of the game ran on this PC: 7 of 34 checks failed (a stall, two original runs that disagreed with each other, a few saves of different length); all 7 matched when run one at a time right after. And on 2026-12-04 with nothing else playing: `ai_owned_lol.gmc 3000` stalled again in an original run at frame 2636, and in `actions_ledger.txt` the two original runs differed from each other (387,327 / 387,187 writes; the rewrite's 387,327); both matched when run alone. The stall at frame 2636 is the year-end report (December 1830): in every run, original and rewrite, it takes the harness's Enter only at about modal pass 1000. The harness's stall watchdog counted frames, and dialog passes only while a script worked the dialog; with checks in parallel the 1000 passes took longer than its 20 seconds, so it called a stall and pressed Enter at a time that varies. Fixed in the harness (2026-12-04): every dialog pass counts as progress, and `ai_owned_lol.gmc 3000` then matched in the parallel suite. Still seen under parallel load, each matching when run alone: a heap pointer returned by a scripted call (`actions_calls.txt`, 0x448d40) and every drawn frame of `actions_debugmodels.txt` differing between the original runs. | `simsuite` | stall: explained and fixed in the harness. Heap pointers and drawing under load: not explained; run the suite with nothing else playing, and rerun a failed check alone |
| Four players, the rewrite on all four PCs, at the end of short runs: each PC leaves when its frames are done, so the host and then a client leave close together. In 3 of 12 games that went wrong: (1) the session split in two: as the host left, the client and the second client each saw the other leave (the same game minute) and each became the new host; the third client followed one of them and its track, trains and players checksums differed (1900-5-1). Why the two clients dropped each other is not known. Counted as a PC seeing a player leave who played on for days (`splits.py`, by the date of each leave event): it happens when the host leaves, in 6 of 33 four-player games, with the original on all PCs (3 of 21) as with the rewrite (3 of 12), whether the host closes its game (1 of 5) or its process just ends (0 of 4); none in 6 three-player games. Only some splits lead to a mismatch. It may be the test setup (all PCs on one machine, each client on a port of its own that the harness sets), not the game: not shown; (2) a client lost its game after the host left (it ended without one, "NO GAME"; also seen once with the original on all PCs); (3) the host stood in "Player 'Guest3' has left the game" for 2 minutes. 2026-12-05: 20 more such games (10 all original, 10 all rewrite), with DirectPlay's own messages logged on every PC ("N" lines: player destroyed with its reason, new host): no split in any (6 of 33 before). When the host's process ended, the client that became host saw the host destroyed with reason 2 (connection lost), the other two with reason 1 (normal), all three the same new host; a client whose process ended was destroyed with reason 2 on the others. One all-original game stopped at the companies checksum on 1900-2-1 (the original's track-count bug, "Desync when a station or track piece is built"); none of the 10 all-rewrite games. 2026-12-06: 48 more (24 all original, 24 all rewrite): no split. In 7 of the first 16 and 4 of the next 8 the third client stood in a train purchase after the host change: the original's bug "After the host leaves, a client's requests still go to the player who left" (fixed); the harness stops pressing Enter after 3,000 passes of one dialog loop, so its last two boxes stayed open and `mpcheck` reported it STUCK. Two all-original games stopped at the trains checksum (0x46e250) on 1900-5-8 on the third client: the original's bug "Desync when a PC handles a train purchase inside a dialog" (fixed; two more in 24 later games with the train log on showed the byte); two all-original games at the companies checksum on 1900-2-1 (the track-count bug). 2026-12-06, later: 24 more (12 all original, 12 all rewrite): no split; all 12 all-rewrite games in sync. Of the all-original games: one at the trains checksum on 1900-5-8 on the third client (the train purchase in a dialog); one at the trains and players checksums on 1900-5-1 on the third client, whose host-change event shows "0x58 stored 1 -> 0" on the second and third clients (the release notice deleted: "Desync after the host leaves a game of three or more players", fixed); one STUCK in "The route you've set up is not valid" after the harness's last Enter (row below); one STUCK otherwise (row "A third client that stops after the host leaves", below). Logs: `out/mp_failures/busy4_splits3`. 2026-12-07: 24 more (12 all original, 12 all rewrite), with the lock fix in the rewrite and DirectPlay's messages logged: no split; all 12 all-rewrite games in sync. Of the all-original games: one at the companies checksum on 1900-2-1 (the track-count bug's check); two at the trains and players checksums on 1900-5-1 (one also the track checksum) after the host left, each with "0x58 stored 1 -> 0" on the host change of the PC that differed (the release notice deleted, fixed); one STUCK in "The route you've set up is not valid" after the harness's last Enter (the script's timing, row below). Logs: `out/mp_failures/busy4_splits4`. 2026-12-07, later: 24 games with original and rewrite PCs mixed (host, client, client2, client3: orig/rewrite/rewrite/orig, rewrite/orig/orig/rewrite, orig/orig/rewrite/rewrite and rewrite/rewrite/orig/orig, 6 each): all 24 in sync, no split. The game code never asks DirectPlay to drop a player (no call of `DestroyPeer`, `TerminateSession` or `Close` in the network code; the DirectPlay object 0xd973b4 is the library's), so two clients dropping each other is DirectPlay's own decision; why it decided so in those games is not logged. Logs: `out/mp_failures/busy4_splits5`. 2026-12-07, 24 more (all original, all rewrite and the two alternating mixes, 6 each, DirectPlay's messages logged): no split; 22 in sync, 2 stopped at the trains checksum on 1900-5-8 on an original client (the new train's stack byte, below). Logs: `out/mp_failures/busy4_splits6`. 24 more the same day (the same four builds): no split; 22 in sync; game 18 (original host and second client, rewrite first and third client) at the trains and players checksums on 1900-5-1 on the original second client, whose host change shows "0x58 stored 1 -> 0" (the release notice deleted on an original guest, below); game 02 STUCK: the first client, the new host, stood in "The route you've set up is not valid" from before the host left (frame 11540, after the harness's last Enter; the stuck-box row below), and "Player ... has left the game" opened over it. Logs: `out/mp_failures/busy4_splits7`. 24 more (the same four builds): no split; 20 in sync; the 4 others each on an original PC or the script: game 11 at the companies checksum on 1900-2-1 on the original third client (the track count), game 14 at the trains and players checksums on 1900-5-1 on the original second client after the host left ("0x58 stored 1 -> 0"), game 18 at the trains checksum on 1900-5-8 on the original second client (the new train's stack byte), game 22 STUCK in "The route you've set up is not valid" from before the host left (frame 14397, a rewrite client). Logs: `out/mp_failures/busy4_splits8`. 24 more: no split; 22 in sync; games 06 and 10 STUCK in "The route you've set up is not valid" from before the host left (the rewrite first client, frames 11391 and 11510). All four such stops of these three batches were the first client in the original/rewrite/original/rewrite mix; each was in sync in every check until it stopped. Logs: `out/mp_failures/busy4_splits9`. 24 more: no split; 22 in sync; game 14 STUCK the same way (the rewrite first client of that mix, frame 11809) and game 17 (all rewrite) with the third client in that box from frame 22488, before Guest2 and the host left. Logs: `out/mp_failures/busy4_splits10`. | `busy4.py`, 2,000 frames | open: two players leaving close together, not seen again in 260 games |
| A third client that stops after the host leaves (all original, once in 92 four-player games, 2026-12-06). Its company was not founded: three clients founded theirs at the same moment with the same default logo and the host answered "Your company logo was already taken" (common in these games, original and rewrite alike, a test script's timing), so its script's station and track clicks got "You can't place a station without starting a company first!". When the host's process ended, all three clients got DirectPlay's "player destroyed" and "new host" at the same moment ("N" lines, same time stamp). The other two handled the player leaving (event 6) and the new host (event 4) and played on; the third client handled event 6 and never event 4, and from then on logged no frame, no box and no dialog pass: `mpcheck` reported it STUCK after 120 s. The harness's watchdog found its main thread drawing (`App_Frame` → `App_Redraw` → `Engine_DrawFrame`), not blocked; those snapshots may be from before the host left, as the watchdog had already fired while the game waited for the host. Where the game stopped after event 6 is not known. 12 more games with a third client that founds no company (its click dropped from the script; 6 all original, 6 all rewrite): all in sync and none stopped; in 6 (3 of each) the third client saw the host leave and handled both events (6 and 4) and played on, in the others it had ended its frames first. So a client without a company is not enough for it. Found later: the main thread and DirectPlay's thread take the network's two locks in opposite orders, and this client got the new host announced while its main thread was between them; with that moment widened on purpose the original hangs this way in every game (see the row in "Fixed on purpose"). | `busy4.py`, 2,000 frames; logs `out/mp_failures/busy4_splits3/00_orig_orig_orig_orig` (with the watchdog's `stall_9020.txt`) | explained: the two network locks taken in opposite orders ("The game hangs for good after the host leaves", fixed; proof: "Proof: the two network locks") |
| A PC whose script is stuck in a box ("The route you've set up is not valid": the Salisbury client dragged its track before its first station was there) runs its world on without counting frames, so it never ends: `mpcheck` only saw it at its timeout (30 minutes), and reported STALLED. In one game with the rewrite on all four PCs, such a PC did not clear the human flag of a player who left (it only logged the host leaving) and the players checksum differed. Whether the original does the same is not tested. 2026-12-06: `mpcheck` now ends the run at once when a PC's game runs on without a frame for 120 s ("STUCK", with the last box). Why the box stays: the third client's frames are slow (they wait for the other PCs), so its script reaches the train purchase before its track is finished; the box comes, Enter closes it and presses "Buy" again (the window's default button), which brings it back, and the harness stops pressing Enter after 3,000 passes of one dialog loop. Seen in 2 of 4 all-rewrite games on 2026-12-06 (in sync in every check while it stood there, 5 weeks). A test script's timing, not a game bug. The players checksum difference of that one game (logs: `out/mp_failures/20261202_065918`, 2026-12-02, all rewrite, 30,000 frames) is the order in which DirectPlay told the PCs who left, not the box: Guest2's process ended and the host and the client saw it lost on 1905-7-5 (minute 921962880), one game minute before the host left; the new host's release notice (0x58) then cleared the human flag (+0x1e1) of both on 7-6 (the client's "U" lines: players 1 and 4 to 0). The third client saw only the host leave on 7-5; DirectPlay told it of Guest2 on 7-8, after that notice had run. `NetMsg_ReleaseSlots` (0x472230; the difftest checks that the rewrite does what the original does) clears only the slots in the PC's own list of players who left (session +0x9864), so there Guest2 kept the flag, and the players checksum differed from that check on. The same code as the original; a PC that learns of a lost player only after the new host's notice keeps that player as human. Not seen in the 30 other kept four-player games with a stuck PC (orig and rewrite, 2026-12-06 scan), none with a players-checksum difference. | `busy4.py` | explained: the box is the script's timing; the players checksum difference is DirectPlay telling one PC of a lost player after the new host's release notice (as in the original; kept) |
| In one all-original four-player game a client stood still for 1,300 frames, then lost its session when another client (Guest3) left. The harness then saved without a game and crashed (now it logs "NO GAME at the end" and `mpcheck` reports the PC as dropped). Why the client lost its session is not known. | `busy4.py` | open |
| A weekly check compares a value only when it is not 0 on both PCs (`Net_WeeklyCheck`). Games in which the host has no station never compare the cargo (0x46dac0): the client's "compared" mask lacks 0x100. The 8 hover games first run for the building preview were such games and said nothing (the host had built no station); the busy games compare it. | the "compared" mask of the `S` lines | open: `mpcheck` should name the checks a game never compared |
| Richmond games (`busy.py`, the client builds two stations and track near Richmond): the client's company had 9 pieces of track in all 6 games with the original on both PCs in which it built, in 3 of the 4 mixed games (the fourth, which stopped at the false "Out of Sync" below, had 10), and in 1 of 4 with the rewrite on both; 5 in the other 3 (the four pieces west of its station, 25 to 28, were missing). The weekly checks matched in those games. One with the rewrite on both had 9, so it is not the version alone. Six more games: 9 in 3 of 4 with the rewrite on both and in 2 of 2 with the original (all in all 5 pieces in 4 of 8 games with the rewrite on both, in 0 of 8 with the original). When the client waits until 20 March before it drags its track (its first station is a request the host answers in real time, not in frames), all 6 games had 9: 4 of 4 with the rewrite on both, 2 of 2 with the original. So the 5 pieces come from dragging before that station is there. It is not the version: in a long Philadelphia game with the original on both PCs the client's track had 5 pieces too (its train's route was then not valid, and the script's box stayed open). Both PCs always had the same track. | `out/mp_failures/busy_desync_46dac0` | explained: the test scripts drag too early; they should wait for the station |
| Random desyncs. (1) The original as host and the rewrite as client, 1 mismatch in 3 weekly checks; later runs were in sync. (2) **The original on both PCs**, once (2026-11-30): the companies checksum (0x46dbd0) on 1900-4-15, so this one is not the rewrite's. 16 requests of `mp_client_play.txt` went to every PC; the game sends 14 of them to the host only, and no sender was found for the other two (0x1f, 0x7b). Their handlers relay without asking whether they run on the host, so the client relayed each a second time, with its own time stamp. They go to the host now. The logs of both runs are gone. This was thought the likely cause, but 22 games with the original on both PCs (2026-12-01) do not show it: all were in sync, 11 with those 16 requests sent to every PC again (and nothing else changed) and 11 with the script as it is. In 10 of them (5 of each) the requests started on 3 to 7 May 1900, so that they were sent before and after the check of 8 May. There the values in the checksum only changed after that check, in both kinds of games, and were the same on both PCs at every minute both logged: no sign that the 16 requests change them. That does not rule it out. A possible cause found later: a track piece that one PC does not count for its company ("Desync when a station or track piece is built", the same checksum); its logs are gone, so not shown. Failed runs now keep both logs (`out/mp_failures/`), with the company values behind that checksum (the harness's "Y" lines). 2026-12-06, the same check, all four pairings 10 times each: 39 of 40 in sync; the one desync (original on both PCs) was the companies checksum on 1900-2-1, where the host's company 3 had track counter (+0x7664) 1 and the client's 5. Then 20 games with the original on both PCs and the count log (`--tracklog3`): 4 desynced, all at that checksum on 1900-2-1; in all 4 the host's station message (0x13, the same message at the same minute on both PCs) built 5 track pieces on both, but the host counted only the first (`Track_Init`, 0x48f499) and the client all 5; in the 16 games in sync both counted 5. That is the track-count bug ("Proof: the track count from a stack leftover"), fixed in the rewrite. Whether the two older desyncs (logs gone) were the same cannot be shown; (2) was at the same checksum. In the 30 games of that check with the rewrite on one or both PCs (10 each) none desynced. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000`; logs: `out/mp_failures/pairs_trackcount` | explained where logged: every desync of this check since the logs were kept (5) is the track-count bug, fixed in the rewrite; the two older ones have no logs |
| Once, the client's Join click had no effect, so the host waited for a second player until the timeout. The lobby drops clicks while its session worker runs, and one event when its refresh is due; the lobby's events were not logged in that run, so this is not proven to be the cause. The scripts now wait (`waitlobby`) before every Host, Join and Start click, and every run logs the events. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | watch for it |
| `actions_company.txt` differed once in the drawing of frame 1 and matched in the next four runs. In one `simsuite --jobs=4` run `scenario2.gmc 3000` drew 464 frames differently (from frame 2637) and the two original runs of `ai_owned_lol.gmc 3000` gave different numbers of save writes (356457 / 356289); both matched when run alone. On 2026-12-03 `ai_owned_lol.gmc 3000`, run alone with `--fresh`, drew 1301 frames differently from frame 1336 (kinds 2 and 3) with the same game state; the next run matched in both. | `simcheck mature.gmc 400`, `simsuite --jobs=4` | open: the cause is not known. Failed runs now keep their traces and logs (`out/sim_failures/`) |
| Two requests tried in `tools/mp_client_play.txt` (original host, rewrite client): message 0x11 (the host's lobby record back as message 2) in a running game leaves the client in a modal dialog Enter does not close. The game sends 0x11 in the lobby, and there it is tested (`mp_client_ban.txt`). And a company colour request 0x63 with company 0's colour (`m62be10.0@37`) desynced one weekly check: the host refuses it with an empty 0x64, and `NetMsg_CompanyColour` then restores the client's colour from 0x622094, which the scripted call (bypassing the colour window) had left at -1 (found by an outside review). The script now asks for a colour no company has, after raising the busy count 0x6d10a0 as the window does; rename and colour then match on both PCs, both ways round. Both left out. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | open: find what message 2 opens in a running game; pass the full colour dword |
| `StreamWrite` (0x531030) and `Collection_Save` (0x517d90) can never run as the original in a game check: the harness always installs the rewrite's two (`src/harness.cpp`, to trace the save writes), in the original's runs too. They have difftests. | coverage | by design; counted as "not run in a game" |
| `Rules_DrawCountCb` (0x4dc0d0) draws only in the train rename prompt (`Train_PromptRename`, 0x4dc540), which needs the train-naming option (+0x273 of 0x6cec74) on; no action sets it. | coverage | open |
| The internet lobby runs against a local stand-in (`tools/gsserver.py`). Ten of the 12 GameSpy callbacks have run as the rewrite in a game. The other two: `PeerCb_TeamKey` cannot run, as the SDK calls it for each team and `PeerCb_Count` (as in the original) says there are none. The empty callback for cross pings (0x469060) needs a staging room: none was seen in the kept server log of hosting and joining, but that the game never enters one is not proven. `MpScenarioList_Fill` has not run either. `AppFrameCb` (0x4840d0) is replaced by the harness in scripted multiplayer runs. | coverage | open |
| `EffectGroup_Rocket` / `EffectGroup_Fireworks` take their flags in EAX, which the harness's `call` cannot set. | coverage | open: needs a harness option |
| `MapEditor_FillPaint` / `Map_FloodFill`: the map editor window's fill shape (+0x8c = 1) is not reached by the editor scripts. | coverage | open: find the button that sets it |
| The train list filter callbacks (`TrainList_FilterCb`, `TrainList_AgeFilterCb`) fault when called with the train list open: they belong to another dialog (children 0x2759 / 0x275a). Same fault in the original. | `tools/actions_windows.txt` (calls removed) | open: find their dialog |
| In the standard suite of 2026-12-10 (47 checks, after the lobby fix), `After_00.gmc 3000` reported "REWRITE DIFFERS in 12 writes; first: write #208238" once. Run twice more right after, on the same build, it matched both times, as in all 24 suite runs before. The fixes of that day are in the track tool's preview and the multiplayer lobby, which this single-player check does not run. The runs' logs were not kept. | `simsuite.py` | open: cause not found |

## Bugs of the original game

| What | Effect | Status |
|---|---|---|
| The sound cache's switch is never set. `Sound_Construct` (0x532150) takes the cache object from operator new (0x53b070) and clears only +0x10; `SoundCache_Init` (0x564570) leaves +0x14 alone, and `SoundCache_Load` (0x564390) caches only when +0x14 is not 0. Whether loaded WAV files are cached depends on what that heap memory held. | In the checks the cache stayed off (`TimedQueue_Pop` never ran in a game). With it on, sounds are copied from the cache instead of read again; the game plays the same either way. `actions_soundcache.txt` sets the switch and a small capacity: the rewrite matches the original with evictions (state and drawing) | kept as in the original |
| The weekly check (`Net_WeeklyCheck` 0x46b360, only switched on by the harness) counts this PC's building preview. The building tool shows the spot under the mouse with a real building and, for a station, a real station on that PC only. The day end removes the tools' previews first (`Game_PauseTools` 0x4423a0), but `Net_RunFrameMessages` (0x46b9f0), which runs the day's network messages, brings them back (`Options_Restore` 0x4423d0 at 0x46bb94) before the check runs. The cargo checksum (`Net_BuildCargoPacket` 0x46dac0) counts every cell with a station, so it then counts the preview's cells too. | A PC with the building tool open over the map sends another cargo checksum, and the game pauses at "Out of Sync". In the released game the check is off, so players do not see this. The economy of the whole map stays the same on every PC (see "Proof: the building preview" below). | kept (`QUIRK`); the harness leaves that one checksum out on a PC with a preview (see "Fixed") |
| `Map_UpdateBlockMask` (0x454d70) clamps the far edge of its block only when the near edge is already past it. In the map's last row it reads the row past the end of the two bit grids (+0x2139 / +0x213d), whatever follows them in memory. | bits 0x0c of the flags of the tree cells at that edge vary from run to run, in the original as well (they are saved with the map) | kept as in the original. The rewrite marks the cells that read past the end, and simcheck leaves out those two bits only. Proof, over every byte of every tree block: `actions_loadback.txt` in 12 game runs (8 of them the original): the 89 marked blocks, and no others, vary (350 of their 356 marked cells, only in bits 0x0c), all 89 of them in the original alone; `actions_commands.txt` in 9 game runs, on a save left by an earlier run: the same for 6 blocks and 12 cells |
| A train order request (multiplayer message 0x41, as the train window sends it) whose stop names station 0: `NetMsg_InsertOrder` inserts it on every PC and the game then reads through a null station record (address 4). The game's own window never sends station 0, but a faulty or hostile client could crash every PC this way. | the original host crashes (seen in `tools/mpcheck.py` with the original on both PCs) | kept as in the original; the two-player script uses station 1 |
| A sell request for a train that does not exist (message 0x37, relayed as 0x38): `NetMsg_SellTrain` (0x513050) asks the train collection to remove it, and `Trains_Remove` (0x4b2430) reads through the null train (address 0x41). The game's own train window only sells a train that is there. | every PC crashes. Seen once (2026-12-05, rewrite host, original guest): the guest's own track-count bug (below, "Desync when a station or track piece is built") put the game at "Out of Sync", the host's second station was not built, so its train's route ("Washington DC" twice) was not valid and no train was bought; the guest's script then sold "the host's first train". Both PCs crashed at the same place, the original guest as well (0x4b2451 in 0x513062). Logs: `out/mp_failures/20261205_145423`. Also 3 of 3 runs of `mp_host_mapsource.txt` with `mp_client_play.txt` for 3,000 frames (original on both PCs, 2026-12-05): that host script builds no train, so the guest's sell request at its frame 2694 always names a missing one; the check runs 600 frames, before that request. 2026-12-07, 40 runs of `mp_host_play.txt` with `mp_client_play.txt` (all four pairings 10 times): the original host crashed this way in 4 of 20 runs, the rewrite host in none of 20. In one (original on both) the companies checksum differed on 1900-2-1 first (the track-count bug's check). In the other three (one original on both, two with a rewrite guest) the host's first station click came before its own company existed: a company is founded by a request to the host (0x19, also from the host itself, through DirectPlay), which the host sends to everyone to run at a later game minute (0x1a, `NetMsg_NewCompany` 0x470da0), while the script clicks the station 18 frames after confirming the company. The click got "You can't place a station without starting a company first!", the host's track was laid without that station (14 pieces instead of 19), its route was not valid and it bought no train. A race between the script and the network, as in the four-player games; 3 of 20 against 0 of 20 is within chance, and a rewrite host did the same in one of the 4 runs with lost connect packets (the player-id row above: "You can't place a station without starting a company first!", 14 pieces, crash at the same place). Once more on 2026-12-07 with the rewrite on both PCs (1 of 40 pair runs; the same box, crash at the same place). Logs: `out/mp_failures/pairs_20261207`, `out/mp_failures/conndrop_20261207/k6_*`, `out/mp_failures/pairs2_20261207/r02_rewrite_rewrite_*`; with the original on both once more in 40 later runs (`out/mp_failures/pairs3_20261207/r08_orig_orig_*`, crash at 0x4A77B0, the same box) and again in the next 40 (`out/mp_failures/pairs4_20261207/r01_orig_orig_*`; with an original host and a rewrite guest, `out/mp_failures/pairs6_20261207/r05_orig_rewrite_*`) | kept as in the original; a test script that sells a train when none was bought |
| `Table9_Append` (0x468c10) does not check the size of the lists of weekly checks (two of 512 entries in each player's record, up to its message table pointer, +0x2580). | None is known in the released game: the weekly check is off there (0x6cd8ec is 0), so the lists stay empty. Of the direct writes to 0x6cd8ec and 0x6cd918, those found do not turn it on; writes through a computed address would not be found. The harness turns the check on, and then a client about a year or more behind overwrote that pointer and crashed (see Fixed) | open; kept as in the original |
| Editing a train's stops changes the stations' count of trains heading there (+0x5c1) on this PC only: `TrainOrders_SetCurrent` (0x4b2f00) moves one count from the old current stop to the new one (`Table_MoveRef` 0x4819b0) for every order list, also the train window's list of a train still being bought. The count is rebuilt from the trains only at the month end (`Stations_CountTargets` 0x481910 in `World_EndOfMonth`). In between, an AI train that arrives (`Train.cpp` arrival, `AiTrain_NextOrder` 0x409770) picks its next stop with `Company_PickTrainOrder` (0x408380), which reads the count. The AI's train purchase reads it too: the host relays an AI's purchase (0x75) as 0x76 and every PC runs `AI_BuyTrain` (0x409830) at that minute, which picks both stops with `Company_PickTrainOrder` (only among the AI company's own stations, by their count). A player can put an AI company's station into the train being bought: `Minimap_AddOrder` (0x479d30) checks the connection only for a train that exists, not in the buy window's list. | A PC whose player has an AI's station in the buy window's stops can give the AI's next train other stops than the other PCs do (if the AI buys before the month ends): a desync of the trains check. From the code; AI companies run in multiplayer (East Coast, USA, 2026-12-10: the AI founded company 5 by 1835-9, two trains by 1839), not yet seen in a game | open (found by the LLM bot's guard, 2026-12-08) |
| The bulldozer's cost check (`Map_Bulldoze` with checkOnly) writes to track pieces (+0x201 bit 5, +0x59 and +0x5f-0x61): `Tracks_HighlightRun` marks the pieces it would remove and `Track_SetHighlight` tints them red. | none: the mark and the tint are display state. Both readers of the mark (`Map_Bulldoze`, `Records.cpp` 0x13 / 0x11) clear every mark first (`Tracks_ClearHighlights`); no sync check reads the mark or the tint (the track check 0x46e030 reads position, height, links, owner, state, id and length) | explained, as in the original (the LLM bot's guard compares raw records) |
| Reading a train's name changes its record (+0x69 to +0x80): `Train_DisplayName` (0x4a9360) rewrites the name buffer +0x69 as "Train N" (N its rank + 1) each time it is read, unless the train has a name of its own; +0x6f is a digit of it. | none: no sync check reads the name (the trains check 0x46e250 reads +0x51 to +0x65 and later fields) and the simulation does not use it | explained, as in the original (the LLM bot's guard) |

## Fixed on purpose (the rewrite differs from the original)

Bugs of the original game that break play, fixed in the rewrite. Here the rewrite does not behave like the original,
deliberately. Only bugs that break the game (crashes, desyncs, a game that cannot be played) are fixed; everything else
stays as in the original. Each one is proven in repeated real runs (the game's own buttons, nothing written into its
memory). The original code is kept below. In the source, each fix is marked `BUGFIX, ALTERED FROM THE ORIGINAL` with
the reason. A replaced line stays there, commented out; where the fix only adds a check, the comment says that the
original has none and shows how it goes on.

| What | Fix |
|---|---|
| **Desync when a station or track piece is built: its company counts it or not by a stack leftover.** `Track_Init` (0x48f2b0) adds a new built piece to its company's track counters (+0x7664.., in the companies checksum) only when the piece's state byte +0x216 is not already 2, and sets that byte only afterwards. `Tracks_AddPiece` (0x493ec0) and `Tracks_AddPieceRotated` (0x493cf0) copy the new piece from a local record of which only the track-light part is initialised, so +0x216 is whatever this PC's stack held. Where that was 2, the piece was built but not counted; the other PCs counted it. In four-player games with the original on every PC the companies checksum differed in 8 of 69 games, at the first check after the host's first station. | Both functions start the record zeroed, so every built piece is counted, as the original does whenever its leftover is not 2. Only the rewrite's PCs are fixed: an original PC can still miss its count in a mixed game (seen 2026-12-05 with a rewrite host and an original guest: on 1900-2-1 the guest counted 1 of the host company's 5 pieces, the host 5; see the sell request above; and 2026-12-07 with an original host and a rewrite guest, the companies checksum on 1900-2-1, `out/mp_failures/pairs3_20261207/r09_orig_rewrite_*`, `out/mp_failures/pairs4_20261207/r10_orig_rewrite_*` and `out/mp_failures/pairs6_20261207/r07_orig_rewrite_*`). Proof: see "Proof: the track count from a stack leftover" |
| **Save transfer to a player who does not have the save** (the host loads a saved game and ticks "Transfer save game to all players"). The client looks the save up by name, does not find it, and keeps its own map. The failed lookup also leaves the folder of saves selected. The whole file then arrives in *Saved Games*, but the client starts its own map from that folder: "File error opening 'saved games\\Chicago to New York.gmp'". A client that joins after the host loaded the save is refused ("you do not have the required map"). The transfer only works when the client already has a file with that name that its save list shows: it is then replaced. | A client takes a saved game (`.gmt`) that its save list does not have as found, under the host's title (`NetMsg_ScenarioInfo`). The lobby shows only its title until the file is there (`MpScenarioPanel_Update`). If the host starts without the transfer, the client gets the game's own refusal (`NetMsg_GameStarted`). `HostSave_Missing` (not in the original) is the test; it is never true on the host, or for a save the client has, so those follow the original code. |
| **Crash when the chat server drops a player in the internet lobby.** The lobby's refresh, once a second, first refills the list of players (`Lobby_RefreshPlayers`). With none left, that restarts the session: the old one and its locks are deleted, and a worker connects again. The same refresh then fills the list of games (`GameList_Fill`) from the new session. As that one is not online yet, `Lobby_FreshList` takes the LAN way (`Net_ResetOutgoing`) and enters the deleted lock 0x6d4048. | The refresh leaves the list of games for the next time when the worker has just been started (`MpDialog_HandleEvent`). The player is connected again by itself. |
| **Crash when a player changes its name in the internet lobby.** The session worker (mode 6) changes the nick with a blocking call, which runs the GameSpy peer until the server answers. The main loop runs the same peer every frame at the same time (`Session_Update`). The peer is not safe for two threads. | The main loop leaves the peer alone while the worker changes the name (`Session_Update`). |
| **Desync after the host leaves a game of three or more players.** The new host sends a notice (0x58) to run at a set game minute: every PC then clears the human flag (+0x1e1) of the player who left (`NetMsg_ReleaseSlots`). When another PC handles the host change (`NetMsg_SessionEvent`, event 4), it first deletes every message that waits. If the notice has already arrived, it is lost, and only that PC keeps the flag set: the players checksum (0x46dd10) differs from then on. The released game does not check this, so it would show no pause, but the AI's turn (`0x4073a0`) reads the flag. | When another PC became the host, the messages from that PC are kept (`Net_DropMessagesNotFrom`, not in the original); all others are deleted as before. The new host itself runs the original code. Proven with this order of the messages forced on purpose, with and without the fix (see below). An original guest can still lose the notice: **every guest needs the rewrite** (seen 2026-12-07 in a mixed four-player game, the original second client: `out/mp_failures/busy4_splits7/18_orig_rewrite_orig_rewrite`). |
| **After the host leaves, a client's requests still go to the player who left.** Every request to the host (a train purchase 0x16, building, stock, and the other `Net_SendToHost` messages) goes to the player named at session +0x8f48. On the host change (`NetMsg_SessionEvent`, event 4) each PC takes that name from the first player in its list flagged as host (`Net_FindFlaggedPlayer`, +0x50). The player who left is still in the list, still flagged, until the batch with its "left" event (6) is done (`Net_FinishReceived` unlinks it). DirectPlay reports the two together, so on a client whose list has the old host before the new one, both events usually run in one batch and the name stays the old host's. From then on its requests are lost: a client buying a train waits until it plays alone, then gets "The Host has rejected your train buy request" (it never ends while others play). Only a later join puts the right name back (event 5). | The name comes from the event's own player record, which is the new host (`Net_NewHostName`); hosting a game sends the event without one, and then it is taken as the original does. Proof: "Proof: requests to the new host" |
| **Desync when a PC handles a train purchase inside a dialog: a byte of the new train comes from the stack.** `Trains_Create` (0x4b23d0) makes the new train from a local record of which only the stop cursor is initialised, then `Train_Init` (0x4a7410) sets most fields, but not the byte +0x8b (it writes +0x88..+0x8a). That byte is in the trains checksum (0x46e250) and `Train_Run` reads it; only `Train_UpdateApproachFactor` clears it, when the train nears a station. Every PC builds a bought train when the network message (0x17, `NetMsg_BuyTrain`) runs; a PC that runs it in its main loop had 0 there, one that runs it inside a dialog's loop (the train window, a message box) had 0x71. In four-player games with the original on every PC the trains checksum differed on 1900-5-8 in 4 of 48 games; on 2026-12-07 in 2 of 12 games with original clients (all original once, original/rewrite mix once), both times on an original client, and never on a rewrite PC (`out/mp_failures/busy4_splits6`, games 04 and 10). | The local starts zeroed (the rewrite always did; now marked). Needed on every PC. Proof: "Proof: the new train's stack byte" |
| **The game hangs for good after the host leaves: two locks taken in opposite orders.** After a "player left" message the main thread frees the player's record in `Net_FinishReceived` (0x523010): it takes the command lock 0x6d406c, then the player lock 0x6d4090. DirectPlay calls the game's message callback (0x523380) on a thread of its own; when it hears of a new host (0xffff000d) it takes 0x6d4090 and, still holding it, queues the "new host" event (`CmdQueue_Broadcast` 0x522240, which takes 0x6d406c); a joining player (`Net_PlayerJoined`) does the same. When the new host is announced while the main thread is between its two locks, each thread waits for the other: the PC has handled "player left" (event 6), never gets "new host" (event 4) and draws no more frames. Seen once in 92 four-player games with the original on every PC ("A third client that stops after the host leaves"). | `Net_FinishReceived` takes the two locks in DirectPlay's order (0x6d4090 first). Needed on every PC (each PC can hang on its own). Proof: "Proof: the two network locks" |
| **Desync when a client falls more than about 500 game days behind the host.** Each PC keeps the messages that wait for their game minute in a table with room for 512 minutes (made in `Net_PlayerJoined`). The host's clock message (0x67) takes about one place a day. When the table is full, `Hash_Insert` drops the next new minute without an error, and all its messages with it. If one is the month's new buildings (0x72, `NetMsg_PlaceBuildings`), the client never gets them. The buildings (0x46de80) and the random seed (0x46de40) then differ from the host's. The released game does not check this, so it shows no pause. | The table has no limit (size 0, as the game's other tables without one): each entry comes from the heap. Proven with and without the fix (see below). An original guest can still lose messages: **every guest needs the rewrite**. |
| **Desync when one company or player has a reliability bonus.** A scenario event can give a company, a player or a territory a bonus (effects 0x55, and 0x56 + the engine kind) that changes how often trains break down. `Train_RunningCost` (0x4ac460) gives the chance of a breakdown of every train (`Train_TickWear`), on every PC. It takes the bonuses of the company and the player **of this PC** (`Obj_Get21` / `Obj_Get25`), not of the train's company. So the PCs have different chances for the same train, and one can have a breakdown that another does not. The released game does not check this, so it shows no pause. | In multiplayer (a network session, `g_session`), the bonuses of the train's company, and of the player it belongs to, count. In single player the original code runs: there the result is as in the original, for the trains of other companies too. Proven with and without the fix (see below). An original host or guest still takes its own bonuses: **every player needs the rewrite**. |
| **Crash of the host when a guest drops out while the game starts.** While the world loads, the host waits for every player in `World_SetupPlayers` (0x437220) and runs the session there (`Session_Update`). The guest's leave is queued as a network notice (`NetMsg_SessionEvent` / `LogLine460`: the world is not running yet) and `NetMessage_ShowNext` (0x469b00) runs its box ("Player ... has left the game") in the middle of the loading. That box runs the app's events and frames. The lobby posts the switch to the game view (input event 0xcc) on every event while its exit count is 5, not once (`MpDialog_HandleEvent`, 0x4f03f0), so the box runs a second switch: `App_SetScreen` deletes the world that is still loading and starts a new one, and the loader goes on in freed memory. The original crashed in 8 of 8 such games: mostly writing to a missing player record at 0x4374c4, else in the heap. | `NetMessage_ShowNext` leaves a queued notice in its queue while a world loads (a world exists and the app still shows the loading screen, +8 == 4); the box shows once the game view is there. Proof: see "Proof: a guest drops out at the start" |
| **Desync and crash when a track preview fails: it deletes real track on one PC.** A drag of the track tool (`TrackTool_Update` 0x50dce0 -> `TrackNet_ExtendTo` 0x4a04c0 -> `TrackNet_BuildLine` 0x49d380, mode 0: a preview, run on the dragging PC only) starts from the piece pressed on: pressing on a highlighted piece makes that real piece the drag's anchor (+0x125). The run's first piece is the piece it starts from (the anchor, or the track end that the walk along existing track reaches), reshaped. When that piece fails (another company's or a closed territory, `noTerritory`; its shape, `shapeFailed`; special terrain, `special`) `TrackNet_BuildLine` deletes it with the table's delete (method 2), in a preview too. The preview's undo (`Tracks_UndoPendingEdit`) cannot bring a deleted piece back, and the drag ends. Real track, with its map cells and its company's count, is then gone on that PC only: the track (0x46e030), companies (0x46dbd0) and map (0x46db90) checks differ, and the original host crashed at 0x48e68e reading the deleted piece (+0x216). Found by the LLM bot (two desyncs 2026-12-07/08, its own previews from real track). | A preview deletes only the pieces it laid itself (unplaced: +0x216 clear) and keeps placed track, as `TrackNet_RemovePiece` already does; the undo puts its shape back. A build still deletes the piece, as the original: every PC builds alike. Needed on the PC that drags. Proof: "Proof: a failed track preview" |
| **A game never starts for a player when the host chose another map after the players joined.** The lobby gives each joining player a scenario slot (`NewGame_ClaimSlot` 0x4eda30: the first free slot whose row is marked human, picks at 0x6cec7c+0x87) by the rows of the map shown then. Choosing another map (`MpDialog_HandleEvent`, Done 0xe2b) loads its rows but keeps the picks. When the game starts, `World_SetupPlayers` (0x437220) skips every slot the scenario does not use, so a player picked into such a slot is never sent one (`Net_SendSlot`): it waits on the loading screen ("Waiting on host..."), the others wait for it in the game ("Waiting on other players..."), and nobody plays. Seen with East Coast, USA (slots 0-2) chosen after three players joined The Great Race: the picks stayed slots 0, 2 and 3. Leaving that wait also runs the start crash below (0x439652) on an original PC. Found by the LLM bot (its tools change the map after everyone joined). | On the host, after the new map is loaded, the human picks are taken again by the new map's rows, one per human, as a join takes them (`NewGame_ReclaimHumanSlots`, not in the original), then the AI slots are redone; the start sends the picks to every PC. Needed on the host. Proof: "Proof: a map chosen after the players joined" |
| **Desync when a player founds a company under a name the PCs give an AI company differently.** A company founded without a name of its own (an AI's, `Company_Init` 0x428420) takes the next of 40 stock names by the world's counter +0x41, which then advances on every PC alike. The dialog "Start New Company" (`Player_FoundCompanyDialog` 0x47d080) proposes a name from that counter and advances it too, each time it opens, on the PC of the player who opens it only. A player who opens it more often than the others (cancels it once, founds again) or founds without it puts the counters apart, and the next AI company gets a different name on each PC. A new company is refused when its name is taken: the host checks the request (`NetMsg_NewCompany` 0x470da0) and every PC checks it again (`NetMsg_CompanyAnswer` 0x470e30, the clash check 0x46ed30), each against its own names. So a founding under the name that only some PCs gave the AI company is made on the host and refused on those PCs: the companies check (0x46dbd0) differs, and the original guest crashed at 0x423eb0 (company +0xd7b of the company it lacks). Found by the LLM bot (its company "Carolina Southern" on one PC, "Gateway Eastern" on the other). | In multiplayer the dialog only reads the counter; in single player it advances it as the original. Needed on every PC whose player opens the dialog. Proof: "Proof: the stock name of an AI company" |
| **Crash when a texture's image fails to load.** `Texture_Load` (0x543080) removes an image that fails to load: its slot becomes empty and the image count (+4) goes down, but the slots are not moved up. `Texture_Upload` (0x5435d0) then walks slots 0 to count - 1 as if they were packed and reads through the empty slot (+0x20 of a null image, at 0x543837). Seen with the dev menu's "no compressed textures" switch (0x9c63) and a new display mode (the options window's resolution list): the original crashed in 8 of 8 runs. | In both of `Texture_Upload`'s loops over the slots an empty slot is skipped (the levels end there). With the fix the rewrite played to the end in 3 of 3 runs; the standard suite matches the original (proof below) |

### Proof: the save transfer

`tools/mp_host_load.txt` / `tools/mp_client_load.txt`, with a 13,683,496-byte save. "Same" means the client's file had
the same MD5 as the host's afterwards. "In sync" means every weekly check matched, 8 or 9 in each run.

| Host / client | Client's copy before | Runs | Result |
|---|---|---|---|
| original / original | none | 3 | the file arrives, then the file error, all 3 times (the 2 runs that logged the call stack had the same one) |
| original / original | an older file | 2 | replaced (same), in sync |
| original / original | the same file | 1 | in sync |
| original / original | none, joins after the load | 1 | refused: no required map |
| original / original | none, transfer off | 1 | the file error |
| original / **rewrite** | none | 3 | same, in sync |
| **rewrite / rewrite** | none | 1 | same, in sync |
| original / **rewrite** | none, joins after the load | 1 | same, in sync |
| original / **rewrite** | none, transfer off | 2 | refused at the start: no required map; after OK the client ran on without an error (78,918 frames, checked in a third run) |
| **rewrite** / original | an older file | 1 | replaced (same), in sync |
| original / **rewrite** | an older file | 1 | replaced (same), in sync |

Of the two transfer-off runs with the rewrite as client, one client joined before the load and one after it.
Not tested: more than two players, a transfer that breaks off halfway, and an incompatible save of the same name.

### The original code: the save transfer

`NetMsg_ScenarioInfo` (0x470290), in C++ as rewritten before the fix:

```cpp
int32_t __fastcall NetMsg_ScenarioInfo(uint8_t* msg) {
    const uint8_t* info = F<uint8_t*>(msg, 8);
    const char* name = (const char*)info + 0x11;
    int32_t changed = 0, found = 1;
    if (crt::stricmp((const char*)g_newGame + 0x11, name)) {
        found = Scenario_SelectByName(name);   // 0 for a save this client does not have, and
        changed = 1;                           // app +0x6c stays 0 (the folder of saves)
    }
    if (g_6d127c == 3) {                       // still joining:
        if (found != 1) {                      // "you do not have the required map"
            g_6d1284 = 1;
            g_6d1280 = 3;
            return 1;
        }
        g_6d1280 = 4;
        F<uint32_t>(Engine_FirstListEntry(), 0x5c) |= 2;
        Net_Send(g_session, 0, nullptr, 0x53, 0, nullptr, 1, 0);
    }
    if (found == 1) {                          // BUG: not found keeps this client's own map
        if (g_6d40dc) GameSpy_Pump();
        char title[0x80];
        strcpy(title, (const char*)g_newGame + 0x44);
        memcpy(g_newGame, info, 0x109);
        strcpy((char*)g_newGame + 0x44, title);
        if (changed == 1) {
            strcpy((char*)g_newGame + 0x44, (const char*)0x6ce670);
            MpDialog_Refresh(1);
        }
    }
    SetSeed(F<int32_t>(g_newGame, 0x83));
    g_6ce9bc =                                 // BUG: 0 (no save to load), from its own map's name
        ((const char*)crt::strstr((const char*)g_newGame + 0x11, (const char*)0x5c9cf8)) ? 1 : 0;
    return 1;
}
```

`NetMsg_GameStarted` (0x46c3c0), which had no check before starting:

```cpp
int32_t NetMsg_GameStarted() {
    SetGlobal6cfeac();
    g_6cd90c = 1;
    g_6cd8e8 = 1;
    Peer_LeaveStaging();
    g_6cd96c = 0;
    if (g_6ce9bc) {
        g_newGame[0x97] = 0;
        g_6ce9c4 = 1;
    }
    return 1;
}
```

`MpScenarioPanel_Update` (0x4ee950) read the file's header for the lobby's preview without checking that the file
is there:

```cpp
    F<int32_t>(g_app, 0x6c) = !hit;            // (hit: the name contains ".gmt")
    Block_Load((const char*)g_newGame + 0x11, g_lobbyBuffer, 0);
```

### Proof: the internet lobby

With the local stand-in for GameSpy's servers (`tools/gsserver.py`) and another player (the original) in the lobby.

| What | Client | Runs | Result |
|---|---|---|---|
| dropped by the server | original | 10 | crash, all 10 times. In the 9 runs that logged it, always with the same call stack: `MpDialog_HandleEvent` (0x4f060a), `GameList_Fill`, `Lobby_FreshList`, `Net_ResetOutgoing`. One run also logged the state at the crash: a new session, not online, no GameSpy peer, no network object, and the worker just started (mode 4) |
| dropped by the server | **rewrite** | 5 | no crash; connected again and back in the title room, all 5 times; more than 29,000 frames after it |
| changes its name 12 times | original | 12 | 6 crashes, all at 0x5a20e3 in the SDK: 2 in the main thread (`Session_Update`), 4 in the worker (`Peer_ChangeNick`). 3 more runs did not finish in time (cause not known) |
| changes its name 12 times | rewrite without the fix | 12 | 10 crashes |
| changes its name 12 times | **rewrite** | 12 | no crash, all 12 runs finished (144 name changes) |
| changes its name, is dropped, connects again, finds the game, joins it and plays | **rewrite** (host: original and **rewrite**) | 2 | no crash, in sync (`tools/mp_client_drop.txt`) |

A single name change in a run seldom crashes: none of 34 such runs of the original in which it was the only thing tried (10 alone,
24 with another player, 8 of those with a screenshot in the dialog). In 12 runs that were to be dropped afterwards, 2 crashed at
the name change. Seen in those runs: while the worker changes the name (mode 6), the flags by which the main loop runs the peer are
still set.

### The original code: the internet lobby

`MpDialog_HandleEvent` (0x4f03f0), the refresh:

```cpp
    if (F<int32_t>(d, 0x80) < ClockMs()) {
        // can restart the session, when there are no players left
        if (F<int32_t>(d, 0x7c) == 0xe12 || F<int32_t>(d, 0x7c) == 0xe13) Lobby_RefreshPlayers(d);
        // BUG: then uses the new session, which is not connected yet
        if (F<int32_t>(d, 0x7c) == 0xe11 || F<int32_t>(d, 0x7c) == 0xe13) GameList_Fill(d);
        F<int32_t>(d, 0x80) = ClockMs() + 1000;
        // ...
    }
```

`Session_Update` (0x46b780), its end:

```cpp
    // BUG: also while the session worker runs the same peer (a name change, mode 6)
    if (hook::As<uint8_t*>(g_6cd970) && g_6cd974 && g_6cd8dc)
        ((void(__fastcall*)(uint8_t*))0x58def0)(hook::As<uint8_t*>(g_6cd970));
    return 1;
```

### Proof: the host leaves a game of three players

The host's game is closed without a normal quit (`--host-frames=700`), and the two guests play on (`tools/mp_host.txt` /
`tools/mp_client.txt`, 3 players). The harness logs, around each session event, how many 0x58 messages wait ("E" lines), and the
players' fields ("U" lines). The original on all three PCs:

| The second guest, when the host changes (event 4) | Games | Result |
|---|---|---|
| no 0x58 waits (0 -> 0) | 9 | in sync |
| a 0x58 waits, and is deleted (1 -> 0) | 1 | desync: this guest never clears the flag and the slot (`left` stays at ffffff00); the new host does, on 1900-2-21. The check of 1900-2-22 differs in 0x46dd10 |

All ten with the same build. Six earlier games of the original, without the "E" lines, gave one desync with the same missing
change of the flag.

The rewrite with the first version of the fix (see below) on both guests (the host in turn the original and the
rewrite), one build:

| The second guest, when the host changes | Games | Result |
|---|---|---|
| no 0x58 waits (0 -> 0) | 43 | in sync; the fix had nothing to keep, so these do not test it |
| a 0x58 waits, and is kept (1 -> 1) | 2 | in sync; the slot and the flag are cleared on 1900-2-21 |

23 more attempts do not count. Windows Defender stopped `rt3re.exe` (`Behavior:Win32/DefenseEvasion.A!ml`) during
the first, and the others failed within seconds, without all their logs. The aim was at least 3 games with a waiting
0x58. There were only 2, so the order was forced next.

**The order forced, with and without the fix.** The game puts the events and the packets of DirectPlay in one queue, in
the order of its callbacks. On the second guest (`--client2-holdhost=10000`), the harness gives the "host changed"
message (0xffff000d) to the game's own handler (0x523380) only once this PC has stored the new host's 0x58, which took
0 to 32 ms. The message itself is not changed, and the callback does not wait. That is the order of the games above
with a waiting 0x58. All 12 games below ran on one build, with the fix as it is now, and gave the results that were
written down before they ran:

| Host / guests | Games | The waiting 0x58 | Result |
|---|---|---|---|
| original / original | 3 | deleted (1 -> 0) | desync in all 3: 0x46dd10 differs on 1900-2-22; the second guest never clears the flag and the slot |
| rewrite / rewrite, only `NetMsg_SessionEvent` (0x46f4a0) original (`--off=`) | 3 | deleted (1 -> 0) | desync in all 3, the same |
| original / rewrite with the fix | 3 | kept (1 -> 1) | in sync in all 3 (23 or 24 weekly checks of the second guest) |
| rewrite / rewrite with the fix | 3 | kept (1 -> 1) | in sync in all 3 (23 weekly checks of the second guest) |

These games show what happens in this order, not how often it happens. They are short, quiet games.

**The fix was corrected once.** The first version left the number of message parts a kept list expects (+0) as it
was; the original deletes it with the list. A left-over number could in theory make a later host wait for parts
that never come. This was never seen in a game, and the code shows no way to it. The fix now clears the number. It
also called `Engine_FirstListEntry` twice where the original calls it once; now once. Six failures of the difftest
of 0x46f4a0 had shown the changed calls, which the exit code of `build.bat test` hid (see Fixed). The test now
checks that the changed call is made only when another PC becomes the host, with that player's id, and that all
else is as in the original. A new test, `net_DropMessagesNotFrom`, checks the new function on the game's hash map.
The 45 random games above, and an earlier set of the same 12 forced games with the same results, ran on the first
version. On the build of the 12 games above, all 858 difftests pass, and so do 27 save-game checks and these
multiplayer checks: playing, the ban and the lobby (12), the dropped connection (2), a player leaving (16), 3 and 4
players (12), and 6 of 8 save transfers. The other 2 had an original guest without the save (a bug of the original,
see above). Those checks could miss a sync pause inside a dialog (see Fixed). They ran again with the stricter
`mpcheck`, see "The checks on the build with the first two fixes" below.

Two earlier tries to force the order do not count: they made
DirectPlay's callback itself wait, and then DirectPlay also kept the 0x58 back until it returned. The order was then
left to chance (one desync, one game in sync; both all original).

### The original code: the host change

`NetMsg_SessionEvent` (0x46f4a0), event 4:

```cpp
    case 4: {
        Obj_SetName8f48(g_session, 0, (const char*)Net_FindFlaggedPlayer() + 8);
        if (!g_world || !hook::As<void*>(g_messageLog)) break;
        // BUG: stamp 0 (minutes = 1) deletes every stored message, also the new host's notice (0x58)
        Net_DropOldMessages(g_session, 0, (uint8_t*)Engine_FirstListEntry(), 1);
        CancelMouseAction();
        // ...
```

The first line is also the bug of "After the host leaves, a client's requests still go to the player who left":
`Net_FindFlaggedPlayer` (0x522510) returns a copy of the first player of the list 0x6d408c with +0x50 set, and the
player who left keeps its flag (set in `Net_PlayerJoined` from DirectPlay's host flag) and its place until
`Net_FinishReceived` (0x523010) unlinks it after the batch:

```cpp
    for (uint8_t* n = q[0]; n; n = F<uint8_t*>(n, 0)) {
        if (F<int32_t>(n, 0x50)) {  // BUG: also the old host, until its "left" batch is done
            memcpy((void*)rt3::Data(0x6d6918), n, 0x9bd * 4);
            found = (uint8_t*)rt3::Data(0x6d6918);
            break;
        }
    }
```

### Proof: requests to the new host

`busy4.py`, four players, 2,000 frames; the host's process ends first and the client ("Guest") becomes the new host.
The harness logs on every PC the name it sends host messages to ("P" lines, `host name`), DirectPlay's own messages
("N" lines: player destroyed, new host) and each train purchase message it receives (0x16 / 0x17 / 0x6e), 2026-12-06:

| Build | Games | Clients that handled "left" and "new host" in one frame | Their host name afterwards | In separate frames |
|---|---|---|---|---|
| all original | 8 (logging run) | 12 (the second and third client in most games) | the old host's in all 12 | 3, all "Guest" |
| all original | 6 (proof run) | 5 | the old host's in all 5 | all "Guest" |
| all rewrite, **with the fix** | 6 (proof run) | 6 | "Guest" in all 6 | all "Guest" |

The new host itself always has the right name: its own record is the first of its list. In the 16 earlier games
(7 of them) and in 4 of the 8 logging games (2 original, 2 rewrite: the fix was not built yet), the third client
bought a train after the host change: its request (0x16) went to the old host, the new host never got one (no
"got 16" line), and the client waited in the purchase until the others had left. All 6 rewrite games of the proof
run were in sync; one original game stopped at the companies checksum on 1900-2-1 (the track-count bug). A first
build of the fix that took the record also when hosting (where the event has none) crashed every rewrite host at
the start (6 of 6): fixed before the proof run. The logs are in `out/mp_failures/busy4_hostname`.

### Proof: the new train's stack byte

`busy4.py`, four players, 2,000 frames (the third client, at Salisbury, often stands in its train window or in "The
route you've set up is not valid" while company 4 buys its second train, on 1900-5-8), 2026-12-05 and 06:

| Build | Games | Trains checksum differed |
|---|---|---|
| all original | 48 | 4, every time on the third client on 1900-5-8 |
| all rewrite | 28 | 0 |

With the train log on (`mpcheck --trainlog`: every field the trains checksum reads, at each check), 24 original and
4 rewrite games: all 1,396 logged values of +0x8b were 0 except two, both on the third client of the two original
games that desynced: train 2, the one just bought, had 0x71 there and 0 on the other PCs; no other field differed.
In both, that client was inside a dialog when the train was built (the train window in one, the box "The route you've
set up is not valid" in the other). In two of the rewrite games the third client stood in that box while the train
was bought; +0x8b was 0. The logs are in `out/mp_failures/busy4_trainbyte`.

### The original code: the new train

`Trains_Create` (0x4b23d0):

```cpp
    uint8_t local[0x1d8];        // BUG: never cleared
    Cursor33_Construct(local);   // only the stop cursor
    uint32_t id = Collection_Allocate(c, 0, local, 0, 0, 0);
    Train_Init((uint8_t*)Collection_Get(c, 0, id), 0, (int32_t)id, owner);  // writes +0x88 (word) and +0x8a, not +0x8b
```

### Proof: a client far behind the host

The harness gives the client slow frames until it is so many game days behind, then normal speed
(`--client-behind=<days>`, `tools/mp_host.txt` / `tools/mp_client.txt`, 2 players, 20,000 frames). It logs how many
places of the table are used, and every 0x72 that arrives and that is handled. The host leaves first. All 14 games
ran on one build (2026-12-01), with the check lists held (see Fixed):

| Host / client | Days behind | Games | 0x72 arrived -> handled | Result |
|---|---|---|---|---|
| original / original | 600 | 3 | 30 -> 26, 26 and 28 | the table is full (512 of 512); desync and sync pause in all 3 |
| rewrite / rewrite, only `Net_PlayerJoined` (0x522ab0) original (`--off=`) | 600 | 3 | 30 -> 26, 25 and 26 | the same in all 3 |
| original / original (control: the table is not full) | 400 | 2 | 89 -> 89 and 90 -> 90 | in sync (269 checks in both) |
| original / rewrite with the fix | 600 | 3 | 112 -> 112, 110 -> 110 and 110 -> 110 | in sync (254, 257 and 259 checks) |
| rewrite / rewrite with the fix | 600 | 3 | 102 -> 102, 101 -> 101 and 101 -> 101 | in sync (265, 264 and 265 checks) |

In the six desyncs the first mismatch is between 1901-9-1 and 1901-10-15: the random seed, in four of them together
with the buildings. None of the 14 games crashed, also not when the host left.

This desync was first seen in games nobody plays in, with the host on the fast test clock and the client on the real
clock, so the client falls decades behind. On 2026-11-30 they differed from 1902-11-8 or 1902-12-8 on, with the
rewrite on both PCs too. One logged all buildings: on 1902-12-8 the client lacked the host's 5 new ones, and the
1135 others were the same. Later games of this kind also logged the 0x72 messages. "Due" are the host's 0x72
messages up to the last one the client handled or the last minute in its log:

| Host / client | Minutes | 0x72 due | Handled | Result |
|---|---|---|---|---|
| original / rewrite without the fix (an earlier harness) | 20 | 64 | 39 | 25 missing; 9 of the others with other building counts; desync (28 checks with a mismatch) |
| original / rewrite with the fix | 25 | 549 | 549 | same records and building counts; in sync, to 1947 (2185 checks in the log) |
| rewrite / rewrite with the fix | 25 | 549 | 549 | the same (2193 checks in the log) |

The last two ran on the build of the 14 games, and an earlier game with the fix and the held check lists gave the
same result. These games are quiet (nobody plays in the long ones), and they show what happens at this distance, not
how often a client gets that far behind. Nothing was found in the code that makes the host wait for a slow client.

### The original code: the table of waiting messages

`Net_PlayerJoined` (0x522ab0) makes the table, and `Msg_Queue` (0x46ab40) stores a message under its game minute:

```cpp
                Hash_Init((HashMap*)m, 0, 0x1f, 0x200);  // BUG: room for only 512 minutes
                // ...

    void** h = Hash_Get(F<void*>(ctx, 0x2580), key);
    // ... (a minute that is already there takes any number of messages)
    uint32_t* l = (uint32_t*)NewListHeader(key);  // a new minute: a new list with the message
    // ...
    Hash_Insert((HashMap*)(F<void*>(ctx, 0x2580)), 0, (uint32_t)(key), (int32_t)(l));
    return 1;  // the same when it was dropped
```

`Hash_Insert` (0x53d960; the rewrite keeps it as it is, for the game's other tables):

```cpp
    HashNode* n = (HashNode*)PoolAlloc(m->pool);
    if (!n) return;  // BUG: the pool is full, and the message is lost without an error
```

### Proof: a reliability bonus of one company

Two players; the host founds a company (id 2, the second in the list) and runs a train (from
`tools/mp_host_play.txt`); the client has no company. On 1900-6-1 both PCs call the same setter that events use
(`Effects_Apply`, 0x4315d0) for a bonus 0x55 of -10: for the host's company (0x424050), or, as a control, for the
world (0x434000), which is the same for every PC. This is forced: it shows what such a bonus does, not how often a
game has one. Whether one of the game's own scenarios gives such a bonus is not checked. A new train cannot break
down before July of the next year, so shorter games cannot show this.

Short games logged the chance of the same train on both PCs, before and after the bonus was set. Both PCs had the
bonus (-10) of the company; the local company is 2 on the host and none (0) on the client:

| Host / client | Host: before -> after | Client: before -> after |
|---|---|---|
| original / original | 0.0000679 -> 0.0003056 (4.5 times) | 0.0000679 -> **0.0000679** |
| rewrite / rewrite with the fix | 0.0000679 -> 0.0003056 | 0.0000679 -> 0.0003056 |
| original / rewrite with the fix | 0.0000679 -> 0.0003056 | 0.0000679 -> 0.0003056 |

The long games (16,000 frames, to October 1902; a game stops at the sync pause):

| Bonus | Host / client | Build | Games | Result |
|---|---|---|---|---|
| company | original / original | before the fix | 3 | desync in all 3 |
| company | rewrite / rewrite | before the fix | 2 | desync in both |
| world (control) | original / original | before the fix | 3 | in sync (132, 132 and 133 checks); `Train_RandomMishap` ran on both PCs |
| none (control) | original / original | before the fix | 1 | in sync (132 checks) |
| company | rewrite / rewrite | **with the fix** | 3 | in sync (133, 132 and 133 checks) |
| company | rewrite / rewrite, only `Train_RunningCost` original (`--off=`) | with the fix | 3 | desync in all 3 |
| company | original / original | with the fix | 1 | desync |
| company | original / rewrite | with the fix | 2 | in sync (129 and 126 checks): the host has the train's company, so the original takes the right bonus there |
| company | rewrite / **original** | with the fix | 2 | desync in both: the original client has no such bonus |
| world (control) | rewrite / rewrite; original / rewrite | with the fix | 1 each | in sync (131 checks in both) |

In all 11 desyncs the first difference is the trains checksum (0x46e250) on 1901-7-15, the first or second week in
which the train can break down. The mixed games with an original host are in sync only because its company owns the
train. Coverage counts only original functions, so it does not show the rewrite's calls; that its calculation runs
shows in the short games. Two earlier trial games do not count: there the bonus went to the first company in the
list, which does not own the train, and both PCs had the same chance.

The difftest `game_TrainRunningCostOwner` checks that without a network session the calls and the result are the
original's, and that with one the result is, for any local company and player, the one the original has on the PC of
the train's company.

### The original code: the breakdown chance

`Train_RunningCost` (0x4ac460), from the train's engine and regions on; it has no test for a network session:

```cpp
    uint32_t r1 = EngineRegion(t);
    uint32_t r2 = EngineRegion(t);
    void* w = hook::As<void*>(g_world);
    int32_t p = Obj_Get25(w);  // BUG: this PC's player and company, not the train's
    int32_t b = Obj_CargoBonus(w, 0, F<int32_t>(et, 0x10) + 0x56, Obj_Get21(w), p, r2);
    p = Obj_Get25(w);
    b += Obj_CargoBonus(w, 0, 0x55, Obj_Get21(w), p, r1);
    int32_t step = F<int32_t>(et, 0x18) + b;  // 0 to 10; the chance is 4.5 (0) to 0.075 (10) times the base
```

### Proof: the track count from a stack leftover

`busy4.py`: four players, each with a company (Washington DC, Philadelphia, Richmond, Salisbury), 2,000 to 30,000
frames, 2026-12-02. `mpcheck --tracklog` logs, around each building placement (message 0x13), the number of track
pieces and the placing company's counters right before and after the game's handler ("D13+"); `--tracklog2` every
track piece at each check ("TP"); `--tracklog3` each count of a piece during a placement and where it came from ("CT").

| Games | Result |
|---|---|
| the original on all four PCs | the companies checksum (0x46dbd0) differed on 1900-2-1 in 8 of 69 games |
| the same, with the station log (2 games) | the host's station, the same message at the same minute on every PC, took the track pieces from 0 to 5 everywhere; the company's counter (+0x7664) went from 0 to 5 on three PCs and to 1 on the client |
| the same, with the piece list (1 game) | at the check all four PCs had the same 5 pieces (owner, state, kind, class, position); only the counter differed (5, 5, 5, 1) |
| the same, with the count log (1 game) | every count came from `Track_Init` (return address 0x48f499); on the PCs that counted all five, pieces 2 to 5 had leftovers of 48 (host) and 238 (client2) in +0x216; on the client they were not counted at all |
| the rewrite on all four PCs (12 games) | no desync on 2-1; in the 11 games whose station came at that minute, every PC (44) counted all 5 pieces |
| two players, `mpcheck.py mp_host_play.txt mp_client_play.txt 3000`, the original on both PCs with the count log (20 games, 2026-12-06) | 4 desyncs, all at the companies checksum on 1900-2-1: in each the host counted 1 of the 5 pieces of its station (state 0 for the first, then nothing), the client all 5 (state 235 left over in pieces 2 to 5); in the 16 games in sync both counted 5 |

The rewrite already started both records zeroed; its comment said that nothing of the leftover is read. The stack fills
used to check that (00, 55, aa, c8) never gave 2. The logs are in `out/mp_failures/busy4_trackcount`.

### The original code: the track count

`Tracks_AddPiece` (0x493ec0), the same in `Tracks_AddPieceRotated` (0x493cf0):

```cpp
    uint8_t local[0x260];                      // BUG: only the track-light part is initialised
    TrackLight_Construct(local);
    uint32_t id = Collection_Allocate(c, 0, local, 0x257, 0, 0);   // copies the leftovers into the piece
    ...
    Track_Init(t, 0, (int32_t)id, F<int32_t>(c, 0x90), x0, z0, x1, z1, x2, z2, x3, z3, kind, owner, style);
```

`Track_Init` (0x48f2b0), at its end:

```cpp
    uint8_t newKind = (uint8_t)kind;
    if (newKind == 2 && t[0x216] != 2) {       // t[0x216]: not yet written for a new piece
        Obj_CountTrack(g_tracks, 0, t, 1);     // its company's counters (Company_CountTrack)
        Trains_Clear1a3(g_trains);
    }
    t[0x216] = newKind;
```

### Proof: the building preview

The two-player game of `tools/mp_host_play.txt` (the host builds two stations, track and a train), and a client that
founds a company and, from 10 March 1900, moves the mouse over cells near Richmond for months without a click: with the
station tool on ("hover") or, as the control, the same without it. With `--cargolog` each PC logs what it has at the
moment of the cargo checksum ("C" lines) and a checksum of the prices, demand and stock of every map cell ("G").

| Games | Result |
|---|---|
| hover, original on both PCs (2) and rewrite on both (1), as the game has it (`--previewcheck`; the first three were run before the option existed, with the game's behaviour) | desync at the first check with the preview there: 22 March, client 3 stations and 21 counted cells against the host's 2 and 12; at 15 March (tool open, no preview yet) both the same |
| hover, original on both PCs, `--previewcheck`, with the default build | desync, the same way |
| no hover (control), original on both PCs (3) and rewrite on both (1) | in sync; the cargo was compared at every check after 10 March (13 of 13, 32 of 32) |
| hover for about 4 to 5 months, then the tool off, with the cargo checksum left out while a preview is there: original on both PCs (2), rewrite on both (1) | in sync: all other checks matched, and the cargo matched at all 11 to 15 checks after the preview was gone |
| the same with the whole map's economy (2 original, 1 rewrite, 1 control) | the prices, demand and stock of every cell, and of those near Richmond, were the same on both PCs at every check: before (9 to 10), with the preview (15 to 18) and after it (13 to 15). They changed at every check, so they were compared |
| hover with the default build (harness leaves the checksum out on a PC with a preview): original on both PCs (2), rewrite on both (1); control (1) | in sync |

Two busy Richmond games desynced in the cargo checksum (one original on both PCs, one rewrite host and original
client). In the second, the client opened the station tool 14 frames before the check, and its "K" lines (the cells
of the checksum) show the same 9 cells of a third station, which the host did not have. The first was run before
those lines existed: that it was the same is likely, not shown. Not shown by these games either: whether another
player building while a preview is there makes a difference. All games are in `out/mp_failures/busy_desync_46dac0`.

### Long games in which both players build

`busy.py` / `busy_runs.py`: the host builds two stations, track and a train at Washington DC
(`tools/mp_host_play.txt`); the client founds a company and builds the same at Philadelphia, with its own train.
30,000 frames each (to 1905-7-1 on the host); one game per pairing, 2026-12-02, with the cargo checksum left out on a
PC with a building preview:

| Host / client | Weekly checks | Result |
|---|---|---|
| original / rewrite | 251 | in sync; every kind of check compared 245 to 251 times, the cargo 247 |
| rewrite / original | 263 | in sync; every kind 257 to 263 times, the cargo 260 |
| rewrite / rewrite | 261 | in sync; every kind 255 to 261 times, the cargo 258 |
| original / original | 263 | no mismatch, but STALLED: the client's track had 5 pieces (see "Problems in the checks"), its train's route was not valid, and the box stayed open |
| original / original, again with the client dragging its track after 20 March (when its first station is there) | 258 | in sync; the client's track had 10 pieces and its train no route error (to 1906-4-15) |

Both companies had a train running in the three games that passed. One game per pairing, two companies, no
computer companies or trading: this does not show that no other desync exists.

### Proof: the train speed in three-player games

`busy3.py`: three players, each with a company, stations, track and a train (the host at Washington DC, the client at
Philadelphia, the second client at Richmond). The original as host and as second client, the rewrite as client.
4,000 frames per game (`bisect3.py` / `repeat3.py`), 2026-12-02:

| Client (rewrite) | Games | Result |
|---|---|---|
| everything rewritten, before the fix | 14 | 13 desynced in the trains checksum (0x46e250) on 1900-7-1 (the host saw it first once, on 7-2); one was in sync |
| the same, only the trains checksum back to the original | 3 | 2 desynced the same way: the checksum is not the cause |
| the same, only `Trains_Advance` back to the original | 3 | 2 desynced the same way |
| the same, only `Train_Run` back to the original | 3 | all in sync |
| everything rewritten, with the fix | 4 | all in sync |

With `mpcheck --trainlog2` / `--trainlog3` each PC logs every train at each new game minute. In the 5 desyncs logged
so, only the client's train 2 (company 3) differed, from 23 to 25 June 1900; where the fields were logged (2 games),
the first that differed was its speed (+0xcc), 0.01 higher on the rewrite (3.80 against 3.79, 4.72 against 4.71),
with the position still the same, at most two game minutes after they were equal. The position followed.

A search that switched halves of the rewrite back to the original did not find this: with only some functions
rewritten the desync came and went, as it depends on where the speed lands. Two games of that search desynced
otherwise, in the players checksum (0x46dd10) on 1900-8-8 on the second client: the host had ended its 4,000 frames
and left on 8-5, the rewritten client (the new host) cleared the leaving player's human flag on 8-6 and the original
second client did not. That is the desync after the host leaves a game of three (see "Fixed on purpose"), whose fix
needs the rewrite on every guest; two more games with the same functions rewritten were in sync.

After the fix, 30,000 frames each (to 1905 / 1906), one game per mix, host / client / second client:

| Mix | Weekly checks of the clients | Result |
|---|---|---|
| original / rewrite / original | 250 / 262 | in sync |
| rewrite / original / rewrite | 267 / 260 | in sync |
| rewrite / rewrite / rewrite | 249 / 259 | in sync |
| original / original / rewrite | 303 / 273 | in sync |
| rewrite / rewrite / original | 249 / 237 | in sync |
| original / rewrite / original, the host leaves after 15,000 frames | 277 / 235 | in sync |

The logs are in `out/mp_failures/busy_desync_46dac0` (`speed_repeat3`, `speed_busy3`). One game per mix: this does not show that no
other desync exists.

### The checks on the build with the first two fixes

2026-12-01, before the breakdown fix, one build for all of them, with the stricter `mpcheck` (a sync pause fails a run) and the held check
lists. It differs from the build of the 14 lag games only in a comment:

| Check | Games | Result |
|---|---|---|
| difftests | - | 859 pass; none of the 1,203 leaf functions differ |
| 600 days behind, rewrite / rewrite with the original `Net_PlayerJoined` | 1 | 0x72: 30 -> 26; desync, as expected |
| 600 days behind, original / rewrite with the fix | 1 | 0x72: 109 -> 109; in sync (260 checks) |
| the forced host change without the fix (3 original / original, 3 rewrite with the original `NetMsg_SessionEvent`) | 6 | 0x58: 1 -> 0; desync and sync pause in all 6, as expected |
| the forced host change with the fix (3 original / rewrite, 3 rewrite / rewrite) | 6 | 0x58: 1 -> 1; in sync, no sync pause |
| playing, the ban and the lobby, all 4 pairings | 12 | in sync |
| dropped by the chat server, then playing | 2 | in sync |
| save transfer, all 4 pairings, without the save and with an older one | 8 | 6 in sync, with the host's file. The other 2 (an original guest without the save) have the file error of the original (see above) |
| the guest or the host leaves | 16 | passed. After the host leaves there is no second PC to compare with |
| 3 and 4 players (starting and playing) | 12 | in sync |
| through the Railty3Server's `gameserver.js`, run locally, all 4 pairings | 4 | in sync (8 or 9 checks) |
| the save-game checks | 27 | all match |

### The checks on the build with all three fixes

2026-12-01, the build with the breakdown fix, one build for all of them, with the `mpcheck` that stops at the sync
pause:

| Check | Games | Result |
|---|---|---|
| difftests | - | 860 pass; none of the 1,203 leaf functions differ |
| the reliability bonus | 13 | as expected, with and without the fix (see its proof above) |
| playing, the ban and the lobby, all 4 pairings | 12 | in sync |
| dropped by the chat server, then playing | 2 | in sync |
| save transfer, all 4 pairings, without the save and with an older one | 8 | 6 in sync, with the host's file. The other 2 (an original guest without the save) have the file error of the original (see above) |
| the guest or the host leaves | 16 | passed. After the host leaves there is no second PC to compare with |
| 3 and 4 players (starting and playing) | 12 | in sync |
| through the Railty3Server's `gameserver.js`, run locally, all 4 pairings | 4 | in sync (8 or 9 checks) |
| the save-game checks | 27 | all match |

The forced host change and the games 600 days behind were not run again on this build: their last games are those
in the table before this one. The breakdown fix only changes `Train_RunningCost`. The play game with a rewritten host
and an original client had 32 checks, all equal; the other three play games had 21 or 22. The logs of that game are
gone, but a later game of the same pair had 25 checks, and its log shows why. The question "Do you wish to keep playing
the current game?" was still open on the host when the takeover vote came. The harness needed 302 dialog passes to close
both (32 at most in the two other games compared), and the network game played on for 20 s of its clock without
counting frames. So that host ended on 1900-7-13 instead of about 1900-6-18, three weekly checks later. The same pair
had 22 checks in another game. The harness's timing, not the game.

Most of the multiplayer games in both tables are short, and none has several companies that trade for years. They
cannot show that no other desync exists.

### Proof: a texture with an empty image slot

`simcheck mature.gmc 300` with the script `out/sim_failures/20261203_175949_rt3_stock/actions_softdxt.txt`: the dev menu's switch 0x9c63 on (`DevMenu_Command`), then 800 x 600 from the options window's resolution list (`Options_SetResolutionCb`), the switch off and back to 640 x 480. Four runs on 2026-12-03, each with two original runs: all 8 original runs crashed at 0x543837 (reading +0x20 of a null pointer, from 0x5455a0 `Renderer_SetTexture` while drawing). Before the fix the rewrite crashed in the same place (2 of 2); with it, it played the 300 frames and saved in 3 of 3. The same resolution change without the switch matches the original (saves, drawing and calls).

### The original code: the texture upload

`Texture_Upload` (0x5435d0), the two loops over the image slots (+0xa0) as in the original, without a check for an empty slot:

```cpp
for (int32_t i = first, k = 0; i < n; ++i, ++k) {
    uint8_t* e = F<uint8_t*>(t, 0xa0 + i * 4);
    if (F<int32_t>(e, 8) != w || F<int32_t>(e, 0xc) != h) break;   // e may be null
    ...
}
for (int32_t j = 0; j < t[4]; ++j) {
    uint8_t* e = F<uint8_t*>(t, 0xa0 + j * 4);
    if (!e[0x20]) continue;                                         // e may be null
    ...
}
```

### Proof: a guest drops out at the start

`mpcheck.py tools/mp_host_play.txt tools/mp_client_play.txt 600 --client-mirror=<a second mirror> "--kill-client-on=mouse 3 at 243,427"`:
the guest's game is ended (Stop-Process, as a crash or a pulled cable) at the moment the host clicks Start. Runs on 2026-12-05:

| Host | Runs | Result |
|---|---|---|
| original, original guest | 8 | crashed in 8: 0x4374c4 (writing +4 of a missing player record) |
| original with only the fixed `NetMessage_ShowNext` (`--on=`), original guest | 8 | played on and saved in 8 |
| rewrite, rewrite guest | 6 | played on and saved in 6 |
| rewrite, original guest | 4 | played on and saved in 4 |

With the harness's heap guard (`--host-heapguard`: a pattern after each heap block, freed blocks held back and checked) the
original host freed the loading world in `App_SetScreen` (0x482ff4) in 3 of 3 runs and once wrote to it after the free (byte +0, the
world's running flag); with the fix the world is made once and never freed, and the guard reports nothing (14 runs). The box
"Player 'Guest' has left the game" still shows, after the loading. Fixing the missing record (0x4374c4) or the repeated switch
alone was tried and not enough: with the world kept, game frames ran inside the box before the game view existed (a crash at
0x439652, 6 of 6).

### The original code: the network notice

`NetMessage_ShowNext` (0x469b00) as in the original, which runs the box whenever it is called:

```cpp
if (g_6cd980) return;
uint8_t** q = F<uint8_t**>(s, 0x8f2c);
uint8_t* node = q[0];
g_6cd980 = 1;
if (node) {
    ...
    uint32_t r = Message_Show((const char*)(node + 0x20), F<int32_t>(node, 0x14), F<int32_t>(node, 0x10));
    ...
}
g_6cd980 = 0;
```

### Proof: the two network locks

`busy4.py`, four players, 2,000 frames, 2026-12-06, with `mpcheck --lockrace=500` (harness, test only): DirectPlay's
"new host" waits 100 ms before the game's callback sees it, and the main thread, when it holds 0x6d406c and asks for
0x6d4090, waits 500 ms first ("LOCKRACE" lines). That only widens the moment in which both meet. When a game stalls,
the harness logs the owner of both locks ("LOCKS").

| Games | Result |
|---|---|
| original on every PC, without the fix (4) | in all 4 the client that heard of the new host hung after the host left: the main thread owned 0x6d406c and waited, DirectPlay's thread owned 0x6d4090 and waited (lock count -6 on both); "player left" handled, "new host" never; `mpcheck` reported it STUCK |
| rewrite on every PC, before the fix (1) | the same |
| rewrite on every PC, with the fix (4) | no PC hung: every client handled "player left" and "new host"; the main thread never held 0x6d406c while asking for 0x6d4090, so the 500 ms wait never came. 3 in sync; one STUCK in "The route you've set up is not valid" after the harness's last Enter (the script's timing, above), its host change handled |

Without the forced wait it was seen once in 92 games (`out/mp_failures/busy4_splits3/00_orig_orig_orig_orig`). The
difftest `game_SmallCallbacksb456` checks that the callback's calls (locks and queue) come in the original's order.
Logs: `out/mp_failures/busy4_lockrace`.

### The original code: the two network locks

`Net_FinishReceived` (0x523010), for a "player left" message (kind 6), on the main thread:

```cpp
    if (F<int32_t>(m, 0x10) == 6) {
        EnterCriticalSection(0x6d406c);   // BUG: the command lock first ...
        ++g_6d4084;
        EnterCriticalSection(0x6d4090);   // ... then the player lock
        ++g_6d40a8;
        uint32_t* p = F<uint32_t*>(m, 8);
        if (--F<int32_t>(p, 0x4c) == 0) { /* unlink, free and return the player record */ }
        --g_6d40a8;
        LeaveCriticalSection(0x6d4090);
        --g_6d4084;
        LeaveCriticalSection(0x6d406c);
    }
```

The DirectPlay callback (0x523380), "new host" (0xffff000d), on DirectPlay's thread:

```cpp
    case 0xffff000d: {
        EnterCriticalSection(0x6d4090);                // the player lock first ...
        ++g_6d40a8;
        uint8_t* p = Net_FindById(F<int32_t>(msg, 4));
        F<int32_t>(p, 0x50) = 1;
        CmdQueue_Broadcast(4, 0, (int32_t)p);           // ... then the command lock 0x6d406c inside
        --g_6d40a8;
        LeaveCriticalSection(0x6d4090);
        ...
```

### Proof: a failed track preview

On The Great Race the first piece of a drag never failed by itself near the host's track (about 50 mouse drags from
track ends and 2,160 harness previews, original on both PCs, every check matched, 2026-12-10). So the failure was forced
on purpose: the harness action `probe <piece> <radius> <count> noterritory` does on the host what a press on that piece
and one mouse move do (`TrackTool_Update`: anchor, centre and corners, `TrackNet_ExtendTo` in preview mode) and then the
release's undo, towards 8 points around it (and 8 at half the distance), for every piece; during that one frame, on the
host only, the host's company may build in no territory (its 25 rights, company +0x1d9f, put back in the same frame).
Nothing else differs between the PCs. `mpcheck --host=<h> --client=<c>`, the host script laying three lines from its
station first (`out/mp_failures/preview_20261210/host9.txt`), 7,000 frames:

| Host (drags) / guest | Runs | Real pieces gone | Result |
|---|---|---|---|
| original / original | 4 | 19 each | track, companies and map checks differ on 1900-6-15; the host crashes at 0x48e68e (+0x216 of a deleted piece) |
| original / rewrite | 3 | 19 each | the same |
| rewrite / rewrite | 5 | 0 | in sync (45-47 checks) |
| rewrite / original | 4 | 0 | in sync |

The last four (one original / original, two rewrite / rewrite, one rewrite / original) ran on the build that was
committed. On it the difftests pass (864; `game_TrackNetBuildLine` leaves out the original's delete of a placed piece
in a preview and fails if the rewrite asks for one) and the 47 checks of the standard suite match (two frame
comparisons were too noisy between the original's own runs once, `messingbeforeai.gmc 3000` and the merger check;
both matched when run again). Without the forced territory the rewrite's previews are unchanged: the fix only skips the delete of a placed piece in
a preview. Logs: `out/mp_failures/preview_20261210` (`b<n>_<host>_<guest>`; "PROBE" lines: each point, and each piece
that went, with its +0x216).

### The original code: a failed track preview

`TrackNet_BuildLine` (0x49d380), the exits for a failed piece; for the run's first piece `esi` is the piece the run
starts from, in a preview (mode 0) as in a build:

```cpp
noTerritory:
    ebx = fr.i(0x10);
    if (F<uint16_t>(BlTrack(net, esi), 0x22e) == company) BlVirt2(net, esi);  // BUG: in a preview, real track
    goto leave;
shapeFailed:
    ebx = fr.i(0x10);
    BlVirt2(net, esi);                                                        // the same
    goto leave;
special:
    ebx = fr.i(0x10);
    BlVirt2(net, esi);                                                        // the same
    Tracks_ApplyPendingKinds(net);
    goto leave;
```

The press in the track tool's event handler makes the piece under the mouse the anchor:

```cpp
    uint8_t* p = (uint8_t*)Collection_Get(g_tracks, 0, F<uint32_t>(t, 0x78));  // the highlighted piece
    F<int32_t>(netNow(), 0x118) = 1;                                          // a drag
    F<uint32_t>(netNow(), 0x125) = F<uint32_t>(p, 0x202);                     // anchor = that real piece
```

### Proof: a map chosen after the players joined

`mpcheck --players=3 --harness=lobbyready=1`, 2026-12-10: the host waits for both guests in the lobby of the default
map, then chooses East Coast, USA (its map list, the fourth row, Done) and starts; every PC puts its own "accept" light
back on after the map change (harness `lobbyready`). The host logs the picks before the start (`text 6cec7c.87`).
Script: `out/mp_failures/lobbymap_20261210/host3p3.txt`.

| Host / guests | Games | Picks | Result |
|---|---|---|---|
| original / original | 3 | slots 0, 2, 3 | the second guest never got a slot; its leave box crashed it at 0x439652 |
| rewrite / original | 3 | slots 0, 1, 2 | all three started, in sync |
| rewrite / rewrite | 3 | slots 0, 1, 2 | all three started, in sync |

With the map chosen before the guests joined, the three original PCs started (picks 0, 1, 2). East Coast's slot 3 is
not in use (world +0x69d8, 9 bytes per slot: slot 3's in-use flags +2 / +3 clear). Logs:
`out/mp_failures/lobbymap_20261210`.

### The original code: a map chosen after the players joined

`MpDialog_HandleEvent` (0x4f03f0), Done in the map list:

```cpp
        case 0xe2b:
            if (cfg()[0x10]) {
                g_6226d4 = 0;
                g_6ce9bc = 0;
                Window_SetMode1(d, 0, 0);
                MpScenarioPanel_Update(d, 0, (const char*)cfg() + 0x11, (const char*)cfg() + 0x44, 1);  // the new map's rows
                g_6226d4 = 1;                                    // BUG: the players' slot picks stay the old map's
                Session_StartWorkerMode(5);
            }
```

`World_SetupPlayers` (0x437220), on the host at the start:

```cpp
    for (int32_t k = 0; k < 0x10; ++k) {
        uint8_t* slot = w + 0x69da + k * 9;
        if (!slot[0] && !slot[1]) continue;                  // a slot the scenario does not use: skipped
        ...
        if (k && human && g_session && g_6d40dc) {
            int32_t ok = Net_SendSlot(k, nextSlot++);         // so a player picked into it gets none
```

### Proof: the stock name of an AI company

East Coast, USA, two players, `mpcheck --harness=lobbyready=1`, 2026-12-10: the host's player opens the founding dialog,
cancels it, opens it again and founds (`out/mp_failures/ainame_20261210/hostH.txt`); the guest's player founds nothing
at first. The AI founds company 4 in 1835. Both PCs log every company's name on 1836-1-1 (`hex 62be10 <i> 64`). Then the
guest's player founds a company named "Gateway Eastern" with logo 7: the request the founding dialog sends (0x19, sent
with the harness's `call` of `Net_SendToHost` 0x407870, `clientH.txt`).

| Host / guest | Games | AI company 4 (host / guest) | Result |
|---|---|---|---|
| original / original | 3 | Great River / Gateway Eastern | the host founded the guest's company, the guest refused it: companies check on 1836-1-8 (2), the guest crashed at 0x423eb0 (1) |
| original / rewrite | 1 | Great River / Gateway Eastern | the guest crashed (the original host's dialog still advanced the counter) |
| rewrite / rewrite | 3 | Gateway Eastern / Gateway Eastern | the name is taken on both: refused on both, in sync to 1836-6 |
| rewrite / original | 2 | Gateway Eastern / Gateway Eastern | the same |

With the original on both PCs and only the dialog (no request of the harness), the names parted the same way: "Great
River" / "Carolina Southern" when the guest's player had opened the dialog once (441 checks in sync: no check reads
names). Logs: `out/mp_failures/ainame_20261210`.

### The original code: the stock name of an AI company

`Player_FoundCompanyDialog` (0x47d080), on the PC of the player who opens it:

```cpp
    int32_t count = F<int32_t>(g_world, 0x41);
    int32_t pick = (Obj_Get25(g_world) * 0x11 + count) % 0x28;
    StrCopyN((char*)rt3::Data(0x6cebd8), GetString(((const int32_t*)rt3::Data(0x5f2c58))[pick]), 0x32);
    ++F<int32_t>(g_world, 0x41);                         // BUG: the world's counter, advanced on this PC only
```

`Company_Init` (0x428420), on every PC, for a company without a name:

```cpp
        int32_t n = F<int32_t>(g_world, 0x41) % 0x28;
        StrCopyN((char*)c + 4, GetString(*(int32_t*)rt3::Data(0x5f2c58 + n * 4)), 0x32);
        ++F<int32_t>(g_world, 0x41);
```

## Fixed

| What | Fix |
|---|---|
| With the game's data in our own memory (the normal game), a host refusing a joining player (a name already in the game, or a closed game) crashed: `Net_HandleMessage` (0x523380, the DirectPlay callback, "indicate connect") gave DirectPlay the refusal's reply by the exe's address 0x6d40d8, whose page is locked then, and DirectPlay's copy of it faulted (in msvcrt.dll, on DirectPlay's thread). Seen 2026-12-11 in a game started as the Railty3 launcher starts it (`mpcheck --railty3`: both PCs have the same name, so the guest's is refused once). | The reply is our copy's address (`rt3::Data(0x6d40d8)`, the exe's own when our memory is off). Then the same game: 4 of 4 in sync (rewrite host, the guest the rewrite in 3, the original in 1) |
| `docs/coverage.md` of 2026-12-05 (commits 2961d48, e7ce0c5) listed 5 functions as difftest-only that had run in a game check (`Lobby_DrawSlotCb`, `ScenarioPanel_Update`, `ScenarioList_Fill`, `Font_HitTest`, `EditBox_HitTest`), and said the earlier report had counted the difftest file as a game run. That was wrong: a new run of `actions_menus.txt` had been saved as `out/coverage_runs/menus2.txt`, over the coverage of `actions_menus2.txt`, which runs them. | `actions_menus2.txt` run again (all match) and its coverage kept as `menus2.txt`, the other run as `menus_campaign.txt`; `actions_menus2.txt` is now in the standard suite |
| The generic leaf test (`leaves_all`) failed on one build (2026-12-05): `Collection_Link` case 2 was "invalid" for the rewrite only, at an address of random bits (0x83126f78); on other builds of the same code it passed, or the test crashed in `hook::Find` reading a list pointer that held text ("cket"). Not the function: with only that leaf run, case 2 matched. The originals, fed random data, write through random indexes anywhere in the process, and the rewrites do the same on the same input. A diagnosis run that write-protected the test DLL's own data listed such writes by the originals of `Map_SetCoarseByte`, `Grid_SetByte1661`, `Table9_Prune`, `Model_SetOpacity` and others into it. That data is about 134 MB (mostly the difftests' objects) right above the test buffers, and it holds the hook table: an overwritten entry sent a later leaf to random bits. Which address is hit depends on the build's layout. | `leaves_all` write-protects the test DLL's own data for the whole run: a write to it during a call is put back after the call (not compared), and the test's own state that changes during a call lives in a section of its own (`.lfinf`). 1,203 of 1,203 leaves match; 41,468 pages written during calls were put back. Writes into the process heap are still possible (none seen to matter). `RT3RE_LEAF=<name>` runs one leaf with every case in the log |
| **The rewrite refused the game's own heightmaps.** `Tga_IsPlain` (0x5411c0), the editor's test whether a picked image is an uncompressed true-colour TGA, tested header byte 0x11 (the descriptor) where the original tests byte 1 (the colour-map type): the original reads `[ESP + 0x15]` while the 0x10 bytes of call arguments are still pushed. `Data\GrayscaleMaps\Spain.TGA` has descriptor 0x08, so the editor's "from a heightmap" said "The selected image is not useable" in the rewrite only. Its difftest only gave paths that do not exist. Found by the new check `editor.gmp 600 --menu --do=@tools/actions_heightmap.txt` (2026-12-03). | The rewrite tests byte 1 like the original; the check matches (saves and drawing) |
| **Desync of three-player games: the rewrite rounded a train's speed differently.** In multiplayer, `Train_Run` (0x4b0310) rounds the train's speed (+0xcc) down to 0.01 every step: the original multiplies it by 100 on the FPU stack and truncates that product (`__ftol`, 0x4b0f5d). The rewrite passed the product to a helper that takes a float, so it was rounded first: 379.99999 became 380 instead of 379, and that PC's train ran 0.01 faster. It only shows when the speed lands just under a hundredth, so it came and went with the timing of the players' actions. An original host with a rewritten client and an original second client (`busy3.py`) desynced in the trains checksum (0x46e250) on 1900-7-1. | `Train_Run` now does what the original does (`FLD` speed, `FMUL` 100.0, `__ftol`, then `FILD` / `FDIV` 100.0 back into +0xcc), in inline assembly. This is a mistake of the rewrite, not of the game: no `BUGFIX`. No difftest covers it (it is a multiplayer-only step in the middle of `Train_Run`); the proof is the real games in "Proof: the train speed in three-player games" |
| A false "Out of Sync": the cargo checksum of the weekly check counted the station of a building preview on the PC with the building tool open (a quirk of the original, see "Bugs of the original game"). The check is off in the released game; the harness switched it on. Two of the busy Richmond games desynced so. | In a multiplayer run the harness leaves the cargo checksum out on a PC that has a building preview at that moment (the other checksums, and the cargo on the other PCs, go on); `mpcheck --previewcheck` keeps the game's behaviour. The checksum then comes from the rewrite's `Net_BuildCargoPacket` on both sides (it has a difftest), so the coverage of a multiplayer run no longer shows the original's. Proof: see "Proof: the building preview" |
| `mpcheck` reported the game's sync pause ("Out of Sync") only when the game was over, so the box stayed on the screen for minutes. | The run ends at the pause (looked for every 2 seconds) and names the first check that differed. `--play-on-desync` plays on, for games that must desync. Three real games: one that must desync stopped (93 s); with the option it played all 20,000 frames on both PCs and still counted as a desync; one in sync still passed |
| **The weekly check, which only the harness turns on, overwrote the game's memory** when a client was about a year or more behind: the host's checks filled a list of 512 entries without a size check (`Table9_Append`). The client then crashed. With the original on both PCs, 400 days behind, a write watchpoint saw the game's own 0x468c3f and 0x468bc2 overwrite the record's message table pointer, and the client crashed on the last value written when the host left. Six games with the table fix (600 days) crashed after the host had gone. Three long games nobody plays in crashed in 1914, each in another place. | The harness holds the checks that do not fit, in order, and hands them over when there is room; none is skipped. `CHECKLIST OVERFLOW` fails a run of `mpcheck`. No crash since: 2 of 2 games at 400 days in a first test, the 14 above, and 3 of 3 long games (to 1947). In the long ones the overwritten memory was not watched, so there the cause is shown only by the games before and after. The game's code is as in the original |
| **`mpcheck` said "IN SYNC" for a game in the sync pause.** The harness did not log checks while a dialog was open, but a network game plays on there. An original/original game 600 days behind had really desynced. Earlier multiplayer passes could have missed a desync this way. | The harness logs the checks inside dialogs too, and the sync pause itself (`SYNCPAUSE`), which fails the run as a desync |
| `mpcheck` reported crashes as STALLED when the last game closed before its next look at the logs. A 400-day control game with the original on both PCs was first taken for a stall this way. | It reads the rest of every log after the games have closed. Seven kept logs that end in a crash, replayed through `mpcheck` with the crash left for that last read: all 7 are reported as crashes, and as STALLED without the last read. Three games that passed still pass |
| **`build.bat test` returned 0 when tests failed, and even when they did not compile.** It starts itself again through `tools/runlock.py`, and then had a bare `exit /b` in the same block, which returned 0 (shown with a command that returns 3, and with a build that must fail). This hid six failures of one difftest. | The exit code is passed on in a line of its own. The same failing build now returns 1 |
| **The game's clock was negative in every check, and different in every run.** The game stored the start of its clock (0x6d3d14) from the real clock before the harness put its own in place, so `ClockMs` (0x51d890) was minus the time the PC had been on: three runs of the original gave -558964547, -558986813 and -559008813 ms, each with a start 2.7 to 2.8 s after its launch. A text box (0x55bfd0) closes when a time stamp (0xd973e8, normally 0) is later than its own start, so each closed at once, before any typing. The original and the rewrite did the same, so the checks matched. (In a normal game the clock starts at 0, so this does not happen to players.) | The harness moves the start, so the clock goes on from 60 s. All 26 save-game checks were run again: 24 matched at once; the other two, `messingbeforeai.gmc` and `actions_company.txt`, have rows of their own below |
| The scripts' `type` never typed anything: the game makes characters from key presses (WM_KEYDOWN), and `type` sent WM_CHAR. With the clock above, the city search of `actions_commands.txt` searched for its own cursor (`|`), and the harness's watchdog pressed Enter, by the real clock. | `type` presses keys, and scripts can act in text boxes (the harness wraps their event fetch, 0x55c163, too). Typing "bos" finds Boston, "zzq" gives "There is no city with a name that begins with 'zzq'", and a game is saved by name: read in the log of the original. For the rewrite, the check compares with the original and matches, but it leaves out the frames drawn inside dialogs. A run in which the watchdog acts now fails |
| In a parallel `simsuite` run, `messingbeforeai.gmc` failed: the rewrite's game ended in frame 2679 without a crash. `simcheck` waited until no game with the exe's name ran, so for the other checks' games too, and at its time limit closed every game with that name. Shown on purpose: a short check with a 40 s limit ended another check's long run in frame 2537, with its own game long over. (`mpcheck` waited by name too; `find_crash.py` closed games by name, and ran in the real game folder.) | All three go by the mirror's folder, and `find_crash.py` uses the mirror. The same test: the short check ends after 31 s, the long run plays all its frames. `messingbeforeai.gmc` matches |
| When an original run failed, `simcheck` still marked its trace as current and never deleted the old one, so a later run could compare with old results. No wrong result is known to come from this. | The trace is deleted before each run, and marked only after a good one |
| `actions_company.txt` differed in four 4-byte writes (#297441, #304391, #305541 and #310516). They are heap pointers written on their own, for which the two originals happened to have the same address: of the writes in the same places, the originals differ in 629 of 630, 98 of 100, 98 of 100 and 77 of 78, and all are addresses. `HeapPointers` in `simcheck.py` only knew pointers inside longer records. | It also knows such places (the sizes of the four writes before and after; at least 20 writes, 90% of them different between the originals; addresses in all three runs). In that run there are 8 such places with 1371 writes. Errors made on purpose: none of the 125673 equal 4-byte writes, each changed in five ways, and none of the 1371 pointers, each replaced by six values that are no address, got past it. (Another valid address would, as it does between two runs of the original.) The check matched four times more |
| `rt3re.exe -c <address>` could not join a game ("Connection to Server Failed"). It put every argument in quotes, and the game (`Cmdline_Parse`, 0x481d00) takes the quotes after `-c` for a part of the address. The menus do not use `-c`, so the LAN checks did not show it. The names of `mpcheck --lobby=gamespy` were ignored too: the game reads a name only after a space or a quote (`-n name`, not `-nname`). | `rt3re.exe` only quotes arguments that need it: joining works. `mpcheck` gives the name as an argument of its own |
| With the CPU kept busy (7 processes), 8 of 16 runs of the two-player game failed, the original on both PCs among them: the client's world stood still while the host played on (often from the box "Do you wish to keep playing the current game?"), or the host's track or route was wrong. Not the game: in the three failures with the stall log, the client ran at speed 3 and its time was exactly the host's last known time, so it waited for the host, as it must. The harness counted the frames of that wait: they used up the client's frame limit, it saved and left, and the script went on without the game. | The harness no longer counts frames in which a running world only waits for the other PC (a world that never moves again still runs into mpcheck's timeout). With the same load, 16 of 16 runs pass (four of each pairing, 360 weekly checks, no mismatch), one of them with a late start of the world (+6) |
| Two runs of the two-player game stalled (an original and a rewrite host): the track came out with 14 pieces instead of 19, and the train's route was not valid. The script counted frames, but the world only starts when both PCs are ready: at frame +9 and +13 instead of +2 or +3. The first station was then placed 6 to 10 world steps earlier, and the track from it was another one. The random state and the world were the same at the start of every run. | The script waits for 23 January 1900 (`waitdate`) before it founds the company. All 16 runs since built 19 pieces (12 of them with a busy CPU; their world started at +1 to +3, so a late start has not been seen again) |
| In parallel `simsuite` runs, four checks of `mature.gmc` (`calls`, `company`, `calls2`, `commands`) differed in one 473-byte write each, and matched when run alone. For `calls` (#362403) and `company` (#363449), whose traces were kept, only the first four bytes of a train record differ: the address of its orders, which the game saves as it is. It differs between the two original runs in 76 of 78 trains. When both originals happen to get the same address for a train, the check took the rewrite's own address for a difference. The traces of `calls2` (#363345) and `commands` (#894322) are gone, and so are those of an older one-write difference in `actions_tour.txt` (#362404): probably the same, not proven. | `simcheck` leaves out a difference only in a field that is an address in all three runs, and that differs between the two originals in at least 90% of the records of that size where it is set. It passes both kept failures, and still finds 12 of 12 errors made on purpose |
| After loading a developer map back (`actions_loadback.txt`), 1 to 12 save writes differed in some runs. Not the rewrite: `Map_UpdateBlockMask` reads past the end of the map (see above). | `simcheck` leaves out those bits: 4 of 4 runs match, and the check is in the standard suite |
| `actions_calls2.txt` faulted now and then, reading 0x0EAC4E74, or gave another result. The script passed the `FILE*` of `NameTable_OpenFile` (0x62a7b8) to `StreamSize` (0x530c10), which takes a stream number: 0x62a7b8 * 36 + 0xccb894 = 0x0EAC4E74. The game does not call it like that. | The script uses stream 0: 7 of 7 runs match |
| `actions_commands.txt` went on with another game, which depended on the mirror (356162 or 919133 save writes). Its F8 (0x441ac0) was taken for the quick load, but opens the load dialog (the quick load is Shift+F8, 0x441af0), where Enter took the file shown: one an earlier run had left, or the user's own `Autosave`. F7 (0x4408b0) is the save dialog, and only tested an empty name. | Every run starts with the game folder's quick saves and autosaves (`reset_saves` in `tools/stockgame.py`). The script saves by name (F7), opens the load dialog and closes it (F8), and quick saves and quick loads. The comments of the four functions are corrected |
| `MpDialog_Construct` (0x4efe80) gave a multiplayer player without a saved name a fixed name from the exe's header, instead of the PC's name. The exe the rewrite was checked against had been patched that way for online play; a retail RT3.exe takes the PC's name. The checks could not see it, as they compared with the same patched exe. | The rewrite takes the PC's name. The tests and tools now use the 1.06 bytes at every place such patches changed (`tools/pe.py`, `ORIGINAL`; each is the same in a retail RT3.exe). Another of those patches had cut off the first letter of the internet lobby's `USRIP` command |
| The difftest `ui_LedgerInit` failed now and then (3 of 30 runs). It tested years below 1000, for which the original shows stack leftovers as the last digits; every difference was in the last of the four. The game's only caller shows the last year, which has four digits. | The test uses four-digit years: 100 of 100 runs pass |
| The test runs announced their LAN games to the local network (`Net_BroadcastGame`, UDP port 1234, with the PC's address), as the game does. | The harness sends everything the game's own sockets send to another address to this PC |
| (Not a bug of the original:) "a proxy fight request (0x4a) crashes the original host". The script had sent it to every PC, with a made-up peer id. Sent to the host only, as `ProxyFight_Start` does, the whole sequence works (original on both PCs, 3 of 3 runs, in sync). | `mp_client_play.txt` sends it that way |
| The whois command was never tested: the script's text cannot hold the space it needs, so the game ignored it. | sent as bytes |
| `Terrain_Rec` (0x534f40) returned without the original's EDX (the record base), which callers in the exe go on using. | naked, as the original |
| `Render_FogEnabled` (0x532370) zero-extended its byte; the original sets only AL. | naked, as the original |
| Loading a developer map back gave different terrain point heights (about 4700 save writes). The terrain's point query (`Map_TreeSpot`, 0x4538c0) leaves the position unwritten for a hidden tree spot; the original `Grid_AddPoint` (0x56b580) keeps the position in its x / z argument slots and so takes the integer arguments' bits as floats, while the rewrite read uninitialized locals. | `Grid_AddPoint` starts from those bits |
| `Map_Contains` (0x414bd0) took a point on the map's last row / column (x = w - 1) as inside; the original's bound is `x < w - 1` (`test ah, 5` / `jp`, confirmed by the byte match). Found by phase 2. | the original's bounds |
| `Building_MoveTo` (0x40eba0) kept a pinned height while the pin's height was within half a unit of the `level` argument; the original compares it with the new height. Found by phase 2. | compares with the new height |
| After a new build, simcheck could report 1-2 differing save writes (heap pointers) because it reused the original runs' traces cached by an older build, whose heap layout differs. | the cache key includes the DLL's size and time |
| `Train_AutoName` (0x426f20) was named for trains; it names a company (calling it on a train wrecks the train's orders). | renamed `Company_AutoName` |

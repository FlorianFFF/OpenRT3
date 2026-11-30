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
| `Grid_RefreshPoints` (0x56b770): a hidden tree spot (`Map_TreeSpot` returns 0 without a position) gets the previous point's position, from two frame slots (+0x30 / +0x2c). The rewrite keeps them for the whole call, as the original does. Before the first point sets them they are a stack leftover; there the rewrite happens to give the same heights in every check, while starting from 0 differs in normal play (`mature.gmc 300`, 116 writes from #305). | matches in every check, but by luck before the first point | open: find what the leftover is in the original |

## Problems in the checks

| What | Seen in | Status |
|---|---|---|
| Random desyncs. (1) The original as host and the rewrite as client, 1 mismatch in 3 weekly checks; later runs were in sync. (2) **The original on both PCs**, once (2026-11-30): the companies checksum (0x46dbd0) on 1900-4-15, so this one is not the rewrite's. 16 requests of `mp_client_play.txt` went to every PC; the game sends 14 of them to the host only, and no sender was found for the other two (0x1f, 0x7b). Their handlers relay without asking whether they run on the host, so the client relayed each a second time, with its own time stamp. They go to the host now. A likely cause, not a proven one: the logs of both runs are gone. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | open: cause not proven. Failed runs now keep both logs (`out/mp_failures/`), with the company values behind that checksum (the harness's "Y" lines) |
| Once, the client's Join click had no effect, so the host waited for a second player until the timeout. The lobby drops clicks while its session worker runs, and one event when its refresh is due; the lobby's events were not logged in that run, so this is not proven to be the cause. The scripts now wait (`waitlobby`) before every Host, Join and Start click, and every run logs the events. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | watch for it |
| `actions_company.txt` differed once in the drawing of frame 1 and matched in the next four runs. In one `simsuite --jobs=4` run `scenario2.gmc 3000` drew 464 frames differently (from frame 2637) and the two original runs of `ai_owned_lol.gmc 3000` gave different numbers of save writes (356457 / 356289); both matched when run alone. | `simcheck mature.gmc 400`, `simsuite --jobs=4` | open: the cause is not known. Failed runs now keep their traces and logs (`out/sim_failures/`) |
| Two requests tried in `tools/mp_client_play.txt` (original host, rewrite client): message 0x11 (the host's lobby record back as message 2) in a running game leaves the client in a modal dialog Enter does not close. The game sends 0x11 in the lobby, and there it is tested (`mp_client_ban.txt`). And a company colour request 0x63 with company 0's colour (`m62be10.0@37`) desynced one weekly check: the host refuses it with an empty 0x64, and `NetMsg_CompanyColour` then restores the client's colour from 0x622094, which the scripted call (bypassing the colour window) had left at -1 (found by an outside review). The script now asks for a colour no company has, after raising the busy count 0x6d10a0 as the window does; rename and colour then match on both PCs, both ways round. Both left out. | `tools/mpcheck.py mp_host_play.txt mp_client_play.txt 3000` | open: find what message 2 opens in a running game; pass the full colour dword |
| `StreamWrite` (0x531030) and `Collection_Save` (0x517d90) can never run as the original in a game check: the harness always installs the rewrite's two (`src/harness.cpp`, to trace the save writes), in the original's runs too. They have difftests. | coverage | by design; counted as "not run in a game" |
| `Rules_DrawCountCb` (0x4dc0d0) draws only in the train rename prompt (`Train_PromptRename`, 0x4dc540), which needs the train-naming option (+0x273 of 0x6cec74) on; no action sets it. | coverage | open |
| The internet lobby runs against a local stand-in (`tools/gsserver.py`). Ten of the 12 GameSpy callbacks have run as the rewrite in a game. The other two: `PeerCb_TeamKey` cannot run, as the SDK calls it for each team and `PeerCb_Count` (as in the original) says there are none. The empty callback for cross pings (0x469060) needs a staging room: none was seen in the kept server log of hosting and joining, but that the game never enters one is not proven. `MpScenarioList_Fill` has not run either. `AppFrameCb` (0x4840d0) is replaced by the harness in scripted multiplayer runs. | coverage | open |
| `EffectGroup_Rocket` / `EffectGroup_Fireworks` take their flags in EAX, which the harness's `call` cannot set. | coverage | open: needs a harness option |
| `MapEditor_FillPaint` / `Map_FloodFill`: the map editor window's fill shape (+0x8c = 1) is not reached by the editor scripts. | coverage | open: find the button that sets it |
| The train list filter callbacks (`TrainList_FilterCb`, `TrainList_AgeFilterCb`) fault when called with the train list open: they belong to another dialog (children 0x2759 / 0x275a). Same fault in the original. | `tools/actions_windows.txt` (calls removed) | open: find their dialog |

## Bugs of the original game

| What | Effect | Status |
|---|---|---|
| `Map_UpdateBlockMask` (0x454d70) clamps the far edge of its block only when the near edge is already past it. In the map's last row it reads the row past the end of the two bit grids (+0x2139 / +0x213d), whatever follows them in memory. | bits 0x0c of the flags of the tree cells at that edge vary from run to run, in the original as well (they are saved with the map) | kept as in the original. The rewrite marks the cells that read past the end, and simcheck leaves out those two bits only. Proof, over every byte of every tree block: `actions_loadback.txt` in 12 game runs (8 of them the original): the 89 marked blocks, and no others, vary (350 of their 356 marked cells, only in bits 0x0c), all 89 of them in the original alone; `actions_commands.txt` in 9 game runs, on a save left by an earlier run: the same for 6 blocks and 12 cells |
| A train order request (multiplayer message 0x41, as the train window sends it) whose stop names station 0: `NetMsg_InsertOrder` inserts it on every PC and the game then reads through a null station record (address 4). The game's own window never sends station 0, but a faulty or hostile client could crash every PC this way. | the original host crashes (seen in `tools/mpcheck.py` with the original on both PCs) | kept as in the original; the two-player script uses station 1 |

## Fixed on purpose (the rewrite differs from the original)

Bugs of the original game that break play, fixed in the rewrite. Here the rewrite does not behave like the original,
deliberately. Each one is proven in repeated real runs (the game's own buttons, nothing written into its memory), and
the original code is kept below.

| What | Fix |
|---|---|
| **Save transfer to a player who does not have the save** (the host loads a saved game and ticks "Transfer save game to all players"). The client looks the save up by name, does not find it, and keeps its own map. The failed lookup also leaves the folder of saves selected. The whole file then arrives in *Saved Games*, but the client starts its own map from that folder: "File error opening 'saved games\\Chicago to New York.gmp'". A client that joins after the host loaded the save is refused ("you do not have the required map"). The transfer only works when the client already has a file with that name that its save list shows: it is then replaced. | A client takes a saved game (`.gmt`) that its save list does not have as found, under the host's title (`NetMsg_ScenarioInfo`). The lobby shows only its title until the file is there (`MpScenarioPanel_Update`). If the host starts without the transfer, the client gets the game's own refusal (`NetMsg_GameStarted`). `HostSave_Missing` (not in the original) is the test; it is never true on the host, or for a save the client has, so those follow the original code. |
| **Crash when the chat server drops a player in the internet lobby.** The lobby's refresh, once a second, first refills the list of players (`Lobby_RefreshPlayers`). With none left, that restarts the session: the old one and its locks are deleted, and a worker connects again. The same refresh then fills the list of games (`GameList_Fill`) from the new session. As that one is not online yet, `Lobby_FreshList` takes the LAN way (`Net_ResetOutgoing`) and enters the deleted lock 0x6d4048. | The refresh leaves the list of games for the next time when the worker has just been started (`MpDialog_HandleEvent`). The player is connected again by itself. |
| **Crash when a player changes its name in the internet lobby.** The session worker (mode 6) changes the nick with a blocking call, which runs the GameSpy peer until the server answers. The main loop runs the same peer every frame at the same time (`Session_Update`). The peer is not safe for two threads. | The main loop leaves the peer alone while the worker changes the name (`Session_Update`). |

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

## Fixed

| What | Fix |
|---|---|
| With the CPU kept busy (7 processes), 8 of 16 runs of the two-player game failed, the original on both PCs among them: the client's world stood still while the host played on (often from the box "Do you wish to keep playing the current game?"), or the host's track or route was wrong. Not the game: in the three failures with the stall log, the client ran at speed 3 and its time was exactly the host's last known time, so it waited for the host, as it must. The harness counted the frames of that wait: they used up the client's frame limit, it saved and left, and the script went on without the game. | The harness no longer counts frames in which a running world only waits for the other PC (a world that never moves again still runs into mpcheck's timeout). With the same load, 16 of 16 runs pass (four of each pairing, 360 weekly checks, no mismatch), one of them with a late start of the world (+6) |
| Two runs of the two-player game stalled (an original and a rewrite host): the track came out with 14 pieces instead of 19, and the train's route was not valid. The script counted frames, but the world only starts when both PCs are ready: at frame +9 and +13 instead of +2 or +3. The first station was then placed 6 to 10 world steps earlier, and the track from it was another one. The random state and the world were the same at the start of every run. | The script waits for 23 January 1900 (`waitdate`) before it founds the company. All 16 runs since built 19 pieces (12 of them with a busy CPU; their world started at +1 to +3, so a late start has not been seen again) |
| In parallel `simsuite` runs, four checks of `mature.gmc` (`calls`, `company`, `calls2`, `commands`) differed in one 473-byte write each, and matched when run alone. For `calls` (#362403) and `company` (#363449), whose traces were kept, only the first four bytes of a train record differ: the address of its orders, which the game saves as it is. It differs between the two original runs in 76 of 78 trains. When both originals happen to get the same address for a train, the check took the rewrite's own address for a difference. The traces of `calls2` (#363345) and `commands` (#894322) are gone, and so are those of an older one-write difference in `actions_tour.txt` (#362404): probably the same, not proven. | `simcheck` leaves out a difference only in a field that is an address in all three runs, and that differs between the two originals in at least 90% of the records of that size where it is set. It passes both kept failures, and still finds 12 of 12 errors made on purpose |
| After loading a developer map back (`actions_loadback.txt`), 1 to 12 save writes differed in some runs. Not the rewrite: `Map_UpdateBlockMask` reads past the end of the map (see above). | `simcheck` leaves out those bits: 4 of 4 runs match, and the check is in the standard suite |
| `actions_calls2.txt` faulted now and then, reading 0x0EAC4E74, or gave another result. The script passed the `FILE*` of `NameTable_OpenFile` (0x62a7b8) to `StreamSize` (0x530c10), which takes a stream number: 0x62a7b8 * 36 + 0xccb894 = 0x0EAC4E74. The game does not call it like that. | The script uses stream 0: 7 of 7 runs match |
| `actions_commands.txt` loaded a quick save that an earlier run had left in the mirror, and so went on with another game: it quick loaded before it quick saved, and the mirrors each kept their own. Its result depended on the mirror (356162 or 919133 save writes). | It quick saves first, and every run starts with the game folder's quick saves and autosaves (`reset_saves` in `tools/stockgame.py`): two mirrors now give the same 919133 writes |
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

"""Multiplayer check: a host and a client on this machine (127.0.0.1).

Both run in the test mirror (tools/stockgame.py) under the harness
(src/harness.cpp, "mp=1"): the host starts with -h, the client joins with
-c 127.0.0.1, each plays its own action script (the lobby is driven by
mouse and keys) and, once the game runs, saves after N frames and exits.

    python tools/mpcheck.py <host.txt> <client.txt> [frames] [--host=orig|rewrite] [--client=orig|rewrite]
                            [--client-delay=<seconds>] [--timeout=<seconds>] [--off=Name,...] [--offfile=<file>] [--quit]
                            [--client-nomaps]

--client-nomaps runs the client from a second mirror without scenarios. The
game does not send a missing scenario: the client joins and is then refused
("you do not have the required map"), so no game starts. (The transfer
messages belong to a host loading a saved game with "Transfer save game to
all players"; scripting that flow is still open.) The game in that mirror is
a program of its own to Windows Firewall: it must be allowed to accept
connections, as the one in the main mirror is, or the client cannot join.

tools/mp_host.txt / mp_client.txt only start a game; tools/mp_host_play.txt /
mp_client_play.txt also play it (companies, stations, track, a train).

orig keeps every function original, rewrite installs every replacement.
Coverage (which originals ran) is written next to each save
(mp_<role>.gmc.coverage in the game folder, for tools/coverage.py). With
the original as host and the rewrite as client, the game's own lockstep
checks compare the two simulations as they run.
"""
import atexit
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import stockgame
from runlock import shared_run
from simcheck import names, parse_actions

ROOT = Path(__file__).resolve().parents[1]
GAME = stockgame.MIRROR


def roles():
    """The players: host, client and, with --players=3 / 4, client2 / client3. Each
    of those runs in a mirror of its own (%TEMP%/rt3_stock_2 / _3) with a port of its
    own, plays --client2=orig|rewrite (default: as the client) and the client's
    script (or --client2-script=<file>) under the name Guest2 / Guest3."""
    n = next((int(a[10:]) for a in sys.argv if a.startswith("--players=")), 2)
    return ["host", "client"] + [f"client{k}" for k in range(2, n)]


def game_of(role):
    """The folder a role runs in: --client-nomaps puts the client in the mirror
    without scenarios (tools/stockgame.py), so the host sends it the map."""
    # --client-mirror=<folder>: the client in another full mirror (e.g. a simsuite worker's
    # %TEMP%\rt3_stock_1), so a file the host sends does not land in the folder it reads from.
    if role not in ("host", "client"):
        return Path(tempfile.gettempdir()) / f"rt3_stock_{role[6:]}"
    own = next((Path(a[16:]) for a in sys.argv if a.startswith("--client-mirror=")), None)
    if role == "client" and own:
        return own
    return stockgame.MIRROR_NOMAPS if role == "client" and "--client-nomaps" in sys.argv else GAME


def close_games():
    """Closes the games of the players' mirrors only (by path): never the user's own game."""
    for mirror in {game_of(r) for r in roles()}:
        stockgame.close_games(mirror)


def launch(role, side, script, frames, timeout):
    GAME = game_of(role)
    ini = GAME / f"mp_{role}.ini"
    on = side == "rewrite"
    # --off=Name,...: keep these original on the rewrite side (bisecting a difference)
    off = {n for a in sys.argv if a.startswith("--off=") for n in a[6:].split(",")}
    off |= {n for a in sys.argv if a.startswith("--offfile=") for n in Path(a[10:]).read_text().split(",") if n}
    # --on=Name,...: on an original side, only these rewrites (their calls of other functions go to
    # the original code), e.g. one fixed function in an otherwise original game
    only = {n for a in sys.argv if a.startswith("--on=") for n in a[5:].split(",")}
    ini.write_text("[replace]\n" + ("" if on else "default=0\n") +
                   "".join(f"{n}={1 if (on and n not in off) or (not on and n in only) else 0}\n" for n in names()))
    acts = GAME / f"mp_{role}_actions.txt"
    # a+b: the scripts one after the other (the actions go by their frames)
    text = "\n".join(Path(s).read_text() for s in script.split("+"))
    if role == "host" and len(roles()) > 2:  # the host starts when everyone is there
        for wait in ("waitplayers", "waitjoined"):
            text = text.replace(f"{wait} 2\n", f"waitjoined {len(roles())}\n")
    if role not in ("host", "client"):  # a name of its own
        text = text.replace("settext 3656 Guest", f"settext 3656 Guest{role[6:]}")
    acts.write_text(parse_actions(text))
    out = f"mp_{role}.gmc"
    for f in (GAME / "Saved Games" / out, GAME / f"mp_{role}.log"):
        if f.exists():
            f.unlink()
    # --client-frames=<n>: the client plays only n frames and leaves; the host plays on.
    # --host-frames=<n>: the other way round (the client becomes the host).
    frames = next((int(a.split("=")[1]) for a in sys.argv if a.startswith(f"--{role}-frames=")), frames)
    spec = f"mp=1;frames={frames};out={out};do=@{acts.name}"
    # --port=<n>: the host's port (9000), and the clients' after it: a second game at the same
    # time needs other ports, and mirrors of its own (RT3_MIRROR and --client-mirror).
    port = next((int(a[7:]) for a in sys.argv if a.startswith("--port=")), 9000)
    if port != 9000:
        spec += f";mphostport={port}"
    # The cargo checksum of a PC with a building preview is left out (it counts the preview's
    # station: a false "Out of Sync", see docs/known_bugs.md); --previewcheck: as the game has it.
    if "--previewcheck" in sys.argv:
        spec += ";previewcheck=1"
    if "--cargolog" in sys.argv:  # what each PC has when the cargo checksum is made ("C" and "G" lines)
        spec += ";cargolog=1"
    # the train logs, one at a time: "W" lines at the trains checksum (--trainlog), a CRC of each
    # train at every new game minute ("X", --trainlog2, read only) and its fields too ("X1", --trainlog3)
    trainlogs = [k for k, a in ((1, "--trainlog"), (2, "--trainlog2"), (3, "--trainlog3")) if a in sys.argv]
    if len(trainlogs) > 1:
        sys.exit("--trainlog, --trainlog2, --trainlog3: give one")
    if trainlogs:
        spec += f";trainlog={trainlogs[0]}"
    # each building request / placement, track result and bought train (messages 0x12, 0x13, 0x15,
    # 0x17) as it runs: "D12" / "D13" / "D15" / "D17" lines with the game minute and a CRC
    if "--tracklog" in sys.argv:
        spec += ";tracklog=1"
    elif "--tracklog2" in sys.argv:  # and every track piece at each weekly check ("TP" lines)
        spec += ";tracklog=2"
    elif "--tracklog3" in sys.argv:  # and each count of a track piece during a placement ("CT" lines)
        spec += ";tracklog=3"
    # --harness=<opts> (every PC) / --<role>-harness=<opts>: more harness options, ";"-separated as in
    # RT3RE_HARNESS (e.g. lobbyready=1: a PC puts its own "accept" light back on after the host changes the map)
    for a in sys.argv:
        if a.startswith(("--harness=", f"--{role}-harness=")):
            spec += ";" + a.split("=", 1)[1]
    if role != "host":
        # (all on port 9000 cannot be on one machine; src/harness.cpp SetPort)
        spec += f";mpport={port + roles().index(role)}"
    # --quit (both) / --host-quit / --client-quit: after saving, close the game normally: the network
    # shutdown runs too. Otherwise the process just ends, as in a crash.
    if "--quit" in sys.argv or f"--{role}-quit" in sys.argv:
        spec += ";quit=1"
    # --<role>-holdhost=<ms>: that player hears of a new host only after the new host's
    # notice (0x58), or after <ms> (src/harness.cpp HoldingMessages).
    for a in sys.argv:
        if a.startswith(f"--{role}-holdhost="):
            spec += ";holdhost=" + str(int(a.split("=")[1]))
        # --<role>-behind=<days>: that client gets slow frames until it is so many game days
        # behind the host, then catches up (src/harness.cpp LogTable).
        if a.startswith(f"--{role}-behind="):
            spec += ";behind=" + str(int(a.split("=")[1]))
        if a == f"--{role}-heapguard":  # a guard pattern after each heap block, checked (HEAPGUARD)
            spec += ";heapguard=1"
        if a == f"--{role}-heapcheck":  # every heap validated each frame and around session events (HEAPBAD)
            spec += ";heapcheck=1"
        if a == f"--{role}-watchrec":  # what writes the host record's table pointer (WatchRecord)
            spec += ";watchrec=1"
        # --lockrace=<ms> (every PC) / --<role>-lockrace=<ms>: widens the window of the race of
        # the network's two locks after a host leaves ("LOCKRACE", src/harness.cpp RaceEnterCs)
        if a.startswith(("--lockrace=", f"--{role}-lockrace=")):
            spec += ";lockrace=" + str(int(a.split("=")[1]))
        # --trackwatch (every PC) / --<role>-trackwatch: "TW" lines when the track tool's drag state or the
        # track table's count changes (src/harness.cpp TrackWatch)
        if a in ("--trackwatch", f"--{role}-trackwatch"):
            spec += ";trackwatch=1"
        # --<role>-conndrop=<k>:<ms>: once that PC starts to join, its first k DirectPlay
        # datagrams go out, then for ms milliseconds none arrives anywhere (a connect with
        # lost packets; "DROP" lines, src/harness.cpp DropSendTo)
        if a.startswith(f"--{role}-conndrop="):
            k, ms = a.split("=")[1].split(":")
            h = "h" if k.startswith("h") else ""  # h<k>: count from the first datagram (for a host)
            spec += f";conndrop={h}{int(k.lstrip('h'))}:{int(ms)}"
    env =dict(os.environ, RT3RE_HARNESS=spec,
               RT3RE_INI=str(ini), RT3RE_LOG=f"mp_{role}.log", RT3RE_COVERAGE="1")
    # --owndata: a rewrite player keeps the game's data in memory of its own (src/hook/hook.cpp
    # OwnData; only with every function rewritten).
    if on and "--owndata" in sys.argv:
        assert not off, "--owndata needs every function rewritten (no --off / --offfile)"
        env["RT3RE_OWNDATA"] = "1"
    # --railty3: exactly as the Railty3 launcher starts the game (see railty3_server);
    # --lobby=gamespy: the same with a name (-n); else the script drives the menus (LAN).
    if "--railty3" in sys.argv:
        args = [str(GAME / "rt3re.exe"), "-s4"] + (["-h"] if role == "host" else ["-c", JOIN["address"]])
        # --name=<name>: the players' names (the title and the names have the PC's otherwise)
        # (as an argument of its own: the game reads a name only after a space or a quote).
        for a in sys.argv:
            if a.startswith("--name="):
                args += ["-n", a[7:] + ("" if role == "host" else str(roles().index(role) + 1))]
    elif any(a == "--lobby=gamespy" for a in sys.argv):
        args = [str(GAME / "rt3re.exe"), "-s4"] + (["-h", "-n", role] if role == "host" else ["-c", "127.0.0.1", "-n", role])
    else:
        args = [str(GAME / "rt3re.exe"), "-s4"]
    return subprocess.Popen(args, cwd=GAME, env=env)


# --railty3: the Railty3Server's own gameserver.js (--gameserver=<file>, default: in the
# folder above this repository) lists the games, as for real players. The host is started
# with -h, and the client with -c and the LAN address of the host's entry in that list, once
# it is there. tools/railty3_local.js keeps the server on this PC. It needs Node: --node=<exe>,
# else node or VS Code (an Electron program, which runs as Node).
RAILTY3_LOG = ROOT / "out" / "railty3.log"
JOIN = {"address": "127.0.0.1"}


def railty3_server():
    node = next((a[7:] for a in sys.argv if a.startswith("--node=")), None) or shutil.which("node")
    if not node:
        node = str(Path(os.environ.get("LOCALAPPDATA", "")) / "Programs" / "Microsoft VS Code" / "Code.exe")
    script = next((a[13:] for a in sys.argv if a.startswith("--gameserver=")), str(ROOT.parent / "gameserver.js"))
    if not Path(node).exists() or not Path(script).exists():
        print(f"--railty3 needs Node and gameserver.js (tried {Path(node).name}, {Path(script).name})")
        return None
    RAILTY3_LOG.parent.mkdir(exist_ok=True)
    RAILTY3_LOG.unlink(missing_ok=True)
    server = subprocess.Popen([node, str(ROOT / "tools" / "railty3_local.js"), script, str(RAILTY3_LOG)],
                              env=dict(os.environ, ELECTRON_RUN_AS_NODE="1"), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    atexit.register(server.kill)
    for _ in range(20):
        time.sleep(0.5)
        if any("started" in e for e in railty3_log()):
            return server
        if server.poll() is not None:
            break
    print("gameserver.js did not start (port 27900 in use?)")
    return None


def railty3_log():
    if not RAILTY3_LOG.exists():
        return []
    return [json.loads(l) for l in RAILTY3_LOG.read_text().splitlines(keepends=True) if l.endswith("\n")]


def railty3_listed(seconds):
    """Waits until the server lists a game, and returns it (None: it never did)."""
    t0 = time.time()
    while time.time() - t0 < seconds:
        games = [g for e in railty3_log() for g in e.get("games", [])]
        if games:
            return games[-1]
        time.sleep(0.5)
    return None


def main():
    stockgame.build()
    stockgame.reset_settings()
    if "--client-nomaps" in sys.argv:
        stockgame.build_nomaps()
        stockgame.reset_settings(stockgame.MIRROR_NOMAPS)
    for mirror in {game_of(r) for r in roles()} - {GAME, stockgame.MIRROR_NOMAPS}:
        stockgame.build(mirror)  # the same DLL, exe and settings for every player
        stockgame.reset_settings(mirror)
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    host_script, client_script = args[0], args[1]
    frames = int(args[2]) if len(args) > 2 else 1000
    timeout = next((int(a[10:]) for a in sys.argv if a.startswith("--timeout=")), 600)
    side = lambda r: next((a.split("=")[1] for a in sys.argv if a.startswith(f"--{r}=")), "orig")
    # --gamespy: the local stand-in for the GameSpy servers runs meanwhile (its log: out/gsserver.log).
    server = None
    if "--gamespy" in sys.argv:
        (ROOT / "out").mkdir(exist_ok=True)
        server = subprocess.Popen([sys.executable, str(ROOT / "tools" / "gsserver.py"), f"--log={ROOT / 'out' / 'gsserver.log'}"],
                                  stdout=subprocess.DEVNULL)
        atexit.register(server.kill)
        time.sleep(1.5)
        if server.poll() is not None:
            print("the local GameSpy server did not start (a port in use?)")
            return 1
    if "--railty3" in sys.argv and not railty3_server():
        return 1
    host = launch("host", side("host"), host_script, frames, timeout)
    if "--railty3" in sys.argv:
        listed = railty3_listed(120)
        if not listed:
            print("FAILED: the server never listed the host's game")
            close_games()
            return 1
        # The launcher (lobby.html) joins a game on its own network by the host's LAN
        # address, as here, and any other by its public one. (--join-external: that one,
        # 127.0.0.1 here.) Neither the addresses nor the name (it has the PC's) are printed.
        print("listed by gameserver.js: " + json.dumps({k: v for k, v in listed.items()
                                                          if k not in ("id", "externalip", "localip", "hostname")}))
        JOIN["address"] = listed["externalip" if "--join-external" in sys.argv else "localip"]
    # The client joins at startup: only once the host is hosting.
    time.sleep(next((float(a[15:]) for a in sys.argv if a.startswith("--client-delay=")), 5))
    client = launch("client", side("client"), client_script, frames, timeout)
    for role in roles()[2:]:
        time.sleep(next((float(a[14:]) for a in sys.argv if a.startswith("--extra-delay=")), 8))
        own = next((a.split("=", 1)[1] for a in sys.argv if a.startswith(f"--{role}=")), side("client"))
        launch(role, own, next((a.split("=", 1)[1] for a in sys.argv if a.startswith(f"--{role}-script=")), client_script), frames, timeout)
    # The launcher exits once the game runs: wait for the games themselves.
    t0 = time.time()
    # A Windows error box (the harness logs "MESSAGEBOX") or a failure dialog of the game
    # (the harness logs "DIALOG") ends the run at once: no waiting for the timeout.
    failures = ("MESSAGEBOX", "Connection to Server Failed", "unable to join")
    # --expect=<text>: a box with this text must show (a script that tests a refusal); it is no failure.
    expect = next((a[9:] for a in sys.argv if a.startswith("--expect=")), None)
    expected_seen = False
    read_at = {r: 0 for r in roles()}
    # A crash: the game logs the exception and then no more frames. (A fault the
    # harness catches in a scripted call is followed by "R <function> fault".)
    crash = {}
    failed = None
    # A PC stuck in a box: its game runs on (the log grows) but no frame ends (no "F" line),
    # e.g. a script's box that comes back each time it is closed. It would never finish its
    # frames, so the run ends at once when that lasts STUCK_S seconds; the last box is named.
    STUCK_S = 120
    last_frame = {r: time.time() for r in roles()}
    last_box = {}
    # --kill-client-on=<text>: as soon as a line of the host's log contains <text>, the client's
    # game is ended (Stop-Process, as a crash or a pulled cable would): a guest that drops out at
    # that moment, e.g. while the host starts the game. Needs the client in a mirror of its own
    # (--client-mirror). The run then checks the host alone: it must play on and save.
    kill_on = next((a[17:] for a in sys.argv if a.startswith("--kill-client-on=")), None)
    if kill_on and game_of("client") == game_of("host"):
        sys.exit("--kill-client-on needs --client-mirror")
    killed = None
    while time.time() - t0 < timeout and not failed:
        if not any(stockgame.games_running(m) for m in {game_of(r) for r in roles()}):
            break
        for role in roles():
            log = game_of(role) / f"mp_{role}.log"
            if not log.exists():
                continue
            with open(log, "rb") as f:
                f.seek(read_at[role])
                new = f.read()
                read_at[role] += len(new)
            if any(l.startswith(b"F ") for l in new.splitlines()):
                last_frame[role] = time.time()
            for l in new.decode(errors="replace").splitlines():
                if "GAMEBOX" in l:
                    last_box[role] = l.split("GAMEBOX", 1)[1].strip()[:120]
                if kill_on and not killed and role == "host" and kill_on in l:
                    stockgame.close_games(game_of("client"))
                    killed = l.strip()
                    print(f"client's game ended at the host's line: {killed[:100]}")
            if new and time.time() - last_frame[role] > STUCK_S:
                failed = (f"{role}: STUCK: no frame for {STUCK_S} s while its game runs on"
                          + (f"; last box: {last_box[role]}" if role in last_box else ""))
                break
            if role in crash and not any(l.startswith(b"F ") for l in new.splitlines()):
                failed = f"{role}: crashed: {crash[role]}"
                break
            crash.pop(role, None)
            for line in new.decode(errors="replace").splitlines():
                if line.startswith("exception "):
                    crash.setdefault(role, line.strip())
                elif line.startswith("F ") or (line.startswith("R ") and line.endswith(" fault")):
                    crash.pop(role, None)
                if expect and line.startswith("harness:") and "GAMEBOX" in line and expect in line:
                    expected_seen = True
                    continue
                # The game's sync pause (Out of Sync) ends the run at once too. A game that
                # must desync can play on for its whole log: --play-on-desync.
                if line.startswith("SYNCPAUSE ") and "--play-on-desync" not in sys.argv:
                    failed = f"{role}: DESYNC: the game's sync pause: {line[:60].strip()}"
                    break
                if line.startswith("harness:") and any(k in line for k in failures):
                    failed = f"{role}: {line[9:].strip()}"
                    break
            if failed:
                break
        time.sleep(0.2 if kill_on and not killed else 2)
    else:
        if not failed:
            print("timeout")
    # The games can be gone before the last look: the rest of each log, for a crash
    # no frame follows. (A crash was once reported as STALLED.)
    for role in roles():
        log = game_of(role) / f"mp_{role}.log"
        if not log.exists():
            continue
        with open(log, "rb") as f:
            f.seek(read_at[role])
            for line in f.read().decode(errors="replace").splitlines():
                if line.startswith("exception "):
                    crash.setdefault(role, line.strip())
                elif line.startswith("F ") or (line.startswith("R ") and line.endswith(" fault")):
                    crash.pop(role, None)
    if not failed and crash:
        failed = "; ".join(f"{r}: crashed: {l}" for r, l in crash.items())
    if failed:
        print(f"FAILED at once: {failed}")
        for r in roles()[1:]:  # the check that differed (it can be another PC's)
            log = game_of(r) / f"mp_{r}.log"
            for l in log.read_text(errors="replace").splitlines() if log.exists() else []:
                if l.startswith("S ") and not l.rstrip().endswith("mismatch"):
                    print(f"  {r}: first mismatch: {l}")
                    break
        close_games()
        return 1
    close_games()
    if kill_on:
        save = game_of("host") / "Saved Games" / "mp_host.gmc"
        if not killed:
            print(f"FAILED: the host never logged {kill_on!r}: the client was not ended")
            return 1
        print(f"host: {'saved' if save.exists() else 'no save'} after the client dropped out")
        print("HOST PLAYED ON" if save.exists() else "FAILED: the host did not finish")
        return 0 if save.exists() else 1
    for role in roles():
        log = game_of(role) / f"mp_{role}.log"
        text = log.read_text(errors="replace") if log.exists() else ""
        save = game_of(role) / "Saved Games" / f"mp_{role}.gmc"
        print(f"{role}: {'saved' if save.exists() else 'no save'}, log {len(text.splitlines())} lines")
        # What a playing script built (its "tracks" actions), and what it could not reach.
        for l in text.splitlines():
            if l.endswith(" track pieces") or "not found" in l or "not in view" in l:
                print("  " + l)
    # The client's weekly state checks against the host (src/harness.cpp LogSyncChecks).
    by_role = {}
    for role in roles()[1:]:
        log = game_of(role) / f"mp_{role}.log"
        by_role[role] = [l for l in log.read_text(errors="replace").splitlines() if l.startswith("S ")] if log.exists() else []
    checks = min(by_role.values(), key=len)  # every client must have them
    bad = [f"{r}: {l}" for r, c in by_role.items() for l in c if not l.endswith("mismatch")]
    if len(by_role) > 1:
        print("sync checks of each client: " + ", ".join(f"{r} {len(c)}" for r, c in by_role.items()))
    # Scripted calls ("call" lines in both scripts, src/harness.cpp CallFunction)
    # that must return the same on both PCs: with the original on one side and
    # the rewrite on the other, this compares the two.
    # Net_Send (0x469d30) / Net_SendToHost (0x407870) calls are the scripts'
    # messages to the other PC (chat, requests): each side sends its own, and
    # their effect shows in the sync checks, so they are not compared. Nor are
    # the host's own ban list calls (Net_LocalAddress 0x5216f0, Obj_EditNameList 0x468d00).
    calls = {r: [l for l in (game_of(r) / f"mp_{r}.log").read_text(errors="replace").splitlines()
                 if l.startswith("R ") and not l.startswith(("R 469d30", "R 407870", "R 5216f0", "R 468d00"))]
             if (game_of(r) / f"mp_{r}.log").exists() else [] for r in ("host", "client")}
    if calls["host"] or calls["client"]:
        same = calls["host"] == calls["client"]
        print(f"scripted calls: {len(calls['host'])} / {len(calls['client'])}, {'the same on both' if same else 'DIFFERENT'}")
        if not same:
            for a, b in zip(calls["host"], calls["client"]):
                if a != b:
                    print(f"  host {a} / client {b}")
            return 1
    print(f"sync checks: {len(checks)}, with a mismatch: {len(bad)}")
    for l in bad[:5]:
        print("  " + l)
    if not checks:
        print("NO SYNC CHECKS (the game did not run long enough, or never started)")
        return 1
    # The game's own sync pause (harness "SYNCPAUSE" lines; "sync 1" in its stall lines):
    # a desync, also if no mismatch was logged. A run once passed that stopped in it.
    paused = []
    for r in roles():
        log = game_of(r) / f"mp_{r}.log"
        for l in log.read_text(errors="replace").splitlines() if log.exists() else []:
            if l.startswith("SYNCPAUSE ") or (l.startswith("Z ") and "| sync 1 " in l):
                paused.append(f"{r}: the game's sync pause: {l[:60]}")
                break
            if l.startswith("CHECKLIST OVERFLOW"):  # (src/harness.cpp HoldChecks: the run counts for nothing)
                print(f"FAILED: {r}: {l}")
                return 1
    for l in paused:
        print("  " + l)
    if bad or paused:
        print("DESYNC: the client's state differs from the host's")
        return 1
    # A game that stops (the "Out of Sync" pause the game shows while it waits
    # for a resync, or a stalled lockstep) has few checks and none of them fail.
    # So: both PCs must save, after at least 3 weekly checks; and a PC whose
    # world stopped more than 300 frames before its end (the world checksum of
    # the harness's "F" lines) is stalled unless the other PC saved by then
    # (within a week of its date): the first to finish its frames stops the
    # other's world, as lockstep waits, while a client that leaves first lets
    # the host play on alone.
    import datetime
    stalled, dates, frozen = [], {}, {}
    for r in roles():
        if not (game_of(r) / "Saved Games" / f"mp_{r}.gmc").exists():
            dropped = "NO GAME at the end" in (game_of(r) / f"mp_{r}.log").read_text(errors="replace")
            stalled.append(f"{r}: no save" + (" (it had no game any more at its end: dropped from the game)" if dropped else ""))
            continue
        last_change, prev, end_frame = 0, None, 0
        for l in (game_of(r) / f"mp_{r}.log").read_text(errors="replace").splitlines():
            f = l.split()
            if l.startswith("F ") and len(f) > 7:
                end_frame = int(f[1])
                if f[7] != prev:
                    last_change, prev = int(f[1]), f[7]
            if " frames done, date " in l:
                y, m, d = (int(x) for x in l.split(" date ")[1].split(",")[0].split("-"))
                dates[r] = datetime.date(y, m, d)
        if end_frame - last_change > 300:
            frozen[r] = (last_change, end_frame)
    for r, (stop, end_frame) in frozen.items():
        for other in (o for o in roles() if o != r):
            if r in dates and other in dates and (dates[other] - dates[r]).days > 7:
                stalled.append(f"{r}: the world stopped at frame {stop} of {end_frame} ({dates[r]}) "
                               f"while the {other} played on to {dates[other]}")
    if len(checks) < 3:
        stalled.append(f"only {len(checks)} weekly checks")
    if stalled:
        for s in stalled:
            print("  " + s)
        print("STALLED: a game stopped (Out of Sync / waiting for the other PC)")
        return 1
    # A script that answers a file dialog (filepick) tests a loaded game: a new map
    # in sync says nothing about it.
    if "filepick" in Path(host_script).read_text():
        text = (game_of("host") / "mp_host.log").read_text(errors="replace")
        if "file dialog kind" not in text:
            print("NOT TESTED: the host's file dialog never opened, so no save was loaded")
            return 1
    if expect:
        # (read again: the last lines can come after the loop's last look)
        for r in roles():
            text = (game_of(r) / f"mp_{r}.log").read_text(errors="replace")
            expected_seen |= any("GAMEBOX" in l and expect in l for l in text.splitlines())
        if not expected_seen:
            print(f"NOT TESTED: no box with '{expect}' showed")
            return 1
        print(f"expected box seen: '{expect}'")
    print("IN SYNC: every weekly check matched")
    return 0


if __name__ == "__main__":
    with shared_run("mpcheck"):
        started = time.time()
        rc = main()
        if rc:  # keep both logs of a failed run: the next one overwrites them
            # (a folder per run and per host port: two games at once can start in the same second)
            port = next((a[7:] for a in sys.argv if a.startswith("--port=")), "9000")
            keep = ROOT / "out" / "mp_failures" / (time.strftime("%Y%m%d_%H%M%S", time.localtime(started))
                                                    + ("" if port == "9000" else f"_{port}"))
            keep.mkdir(parents=True, exist_ok=True)
            (keep / "command.txt").write_text(" ".join(sys.argv[1:]))
            for role in roles():
                log = game_of(role) / f"mp_{role}.log"
                if log.exists() and log.stat().st_mtime > started:
                    shutil.copy(log, keep / log.name)
            print(f"logs kept: {keep}")
        sys.exit(rc)

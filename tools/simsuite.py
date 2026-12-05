"""Runs many simcheck checks in parallel, each game in a test mirror of its own.

    python tools/simsuite.py [--jobs=N] [--file=<list>] [--coverage-dir=<dir>]

One simcheck plays its game runs one after another (one CPU core); this runs N
checks at once (default: half the logical CPUs, at most 6), worker k in the
mirror %TEMP%\\rt3_stock_<k> (tools/stockgame.py, RT3_MIRROR) with a run lock of
its own, so their saves, settings and logs never meet. The suite holds the
shared run lock (tools/runlock.py) the whole time: no build replaces the DLL
under a running game.

--file: one check per line, simcheck's arguments ("mature.gmc 600
--do=@tools/actions.txt"); '#' lines are comments. Without it, the standard
set below. --coverage-dir: each check writes simcheck --coverage=<dir>/<name>.txt
(tools/coverage.py merges them); else checks run with --nocoverage.
Prints one line per check as it finishes and exits 1 if any differed.
"""
import os
import queue
import re
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

from runlock import TOKEN_ENV, PATH_ENV, shared_run

ROOT = Path(__file__).resolve().parents[1]
STANDARD = """
mature.gmc 2000
After_00.gmc 3000
ai_owned_lol.gmc 3000
messingbeforeai.gmc 3000
scenario2.gmc 3000
..\\maps\\Britain.gmp 3000 --do=@tools/actions_scenario.txt
mature.gmc 600 --do=@tools/actions.txt
mature.gmc 600 --do=@tools/actions_calls.txt
mature.gmc 300 --do=@tools/actions_calls2.txt --sound
mature.gmc 300 --do=@tools/actions_calls3.txt
mature.gmc 170 --do=@tools/actions_models.txt
scenario2.gmc 100 --do=@tools/actions_merger.txt
mature.gmc 320 --do=@tools/actions_viewmodes.txt
mature.gmc 600 --do=@tools/actions_windows.txt
mature.gmc 600 --do=@tools/actions_ledger.txt
mature.gmc 700 --do=@tools/actions_commands.txt
mature.gmc 300 --do=@tools/actions_packed.txt
mature.gmc 150 --do=@tools/actions_loadback.txt
mature.gmc 400 --do=@tools/actions_company.txt
mature.gmc 600 --do=@tools/actions_tour.txt
mature.gmc 300 --do=@tools/actions_options.txt
mature.gmc 300 --do=@tools/actions_debugmodels.txt
mature.gmc 400 --do=@tools/actions_reflections.txt
mature.gmc 400 --do=@tools/actions_detail.txt
mature.gmc 300 --do=@tools/actions_upgrade.txt
mature.gmc 300 --do=@tools/actions_consist.txt
mature.gmc 250 --do=@tools/actions_cityeditor.txt
mature.gmc 600 --sound
editor.gmp 2000 --menu --do=@tools/actions_editor.txt
editor.gmp 1000 --menu --do=@tools/actions_editor_events.txt
editor.gmp 1400 --menu --do=@tools/actions_editor_paint.txt
editor.gmp 1000 --menu --do=@tools/actions_editor_terrain.txt
editor.gmp 200 --menu --do=@tools/actions_menus.txt
editor.gmp 200 --menu --do=@tools/actions_menus2.txt
editor.gmp 600 --menu --do=@tools/actions_heightmap.txt
editor.gmp 600 --menu --do=@tools/actions_video.txt
editor.gmp 1400 --menu --do=@tools/actions_tutorial.txt
editor.gmp 600 --menu --do=@tools/actions_export.txt
mature.gmc 300 --do=@tools/actions_language.txt
mature.gmc 300 --do=@tools/actions_loadback_jpg.txt
mature.gmc 600 --sound --quit --do=@tools/actions_soundcache.txt
mature.gmc 500 --do=@tools/actions_dbcs.txt
mature.gmc 200 --do=@tools/actions_electrify.txt
mature.gmc 300 --do=@tools/actions_effects.txt
mature.gmc 200 --do=@tools/actions_crossing.txt
mature.gmc 300 --do=@tools/actions_hotkeys.txt
mature.gmc 250 --do=@tools/actions_longtext.txt
"""
VERDICT = re.compile(r"MATCH|DIFFER|FAILED|TOO NOISY|exception")


def checks():
    f = next((a[7:] for a in sys.argv if a.startswith("--file=")), None)
    text = Path(f).read_text() if f else STANDARD
    return [l.split() for l in text.splitlines() if l.strip() and not l.lstrip().startswith("#")]


def name_of(args):
    return re.sub(r"[^A-Za-z0-9]+", "_", " ".join(args)).strip("_")[:80]


def run(slot, args, covdir):
    mirror = Path(tempfile.gettempdir()) / f"rt3_stock_{slot}"
    env = dict(os.environ, RT3_MIRROR=str(mirror), **{PATH_ENV: str(ROOT / "out" / f"shared-run-{slot}.lock")})
    env.pop(TOKEN_ENV, None)  # (the worker takes its own lock, not the suite's)
    cov = [f"--coverage={Path(covdir) / (name_of(args) + '.txt')}"] if covdir else ["--nocoverage"]
    out = subprocess.run([sys.executable, str(ROOT / "tools" / "simcheck.py"), *args, *cov], cwd=ROOT, env=env,
                         capture_output=True, text=True, errors="replace").stdout
    lines = [l for l in out.splitlines() if VERDICT.search(l)]
    ok = bool(lines) and all("MATCH" in l for l in lines if not l.startswith("exception"))
    return ok, " | ".join(lines) or out[-300:].replace("\n", " ")


def main():
    jobs = int(next((a[7:] for a in sys.argv if a.startswith("--jobs=")), min(6, max(1, (os.cpu_count() or 2) // 2))))
    covdir = next((a[15:] for a in sys.argv if a.startswith("--coverage-dir=")), None)
    if covdir:
        Path(covdir).mkdir(parents=True, exist_ok=True)
    todo = queue.Queue()
    total = 0
    for c in checks():
        todo.put(c)
        total += 1
    failed = []
    lock = threading.Lock()

    def worker(slot):
        while True:
            try:
                args = todo.get_nowait()
            except queue.Empty:
                return
            ok, verdict = run(slot, args, covdir)
            with lock:
                print(" ".join(args), "=>", verdict, flush=True)
                if not ok:
                    failed.append(args)

    with shared_run("simsuite"):
        threads = [threading.Thread(target=worker, args=(k,)) for k in range(1, jobs + 1)]
        for t in threads:
            t.start()
        for t in threads:
            t.join()
    print(f"{len(failed)} of {total} checks differed" if failed else f"all {total} checks match", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

"""The name and version a Windows build shows: out/gen/openrt3_version.h (src/launcher/openrt3.cpp: its error
messages, the log) and out/gen/openrt3.rc (the exe's Properties > Details). The version is the commit, "+changes" when files differ
from it, and the day. Run by build.bat."""
import datetime
import subprocess
from pathlib import Path

NAME = "OpenRT3"
ROOT = Path(__file__).resolve().parents[1]


def git(*a):
    r = subprocess.run(["git", *a], cwd=ROOT, capture_output=True, text=True)
    return r.stdout.rstrip() if r.returncode == 0 else ""


def main():
    changed = [l for l in git("status", "--porcelain", "--untracked-files=no").splitlines() if not l[3:].startswith("docs/")]
    build = (git("rev-parse", "--short", "HEAD") or "unknown") + ("+changes" if changed else "")
    day = datetime.date.today()
    out = ROOT / "out" / "gen"
    out.mkdir(parents=True, exist_ok=True)
    (out / "openrt3_version.h").write_text(
        f'// made by tools/gen_version.py\n#define OPENRT3_NAME "{NAME}"\n#define OPENRT3_BUILD "{build}, {day}"\n')
    number = f"{day.year},{day.month},{day.day},0"
    (out / "openrt3.rc").write_text(f'''#include <winver.h>
1 VERSIONINFO
FILEVERSION {number}
PRODUCTVERSION {number}
FILETYPE VFT_APP
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904B0"
    BEGIN
      VALUE "FileDescription", "{NAME}"
      VALUE "ProductName", "{NAME}"
      VALUE "FileVersion", "{build}, {day}"
      VALUE "ProductVersion", "{build}, {day}"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1200
  END
END
''')
    print(f"{NAME}, build {build}, {day}")


if __name__ == "__main__":
    main()

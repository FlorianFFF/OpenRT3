"""Read data from the game's exe (RT3.exe 1.06) by virtual address (vtables, constants, tables).

    python pe.py dd 0x5d1aa0 16      # 16 dwords
    python pe.py f 0x5c99fc 4        # 4 floats
    python pe.py d 0x5c8770 2        # 2 doubles
    python pe.py s 0x5c9884          # C string
    python pe.py x 0x5c9884 64       # hex dump
"""
import struct
import sys
from pathlib import Path

GAME_DIR = Path(__file__).resolve().parents[2] / "Railroad Tycoon 3 Full Game"


def is_game_image(path):
    """Whether `path` is RT3.exe 1.06 without copy protection (by its PE headers).

    Same test as src/launcher/game_exe.h: image base 0x400000, entry point
    0x1a313b, image size 0x9c8260.
    """
    try:
        head = Path(path).read_bytes()[:0x1000]
        pe = struct.unpack_from("<I", head, 0x3C)[0]
        base, entry, size = (struct.unpack_from("<I", head, pe + 24 + off)[0] for off in (28, 16, 56))
        return head[:2] == b"MZ" and head[pe:pe + 4] == b"PE\0\0" and (base, entry, size) == (0x400000, 0x1A313B, 0x9C8260)
    except (OSError, struct.error, IndexError):
        return False


def find_exe(folder=GAME_DIR):
    """RT3.exe if it is the 1.06 image, else the first .exe in `folder` that is."""
    folder = Path(folder)
    for p in [folder / "RT3.exe"] + sorted(folder.glob("*.exe")):
        if is_game_image(p):
            return p
    raise FileNotFoundError("no RT3.exe 1.06 (without copy protection) in %s" % folder)


EXE = find_exe()

# An exe used for online play can have been patched since: other server names
# (an address longer than its place overwrites the text behind it), a fixed
# player name instead of the PC's, a shorter timer in the GameSpy SDK. These
# are RT3.exe 1.06's own bytes at those places (the same in a retail RT3.exe).
# The tests and tools use them: (virtual address, bytes).
ORIGINAL = [
    (0x4F03D4, bytes.fromhex("8424c0000000")),  # MpDialog_Construct: the PC's name
    (0x58CFB3, bytes.fromhex("1027")),  # GameSpy SDK: 10000 ms
    (0x5E1B80, b"%s.master.gamespy.com\0\0\0"),
    (0x5E1E3C, b"127.0.0.1\0\0\0USRIP\0"),
    (0x5E1FE4, b"%s.ms%d.gamespy.com\0"),
    (0x5E223C, b"peerchat.gamespy.com\0\0\0\0"),
]


def original_image(data):
    """The exe's bytes with those patches undone; unchanged when it is not the 1.06 image."""
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    optsz = struct.unpack_from("<H", data, pe + 20)[0]
    base, entry, size = (struct.unpack_from("<I", data, pe + 24 + off)[0] for off in (28, 16, 56))
    if (base, entry, size) != (0x400000, 0x1A313B, 0x9C8260):
        return data
    out = bytearray(data)
    out[0xB94:0xBA4] = bytes(16)  # (header padding: the fixed name of that patch)
    for va, orig in ORIGINAL:
        for i in range(nsec):
            _vsize, sva, rsize, raw = struct.unpack_from("<IIII", data, pe + 24 + optsz + i * 40 + 8)
            if sva <= va - base < sva + rsize:
                out[raw + va - base - sva:raw + va - base - sva + len(orig)] = orig
    return bytes(out)


class PE:
    def __init__(self, path=EXE):
        self.data = original_image(Path(path).read_bytes())
        pe = struct.unpack_from("<I", self.data, 0x3C)[0]
        nsec = struct.unpack_from("<H", self.data, pe + 6)[0]
        optsz = struct.unpack_from("<H", self.data, pe + 20)[0]
        self.base = struct.unpack_from("<I", self.data, pe + 24 + 28)[0]
        self.secs = []
        for i in range(nsec):
            o = pe + 24 + optsz + i * 40
            name = self.data[o:o + 8].rstrip(b"\0").decode()
            vsize, va, rsize, raw = struct.unpack_from("<IIII", self.data, o + 8)
            self.secs.append((name, self.base + va, vsize, raw, rsize))

    def read(self, va, n):
        for name, sva, vsize, raw, rsize in self.secs:
            if sva <= va < sva + max(vsize, rsize):
                off = va - sva
                chunk = self.data[raw + off: raw + min(off + n, rsize)]
                return chunk + b"\0" * (n - len(chunk))  # .bss part reads as zero
        raise ValueError(f"{va:#x} not in any section")

    def dd(self, va, n=1):
        return list(struct.unpack(f"<{n}I", self.read(va, 4 * n)))

    def f(self, va, n=1):
        return list(struct.unpack(f"<{n}f", self.read(va, 4 * n)))

    def d(self, va, n=1):
        return list(struct.unpack(f"<{n}d", self.read(va, 8 * n)))

    def s(self, va):
        return self.read(va, 512).split(b"\0", 1)[0].decode("latin-1")


if __name__ == "__main__":
    pe = PE()
    kind, va = sys.argv[1], int(sys.argv[2], 16)
    n = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    if kind == "dd":
        for i, v in enumerate(pe.dd(va, n)):
            print(f"{va + 4 * i:08x}: {v:08x}")
    elif kind in ("f", "d"):
        step = 4 if kind == "f" else 8
        for i, v in enumerate(getattr(pe, kind)(va, n)):
            print(f"{va + step * i:08x}: {v!r}")
    elif kind == "s":
        print(repr(pe.s(va)))
    else:
        b = pe.read(va, n)
        for i in range(0, n, 16):
            print(f"{va + i:08x}: {b[i:i + 16].hex(' ')}")

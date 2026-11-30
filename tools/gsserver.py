"""A small local stand-in for the GameSpy servers the internet lobby uses, for
tests on this PC only: it listens on 127.0.0.1 and nowhere else.

    python tools/gsserver.py [--log=<file>] [--seconds=<n>]

- UDP 27900, QR2: hosts announce their game (heartbeat), the server answers
  with a challenge and keeps the game's keys.
- TCP 28910, server browsing (list protocol 1, encoding 3): the list of those
  games, and one game's full keys, enciphered with the game's secret key.
- TCP 6667, peerchat: IRC with GameSpy's cipher and its key commands.

Written after the formats in the GameSpy SDK's client code (qr2, serverbrowsing,
Chat). The secret key is read from the game's exe when the server starts.
Every message is logged.
"""
import os
import random
import selectors
import socket
import struct
import sys
import time

from pe import PE, find_exe

HOST = "127.0.0.1"
QR2_PORT, LIST_PORT, CHAT_PORT = 27900, 28910, 6667
TITLE = "railty3"
SERVER = "s"  # the chat server's name in its messages

_log = None


def log(text):
    line = f"{time.strftime('%H:%M:%S')} {text}"
    print(line, flush=True)
    if _log:
        _log.write(line + "\n")
        _log.flush()


# --- ciphers (Chat/chatCrypt.c, serverbrowsing/sb_crypt.c) ---

class ChatCipher:
    """gs_prepare_key / gs_crypt."""

    def __init__(self, key):
        s = [255 - k for k in range(256)]
        i1 = i2 = 0
        for k in range(256):
            i2 = (key[i1] + s[k] + i2) & 255
            s[k], s[i2] = s[i2], s[k]
            i1 = (i1 + 1) % len(key)
        self.s, self.x, self.y = s, 0, 0

    def crypt(self, data):
        s, out = self.s, bytearray(data)
        for k in range(len(out)):
            self.x = (self.x + 1) & 255
            self.y = (s[self.x] + self.y) & 255
            s[self.x], s[self.y] = s[self.y], s[self.x]
            out[k] ^= s[(s[self.x] + s[self.y]) & 255]
        return bytes(out)


class ListCipher:
    """GOACryptInit / GOAEncryptByte."""

    def __init__(self, key):
        c = list(range(256))
        rsum = pos = 0
        for i in range(255, -1, -1):
            to = 0
            if i:
                mask, tries = 1, 0
                while mask < i:
                    mask = (mask << 1) + 1
                while True:
                    rsum = (c[rsum] + key[pos]) & 255
                    pos += 1
                    if pos >= len(key):
                        pos = 0
                        rsum = (rsum + len(key)) & 255
                    u = mask & rsum
                    tries += 1
                    if tries > 11:
                        u %= i
                    if u <= i:
                        break
                to = u
            c[i], c[to] = c[to], c[i]
        self.c = c
        self.rotor, self.ratchet, self.avalanche, self.last_plain, self.last_cipher = c[1], c[3], c[5], c[7], c[rsum]

    def encrypt(self, data):
        c, out = self.c, bytearray()
        for b in data:
            self.ratchet = (self.ratchet + c[self.rotor]) & 255
            self.rotor = (self.rotor + 1) & 255
            t = c[self.last_cipher]
            c[self.last_cipher] = c[self.ratchet]
            c[self.ratchet] = c[self.last_plain]
            c[self.last_plain] = c[self.rotor]
            c[self.rotor] = t
            self.avalanche = (self.avalanche + c[t]) & 255
            self.last_cipher = (b ^ c[(c[self.avalanche] + c[self.rotor]) & 255]
                                ^ c[c[(c[self.last_plain] + c[self.last_cipher] + c[self.ratchet]) & 255]])
            self.last_plain = b
            out.append(self.last_cipher)
        return bytes(out)


def list_key(secret, challenge, server_key):
    """InitCryptKey: the cipher's key from the secret key and both challenges."""
    k = bytearray(challenge)
    for i, b in enumerate(server_key):
        k[(i * secret[i % len(secret)]) % len(k)] ^= k[i % len(k)] ^ b
    return bytes(k)


# --- QR2 (qr2/qr2.c) ---

class Games:
    """The announced games, by their address: {"keys", "instance", "seen"}."""

    def __init__(self, changed):
        self.games = {}
        self.changed = changed  # called with a game's address and the game (None: gone)

    def live(self):
        now = time.time()
        for a in [a for a, g in self.games.items() if now - g["seen"] > 120]:
            self.remove(a)
        return self.games

    def remove(self, addr):
        if self.games.pop(addr, None):
            self.changed(addr, None)

    def packet(self, sock, data, addr):
        if len(data) < 5:
            log(f"qr2 {addr[1]}: short packet {data.hex()}")
            return
        kind, instance, body = data[0], data[1:5], data[5:]
        if kind == 3:  # heartbeat: pairs of key and value, up to an empty key
            parts = body.split(b"\0")
            keys = {}
            for k in range(0, len(parts) - 1, 2):
                if not parts[k]:
                    break
                keys[parts[k].decode("latin-1")] = parts[k + 1].decode("latin-1")
            if addr not in self.games or self.games[addr]["keys"] != keys:  # (repeats are not logged)
                shown = {k: v for k, v in keys.items() if not k.startswith("localip")}
                log(f"qr2 {addr[1]}: heartbeat {shown}")
            if keys.get("statechanged") == "2":  # the game closes
                self.remove(addr)
                return
            old = self.games.get(addr)
            self.games[addr] = game = {"keys": keys, "instance": instance, "seen": time.time()}
            if old is None or old["keys"] != keys:
                self.changed(addr, game)
            if "--refuse-games" in sys.argv:  # PACKET_ADDERROR: a code and its text
                sock.sendto(b"\xfe\xfd\x04" + instance + b"\x01" + b"refused by the test server\0", addr)
            elif old is None or old["instance"] != instance:
                sock.sendto(b"\xfe\xfd\x01" + instance + b"Local0" + b"00" + b"7F000001" + b"0000" + b"\0", addr)
                log(f"qr2 {addr[1]}: challenge sent")
        elif kind == 1:  # its answer to the challenge (not checked)
            log(f"qr2 {addr[1]}: challenge answered ({len(body)} bytes)")
            sock.sendto(b"\xfe\xfd\x0a" + instance, addr)
        elif kind == 8:
            if addr in self.games:
                self.games[addr]["seen"] = time.time()
        elif kind == 9:  # "is the game available": yes
            log(f"qr2 {addr[1]}: availability asked")
            sock.sendto(b"\xfe\xfd\x09\0\0\0\0", addr)
        else:
            log(f"qr2 {addr[1]}: packet {kind:#x}, {len(body)} bytes")


# --- server browsing (serverbrowsing/sb_serverlist.c) ---

def nts(data, at):
    end = data.index(b"\0", at)
    return data[at:end].decode("latin-1"), end + 1


class ListClient:
    def __init__(self, server, sock, addr):
        self.server, self.sock, self.addr = server, sock, addr
        self.buf, self.cipher = b"", None
        self.fields = None  # the keys of each game, once it asked for updates (PUSH_UPDATES)

    def message(self, body):
        """A message after the list: its length, then its kind and content."""
        self.sock.sendall(self.cipher.encrypt(struct.pack(">H", len(body) + 2) + body))

    def push(self, addr, game):
        if self.fields is None:
            return
        where = socket.inet_aton(addr[0]) + struct.pack(">H", addr[1])
        if game is None:  # DELETE_SERVER_MESSAGE
            self.message(b"\x04" + where)
        else:  # PUSH_SERVER_MESSAGE (its values are plain texts, without the \xff of the list)
            self.message(b"\x02" + bytes([16 | 64 | 1]) + where
                         + b"".join(game["keys"].get(n, "").encode("latin-1") + b"\0" for n in self.fields))
        log(f"list {self.addr[1]}: {'game gone' if game is None else 'game pushed'}, port {addr[1]}")

    def data(self, data):
        self.buf += data
        while len(self.buf) >= 2:
            n = struct.unpack(">H", self.buf[:2])[0]
            if n < 3:
                log(f"list {self.addr[1]}: bad length {n}")
                return False
            if len(self.buf) < n:
                break
            req, self.buf = self.buf[2:n], self.buf[n:]
            self.request(req)
        return True

    def request(self, req):
        kind = req[0]
        if kind == 0:
            self.list_request(req)
        elif kind == 1 and self.cipher:
            ip, port = req[1:5], req[5:7]
            game = next((g for a, g in self.server.games.live().items()
                         if socket.inet_aton(a[0]) == ip and struct.pack(">H", a[1]) == port), None)
            log(f"list {self.addr[1]}: full keys of port {struct.unpack('>H', port)[0]}: {'found' if game else 'unknown'}")
            if game:
                body = b"\x02" + bytes([16 | 128]) + ip + port
                body += b"".join(k.encode("latin-1") + b"\0" + v.encode("latin-1") + b"\0"
                                 for k, v in game["keys"].items() if k and v) + b"\0"
                self.message(body)
        else:
            log(f"list {self.addr[1]}: request {kind}, {len(req)} bytes")

    def list_request(self, req):
        protocol, encoding = req[1], req[2]
        at = 7  # type, protocol, encoding, 4 bytes of game version
        wanted, at = nts(req, at)
        asking, at = nts(req, at)
        challenge, at = req[at:at + 8], at + 8
        wanted_filter, at = nts(req, at)
        fields, at = nts(req, at)
        options = struct.unpack(">I", req[at:at + 4])[0]
        log(f"list {self.addr[1]}: protocol {protocol}/{encoding}, {wanted} for {asking}, "
            f"filter {wanted_filter!r}, fields {fields!r}, options {options:#x}")
        server_key = bytes(random.randrange(1, 256) for _ in range(8))
        filler = b"\0\0" + bytes(random.randrange(256) for _ in range(6))  # (first two: the game's flags)
        self.cipher = ListCipher(list_key(self.server.secret, challenge, server_key))
        body = socket.inet_aton(self.addr[0]) + struct.pack(">H", 6500)
        if not options & 2:  # NO_SERVER_LIST
            names = [f for f in fields.split("\\") if f]
            body += bytes([len(names)]) + b"".join(b"\0" + n.encode("latin-1") + b"\0" for n in names) + b"\0"
            games = {} if options & 32 else self.server.games.live()  # (SEND_GROUPS: no group rooms)
            for (ip, port), g in games.items():
                body += bytes([16 | 64 | 1]) + socket.inet_aton(ip) + struct.pack(">H", port)
                body += b"".join(b"\xff" + g["keys"].get(n, "").encode("latin-1") + b"\0" for n in names)
            body += b"\0\xff\xff\xff\xff"
            log(f"list {self.addr[1]}: {len(games)} game(s) sent")
            if options & 4 and not options & 32:  # PUSH_UPDATES
                self.fields = names
        head = bytes([len(filler) ^ 0xec]) + filler + bytes([len(server_key) ^ 0xea]) + server_key
        self.sock.sendall(head + self.cipher.encrypt(body))


# --- peerchat (Chat/chatMain.c, chatHandlers.c) ---

class Channel:
    def __init__(self, name):
        self.name, self.users, self.ops, self.topic = name, [], set(), ""
        self.keys, self.user_keys, self.modes = {}, {}, "nt"


def parse_keys(text):
    """"\\key\\value\\key\\value" to a dict."""
    p = text.split("\\")[1:]
    return dict(zip(p[::2], p[1::2]))


class ChatClient:
    def __init__(self, server, sock, addr):
        self.server, self.sock, self.addr = server, sock, addr
        self.buf, self.receive, self.send_cipher = b"", None, None
        self.nick, self.user, self.keys, self.welcomed = "", "", {}, False

    @property
    def prefix(self):
        return f"{self.nick}!{self.user or 'user'}@*"

    def send(self, text):
        log(f"chat {self.addr[1]} <- {text}")
        data = text.encode("latin-1", "replace") + b"\r\n"
        try:
            self.sock.sendall(self.send_cipher.crypt(data) if self.send_cipher else data)
        except OSError:
            pass

    def reply(self, code, text):
        self.send(f":{SERVER} {code} {self.nick or '*'} {text}")

    def data(self, data):
        self.buf += self.receive.crypt(data) if self.receive else data
        while b"\n" in self.buf:
            line, rest = self.buf.split(b"\n", 1)
            self.buf = rest
            was_plain = self.receive is None
            if not self.line(line.rstrip(b"\r").decode("latin-1")):
                return False
            if was_plain and self.receive and self.buf:  # (came with the plain line, but enciphered)
                self.buf = self.receive.crypt(self.buf)
        return True

    def line(self, line):
        line = line.strip("\0 ")
        if not line:
            return True
        log(f"chat {self.addr[1]} -> {line}")
        head, sep, tail = line.partition(" :")
        p = head.split()
        if sep:
            p.append(tail)
        cmd, p = p[0].upper(), p[1:]
        fn = getattr(self, "cmd_" + cmd.lower(), None)
        if fn is None:
            log(f"chat {self.addr[1]}: {cmd} not handled")
            return True
        try:
            return fn(*p) is not False
        except (TypeError, IndexError, KeyError) as e:
            log(f"chat {self.addr[1]}: {cmd} {p}: {type(e).__name__} {e}")
            return True

    # connecting
    def cmd_crypt(self, _cipher, _version, _game):
        chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
        to_server, to_client = ("".join(random.choice(chars) for _ in range(16)) for _ in range(2))
        self.send(f":{SERVER} 705 * {to_server} {to_client}")
        secret = self.server.secret

        def cipher(text):
            return ChatCipher(bytes(b ^ secret[k % len(secret)] for k, b in enumerate(text.encode())))
        self.receive, self.send_cipher = cipher(to_server), cipher(to_client)

    def cmd_usrip(self):
        self.send(f":{SERVER} 302  :=+@{self.addr[0]}")

    def cmd_user(self, user, *_rest):
        self.user = user
        self.welcome()

    def cmd_nick(self, nick):
        if any(c is not self and c.nick.lower() == nick.lower() for c in self.server.chatters()):
            self.send(f":{SERVER} 433 {self.nick or '*'} {nick} :Nickname is already in use")
            return
        old, self.nick = self.prefix, nick
        if self.welcomed:
            for c in self.server.sharing(self) | {self}:
                c.send(f":{old} NICK :{nick}")
        self.welcome()

    def welcome(self):
        if self.nick and self.user and not self.welcomed:
            self.welcomed = True
            self.send(f":{SERVER} 001 {self.nick} :Welcome")

    def cmd_ping(self, *p):
        self.send(f":{SERVER} PONG {SERVER} :{p[0] if p else ''}")

    def cmd_pong(self, *_p):
        pass

    def cmd_quit(self, *_p):
        return False

    # channels
    def cmd_join(self, name, _password=""):
        ch = self.server.channels.setdefault(name.lower(), Channel(name))
        if self in ch.users:
            return
        if not ch.users:
            ch.ops.add(self)
        ch.users.append(self)
        ch.user_keys[self] = {}
        for c in ch.users:
            c.send(f":{self.prefix} JOIN {ch.name}")
        if ch.topic:
            self.reply(332, f"{ch.name} :{ch.topic}")
        self.cmd_names(ch.name)

    def channel(self, name):
        return self.server.channels.get(name.lower())

    def cmd_names(self, name):
        ch = self.channel(name)
        users = " ".join(("@" if c in ch.ops else "") + c.nick for c in ch.users) if ch else ""
        self.reply(353, f"* {name} :{users}")
        self.reply(366, f"{name} :End of NAMES list")

    def leave(self, ch, text):
        for c in list(ch.users):
            c.send(f":{self.prefix} {text}")
        ch.users.remove(self)
        ch.ops.discard(self)
        ch.user_keys.pop(self, None)
        if not ch.users:
            self.server.channels.pop(ch.name.lower(), None)

    def cmd_part(self, name, reason=""):
        ch = self.channel(name)
        if ch and self in ch.users:
            self.leave(ch, f"PART {ch.name} :{reason}")

    def gone(self):
        for ch in list(self.server.channels.values()):
            if self in ch.users:
                ch.users.remove(self)
                ch.ops.discard(self)
                ch.user_keys.pop(self, None)
                for c in list(ch.users):
                    c.send(f":{self.prefix} QUIT :gone")
                if not ch.users:
                    self.server.channels.pop(ch.name.lower(), None)

    def cmd_mode(self, name, *change):
        ch = self.channel(name)
        if not change:
            if ch:
                self.reply(324, f"{ch.name} +{ch.modes}")
            return
        if ch:
            for c in list(ch.users):
                c.send(f":{self.prefix} MODE {ch.name} {' '.join(change)}")

    def cmd_topic(self, name, *topic):
        ch = self.channel(name)
        if ch and topic:
            ch.topic = topic[0]
            for c in list(ch.users):
                c.send(f":{self.prefix} TOPIC {ch.name} :{ch.topic}")

    def cmd_kick(self, name, nick, reason=""):
        ch = self.channel(name)
        target = next((c for c in ch.users if c.nick.lower() == nick.lower()), None) if ch else None
        if target and self in ch.ops:
            for c in list(ch.users):
                c.send(f":{self.prefix} KICK {ch.name} {target.nick} :{reason}")
            ch.users.remove(target)
            ch.user_keys.pop(target, None)

    def message(self, cmd, to, text):
        ch = self.channel(to)
        if ch:
            targets = [c for c in ch.users if c is not self]
        else:
            targets = [c for c in self.server.chatters() if c.nick.lower() == to.lower()]
            if not targets:
                self.reply(401, f"{to} :No such nick/channel")
        for c in targets:
            c.send(f":{self.prefix} {cmd} {to} :{text}")

    def cmd_privmsg(self, to, text):
        if text == "!drop":  # a script asks to be disconnected, as by a server that goes down
            log(f"chat {self.addr[1]}: dropped")
            return False
        self.message("PRIVMSG", to, text)

    def cmd_notice(self, to, text):
        self.message("NOTICE", to, text)

    def cmd_utm(self, to, text):
        self.message("UTM", to, text)

    def cmd_atm(self, to, text):
        self.message("ATM", to, text)

    def cmd_list(self, *_p):
        self.reply(321, "Channel :Users Name")
        for ch in self.server.channels.values():
            self.reply(322, f"{ch.name} {len(ch.users)} :{ch.topic}")
        self.reply(323, ":End of LIST")

    def cmd_who(self, what, *_p):
        for c in self.server.chatters():
            if c.nick.lower() == what.lower():
                self.reply(352, f"* {c.user} * {SERVER} {c.nick} H :0 {c.nick}")
        self.reply(315, f"{what} :End of WHO list")

    def cmd_whois(self, nick, *_p):
        c = next((c for c in self.server.chatters() if c.nick.lower() == nick.lower()), None)
        if c:
            self.reply(311, f"{c.nick} {c.user} * * :{c.nick}")
            self.reply(319, f"{c.nick} :" + " ".join(ch.name for ch in self.server.channels.values() if c in ch.users))
        self.reply(318, f"{nick} :End of WHOIS list")

    # keys: of a player (GETKEY / SETKEY), a channel, and a player in a channel
    @staticmethod
    def values(keys, names):
        return "".join("\\" + keys.get(n, "") for n in names.split("\\")[1:])

    def cmd_setkey(self, *p):
        self.keys.update(parse_keys(p[-1]))

    def cmd_getkey(self, nick, cookie, _zero, names):
        for c in self.server.chatters():
            if nick == "*" or c.nick.lower() == nick.lower():
                self.reply(700, f"{c.nick} {cookie} :{self.values(c.keys, names)}")
        self.reply(701, f"{nick} {cookie} :End of GETKEY")

    def cmd_setchankey(self, name, text):
        ch = self.channel(name)
        if ch:
            ch.keys.update(parse_keys(text))
            for c in list(ch.users):
                c.reply(704, f"{ch.name} BCAST :{text}")

    def cmd_getchankey(self, name, cookie, _zero, names):
        ch = self.channel(name)
        self.reply(704, f"{name} {cookie} :{self.values(ch.keys if ch else {}, names)}")

    def cmd_setckey(self, name, nick, text):
        ch = self.channel(name)
        c = next((c for c in ch.users if c.nick.lower() == nick.lower()), None) if ch else None
        if c:
            ch.user_keys.setdefault(c, {}).update(parse_keys(text))
            for other in list(ch.users):
                other.reply(702, f"{ch.name} {c.nick} BCAST :{text}")

    def cmd_getckey(self, name, nick, cookie, _zero, names):
        ch = self.channel(name)
        for c in (ch.users if ch else []):
            if nick == "*" or c.nick.lower() == nick.lower():
                self.reply(702, f"{name} {c.nick} {cookie} :{self.values(ch.user_keys.get(c, {}), names)}")
        self.reply(703, f"{name} {cookie} :End of GETCKEY")


class Server:
    def __init__(self, secret):
        self.secret = secret
        self.games = Games(self.game_changed)
        self.channels = {}
        self.clients = {}  # socket: ListClient or ChatClient
        self.sel = selectors.DefaultSelector()

    def game_changed(self, addr, game):
        for c in list(self.clients.values()):
            if isinstance(c, ListClient):
                try:
                    c.push(addr, game)
                except OSError:
                    pass

    def chatters(self):
        return [c for c in self.clients.values() if isinstance(c, ChatClient) and c.welcomed]

    def sharing(self, client):
        return {c for ch in self.channels.values() if client in ch.users for c in ch.users}

    def run(self, seconds=None):
        udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        udp.bind((HOST, QR2_PORT))
        self.sel.register(udp, selectors.EVENT_READ, "qr2")
        for port, kind in ((LIST_PORT, ListClient), (CHAT_PORT, ChatClient)):
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.bind((HOST, port))
            s.listen()
            self.sel.register(s, selectors.EVENT_READ, kind)
        log(f"listening on {HOST}: QR2 {QR2_PORT}, list {LIST_PORT}, chat {CHAT_PORT}")
        end = time.time() + seconds if seconds else None
        while end is None or time.time() < end:
            self.games.live()  # (drops the games that stopped announcing themselves)
            for key, _ in self.sel.select(1):
                if key.data == "qr2":
                    try:
                        data, addr = udp.recvfrom(4096)
                    except ConnectionResetError:  # (Windows: an earlier answer found no one)
                        continue
                    self.games.packet(udp, data, addr)
                elif isinstance(key.data, type):
                    sock, addr = key.fileobj.accept()
                    client = key.data(self, sock, addr)
                    self.clients[sock] = client
                    self.sel.register(sock, selectors.EVENT_READ, client)
                    log(f"{key.data.__name__} {addr[1]} connected")
                else:
                    self.read(key.fileobj, key.data)

    def read(self, sock, client):
        try:
            data = sock.recv(4096)
            keep = bool(data) and client.data(data)
        except (OSError, ValueError, IndexError, struct.error) as e:
            log(f"{type(client).__name__} {client.addr[1]}: {type(e).__name__} {e}")
            keep = False
        if not keep:
            log(f"{type(client).__name__} {client.addr[1]} closed")
            self.sel.unregister(sock)
            self.clients.pop(sock, None)
            if isinstance(client, ChatClient):
                client.gone()
            sock.close()


def secret_key():
    """The game's secret key, from the exe (the pointer at 0x5f2b48); the title's pointer is at 0x5f2b44."""
    pe = PE(find_exe())
    if pe.s(pe.dd(0x5f2b44)[0]) != TITLE:
        raise SystemExit("not the expected exe (no game title at 0x5f2b44)")
    return pe.s(pe.dd(0x5f2b48)[0]).encode("latin-1")


def main():
    global _log
    path = next((a[6:] for a in sys.argv if a.startswith("--log=")), None)
    if path:
        _log = open(path, "w", encoding="utf-8")
    seconds = next((float(a[10:]) for a in sys.argv if a.startswith("--seconds=")), None)
    Server(secret_key()).run(seconds)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        os._exit(0)

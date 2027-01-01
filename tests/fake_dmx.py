#!/usr/bin/env python3
"""Un faux boîtier de lumière, Art-Net et sACN, pour essayer l'envoi et la réception sans lampe ni réseau.

    python -B tests/fake_dmx.py <port Art-Net> <port sACN> <fichier du compte rendu>

Il vit à 127.0.0.3, à côté de BBFx, et ne parle qu'à ce PC. Il compte et garde ce qu'il reçoit, répond aux recherches
(ArtPoll), et joue lui-même des sources. Ses paquets sont écrits d'après les normes, sans rien reprendre du code de BBFx.
Il obéit aux paquets de texte qui commencent par « BBFX » :

    BBFX report <n>             écrit le compte rendu, une table Lua, avec ce numéro
    BBFX reset                  oublie ce qu'il a reçu
    BBFX group <univers>        suit l'envoi groupé de cet univers sACN
    BBFX watch <canaux>         ce que `track` note de chaque trame, de 0 à 255 : « 3 » le canal 3, « -3 » le même retourné,
                                « 1*4 » leur produit, « 1+4 » leur moyenne ; le canal 1 au départ et après `reset`
    BBFX play <artnet|sacn> <adresse> <vers> <univers> <priorité> <secondes> <valeurs séparées par des virgules> [options] [code]
                                joue une source, quarante trames par seconde ; en sACN, `options` et `code` sont les octets
                                du même nom, et la source finit son flux si `options` vaut « end »
    BBFX show <artnet|sacn> <adresse> <vers> <premier univers> <nombre> <trames> <tenue>
                                joue un show entier, quarante trames par seconde sur tous ses univers : à la trame n, le canal c
                                (à partir de 1) de l'univers u vaut (7 k + 31 u + 3 c) mod 256, où k = n / tenue, sans le reste.
                                Tenue 0 : k n'avance que sur demande. En sACN, <vers> peut être « group » : l'envoi groupé de chaque univers
    BBFX crowd <vers> <univers> <nombre>
                                autant de sources sACN d'un coup, de priorité 255, puis autant de recherches Art-Net venues de ports différents
    BBFX next                   le pas suivant de ces shows-là
    BBFX poll <vers>            demande qui est là, et garde les réponses
    BBFX stop

Sans nouvelles pendant cinq minutes, il s'arrête.
"""
import os
import selectors
import socket
import struct
import sys
import time
import uuid

HERE = "127.0.0.3"
NAME = "Fake box"
ACN = b"\x00\x10\x00\x00ASC-E1.17\x00\x00\x00"

artnet_port, sacn_port, report = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
now = time.perf_counter


def opened(address, port=0):
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 1 << 20)
    s.bind((address, port))
    s.setblocking(False)
    return s


# ── Ce que disent les normes ──

def art(code, rest):
    return b"Art-Net\x00" + struct.pack("<H", code) + rest


def art_dmx(universe, values, sequence):
    """Table 1 et ArtDmx de la norme Art-Net 4 : version 14 octet fort d'abord, univers octet faible d'abord, longueur octet fort d'abord."""
    return art(0x5000, struct.pack(">H", 14) + bytes([sequence, 0]) + struct.pack("<H", universe) + struct.pack(">H", len(values)) + bytes(values))


def art_reply(ip, name, universes):
    out = art(0x2100, socket.inet_aton(ip) + struct.pack("<H", 0x1936))
    out += struct.pack(">H", 1) + bytes([universes[0] >> 8, universes[0] >> 4 & 15]) + b"\x00\xff" + b"\x00" + b"\xd0" + b"\x00\x00"
    out += name.encode().ljust(18, b"\x00") + (name + ", four ports").encode().ljust(64, b"\x00") + b"#0001 [0001] ready".ljust(64, b"\x00")
    out += struct.pack(">H", len(universes)) + bytes([0x80] * len(universes)).ljust(4, b"\x00") + bytes(4) + bytes([0x80] * len(universes)).ljust(4, b"\x00")
    out += bytes(4) + bytes(u & 15 for u in universes).ljust(4, b"\x00")
    out += bytes(3) + bytes(3) + b"\x00" + bytes([2, 0, 0, 0, 0, 3]) + socket.inet_aton(ip) + b"\x01" + b"\x08"
    return out.ljust(239, b"\x00")


def sacn_data(cid, name, priority, universe, values, sequence, options, code, sync=0):
    """Tables 4-1, 6-1 et 7-1 d'E1.31 : trois blocs l'un dans l'autre, chacun avec sa longueur sur douze bits."""
    inner = b"\x02\xa1" + struct.pack(">HHH", 0, 1, len(values) + 1) + bytes([code]) + bytes(values)
    inner = struct.pack(">H", 0x7000 | len(inner) + 2) + inner
    frame = struct.pack(">I", 2) + name.encode().ljust(64, b"\x00") + bytes([priority]) + struct.pack(">H", sync) + bytes([sequence, options]) + struct.pack(">H", universe) + inner
    frame = struct.pack(">H", 0x7000 | len(frame) + 2) + frame
    root = struct.pack(">I", 4) + cid + frame
    return ACN + struct.pack(">H", 0x7000 | len(root) + 2) + root


# ── Ce qu'il reçoit ──

watched = [[1]]


def seen(values):
    """La valeur suivie, d'après `watch`."""
    total = 0.0
    for channels in watched:
        part = 1.0
        for c in channels:
            value = values[abs(c) - 1] / 255 if abs(c) <= len(values) else 0.0
            part *= value if c > 0 else 1.0 - value
        total += part
    return round(255 * total / len(watched))


class Flow:
    def __init__(self):
        self.count = self.tail = self.ended = self.breaks = self.same = 0
        self.least, self.most, self.times, self.track = 9999, 0, [], []
        self.first = self.last = b""
        self.values, self.sequence, self.source, self.longest = b"", None, "", 0.0
        self.name, self.cid, self.priority, self.sync, self.distinct = "", b"", 0, 0, set()

    def take(self, packet, values, sequence, wrap, source, ended=False):
        at = now()
        if self.sequence is not None:
            due = self.sequence % 255 + 1 if wrap else (self.sequence + 1) % 256
            self.breaks += sequence != due
        if self.times:
            self.longest = max(self.longest, at - self.times[-1])
        self.same = self.same + 1 if values == self.values else 1
        self.sequence, self.source, self.last, self.values = sequence, source, packet, values
        self.first = self.first or packet
        self.count += 1
        self.least, self.most = min(self.least, len(values)), max(self.most, len(values))
        self.tail = 0 if any(values) else self.tail + 1
        self.ended = self.ended + 1 if ended else 0
        self.distinct.add(values)
        self.times.append(at)
        self.track.append((at, seen(values)))
        del self.track[:-1200]


flows, others, answers, polls = {}, {}, [], []
signals = 0                     # ArtSync arrivés depuis la dernière trame de valeurs


def hear_artnet(data, source):
    global signals
    if not data.startswith(b"Art-Net\x00") or len(data) < 10:
        others["?"] = others.get("?", 0) + 1
        return
    code = struct.unpack_from("<H", data, 8)[0]
    if code == 0x5000:
        universe, length = struct.unpack_from("<H", data, 14)[0], struct.unpack_from(">H", data, 16)[0]
        signals = 0
        flows.setdefault(f"artnet:{universe}", Flow()).take(data, data[18:18 + length], data[12], True, source[0])
    elif code == 0x2000:
        polls.append(data)
        artnet.sendto(art_reply(HERE, NAME, [0x123, 0x124]), source)
    elif code == 0x2100:
        answers.append((data, source[0]))
    else:
        signals += code == 0x5200
        others[f"{code:04x}"] = others.get(f"{code:04x}", 0) + 1


def hear_sacn(data, source):
    if data[:16] != ACN or len(data) < 49:
        others["?"] = others.get("?", 0) + 1
        return
    kind, frame = struct.unpack_from(">I", data, 18)[0], struct.unpack_from(">I", data, 40)[0]
    if kind == 4 and frame == 2:
        universe = struct.unpack_from(">H", data, 113)[0]
        flow = flows.setdefault(f"sacn:{universe}", Flow())
        flow.name, flow.cid, flow.priority = data[44:108].rstrip(b"\x00").decode(), data[22:38], data[108]
        flow.sync = struct.unpack_from(">H", data, 109)[0]
        flow.take(data, data[126:], data[111], False, source[0], bool(data[112] & 0x40))
    else:
        what = "sacn_sync" if frame == 1 else "sacn_discovery"
        others[what] = others.get(what, 0) + 1
        others[what + "_last"] = data


# ── Ce qu'il joue ──

class Player:
    def __init__(self, words):
        protocol, here, to, universe, priority, seconds, values = words[:7]
        self.sacn, self.to = protocol == "sacn", (to, sacn_port if protocol == "sacn" else artnet_port)
        self.universe, self.priority = int(universe), int(priority)
        self.values = [int(v) for v in values.split(",")]
        self.end = len(words) > 7 and words[7] == "end"
        self.options = 0 if self.end or len(words) <= 7 else int(words[7])
        self.code = int(words[8]) if len(words) > 8 else 0
        self.cid = uuid.uuid5(uuid.NAMESPACE_DNS, here + universe).bytes
        self.name = "Desk " + here
        self.socket = opened(here)
        self.over, self.next, self.sequence = now() + float(seconds), now(), 0

    def step(self):
        """Vrai tant qu'il a quelque chose à jouer."""
        while now() >= self.next:
            if now() >= self.over:
                if self.sacn and self.end:
                    for _ in range(3):
                        self.play(0x40)
                self.socket.close()
                return False
            self.play(self.options)
            self.next += 0.025
        return True

    def play(self, options):
        self.sequence = self.sequence % 255 + 1
        packet = sacn_data(self.cid, self.name, self.priority, self.universe, self.values, self.sequence, options, self.code) if self.sacn else art_dmx(self.universe, self.values, self.sequence)
        self.socket.sendto(packet, self.to)


class Show:
    def __init__(self, words):
        protocol, here, to, first, count, self.left, self.hold = words[0], words[1], words[2], *map(int, words[3:7])
        self.sacn, self.to = protocol == "sacn", None if to == "group" else (to, sacn_port if protocol == "sacn" else artnet_port)
        self.universes = range(first, first + count)
        self.socket = opened(here)
        self.socket.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_IF, socket.inet_aton("127.0.0.1"))    # un envoi groupé reste dans ce PC
        self.name, self.cid = "Show " + here, uuid.uuid5(uuid.NAMESPACE_DNS, "show " + here).bytes
        self.frame, self.asked, self.next = 0, 0, now() + 0.5
        for u in self.universes[:1]:
            self.socket.sendto(b"", self.way(u))        # Windows perd les premiers paquets d'un chemin neuf entre deux programmes

    def way(self, u):
        return self.to or ("239.255.%d.%d" % divmod(u, 256), sacn_port)

    def step(self):
        while now() >= self.next:
            if self.frame == self.left:
                self.socket.close()
                return False
            k, sequence = self.frame // self.hold if self.hold else self.asked, self.frame % 255 + 1
            for u in self.universes:
                start = 7 * k + 31 * u + 3
                values = bytes((start + 3 * c) & 255 for c in range(512))
                try:
                    self.socket.sendto(sacn_data(self.cid, self.name, 100, u, values, sequence, 0, 0) if self.sacn else art_dmx(u, values, sequence), self.way(u))
                except OSError:
                    pass                                    # le réseau du PC change un instant : une trame perdue, comme sur un vrai câble
            self.frame += 1
            self.next += 0.025
        return True


def crowd(to, universe, count):
    s = opened("127.0.0.4")
    s.sendto(b"", (to, sacn_port))
    time.sleep(0.2)
    for i in range(count):
        s.sendto(sacn_data(uuid.uuid4().bytes, f"Crowd {i}", 255, universe, [i % 256], 1, 0, 0), (to, sacn_port))
        if i % 50 == 49:
            time.sleep(0.005)
    s.close()
    for _ in range(count):
        s = opened(HERE)
        s.sendto(art(0x2000, struct.pack(">H", 14) + b"\x00\x00"), (to, artnet_port))
        s.close()


# ── Le compte rendu ──

def lua(value):
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, bytes):
        return '"' + value.hex() + '"'
    if isinstance(value, str):
        return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'
    if isinstance(value, dict):
        return "{" + ",".join(f"[{lua(k)}]={lua(v)}" for k, v in value.items()) + "}"
    if isinstance(value, (list, tuple)):
        return "{" + ",".join(lua(v) for v in value) + "}"
    return repr(value)


def write(number):
    start = now()
    out = {"stamp": number, "others": others, "signals": signals, "polls": len(polls), "poll": polls[-1] if polls else b"", "answers": [{"packet": p, "from": a} for p, a in answers], "flows": {}}
    for name, f in flows.items():
        recent = [t for t in f.times if t > start - 1.0]
        steps = sorted(b - a for a, b in zip(f.times, f.times[1:]))
        out["flows"][name] = {"count": f.count, "least": f.least, "most": f.most, "tail": f.tail, "same": f.same, "ended": f.ended, "breaks": f.breaks, "first": f.first, "last": f.last,
                              "values": list(f.values), "source": f.source, "name": f.name, "cid": f.cid, "priority": f.priority, "sync": f.sync, "distinct": len(f.distinct),
                              "rate": len(recent), "longest": f.longest, "median": steps[len(steps) // 2] if steps else 0.0, "late": steps[int(len(steps) * 0.99)] if steps else 0.0,
                              "age": start - f.times[-1], "span": f.times[-1] - f.times[0], "track": [[round(t - f.times[0], 4), v] for t, v in f.track]}
    with open(report + ".tmp", "w", encoding="utf-8") as file:
        file.write("return " + lua(out))
    for _ in range(200):
        try:
            return os.replace(report + ".tmp", report)
        except PermissionError:         # l'essai est en train de lire le précédent
            time.sleep(0.01)


if os.name == "nt":                     # sur un PC chargé, ses mesures doivent dire le retard de BBFx, pas le sien
    import ctypes
    kernel = ctypes.windll.kernel32
    kernel.GetCurrentProcess.restype = ctypes.c_void_p
    kernel.SetPriorityClass(ctypes.c_void_p(kernel.GetCurrentProcess()), 0x80)
artnet, sacn = opened(HERE, artnet_port), opened(HERE, sacn_port)
ears = selectors.DefaultSelector()
ears.register(artnet, selectors.EVENT_READ, hear_artnet)
ears.register(sacn, selectors.EVENT_READ, hear_sacn)
players, heard, groups = [], now(), None
running = True
while running and now() - heard < 300:
    for key, _ in ears.select(0.005 if players else 0.1):
        while True:
            try:
                data, source = key.fileobj.recvfrom(2048)
            except (BlockingIOError, ConnectionError):
                break
            heard = now()
            if not data.startswith(b"BBFX "):
                key.data(data, source)
                continue
            words = data.decode().split()[1:]
            if words[0] == "report":
                write(int(words[1]))
            elif words[0] == "reset":
                flows.clear(), others.clear(), answers.clear(), polls.clear()
                watched[:] = [[1]]
            elif words[0] == "watch":
                watched[:] = [[int(c) for c in part.split("*")] for part in words[1].split("+")]
            elif words[0] == "group":
                if groups is None:
                    groups = opened("" if os.name == "nt" else "0.0.0.0", sacn_port)
                    ears.register(groups, selectors.EVENT_READ, hear_sacn)
                member = socket.inet_aton("239.255.%d.%d" % divmod(int(words[1]), 256)) + socket.inet_aton("127.0.0.1")
                groups.setsockopt(socket.IPPROTO_IP, socket.IP_ADD_MEMBERSHIP, member)
            elif words[0] == "play":
                players.append(Player(words[1:]))
            elif words[0] == "show":
                players.append(Show(words[1:]))
            elif words[0] == "crowd":
                crowd(words[1], int(words[2]), int(words[3]))
            elif words[0] == "next":
                for player in players:
                    if isinstance(player, Show):
                        player.asked += 1
            elif words[0] == "poll":
                artnet.sendto(b"", (words[1], artnet_port))     # un chemin neuf, comme pour un show
                time.sleep(0.2)
                artnet.sendto(art(0x2000, struct.pack(">H", 14) + b"\x00\x00"), (words[1], artnet_port))
            elif words[0] == "stop":
                running = False
    players = [p for p in players if p.step()]

"""Fabrique les deux nuages de points du pack, en .ply : clouds.py <dossier>. Demande numpy.

Une nef et une rue, montées avec les modèles de models.py, puis relevées comme le ferait un scanner 3D posé à quelques
endroits : seul ce qu'il voit est gardé, d'autant plus serré que c'est proche."""
import math, pathlib, sys
import numpy as np
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import models as M

KEPT = 260000                                   # points de chaque relevé
rng = np.random.default_rng(38)


class Place:
    """Des triangles colorés, et des points déjà semés (un feuillage)."""
    def __init__(self):
        self.triangles, self.colours, self.lights, self.loose, self.loose_colours = [], [], [], [], []

    def add(self, model, colours, at=(0, 0, 0), scale=1.0, turn=0.0, light=0.0):
        """`colours` : une couleur par matière, ou une seule. `light` : part de lumière propre, par matière ou une seule."""
        v = np.array(model.v, float) * scale
        c, s = math.cos(turn), math.sin(turn)
        v = np.stack([v[:, 0] * c + v[:, 2] * s, v[:, 1], -v[:, 0] * s + v[:, 2] * c], 1) + np.array(at, float)
        for part, faces in model.parts.items():
            f = np.array(faces) - 1
            self.triangles.append(v[f])
            self.colours.append(np.tile(np.array(colours[part] if isinstance(colours, dict) else colours, float), (len(f), 1)))
            self.lights.append(np.full(len(f), light.get(part, 0.0) if isinstance(light, dict) else light))

    def sow(self, points, colours):
        self.loose.append(points)
        self.loose_colours.append(colours)

    def points(self, count):
        """Semés selon la surface. Rend places, couleurs, normales, lumière propre."""
        t, c, l = np.concatenate(self.triangles), np.concatenate(self.colours), np.concatenate(self.lights)
        n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
        area = np.linalg.norm(n, axis=1)
        n /= np.maximum(area, 1e-12)[:, None]
        which = rng.choice(len(t), count, p=area / area.sum())
        a, b = np.sqrt(rng.random(count)), rng.random(count)
        p = t[which, 0] * (1 - a)[:, None] + t[which, 1] * (a * (1 - b))[:, None] + t[which, 2] * (a * b)[:, None]
        c, n, l = c[which], n[which], l[which]
        if self.loose:
            q, qc = np.concatenate(self.loose), np.concatenate(self.loose_colours)
            p, c, n, l = np.concatenate([p, q]), np.concatenate([c, qc]), np.concatenate([n, np.zeros_like(q)]), np.concatenate([l, np.zeros(len(q))])
        return p, c, n, l


def scan(p, eyes, wide):
    """Ce que voient ces scanners : pour chaque direction, le point le plus proche."""
    seen = []
    for eye in eyes:
        d = p - np.array(eye)
        far = np.linalg.norm(d, axis=1)
        column = ((np.arctan2(d[:, 0], d[:, 2]) / math.tau + 0.5) * wide).astype(int) % wide
        row = np.clip((np.arcsin(np.clip(d[:, 1] / np.maximum(far, 1e-6), -1, 1)) / math.pi + 0.5) * wide / 2, 0, wide // 2 - 1).astype(int)
        # Une seconde carte, plus grossière, dit ce qui est caché : un mur semé de points laisse passer entre eux.
        cell, small = row * wide + column, (row // 3) * (wide // 3 + 1) + column // 3
        nearest = np.full(small.max() + 1, np.inf)
        np.minimum.at(nearest, small, far)
        kept = np.flatnonzero((far > 0.4) & (far < nearest[small] * 1.02 + 0.06))
        kept = kept[np.argsort(far[kept], kind="stable")]
        _, first = np.unique(cell[kept], return_index=True)
        seen.append(kept[first])
    return np.unique(np.concatenate(seen))


def noise(p, size, seed):
    """Un bruit doux, de 0 à 1."""
    q = p / size
    i = np.floor(q).astype(int)
    f = q - i
    f = f * f * (3 - 2 * f)
    total = np.zeros(len(p))
    for corner in range(8):
        o = np.array([corner & 1, corner >> 1 & 1, corner >> 2])
        h = (i + o) @ np.array([127, 311, 74]) + seed
        value = np.modf(np.abs(np.sin(h * 12.9898) * 43758.5453))[0]
        total += value * np.prod(np.where(o, f, 1 - f), 1)
    return total


def write(path, p, c):
    """PLY binaire : trois nombres et trois octets par point. L'entrée est tournée vers +Z, d'où regarde la vue."""
    p = p * np.array([-1.0, 1.0, -1.0])
    keep = rng.permutation(len(p))[:KEPT]
    rows = np.empty(len(keep), dtype=[("at", "<f4", 3), ("colour", "u1", 3)])
    rows["at"] = p[keep]
    rows["colour"] = np.clip(c[keep] ** (1 / 2.2) * 255 + 0.5, 0, 255)
    head = f"ply\nformat binary_little_endian 1.0\nelement vertex {len(keep)}\n" + "".join(f"property float {a}\n" for a in "xyz")
    head += "".join(f"property uchar {a}\n" for a in ("red", "green", "blue")) + "end_header\n"
    path.write_bytes(head.encode("ascii") + rows.tobytes())
    print(f"{path.name}: {len(keep)} points sur {len(p)}, {path.stat().st_size / 1e6:.1f} Mo")


# ── La nef ──

SPAN, HALF, BAYS = 4.4, 3.3, 9                  # d'un pilier au suivant, demi-largeur, travées
SPRING, CROWN = 8.0, 12.2                       # naissance et clé des voûtes
STONE = (0.55, 0.45, 0.33)
STAINED = [(0.95, 0.12, 0.08), (0.08, 0.2, 0.95), (1.0, 0.62, 0.08), (0.1, 0.7, 0.35), (0.6, 0.1, 0.8)]


def ogive(x, half, low, high):
    """Hauteur d'un arc brisé à cette distance de son milieu."""
    r = (half * half + (high - low) ** 2) / (2 * half)
    return low + math.sqrt(max(r * r - (abs(x) + r - half) ** 2, 0.0))


def nave():
    place = Place()
    pillar, arch, rose = M.gothic_pillar(), M.gothic_arch(), M.rose_window()
    length = BAYS * SPAN
    start = -length / 2
    for i in range(BAYS + 1):
        z = start + i * SPAN
        for s in (-1, 1): place.add(pillar, STONE, (s * HALF, 0, z), 1.36)
    vault = M.Model()
    # Deux berceaux brisés qui se croisent, leurs nervures, et les doubleaux entre les travées.
    for i in range(BAYS):
        z0 = start + i * SPAN
        middle = z0 + SPAN / 2
        def web(u, v, z0=z0, middle=middle):
            x, z = (2 * u - 1) * HALF, z0 + v * SPAN
            return (x, max(ogive(x, HALF, SPRING, CROWN), ogive(z - middle, SPAN / 2, SPRING, CROWN)), z)
        vault.sheet("web", web, 28, 28)
        for s in (-1, 1):
            path = [(s * HALF * (2 * k / 24 - 1), ogive(HALF * (2 * k / 24 - 1), HALF, SPRING, CROWN) - 0.06, z0 + SPAN * k / 24) for k in range(25)]
            vault.tube("rib", path, 0.13, 8)
        for s in (-1, 1): vault.tube("rib", [(s * HALF, ogive(SPAN * (k / 24 - 0.5), SPAN / 2, SPRING, CROWN) - 0.05, z0 + SPAN * k / 24) for k in range(25)], 0.13, 8)
    for i in range(BAYS + 1):
        z = start + i * SPAN
        vault.tube("rib", [(HALF * (2 * k / 32 - 1), ogive(HALF * (2 * k / 32 - 1), HALF, SPRING, CROWN) - 0.1, z) for k in range(33)], 0.22, 10)
    place.add(vault, {"web": (0.62, 0.53, 0.4), "rib": (0.5, 0.4, 0.29)})
    # Bas-côtés : un mur percé de verrières, une par travée.
    for i in range(BAYS):
        z = start + (i + 0.5) * SPAN
        for s in (-1, 1):
            place.add(arch, STONE, (s * (HALF + 3.2), 1.6, z), 1.35, s * math.pi / 2)
            glass = M.Model()
            outline = M.pointed(1.42, 2.0)
            across, up = 5, 9
            for a in range(across):
                for b in range(up):
                    x0, x1, y0, y1 = (a / across - 0.5) * 1.42, ((a + 0.92) / across - 0.5) * 1.42, b / up * 3.2, (b + 0.92) / up * 3.2
                    if y1 > ogive((x0 + x1) / 2, 0.71, 2.0, 3.2): continue
                    glass.flat(f"g{(a * 2 + b * 3 + i) % len(STAINED)}", [(x0, y0, 0), (x1, y0, 0), (x1, y1, 0), (x0, y1, 0)])
            place.add(glass, {f"g{k}": colour for k, colour in enumerate(STAINED)}, (s * (HALF + 3.2), 1.6, z), 1.35, s * math.pi / 2, 1.0)
            wall = M.Model()
            hole = 1.32 * 1.35
            wall.box("w", (-SPAN / 2, 0, -0.25), (SPAN / 2, 1.6, 0.05))
            wall.box("w", (-SPAN / 2, 1.6, -0.25), (-hole, 7.4, 0.05))
            wall.box("w", (hole, 1.6, -0.25), (SPAN / 2, 7.4, 0.05))
            wall.box("w", (-hole, 1.6 + 4.2 * 1.35, -0.25), (hole, 7.4, 0.05))
            place.add(wall, STONE, (s * (HALF + 3.3), 0, z), 1.0, -s * math.pi / 2)
            roof = M.Model()
            roof.sheet("r", lambda u, v, s=s, z=z: (s * (HALF + 3.3 * u), ogive((u - 0.5) * 3.3, 1.65, 5.6, 7.4), z + (v - 0.5) * SPAN), 14, 8)
            place.add(roof, (0.6, 0.5, 0.38))
    ground = M.Model()
    ground.flat("g", [(-HALF - 3.3, 0, start - 1), (-HALF - 3.3, 0, -start + 5), (HALF + 3.3, 0, -start + 5), (HALF + 3.3, 0, start - 1)])
    place.add(ground, (0.36, 0.3, 0.25))
    bench = M.Model()
    bench.box("b", (-1.15, 0.42, -0.2), (1.15, 0.5, 0.2)); bench.box("b", (-1.15, 0.5, -0.24), (1.15, 1.0, -0.18))
    for x in (-1.15, 1.07): bench.box("b", (x, 0, -0.24), (x + 0.08, 0.85, 0.22))
    for i in range(15):
        for s in (-1, 1): place.add(bench, (0.2, 0.09, 0.04), (s * 1.75, 0, start + 9 + i * 1.25))
    # Le fond : un mur, la rose, trois marches et un autel.
    back = -start + 2.6
    end = M.Model()
    end.box("w", (-HALF - 0.4, 0, 0), (HALF + 0.4, 4.6, 0.4)); end.box("w", (-HALF - 0.4, 4.6, 0), (-2.55, 12.4, 0.4)); end.box("w", (2.55, 4.6, 0), (HALF + 0.4, 12.4, 0.4)); end.box("w", (-2.55, 9.9, 0), (2.55, 12.4, 0.4))
    place.add(end, STONE, (0, 0, back))
    names = list(rose.parts)
    place.add(rose, {names[0]: STONE, names[1]: (0.25, 0.45, 1.0)}, (0, 7.2, back), 2.2, math.pi, {names[1]: 1.0})
    altar = M.Model()
    for k in range(3): altar.box("s", (-3.0 + k * 0.3, k * 0.16, -2.6 + k * 0.35), (3.0 - k * 0.3, k * 0.16 + 0.16, 0))
    altar.box("s", (-1.0, 0.48, -1.2), (1.0, 1.45, -0.5)); altar.box("c", (-1.1, 1.45, -1.3), (1.1, 1.52, -0.4))
    for x in (-0.8, -0.5, 0.5, 0.8): altar.lathe("c", [(0.03, 1.52), (0.03, 1.95), (0, 1.95)], 10, (x, 0, -0.85))
    place.add(altar, {"s": (0.6, 0.52, 0.42), "c": (0.9, 0.75, 0.4)}, (0, 0, back))

    p, c, n, own = place.points(7000000)
    seen = scan(p, [(0.2, 1.7, start + 3 + k * 8.2) for k in range(5)] + [(-4.9, 1.7, -8), (4.9, 1.7, 6)], 2400)
    p, c, n, own = p[seen], c[seen], n[seen], own[seen]
    # La lumière vient des verrières de droite, et pose leurs couleurs sur le sol, les bancs et les piliers.
    sun = np.array([0.62, 0.66, -0.42]); sun /= np.linalg.norm(sun)
    t = (HALF + 3.2 - p[:, 0]) / sun[0]
    hit = p + sun * t[:, None]
    bay = np.floor((hit[:, 2] - start) / SPAN)
    x, y = (hit[:, 2] - start - (bay + 0.5) * SPAN) / 1.35, (hit[:, 1] - 1.6) / 1.35
    inside = (np.abs(x) < 0.71) & (y > 0) & (y < 2.0 + 1.2 * np.sqrt(np.clip(1 - np.abs(x) / 0.71, 0, 1))) & (bay >= 0) & (bay < BAYS) & (p[:, 0] < HALF + 2.9)
    lit = np.where(np.abs(n @ sun) > 0.05, np.abs(n @ sun), 0.4) * inside
    tone = np.array(STAINED)[(np.floor((x / 1.42 + 0.5) * 5).astype(int) * 2 + np.floor(y / 3.2 * 9).astype(int) * 3 + bay.astype(int)) % len(STAINED)]
    shade = 0.34 + 0.3 * np.clip(p[:, 1] / CROWN, 0, 1) * (np.abs(n[:, 0]) * 0.5 + 0.5) + 0.16 * noise(p, 0.8, 1) + 0.12 * noise(p, 0.17, 2)
    tiles = np.where(p[:, 1] < 0.02, 0.75 + 0.5 * ((np.floor(p[:, 0] / 0.55) + np.floor(p[:, 2] / 0.55)) % 2), 1.0)
    colour = c * (shade * tiles)[:, None] * 0.9 + (c * 0.6 + 0.35) * tone * (lit * 1.5)[:, None]
    colour = np.where(own[:, None] > 0, c * 1.1, colour)
    return p + rng.normal(0, 0.004, p.shape), colour


# ── La rue ──

def street():
    place = Place()
    front = M.facade()
    wall, frame, pane = M.STONE, "Matter/White Ceramic", "Matter/Neon Cyan"
    tints = [(0.42, 0.16, 0.1), (0.5, 0.4, 0.26), (0.3, 0.32, 0.36), (0.55, 0.3, 0.16), (0.24, 0.28, 0.2), (0.6, 0.52, 0.42)]
    warm = [(1.0, 0.62, 0.22), (0.05, 0.07, 0.11), (1.0, 0.75, 0.4), (0.06, 0.08, 0.13)]
    for i in range(6):
        for s in (-1, 1):
            z, k = -22 + i * 8.6, i * 2 + (s > 0)
            for floor in range(1 + (k * 5 + 1) % 3):
                size = 1.05
                lit = warm[(k + floor * 3) % 4]
                place.add(front, {wall: tints[(k * 5) % 6], frame: (0.6, 0.57, 0.5), pane: lit}, (s * 7.2, floor * 5.0 * size, z), size, -s * math.pi / 2, {pane: 1.0 if lit[0] > 0.5 else 0.3})
    ground = M.Model()
    ground.flat("r", [(-4.4, 0, -30), (-4.4, 0, 30), (4.4, 0, 30), (4.4, 0, -30)])
    for s in (-1, 1):
        a, b = sorted((s * 4.4, s * 7.2))
        ground.box("s", (a, 0, -30), (b, 0.16, 30))
    place.add(ground, {"r": (0.09, 0.09, 0.1), "s": (0.3, 0.29, 0.28)})
    lamps = []
    for i in range(7):
        s, z = (-1 if i % 2 else 1), -25 + i * 8.0
        lamp = M.Model()
        lamp.lathe("p", [(0.16, 0), (0.16, 0.3), (0.07, 0.45), (0.05, 4.4), (0, 4.4)], 12)
        lamp.tube("p", [(-s * 1.1 * math.sin(k / 10 * math.pi / 2), 4.4 + 0.5 * (1 - math.cos(k / 10 * math.pi)) * 0.5, 0) for k in range(11)], 0.035, 8)
        lamp.lathe("l", [(0, 4.5), (0.2, 4.55), (0.26, 4.75), (0.08, 4.92), (0, 4.92)], 16, (-s * 1.1, 0, 0))
        place.add(lamp, {"p": (0.05, 0.06, 0.06), "l": (1.0, 0.72, 0.35)}, (s * 5.0, 0.16, z), 1.0, 0.0, {"l": 1.0})
        lamps.append((s * 3.9, 4.8, z))
    body = lambda m, c: (m.rounded("b", (0, 0.72, 0), (0.88, 0.36, 2.1), 0.22, 4), m.rounded("g", (0, 1.22, -0.15), (0.72, 0.3, 1.1), 0.2, 4),
                         [m.lathe("t", [(0, -0.11), (0.34, -0.11), (0.34, 0.11), (0, 0.11)], 20) for _ in range(1)])
    for i, (s, z, tint) in enumerate(((1, -17, (0.5, 0.03, 0.03)), (1, -11.5, (0.5, 0.5, 0.52)), (-1, -4, (0.03, 0.1, 0.35)), (1, 6, (0.6, 0.42, 0.04)), (-1, 13, (0.06, 0.07, 0.07)), (-1, 18.8, (0.35, 0.36, 0.38)))):
        car = M.Model()
        body(car, tint)
        wheels = M.Model()
        for x in (-0.8, 0.8):
            for d in (-1.3, 1.3): wheels.tube("t", [(x - 0.1, 0.34, d), (x + 0.1, 0.34, d)], 0.34, 20)
        car.parts.pop("t", None)
        place.add(car, {"b": tint, "g": (0.04, 0.05, 0.06)}, (s * 3.3, 0, z))
        place.add(wheels, (0.02, 0.02, 0.02), (s * 3.3, 0, z))
    # Des arbres : un tronc, des branches, et un feuillage semé en boules.
    for i in range(6):
        s, z = (1 if i % 2 else -1), -21 + i * 8.0
        tree = M.Model()
        tree.tube("w", [(0.05 * math.sin(k), k * 0.32, 0.05 * math.cos(k * 1.3)) for k in range(9)], lambda t: 0.15 * (1 - 0.5 * t), 10)
        balls = [np.array([0, 3.6, 0.0])] + [np.array([1.0 * math.cos(a), 3.2 + 0.7 * rng.random(), 1.0 * math.sin(a)]) for a in np.linspace(0, math.tau, 6)[:-1]] + [np.array([0.2, 4.4, 0.1])]
        for ball in balls[1:]: tree.tube("w", [(0, 2.3, 0), tuple(ball * 0.6 + np.array([0, 1.1, 0])), tuple(ball)], 0.045, 6)
        place.add(tree, (0.13, 0.08, 0.05), (s * 5.4, 0.16, z))
        leaves = np.concatenate([b + (lambda d: d / np.linalg.norm(d, axis=1)[:, None] * (0.95 * rng.random(len(d)) ** 0.4)[:, None])(rng.normal(size=(26000, 3))) for b in balls])
        leaves = leaves[noise(leaves + i * 9.0, 0.28, 5) > 0.42]
        green = np.array([0.1, 0.3, 0.06]) + rng.random((len(leaves), 1)) * np.array([0.22, 0.2, 0.04])
        place.sow(leaves + np.array([s * 5.4, 0.16, z]), green)
    wires = M.Model()
    for i in range(6):
        z = -19 + i * 8.0
        wires.tube("w", [((k / 16 * 2 - 1) * 7.1, 7.6 - 0.8 * (1 - (k / 8 - 1) ** 2), z + 1.4 * (k / 16 - 0.5)) for k in range(17)], 0.02, 5)
    place.add(wires, (0.5, 0.45, 0.4))

    p, c, n, own = place.points(7000000)
    seen = scan(p, [(0.4 * (-1) ** k, 1.8, -24 + k * 9.5) for k in range(6)], 2600)
    p, c, n, own = p[seen], c[seen], n[seen], own[seen]
    # Le soir : un ciel bleu, et chaque lampe fait sa flaque de lumière.
    light = np.array([0.16, 0.22, 0.38]) * (0.55 + 0.45 * np.where(n[:, 1] != 0, np.abs(n[:, 1]), 0.6))[:, None]
    for lamp in lamps:
        d = np.array(lamp) - p
        far = np.linalg.norm(d, axis=1)
        facing = np.where((n != 0).any(1), np.abs((n * d).sum(1)) / np.maximum(far, 1e-3), 0.6)
        light = light + np.array([1.0, 0.62, 0.28]) * (9.0 * facing / (1.5 + far ** 2))[:, None]
    grain = 0.65 + 0.4 * noise(p, 0.5, 3) + 0.3 * noise(p, 0.11, 4)
    marks = (p[:, 1] < 0.01) & (np.abs(p[:, 0]) < 0.08) & (np.mod(p[:, 2], 3.0) < 1.6)
    colour = np.where(marks[:, None], 0.8, c) * light * grain[:, None] * 1.5
    colour = np.where(own[:, None] > 0.5, c * 1.15, colour)
    return p + rng.normal(0, 0.004, p.shape), colour


if __name__ == "__main__":
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for name, make in (("nave", nave), ("street", street)): write(out / f"{name}.ply", *make())

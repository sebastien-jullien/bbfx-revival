"""Fabrique les maillages de scène du pack : stage.py <dossier> [nom…]
Écrit un .obj par pièce, la liste de leurs matières (stage.lua), les images des lentilles et cotes.json.
Le Studio fait les .mesh de resources/pack/stage : `bbfx.models.import(from)`, puis `dbg.mesh_save` avec `size` et `parts`, pour chaque ligne de
stage.lua ; bbfx_stage.material doit être chargé, sinon les matières perdent leur nom.
En mètres. Un appareil est dessiné suspendu, au repos : la tête regarde vers -Y, son haut vers -Z. Origine de l'embase :
le dessous de sa platine ; de la lyre : l'axe vertical, au bas de l'embase ; de la tête : l'axe de bascule.
Un accessoire a son origine au sol, ou là où il s'accroche. Une partie `clamp`, `low`, `sling` ne se montre que
dans certaines poses (voir FixtureBodies)."""
import json, math, pathlib, struct, sys, zlib
from contextlib import contextmanager
from math import cos, pi, sin, sqrt, tau
sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from models import Model, add, circle, cross, dot, mul, sub, unit

# ── Repères : une base est faite des images de X, Y et Z ──

UPRIGHT = ((1, 0, 0), (0, 1, 0), (0, 0, 1))
FRONT = ((-1, 0, 0), (0, 0, -1), (0, -1, 0))        # une face dessinée comme on la voit (x à droite, y en haut, z vers soi), posée sur une tête
SIDE = ((0, 0, -1), (0, 1, 0), (1, 0, 0))           # une plaque dessinée en (x, y), épaissie vers +X
FLAT = ((1, 0, 0), (0, 0, -1), (0, 1, 0))           # une plaque posée : y du dessin vers le fond, épaissie vers le haut
def about(axis, degrees):
    c, s = cos(math.radians(degrees)), sin(math.radians(degrees))
    return {"x": ((1, 0, 0), (0, c, s), (0, -s, c)), "y": ((c, 0, -s), (0, 1, 0), (s, 0, c)), "z": ((c, s, 0), (-s, c, 0), (0, 0, 1))}[axis]
def along(way):                                     # l'axe Y du dessin vers `way`
    y = unit(way); x = unit(cross(y, (0, 0, 1) if abs(y[2]) < .9 else (1, 0, 0))); return (x, y, cross(x, y))
def moved(basis, p): return tuple(basis[0][k]*p[0] + basis[1][k]*p[1] + basis[2][k]*p[2] for k in range(3))
def mix(a, b, t): return tuple(p + (q-p)*t for p, q in zip(a, b))

# ── Contours ──

def soften(points, r, steps=1):
    """Arrondit chaque angle d'un contour. `r` : un nombre, ou un par angle."""
    out = []
    for i, p in enumerate(points):
        a, b, k = points[i-1], points[(i+1) % len(points)], r[i] if isinstance(r, (list, tuple)) else r
        if k <= 0: out.append(p); continue
        u, v = (unit((q[0]-p[0], q[1]-p[1], 0))[:2] for q in (a, b)); k = min(k, .499*min(math.dist(p, a), math.dist(p, b)))
        s, e = (p[0]+u[0]*k, p[1]+u[1]*k), (p[0]+v[0]*k, p[1]+v[1]*k)
        for j in range(steps+1):
            t = j/steps; out.append(tuple((1-t)**2*s[m] + 2*t*(1-t)*p[m] + t*t*e[m] for m in (0, 1)))
    return out
def oblong(w, h, r=0.0, steps=2, cx=0.0, cy=0.0):   # un rectangle centré, aux coins ronds
    return soften([(cx-w/2, cy-h/2), (cx+w/2, cy-h/2), (cx+w/2, cy+h/2), (cx-w/2, cy+h/2)], r, steps)
def area(loop): return sum(a[0]*b[1]-b[0]*a[1] for a, b in zip(loop, loop[1:]+loop[:1]))/2
def edge_ways(loop):                                # vers le dehors de la matière, pour un contour direct ou un trou indirect
    out = []
    for a, b in zip(loop, loop[1:]+loop[:1]): d = unit((b[0]-a[0], b[1]-a[1], 0)); out.append((d[1], -d[0]))
    return out
def inset(loop, b):
    ways = edge_ways(loop); out = []
    for i, p in enumerate(loop):
        m, n = ways[i-1], ways[i]; k = b/max(1 + m[0]*n[0] + m[1]*n[1], .35); out.append((p[0]-(m[0]+n[0])*k, p[1]-(m[1]+n[1])*k))
    return out
def triangulate(loops):
    """Triangles (rangs dans la suite de tous les points) d'un contour direct et de ses trous."""
    points = [p for loop in loops for p in loop]; start, rings = 0, []
    for loop in loops: rings.append(list(range(start, start+len(loop)))); start += len(loop)
    side = lambda a, b, c: (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])
    def crosses(a, b, c, d): return side(a, b, c)*side(a, b, d) < -1e-18 and side(c, d, a)*side(c, d, b) < -1e-18
    ring = rings[0]; rest = rings[1:]
    while rest:                                     # chaque trou est relié au contour par la plus courte coupe libre
        walls = [(points[r[i]], points[r[(i+1) % len(r)]]) for r in [ring]+rest for i in range(len(r))]
        pairs = sorted((math.dist(points[a], points[b]), i, k, j) for i, a in enumerate(ring) for k, hole in enumerate(rest) for j, b in enumerate(hole))
        for _, i, k, j in pairs:
            a, b = points[ring[i]], points[rest[k][j]]
            if not any(crosses(a, b, c, d) for c, d in walls): break
        hole = rest.pop(k); ring = ring[:i+1] + hole[j:] + hole[:j+1] + ring[i:]
    out = []
    while len(ring) > 3:
        best = None
        for i in range(len(ring)):
            a, b, c = (points[ring[(i+k) % len(ring)]] for k in (-1, 0, 1))
            if side(a, b, c) <= 1e-14: continue
            if any(q not in (a, b, c) and side(a, b, q) >= -1e-14 and side(b, c, q) >= -1e-14 and side(c, a, q) >= -1e-14 for q in (points[r] for r in ring)): continue
            sharp = side(a, b, c)/max(math.dist(a, b)**2, math.dist(b, c)**2, math.dist(c, a)**2)
            if best is None or sharp > best[0]: best = (sharp, i)
        i = best[1] if best else 0
        out.append((ring[i-1], ring[i], ring[(i+1) % len(ring)])); ring.pop(i)
    return out + [tuple(ring)]

class Piece(Model):
    """Un modèle qui se dessine dans un repère qu'on déplace, une partie par rôle."""
    def __init__(self): super().__init__(); self.basis, self.shift, self.matter, self.cuts = UPRIGHT, (0, 0, 0), {}, {}
    def put(self, p): return add(self.shift, moved(self.basis, p))
    def corner(self, p, uv, n): return super().corner(self.put(p), uv, moved(self.basis, n))
    def face(self, part, a, b, c):
        p, q, r = (self.v[i-1] for i in (a, b, c))
        if dot(cross(sub(q, p), sub(r, p)), cross(sub(q, p), sub(r, p))) > 1e-22: super().face(part, a, b, c)
    @contextmanager
    def at(self, place=(0, 0, 0), basis=UPRIGHT):
        kept = self.basis, self.shift; self.shift = self.put(place); self.basis = tuple(moved(self.basis, k) for k in basis)
        try: yield self
        finally: self.basis, self.shift = kept
    def count(self): return sum(map(len, self.parts.values()))

    def solid(self, part, points, faces, crease=38, closed=True, uv=None):
        """Des faces planes, lissées entre elles sous `crease` degrés. Fermé : retourné s'il est à l'envers."""
        if closed and sum(dot(points[f[0]], cross(points[f[i]], points[f[i+1]])) for f in faces for i in range(1, len(f)-1)) < 0: faces = [f[::-1] for f in faces]
        ways = []
        for f in faces:                             # normale de Newell : juste aussi quand deux points se confondent
            n = (0.0, 0.0, 0.0)
            for i, k in enumerate(f): n = add(n, cross(points[f[i-1]], points[k]))
            ways.append(n)
        key = [tuple(round(x, 6) for x in p) for p in points]; around = {}
        for n, f in zip(ways, faces):
            if dot(n, n) > 1e-22:
                for k in {key[i] for i in f}: around.setdefault(k, []).append(n)
        limit = cos(math.radians(crease)); made = {}
        for n, f in zip(ways, faces):
            if dot(n, n) <= 1e-22: continue
            own, ids = unit(n), []
            for i in f:
                total = (0.0, 0.0, 0.0)
                for other in around[key[i]]:
                    if dot(unit(other), own) >= limit: total = add(total, other)
                total = unit(total); k = (key[i], tuple(round(x, 3) for x in total))
                if k not in made: made[k] = self.corner(points[i], uv(points[i]) if uv else (points[i][0], points[i][2]), total)
                ids.append(made[k])
            for i in range(1, len(ids)-1): self.face(part, ids[0], ids[i], ids[i+1])
    def block(self, part, lo, hi, b=0.0):
        """Une boîte ; `b` : arêtes abattues, au reflet arrondi."""
        lo, hi = tuple(map(min, lo, hi)), tuple(map(max, lo, hi))
        if b <= 0: self.box(part, lo, hi); return
        b = min(b, *(.49*(h-l) for l, h in zip(lo, hi))); ids = {}
        for c in range(8):
            for axis in range(3):
                p = [hi[k]-(b if k != axis else 0) if c >> k & 1 else lo[k]+(b if k != axis else 0) for k in range(3)]
                n = [0, 0, 0]; n[axis] = 1 if c >> axis & 1 else -1; ids[c, axis] = self.corner(tuple(p), (p[(axis+1) % 3], p[(axis+2) % 3]), tuple(n))
        def face(corners):
            p = [self.v[i-1] for i in corners]; n = cross(sub(p[1], p[0]), sub(p[2], p[0])); mean = (0, 0, 0)
            for i in corners: mean = add(mean, self.n[i-1])
            if dot(n, mean) < 0: corners = corners[::-1]
            for i in range(1, len(corners)-1): self.face(part, corners[0], corners[i], corners[i+1])
        for axis in range(3):
            u, v = (axis+1) % 3, (axis+2) % 3
            for s in (0, 1): c = s << axis; face([ids[c, axis], ids[c | 1 << u, axis], ids[c | 1 << u | 1 << v, axis], ids[c | 1 << v, axis]])
            for s in range(4): c = (s & 1) << u | (s >> 1) << v; face([ids[c, u], ids[c, v], ids[c | 1 << axis, v], ids[c | 1 << axis, u]])
        for c in range(8): face([ids[c, 0], ids[c, 1], ids[c, 2]])
    def plate(self, part, outline, z0, z1, b=0.0, holes=(), crease=40, both=True, back=True):
        """Un contour percé, épaissi de z0 à z1 ; `b` : arêtes abattues, devant et (`both`) derrière."""
        loops = [list(outline) if area(outline) > 0 else list(outline)[::-1]] + [list(h) if area(h) < 0 else list(h)[::-1] for h in holes]
        tag = (tuple(map(tuple, loops[0])), len(loops), b); tops = [inset(l, b) if b > 0 else l for l in loops]
        if tag not in self.cuts: self.cuts[tag] = triangulate(tops)
        limit = cos(math.radians(crease))
        for z, s in ((z1, 1), (z0, -1)):
            if s < 0 and not back: continue
            flat = tops if s > 0 or both else loops
            ids = [self.corner((*p, z), p, (0, 0, s)) for l in flat for p in l]
            for t in self.cuts[tag]: self.face(part, *(ids[i] for i in (t if s > 0 else t[::-1])))
        for loop, top in zip(loops, tops):
            ways, count = edge_ways(loop), len(loop)
            for i in range(count):
                j = (i+1) % count; n = ways[i]
                near = lambda o: unit((n[0]+o[0], n[1]+o[1], 0)) if n[0]*o[0]+n[1]*o[1] > limit else (*n, 0)
                na, nb = near(ways[i-1]), near(ways[j]); rows = []
                if b > 0: rows.append((top, z1, (0, 0, 1), (0, 0, 1)))
                rows.append((loop, z1-b, na, nb)); rows.append((loop, z0+(b if both else 0), na, nb))
                if b > 0 and both: rows.append((top, z0, (0, 0, -1), (0, 0, -1)))
                c = [(self.corner((*l[i], z), (l[i][0], z), m), self.corner((*l[j], z), (l[j][0], z), k)) for l, z, m, k in rows]
                for (a1, b1), (a2, b2) in zip(c, c[1:]): self.face(part, a1, a2, b2); self.face(part, a1, b2, b1)
    def turn(self, part, profile, sides=24, crease=38, start=0.0, closed=True, uv=None):
        """Un profil (rayon, hauteur) tourné autour de Y."""
        points, rings = [], []
        for r, y in profile:
            if r < 1e-6: rings.append([len(points)]*sides); points.append((0, y, 0)); continue
            rings.append(list(range(len(points), len(points)+sides))); points += [(r*cos(start+tau*i/sides), y, -r*sin(start+tau*i/sides)) for i in range(sides)]
        faces = []
        for a, b in zip(rings, rings[1:]):
            for i in range(sides):
                j = (i+1) % sides; f = [a[i], a[j], b[j], b[i]]; f = [k for n, k in enumerate(f) if k not in f[:n]]
                if len(f) > 2: faces.append(f)
        if closed:
            for ring, way in ((rings[0], -1), (rings[-1], 1)):
                if len(set(ring)) > 1: faces.append(ring[::way])
        self.solid(part, points, faces, crease, closed, uv)
    def skin(self, part, rings, crease=38, caps=True):
        """Une peau tendue sur des anneaux de même nombre de points."""
        n = len(rings[0]); points = [p for r in rings for p in r]
        faces = [[j*n+i, j*n+(i+1) % n, (j+1)*n+(i+1) % n, (j+1)*n+i] for j in range(len(rings)-1) for i in range(n)]
        if caps: faces += [list(range(n))[::-1], list(range(len(points)-n, len(points)))]
        self.solid(part, points, faces, crease)
    def rod(self, part, a, b, r, sides=8, r2=None, caps=True):
        """Un cylindre d'un point à un autre."""
        with self.at(a, along(sub(b, a))): self.turn(part, [(r, 0), (r if r2 is None else r2, math.dist(a, b))], sides, closed=caps)
    def bend(self, part, path, r, sides=8, smooth=3, caps=True):
        """Un tube qui passe par ces points, aux coudes arrondis."""
        way = [path[0]]
        for i in range(1, len(path)-1):
            a, p, b = path[i-1], path[i], path[i+1]; k = min(math.dist(a, p), math.dist(p, b), r*8)*.45
            s, e = add(p, mul(unit(sub(a, p)), k)), add(p, mul(unit(sub(b, p)), k))
            way += [tuple((1-t)**2*s[m]+2*t*(1-t)*p[m]+t*t*e[m] for m in range(3)) for t in (j/smooth for j in range(smooth+1))]
        self.tube(part, way+[path[-1]], r, sides, caps=caps)
    def strap(self, part, path, width, thick, b=0.0, corner=0.0, steps=4):
        """Un plat de métal plié : le chemin est vu dans le plan XY, la largeur est en Z."""
        way = soften(path, [0]+[corner]*(len(path)-2)+[0], steps) if corner else list(path); left, right = [], []
        for i, p in enumerate(way):
            d = [unit((q[0]-o[0], q[1]-o[1], 0)) for o, q in ([(way[i-1], p)] if i else []) + ([(p, way[i+1])] if i+1 < len(way) else [])]
            n = unit(add(d[0], d[-1])); k = thick/2/max(dot(n, d[0]), .4); left.append((p[0]-n[1]*k, p[1]+n[0]*k)); right.append((p[0]+n[1]*k, p[1]-n[0]*k))
        self.plate(part, right+left[::-1], -width/2, width/2, b)
    def bolt(self, part, place, way, r=.006, h=.004, sides=6):
        with self.at(place, along(way)): self.turn(part, [(r, 0), (r, h)], sides)
    def knob(self, part, place, way, r=.013, h=.016, teeth=5):
        """Une molette à lobes."""
        ring = [(r*(1+.22*cos(teeth*tau*i/(teeth*4)))*cos(tau*i/(teeth*4)), r*(1+.22*cos(teeth*tau*i/(teeth*4)))*sin(tau*i/(teeth*4))) for i in range(teeth*4)]
        x, y, z = along(way)
        with self.at(place, (z, x, y)): self.plate(part, ring, 0, h, h*.18)
    def reach(self):
        """Deux coins vides de part et d'autre de l'origine : l'enregistrement, qui centre et ramène à une taille, garde place et mètres."""
        r = max(abs(x) for p in self.v for x in p); part = next(iter(self.parts)); kept = self.basis, self.shift; self.basis, self.shift = UPRIGHT, (0, 0, 0)
        for s in (-1, 1): Model.face(self, part, *(self.corner((s*r,)*3, (0, 0), (0, 1, 0)) for _ in range(3)))
        self.basis, self.shift = kept
        return 2*r

# ── Matières, par rôle ──

MATTERS = {"body": "Stage/Black", "metal": "Stage/Steel", "clamp": "Stage/Aluminium", "alu": "Stage/Aluminium", "low": "Stage/Black", "sling": "Stage/Steel", "lens": "Stage/Lens", "glass": "Stage/Glass",
           "mirror": "Stage/Mirror", "tube": "Stage/Diffuser", "rubber": "Stage/Rubber"}

# ── Pièces communes des appareils ──

RISE = .045          # du dessous de la platine à l'axe du tube qui porte
def collar(m, x=0.0, z=0.0, wide=.03):
    """Un collier de pont : il serre un tube de 48 mm, couché le long de X, au-dessus de la platine."""
    with m.at((x-wide/2, 0, z), SIDE):
        ring = [(.034*cos(a), RISE+.034*sin(a)) for a in (math.radians(-52+284*i/16) for i in range(17))]
        m.plate("clamp", ring + [(-.017, .001), (.017, .001)], 0, wide, .002, [circle(.0245, 16, 0, RISE)])
    m.rod("clamp", (x, RISE+.012, z-.036), (x, RISE-.022, z-.046), .005, 6); m.block("clamp", (x-.016, RISE-.030, z-.052), (x+.016, RISE-.020, z-.040), .002)
    m.bolt("clamp", (x, 0, z), (0, 1, 0), .010, .008)

def lens_disc(m, part, x, y, z, r, sides=12):
    """Un disque vu de face, qui porte l'image d'une lentille entière."""
    ids = [m.corner((x+r*cos(tau*(i+.5)/sides), y+r*sin(tau*(i+.5)/sides), z), (.5+.42*cos(tau*(i+.5)/sides), .5-.42*sin(tau*(i+.5)/sides)), (0, 0, 1)) for i in range(sides)]
    for i in range(1, sides-1): m.face(part, ids[0], ids[i], ids[i+1])
def cell(m, x, y, z, r=.0108, sides=12):
    """Une optique EREIMUL : collerette, verre de 21,6 mm, pastille noire au centre."""
    n, far = 2*sides, r*1.14
    a = [m.corner((x+far*cos(tau*i/sides), y+far*sin(tau*i/sides), z), (0, 0), (cos(tau*i/sides)*.8, sin(tau*i/sides)*.8, .6)) for i in range(sides)]
    b = [m.corner((x+r*cos(tau*i/sides), y+r*sin(tau*i/sides), z+.0010), (0, 0), (0, 0, 1)) for i in range(sides)]
    for i in range(sides): j = (i+1) % sides; m.face("body", a[i], a[j], b[j]); m.face("body", a[i], b[j], b[i])
    lens_disc(m, "lens", x, y, z+.0011, r, sides)
    with m.at((x, y, z+.0008), ((0, 1, 0), (0, 0, 1), (1, 0, 0))): m.turn("body", [(.0035, 0), (.0032, .0020), (0, .0020)], 8, 50, closed=False)
def bulb(m, part, x, y, z, r, rise, sides=10):
    """Une lentille bombée vers celui qui la regarde."""
    with m.at((x, y, z), ((0, 1, 0), (0, 0, 1), (1, 0, 0))): m.turn(part, [(r, 0), (r*.72, rise*.62), (0, rise)], sides, 70, closed=False)

def mover_base(m, w, h, d):
    m.block("body", (-w/2, -h, -d/2), (w/2, -.004, d/2), .012)
    m.block("body", (-w/2+.03, -.006, -d/2+.03), (w/2-.03, 0, d/2-.03), .003)
    for x in (-1, 1):
        for z in (-1, 1): m.bolt("rubber", (x*(w/2-.03), -.005, z*(d/2-.03)), (0, 1, 0), .014, .007, 8)
        m.bend("rubber", [(x*(w/2-.004), -h*.42, -d*.27), (x*(w/2+.022), -h*.42, -d*.24), (x*(w/2+.022), -h*.42, d*.24), (x*(w/2-.004), -h*.42, d*.27)], .007, 6, 2)
        collar(m, x*w*.27)
    with m.at((0, -h/2, d/2)):                      # afficheur et boutons
        m.block("body", (-w*.27, -h*.30, -.002), (w*.27, h*.30, .004), .003); m.block("glass", (-w*.23, -h*.17, .002), (w*.02, h*.20, .0055), .001)
        for i in range(4): m.bolt("rubber", (w*(.08+.05*(i % 2)), h*(-.08+.18*(i//2)), .003), (0, 0, 1), .006, .004, 6)
    for i, r in enumerate((.013, .013, .013, .016)): m.bolt("metal", (w*(-.3+.2*i), -h*.5, -d/2), (0, 0, -1), r, .005, 10); m.bolt("body", (w*(-.3+.2*i), -h*.5, -d/2-.0045), (0, 0, -1), r*.7, .002, 8)
def mover_yoke(m, inner, thick, drop, top, bottom, sole=.012, bridge=.05):
    """Une fourche : plateau tournant, traverse, deux bras aux bouts ronds."""
    wide = inner/2+thick
    m.turn("body", [(inner*.40, -sole-.004), (inner*.42, -sole), (inner*.42, -.001)], 24)
    m.block("body", (-wide+.006, -sole-bridge, -top/2), (wide-.006, -sole, top/2), .010)
    for s in (-1, 1):
        r = bottom/2; arc = [(r*cos(a), -drop+r*sin(a)) for a in (pi+pi*i/12 for i in range(13))]; shape = arc + [(top/2+.004, -sole-bridge*.8), (top/2-.012, -sole), (-top/2+.012, -sole), (-top/2-.004, -sole-bridge*.8)]
        with m.at((s*(inner/2+thick/2)-thick/2, 0, 0), SIDE): m.plate("body", shape, 0, thick, .008, crease=30)
        with m.at((s*wide, -drop, 0), along((s, 0, 0))): m.turn("body", [(bottom*.36, -.002), (bottom*.36, .004), (bottom*.30, .008)], 16); m.turn("metal", [(.011, .006), (.011, .011)], 6)
        with m.at((s*inner/2, -drop, 0), along((-s, 0, 0))): m.turn("body", [(bottom*.26, -.002), (bottom*.26, .012)], 14)

# ── Appareils de la maison ──

def beam_head():
    base, yoke, head = Piece(), Piece(), Piece()
    mover_base(base, .33, .115, .25); mover_yoke(yoke, .245, .042, .215, .115, .150)
    head.turn("body", [(.066, -.166), (.0665, -.184), (.074, -.1875), (.081, -.184), (.085, -.172), (.086, -.150), (.099, -.118), (.108, -.070), (.111, -.010), (.110, .035), (.103, .040), (.103, .046), (.107, .049), (.105, .062), (.096, .066), (.096, .072), (.099, .076), (.093, .092),
                       (.082, .094), (.082, .100), (.084, .104), (.066, .126), (.040, .139), (0, .143)], 28, 30, closed=False)
    head.turn("glass", [(0, -.183), (.030, -.1805), (.052, -.175), (.0665, -.168)], 28, 60, closed=False)
    for s in (-1, 1): head.rod("body", (s*.095, 0, 0), (s*.1225, 0, 0), .034, 14); head.block("body", (s*.058, -.13, -.045), (s*.100, .055, .045), .012)
    head.turn("metal", [(.0875, -.146), (.0885, -.143), (.0885, -.136), (.0895, -.133)], 28, closed=False)
    return base, yoke, head

def rounded_ring(w, d, r, y, steps=3): return [(x, y, -z) for x, z in oblong(w, d, r, steps)]
def spot_head():
    base, yoke, head = Piece(), Piece(), Piece()
    mover_base(base, .39, .135, .285); mover_yoke(yoke, .315, .050, .31, .145, .185, bridge=.06)
    rings = [rounded_ring(w, d, r, y) for w, d, r, y in ((.205, .195, .07, -.232), (.262, .232, .06, -.215), (.286, .250, .05, -.180), (.290, .254, .05, -.02), (.290, .254, .05, .130), (.276, .240, .05, .175), (.232, .200, .05, .212), (.205, .175, .05, .222))]
    head.skin("body", rings, 32)
    head.turn("body", [(.0765, -.262), (.0770, -.296), (.083, -.301), (.091, -.298), (.094, -.288), (.094, -.262), (.099, -.258), (.099, -.244), (.094, -.240), (.094, -.225)], 28, 30, closed=False)
    head.turn("glass", [(0, -.298), (.036, -.292), (.062, -.281), (.077, -.268)], 28, 60, closed=False)
    for s in (-1, 1):
        for i in range(6): head.block("body", (s*.142, -.150+.021*i, -.085), (s*.1525, -.138+.021*i, .085), .003)
        for i in range(5): head.block("body", (-.095, .078+.017*i, s*.124), (.095, .087+.017*i, s*.133), .002)
        head.rod("body", (s*.14, 0, 0), (s*.1575, 0, 0), .042, 14)
    for x in (-.052, .052):                         # deux ventilateurs, derrière
        with head.at((x, .221, 0)): head.turn("body", [(.046, 0), (.044, .004), (.038, .004), (.036, 0)], 18, closed=False); head.turn("metal", [(.010, .001), (.010, .005), (0, .006)], 8)
        for k in range(3): c, s = cos(pi*k/3), sin(pi*k/3); head.rod("metal", (x-.040*c, .2255, -.040*s), (x+.040*c, .2255, .040*s), .0012, 4)
    return base, yoke, head

def honeycomb(step): return [(0, 0)] + [(step*cos(pi/3*k), step*sin(pi/3*k)) for k in range(6)] + [p for k in range(6) for p in ((2*step*cos(pi/3*k), 2*step*sin(pi/3*k)), (sqrt(3)*step*cos(pi/3*k+pi/6), sqrt(3)*step*sin(pi/3*k+pi/6)))]
def wash_head():
    base, yoke, head = Piece(), Piece(), Piece()
    mover_base(base, .30, .105, .24); mover_yoke(yoke, .335, .036, .235, .095, .115, bridge=.04)
    head.turn("body", [(.139, -.074), (.141, -.092), (.147, -.096), (.153, -.093), (.156, -.084), (.156, -.030), (.150, .000), (.128, .022), (.085, .034), (.085, .050), (.060, .058), (0, .060)], 32, 30, closed=False)
    with head.at((0, 0, 0), FRONT):
        head.plate("body", circle(.1405, 32), .070, .076, back=False)
        for x, y in honeycomb(.0585):
            with head.at((x, y, .076), ((0, 1, 0), (0, 0, 1), (1, 0, 0))): head.turn("mirror", [(.0285, -.0005), (.0285, .006), (.0272, .0072), (.0262, .0020)], 12, closed=False)
            bulb(head, "glass", x, y, .080, .0268, .0085, 12)
    for k in range(18):                             # ailettes du radiateur
        with head.at((0, 0, 0), about("y", 20*k)): head.block("body", (.055, .020, -.0022), (.122, .048, .0022))
    for s in (-1, 1): head.rod("body", (s*.145, 0, 0), (s*.1675, 0, 0), .026, 12)
    return base, yoke, head

def bracket(m, half, drop, wide=.032, thick=.004, corner=.03, over=.03, steps=4):
    """Un étrier plat, serré par deux molettes."""
    m.strap("body", [(half, -drop-over), (half, -thick/2), (-half, -thick/2), (-half, -drop-over)], wide, thick, .0008, corner, steps)
    for s in (-1, 1): m.knob("rubber", (s*(half+thick/2), -drop, 0), (s, 0, 0)); m.bolt("metal", (s*(half-thick/2), -drop, 0), (-s, 0, 0), .009, .006)
def light_base(*places):
    m = Piece()
    for x in places or (0,): collar(m, x)
    return m

def par_led():
    yoke, head = Piece(), Piece(); bracket(yoke, .137, .20, .034)
    head.turn("body", [(.112, -.062), (.114, -.083), (.120, -.0865), (.1255, -.083), (.1255, -.066), (.122, -.060), (.122, .030), (.112, .046), (.075, .056), (.075, .068), (0, .070)], 32, 30, closed=False)
    with head.at((0, 0, 0), FRONT):
        head.plate("body", circle(.1135, 32), .058, .064, back=False)
        for r, n in ((.030, 3), (.082, 9)):
            for k in range(n): bulb(head, "glass", r*cos(tau*k/n+pi/2), r*sin(tau*k/n+pi/2), .064, .0245, .011, 12)
    for k in range(16):
        with head.at((0, 0, 0), about("y", 22.5*k)): head.block("body", (.070, .040, -.002), (.114, .062, .002))
    for s in (-1, 1): head.rod("metal", (s*.118, 0, 0), (s*.135, 0, 0), .010, 8)
    return light_base(), yoke, head

def profile():
    yoke, head = Piece(), Piece(); bracket(yoke, .145, .24, .040, .005)
    head.turn("body", [(.0765, -.360), (.077, -.394), (.086, -.397), (.088, -.390), (.088, -.300), (.094, -.296), (.094, -.262), (.088, -.258), (.088, -.120)], 28, 30, closed=False)
    head.turn("glass", [(0, -.386), (.040, -.379), (.064, -.369), (.077, -.360)], 28, 60, closed=False)
    with head.at((0, 0, 0), FRONT):                 # porte-filtre carré
        head.plate("body", oblong(.198, .198, .008, 1), .392, .402, .001, [circle(.079, 24)]); head.plate("body", oblong(.198, .198, .008, 1), .378, .384, .001, [circle(.079, 24)])
        for s in (-1, 1): head.block("body", (s*.090, -.095, .383), (s*.098, .095, .393))
    head.block("body", (-.098, -.135, -.100), (.098, -.020, .100), .010)
    for k in range(4):                              # quatre couteaux et leur poignée
        with head.at((0, -.078, 0), about("y", 90*k+8)): head.block("metal", (.085, -.0012+.004*(k % 2), -.030), (.138, .0012+.004*(k % 2), .030)); head.block("rubber", (.134, -.006, -.012), (.150, .008, .012), .003)
    head.skin("body", [rounded_ring(w, d, .035, y) for w, d, y in ((.215, .200, -.028), (.245, .225, -.012), (.245, .225, .150), (.215, .195, .185), (.150, .135, .200))], 32)
    for i in range(7):
        for s in (-1, 1): head.block("body", (-.085, .012+.020*i, s*.108), (.085, .021+.020*i, s*.1205), .002); head.block("body", (s*.118, .040+.020*i, -.075), (s*.1295, .049+.020*i, .075), .002) if i < 5 else None
    for s in (-1, 1): head.rod("metal", (s*.118, 0, 0), (s*.143, 0, 0), .012, 8)
    return light_base(), yoke, head

def blinder_2():
    yoke, head = Piece(), Piece(); bracket(yoke, .216, .19, .040)
    with head.at((0, 0, 0), FRONT):
        shape = oblong(.420, .215, .022, 3); bowls = [circle(.0815, 24, s*.095) for s in (-1, 1)]
        head.plate("body", shape, -.020, .062, .005, bowls); head.plate("body", oblong(.412, .207, .02, 3), -.026, -.018, .004)
        for s in (-1, 1):
            with head.at((s*.095, 0, 0), ((0, 1, 0), (0, 0, 1), (1, 0, 0))):
                head.turn("mirror", [(.0815, .060), (.0790, .056), (.068, .030), (.050, .010), (.028, -.002), (.015, -.006)][::-1], 24, 50, closed=False)       # le réflecteur, vu du dedans
                head.turn("body", [(.0815, .061), (.0830, .066), (.0885, .066), (.0900, .061)][::-1], 24, 30, closed=False)
                head.turn("tube", [(.009, -.006), (.011, .010), (.009, .022), (0, .027)], 10, 60)
            for k in (-1, 1): head.rod("metal", (s*.095-.080, k*.030, .064), (s*.095+.080, k*.030, .064), .0014, 5)
        for x, y in ((-.198, .096), (.198, .096), (-.198, -.096), (.198, -.096)): head.bolt("metal", (x, y, .061), (0, 0, 1), .005, .003)
        for i in range(7): head.block("body", (-.17+.05*i, -.085, -.034), (-.16+.05*i, .085, -.024))
    flip(head, "mirror")
    for s in (-1, 1): head.rod("metal", (s*.205, 0, 0), (s*.215, 0, 0), .012, 8)
    return light_base(), yoke, head

def flip(m, part):
    """Une cuvette se regarde du dedans : ses faces et ses normales se retournent."""
    seen = {i for f in m.parts[part] for i in f}
    for i in seen: m.n[i-1] = mul(m.n[i-1], -1)
    m.parts[part] = [f[::-1] for f in m.parts[part]]

def strobe():
    yoke, head = Piece(), Piece(); bracket(yoke, .232, .20, .040, .005)
    with head.at((0, 0, 0), FRONT):
        head.plate("body", oblong(.450, .240, .016, 2), .045, .075, .004, [oblong(.400, .180, .010, 2)])
        head.block("body", (-.222, -.117, -.060), (.222, .117, .046), .010)
        w, n = .200, 12                             # le miroir : une gouttière
        rows = [[head.corner((x, .090*sin(-pi/2+pi*j/n), .048+.0005+.022*(1-cos(-pi/2+pi*j/n))), (x, j/n), unit((0, -.090*.022*sin(-pi/2+pi*j/n), .0081*max(cos(-pi/2+pi*j/n), .05)))) for x in (-w, w)] for j in range(n+1)]
        for a, b in zip(rows, rows[1:]): head.face("mirror", a[0], a[1], b[1]); head.face("mirror", a[0], b[1], b[0])
        head.rod("tube", (-.165, 0, .058), (.165, 0, .058), .0065, 10)
        for s in (-1, 1): head.rod("metal", (s*.163, 0, .058), (s*.196, 0, .058), .0095, 10); head.block("body", (s*.186, -.022, .046), (s*.200, .022, .070), .002)
        for i in range(9): x = -.18+.045*i; head.rod("metal", (x, -.092, .0735), (x, .092, .0735), .0013, 5)
        for i in range(3): y = -.05+.05*i; head.rod("metal", (-.202, y, .0738), (.202, y, .0738), .0013, 5)
        for i in range(8): head.block("body", (-.17+.044*i, -.09, -.068), (-.162+.044*i, .09, -.058))
        for s in (-1, 1): head.rod("metal", (s*.218, 0, 0), (s*.231, 0, 0), .012, 8)
    return light_base(), yoke, head

def bar_18():
    base, yoke, head = Piece(), Piece(), Piece(); long, axis = .505, -.085
    for s in (-1, 1): base.block("body", (s*.30-.055, -.040, -.050), (s*.30+.055, 0, .050), .008); collar(base, s*.30)
    base.block("body", (-.25, -.034, -.022), (.25, -.012, .022), .004)
    yoke.block("body", (-long, -.030, -.040), (long, -.002, .040), .007)
    for s in (-1, 1):
        cheek = [(.040*cos(a), axis+.040*sin(a)) for a in (pi+pi*i/10 for i in range(11))] + [(.040, -.004), (-.040, -.004)]
        with yoke.at((s*long-(.011 if s > 0 else 0), 0, 0), SIDE): yoke.plate("body", cheek, 0, .011, .003, crease=30)
        yoke.bolt("metal", (s*(long+.011 if s > 0 else long), axis, 0), (s, 0, 0), .010, .004)
    with head.at((-.4925, 0, 0), SIDE):             # le profil de la barre, tiré sur toute la longueur
        head.plate("body", soften([(-.037, -.048), (.037, -.048), (.043, -.030), (.040, .018), (.022, .036), (-.022, .036), (-.040, .018), (-.043, -.030)], .005, 1), 0, .985, .003, crease=25)
    for k in range(5): z = -.018+.009*k; head.block("body", (-.47, .034, z-.0014), (.47, .046, z+.0014))
    with head.at((0, 0, 0), FRONT):
        for i in range(18):
            x = (i-8.5)*.0545
            with head.at((x, 0, .048), ((0, 1, 0), (0, 0, 1), (1, 0, 0))): head.turn("body", [(.0268, -.001), (.0268, .006), (.0255, .0072), (.0236, .0010)], 14, 30, closed=False)
            bulb(head, "glass", x, 0, .050, .0240, .0080, 14)
    for s in (-1, 1): head.rod("metal", (s*.490, 0, 0), (s*.497, 0, 0), .016, 10)
    return base, yoke, head, dict(yoke=.040, head=.085)

def pixel_tube(length):
    base, head = Piece(), Piece(); r = .0215
    with head.at((-length/2, 0, 0), along((1, 0, 0))):
        head.turn("tube", [(r, .030), (r, length-.030)], 20, 30, closed=False)
        for a, b in ((0, .032), (length, length-.032)):
            k = 1 if b > a else -1; profile = [(0, a), (r*.80, a), (r*1.03, a+k*.004), (r*1.03, b-k*.003), (r*.99, b)]; head.turn("body", profile if k > 0 else profile[::-1], 20, 30, closed=False)
        for a in (.012, length-.012): head.turn("metal", [(r*1.05, a-.0025), (r*1.05, a+.0025)], 20)
    for s in (-1, 1):
        x = s*length*.27; collar(base, x)
        with base.at((x-.011, 0, 0), SIDE): base.plate("body", [(.0265*cos(a), -.045+.0265*sin(a)) for a in (math.radians(-250+320*i/20) for i in range(21))] + [(.009, -.001), (-.009, -.001)], 0, .022, .0015, [circle(.0222, 20, 0, -.045)])
        base.block("body", (x-.022, -.004, -.018), (x+.022, 0, .018), .001)
    return base, None, head

# ── La gamme EREIMUL, d'après les cotes de leurs plans ──

def ladder(r=0.0):
    """La dalle de 300 mm : cinq barreaux de 30 mm au pas de 60, deux montants de 30 mm qui dépassent de 15. Contour et jours."""
    right = [(.090, -.150)]
    for k in range(-2, 3): y = .06*k; right += [(.090, y-.015), (.150, y-.015), (.150, y+.015), (.090, y+.015)]
    right += [(.090, .150), (.060, .150), (.060, .135)]; left = [(-x, y) for x, y in reversed(right)]
    outline = right + left[:-1] + [(-.090, -.150), (-.060, -.150), (-.060, -.135), (.060, -.135), (.060, -.150)]
    holes = [oblong(.120, .030, 0, 1, 0, .06*k+.03) for k in (-2, -1, 0, 1)]
    return (soften(outline, r), [soften(h, r) for h in holes]) if r else (outline, holes)
PLACES = [(.06*c, -.06*l) for l in range(-2, 3) for c in range(-2, 3)]
def tile(m, z, fine=True):
    """Une dalle vue de face, dont l'avant est à `z` : 19 mm d'épaisseur."""
    outline, holes = ladder(.005 if fine else 0)
    m.plate("body", outline, z-.019, z, .0014 if fine else 0, holes, 50 if fine else 20, both=False)
    for x, y in PLACES:
        if fine: cell(m, x, y, z)
        else:
            q = [m.corner((x+a*.0128, y+b*.0128, z+.0006), (.5+.5*a, .5-.5*b), (0, 0, 1)) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; m.face("lens", q[0], q[1], q[2]); m.face("lens", q[0], q[2], q[3])

def elidy_s():
    yoke, head = Piece(), Piece(); axis, half, thick = -.180, .1575, .003
    # L'étrier : un cadre de plat de 35 mm, 180 mm au-dessus de l'axe et 120 au-dessous, élargi en disque autour de l'axe.
    disc = [(.0375*cos(a), .0375*sin(a)) for a in (math.radians(-55+110*i/8) for i in range(9))]
    cheek = soften([(.0175, -.060), (.0190, -.044), *disc, (.0190, .044), (.0175, .060), (-.0175, .060), (-.0190, .044), *[(-x, -y) for x, y in disc], (-.0190, -.044), (-.0175, -.060)], 0)
    slot = [(k*cos(a), k*sin(a)) for k, span in ((.0265, range(9)), (.0205, range(8, -1, -1))) for a in (math.radians(35+110*i/8) for i in span)]
    for s in (-1, 1):
        with yoke.at((s*half-thick/2, axis, 0), SIDE): yoke.plate("body", cheek, 0, thick, .0005, [slot], 50)
        yoke.bolt("metal", (s*(half+thick/2), axis, 0), (s, 0, 0), .0095, .0012, 12); yoke.bolt("metal", (s*(half+thick/2), axis, 0), (s, 0, 0), .0062, .0065)
        yoke.bolt("metal", (s*(half+thick/2), axis-.0235, 0), (s, 0, 0), .0085, .0015, 12); yoke.knob("rubber", (s*(half+thick/2), axis-.0235, 0), (s, 0, 0), .0095, .0140)
    yoke.strap("body", [(half, axis+.060), (half, -thick/2), (-half, -thick/2), (-half, axis+.060)], .035, thick, .0005, .026, 5)
    yoke.strap("low", [(half, axis-.060), (half, axis-.120+thick/2), (-half, axis-.120+thick/2), (-half, axis-.060)], .035, thick, .0005, .026, 5)
    for x in (-.115, -.028, 0, .028, .115): yoke.bolt("rubber", (x, -thick-.0002, 0), (0, -1, 0), .0068, .0004, 8); yoke.bolt("low", (x, axis-.120+thick, 0), (0, 1, 0), .0068, .0004, 8)
    with head.at((0, 0, 0), FRONT):
        tile(head, .0485)
        head.block("body", (-.153, -.0030, -.0175), (.153, 0, .0300), .0008)                          # la traverse et son boîtier
        head.block("body", (-.100, -.0300, -.0175), (.100, -.0025, .0110), .0015); head.block("metal", (.062, -.0270, -.0179), (.094, -.0060, -.0170))
        for s in (-1, 1):
            with head.at((s*.1545-.0015, 0, 0), SIDE): head.plate("body", circle(.0345, 24), 0, .003, .0005)
            head.block("body", (s*.1200, -.0300, -.0175), (s*.1540, 0, -.0150)); head.bolt("body", (s*.052, 0, .004), (0, 1, 0), .0115, .0030, 14); head.bolt("rubber", (s*.052, .0030, .004), (0, 1, 0), .0080, .0006, 10)
            for y in (-.09, -.03, .03, .09): head.bolt("metal", (s*.075, y, .0296), (0, 0, -1), .0034, .0008, 8); head.bolt("rubber", (s*.075, y, .0484), (0, 0, 1), .0026, .0004, 6)
    return light_base(), yoke, head

def panel(m, z):
    """Neuf dalles, trois traverses, deux rails : l'avant des dalles est à `z`."""
    for l in (1, 0, -1):
        for c in (-1, 0, 1):
            with m.at((.3*c, .3*l, 0)): tile(m, z, False)
        m.block("body", (-.449, .3*l-.0125, z-.029), (.449, .3*l+.0125, z-.019))
    for s in (-1, 1):
        rail = soften([(-.460, -.015), (.4905, -.015), (.4905, .015), (-.460, .015)], [.006, .013, .013, .006], 2)
        with m.at((s*.225-.015, 0, z-.044), ((0, 1, 0), (0, 0, 1), (1, 0, 0))): m.plate("body", rail, 0, .030, 0, crease=50)
        for y in (-.3, 0, .3): m.bolt("metal", (s*.225, y, z-.059), (0, 0, -1), .008, .005)
def elidy_big():
    yoke, head = Piece(), Piece(); axis, half = -.455, .2475
    yoke.strap("body", [(half, axis+.03), (half, -.005), (-half, -.005), (-half, axis+.03)], .046, .009, .0015, .045, 5)
    for s in (-1, 1):
        shape = [(.032*cos(a), .032*sin(a)) for a in (math.radians(-200+220*i/14) for i in range(15))] + [(.023, .070), (-.023, .070)]
        with yoke.at((s*half-.006, axis, 0), SIDE): yoke.plate("body", shape, 0, .012, .002, crease=40)
        yoke.bolt("metal", (s*(half+.006), axis, 0), (s, 0, 0), .012, .008); yoke.rod("rubber", (s*(half+.012), axis, 0), (s*(half+.030), axis-.012, .0), .010, 8); yoke.rod("rubber", (s*(half+.030), axis-.012, 0), (s*(half+.052), axis+.052, 0), .008, 8, .006)
        for y in (-.12, -.20): yoke.bolt("rubber", (s*(half-.0045), y, 0), (-s, 0, 0), .008, .0006, 8)
    with head.at((0, 0, 0), FRONT):
        panel(head, .102)
        head.block("body", (-.100, -.196, -.046), (.100, .196, .043), .004)                            # l'alimentation au dos
        for y in (-.225, .225): head.block("body", (-.226, y-.035, .036), (.226, y+.035, .043), .002)
        for s in (-1, 1):
            head.block("body", (s*.2395, -.045, -.020), (s*.2430, .045, .060), .001); head.rod("metal", (s*.236, 0, 0), (s*.242, 0, 0), .016, 10)
            for y in (-.186, .186): head.bolt("metal", (s*.088, y, -.046), (0, 0, -1), .004, .0015)
        with head.at((-.100, .115, 0), along((-1, 0, 0))): head.turn("body", [(.038, 0), (.037, .003), (.032, .003), (.030, 0)], 20, closed=False); head.turn("metal", [(.009, 0), (.009, .003)], 8)
        for i in range(5): head.bolt("metal" if i else "rubber", (-.076+.038*i, -.196, -.010), (0, -1, 0), .012, .006, 10)
        head.block("glass", (-.060, .1955, -.030), (-.005, .1975, .005)); [head.bolt("rubber", (.02+.016*i, .196, -.012), (0, 1, 0), .005, .003, 6) for i in range(4)]
    return light_base(), yoke, head
def elidy_wall():
    base, head = light_base(-.225, .225), Piece()
    for s in (-1, 1):
        for k in (-1, 1): base.block("clamp", (s*.225+k*.019-.003, -.030, -.013), (s*.225+k*.019+.003, .004, .013), .001)
        base.block("clamp", (s*.225-.022, .000, -.015), (s*.225+.022, .006, .015), .001); base.rod("clamp", (s*.225-.026, -.014, 0), (s*.225+.026, -.014, 0), .005, 6)
        for z in (-.43, .43): base.rod("sling", (s*.225, .002, 0), (s*.225, -.480, z), .0016, 5)
    with head.at((0, 0, 0), FRONT): panel(head, .044)
    return base, None, head

def strip(cells):
    yoke, head = Piece(), Piece(); long, half = .06*cells, .062; axis = -.039
    yoke.strap("body", [(half, axis-.007), (half, -.0015), (-half, -.0015), (-half, axis-.007)], .026, .003, .0005, .014, 5); yoke.bolt("rubber", (0, -.0029, 0), (0, -1, 0), .0065, .0004, 10)
    yoke.knob("rubber", (half+.0015, axis, 0), (1, 0, 0), .0085, .0110, 6); yoke.bolt("metal", (-half-.0015, axis, 0), (-1, 0, 0), .0055, .0070)
    with head.at((0, 0, 0), FRONT):
        e, z = long/2, .036                         # un profilé en U : deux joues, un fond, des bouts en biseau
        cheek = [(-e, z-.020), (e, z-.020), (e, z-.0115), (e-.0115, z), (-e+.0115, z), (-e, z-.0115)]
        for y in (-.015, .0135):
            with head.at((0, y, 0), ((1, 0, 0), (0, 0, 1), (0, -1, 0))): head.plate("body", cheek, -.0015, 0, .0004)
        head.block("body", (-e+.002, -.0136, z-.0198), (e-.002, .0136, z-.0040))
        for i in range(cells): cell(head, (i-(cells-1)/2)*.06, 0, z-.0040)
        side = [(-.060, -.0125), (.060, -.0125), (.060, .026), (.050, .036), (-.050, .036), (-.060, .026)]
        for s in (-1, 1):
            with head.at((0, s*.01590-.0008, 0), ((1, 0, 0), (0, 0, 1), (0, -1, 0))): head.plate("body", side, -.0016, 0, .0004)
            for x, k in ((-.046, .026), (.046, .026), (-.054, .010), (.054, .010)): head.bolt("rubber", (x, s*.0165, k), (0, s, 0), .0032, .0007, 6)
        head.block("body", (-.058, -.0150, -.0125), (.058, .0150, -.0105)); head.block("body", (-.050, -.012, -.0110), (.050, .012, .0165))
        for s in (-1, 1): head.rod("metal", (s*.050, 0, 0), (s*.0605, 0, 0), .006, 8); head.block("body", (s*.058, -.015, -.0125), (s*.0595, .015, .018))
    return light_base(), yoke, head

def pixelidy_s():
    yoke, head = Piece(), Piece(); axis, half = -.031, .0217
    yoke.strap("body", [(half, axis-.005), (half, -.0006), (-half, -.0006), (-half, axis-.005)], .0100, .0012, .0002, .0030, 3)
    bulge = [(x, s*(.0050+.0034*max(0, cos(pi*x/.022)))) for s, span in ((-1, range(-6, 7)), (1, range(6, -7, -1))) for x in (.011*i/6 for i in span)]
    with yoke.at((0, -.0012, 0), FLAT): yoke.plate("body", bulge, 0, .0012, .0002, [circle(.0021, 10)])
    for s in (-1, 1):
        yoke.rod("metal", (s*(half+.0006), axis, 0), (s*(half+.0020), axis, 0), .0040, 10)
        ring = [((.0065 if i % 2 else .0061)*cos(tau*i/32), (.0065 if i % 2 else .0061)*sin(tau*i/32)) for i in range(32)]
        with yoke.at((s*.0236 if s > 0 else -.0291, axis, 0), SIDE): yoke.plate("rubber", ring, 0, .0055, .0004, crease=10)
    z = .0133                                       # l'avant de la bague
    with head.at((0, 0, 0), along((0, -1, 0))):
        head.turn("body", [(.0112, z-.0024), (.0114, z-.0008), (.0135, z-.0003), (.0138, z-.0009), (.0142, z-.0001), (.0176, z), (.0192, z-.0010), (.0198, z-.0028), (.0198, z-.0052), (.0190, z-.0060), (.0198, z-.0064), (.0198, z-.0082), (.0188, z-.0092), (.0130, z-.0094)][::-1], 32, 32, closed=False)
        fins = [(0, -.0180), (.0045, -.0180), (.0048, -.0158), (.0122, -.0158), (.0136, -.0148), (.0136, -.0128)]
        for k in range(7): y = -.0128+.0023*k; fins += [(.0116, y), (.0116, y+.0011), (.0136, y+.0011), (.0136, y+.0023)]
        head.turn("body", fins+[(.0136, z-.0090)], 24, 30, closed=False)
    with head.at((0, 0, 0), FRONT):
        lens_disc(head, "lens", 0, 0, z-.0022, .0113, 24)
        with head.at((0, 0, z-.0024), ((0, 1, 0), (0, 0, 1), (1, 0, 0))): head.turn("body", [(.0040, 0), (.0040, .0014), (.0033, .0020)], 12, 60)
    for s in (-1, 1): head.rod("body", (s*.0128, 0, 0), (s*.0208, 0, 0), .0046, 12); head.block("body", (s*.0120, -.0050, -.0046), (s*.0190, .0020, .0046), .0012)
    return None, yoke, head

# ── Accessoires de scène ──

MATTERS |= {"wood": "Stage/Wood", "deck": "Stage/Deck", "cloth": "Stage/Cloth", "trousers": "Stage/Denim", "shirt": "Stage/Shirt", "dress": "Stage/Dress", "skin": "Stage/Skin", "hair": "Stage/Hair",
            "grille": "Stage/Grille", "brass": "Stage/Brass", "shell": "Stage/Shell", "head": "Stage/Drumhead", "keys": "Stage/Keys", "screen": "Stage/Screen"}

def spline(points, steps=4):
    """Une courbe fermée qui passe par ces points."""
    out, n = [], len(points)
    for i in range(n):
        a, b, c, d = (points[(i+k) % n] for k in (-1, 0, 1, 2))
        for j in range(steps):
            t = j/steps; out.append(tuple(.5*(2*b[m] + (c[m]-a[m])*t + (2*a[m]-5*b[m]+4*c[m]-d[m])*t*t + (3*b[m]-a[m]-3*c[m]+d[m])*t**3) for m in (0, 1)))
    return out
def ring_of(m, part, r, thick, sides=28, y=0.0, wall=6):       # un cercle de tube, couché
    m.tube(part, [(r*cos(tau*i/sides), y, r*sin(tau*i/sides)) for i in range(sides)], thick, wall, closed=True)

def clamp():
    m = Piece(); collar(m); m.parts["alu"] = m.parts.pop("clamp"); return m
def cable():
    """Une guirlande de câble entre deux points d'un pont, à 2 m l'un de l'autre."""
    m = Piece(); n = 22
    for k, (sag, off) in enumerate(((.34, 0), (.27, .012))): m.tube("rubber", [(-1+2*i/n, -sag*(1-(2*i/n-1)**2)*(1+.05*sin(7*i/n+k)), off+.015*sin(9*i/n+k)) for i in range(n+1)], .0055, 6)
    for s in (-1, 1):
        ring_at = (s*.999, .012, .006)
        with m.at(ring_at, along((1, 0, 0))): ring_of(m, "rubber", .014, .003, 10, wall=5)
    return m
def cable_drop():
    """Un câble qui pend de 3 m sous son accroche, sa boucle attachée en bas."""
    m = Piece(); n = 26; path = [(.030*sin(i*.35)*(i/n), -3*i/n, .024*cos(i*.27)*(i/n)) for i in range(n+1)]
    m.tube("rubber", path, .0055, 6); end = path[-1]
    for k in range(3): m.tube("rubber", [(end[0]+.010*k-.01+(.085+.006*k)*sin(tau*i/18), end[1]+.055-(.16+.008*k)*(1-cos(tau*i/18))/2, end[2]+.012*(k-1)+.010*sin(tau*i/9)) for i in range(18)], .0055, 6, closed=True)
    m.block("rubber", (end[0]-.012, end[1]+.030, end[2]-.022), (end[0]+.012, end[1]+.052, end[2]+.022), .003)
    m.rod("body", (end[0]+.075, end[1]-.05, end[2]), (end[0]+.082, end[1]-.13, end[2]+.01), .010, 8); return m
def stand():
    """Un pied à crémaillère de 3,2 m : trépied, mât en trois brins, manivelle, barre en T."""
    m = Piece()
    for k in range(3):
        a = tau*k/3+pi/6; c, s = cos(a), sin(a); foot = (.80*c, .03, .80*s)
        m.rod("body", (.05*c, .62, .05*s), foot, .019, 10); m.rod("body", (.05*c, .20, .05*s), (.46*c, .286, .46*s), .013, 8); m.block("rubber", (foot[0]-.035, 0, foot[2]-.035), (foot[0]+.035, .035, foot[2]+.035), .008)
    m.turn("body", [(.052, .10), (.052, .72)], 14); m.turn("body", [(.040, .06), (.040, 1.55)], 14); m.turn("metal", [(.032, 1.5), (.032, 2.45)], 14); m.turn("metal", [(.024, 2.4), (.024, 3.12)], 12)
    for y in (.60, 1.52, 2.42): m.turn("body", [(.056, y), (.056, y+.07)], 14); m.knob("rubber", (.056, y+.035, 0), (1, 0, 0), .022, .030)
    m.block("body", (-.05, 1.02, .035), (.05, 1.22, .125), .012); m.rod("metal", (0, 1.12, .12), (0, 1.12, .165), .010, 8); m.rod("metal", (0, 1.12, .160), (.15, 1.05, .160), .009, 8); m.rod("rubber", (.15, 1.05, .155), (.15, 1.05, .255), .015, 10)
    m.block("body", (-.05, 3.06, -.05), (.05, 3.14, .05), .010); m.rod("alu", (-.75, 3.165, 0), (.75, 3.165, 0), .0242, 14)
    for s in (-1, 1): m.rod("rubber", (s*.75, 3.165, 0), (s*.772, 3.165, 0), .026, 12)
    return m
def deck_panels(m, w, d, cols, rows, top, thick, part="deck"):
    for i in range(cols):
        for j in range(rows): m.block(part, (-w/2+w*i/cols+.004, top-thick, -d/2+d*j/rows+.004), (-w/2+w*(i+1)/cols-.004, top, -d/2+d*(j+1)/rows-.004))      # arêtes vives : un chanfrein scintillerait de loin
def floor():
    """Un plancher de 10 m sur 8, dessus à zéro : des plateaux de 2 m sur 1, un bandeau noir."""
    m = Piece(); deck_panels(m, 10, 8, 5, 8, 0, .030); m.block("cloth", (-4.99, -.62, -3.99), (4.99, -.031, 3.99), .004)
    for z in (-1, 1): m.block("cloth", (-5.006, -.045, z*4.0-.006), (5.006, -.004, z*4.0+.006))
    for x in (-1, 1): m.block("cloth", (x*5.0-.006, -.045, -4.0), (x*5.0+.006, -.004, 4.0))
    return m
def riser():
    """Un praticable de 2 m sur 1, haut de 40 cm."""
    m = Piece(); deck_panels(m, 1.98, .98, 1, 1, .40, .024)
    for z in (-1, 1): m.block("alu", (-1, .300, z*.4925-.0075), (1, .394, z*.4925+.0075), .003)
    for x in (-1, 1): m.block("alu", (x*.9925-.0075, .300, -.5), (x*.9925+.0075, .394, .5), .003)
    for x in (-1, 0, 1): m.block("alu", (x*.60-.02, .310, -.485), (x*.60+.02, .372, .485), .003)
    for x in (-1, 1):
        for z in (-1, 1): m.rod("alu", (x*.93, .03, z*.43), (x*.93, .372, z*.43), .024, 12); m.rod("rubber", (x*.93, 0, z*.43), (x*.93, .035, z*.43), .028, 12); m.knob("rubber", (x*.93, .335, z*.4999), (0, 0, z), .020, .022)
    return m
def grille_front(m, w, h, z, part="grille"):
    m.plate(part, oblong(w, h, .012, 2), z-.004, z, .002, back=False)
def monitor():
    """Un retour de scène : le haut-parleur regarde le musicien, donc -Z."""
    m = Piece(); w = .60; side = [(-.225, 0), (.200, 0), (.225, .035), (.205, .150), (-.005, .350), (-.060, .350)]
    with m.at((-w/2, 0, 0), SIDE): m.plate("body", soften(side, .010, 2), 0, w, .006, crease=30)
    a, b = (.205, .150), (-.005, .350); d = unit((b[0]-a[0], b[1]-a[1], 0)); mid = ((a[0]+b[0])/2, (a[1]+b[1])/2)      # la face inclinée ; z = -x du dessin
    face_up = (0, d[1], -d[0]); normal = cross((-1, 0, 0), face_up)
    with m.at((0, mid[1], -mid[0]), ((-1, 0, 0), face_up, normal)):
        grille_front(m, .56, .265, .006)
        for x in (-.26, .26):
            for y in (-.115, .115): m.bolt("metal", (x, y, .006), (0, 0, 1), .006, .002, 8)
        m.block("metal", (-.030, -.118, .006), (.030, -.104, .008))
    for s in (-1, 1): m.block("rubber", (s*.3005, .12, -.06), (s*.297, .20, .06), .001); m.bend("rubber", [(s*.302, .165, -.045), (s*.315, .165, -.035), (s*.315, .165, .035), (s*.302, .165, .045)], .007, 6, 2)
    return m
def amp():
    """Un ampli de guitare : un combo sur ses pieds."""
    m = Piece(); w, h, d = .66, .52, .27
    m.block("body", (-w/2, .015, -d/2), (w/2, .015+h, d/2-.028), .014)
    with m.at((0, .015+h/2, d/2-.028)):
        m.plate("body", oblong(w, h, .018, 3), 0, .028, .007, [oblong(w-.075, h-.155, .010, 2, 0, -.035)])
        with m.at((0, -.035, 0)): m.plate("grille", oblong(w-.075, h-.155, .010, 2), .001, .012, 0, back=False)
        m.block("metal", (-w/2+.040, h/2-.075, .026), (w/2-.040, h/2-.030, .0295), .001)
        for i in range(8): m.bolt("rubber", (-.225+.057*i, h/2-.052, .029), (0, 0, 1), .0115, .013, 12)
        m.bolt("screen", (.250, h/2-.052, .029), (0, 0, 1), .006, .005, 8); m.block("metal", (-w/2+.055, h/2-.120, .013), (-w/2+.145, h/2-.098, .016), .001)
    for x in (-1, 1):
        for y in (0, 1):
            for z in (-1, 1): m.block("metal", (x*(w/2+.002)-.020*(x > 0), .013+y*(h-.018), z*(d/2-.002)-.020*(z > 0)), (x*(w/2+.002)+.020*(x < 0), .035+y*(h-.018), z*(d/2-.002)+.020*(z < 0)), .004)
        for z in (-1, 1): m.rod("rubber", (x*(w/2-.05), 0, z*(d/2-.05)), (x*(w/2-.05), .018, z*(d/2-.05)), .018, 10)
    m.strap("rubber", [(-.12, .015+h), (-.095, .015+h+.030), (.095, .015+h+.030), (.12, .015+h)], .028, .008, .002, .02, 3); return m
def microphone(m, place, way):
    with m.at(place, along(way)): m.turn("body", [(.010, -.16), (.0115, -.155), (.0165, -.035), (.0205, -.024)], 12, 40); m.turn("metal", [(.0215, -.024), (.0215, -.017)], 14); m.turn("grille", [(.0215, -.017), (.0255, .002), (.0235, .020), (.0145, .031), (0, .034)], 14, 60)
def mic_stand(high=1.52, m=None):
    m = m or Piece(); m.turn("body", [(.135, 0), (.135, .012), (.120, .020), (.030, .028), (.016, .050)], 28); m.rod("metal", (0, .04, 0), (0, .98, 0), .0105, 10); m.rod("body", (0, .90, 0), (0, 1.02, 0), .0155, 12); m.rod("metal", (0, 1.0, 0), (0, high-.09, 0), .008, 10)
    top = (0, high-.09, 0); m.rod("rubber", top, add(top, (0, .035, .012)), .013, 10); way = unit((0, .42, -.90)); microphone(m, (0, high, -.080), way)
    m.tube("rubber", [(0, high-.075, .060), (0, high-.13, .085), (.012, high-.28, .050), (.012, 1.0, .018), (.016, .7, -.016), (-.014, .4, .016), (.014, .16, .018), (.03, .035, .10), (.10, .007, .22), (.28, .007, .30), (.42, .007, .22), (.55, .007, .30)], .0038, 5); return m
def stool():
    """Un tabouret de bar : l'assise est à 70 cm."""
    m = Piece(); m.turn("cloth", [(.150, .640), (.168, .655), (.170, .680), (.155, .698), (.120, .703), (0, .703)], 24, 45); m.turn("body", [(.13, .625), (.155, .641)], 24)
    for k in range(4): a = tau*k/4+pi/4; m.rod("metal", (.105*cos(a), .635, .105*sin(a)), (.205*cos(a), .012, .205*sin(a)), .0105, 10); m.rod("rubber", (.203*cos(a), .025, .203*sin(a)), (.207*cos(a), 0, .207*sin(a)), .014, 10)
    ring_of(m, "metal", .172, .008, 28, .245); ring_of(m, "metal", .128, .006, 24, .50); return m

ELECTRIC = [(0, -.158), (.095, -.155), (.150, -.105), (.155, -.040), (.125, .035), (.128, .100), (.158, .165), (.150, .212), (.112, .205), (.080, .150), (.040, .132), (-.035, .135), (-.082, .175), (-.112, .245), (-.152, .262), (-.168, .215), (-.142, .120), (-.130, .045), (-.162, -.030), (-.160, -.105), (-.098, -.155)]
ACOUSTIC = [(0, -.240), (.095, -.232), (.168, -.180), (.188, -.100), (.160, -.020), (.122, .045), (.122, .110), (.138, .165), (.118, .222), (.060, .245), (0, .248)]
def guitar_shape(m, acoustic=False):
    """Une guitare dans son repère : le manche monte en Y, la table regarde +Z, origine au chevalet."""
    if acoustic:
        shape = spline(ACOUSTIC + [(-x, y) for x, y in ACOUSTIC[-2:0:-1]], 3); m.plate("wood", shape, -.098, .0, .004, crease=50)
        m.plate("rubber", circle(.049, 20, 0, .105), -.001, .0010, back=False); m.block("body", (-.075, -.052, 0), (.075, -.024, .010), .003); neck, top = .245, .62; z = .010
    else:
        m.plate("shell", spline(ELECTRIC, 3), -.044, .0, .006, crease=50); m.plate("body", spline([(.05, -.12), (.11, -.10), (.12, -.03), (.085, .05), (.075, .115), (.035, .125), (-.055, .125), (-.06, .06), (-.045, -.02), (.02, -.05)], 3), 0, .002, back=False)
        for y in (-.012, .046, .098): m.block("metal", (-.042, y-.009, .001), (.042, y+.009, .010), .002)
        m.block("metal", (-.045, -.062, 0), (.045, -.030, .013), .003); neck, top = .09, .635; z = .010
        for x, y in ((.075, -.045), (.095, -.080), (.060, -.092)): m.bolt("rubber", (x, y, .002), (0, 0, 1), .010, .012, 12)
    m.skin("wood", [[(x, y, k) for x, k in ((-w, 0), (-w*.72, -deep), (w*.72, -deep), (w, 0))] for y, w, deep in ((neck-.05, .028, .020), (top, .0215, .014))], 60); m.block("body", (-.0265, neck-.05, 0), (.0265, top, .006), .001)
    for i in range(1, 19):                          # les frettes, au demi-ton
        y = top-.675*(1-2**(-i/12))
        if y > neck-.02: m.block("metal", (-.0235, y-.0008, .005), (.0235, y+.0008, .0072))
    m.plate("wood", spline([(-.022, top-.005), (-.036, top+.045), (-.037, top+.145), (-.010, top+.172), (.030, top+.160), (.036, top+.045), (.022, top-.005)], 3), -.016, -.002, .002, crease=50)
    for i in range(3):
        for s in (-1, 1): m.rod("metal", (s*.034, top+.045+.042*i, -.009), (s*.056, top+.045+.042*i, -.009), .0045, 6); m.block("metal", (s*.050, top+.038+.042*i, -.013), (s*.066, top+.052+.042*i, -.005), .002)
    for i in range(6): x = -.0175+.007*i; m.rod("metal", (x*1.35, -.038, .0125), (x, top, .0078), .0005, 3, caps=False)
def guitar():
    """Une guitare électrique debout sur son petit pied."""
    m = Piece()
    with m.at((0, .30, .02), about("x", -12)): guitar_shape(m)
    for s in (-1, 1): m.rod("body", (0, .30, -.13), (s*.20, .010, .11), .008, 8); m.rod("rubber", (s*.085, .118, .010), (s*.085, .132, .085), .011, 8); m.rod("body", (s*.085, .125, .01), (0, .20, -.08), .007, 6)
    m.rod("body", (0, .30, -.13), (0, .010, -.26), .008, 8); m.rod("body", (0, .30, -.13), (0, .62, -.115), .007, 8); m.rod("rubber", (-.045, .62, -.100), (.045, .62, -.100), .009, 8); return m

def drum(m, at, way, r, deep, part="shell", lugs=6, sides=28):
    """Un fût, ses deux cercles et ses peaux. `way` : vers la peau de frappe."""
    with m.at(at, along(way)):
        m.turn(part, [(r, -deep/2+.012), (r, deep/2-.012)], sides, closed=False)
        for s in (-1, 1):
            hoop = [(r-.001, s*(deep/2-.022)), (r+.007, s*(deep/2-.022)), (r+.007, s*(deep/2+.004)), (r-.004, s*(deep/2+.005)), (r-.006, s*deep/2), (r-.006, s*(deep/2-.004))]; m.turn("metal", hoop if s > 0 else hoop[::-1], sides, closed=False)
            skin = [(r-.005, s*(deep/2-.002)), (0, s*(deep/2-.001))]; m.turn("head", skin if s > 0 else skin[::-1], sides, closed=False)
        for k in range(lugs): a = tau*(k+.5)/lugs; m.rod("metal", ((r+.011)*cos(a), -deep/2+.010, (r+.011)*sin(a)), ((r+.011)*cos(a), deep/2-.010, (r+.011)*sin(a)), .0035, 5); m.block("metal", ((r+.006)*cos(a)-.007, -.016, (r+.006)*sin(a)-.007), ((r+.006)*cos(a)+.007, .016, (r+.006)*sin(a)+.007), .002)
def cymbal(m, at, way, r):
    with m.at(at, along(way)): m.turn("brass", [(r, -.022), (r, -.0212), (r*.62, -.007), (r*.22, 0), (r*.17, .010), (r*.08, .017), (0, .018)], 36, 25, closed=False); m.turn("brass", [(0, .0165), (r*.08, .0155), (r*.17, .0085), (r*.22, -.0015), (r*.62, -.0085), (r, -.022)], 36, 25, closed=False); m.rod("metal", (0, -.03, 0), (0, .045, 0), .004, 6); m.bolt("rubber", (0, .018, 0), (0, 1, 0), .012, .010, 8)
def tripod(m, x, z, high, spread=.24, r=.011):
    for k in range(3): a = tau*k/3+.4; m.rod("metal", (x+.012*cos(a), .26, z+.012*sin(a)), (x+spread*cos(a), .010, z+spread*sin(a)), .008, 6); m.rod("rubber", (x+spread*.99*cos(a), .015, z+spread*.99*sin(a)), (x+spread*1.04*cos(a), .003, z+spread*1.04*sin(a)), .011, 6)
    m.rod("metal", (x, .08, z), (x, high*.62, z), r, 8); m.rod("metal", (x, high*.6, z), (x, high, z), r*.75, 8); m.rod("body", (x, high*.58, z), (x, high*.62, z), r*1.5, 8)
def drums():
    """Une batterie complète. Le batteur regarde le public (+Z) ; sa main droite est vers -X."""
    m = Piece(); drum(m, (0, .290, .27), (0, 0, -1), .280, .43, lugs=8, sides=36)
    for s in (-1, 1): m.rod("metal", (s*.265, .22, .36), (s*.36, .008, .44), .009, 8); m.rod("rubber", (s*.352, .025, .433), (s*.365, 0, .445), .013, 8)
    for x, r, way in ((.175, .150, (.10, .93, -.36)), (-.185, .165, (-.10, .93, -.36))): drum(m, (x, .80, .20), way, r, .20); m.rod("metal", (x*.45, .55, .26), (x*.45, .82, .26), .011, 8); m.rod("metal", (x*.45, .80, .26), (x*.72, .80, .225), .009, 6)
    drum(m, (.24, .600, -.22), (.05, .99, -.10), .178, .14, "metal", 8); tripod(m, .24, -.22, .50, .23)
    for k in range(3): a = tau*k/3; m.rod("metal", (.24, .47, -.22), (.24+.165*cos(a), .525, -.22+.165*sin(a)), .006, 6)
    drum(m, (-.50, .440, -.12), (.03, .99, -.10), .205, .37)
    for k in range(3): a = tau*k/3+.5; x, z = -.50+.222*cos(a), -.12+.222*sin(a); m.rod("metal", (x, .02, z), (x, .56, z), .006, 6); m.rod("rubber", (x, 0, z), (x, .03, z), .011, 8)
    tripod(m, .62, -.06, .98); cymbal(m, (.62, .905, -.06), (0, 1, 0), .178)
    with m.at((.62, .872, -.06), about("x", 180)): cymbal(m, (0, 0, 0), (0, 1, 0), .178)
    for x, z, y, r, way in ((.50, .42, 1.30, .205, (-.12, .92, -.36)), (-.60, .36, 1.06, .255, (.10, .95, -.28))): tripod(m, x, z, y, .28); cymbal(m, (x, y, z), way, r)
    m.block("metal", (-.045, .006, -.20), (.045, .020, .06), .003)
    with m.at((0, .02, -.20), about("x", -24)): m.block("metal", (-.038, 0, 0), (.038, .012, .25), .003)
    m.rod("metal", (0, .10, .055), (0, .30, .030), .005, 6); m.rod("head", (0, .30, .015), (0, .30, .050), .022, 10)
    for s in (-1, 1): m.rod("metal", (s*.06, .01, .055), (s*.06, .10, .055), .008, 6)
    m.rod("metal", (-.06, .10, .055), (.06, .10, .055), .006, 6); return m
def drum_stool(m, at):
    with m.at(at): m.turn("cloth", [(.145, .435), (.165, .450), (.165, .485), (.145, .502), (0, .505)], 24, 45); tripod(m, 0, 0, .44, .22, .013)

def keyboard():
    """Un clavier de 61 touches sur son pied en X. Le musicien est du côté -Z."""
    m = Piece(); y, w, d = .90, .96, .31
    m.block("body", (-w/2, y, -d/2), (w/2, y+.075, d/2), .010); m.block("body", (-w/2+.03, y+.070, -.025), (w/2-.03, y+.092, d/2-.015), .006)
    m.block("keys", (-.415, y+.066, -d/2+.004), (.415, y+.082, -.026), .003)
    for i in range(1, 36): x = -.415+.830*i/36; m.block("rubber", (x-.0007, y+.080, -d/2+.003), (x+.0007, y+.0824, -.026))
    for i in range(36):
        if i % 7 not in (2, 6) and i < 35: x = .415-.830*(i+1)/36; m.block("rubber", (x-.0065, y+.080, -.110), (x+.0065, y+.092, -.026), .002)
    m.block("screen", (-.09, y+.091, .035), (.09, y+.0935, .095))
    for i in range(8): m.bolt("metal", (-.38+.032*i, y+.091, .065), (0, 1, 0), .009, .012, 10); m.block("rubber", (.13+.034*i, y+.091, .05), (.154+.034*i, y+.096, .08), .002)
    for z in (-.11, .11):
        for s in (-1, 1): m.rod("body", (s*.36, .02, z), (-s*.36, y-.012, z), .015, 10)
        for s in (-1, 1): m.rod("rubber", (s*.36, .02, z*1.7), (s*.36, .02, z*.3), .018, 10)
    for s in (-1, 1): m.rod("body", (s*.36, .02, -.19), (s*.36, .02, .19), .015, 10); m.rod("body", (s*.36, y-.012, -.15), (s*.36, y-.012, .15), .015, 10)
    m.rod("metal", (0, .455, -.125), (0, .455, .125), .012, 10); return m
def dj():
    """Un pupitre : deux platines, une table de mixage, un ordinateur, une façade tendue. Le musicien est du côté -Z."""
    m = Piece(); top = .95
    m.block("body", (-.95, top-.045, -.36), (.95, top, .36), .008)
    with m.at((0, 0, .33)): m.plate("cloth", oblong(1.86, .86, .02, 2, 0, .455), 0, .020, .006)
    for x in (-1, 1): m.block("body", (x*.93-.018, 0, -.34), (x*.93+.018, top-.045, .33), .006); m.block("alu", (x*.90-.012, .03, .350), (x*.90+.012, .88, .356), .002)
    m.block("alu", (-.89, .865, .350), (.89, .885, .356), .002); m.block("alu", (-.89, .030, .350), (.89, .050, .356), .002)
    for s in (-1, 1):
        with m.at((s*.42, top, -.03)):
            m.block("body", (-.16, .012, -.205), (.16, .105, .205), .010)
            with m.at((0, .105, -.045)): m.turn("metal", [(.112, 0), (.112, .014), (.104, .020)], 32); m.turn("rubber", [(.100, .019), (.098, .0225), (.028, .0225)], 32); m.turn("screen", [(.027, .021), (.027, .0232)], 16)
            with m.at((0, .105, .135), about("x", 14)): m.block("body", (-.115, 0, -.045), (.115, .020, .060), .004); m.block("screen", (-.100, .0195, -.034), (.100, .0215, .050))
            for i in range(4): m.bolt("screen" if i < 1 else "rubber", (-.135, .105, -.17+.045*i), (0, 1, 0), .012, .006, 12)
            m.block("rubber", (.133, .1045, -.16), (.141, .107, .06)); m.block("metal", (.124, .106, -.075), (.150, .116, -.055), .003)
    with m.at((0, top, -.03)):
        m.block("body", (-.135, .012, -.205), (.135, .105, .205), .010)
        for i in range(4):
            x = -.090+.060*i
            for j in range(4): m.bolt("rubber", (x, .105, .165-.055*j), (0, 1, 0), .0095, .016, 10)
            m.block("rubber", (x-.003, .1045, -.13), (x+.003, .1065, -.045)); m.block("metal", (x-.012, .106, -.085-.012*(i % 3)), (x+.012, .118, -.073-.012*(i % 3)), .003); m.block("screen", (x+.017, .1045, -.12), (x+.022, .1065, -.02))
        m.block("rubber", (-.05, .1045, -.168), (.05, .1065, -.162)); m.block("metal", (-.008, .106, -.180), (.008, .118, -.150), .003)
    with m.at((-.765, top+.14, .05), about("y", -24)):
        m.block("alu", (-.165, 0, -.115), (.165, .014, .115), .004); m.block("rubber", (-.15, .0135, -.02), (.15, .0150, .09))
        with m.at((0, .010, .112), about("x", 18)): m.block("alu", (-.165, 0, 0), (.165, .225, .007), .003); m.block("screen", (-.155, .010, -.0012), (.155, .215, .001))
        for s in (-1, 1): m.rod("body", (s*.12, -.14, .08), (s*.12, 0, -.05), .006, 6)
    m.bend("rubber", [(.74, top+.015, -.02), (.72, top+.030, .08), (.80, top+.030, .13), (.88, top+.030, .08), (.86, top+.015, -.02)], .011, 8, 3)
    for x in (.74, .86): m.rod("rubber", (x-.02, top+.032, -.045), (x+.012, top+.032, -.045), .036, 14)
    return m
def fogger():
    """Une machine à brouillard, le bec vers +Z."""
    m = Piece(); m.block("body", (-.145, .035, -.27), (.145, .230, .17), .012); m.block("metal", (-.095, .075, .168), (.095, .190, .176), .003)
    with m.at((0, .132, .172), along((0, 0, 1))): m.turn("metal", [(.034, 0), (.034, .018), (.020, .026), (.014, .060), (.0095, .060), (.0095, .010)], 16, 30, closed=False)
    for s in (-1, 1): m.block("body", (s*.152-.004, .02, -.10), (s*.152+.004, .20, .02), .002); m.knob("rubber", (s*.156, .13, -.04), (s, 0, 0), .020, .020)
    m.block("body", (-.156, .012, -.13), (.156, .022, .05), .003)
    for x in (-.11, .11):
        for z in (-.22, .12): m.rod("rubber", (x, 0, z), (x, .037, z), .016, 10)
    m.bend("rubber", [(-.10, .228, -.10), (-.085, .268, -.10), (.085, .268, -.10), (.10, .228, -.10)], .011, 8, 3)
    m.block("glass", (-.12, .055, -.272), (-.02, .205, -.262), .004); m.block("screen", (.02, .150, -.2725), (.11, .190, -.268))
    for i in range(4): m.bolt("rubber", (.03+.024*i, .125, -.270), (0, 0, -1), .008, .005, 10); m.bolt("metal", (.03+.024*i, .080, -.270), (0, 0, -1), .010, .004, 10)
    for i in range(9): m.block("rubber", (.1445, .07+.015*i, .03), (.1462, .076+.015*i, .13)); m.block("rubber", (-.1462, .07+.015*i, .03), (-.1445, .076+.015*i, .13))
    return m

# ── Silhouettes ──
# Un squelette de bonnes proportions, des masses fondues ensemble, puis une peau tendue dessus (surface nets).

def round_cone(a, b, ra, rb):
    d = sub(b, a); k = 1/max(dot(d, d), 1e-9)
    def far(p):
        q = sub(p, a); t = dot(q, d)*k; t = 0 if t < 0 else 1 if t > 1 else t
        return math.dist(p, (a[0]+d[0]*t, a[1]+d[1]*t, a[2]+d[2]*t)) - ra - (rb-ra)*t
    return far
def egg(c, basis, r):
    x, y, z = basis; rx, ry, rz = (1/k for k in r); low = min(r)
    def far(p):
        q = sub(p, c); a, b, d = dot(q, x)*rx, dot(q, y)*ry, dot(q, z)*rz; k = sqrt(a*a+b*b+d*d); g = sqrt((a*rx)**2+(b*ry)**2+(d*rz)**2)
        return k*(k-1)/g if g > 1e-6 else -low
    return far
def chain(points, radii):
    """Des os bout à bout, sans bosse à l'articulation."""
    return melted([round_cone(*pair, *thick) for pair, thick in zip(zip(points, points[1:]), zip(radii, radii[1:]))], .010)
def melted(shapes, k=.03):
    def far(p):
        d = 1e9
        for s in shapes:
            e = s(p); h = max(k-abs(d-e), 0.0); d = min(d, e) - h*h/(4*k)
        return d
    return far
def net(m, part, far, lo, hi, h):
    """La peau de la forme `far` (< 0 dedans), en mailles de côté `h`."""
    size = [max(1, math.ceil((b-a)/h)) for a, b in zip(lo, hi)]; known = {}
    def value(i, j, k):
        key = (i, j, k)
        if key not in known: known[key] = far((lo[0]+i*h, lo[1]+j*h, lo[2]+k*h))
        return known[key]
    def slope(p, e=.0025):
        return unit(tuple(far(tuple(p[n]+(e if n == a else 0) for n in range(3)))-far(tuple(p[n]-(e if n == a else 0) for n in range(3))) for a in range(3)))
    block, cells = 4, {}
    for bi in range(0, size[0], block):
        for bj in range(0, size[1], block):
            for bk in range(0, size[2], block):
                if abs(far((lo[0]+(bi+2)*h, lo[1]+(bj+2)*h, lo[2]+(bk+2)*h))) > h*(block*.87+.6): continue
                for i in range(bi, min(bi+block, size[0])):
                    for j in range(bj, min(bj+block, size[1])):
                        for k in range(bk, min(bk+block, size[2])):
                            v = [value(i+(c & 1), j+(c >> 1 & 1), k+(c >> 2)) for c in range(8)]
                            if min(v) >= 0 or max(v) < 0: continue
                            total, count = [0, 0, 0], 0
                            for a in range(8):
                                for bit in (1, 2, 4):
                                    b = a | bit
                                    if b != a and (v[a] < 0) != (v[b] < 0):
                                        t = v[a]/(v[a]-v[b]); count += 1
                                        for n in range(3): x0, x1 = a >> n & 1, b >> n & 1; total[n] += x0+(x1-x0)*t
                            p = tuple(lo[n]+((i, j, k)[n]+total[n]/count)*h for n in range(3))
                            for _ in range(2): n = slope(p); p = sub(p, mul(n, max(-h, min(h, far(p)))))
                            cells[i, j, k] = (m.corner(p, (p[0], p[1]), slope(p)), p)
    for (i, j, k) in list(cells):
        for axis in range(3):
            step = [0, 0, 0]; step[axis] = 1; u, w = (axis+1) % 3, (axis+2) % 3
            a, b = value(i, j, k), value(i+step[0], j+step[1], k+step[2])
            if (a < 0) == (b < 0): continue
            around = []
            for du, dw in ((0, 0), (-1, 0), (-1, -1), (0, -1)): c = [i, j, k]; c[u] += du; c[w] += dw; around.append(cells.get(tuple(c)))
            if None in around: continue
            if a >= 0: around.reverse()
            q = [x[0] for x in around]; p = [x[1] for x in around]
            if math.dist(p[0], p[2]) <= math.dist(p[1], p[3]): m.face(part, q[0], q[1], q[2]); m.face(part, q[0], q[2], q[3])
            else: m.face(part, q[1], q[2], q[3]); m.face(part, q[1], q[3], q[0])

def turned(pitch=0, yaw=0, roll=0):
    """Pencher en avant, tourner vers sa gauche, pencher vers sa gauche."""
    y, x, z = about("y", yaw), about("x", pitch), about("z", -roll); return tuple(moved(y, moved(x, k)) for k in z)
def two_bones(a, target, l1, l2, hint):
    d = sub(target, a); far = min(sqrt(dot(d, d)), (l1+l2)*.997); u = unit(d); x = (far*far+l1*l1-l2*l2)/(2*far); side = unit(sub(hint, mul(u, dot(hint, u))))
    return add(add(a, mul(u, x)), mul(side, sqrt(max(l1*l1-x*x, 0)))), add(a, mul(u, far))

def hand(m, wrist, way, palm, style="open", side=1, part="skin"):
    """Une main : `way` vers les doigts, `palm` vers la paume ; `side` +1 pour la gauche."""
    y = unit(way); z = unit(sub(palm, mul(y, dot(palm, y)))); x = cross(y, z)
    with m.at(wrist, (x, y, z)):
        m.turn(part, [(0, -.021), (.015, -.015), (.0215, 0), (.015, .015), (0, .021)], 8, 60)            # le poignet, quel que soit l'angle de la main
        m.skin(part, [[(a*w, h, b*t+o) for a, b in ((1, .3), (.7, 1), (-.7, 1), (-1, .3), (-1, -.4), (-.7, -1), (.7, -1), (1, -.4))] for h, w, t, o in ((-.002, .022, .017, 0), (.020, .030, .015, 0), (.060, .040, .014, 0), (.090, .040, .012, .001), (.098, .036, .009, .002))], 70)
        curl = {"open": (6, 8, 10), "soft": (16, 26, 24), "grip": (62, 88, 60), "point": (55, 85, 60)}[style]
        for i in range(4):
            spread = (i-1.5)*(4.5 if style == "open" else 1.5); long = (.072, .080, .076, .060)[i]*1.05; p = ((-side)*(i-1.5)*.0195, .092, .001); a = 0.0; path = [p]
            bends = (4, 4, 4) if style == "point" and i == 0 else curl
            for b, share in zip(bends, (.46, .31, .23)): a += math.radians(b); s = math.radians(-side*spread); p = add(p, mul((sin(s)*cos(a), cos(a)*cos(s), sin(a)), long*share)); path.append(p)
            m.tube(part, path, lambda t: .0098-.0030*t, 6)
        t = {"open": (.045, .062, .018), "soft": (.032, .066, .030), "grip": (.010, .062, .052), "point": (.010, .062, .048)}[style]
        base = (side*.030, .022, .006); tip = (side*t[0]+side*.012, t[1]+.012, t[2]); m.tube(part, [base, add(mix(base, tip, .55), (side*.012, 0, 0)), tip], lambda k: .0125-.0040*k, 6)

def person(pelvis=(0, .955, 0), hips=(0, 0, 0), chest=(0, 0, 0), face=(0, 0, 0), hands=None, elbows=None, feet=None, knees=None, toes=None, grips=("soft", "soft"), palms=None, reach=None, hair="short", long_sleeves=False, dress=None, woman=False, size=1.0, m=None, sling=None):
    """Une personne qui regarde +Z. Rangs 0 : sa gauche (+X), 1 : sa droite. Places en mètres, depuis le sol."""
    m = m or Piece(); hb, cb, fb = turned(*hips), turned(*chest), turned(*face); S = (1, -1); slim = .88 if woman else 1.0
    belly = add(pelvis, moved(hb, (0, .125, 0))); at = lambda p: add(belly, moved(cb, p)); neck = at((0, .345, -.018)); skull = add(neck, moved(fb, (0, .195, .022)))
    shoulders = [at((s*.172*slim, .305, -.010)) for s in S]; joints = [add(pelvis, moved(hb, (s*.088, -.035, 0))) for s in S]
    hands = hands or [add(shoulders[i], (S[i]*.10, -.52, .06)) for i in (0, 1)]; elbows = elbows or [(S[i]*.5, -.2, -1) for i in (0, 1)]
    arms = [two_bones(shoulders[i], hands[i], .290, .255, elbows[i]) for i in (0, 1)]
    feet = feet or [(S[i]*.115, 0, .02) for i in (0, 1)]; toes = toes or [(S[i]*.25, 0, 1) for i in (0, 1)]; knees = knees or [(S[i]*.15, 0, 1) for i in (0, 1)]
    legs = [two_bones(joints[i], add(feet[i], (0, .088, 0)), .435, .425, knees[i]) for i in (0, 1)]
    # Le buste
    torso = [egg(at((0, .200, .004)), cb, (.150*slim, .165, .104)), egg(at((0, .055, .002)), cb, (.128*slim, .125, .094)), egg(add(pelvis, moved(hb, (0, .070, 0))), hb, (.140*(1.02 if woman else 1), .100, .102))]
    if woman: torso += [egg(at((s*.062, .215, .085)), cb, (.056, .055, .045)) for s in S]
    upper = "dress" if dress else "shirt" if not long_sleeves else "cloth"
    for i in (0, 1):
        elbow, wrist = arms[i]; root = at((S[i]*.045, .335, -.024)); wide = .054*slim
        if dress: torso.append(chain((root, shoulders[i]), (.046, .050)))
        elif long_sleeves: torso.append(chain((root, shoulders[i], elbow, mix(elbow, wrist, .93)), (.050, wide, .045*slim, .035*slim)))
        else: torso.append(chain((root, shoulders[i], mix(shoulders[i], elbow, .52)), (.050, wide, .055*slim)))
    everything = [skull, neck, pelvis, *shoulders, *joints, *(p for a in arms for p in a), *(p for l in legs for p in l)]
    lo, hi = tuple(min(p[k] for p in everything)-.24 for k in range(3)), tuple(max(p[k] for p in everything)+.24 for k in range(3))
    net(m, upper, melted(torso, .045), lo, hi, .031)
    if sling:                                       # une sangle passe toujours par-dessus la chemise
        shirt = melted(torso, .045); way = [mix(a, b, t) for a, b in zip(sling, sling[1:]) for t in (0, .5)] + [sling[-1]]
        for _ in range(3): way = [add(p, mul(unit(tuple(shirt(tuple(p[n]+(.003 if n == a else 0) for n in range(3)))-shirt(p) for a in range(3))), max(0, .012-shirt(p)))) for p in way]
        m.tube("rubber", way, .0115, 6)
    # Les jambes
    limb = [egg(add(pelvis, moved(hb, (0, -.005, -.006))), hb, (.150, .110, .108))]
    for i in (0, 1):
        knee, ankle = legs[i]; back = mul(unit(sub(mix(joints[i], ankle, .5), knee) if math.dist(mix(joints[i], ankle, .5), knee) > .03 else (0, 0, -1)), .010); low = add(ankle, mul(unit(sub(knee, ankle)), .02))
        limb.append(chain((joints[i], knee, add(mix(knee, ankle, .32), back), low), (.082*(.95 if woman else 1), *((.050, .050, .033) if dress else (.060, .058, .050)))))
    net(m, "skin" if dress else "trousers", melted(limb, .040), lo, hi, .031)
    for i in (0, 1):                                # chaussures
        toe = unit(toes[i]); up = unit(sub((0, 1, 0), mul(toe, toe[1]))); side = cross(up, toe); ankle = legs[i][1]; heel = add(ankle, add(mul(up, -.048), mul(toe, -.028))); tip = add(ankle, add(mul(up, -.056), mul(toe, .155)))
        if dress: heel, tip = add(ankle, add(mul(up, -.045), mul(toe, -.022))), add(ankle, add(mul(up, -.062), mul(toe, .145)))
        big = 0.0 if dress else .006; shape = melted([round_cone(heel, add(mix(heel, tip, .62), mul(up, .004)), .032+big, .036+big), round_cone(mix(heel, tip, .55), tip, .037+big, .024+big), round_cone(ankle, mix(heel, tip, .45), .034+big, .030+big)], .03)
        ground = dot(ankle, up)-.088
        net(m, "skin" if dress else "rubber", lambda p, f=shape, u=up, g=ground: max(f(p), g+.001-dot(p, u)), tuple(min(ankle[k], heel[k], tip[k])-.10 for k in range(3)), tuple(max(ankle[k], heel[k], tip[k])+.10 for k in range(3)), .023)
    # La tête
    h = lambda p: add(skull, moved(fb, p))
    front = [egg(h((0, .030, -.008)), fb, (.074, .088, .093)), egg(h((0, -.045, .022)), fb, (.054, .062, .066)), round_cone(h((0, .004, .076)), h((0, -.021, .091)), .010, .012), round_cone(add(neck, moved(cb, (0, -.02, .004))), h((0, -.055, -.018)), .055*slim, .050*slim), round_cone(h((0, -.088, .066)), h((0, -.078, .060)), .016, .018)]
    front += [egg(h((s*.076, -.004, -.004)), fb, (.010, .030, .018)) for s in S]
    net(m, "skin", melted(front, .022), tuple(skull[k]-.26 for k in range(3)), tuple(skull[k]+.17 for k in range(3)), .019)
    lock = {"short": [egg(h((0, .045, -.018)), fb, (.082, .084, .096)), egg(h((0, -.005, -.050)), fb, (.074, .075, .066))],
            "long": [egg(h((0, .045, -.018)), fb, (.084, .086, .098)), egg(h((0, -.06, -.062)), fb, (.092, .130, .058)), egg(h((0, -.17, -.075)), fb, (.080, .110, .045))],
            "bun": [egg(h((0, .045, -.018)), fb, (.080, .082, .095)), egg(h((0, -.005, -.050)), fb, (.072, .070, .062)), egg(h((0, .085, -.112)), fb, (.044, .040, .042))],
            "wild": [egg(h((0, .055, -.020)), fb, (.098, .096, .108)), egg(h((0, -.02, -.055)), fb, (.100, .105, .078))], "cap": [egg(h((0, .045, -.010)), fb, (.083, .080, .097))]}[hair]
    look = unit(fb[2]); high = fb[1]; edge = {"short": .040, "bun": .046, "long": .040, "wild": .030, "cap": .030}[hair]
    def tress(p, f=melted(lock, .02)):              # le visage reste découvert
        q = sub(p, skull); forward, up = dot(q, look), dot(q, high); a, b = f(p), min(forward*.8-up*.6+edge-.005, .5)-.02; k = max(.024-abs(a-b), 0); return max(a, b)+k*k/.096 if up < .13 else a
    net(m, "cloth" if hair == "cap" else "hair", tress, tuple(skull[k]-(.30 if hair == "long" else .19) for k in range(3)), tuple(skull[k]+.19 for k in range(3)), .023)
    if hair == "cap":
        front = [(.076*cos(pi*i/10), -.118*sin(pi*i/10)) for i in range(11)]; back = [(.066*cos(pi*i/10), -.020*sin(pi*i/10)) for i in range(11)]
        with m.at(h((0, .046, .058)), tuple(moved(fb, moved(about("x", 7), k)) for k in FLAT)): m.plate("cloth", front+back[::-1], 0, .007, .002, crease=60)
    # Les bras
    for i in (0, 1):
        elbow, wrist = arms[i]; fore = unit(sub(wrist, elbow)); start = shoulders[i] if dress else mix(shoulders[i], elbow, .40)
        if not long_sleeves: m.tube("skin", [start, mix(start, elbow, .5), mix(start, elbow, .90), add(elbow, mul(fore, .02)), mix(elbow, wrist, .30), mix(elbow, wrist, .65), add(wrist, mul(fore, .004))], lambda t: slim*(.044 if t < .45 else .041 if t < .6 else .043 if t < .7 else .034 if t < .9 else .0255), 12)
        way = unit(reach[i]) if reach and reach[i] else fore; palm = palms[i] if palms and palms[i] else (-S[i], 0, .2)
        hand(m, add(wrist, mul(fore, .010)), way, palm, grips[i], S[i])
    if dress: dress(m, belly, pelvis, cb, hb, legs)
    if size != 1.0: m.v[:] = [mul(p, size) for p in m.v]
    return m

def waves(m, belly, pelvis, cb, hb, legs, long=.47, flare=.27):
    """Une robe : le bas s'évase et ondule, il suit un peu les jambes."""
    lean = mul(sub(mix(legs[0][0], legs[1][0], .5), pelvis), .55); rows = []
    for j in range(9):
        t = j/8; r = .128+(flare-.128)*t**.7; fold = .045*t*t; c = add(add(pelvis, moved(hb, (0, .125, 0))), add(mul((0, -1, 0), long*t), (lean[0]*t*t, 0, lean[2]*t*t)))
        rows.append([add(c, moved(hb, ((r+fold*sin(7*a))*cos(a), .020*t*sin(7*a+1), (r*.92+fold*sin(7*a))*sin(a)))) for a in (tau*i/42 for i in range(42))])
    inner = [[mix(p, tuple(sum(q[k] for q in r)/42 for k in range(3)), .06) for p in r] for r in rows]
    m.skin("dress", rows+inner[::-1]+[rows[0]], 60, caps=False)
def stick(m, hand_at, way, long=.40): m.rod("wood", add(hand_at, mul(unit(way), -.09)), add(hand_at, mul(unit(way), long-.09)), .0075, 6, .0045)

def guitarist():
    """Debout, la guitare électrique en bandoulière. Sa main gauche est sur le manche, vers +X."""
    m = Piece(); place, neck = (-.060, 1.010, .170), (.930, .355, .10)
    with m.at(place, (cross(unit(neck), (0, 0, 1)), unit(neck), cross(cross(unit(neck), (0, 0, 1)), unit(neck)))): guitar_shape(m)
    sling = [(-.200, .945, .120), (-.215, 1.050, .010), (-.150, 1.200, -.105), (-.060, 1.290, -.128), (.030, 1.375, -.115), (.085, 1.430, -.075), (.108, 1.452, -.010), (.108, 1.425, .050), (.102, 1.350, .100), (.092, 1.255, .125), (.080, 1.160, .135)]
    fret = add(place, mul(unit(neck), .46))
    return person(pelvis=(0, .925, 0), hips=(2, -8, 2), chest=(9, 6, -2), face=(20, 14, -6), feet=[(.215, 0, .10), (-.200, 0, -.06)], toes=[(.42, 0, 1), (-.55, 0, 1)], hands=[add(fret, (.004, -.110, .012)), (-.150, 1.085, .215)], elbows=[(.35, -1, -.25), (-1, -.15, -.55)],
                  reach=[(-.15, 1, .05), (.80, -.42, .12)], palms=[(0, .15, -1), (.1, 0, -1)], grips=("grip", "soft"), hair="wild", m=m, sling=sling)
def seated_guitarist():
    """Assis sur le tabouret, une guitare sèche sur la cuisse."""
    m = stool(); place, neck = (-.105, .985, .270), (.900, .420, -.05)
    with m.at(place, (cross(unit(neck), (0, 0, 1)), unit(neck), cross(cross(unit(neck), (0, 0, 1)), unit(neck)))): guitar_shape(m, True)
    fret = add(place, mul(unit(neck), .47))
    return person(pelvis=(0, .812, -.02), hips=(-6, 4, 0), chest=(17, 0, -3), face=(30, 12, -5), feet=[(.160, 0, .40), (-.185, .255, .235)], toes=[(.30, 0, 1), (-.35, -.18, 1)], knees=[(.35, .6, 1), (-.45, .7, 1)], hands=[add(fret, (.004, -.108, .012)), (-.165, 1.055, .330)],
                  elbows=[(.45, -1, -.1), (-1, 0, -.45)], reach=[(-.12, 1, .02), (.75, -.50, .05)], palms=[(0, .15, -1), (.1, 0, -1)], grips=("grip", "soft"), hair="short", long_sleeves=True, m=m)
def singer():
    """Debout au micro sur pied, une main au pied, l'autre bras ouvert."""
    m = Piece()
    with m.at((0, 0, .262)): mic_stand(1.545, m)
    return person(pelvis=(0, .935, -.02), hips=(0, 10, 3), chest=(5, -4, -3), face=(-3, 0, 0), feet=[(.165, 0, .10), (-.170, 0, -.10)], toes=[(.35, 0, 1), (-.60, 0, 1)], hands=[(.560, 1.490, .230), (-.070, 1.200, .235)], elbows=[(.6, -1, -.3), (-1, -.6, 0)],
                  reach=[(.75, .55, .35), (.35, .25, .60)], palms=[(-.2, .75, .7), (.75, 0, -.2)], grips=("open", "grip"), hair="long", woman=True, m=m)
def drummer():
    """Assis à la batterie (même origine que `drums`) : une main sur la caisse claire, l'autre va frapper."""
    m = Piece(); drum_stool(m, (.13, 0, -.63)); left, right = (.330, .835, -.345), (-.400, 1.330, -.170)
    stick(m, add(left, (-.03, -.01, .08)), (-.22, -.42, .72)); stick(m, add(right, (-.02, .08, .03)), (-.30, .62, .52), .42)
    return person(pelvis=(.13, .612, -.62), hips=(-3, -6, 0), chest=(9, -4, 4), face=(6, -14, 3), feet=[(.500, .030, -.170), (.000, .055, -.115)], toes=[(.25, -.12, 1), (0, -.25, 1)], knees=[(.65, .8, .7), (-.75, .8, .7)], hands=[left, right], elbows=[(1, -.35, -.5), (-1, -.5, -.3)],
                  reach=[(-.25, -.15, 1), (-.15, .75, .65)], palms=[(-.2, -1, -.1), (.55, -.4, .6)], grips=("grip", "grip"), hair="cap", m=m)
def dancer():
    """Une danseuse, une jambe levée derrière, les bras ouverts vers le haut."""
    return person(pelvis=(0, .985, 0), hips=(14, 16, 4), chest=(-16, -6, -8), face=(-20, 14, -4), feet=[(.045, .012, .030), (-.250, .560, -.560)], toes=[(.15, -.45, 1), (-.25, -.90, -.55)], knees=[(.2, 0, 1), (-.75, -.35, .6)], hands=[(.470, 1.830, .130), (-.560, 1.500, -.200)], elbows=[(.8, -.6, -.2), (-.4, -1, -.2)],
                  reach=[(.30, .90, .20), (-.90, .20, -.25)], palms=[(-.7, .2, .5), (0, -.9, .3)], grips=("open", "open"), hair="bun", woman=True, dress=waves)
def walker(step):
    """Un homme qui marche vers +Z : le pas ouvert, le passage, la poussée."""
    pelvis, feet, toes, hands, yaw = [((0, .925, 0), [(.085, .015, .330), (-.085, .055, -.360)], [(.12, .38, 1), (-.12, -.55, .85)], [(.222, .905, -.235), (-.190, 1.000, .290)], -9),
                                      ((.02, .962, .01), [(.075, 0, .015), (-.085, .150, -.160)], [(.12, 0, 1), (-.12, -.38, .95)], [(.235, .900, .020), (-.235, .905, .050)], 0),
                                      ((0, .945, .03), [(.085, .075, -.300), (-.085, .055, .250)], [(.12, -.68, .75), (-.12, .20, 1)], [(.195, .985, .250), (-.225, .925, -.180)], 7)][step]
    return person(pelvis=pelvis, hips=(3, yaw, 0), chest=(4, -yaw*1.2, 0), face=(2, 0, 0), feet=feet, toes=toes, knees=[(.08, 0, 1), (-.08, 0, 1)], hands=hands, elbows=[(.3, -.15, -1), (-.3, -.15, -1)], grips=("soft", "soft"), hair="short", long_sleeves=True)
def spectator(which):
    """Quatre personnes du public, tournées vers la scène : elles regardent +Z."""
    if which == 0: return person(pelvis=(0, .950, 0), chest=(-5, 0, 0), face=(-14, 0, 0), feet=[(.140, 0, .02), (-.140, 0, -.03)], hands=[(.330, 1.915, .150), (-.300, 1.940, .100)], elbows=[(1, -.4, .2), (-1, -.4, .2)], reach=[(.20, 1, .10), (-.15, 1, .05)], palms=[(-.2, 0, 1), (.2, 0, 1)], grips=("open", "open"), hair="short")
    if which == 1: return person(pelvis=(0, .950, 0), hips=(0, 6, 4), chest=(-3, -4, -6), face=(-10, 6, 5), feet=[(.110, 0, .06), (-.130, 0, -.04)], hands=[(.265, .985, .115), (-.265, 1.950, .115)], elbows=[(.6, -.3, -1), (-1, -.3, .3)], reach=[None, (.05, 1, .05)], palms=[(-1, 0, .1), (.35, 0, 1)], grips=("soft", "grip"), hair="long", woman=True, size=.945)
    if which == 2: return person(pelvis=(0, .945, 0), chest=(4, 5, 0), face=(-6, 0, 3), feet=[(.125, 0, 0), (-.125, 0, .05)], hands=[(.075, 1.245, .300), (-.075, 1.235, .300)], elbows=[(1, -.8, -.1), (-1, -.8, -.1)], reach=[(-.18, .85, .55), (.18, .85, .55)], palms=[(-1, 0, .1), (1, 0, .1)], grips=("open", "open"), hair="cap", long_sleeves=True, size=1.03)
    return person(pelvis=(0, .950, 0), hips=(0, -7, -4), chest=(1, 6, 5), face=(-5, -4, -2), feet=[(.120, 0, -.05), (-.110, 0, .06)], hands=[(.245, .900, .055), (-.255, .905, .075)], elbows=[(.4, -.2, -1), (-.4, -.2, -1)], grips=("soft", "soft"), hair="bun", woman=True, long_sleeves=True, size=.96)

ACCESSORIES = {"clamp": clamp, "cable": cable, "cable_drop": cable_drop, "stand": stand, "floor": floor, "riser": riser, "monitor": monitor, "amp": amp, "drums": drums, "microphone": mic_stand, "stool": stool, "guitar": guitar, "keyboard": keyboard, "dj": dj, "fogger": fogger,
               "guitarist": guitarist, "seated_guitarist": seated_guitarist, "singer": singer, "drummer": drummer, "dancer": dancer} | {f"walker_{i+1}": (lambda i=i: walker(i)) for i in range(3)} | {f"spectator_{i+1}": (lambda i=i: spectator(i)) for i in range(4)}

# Fiche → (fabrique, chutes lyre, tête, lentille, encombrement, rayon de la source, cellules)
FIXTURES = {
    "bbfx/beam-head": (beam_head, .115, .215, .185, (.34, .515, .25), .065, (1, 1, 0, 0)),
    "bbfx/spot-head": (spot_head, .135, .31, .30, (.42, .745, .29), .075, (1, 1, 0, 0)),
    "bbfx/wash-head": (wash_head, .105, .235, .090, (.41, .496, .31), .145, (1, 1, 0, 0)),
    "bbfx/par-led": (par_led, 0, .20, .076, (.31, .326, .25), .108, (1, 1, 0, 0)),
    "bbfx/profile": (profile, 0, .24, .398, (.33, .64, .26), .077, (1, 1, 0, 0)),
    "bbfx/blinder-2": (blinder_2, 0, .19, .062, (.47, .298, .215), .080, (2, 1, .19, 0)),
    "bbfx/strobe": (strobe, 0, .20, .070, (.50, .32, .24), .12, (1, 1, 0, 0)),
    "bbfx/bar-18": (bar_18, .040, .085, .058, (1.02, .173, .10), .024, (18, 1, .0545, 0)),
    "bbfx/tube-1m": (lambda: pixel_tube(1.035), 0, .045, .0218, (1.035, .067, .045), .0215, (16, 1, .061, 0)),
    "bbfx/tube-2m": (lambda: pixel_tube(2.035), 0, .045, .0218, (2.035, .067, .045), .0215, (32, 1, .0617, 0)),
    "ereimul/elidy-s": (elidy_s, 0, .180, .0497, (.351, .330, .086), .0108, (5, 5, .06, .06)),
    "ereimul/elidy-big": (elidy_big, 0, .455, .1028, (.900, .9505, .148), .0108, (15, 15, .06, .06)),
    "ereimul/elidy-wall": (elidy_wall, 0, .480, .0448, (.900, .9505, .059), .0108, (15, 15, .06, .06)),
    "ereimul/elidy-strip-5": (lambda: strip(5), 0, .039, .0332, (.300, .075, .034), .0108, (5, 1, .06, 0)),
    "ereimul/elidy-strip-15": (lambda: strip(15), 0, .039, .0332, (.900, .075, .034), .0108, (15, 1, .06, 0)),
    "ereimul/pixelidy-s": (pixelidy_s, 0, .031, .0113, (.0582, .0508, .0313), .0108, (1, 1, 0, 0)),
}
def stem(id): return "stage_" + id.split("/")[1].replace("-", "_")

NOTES = [
    "Mètres. Origine de l'embase : le dessous de la platine d'accroche. Suspendu, le collier (partie `clamp`) monte au-dessus et serre un tube centré 0,045 m plus haut (`clampRise`) ; posé au sol (base retournée), il ne se dessine pas.",
    "Cellules vues de face, tête au repos (regarde -Y, haut vers -Z) : la gauche du spectateur est vers +X, sa droite vers -X.",
    "Appareil tourné vers le public (+Z), haut en haut : base droite, pan 180, tilt -90 (la lyre reste verticale sous l'accroche). Le tilt +90 met l'image tête en bas.",
    "L'étrier d'Elidy S est un cadre fermé : son bas (partie `low`) ne se montre que si la tête ne regarde pas à travers, donc tilt au-delà de 35 degrés.",
    "Accessoires et silhouettes (stage_<nom>.mesh) : en mètres aussi, origine au sol ou à l'accroche ; dans un SceneObjectNode, échelle 20.",
]

# ── Images ──

def picture(path, size, color):
    """Écrit un PNG : `color(x, y)` rend trois nombres de 0 à 1, x et y de -1 à 1, y vers le haut."""
    rows = b"".join(b"\0" + bytes(int(max(0, min(1, k))*255+.5) for x in range(size) for k in color((x+.5)/size*2-1, 1-(y+.5)/size*2)) for y in range(size))
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind+data))
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))
def ease(a, b, x): t = max(0, min(1, (x-a)/(b-a))); return t*t*(3-2*t)
def lens_color(x, y):
    """Une optique éteinte : verre au-dessus d'un réflecteur argenté, pastille noire, fente horizontale, peinture noire autour."""
    r, a = math.hypot(x, y), math.atan2(y, x); paint = (.150, .150, .156)
    facets = .5+.5*cos(a*24)*cos(r*34); well = .30+.34*ease(.30, .80, r)-.22*ease(.70, .84, r)+.10*facets*ease(.32, .5, r)+.10*sin(a-.7)
    glass = (well, well*.93, well*.80); dark = max(1-ease(.290, .325, r), (1-ease(.020, .045, abs(y)))*(1-ease(.80, .84, r))); glass = mix(glass, (.05, .05, .05), dark)
    rim = mix((.10, .10, .10), (.24, .24, .245), ease(.86, .92, r)*(1-ease(.94, 1.0, r)))
    return mix(mix(glass, rim, ease(.83, .86, r)), paint, ease(.955, .985, r))
def lens_parts(x, y):                               # occlusion, rugosité, métal
    r = math.hypot(x, y); inside = 1-ease(.83, .87, r); dark = max(1-ease(.290, .325, r), 1-ease(.020, .045, abs(y)))
    return (1-.45*inside*ease(.55, .83, r), .60-(.50-.40*dark)*inside, 0)

def build(names=None):
    """Toutes les pièces : nom → modèle."""
    out = {}
    for id, (make, *rest) in FIXTURES.items():
        name = stem(id)
        if names and not any(n in name for n in names): continue
        for kind, piece in zip(("base", "yoke", "head"), make()):
            if isinstance(piece, Piece): out[f"{name}_{kind}"] = piece
    for name, make in ACCESSORIES.items():
        if not names or any(n in "stage_"+name for n in names): out["stage_"+name] = make()
    return out

def sizes():
    fixtures = []
    for id, (make, yoke, head, lens, size, radius, cells) in FIXTURES.items():
        kinds = [k for k, p in zip(("base", "yoke", "head"), make()) if isinstance(p, Piece)]
        fixtures.append({"id": id, "body": {k: f"{stem(id)}_{k}.mesh" if k in kinds else "" for k in ("base", "yoke", "head")} | {"yokeDrop": yoke, "headDrop": head, "lensDrop": lens},
                         "size": size, "lens": radius, "cells": dict(zip(("columns", "rows", "across", "down"), cells))})
    return {"notes": NOTES, "clampRise": RISE, "fixtures": fixtures}

if __name__ == "__main__":
    out = pathlib.Path(sys.argv[1]).resolve(); out.mkdir(parents=True, exist_ok=True); lines, used = [], set()
    for name, piece in build(sys.argv[2:]).items():
        triangles, span = piece.count(), piece.reach(); piece.write(out / f"{name}.obj"); matter = MATTERS | piece.matter; used |= set(piece.parts)
        lines.append(f'  {{ from = "{(out / name).as_posix()}.obj", name = "{name}", size = {span:.9g}, parts = {{ {", ".join(f"""["{p}"] = "{matter[p]}\"""" for p in piece.parts)} }} }},\n')
        print(f"{name:28} {triangles:6} triangles, {len(piece.parts)} partie(s)")
    (out / "models.mtl").write_text("".join(f"newmtl {p}\nKd 1 1 1\n" for p in sorted(used)), encoding="utf-8")
    (out / "stage.lua").write_text("return {\n" + "".join(lines) + "}\n", encoding="utf-8")
    (out / "cotes.json").write_text(json.dumps(sizes(), ensure_ascii=False, indent=1), encoding="utf-8")
    picture(out / "stage_lens.png", 256, lens_color); picture(out / "stage_lens_parts.png", 128, lens_parts)

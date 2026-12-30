"""Fabrique les modèles originaux du pack, en .obj : models.py <dossier>.
Unités libres : la conversion ramène chacun à sa taille. Chaque partie porte sa matière."""
import math, sys, pathlib
from math import sin, cos, pi, tau, sqrt

def add(a, b): return (a[0]+b[0], a[1]+b[1], a[2]+b[2])
def sub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def mul(a, k): return (a[0]*k, a[1]*k, a[2]*k)
def dot(a, b): return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def unit(a):
    n = sqrt(dot(a, a)) or 1.0
    return (a[0]/n, a[1]/n, a[2]/n)

class Model:
    def __init__(self): self.v, self.t, self.n, self.parts = [], [], [], {}
    def corner(self, p, uv, n):
        self.v.append(p); self.t.append(uv); self.n.append(unit(n)); return len(self.v)
    def face(self, part, *corners): self.parts.setdefault(part, []).append(corners)
    # Un polygone plat, sommets dans le sens direct vu de dehors.
    def flat(self, part, points, uvs=None):
        n = unit(cross(sub(points[1], points[0]), sub(points[2], points[0])))
        if uvs is None:
            u = unit(sub(points[1], points[0])); w = cross(n, u); o = points[0]
            uvs = [(dot(sub(p, o), u), dot(sub(p, o), w)) for p in points]
        ids = [self.corner(p, t, n) for p, t in zip(points, uvs)]
        for i in range(1, len(ids)-1): self.face(part, ids[0], ids[i], ids[i+1])
    # Une nappe `f(u, v)` lissée, u et v de 0 à 1.
    def sheet(self, part, f, nu, nv, flip=False, closed_u=False, closed_v=False, repeat=(1, 1)):
        points = [[f(i/nu, j/nv) for i in range(nu+1)] for j in range(nv+1)]
        ids = []
        for j in range(nv+1):
            row = []
            for i in range(nu+1):
                left, right = (i-1 if i else (nu-1 if closed_u else 0)), (i+1 if i < nu else (1 if closed_u else nu))
                down, up = (j-1 if j else (nv-1 if closed_v else 0)), (j+1 if j < nv else (1 if closed_v else nv))
                n = cross(sub(points[j][right], points[j][left]), sub(points[up][i], points[down][i]))
                if dot(n, n) < 1e-18: n = (0, 1 if j else -1, 0)
                row.append(self.corner(points[j][i], (i/nu*repeat[0], j/nv*repeat[1]), mul(n, -1) if flip else n))
            ids.append(row)
        for j in range(nv):
            for i in range(nu):
                a, b, c, d = ids[j][i], ids[j][i+1], ids[j+1][i+1], ids[j+1][i]
                for tri in ((a, b, c), (a, c, d)): self.face(part, *(tri[::-1] if flip else tri))
    def box(self, part, lo, hi, bevel=0.0):
        x0, y0, z0 = lo; x1, y1, z1 = hi; b = bevel
        if b <= 0:
            for q in (((x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)), ((x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0)),
                      ((x1,y0,z1),(x1,y0,z0),(x1,y1,z0),(x1,y1,z1)), ((x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0)),
                      ((x0,y1,z1),(x1,y1,z1),(x1,y1,z0),(x0,y1,z0)), ((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1))): self.flat(part, q)
            return
        c = ((x0+x1)/2, (y0+y1)/2, (z0+z1)/2); h = ((x1-x0)/2, (y1-y0)/2, (z1-z0)/2)
        self.rounded(part, c, h, b, 3)
    # Une boîte aux arêtes arrondies.
    def rounded(self, part, c, h, r, steps=4, cells=1):
        axes = [((1,0,0),(0,1,0),(0,0,1)), ((-1,0,0),(0,1,0),(0,0,-1)), ((0,0,-1),(0,1,0),(1,0,0)), ((0,0,1),(0,1,0),(-1,0,0)), ((1,0,0),(0,0,-1),(0,1,0)), ((1,0,0),(0,0,1),(0,-1,0))]
        for u, w, n in axes:
            hu, hw, hn = (abs(dot(h, k)) for k in (u, w, n))
            def line(size):
                core = [(-size + r) + 2*(size-r)*i/cells for i in range(cells+1)]
                arc = [r*math.tan(pi/4*i/steps) for i in range(1, steps+1)]
                return [core[0]-a for a in reversed(arc)] + core + [core[-1]+a for a in arc]
            us, ws = line(hu), line(hw); ids = []
            for y in ws:
                row = []
                for x in us:
                    p = add(add(mul(u, x), mul(w, y)), mul(n, hn))
                    inner = tuple(max(-(hk-r), min(hk-r, pk)) for pk, hk in zip(p, h))
                    d = unit(sub(p, inner))
                    row.append(self.corner(add(c, add(inner, mul(d, r))), ((x/hu+1)/2, (y/hw+1)/2), d))
                ids.append(row)
            for j in range(len(ws)-1):
                for i in range(len(us)-1): self.face(part, ids[j][i], ids[j][i+1], ids[j+1][i+1]); self.face(part, ids[j][i], ids[j+1][i+1], ids[j+1][i])
    # Un tube le long d'un chemin. `radius` peut varier.
    def tube(self, part, path, radius, sides=16, closed=False, repeat=(1, 8), caps=True):
        count = len(path); frames = []; up = None
        for i, p in enumerate(path):
            ahead = path[(i+1) % count] if closed or i+1 < count else p
            back = path[i-1] if closed or i else p
            t = unit(sub(ahead, back))
            if up is None: up = unit(cross(t, (0, 1, 0) if abs(t[1]) < 0.9 else (1, 0, 0)))
            else: up = unit(sub(up, mul(t, dot(up, t))))
            frames.append((p, up, cross(t, up), t))
        turn = 0.0
        if closed:      # le cadre revient tourné d'un angle : il est réparti sur tout le chemin
            t = frames[0][3]; last = unit(sub(frames[-1][1], mul(t, dot(frames[-1][1], t))))
            turn = math.atan2(dot(cross(last, frames[0][1]), t), dot(last, frames[0][1]))
        rows = count + 1 if closed else count; ids = []
        for j in range(rows):
            p, a, b, t = frames[j % count]; r = radius(j/(rows-1)) if callable(radius) else radius; shift = turn*j/count if closed else 0
            row = []
            for i in range(sides+1):
                g = tau*i/sides + (turn if j == count else shift)
                d = add(mul(a, cos(g)), mul(b, sin(g)))
                row.append(self.corner(add(p, mul(d, r)), (i/sides*repeat[0], j/(rows-1)*repeat[1]), d))
            ids.append(row)
        for j in range(rows-1):
            for i in range(sides): self.face(part, ids[j][i], ids[j][i+1], ids[j+1][i+1]); self.face(part, ids[j][i], ids[j+1][i+1], ids[j+1][i])
        if caps and not closed:
            for j, way in ((0, -1), (count-1, 1)):
                p, a, b, t = frames[j]; r = radius(j/(count-1)) if callable(radius) else radius
                ring = [add(p, mul(add(mul(a, cos(tau*i/sides)), mul(b, sin(tau*i/sides))), r)) for i in range(sides)]
                self.flat(part, ring if way > 0 else ring[::-1])
    # Un profil (rayon, hauteur) tourné autour de la verticale, arêtes vives gardées.
    def lathe(self, part, profile, sides=48, at=(0, 0, 0)):
        for (r0, y0), (r1, y1) in zip(profile, profile[1:]):
            slope = unit((y1-y0, r0-r1, 0)); ids = []
            for r, y in ((r0, y0), (r1, y1)):
                ids.append([self.corner((at[0]+r*cos(tau*i/sides), at[1]+y, at[2]-r*sin(tau*i/sides)), (i/sides*4, y), (slope[0]*cos(tau*i/sides), slope[1], -slope[0]*sin(tau*i/sides))) for i in range(sides+1)])
            for i in range(sides): self.face(part, ids[0][i], ids[0][i+1], ids[1][i+1]); self.face(part, ids[0][i], ids[1][i+1], ids[1][i])
    # Un contour plan (x, y) épaissi en z ; `holes` percent la face.
    def slab(self, part, outline, z0, z1, smooth=False):
        front = [(x, y, z1) for x, y in outline]; back = [(x, y, z0) for x, y in outline]
        middle = (sum(p[0] for p in outline)/len(outline), sum(p[1] for p in outline)/len(outline))
        for ring, z, n in ((front, z1, (0,0,1)), (back, z0, (0,0,-1))):
            c = self.corner((*middle, z), middle, n); ids = [self.corner(p, (p[0], p[1]), n) for p in ring]
            for i in range(len(ids)):
                a, b = ids[i], ids[(i+1) % len(ids)]
                self.face(part, *((c, a, b) if n[2] > 0 else (c, b, a)))
        self.rim(part, outline, z0, z1, smooth)
    def rim(self, part, outline, z0, z1, smooth, inside=False):
        count = len(outline)
        def side(i):
            a, b = outline[i % count], outline[(i+1) % count]; k = -1 if inside else 1
            return unit(((b[1]-a[1])*k, (a[0]-b[0])*k, 0))
        for i in range(count):
            a, b = outline[i], outline[(i+1) % count]
            na = unit(add(side(i-1), side(i))) if smooth else side(i); nb = unit(add(side(i), side(i+1))) if smooth else side(i)
            q = [self.corner((*a, z1), (i/count, 0), na), self.corner((*a, z0), (i/count, 1), na), self.corner((*b, z0), ((i+1)/count, 1), nb), self.corner((*b, z1), ((i+1)/count, 0), nb)]
            if inside: q = q[::-1]
            self.face(part, q[0], q[1], q[2]); self.face(part, q[0], q[2], q[3])
    # La bande entre deux contours de même nombre de points : un cadre percé.
    def frame(self, part, outer, inner, z0, z1, smooth=True):
        count = len(outer)
        for z, n in ((z1, (0,0,1)), (z0, (0,0,-1))):
            o = [self.corner((*p, z), p, n) for p in outer]; k = [self.corner((*p, z), p, n) for p in inner]
            for i in range(count):
                j = (i+1) % count
                quad = (o[i], o[j], k[j], k[i]) if n[2] > 0 else (k[i], k[j], o[j], o[i])
                self.face(part, *quad[:3]); self.face(part, quad[0], quad[2], quad[3])
        self.rim(part, outer, z0, z1, smooth); self.rim(part, inner, z0, z1, smooth, inside=True)
    def write(self, path):
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("mtllib models.mtl\n")
            f.writelines(f"v {p[0]:.6f} {p[1]:.6f} {p[2]:.6f}\n" for p in self.v)
            f.writelines(f"vt {t[0]:.6f} {1-t[1]:.6f}\n" for t in self.t)      # une image se lit de haut en bas
            f.writelines(f"vn {n[0]:.5f} {n[1]:.5f} {n[2]:.5f}\n" for n in self.n)
            for part, faces in self.parts.items():
                f.write(f"g {part.replace(' ', '_')}\nusemtl {part.replace(' ', '_')}\n")
                f.writelines("f " + " ".join(f"{i}/{i}/{i}" for i in t) + "\n" for t in faces)
        return sum(map(len, self.parts.values()))

def circle(r, n, cx=0.0, cy=0.0, start=0.0): return [(cx+r*cos(start+tau*i/n), cy+r*sin(start+tau*i/n)) for i in range(n)]

STONE, GLASS, GLOW, STEEL, BLACK = "Matter/Polished Concrete", "Matter/Clear Glass", "Matter/Neon Cyan", "Matter/Brushed Steel", "Matter/Matte Black"

def soft_box():
    m = Model(); m.rounded("Matter/White Ceramic", (0, 0, 0), (1, 1, 1), 0.14, 5, 4); return m

# Pour un essaim : la même brique et une bille, avec juste assez de facettes pour des milliers de copies.
def brick():
    m = Model(); m.rounded("Matter/White Ceramic", (0, 0, 0), (1, 1, 1), 0.14, 1); return m

def bead():
    m = Model(); g = (1 + sqrt(5)) / 2
    points = [unit(p) for p in ((-1,g,0),(1,g,0),(-1,-g,0),(1,-g,0),(0,-1,g),(0,1,g),(0,-1,-g),(0,1,-g),(g,0,-1),(g,0,1),(-g,0,-1),(-g,0,1))]
    faces = ((0,11,5),(0,5,1),(0,1,7),(0,7,10),(0,10,11),(1,5,9),(5,11,4),(11,10,2),(10,7,6),(7,1,8),(3,9,4),(3,4,2),(3,2,6),(3,6,8),(3,8,9),(4,9,5),(2,4,11),(6,2,10),(8,6,7),(9,8,1))
    corner = lambda p: m.corner(p, (math.atan2(p[2], p[0])/tau + .5, math.acos(max(-1, min(1, p[1])))/pi), p)
    for a, b, c in ([points[i] for i in f] for f in faces):
        ab, bc, ca = unit(add(a, b)), unit(add(b, c)), unit(add(c, a))
        for tri in ((a, ab, ca), (ab, b, bc), (ca, bc, c), (ab, bc, ca)): m.face("Matter/White Ceramic", *(corner(p) for p in tri))
    return m

def brilliant():
    m = Model(); g = "Matter/Clear Glass"; n = 8
    ring = lambda r, y, k, s=0.0: [(r*cos(tau*(i+s)/k), y, -r*sin(tau*(i+s)/k)) for i in range(k)]
    table, star, girdle, low, tip = ring(.55, .36, n), ring(.80, .22, n, .5), ring(1, .04, 2*n), ring(1, -.02, 2*n), (0, -.86, 0)
    m.flat(g, table)
    lower = ring(.62, -.34, n, .5)
    for i in range(n):
        j = (i+1) % n
        m.flat(g, [table[i], star[i], table[j]]); m.flat(g, [star[i-1], girdle[2*i], star[i], table[i]])
        m.flat(g, [star[i], girdle[2*i], girdle[2*i+1]]); m.flat(g, [star[i], girdle[2*i+1], girdle[(2*i+2) % (2*n)]])
        m.flat(g, [low[2*i], lower[i], low[2*i+1]]); m.flat(g, [low[2*i+1], lower[i], low[(2*i+2) % (2*n)]])
        m.flat(g, [lower[i-1], tip, lower[i], low[2*i]])
    for i in range(2*n): m.flat(g, [girdle[i], low[i], low[(i+1) % (2*n)], girdle[(i+1) % (2*n)]])
    return m

def torus_knot():
    m = Model(); N = 480
    def at(t):
        r = 1 + 0.42*cos(3*t); return (r*cos(2*t), 0.46*sin(3*t)*1.1, r*sin(2*t))
    m.tube("Matter/Gold", [at(tau*i/N) for i in range(N)], 0.19, 28, closed=True, repeat=(2, 40)); return m

def pointed(width, spring, n=20, y0=0.0):      # contour d'une arche en ogive, de bas à droite à bas à gauche
    r = width*1.25; half = width/2; c = r-half; top = math.acos(c/r)
    right = [(-c + r*cos(top*i/n), spring + r*sin(top*i/n)) for i in range(n+1)]
    return [(half, y0)] + right + [(-x, y) for x, y in reversed(right[:-1])] + [(-half, y0)]

def gothic_arch():
    m = Model()
    for k, (w, z) in enumerate(((2.0, .30), (1.7, .22), (1.42, .14))):       # trois arcs emboîtés, de plus en plus fins
        outer, inner = pointed(w+.26, 2.0), pointed(w, 2.0)
        outline = outer + inner[::-1]
        count = len(outer)
        for zz, n in ((z, (0,0,1)), (-z, (0,0,-1))):
            o = [m.corner((*p, zz), p, n) for p in outer]; i_ = [m.corner((*p, zz), p, n) for p in inner]
            for i in range(count-1):
                q = (o[i], o[i+1], i_[i+1], i_[i]) if n[2] > 0 else (i_[i], i_[i+1], o[i+1], o[i])
                m.face(STONE, *q[:3]); m.face(STONE, q[0], q[2], q[3])
        m.rim(STONE, outline, -z, z, False)
    for s in (-1, 1):
        for dx, dz in ((0, .2), (0, -.2), (.16, 0)):
            m.lathe(STONE, [(.13, 0), (.13, .12), (.085, .2), (.085, 1.82), (.14, 1.95), (.14, 2.05), (0, 2.05)], 20, (s*(1.07+dx), 0, dz))
    return m

def gothic_pillar():
    m = Model()
    prof = lambda r: [(0, 0), (r*1.7, 0), (r*1.7, .16), (r*1.35, .24), (r*1.35, .34), (r, .42), (r, 5.2), (r*1.15, 5.24), (r*1.15, 5.32), (r*1.05, 5.36), (r*1.7, 5.75), (r*1.7, 5.9), (0, 5.9)]
    m.lathe(STONE, prof(.34), 48)
    for i in range(8): m.lathe(STONE, prof(.105), 20, (.38*cos(tau*i/8), 0, .38*sin(tau*i/8)))
    return m

def rose_window():
    m = Model(); n = 12; z = .07
    m.frame(STONE, circle(1.18, 96), circle(1.02, 96), -.14, .14); m.frame(STONE, circle(1.02, 96), circle(.97, 96), -.09, .09)
    m.frame(STONE, circle(.27, 48), circle(.2, 48), -.1, .1)
    def pane(outline, z=0.0):
        cx, cy = sum(p[0] for p in outline)/len(outline), sum(p[1] for p in outline)/len(outline)
        for s in (1, -1):
            c = m.corner((cx, cy, z), (cx/2.04+.5, .5-cy/2.04), (0, 0, s)); ids = [m.corner((*p, z), (p[0]/2.04+.5, .5-p[1]/2.04), (0, 0, s)) for p in outline]
            for i in range(len(ids)):
                a, b = ids[i], ids[(i+1) % len(ids)]; m.face(GLOW, *((c, a, b) if s > 0 else (c, b, a)))
    pane(circle(.2, 48))
    def turned(points, g): return [(x*cos(g)-y*sin(g), x*sin(g)+y*cos(g)) for x, y in points]
    for i in range(n):
        g = tau*i/n; w = .118
        petal = [(.33, 0)] + [(.33+(.62-.33)*k/10, -w*sin(pi/2*k/10)*(.25+.75*k/10)) for k in range(1, 11)] + [(.62+w*sin(pi*k/16), -w*cos(pi*k/16)) for k in range(1, 16)] + [(.62-(.62-.33)*k/10, w*cos(pi/2*k/10)*(1-.75*k/10)) for k in range(0, 10)]
        cx = .56; inner = [(cx+(x-cx)*.84, y*.8) for x, y in petal]
        m.frame(STONE, turned(petal, g), turned(inner, g), -z, z); pane(turned(inner, g))
        o, c = circle(.105, 28, .865, 0), circle(.082, 28, .865, 0); h = g + pi/n
        m.frame(STONE, turned(o, h), turned(c, h), -z, z); pane(turned(c, h))
        a, b = turned([(.27, 0)], h)[0], turned([(.765, 0)], h)[0]
        m.tube(STONE, [(a[0], a[1], 0), (b[0], b[1], 0)], .021, 10)
    return m

def tower(kind):
    m = Model(); body, lit = BLACK, GLOW
    def storeys(cx, cz, w, d, y0, y1, columns, rows, gap=.28):
        m.box(body, (cx-w/2, y0, cz-d/2), (cx+w/2, y1, cz+d/2))
        H = TOP
        for face in range(4):
            across = w if face % 2 == 0 else d; out = (d if face % 2 == 0 else w)/2 + .004
            for r in range(rows):
                for c in range(columns):
                    u0, u1 = (c+gap/2)/columns, (c+1-gap/2)/columns; v0, v1 = (r+gap/2)/rows, (r+1-gap/2)/rows
                    x0, x1, a, b = (u0-.5)*across, (u1-.5)*across, y0+(y1-y0)*v0, y0+(y1-y0)*v1
                    q = [(x0, a), (x1, a), (x1, b), (x0, b)]
                    place = {0: lambda x, y: (cx+x, y, cz+out), 1: lambda x, y: (cx+out, y, cz-x), 2: lambda x, y: (cx-x, y, cz-out), 3: lambda x, y: (cx-out, y, cz+x)}[face]
                    m.flat(lit, [place(*p) for p in q], [(p[0]/across+.5, 1-p[1]/H) for p in q])
    if kind == "a":
        TOP = 6.0; storeys(0, 0, 1.5, 1.5, 0, 6.0, 7, 26); m.box(STEEL, (-.62, 6, -.62), (.62, 6.16, .62)); m.box(STEEL, (-.3, 6.16, -.3), (.3, 6.5, .3))
    elif kind == "b":
        TOP = 7.6
        for w, y0, y1, c, r in ((1.9, 0, 2.6, 8, 11), (1.5, 2.6, 5.0, 6, 10), (1.05, 5.0, 6.9, 4, 8), (.6, 6.9, 7.6, 2, 3)):
            storeys(0, 0, w, w, y0, y1, c, r); m.box(STEEL, (-w/2-.04, y1-.05, -w/2-.04), (w/2+.04, y1+.03, w/2+.04))
        m.tube(STEEL, [(0, 7.6, 0), (0, 8.9, 0)], lambda t: .05*(1-.7*t), 10)
    else:
        TOP = 5.2; storeys(-.62, 0, 1.0, 1.6, 0, 5.2, 4, 20); storeys(.62, .1, .95, 1.4, 0, 3.7, 4, 14)
        m.box(STEEL, (-.2, 2.2, -.35), (.2, 2.45, .45)); m.box(STEEL, (-1.0, 5.2, -.6), (-.25, 5.38, .6))
    return m

def crystal():
    m = Model(); ice = "Matter/Ice"; import random; rnd = random.Random(12)
    for k in range(13):
        tilt = 0 if k == 0 else rnd.uniform(.25, .95); g = rnd.uniform(0, tau) if k else 0; r = .3 if k == 0 else rnd.uniform(.09, .2); h = 2.4 if k == 0 else rnd.uniform(.8, 1.7)
        axis = (sin(tilt)*cos(g), cos(tilt), sin(tilt)*sin(g)); side = unit(cross(axis, (0, 0, 1) if abs(axis[2]) < .9 else (1, 0, 0))); other = cross(axis, side); foot = mul((axis[0], 0, axis[2]), .16)
        ring = lambda rr, y: [add(add(foot, mul(axis, y)), add(mul(side, rr*cos(tau*i/6)), mul(other, rr*sin(tau*i/6)))) for i in range(6)]
        low, high, tip = ring(r*.82, -.12), ring(r, h*.78), add(foot, mul(axis, h))
        for i in range(6):
            j = (i+1) % 6
            for q in ([low[i], low[j], high[j], high[i]], [high[i], high[j], tip]):
                n = cross(sub(q[1], q[0]), sub(q[2], q[0])); m.flat(ice, q if dot(n, sub(q[0], foot)) - dot(n, axis)*dot(sub(q[0], foot), axis) > 0 else q[::-1])
    return m

def shell():        # un nautile : l'intérieur se voit par l'ouverture, qui a une vraie épaisseur
    m = Model(); turns = 3.6; k = .17
    def at(u, v, thin=1.0):
        t = v*turns*tau; s = math.exp(k*(t-turns*tau)); r = .47*s*(1+.02*sin(t*11))*thin; g = u*tau; c = s*.6
        return ((c+r*cos(g))*cos(t), (c+r*cos(g))*sin(t), r*sin(g)*.92)
    m.sheet("Matter/Pearl", at, 48, 460, flip=True, closed_u=True, repeat=(1, 24))
    m.sheet("Matter/Copper", lambda u, v: at(u, .72+.28*v, .93), 48, 120, closed_u=True, repeat=(1, 6))
    m.sheet("Matter/Pearl", lambda u, v: at(u, 1.0, 1-.07*v), 48, 1, flip=True, closed_u=True); return m

def mobius():
    m = Model()
    def at(u, v):       # un ruban épais : sa section fait un demi-tour, son contour n'a qu'un bord
        t = u*tau; g = v*tau; e = 2.6
        a = .42*math.copysign(abs(cos(g))**(2/e), cos(g)); b = .06*math.copysign(abs(sin(g))**(2/e), sin(g)); h = t/2
        x, y = a*cos(h)-b*sin(h), a*sin(h)+b*cos(h)
        return ((1+x)*cos(t), y, (1+x)*sin(t))
    m.sheet("Matter/Chrome", at, 300, 40, closed_v=True, repeat=(12, 1)); return m

def gear():
    m = Model(); teeth = 20; outline = []
    for i in range(teeth):
        g = tau*i/teeth; s = tau/teeth
        outline += [(r*cos(g+a*s), r*sin(g+a*s)) for r, a in ((.86, -.5), (.86, -.27), (1.0, -.15), (1.0, .15), (.86, .27))]
    count = len(outline); m.frame(STEEL, outline, circle(.66, count, start=-tau/teeth/2), -.14, .14, smooth=False)
    m.frame(STEEL, circle(.3, 60), circle(.15, 60), -.2, .2)
    for i in range(6):
        g = tau*i/6; w = .075
        q = [(.27, -w), (.69, -w*1.2), (.69, w*1.2), (.27, w)]; m.slab(STEEL, [(x*cos(g)-y*sin(g), x*sin(g)+y*cos(g)) for x, y in q], -.08, .08)
    return m

def curved_screen():
    m = Model(); bend = 1.05; R = 1.9; H = .62
    at = lambda u, y, r: (r*sin((u-.5)*bend), y, R - r*cos((u-.5)*bend))
    glow = "Matter/Neon Cyan"; n = 48; ids = []
    for v, y in ((1, -H), (0, H)): ids.append([m.corner(at(i/n, y, R), (i/n, v), (-sin((i/n-.5)*bend), 0, cos((i/n-.5)*bend))) for i in range(n+1)])
    for i in range(n): m.face(glow, ids[0][i], ids[0][i+1], ids[1][i+1]); m.face(glow, ids[0][i], ids[1][i+1], ids[1][i])
    for y0, y1, lift in ((H, H+.05, .03), (-H-.05, -H, .03)):
        for r0, r1 in ((R-.03, R+.1),):
            for a, b in (((r0, y0), (r0, y1)), ((r0, y1), (r1, y1)), ((r1, y1), (r1, y0)), ((r1, y0), (r0, y0))):
                for i in range(n): m.flat(BLACK, [at(i/n, a[1], a[0]), at((i+1)/n, a[1], a[0]), at((i+1)/n, b[1], b[0]), at(i/n, b[1], b[0])])
    for i in range(n): m.flat(BLACK, [at((i+1)/n, -H, R+.1), at(i/n, -H, R+.1), at(i/n, H, R+.1), at((i+1)/n, H, R+.1)])
    for u in (0, 1):
        s = -1 if u == 0 else 1; e = .016*s
        q = [at(u, -H-.05, R-.03), at(u+e, -H-.05, R-.03), at(u+e, H+.05, R-.03), at(u, H+.05, R-.03)]; m.flat(BLACK, q if s > 0 else q[::-1])
        q = [at(u+e, -H-.05, R-.03), at(u+e, -H-.05, R+.1), at(u+e, H+.05, R+.1), at(u+e, H+.05, R-.03)]; m.flat(BLACK, q if s > 0 else q[::-1])
    return m

def facade():
    m = Model(); wall, frame, pane = STONE, "Matter/White Ceramic", "Matter/Neon Cyan"; W, H, D = 8.0, 5.0, .35
    xs = [-3.0, -1.5, 0.0, 1.5, 3.0]; floors = [(1.95, 3.05), (3.55, 4.45)]; half = .42; holes = []
    for f, (a, b) in enumerate(floors):
        for x in xs: holes.append((x-half, a, x+half, b))
    for x in xs:
        if x: holes.append((x-half, .5, x+half, 1.4))
    holes.append((-.55, 0, .55, 1.42))
    ex = sorted({-W/2, W/2} | {h[0] for h in holes} | {h[2] for h in holes}); ey = sorted({0, H} | {h[1] for h in holes} | {h[3] for h in holes})
    for x0, x1 in zip(ex, ex[1:]):
        for y0, y1 in zip(ey, ey[1:]):
            if not any(h[0] <= x0 and x1 <= h[2] and h[1] <= y0 and y1 <= h[3] for h in holes):
                m.flat(wall, [(x0, y0, 0), (x1, y0, 0), (x1, y1, 0), (x0, y1, 0)], [(p[0]/W+.5, 1-p[1]/H) for p in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))])
    for x0, y0, x1, y1 in holes:
        z = -D
        for q in ([(x0,y0,0),(x0,y1,0),(x0,y1,z),(x0,y0,z)], [(x1,y0,z),(x1,y1,z),(x1,y1,0),(x1,y0,0)], [(x0,y1,0),(x1,y1,0),(x1,y1,z),(x0,y1,z)], [(x0,y0,z),(x1,y0,z),(x1,y0,0),(x0,y0,0)]): m.flat(wall, q)
        m.flat(pane, [(x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z)], [(0,1),(1,1),(1,0),(0,0)])
        t = .07
        for lo, hi in (((x0-t, y1, 0), (x1+t, y1+t*1.4, .1)), ((x0-t, y0-t, 0), (x1+t, y0, .14)), ((x0-t, y0, 0), (x0, y1, .06)), ((x1, y0, 0), (x1+t, y1, .06))):
            if hi[1] > 0.01: m.box(frame, lo, hi)
        m.box(frame, ((x0+x1)/2-.02, y0, z), ((x0+x1)/2+.02, y1, z+.05)); m.box(frame, (x0, y0+(y1-y0)*.62, z), (x1, y0+(y1-y0)*.62+.035, z+.05))
    for y, h, d in ((1.6, .13, .2), (3.27, .09, .14), (4.72, .1, .18), (4.82, .18, .34)): m.box(wall, (-W/2-.05, y, 0), (W/2+.05, y+h, d))
    m.box(wall, (-W/2-.05, 0, 0), (-.62, .28, .1)); m.box(wall, (.62, 0, 0), (W/2+.05, .28, .1))
    for x in (-3.85, -2.25, -.75, .75, 2.25, 3.85):
        m.box(wall, (x-.13, 1.73, 0), (x+.13, 4.6, .12)); m.box(wall, (x-.18, 1.73, 0), (x+.18, 1.9, .16)); m.box(wall, (x-.18, 4.5, 0), (x+.18, 4.72, .17))
    m.box(wall, (-W/2, 0, -1.2), (W/2, H, -D-.01))
    return m

def helix():
    m = Model(); turns = 3; N = 260; h = 4.2; r = .62
    at = lambda t, s: (r*cos(t*turns*tau+s), (t-.5)*h, r*sin(t*turns*tau+s))
    for s, matter in ((0, "Matter/Glossy Red"), (pi*.86, "Matter/Pearl")): m.tube(matter, [at(i/N, s) for i in range(N+1)], .085, 18, repeat=(1, 30))
    for i in range(1, 33):
        t = i/33; a, b = at(t, 0), at(t, pi*.86); m.tube(STEEL, [a, b], .032, 10)
    return m

def crt_tv():
    m = Model(); shell, dark, metal = "Matter/Glossy Red", BLACK, STEEL
    m.rounded(shell, (0, 0, -.12), (1.0, .76, .62), .12, 5)
    # La façade creusée, puis la vitre bombée du tube.
    W, H, Z = .74, .56, .5
    def corners(w, h, r, n=8): return [(sx*(w-r)+r*cos(a), sy*(h-r)+r*sin(a)) for sx, sy, a0 in ((1, 1, 0), (-1, 1, pi/2), (-1, -1, pi), (1, -1, 3*pi/2)) for a in (a0+pi/2*k/n for k in range(n+1))]
    shift = lambda points: [(x-.16, y+.02) for x, y in points]
    m.frame(dark, shift(corners(W+.07, H+.07, .13)), shift(corners(W, H, .16)), Z-.05, Z+.06)
    rim = corners(W, H, .16); n = len(rim); rows = 8; ids = []
    for k in range(rows+1):
        t = k/rows; row = []
        for x, y in rim:
            u, v = x*t, y*t; bulge = .09*(1-(u/W)**2*.55-(v/H)**2*.45)
            row.append(m.corner((u-.16, v+.02, Z-.02+bulge), ((u/W+1)/2, (1-v/H)/2), (u*.24, v*.24, 1)))
        ids.append(row)
    for k in range(rows):
        for i in range(n):
            j = (i+1) % n; m.face(GLOW, ids[k][i], ids[k+1][i], ids[k+1][j]); m.face(GLOW, ids[k][i], ids[k+1][j], ids[k][j])
    def knob(y, r):
        m.tube(metal, [(.78, y, Z-.02), (.78, y, Z+.09)], r, 28); m.tube(dark, [(.78, y+r*.45, Z+.09), (.78, y+r*.45, Z+.1)], r*.14, 10)
    knob(.42, .1); knob(.14, .1)
    for k in range(7): m.box(dark, (.68, -.52+k*.065, Z-.02), (.88, -.49+k*.065, Z+.02))
    for s in (-1, 1):
        m.tube(metal, [(s*.62, -.74, .2), (s*.78, -1.06, .3)], lambda t: .045-.018*t, 14); m.tube(metal, [(s*.62, -.74, -.45), (s*.78, -1.06, -.6)], lambda t: .045-.018*t, 14)
        m.tube(metal, [(s*.05, .74, -.15), (s*.62, 1.62, -.2)], lambda t: .016-.006*t, 10); m.rounded(metal, (s*.62, 1.62, -.2), (.03, .03, .03), .029, 3)
    m.tube(dark, [(0, .72, -.15), (0, .82, -.15)], .14, 24)
    return m

def pennant():             # un fanion de toile, pointe en bas, gonflé par le vent, avec son ourlet et sa corde
    m = Model(); cloth, rope = "Matter/White Ceramic", STONE; w, h = .5, 1.25
    def at(u, v, d): x = (u-.5)*2*w*(1-v*.98); return (x, h*(.5-v), .10*sin(u*pi*2.0+.6)*(v**.7) + .16*sin(v*pi) + d)
    m.sheet(cloth, lambda u, v: at(u, 1-v, .012), 18, 26, repeat=(1, 1)); m.sheet(cloth, lambda u, v: at(1-u, 1-v, -.012), 18, 26, repeat=(1, 1))
    m.t = [(u, 1-v) for u, v in m.t]
    m.sheet(rope, lambda u, v: ((u-.5)*2*w*1.16, h*.5+.02+.03*cos(v*2*pi), .03*sin(v*2*pi)), 2, 10, closed_v=True)
    return m

# ── Supports à habiller d'images ── Chaque face est une partie, dans l'ordre où on la compte : face 1, face 2… Une image
# va de 0 à 1 sur chacune, haut en haut. Ce qui n'est pas une face (tranches, encadrements) vient après.
QUAD = [(0, 1), (1, 1), (1, 0), (0, 0)]
class Support(Model):
    def __init__(self, rest=STONE): super().__init__(); self.matter = {}; self.rest = rest
    def side(self, part, corners, uvs=QUAD, matter="Matter/White Ceramic"):       # coins : bas gauche, bas droite, haut droite, haut gauche, vus de dehors
        self.matter.setdefault(part, matter); self.flat(part, corners, uvs)
    # Un bloc posé en `at`, tourné de `turn` : une partie par face nommée, le reste dans `rest`.
    def block(self, names, lo, hi, turn=0.0, at=(0, 0, 0), rest="rest"):
        x0, y0, z0 = lo; x1, y1, z1 = hi
        def put(x, y, z): return (at[0]+x*cos(turn)+z*sin(turn), at[1]+y, at[2]-x*sin(turn)+z*cos(turn))
        for face, q in (("front", ((x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1))), ("right", ((x1,y0,z1),(x1,y0,z0),(x1,y1,z0),(x1,y1,z1))), ("back", ((x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0))),
                        ("left", ((x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0))), ("top", ((x0,y1,z1),(x1,y1,z1),(x1,y1,z0),(x0,y1,z0))), ("bottom", ((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)))):
            corners = [put(*c) for c in q]
            if face in names: self.side(names[face], corners)
            elif rest: self.side(rest, corners, matter=self.rest)
    def write(self, path):       # ce qui n'est pas une face se range à la fin : les numéros des faces se suivent
        last = [p for p in self.parts if p == "rest"]
        self.parts = {p: f for p, f in self.parts.items() if p not in last} | {p: self.parts[p] for p in last}; return super().write(path)

def support_cube():
    m = Support(); m.block({f: f for f in ("front", "right", "back", "left", "top", "bottom")}, (-1, -1, -1), (1, 1, 1)); return m

def support_three_cubes():      # trois cubes empilés, de plus en plus petits, chacun tourné par rapport à celui du dessous
    m = Support(BLACK); y = 0.0
    for name, h, turn in (("low", 1.0, 0.0), ("middle", .78, .52), ("high", .58, -.30)):
        m.block({f: f"{name} {f}" for f in ("front", "right", "back", "left", "top")}, (-h, 0, -h), (h, 2*h, h), turn, (0, y, 0)); y += 2*h
    return m

def holed(m, part, x0, y0, x1, y1, z, holes, deep, reveal="rest"):      # un mur percé, une seule image sur tout ; les tableaux des baies vont au reste
    ex = sorted({x0, x1} | {h[0] for h in holes} | {h[2] for h in holes}); ey = sorted({y0, y1} | {h[1] for h in holes} | {h[3] for h in holes})
    for a, b in zip(ex, ex[1:]):
        for c, d in zip(ey, ey[1:]):
            if any(h[0] <= a and b <= h[2] and h[1] <= c and d <= h[3] for h in holes): continue
            q = ((a, c), (b, c), (b, d), (a, d)); m.side(part, [(x, y, z) for x, y in q], [((x-x0)/(x1-x0), 1-(y-y0)/(y1-y0)) for x, y in q])
    for a, c, b, d in holes:
        for q in ([(a,c,z),(a,d,z),(a,d,z-deep),(a,c,z-deep)], [(b,c,z-deep),(b,d,z-deep),(b,d,z),(b,c,z)], [(a,d,z),(b,d,z),(b,d,z-deep),(a,d,z-deep)], [(a,c,z-deep),(b,c,z-deep),(b,c,z),(a,c,z)]): m.side(reveal, q, matter=m.rest)

def support_modern():           # une tour, un grand volume en avant, un attique, un rez-de-chaussée vitré
    m = Support(); deep = .35
    tower = [(-7.2, y, -3.8, y+.75) for y in (1.0, 2.6, 4.2, 5.8, 7.4)]; bays = [(x, 3.6, x+2.9, 6.6) for x in (-2.3, 1.05, 4.4)]
    holed(m, "tower", -8, 0, -3, 9.6, 0, tower, deep)
    holed(m, "block", -3, 2.6, 8, 7.6, 1.4, bays, deep)
    m.side("attic", [(-3, 7.6, .2), (4.6, 7.6, .2), (4.6, 9.6, .2), (-3, 9.6, .2)])
    m.side("ground", [(-3, 0, -.5), (8, 0, -.5), (8, 2.6, -.5), (-3, 2.6, -.5)])
    for a, c, b, d in bays:       # un seul film derrière les trois grandes baies
        m.side("bays", [(a, c, 1.4-deep), (b, c, 1.4-deep), (b, d, 1.4-deep), (a, d, 1.4-deep)], [((x+2.3)/9.6, 1-(y-3.6)/3.0) for x, y in ((a, c), (b, c), (b, d), (a, d))])
    for a, c, b, d in tower: m.side("strips", [(a, c, -deep), (b, c, -deep), (b, d, -deep), (a, d, -deep)])
    m.side("side", [(8, 2.6, 1.4), (8, 2.6, -3), (8, 7.6, -3), (8, 7.6, 1.4)])
    m.side("under", [(-3, 2.6, -.5), (8, 2.6, -.5), (8, 2.6, 1.4), (-3, 2.6, 1.4)])
    # Ce qui ferme les volumes : côtés, terrasses, dos.
    for q in ([(-8,0,-3),(-8,0,0),(-8,9.6,0),(-8,9.6,-3)], [(-3,2.6,0),(-3,2.6,1.4),(-3,7.6,1.4),(-3,7.6,0)], [(-3,7.6,0),(-3,7.6,.2),(-3,9.6,.2),(-3,9.6,0)], [(4.6,7.6,.2),(4.6,7.6,-3),(4.6,9.6,-3),(4.6,9.6,.2)], [(8,0,-.5),(8,0,-3),(8,2.6,-3),(8,2.6,-.5)],
              [(-3,0,0),(-3,0,-.5),(-3,2.6,-.5),(-3,2.6,0)], [(-3,7.6,1.4),(4.6,7.6,1.4),(4.6,7.6,.2),(-3,7.6,.2)], [(4.6,7.6,1.4),(8,7.6,1.4),(8,7.6,-3),(4.6,7.6,-3)], [(-8,9.6,0),(-3,9.6,0),(-3,9.6,-3),(-8,9.6,-3)], [(-3,9.6,.2),(4.6,9.6,.2),(4.6,9.6,-3),(-3,9.6,-3)],
              [(4.6,0,-3),(-8,0,-3),(-8,9.6,-3),(4.6,9.6,-3)], [(8,0,-3),(4.6,0,-3),(4.6,7.6,-3),(8,7.6,-3)]): m.side("rest", q, matter=m.rest)
    return m

def support_classic():          # un avant-corps à quatre colonnes sous son fronton, deux ailes de fenêtres
    m = Support(); W, H, deep = 8.0, 7.2, .35; front = 1.5
    windows = [(x-.45, y, x+.45, y+h) for x in (-6.9, -5.2, -3.5, 3.5, 5.2, 6.9) for y, h in ((1.0, 1.5), (3.6, 2.0))] + [(x-.45, 4.0, x+.45, 5.6) for x in (-1.45, 0, 1.45)]
    door = (-.7, .6, .7, 3.0); holed(m, "wall", -W, 0, W, H, 0, windows + [door], deep)
    peak = [(-2.75, 7.5, front), (2.75, 7.5, front), (0, 9.2, front)]; m.side("pediment", peak, [(.0, 1), (1, 1), (.5, 0)])
    for x in (-2.25, -.75, .75, 2.25):                                            # une image par colonne, enroulée du côté du public
        profile = [(.30, .6), (.30, .8), (.24, .86), (.235, 3.0), (.20, 6.2), (.27, 6.3), (.30, 6.5)]; sides = 24
        for (r0, a), (r1, b) in zip(profile, profile[1:]):
            slope = unit((b-a, r0-r1, 0)); rows = []
            for rr, y in ((r0, a), (r1, b)):
                rows.append([m.corner((x+rr*sin(tau*(i/sides-.5)), y, front-.32+rr*cos(tau*(i/sides-.5))), (min(max(2*(i/sides-.25), 0), 1), 1-(y-.6)/5.9), (slope[0]*sin(tau*(i/sides-.5)), slope[1], slope[0]*cos(tau*(i/sides-.5)))) for i in range(sides+1)])
            m.matter.setdefault("columns", "Matter/White Ceramic")
            for i in range(sides): m.face("columns", rows[0][i], rows[0][i+1], rows[1][i+1]); m.face("columns", rows[0][i], rows[1][i+1], rows[1][i])
    for a, c, b, d in windows: m.side("windows", [(a, c, -deep), (b, c, -deep), (b, d, -deep), (a, d, -deep)])
    m.side("door", [(door[0], door[1], -deep), (door[2], door[1], -deep), (door[2], door[3], -deep), (door[0], door[3], -deep)])
    m.side("frieze", [(-2.75, 6.5, front), (2.75, 6.5, front), (2.75, 7.3, front), (-2.75, 7.3, front)])
    m.side("steps", [(-3.1, 0, front+.7), (3.1, 0, front+.7), (3.1, .2, front+.7), (-3.1, .2, front+.7)], [(0, 1), (1, 1), (1, .667), (0, .667)])
    for k in (1, 2): z = front+.7-.3*k; m.side("steps", [(-3.1, .2*k, z), (3.1, .2*k, z), (3.1, .2*k+.2, z), (-3.1, .2*k+.2, z)], [(0, 1-k/3), (1, 1-k/3), (1, 2/3-k/3), (0, 2/3-k/3)])
    rest = lambda lo, hi: m.box("rest", lo, hi); m.matter.setdefault("rest", m.rest)
    for k in range(3): rest((-3.1, .2*k, 0), (3.1, .2*k+.199, front+.699-.3*k))
    rest((-2.75, 6.5, 0), (2.75, 7.3, front-.001)); rest((-2.95, 7.3, 0), (2.95, 7.5, front+.2)); rest((-W-.15, H-.3, 0), (-2.95, H, .3)); rest((2.95, H-.3, 0), (W+.15, H, .3)); rest((-W-.05, 3.1, 0), (-2.75, 3.25, .14)); rest((2.75, 3.1, 0), (W+.05, 3.25, .14))
    rest((-W, H, -.3), (W, H+.55, -.05)); rest((-W, 0, -2.4), (W, H, -deep-.01))
    for s in (-1, 1):                                                             # les deux pentes du fronton et leur corniche
        low, high = (s*2.95, 7.5), (0, 9.33); q = [(low[0], low[1], front+.2), (high[0], high[1], front+.2), (high[0], high[1], 0), (low[0], low[1], 0)]; m.side("rest", q[::-1] if s < 0 else q, matter=m.rest)
        a, b, c, d = (s*2.95, 7.5), (0, 9.33), (0, 9.2), (s*2.75, 7.5); q = [(x, y, front+.2) for x, y in (d, a, b, c)]; m.side("rest", q if s > 0 else q[::-1], matter=m.rest)
        q = [(x, y, front+z) for (x, y), z in ((d, 0), (d, .2), (c, .2), (c, 0))]; m.side("rest", q if s > 0 else q[::-1], matter=m.rest)
    for a, c, b, d in windows: rest((a-.12, c-.12, 0), (b+.12, c, .14)); rest((a-.1, d, 0), (b+.1, d+.14, .12))
    return m

def support_panels():           # sept panneaux en paravent, le plus haut au milieu, et le pupitre devant
    m = Support(BLACK); wide, thick = 2.1, .12; x = -6.6
    for i in range(7):
        far = abs(i-3); h = 6.6-.75*far; turn = (.34 if i % 2 else -.34) if i != 3 else 0.0; at = (x, .3+.12*far, -.9+.42*far)
        m.block({"front": f"panel {i+1}"}, (-wide/2, 0, -thick), (wide/2, h, 0), turn, at); x += 2.2
    m.block({"front": "booth"}, (-1.5, 0, 1.6), (1.5, 1.15, 2.4), rest="rest"); m.box("rest", (-7.9, -.25, -2.2), (7.9, 0, 3.2))
    return m

def support_arch():             # une arche en plein cintre : piles, bandeau, dessous, dessus et dos
    m = Support(); inner, outer, spring, z0, z1, n = 1.9, 2.9, 3.0, -.9, .9, 40
    m.side("left pillar", [(-outer, 0, z1), (-inner, 0, z1), (-inner, spring, z1), (-outer, spring, z1)]); m.side("right pillar", [(inner, 0, z1), (outer, 0, z1), (outer, spring, z1), (inner, spring, z1)])
    ring = lambda r, i: (-r*cos(pi*i/n), spring+r*sin(pi*i/n))
    path = lambda r: [(-r, 0.0)] + [ring(r, i) for i in range(n+1)] + [(r, 0.0)]
    def along(points): total = [0.0]; [total.append(total[-1]+math.dist(a, b)) for a, b in zip(points, points[1:])]; return [t/total[-1] for t in total]
    def band(part, z, back):                                                     # le demi-anneau, l'image courbée le long de l'arc
        rows = [[m.corner((*ring(r, i), z), ((1-i/n) if back else i/n, v), (0, 0, -1 if back else 1)) for i in range(n+1)] for r, v in ((inner, 1), (outer, 0))]
        m.matter.setdefault(part, "Matter/White Ceramic")
        for i in range(n):
            for t in ((rows[0][i], rows[0][i+1], rows[1][i+1]), (rows[0][i], rows[1][i+1], rows[1][i])): m.face(part, *(t[::-1] if back else t))
    band("arch", z1, False)
    for part, r, way in (("inside", inner, -1), ("outside", outer, 1)):            # d'un pied à l'autre, lissé dans la courbe
        points = path(r); at = along(points); m.matter.setdefault(part, "Matter/White Ceramic"); rows = []
        for z, v in ((z1, 1), (z0, 0)):
            rows.append([m.corner((x, y, z), (u, v), (way*(x if y > spring else math.copysign(1, x)), way*max(y-spring, 0), 0)) for (x, y), u in zip(points, at)])
        for i in range(len(points)-1):
            for t in ((rows[0][i], rows[0][i+1], rows[1][i+1]), (rows[0][i], rows[1][i+1], rows[1][i])): m.face(part, *(t if way > 0 else t[::-1]))
    for x0, x1 in ((-outer, -inner), (inner, outer)): m.side("back", [(x1, 0, z0), (x0, 0, z0), (x0, spring, z0), (x1, spring, z0)], [(.5-x/outer/2, 1-y/(spring+outer)) for x, y in ((x1, 0), (x0, 0), (x0, spring), (x1, spring))])
    rows = [[m.corner((*ring(r, i), z0), (.5-ring(r, i)[0]/outer/2, 1-ring(r, i)[1]/(spring+outer)), (0, 0, -1)) for i in range(n+1)] for r in (inner, outer)]
    for i in range(n): m.face("back", rows[1][i+1], rows[0][i+1], rows[0][i]); m.face("back", rows[1][i], rows[1][i+1], rows[0][i])
    for x0, x1 in ((-outer, -inner), (inner, outer)): m.box("rest", (x0-.18, -.45, z0-.18), (x1+.18, 0, z1+.18))
    m.matter["rest"] = m.rest
    return m

def round_opening():            # un grand mur plat percé d'une bouche ronde, au bord arrondi : de face, puis dedans
    m = Model(); wide, high, lip, deep, n = 9.0, 5.0, .10, .55, 144; rows = []
    def outside(a):              # le point du cadre dans la direction `a`
        far = min(wide/max(abs(cos(a)), 1e-9), high/max(abs(sin(a)), 1e-9)); return far
    profile = [(1.0, -deep, (-1, 0))] + [(1+lip-lip*cos(pi/2*i/8), -lip+lip*sin(pi/2*i/8), (-cos(pi/2*i/8), sin(pi/2*i/8))) for i in range(9)]
    for r, z, (away, front) in profile: rows.append([m.corner((r*cos(tau*i/n), r*sin(tau*i/n), z), (.5+r*cos(tau*i/n)/wide/2, .5-r*sin(tau*i/n)/high/2), (away*cos(tau*i/n), away*sin(tau*i/n), front)) for i in range(n+1)])
    corner = math.atan2(high, wide); marks = [tau*i/n for i in range(n+1)]
    for c in (corner, pi-corner, pi+corner, tau-corner): marks[min(range(n+1), key=lambda i: abs(marks[i]-c))] = c      # les coins du mur tombent sur un point
    rows.append([m.corner((outside(a)*cos(a), outside(a)*sin(a), 0), (.5+outside(a)*cos(a)/wide/2, .5-outside(a)*sin(a)/high/2), (0, 0, 1)) for a in marks])
    for a, b in zip(rows, rows[1:]):
        for i in range(n): m.face("Matter/White Ceramic", a[i], b[i], b[i+1]); m.face("Matter/White Ceramic", a[i], b[i+1], a[i+1])
    return m

SUPPORTS = {"support_cube": support_cube, "support_three_cubes": support_three_cubes, "support_modern": support_modern, "support_classic": support_classic, "support_panels": support_panels, "support_arch": support_arch}

def only(make, part):      # une seule matière d'un modèle, sans perdre sa place : deux coins vides gardent la taille de l'ensemble
    whole, m = make(), Model(); low = [min(p[k] for p in whole.v) for k in range(3)]; high = [max(p[k] for p in whole.v) for k in range(3)]
    for face in whole.parts[part]: m.face(part, *(m.corner(whole.v[i-1], whole.t[i-1], whole.n[i-1]) for i in face))
    for q in (low, high): c = [m.corner(tuple(q), (0, 0), (0, 1, 0)) for _ in range(3)]; m.face(part, *c)
    return m

ALL = {"pennant": pennant, "crt_tv": crt_tv, "soft_box": soft_box, "brick": brick, "bead": bead, "brilliant": brilliant, "torus_knot": torus_knot, "gothic_arch": gothic_arch, "gothic_pillar": gothic_pillar, "rose_window": rose_window,
       "tower_a": lambda: tower("a"), "tower_b": lambda: tower("b"), "tower_c": lambda: tower("c"), "crystal": crystal, "spiral_shell": shell, "mobius_band": mobius,
       "gear": gear, "curved_screen": curved_screen, "facade": facade, "facade_walls": lambda: only(facade, STONE), "facade_frames": lambda: only(facade, "Matter/White Ceramic"), "facade_windows": lambda: only(facade, "Matter/Neon Cyan"), "dna_helix": helix, "round_opening": round_opening} | SUPPORTS

if __name__ == "__main__":
    out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True); lines = []; matters = set()
    for name, make in ALL.items():
        model = make(); count = model.write(out / f"{name}.obj"); matters |= set(model.parts); matter = getattr(model, "matter", {})
        lines.append(f'  {{ from = "{(out / name).as_posix()}.obj", name = "{name}", parts = {{ {", ".join(f'["{p.replace(" ", "_")}"] = "{matter.get(p, p)}"' for p in model.parts)} }} }},\n'); print(f"{name:14} {count:6} triangles, {len(model.parts)} matière(s)")
    (out / "models.mtl").write_text("".join(f"newmtl {m.replace(' ', '_')}\nKd 1 1 1\n" for m in sorted(matters)), encoding="utf-8")
    (out / "models.lua").write_text("return {\n" + "".join(lines) + "}\n", encoding="utf-8")

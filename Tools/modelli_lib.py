# EYE IN THE SKY - la libreria dei modelli fatti in Blender (Claude di Manu).
#
# La usano gli script delle famiglie di modelli (Tools/soldati_blender.py...). Un modello e' un Pezzo: punti, facce e, per
# ogni punto, colore / luce / ruvidezza / metallo / quanto prende la tinta. Niente texture: i particolari sono nei poligoni
# e nei colori dei punti (con l'ombra negli angoli e i bordi consumati calcolati qui).
#
# COORDINATE: quelle di Unreal, in centimetri: X avanti, Y destra, Z su. Solo all'uscita si passa a quelle di Blender (Y opposta).
# I DATI nel file: colore dei punti = radice quadrata del colore (il materiale lo rimette al quadrato), alfa = luce;
# UV0 = (ruvidezza, metallo), UV1 = (tinta, 0).
import bpy, math, os
import numpy as np
from mathutils import Vector, noise
from mathutils.bvhtree import BVHTree

PI = math.pi
FINEZZA = [1.0]   # (Claude di Simo) quanto sono fitte palle, tubi, cilindri e piastre (Tools/soldati_blender.py mette 1.6)


def fitto(n):
    return max(n, int(round(n * FINEZZA[0])))


def V(*a):
    return np.array(a, dtype=float)


def unit(v):
    v = np.asarray(v, dtype=float)
    n = np.linalg.norm(v)
    return v / n if n > 1e-9 else v


def rot(pitch=0.0, yaw=0.0, roll=0.0):
    """Come FRotator di Unreal (gradi): le colonne sono X, Y, Z girati."""
    p, y, r = (math.radians(a) for a in (pitch, yaw, roll))
    sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    return np.array([
        [cp * cy, cp * sy, sp],
        [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp],
        [-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp]]).T


class Mat:
    """Di cosa e' fatto: colore, ruvidezza, metallo, luce, quanto prende la tinta, colore dei bordi consumati, sporco."""
    def __init__(self, col, rough=0.6, metal=0.0, glow=0.0, tint=0.0, edge=None, var=0.18, groove=0.35, crack=None, vivo=False):
        self.vivo = vivo   # un uovo: ball() lo fa di gelatina scura col tuorlo acceso e l'ombra di chi c'e' dentro
        self.col = V(*col); self.rough = rough; self.metal = metal; self.glow = glow; self.tint = tint
        self.edge = None if edge is None else V(*edge); self.var = var; self.groove = groove; self.crack = crack


class Pezzo:
    def __init__(self):
        self.v = []; self.f = []; self.c = []; self.d = []; self.n = 0; self.mats = []

    def add(self, verts, faces, mat, shade=None):
        """Aggiunge una forma chiusa. shade: per ogni punto, quanto e' chiaro (1 = pieno)."""
        verts = np.asarray(verts, dtype=float)
        faces = [tuple(x) for x in faces]
        # il verso delle facce: il volume dev'essere positivo (nelle coordinate di Blender, con la Y opposta)
        w = verts * V(1, -1, 1)
        vol = 0.0
        for q in faces:
            for k in range(1, len(q) - 1):
                vol += np.dot(w[q[0]], np.cross(w[q[k]], w[q[k + 1]]))
        if vol < 0:
            faces = [q[::-1] for q in faces]
        n = len(verts)
        sh = np.ones(n) if shade is None else np.clip(np.asarray(shade, dtype=float), 0, 3)
        self.v.append(verts)
        self.f += [tuple(i + self.n for i in q) for q in faces]
        self.c.append(mat.col[None, :] * sh[:, None])
        self.d.append(np.tile([mat.glow, mat.rough, mat.metal, mat.tint], (n, 1)).astype(float))
        self.mats.append((self.n, self.n + n, mat))
        self.n += n
        return self

    def join(self, other, R=None, t=None, s=1.0):
        """Attacca un altro pezzo, girato e spostato."""
        if not other.n:
            return self
        P = np.vstack(other.v) * s
        if R is not None:
            P = P @ np.asarray(R).T
        if t is not None:
            P = P + np.asarray(t, dtype=float)
        self.v.append(P)
        mirrored = (R is not None and np.linalg.det(R) < 0) != (np.prod(np.atleast_1d(s)) < 0 and np.size(s) == 3)
        self.f += [tuple(i + self.n for i in (q[::-1] if mirrored else q)) for q in other.f]
        self.c.append(np.vstack(other.c)); self.d.append(np.vstack(other.d))
        self.mats += [(a + self.n, b + self.n, m) for a, b, m in other.mats]
        self.n += other.n
        return self

    def pos(self):
        return np.vstack(self.v)

    def bvh(self):
        return BVHTree.FromPolygons([Vector(p) for p in self.pos()], self.f)


def mirror(p):
    """Lo stesso pezzo, riflesso a destra/sinistra."""
    return Pezzo().join(p, R=np.diag([1.0, -1.0, 1.0]))


# ----------------------------------------------------------------------
# LE FORME
# ----------------------------------------------------------------------
def _frames(P, ref):
    P = np.asarray(P, dtype=float)
    T = np.gradient(P, axis=0)
    T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
    A = np.asarray(ref, dtype=float)[None, :] - (T @ np.asarray(ref, dtype=float))[:, None] * T
    for i in range(len(P)):
        if np.linalg.norm(A[i]) < 1e-3:
            A[i] = np.cross(T[i], V(0.3, 0.9, 0.2))
    A /= np.linalg.norm(A, axis=1, keepdims=True)
    B = np.cross(T, A)
    return P, T, A, B


def spline(pts, n):
    """Una curva morbida (Catmull-Rom) per quei punti."""
    pts = np.asarray(pts, dtype=float)
    if len(pts) == 2:
        t = np.linspace(0, 1, n)[:, None]
        return pts[0] * (1 - t) + pts[1] * t
    Q = np.vstack([2 * pts[0] - pts[1], pts, 2 * pts[-1] - pts[-2]])
    out = []
    m = len(pts) - 1
    for u in np.linspace(0, m, n):
        i = min(int(u), m - 1); t = u - i
        a, b, c, d = Q[i], Q[i + 1], Q[i + 2], Q[i + 3]
        out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out)


def loft(p, mat, path, rad, ref=(1, 0, 0), seg=16, exp=2.0, disp=None, shade=None):
    """Un tubo lungo una curva: rad = (n, 2) i raggi lungo ref e di lato; exp > 2 = piu' squadrato."""
    P, T, A, B = _frames(path, ref)
    n = len(P)
    rad = np.asarray(rad, dtype=float)
    if rad.ndim == 1:
        rad = np.stack([rad, rad], 1)
    th = np.arange(seg) / seg * 2 * PI
    c, s = np.cos(th), np.sin(th)
    e = 2.0 / exp
    c = np.sign(c) * np.abs(c) ** e; s = np.sign(s) * np.abs(s) ** e
    k = np.ones((n, seg))
    if disp is not None:
        for i in range(n):
            k[i] = disp(i / max(n - 1, 1), th)
    vs = P[:, None, :] + A[:, None, :] * (rad[:, 0:1] * c[None, :] * k)[:, :, None] + B[:, None, :] * (rad[:, 1:2] * s[None, :] * k)[:, :, None]
    sh = np.ones((n, seg))
    if disp is not None:
        sh = np.clip(1.0 + (k - 1.0) * mat.groove * 12.0, 0.25, 1.25)
    if shade is not None:
        for i in range(n):
            sh[i] *= shade(i / max(n - 1, 1), th)
    verts = np.vstack([vs.reshape(-1, 3), P[0:1], P[-1:]])
    sh = np.concatenate([sh.reshape(-1), [sh[0].mean(), sh[-1].mean()]])
    F = []
    for i in range(n - 1):
        for j in range(seg):
            j2 = (j + 1) % seg
            F.append((i * seg + j, i * seg + j2, (i + 1) * seg + j2, (i + 1) * seg + j))
    a, b = n * seg, n * seg + 1
    for j in range(seg):
        j2 = (j + 1) % seg
        F.append((a, j2, j)); F.append((b, (n - 1) * seg + j, (n - 1) * seg + j2))
    p.add(verts, F, mat, sh)
    return p


def tube(p, mat, pts, r1, r2=None, seg=8, n=None, ridges=0, depth=0.15):
    """Cavi, vene, tubi."""
    r2 = r1 if r2 is None else r2
    seg = fitto(seg); n = fitto(n or max(3, len(pts) * 5))
    P = spline(pts, n)
    r = np.linspace(r1, r2, n)
    if ridges:
        r = r * (1.0 - depth * (0.5 + 0.5 * np.cos(np.linspace(0, ridges * 2 * PI, n))))
    ref = (0, 0, 1) if abs(unit(P[-1] - P[0])[2]) < 0.8 else (1, 0, 0)
    return loft(p, mat, P, r, ref, seg)


def cyl(p, mat, a, b, r1, r2=None, seg=16, bevel=0.12):
    """Un cilindro con gli spigoli smussati."""
    a, b = V(*a), V(*b); seg = fitto(seg)
    r2 = r1 if r2 is None else r2
    L = np.linalg.norm(b - a)
    e = min(bevel * max(r1, r2), L * 0.3) / max(L, 1e-6)
    t = np.array([0, e, e + 1e-3, 1 - e - 1e-3, 1 - e, 1.0])
    r = r1 + (r2 - r1) * t
    r[0] -= bevel * r1; r[-1] -= bevel * r2
    d = unit(b - a)
    ref = (0, 0, 1) if abs(d[2]) < 0.8 else (1, 0, 0)
    return loft(p, mat, a[None] + (b - a)[None] * t[:, None], r, ref, seg)


def muscle(p, mat, a, b, ra, rb, ref=(1, 0, 0), fib=7, depth=0.10, bend=(0, 0, 0), peak=0.45, ends=0.25, seg=None, n=15):
    """Un muscolo: un fuso da a a b, con le fibre scavate per il lungo."""
    a, b = V(*a), V(*b)
    P = spline([a, a + (b - a) * peak + V(*bend), b], n)
    t = np.linspace(0, 1, n)
    q = np.where(t < peak, t / peak * 0.5, 0.5 + (t - peak) / (1 - peak) * 0.5)
    prof = ends + (1 - ends) * np.sin(q * PI) ** 0.75
    prof[0] *= 0.55; prof[-1] *= 0.55
    seg = seg or max(16, fib * 5)
    d = None
    if fib:
        d = lambda u, th: 1.0 - depth * (1.0 - np.abs(np.sin(th * fib / 2.0 + 0.5 * math.sin(u * 5.0)))) ** 2.2 * min(1.0, 6 * math.sin(max(u, 0.02) * PI))
    return loft(p, mat, P, np.stack([ra * prof, rb * prof], 1), ref, seg, disp=d)


def ball(p, mat, c, r, R=None, seg=20, ring=12, disp=None, exp=2.0):
    """Un ellissoide (exp > 2: piu' squadrato). disp(dir) -> quanto gonfia."""
    c = V(*c); r = V(*np.broadcast_to(r, 3)); seg, ring = fitto(seg), fitto(ring)
    if mat.vivo and max(r) > 11: seg, ring = max(seg, 26), max(ring, 18)
    vs, F = [V(0, 0, 1)], []
    for i in range(1, ring):
        el = PI * i / ring
        for j in range(seg):
            az = 2 * PI * j / seg
            vs.append(V(math.sin(el) * math.cos(az), math.sin(el) * math.sin(az), math.cos(el)))
    vs.append(V(0, 0, -1))
    vs = np.array(vs)
    if exp != 2.0:
        vs = vs / (np.sum(np.abs(vs) ** exp, axis=1) ** (1 / exp))[:, None]
    sh = None
    if disp is not None:
        k = np.array([disp(u) for u in vs])
        sh = np.clip(1.0 + (k - 1.0) * mat.groove * 12.0, 0.25, 1.25)
        vs = vs * k[:, None]
    if mat.vivo:
        o = float(c @ V(0.37, 0.71, 0.53)); a = o * 2.399; t = vs @ unit(V(math.cos(a), math.sin(a), 0.35 + 0.3 * math.sin(o * 1.7)))
        n = np.sin(vs[:, 0] * 5.1 + o) * np.sin(vs[:, 1] * 4.7 + o * 1.3) * np.sin(vs[:, 2] * 4.3 + 1.0)
        s = np.where(t < 0, -t * 0.92, t) + 0.10 * n; y = np.clip((s - 0.38) / 0.55, 0, 1); y = y * y * (3 - 2 * y)
        sh = (0.20 + 2.4 * y * np.where((s > 0.80) & (s < 0.91), 0.22, 1.0) + 0.35 * np.clip(n, 0, 1)) * (1.0 if sh is None else sh)
    vs = vs * r
    if R is not None:
        vs = vs @ np.asarray(R).T
    for j in range(seg):
        F.append((0, 1 + j, 1 + (j + 1) % seg))
        F.append((len(vs) - 1, 1 + (ring - 2) * seg + (j + 1) % seg, 1 + (ring - 2) * seg + j))
    for i in range(ring - 2):
        for j in range(seg):
            j2 = (j + 1) % seg
            F.append((1 + i * seg + j, 1 + (i + 1) * seg + j, 1 + (i + 1) * seg + j2, 1 + i * seg + j2))
    p.add(vs + c, F, mat, sh)
    if mat.vivo: p.d[-1][:, 0] = mat.glow * np.clip(sh, 0.15, 2.2)   # la luce sta nel tuorlo, il bordo resta scuro
    return p


def grid_plate(p, mat, fn, nu, nv, thick, trim=None, trim_r=0.6, puff=0.0, shade=None, close=True):
    """Una piastra: fn(u, v) con u, v fra 0 e 1 -> (punto, normale). Spessa thick, col bordo (trim) intorno."""
    top, bot, sh = [], [], []
    for i in range(nu):
        for j in range(nv):
            u, w = i / (nu - 1), j / (nv - 1)
            P, N = fn(u, w)
            e = min(u, 1 - u, w, 1 - w)
            h = thick * (0.55 + 0.45 * min(1.0, e * 9)) + puff * (16 * u * (1 - u) * w * (1 - w)) ** 0.5
            top.append(P + N * h); bot.append(P - N * 0.25 * thick)
            sh.append(1.0 if shade is None else shade(u, w))
    n = nu * nv
    F = []
    I = lambda i, j: i * nv + j
    for i in range(nu - 1):
        for j in range(nv - 1):
            F.append((I(i, j), I(i + 1, j), I(i + 1, j + 1), I(i, j + 1)))
            F.append((n + I(i, j), n + I(i, j + 1), n + I(i + 1, j + 1), n + I(i + 1, j)))
    border = [(i, 0) for i in range(nu)] + [(nu - 1, j) for j in range(1, nv)] + [(i, nv - 1) for i in range(nu - 2, -1, -1)] + [(0, j) for j in range(nv - 2, 0, -1)]
    for k in range(len(border)):
        a, b = I(*border[k]), I(*border[(k + 1) % len(border)])
        F.append((a, n + a, n + b, b))
    p.add(np.array(top + bot), F, mat, np.array(sh + [s * 0.6 for s in sh]))
    if trim is not None:
        pts = [top[I(*b)] * 0.75 + bot[I(*b)] * 0.25 for b in border]
        pts = [q for k, q in enumerate(pts) if np.linalg.norm(q - pts[k - 1]) > 1e-3]
        if len(pts) > 3:
            ring_tube(p, trim, np.array(pts), trim_r)
    return p


def ring_tube(p, mat, pts, r, seg=6):
    """Un tubo chiuso ad anello lungo quei punti (i bordi d'oro)."""
    pts = np.asarray(pts, dtype=float)
    n = len(pts)
    T = np.roll(pts, -1, 0) - np.roll(pts, 1, 0)
    T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
    C = pts.mean(0)
    vs = []
    for i in range(n):
        A = pts[i] - C
        A = unit(A - np.dot(A, T[i]) * T[i]); B = np.cross(T[i], A)
        for j in range(seg):
            th = 2 * PI * j / seg
            vs.append(pts[i] + (A * math.cos(th) + B * math.sin(th)) * r)
    F = []
    for i in range(n):
        for j in range(seg):
            i2, j2 = (i + 1) % n, (j + 1) % seg
            F.append((i * seg + j, i * seg + j2, i2 * seg + j2, i2 * seg + j))
    return p.add(np.array(vs), F, mat)


def shell(p, mat, c, r, az, el, thick=1.0, trim=None, trim_r=0.6, nu=14, nv=10, R=None, lo=None, hi=None, puff=0.0, exp=2.0, shade=None):
    """Una piastra curva presa da un ellissoide: az, el = angoli (gradi) da..a; lo(s), hi(s) spostano il bordo sotto/sopra (gradi), s da -1 a 1."""
    c = V(*c); r = V(*np.broadcast_to(r, 3)); nu, nv = fitto(nu), fitto(nv)
    R = np.eye(3) if R is None else np.asarray(R)

    def fn(u, w):
        s = 2 * u - 1
        a = math.radians(az[0] + (az[1] - az[0]) * u)
        e0 = el[0] + (lo(s) if lo else 0.0); e1 = el[1] + (hi(s) if hi else 0.0)
        e = math.radians(e0 + (e1 - e0) * w)
        d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e))
        if exp != 2.0:
            d = d / (np.sum(np.abs(d) ** exp) ** (1 / exp))
        N = unit(np.sign(d) * np.abs(d) ** (exp - 1) / r)
        return R @ (d * r) + c, R @ N
    return grid_plate(p, mat, fn, nu, nv, thick, trim, trim_r, puff, shade)


def box(p, mat, c, size, R=None, bev=0.12, taper=1.0):
    """Una scatola con gli spigoli smussati (taper: la faccia davanti, +X, piu' piccola)."""
    c = V(*c); h = V(*size) / 2
    b = min(bev * 2 * h.min(), 0.9 * h.min()) if bev < 1 else min(bev, 0.9 * h.min())
    vs, F = [], []
    # tre anelli per faccia lungo X: spigoli tagliati
    prof = [(-h[0], b), (-h[0] + b, 0.0), (h[0] - b, 0.0), (h[0], b)]
    for k, (x, cut) in enumerate(prof):
        tp = taper if k > 1 else 1.0
        y, z = (h[1]) * tp, (h[2]) * tp
        o = [(y - cut, -z + b + 0 * cut), (y - cut, z - b), (y - b, z - cut), (-y + b, z - cut), (-y + cut, z - b), (-y + cut, -z + b), (-y + b, -z + cut), (y - b, -z + cut)]
        vs += [V(x, q[0], q[1]) for q in o]
    for i in range(3):
        for j in range(8):
            F.append((i * 8 + j, i * 8 + (j + 1) % 8, (i + 1) * 8 + (j + 1) % 8, (i + 1) * 8 + j))
    F.append(tuple(range(7, -1, -1))); F.append(tuple(24 + j for j in range(8)))
    vs = np.array(vs)
    if R is not None:
        vs = vs @ np.asarray(R).T
    return p.add(vs + c, F, mat)


def cuscino(p, mat, c, size, R=None, taper=1.0, exp=7.0, n=6):
    """(Claude di Manu) Una lastra bombata: come box ma con le facce appena curve e gli spigoli tondi (la luce ci scorre sopra)."""
    g = np.linspace(-1, 1, n + 1); vs, F, ids = [], [], {}
    def vert(q):
        k = tuple(np.round(q, 5))
        if k not in ids: ids[k] = len(vs); vs.append(q)
        return ids[k]
    for a in range(3):
        for s in (-1.0, 1.0):
            for i in range(n):
                for j in range(n):
                    q = []
                    for u, w in ((g[i], g[j]), (g[i + 1], g[j]), (g[i + 1], g[j + 1]), (g[i], g[j + 1])):
                        x = np.zeros(3); x[a] = s; x[(a + 1) % 3] = u; x[(a + 2) % 3] = w; q.append(vert(x))
                    F.append(q if s > 0 else q[::-1])
    vs = np.array(vs); vs = vs / (np.sum(np.abs(vs) ** exp, axis=1) ** (1 / exp))[:, None]
    k = 1.0 + (taper - 1.0) * np.clip((vs[:, 0] + 1) / 2, 0, 1); vs[:, 1] *= k; vs[:, 2] *= k
    vs = vs * V(*size) / 2
    if R is not None:
        vs = vs @ np.asarray(R).T
    return p.add(vs + V(*c), F, mat)


def infittisci(p, lato, massimo=24000):
    """(Claude di Manu) Divide i triangoli grandi (lati oltre "lato"): colori, sporco e crepe stanno nei punti, e ce ne vogliono tanti."""
    P = p.pos(); C = np.vstack(p.c); D = np.vstack(p.d); M = np.zeros(p.n, int)
    for k, (a, b, m) in enumerate(p.mats): M[a:b] = k
    T0 = np.array([(q[0], q[k], q[k + 1]) for q in p.f for k in range(1, len(q) - 1)])
    while True:
        P1, C1, D1, M1, T = P, C, D, M, T0
        for giro in range(6):
            E = np.sort(np.stack([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]], 1).reshape(-1, 2), 1)
            lung = np.linalg.norm(P1[E[:, 0]] - P1[E[:, 1]], axis=1) > lato
            if not lung.any() or len(T) > massimo * 2: break
            U = np.unique(E[lung], axis=0); base = len(P1); idx = {(a, b): base + i for i, (a, b) in enumerate(map(tuple, U))}
            P1 = np.vstack([P1, (P1[U[:, 0]] + P1[U[:, 1]]) / 2]); C1 = np.vstack([C1, (C1[U[:, 0]] + C1[U[:, 1]]) / 2]); D1 = np.vstack([D1, (D1[U[:, 0]] + D1[U[:, 1]]) / 2]); M1 = np.concatenate([M1, M1[U[:, 0]]])
            N = []
            g = lambda a, b: idx.get((min(a, b), max(a, b)))
            for a, b, c in T.tolist():
                x, y, z = g(a, b), g(b, c), g(c, a); n = (x is not None) + (y is not None) + (z is not None)
                if n == 0: N.append((a, b, c))
                elif n == 3: N += [(a, x, z), (x, b, y), (z, y, c), (x, y, z)]
                else:
                    while x is None or (n == 2 and y is None): a, b, c, x, y, z = b, c, a, y, z, x
                    if n == 1: N += [(a, x, c), (x, b, c)]
                    else: N += [(x, b, y), (a, x, y), (a, y, c)]
            T = np.array(N)
        if len(T) <= massimo or len(T) == len(T0): break   # (gia' fitto di suo: resta com'e')
        lato *= 1.25
    o = np.argsort(M1, kind="stable"); inv = np.empty(len(o), int); inv[o] = np.arange(len(o)); M1 = M1[o]
    p.v = [P1[o]]; p.c = [C1[o]]; p.d = [D1[o]]; p.f = [tuple(q) for q in inv[T].tolist()]; p.n = len(o)
    p.mats = [(int(np.searchsorted(M1, k)), int(np.searchsorted(M1, k, "right")), m) for k, (_, _, m) in enumerate(p.mats)]
    return p


def band_ring(p, mat, c, rad, w, t, R=None, seg=64, eyes=0, eye_fn=None, mat_in=None):
    """Una fascia d'oro ad anello (asse Z), larga w, spessa t, con un'incisione e gli occhi incastonati."""
    prof = [(0, -w / 2), (t, -w / 2 + t * 0.4), (t, -w * 0.32), (t * 0.55, -w * 0.28), (t * 0.55, w * 0.28), (t, w * 0.32), (t, w / 2 - t * 0.4), (0, w / 2)]
    m = len(prof)
    R = np.eye(3) if R is None else np.asarray(R)
    vs, sh = [], []
    for i in range(seg):
        a = 2 * PI * i / seg
        for k, (dr, z) in enumerate(prof):
            g = 0.35 * t * (1 if i % 2 else 0) if k in (3, 4) else 0.0
            vs.append(R @ V((rad + dr - g) * math.cos(a), (rad + dr - g) * math.sin(a), z) + V(*c))
            sh.append(0.7 if k in (3, 4) else 1.0)
    F = [(i * m + k, i * m + (k + 1) % m, ((i + 1) % seg) * m + (k + 1) % m, ((i + 1) % seg) * m + k) for i in range(seg) for k in range(m)]
    p.add(np.array(vs), F, mat, sh)
    for i in range(eyes):
        a = 2 * PI * i / eyes
        d = V(math.cos(a), math.sin(a), 0)
        if eye_fn:
            eye_fn(p, R @ (d * (rad + t * 0.6)) + V(*c), R @ d, R @ V(0, 0, 1))
    return p


def on_surface(bvh, pts, axis, off=0.15):
    """Proietta dei punti sulla superficie gia' fatta, da fuori lungo axis (per le vene e le cuciture)."""
    axis = unit(axis)
    out = []
    for q in pts:
        hit, nor, _, _ = bvh.ray_cast(Vector(V(*q) - axis * 200), Vector(axis))
        if hit is not None:
            nn = np.array(nor)
            if np.dot(nn, axis) > 0: nn = -nn
            out.append(np.array(hit) + nn * off)
    return out


def vein(p, mat, bvh, pts, axis, r=0.35, n=14, jag=1.2, seed=0):
    """Una vena (o una crepa luminosa) che segue la superficie."""
    S = spline([V(*q) for q in pts], n)
    rng = np.random.RandomState(abs(int(seed)) * 2 + (1 if seed < 0 else 0))
    ax = unit(axis)
    for i in range(1, n - 1):
        j = rng.normal(size=3) * jag
        S[i] += j - np.dot(j, ax) * ax
    Q = on_surface(bvh, S, axis, r * 0.35)
    # dove la superficie salta (un altro muscolo, il vuoto) la vena si spezza
    run = []
    for q in Q + [None]:
        if q is not None and (not run or np.linalg.norm(q - run[-1]) < 7.0):
            run.append(q); continue
        if len(run) >= 3:
            rr = np.linspace(r, r * 0.4, len(run))
            loft(p, mat, np.array(run), rr, (0.3, 0.2, 0.9), 5)
        run = [] if q is None else [q]
    return p


# ----------------------------------------------------------------------
# LA FINITURA: ombra negli angoli, bordi consumati, sporco, crepe
# ----------------------------------------------------------------------
def finish(p, ao_rays=20, ao_dist=14.0, ground=None, salto=1):
    P = p.pos(); C = np.vstack(p.c).copy(); D = np.vstack(p.d).copy()
    n = len(P)
    N = np.zeros((n, 3))
    E = []
    W = P * V(1, -1, 1)
    for q in p.f:
        fn = np.cross(W[q[1]] - W[q[0]], W[q[2]] - W[q[0]]) if len(q) == 3 else np.cross(W[q[2]] - W[q[0]], W[q[3 % len(q)]] - W[q[1]])
        for k, i in enumerate(q):
            N[i] += fn; E.append((i, q[(k + 1) % len(q)]))
    N *= V(1, -1, 1)
    N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
    E = np.array(E)
    d = P[E[:, 1]] - P[E[:, 0]]
    L = np.maximum(np.linalg.norm(d, axis=1), 1e-6)
    cur = np.zeros(n); cnt = np.zeros(n)
    k = -np.sum(N[E[:, 0]] * d, 1) / L
    np.add.at(cur, E[:, 0], k); np.add.at(cnt, E[:, 0], 1)
    k2 = np.sum(N[E[:, 1]] * d, 1) / L
    np.add.at(cur, E[:, 1], k2); np.add.at(cnt, E[:, 1], 1)
    cur = cur / np.maximum(cnt, 1)
    bvh = p.bvh()
    rng = np.random.RandomState(7)
    dirs = rng.normal(size=(ao_rays, 3)); dirs /= np.linalg.norm(dirs, axis=1, keepdims=True)
    ao = np.ones(n)
    for i in range(0, n, salto):          # salto > 1: solo per le foto di prova, l'ombra si calcola un punto ogni tanto
        o = Vector(P[i] + N[i] * 0.25)
        occ = 0.0
        for dd in dirs:
            x = unit(dd + N[i] * 1.05)
            h = bvh.ray_cast(o, Vector(x), ao_dist)
            if h[0] is not None:
                occ += 1.0 - 0.6 * h[3] / ao_dist
        ao[i] = 1.0 - occ / ao_rays
    if salto > 1: ao = np.interp(np.arange(n), np.arange(0, n, salto), ao[::salto])
    for a, b, m in p.mats:
        if m.glow >= 0.35:
            continue
        for i in range(a, b):
            q = Vector(P[i])
            nz = noise.noise(q * 0.11) * 0.6 + noise.noise(q * 0.45) * 0.4
            C[i] *= 1.0 + m.var * nz
            if m.crack is not None:
                cr = abs(noise.noise(q * 0.085 + Vector((31, 7, 3))))
                if cr < 0.028:
                    C[i] = C[i] * 0.45 + V(*m.crack) * 0.3
            if m.edge is not None:
                w = min(1.0, max(0.0, (cur[i] - 0.22) * 3.2)) * min(1.0, max(0.0, 0.75 + 1.4 * noise.noise(q * 0.35)))
                C[i] = C[i] * (1 - w) + m.edge * w
                D[i, 1] = D[i, 1] * (1 - 0.35 * w)
            s = 0.22 + 0.78 * ao[i] ** 1.25
            C[i] *= s
            D[i, 1] = min(1.0, D[i, 1] + 0.18 * (1 - ao[i]))
    p.v = [P]; p.c = [np.clip(C, 0, 1)]; p.d = [D]
    return p


# ----------------------------------------------------------------------
# L'USCITA
# ----------------------------------------------------------------------
B33 = bpy.app.version < (3, 4, 0)   # (Claude di Simo) questi script vanno anche con Blender 3.3


def liscio33(me, sharp):
    """Liscio, con gli spigoli vivi oltre 'sharp' gradi (Blender 3.3 non ha set_sharp_from_angle)."""
    n = len(me.polygons)
    me.polygons.foreach_set("use_smooth", np.ones(n, bool))
    N = np.zeros(n * 3, np.float32); me.polygons.foreach_get("normal", N); N = N.reshape(-1, 3)
    lp = np.zeros(len(me.loops), np.int32); me.loops.foreach_get("edge_index", lp)
    tot = np.zeros(n, np.int32); me.polygons.foreach_get("loop_total", tot); pf = np.repeat(np.arange(n), tot)
    o = np.argsort(lp, kind="stable"); e, f = lp[o], pf[o]
    due = np.flatnonzero(e[1:] == e[:-1]); viv = np.zeros(len(me.edges), bool)
    viv[e[due]] = (N[f[due]] * N[f[due + 1]]).sum(1) < math.cos(math.radians(sharp))
    me.edges.foreach_set("use_edge_sharp", viv)
    me.use_auto_smooth = True; me.auto_smooth_angle = math.pi


def to_object(p, name, sharp=38.0):
    """Il Pezzo come oggetto di Blender (in metri, Y opposta), coi colori e le due UV."""
    P = p.pos() * V(0.01, -0.01, 0.01)
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(q) for q in P], [], p.f)
    me.validate()
    C = np.vstack(p.c); D = np.vstack(p.d)
    li = np.zeros(len(me.loops), dtype=np.int32)
    me.loops.foreach_get("vertex_index", li)
    buf = np.concatenate([np.sqrt(np.clip(C, 0, 1)), D[:, 0:1]], 1)[li]
    col = me.vertex_colors.new(name="Col") if B33 else me.color_attributes.new("Col", 'FLOAT_COLOR', 'CORNER')
    col.data.foreach_set("color", buf.astype(np.float32).ravel())
    for nm, a, b in (("UVMap", D[:, 1], D[:, 2]), ("UV1", D[:, 3], np.zeros(len(D)))):
        uv = me.uv_layers.new(name=nm)
        uv.data.foreach_set("uv", np.stack([a, b], 1)[li].astype(np.float32).ravel())
    if B33: liscio33(me, sharp)
    else:
        me.shade_smooth()
        me.set_sharp_from_angle(angle=math.radians(sharp))
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def export_fbx(objs, folder):
    os.makedirs(folder, exist_ok=True)
    for o in objs:
        bpy.ops.object.select_all(action='DESELECT')
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        bpy.ops.export_scene.fbx(filepath=os.path.join(folder, o.name + ".fbx"), use_selection=True, object_types={'MESH'},
                                 mesh_smooth_type='FACE', **({} if B33 else {"colors_type": 'LINEAR'}), use_triangles=True, add_leaf_bones=False, bake_anim=False,
                                 axis_forward='-Z', axis_up='Y', global_scale=1.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE')


def preview_material():
    m = bpy.data.materials.get("Anteprima")
    if m:
        return m
    m = bpy.data.materials.new("Anteprima")
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial"); bs = nt.nodes.new("ShaderNodeBsdfPrincipled")
    at = nt.nodes.new("ShaderNodeVertexColor"); at.layer_name = "Col"
    sq = nt.nodes.new("ShaderNodeVectorMath"); sq.operation = 'MULTIPLY'
    if B33: sq.inputs[1].default_value = (1, 1, 1)   # i colori a byte arrivano gia' schiariti: il quadrato e' gia' fatto
    nt.links.new(at.outputs["Color"], sq.inputs[0]); B33 or nt.links.new(at.outputs["Color"], sq.inputs[1])
    uv = nt.nodes.new("ShaderNodeUVMap"); uv.uv_map = "UVMap"
    sp = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(uv.outputs[0], sp.inputs[0])
    nt.links.new(sq.outputs[0], bs.inputs["Base Color"])
    nt.links.new(sp.outputs[0], bs.inputs["Roughness"]); nt.links.new(sp.outputs[1], bs.inputs["Metallic"])
    nt.links.new(sq.outputs[0], bs.inputs["Emission" if B33 else "Emission Color"])
    k = nt.nodes.new("ShaderNodeMath"); k.operation = 'MULTIPLY'; k.inputs[1].default_value = 7.0
    nt.links.new(at.outputs["Alpha"], k.inputs[0]); nt.links.new(k.outputs[0], bs.inputs["Emission Strength"])
    nt.links.new(bs.outputs[0], out.inputs[0])
    return m


def clear():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    for me in list(bpy.data.meshes):
        bpy.data.meshes.remove(me)


def photo(path, look, dist, yaw=25.0, pitch=8.0, size=(900, 900), lens=55, sky=(0.10, 0.11, 0.14), samples=40):
    """La foto di prova: luce fredda dal cielo, calda di lato, pavimento bagnato."""
    sc = bpy.context.scene
    for o in list(bpy.data.objects):
        if o.type in ('LIGHT', 'CAMERA'):
            bpy.data.objects.remove(o)
    L = V(*look) * V(0.01, -0.01, 0.01)
    a, e = math.radians(yaw), math.radians(pitch)
    pos = L + V(math.cos(a) * math.cos(e), -math.sin(a) * math.cos(e), math.sin(e)) * dist * 0.01
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); cam.data.lens = lens
    cam.location = pos; cam.rotation_euler = Vector(L - pos).to_track_quat('-Z', 'Y').to_euler()
    sc.collection.objects.link(cam); sc.camera = cam
    for nm, loc, en, sz, col in (("Chiave", (3.2, -2.6, 4.5), 420, 2.5, (1, 0.93, 0.85)), ("Bordo", (-3.5, 2.5, 3.5), 520, 1.5, (0.6, 0.75, 1)), ("Riemp", (3, 4, 1.5), 130, 3, (0.8, 0.85, 1))):
        l = bpy.data.lights.new(nm, 'AREA'); l.energy = en; l.size = sz; l.color = col
        o = bpy.data.objects.new(nm, l); o.location = Vector(L) + Vector(loc) * (dist / 450)
        l.energy = en * (dist / 450) ** 2
        o.rotation_euler = (Vector(L) - o.location).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
    if sc.world is None:
        sc.world = bpy.data.worlds.new("W")
    sc.world.use_nodes = True
    bg = sc.world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (*sky, 1); bg.inputs[1].default_value = 1.0
    engines = [x.identifier for x in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items]
    sc.render.engine = 'BLENDER_EEVEE' if 'BLENDER_EEVEE' in engines else engines[0]
    sc.eevee.taa_render_samples = samples
    sc.render.resolution_x, sc.render.resolution_y = size
    sc.view_settings.view_transform = 'Filmic' if B33 else 'AgX'
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)


# ---------------------------------------------------------------- gli strati non si bucano (richiesta di Simo)
def _fuori(P, asse):
    """La direzione 'verso fuori' di ogni punto: via dalla linea spezzata 'asse' (o da un punto solo)."""
    A = np.asarray(asse, float).reshape(-1, 3)
    if len(A) > 1: A = np.concatenate([a + (b - a) * np.linspace(0, 1, 12)[:, None] for a, b in zip(A[:-1], A[1:])])
    d = P - A[np.argmin(((P[:, None] - A[None]) ** 2).sum(2), 1)] if len(P) * len(A) < 4e6 else np.concatenate([q - A[np.argmin(((q[:, None] - A[None]) ** 2).sum(2), 1)] for q in np.array_split(P, 1 + len(P) * len(A) // 2000000)])
    return d / np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-6)


def manca(P, bvh, N, margine=0.35, lim=5.0):
    """Di quanto ogni punto deve salire lungo N per stare sopra (margine) alla superficie bvh. 0 = va gia' bene."""
    h = np.zeros(len(P))
    for i in range(len(P)):
        q = bvh.ray_cast(Vector(P[i] + N[i] * lim), Vector(-N[i]), lim + margine)
        if q[0] is not None: h[i] = lim + margine - q[3]
    return h


def rialza_punti(P, bvh, asse, margine=0.35, lim=5.0, raggio=4.0, giri=2):
    """Solleva una corazza dove quello che c'e' sotto la buca, portando su anche i punti vicini perche' resti liscia."""
    from mathutils.kdtree import KDTree
    P = P.copy()
    for g in range(giri):
        N = _fuori(P, asse); h = manca(P, bvh, N, margine, lim); k = np.where(h > 0.01)[0]
        if not len(k): break
        t = KDTree(len(P)); [t.insert(Vector(q), i) for i, q in enumerate(P)]; t.balance(); su = h.copy(); passo = max(1, len(k) // 2500)
        for i in k[np.argsort(-h[k])][::passo]:
            for _, j, d in t.find_range(Vector(P[i]), raggio): su[j] = max(su[j], h[i] * (1 - 0.75 * (d / raggio) ** 2))
        P = P + N * su[:, None]
    return P


def rialza(p, sotto, asse, margine=0.35, lim=5.0, raggio=4.0):
    """La stessa cosa per un Pezzo intero: 'sotto' e' la lista dei Pezzi coperti (stesse coordinate)."""
    B = Pezzo(); [B.join(q) for q in sotto]; P = rialza_punti(np.vstack(p.v), B.bvh(), asse, margine, lim, raggio); n = 0
    for i, v in enumerate(p.v): p.v[i] = P[n:n + len(v)]; n += len(v)
    p.buchi = (int((manca(P, B.bvh(), _fuori(P, asse), 0.0, lim) > 0.05).sum()), len(P)); return p

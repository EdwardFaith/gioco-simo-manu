# EYE IN THE SKY - (Claude di Simo) I MEZZI DELLE FAZIONI scelti da Simo (memoria: ventuno, sette ruoli per tre popoli).
# Ogni mezzo e' fatto di pezzi staccati, ognuno sulla sua giuntura: il gioco li muove e li fa saltare uno a uno (Terra/EyeRobotParts).
#   R = Seguaci: ferro, cuoio, carne. Niente magia.   O = Fedeli: marmo, oro, vetro. Niente motori e niente armi da fuoco.   V = Fnord: bestie vive.
# TERRA: R La Mola, R Il Treno talpa, O La Lapide, O L'Altare in cammino, V La Blatta, V Il Millepiedi
# Cm veri, +X avanti, +Y destra, z 0 = terra. Uso: blender -b --factory-startup --python Tools/mezzi_blender.py -- foto|fbx <cartella> [mola treno ...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import statua_blender as SA
from modelli_lib import *
from mathutils import noise, Vector as Vt
import bpy
import numpy as np
from incursore_blender import FERRO, FERRO_S, CROMO, CUOIO, CUOIO_S, GOMMA, OTTONE, LENTE, BRACE
from veterano_blender import ROSSO, ROSSO_S, ACCIAIO, PELLE_G, PELLE_B
from cacciatrice_blender import LACCA, LACCA_C, OSSO, TEND, ACIDO, PELLE, LARVA, BUIO
from statua_blender import MARMO, MARMO_D, ORO, LUCE

VETRO = [Mat(c, 0.10, 0.0, glow=0.10, var=0.3) for c in ((0.24, 0.022, 0.018), (0.028, 0.055, 0.17), (0.42, 0.23, 0.05), (0.035, 0.11, 0.075), (0.30, 0.16, 0.06))]
CARNE_V = Mat((0.40, 0.13, 0.10), 0.36, 0.0, edge=(0.56, 0.26, 0.20), var=0.35, groove=0.8)
SY = (1, -1)
C, SN = math.cos, math.sin


def gira(a, asse="y"):
    c, s = C(a), SN(a)
    return {"y": np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]]), "x": np.array([[1, 0, 0], [0, c, -s], [0, s, c]]), "z": np.array([[c, -s, 0], [s, c, 0], [0, 0, 1]])}[asse]


def rum(x, y, z, k=0.02, s=0): return noise.noise(Vt((x * k + s, y * k - s * 1.7, z * k + s * 0.6)))


def bulloni(p, a, b, n, r=2.2, asse=(0, 0, 1), mat=CROMO):
    a, b, q = V(*a), V(*b), unit(V(*asse))
    for i in range(n):
        c = a + (b - a) * (i / max(1, n - 1)); cyl(p, mat, c - q * 0.5, c + q * r * 0.8, r, r * 0.8, 6, 0.2)


def lamiera(p, c, size, R=None, mat=ROSSO, bev=0.06, bull=True, taper=1.0):
    """Una piastra corazzata imbullonata agli angoli lungo il lato piu' sottile."""
    box(p, mat, c, size, R=R, bev=bev, taper=taper)
    if not bull: return
    k = int(np.argmin(size)); R = np.eye(3) if R is None else np.asarray(R); u, v = [i for i in range(3) if i != k]
    for a in (-1, 1):
        for b in (-1, 1):
            for sg in (-1, 1):
                l = np.zeros(3); l[u] = a * size[u] * 0.42; l[v] = b * size[v] * 0.40; l[k] = sg * size[k] * 0.5
                q = V(*c) + R @ l; n = R @ (np.eye(3)[k] * sg); r = min(size[u], size[v]) * 0.03 + 0.8
                cyl(p, CROMO, q - n * 0.5, q + n * r * 0.8, r, r * 0.8, 6, 0.2)


def catena(p, a, b, n, r=5.0, cade=0.0, mat=FERRO_S):
    a, b = V(*a), V(*b); t = unit(b - a)
    for i in range(n):
        u = (i + 0.5) / n; c = a + (b - a) * u - V(0, 0, cade * 4 * u * (1 - u))
        h = V(0, 0, 1) if abs(t[2]) < 0.8 else V(0, 1, 0); q = unit(np.cross(t, h)); w = np.cross(q, t) if i % 2 else q
        ring_tube(p, mat, [c + t * r * 1.25 * C(k * PI / 5) + w * r * 0.7 * SN(k * PI / 5) for k in range(10)], r * 0.24, 5)


def molla(p, a, b, r, giri=6):
    a, b = V(*a), V(*b); t = unit(b - a); q = unit(np.cross(t, V(0.3, 1, 0.2))); w = np.cross(t, q)
    tube(p, ACCIAIO, [a + (b - a) * (i / 60) + (q * C(i / 60 * giri * 2 * PI) + w * SN(i / 60 * giri * 2 * PI)) * r for i in range(61)], r * 0.2, r * 0.2, 6)
    cyl(p, CROMO, a, b, r * 0.4, r * 0.4, 10)


PI2 = 2 * PI


def setole(p, c, rag, n, seme, l=9.0, su=-0.2, mat=OSSO, r=0.7):
    """Peli rigidi su un corpo tondo (c centro, rag raggi): sottili, piegati all'indietro."""
    rs = np.random.RandomState(seme); c, rag = V(*c), V(*rag)
    for i in range(n):
        d = rs.normal(size=3); d /= np.linalg.norm(d)
        if d[2] < su: continue
        q = c + d * rag * 0.98; nn = unit(d / rag); e = q + nn * l * rs.uniform(0.6, 1.2) + V(-l * 0.55, 0, 0); tube(p, mat, [q, (q + e) / 2 + nn * l * 0.12, e], r, r * 0.12, 5, 5)


def occhio(p, c, rag, R, mat, passo=0.17):
    """Un occhio composto: centinaia di faccette bombate."""
    n = lambda d: 1 + 0.030 * abs(SN(d[2] / passo * PI)) * abs(SN((math.atan2(d[1], d[0]) * max(0.15, math.sqrt(max(0, 1 - d[2] * d[2]))) / passo) * PI)); ball(p, mat, c, rag, R=R, seg=54, ring=38, disp=n)


def ferraglia(p, x0, x1, y, z0, z1, n, seme, asse="y", k=1.0):
    """Le cose avvitate su una lamiera grande: scatole, valvole, tubi, griglie, oblo'. y: il piano (o z se asse = "z": allora z0..z1 e' la Y)."""
    rs = np.random.RandomState(seme); s = 1 if y > 0 else -1
    P = (lambda a, b, o: V(a, y + s * o, b)) if asse == "y" else (lambda a, b, o: V(a, b, y + o)); N = V(0, s, 0) if asse == "y" else V(0, 0, 1)
    dim = (lambda a, b, o: (a, o, b)) if asse == "y" else (lambda a, b, o: (a, b, o))
    for i in range(n):
        a, b = rs.uniform(x0, x1), rs.uniform(z0, z1); g = rs.uniform(0.6, 1.3) * k; t = rs.randint(6)
        if t == 0: lamiera(p, P(a, b, 6 * g), dim(46 * g, 34 * g, 14 * g), mat=(FERRO, ROSSO_S, FERRO_S)[rs.randint(3)], bev=0.12); [box(p, FERRO_S, P(a + (j - 1) * 10 * g, b, 14 * g), dim(4 * g, 24 * g, 4 * g), bev=0.2) for j in range(3)]
        elif t == 1: cyl(p, FERRO_S, P(a, b, 0), P(a, b, 16 * g), 4 * g, 4 * g, 10); q = P(a, b, 16 * g); u = V(1, 0, 0); w = np.cross(N, u); ring_tube(p, OTTONE, [q + (u * C(j / 18 * PI2) + w * SN(j / 18 * PI2)) * 13 * g for j in range(18)], 2 * g, 6); [tube(p, OTTONE, [q - (u * C(j) + w * SN(j)) * 13 * g, q + (u * C(j) + w * SN(j)) * 13 * g], 1.4 * g, 1.4 * g, 5) for j in (0.4, 1.97)]
        elif t == 2: L = rs.uniform(70, 170) * k; o = 9 * g; tube(p, (FERRO, OTTONE, FERRO_S)[rs.randint(3)], [P(a, b, 0), P(a, b, o), P(a + L, b, o), P(a + L, b - 26 * g, o), P(a + L, b - 26 * g, 0)], 4.4 * g, 4.4 * g, 9, 34); [cyl(p, FERRO, P(a + L * u, b, o) - V(3 * g, 0, 0), P(a + L * u, b, o) + V(3 * g, 0, 0), 6.6 * g, 6.6 * g, 10, 0.2) for u in (0.2, 0.75)]
        elif t == 3: cyl(p, FERRO, P(a, b, 0), P(a, b, 7 * g), 19 * g, 17 * g, 22, 0.2); cyl(p, BRACE if rs.rand() < 0.5 else BUIO, P(a, b, 4 * g), P(a, b, 7.6 * g), 12 * g, 12 * g, 18); [cyl(p, CROMO, P(a + C(j / 8 * PI2) * 15 * g, b + SN(j / 8 * PI2) * 15 * g, 6 * g), P(a + C(j / 8 * PI2) * 15 * g, b + SN(j / 8 * PI2) * 15 * g, 9 * g), 1.8 * g, 1.6 * g, 6) for j in range(8)]
        elif t == 4: box(p, FERRO_S, P(a, b, 3 * g), dim(52 * g, 30 * g, 6 * g), bev=0.15); [box(p, FERRO, P(a, b + (j - 2) * 5.6 * g, 7 * g), dim(48 * g, 2.6 * g, 5 * g), bev=0.2) for j in range(5)]
        else: lamiera(p, P(a, b, 2.5 * g), dim(84 * g, 52 * g, 5 * g), mat=(ROSSO, ROSSO_S, FERRO)[rs.randint(3)], bev=0.1)


# ================================================================ SEGUACI: LA MOLA
RM = 118.0      # la ruota: raggio fuori


def mola_ruota():
    """Il cerchio dentato: due corone di ferro, piastre di battistrada, punte. Asse Y, origine al centro."""
    p = Pezzo(); n = 26
    for s in SY:
        ring_tube(p, FERRO, [V(C(a) * 104, s * 25, SN(a) * 104) for a in np.arange(64) / 64 * 2 * PI], 6.0, 8)
        ring_tube(p, ACCIAIO, [V(C(a) * 93, s * 20, SN(a) * 93) for a in np.arange(64) / 64 * 2 * PI], 3.0, 6)
    for i in range(n):
        a = i / n * 2 * PI; R = gira(-a)
        box(p, GOMMA if i % 2 else FERRO_S, R @ V(RM - 9, 0, 0), (12, 62, 22), R=R, bev=0.16)
        cyl(p, FERRO, R @ V(98, -24, 0), R @ V(98, 24, 0), 3.0, 3.0, 8)
        for y in ((-20, 20) if i % 2 else (0,)):
            cyl(p, ACCIAIO, R @ V(RM - 5, y, 0), R @ V(RM + 16, y, 0), 6.5, 0.7, 7, 0.02)
            cyl(p, CROMO, R @ V(RM - 4, y, 0), R @ V(RM - 1, y, 0), 8.5, 8.0, 8, 0.2)
    return p


def mola_telaio():
    """Dentro il cerchio: rulli, motore a V, sella di cuoio, manubrio, scarichi, e il braccio del carrozzino. Origine al centro della ruota."""
    p = Pezzo()
    for s in SY:
        q = [V(C(a) * 82, s * 17, SN(a) * 82) for a in np.radians(np.linspace(-212, 32, 30))]
        tube(p, FERRO_S, q, 4.4, 4.4, 8)
        for g in (-205, -150, -90, -30, 25):
            a = math.radians(g); c = V(C(a) * 86, 0, SN(a) * 86)
            cyl(p, GOMMA, c + V(0, s * 6, 0), c + V(0, s * 24, 0), 7, 7, 14, 0.2); cyl(p, CROMO, c + V(0, s * 24, 0), c + V(0, s * 27, 0), 4, 3.4, 8)
        tube(p, FERRO_S, [V(-70, s * 17, 40), V(-30, s * 15, -6), V(38, s * 14, -22), V(74, s * 17, 32)], 3.4, 3.4, 8, 24)
        # gli scarichi: tubi neri che escono dietro, la bocca bruciata
        tube(p, CROMO, [V(6, s * 17, -36), V(-4, s * 26, -50), V(-40, s * 31, -50), V(-92, s * 33, -30), V(-128, s * 34, -14)], 5.4, 6.4, 12, 40)
        cyl(p, FERRO_S, (-124, s * 34, -16), (-140, s * 34, -9), 8.4, 9.4, 12, 0.1); cyl(p, BRACE, (-139.4, s * 34, -9.4), (-140.4, s * 34, -9), 6.4, 6.2, 12)
        for k in range(5): cyl(p, FERRO_S, (-40 - k * 10, s * 31.2, -50 + k * 3.2), (-44 - k * 10, s * 31.4, -49 + k * 3.2), 7.2, 7.2, 12, 0.2)
    # il motore a V
    box(p, FERRO, (0, 0, -50), (62, 26, 30), bev=0.22); box(p, ACCIAIO, (0, 0, -34), (48, 24, 6), bev=0.2)
    for g in (-24, 24):
        R = gira(math.radians(g))
        for k in range(8): box(p, FERRO_S if k % 2 else ACCIAIO, V(0, 0, -36) + R @ V(0, 0, 6 + k * 3.4), (25 - k * 0.5, 23, 2.0 if k % 2 else 1.5), R=R, bev=0.25)
        box(p, ROSSO, V(0, 0, -36) + R @ V(0, 0, 36), (24, 22, 7), R=R, bev=0.3); cyl(p, OTTONE, V(0, 0, -36) + R @ V(0, 0, 39), V(0, 0, -36) + R @ V(0, 0, 45), 3, 2, 8)
    cyl(p, ACCIAIO, (14, -14, -52), (14, -20, -52), 13, 12, 20, 0.15); cyl(p, CROMO, (14, -20, -52), (14, -22, -52), 8, 7, 16); bulloni(p, (4, -20, -46), (24, -20, -58), 3, 1.3, (0, -1, 0))
    # il serbatoio, la sella
    ball(p, ROSSO_S, (26, 0, 5), (27, 13, 12), exp=2.6); cyl(p, OTTONE, (28, 0, 15), (28, 0, 19), 4, 3.6, 12, 0.2); box(p, OSSO, (26, 0, 5), (26, 26.6, 4), bev=0.2)
    grid_plate(p, CUOIO, lambda u, v: (V(-46 + 52 * u, (v - 0.5) * (30 - 8 * u) * 1.0, 6 + 10 * (1 - u) ** 2.4 - 7 * (2 * v - 1) ** 4 + 0.5 * SN(u * 40)), V(0.1, 0, 1)), 26, 12, 6.0, trim=CUOIO_S, trim_r=1.2, puff=2.4)
    grid_plate(p, CUOIO, lambda u, v: (V(-47 - 8 * u, (v - 0.5) * (30 - 6 * u), 14 + 32 * u - 4 * (2 * v - 1) ** 4), V(1, 0, 0.2)), 16, 12, 5.0, trim=CUOIO_S, trim_r=1.2, puff=2.0)
    for s in SY: molla(p, (-38, s * 9, -14), (-42, s * 10, 4), 4.0, 5)
    # il manubrio basso, il faro, il teschio
    tube(p, CROMO, [V(58, -34, 16), V(56, -26, 22), V(60, -8, 18), V(60, 8, 18), V(56, 26, 22), V(58, 34, 16)], 2.0, 2.0, 8, 30)
    for s in SY:
        cyl(p, GOMMA, (57, s * 25, 21.5), (58, s * 38, 14.5), 3.0, 3.2, 10, 0.2); cyl(p, FERRO, (60, s * 9, 18), (66, s * 13, -20), 3.0, 3.4, 10)
        cyl(p, CROMO, (60, s * 24, 20), (66, s * 34, 15), 0.9, 0.7, 6)
    # il perno del carrozzino
    for x, z in ((-34, -46), (30, -52)): cyl(p, FERRO, (x, 12, z), (x, 66, z - 8), 5, 5, 12, 0.15); cyl(p, OTTONE, (x, 34, z - 3), (x, 40, z - 4), 7, 7, 12, 0.2)
    for i in range(3): tube(p, GOMMA, [V(-8 + i * 5, 12, -26), V(-20 + i * 4, 17, -4), V(20 + i * 4, 15, 12), V(54, 8 - i * 3, 16)], 0.9, 0.9, 6, 24)
    return p


def mola_carrozzino():
    """Il carrozzino del mitragliere: vasca di lamiera a barca, ruotino, sacchi, catene. Origine a terra sotto il centro della ruota grande."""
    p = Pezzo(); X, Y = np.linspace(-82, 86, 26), 104
    def sez(t): u = (t + 82) / 168; return (0.62 + 0.38 * SN(PI * min(1, u * 1.15 + 0.12))) if u < 0.72 else max(0.16, 1.0 - ((u - 0.72) / 0.28) ** 1.7 * 0.84)
    def fn(u, v):
        x = -82 + 168 * u; k = sez(x); a = PI * (1.06 * v - 0.03); return V(x, Y - C(a) * 37 * k, 84 - SN(a) * 50 * (0.72 + 0.28 * k) + 12 * u ** 3), unit(V(0.05, -C(a), -SN(a)))
    grid_plate(p, ROSSO, fn, 34, 26, 2.4, trim=FERRO, trim_r=2.4)
    ball(p, ROSSO_S, (84, Y, 82), (24, 12, 21), exp=2.4); cyl(p, FERRO, (80, Y, 82), (86, Y, 82), 16, 15, 18, 0.2)      # il muso chiuso
    for u in (0.16, 0.42, 0.68):
        q = [fn(u, v)[0] + fn(u, v)[1] * 1.2 for v in np.linspace(0.02, 0.98, 18)]; tube(p, FERRO_S, q, 1.9, 1.9, 6)
        for w in q[2:-2:3]: ball(p, CROMO, w + V(3.4, 0, 0), 1.3, seg=8, ring=5)
    box(p, CUOIO, (-34, Y, 60), (42, 44, 12), bev=0.35); box(p, CUOIO, (-56, Y, 82), (12, 46, 40), R=rot(-12, 0, 0), bev=0.35); box(p, FERRO_S, (0, Y, 42), (130, 38, 4), bev=0.2)
    cyl(p, GOMMA, (-20, 142, 26), (-20, 158, 26), 26, 26, 26, 0.22); cyl(p, ACCIAIO, (-20, 157, 26), (-20, 161, 26), 15, 12, 16, 0.2); cyl(p, CROMO, (-20, 161, 26), (-20, 164, 26), 5, 4, 8)
    for i in range(14): a = i / 14 * 2 * PI; box(p, GOMMA, (-20 + C(a) * 26, 150, 26 + SN(a) * 26), (5, 17, 5), R=gira(-a), bev=0.2)
    grid_plate(p, ROSSO_S, lambda u, v: (V(-20 - C(PI * (0.1 + 0.8 * u)) * 32, 139 + 22 * v, 28 + SN(PI * (0.1 + 0.8 * u)) * 32), V(-C(PI * (0.1 + 0.8 * u)), 0, SN(PI * (0.1 + 0.8 * u)))), 18, 5, 2.2, trim=FERRO, trim_r=1.2)
    cyl(p, FERRO, (46, Y, 96), (46, Y, 112), 6, 5, 12); cyl(p, FERRO_S, (46, Y, 92), (46, Y, 97), 11, 9, 14, 0.2)      # il perno della mitraglia
    for k, (x, r) in enumerate(((-86, 10), (-94, 8))): cyl(p, CUOIO_S, (x, Y - 20 + 4 * k, 92 + 13 * k), (x, Y + 20 - 3 * k, 92 + 13 * k), r, r, 14, 0.25); [cyl(p, CUOIO, (x, Y + y, 92 + 13 * k), (x, Y + y + 3, 92 + 13 * k), r + 0.8, r + 0.8, 14, 0.2) for y in (-11, 9)]
    catena(p, (-70, Y - 40, 76), (52, Y - 36, 82), 13, 5.0, 14)
    for i in range(3): R = rot(8, 0, 0); cyl(p, ACCIAIO, (84 - i * 3, Y + (i - 1) * 9, 84 + i % 2 * 5), (112 - i * 3, Y + (i - 1) * 13, 86 + i % 2 * 8), 4.0, 0.6, 7, 0.02)
    return p


def mola_mitra():
    """La mitragliera doppia raffreddata ad acqua, scudo tagliato. Origine sul perno; bocca a x ~92."""
    p = Pezzo(); box(p, FERRO, (0, 0, 8), (30, 24, 12), bev=0.2)
    for s in SY:
        cyl(p, FERRO_S, (12, s * 8, 14), (66, s * 8, 14), 5.6, 5.4, 16, 0.12); cyl(p, ACCIAIO, (66, s * 8, 14), (92, s * 8, 14), 2.6, 2.4, 10); cyl(p, FERRO, (86, s * 8, 14), (94, s * 8, 14), 3.8, 4.6, 12, 0.1)
        for k in range(6): cyl(p, FERRO, (18 + k * 8, s * 8, 14), (20 + k * 8, s * 8, 14), 6.4, 6.4, 16, 0.2)
        box(p, OTTONE, (-4, s * 21, 10), (24, 16, 20), bev=0.14); cyl(p, CUOIO_S, (-26, s * 5, 10), (-30, s * 5, 22), 2.4, 2.4, 10)
        lamiera(p, (30, s * 24, 20), (3, 30, 40), R=rot(-8, s * 14, 0), mat=ROSSO)
    box(p, FERRO, (-12, 0, 14), (30, 18, 15), bev=0.18); cyl(p, OTTONE, (4, 0, 24), (20, 0, 24), 2.4, 2.4, 10); cyl(p, LENTE, (20, 0, 24), (20.6, 0, 24), 2.0, 2.0, 10)
    return p


# ================================================================ SEGUACI: IL TRENO TALPA
def cingolo(p, x0, x1, y, w, h):
    zz = [(x0, h / 2), (x0 + h * 0.4, h - 5), (x1 - h * 0.4, h - 5), (x1, h * 0.55), (x1 - h * 0.5, 5), (x0 + h * 0.5, 5)]
    loft(p, FERRO_S, [V(a, y, b) for a, b in zz + zz[:1]], [(w * 0.36, 9)] * 7, ref=(0, 1, 0), seg=6, exp=5)
    Pt = np.array(zz + zz[:1], float); L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(Pt, axis=0), axis=1))]; n = int(L[-1] / 21)
    for i in range(n):
        d = i / n * L[-1]; k = min(5, int(np.searchsorted(L, d, "right")) - 1); q = Pt[k] + (Pt[k + 1] - Pt[k]) * (d - L[k]) / (L[k + 1] - L[k]); t = Pt[k + 1] - Pt[k]
        a = math.atan2(t[1], t[0]); R = gira(-a); box(p, FERRO if i % 3 else ACCIAIO, V(q[0], y, q[1]) + R @ V(0, 0, 5), (15, w, 8), R=R, bev=0.18); box(p, ACCIAIO, V(q[0], y, q[1]) + R @ V(0, 0, 10), (5, w * 0.92, 4), R=R, bev=0.1)
    s = 1 if y > 0 else -1
    for i in range(int((x1 - x0 - h) / 58) + 1):
        x = x0 + h * 0.5 + i * 58; cyl(p, FERRO, (x, y + s * w * 0.3, h * 0.36), (x, y + s * w * 0.56, h * 0.36), 24, 22, 20, 0.15); cyl(p, CROMO, (x, y + s * w * 0.56, h * 0.36), (x, y + s * w * 0.62, h * 0.36), 8, 6, 8)


def treno_motrice():
    """La motrice: caldaia corazzata bassa, cabina a feritoie, ciminiere, cingoli. Origine a terra al centro."""
    p = Pezzo()
    for s in SY:
        cingolo(p, -230, 215, s * 118, 58, 104)
        lamiera(p, (-10, s * 124, 122), (430, 74, 10), mat=ROSSO_S); lamiera(p, (-20, s * 151, 92), (330, 7, 58), R=rot(0, 0, 0), mat=ROSSO)
        for k in range(4): lamiera(p, (-140 + k * 88, s * 156, 92), (76, 5, 48), mat=ROSSO if k % 2 else ROSSO_S)
        for k in range(3): cyl(p, FERRO_S, (-96 + k * 52, s * 60, 196), (-110 + k * 52, s * 72, 288 - k * 14), 13, 16, 14, 0.08); cyl(p, BRACE, (-110 + k * 52, s * 72, 287 - k * 14), (-110.4 + k * 52, s * 72.2, 289 - k * 14), 11, 10, 14)
        for k in range(5): tube(p, OTTONE if k % 2 else FERRO, [V(-150, s * (76 + k * 5), 138 + k * 7), V(0, s * (82 + k * 5), 134 + k * 9), V(120, s * (78 + k * 3), 140 + k * 8), V(168, s * (56 + k * 3), 142 + k * 8)], 3.0, 3.0, 8, 30)
        catena(p, (190, s * 92, 130), (-20, s * 160, 126), 15, 8, 22)
    box(p, FERRO_S, (-20, 0, 84), (420, 176, 80), bev=0.1)
    cyl(p, ROSSO_S, (-20, 0, 152), (196, 0, 152), 74, 70, 32, 0.05)
    for x in (4, 58, 112, 166):
        cyl(p, FERRO, (x, 0, 152), (x + 9, 0, 152), 78, 78, 32, 0.2)
        for g in range(12): a = g / 12 * 2 * PI; ball(p, CROMO, (x + 4.5, C(a) * 78.5, 152 + SN(a) * 78.5), 2.8, seg=8, ring=5)
    # la cabina
    lamiera(p, (-120, 0, 186), (170, 176, 128), mat=ROSSO, bev=0.12, taper=0.9); lamiera(p, (-120, 0, 254), (186, 182, 9), mat=FERRO)
    for s in SY:
        for x in (-160, -84): box(p, BUIO, (x, s * 84, 206), (44, 12, 12), bev=0.1); lamiera(p, (x, s * 91, 220), (52, 4, 14), R=rot(0, 0, s * 26), mat=FERRO)
    box(p, BUIO, (-34, 0, 214), (12, 116, 14), bev=0.1); lamiera(p, (-27, 0, 230), (4, 128, 16), R=rot(-26, 0, 0), mat=FERRO)
    cyl(p, FERRO, (-134, 0, 256), (-134, 0, 268), 32, 30, 20, 0.12); cyl(p, FERRO_S, (-134, 0, 268), (-134, 0, 274), 26, 20, 20, 0.2)      # il portello
    # il collo della trivella, l'occhio di carne sopra la caldaia
    cyl(p, FERRO, (196, 0, 128), (232, 0, 128), 84, 66, 32, 0.08); cyl(p, ACCIAIO, (230, 0, 128), (246, 0, 128), 46, 42, 24, 0.1); bulloni(p, (233, -44, 154), (233, 44, 154), 6, 4, (1, 0, 0))
    ball(p, CARNE_V, (60, 0, 224), (44, 32, 20), disp=lambda d: 1 + 0.10 * rum(*(d * 40), 0.08)); ball(p, OSSO, (84, 0, 232), (19, 19, 17)); ball(p, BRACE, (99, 0, 235), (6.5, 9, 9)); ball(p, BUIO, (104.4, 0, 235.6), (2, 3, 6))
    for i in range(7): a = (i - 3) * 0.42; tube(p, CARNE_V, [V(60 + 20 * C(a), 26 * SN(a), 226), V(30 - 10 * abs(a), 56 * SN(a), 214), V(-6, 74 * SN(a), 196 - 14 * abs(a))], 4.0, 1.2, 7, 18)
    for s in SY: ferraglia(p, -200, 100, s * 158, 74, 112, 9, 20 + s, k=0.55)
    ferraglia(p, -190, -60, 258, -70, 70, 7, 24, 'z', 0.6)
    box(p, FERRO, (-236, 0, 78), (22, 50, 26), bev=0.2); cyl(p, ACCIAIO, (-252, 0, 60), (-252, 0, 98), 10, 10, 14, 0.2)
    return p


def treno_trivella():
    """La trivella: cono con tre eliche di denti. Gira attorno a X, origine alla base, punta a x ~190."""
    p = Pezzo(); L = 190
    r = lambda x: 78 * (1 - (x / L) ** 1.25) + 2
    loft(p, FERRO, [V(x, 0, 0) for x in np.linspace(0, L, 22)], [(r(x), r(x)) for x in np.linspace(0, L, 22)], ref=(0, 1, 0), seg=28)
    cyl(p, ACCIAIO, (-8, 0, 0), (6, 0, 0), 84, 84, 32, 0.15)
    for e in range(3):
        for i in range(24):
            u = i / 24; x = 8 + u * (L - 30); a = e / 3 * 2 * PI + u * 2 * PI * 1.7; q = V(0, C(a), SN(a)); t = V(0, -SN(a), C(a)); rr = r(x)
            R = np.stack([V(1, 0, 0) * 0.8 + t * 0.6, q, np.cross(V(1, 0, 0) * 0.8 + t * 0.6, q)], 1); box(p, ACCIAIO, V(x, 0, 0) + q * (rr + 1), (17, 10, 6), R=R, bev=0.15)
            if i % 2 == 0: cyl(p, CROMO, V(x, 0, 0) + q * (rr + 2), V(x + 12, 0, 0) + q * (rr + 16 - 9 * u) + t * 6, 5.5 - 2 * u, 0.8, 7, 0.02)
    for i in range(16): a = i / 16 * 2 * PI; cyl(p, CROMO, (-2, C(a) * 82, SN(a) * 82), (16, C(a) * 94, SN(a) * 94), 6, 0.8, 7, 0.02)
    return p


def treno_vagone():
    """Un vagone: fianchi corazzati con le feritoie, dentro ci sta la squadra. Origine a terra al centro."""
    p = Pezzo()
    for s in SY:
        cingolo(p, -165, 165, s * 112, 50, 84); lamiera(p, (0, s * 118, 102), (330, 66, 9), mat=ROSSO_S)
        for k in range(3):
            x = -106 + k * 106; lamiera(p, (x, s * 96, 148), (100, 8, 88), R=rot(0, 0, s * 7), mat=ROSSO if (k + (s > 0)) % 2 else ROSSO_S); box(p, BUIO, (x, s * 99, 160), (46, 10, 11), bev=0.1); lamiera(p, (x, s * 104, 173), (54, 4, 13), R=rot(0, 0, s * 28), mat=FERRO)
        box(p, CUOIO, (0, s * 66, 106), (270, 34, 9), bev=0.3)
        for k in range(4): lamiera(p, (-120 + k * 80, s * 141, 72), (72, 5, 44), mat=ROSSO if k % 2 else ROSSO_S)
    for s in SY: ferraglia(p, -130, 90, s * 143, 58, 88, 7, 30 + s, k=0.5)
    ferraglia(p, -140, 60, 200, -70, 70, 8, 34, 'z', 0.55)
    box(p, FERRO_S, (0, 0, 80), (330, 180, 26), bev=0.1); lamiera(p, (0, 0, 196), (322, 170, 9), mat=FERRO)
    for x in (-160, 160): lamiera(p, (x, 0, 146), (8, 168, 92), mat=ROSSO_S); cyl(p, FERRO, (x - 10, 0, 90), (x + 10, 0, 90), 20, 20, 16, 0.2)
    for x in (-100, 100): cyl(p, FERRO_S, (x, -84, 202), (x, 84, 202), 4, 4, 8)
    for k in range(5): cyl(p, CUOIO_S, (-130 + k * 13, -36 + k * 3, 208), (-130 + k * 13, 40, 208), 8, 8, 12, 0.25)
    catena(p, (-150, 88, 188), (150, 88, 188), 16, 8, 26); catena(p, (-150, -88, 188), (150, -88, 188), 16, 8, 26)
    return p


def treno_torre():
    """Una torretta tonda coi due cannoni corti. Origine sulla ralla; bocca a x ~140."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, 10), 50, 48, 28, 0.15); cyl(p, ROSSO, (0, 0, 10), (0, 0, 48), 46, 38, 28, 0.10); cyl(p, FERRO_S, (0, 0, 48), (0, 0, 56), 34, 24, 24, 0.25)
    for g in range(10): a = g / 10 * 2 * PI; ball(p, CROMO, (C(a) * 46, SN(a) * 46, 18), 2.4, seg=8, ring=5)
    lamiera(p, (42, 0, 30), (14, 66, 34), R=rot(-12, 0, 0), mat=ROSSO_S)
    for s in SY:
        cyl(p, FERRO_S, (40, s * 16, 30), (84, s * 16, 31), 9.5, 8.5, 18, 0.1); cyl(p, ACCIAIO, (84, s * 16, 31), (132, s * 16, 32), 6, 5.6, 16); cyl(p, FERRO, (124, s * 16, 32), (142, s * 16, 32), 8.6, 9.2, 16, 0.12); cyl(p, BUIO, (141.6, s * 16, 32), (142.4, s * 16, 32), 5.4, 5.4, 14)
    box(p, FERRO, (-14, 0, 60), (26, 26, 6), bev=0.25); cyl(p, OTTONE, (18, 24, 52), (30, 24, 54), 4, 4, 10); cyl(p, LENTE, (30, 24, 54), (30.6, 24, 54), 3.4, 3.4, 10)
    return p


# ================================================================ FEDELI: LA LAPIDE
def pietra(p, c, size, seme, mat=MARMO, rotto=0.0, R=None, fitta=14):
    """Un blocco di marmo scolpito a mano: spigoli mangiati, facce appena mosse; rotto: l'angolo davanti a destra manca."""
    q = Pezzo(); ball(q, mat, (0, 0, 0), V(*size) * 0.5, seg=fitta * 4, ring=fitta * 2, exp=18.0)
    P = q.v[0]; h = V(*size) * 0.5; m = max(h)
    for i in range(len(P)):
        w = P[i]; k = rum(*(w + seme * 71), 3.4 / m); P[i] = w * (1 + 0.020 * k)
        if rotto:
            d = w[0] / h[0] + w[1] / h[1] - (2 - rotto) + 0.22 * rum(*(w + seme * 13), 7.0 / m)
            if d > 0: P[i] = P[i] - V(h[0], h[1], 0) * d * 0.5
    p.join(q, R, V(*c)); return p


def fregio(p, pts, r=1.1, mat=ORO): tube(p, mat, pts, r, r, 7)


def lettere(p, x0, x1, y, z, n, h, seme, giu=False, mat=ORO):
    """Una riga di scrittura che nessuno sa leggere: segni d'oro in rilievo su una faccia piana."""
    rs = np.random.RandomState(seme); passo = (x1 - x0) / n
    for i in range(n):
        x = x0 + (i + 0.5) * passo; k = rs.randint(4); e = V(0, h * 0.5, 0) if not giu else V(0, 0, h * 0.5); w = V(passo * 0.28, 0, 0); c = V(x, y, z)
        S = [[c - e, c + e], [c - w - e, c - w + e, c + w - e * 0.2], [c - w, c + w, c + e], [c - e - w, c + e, c - e + w]][k]; tube(p, mat, S, 0.7, 0.7, 5)


def lapide_lastra():
    """La lastra tombale che vola: marmo scolpito, un angolo spezzato, epigrafe e fregio d'oro, la luce sotto. Origine a meta' spessore."""
    p = Pezzo(); pietra(p, (0, 0, 0), (330, 142, 24), 1, rotto=0.34, fitta=20); pietra(p, (-6, 0, 13), (276, 112, 7), 2, MARMO_D, rotto=0.40)
    g = [V(x, y, 17.4) for x, y in ((-134, -50), (-134, 50), (56, 50), (96, 22), (122, -4), (122, -50), (-134, -50))]
    for a, b in zip(g, g[1:]): fregio(p, [a, b], 1.5)
    for k, y in enumerate((-32, -18, -4)): lettere(p, 6, 108 - k * 10, y, 17.0, 11 - k, 9, 5 + k)
    # la figura giacente appena scolpita: un velo con sotto una croce di raggi
    for i in range(9): a = math.radians(-80 + i * 20); fregio(p, [V(-58 + C(a) * 15, SN(a) * 15 + 4, 17.6), V(-58 + C(a) * (34 if i % 2 else 25), SN(a) * (34 if i % 2 else 25) + 4, 17.4)], 1.2)
    ring_tube(p, ORO, [V(-58 + C(a) * 13, 4 + SN(a) * 13, 18) for a in np.arange(24) / 24 * 2 * PI], 1.7, 7); ball(p, LUCE, (-58, 4, 17), (8, 8, 3))
    for s in SY:                                                                                            # le maniglie d'oro e le ali piegate sui fianchi
        for x in (-100, -10, 70 if s < 0 else 44): ring_tube(p, ORO, [V(x + 11 * C(a), s * (72 + 9 * max(0, SN(a))), -2 - 6 * SN(a)) for a in np.arange(18) / 18 * 2 * PI], 1.6, 7); ball(p, ORO, (x, s * 71, 4), (6, 3, 4), seg=12, ring=8)
        for i in range(11): SA.piuma(p, V(-120 + i * 15, s * 73, 7 - i * 0.3), V(-172 + i * 15, s * 77, -9 - i * 0.7), 6.4, V(0, s, 0.12), i + 20, chiaro=0.9)
    for s in SY:                                                                                            # le vene di luce sotto
        for k in range(5): tube(p, LUCE, [V(-130 + k * 56, 0, -12.6), V(-118 + k * 56, s * 22, -12.8), V(-128 + k * 56 + 6 * k, s * 44, -12.2), V(-112 + k * 54, s * 60, -10.4)], 1.7, 0.7, 6, 16)
    return p


def lapide_stele():
    """La testata della tomba: una stele ad arco con l'angelo velato e il rosone. Origine alla base; ci si regge in piedi."""
    p = Pezzo(); n = 26
    prof = [(-54, 0), (-54, 74)] + [(-54 * C(PI * k / 16), 74 + 48 * SN(PI * k / 16)) for k in range(1, 16)] + [(54, 74), (54, 0)]
    for d, mat, kk in ((9, MARMO, 1.0), (12.5, MARMO_D, 0.80)):
        F = lambda u, v, d=d, kk=kk: None
        Q = np.array(prof, float) * kk + V(0, 8)[:2] * (1 if kk < 1 else 0); m = len(Q); c = Q.mean(0)
        vs = [V(d, *q) for q in Q] + [V(-9, *q) for q in Q] + [V(d, *c), V(-9, *c)]; f = []
        for i in range(m): j = (i + 1) % m; f += [(i, j, 2 * m), (m + j, m + i, 2 * m + 1), (j, i, m + i, m + j)]
        p.add(vs, f, mat)
    fregio(p, [V(10.4, y, z) for y, z in prof[1:-1]], 2.2)
    for i in range(12): a = i / 12 * 2 * PI; ball(p, VETRO[i % 5], (13, C(a) * 21, 84 + SN(a) * 21), (1.8, 6.4, 6.4), seg=12, ring=8); fregio(p, [V(13.5, C(a + 0.26) * 9, 84 + SN(a + 0.26) * 9), V(13.5, C(a + 0.26) * 29, 84 + SN(a + 0.26) * 29)], 1.0)
    for r in (9, 30): ring_tube(p, ORO, [V(13.6, C(a) * r, 84 + SN(a) * r) for a in np.arange(36) / 36 * 2 * PI], 1.5, 7)
    ball(p, LUCE, (13, 0, 84), (2.4, 8, 8)); lettere(p, -1, 1, 0, 0, 1, 1, 3)
    for s in SY:
        for i in range(9): SA.piuma(p, V(-4, s * (48 + i * 0.8), 66 - i * 5), V(-12 - i, s * (84 - i * 3.4), 96 - i * 13), 7.0, V(1, 0, 0.1), i + 40, chiaro=0.9)
        cyl(p, ORO, (4, s * 44, 0), (4, s * 44, 58), 3.4, 3.0, 12); ball(p, ORO, (4, s * 44, 62), 5.4, seg=14, ring=10); cyl(p, ORO, (4, s * 44, -2), (4, s * 44, 6), 6, 5, 14, 0.2)
    return p


def lapide_scheggia():
    """Il pezzo d'angolo spezzato che la segue a mezz'aria, con le vene di luce."""
    p = Pezzo(); pietra(p, (0, 0, 0), (62, 48, 24), 7, rotto=1.0, fitta=9); pietra(p, (34, -36, 6), (26, 20, 14), 9, rotto=0.7, fitta=7); pietra(p, (6, 40, -5), (20, 24, 12), 11, rotto=0.8, fitta=7)
    fregio(p, [V(-22, -18, 12.6), V(10, -16, 12.6), V(18, -4, 12.2)], 1.4); tube(p, LUCE, [V(-20, 4, 12.4), V(-6, 0, 12.6), V(6, 9, 12.4)], 1.4, 0.6, 6, 12); return p


def lapide_raggio():
    """Dove nasce la magia: un ostensorio d'oro davanti, coi raggi e un cuore di luce. Origine al centro del disco, guarda +X."""
    p = Pezzo()
    for i in range(20):
        a = i / 20 * 2 * PI; L = 40 if i % 2 == 0 else 29; q = V(0, C(a), SN(a)); cyl(p, ORO, q * 13, q * L + V(5, 0, 0), 2.7, 0.5, 6, 0.02)
    for r, k in ((13, 2.4), (18, 1.2)): ring_tube(p, ORO, [V(2, C(a) * r, SN(a) * r) for a in np.arange(32) / 32 * 2 * PI], k, 8)
    ball(p, LUCE, (2, 0, 0), (5, 11.5, 11.5)); cyl(p, ORO, (-2, 0, -14), (-10, 0, -40), 3.0, 4.6, 12); return p


# ================================================================ FEDELI: L'ALTARE IN CAMMINO
def arco(p, x, y, z, w, h, mat=MARMO, r=5.0, vetro=None, asse="y"):
    """Un arco acuto con le colonnine; vetro: la vetrata dentro."""
    lat = (lambda a, b: V(x + a, y, z + b)) if asse == "y" else (lambda a, b: V(x, y + a, z + b))
    q = [lat(-w / 2, 0), lat(-w / 2, h * 0.55)] + [lat(-w / 2 * (1 - t) ** 0.62, h * (0.55 + 0.45 * t ** 0.8)) for t in np.linspace(0.12, 1, 8)]
    q2 = [lat(w / 2 - (b - a if False else 0), 0) for a, b in ((0, 0),)]; mir = [2 * lat(0, 0) - s + V(0, 0, 2 * (s[2] - z)) for s in q]
    for k in (q, mir): tube(p, mat, k, r, r * 0.8, 9, 30)
    for s in SY: cyl(p, ORO, lat(s * w / 2, h * 0.52), lat(s * w / 2, h * 0.57), r * 1.5, r * 1.3, 12, 0.2); cyl(p, mat, lat(s * w / 2, -2), lat(s * w / 2, 5), r * 1.7, r * 1.3, 12, 0.2)
    if vetro is not None:
        rs = np.random.RandomState(vetro); W = lambda b: w / 2 * (1 if b < 0.55 else max(0.02, (1 - ((b - 0.55) / 0.45) ** 1.25)) ** 0.62) * 0.94
        for i in range(9):
            for j in range(4):
                b0, b1 = i / 9 * 0.98, (i + 0.92) / 9 * 0.98; a0, a1 = j / 2 - 1 + 0.03, (j + 1) / 2 - 1 - 0.03
                Q = [lat(a0 * W(b0), b0 * h), lat(a1 * W(b0), b0 * h), lat(a1 * W(b1), b1 * h), lat(a0 * W(b1), b1 * h)]; o = V(0, 1.4, 0) if asse == "y" else V(1.4, 0, 0)
                p.add([s + o for s in Q] + [s - o for s in Q], [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], VETRO[rs.randint(5)])


def guglia(p, c, h, r):
    c = V(*c); n = 8
    for k, (z0, z1, a, b) in enumerate(((0, h * 0.32, r, r * 0.92), (h * 0.34, h * 0.5, r * 0.8, r * 0.7))):
        cyl(p, MARMO, c + V(0, 0, z0), c + V(0, 0, z1), a, b, 8, 0.05); cyl(p, ORO if k else MARMO_D, c + V(0, 0, z1 - h * 0.01), c + V(0, 0, z1 + h * 0.02), b * 1.2, b * 1.12, 8, 0.2)
        for i in range(n): a0 = (i + 0.5) / n * 2 * PI; q = V(C(a0), SN(a0), 0); cyl(p, MARMO, c + q * a * 1.04 + V(0, 0, z0), c + q * a * 1.0 + V(0, 0, z1), r * 0.10, r * 0.08, 6); cyl(p, MARMO, c + q * a * 1.04 + V(0, 0, z1), c + q * a * 1.04 + V(0, 0, z1 + h * 0.12), r * 0.13, 0.5, 6, 0.02)
    cyl(p, MARMO, c + V(0, 0, h * 0.5), c + V(0, 0, h * 0.94), r * 0.62, r * 0.05, 8, 0.02); cyl(p, ORO, c + V(0, 0, h * 0.92), c + V(0, 0, h), r * 0.10, r * 0.02, 6, 0.02)
    for i in range(24): a0 = i / 8 * 2 * PI; t = 0.1 + (i // 8) * 0.28; rr = r * (0.62 * (1 - t) + 0.05 * t); ball(p, MARMO, c + V(C(a0) * rr, SN(a0) * rr, h * (0.5 + 0.44 * t)), r * 0.10, seg=8, ring=6)


def altare_corpo():
    """La navata portata a spalla: basamento, tre arcate di vetro per lato, abside, tetto a costole. Origine al centro del basamento (z 0 = sotto)."""
    p = Pezzo(); pietra(p, (0, 0, 14), (560, 300, 28), 3, fitta=22); pietra(p, (0, 0, 36), (520, 262, 20), 4, MARMO_D, fitta=20)
    for s in SY:
        fregio(p, [V(-270, s * 151, 16), V(270, s * 151, 16)], 3.2); lettere(p, -250, 250, s * 152, 20, 38, 13, 8 + s, giu=True)
        for k in range(3): arco(p, -140 + k * 140, s * 104, 46, 104, 170, vetro=20 + k + 3 * (s > 0))
        for k in range(4):
            x = -210 + k * 140; pietra(p, (x, s * 112, 128), (30, 34, 168), 30 + k, fitta=8); cyl(p, MARMO, (x, s * 124, 210), (x, s * 124, 262), 11, 0.8, 8, 0.02); ball(p, ORO, (x, s * 124, 263), 3.4, seg=10, ring=7)
            tube(p, MARMO, [V(x, s * 146, 46), V(x, s * 146, 110), V(x, s * 134, 158), V(x, s * 112, 192)], 9, 7, 9, 20)     # i contrafforti
        grid_plate(p, MARMO, lambda u, v, s=s: (V(-226 + 452 * u, s * 112 * (1 - v) ** 0.9, 212 + 84 * v ** 0.8), unit(V(0, s * 0.62, 0.78))), 30, 12, 8, trim=ORO, trim_r=3.0)
        for k in range(7): x = -210 + k * 70; tube(p, MARMO_D, [V(x, s * 114 * (1 - v) ** 0.9, 218 + 84 * v ** 0.8) for v in np.linspace(0, 1, 9)], 4.5, 4.5, 7)
    for k in range(9): cyl(p, ORO, (-200 + k * 50, 0, 298), (-200 + k * 50, 0, 326 if k % 2 else 340), 4, 0.6, 6, 0.02)
    # davanti: il portale e il rosone; dietro: l'altare aperto dove sale la squadra
    pietra(p, (236, 0, 126), (34, 220, 160), 41, fitta=12); arco(p, 256, 0, 46, 92, 116, r=7, vetro=70, asse="x")
    for s in SY:
        for k in range(3): cyl(p, MARMO, (258 - k * 5, s * (62 + k * 13), 46), (258 - k * 5, s * (62 + k * 13), 150), 5.4, 5.0, 10); ball(p, ORO, (258 - k * 5, s * (62 + k * 13), 154), 6.6, seg=12, ring=8)
    for k in range(3): pietra(p, (-262 - k * 20, 0, 20 - k * 9), (44, 170 - k * 8, 14), 60 + k, fitta=8)
    pietra(p, (-120, 0, 66), (86, 60, 44), 77, fitta=9); fregio(p, [V(-164, -30, 88), V(-164, 30, 88), V(-76, 30, 88), V(-76, -30, 88), V(-164, -30, 88)], 2.4)
    return p


def altare_rosone():
    """Il rosone acceso sul fronte: da li' parte il raggio. Origine al centro, guarda +X."""
    p = Pezzo()
    for r, k in ((66, 6.5), (44, 3.6), (18, 3.6)): ring_tube(p, MARMO if r > 60 else ORO, [V(0, C(a) * r, SN(a) * r) for a in np.arange(56) / 56 * 2 * PI], k, 10)
    for i in range(16):
        a = i / 16 * 2 * PI; q = V(0, C(a), SN(a)); tube(p, MARMO, [q * 18, q * 63], 2.6, 2.6, 7); b = a + PI / 16; w = V(0, C(b), SN(b)); t = V(0, -SN(b), C(b))
        for r, l, m in ((31, 11, 4.6), (54, 8.5, 7.6)): R = np.stack([V(1, 0, 0), w, t], 1); ball(p, VETRO[(i + (r > 40) * 2) % 5], w * r, (2.0, l, m), R=R, seg=14, ring=8)
    ball(p, LUCE, (2, 0, 0), (5, 15, 15)); return p


def altare_guglia(): p = Pezzo(); guglia(p, (0, 0, 0), 250, 30); return p


def altare_braccio():
    """Una delle sei braccia di marmo che la portano: la stessa mano dei Fedeli, enorme, col palmo a terra. Origine alla spalla."""
    p = Pezzo(); q = Pezzo(); q.join(SA.braccio(True), gira(-1.13, "x")); k = 191.0 / -q.pos()[:, 2].min(); p.join(q, None, V(0, 0, 0), k)      # il gomito in fuori, la mano piatta a terra
    ball(p, MARMO, (0, 0, 0), (34, 30, 30)); ring_tube(p, ORO, [V(C(a) * 32, SN(a) * 30, -16) for a in np.arange(32) / 32 * 2 * PI], 4.0, 8); return p


# ================================================================ FNORD: LA BLATTA
def costa(u): return SN(PI * min(1, max(0, u)) ** 0.8)


def blatta_corpo():
    """La pancia piatta a segmenti, il collare, i due buchi dove ci si sdraia. Origine a terra al centro; alta un metro: passa sotto tutto."""
    p = Pezzo()
    for k in range(9):
        x = -176 + k * 36; w = 40 + 42 * costa((k + 1) / 10.5); ball(p, LACCA_C if k % 2 else TEND, (x, 0, 44), (25, w, 17), exp=2.6)
        for s in SY: ball(p, OSSO, (x - 4, s * w * 0.92, 42), (13, 9, 5), R=rot(0, s * 24, 0), seg=12, ring=8); tube(p, TEND, [V(x, s * w * 0.6, 32), V(x + 6, s * (w + 4), 36), V(x + 12, s * (w + 9), 46)], 3.4, 1.6, 7, 10)
    for k in range(3): ball(p, CARNE_V, (92 + k * 14, 0, 46 + k * 2), (15, 50 - k * 8, 17 - k), seg=22, ring=12)
    # il collare: uno scudo largo che copre la testa
    grid_plate(p, LACCA, lambda u, v: (V(82 + 74 * u ** 0.9 * (1 - 0.34 * (2 * v - 1) ** 2), (2 * v - 1) * (84 - 22 * u ** 2), 84 - 26 * u ** 1.8 - 30 * (2 * v - 1) ** 2 + 2.4 * SN(v * 22) * u), unit(V(0.4 * u, (2 * v - 1) * 0.6, 1))), 22, 30, 4.4, trim=OSSO, trim_r=2.6)
    for s in SY:
        for k in range(4): cyl(p, OSSO, (142 - k * 14, s * (34 + k * 14), 62 - k * 3), (166 - k * 12, s * (46 + k * 18), 58 - k * 4), 5 - k * 0.5, 0.6, 7, 0.02)
    # i due nidi dove stanno chi guida e chi sputa: pelle viva, bordo di osso
    for x in (28, -62):
        ring_tube(p, OSSO, [V(x + 34 * C(a), 25 * SN(a), 66 + 3 * SN(3 * a)) for a in np.arange(30) / 30 * 2 * PI], 4.2, 8); ball(p, CARNE_V, (x, 0, 58), (32, 23, 9))
        for i in range(8): a = i / 8 * 2 * PI + 0.2; tube(p, TEND, [V(x + 33 * C(a), 24 * SN(a), 66), V(x + 24 * C(a), 17 * SN(a), 72), V(x + 15 * C(a), 10 * SN(a), 66)], 2.0, 0.7, 6, 10)
    setole(p, (0, 0, 44), (184, 82, 18), 170, 11, 9, -0.6)
    for s in SY: tube(p, LACCA, [V(-190, s * 14, 44), V(-222, s * 26, 52), V(-250, s * 34, 70)], 5.0, 0.9, 8, 14)
    return p


def blatta_elitra():
    """L'ala dura destra: lucida, a coste, coi peli sul bordo. Origine sulla cerniera (davanti, verso il centro). La sinistra e' lo specchio."""
    p = Pezzo()
    f = lambda u, v: (V(-u * 262, 2 + v * (66 * (1 - 0.72 * max(0, u - 0.30) ** 1.7) ** 1.0) * (0.72 + 0.6 * SN(PI * min(1, u * 1.25 + 0.16)) * 0.5), 22 - 34 * v ** 2.3 - 26 * u ** 2.6 + 2.2 * abs(SN(v * 13)) ** 0.5), unit(V(-0.25 * u, v * 0.9, 1)))
    grid_plate(p, LACCA, f, 40, 26, 3.4, trim=OSSO, trim_r=1.8)
    for v in (0.2, 0.45, 0.7): tube(p, LACCA_C, [f(u, v)[0] + f(u, v)[1] * 2.2 for u in np.linspace(0.04, 0.95, 20)], 1.8, 0.8, 6)
    for i in range(18): u = 0.05 + i / 18 * 0.9; q, n = f(u, 1.0); cyl(p, OSSO, q, q + V(-7, 8, -5), 1.4, 0.2, 5, 0.02)
    for i in range(5): u = 0.12 + i * 0.16; q, n = f(u, 0.32 + 0.1 * (i % 2)); ball(p, PELLE, q + n * 1.6, (9 - i, 6 - i * 0.6, 3), seg=12, ring=8)
    return p


def blatta_testa():
    """La testa: mandibole, sei occhi, le ghiandole che sputano acido. Origine sul collo, guarda +X."""
    p = Pezzo(); ball(p, LACCA_C, (24, 0, -6), (31, 34, 21), exp=2.4); ball(p, LACCA, (16, 0, 8), (26, 29, 11), exp=2.6)
    for s in SY:
        for k, (x, y, z, r) in enumerate(((38, 17, 6, 8), (28, 28, 3, 6), (45, 7, 9, 4.6))): ball(p, BUIO, (x, s * y, z), r, seg=16, ring=10); ball(p, ACIDO, (x + r * 0.66, s * (y + r * 0.2), z + r * 0.42), r * 0.34, seg=8, ring=6)
        tube(p, OSSO, [V(42, s * 20, -12), V(62, s * 30, -15), V(82, s * 22, -17), V(92, s * 5, -17)], 6.6, 1.2, 9, 22)
        for k in range(4): cyl(p, OSSO, (62 + k * 8, s * (27 - k * 4), -16), (66 + k * 8, s * (17 - k * 4), -17), 2.6, 0.4, 6, 0.02)
        ball(p, ACIDO, (20, s * 31, -12), (13, 9, 10), seg=18, ring=12); tube(p, TEND, [V(26, s * 32, -14), V(40, s * 26, -18), V(54, s * 9, -14)], 3.6, 2.4, 8, 16)
        for k in range(2): tube(p, TEND, [V(46, s * (8 + k * 6), -16), V(58, s * (10 + k * 8), -26), V(66, s * (8 + k * 6), -34)], 2.2, 0.8, 6, 12)
    setole(p, (22, 0, 0), (32, 34, 19), 80, 12, 7, -0.4, r=0.55)
    cyl(p, TEND, (46, 0, -10), (64, 0, -11), 7, 5, 12, 0.2); cyl(p, ACIDO, (63.6, 0, -11), (65, 0, -11), 3.8, 3.6, 10); return p


def blatta_antenna():
    p = Pezzo(); q = [V(150 * t, 34 * SN(t * 2.2), 58 * SN(t * 2.4)) for t in np.linspace(0, 1, 24)]; tube(p, LACCA_C, q, 2.8, 0.5, 7)
    for i in range(1, 23): ring = q[i]; cyl(p, OSSO, ring, ring + V(4, 5, 3), 0.7, 0.1, 4, 0.02)
    return p


def blatta_zampa():
    """Una zampa destra: coscia piatta, tibia spinosa, uncini. Origine all'anca, il piede a (~10, 104, -40)."""
    p = Pezzo(); loft(p, LACCA_C, [V(0, 0, 0), V(0, 18, 9), V(1, 40, 16), V(2, 56, 17)], [(9, 8), (13, 9), (10, 7), (6, 6)], ref=(1, 0, 0), seg=16); ball(p, TEND, (2, 57, 17), 6.4, seg=14, ring=10)
    loft(p, LACCA, [V(2, 57, 17), V(4, 70, 2), V(6, 86, -20), V(8, 96, -34)], [(6, 5), (6.4, 5), (4.6, 4), (2.6, 2.4)], ref=(1, 0, 0), seg=14)
    for i in range(6): t = i / 6; c = V(3 + 4 * t, 62 + 30 * t, 11 - 42 * t); [cyl(p, OSSO, c, c + V(k * 11, 7, 2), 1.7, 0.2, 5, 0.02) for k in SY]
    for k in SY: tube(p, OSSO, [V(8, 96, -34), V(8 + k * 5, 103, -37), V(8 + k * 8, 107, -42)], 2.4, 0.4, 6, 10)
    return p


# ================================================================ FNORD: IL MILLEPIEDI
def mille_anello():
    """Un anello del corpo con la sella viva per un soldato: placca lucida, spine, spiracoli che brillano. Origine al centro dell'anello."""
    p = Pezzo(); ball(p, TEND, (0, 0, -4), (70, 66, 52), exp=2.6)
    f = lambda u, v: (lambda a: (V(66 - 132 * u, SN(a) * (80 + 7 * SN(PI * u)), C(a) * (62 + 8 * SN(PI * u)) - 2 + 1.8 * SN(v * 30) * u), unit(V(0.1 - 0.4 * u, SN(a), C(a)))))(math.radians(-112 + 224 * v))
    grid_plate(p, LACCA, f, 20, 46, 5.0, trim=OSSO, trim_r=2.6)
    for v in (0.24, 0.38, 0.62, 0.76): tube(p, LACCA_C, [f(u, v)[0] + f(u, v)[1] * 3 for u in np.linspace(0.05, 0.95, 12)], 3.2, 2.2, 7)
    for s in SY:
        for k in range(3): q, n = f(0.80 - k * 0.28, 0.5 + s * (0.17 + k * 0.055)); cyl(p, OSSO, q, q + n * 24 + V(-20, 0, 6), 5.4, 0.5, 8, 0.02)
        ball(p, ACIDO, (10, s * 74, -18), (11, 6, 7), seg=14, ring=9); ring_tube(p, OSSO, [V(10 + 14 * C(a), s * 76, -18 + 10 * SN(a)) for a in np.arange(20) / 20 * 2 * PI], 2.4, 7)
        for k in range(3): ball(p, LARVA, (-30 + k * 26, s * 34, -46), (15, 18, 14), seg=16, ring=10)
    ball(p, CARNE_V, (-4, 0, 66), (33, 24, 9)); ring_tube(p, OSSO, [V(-4 + 35 * C(a), 26 * SN(a), 69 + 3 * C(2 * a)) for a in np.arange(28) / 28 * 2 * PI], 3.8, 8)     # la sella
    setole(p, (0, 0, -4), (76, 88, 72), 110, 13, 13, -0.75, r=0.9)
    for s in SY: tube(p, OSSO, [V(26, s * 15, 66), V(36, s * 17, 84), V(28, s * 13, 100)], 3.8, 1.4, 8, 12)                                                     # i manici
    return p


def mille_zampa():
    """Una zampa destra: tre pezzi, artiglio di osso. Origine all'anca, il piede a (~0, 96, -92)."""
    p = Pezzo(); loft(p, LACCA_C, [V(0, 0, 0), V(-2, 26, 16), V(-4, 54, 18)], [(11, 9), (12, 9), (7, 7)], ref=(1, 0, 0), seg=14); ball(p, TEND, (-4, 55, 17), 8, seg=14, ring=10)
    loft(p, LACCA, [V(-4, 55, 17), V(-3, 76, -10), V(-1, 88, -46)], [(8, 7), (8, 6), (5, 5)], ref=(1, 0, 0), seg=14); ball(p, TEND, (-1, 88, -46), 5.6, seg=12, ring=8)
    tube(p, OSSO, [V(-1, 88, -46), V(0, 94, -70), V(2, 92, -94)], 5.2, 0.8, 9, 14)
    for i in range(4): cyl(p, OSSO, (-3, 66 + i * 6, 4 - i * 12), (-14, 74 + i * 6, 2 - i * 12), 2.0, 0.3, 6, 0.02)
    return p


def mille_testa():
    """La testa corazzata: tenaglie enormi, otto occhi, la gola d'acido. Origine sul collo, guarda +X."""
    p = Pezzo(); ball(p, LACCA_C, (40, 0, -8), (62, 66, 44), exp=2.5)
    grid_plate(p, LACCA, lambda u, v: (lambda a: (V(-22 + 116 * u, SN(a) * (76 - 34 * u ** 2.2), C(a) * (54 - 26 * u ** 2) + 2), unit(V(0.3 * u, SN(a), C(a)))))(math.radians(-96 + 192 * v)), 26, 34, 6.0, trim=OSSO, trim_r=3.2)
    for s in SY:
        for k, (x, y, z, r) in enumerate(((88, 22, 24, 9), (76, 41, 18, 8), (58, 57, 10, 7), (97, 9, 16, 6))): occhio(p, (x, s * y, z), (r, r, r), None, BUIO, 0.28); ball(p, ACIDO, (x + r * 0.6, s * (y + r * 0.3), z + r * 0.46), r * 0.36, seg=8, ring=6)
        for k in range(3): cyl(p, OSSO, (30 - k * 22, s * (34 + k * 9), 46 - k * 5), (6 - k * 24, s * (50 + k * 12), 74 - k * 6), 7 - k, 0.7, 8, 0.02)
        for k in range(3): tube(p, TEND, [V(84, s * (10 + k * 9), -28), V(102, s * (12 + k * 11), -46), V(112, s * (8 + k * 8), -62)], 3.6, 0.9, 7, 14)
        q = [V(150 * t, s * (22 + 46 * SN(t * 2.6)), 34 + 60 * SN(t * 2.0)) + V(70, 0, 0) for t in np.linspace(0, 1, 22)]; tube(p, LACCA_C, q, 4.2, 0.6, 7)
    setole(p, (40, 0, -4), (66, 74, 54), 120, 14, 13, -0.6, r=0.9)
    ball(p, CARNE_V, (92, 0, -14), (15, 27, 15)); cyl(p, BUIO, (100, 0, -14), (108, 0, -14), 14, 12, 18, 0.1); ball(p, ACIDO, (104, 0, -14), (5, 8, 8))
    for i in range(12): a = i / 12 * 2 * PI; cyl(p, OSSO, (104, C(a) * 16, -14 + SN(a) * 14), (118, C(a) * 9, -14 + SN(a) * 8), 3.0, 0.4, 6, 0.02)
    return p


def mille_tenaglia():
    """La tenaglia destra. Origine alla cerniera."""
    p = Pezzo(); q = [V(0, 0, 0), V(34, 24, -2), V(74, 28, -4), V(106, 10, -6), V(118, -16, -7)]; tube(p, OSSO, q, 13, 2.0, 12, 34); ball(p, TEND, (0, 0, 0), (15, 14, 13), seg=18, ring=12)
    for k in range(6): t = k / 6; c = V(40 + 62 * t, 17 - 13 * t ** 2, -4 - 2 * t); cyl(p, OSSO, c, c + V(3 + 4 * t, -17 + 4 * t, 0), 4.8 - 2 * t, 0.5, 7, 0.02)
    tube(p, ACIDO, [V(20, 5, 4), V(60, 16, 2), V(96, 4, -2)], 1.8, 0.8, 6, 18); return p


def mille_coda():
    """L'ultimo anello coi due pungiglioni. Origine davanti, dove si attacca."""
    p = Pezzo(); loft(p, LACCA, [V(10, 0, 0), V(-40, 0, 2), V(-90, 0, 0), V(-126, 0, -4)], [(74, 56), (62, 48), (40, 32), (12, 10)], ref=(0, 1, 0), seg=26)
    for k in range(3): ring_tube(p, OSSO, [V(-22 - k * 34, SN(a) * (68 - k * 14), C(a) * (52 - k * 10)) for a in np.arange(34) / 34 * 2 * PI], 3.2, 7)
    for s in SY: tube(p, OSSO, [V(-100, s * 20, 0), V(-150, s * 48, 10), V(-196, s * 46, 32), V(-218, s * 34, 58)], 9, 1.0, 10, 28); tube(p, ACIDO, [V(-120, s * 32, 9), V(-160, s * 50, 20)], 2.0, 1.0, 6, 10)
    return p


# ================================================================ il catalogo: nome -> (funzione, triangoli)
PEZZI = {
    "mola": {"MZ_R1_Ruota": (mola_ruota, 9000), "MZ_R1_Telaio": (mola_telaio, 13000), "MZ_R1_Carrozzino": (mola_carrozzino, 10000), "MZ_R1_Mitra": (mola_mitra, 6000)},
    "treno": {"MZ_R2_Motrice": (treno_motrice, 26000), "MZ_R2_Trivella": (treno_trivella, 8000), "MZ_R2_Vagone": (treno_vagone, 18000), "MZ_R2_Torre": (treno_torre, 5000)},
    "lapide": {"MZ_O1_Lastra": (lapide_lastra, 14000), "MZ_O1_Stele": (lapide_stele, 9000), "MZ_O1_Scheggia": (lapide_scheggia, 3500), "MZ_O1_Raggio": (lapide_raggio, 3500)},
    "altare": {"MZ_O2_Corpo": (altare_corpo, 24000), "MZ_O2_Rosone": (altare_rosone, 7000), "MZ_O2_Guglia": (altare_guglia, 5000), "MZ_O2_Braccio": (altare_braccio, 7000)},
    "blatta": {"MZ_V1_Corpo": (blatta_corpo, 18000), "MZ_V1_Elitra": (blatta_elitra, 5000), "MZ_V1_Testa": (blatta_testa, 7000), "MZ_V1_Antenna": (blatta_antenna, 900), "MZ_V1_Zampa": (blatta_zampa, 2500)},
    "millepiedi": {"MZ_V2_Anello": (mille_anello, 9000), "MZ_V2_Zampa": (mille_zampa, 1800), "MZ_V2_Testa": (mille_testa, 12000), "MZ_V2_Tenaglia": (mille_tenaglia, 2500), "MZ_V2_Coda": (mille_coda, 4000)},
}
_fatti = {}


def pz(n):
    if n not in _fatti: _fatti[n] = next(d[n] for d in PEZZI.values() if n in d)[0]()
    return _fatti[n]


def monta(chi):
    """Il mezzo intero, coi pezzi dove li mette il gioco (Terra/EyeVehicleModels.cpp): (pezzo, posto, giro, specchio)."""
    L = []; m = lambda n, t=(0, 0, 0), R=None, s=1: L.append((n, t, R, s))
    if chi == "mola": m("MZ_R1_Ruota", (0, 0, 118)); m("MZ_R1_Telaio", (0, 0, 118)); m("MZ_R1_Carrozzino"); m("MZ_R1_Mitra", (46, 104, 112))
    if chi == "treno":
        m("MZ_R2_Motrice"); m("MZ_R2_Trivella", (246, 0, 128)); m("MZ_R2_Torre", (-134, 0, 274))
        for k in (1, 2): x = -260 - 390 * (k - 1) - 175; m("MZ_R2_Vagone", (x, 0, 0)); [m("MZ_R2_Torre", (x + a, 0, 201), gira(b, "z")) for a, b in ((85, 0.0), (-85, 0.5 * k))]
    if chi == "lapide": m("MZ_O1_Lastra", (0, 0, 74)); m("MZ_O1_Stele", (-128, 0, 86), rot(8, 0, 0)); m("MZ_O1_Scheggia", (178, 58, 80), gira(0.3, "z")); m("MZ_O1_Raggio", (172, -26, 116))
    if chi == "altare":
        m("MZ_O2_Corpo", (0, 0, 170)); m("MZ_O2_Rosone", (266, 0, 170 + 238))
        for x in (190, -190):
            for s in SY: m("MZ_O2_Guglia", (x, s * 112, 170 + 206), None, s)
        for k, x in enumerate((200, 0, -200)):
            for s in SY: m("MZ_O2_Braccio", (x, s * 168, 191), gira((k - 1) * 0.10 * s), s)
    if chi == "blatta":
        m("MZ_V1_Corpo"); m("MZ_V1_Testa", (134, 0, 48))
        for s in SY:
            m("MZ_V1_Elitra", (84, s * 3, 78), None, s); m("MZ_V1_Antenna", (164, s * 14, 58), gira(s * 0.35, "z") if s > 0 else gira(0.35, "z"), s)
            for k, (x, g) in enumerate(((84, 0.5), (18, 0.0), (-58, -0.5))): m("MZ_V1_Zampa", (x, s * 58, 42), gira(-g, "z"), s)
    if chi == "millepiedi":
        m("MZ_V2_Testa", (330, 0, 112))
        for s in SY: m("MZ_V2_Tenaglia", (396, s * 46, 84), None, s)
        for i in range(6):
            x = 250 - i * 122; y = 26 * SN(i * 0.9); m("MZ_V2_Anello", (x, y, 104))
            for s in SY: [m("MZ_V2_Zampa", (x + d, y + s * 58, 92), gira(0.30 * SN(i * 1.3 + d) * s, "z"), s) for d in (28, -28)]
        m("MZ_V2_Coda", (250 - 6 * 122 + 58, 26 * SN(5.4), 102))
    return L


VISTA = {"mola": ((0, 40, 105), 760, 38, 12), "treno": ((-300, 0, 140), 2100, 38, 16), "lapide": ((0, 0, 110), 860, 38, 20), "altare": ((0, 0, 290), 1900, 38, 9), "blatta": ((0, 0, 55), 900, 38, 24), "millepiedi": ((-40, 0, 110), 1750, 38, 18)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or list(PEZZI); clear(); os.makedirs(cart, exist_ok=True)
    if modo == "fbx":
        for chi in sc:
            for n, (f, tri) in PEZZI[chi].items():
                o = to_object(finish(pz(n)), "SM_" + n); t = sum(len(q.vertices) - 2 for q in o.data.polygons)
                if t > tri: d = o.modifiers.new("D", 'DECIMATE'); d.ratio = tri / t
                export_fbx([o], cart); print("MEZZI", n, t, "->", min(t, tri), flush=True); bpy.data.objects.remove(o)
        return
    for chi in sc:
        clear(); p = Pezzo()
        for n, t, R, s in monta(chi):
            q = pz(n); M = np.eye(3) if R is None else np.asarray(R); p.join(q, np.diag([1, s, 1]) @ M if s < 0 else M, V(*t))
        to_object(finish(p, ao_rays=10, ao_dist=40.0), chi).data.materials.append(preview_material()); P = p.pos(); print("MEZZI", chi, "misure", P.min(0).round(), P.max(0).round(), "facce", len(p.f), flush=True)
        c, d, y, e = VISTA[chi]; photo(os.path.join(cart, "mezzo_%s.png" % chi), c, d, yaw=y, pitch=e, size=(1100, 760), lens=55, sky=(0.30, 0.31, 0.34), samples=24)


if __name__ == "__main__": main()

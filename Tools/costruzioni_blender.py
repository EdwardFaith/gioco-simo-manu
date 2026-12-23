# EYE IN THE SKY - (Claude di Simo) LE COSE DA COSTRUIRE (nota 142, punto 4): i pezzi della base (Terra/EyeTerraBase.cpp, BuildVisual)
# e le armi e i motori dell'editor della nave (Terra/EyeShipVoyage.cpp, UpdateMountModels). Stesse misure e snodi delle scatole di prima.
# BASE (origine a terra, X avanti):
#   COS_<F>_TorPiede / TorTesta   torretta: la testa gira a z 122, la bocca a x 104, z 3
#   COS_<F>_PesPiede / PesTesta   mitragliera pesante: la testa a z 118, le due bocche a x 140, y +-12, z 3
#   COS_Falo, COS_Branda, COS_Baule, COS_Filo, COS_FaroPiede (testa a z 172), COS_FaroTesta (vetro a x 29), COS_Terminale
# NAVE (un blocco = 50 cm; origine al centro della faccia, Z fuori dalla faccia, X dove spara; il motore soffia verso Z):
#   COS_<S>_Cannone / Laser / Motore   S = R Seguaci, O Fedeli, V Fnord, P pesante, T rottami. Canne a z 26 (laser 21).
# Uso: blender -b --factory-startup --python Tools/costruzioni_blender.py -- foto|fbx <cartella>   poi cubetti_blender.py e import_cubetti.py
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy

M, NERO, SY, PI = IB.M, GB.NERO, (-1, 1), math.pi
FERRO, OSSO, ORO, MARMO = M["ferro"], M["osso"], M["oro"], M["marmo"]
CHIT = Mat((0.06, 0.24, 0.09), 0.32, 0.25, edge=(0.12, 0.3, 0.1), var=0.3, groove=0.4)
ACCIAIO = Mat((0.27, 0.28, 0.28), 0.45, 0.7, edge=(0.45, 0.45, 0.45), var=0.2)
GIALLO = Mat((0.8, 0.5, 0.05), 0.55, 0.2, var=0.2)
RUGGINE = Mat((0.34, 0.15, 0.06), 0.85, 0.3, edge=(0.5, 0.3, 0.15), var=0.45)
TELA = Mat((0.35, 0.29, 0.19), 0.95, 0.0, var=0.25)
OLIVA = Mat((0.11, 0.15, 0.06), 0.75, 0.1, edge=(0.2, 0.24, 0.12), var=0.2)
LEGNO = Mat((0.24, 0.13, 0.055), 0.85, 0.0, var=0.35)
PIETRA = Mat((0.30, 0.28, 0.26), 0.95, 0.0, var=0.35)
# luci basse: piu' accese in gioco diventano bianche
LUX = {"R": Mat((0.95, 0.06, 0.03), 0.25, 0.0, glow=0.2), "O": Mat((1.0, 0.62, 0.18), 0.25, 0.0, glow=0.2), "V": Mat((0.05, 0.9, 0.15), 0.25, 0.0, glow=0.2),
       "P": Mat((1.0, 0.42, 0.08), 0.25, 0.0, glow=0.2), "T": Mat((0.2, 0.65, 0.95), 0.25, 0.0, glow=0.2)}
MAIN = {"R": M["rosso"], "O": MARMO, "V": CHIT, "P": ACCIAIO, "T": RUGGINE}
DARK = {"R": FERRO, "O": ORO, "V": M["chitina2"], "P": NERO, "T": Mat((0.12, 0.08, 0.05), 0.8, 0.3, var=0.3)}
CANNA = {"R": FERRO, "O": ORO, "V": OSSO, "P": ACCIAIO, "T": RUGGINE}



_box, _cyl = box, cyl


def box(p, mat, c, size, R=None, bev=0.12, taper=1.0):
    """Le scatole grandi hanno le facce a griglia: ombre e colori stanno nei vertici, su una faccia intera verrebbero nere."""
    if max(size) < 26: return _box(p, mat, c, size, R=R, bev=bev, taper=taper)
    h = V(*size) / 2
    for ax in range(3):
        u, v = (ax + 1) % 3, (ax + 2) % 3
        nu, nv = max(2, int(round(size[u] / 8))), max(2, int(round(size[v] / 8)))
        for s in SY:
            vs, F = [], []
            for j in range(nv + 1):
                for i in range(nu + 1):
                    q = V(0, 0, 0); q[ax] = s * h[ax]; q[u] = -h[u] + size[u] * i / nu; q[v] = -h[v] + size[v] * j / nv
                    t = 1 + (taper - 1) * (q[0] / size[0] + 0.5); q[1] *= t; q[2] *= t; vs.append(q)
            for j in range(nv):
                for i in range(nu):
                    a = j * (nu + 1) + i; q = (a, a + 1, a + nu + 2, a + nu + 1); F.append(q if s > 0 else q[::-1])
            vs = np.array(vs)
            if R is not None: vs = vs @ np.asarray(R).T
            p.add(vs + V(*c), F, mat)


def cyl(p, mat, a, b, r1, r2=None, seg=16, bevel=0.12):
    """Anche i cilindri lunghi: un giro di vertici ogni 7 cm."""
    a, b = V(*a), V(*b); L = float(np.linalg.norm(b - a)); r2 = r1 if r2 is None else r2
    if L < 18 or r1 < 2.5: return _cyl(p, mat, a, b, r1, r2, seg, bevel)
    n = int(L / 7) + 2
    vs = []; d = unit(b - a); u = unit(np.cross(d, V(0, 0, 1) if abs(d[2]) < 0.9 else V(1, 0, 0))); w = np.cross(d, u)
    giri = [(a, r1 * k) for k in (0.02, 0.5)] + [(a + (b - a) * i / (n - 1), r1 + (r2 - r1) * i / (n - 1)) for i in range(n)] + [(b, r2 * k) for k in (0.5, 0.02)]
    for c, r in giri: vs += [c + (u * math.cos(t) + w * math.sin(t)) * r for t in np.linspace(0, 2 * PI, seg, endpoint=False)]
    F = [(j * seg + i, j * seg + (i + 1) % seg, (j + 1) * seg + (i + 1) % seg, (j + 1) * seg + i) for j in range(len(giri) - 1) for i in range(seg)]
    p.add(np.array(vs), F, mat)

def giro(n, off=0.0):
    for k in range(n):
        a = 2 * PI * k / n + off
        yield k, math.degrees(a), V(math.cos(a), math.sin(a), 0)


def canna(p, f, a, b, r, anelli=4, bocca=1.45):
    """Una canna da a a b nello stile della fazione, con la bocca accesa dentro."""
    a, b = V(*a), V(*b); d = unit(b - a); L = float(np.linalg.norm(b - a))
    if f == "V":
        tube(p, OSSO, [a, a + d * L * 0.5, b], r * 1.15, r * 0.8, 12, 14, ridges=0)
        for k in range(anelli): ball(p, CHIT, a + d * L * (0.12 + 0.7 * k / anelli), V(r * 1.5, r * 1.5, r * 1.5), seg=12, ring=8)
    else:
        cyl(p, CANNA[f], a, b, r, r * 0.9, 16, 0.1)
        for k in range(anelli):
            c = a + d * L * (0.15 + 0.62 * k / max(1, anelli - 1))
            cyl(p, MARMO if f == "O" else NERO, c - d * r * 0.5, c + d * r * 0.5, r * 1.4, r * 1.4, 16, 0.2)
    cyl(p, DARK[f] if f != "O" else ORO, b - d * r * 2.2, b, r * bocca, r * bocca * 0.95, 16, 0.12)
    cyl(p, LUX[f], b - d * r * 0.2, b + d * r * 0.15, r * 0.75, r * 0.75, 12, 0.1)


def TorPiede(f, pes=False):
    p = Pezzo(); H = 100 if pes else 104
    if f == "R":
        for k, g, d in giro(3):
            tube(p, FERRO, [d * 12 + V(0, 0, 88), d * 30 + V(0, 0, 50), d * 46 + V(0, 0, 4)], 6, 5, 10, 8)
            box(p, M["rosso"], d * 31 + V(0, 0, 46), (10, 17, 44), R=rot(22, g, 0), bev=0.25)
            box(p, NERO, d * 47 + V(0, 0, 4), (22, 18, 8), R=rot(0, g, 0), bev=0.25)
        cyl(p, NERO, (0, 0, 30), (0, 0, H), 9, 11, 18); cyl(p, M["rosso"], (0, 0, H - 14), (0, 0, H), 18, 16, 20)
        box(p, OLIVA, (0, -24, 34), (30, 15, 20), bev=0.15); box(p, GIALLO, (0, -24, 38), (31, 15.8, 3), bev=0.05)
    elif f == "O":
        cyl(p, MARMO, (0, 0, 0), (0, 0, 12), 46, 42, 28); cyl(p, ORO, (0, 0, 11), (0, 0, 17), 38, 34, 28)
        cyl(p, MARMO, (0, 0, 16), (0, 0, H - 12), 15, 12, 20)
        for k, g, d in giro(8): cyl(p, ORO, d * 15 + V(0, 0, 18), d * 12.5 + V(0, 0, H - 14), 1.6, 1.6, 6)
        cyl(p, ORO, (0, 0, H - 14), (0, 0, H), 16, 22, 24); band_ring(p, ORO, (0, 0, 56), 22, 5, 3, seg=36)
        for k, g, d in giro(4, PI / 4): ball(p, ORO, d * 42 + V(0, 0, 9), 7, seg=14, ring=8)
    else:
        for k, g, d in giro(5, 0.3):
            tube(p, CHIT, [d * 8 + V(0, 0, 62), d * 34 + V(0, 0, 78), d * 48 + V(0, 0, 38)], 7, 5.5, 10, 10)
            IB.spike(p, NERO, d * 48 + V(0, 0, 42), d * 54, 5.5); ball(p, OSSO, d * 34 + V(0, 0, 79), 6, seg=10, ring=6)
        tube(p, M["chitina2"], [V(0, 0, 18), V(3, 0, 55), V(0, 0, H)], 13, 12, 14, 12, ridges=5)
        ball(p, LUX["V"], (0, 0, 40), V(11, 11, 14), seg=14, ring=10)
        for k, g, d in giro(4): tube(p, CHIT, [d * 4 + V(0, 0, 22), d * 14 + V(0, 0, 40), d * 6 + V(0, 0, 60)], 3, 2.5, 8, 8)
        cyl(p, OSSO, (0, 0, H - 10), (0, 0, H), 14, 17, 18)
    return p


def PesPiede(f):
    p = Pezzo()
    if f == "R":
        for k, g, d in giro(10):
            if k == 5: continue                                  # l'apertura dietro
            box(p, M["rosso"], d * 78 + V(0, 0, 25), (13, 44, 50), R=rot(10, g, 0), bev=0.18, taper=0.9)
            box(p, FERRO, d * 86 + V(0, 0, 13), (12, 30, 26), R=rot(24, g, 0), bev=0.2)
            box(p, NERO, d * 76 + V(0, 0, 50), (17, 46, 5), R=rot(0, g, 0), bev=0.2)
        for y in (-34, 34): IB.spike(p, FERRO, V(80, y, 44), V(98, y * 1.1, 76), 5)
    elif f == "O":
        cyl(p, MARMO, (0, 0, 0), (0, 0, 10), 92, 88, 40)
        for k, g, d in giro(12):
            if k == 6: continue
            cyl(p, MARMO, d * 77 + V(0, 0, 8), d * 77 + V(0, 0, 40), 7, 6, 12); ball(p, ORO, d * 77 + V(0, 0, 24), 8, seg=12, ring=8)
            box(p, MARMO, d * 77 + V(0, 0, 45), (17, 44, 10), R=rot(0, g, 0), bev=0.2); box(p, ORO, d * 77 + V(0, 0, 51), (13, 43, 3), R=rot(0, g, 0), bev=0.1)
    else:
        for k, g, d in giro(11):
            if k in (5, 6): continue
            ball(p, CHIT if k % 2 else M["chitina2"], d * 78 + V(0, 0, 18), V(21, 27, 32), R=rot(0, g, 0), seg=16, ring=10)
            IB.spike(p, OSSO, d * 84 + V(0, 0, 38), d * 98 + V(0, 0, 70), 6)
            if k % 3 == 0: ball(p, LUX["V"], d * 62 + V(0, 0, 26), 8, seg=12, ring=8)
    q = {"R": (FERRO, M["rosso"]), "O": (MARMO, ORO), "V": (M["chitina2"], OSSO)}[f]
    cyl(p, q[0], (0, 0, 0), (0, 0, 98), 20, 16, 22); cyl(p, q[1], (0, 0, 84), (0, 0, 100), 20, 24, 22); cyl(p, q[1], (0, 0, 8), (0, 0, 18), 28, 24, 22)
    return p


def Testa(f, pes=False):
    p = Pezzo(); k = 1.3 if pes else 1.0; X = 140 if pes else 104; ys = (-12, 12) if pes else (0,)
    if f == "R":
        box(p, M["rosso"], (-4 * k, 0, 2), (54 * k, 34 * k, 28 * k), bev=0.2, taper=0.85)
        box(p, FERRO, (-8 * k, 0, -13 * k), (40 * k, 24 * k, 10 * k), bev=0.2)
        for sy in SY:                                            # lo scudo a due ali
            box(p, M["rosso2"], (27 * k, sy * 19 * k, 6 * k), (6, 34 * k, 42 * k), R=rot(-10, sy * -16, 0), bev=0.2, taper=0.85)
            box(p, FERRO, (30 * k, sy * 22 * k, 6 * k), (4, 6, 38 * k), R=rot(-10, sy * -16, 0), bev=0.2)
            IB.spike(p, FERRO, V(-16 * k, sy * 13 * k, 14 * k), V(-44 * k, sy * 24 * k, 38 * k), 4 * k)
        ball(p, NERO, (24 * k, 0, 21 * k), 9.5 * k, seg=16, ring=10); ball(p, LUX["R"], (28 * k, 0, 22 * k), 7.5 * k, seg=16, ring=10); ball(p, NERO, (35 * k, 0, 22 * k), V(1.5, 1.6, 4.5) * k, seg=8, ring=6)
        box(p, OLIVA, (-20 * k, 25 * k, -2), (26 * k, 16 * k, 24 * k), bev=0.15)
    elif f == "O":
        ball(p, MARMO, (-4 * k, 0, 2), V(31, 22, 20) * k, seg=26, ring=14, exp=2.5)
        band_ring(p, ORO, (-4 * k, 0, 2), 30 * k, 6 * k, 3 * k, seg=40)
        cyl(p, ORO, V(20 * k, 0, 3), V(36 * k, 0, 3), 19 * k, 15 * k, 22)
        ball(p, ORO, (4 * k, 0, 19 * k), V(10, 9, 8) * k, seg=16, ring=10); ball(p, LUX["O"], (12 * k, 0, 21 * k), 5.5 * k, seg=14, ring=8)
        band_ring(p, ORO, (-26 * k, 0, 14 * k), 31 * k, 4 * k, 3 * k, R=rot(90, 0, 0), seg=44)
        for sy in SY:
            for j in range(4):
                R = rot(50 - j * 20, 180 - sy * 36, 0)
                ball(p, Mat((0.95, 0.85, 0.6), 0.5, 0.0, var=0.08), V(-14 * k, sy * 20 * k, 8 * k) + R @ (V(24 - j * 2.5, 0, 0) * k), V(25 - j * 3, 2.6, 5) * k, R=R, seg=14, ring=8)
    else:
        ball(p, M["chitina2"], (-8 * k, 0, 2), V(34, 21, 19) * k, seg=24, ring=14)
        for j in range(3): shell(p, CHIT, ((-22 + j * 17) * k, 0, 2), (24 * k, (24 - j * 1.5) * k, (23 - j * 2) * k), (-180, 180), (10, 90), thick=2.5 * k, trim=OSSO, trim_r=1.0 * k)
        for sy in SY:
            for x, y, z, r in ((25, 6, 12, 5), (21, 14, 9, 4), (27, 13, -1, 3.2), (15, 19, 14, 3)): ball(p, LUX["V"], V(x, sy * y, z) * k, r * k, seg=12, ring=8)
            tube(p, CHIT, [V(16, sy * 17, -8) * k, V(36, sy * 23, -10) * k, V(46, sy * 14, -8) * k], 4 * k, 2.6 * k, 8, 8); IB.spike(p, OSSO, V(44, sy * 15, -8) * k, V(58, sy * 6, -7) * k, 3 * k)
        for j in range(3): IB.spike(p, OSSO, V(-28 + j * 13, 0, 20) * k, V(-38 + j * 13, 0, 38 - j * 4) * k, 3.4 * k)
    for y in ys: canna(p, f, (22 * k, y, 3), (X, y, 3), 5.0 if pes else 5.2, 5 if pes else 4)
    return p


# ---- le cose comuni ----
def Falo():
    p = Pezzo(); rnd = np.random.default_rng(4)
    for k, g, d in giro(12):
        s = rnd.uniform(0.85, 1.25); ball(p, PIETRA, d * 50 + V(0, 0, 7 * s), V(13 * s, 11 * s, 9 * s), R=rot(rnd.uniform(-12, 12), g, 0), seg=12, ring=8, exp=2.6)
    cyl(p, Mat((0.045, 0.04, 0.035), 1.0, 0.0, var=0.4), (0, 0, 0), (0, 0, 3), 43, 41, 24)
    for k, g, d in giro(6): cyl(p, LEGNO, d * 27 + V(0, 0, 4), d * 2 + V(0, 0, 47), 5.2, 4, 10); ball(p, LUX["P"], d * 13 + V(0, 0, 6), V(7, 5, 4), seg=8, ring=6)
    for k, g, d in giro(3, 0.5): cyl(p, FERRO, d * 47, V(0, 0, 100) - d * 3, 2.2, 2, 8)
    cyl(p, FERRO, (0, 0, 74), (0, 0, 98), 1.4, 1.4, 8)
    ball(p, NERO, (0, 0, 65), V(17, 17, 13), seg=18, ring=10); cyl(p, FERRO, (0, 0, 69), (0, 0, 76), 17.5, 18.5, 20); ring_tube(p, FERRO, [V(0, 17 * math.cos(a), 76 + 13 * math.sin(a)) for a in np.linspace(0, PI, 9)], 1.4) if False else None
    return p


def Branda():
    p = Pezzo(); verde = Mat((0.14, 0.18, 0.07), 0.95, 0.0, var=0.2)
    for x in (-98, 98):
        for y in (-46, 46): cyl(p, FERRO, (x, y, 0), (x, y, 66 if x < 0 else 48), 4, 4, 12); ball(p, FERRO, (x, y, 67 if x < 0 else 49), 5, seg=10, ring=6)
    for y in (-46, 46): box(p, FERRO, (0, y, 30), (198, 5, 8), bev=0.15)
    for z in (44, 60): cyl(p, FERRO, (-98, -46, z), (-98, 46, z), 2.8, 2.8, 10)
    for y in (-28, -9, 9, 28): cyl(p, FERRO, (-98, y, 40), (-98, y, 62), 2, 2, 8)
    cyl(p, FERRO, (98, -46, 44), (98, 46, 44), 2.8, 2.8, 10)
    box(p, TELA, (0, 0, 40), (194, 88, 15), bev=0.35)
    box(p, Mat((0.75, 0.72, 0.65), 0.95, 0.0, var=0.08), (-74, 0, 52), (36, 66, 13), bev=0.45)
    box(p, verde, (26, 0, 45), (136, 97, 11), bev=0.3); box(p, Mat((0.2, 0.25, 0.1), 0.95, 0.0, var=0.2), (-38, 0, 51), (15, 98, 7), bev=0.35)
    for y in (-1, 1): box(p, M["rosso2"], (84, 0, 51), (6, 98, 1.5), bev=0.1)
    return p


def Baule():
    p = Pezzo()
    box(p, OLIVA, (0, 0, 25), (100, 60, 46), bev=0.08); box(p, OLIVA, (0, 0, 54), (104, 64, 14), bev=0.25, taper=0.92)
    for x in (-48, 48):
        for y in (-29, 29): box(p, FERRO, (x, y, 26), (9, 9, 50), bev=0.2); box(p, FERRO, (x, y, 55), (12, 11, 13), bev=0.25)
        box(p, FERRO, (x * 1.1, 0, 36), (4, 26, 5), bev=0.3)
    for x in (-26, 26): box(p, FERRO, (x, 0, 28), (7, 65, 57), bev=0.1); box(p, FERRO, (x, 0, 57), (7, 67, 12), bev=0.15)
    for x in (-26, 26): box(p, ORO, (x, -33.5, 47), (9, 4, 12), bev=0.25)
    box(p, ORO, (0, -32, 47), (14, 5, 15), bev=0.25); box(p, GIALLO, (0, -30.5, 24), (34, 1.5, 7), bev=0.05); box(p, GIALLO, (0, -30.5, 14), (22, 1.5, 4), bev=0.05)
    return p


def Filo():
    p = Pezzo()
    for sy in SY:
        for s in SY: box(p, LEGNO, (0, sy * 98, 38), (8, 8, 104), R=rot(s * 35, 0, 0), bev=0.12)
        cyl(p, FERRO, (0, sy * 92, 38), (0, sy * 104, 38), 7, 7, 10)
    cyl(p, LEGNO, (0, -98, 38), (0, 98, 38), 4, 4, 10)
    n = 150; pts = [V(math.cos(t * 16 * PI) * 33, -92 + t * 184, 38 + math.sin(t * 16 * PI) * 33) for t in np.linspace(0, 1, n)]
    for a, b in zip(pts[:-1], pts[1:]): cyl(p, ACCIAIO, a, b, 1.7, 1.7, 6, 0.0)
    for i in range(3, n, 6):
        d = unit(pts[i] - V(0, pts[i][1], 38)); IB.spike(p, ACCIAIO, pts[i], pts[i] + d * 7, 2.0)
    return p


def FaroPiede():
    p = Pezzo()
    for k, g, d in giro(4, PI / 4):
        cyl(p, ACCIAIO, d * 34, d * 14 + V(0, 0, 146), 3.6, 3, 10); box(p, NERO, d * 34 + V(0, 0, 3), (16, 16, 6), R=rot(0, g, 0), bev=0.2)
    c = [d for _, _, d in giro(4, PI / 4)]
    for j in range(3):
        z0, z1 = 12 + j * 44, 56 + j * 44; r0, r1 = 34 - z0 * 20 / 146, 34 - z1 * 20 / 146
        for k in range(4):
            a, b = c[k], c[(k + 1) % 4]; cyl(p, FERRO, a * r0 + V(0, 0, z0), b * r1 + V(0, 0, z1), 1.8, 1.8, 8); cyl(p, FERRO, a * r1 + V(0, 0, z1), b * r1 + V(0, 0, z1), 2, 2, 8)
    cyl(p, NERO, (0, 0, 140), (0, 0, 152), 17, 15, 20); box(p, GIALLO, (24, 0, 18), (12, 26, 24), bev=0.15); box(p, NERO, (30.5, 0, 20), (1.5, 16, 10), bev=0.1)
    return p


def FaroTesta():
    p = Pezzo()
    cyl(p, OLIVA, (-26, 0, 0), (22, 0, 0), 22, 29, 28); cyl(p, FERRO, (20, 0, 0), (28.5, 0, 0), 31, 31, 28); ball(p, OLIVA, (-26, 0, 0), V(12, 21, 21), seg=20, ring=10)
    for k in range(4): cyl(p, NERO, (-22 + k * 9, 0, 0), (-19 + k * 9, 0, 0), 25.5 + k * 1.4, 25.5 + k * 1.4, 28)
    for sy in SY: box(p, FERRO, (0, sy * 33, -9), (8, 5, 40), bev=0.2); cyl(p, NERO, (0, sy * 28, 0), (0, sy * 38, 0), 6, 6, 14)
    box(p, FERRO, (0, 0, -27), (12, 70, 6), bev=0.2)
    return p


def Terminale():
    p = Pezzo(); schermo = Mat((0.05, 0.6, 0.45), 0.2, 0.0, glow=0.14)
    box(p, GIALLO, (0, 0, 4), (72, 102, 8), bev=0.1); box(p, NERO, (0, 0, 9), (60, 90, 4), bev=0.1)
    box(p, ACCIAIO, (0, 0, 58), (38, 66, 100), bev=0.1, taper=0.9)
    for sy in SY: box(p, FERRO, (0, sy * 34, 56), (42, 5, 104), bev=0.2); cyl(p, NERO, (-20, sy * 18, 10), (-20, sy * 18, 90), 3.5, 3.5, 10)
    box(p, FERRO, (23, 0, 84), (24, 62, 6), R=rot(-15, 0, 0), bev=0.15)
    for i in range(3):
        for j in range(7): box(p, ACCIAIO if (i + j) % 5 else LUX["P"], (17 + i * 6, -22 + j * 7.4, 89 - i * 1.6), (4, 5, 2), R=rot(-15, 0, 0), bev=0.2)
    box(p, NERO, (10, 0, 112), (12, 66, 46), R=rot(-25, 0, 0), bev=0.15); box(p, schermo, (16.5, 0, 113), (3, 56, 36), R=rot(-25, 0, 0), bev=0.1)
    for j in range(4): box(p, NERO, (18.2, -6 + (j % 2) * 10, 124 - j * 7), (1.5, 30 - j * 5, 2), R=rot(-25, 0, 0), bev=0.05)
    cyl(p, FERRO, (-10, 28, 100), (-10, 28, 228), 2.2, 1.6, 8); cyl(p, ACCIAIO, (-10, 28, 198), (-10, 28, 201), 13, 13, 16)
    return p


# ---- la nave: un blocco e' 50 cm ----
def base(p, f, w=46, h=17):
    if f == "R": cyl(p, M["rosso"], (0, 0, 0), (0, 0, h), w / 2, w / 2 - 3, 24); cyl(p, FERRO, (0, 0, h - 3), (0, 0, h + 3), w * 0.38, w * 0.36, 22)
    elif f == "O": box(p, MARMO, (0, 0, h * 0.45), (w, w, h * 0.9), bev=0.2); box(p, ORO, (0, 0, h), (w * 0.8, w * 0.8, 4), bev=0.2)
    elif f == "V": ball(p, CHIT, (0, 0, 3), V(w / 2, w / 2, h), seg=20, ring=12, disp=lambda d: 1 + 0.05 * math.sin(d[0] * 9) * math.sin(d[1] * 8))
    elif f == "P":
        box(p, ACCIAIO, (0, 0, h * 0.5), (w + 2, w + 2, h), bev=0.12)
        for x in SY:
            for y in SY: cyl(p, NERO, (x * 19, y * 19, h - 1), (x * 19, y * 19, h + 2), 3, 3, 8)
    else: box(p, DARK["T"], (0, 0, h * 0.45), (w * 0.95, w * 0.85, h * 0.9), R=rot(0, 8, 0), bev=0.1); box(p, RUGGINE, (4, 10, h * 0.9), (24, 20, 4), R=rot(3, -14, 0), bev=0.1)


def Cannone(f):
    p = Pezzo(); base(p, f); z = 26
    if f == "R":
        box(p, M["rosso"], (-5, 0, z), (30, 26, 22), bev=0.22, taper=0.85); ball(p, LUX["R"], (4, 0, z + 12), 5.5, seg=14, ring=8); ball(p, NERO, (8, 0, z + 14), V(1.5, 1.4, 3), seg=8, ring=6)
        canna(p, f, (6, 0, z), (98, 0, z), 7.2, 4, 1.5)
        for sy in SY: IB.spike(p, FERRO, V(-10, sy * 10, z + 8), V(-26, sy * 17, z + 22), 3.2)
    elif f == "O":
        box(p, MARMO, (18, 0, z), (56, 21, 21), bev=0.22, taper=0.92)
        for x in (-6, 16, 40): box(p, ORO, (x, 0, z), (4, 23.5, 23.5), bev=0.2)
        cyl(p, ORO, (44, 0, z), (90, 0, z), 6, 5.4, 16); cyl(p, ORO, (84, 0, z), (94, 0, z), 8.5, 10, 18); cyl(p, LUX["O"], (93, 0, z), (95, 0, z), 6, 6, 12)
        ball(p, LUX["O"], (-12, 0, z + 9), 5, seg=12, ring=8); band_ring(p, ORO, (-14, 0, z + 6), 17, 3, 2, R=rot(90, 0, 0), seg=32)
    elif f == "V":
        ball(p, M["chitina2"], (-2, 0, z - 3), V(18, 16, 13), seg=18, ring=10)
        for sy in SY: canna(p, f, (4, sy * 8.5, z), (84, sy * 8.5, z), 5, 4, 1.3); ball(p, LUX["V"], (12, sy * 13, z + 7), 3.4, seg=10, ring=6)
        for j in range(3): IB.spike(p, OSSO, V(-12 + j * 9, 0, z + 6), V(-20 + j * 9, 0, z + 22 - j * 3), 2.8)
    elif f == "P":
        box(p, NERO, (-3, 0, z), (34, 40, 26), bev=0.15); box(p, ACCIAIO, (12, 0, z + 2), (10, 46, 30), R=rot(-12, 0, 0), bev=0.12)
        for sy in SY:
            cyl(p, ACCIAIO, (8, sy * 10, z), (88, sy * 10, z), 7.5, 7, 16); box(p, NERO, (90, sy * 10, z), (14, 18, 18), bev=0.15); cyl(p, LUX["P"], (96, sy * 10, z), (98, sy * 10, z), 5, 5, 12)
            for x in (28, 46, 64): cyl(p, NERO, (x, sy * 10, z), (x + 4, sy * 10, z), 9, 9, 16)
        box(p, GIALLO, (-3, 0, z + 13.5), (30, 9, 2), bev=0.1)
    else:
        d = unit(V(1, 0.07, 0.1)); a = V(-10, 0, z)
        cyl(p, RUGGINE, a, a + d * 100, 8.5, 7.5, 14); cyl(p, NERO, a + d * 92, a + d * 101, 9.5, 10.5, 12); cyl(p, LUX["T"], a + d * 100, a + d * 102, 6, 6, 10)
        for t in (22, 40, 66): cyl(p, TELA, a + d * t, a + d * (t + 7), 10, 10, 12)
        cyl(p, FERRO, a + V(0, 11, -4), a + V(52, 13, 2), 2.4, 2.4, 8); box(p, DARK["T"], (-8, -15, z), (22, 10, 18), R=rot(6, 12, 0), bev=0.1)
    return p


def Laser(f):
    p = Pezzo(); base(p, f, 40, 12); z = 21
    if f == "R":
        ball(p, FERRO, (0, 0, z - 1), 12.5, seg=18, ring=12); box(p, M["rosso"], (4, 0, z + 6), (26, 14, 8), R=rot(-6, 0, 0), bev=0.25)
        cyl(p, ACCIAIO, (4, 0, z), (92, 0, z), 4.4, 3.8, 14)
        for x in (30, 48, 66): cyl(p, NERO, (x - 2, 0, z), (x + 5, 0, z), 8, 8, 16); cyl(p, LUX["R"], (x + 0.2, 0, z), (x + 2.8, 0, z), 8.8, 8.8, 16)
        ball(p, LUX["R"], (94, 0, z), 5.5, seg=14, ring=8)
        for g in (90, 210, 330): R = rot(0, 0, g); IB.spike(p, FERRO, V(80, 0, z) + R @ V(0, 6, 0), V(102, 0, z) + R @ V(0, 7, 0), 2.4)
    elif f == "O":
        box(p, ORO, (0, 0, z), (26, 18, 18), bev=0.25); cyl(p, MARMO, (8, 0, z), (92, 0, z), 4.2, 3.4, 14)
        for x, r in ((26, 17), (46, 14), (66, 11)): cyl(p, ORO, (x, 0, z), (x + 3, 0, z), r, r, 24)
        ball(p, LUX["O"], (96, 0, z), V(9, 6, 6), seg=14, ring=10); cyl(p, ORO, (86, 0, z), (91, 0, z), 6, 7.5, 14)
    elif f == "V":
        for j in range(5): r = 13 - j * 2.1; ball(p, CHIT if j % 2 == 0 else OSSO, (4 + j * 18, 0, z), V(r * 1.3, r, r), seg=16, ring=10)
        IB.spike(p, LUX["V"], V(80, 0, z), V(104, 0, z), 4.6)
        for sy in SY:
            for j in range(3): IB.spike(p, OSSO, V(12 + j * 18, sy * 8, z), V(4 + j * 18, sy * (21 - j * 3), z + 8), 2.6)
    elif f == "P":
        box(p, NERO, (10, 0, z), (34, 30, 28), bev=0.15); cyl(p, GIALLO, (28, 0, z), (32, 0, z), 17, 17, 20)
        for y in SY:
            for q in SY: cyl(p, ACCIAIO, (20, y * 7, z + q * 7), (92, y * 7, z + q * 7), 3.4, 3.2, 12); cyl(p, LUX["P"], (91, y * 7, z + q * 7), (95, y * 7, z + q * 7), 3, 2.6, 10)
        for x in (46, 72): box(p, NERO, (x, 0, z), (6, 24, 24), bev=0.2)
    else:
        d = unit(V(1, 0.06, 0.09)); a = V(-6, 0, z - 2)
        cyl(p, RUGGINE, a, a + d * 82, 4.4, 4, 12); cyl(p, FERRO, a + d * 74, a + d * 90, 6, 10, 14); cyl(p, LUX["T"], a + d * 88, a + d * 92, 8, 7, 14)
        tube(p, M["rosso2"], [a + V(4, 7, 0), a + V(36, 11, -5), a + V(78, 9, 7)], 1.8, 1.8, 8, 10); tube(p, GIALLO, [a + V(4, -6, 0), a + V(40, -9, 2), a + V(76, 0, 8)], 1.6, 1.6, 8, 10)
        box(p, DARK["T"], (2, 0, z), (20, 18, 16), R=rot(5, 14, 0), bev=0.15)
    return p


def Motore(f):
    """La bocca guarda Z e finisce a z 47: la luce che si accende la mette il gioco (z 46)."""
    p = Pezzo()
    if f == "R":
        cyl(p, M["rosso"], (0, 0, 0), (0, 0, 12), 23, 22, 24); cyl(p, NERO, (0, 0, 10), (0, 0, 26), 14, 15, 20); cyl(p, FERRO, (0, 0, 24), (0, 0, 40), 16, 24, 24); cyl(p, M["rosso"], (0, 0, 38), (0, 0, 46), 26, 25, 24)
        for k, g, d in giro(6): box(p, FERRO, d * 21 + V(0, 0, 20), (6, 4, 34), R=rot(0, g, 0), bev=0.2); IB.spike(p, FERRO, d * 25 + V(0, 0, 40), d * 29 + V(0, 0, 53), 2.8)
    elif f == "O":
        cyl(p, MARMO, (0, 0, 0), (0, 0, 10), 23, 21, 26); cyl(p, MARMO, (0, 0, 9), (0, 0, 45), 12, 24, 28)
        for z, r in ((10, 18), (24, 19.5), (34, 22.5)): cyl(p, ORO, (0, 0, z), (0, 0, z + 2.6), r, r, 28)
        band_ring(p, ORO, (0, 0, 45), 25, 4, 3, seg=36)
        for k, g, d in giro(8): box(p, ORO, d * 18 + V(0, 0, 24), (3, 2.4, 30), R=rot(16, g, 0), bev=0.2)
    elif f == "V":
        ball(p, CHIT, (0, 0, 14), V(24, 24, 18), seg=20, ring=12, disp=lambda d: 1 + 0.06 * math.sin(d[0] * 9) * math.sin(d[1] * 8)); ball(p, M["chitina2"], (0, 0, 28), V(20, 20, 14), seg=20, ring=12)
        cyl(p, OSSO, (0, 0, 36), (0, 0, 45), 15, 18, 20)
        for k, g, d in giro(7): tube(p, CHIT, [d * 20 + V(0, 0, 8), d * 25 + V(0, 0, 28), d * 18 + V(0, 0, 46)], 3.4, 2.2, 8, 8); IB.spike(p, OSSO, d * 18 + V(0, 0, 44), d * 14 + V(0, 0, 54), 2.4)
    elif f == "P":
        box(p, NERO, (0, 0, 5), (50, 50, 10), bev=0.12)
        for sy in SY: cyl(p, ACCIAIO, (0, sy * 12.5, 8), (0, sy * 12.5, 40), 10.5, 11.5, 20); cyl(p, GIALLO, (0, sy * 12.5, 38), (0, sy * 12.5, 43), 12.4, 12.4, 20); [cyl(p, NERO, (0, sy * 12.5, z), (0, sy * 12.5, z + 3), 12, 12, 20) for z in (14, 22, 30)]
        for x in SY: box(p, ACCIAIO, (x * 20, 0, 18), (7, 40, 22), bev=0.15)
    else:
        cyl(p, RUGGINE, (0, 0, 0), (0, 0, 42), 20, 21, 18)
        for z in (8, 28): cyl(p, FERRO, (0, 0, z), (0, 0, z + 4), 22, 22, 18)
        cyl(p, NERO, (0, 0, 40), (0, 0, 44), 20, 18, 18); tube(p, FERRO, [V(20, 6, 6), V(28, 8, 20), V(20, 6, 34)], 3, 3, 8, 8); box(p, DARK["T"], (-19, 5, 18), (6, 20, 18), R=rot(0, -14, 8), bev=0.1)
    return p


CAT = {}
for _f in "ROV":
    CAT["COS_%s_TorPiede" % _f] = (lambda f=_f: TorPiede(f), 9000); CAT["COS_%s_TorTesta" % _f] = (lambda f=_f: Testa(f), 12000)
    CAT["COS_%s_PesPiede" % _f] = (lambda f=_f: PesPiede(f), 12000); CAT["COS_%s_PesTesta" % _f] = (lambda f=_f: Testa(f, True), 14000)
for _f in "ROVPT":
    for _n, _g in (("Cannone", Cannone), ("Laser", Laser), ("Motore", Motore)): CAT["COS_%s_%s" % (_f, _n)] = (lambda f=_f, g=_g: g(f), 8000)
for _g in (Falo, Branda, Baule, Filo, FaroPiede, FaroTesta, Terminale): CAT["COS_" + _g.__name__] = (_g, 12000)
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    modo, cart = a[0], os.path.abspath(a[1]); solo = a[2] if len(a) > 2 else ""
    clear(); os.makedirs(cart, exist_ok=True)
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT if solo in k], cart); return
    if solo != "nave":
        for i, f in enumerate("ROV"):
            y = -330 + i * 330
            IB.metti("COS_%s_TorPiede" % f, (0, y, 0)); IB.metti("COS_%s_TorTesta" % f, (0, y, 122)); IB.metti("COS_%s_PesPiede" % f, (-300, y, 0)); IB.metti("COS_%s_PesTesta" % f, (-300, y, 118))
        for k, x, y in (("Falo", 190, -420), ("Baule", 200, -230), ("Branda", 210, 0), ("Filo", 190, 230), ("FaroPiede", 180, 400), ("Terminale", 0, 560)): IB.metti("COS_" + k, (x, y, 0))
        IB.metti("COS_FaroTesta", (180, 400, 172))
        look, dist, nome = (-40, 40, 60), 1150, "base.png"
    else:
        for i, f in enumerate("ROVPT"):
            for j, n in enumerate(("Cannone", "Laser", "Motore")): IB.metti("COS_%s_%s" % (f, n), (-j * 110, -200 + i * 100, 0))
        look, dist, nome = (-60, 0, 15), 520, "nave.png"
    for o in IB._obj.values(): o.hide_render = True
    IB.photo(os.path.join(cart, nome), look, dist, yaw=28.0, pitch=26, size=(1500, 900), lens=38, sky=(0.35, 0.36, 0.4), samples=12)


if __name__ == "__main__":
    main()

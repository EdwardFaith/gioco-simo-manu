# EYE IN THE SKY - (Claude di Manu) LE MERAVIGLIE SOSPESE sopra i monoliti (Terra/EyeTerraPlaces.cpp, BuildWonder).
# Prima erano un cubo nero, una palla e quattro coni; adesso ogni fazione ha la sua. Origine nel cuore, X = davanti, misure in cm.
#   MER_R Seguaci: l'occhio meccanico corazzato;  MER_O Fedeli: la ruota degli occhi con le ali;  MER_V Fnord: il bozzolo vivo.
#   _A = l'anello grande che gli gira attorno (raggio 13 metri), _S = i piccoli che orbitano (un metro e mezzo).
#
# blender -b --factory-startup --python Tools/meraviglie_blender.py -- <cartella fbx> [foto.png]
# poi Tools/import_modelli.py con EYE_FBX = la cartella
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Matrix
from modelli_lib import *
from incrociatori_blender import M, spike, eye, to_obj, esporta, decima, mat_foto


def P2(a, r, z=0.0):
    return V(math.cos(a) * r, math.sin(a) * r, z)


def giro(n, off=0.0):
    return [2 * PI * (k + off) / n for k in range(n)]


def sfera(az, el, r=1.0):
    return V(math.cos(el) * math.cos(az), math.cos(el) * math.sin(az), math.sin(el)) * r


def guarda(d):
    """La rotazione che porta X su d."""
    d = unit(V(*d))
    return rot(math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])), 0)


# ---------------------------------------------------------------------- SEGUACI
def R_Core():
    p = Pezzo()
    rng = np.random.RandomState(3)
    ball(p, M["ferro"], (0, 0, 0), 600, seg=64, ring=36)
    # le piastre rosse a spicchi, staccate una dall'altra: in mezzo si vede il fuoco
    for k, a0 in enumerate(np.arange(38, 322, 35.5)):
        for e0, e1 in ((-62, -24), (-19, 19), (24, 62)):
            j = rng.uniform(-10, 14)
            shell(p, M["rosso"] if (k + int(e0)) % 3 else M["rosso2"], (0, 0, 0), 676 + j, (a0 + 1.8, a0 + 33.6), (e0, e1), thick=44, trim=M["ferro"], trim_r=9, nu=9, nv=8)
            c = sfera(math.radians(a0 + 17.7), math.radians((e0 + e1) / 2), 724 + j)
            Rk = guarda(c)
            box(p, M["ferro"], c, (26, 130, 90), R=Rk, bev=0.2, taper=0.8)
            box(p, M["rlux"], c + unit(c) * 14, (6, 86, 14), R=Rk)
    for z in (-0.37, 0.37):
        band_ring(p, M["fuoco"], (0, 0, math.sin(z) * 640), 640 * math.cos(z) - 26, 26, 10, seg=96)
    # le calotte sopra e sotto, con le punte
    for s in (-1, 1):
        cyl(p, M["ferro"], (0, 0, s * 560), (0, 0, s * 730), 330, 235, seg=48, bevel=0.05)
        cyl(p, M["rosso2"], (0, 0, s * 725), (0, 0, s * 800), 190, 130, seg=40, bevel=0.06)
        for a in giro(8, 0.5):
            box(p, M["ferro"], P2(a, 285, s * 650), (70, 70, 120), R=rot(0, math.degrees(a), 0), bev=0.2)
        band_ring(p, M["rlux"], (0, 0, s * 742), 186, 14, 8, seg=72)
    spike(p, M["ferro"], (0, 0, 790), (0, 0, 1260), 70)
    for a in giro(5):
        spike(p, M["ferro"], P2(a, 120, 780), P2(a, 260, 1040), 30)
    # sotto: il cannone che guarda la piazza, coi tubi
    cyl(p, M["ferro"], (0, 0, -790), (0, 0, -1060), 92, 74, seg=32, bevel=0.05)
    band_ring(p, M["rosso"], (0, 0, -1020), 78, 60, 22, seg=48)
    ball(p, M["rlux"], (0, 0, -1062), V(60, 60, 26), seg=28, ring=14)
    for a in giro(6, 0.25):
        tube(p, M["ferro"], [P2(a, 300, -640), P2(a, 270, -800), P2(a, 150, -900), P2(a, 84, -960)], 22, 18, seg=10, ridges=18, depth=0.18)
    # l'occhio davanti, dentro la sua orbita di ferro a gradini
    for x, r, w, t, m in ((470, 520, 120, 70, "ferro"), (560, 455, 90, 60, "rosso"), (640, 395, 60, 44, "ferro"), (690, 350, 40, 30, "rosso2")):
        band_ring(p, M[m], (x, 0, 0), r, w, t, R=rot(90, 0, 0), seg=96)
    eye(p, (420, 0, 0), 345, slit=False)
    for a in giro(12, 0.5):
        c = V(664, math.cos(a) * 440, math.sin(a) * 440)
        cyl(p, M["ferro"], c - V(40, 0, 0), c + V(18, 0, 0), 26, 22, seg=12)
    for a in giro(24):
        tube(p, M["vena"], [V(700, math.cos(a) * 214, math.sin(a) * 214), V(716, math.cos(a + 0.09) * 262, math.sin(a + 0.09) * 262), V(672, math.cos(a + 0.03) * 322, math.sin(a + 0.03) * 322)], 7, 4, seg=6)
    # le palpebre: due lame corazzate, mezze aperte
    for s in (-1, 1):
        shell(p, M["rosso"], (380, 0, 0), (440, 470, 430), (-62, 62), (34, 74) if s > 0 else (-74, -40), thick=40, trim=M["ferro"], trim_r=12, nu=16, nv=8)
    # dietro: le turbine
    for y, z in ((-210, 170), (210, 170), (-210, -170), (210, -170)):
        c = V(-520, y, z)
        cyl(p, M["ferro"], c, c - V(260, 0, 0), 150, 128, seg=36, bevel=0.06)
        band_ring(p, M["rosso"], c - V(150, 0, 0), 148, 60, 18, R=rot(90, 0, 0), seg=56)
        cyl(p, M["fuoco"], c - V(240, 0, 0), c - V(266, 0, 0), 104, 104, seg=32)
        for a in giro(9):
            box(p, M["ferro"], c - V(268, 0, 0) + V(0, math.cos(a), math.sin(a)) * 62, (14, 96, 14), R=rot(0, 0, math.degrees(a)) if False else np.column_stack([V(1, 0, 0), V(0, math.cos(a), math.sin(a)), V(0, -math.sin(a), math.cos(a))]))
    # i fianchi: due bracci che reggono l'anello
    for s in (-1, 1):
        tube(p, M["ferro"], [(0, s * 600, 0), (0, s * 820, 40), (0, s * 1010, 0)], 82, 56, seg=16, n=18, ridges=5, depth=0.1)
        cyl(p, M["rosso"], (0, s * 640, 0), (0, s * 760, 20), 128, 104, seg=32)
        ball(p, M["ferro"], (0, s * 1030, 0), 92, seg=24, ring=16)
        ball(p, M["rlux"], (0, s * 1100, 0), 40, seg=16, ring=10)
    return p


def R_Ring():
    p = Pezzo()
    n = 24
    band_ring(p, M["ferro"], (0, 0, 0), 1240, 150, 60, seg=192)
    band_ring(p, M["rosso2"], (0, 0, 0), 1222, 96, 26, seg=192)
    for k, a in enumerate(giro(n)):
        R = rot(0, math.degrees(a), 0)
        # i denti dell'ingranaggio e le piastre
        box(p, M["ferro"], P2(a, 1330), (110, 120, 150), R=R, bev=0.2, taper=0.72)
        cuscino(p, M["rosso"], P2(a + PI / n, 1300), (34, 210, 128), R=R @ rot(0, 180.0 / n, 0))
        box(p, M["rlux"], P2(a + PI / n, 1212), (8, 120, 14), R=R @ rot(0, 180.0 / n, 0))
        if k % 6 == 0:
            for s in (-1, 1):
                box(p, M["rosso"], P2(a, 1270, s * 118), (190, 260, 70), R=R, bev=0.25)
                box(p, M["ferro"], P2(a, 1270, s * 168), (120, 180, 50), R=R, bev=0.25)
                spike(p, M["ferro"], P2(a, 1290, s * 180), P2(a, 1390, s * 420), 40)
            eye(p, P2(a, 1392), 52, look=P2(a, 1), slit=False)
            band_ring(p, M["ferro"], P2(a, 1404), 56, 34, 14, R=np.column_stack([V(0, 0, 1), P2(a + PI / 2, 1), P2(a, 1)]), seg=32)
    return p


def R_Small():
    p = Pezzo()
    ball(p, M["ferro"], (0, 0, 0), 62, seg=28, ring=18)
    for a0 in (50, 140, 230):
        shell(p, M["rosso"], (0, 0, 0), 74, (a0 + 4, a0 + 82), (-48, 48), thick=8, trim=M["ferro"], trim_r=2.4, nu=8, nv=6)
    eye(p, (22, 0, 0), 54, slit=False)
    band_ring(p, M["ferro"], (52, 0, 0), 52, 22, 13, R=rot(90, 0, 0), seg=40)
    for s in (-1, 1):
        box(p, M["rosso2"], (-20, s * 100, 0), (110, 60, 12), R=rot(0, s * -18, 0), bev=0.3, taper=0.7)
        cyl(p, M["fuoco"], (-66, s * 26, 0), (-80, s * 26, 0), 15, 13, seg=14)
        cyl(p, M["ferro"], (-40, s * 26, 0), (-74, s * 26, 0), 22, 19, seg=16)
        spike(p, M["ferro"], (0, 0, s * 60), (-26, 0, s * 150), 9)
    return p


# ---------------------------------------------------------------------- FEDELI
def occhio(q, c, n, u, r=34.0):
    c = V(*c); n = unit(n)
    ball(q, M["bianco"], c + n * r * 0.2, r, seg=20, ring=14)
    ball(q, M["azzurro"], c + n * r * 0.95, r * 0.44, seg=14, ring=10)
    ball(q, M["pupilla"], c + n * r * 1.28, r * 0.18, seg=10, ring=6)
    t = unit(np.cross(u, n)) if abs(np.dot(unit(u), n)) < 0.95 else unit(np.cross(V(1, 0, 0.1), n))
    band_ring(q, M["oro"], c + n * r * 0.5, r, r * 0.34, r * 0.28, R=np.column_stack([t, np.cross(n, t), n]), seg=28)


def penna(p, a, b, w, up, mat="marmo"):
    """Una penna: la lama di marmo col rachide d'oro."""
    a, b = V(*a), V(*b); d = b - a
    bend = unit(up) * np.linalg.norm(d) * 0.06
    pts = np.array([a, a + d * 0.18 + bend * 0.6, a + d * 0.5 + bend, a + d * 0.8 + bend * 0.7, b])
    rad = np.array([(w * 0.10, w * 0.34), (w * 0.13, w * 0.5), (w * 0.12, w * 0.48), (w * 0.08, w * 0.34), (w * 0.02, w * 0.05)])
    loft(p, M[mat], spline(pts, 12), np.array([[np.interp(t, np.linspace(0, 1, 5), rad[:, i]) for i in (0, 1)] for t in np.linspace(0, 1, 12)]), ref=tuple(unit(up)), seg=12)
    tube(p, M["oro"], [q + unit(up) * w * 0.11 for q in pts[:4]], w * 0.055, w * 0.03, seg=6, n=12)


def O_Core():
    p = Pezzo()
    ball(p, M["luce"], (0, 0, 0), 300, seg=56, ring=34)
    for a in giro(18):
        for e in (-1.0, -0.5, 0.0, 0.5, 1.0):
            d = sfera(a + e * 0.35, e)
            spike(p, M["oro"], d * 285, d * (400 if e == 0 else 360), 15)
    # le tre ruote una dentro l'altra, coperte d'occhi
    for r, R, w, t, n in ((660, rot(90, 0, 0), 150, 38, 20), (570, rot(90, 64, 0), 120, 32, 18), (485, rot(22, 18, 0), 100, 28, 16)):
        band_ring(p, M["oro"], (0, 0, 0), r, w, t, R=R, seg=160, eyes=n, eye_fn=lambda q, c, nn, u, k=w * 0.2: occhio(q, c, nn, u, k))
        band_ring(p, M["marmo"], (0, 0, 0), r - 20, w * 0.7, 20, R=R, seg=160)
        for s in (-1, 1):
            band_ring(p, M["marmo"], R @ V(0, 0, s * w * 0.44), r + 6, w * 0.16, t * 0.9, R=R, seg=160)
    # l'occhio grande al centro, che guarda avanti
    ball(p, M["bianco"], (170, 0, 0), 190, seg=44, ring=28)
    ball(p, M["azzurro"], (330, 0, 0), V(44, 96, 96), seg=36, ring=16)
    ball(p, M["pupilla"], (366, 0, 0), V(18, 40, 40), seg=24, ring=10)
    band_ring(p, M["oro"], (268, 0, 0), 180, 44, 34, R=rot(90, 0, 0), seg=72)
    for a in giro(16, 0.5):
        d = V(0.25, math.cos(a), math.sin(a))
        spike(p, M["oro"], V(270, 0, 0) + d * 190, V(270, 0, 0) + d * 262, 13)
    # sei ali di marmo e oro: due in alto, due ai lati, due in basso
    for s in (-1, 1):
        for e, L, k0 in ((52, 1180, 9), (4, 1320, 11), (-46, 1000, 8)):
            base = V(-90, s * math.cos(math.radians(e)) * 640, math.sin(math.radians(e)) * 640)
            for row, (f, wd, off) in enumerate(((1.0, 118, 0), (0.66, 104, 34), (0.38, 92, 62))):
                for k in range(k0 - row):
                    t = k / (k0 - 1.0)
                    ang = math.radians(e + 26 - 62 * t)
                    LL = L * f * (0.55 + 0.45 * math.sin(PI * (0.18 + 0.72 * (1 - t))))
                    st = base + V(off, s * (1 - t) * 40, -t * 70 + 20)
                    en = st + V(-60 - 90 * t, s * math.cos(ang) * LL * 0.62, math.sin(ang) * LL * 0.62)
                    penna(p, st, en, wd, V(1, 0, 0.05))
            tube(p, M["oro"], [base + V(40, -s * 60, 60), base + V(70, s * 60, 90), base + V(60, s * 200, 60 + 2 * e)], 48, 16, seg=12, n=18)
            occhio(p, base + V(110, s * 20, 40), V(1, 0, 0), V(0, 0, 1), 44)
    # l'aureola sopra e il pendente sotto
    band_ring(p, M["oro"], (0, 0, 900), 330, 40, 26, seg=128)
    band_ring(p, M["luce"], (0, 0, 900), 296, 14, 10, seg=128)
    for a in giro(12):
        spike(p, M["oro"], P2(a, 345, 900), P2(a, 470, 930), 15)
    for a in giro(4, 0.5):
        tube(p, M["oro"], [P2(a, 326, 890), P2(a, 210, 800), P2(a, 90, 690)], 14, 10, seg=8)
    cyl(p, M["oro"], (0, 0, -640), (0, 0, -760), 70, 44, seg=28, bevel=0.1)
    loft(p, M["luce"], np.array([V(0, 0, -750), V(0, 0, -860), V(0, 0, -1010), V(0, 0, -1240)]), np.array([(26, 26), (72, 72), (46, 46), (3, 3)]), ref=(1, 0, 0), seg=8)
    band_ring(p, M["oro"], (0, 0, -858), 76, 18, 12, seg=40)
    return p


def O_Ring():
    p = Pezzo()
    band_ring(p, M["oro"], (0, 0, 0), 1240, 130, 34, seg=224, eyes=28, eye_fn=lambda q, c, n, u: occhio(q, c, n, u, 36))
    band_ring(p, M["marmo"], (0, 0, 0), 1218, 176, 26, seg=224)
    for s in (-1, 1):
        band_ring(p, M["oro"], (0, 0, s * 92), 1236, 18, 20, seg=224)
    band_ring(p, M["luce"], (0, 0, 0), 1206, 16, 10, seg=224)
    for k, a in enumerate(giro(56)):
        big = k % 7 == 0
        spike(p, M["oro"], P2(a + 0.056, 1262), P2(a + 0.056, 1450 if big else 1340), 26 if big else 13)
    return p


def O_Small():
    p = Pezzo()
    ball(p, M["bianco"], (0, 0, 0), 50, seg=30, ring=20)
    ball(p, M["azzurro"], (42, 0, 0), V(14, 25, 25), seg=22, ring=10)
    ball(p, M["pupilla"], (53, 0, 0), V(6, 11, 11), seg=14, ring=8)
    band_ring(p, M["oro"], (22, 0, 0), 47, 14, 9, R=rot(90, 0, 0), seg=44)
    band_ring(p, M["oro"], (0, 0, 76), 34, 6, 5, seg=44)
    for s in (-1, 1):
        for row, (n, L, w) in enumerate(((6, 150, 24), (4, 92, 20))):
            for k in range(n):
                t = k / (n - 1.0); a = math.radians(48 - 70 * t)
                penna(p, (-14 + row * 7, s * 40, 12 - 20 * t), V(-14 + row * 7 - 20 * t, s * (40 + math.cos(a) * L), 12 - 20 * t + math.sin(a) * L), w, V(1, 0, 0))
    return p


# ---------------------------------------------------------------------- FNORD
def V_Core():
    p = Pezzo()
    rng = np.random.RandomState(11)
    noise = lambda u: 1.0 + 0.035 * math.sin(u[0] * 9 + u[2] * 5) + 0.03 * math.sin(u[1] * 11 - u[2] * 7)
    ball(p, M["uovo"], (0, 0, 0), V(500, 500, 640), seg=56, ring=36)
    for k in range(70):
        u = rng.uniform(-0.9, 0.9); a = rng.uniform(0, 2 * PI); c = math.sqrt(1 - u * u)
        ball(p, M["vlux"] if k % 4 == 0 else M["uovo"], V(math.cos(a) * c * 480, math.sin(a) * c * 480, u * 615), rng.uniform(40, 96), seg=16, ring=10)
    # il guscio di chitina, aperto a spicchi: dentro si vede il verde
    for k, a0 in enumerate(np.arange(24, 336, 39)):
        for e0, e1, r in ((-74, -28, 0.94), (-34, 22, 1.0), (16, 74, 0.95)):
            j = rng.uniform(-3, 3)
            shell(p, M["chitina"] if k % 2 else M["chitina2"], (0, 0, 0), V(600, 600, 760) * r, (a0 + 3 + j, a0 + 34 + j), (e0, e1), thick=40, trim=M["osso"], trim_r=8, nu=10, nv=10, puff=36)
    # le costole d'osso che stringono tutto, con le spine
    for a in giro(9, 0.5):
        pts = [P2(a, 120, -800), P2(a, 480, -600), P2(a, 690, -250), P2(a, 715, 120), P2(a, 560, 520), P2(a, 200, 830)]
        tube(p, M["osso"], pts, 40, 24, seg=14, n=48, ridges=16, depth=0.16)
        for q in (1, 2, 3, 4):
            d = P2(a, 1) + V(0, 0, 0.35)
            spike(p, M["osso"], pts[q], pts[q] + d * (150 + 90 * rng.rand()), 26)
    # la corona di corna, che si chiude in alto
    for a in giro(8):
        tube(p, M["chitina"], [P2(a, 170, 730), P2(a, 380, 900), P2(a + 0.1, 360, 1100), P2(a + 0.25, 170, 1260)], 62, 6, seg=14, n=30, ridges=11, depth=0.16)
    ball(p, M["vlux"], (0, 0, 820), V(150, 150, 110), seg=32, ring=18)
    # la bocca davanti: zanne attorno a un occhio verde
    for r, m, x in ((250, "chitina2", 545), (200, "osso", 590)):
        band_ring(p, M[m], (x, 0, 0), r, 90, 50, R=rot(90, 0, 0), seg=64)
    ball(p, M["vlux"], (520, 0, 0), 176, seg=40, ring=24)
    ball(p, M["pupilla"], (668, 0, 0), V(40, 26, 118), seg=22, ring=14)
    for a in giro(14):
        c = V(610, math.cos(a) * 228, math.sin(a) * 228)
        tube(p, M["osso"], [c, c + V(80, -math.cos(a) * 20, -math.sin(a) * 20), c + V(130, -math.cos(a) * 92, -math.sin(a) * 92)], 26, 3, seg=10, n=12)
    for y, z, r in ((-330, 250, 66), (330, 250, 66), (-420, 90, 48), (420, 90, 48), (-240, 390, 44), (240, 390, 44)):
        c = V(math.sqrt(max(0, 1 - (y / 640.0) ** 2 - (z / 800.0) ** 2)) * 640, y, z)
        ball(p, M["chitina2"], c - V(30, 0, 0), r * 1.35, seg=18, ring=12)
        ball(p, M["vlux"], c + V(16, 0, 0), r, seg=20, ring=12)
        ball(p, M["pupilla"], c + V(16 + r * 0.82, 0, 0), V(r * 0.3, r * 0.2, r * 0.55), seg=12, ring=8)
    # le zampe ripiegate ai fianchi
    for s in (-1, 1):
        for k, (x, b) in enumerate(((300, 0.5), (90, 0.2), (-130, -0.15), (-340, -0.5))):
            q = [V(x, s * 560, -160), V(x + 220 * b, s * 960, 260), V(x + 420 * b, s * 1120, -140), V(x + 480 * b, s * 860, -760)]
            tube(p, M["chitina"], q[:2], 74, 50, seg=14, n=12, ridges=3, depth=0.12)
            tube(p, M["chitina"], q[1:3], 58, 38, seg=14, n=12, ridges=3, depth=0.12)
            tube(p, M["chitina2"], q[2:], 40, 4, seg=12, n=14)
            ball(p, M["chitina2"], q[1], 70, seg=18, ring=12); ball(p, M["chitina2"], q[2], 54, seg=18, ring=12)
            spike(p, M["osso"], q[1], q[1] + V(0, s * 60, 190), 24)
    # sotto: i filamenti e le uova appese
    for k in range(16):
        a = rng.uniform(0, 2 * PI); r = rng.uniform(40, 330); L = rng.uniform(420, 980)
        q = [P2(a, r, -640), P2(a + 0.3, r * 1.1 + 40, -640 - L * 0.4), P2(a + 0.1, r * 0.9, -640 - L * 0.75), P2(a + 0.5, r * 0.8 + 30, -640 - L)]
        tube(p, M["chitina2"] if k % 3 else M["tela"], q, 26 if k % 3 else 8, 5, seg=8, n=26, ridges=14, depth=0.2)
        if k % 2 == 0: ball(p, M["vlux"], q[3], V(34, 34, 52), seg=16, ring=12)
    return p


def V_Ring():
    p = Pezzo()
    rng = np.random.RandomState(5)
    n = 34
    pts = [P2(a, 1240 + 12 * math.sin(3 * a), 26 * math.sin(2 * a)) for a in giro(96)]
    ring_tube(p, M["chitina2"], np.array(pts), 44, seg=14)
    for a0 in (0.0, 0.35, 0.7):
        ring_tube(p, M["tela"], np.array([P2(a, 1240 + 62 * math.cos(9 * a + a0 * 6), 62 * math.sin(9 * a + a0 * 6)) for a in giro(260)]), 8, seg=6)
    # le vertebre: un anello di spina dorsale
    for k, a in enumerate(giro(n)):
        R = rot(0, math.degrees(a), 0); c = P2(a, 1240 + 12 * math.sin(3 * a), 26 * math.sin(2 * a)); o = P2(a, 1)
        ball(p, M["osso"], c, V(92, 74, 84), R=R, seg=22, ring=14, exp=2.8)
        spike(p, M["osso"], c + o * 60, c + o * (250 + 70 * (k % 2)), 34)
        for s in (-1, 1):
            tube(p, M["osso"], [c + V(0, 0, s * 60), c + o * 40 + V(0, 0, s * 150), c + o * -40 + V(0, 0, s * 230)], 28, 5, seg=10, n=12)
        if k % 3 == 0: ball(p, M["vlux"], c - o * 86, 30, seg=16, ring=12)
    return p


def V_Small():
    p = Pezzo()
    ball(p, M["uovo"], (0, 0, 0), V(52, 52, 70), seg=28, ring=20)
    ball(p, M["vlux"], (34, 0, 6), 30, seg=20, ring=12)
    ball(p, M["pupilla"], (60, 0, 6), V(8, 5, 18), seg=12, ring=8)
    for a in giro(6, 0.5):
        tube(p, M["chitina"], [P2(a, 14, 84), P2(a, 58, 44), P2(a, 66, -14), P2(a, 30, -76)], 13, 5, seg=10, n=18, ridges=6, depth=0.16)
    for a in giro(8, 0.25):
        tube(p, M["chitina2"], [P2(a, 46, -20), P2(a, 118, 34), P2(a, 140, -40), P2(a, 118, -120)], 9, 1.5, seg=8, n=16)
    spike(p, M["osso"], (0, 0, 76), (-10, 0, 150), 12)
    return p


CAT = {"MER_R": R_Core, "MER_R_A": R_Ring, "MER_R_S": R_Small, "MER_O": O_Core, "MER_O_A": O_Ring, "MER_O_S": O_Small, "MER_V": V_Core, "MER_V_A": V_Ring, "MER_V_S": V_Small}


# quanto si ingrandiscono a lavoro finito: gli anelli passano fuori dalle ali e dalle zampe, i piccoli sono alti tre metri
GRANDE = {"MER_O_A": 1.24, "MER_V_A": 1.18, "MER_R_S": 2.0, "MER_O_S": 1.8, "MER_V_S": 1.9}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    solo = os.environ.get("EYE_SOLO", "").split(",") if os.environ.get("EYE_SOLO") else None
    clear()
    objs = []
    for k, fn in CAT.items():
        if solo and k not in solo: continue
        q = fn()
        finish(q, 16, ao_dist=9.0 if k.endswith("_S") else 150.0)
        o = to_obj(q, "SM_" + k)
        if k in GRANDE: o.data.transform(Matrix.Scale(GRANDE[k], 4))
        n = decima(o, 9000 if k.endswith("_S") else (45000 if k.endswith("_A") else 90000))
        print("MODELLO %-8s %6d -> %6d triangoli" % (k, n, sum(len(f.vertices) - 2 for f in o.data.polygons)), flush=True)
        o.data.materials.append(mat_foto())
        objs.append(o)
    esporta(objs, os.path.abspath(a[0]))
    if len(a) > 1:
        rad = math.radians
        for o in objs:
            i = "ROV".index(o.name[7])
            y = -(i - 1) * 31.0
            if o.name.endswith("_A"): o.location = (0, y, 0); o.rotation_euler = (rad(12), rad(-20), 0)
            elif o.name.endswith("_S"): o.location = (9.0, y + 7.5, 6.5)
            else: o.location = (0, y, 0)
        photo(os.path.abspath(a[1]), (0, 0, 0), 8600, yaw=16, pitch=-10, size=(2000, 900), lens=44, sky=(0.16, 0.18, 0.22), samples=24)


if __name__ == "__main__":
    main()

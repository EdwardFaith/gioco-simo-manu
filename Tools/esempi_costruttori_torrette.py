# EYE IN THE SKY - (Claude delle costruzioni) ESEMPI da far scegliere a Simo: le gru dei Seguaci e le torrette delle tre fazioni.
# Uso: blender -b --factory-startup --python Tools/esempi_costruttori_torrette.py -- <gru|R|O|V> <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy

SY = (-1, 1)
FERRO = Mat((0.085, 0.082, 0.085), 0.45, 0.7, edge=(0.30, 0.29, 0.28), var=0.3)
GHISA = Mat((0.045, 0.043, 0.046), 0.6, 0.6, edge=(0.20, 0.19, 0.19), var=0.35)
RUGG = Mat((0.20, 0.075, 0.035), 0.78, 0.3, edge=(0.36, 0.19, 0.11), var=0.45)
OTT = Mat((0.30, 0.17, 0.07), 0.38, 0.8, edge=(0.55, 0.36, 0.18), var=0.3)
BRACE = Mat((0.95, 0.10, 0.02), 0.6, glow=0.6, var=0.0)
OCCHIO = Mat((1.0, 0.04, 0.02), 0.3, glow=0.9)
NERO = Mat((0.008, 0.008, 0.009), 0.5, 0.2)
MARMO = Mat((0.40, 0.395, 0.385), 0.40, 0.0, edge=(0.52, 0.51, 0.49), var=0.16)
MARMOS = Mat((0.20, 0.20, 0.205), 0.45, 0.0, edge=(0.34, 0.34, 0.34), var=0.2)
ORO = Mat((0.42, 0.28, 0.11), 0.36, 0.72, edge=(0.70, 0.50, 0.24), var=0.2)
LUCE = Mat((1.0, 0.86, 0.62), 0.4, glow=0.9, var=0.0)
CARNE = Mat((0.16, 0.030, 0.028), 0.42, 0.0, edge=(0.27, 0.075, 0.06), var=0.45)
PALLIDA = Mat((0.27, 0.165, 0.115), 0.36, 0.0, edge=(0.40, 0.27, 0.19), var=0.35)
CHIT = Mat((0.042, 0.048, 0.026), 0.28, 0.25, edge=(0.15, 0.15, 0.08), var=0.35)
CHIT2 = Mat((0.10, 0.072, 0.034), 0.34, 0.15, edge=(0.22, 0.17, 0.09), var=0.4)
OSSO = Mat((0.31, 0.26, 0.18), 0.5, 0.0, edge=(0.45, 0.39, 0.29), var=0.35)
ACIDO = Mat((0.30, 0.85, 0.10), 0.3, glow=0.8, var=0.1)


def rz(g):
    a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]])


def ry(g):
    a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])


def tornio(p, mat, prof, c=(0, 0, 0), seg=40, R=None):
    n = len(prof); vs = []
    for i in range(seg):
        a = 2 * PI * i / seg
        for r, z in prof: vs.append(V(r * math.cos(a), r * math.sin(a), z))
    vs = np.array(vs)
    if R is not None: vs = vs @ np.asarray(R).T
    F = [(i * n + k, i * n + (k + 1) % n, ((i + 1) % seg) * n + (k + 1) % n, ((i + 1) % seg) * n + k) for i in range(seg) for k in range(n)]
    return p.add(vs + V(*c), F, mat)


def trave(p, a, b, w, mat=FERRO, passo=70):
    """Un traliccio quadrato: quattro correnti e le diagonali."""
    a, b = V(*a), V(*b); d = unit(b - a); u = unit(np.cross(d, V(0, 1, 0) if abs(d[1]) < .8 else V(1, 0, 0))); v = np.cross(d, u); L = np.linalg.norm(b - a); n = max(2, int(L / passo))
    q = [u * w + v * w, u * w - v * w, -u * w - v * w, -u * w + v * w]
    for k in range(4):
        cyl(p, mat, a + q[k], b + q[k], w * .2, seg=8)
        for i in range(n):
            s, e = a + (b - a) * i / n, a + (b - a) * (i + 1) / n; k2 = (k + 1) % 4
            cyl(p, RUGG, s + q[k if i % 2 else k2], e + q[k2 if i % 2 else k], w * .12, seg=6); cyl(p, mat, s + q[k], s + q[k2], w * .12, seg=6)


def arto(p, pts, r, mat=FERRO, g=RUGG):
    """Una zampa di ferro: segmenti squadrati, snodi tondi con la borchia, un pistone di fianco."""
    pts = [V(*q) for q in pts]
    for i in range(len(pts) - 1):
        a, b = pts[i], pts[i + 1]; k = 1 - .18 * i
        loft(p, mat if i % 2 == 0 else g, [a, a + (b - a) * .15, a + (b - a) * .8, b], [(r * .8 * k, r * .7 * k), (r * 1.1 * k, r * k), (r * .85 * k, r * .8 * k), (r * .6 * k, r * .6 * k)], (0, 1, 0), 10, exp=4)
        o = V(0, r * 1.25 * k, 0); m = a + (b - a) * .5
        cyl(p, GHISA, a + o, m + o, r * .38, seg=10); cyl(p, OTT, m + o, b * .9 + a * .1 + o, r * .22, seg=10)
    for q in pts[:-1]:
        cyl(p, GHISA, q - V(0, r * 1.5, 0), q + V(0, r * 1.5, 0), r * 1.15, seg=18); cyl(p, OTT, q - V(0, r * 1.62, 0), q + V(0, r * 1.62, 0), r * .5, seg=12)


def occhio(p, c, r, R=None, mat=OCCHIO, bordo=OTT):
    R = np.eye(3) if R is None else R; d = R @ V(1, 0, 0); c = V(*c)
    cyl(p, bordo, c - d * r * .5, c + d * r * .35, r * 1.35, r * 1.2, seg=24); cyl(p, NERO, c, c + d * r * .42, r * 1.02, seg=24); ball(p, mat, c + d * r * .35, r * .72, seg=18, ring=12)


def piede(p, c, r): cyl(p, GHISA, V(*c), V(*c) + V(0, 0, r * .5), r, r * .75, seg=12)


def caldaia(p, a, b, r, mat=RUGG, n=4):
    a, b = V(*a), V(*b); cyl(p, mat, a, b, r, seg=36, bevel=.2)
    for i in range(n):
        c = a + (b - a) * (.12 + .76 * i / max(1, n - 1)); d = unit(b - a); cyl(p, FERRO, c - d * r * .07, c + d * r * .07, r * 1.05, seg=36, bevel=.02)


def pannello(p, c, sy, sz):
    """Un pezzo di muro pronto, con due finestre rosse."""
    box(p, RUGG, c, (26, sy, sz), bev=.1); c = V(*c)
    for s in SY:
        box(p, FERRO, c + V(0, s * sy * .24, 0), (34, sy * .3, sz * .5), bev=.1); box(p, BRACE, c + V(2, s * sy * .24, 0), (36, sy * .2, sz * .36), bev=.05)
        for z in SY: ball(p, OTT, c + V(14, s * sy * .44, z * sz * .42), 5, seg=8, ring=6)


def catena(p, a, b, r=5):
    a, b = V(*a), V(*b); n = int(np.linalg.norm(b - a) / (r * 3.2))
    for i in range(n):
        c = a + (b - a) * (i + .5) / n; ball(p, GHISA, c, (r * (1.1 if i % 2 else .45), r * (.45 if i % 2 else 1.1), r * 2.1), seg=8, ring=6)


def omino(p, c, saldo=True):
    """Un robot operaio, alto 180: la misura."""
    q = Pezzo()
    for s in SY:
        cyl(q, FERRO, (0, s * 11, 0), (0, s * 11, 85), 7, 9, seg=10); box(q, GHISA, (6, s * 11, 5), (30, 14, 10)); cyl(q, FERRO, (0, s * 27, 138), (30, s * 20, 108), 6, seg=8)
    box(q, RUGG, (0, 0, 115), (28, 44, 58), bev=.2); box(q, FERRO, (2, 0, 164), (26, 24, 26), bev=.2); box(q, OCCHIO, (15, 0, 166), (3, 16, 5))
    if saldo: cyl(q, OTT, (30, 20, 108), (52, 12, 104), 4, seg=8); ball(q, BRACE, (55, 11, 103), 5, seg=8, ring=6)
    p.join(q, t=V(*c))


# ------------------------------------------------------------ LE GRU
def gru_ragno():
    p = Pezzo()
    for sx in SY:
        for s in SY:
            arto(p, [(sx * 95, s * 75, 300), (sx * 215, s * 190, 400), (sx * 285, s * 265, 175), (sx * 300, s * 285, 12)], 26); piede(p, (sx * 300, s * 285, 0), 40)
    box(p, GHISA, (0, 0, 300), (300, 210, 90), bev=.25); box(p, FERRO, (0, 0, 352), (250, 170, 30), bev=.2)
    for s in SY: box(p, RUGG, (0, s * 108, 300), (220, 14, 60), bev=.2)
    occhio(p, (152, 0, 305), 34); [occhio(p, (150, s * 66, 315), 13) for s in SY]
    caldaia(p, (-125, 0, 430), (-125, 0, 350), 66, n=2); caldaia(p, (-125, -50, 420), (-125, -50, 610), 17, GHISA, 3); caldaia(p, (-125, 45, 420), (-125, 45, 560), 13, GHISA, 3)
    cyl(p, OTT, (20, 0, 360), (20, 0, 392), 80, seg=36); [cyl(p, FERRO, (20 + 84 * math.cos(a), 84 * math.sin(a), 362), (20 + 84 * math.cos(a), 84 * math.sin(a), 388), 11, seg=6) for a in np.arange(16) * PI / 8]
    trave(p, (20, 0, 395), (150, 0, 830), 26); trave(p, (150, 0, 830), (520, 0, 770), 20)
    cyl(p, GHISA, (150, -45, 830), (150, 45, 830), 42, seg=24); cyl(p, OTT, (-40, 0, 420), (110, 0, 690), 13, seg=12); cyl(p, OTT, (150, 0, 875), (150, 0, 920), 12, seg=10); catena(p, (150, 0, 915), (505, 0, 795), 5)
    cyl(p, FERRO, (505, -28, 760), (505, 28, 760), 30, seg=20); catena(p, (505, 0, 735), (505, 0, 520)); [catena(p, (505, 0, 520), (505, s * 95, 445), 4) for s in SY]; pannello(p, (505, 0, 370), 220, 150)
    omino(p, (360, 175, 0)); return p


def gru_gigante():
    p = Pezzo()
    for s in SY:
        arto(p, [(0, s * 80, 330), (70, s * 120, 180), (-10, s * 135, 30)], 44); box(p, GHISA, (30, s * 135, 20), (170, 90, 40), bev=.25); [box(p, RUGG, (105, s * 135 + k * 28, 16), (50, 22, 28), bev=.3) for k in (-1, 0, 1)]
    box(p, FERRO, (0, 0, 350), (130, 200, 80), bev=.3)
    loft(p, FERRO, [(0, 0, 380), (15, 0, 460), (55, 0, 560), (95, 0, 640)], [(75, 85), (115, 125), (125, 165), (80, 130)], (1, 0, 0), 24, exp=3.2)
    caldaia(p, (-110, 0, 390), (-70, 0, 700), 112, n=5); ball(p, RUGG, (-68, 0, 705), (112, 112, 45), seg=36, ring=10)
    for s in SY: caldaia(p, (-85, s * 50, 720), (-75, s * 62, 880 - 40 * s), 20, GHISA, 3)
    box(p, NERO, (138, 0, 500), (50, 150, 90), bev=.2); [box(p, BRACE, (160, 0, 470 + 26 * k), (14, 130, 10)) for k in range(3)]; [box(p, GHISA, (167, -50 + 25 * k, 497), (10, 9, 92)) for k in range(5)]
    box(p, GHISA, (185, 0, 680), (115, 110, 85), bev=.28); box(p, RUGG, (195, 0, 632), (110, 95, 26), bev=.3, taper=.8); occhio(p, (243, 0, 690), 26); [box(p, FERRO, (190, s * 62, 700), (70, 16, 40), bev=.3) for s in SY]
    for s in SY: ball(p, RUGG, (70, s * 185, 610), (72, 60, 66), seg=24, ring=14); band_ring(p, OTT, (70, s * 185, 585), 66, 16, 9, seg=36)
    arto(p, [(80, 205, 590), (190, 235, 430), (330, 130, 350)], 34); arto(p, [(80, -205, 590), (190, -235, 430), (330, -130, 350)], 34)
    for s in SY:
        for k in (-1, 0, 1): loft(p, GHISA, [(325, s * 130, 350), (375, s * 120 + k * 26, 330), (385, s * 105 + k * 26, 385)], [(15, 15), (13, 13), (5, 5)], (0, 1, 0), 8, exp=4)
    pannello(p, (395, 0, 420), 330, 130); omino(p, (330, 270, 0)); return p


def gru_ponte():
    p = Pezzo()
    for sx in SY:
        for s in SY:
            arto(p, [(sx * 130, s * 330, 790), (sx * 230, s * 385, 450), (sx * 165, s * 370, 30)], 34); box(p, GHISA, (sx * 165, s * 370, 18), (150, 90, 36), bev=.3)
        trave(p, (sx * 105, -350, 815), (sx * 105, 350, 815), 38, passo=80)
    for y in (-330, -110, 110, 330): box(p, FERRO, (0, y, 815), (230, 26, 60), bev=.2)
    for s in SY: box(p, GHISA, (0, s * 355, 820), (330, 75, 120), bev=.2); caldaia(p, (-120, s * 355, 905), (120, s * 355, 905), 42, n=4); caldaia(p, (-80, s * 355, 930), (-80, s * 355, 1090), 17, GHISA, 3); occhio(p, (168, s * 355, 820), 20)
    box(p, RUGG, (0, 0, 860), (270, 170, 90), bev=.2); box(p, FERRO, (20, 0, 930), (170, 130, 60), bev=.25); occhio(p, (138, 0, 868), 38)
    for s in SY: cyl(p, GHISA, (-60, s * 60, 775), (60, s * 60, 775), 26, seg=20); catena(p, (0, s * 60, 750), (0, s * 60, 560), 6); catena(p, (0, s * 60, 560), (0, s * 115, 500), 5)
    pannello(p, (0, 0, 420), 290, 160)
    box(p, FERRO, (0, 0, 60), (230, 380, 120), bev=.06); box(p, RUGG, (0, -95, 160), (225, 185, 90), bev=.08); box(p, RUGG, (0, 140, 140), (225, 90, 50), bev=.08); [box(p, BRACE, (112, y, 65), (10, 46, 40)) for y in (-120, 0, 120)]
    [cyl(p, OTT, (60 * k, 40, 118), (60 * k, 40, 215), 5, seg=6) for k in (-1, 0, 1)]; omino(p, (200, 215, 0)); omino(p, (190, -230, 0)); return p


# ------------------------------------------------------------ LE TORRETTE: dentro 190 di raggio, bocca a 480
def base_r(p):
    cyl(p, GHISA, (0, 0, 0), (0, 0, 34), 185, 172, seg=48, bevel=.05)
    for i in range(12): a = i * PI / 6; box(p, RUGG, (168 * math.cos(a), 168 * math.sin(a), 28), (46, 36, 42), R=rz(i * 30), bev=.2)
    cyl(p, FERRO, (0, 0, 34), (0, 0, 95), 105, 85, seg=36); cyl(p, OTT, (0, 0, 60), (0, 0, 72), 108, seg=36, bevel=.03)


def canna(p, a, b, r, n=6, mat=GHISA):
    a, b = V(*a), V(*b); cyl(p, mat, a, b, r, r * .85, seg=24)
    for i in range(n): c = a + (b - a) * (.2 + .7 * i / max(1, n - 1)); d = unit(b - a); cyl(p, FERRO, c - d * r * .2, c + d * r * .2, r * 1.35, seg=24)
    d = unit(b - a); cyl(p, OTT, b - d * r * .5, b + d * r * .5, r * 1.4, r * 1.25, seg=24); cyl(p, BRACE, b + d * r * .1, b + d * r * .54, r * .72, seg=20)


def r_mitraglia():
    p = Pezzo(); base_r(p)
    for s in SY: loft(p, FERRO, [(0, s * 95, 80), (0, s * 112, 190), (0, s * 100, 300)], [(55, 16), (46, 16), (40, 14)], (1, 0, 0), 12, exp=4); cyl(p, OTT, (0, s * 80, 285), (0, s * 126, 285), 36, seg=24)
    ball(p, GHISA, (0, 0, 285), (105, 84, 95), seg=36, ring=20); [band_ring(p, RUGG, (0, 0, 285 + z), r, 14, 7, seg=48) for z, r in ((-45, 82), (50, 80))]; occhio(p, (92, 0, 300), 40)
    for s in SY:
        c = V(40, s * 165, 300); cyl(p, FERRO, c - V(90, 0, 0), c + V(60, 0, 0), 48, seg=30); cyl(p, OTT, c + V(56, 0, 0), c + V(76, 0, 0), 52, seg=30)
        for i in range(6): a = i * PI / 3; o = V(0, 27 * math.cos(a), 27 * math.sin(a)); cyl(p, GHISA, c + o + V(60, 0, 0), c + o + V(430, 0, 0), 10, seg=12); cyl(p, BRACE, c + o + V(425, 0, 0), c + o + V(433, 0, 0), 6, seg=8)
        [cyl(p, FERRO, c + V(x, 0, 0), c + V(x + 14, 0, 0), 43, seg=30) for x in (180, 300, 400)]; tube(p, RUGG, [(-40, s * 165, 330), (-90, s * 130, 400), (-60, s * 40, 385)], 13, seg=10, ridges=14)
    for s in SY: caldaia(p, (-60, s * 35, 360), (-75, s * 45, 470), 15, GHISA, 3)
    return p


def r_mortaio():
    p = Pezzo(); base_r(p)
    for s in SY: loft(p, RUGG, [(-30, s * 100, 80), (-20, s * 105, 200), (0, s * 92, 290)], [(80, 16), (65, 16), (44, 14)], (1, 0, 0), 12, exp=4); cyl(p, OTT, (0, s * 70, 270), (0, s * 122, 270), 44, seg=28); [ball(p, FERRO, (32 * math.cos(a), s * 124, 270 + 32 * math.sin(a)), 6, seg=8, ring=6) for a in np.arange(8) * PI / 4]
    R = ry(-32); f = lambda x, y=0, z=0: R @ V(x, y, z) + V(0, 0, 270)
    caldaia(p, f(-170), f(70), 88, RUGG, 4); ball(p, GHISA, f(-172), 82, seg=30, ring=16); canna(p, f(60), f(400), 58, 4); [tube(p, OTT, [f(-120, s * 60, 70), f(20, s * 66, 96), f(200, s * 40, 72)], 9, seg=8) for s in SY]
    for i in range(10): a = i * PI / 5; loft(p, GHISA, [f(400, 74 * math.cos(a), 74 * math.sin(a)), f(450, 92 * math.cos(a), 92 * math.sin(a)), f(490, 78 * math.cos(a), 78 * math.sin(a))], [(12, 12), (10, 10), (1.5, 1.5)], (0, 1, 0), 8)
    box(p, BRACE, (-115, 0, 130), (90, 90, 60), bev=.2); [box(p, GHISA, (-115, 0, 108 + 16 * k), (110, 104, 6)) for k in range(4)]; caldaia(p, (-150, 0, 290), (-165, 0, 480), 19, GHISA, 3); occhio(p, (70, 105, 330), 20); return p


def r_testa():
    p = Pezzo(); base_r(p); cyl(p, GHISA, (0, 0, 90), (0, 0, 190), 50, seg=24); [tube(p, RUGG, [(70 * math.cos(a), 70 * math.sin(a), 85), (82 * math.cos(a), 82 * math.sin(a), 145), (60 * math.cos(a), 60 * math.sin(a), 205)], 12, seg=8, ridges=10) for a in np.arange(7) * 2 * PI / 7]
    loft(p, FERRO, [(-135, 0, 330), (-90, 0, 340), (20, 0, 340), (105, 0, 320), (135, 0, 310)], [(70, 85), (115, 125), (125, 130), (85, 108), (55, 80)], (0, 0, 1), 28, exp=3)
    box(p, RUGG, (112, 0, 385), (90, 235, 30), R=ry(14), bev=.3); [occhio(p, (128, s * 58, 345), 25) for s in SY]; box(p, GHISA, (25, 0, 210), (230, 190, 42), bev=.3, taper=.85)
    for i in range(7):
        for z, h in ((258, -26), (238, 24)): loft(p, OTT, [(138 - abs(i - 3) * 6, (i - 3) * 27, z), (141 - abs(i - 3) * 6, (i - 3) * 27, z + h)], [(11, 11), (2, 2)], (0, 1, 0), 6)
    box(p, NERO, (95, 0, 248), (70, 170, 48), bev=.2); canna(p, (90, 0, 248), (470, 0, 262), 27, 5)
    for s in SY:
        box(p, GHISA, (-20, s * 162, 380), (150, 58, 92), R=ry(-12), bev=.15)
        for a in SY:
            for b in SY: q = ry(-12) @ V(76, 0, 0) + V(-20, s * 162 + a * 14, 380 + b * 21); cyl(p, OTT, q - V(8, 0, 0), q + V(6, 0, 1), 12, seg=14); loft(p, BRACE, [q, q + V(26, 0, 6)], [(9, 9), (1, 1)], (0, 1, 0), 12)
    for k in range(5): loft(p, RUGG, [(-90 + 40 * k, 0, 445), (-105 + 40 * k, 0, 505 - 8 * abs(k - 2))], [(20, 7), (3, 2)], (1, 0, 0), 8, exp=4)
    return p


def base_o(p):
    tornio(p, MARMO, [(0.5, 0), (180, 0), (180, 22), (160, 30), (160, 48), (128, 62), (112, 100), (0.5, 100)], seg=8); tornio(p, ORO, [(120, 50), (166, 50), (166, 62), (120, 62)], seg=8); cyl(p, ORO, (0, 0, 100), (0, 0, 116), 100, seg=40)


def ala(p, c, s, L, alza=35, n=9, mat=MARMO):
    """Un'ala di marmo: tre file di penne con il nervo d'oro."""
    c = V(*c); a0 = math.radians(alza)
    for fila, (k, w, m) in enumerate(((1.0, 1.0, mat), (.62, .9, MARMOS), (.34, .8, mat))):
        for i in range(n):
            t = i / (n - 1); a = a0 + math.radians(38) - math.radians(105) * t; l = L * k * (1 - .42 * t ** 1.3); r = c + V(-6 - 7 * fila * -1, s * L * .30 * (1 - t), L * .16 * (1 - t)); d = V(-.22, s * math.cos(a), math.sin(a)); d = unit(d); f = unit(np.cross(d, V(1, 0, 0)))
            loft(p, m, [r, r + d * l * .3, r + d * l * .8, r + d * l], [(L * .045 * w, 4), (L * .062 * w, 4), (L * .05 * w, 3), (2, 1)], tuple(f), 10); cyl(p, ORO, r + V(5, 0, 0), r + d * l * .85 + V(4, 0, 0), 1.8, .8, seg=6)
    ball(p, mat, c + V(0, s * L * .15, L * .09), (L * .07, L * .20, L * .1), seg=16, ring=10)


def aureola(p, c, r, R=None, w=6):
    band_ring(p, ORO, c, r, w * 1.6, w, R=R, seg=60); band_ring(p, LUCE, c, r - w * .8, w * .8, w * .5, R=R, seg=60)


def o_arciere():
    p = Pezzo(); base_o(p)
    loft(p, MARMO, [(0, 0, 112), (0, 0, 180), (5, 0, 260), (8, 0, 315), (5, 0, 372), (0, 0, 398)], [(84, 92), (70, 78), (44, 52), (50, 66), (42, 72), (16, 20)], (1, 0, 0), 40, disp=lambda t, th: 1 + (.07 * np.cos(th * 13) * max(0, 1 - t * 1.9)))
    band_ring(p, ORO, (5, 0, 268), 50, 14, 6, seg=40); cyl(p, MARMO, (0, 0, 392), (4, 0, 420), 15, seg=16); ball(p, MARMO, (8, 0, 442), (27, 22, 31), seg=24, ring=16); ball(p, MARMOS, (-6, 0, 454), (28, 26, 28), seg=20, ring=12)
    [ball(p, LUCE, (33, s * 9, 445), (3, 5, 2.5), seg=8, ring=6) for s in SY]; aureola(p, (-20, 0, 470), 58, R=ry(78)); [ala(p, (-38, s * 26, 330), s, 300, 42) for s in SY]
    for s in SY: ball(p, ORO, (5, s * 70, 362), (30, 26, 26), seg=18, ring=10)
    loft(p, MARMO, [(5, 74, 360), (70, 98, 325), (175, 44, 338)], [(19, 19), (18, 18), (12, 12)], (0, 0, 1), 14); loft(p, MARMO, [(5, -74, 360), (10, -128, 330), (75, -40, 336)], [(19, 19), (18, 18), (12, 12)], (0, 0, 1), 14)
    cyl(p, ORO, (30, 0, 340), (300, 0, 340), 15, 11, seg=16); P = spline([(120, 215, 340), (215, 185, 340), (262, 95, 340), (270, 0, 340), (262, -95, 340), (215, -185, 340), (120, -215, 340)], 60); loft(p, ORO, P, [(9 + 9 * math.sin(PI * i / 59), 6 + 6 * math.sin(PI * i / 59)) for i in range(60)], (0, 0, 1), 12)
    [cyl(p, LUCE, (120, s * 215, 340), (70, 0, 340), 1.8, seg=6) for s in SY]; cyl(p, LUCE, (60, 0, 358), (430, 0, 358), 5, seg=10); loft(p, LUCE, [(425, 0, 358), (440, 0, 358), (490, 0, 358)], [(5, 5), (17, 6), (1, 1)], (0, 1, 0), 10); return p


def o_organo():
    p = Pezzo(); base_o(p); [loft(p, MARMO, [(-20, s * 90, 105), (-10, s * 118, 200), (0, s * 128, 285)], [(50, 18), (36, 17), (28, 15)], (1, 0, 0), 14, exp=3) for s in SY]; [cyl(p, ORO, (0, s * 105, 285), (0, s * 150, 285), 34, seg=28) for s in SY]
    R = ry(-24); f = lambda x, y=0, z=0: R @ V(x, y, z) + V(0, 0, 285); box(p, MARMO, f(-20), (170, 205, 130), R=R, bev=.15); box(p, ORO, f(66), (16, 215, 140), R=R, bev=.2)
    for fila in range(3):
        for i in range(7):
            y = (i - 3) * 28; l = (400 - abs(i - 3) * 48) * (1 - .10 * fila); z = -42 + fila * 42; m = ORO; cyl(p, m, f(60, y, z), f(l, y, z), 11.5, seg=16); cyl(p, ORO, f(l - 16, y, z), f(l + 2, y, z), 14, seg=16); cyl(p, LUCE, f(l, y, z), f(l + 4, y, z), 9.5, seg=12); box(p, NERO, f(100, y, z + 9), (22, 9, 8), R=R)
    ball(p, MARMO, f(-20, 0, 98), (42, 36, 44), seg=24, ring=14); occhio(p, f(18, 0, 104), 16, R=R, mat=LUCE, bordo=ORO); aureola(p, f(-40, 0, 150), 72, R=ry(62)); [ala(p, f(-60, s * 96, 30), s, 190, 48, 7) for s in SY]; return p


def o_ruota():
    p = Pezzo(); base_o(p); tornio(p, ORO, [(0.5, 112), (62, 112), (46, 132), (30, 160), (52, 186), (40, 190), (0.5, 170)], seg=32); ball(p, LUCE, (0, 0, 196), (22, 22, 12), seg=16, ring=8)
    C = V(0, 0, 360); ball(p, MARMO, C, 82, seg=44, ring=28); occhio(p, C + V(70, 0, 0), 38, mat=LUCE, bordo=ORO); [band_ring(p, ORO, C, 84, 9, 5, R=q, seg=60) for q in (np.eye(3), rot(90, 0, 0))]
    for r, q in ((128, rot(0, 0, 90) @ ry(12)), (152, ry(72)), (176, ry(-58))):
        aureola(p, C, r, R=q, w=10)
        for i in range(8): a = i * PI / 4; o = C + q @ V((r + 8) * math.cos(a), (r + 8) * math.sin(a), 0); ball(p, MARMO, o, 14, seg=14, ring=10); ball(p, NERO, o + unit(o - C) * 9, 7, seg=10, ring=8); ball(p, LUCE, o + unit(o - C) * 13, 4, seg=8, ring=6)
    [ala(p, C + V(-40, s * 60, 10), s, 255, 40) for s in SY]
    for i in range(5): a = -PI / 2 + (i - 2) * .62; o = V(0, 44 * math.cos(a), 44 * math.sin(a)) if i != 2 else V(0, 0, -50); loft(p, ORO, [C + o * 1.0 + V(75, 0, 0), C + o * .9 + V(170, 0, 0), C + o * .55 + V(330 + 60 * (i == 2), 0, 0)], [(10, 10), (13, 7), (1.5, 1.5)], (0, 0, 1), 10)
    return p


def base_v(p):
    loft(p, CARNE, [(0, 0, 0), (0, 0, 25), (0, 0, 60), (0, 0, 100)], [185, 165, 118, 92], (1, 0, 0), 48, disp=lambda t, th: 1 + .09 * np.cos(th * 9) * (1 - t))
    for i in range(9): a = i * 2 * PI / 9 + .2; tube(p, CHIT2, [(95 * math.cos(a), 95 * math.sin(a), 92), (135 * math.cos(a), 135 * math.sin(a), 58), (182 * math.cos(a + .12), 182 * math.sin(a + .12), 8)], 15, 6, seg=8)


def zampa(p, pts, r, m=CHIT):
    pts = [V(*q) for q in pts]
    for i in range(len(pts) - 1): a, b = pts[i], pts[i + 1]; k = 1 - .2 * i; ultimo = i == len(pts) - 2; loft(p, m if i % 2 == 0 else CHIT2, [a, a + (b - a) * .3, a + (b - a) * .8, b], [r * .7 * k, r * 1.15 * k, r * .75 * k, 2 if ultimo else r * .55 * k], (0, 1, 0), 14); ball(p, CARNE, a, r * .85 * k, seg=14, ring=8)


def v_scorpione():
    p = Pezzo(); base_v(p); n = 40; P = spline([(-120, 0, 165), (-20, 0, 180), (90, 0, 175), (150, 0, 165)], n); t = np.linspace(0, 1, n); loft(p, CARNE, P, [(56 * math.sin(PI * (.12 + .8 * q)) ** .6, 86 * math.sin(PI * (.12 + .8 * q)) ** .6) for q in t], (0, 0, 1), 28)
    for i in range(6): x = -105 + i * 42; loft(p, CHIT, [(x - 26, 0, 188), (x, 0, 194), (x + 30, 0, 186)], [(40, 84), (50, 96 - 5 * abs(i - 3)), (42, 84)], (0, 0, 1), 26)
    for s in SY:
        for k in range(3): zampa(p, [(-60 + 60 * k, s * 70, 165), (-80 + 72 * k, s * 130, 235), (-95 + 85 * k, s * 165, 60)], 15)
        zampa(p, [(125, s * 60, 170), (215, s * 130, 215), (270, s * 105, 190)], 22); c = V(290, s * 100, 188); ball(p, CHIT, c, (52, 34, 28), seg=24, ring=14)
        for q in SY: loft(p, CHIT if q > 0 else CHIT2, [c + V(30, q * 20, 0), c + V(80, q * 36, 2), c + V(138, q * 8, 4)], [(16, 16), (13, 12), (1.5, 1.5)], (0, 0, 1), 12)
        [ball(p, ACIDO, (158 - 9 * k, s * (18 + 15 * k), 192 + 5 * k), 7, seg=10, ring=8) for k in range(3)]; loft(p, OSSO, [(165, s * 20, 160), (195, s * 24, 146), (208, s * 8, 128)], [8, 7, 1], (0, 1, 0), 10)
    P = spline([(-110, 0, 175), (-185, 0, 260), (-190, 0, 380), (-110, 0, 480), (10, 0, 510), (110, 0, 470)], 9)
    for i in range(8): r = 44 - 2.6 * i; a, b = P[i], P[i + 1]; loft(p, CHIT, [a, a + (b - a) * .35, a + (b - a) * .85, b], [r * .6, r, r * .95, r * .6], (0, 1, 0), 20); loft(p, OSSO, [a + (b - a) * .5 + unit(np.cross(b - a, V(0, 1, 0))) * -r * .8, a + (b - a) * .5 + unit(np.cross(b - a, V(0, 1, 0))) * -(r + 26)], [8, 1], (0, 1, 0), 8)
    ball(p, RESINA_, (150, 0, 445), (62, 46, 48), R=ry(28), seg=30, ring=18); ball(p, ACIDO, (165, 0, 430), (45, 48.5, 28), R=ry(28), seg=24, ring=12); loft(p, OSSO, [(195, 0, 418), (250, 0, 372), (320, 0, 352)], [21, 14, 2], (0, 1, 0), 16); return p


RESINA_ = Mat((0.24, 0.12, 0.028), 0.16, 0.0, edge=(0.38, 0.22, 0.07), var=0.35)


def v_fiore():
    p = Pezzo(); base_v(p); P = spline([(0, 0, 90), (-60, 0, 190), (-40, 0, 300), (60, 0, 350)], 40); loft(p, CARNE, P, [58 - 16 * i / 39 + 5 * math.sin(i * 1.3) for i in range(40)], (0, 1, 0), 24)
    [tube(p, CHIT2, [(75 * math.cos(a), 75 * math.sin(a), 95), (-55 + 58 * math.cos(a + .5), 55 * math.sin(a + .5), 200), (10, 48 * math.sin(a + 1.0), 320 + 30 * math.cos(a + 1))], 10, 5, seg=8) for a in np.arange(5) * 2 * PI / 5]
    R = ry(-14); O = V(80, 0, 358); f = lambda x, y=0, z=0: R @ V(x, y, z) + O; ball(p, CARNE, f(0), (75, 92, 92), R=R, seg=32, ring=18)
    for i in range(7):
        a = i * 2 * PI / 7 + PI / 14 * 7; u = V(0, math.cos(a), math.sin(a)); tg = V(0, -math.sin(a), math.cos(a)); g = lambda x, r, w=0: f(*(V(x, 0, 0) + u * r + tg * w))
        loft(p, CHIT, [g(10, 78), g(90, 128), g(170, 172), g(235, 196), g(275, 192)], [(26, 9), (52, 10), (48, 9), (26, 7), (2, 2)], tuple(R @ tg), 16); loft(p, CARNE, [g(20, 68), g(90, 116), g(170, 160), g(225, 184)], [(20, 6), (42, 6), (38, 6), (14, 4)], tuple(R @ tg), 14)
        for k in range(5):
            for s in SY: x = 90 + 34 * k; r = np.interp(x, [90, 170, 235, 275], [128, 172, 196, 192]); w = np.interp(x, [90, 170, 235], [50, 46, 25]); loft(p, OSSO, [g(x, r, s * w), g(x + 14, r - 30, s * w * .82)], [6.5, .8], (1, 0, 0), 8)
    loft(p, PALLIDA, [f(40), f(120), f(230), f(330), f(362)], [44, 34, 27, 33, 25], (0, 1, 0), 24, disp=lambda t, th: 1 + .07 * math.sin(t * 40)); cyl(p, ACIDO, f(355), f(368), 20, seg=20); [ball(p, ACIDO, f(62, 60 * math.cos(a), 60 * math.sin(a)), 17, seg=14, ring=10) for a in np.arange(6) * PI / 3]; return p


def v_alveare():
    p = Pezzo(); base_v(p); [zampa(p, [(60 * math.cos(a), 60 * math.sin(a), 150), (150 * math.cos(a), 150 * math.sin(a), 265), (172 * math.cos(a), 172 * math.sin(a), 35)], 19) for a in np.arange(6) * PI / 3 + PI / 6]
    ball(p, PALLIDA, (-45, 0, 300), (150, 125, 125), seg=48, ring=30, disp=lambda u: 1 + .035 * math.sin(u[0] * 16)); [loft(p, CHIT, [(-150 + 55 * i - 22, 0, 325), (-150 + 55 * i, 0, 335), (-150 + 55 * i + 30, 0, 322)], [(92 - 14 * abs(i - 2), 100 - 16 * abs(i - 2)), (104 - 14 * abs(i - 2), 112 - 16 * abs(i - 2)), (90 - 14 * abs(i - 2), 100 - 16 * abs(i - 2))], (0, 0, 1), 28) for i in range(5)]
    rng = np.random.RandomState(4)
    for i in range(16): a = rng.uniform(.15 * PI, .85 * PI) * (1 if i % 2 else -1); x = rng.uniform(-.75, .35); u = V(x, math.sqrt(1 - x * x) * math.sin(a), -abs(math.sqrt(1 - x * x) * math.cos(a)) * .7); c = V(-45, 0, 300) + u * V(148, 123, 123); ball(p, CARNE, c, 21, seg=14, ring=8); ball(p, ACIDO, c + u * 12, 13, seg=12, ring=8)
    ball(p, CARNE, (90, 0, 300), (62, 88, 80), seg=28, ring=16)
    for y, z in ((-52, 278), (52, 278), (0, 345)):
        loft(p, CHIT2, [(95, y, z), (160, y * 1.1, z), (250, y * 1.15, z + 6), (330, y * 1.2, z + 10)], [38, 33, 25, 30], (0, 1, 0), 22, disp=lambda t, th: 1 + .06 * math.sin(t * 36)); cyl(p, CARNE, (326, y * 1.2, z + 10), (334, y * 1.2, z + 10), 23, seg=18); loft(p, OSSO, [(325, y * 1.2, z + 10), (400, y * 1.2, z + 14), (480, y * 1.2, z + 18)], [14, 10, 1], (0, 1, 0), 14); [ball(p, ACIDO, (185, y * 1.1 + 31 * math.cos(q), z + 31 * math.sin(q)), 7, seg=8, ring=6) for q in (.8, 1.57, 2.3)]
    return p


G = {"gru": ([gru_ragno, gru_gigante, gru_ponte], 1150, 470, 5300, 6), "R": ([r_mitraglia, r_mortaio, r_testa], 660, 270, 3050, 8), "O": ([o_arciere, o_organo, o_ruota], 660, 300, 3050, 5), "V": ([v_scorpione, v_fiore, v_alveare], 660, 270, 3050, 8)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); fs, passo, zc, dist, pit = G[a[0]]; mat = preview_material(); obs = []
    for i, f in enumerate(fs):
        q = f(); P = np.vstack(q.v); print("MISURE", f.__name__, len(q.f), P.min(0).round(), P.max(0).round())
        p = Pezzo(); p.join(q, R=rz(-34), t=V(0, (1 - i) * passo, 0)); finish(p, ao_rays=10, ao_dist=80.0, salto=3); o = IB.to_obj(p, f.__name__); o.data.materials.clear(); o.data.materials.append(mat); obs.append(o)
        c = bpy.data.curves.new("T%d" % i, 'FONT'); c.body = "ABC"[i]; c.size = passo * .0016; c.extrude = .02; c.align_x = 'CENTER'; t = bpy.data.objects.new("T%d" % i, c); bpy.context.scene.collection.objects.link(t); t.location = (passo * .0047, (i - 1) * passo * .01, .02); t.rotation_euler = (math.radians(60), 0, math.radians(90))
        m = bpy.data.materials.new("L%d" % i); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (.8, .8, .8, 1); b.inputs["Emission"].default_value = (.8, .8, .8, 1); b.inputs["Emission Strength"].default_value = .8; c.materials.append(m)
    bpy.ops.mesh.primitive_plane_add(size=400); m = bpy.data.materials.new("Terra"); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (.035, .037, .042, 1); b.inputs["Roughness"].default_value = .45; bpy.context.object.data.materials.append(m)
    photo(os.path.join(a[1], "esempi_%s.png" % a[0]), (0, 0, zc), dist, 0, pit, (1920, 800), 50, sky=(.016, .018, .023))


main()

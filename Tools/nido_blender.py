# EYE IN THE SKY - (Claude delle costruzioni) IL NIDO DEI FNORD (Terra/EyeFactionNest.*): la regina madre e le uova.
# Misure in cm, davanti = +X. Ogni pezzo ha l'origine nel suo snodo (EyeBaseHeart li muove).
#   SM_CS_V_Regina_Ventre / _Torace / _Testa / _Mand / _Braccio / _Lama    la regina: alta 740 con la corona, nel gioco si scala con la caserma
#   SM_CS_V_Uovo_Base / _Petalo (quattro uguali, a 90 gradi) / _Nato        l'uovo che si apre e chi ne esce
# Uso: blender -b --factory-startup --python Tools/nido_blender.py -- foto|fbx <cartella> [pezzo]
import sys, os, math, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
from scolpito import scolpisci, rum, cresta

SY = (-1, 1)
CARNE = Mat((0.115, 0.022, 0.020), 0.42, 0.0, edge=(0.20, 0.055, 0.045), var=0.45)
PALLIDA = Mat((0.27, 0.165, 0.115), 0.36, 0.0, edge=(0.40, 0.27, 0.19), var=0.35)
CHIT = Mat((0.026, 0.026, 0.018), 0.28, 0.25, edge=(0.105, 0.100, 0.060), var=0.35)
CHIT2 = Mat((0.070, 0.050, 0.024), 0.34, 0.15, edge=(0.17, 0.13, 0.07), var=0.4)
OSSO = Mat((0.31, 0.26, 0.18), 0.5, 0.0, edge=(0.45, 0.39, 0.29), var=0.35)
RESINA = Mat((0.22, 0.105, 0.022), 0.16, 0.0, edge=(0.36, 0.20, 0.06), var=0.35)
GUSCIO = Mat((0.25, 0.285, 0.13), 0.24, 0.0, edge=(0.36, 0.39, 0.20), var=0.35)
ACIDO = Mat((0.30, 0.85, 0.10), 0.3, glow=0.8, var=0.1)


MEMBR = Mat((0.105, 0.030, 0.026), 0.32, 0.0, edge=(0.20, 0.07, 0.05), var=0.5)
OCCHI = Mat((0.26, 0.50, 0.05), 0.12, 0.0, glow=0.42, var=0.1)
TIPI = {id(CARNE): 'carne', id(MEMBR): 'carne', id(PALLIDA): 'ventre', id(CHIT): 'chitina', id(CHIT2): 'chitina', id(OSSO): 'osso'}


def setole(p, pts, dirs, L, r=1.5, mat=CHIT2):
    """Le setole: tante, sottili, un po' storte."""
    g = np.random.RandomState(9)
    for a, d in zip(pts, dirs): d = unit(V(*d) + g.normal(size=3) * .25); l = L * g.uniform(.55, 1.2); loft(p, mat, [V(*a), V(*a) + d * l * .5, V(*a) + d * l + V(0, 0, -l * .12)], [(r, r), (r * .7, r * .7), (.25, .25)], unit(np.cross(d, V(.3, .2, .9))), 5)


def vventre(t):
    return 28 + 172 * math.sin(PI * min(1, t * .93 + .05)) ** .7


def ventre():
    """Origine in vita; va verso -X fino a -590, piu' largo in mezzo. Tocca terra a z -262."""
    p = Pezzo(); n = 64; t = np.linspace(0, 1, n)
    P = spline([(0, 0, 0), (-150, 0, -30), (-330, 0, -62), (-500, 0, -150), (-590, 0, -200)], n)
    R = np.array([vventre(q) * (1 + .055 * abs(math.sin(q * PI * 8))) for q in t])
    loft(p, PALLIDA, P, np.stack([R * .98, R], 1), (0, 0, 1), 44)
    T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True)
    for i in range(8):                                   # le piastre sul dorso, una sopra l'altra
        q = (i + .55) / 8.6; j = int(q * (n - 1)); c = P[j]; d = T[j]; up = unit(np.cross(d, V(0, -1, 0))); up = up if up[2] > 0 else -up; r = R[j]

        def piastra(u, w, c=c, d=d, up=up, r=r):
            th = math.radians(-66 + 132 * u); rr = r * (1.02 + .10 * math.sin(PI * min(1, w * 1.15))) * (1 + .02 * math.cos(u * PI * 10))
            N = V(0, 1, 0) * math.sin(th) + up * math.cos(th)
            return c + d * (w - .5) * 92 * (1 - .25 * abs(2 * u - 1) ** 3) + N * rr, N
        grid_plate(p, CHIT, piastra, 25, 7, 9, trim=CHIT2, trim_r=3.0)
        loft(p, OSSO, [c + up * (r + 6), c + up * (r + 30) + d * 8, c + up * (r + 46) + d * 30], [(9, 9), (6, 6), (.8, .8)], (0, 1, 0), 10)
        for s in SY:
            b = c + V(0, s * r * .93, -r * .40)
            ball(p, RESINA, b, (21, 9, 24), seg=16, ring=10); ball(p, ACIDO, b + V(0, s * 5, 0), (12, 8, 14), seg=14, ring=8)
    rng = np.random.RandomState(3)
    for i in range(14):                                  # le vene sui fianchi
        s = SY[i % 2]; j0 = 6 + int(rng.rand() * 34); pts = []
        for k in range(6):
            j = j0 + k * 3; a = math.radians(70 + 34 * rng.rand() + k * 4); pts.append(P[j] + V(0, s * math.sin(a), math.cos(a)) * (R[j] + 1.5))
        tube(p, CARNE, pts, 5.0, 1.2, seg=8, n=20)
    loft(p, CARNE, [P[-4], P[-1], P[-1] + V(-34, 0, -22), P[-1] + V(-48, 0, -40)], [(62, 62), (50, 50), (36, 36), (27, 27)], (0, 0, 1), 20)
    g = np.random.RandomState(12)
    for i in range(16):                                  # le uova che premono da sotto la pelle
        j = 8 + int(g.rand() * 44); a = math.radians(g.uniform(62, 128)); s = SY[i % 2]; d = V(0, s * math.sin(a), math.cos(a)); c = P[j] + d * (R[j] * .97); e = g.uniform(20, 34); ball(p, PALLIDA, c, (e * 1.15, e * .55, e), seg=22, ring=14); ball(p, OCCHI if i % 5 == 0 else CARNE, c + d * e * .42 + V(4, 0, 3), (e * .34, e * .20, e * .30), seg=12, ring=8)
    b = [(P[4 + (k * 7) % 54], math.radians(-60 + (k * 37) % 121)) for k in range(80)]; up = lambda k, a: V(0, math.sin(a), math.cos(a)); setole(p, [c + up(0, a) * (R[4 + (k * 7) % 54] * 1.09) for k, (c, a) in enumerate(b)], [up(0, a) + V(-.7, 0, 0) for c, a in b], 34)
    return scolpisci(p, TIPI, 11, 60000)


def torace():
    """Origine a terra: il gambo di carne che la tiene al nido, e il torace corazzato fino al collo (z 395)."""
    p = Pezzo()
    loft(p, CARNE, [V(0, 0, -6), V(0, 0, 40), V(-4, 0, 120), V(-4, 0, 205), V(0, 0, 270)], [(118, 118), (92, 96), (72, 80), (78, 84), (70, 74)], (1, 0, 0), 40)
    for i in range(9):
        a = 2 * PI * i / 9 + .2; d = V(math.cos(a), math.sin(a), 0)
        tube(p, CARNE, [d * 70 + V(0, 0, 150), d * 92 + V(0, 0, 60), d * 118 + V(0, 0, 14), d * 158 + V(0, 0, 1)], 15, 4, seg=10, n=16, ridges=4)
    ball(p, CHIT, (-4, 0, 310), (88, 80, 92), seg=40, ring=26, disp=lambda d: 1 + .05 * math.sin(d[2] * 14) + .02 * math.sin(d[1] * 20))
    for i in range(5):                                   # il petto, a segmenti
        shell(p, CHIT2, (6, 0, 250 + i * 27), (92 - 2 * i, 66 - 3 * i, 34), (-58, 58), (-20, 38), thick=6, trim=CHIT, trim_r=2, nu=18, nv=7)
    for s in SY:
        ball(p, CHIT2, (0, s * 78, 350), (40, 34, 36), seg=22, ring=14); ball(p, CHIT2, (30, s * 66, 278), (28, 24, 26), seg=18, ring=12)
        for k in range(3): loft(p, OSSO, [V(-10 - k * 22, s * 84, 372 - k * 6), V(-22 - k * 26, s * 104, 402 - k * 8), V(-48 - k * 28, s * 112, 424 - k * 14)], [(10, 10), (7, 7), (.8, .8)], (0, 1, 0), 10)
    loft(p, CARNE, [V(0, 0, 372), V(6, 0, 392), V(12, 0, 404)], [(52, 50), (42, 40), (36, 34)], (1, 0, 0), 24)
    for i in range(12):                                  # i tendini, dalla corazza al gambo
        a = 2 * PI * i / 12 + .1; d = V(math.cos(a), math.sin(a), 0); tube(p, MEMBR, [d * 66 + V(-4, 0, 262), d * 78 + V(-4, 0, 214), d * 70 + V(-4, 0, 150), d * 86 + V(0, 0, 80)], 8, 6, seg=8, n=22, ridges=8)
    for i in range(6): shell(p, CHIT, (-6, 0, 236 + 24 * i), (96 - 3 * i, 74 - 2 * i, 34), (100, 260), (-18, 44), thick=6, trim=CHIT2, trim_r=2.2, nu=20, nv=7); loft(p, OSSO, [V(-92 + 3 * i, 0, 250 + 24 * i), V(-116 + 3 * i, 0, 268 + 24 * i), V(-140 + 3 * i, 0, 296 + 24 * i)], [(9, 8), (6, 5), (.7, .7)], (0, 1, 0), 10)
    for s in SY:
        for k in range(4): ball(p, RESINA, (58 - 8 * k, s * (46 + 7 * k), 262 + 24 * k), (12, 9, 10), seg=14, ring=8); ball(p, OCCHI, (64 - 8 * k, s * (49 + 7 * k), 263 + 24 * k), (6, 5, 5.4), seg=12, ring=8)
        for k in range(5): tube(p, CARNE, [(20 - 8 * k, s * 40, 396), (24 - 10 * k, s * (56 + 3 * k), 384), (14 - 10 * k, s * (74 + 2 * k), 366)], 6, 4, seg=8, n=14, ridges=5)
    g = np.random.RandomState(4); A = [(g.uniform(0, 2 * PI), g.uniform(.1, .9)) for _ in range(70)]; setole(p, [V(-4 + 88 * math.cos(a) * math.cos(e), 80 * math.sin(a) * math.cos(e), 310 + 92 * math.sin(e)) for a, e in A], [V(math.cos(a), math.sin(a), .5) for a, e in A], 24)
    return scolpisci(p, TIPI, 8, 52000)


def testa():
    """Origine alla base del collo. La corona sta dietro, la bocca davanti."""
    p = Pezzo()
    loft(p, CARNE, [V(0, 0, -8), V(10, 0, 26), V(34, 0, 56), V(62, 0, 74)], [(38, 36), (35, 32), (32, 30), (30, 30)], (1, 0, 0), 24, exp=2.2)
    for k in range(4): shell(p, CHIT, (6 + 13 * k, 0, 10 + 17 * k), (42 - 2 * k, 39 - 2 * k, 20), (110, 250), (-15, 40), thick=5, nu=14, nv=6)
    ball(p, CHIT, (92, 0, 92), (84, 52, 44), seg=40, ring=26, disp=lambda d: 1 + .05 * math.sin(d[0] * 9) * (1 - abs(d[1])) - .06 * max(0, d[0]) * abs(d[1]))
    ball(p, CARNE, (108, 0, 70), (56, 35, 20), seg=26, ring=16); [tube(p, MEMBR, [(150, y, 74), (170, y * 1.5, 58), (176, y * 1.3, 34), (168, y * .8, 18)], 6.5, 2.2, seg=9, n=20, ridges=9) for y in (-20, -9, 9, 20)]; [loft(p, OSSO, [(132 + 5 * k, y * (24 - 3 * k), 62), (140 + 5 * k, y * (23 - 3 * k), 44)], [(4.2, 4.2), (.5, .5)], (1, 0, 0), 8) for k in range(5) for y in SY]; [loft(p, PALLIDA, [(x, y, 56), (x + 1, y, 40), (x + 1, y, 40 - l), (x + 1, y, 36 - l)], [(3, 3), (.9, .9), (.6, .6), (1.8, 1.8)], (1, 0, 0), 7) for x, y, l in ((150, -12, 34), (156, 6, 52), (140, 18, 26))]
    loft(p, CHIT2, [V(20, 0, 128), V(80, 0, 142), V(140, 0, 122), V(172, 0, 92)], [(9, 13), (10, 17), (8, 13), (4, 7)], (0, 0, 1), 14)
    for s in SY:
        for i, (r, w) in enumerate(((13, 0), (10, 1), (8, 2))):
            c = V(136 - 24 * i, s * (37 + 7 * i), 104 + 9 * i); ball(p, CHIT2, c, (r + 5, r * .8, r + 4), seg=16, ring=10); ball(p, OCCHI, c + V(3, s * 4.5, 1), (r, r * .8, r * .85), seg=30, ring=20, disp=lambda d: 1 + .06 * abs(math.sin(d[0] * 12 + d[2] * 6)) * abs(math.sin(d[2] * 13))); shell(p, CHIT, c + V(1, 0, 2), (r + 8, r + 3, r + 7), (0, 360), (22, 80), 2.5, nu=18, nv=6)
        for i in range(4):
            a = V(64 - 6 * i, s * (8 + 9 * i), 116 - 7 * i); e = V(-56 - 38 * i, s * (34 + 76 * i), 340 - 66 * i); m = V(4 - 26 * i, s * (40 + 46 * i), 222 - 22 * i)
            C = spline([a, m, e], 18); q = np.linspace(0, 1, 18); r = (21 - 2 * i) * (1 - q) ** .7 * (1 + .05 * np.sin(q * 40)) + .8
            loft(p, CHIT, C, np.stack([r, r * .72], 1), (1, 0, 0), 14); tube(p, CHIT2, C[1:13] + V(5, 0, 5), 4.2, 1.0, seg=8, n=20)
        spine = [spline([V(64 - 6 * i, s * (8 + 9 * i), 116 - 7 * i), V(4 - 26 * i, s * (40 + 46 * i), 222 - 22 * i), V(-56 - 38 * i, s * (34 + 76 * i), 340 - 66 * i)], 12) for i in range(4)]
        for a, b in zip([spline([V(66, 0, 126), V(20, 0, 236), V(-34, 0, 356)], 12)] + spine[:-1], spine):   # la vela di pelle fra le corna: strappata sull'orlo

            def vela(u, w, a=a, b=b):
                t = w * (.80 - .30 * math.sin(PI * u) + .05 * math.sin(u * 23)); j = min(10, int(t * 11)); f = t * 11 - j; A_, B_ = a[j] * (1 - f) + a[j + 1] * f, b[j] * (1 - f) + b[j + 1] * f; return A_ * (1 - u) + B_ * u - V(7 * math.sin(PI * u), 0, 0), unit(V(1, 0, .5))
            grid_plate(p, MEMBR, vela, 18, 22, 3.0)
            for u in (.33, .66): tube(p, CARNE, [vela(u, w)[0] + V(2, 0, 1) for w in np.linspace(.05, .92, 7)], 2.4, .8, seg=6, n=18)
        for k in range(4): loft(p, OSSO, [V(158 - 14 * k, s * (12 + 6 * k), 66), V(162 - 14 * k, s * (12 + 6 * k), 48 - 2 * k)], [(4, 4), (.6, .6)], (1, 0, 0), 8)
        tube(p, CHIT2, [(134, s * 18, 128), (190, s * 48, 176), (258, s * 78, 172), (300, s * 96, 138)], 4.2, .9, seg=8, n=26, ridges=12)
    loft(p, CHIT, [V(66, 0, 126), V(20, 0, 236), V(-34, 0, 356)], [(21, 14), (15, 10), (1, 1)], (1, 0, 0), 14)
    g = np.random.RandomState(6); A = [(g.uniform(0, 2 * PI), g.uniform(.0, 1.1)) for _ in range(46)]; setole(p, [V(92 + 84 * math.cos(a) * math.cos(e), 52 * math.sin(a) * math.cos(e), 92 + 44 * math.sin(e)) for a, e in A], [V(math.cos(a) * .4 - .4, math.sin(a), .7) for a, e in A], 20, 1.1)
    return scolpisci(p, TIPI, 5.5, 60000, .75, 1.5)


def mand():
    """La mandibola destra (y positiva). Origine nello snodo, ai lati della bocca."""
    p = Pezzo(); C = spline([(0, 0, 0), (34, 26, -10), (72, 22, -22), (92, -8, -34)], 20); q = np.linspace(0, 1, 20); r = 13 * (1 - q) ** .6 + .8
    loft(p, OSSO, C, np.stack([r, r * .75], 1), (0, 0, 1), 14); ball(p, CHIT2, (0, 0, 0), (17, 14, 15), seg=16, ring=10)
    for i in (7, 10, 13): loft(p, OSSO, [C[i] + V(0, -4, 0), C[i] + V(3, -20, -2)], [(4.5, 4.5), (.6, .6)], (0, 0, 1), 8)
    for k in range(5): ball(p, CHIT, C[2 + 2 * k], (13 - k, 11 - k, 12 - k), seg=14, ring=9)
    return scolpisci(p, TIPI, 4, 9000, .6, 2.0)


def braccio():
    """Il braccio: dallo snodo della spalla al gomito in (0, 210, 0)."""
    p = Pezzo(); C = spline([(0, 0, 0), (0, 70, 8), (0, 150, 6), (0, 210, 0)], 20)
    loft(p, CHIT2, C, [(25 + 7 * math.sin(q * PI), 22 + 6 * math.sin(q * PI)) for q in np.linspace(0, 1, 20)], (1, 0, 0), 20, exp=2.4)
    ball(p, CARNE, (0, 4, 0), (29, 26, 29), seg=20, ring=14); ball(p, CHIT, (0, 210, 0), (30, 28, 30), seg=20, ring=14)
    for i in range(5): loft(p, OSSO, [V(0, 50 + 30 * i, 24), V(-4, 58 + 30 * i, 48)], [(6, 6), (.6, .6)], (1, 0, 0), 8)
    for i in range(4): shell(p, CHIT, (0, 40 + 42 * i, 6), (33, 34, 31), (30, 150), (-60, 70), 4, CHIT2, 1.6, nu=16, nv=12)
    for i in range(3): a = i * 2.1 + .5; tube(p, MEMBR, [(20 * math.cos(a), 6, 20 * math.sin(a)), (31 * math.cos(a), 60, 6 + 29 * math.sin(a)), (30 * math.cos(a), 150, 6 + 28 * math.sin(a)), (20 * math.cos(a), 204, 20 * math.sin(a))], 4.5, 3.5, seg=8, n=26, ridges=9)
    g = np.random.RandomState(8); A = [(g.uniform(0, 2 * PI), g.uniform(30, 190)) for _ in range(54)]; setole(p, [V(27 * math.cos(a), y, 6 + 25 * math.sin(a)) for a, y in A], [V(math.cos(a), .5, math.sin(a)) for a, y in A], 17, 1.1)
    return scolpisci(p, TIPI, 6, 22000, .8, 1.4)


def lama():
    """La falce: dal gomito, lunga 270, curva in avanti (+Y) e affilata sotto (-Z)."""
    p = Pezzo(); C = spline([(0, 0, 0), (0, 80, 26), (0, 180, 14), (0, 268, -52)], 26); q = np.linspace(0, 1, 26); w = 34 * (1 - q) ** .55 + 1
    loft(p, CHIT, C, np.stack([w * .34, w], 1), (1, 0, 0), 18, exp=1.6)
    for i in range(7):
        j = 5 + i * 2; loft(p, OSSO, [C[j] - V(0, 0, w[j] * .8), C[j] + V(0, 9, -w[j] - 13)], [(4, 6), (.6, .8)], (1, 0, 0), 8)
    for i in range(3): tube(p, CHIT2, C[2:22] + V((i - 1) * 8, 0, 6 + 2 * (1 - abs(i - 1))), 3.2, .8, seg=7, n=40, ridges=16)
    for i in range(5): j = 2 + i * 3; loft(p, OSSO, [C[j] + V(0, 0, w[j] * .85), C[j] + V(0, -8, w[j] + 7), C[j] + V(0, -22, w[j] + 14)], [(4, 5), (3, 3.4), (.4, .4)], (1, 0, 0), 8)
    return scolpisci(p, TIPI, 6, 18000, .7, 1.5)


RU, HU = 44.0, 122.0                                     # l'uovo: raggio, altezza


def ruovo(z):
    q = min(1.0, max(0.0, z / HU)); return RU * math.sin(PI * (q ** .82)) ** .62 if 0 < q < 1 else 0.0


ZT = 46.0                                                # dove si apre


def uovo_base():
    """Origine a terra: la coppa di carne e resina con le radici, il fondo del guscio e il liquido dentro."""
    p = Pezzo(); seg = 40; zz = np.linspace(4, ZT, 9); prof = [(ruovo(z) if z > 12 else 34.0, z) for z in zz] + [(ruovo(z) - 5 if z > 12 else 29.0, z) for z in zz[::-1]]
    n = len(prof); vs = [V(r * math.cos(2 * PI * i / seg), r * math.sin(2 * PI * i / seg), z) for i in range(seg) for r, z in prof]
    p.add(vs, [(i * n + k, i * n + (k + 1) % n, ((i + 1) % seg) * n + (k + 1) % n, ((i + 1) % seg) * n + k) for i in range(seg) for k in range(n)], GUSCIO)
    ball(p, ACIDO, (0, 0, 20), (36, 36, 9), seg=28, ring=10)
    loft(p, CARNE, [V(0, 0, -3), V(0, 0, 8), V(0, 0, 22)], [(52, 52), (49, 49), (44, 44)], (1, 0, 0), 32)
    for i in range(7):
        a = 2 * PI * i / 7; d = V(math.cos(a), math.sin(a), 0); t = V(-d[1], d[0], 0)
        tube(p, RESINA if i % 2 else CARNE, [d * 41 + V(0, 0, 38), d * 51 + V(0, 0, 17), d * 62 + t * 6 + V(0, 0, 4), d * 80 + t * 16 + V(0, 0, 0)], 7.5, 1.4, seg=9, n=16)
    return p


def petalo():
    """Un quarto del guscio di sopra, verso +X. Origine nella cerniera (x = raggio, z = ZT)."""
    p = Pezzo(); c = V(ruovo(ZT), 0, 0)

    def fn(u, w):
        a = math.radians(-44.6 + 89.2 * u); z = ZT + (HU - .6 - ZT) * w; r = max(.4, ruovo(z)); N = unit(V(math.cos(a), math.sin(a), 1.6 * (w - .35)))
        return V(r * math.cos(a), r * math.sin(a), z - ZT) - c, N
    grid_plate(p, GUSCIO, fn, 13, 14, 4.5, trim=CARNE, trim_r=1.5)
    for k in (-1, 0, 1):
        pts = [fn(.5 + .27 * k * (1 - .5 * w), w)[0] + fn(.5, w)[1] * 1.0 for w in np.linspace(.03, .86, 9)]; tube(p, CARNE, pts, 1.9, .5, seg=6, n=18)
    return p


def nato():
    """Chi esce dall'uovo: un insetto ancora molle, dritto, le lame chiuse sul petto. Origine a terra, alto 130."""
    p = Pezzo()
    loft(p, PALLIDA, [V(-24, 0, 14), V(-20, 0, 34), V(-6, 0, 56), V(0, 0, 72)], [(9, 9), (17, 16), (13, 13), (9, 9)], (1, 0, 0), 20)
    ball(p, CHIT2, (0, 0, 84), (16, 17, 19), seg=22, ring=14); ball(p, CHIT, (9, 0, 112), (17, 12, 11), seg=22, ring=14)
    for k in range(3): shell(p, CHIT, (-15 + 6 * k, 0, 34 + 15 * k), (18, 18, 13), (95, 265), (-20, 50), thick=2.2, nu=12, nv=5)
    for s in SY:
        ball(p, ACIDO, (19, s * 8, 115), (5, 3.6, 4.2), seg=12, ring=8)
        tube(p, CHIT, [(16, s * 5, 120), (28, s * 14, 134), (42, s * 18, 128)], 1.3, .4, seg=6, n=12)
        tube(p, CHIT2, [(2, s * 15, 90), (14, s * 27, 78), (25, s * 17, 74)], 4.2, 3.2, seg=8, n=12); loft(p, CHIT, [V(25, s * 17, 74), V(30, s * 9, 92), V(29, s * 3, 112)], [(3, 5), (2.4, 4.4), (.4, .6)], (0, 1, 0), 10)
        for k, x in ((0, 4), (1, -10)): tube(p, CHIT2, [(x - 4, s * 10, 56), (x + 4, s * 27, 50), (x + 2, s * 29, 22), (x + 12, s * 31, 0)], 4.0, 1.6, seg=8, n=18)
    return p


PEZZI = [("SM_CS_V_Regina_Ventre", ventre), ("SM_CS_V_Regina_Torace", torace), ("SM_CS_V_Regina_Testa", testa), ("SM_CS_V_Regina_Mand", mand), ("SM_CS_V_Regina_Braccio", braccio), ("SM_CS_V_Regina_Lama", lama),
         ("SM_CS_V_Uovo_Base", uovo_base), ("SM_CS_V_Uovo_Petalo", petalo), ("SM_CS_V_Nato", nato)]


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = {}
    vuoi = a[2] if len(a) > 2 else ""
    for n, f in PEZZI:
        if vuoi and not re.search(vuoi, n): continue
        p = f(); finish(p, ao_rays=8 if a[0] == "foto" else 14, ao_dist=34.0, salto=6 if a[0] == "foto" else 1); O[n] = IB.to_obj(p, n); print("PEZZO", n, len(p.f), [round(float(x)) for x in p.pos().min(0)], [round(float(x)) for x in p.pos().max(0)], flush=True)
    if a[0] == "fbx": IB.esporta(list(O.values()), a[1]); return
    mat = preview_material(); os.makedirs(a[1], exist_ok=True)
    for o in O.values(): o.data.materials.clear(); o.data.materials.append(mat)
    from mathutils import Matrix as M
    # (Blender: y rovesciata rispetto a Unreal, metri)
    def su(o, m):
        o.matrix_world = m; return o
    def copia(o, m):
        c = o.copy(); bpy.context.scene.collection.objects.link(c); c.matrix_world = m; return c
    T = M.Translation; R = lambda d, x: M.Rotation(math.radians(d), 4, x)
    if vuoi == "Regina":
        su(O["SM_CS_V_Regina_Ventre"], T((-.55, 0, 2.62))); su(O["SM_CS_V_Regina_Testa"], T((.1, 0, 3.95)))
        for s in SY:
            F = M.Diagonal((1, s, 1, 1))
            (su if s < 0 else copia)(O["SM_CS_V_Regina_Mand"], F @ T((1.42, -.30, 4.62)))
            for k, (at, sc, g1, g2, gg) in enumerate((((0, -.86, 3.52), 1.0, 26, -84, 58), ((.3, -.72, 2.8), .62, 6, -60, 40))):
                X = F @ T(at) @ M.Scale(sc, 4) @ R(gg, "Z") @ R(-g1, "X")
                (su if s < 0 and k == 0 else copia)(O["SM_CS_V_Regina_Braccio"], X); (su if s < 0 and k == 0 else copia)(O["SM_CS_V_Regina_Lama"], X @ T((0, -2.1, 0)) @ R(50, "Z") @ R(-g2, "X"))
        photo(os.path.join(a[1], "regina.png"), (-40, 0, 330), 1650, 40, 12, (1000, 800), samples=16); photo(os.path.join(a[1], "testa.png"), (90, 0, 490), 620, 48, 6, (800, 640), samples=16)
    else:
        su(O["SM_CS_V_Uovo_Base"], T((0, 0, 0))); B2 = copia(O["SM_CS_V_Uovo_Base"], T((0, -2.0, 0))); P = O["SM_CS_V_Uovo_Petalo"]; r = ruovo(ZT) / 100
        for y, ap in ((0, 0), (-2.0, 62)):
            for k in range(4): copia(P, T((0, y, 0)) @ R(90 * k + 45, "Z") @ T((r, 0, ZT / 100)) @ R(ap, "Y"))
        P.hide_render = True; O["SM_CS_V_Nato"].matrix_world = T((0, -2.0, .2)); copia(O["SM_CS_V_Nato"], T((.6, 1.6, 0)))
        photo(os.path.join(a[1], "uova.png"), (0, 40, 60), 640, 30, 14, (1000, 640), samples=16)


main()

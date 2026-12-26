# EYE IN THE SKY - (Claude di Simo) I MODELLI DEI MENU (Net/EyeMenuStage), scelti da Simo dagli esempi.
#   LA SALA OLOGRAMMI (primo menu)      MENU_Sala    la sala comando: pavimento, vetrata, costole, consolle
#                                       MENU_Tavolo  il tavolo che proietta          MENU_Mondo  il pianeta oltre il vetro
#                                       MENU_OloCampagna  il mondo e la nave (ologramma)
#                                       MENU_OloGuerra    il fronte: esagoni e tre guglie (ologramma)
#   IL MURO DEI MANIFESTI (guerra)      MENU_Muro    il muro di mattoni rovinato, i lampioni, i sacchi, il marciapiede
#                                       MENU_Manifesto_R|O|V  i tre manifesti in rilievo
#                                       MENU_Banco   il banco dell'arruolamento, con timbro, carte e lampada
# Uso: blender -b --factory-startup --python Tools/menu_blender.py -- <cartella fbx> [cartella foto] [nomi...]
# Davanti = +X (verso la telecamera), Y a destra di chi guarda il pezzo da dietro, Z su. Centimetri.
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

M, SY = IB.M, (-1, 1)
ACC = Mat((0.055, 0.065, 0.08), 0.42, 0.75, edge=(0.3, 0.34, 0.38), var=0.2)
ACC2 = Mat((0.11, 0.125, 0.145), 0.5, 0.55, edge=(0.38, 0.42, 0.46), var=0.18)
NERO = Mat((0.014, 0.016, 0.02), 0.55, 0.4, edge=(0.12, 0.13, 0.15), var=0.12)
LAMA = Mat((0.2, 0.85, 1.0), 0.3, 0.0, glow=0.55, var=0.0)
SPIA = Mat((1.0, 0.32, 0.12), 0.3, 0.0, glow=0.6, var=0.0)
OLO = Mat((0.12, 0.8, 1.0), 0.3, 0.0, glow=0.42, var=0.0)
OLO2 = Mat((0.05, 0.3, 0.42), 0.4, 0.0, glow=0.16, var=0.0)
OLOR = Mat((1.0, 0.2, 0.09), 0.3, 0.0, glow=0.5, var=0.0)
OLOB = Mat((0.85, 0.88, 0.95), 0.3, 0.0, glow=0.42, var=0.0)
OLOV = Mat((0.3, 1.0, 0.2), 0.3, 0.0, glow=0.45, var=0.0)
CUOIO = Mat((0.05, 0.03, 0.026), 0.7, 0.0, edge=(0.14, 0.1, 0.08), var=0.3, groove=0.5)
MATT = [Mat((0.115 + 0.02 * k, 0.062 + 0.006 * k, 0.05 + 0.004 * k), 0.9, 0.0, edge=(0.24, 0.17, 0.14), var=0.4) for k in range(4)]
MALTA = Mat((0.12, 0.12, 0.12), 0.95, 0.0, var=0.35)
PIETRA = Mat((0.17, 0.17, 0.175), 0.88, 0.0, edge=(0.32, 0.32, 0.32), var=0.35, crack=(0.05, 0.05, 0.05))
IUTA = Mat((0.2, 0.18, 0.15), 0.95, 0.0, edge=(0.32, 0.3, 0.26), var=0.35, groove=0.5)
LEGNO = Mat((0.1, 0.062, 0.04), 0.75, 0.0, edge=(0.24, 0.17, 0.12), var=0.45, groove=0.6)
CARTA = Mat((0.62, 0.62, 0.6), 0.9, 0.0, edge=(0.42, 0.42, 0.4), var=0.12)
LUCE = Mat((1.0, 0.86, 0.72), 0.3, 0.0, glow=0.9, var=0.0)
RNG = np.random.RandomState(12)


def cerchio(p, m, c, r, t, seg=64, R=None, a0=0.0, a1=360.0):
    """Un anello sottile (asse Z), anche solo un arco."""
    R = np.eye(3) if R is None else R
    if a1 - a0 >= 360:
        return ring_tube(p, m, np.array([R @ V(r * math.cos(2 * PI * k / seg), r * math.sin(2 * PI * k / seg), 0) + V(*c) for k in range(seg)]), t, 6)
    n = max(4, int(seg * (a1 - a0) / 360)); A = np.radians(np.linspace(a0, a1, n))
    return tube(p, m, [R @ V(r * math.cos(a), r * math.sin(a), 0) + V(*c) for a in A], t, t, 6, n)


def lastra(p, m, pts, x0, x1):
    """Una sagoma piatta (punti Y, Z in giro) con spessore da x0 a x1 (x1 davanti): i rilievi dei manifesti."""
    pts = [V(*q) for q in pts]; n = len(pts); c = sum(pts) / n
    vs = [V(x0, *q) for q in pts] + [V(x1, *(c + (q - c) * (1 - min(0.12, 1.2 / max(1e-3, np.linalg.norm(q - c)))))) for q in pts]
    vs += [V(x0, *c), V(x1, *c)]
    F = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    F += [(2 * n, (i + 1) % n, i) for i in range(n)] + [(2 * n + 1, n + i, n + (i + 1) % n) for i in range(n)]
    return p.add(np.array(vs), F, m)


def striscia(p, m, q0, q1, w0, w1, x0, x1):
    """Un raggio: un trapezio da q0 a q1 (Y, Z), largo w0 poi w1."""
    a, b = V(*q0), V(*q1); d = unit(b - a); s = V(-d[1], d[0])
    return lastra(p, m, [a - s * w0, b - s * w1, b + s * w1, a + s * w0], x0, x1)


# ----------------------------------------------------------------------
# LA SALA COMANDO
# ----------------------------------------------------------------------
def Sala():
    p = Pezzo()
    # il pavimento: lastre a corona attorno al tavolo, con le fughe accese
    for r, (a, b, n) in enumerate(((150, 262, 12), (268, 420, 18), (426, 640, 24))):
        for k in range(n):
            a0, a1 = 2 * PI * (k + 0.03) / n, 2 * PI * (k + 0.97) / n
            q = [V(b * math.cos(t), b * math.sin(t)) for t in np.linspace(a0, a1, 5)] + [V(a * math.cos(t), a * math.sin(t)) for t in np.linspace(a1, a0, 5)]
            c = sum(q) / len(q); h = 0.0 if (k + r) % 3 else 1.2; m = ACC if (k + r) % 2 else ACC2
            vs = [V(*z, -10) for z in q] + [V(*(c + (z - c) * 0.985), h) for z in q] + [V(*c, -10), V(*c, h)]; w = len(q)
            p.add(np.array(vs), [(i, (i + 1) % w, w + (i + 1) % w, w + i) for i in range(w)] + [(2 * w, (i + 1) % w, i) for i in range(w)] + [(2 * w + 1, w + i, w + (i + 1) % w) for i in range(w)], m)
    cyl(p, NERO, (0, 0, -22), (0, 0, -9), 660, 660, 72)
    for r in (265, 423): cerchio(p, LAMA, (0, 0, -1.5), r, 1.3, 96)
    # la vetrata in fondo (verso -X): undici montanti curvi, le traverse, il davanzale
    def giro(a, r, z): return V(-math.cos(a) * r, math.sin(a) * r, z)
    A = np.radians(np.linspace(-78, 78, 14))
    for i, a in enumerate(A):
        P = [giro(a, 640, 0), giro(a, 648, 90), giro(a, 640, 220), giro(a, 580, 340), giro(a, 440, 420), giro(a, 230, 452)]
        loft(p, ACC, spline(P, 18), [(13, 9)] * 18, ref=(math.sin(a), math.cos(a), 0), seg=14, exp=3.4)
        Q = [q * V(0.975, 0.975, 0.99) for q in P]
        tube(p, LAMA if i % 3 == 1 else NERO, [q for q in Q[1:]], 1.6, 1.6, 6, 18)
        for k in range(1, 5): cyl(p, M["ferro"], P[k] * V(0.985, 0.985, 1), P[k] * V(0.955, 0.955, 0.995), 5, 3.4, 10)
    for z, r, w in ((92, 646, 9), (225, 638, 5), (342, 578, 6), (421, 438, 7)):
        loft(p, ACC2, [giro(a, r, z) for a in np.radians(np.linspace(-79, 79, 40))], [(w, w)] * 40, ref=(0, 0, 1), seg=12, exp=3.2)
    # il parapetto sotto il vetro: pannelli imbottiti, condotti, spie
    for i in range(13):
        a = (A[i] + A[i + 1]) / 2; R = rot(0, 180 - math.degrees(a), 0)
        box(p, ACC, giro(a, 630, 44), (22, 122, 84), R=R, bev=0.2); cuscino(p, NERO, giro(a, 616, 48), (12, 98, 50), R=R)
        box(p, ACC2, giro(a, 606, 84), (56, 126, 9), R=R, bev=0.3)
        for k in range(5): cyl(p, (LAMA, SPIA, NERO)[(i * 5 + k * 3) % 3], giro(a + (k - 2) * 0.025, 598, 88), giro(a + (k - 2) * 0.025, 598, 91.5), 3, 2.4, 10)
    for z in (12, 22): tube(p, M["ferro"], [giro(a, 606, z) for a in np.radians(np.linspace(-78, 78, 30))], 4.4, 4.4, 10, 60)
    # il soffitto: la corona sopra il tavolo coi fari
    for r, z, t in ((230, 452, 15), (150, 440, 9), (96, 430, 7)): band_ring(p, ACC, (0, 0, z), r, t * 2, t * 0.7, seg=72)
    for k in range(12):
        a = 2 * PI * k / 12; d = V(math.cos(a), math.sin(a), 0)
        loft(p, ACC2, [d * 90 + V(0, 0, 430), d * 160 + V(0, 0, 446), d * 235 + V(0, 0, 454)], [(7, 5)] * 3, ref=(0, 0, 1), seg=10, exp=3)
        cyl(p, NERO, d * 122 + V(0, 0, 436), d * 119 + V(0, 0, 420), 10, 13, 18); cyl(p, LAMA, d * 119 + V(0, 0, 420.6), d * 119 + V(0, 0, 419.4), 10, 10, 18)
    # quattro postazioni: la consolle a ferro di cavallo e la poltrona
    for s in SY:
        for a, r in ((math.radians(38), 500), (math.radians(66), 470)):
            o = V(-math.cos(a) * r, s * math.sin(a) * r, 0); R = rot(0, math.degrees(math.atan2(-o[1], -o[0])), 0)   # guarda il tavolo
            def g(x, y, z): return o + R @ V(x, y, z)
            for t in SY:
                box(p, ACC, g(-42, t * 52, 36), (54, 26, 72), R=R, bev=0.25); box(p, ACC2, g(-42, t * 52, 75), (60, 32, 7), R=R, bev=0.35)
                box(p, NERO, g(-34, t * 50, 82), (34, 24, 4), R=R @ rot(14, 0, 0), bev=0.3); box(p, LAMA, g(-34, t * 50, 84.4), (26, 18, 1), R=R @ rot(14, 0, 0), bev=0.3)
            box(p, ACC, g(-66, 0, 40), (24, 116, 80), R=R, bev=0.25); box(p, NERO, g(-60, 0, 92), (5, 104, 34), R=R @ rot(-24, 0, 0), bev=0.3)
            for k in range(3): box(p, (LAMA, OLO2, SPIA)[k], g(-56.6, -33 + k * 33, 93), (1.2, 27, 22), R=R @ rot(-24, 0, 0), bev=0.3)
            cyl(p, M["ferro"], g(16, 0, 0), g(16, 0, 5), 26, 22, 24); cyl(p, NERO, g(16, 0, 4), g(16, 0, 42), 6, 5, 16)
            cuscino(p, CUOIO, g(16, 0, 48), (50, 48, 13), R=R); RB = R @ rot(-10, 0, 0)
            for k in range(4): cuscino(p, CUOIO, g(-10 - k * 2.4, 0, 66 + k * 16), (11, 44 - k * 1.5, 16), R=RB)
            box(p, ACC2, g(-19, 0, 92), (6, 50, 78), R=RB, bev=0.4)
            for t in SY: tube(p, ACC2, [g(-14, t * 28, 58), g(6, t * 30, 70), g(32, t * 30, 71)], 3.4, 3.4, 10, 12); cuscino(p, CUOIO, g(16, t * 30, 74.5), (34, 9, 6), R=R)
    return p


def Tavolo():
    p = Pezzo()
    for a, b, r0, r1, m in ((0, 9, 128, 120, NERO), (9, 24, 96, 82, ACC), (24, 62, 74, 88, ACC2), (62, 76, 118, 140, ACC), (76, 84, 143, 143, NERO)): cyl(p, m, (0, 0, a), (0, 0, b), r0, r1, 64)
    band_ring(p, ACC2, (0, 0, 80), 142, 13, 5, seg=96); band_ring(p, M["ferro"], (0, 0, 40), 82, 9, 5, seg=64)
    cyl(p, OLO2, (0, 0, 83.6), (0, 0, 85), 128, 128, 72)
    for r, t in ((126, 1.4), (92, 0.7), (60, 0.7), (30, 0.7)): cerchio(p, LAMA, (0, 0, 85.4), r, t, 96)
    for k in range(24):
        a = 2 * PI * k / 24; d = V(math.cos(a), math.sin(a), 0); R = rot(0, math.degrees(a), 0)
        box(p, LAMA if k % 6 else SPIA, d * 134 + V(0, 0, 85), (5, 12 if k % 2 else 5, 2.4), R=R, bev=0.3)
        if k % 2 == 0: loft(p, ACC, [d * 90 + V(0, 0, 12), d * 84 + V(0, 0, 34), d * 98 + V(0, 0, 56), d * 134 + V(0, 0, 72)], [(5, 6)] * 4, ref=(-d[1], d[0], 0), seg=10, exp=3)
        if k % 3 == 0: tube(p, M["ferro"], [d * 126 + V(0, 0, 3), d * 160 + V(0, 0, 0), d * 230 + V(0, 0, -1), d * 330 + V(0, 0, -3)], 3.4, 3.4, 8, 14)
    return p


def _continente(d, s=1.7, off=0.0):
    q = Vector(d * s + V(off, 3.1, -2.2))
    return noise.noise(q) + 0.5 * noise.noise(q * 2.1) + 0.25 * noise.noise(q * 4.7)


def Mondo():
    """Il pianeta oltre il vetro: mari scuri, terre, calotte, luci delle citta' e la corona di detriti."""
    p = Pezzo(); n, m = 220, 110; R = 1000.0
    G = [Mat(c, r, 0.0, var=0.0) for c, r in (((0.012, 0.03, 0.055), 0.35), ((0.11, 0.09, 0.075), 0.9), ((0.2, 0.16, 0.13), 0.9), ((0.55, 0.58, 0.62), 0.8))]
    vs, K = [], []
    for j in range(m + 1):
        for i in range(n):
            a, e = 2 * PI * i / n, PI * j / m - PI / 2; d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e))
            h = _continente(d); K.append(3 if abs(d[2]) > 0.9 - 0.1 * h else 0 if h < 0.03 else 1 if h < 0.28 else 2); vs.append(d * (R + max(0.0, h) * 26))
    vs = np.array(vs); F = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(m) for i in range(n)]
    p.add(vs, F, G[0]); C = np.array([G[k].col for k in K]); p.c[0] = C
    rng = np.random.RandomState(4); Lc = 0
    while Lc < 260:   # le citta' accese
        d = unit(rng.normal(size=3)); h = _continente(d)
        if h > 0.08 and abs(d[2]) < 0.75: ball(p, LUCE, d * (R + h * 26 + 1), 2.0 + 2.6 * rng.rand(), seg=6, ring=4); Lc += 1
    for k in range(520):
        a = rng.rand() * 2 * PI; r = 1380 + 230 * rng.rand() ** 0.7; box(p, PIETRA, (r * math.cos(a), r * math.sin(a), rng.normal() * 5), (4 + 12 * rng.rand(),) * 3, R=rot(*(rng.rand(3) * 360)), bev=0.3)
    return p


def OloCampagna():
    """Il mondo a fili di luce, i continenti a rilievo e il veliero che gli gira attorno."""
    p = Pezzo(); R = 50.0; C = V(0, 0, 66)
    for e in range(-75, 90, 15): cerchio(p, OLO2, C + V(0, 0, R * math.sin(math.radians(e))), R * math.cos(math.radians(e)), 0.22, 64)
    for a in range(0, 180, 20): cerchio(p, OLO2, C, R, 0.22, 64, R=rot(0, a, 0) @ rot(0, 0, 90))
    # le terre: puntini esagonali sulla sfera di Fibonacci
    N = 2600
    for k in range(N):
        z = 1 - 2 * (k + 0.5) / N; a = k * 2.399963; r = math.sqrt(1 - z * z); d = V(r * math.cos(a), r * math.sin(a), z); h = _continente(d, 1.7, 5.0)
        if h > 0.05: cyl(p, OLO if h < 0.42 else OLOB, C + d * (R - 0.4), C + d * (R + 0.7 + h * 3), 1.05, 0.75, 6)
    cerchio(p, OLO, C, 74, 0.4, 96, R=rot(16, 0, 12))
    RO = rot(16, 0, 12); o = C + RO @ V(74 * math.cos(-0.5), 74 * math.sin(-0.5), 0); f = RO @ V(math.sin(0.5), math.cos(0.5), 0); u = unit(RO @ V(0, 0, 1)); s = np.cross(f, u)
    def g(x, y, z): return o + (f * x + s * y + u * z) * 1.35
    loft(p, OLOR, [g(-9, 0, 1), g(-6, 0, 0), g(0, 0, -0.6), g(7, 0, 0.3), g(12, 0, 1.6)], [(2.2, 2.0), (2.7, 2.7), (2.8, 3.0), (2.0, 2.0), (0.3, 0.3)], ref=u, seg=16)
    for x, h in ((-4, 12), (2, 15), (7, 10)):
        cyl(p, OLOR, g(x, 0, 1), g(x, 0, h + 2), 0.35, 0.2, 6)
        for z0, z1, w in ((3, h * 0.55, 6), (h * 0.58, h, 4.2)):   # le vele gonfie
            Q = [[g(x + 1.8 * math.sin(PI * i / 6), (i / 3 - 1) * w * (1 - 0.18 * j), z0 + (z1 - z0) * j / 3) for i in range(7)] for j in range(4)]
            vs = [q for L in Q for q in L] + [q - f * 0.35 for L in Q for q in L]
            p.add(np.array(vs), [(b + j * 7 + i, b + j * 7 + i + 1, b + j * 7 + i + 8, b + j * 7 + i + 7)[::(1 if b == 0 else -1)] for b in (0, 28) for j in range(3) for i in range(6)], OLOB)
    for k in range(1, 9): ball(p, OLOR, C + RO @ V(74 * math.cos(-0.72 - k * 0.09), 74 * math.sin(-0.72 - k * 0.09), 0), 0.95 - k * 0.09, seg=8, ring=6)
    return p


def OloGuerra():
    """Il fronte: un campo di esagoni diviso in tre, con la guglia di ogni fazione e i raggi dove si combatte."""
    p = Pezzo(); r = 6.4; rng = np.random.RandomState(9); T = {0: OLOR, 1: OLOB, 2: OLOV}; TOR = {}
    for i in range(-9, 10):
        for j in range(-9, 10):
            x, y = r * 1.5 * i, r * math.sqrt(3) * (j + i / 2); d = math.hypot(x, y)
            if d > 82: continue
            a = math.degrees(math.atan2(y, x)) % 360; f = int(((a + 60) % 360) // 120); lim = min(abs(((a + 60) % 120)), 120 - ((a + 60) % 120)) * d / 57
            h = 2.5 + 5 * rng.rand() * (d / 82) + (0 if lim > 7 else -1.8)
            P = [V(x + r * 0.93 * math.cos(PI / 3 * k), y + r * 0.93 * math.sin(PI / 3 * k), h) for k in range(6)]
            cyl(p, OLO2, (x, y, 0), (x, y, h - 0.5), r * 0.92, r * 0.92, 6, bevel=0.02); ring_tube(p, T[f] if lim > 7 else OLO, np.array(P), 0.32 if lim > 7 else 0.2, 5)
            if lim > 12 and rng.rand() < 0.3 and d < 74: box(p, T[f], (x, y, h + 4 * (0.6 + rng.rand())), (4.4, 4.4, 9), bev=0.15)
            if lim < 5 and rng.rand() < 0.5: spike(p, M["fuoco"], (x, y, h), (x + rng.normal() * 2, y + rng.normal() * 2, h + 9 + 6 * rng.rand()), 1.5)
    def c(k, s=50): return V(s * math.cos(2 * PI * k / 3), s * math.sin(2 * PI * k / 3), 6)
    # Seguaci: la torre con l'occhio
    o = c(0); cyl(p, OLOR, o, o + V(0, 0, 34), 6, 3.4, 8); [box(p, OLOR, o + V(0, 0, 6 + 8 * k), (15 - 2 * k, 15 - 2 * k, 2), bev=0.2) for k in range(4)]
    ball(p, OLOR, o + V(0, 0, 44), V(5, 11, 7), seg=24, ring=14); ball(p, OLOB, o + V(4, 0, 44), V(2, 4.4, 4.4), seg=18, ring=10); ball(p, M["pupilla"], o + V(5.6, 0, 44), V(1, 1, 3.6), seg=12, ring=8)
    # Fedeli: la guglia con le ali e l'aureola
    o = c(1); loft(p, OLOB, [o, o + V(0, 0, 14), o + V(0, 0, 32), o + V(0, 0, 50)], [(6, 6), (4.4, 4.4), (2.6, 2.6), (0.3, 0.3)], seg=8)
    cerchio(p, OLOB, o + V(0, 0, 42), 9, 0.7, 40); cerchio(p, OLOB, o + V(0, 0, 42), 13, 0.4, 40, R=rot(0, 0, 70))
    for s in SY:
        for k in range(6): a = math.radians(12 + k * 13); striscia(p, OLOB, o[1:] + V(s * 2.6, 26), o[1:] + V(s * (3 + 19 * math.cos(a)), 26 + 19 * math.sin(a)), 0.7, 1.3, o[0] - 0.4, o[0] + 0.4)
    # Fnord: il nido, le zanne e l'uovo
    o = c(2); ball(p, OLOV, o + V(0, 0, 15), V(9, 9, 14), seg=22, ring=14)
    for k in range(7): a = 2 * PI * k / 7; d = V(math.cos(a), math.sin(a), 0); loft(p, OLOV, [o + d * 15, o + d * 18 + V(0, 0, 15), o + d * 12 + V(0, 0, 32), o + d * 3 + V(0, 0, 46)], [(1.9, 1.9), (1.7, 1.7), (1.2, 1.2), (0.15, 0.15)], ref=(-d[1], d[0], 0), seg=8)
    cerchio(p, OLO, (0, 0, 1), 86, 0.6, 96); cerchio(p, OLO2, (0, 0, 1), 91, 0.4, 96)
    return p


def spike(p, m, a, b, r): cyl(p, m, a, b, r, r * 0.08, seg=8, bevel=0.05)


# ----------------------------------------------------------------------
# IL MURO DEI MANIFESTI
# ----------------------------------------------------------------------
def Muro():
    p = Pezzo(); L, H, hz, wy = 1500, 420, 13.0, 31.0
    box(p, MALTA, (-12, 0, H * 0.41), (16, L, H * 0.82), bev=0.05)
    def cima(y): return H * (0.86 + 0.1 * noise.noise(Vector((y * 0.006, 2, 5))) + 0.05 * noise.noise(Vector((y * 0.03, 7, 1)))) - 70 * math.exp(-((y - 560) / 120.0) ** 2)
    for j in range(int(H / hz) + 2):
        for i in range(-int(L / wy / 2) - 1, int(L / wy / 2) + 2):
            y = (i + 0.5 * (j & 1)) * wy; z = hz * (j + 0.5)
            if abs(y) > L / 2 or z > cima(y) + RNG.normal() * 5: continue
            buco = noise.noise(Vector((y * 0.011, z * 0.013, 9))) > 0.42
            if buco and RNG.rand() < 0.75: continue
            box(p, MATT[RNG.randint(4)], (RNG.normal() * 0.8 - (2.5 if buco else 0), y + RNG.normal() * 0.3, z), (13, wy - 1.8, hz - 1.6), R=rot(RNG.normal() * 0.8, RNG.normal() * 0.8, RNG.normal() * 0.5), bev=0.14)
    # zoccolo di pietra, marciapiede a lastre, cordolo
    for y in range(-720, 721, 96): box(p, PIETRA, (4, y, 13), (20, 94, 27), bev=0.12)
    for i in range(3):
        for y in range(-720, 721, 80): box(p, PIETRA, (46 + i * 74, y + 40 * (i & 1), -6 + RNG.normal() * 0.7), (72, 78, 12), R=rot(RNG.normal() * 0.5, 0, RNG.normal() * 0.5), bev=0.08)
    for y in range(-720, 721, 120): box(p, PIETRA, (240, y, -8), (18, 118, 20), bev=0.2)
    box(p, NERO, (420, 0, -20), (360, L, 10), bev=0.05)
    # macerie e i sacchi di sabbia ai lati
    for k in range(150):
        y = RNG.choice(SY) * (330 + 380 * RNG.rand()); s = 5 + 15 * RNG.rand() ** 2; box(p, MATT[k % 4] if k % 3 else PIETRA, (28 + 190 * RNG.rand() ** 1.6, y, s * 0.35), (s * 1.6, s * 1.1, s), R=rot(*(RNG.rand(3) * 80)), bev=0.2)
    for s in SY:
        for j, n in enumerate((5, 4, 3, 2)):
            for k in range(n): cuscino(p, IUTA, (120 + RNG.normal() * 3, s * (480 + (k - (n - 1) / 2) * 50), 12 + j * 19), (38, 54, 22), R=rot(RNG.normal() * 3, RNG.normal() * 6, RNG.normal() * 3), exp=3.4)
    # il filo spinato in cima
    for s in (0, 1):
        Q = [V(-8 + 13 * math.cos(t), -740 + 1480 * t / (2 * PI * 34), cima(-740 + 1480 * t / (2 * PI * 34)) + 14 + 13 * math.sin(t)) for t in np.linspace(0, 2 * PI * 34, 500)]
        if s == 0: tube(p, M["ferro"], Q, 0.55, 0.55, 5, 500)
    # tre lampioni a collo di cigno, sopra i manifesti
    for y in (-250, 0, 250):
        tube(p, NERO, [(0, y, 296), (30, y, 330), (74, y, 334), (92, y, 316)], 3, 3, 12, 22); cyl(p, NERO, (-4, y, 292), (5, y, 292), 9, 7, 16)
        loft(p, NERO, [(92, y, 321), (92, y, 314), (92, y, 306), (92, y, 298)], [(4, 4), (9, 9), (19, 19), (26, 26)], ref=(1, 0, 0), seg=28); ball(p, LUCE, (92, y, 300), 7, seg=16, ring=10)
    return p


FMT = {"R": (Mat((0.30, 0.028, 0.02), 0.85, 0.0, edge=(0.4, 0.2, 0.17), var=0.25), Mat((0.75, 0.12, 0.06), 0.8, 0.0, var=0.15), Mat((0.03, 0.018, 0.02), 0.85, 0.0, var=0.15), Mat((0.72, 0.7, 0.68), 0.85, 0.0, var=0.12)),
       "O": (Mat((0.09, 0.12, 0.2), 0.85, 0.0, edge=(0.3, 0.33, 0.4), var=0.2), Mat((0.6, 0.63, 0.7), 0.8, 0.0, var=0.12), Mat((0.025, 0.032, 0.055), 0.85, 0.0, var=0.15), Mat((0.82, 0.82, 0.82), 0.8, 0.0, var=0.1)),
       "V": (Mat((0.03, 0.1, 0.04), 0.85, 0.0, edge=(0.2, 0.32, 0.2), var=0.25), Mat((0.2, 0.55, 0.12), 0.8, 0.0, var=0.15), Mat((0.01, 0.025, 0.014), 0.85, 0.0, var=0.15), Mat((0.68, 0.72, 0.64), 0.85, 0.0, var=0.12))}


def _soldato(p, m, m2, y, z, s, x):
    """Un fante di spalle: elmo, spalle, cappotto, fucile."""
    def q(L): return [(y + a * s, z + b * s) for a, b in L]
    lastra(p, m, q([(-11, 0), (-13, 22), (-12, 40), (-7, 47), (7, 47), (12, 40), (13, 22), (11, 0)]), x, x + 2.2)
    lastra(p, m, q([(6 * math.cos(a), 53 + 6.4 * math.sin(a)) for a in np.linspace(0, 2 * PI, 14, False)]), x + 1, x + 3.4)
    lastra(p, m2, q([(-9, 53), (-7, 59), (0, 62.4), (7, 59), (9, 53)]), x + 2, x + 4.4); striscia(p, m2, q([(9, 18)])[0], q([(15, 74)])[0], 1.3 * s, 0.7 * s, x + 1.6, x + 3.4)


def Manifesto(f):
    """Largo 170, alto 250, dietro a x = 0: la carta, il bordo, il disegno a strati. In basso resta la fascia per il nome (la scrive il gioco)."""
    p = Pezzo(); BG, CH, SC, BI = FMT[f]; W, H = 85.0, 250.0
    E = [(-W, 6), (-W + 1, 90), (-W - 1, 170), (-W + 2, H - 14), (-W + 15, H - 2), (-20, H), (40, H - 1), (W - 2, H), (W, 150), (W - 2, 60), (W - 9, 9), (W - 26, 0), (10, 2), (-50, 0)]
    lastra(p, CARTA, E, 0, 1.4)
    lastra(p, BG, [(-W + 8, 52), (-W + 8, H - 18), (W - 8, H - 18), (W - 8, 52)], 1.2, 2.2); lastra(p, SC, [(-W + 8, 12), (-W + 8, 48), (W - 14, 48), (W - 14, 12)], 1.2, 2.4)
    for y in (-W + 5, W - 5): striscia(p, SC, (y, 12), (y, H - 14), 0.8, 0.8, 1.2, 2)
    for y, z in ((-W + 7, H - 8), (W - 7, H - 7), (-W + 6, 7), (W - 14, 8)): cyl(p, M["ferro"], (1, y, z), (4, y, z), 2.4, 1.6, 10)   # i chiodi
    def arco(cy, cz, r, a0=0, a1=2 * PI, n=40, k=1.0): return [(cy + r * math.cos(a), cz + r * k * math.sin(a)) for a in np.linspace(a0, a1, n, a1 - a0 < 6)]
    def raggi(cy, cz, r0, n, m, a0=0.0, a1=2 * PI):
        for k in range(n):
            a = a0 + (a1 - a0) * (k + 0.5) / n; d = V(math.cos(a), math.sin(a)); t = 400.0
            for w, lim in ((d[0], W - 9 - cy if d[0] > 0 else -W + 9 - cy), (d[1], H - 19 - cz if d[1] > 0 else 53 - cz)):
                if abs(w) > 1e-6: t = min(t, lim / w)
            if t > r0 + 8: striscia(p, m, V(cy, cz) + d * r0, V(cy, cz) + d * (t - 3), r0 * 0.05, t * (a1 - a0) / n * 0.2, 2, 3.2)
    if f == "R":   # l'occhio che guarda, la torre, tre fanti in marcia
        raggi(0, 172, 44, 26, CH)
        occhio = [(-52, 172), (-34, 190), (-14, 199), (14, 199), (34, 190), (52, 172), (34, 154), (14, 145), (-14, 145), (-34, 154)]
        lastra(p, SC, [(y * 1.13, 172 + (z - 172) * 1.2) for y, z in occhio], 3, 5); lastra(p, BI, occhio, 4.6, 6.4); lastra(p, CH, arco(0, 172, 23), 6, 8); lastra(p, SC, arco(0, 172, 15), 7.6, 9); lastra(p, SC, [(0, 192), (5, 172), (0, 152), (-5, 172)], 8.6, 10); lastra(p, BI, arco(7, 180, 3.6, n=14), 9.6, 10.8)
        for y, h in ((-66, 34), (-48, 52), (-34, 28), (38, 40), (54, 62), (69, 30)): lastra(p, SC, [(y - 8, 53), (y - 8, 53 + h), (y, 60 + h), (y + 8, 53 + h), (y + 8, 53)], 3, 5)
        for y, s in ((-32, 0.86), (32, 0.86), (0, 1.12)): _soldato(p, SC, CH, y, 53, s, 5 if s < 1 else 7.4)
    elif f == "O":   # l'angelo: l'aureola a raggi, sei ali, la spada di luce
        raggi(0, 178, 40, 36, CH); lastra(p, CH, arco(0, 190, 29), 3, 4.6); lastra(p, BG, arco(0, 190, 24), 4.4, 5)
        for s in SY:
            for b, (z0, a0, a1, n, r) in enumerate(((132, -48, 0, 8, 60), (146, -4, 38, 9, 72), (158, 34, 74, 8, 74))):
                for k in range(n):
                    a = math.radians(a0 + (a1 - a0) * k / (n - 1)); l = r * (0.78 + 0.22 * math.sin(PI * k / (n - 1))); q = V(s * 8, z0); e = q + V(s * math.cos(a), math.sin(a)) * l; e[0] = max(-W + 12, min(W - 12, e[0])); e[1] = min(e[1], H - 24)
                    d = unit(e - q); nn = V(-d[1], d[0]); lastra(p, BI if (k + b) % 2 else CARTA, [q - nn * 1.6, q + (e - q) * 0.55 - nn * 4.2, e - d * 6 - nn * 3.4, e, e - d * 6 + nn * 3.4, q + (e - q) * 0.55 + nn * 4.2, q + nn * 1.6], 4 + b * 0.9 + k * 0.06, 5.4 + b * 0.9 + k * 0.06)
        lastra(p, BI, [(-24, 54), (-15, 104), (-13, 140), (-17, 158), (-6, 169), (6, 169), (17, 158), (13, 140), (15, 104), (24, 54)], 7, 9)
        for y in (-13, -6, 0, 6, 13): striscia(p, CH, (y, 56), (y * 0.42, 138), 0.9, 0.5, 8.6, 9.8)
        lastra(p, SC, arco(0, 184, 12, k=1.25), 8, 10); lastra(p, BI, [(0, 199), (8, 188), (6, 174), (0, 168), (-6, 174), (-8, 188)], 9.6, 11.4); lastra(p, SC, [(-4.6, 184), (0, 182.6), (4.6, 184), (0, 185.4)], 11.2, 12)
        lastra(p, CARTA, [(0, 60), (3.4, 70), (3.4, 128), (-3.4, 128), (-3.4, 70)], 10, 12.4); lastra(p, SC, [(-13, 128), (-13, 132), (13, 132), (13, 128)], 10, 12.6); lastra(p, SC, [(-2, 132), (-2, 146), (2, 146), (2, 132)], 10, 12.6)
    else:   # la regina: mandibole, sei occhi, corna; sotto le uova e i soldatini
        raggi(0, 166, 50, 18, CH); lastra(p, CH, arco(0, 166, 52), 3, 4.2); lastra(p, BG, arco(0, 166, 47), 4, 4.8)
        for s in SY:
            loft(p, BI, [(6, s * 15, 200), (8, s * 36, 218), (8, s * 44, 206), (8, s * 38, 190)], [(4, 2.4), (3.4, 2.2), (2.4, 1.6), (0.4, 0.4)], ref=(0, 1, 0), seg=12)
            loft(p, BI, [(9, s * 15, 141), (11, s * 30, 122), (11, s * 24, 102), (11, s * 6, 92)], [(6, 3), (5.4, 3), (3.6, 2.2), (0.4, 0.4)], ref=(0, 1, 0), seg=14)
            for k in range(3): lastra(p, BI, [(s * (26 - k * 5), 108 - k * 5), (s * (17 - k * 4), 111 - k * 5), (s * (22 - k * 4), 102 - k * 4)][::s], 10, 12.4)
            for k, (z, l) in enumerate(((168, 66), (150, 68), (134, 60))): tube(p, SC, [(5, s * 22, z), (6, s * (22 + l * 0.42), z + 24 - k * 8), (6, s * min(74, 22 + l * 0.8), z - 6 - k * 6), (6, s * min(75, 26 + l * 0.8), z - 40 - k * 5)], 3, 1.2, 8, 16)
        lastra(p, SC, [(0, 212), (20, 204), (32, 180), (27, 152), (14, 136), (0, 130), (-14, 136), (-27, 152), (-32, 180), (-20, 204)], 5, 8); lastra(p, BG, [(0, 206), (10, 196), (7, 160), (0, 142), (-7, 160), (-10, 196)], 7.6, 9.6)
        for s in SY:
            for y, z, r in ((18, 178, 6.6), (12, 164, 4.4), (22, 164, 3.4)): lastra(p, CH, arco(s * y, z, r, n=18, k=1.25), 8, 10.4); lastra(p, SC, arco(s * y, z, r * 0.4, n=10, k=1.7), 10, 11.4)
        for k, (y, z, r) in enumerate(((-57, 68, 11), (-34, 65, 9), (57, 68, 11), (35, 65, 9), (-66, 90, 7), (66, 90, 7), (0, 68, 12))): lastra(p, CH, arco(y, z + 3, r, n=22, k=1.35), 5, 7.6); lastra(p, SC, arco(y, z + 1, r * 0.55, n=14, k=1.4), 7.2, 8.6); lastra(p, BI, arco(y - r * 0.35, z + r * 0.75, r * 0.16, n=8), 7.4, 8.6)
    return p


def Banco():
    """Il banco dell'arruolamento: assi, gambe, bandiera davanti, scheda, timbro, elmetto, lampada."""
    p = Pezzo()
    for k in range(6): box(p, LEGNO, (-30 + k * 12, RNG.normal(), 84), (11.4, 186, 5), bev=0.12)
    for x in (-28, 28):
        for y in (-80, 80): box(p, LEGNO, (x, y, 41), (9, 9, 82), bev=0.12)
        box(p, LEGNO, (x, 0, 72), (5, 160, 12), bev=0.12)
    for k in range(5): box(p, LEGNO, (32, -64 + k * 32, 42), (3, 30.5, 62), bev=0.12)
    for k, (x, y, a) in enumerate(((2, -10, 4), (-4, -16, -9), (8, 34, 12))): box(p, CARTA, (x, y, 87 + k * 0.4), (30, 22, 0.5), R=rot(0, a, 0), bev=0.1)
    for k in range(6): box(p, NERO, (-8 + k * 3.6, -10, 88.2), (0.6, 15, 0.12), R=rot(0, 4, 0), bev=0.1)
    cyl(p, LEGNO, (10, 10, 87), (10, 10, 90), 5, 5, 20); cyl(p, NERO, (10, 10, 90), (10, 10, 97), 2, 1.6, 14); ball(p, LEGNO, (10, 10, 100), 3.6, seg=18, ring=12); box(p, NERO, (-6, 14, 87.8), (12, 17, 2.4), bev=0.2)
    shell(p, ACC, (-6, 66, 88), (17, 14, 15), (0, 359.9), (4, 90), 1.2, NERO, 1.0, 34, 12)
    cyl(p, NERO, (-16, -66, 86), (-16, -66, 89), 11, 10, 24); tube(p, NERO, [(-16, -66, 88), (-24, -68, 112), (-6, -62, 134), (8, -56, 130)], 1.5, 1.5, 10, 20)
    loft(p, NERO, [(6, -57, 134), (9, -55, 129), (12, -53, 122)], [(3, 3), (7, 7), (13, 13)], ref=(1, 0, 0), seg=22); ball(p, LUCE, (11, -54, 124), 4.4, seg=14, ring=8)
    for k in range(5): box(p, (CUOIO, NERO, FMT["R"][0])[k % 3], (-18, 26 + k * 0.6, 88 + k * 3.4), (24, 17, 3.2), R=rot(0, RNG.normal() * 9, 0), bev=0.15)
    return p


# ---- (le scene vive dei manifesti: cosa succede passandoci sopra il cursore) ----
CHIT = Mat((0.02, 0.075, 0.028), 0.22, 0.35, edge=(0.12, 0.4, 0.12), var=0.35)
CHIT2 = Mat((0.05, 0.16, 0.045), 0.28, 0.25, edge=(0.2, 0.55, 0.15), var=0.3)
OCCV = Mat((0.55, 1.0, 0.25), 0.3, 0.0, glow=0.75, var=0.0)
PIUM = Mat((0.86, 0.88, 0.92), 0.85, 0.0, edge=(0.95, 0.96, 1.0), var=0.08)
PERLA = Mat((0.8, 0.88, 1.0), 0.3, 0.0, glow=0.7, var=0.0)


def Insetto():
    p = Pezzo()   # un coleottero, il muso verso +X, le zampe sul piano Z=0
    loft(p, CHIT, [(-6.6, 0, 2.0), (-5.2, 0, 2.6), (-2.2, 0, 3.0), (0.6, 0, 2.8), (1.8, 0, 2.4)], [(0.5, 0.4), (2.3, 1.5), (3.3, 2.0), (2.7, 1.8), (1.6, 1.2)], ref=(0, 0, 1), seg=18)
    loft(p, CHIT2, [(1.2, 0, 2.5), (2.6, 0, 2.7), (4.2, 0, 2.3)], [(1.9, 1.3), (2.2, 1.5), (1.3, 0.9)], ref=(0, 0, 1), seg=16)
    ball(p, CHIT, (5.0, 0, 2.1), 1.35, seg=14, ring=10)
    box(p, CHIT2, (-2.4, 0, 4.75), (7.6, 0.28, 0.5), bev=0.1)
    for s in (-1, 1):
        ball(p, OCCV, (5.6, s * 0.95, 2.6), 0.5, seg=10, ring=6)
        spike(p, CHIT, (6.0, s * 0.5, 1.7), (7.9, s * 0.25, 1.2), 0.35)
        tube(p, CHIT, [(5.6, s * 0.5, 2.9), (7.6, s * 1.6, 4.2), (9.4, s * 3.2, 3.8)], 0.14, 0.07, 6, 8)
        for k in range(3): ball(p, OCCV, (-0.6 - k * 1.9, s * 1.7, 4.3 - k * 0.28), 0.42, seg=8, ring=6)
        for k, (x, dx) in enumerate(((3.0, 2.6), (0.8, 0.3), (-2.0, -3.0))):
            tube(p, CHIT, [(x, s * 1.6, 2.0), (x + dx * 0.55, s * 4.1, 3.6), (x + dx, s * 5.9, 1.2), (x + dx * 1.35, s * 7.0, 0.1)], 0.36, 0.14, 7, 12)
    return p


def Piuma():
    p = Pezzo()   # il calamo lungo X, il vessillo a barbe
    P = lambda t: np.array([-13 + 27 * t, 0, 2.2 * math.sin(t * math.pi) + 0.0])
    tube(p, PIUM, [tuple(P(t)) for t in np.linspace(0, 1, 7)], 0.42, 0.1, 6, 14)
    for k in range(20):
        t = 0.2 + 0.8 * k / 19; w = 4.6 * math.sin(min(1.0, 0.12 + t * 0.95) * math.pi) ** 0.6 * (1.0 if k % 6 else 0.8) + 0.5
        a = P(t)
        for s in (-1, 1): box(p, PIUM, (a[0] + w * 0.32, s * w * 0.5, a[2] - 0.35), (1.75, w * 1.1, 0.16), R=rot(s * -9, 0, s * 33) , bev=0.04)
    return p


def Aureola():
    p = Pezzo()   # nel piano YZ: due anelli e i raggi
    for r, t in ((104, 1.5), (92, 0.6)):
        tube(p, PERLA, [(0, r * math.cos(a), r * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 65)], t, t, 8, 128)
    for k in range(48):
        a = 2 * math.pi * k / 48; r0 = 109; r1 = (150, 122, 134, 122)[k % 4]
        spike(p, PERLA, (0, r0 * math.cos(a), r0 * math.sin(a)), (0, r1 * math.cos(a), r1 * math.sin(a)), 1.5 if k % 4 == 0 else 0.8)
    return p


def Drone():
    p = Pezzo()   # guarda verso +X
    loft(p, NERO, [(-11, 0, 0), (-8, 0, 0.5), (0, 0, 1), (7, 0, 0.5), (10, 0, 0)], [(3, 2.6), (6.5, 4.6), (8, 5.4), (6.5, 4.8), (4, 3.6)], ref=(0, 0, 1), seg=20)
    cyl(p, ACC, (8, 0, 0), (12.5, 0, 0), 4.2, 3.6, 20); ball(p, OLOR, (12.6, 0, 0), 2.7, seg=16, ring=10)
    box(p, FMT["R"][1], (-1, 0, 6.2), (9, 2.2, 0.8), bev=0.15)
    for x in (-1, 1):
        for y in (-1, 1):
            c = (x * 13, y * 15, 4.5)
            tube(p, ACC, [(x * 5, y * 6, 2.5), (x * 9, y * 11, 4.5), c], 1.2, 0.9, 8, 10)
            cyl(p, NERO, (c[0], c[1], 2.8), (c[0], c[1], 6.4), 1.8, 1.5, 12)
            tube(p, ACC, [(c[0] + 8.4 * math.cos(a), c[1] + 8.4 * math.sin(a), 6) for a in np.linspace(0, 2 * math.pi, 25)], 0.65, 0.65, 6, 40)
            box(p, NERO, (c[0], c[1], 6.7), (15.4, 1.1, 0.22), R=rot(0, 40 * x * y, 0), bev=0.05)
            ball(p, SPIA, (c[0], c[1], 7.4), 0.7, seg=8, ring=6)
    for s in (-1, 1): cyl(p, ACC, (1, s * 5, -4), (13, s * 5, -4), 1.1, 0.9, 12)
    return p


# ---- (la campagna: una strada in guerra) ----
CEM = [Mat((0.105 + 0.012 * k, 0.098 + 0.011 * k, 0.092 + 0.01 * k), 0.92, 0.0, edge=(0.26, 0.24, 0.22), var=0.4, crack=(0.03, 0.03, 0.03)) for k in range(3)]
FANGO = Mat((0.06, 0.05, 0.043), 0.85, 0.0, edge=(0.13, 0.11, 0.1), var=0.55)
BRACE = Mat((1.0, 0.3, 0.07), 0.4, 0.0, glow=0.55, var=0.0)
CRATERI = ((-300, 120, 210), (-900, -330, 260), (-1500, 200, 300), (-2300, -150, 330), (350, -420, 170), (-3200, 260, 380), (-700, 620, 200), (-4200, -300, 360), (150, 520, 150))


def quota(x, y):
    h = 26 * noise.noise(Vector((x * 0.004, y * 0.004, 3))) + 9 * noise.noise(Vector((x * 0.017, y * 0.017, 8))) + 3.5 * noise.noise(Vector((x * 0.06, y * 0.06, 1)))
    for cx, cy, r in CRATERI:
        d = math.hypot(x - cx, y - cy) / r
        if d < 1.7: h += r * (-0.34 * max(0.0, 1 - d * d) + 0.13 * math.exp(-((d - 1.05) / 0.2) ** 2))
    return h + 60 * max(0.0, (abs(y) - 780) / 400.0)


def Fronte():
    p = Pezzo(); X0, X1, Y1 = -5600.0, 1500.0, 1500.0
    def suolo(u, v):
        x = X0 + (X1 - X0) * u; y = -Y1 + 2 * Y1 * v; return V(x, y, quota(x, y)), V(0, 0, 1)
    grid_plate(p, FANGO, suolo, 210, 100, 14)
    # i palazzi sventrati ai lati: pilastri, solai, davanzali; la cima e' rotta e dentro qualcosa brucia
    for s in SY:
        x = 900.0; n = 0
        while x > -5400:
            W = 5 + RNG.randint(3); bay = 250.0; piani = 3 + RNG.randint(5); y0 = s * (880 + 90 * RNG.rand()); k0 = RNG.rand() * 90; m = CEM[RNG.randint(3)]
            for i in range(W):
                xa = x - i * bay
                alto = piani * (0.62 + 0.75 * noise.noise(Vector((xa * 0.0031 + k0, s * 5, 2)))) + 0.6
                for f in range(piani):
                    z = 30 + f * 300
                    if f > alto: break
                    rotto = f > alto - 1
                    h = 300 * (0.35 + 0.5 * RNG.rand()) if rotto else 300
                    box(p, m, (xa, y0, z + h / 2), (58, 62, h), R=rot(0, RNG.normal() * (3 if rotto else 0.4), 0), bev=0.1)
                    if rotto:
                        for q in range(3): tube(p, M["ferro"], [(xa - 18 + q * 18, y0, z + h - 10), (xa - 18 + q * 18 + RNG.normal() * 8, y0 + RNG.normal() * 9, z + h + 40), (xa - 18 + q * 18 + RNG.normal() * 40, y0 + RNG.normal() * 40, z + h + 80 + 40 * RNG.rand())], 1.4, 1.1, 5, 8)
                        continue
                    if RNG.rand() < 0.86: box(p, m, (xa - bay / 2, y0 + s * 6, z + 46), (bay - 56, 34, 92), bev=0.06)
                    if RNG.rand() < 0.35: box(p, m, (xa - bay / 2 + RNG.normal() * 30, y0 + s * 8, z + 190), (bay * (0.35 + 0.4 * RNG.rand()), 26, 200), bev=0.05)
                    sol = 420 * (0.5 + 0.5 * RNG.rand()); box(p, CEM[0], (xa - bay / 2, y0 + s * sol / 2, z + 288), (bay + 6, sol, 26), R=rot(0, 0, -s * RNG.rand() * (14 if RNG.rand() < 0.25 else 1)), bev=0.05)
                    if RNG.rand() < 0.16: box(p, BRACE, (xa - bay / 2, y0 + s * 330, z + 130), (bay - 70, 8, 220), bev=0.05)
                # il muro di fondo, che chiude la vista
                box(p, NERO, (xa - bay / 2, y0 + s * 440, 30 + min(alto, piani) * 150), (bay + 4, 30, min(alto, piani) * 300), bev=0.05)
            x -= W * bay + 160 + 190 * RNG.rand(); n += 1
    # macerie: a mucchi sotto i palazzi, sparse in mezzo
    for k in range(900):
        x = X0 + 400 + (X1 - X0 - 500) * RNG.rand(); lato = RNG.rand() < 0.8; y = (RNG.choice(SY) * (610 + 330 * RNG.rand() ** 0.6)) if lato else RNG.uniform(-560, 560); t = (14 + 74 * RNG.rand() ** 3) * (1.0 if lato else 0.55)
        box(p, CEM[k % 3] if k % 4 else MATT[k % 4], (x, y, quota(x, y) + t * 0.2 + (60 * RNG.rand() ** 2 if lato else 0)), (t * 1.7, t * 1.15, t * 0.8), R=rot(*(RNG.rand(3) * 90 - 45)), bev=0.12)
    for k in range(16):   # travi e lastre storte
        x = RNG.uniform(-4500, 900); y = RNG.choice(SY) * RNG.uniform(480, 760); L = RNG.uniform(200, 460); R = rot(RNG.uniform(-38, 38), RNG.uniform(0, 180), RNG.uniform(-20, 20))
        box(p, M["ferro"] if k % 2 else CEM[1], (x, y, quota(x, y) + 60), (L, 26, 22) if k % 2 else (L, 150, 20), R=R, bev=0.06)
    # la trincea: cavalli di frisia e filo spinato
    for k, (x, y) in enumerate(((-520, -420), (-620, -90), (-560, 330), (-1750, 80), (-1850, 460))):
        z = quota(x, y) + 45
        for a in (45, -45, 0): box(p, M["ferro"], (x, y, z), (15, 15, 170), R=rot(35 if a else 0, k * 37 + a * 2, a), bev=0.1)
    for s in (0, 1):
        t = np.linspace(0, 2 * PI * 26, 360); tube(p, M["ferro"], [V(-640 + 34 * math.cos(a) + s * 50, -560 + 1120 * a / t[-1], quota(-640, -560 + 1120 * a / t[-1]) + 34 + 32 * math.sin(a)) for a in t], 0.9, 0.9, 4, 360)
    # pali della luce piegati, coi fili
    for k, (x, y, inc) in enumerate(((300, -640, 6), (-800, -650, 14), (-1900, -660, -9), (-700, 650, -16), (-2600, 640, 11))):
        b = V(x, y, quota(x, y)); c = b + V(math.sin(inc / 57.3) * 620, 0, math.cos(inc / 57.3) * 620); cyl(p, NERO, tuple(b), tuple(c), 9, 5, 10); box(p, NERO, tuple(c - V(0, 0, 40)), (10, 190, 9), bev=0.08)
        tube(p, NERO, [tuple(c), tuple((c + b) / 2 + V(60, 30, 0)), tuple(b + V(120, 60, 8))], 1.0, 1.0, 4, 14)
    return p


def Cielo():
    p = Pezzo(); RR, NU, NV = 7400.0, 150, 60   # la volta: braci all'orizzonte, fumo, blu in alto
    def volta(u, v):
        a = math.radians(-112 + 224 * u); z = -500 + 6200 * v; r = RR * (1 - 0.18 * v * v); return V(-r * math.cos(a) + 600, r * math.sin(a), z), V(math.cos(a), -math.sin(a), 0)
    grid_plate(p, Mat((1, 1, 1), 0.95, 0.0, glow=0.42, var=0.0), volta, NU, NV, 10)
    C = p.c[-1]; P = p.v[-1]
    for i in range(len(P)):
        x, y, z = P[i]; h = max(0.0, min(1.0, z / 5000.0)); a = y * 0.0006
        nb = 0.5 + 0.5 * noise.noise(Vector((y * 0.0007, z * 0.0016, 4))) + 0.28 * noise.noise(Vector((y * 0.0024, z * 0.005, 9)))
        fuoco = math.exp(-h * 7.0) * (0.7 + 0.5 * noise.noise(Vector((y * 0.0011, 1, 1))))
        c = V(0.03, 0.05, 0.085) * (1 - h) + V(0.008, 0.014, 0.03) * h + V(0.62, 0.17, 0.05) * fuoco
        nuvola = max(0.0, min(1.0, (nb - 0.42) * 2.6)) * (0.25 + 0.75 * min(1.0, h * 4)); C[i] = np.clip(c * (1 - 0.75 * nuvola) + V(0.2, 0.06, 0.028) * nuvola * math.exp(-h * 3.2) * 0.6, 0, 1)
    # la citta' lontana, nera contro il fuoco
    for k in range(90):
        a = math.radians(RNG.uniform(-62, 62)); r = RNG.uniform(6100, 6900); w = RNG.uniform(120, 360); H = RNG.uniform(300, 1500) * (1.0 if k % 5 else 1.6)
        box(p, NERO, (-r * math.cos(a) + 600, r * math.sin(a), H / 2 - 100), (w, w * RNG.uniform(0.6, 1.2), H), R=rot(0, RNG.uniform(0, 40), RNG.normal() * 3), bev=0.05, taper=RNG.uniform(0.7, 1.0))
    return p


# ---- (la scheda di arruolamento: dietro al muro che crolla c'e' il pianeta della fazione) ----
FERRO2 = Mat((0.075, 0.07, 0.07), 0.55, 0.55, edge=(0.28, 0.26, 0.25), var=0.3)
ROSSO = Mat((0.33, 0.035, 0.022), 0.6, 0.15, edge=(0.45, 0.24, 0.2), var=0.25)
FARO = Mat((1.0, 0.5, 0.3), 0.4, 0.0, glow=0.7, var=0.0)
MARMO = Mat((0.62, 0.63, 0.66), 0.45, 0.0, edge=(0.85, 0.85, 0.86), var=0.12, crack=(0.3, 0.32, 0.38))
MARMO2 = Mat((0.42, 0.45, 0.52), 0.5, 0.0, edge=(0.75, 0.77, 0.8), var=0.16)
VETRO = Mat((0.45, 0.68, 1.0), 0.3, 0.0, glow=0.5, var=0.0)
NUBE = Mat((0.8, 0.84, 0.92), 0.95, 0.0, glow=0.12, var=0.12)
CARNE = Mat((0.05, 0.075, 0.04), 0.42, 0.0, edge=(0.13, 0.2, 0.09), var=0.5)
OSSO = Mat((0.3, 0.3, 0.2), 0.55, 0.0, edge=(0.5, 0.5, 0.36), var=0.35, crack=(0.05, 0.07, 0.03))
ACIDO = Mat((0.35, 1.0, 0.12), 0.35, 0.0, glow=0.55, var=0.1)


def Terra():
    """La piazza d'armi dei Seguaci: lastre di cemento, hangar, la torre con l'Occhio in fondo."""
    p = Pezzo()
    for i in range(24):
        for j in range(-9, 10):
            x = 700 - i * 330 - 165; y = j * 330; box(p, CEM[(i * 7 + j * 3) % 3], (x, y, -16 + RNG.normal() * 1.2), (322, 322, 32), R=rot(RNG.normal() * 0.25, 0, RNG.normal() * 0.25), bev=0.03)
    for s in SY:   # le strisce della sfilata, i lampioni, le recinzioni
        for i in range(20): box(p, ROSSO, (560 - i * 330, s * 560, 1.2), (190, 26, 3), bev=0.05)
        for i in range(5):
            x = -900 - i * 1150; y = s * 1050
            cyl(p, FERRO2, (x, y, 0), (x, y, 900), 20, 12, 12); box(p, FERRO2, (x, y - s * 40, 910), (70, 260, 60), bev=0.1)
            for k in (-1, 0, 1): cyl(p, FARO, (x + 30, y - s * 40 + k * 80, 905), (x + 48, y - s * 40 + k * 80, 895), 30, 30, 18)
    # gli hangar: centine, portoni, la luce rossa dentro
    for s in SY:
        for h in range(3):
            x0 = -1700 - h * 1750; y0 = s * 1850; R0 = 620.0
            for k in range(8):
                xa = x0 - k * 200; tube(p, FERRO2, [(xa, y0 + R0 * math.cos(a), R0 * 1.05 * math.sin(a)) for a in np.linspace(0, PI, 15)], 26, 26, 8, 30)
            def tetto(u, v):
                a = PI * v; return V(x0 - 1400 * u, y0 + (R0 - 14) * math.cos(a), (R0 - 14) * 1.05 * math.sin(a)), V(0, math.cos(a), math.sin(a))
            grid_plate(p, ROSSO if h == 1 else M["ferro"], tetto, 15, 34, 16)
            box(p, FARO, (x0 - 1200, y0, 250), (20, 900, 40), bev=0.1); box(p, NERO, (x0 - 1380, y0, 300), (20, 1180, 600), bev=0.02)
    # la torre: tronco di piramide a gradoni, costole, l'Occhio
    tx = -7600.0
    for k in range(7):
        w = 2500 - k * 300; box(p, NERO if k % 2 else FERRO2, (tx, 0, 115 + k * 230), (w, w * 1.25, 236), bev=0.02, taper=0.9)
        for j in range(-4, 5): box(p, FERRO2, (tx + w * 0.5, j * w * 0.13, 115 + k * 230), (90, 50, 222), bev=0.05)
        for j in range(-6, 7):
            if RNG.rand() < 0.5: box(p, FARO, (tx + w * 0.5 + 6, j * w * 0.085 + 30, 70 + k * 230 + RNG.uniform(0, 90)), (16, 34, 16), bev=0.1)
    for s in SY: loft(p, FERRO2, [(tx + 100, s * 640, 1450), (tx + 160, s * 900, 1950), (tx + 100, s * 700, 2600), (tx, s * 420, 2950)], [(120, 100), (105, 80), (70, 60), (12, 12)], ref=(1, 0, 0), seg=16)
    ball(p, NERO, (tx, 0, 2080), 500, seg=48, ring=30); ball(p, FARO, (tx + 170, 0, 2080), 385, seg=48, ring=30); ball(p, NERO, (tx + 540, 0, 2080), 1, R=np.diag((120, 80, 270)), seg=30, ring=20)
    # casse, bidoni, rastrelliere: la roba della piazza
    for k in range(46):
        s = RNG.choice(SY); x = RNG.uniform(-3200, -250); y = s * RNG.uniform(700, 960); t = RNG.uniform(60, 130)
        box(p, ROSSO if k % 4 == 0 else FERRO2, (x, y, t * 0.4), (t * 1.5, t, t * 0.8), R=rot(0, RNG.uniform(-25, 25), 0), bev=0.07)
        if k % 3 == 0: box(p, FERRO2, (x, y, t * 0.8 + 26), (t, t * 0.7, 52), R=rot(0, RNG.uniform(-40, 40), 0), bev=0.07)
    return p


def Corona():
    """La terrazza dei Fedeli sopra le nuvole: marmo, colonne, cattedrali altissime."""
    p = Pezzo()
    for i in range(9):
        for j in range(-5, 6):
            x = 700 - i * 230 - 115; y = j * 230
            if x < -1150 and RNG.rand() < 0.35: continue
            box(p, MARMO if (i + j) % 2 else MARMO2, (x, y, -14), (226, 226, 28), bev=0.03)
    box(p, MARMO2, (-200, 0, -150), (1900, 2560, 240), bev=0.02)
    for k in range(60): t = RNG.uniform(30, 150); box(p, MARMO2, (-1200 - RNG.rand() ** 2 * 700, RNG.uniform(-1300, 1300), -60 - RNG.rand() * 260), (t * 1.4, t, t), R=rot(*(RNG.rand(3) * 90)), bev=0.1)
    # la balaustra e le colonne con gli archi ai lati
    for s in SY:
        for i in range(16): cyl(p, MARMO, (480 - i * 100, s * 1080, 0), (480 - i * 100, s * 1080, 78), 15, 11, 12)
        box(p, MARMO, (-270, s * 1080, 88), (1620, 48, 22), bev=0.15)
        for i in range(4):
            x = 250 - i * 440; y = s * 860
            box(p, MARMO, (x, y, 24), (130, 130, 48), bev=0.1); cyl(p, MARMO, (x, y, 40), (x, y, 760), 44, 36, 24); box(p, MARMO, (x, y, 790), (130, 130, 60), bev=0.1)
            for a in np.linspace(0, 2 * PI, 12, False): cyl(p, MARMO2, (x + 42 * math.cos(a), y + 42 * math.sin(a), 50), (x + 34 * math.cos(a), y + 34 * math.sin(a), 750), 4.5, 4, 6)
            if i < 3: tube(p, MARMO, [(x - 220 + 190 * math.cos(a), y, 810 + 190 * math.sin(a)) for a in np.linspace(0, PI, 13)], 34, 34, 10, 26)
    # il mare di nuvole
    def mare(u, v):
        x = -900 - 9000 * u ** 1.3; y = -9000 + 18000 * v; q = Vector((x * 0.0009, y * 0.0009, 2)); r = Vector((x * 0.003, y * 0.003, 6))
        return V(x, y, -620 + 420 * abs(noise.noise(q)) + 190 * abs(noise.noise(r)) + 70 * noise.noise(r * 2.7) - 200 * math.exp(-((x + 900) / 500) ** 2)), V(0, 0, 1)
    grid_plate(p, NUBE, mare, 130, 190, 30)
    # le cattedrali: guglie, contrafforti, vetrate accese
    for (x, y, h, w) in ((-3300, -1500, 2700, 420), (-3700, 1650, 3300, 480), (-5600, -3300, 4300, 640), (-6100, 3100, 3900, 620), (-7200, -700, 5600, 820), (-5000, 900, 2100, 340)):
        z = -700.0
        box(p, MARMO, (x, y, z + h * 0.28), (w * 1.5, w, h * 0.56), bev=0.03)
        for s in SY:
            for t in SY:
                a = V(x + t * w * 0.72, y + s * w * 0.5); cyl(p, MARMO2, (a[0], a[1], z), (a[0], a[1], z + h * 0.68), w * 0.13, w * 0.1, 10); cyl(p, MARMO, (a[0], a[1], z + h * 0.68), (a[0], a[1], z + h * 0.86), w * 0.13, 2, 10)
            for k in range(4): box(p, VETRO, (x - w * 0.5 + k * w * 0.33, y + s * w * 0.5, z + h * 0.34), (w * 0.13, 12, h * 0.26), bev=0.2)
        for k in range(3): box(p, VETRO, (x + w * 0.755, y + (k - 1) * w * 0.28, z + h * 0.36), (12, w * 0.13, h * (0.3 if k == 1 else 0.22)), bev=0.2)
        cyl(p, MARMO, (x, y, z + h * 0.5), (x, y, z + h * 0.72), w * 0.36, w * 0.3, 14); cyl(p, MARMO2, (x, y, z + h * 0.72), (x, y, z + h * 1.12), w * 0.32, 3, 14)
        for r, zz in ((w * 0.42, z + h * 0.8), (w * 0.26, z + h * 0.95)): tube(p, VETRO, [(x + r * math.cos(a), y + r * math.sin(a), zz) for a in np.linspace(0, 2 * PI, 25)], w * 0.018, w * 0.018, 6, 40)
    return p


def Uovo():
    """Un uovo dei Fnord, alto 130: il guscio molle con le vene, la luce dentro."""
    p = Pezzo()
    ball(p, Mat((0.16, 0.42, 0.07), 0.25, 0.0, glow=0.22, var=0.5), (0, 0, 66), 1, R=np.diag((44, 44, 66)), seg=40, ring=28)
    for k in range(9):
        a0 = k * 2 * PI / 9; Q = []
        for t in np.linspace(0.02, 0.86, 14):
            a = a0 + 0.35 * math.sin(t * 7 + k); b = PI * t; Q.append((45.5 * math.sin(b) * math.cos(a), 45.5 * math.sin(b) * math.sin(a), 66 - 67.5 * math.cos(b)))
        tube(p, CARNE, Q, 5.5, 1.2, 7, 26)
    for k in range(6): a = k * PI / 3 + 0.3; tube(p, CARNE, [(30 * math.cos(a), 30 * math.sin(a), 20), (62 * math.cos(a), 62 * math.sin(a), 4), (100 * math.cos(a + 0.2), 100 * math.sin(a + 0.2), -4)], 7, 2, 7, 12)
    ball(p, ACIDO, (0, 0, 128), 8, seg=14, ring=10)
    return p


def quota2(x, y): return 34 * noise.noise(Vector((x * 0.002, y * 0.002, 5))) * min(1.0, abs(x + 300) / 600 + abs(y) / 700) + 9 * noise.noise(Vector((x * 0.011, y * 0.011, 2))) + 300 * max(0.0, (abs(y) - 1100) / 900.0) ** 1.6


def Ossario():
    """Dentro l'alveare dei Fnord: costole enormi, muscoli, fili, la luce acida che cola."""
    p = Pezzo()
    def suolo(u, v):
        x = 700 - 6800 * u; y = -2300 + 4600 * v; vena = abs(noise.noise(Vector((x * 0.0035, y * 0.0035, 7)))); return V(x, y, quota2(x, y) + 26 * max(0.0, 1 - vena * 9)), V(0, 0, 1)
    grid_plate(p, CARNE, suolo, 190, 130, 14)
    for i in range(9):   # le costole, che si chiudono in alto
        x = 100 - i * 700; k = 1.0 + 0.12 * math.sin(i * 2.1)
        for s in SY:
            Q = [(x + 60 * math.sin(i), s * 1500 * k, -60), (x - 40, s * 1560 * k, 700), (x - 90, s * 1260 * k, 1450), (x - 60, s * 640 * k, 1980), (x, s * 40, 2130)]
            loft(p, OSSO, Q, [(150, 110), (125, 95), (105, 80), (85, 65), (50, 45)], ref=(1, 0, 0), seg=16)
            for t in range(4): a = V(*Q[t]); b = V(*Q[t + 1]); q = a + (b - a) * 0.5; spike(p, OSSO, tuple(q), tuple(q + V(60, -s * 190, -60 + 40 * t)), 34)
            for t in range(3):
                a = V(*Q[1 + t % 3]) + V(0, 0, RNG.uniform(-150, 150)); tube(p, CARNE, [tuple(a), tuple(a + V(-350, s * 60, -190 - 50 * t)), tuple(a + V(-700, 0, 0))], 30, 24, 8, 22)
    # la parete della pelle, dietro le costole
    def pelle(u, v):
        a = PI * (0.02 + 0.96 * v); x = 500 - 6600 * u; r = 1 + 0.09 * noise.noise(Vector((x * 0.0016, a * 2.2, 3))) + 0.03 * noise.noise(Vector((x * 0.006, a * 9, 1))); return V(x, 1900 * math.cos(a) * r, 2350 * math.sin(a) * r - 80), V(0, -math.cos(a), -math.sin(a))
    grid_plate(p, Mat((0.035, 0.055, 0.028), 0.5, 0.0, edge=(0.1, 0.17, 0.06), var=0.6), pelle, 120, 90, 20)
    # vesciche accese e fili appesi
    for k in range(70):
        s = RNG.choice(SY); x = RNG.uniform(-5600, -300); a = RNG.uniform(0.1, 1.2); r = RNG.uniform(24, 90); ball(p, ACIDO, (x, s * 1820 * math.cos(a), 2250 * math.sin(a) - 60), r, seg=16, ring=12)
    for k in range(60):
        x = RNG.uniform(-5200, -500); y = RNG.uniform(-900, 900); z = 2080 - abs(y) * 0.5; L = RNG.uniform(200, 1100); tube(p, CARNE, [(x, y, z), (x + RNG.normal() * 30, y + RNG.normal() * 30, z - L * 0.5), (x + RNG.normal() * 40, y + RNG.normal() * 40, z - L)], 9, 3, 6, 10)
        if k % 3 == 0: ball(p, ACIDO, (x, y, z - L), 17, seg=12, ring=9)
    # in fondo, il nucleo che brilla
    ball(p, ACIDO, (-6300, 0, 900), 620, seg=40, ring=26)
    for k in range(14): a = k * 2 * PI / 14; tube(p, CARNE, [(-6000, 2000 * math.cos(a), 900 + 1300 * math.sin(a)), (-5850, 900 * math.cos(a + 0.3), 900 + 800 * math.sin(a + 0.3)), (-5680, 260 * math.cos(a + 0.8), 900 + 260 * math.sin(a + 0.8))], 120, 40, 10, 20)
    return p


def CieloDi(f):
    p = Pezzo(); RR = 11500.0
    def volta(u, v):
        a = math.radians(-105 + 210 * u); z = -2600 + 11500 * v; r = RR * (1 - 0.2 * v * v); return V(-r * math.cos(a) + 600, r * math.sin(a), z), V(math.cos(a), -math.sin(a), 0)
    grid_plate(p, Mat((1, 1, 1), 0.95, 0.0, glow=0.42, var=0.0), volta, 170, 70, 10)
    C = p.c[-1]; P = p.v[-1]
    for i in range(len(P)):
        x, y, z = P[i]; h = max(0.0, min(1.0, z / 8000.0)); n1 = noise.noise(Vector((y * 0.0004, z * 0.0011, 4))) + 0.5 * noise.noise(Vector((y * 0.0013, z * 0.0034, 9)))
        if f == "R":
            c = V(0.6, 0.16, 0.06) * (1 - h) ** 2.2 + V(0.09, 0.03, 0.035) * (1 - (1 - h) ** 2.2); c = c * (1 - 0.6 * max(0, min(1, n1 * 1.8 + 0.3)) * min(1, h * 3 + 0.2))
        else:
            c = V(0.62, 0.72, 0.86) * (1 - h) ** 1.6 + V(0.1, 0.2, 0.46) * (1 - (1 - h) ** 1.6); c = c + V(0.4, 0.4, 0.38) * max(0, min(1, n1 * 1.6 - 0.1)) * (1 - 0.5 * h)
        C[i] = np.clip(c, 0, 1)
    return p


def Concio():
    """Un pezzo del muro che crolla: largo 62, alto 52, sei mattoni e la malta rotta."""
    p = Pezzo(); box(p, MALTA, (-9, 0, 0), (12, 56, 46), bev=0.12)
    for j in range(4):
        for i in range(-1, 2):
            y = (i + 0.5 * (j & 1)) * 31 - 7
            if abs(y) > 30: continue
            box(p, MATT[(j * 3 + i) % 4], (RNG.normal() * 1.2, y, -19.5 + 13 * j), (13, 29, 11.4), R=rot(RNG.normal() * 1.5, RNG.normal() * 1.5, RNG.normal()), bev=0.14)
    return p


PEZZI = {"Sala": (Sala, 150000), "Tavolo": (Tavolo, 40000), "Mondo": (Mondo, 70000), "OloCampagna": (OloCampagna, 60000), "OloGuerra": (OloGuerra, 60000), "Muro": (Muro, 170000),
         "Manifesto_R": (lambda: Manifesto("R"), 30000), "Manifesto_O": (lambda: Manifesto("O"), 30000), "Manifesto_V": (lambda: Manifesto("V"), 30000), "Banco": (Banco, 20000),
         "Terra": (Terra, 130000), "Corona": (Corona, 130000), "Ossario": (Ossario, 150000), "Uovo": (Uovo, 6000), "Concio": (Concio, 900), "CieloR": (lambda: CieloDi("R"), 24000), "CieloO": (lambda: CieloDi("O"), 24000),
         "Fronte": (Fronte, 190000), "Cielo": (Cielo, 40000), "Insetto": (Insetto, 1100), "Piuma": (Piuma, 500), "Aureola": (Aureola, 9000), "Drone": (Drone, 5000)}
VISTE = {"Terra": ((-1500, 0, 420), 1900, 2, 2, 28), "Corona": ((-1500, 0, 330), 1900, 2, 2, 28), "Ossario": ((-1500, 0, 420), 1900, 2, 2, 28), "Uovo": ((0, 0, 60), 380, 20, 12, 50), "Concio": ((0, 0, 0), 190, 30, 15, 50), "CieloR": ((-5000, 0, 2500), 8000, 2, 0, 18), "CieloO": ((-5000, 0, 2500), 8000, 2, 0, 18),
         "Fronte": ((-900, 0, 260), 2400, 4, 7, 24), "Cielo": ((-3000, 0, 1500), 5200, 4, -4, 18), "Insetto": ((0, 0, 2), 34, 40, 30, 50), "Piuma": ((0, 0, 0), 60, 40, 40, 50), "Aureola": ((0, 0, 0), 520, 10, 0, 50), "Drone": ((0, 0, 0), 90, 35, 18, 50), "Sala": ((-200, 0, 190), 900, 4, 9, 20), "Tavolo": ((0, 0, 50), 480, 20, 24, 40), "Mondo": ((0, 0, 0), 4600, 20, 12, 45), "OloCampagna": ((0, 0, 66), 340, 15, 8, 45), "OloGuerra": ((0, 0, 22), 380, 0, 30, 45), "Muro": ((60, 0, 170), 1150, 8, 6, 32), "Banco": ((0, 0, 70), 420, 28, 16, 40)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    for n in nomi:
        clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 8, ao_dist=40.0); o = IB.to_obj(p, "SM_MENU_" + n); n0 = IB.decima(o, tri)
        print("MENU", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))
        if len(a) > 1 and a[1] != "-":
            look, dist, yaw, pitch, lens = VISTE.get(n, ((0, 0, 125), 560, 14, 3, 50))
            IB.photo(os.path.abspath(os.path.join(a[1], n + ".png")), look, dist, yaw=yaw, pitch=pitch, size=(900, 620), lens=lens, sky=(0.12, 0.13, 0.15), samples=12)


if __name__ == "__main__": main()

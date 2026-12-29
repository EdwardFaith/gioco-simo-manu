# EYE IN THE SKY - (Claude delle costruzioni) LE TORRETTE DEI TETTI, una per fazione, scelte da Simo (28 dicembre 2026).
#   R: l'occhio con due mitragliere a sei canne;  O: l'occhio alato con gli anelli che girano;  V: il fiore coi denti.
# Ogni pezzo ha l'origine nel suo snodo (Terra/EyeBarracksLook.cpp li monta e li muove): la base ferma, la testa che mira, canne, anelli, ali, petali.
# Misure in cm, X avanti. Ingombro: base raggio 190, canne fino a 480.
#   blender -b --factory-startup --python Tools/torrette_blender.py -- <foto|fbx|prova> <R|O|V> <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy

SY = (-1, 1)
FERRO = Mat((0.100, 0.098, 0.100), 0.42, 0.8, edge=(0.34, 0.33, 0.32), var=0.3)
GHISA = Mat((0.050, 0.048, 0.050), 0.58, 0.7, edge=(0.22, 0.21, 0.21), var=0.35)
RUGG = Mat((0.20, 0.078, 0.036), 0.75, 0.35, edge=(0.38, 0.22, 0.13), var=0.45)
OTT = Mat((0.30, 0.18, 0.075), 0.36, 0.85, edge=(0.56, 0.38, 0.19), var=0.3)
BRACE = Mat((0.95, 0.10, 0.02), 0.6, glow=0.6, var=0.0)
OCCHIO = Mat((1.0, 0.04, 0.02), 0.25, glow=0.9)
IRIDE = Mat((0.45, 0.02, 0.012), 0.3, glow=0.45)
NERO = Mat((0.008, 0.008, 0.009), 0.5, 0.2)
GOMMA = Mat((0.018, 0.017, 0.017), 0.7, 0.0, var=0.3)
MARMO = Mat((0.40, 0.395, 0.385), 0.36, 0.0, edge=(0.52, 0.51, 0.49), var=0.14)
ORO = Mat((0.42, 0.28, 0.11), 0.34, 0.8, edge=(0.70, 0.50, 0.24), var=0.2)
LUCE = Mat((1.0, 0.86, 0.62), 0.4, glow=0.9, var=0.0)
CARNE = Mat((0.17, 0.034, 0.030), 0.36, 0.0, edge=(0.28, 0.085, 0.065), var=0.5)
GOLA = Mat((0.095, 0.012, 0.014), 0.28, 0.0, edge=(0.20, 0.04, 0.035), var=0.4)
PALLIDA = Mat((0.27, 0.165, 0.115), 0.34, 0.0, edge=(0.40, 0.27, 0.19), var=0.35)
CHIT = Mat((0.042, 0.052, 0.026), 0.28, 0.25, edge=(0.15, 0.16, 0.08), var=0.35)
CHIT2 = Mat((0.10, 0.072, 0.034), 0.34, 0.15, edge=(0.22, 0.17, 0.09), var=0.4)
OSSO = Mat((0.31, 0.26, 0.18), 0.45, 0.0, edge=(0.45, 0.39, 0.29), var=0.35)
ACIDO = Mat((0.30, 0.85, 0.10), 0.3, glow=0.8, var=0.1)

def Rz(g): a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]])
def Ry(g): a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
def Rx(g): a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[1.0, 0, 0], [0, c, -s], [0, s, c]])
AX = Ry(90)   # un tornio lungo X (la sua z diventa x)
AYY = Rx(-90)  # un tornio lungo Y


def tornio(p, mat, prof, c=(0, 0, 0), seg=48, R=None, smusso=1.2, onda=None):
    """Un solido di rotazione con gli spigoli smussati: ogni spigolo del profilo diventa due punti vicini (la luce ci corre sopra)."""
    q = [np.array(x, float) for x in prof]; f = [q[0]]
    for i in range(1, len(q) - 1):
        a, b, d = q[i - 1], q[i], q[i + 1]; la, ld = np.linalg.norm(a - b), np.linalg.norm(d - b); k = min(smusso, la * .35, ld * .35)
        f += [b + (a - b) / max(la, 1e-6) * k, b + (d - b) / max(ld, 1e-6) * k]
    f.append(q[-1]); n = len(f); vs = []
    for i in range(seg):
        t = 2 * PI * i / seg; w = 1.0 if onda is None else onda(t)
        for r, z in f: vs.append(V(r * w * math.cos(t), r * w * math.sin(t), z))
    vs = np.array(vs) @ (np.eye(3) if R is None else np.asarray(R)).T + V(*c)
    F = [(i * n + j, ((i + 1) % seg) * n + j, ((i + 1) % seg) * n + j + 1, i * n + j + 1) for i in range(seg) for j in range(n - 1)]
    F += [tuple(i * n for i in range(seg))[::-1], tuple(i * n + n - 1 for i in range(seg))]
    return p.add(vs, F, mat)


def bulloni(p, c, r, n, R=None, g=4.2, h=3.2, mat=FERRO, sfasa=0.0):
    """Un giro di bulloni a sei facce con la rondella, asse z di R."""
    R = np.eye(3) if R is None else np.asarray(R)
    for i in range(n):
        a = 2 * PI * i / n + sfasa; o = V(*c) + R @ V(r * math.cos(a), r * math.sin(a), 0)
        tornio(p, GHISA, [(.1, -1), (g * 1.4, -1), (g * 1.4, .8), (.1, .8)], o, 10, R, .3); tornio(p, mat, [(.1, .7), (g, .7), (g, h), (g * .7, h + 1), (.1, h + 1)], o, 6, R, .3)


def rivetti(p, pts, n, r=2.4, mat=FERRO):
    for i in range(len(pts)): ball(p, mat, pts[i], (r, r, r), seg=8, ring=5)


def tubo(p, pts, r, mat=OTT, flange=True, n=None):
    P = spline(pts, n or 26); tube(p, mat, pts, r, n=len(P))
    if flange:
        for i in (1, len(P) // 2, len(P) - 2):
            d = unit(P[i + 1] - P[i - 1]) if 0 < i < len(P) - 1 else unit(P[-1] - P[-2]); cyl(p, GHISA, P[i] - d * 3, P[i] + d * 3, r * 1.45, seg=14)


def flessibile(p, pts, r, mat=GOMMA):
    tube(p, mat, pts, r, n=60, ridges=26, depth=.2, seg=10)


def molla(p, a, b, r, giri, f, mat=FERRO):
    a, b = V(*a), V(*b); d = unit(b - a); x = unit(np.cross(d, V(.3, .9, .2))); y = np.cross(d, x); t = np.linspace(0, 1, giri * 10)
    loft(p, mat, [a + (b - a) * u + (x * math.cos(u * giri * 2 * PI) + y * math.sin(u * giri * 2 * PI)) * r for u in t], [f] * len(t), tuple(d), 6)


def pistone(p, a, b, r):
    a, b = V(*a), V(*b); d = b - a; cyl(p, GHISA, a, a + d * .58, r, seg=16); cyl(p, FERRO, a + d * .5, b, r * .55, seg=14)
    for t in (.04, .3, .56): cyl(p, FERRO, a + d * t, a + d * (t + .05), r * 1.18, seg=16)
    for q in (a, b): ball(p, GHISA, q, r * 1.15, seg=14, ring=8)


def lastra(p, mat, c, size, R=None, bulloncini=True, bordo=None):
    """Una lastra spessa e bombata coi ribattini agli angoli (faccia fuori: +X di R)."""
    R = np.eye(3) if R is None else np.asarray(R); cuscino(p, mat, c, size, R=R, exp=12, n=8)
    if bulloncini:
        for sy in SY:
            for sz in SY: ball(p, FERRO, V(*c) + R @ V(size[0] * .5, sy * size[1] * .40, sz * size[2] * .40), min(size[1], size[2]) * .045 + 1.0, seg=8, ring=6)


# ---------------------------------------------------------------- SEGUACI
def R_base():
    p = Pezzo()
    tornio(p, GHISA, [(1, 0), (186, 0), (186, 12), (172, 18), (172, 26), (150, 32), (150, 40), (1, 40)], seg=72)
    n = 48   # la corona dentata: i denti sono veri
    tornio(p, FERRO, [(120, 38), (150, 38), (150, 56), (120, 56)], seg=n * 4, onda=lambda t: 1 + .035 * (1 if math.cos(t * n) > 0 else -1), smusso=.6)
    tornio(p, OTT, [(1, 40), (128, 40), (128, 60), (118, 66), (1, 66)], seg=64)
    for i in range(12):   # le grappe che la tengono al tetto
        a = 2 * PI * i / 12; R = Rz(math.degrees(a)); f = lambda x, y, z: R @ V(x, y, z)
        loft(p, RUGG, [f(148, 0, 34), f(166, 0, 38), f(180, 0, 28), f(186, 0, 10), f(186, 0, 1)], [(7, 15), (9, 17), (10, 17), (9, 18), (6, 20)], tuple(f(.3, 0, 1)), 20, 5.0)
        cyl(p, GHISA, f(168, 0, 36), f(170, 0, 49), 7, seg=6); cyl(p, FERRO, f(168, 0, 40), f(170, 0, 44), 10, seg=14)
        if i % 3 == 0: cuscino(p, FERRO, f(160, 24, 30), (30, 14, 16), R=R, exp=9)
        b = a + PI / 12; g = lambda r, z: V(r * math.cos(b), r * math.sin(b), z); cyl(p, FERRO, g(161, 28), g(161, 33), 5, seg=6)
    for i in range(3): a = i * 2 * PI / 3 + .4; tubo(p, [(178 * math.cos(a), 178 * math.sin(a), 6), (166 * math.cos(a + .25), 166 * math.sin(a + .25), 27), (158 * math.cos(a + .7), 158 * math.sin(a + .7), 38), (150 * math.cos(a + .95), 150 * math.sin(a + .95), 34)], 4.5)
    return p


def R_corpo():
    """La forcella, la caldaia dietro coi due camini, i tamburi delle munizioni. Origine: a terra, in mezzo. La testa gira attorno a (0, 0, 300)."""
    p = Pezzo()
    tornio(p, GHISA, [(1, 67), (112, 67), (112, 80), (98, 90), (84, 104), (40, 108), (1, 108)], seg=64); bulloni(p, (0, 0, 80), 105, 20, g=4)
    tornio(p, OTT, [(96, 90), (102, 90), (102, 96), (92, 98), (90, 94)], seg=64)
    for s in SY:
        P = [(0, s * 74, 92), (-6, s * 88, 140), (-10, s * 97, 200), (-4, s * 98, 262), (0, s * 98, 318)]
        loft(p, GHISA, spline(P, 18), np.interp(np.linspace(0, 1, 18), [0, .5, 1], [50, 30, 33])[:, None] * V(1, 0) + V(0, 9), (1, 0, 0), 28, 6.0)   # il braccio
        for dx, w in ((-1, 5), (1, 5)): loft(p, FERRO, [V(*q) + V(dx * k, s * 8, 0) for q, k in zip(P, (44, 32, 27, 27, 24))], [w] * 5, (1, 0, 0), 10, 5.0)   # i cordoni ai bordi
        for z, w in ((130, 52), (178, 42), (226, 36)): lastra(p, RUGG, (-9, s * (98 + (z - 130) * .09), z), (6, w, 38), R=Rz(90 * s))
        for z in (138, 176, 212): cuscino(p, GHISA, (-9, s * (78 + (z - 130) * .09), z), (54 - (z - 138) * .12, 7, 9), exp=8); ball(p, FERRO, (10, s * (74 + (z - 130) * .09), z), 3, seg=8, ring=6)
        for z in (154, 202, 246): cuscino(p, FERRO, (-9, s * (99 + (z - 154) * .05), z), (62 - (z - 154) * .1, 8, 7), exp=8)
        R = AYY if s > 0 else Rx(90); o = V(0, s * 99, 300); tornio(p, FERRO, [(1, 0), (44, 0), (44, 10), (36, 15), (36, 20), (18, 26), (1, 26)], o, 40, R); bulloni(p, o + V(0, s * 15, 0), 30, 8, R, 3.6); tornio(p, OTT, [(1, 24), (14, 24), (14, 32), (8, 35), (1, 35)], o, 24, R)
        pistone(p, (-62, s * 74, 104), (-26, s * 92, 236), 9)
        # il tamburo delle munizioni e il nastro
        c = V(-98, s * 62, 172); tornio(p, GHISA, [(1, -30), (46, -30), (50, -24), (50, 24), (46, 30), (1, 30)], c, 40, AYY); [tornio(p, RUGG, [(49, z - 3), (53, z - 3), (53, z + 3), (49, z + 3)], c, 40, AYY) for z in (-15, 0, 15)]
        tornio(p, OTT, [(1, 29), (20, 29), (20, 34), (1, 36)], c, 24, AYY if s > 0 else Rx(90)); bulloni(p, c + V(0, s * 30, 0), 34, 10, AYY if s > 0 else Rx(90), 3)
        cyl(p, GHISA, c + V(6, 0, -44), (-40, s * 62, 96), 10, seg=14)
    # la caldaia
    tornio(p, RUGG, [(1, 0), (34, 2), (52, 12), (58, 26), (58, 110), (50, 126), (30, 134), (1, 136)], (-78, 0, 106), 48)
    for z in (126, 158, 190, 222): tornio(p, FERRO, [(57, -4), (62, -4), (62, 4), (57, 4)], (-78, 0, z), 48); bulloni(p, (-78, 0, z), 0, 0)
    for z in (142, 174, 206): [ball(p, FERRO, V(-78, 0, z) + V(59 * math.cos(a), 59 * math.sin(a), 0), 2.3, seg=8, ring=5) for a in np.arange(20) * PI / 10]
    loft(p, FERRO, [(-134, 0, 160), (-141, 0, 160)], [(20, 17), (18, 15)], (0, 0, 1), 24, 5.0); [box(p, BRACE, (-141, 0, 150 + 7 * i), (3, 24, 3.6)) for i in range(4)]; [cyl(p, GHISA, (-143.5, y, 145), (-143.5, y, 176), 1.8, seg=8) for y in (-8, 0, 8)]
    for s, h in ((-1, 128), (1, 104)):
        a = V(-88, s * 24, 232); cyl(p, GHISA, a, a + V(-6, s * 3, h), 13, seg=22)
        for t in (.12, .45, .78): d = V(-6, s * 3, h); cyl(p, FERRO, a + d * t, a + d * (t + .035), 15.5, seg=22)
        b = a + V(-6, s * 3, h); tornio(p, RUGG, [(10, -6), (19, -6), (19, 8), (12, 8)], b, 24); tornio(p, NERO, [(.5, 5), (12, 5), (12, 7), (.5, 7)], b, 16)
        [cyl(p, FERRO, b + V(15 * math.cos(q), 15 * math.sin(q), 6), b + V(15 * math.cos(q), 15 * math.sin(q), 20), 1.6, seg=6) for q in np.arange(4) * PI / 2]; tornio(p, GHISA, [(.5, 28), (22, 19), (22, 21.5), (.5, 32)], b, 24)
        tubo(p, [(-50, s * 48, 214), (-34, s * 70, 236), (-44, s * 84, 270), (-20, s * 84, 292)], 5.5); flessibile(p, [(-60, s * 50, 128), (-46, s * 70, 118), (-10, s * 62, 112)], 5)
    c = V(-128, 34, 206); tornio(p, OTT, [(1, 0), (10, 0), (10, 5), (8.5, 5), (8.5, 4), (1, 4)], c, 24, Rz(160) @ AX); tubo(p, [(-122, 32, 206), (-112, 38, 196), (-110, 36, 180)], 2.2, flange=False)   # il manometro
    return p


def R_testa():
    """L'occhio corazzato. Origine nel perno. Le canne: a (96, +-78, 0)."""
    p = Pezzo(); ball(p, GHISA, (0, 0, 0), (66, 62, 64), seg=56, ring=36)
    for i, (az, el) in enumerate(((-64, 26), (0, 38), (64, 26), (130, 24), (180, 30), (-130, 24))):   # il guscio a piastre sovrapposte, sopra e sotto
        shell(p, RUGG if i % 2 == 0 else FERRO, (0, 0, 0), (71, 67, 70), (az - 29, az + 29), (el - 4 if az in (0,) else 14, 74), 4.5, FERRO, 1.6, nu=20, nv=16)
        if az: shell(p, FERRO if i % 2 == 0 else RUGG, (0, 0, 0), (70, 66, 69), (az - 28, az + 28), (-72, -14), 4, GHISA, 1.5, nu=20, nv=16)
        for u in (-22, 0, 22): b = math.radians(az + u); e = math.radians(66); ball(p, FERRO, (74 * math.cos(e) * math.cos(b), 70 * math.cos(e) * math.sin(b), 75 * math.sin(e)), 2.4, seg=8, ring=5)
    tornio(p, FERRO, [(1, 66), (20, 66), (20, 74), (12, 80), (1, 81)], seg=28); bulloni(p, (0, 0, 74), 16, 6, g=2.4, h=2)
    # l'occhio: anelli uno dentro l'altro, le lamelle del diaframma, la pupilla
    tornio(p, OTT, [(30, 48), (44, 48), (46, 62), (46, 74), (40, 80), (36, 80), (34, 70), (30, 70)], R=AX, seg=56); bulloni(p, (74, 0, 0), 43, 14, AX, 2.4, 2)
    tornio(p, GHISA, [(24, 58), (35, 58), (35, 76), (31, 77), (24, 69)], R=AX, seg=48)
    for i in range(12):
        a = i * PI / 6; R = Rx(math.degrees(a)); loft(p, FERRO, [R @ V(71, 0, 30), R @ V(69, 5, 22), R @ V(66, 9, 15)], [(1.4, 9), (1.4, 7.5), (1.2, 2)], (1, 0, 0), 10)
    ball(p, IRIDE, (56, 0, 0), (13, 25, 25), seg=36, ring=20); ball(p, OCCHIO, (61, 0, 0), (12, 13, 13), seg=28, ring=16); [tornio(p, NERO, [(r, 67.2 - r * .16), (r + 1.1, 67.2 - r * .16), (r + 1.1, 68 - r * .16), (r, 68 - r * .16)], R=AX, seg=36, smusso=.2) for r in (17, 21)]
    loft(p, RUGG, spline([(76, -44, 20), (90, -24, 40), (95, 0, 46), (90, 24, 40), (76, 44, 20)], 26), [(3.2, 13)] * 26, (0, 0, 1), 16, 6.0)   # la palpebra di ferro
    rivetti(p, [(88, y, 45 - abs(y) * .30) for y in (-24, -12, 0, 12, 24)], 5, 2)
    for s in SY:
        R = AYY if s > 0 else Rx(90); tornio(p, FERRO, [(1, 52), (34, 52), (34, 66), (28, 70), (28, 88), (1, 88)], R=R, seg=36)
        # la culla della mitragliera: dentro la forcella, davanti al perno
        c = V(0, s * 78, 0)
        cuscino(p, GHISA, c + V(58, -s * 4, 0), (62, 40, 58), exp=9, n=10); lastra(p, RUGG, c + V(62, s * 17, 0), (5, 46, 44), R=Rz(90 * s)); cuscino(p, FERRO, c + V(62, -s * 2, 30), (48, 30, 6), exp=9)
        for i in range(5): cuscino(p, NERO, c + V(44 + i * 9, s * 20.4, 0), (4, 2, 26), exp=8)
        tornio(p, OTT, [(1, 84), (30, 84), (33, 88), (33, 95), (1, 95)], c, 40, AX); bulloni(p, c + V(93, 0, 0), 28, 10, AX, 2.4, 2)
        flessibile(p, [(-46, s * 30, 34), (-20, s * 52, 62), (30, s * 74, 52), (52, s * 74, 34)], 5.5); tubo(p, [(-50, s * 30, -26), (-10, s * 56, -60), (36, s * 66, -48), (48, s * 72, -30)], 4, FERRO)
    for s in SY: cyl(p, GHISA, (30, s * 24, 62), (30, s * 24, 84), 2.2, seg=8); ball(p, OCCHIO, (30, s * 24, 86), 4, seg=12, ring=8)
    return p


def R_canne():
    """Sei canne su un asse: girano attorno a X. Origine: dove escono dalla culla. Lunghe 300."""
    p = Pezzo(); cyl(p, GHISA, (-4, 0, 0), (292, 0, 0), 7, seg=16)
    tornio(p, FERRO, [(1, -2), (26, -2), (26, 14), (22, 20), (1, 20)], R=AX, seg=36); bulloni(p, (20, 0, 0), 9.5, 6, AX, 2.2, 2, sfasa=PI / 6)
    for i in range(6):
        a = i * PI / 3; o = V(0, 17 * math.cos(a), 17 * math.sin(a)); tornio(p, GHISA, [(1, 16), (6.8, 16), (6.8, 118), (5.6, 124), (5.6, 282), (8.4, 286), (8.4, 316), (5, 318), (4, 306), (.4, 306)], o, 18, AX, .8)
        for x in np.arange(30, 112, 9.0): tornio(p, FERRO, [(6.4, x), (8.1, x), (8.1, x + 4), (6.4, x + 4)], o, 18, AX, .5)
        for x in (291, 299, 307): tornio(p, NERO, [(8.0, x), (8.8, x), (8.8, x + 3), (8.0, x + 3)], o, 14, AX, .3)
        tornio(p, BRACE, [(.3, 305), (3.6, 305), (3.6, 307), (.3, 307)], o, 12, AX, .2)
    for x, r in ((124, 28), (200, 27), (272, 28)):
        tornio(p, FERRO, [(9, x), (r, x), (r, x + 9), (9, x + 9)], R=AX, seg=42); tornio(p, OTT, [(r - 1, x + 3), (r + 2, x + 3), (r + 2, x + 6), (r - 1, x + 6)], R=AX, seg=42, smusso=.5); bulloni(p, (x + 9, 0, 0), 9.5 if x != 272 else 8.8, 6, AX, 1.8, 1.5, sfasa=PI / 6)
    return p


# ---------------------------------------------------------------- FEDELI
def penna(p, a, b, w, mat=MARMO, curva=(0, 0, 0), sp=2.4, asse=(0, 1, 0), bordo=True):
    """Una penna di marmo: la lama incurvata coi solchi delle barbe e la costola d'oro."""
    a, b = V(*a), V(*b); n = 22; P = spline([a, (a + b) / 2 + V(*curva), b], n); t = np.linspace(0, 1, n)
    larg = w * np.clip(np.interp(t, [0, .10, .45, .8, .94, 1], [.30, .72, 1.0, .82, .42, .05]), .04, 2)
    seghe = 1 + .05 * np.sign(np.sin(t * 34))
    loft(p, mat, P, np.stack([larg * seghe, sp * np.interp(t, [0, .8, 1], [1, .7, .3])], 1), asse, 14, disp=lambda u, th: 1 - .09 * np.abs(np.sin(u * 46 + np.abs(np.cos(th)) * 5)) * np.abs(np.cos(th)))
    T = unit(b - a); no = unit(np.cross(T, V(*asse)))
    for s in SY: loft(p, ORO, P[1:-2] + no * s * sp * .95, np.linspace(1.5, .45, n - 3), asse, 6)


def O_base():
    p = Pezzo(); ott = lambda t: 1 / max(math.cos(((t + PI / 8) % (PI / 4)) - PI / 8), .1) * .93
    tornio(p, MARMO, [(1, 0), (186, 0), (186, 16), (178, 20), (178, 28), (166, 34), (166, 40), (1, 40)], seg=96, onda=ott)
    tornio(p, ORO, [(150, 39), (168, 39), (170, 43), (168, 48), (150, 48)], seg=96, onda=ott)
    tornio(p, MARMO, [(1, 46), (146, 46), (138, 54), (112, 66), (100, 84), (96, 104), (104, 112), (104, 118), (1, 118)], seg=96, onda=ott)
    for i in range(8):   # le lesene scanalate, le foglie, l'intarsio
        g = 45 * i; R = Rz(g); f = lambda x, y, z: R @ V(x, y, z)
        for y in np.arange(-3, 4) * 11.0: loft(p, ORO if y == 0 else MARMO, [f(165, y, 19), f(169.5, y, 23), f(163, y, 28)], [3.4, 4.6, 2.6], tuple(f(0, 1, 0)), 10)
        for k, y in enumerate((-26, 0, 26)):   # le foglie d'acanto: lobi, nervature, la punta che si piega in fuori
            h = 104 if k == 1 else 88; P = spline([f(137, y, 48), f(119, y * .9, 62), f(105, y * .8, h - 18), f(104, y * .75, h - 4), f(113, y * .74, h + 3)], 30); u = np.linspace(0, 1, 30)
            loft(p, MARMO, P, np.stack([np.interp(u, [0, .35, .8, 1], [8, 13, 9, 1.2]) * (1 + .16 * np.abs(np.sin(u * 15))), np.interp(u, [0, .8, 1], [3.4, 2.6, 1])], 1), tuple(f(0, 1, 0) - f(0, 0, 0)), 26, disp=lambda u, th: 1 - .22 * np.abs(np.sin(u * 15)) * np.abs(np.cos(th)) ** 3)
            tube(p, ORO, [P[q] + f(2.4, 0, 2.2) for q in (1, 8, 15, 21, 26)], 1.5, .7, seg=6)
        R2 = Rz(g + 22.5); ball(p, ORO, R2 @ V(172, 0, 46), 7, seg=16, ring=10); loft(p, ORO, [R2 @ V(158, 0, 48), R2 @ V(128, 0, 60), R2 @ V(110, 0, 84), R2 @ V(106, 0, 112)], [3.4, 2.8, 2.8, 2.4], (0, 0, 1) if False else tuple(R2 @ V(0, 1, 0)), 8)
    tornio(p, ORO, [(1, 116), (96, 116), (98, 122), (90, 128), (60, 132), (38, 140), (30, 150), (34, 160), (52, 168), (54, 174), (48, 175), (30, 166), (1, 163)], seg=72, onda=lambda t: 1 + .012 * math.cos(24 * t))
    ball(p, LUCE, (0, 0, 167), (30, 30, 5), seg=32, ring=10)
    for i in range(12): a = i * PI / 6; loft(p, MARMO, spline([(34 * math.cos(a), 34 * math.sin(a), 140), (46 * math.cos(a), 46 * math.sin(a), 150), (58 * math.cos(a), 58 * math.sin(a), 166), (68 * math.cos(a), 68 * math.sin(a), 170)], 12), np.stack([np.interp(np.linspace(0, 1, 12), [0, .5, 1], [5, 9, 1]), np.full(12, 2)], 1), (-math.sin(a), math.cos(a), 0), 12)
    return p


def mandorla(p, c, u, v, n, r, mat=MARMO, luce=LUCE):
    """Un occhio piccolo che guarda verso n: bulbo, iride d'oro, pupilla di luce, le due palpebre."""
    M = np.stack([n, u, v], 1); ball(p, mat, c, (r * .8, r, r * .8), R=M, seg=20, ring=14); tornio(p, ORO, [(r * .22, .70 * r), (r * .48, .62 * r), (r * .50, .74 * r), (r * .24, .84 * r)], c, 20, M @ AX, .15); ball(p, luce, V(*c) + n * r * .72, r * .24, seg=12, ring=8)
    for s in SY: loft(p, ORO, spline([V(*c) + u * r * 1.12 * k + v * s * h * r + n * (d * r) for k, h, d in ((-1, 0, .1), (-.55, .55, .55), (0, .78, .66), (.55, .55, .55), (1, 0, .1))], 14), np.interp(np.linspace(0, 1, 14), [0, .5, 1], [.05, .15, .05]) * r, tuple(n), 8)


def O_occhio():
    """Il bulbo grande con le palpebre, le lance d'oro attorno alla pupilla, il braccio dietro per le ali. Origine nel centro."""
    p = Pezzo(); ball(p, MARMO, (0, 0, 0), (72, 72, 72), seg=72, ring=48); b = p.bvh()
    for i in range(9): a = i * 2 * PI / 9 + .2; r = np.random.RandomState(i + 3); q = [V(0, math.cos(a + r.uniform(-.12, .12)) * h, math.sin(a + r.uniform(-.12, .12)) * h) for h in (42, 50, 58, 65)]; tube(p, ORO, [q[k] + V(math.sqrt(max(0, 72.6 ** 2 - h * h)), 0, 0) for k, h in enumerate((42, 50, 58, 65))], 1.3, .5, seg=6)   # le crepe chiuse in oro
    tornio(p, ORO, [(30, 58), (42, 57), (44, 63), (40, 70), (34, 70), (30, 66)], R=AX, seg=56)
    for i in range(36): a = i * PI / 18; loft(p, ORO, [(66, 30 * math.cos(a), 30 * math.sin(a)), (69, 24 * math.cos(a), 24 * math.sin(a)), (70, 17 * math.cos(a), 17 * math.sin(a))], [(1.0, 1.9), (1.2, 1.4), (.8, .7)], (1, 0, 0), 6)   # le fibre dell'iride
    tornio(p, MARMO, [(1, 60), (32, 60), (32, 66), (1, 68)], R=AX, seg=40); ball(p, LUCE, (66, 0, 0), (11, 15, 15), seg=32, ring=18); tornio(p, ORO, [(15, 68), (18, 67), (18, 71), (15, 72)], R=AX, seg=40, smusso=.6)
    for s in SY:   # le palpebre: due gusci di marmo orlati d'oro, con le ciglia
        shell(p, MARMO, (0, 0, 0), 78, (-88, 88), (34, 86) if s > 0 else (-86, -38), 4, ORO, 1.9, nu=34, nv=16, lo=(lambda q: -20 * q * q) if s > 0 else None, hi=None if s > 0 else (lambda q: 24 * q * q))
        for i in range(9): q = (i - 4) / 4.0; az = math.radians(q * 66); el = math.radians((33 - 14 * q * q) if s > 0 else (-37 + 17 * q * q)); d = V(math.cos(el) * math.cos(az), math.cos(el) * math.sin(az), math.sin(el)); loft(p, ORO, [d * 80, d * 87 + V(0, 0, s * 2), d * 93 + V(0, 0, s * 8)], [2.2, 1.6, .3], (0, 1, 0), 8)
    for i in range(5):   # le lance: escono dall'orlo dell'iride e stringono verso il bersaglio
        a = PI / 2 + i * 2 * PI / 5; u = V(0, math.cos(a), math.sin(a)); t = V(0, -math.sin(a), math.cos(a)); L = [(58, 40), (84, 45), (130, 44), (190, 36), (270, 24), (356, 9)]
        loft(p, ORO, spline([V(x, 0, 0) + u * r for x, r in L], 26), np.stack([np.interp(np.linspace(0, 1, 26), [0, .15, .35, .6, 1], [5, 8, 6.5, 4.5, .4]), np.interp(np.linspace(0, 1, 26), [0, .15, .5, 1], [4, 4.5, 3, .4])], 1), tuple(t), 12, disp=lambda q, th: 1 - .14 * np.abs(np.cos(th * 2)))
        for x, r in ((100, 45), (112, 45)): cyl(p, MARMO, V(x, 0, 0) + u * r, V(x + 6, 0, 0) + u * r, 8.6, seg=14)
        loft(p, LUCE, [V(x, 0, 0) + u * (r - 5.5) for x, r in L[2:5]], [1.0, 1.0, .5], tuple(t), 6)
    tornio(p, ORO, [(1, 68), (30, 68), (32, 76), (24, 82), (15, 90), (13, 116), (20, 122), (20, 130), (12, 138), (1, 142)], R=Ry(-90), seg=40)
    for s in SY: loft(p, MARMO, spline([(-126, 0, 0), (-134, s * 22, 8), (-136, s * 42, 18)], 14), np.linspace(13, 15, 14), (0, 0, 1), 20); ball(p, ORO, (-136, s * 44, 19), 17, seg=28, ring=18)
    return p


def O_anello(r, occhi):
    """Un anello inciso, sdraiato (asse Z), con gli occhi che guardano fuori e il filo di luce dentro."""
    p = Pezzo(); n = 180; e = 6.5; prof = [(-4.6, -e), (3.5, -e), (5, -e * .6), (5, e * .6), (3.5, e), (-4.6, e), (-5.4, e * .45), (-5.4, -e * .45)]; vs = []
    for i in range(n):
        a = 2 * PI * i / n; g = .75 * (1 if i % 6 in (0, 1) else 0)
        for x, z in prof: vs.append(((r + x - (g if x > 4 else 0)) * math.cos(a), (r + x - (g if x > 4 else 0)) * math.sin(a), z))
    k = len(prof); p.add(np.array(vs), [(i * k + j, ((i + 1) % n) * k + j, ((i + 1) % n) * k + (j + 1) % k, i * k + (j + 1) % k) for i in range(n) for j in range(k)], ORO)
    ring_tube(p, LUCE, np.array([((r - 5.6) * math.cos(a), (r - 5.6) * math.sin(a), 0) for a in np.arange(120) * PI / 60]), 1.7, 8)
    for z in (-e, e): ring_tube(p, MARMO, np.array([(r * math.cos(a), r * math.sin(a), z) for a in np.arange(120) * PI / 60]), 2.1, 8)
    for i in range(occhi): a = 2 * PI * i / occhi; d = V(math.cos(a), math.sin(a), 0); mandorla(p, d * (r + 5), V(-d[1], d[0], 0), V(0, 0, 1), d, 9.5)
    return p


def O_ala():
    """L'ala destra (Y+). Origine nella spalla: si apre in fuori e in alto, di piatto rispetto a X."""
    p = Pezzo(); osso = spline([(0, 0, 0), (-8, 34, 40), (-14, 70, 82), (-20, 88, 116)], 20)
    loft(p, MARMO, osso, np.interp(np.linspace(0, 1, 20), [0, .4, 1], [14, 11, 6]), (1, 0, 0), 20)
    for q, L0, L1, n, w, x0, a0, a1 in ((1.0, 205, 120, 11, 13, -12, 72, -28), (.80, 125, 78, 10, 11, -5, 66, -24), (.62, 74, 46, 9, 9.5, 2, 62, -18), (.45, 44, 30, 8, 8, 8, 58, -10)):   # quattro file: remiganti, secondarie, due di copertura
        for i in range(n):
            u = i / (n - 1); o = osso[int((1 - u * .92) * 19)] + V(x0 - i * .9, 0, 0); g = math.radians(a0 + (a1 - a0) * u); L = L0 + (L1 - L0) * u ** .8
            d = V(-.10 - .05 * u, math.cos(g), math.sin(g)); penna(p, o, o + d * L, w * (1 - .12 * u), curva=(-L * .05, L * .02, -L * .045 * (1 - u)), asse=tuple(unit(np.cross(V(1, 0, 0), d))), sp=2.0)
    for k in (3, 9, 15): t = unit(osso[k + 1] - osso[k]); cyl(p, ORO, osso[k] - t * 3, osso[k] + t * 3, np.interp(k, [0, 8, 19], [14, 11, 6]) + 2.6, seg=24)
    return p


# ---------------------------------------------------------------- FNORD
COLLO = (80.0, 0.0, 358.0)


def V_base():
    p = Pezzo(); r = np.random.RandomState(4)
    loft(p, CARNE, spline([(0, 0, 0), (0, 0, 18), (0, 0, 50), (0, 0, 84), (0, 0, 108)], 30), np.interp(np.linspace(0, 1, 30), [0, .2, .5, .8, 1], [180, 164, 124, 98, 84]), (1, 0, 0), 120, disp=lambda t, th: 1 + (.075 * np.cos(th * 11 + 2 * math.sin(t * 4)) + .02 * np.sin(th * 37 + t * 30)) * (1 - .6 * t))
    for i in range(11):   # le radici: escono, si torcono, finiscono a punta
        a = i * 2 * PI / 11 + r.uniform(-.1, .1); q = lambda R_, z, d: (R_ * math.cos(a + d), R_ * math.sin(a + d), z); P = [q(84, 104, 0), q(112, 88, .05), q(140, 48, .12), q(164, 20, .2), q(186, 5, .34)]
        loft(p, CHIT2, spline(P, 34), np.interp(np.linspace(0, 1, 34), [0, .2, 1], [11, 14, 3]) * (1 + .07 * np.sin(np.arange(34) * 1.9)), (0, 0, 1), 16, disp=lambda t, th: 1 + .10 * np.cos(th * 4 + t * 9))
        for k in range(3): u = r.uniform(.25, .75); o = spline(P, 34)[int(u * 33)]; loft(p, OSSO, [o + V(0, 0, 8), o + V(3 * math.cos(a), 3 * math.sin(a), 17), o + V(11 * math.cos(a), 11 * math.sin(a), 25)], [4.5, 3, .3], (0, 1, 0), 8)
    for i in range(34):   # pustole e uova d'acido nelle pieghe
        a = r.uniform(0, 2 * PI); z = r.uniform(10, 84); R_ = np.interp(z, [0, 18, 50, 84], [178, 160, 122, 97]); s = r.uniform(4, 10); o = (R_ * math.cos(a), R_ * math.sin(a), z)
        ball(p, ACIDO if i % 5 == 0 else PALLIDA, o, s * (.8 if i % 5 == 0 else 1), seg=16, ring=10); ring_tube(p, CARNE, np.array([V(*o) * V(1.0, 1.0, 1) + Rz(math.degrees(a)) @ V(1.5, s * .95 * math.cos(b), s * .95 * math.sin(b)) for b in np.arange(14) * PI / 7]), s * .30, 6)
    return p


def V_gambo():
    """Il collo: anelli di carne, piastre dietro, tendini. Da terra allo snodo della testa."""
    p = Pezzo(); n = 90; P = spline([(0, 0, 92), (-52, 0, 178), (-46, 0, 280), (18, 0, 338), (56, 0, 352)], n); t = np.linspace(0, 1, n); R_ = np.interp(t, [0, .25, .7, 1], [66, 54, 46, 44]) + 4.5 * np.sin(t * 2 * PI * 13)
    loft(p, CARNE, P, R_, (0, 1, 0), 56, disp=lambda u, th: 1 + .035 * np.sin(th * 9 + u * 20))
    T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True)
    for k in range(7):   # le piastre di chitina sulla schiena, una sopra l'altra
        i = 8 + k * 9; d = T[i]; back = unit(np.cross(V(0, 1, 0), d)) * -1; back = back if back[0] < 0 or back[2] > 0 else -back; r0 = R_[i] + 7; M = np.stack([back, V(0, 1, 0), np.cross(back, V(0, 1, 0))], 1)
        def fn(u, w, i=i, r0=r0, M=M, d=d, back=back):
            a = math.radians(-74 + 148 * u); q = back * math.cos(a) + V(0, 1, 0) * math.sin(a); s = 1 - (2 * u - 1) ** 2; return P[i] + q * (r0 + 8 * w) + d * (-13 + 25 * w * (.45 + .55 * s)), unit(q - d * .15)
        grid_plate(p, CHIT, fn, 26, 9, 3.2, CHIT2, 1.5, shade=lambda u, w: .75 + .35 * w)
        for sy in (0,): o = P[i] + back * (r0 + 9) + d * 8; loft(p, OSSO, [o - d * 5, o + back * 11 + d * 4, o + back * 24 + d * 17], [6, 4, .4], (0, 1, 0), 10)
    for s in SY:
        for q in (.9, 1.7): tube(p, CHIT2, [P[i] + (V(0, 1, 0) * s * math.sin(q) + unit(np.cross(V(0, 1, 0), T[i])) * math.cos(q)) * (np.interp(t[i], [0, .25, .7, 1], [66, 54, 46, 44]) + 7.5) for i in (3, 14, 24, 35, 46, 57, 68, 78, 86)], 5.5, 3.4, seg=10, n=60, ridges=16, depth=.16)
    return p


def V_testa():
    """Il cuore del fiore, col sifone che spara. Origine nello snodo, X avanti. I petali: sull'anello x 14, raggio 74."""
    p = Pezzo(); ball(p, CARNE, (0, 0, 0), (62, 74, 74), seg=64, ring=40, disp=lambda u: 1 + .03 * math.sin(u[1] * 17) * math.sin(u[2] * 15) + .02 * noise.noise(Vector(u) * 9))
    for i in range(14):   # le pliche della gola, tutte attorno al sifone
        a = i * PI / 7; u = V(0, math.cos(a), math.sin(a)); loft(p, GOLA, spline([V(30, 0, 0) + u * 66, V(56, 0, 0) + u * 54, V(70, 0, 0) + u * 42, V(64, 0, 0) + u * 30], 14), np.stack([np.linspace(11, 6, 14), np.linspace(7, 4, 14)], 1), (0, -u[2], u[1]), 14)
    for i in range(7):
        a = i * 2 * PI / 7 + PI / 7 + PI / 2; u = V(0, math.cos(a), math.sin(a)); o = V(50, 0, 0) + u * 57; ball(p, CARNE, o - V(4, 0, 0), 13, seg=20, ring=12); ball(p, ACIDO, o + V(5, 0, 0) + u * 1, 10, seg=24, ring=14); ball(p, NERO, o + V(14.0, 0, 0) + u * 2, (2, 1.6, 5.5), R=Rx(math.degrees(a) - 90), seg=12, ring=8)
        for q in (-1, 1): tg = V(0, -u[2], u[1]); loft(p, CHIT2, spline([o + tg * 13 * k + u * q * 10 * (1 - k * k) + V(7 * (1 - k * k) + 1, 0, 0) for k in (-1, -.5, 0, .5, 1)], 12), [2.2] * 12, (1, 0, 0), 8)
    n = 70; t = np.linspace(0, 1, n); x = 44 + 244 * t; R_ = np.interp(t, [0, .3, .72, .9, 1], [40, 30, 24, 30, 25]) + 2.2 * np.sin(t * 2 * PI * 15)
    loft(p, PALLIDA, [(q, 0, 0) for q in x], R_, (0, 1, 0), 48, disp=lambda u, th: 1 + .05 * np.cos(th * 6 + u * 5))
    for i in range(6): a = i * PI / 3 + .2; tube(p, CARNE, [(x[k], (R_[k] + 1) * math.cos(a + k * .012), (R_[k] + 1) * math.sin(a + k * .012)) for k in (0, 12, 26, 40, 54)], 4.2, 1.6, seg=8, n=36)
    tornio(p, GOLA, [(24, 300), (27, 306), (27, 314), (22, 318), (18, 312), (16, 300), (.5, 296)], R=AX, seg=40, smusso=2, onda=lambda a: 1 + .05 * math.cos(9 * a)); ball(p, ACIDO, (298, 0, 0), (7, 15, 15), seg=28, ring=14)
    for i in range(9): a = i * 2 * PI / 9; u = V(0, math.cos(a), math.sin(a)); loft(p, OSSO, [V(306, 0, 0) + u * 27, V(320, 0, 0) + u * 27, V(333, 0, 0) + u * 19], [4.6, 3.4, .3], (1, 0, 0), 10)
    return p


def V_petalo():
    """Un petalo: cerniera nell'origine, disteso lungo X (il dentro e' -Z). Lungo 215."""
    p = Pezzo(); n = 40; t = np.linspace(0, 1, n); asse = spline([(-8, 0, 0), (60, 0, 20), (140, 0, 26), (196, 0, 8), (216, 0, -12)], n); w = np.interp(t, [0, .12, .45, .78, .95, 1], [15, 27, 36, 27, 9, 1.0]); w = np.convolve(np.pad(w, 2, mode='edge'), np.ones(5) / 5, 'valid')
    Ta = np.gradient(asse, axis=0); at = lambda A, u: V(*[np.interp(u, t, A[:, k]) for k in range(3)])
    def fuori(u, v): s = 2 * v - 1; T = unit(at(Ta, u)); N = V(-T[2], 0, T[0]); wi = np.interp(u, t, w); return at(asse, u) + V(0, s * wi, 0) + N * (-(s * s) * wi * .34), unit(N + V(0, s * .6, 0))
    grid_plate(p, CHIT, lambda u, v: (fuori(u, v)[0] + fuori(u, v)[1] * (1.6 * abs(math.sin(u * 30)) + 2.4 * math.exp(-((2 * v - 1) * 6) ** 2)), fuori(u, v)[1]), 60, 21, 4, CHIT2, 2.0, shade=lambda u, v: .72 + .4 * abs(math.sin(u * 30)))   # fuori: chitina a creste
    grid_plate(p, GOLA, lambda u, v: (fuori(.03 + u * .90, .08 + .84 * v)[0] - fuori(.03 + u * .90, .08 + .84 * v)[1] * (3.2 + 1.3 * math.sin(u * 62) * (1 - abs(2 * v - 1)) + 1.6 * math.exp(-((2 * v - 1) * 7) ** 2)), -fuori(.03 + u * .90, .08 + .84 * v)[1]), 70, 19, 3, CARNE, 1.8)   # dentro: carne a pliche
    dent = lambda u, s: (fuori(u, .5 + .5 * s)[0], fuori(u, .5 + .5 * s)[1])
    for s in SY:
        for k in range(11):   # i denti: due misure, incurvati in dentro
            u = .13 + .078 * k; o, N = dent(u, s * .97); L = (21 if k % 2 == 0 else 13) * (1.1 - .45 * u); q = V(0, s, 0); loft(p, OSSO, spline([o - N * 1, o + q * 5 - N * L * .45 + V(1, 0, 0), o + q * 1.5 - N * L * .85 + V(3, 0, 0), o - q * 4 - N * L * 1.15 + V(6, 0, 0)], 9), np.interp(np.linspace(0, 1, 9), [0, .3, 1], [3.6, 3.2, .2]), (1, 0, 0), 9); ball(p, CARNE, o - N * 1.5, 4.0, seg=10, ring=6)
    for k in range(9): u = .16 + k * .08; o, N = dent(u, .42 * (1 if k % 2 else -1)); tornio(p, CARNE, [(1, 0), (4.6, 0), (4.4, 3.4), (3, 4), (2, 2.4), (.3, 2.2)], o - N * 5.2, 14, np.stack([V(1, 0, 0), np.cross(-N, V(1, 0, 0)), -N], 1) @ np.eye(3), .5)
    for k in range(4): u = .22 + k * .17; o, N = dent(u, 0); loft(p, CHIT2, [o + N * 4 - V(8, 0, 0), o + N * 11, o + N * 17 + V(16, 0, 0)], [(5, 7), (3.4, 4), (.3, .3)], (0, 1, 0), 10)
    ball(p, CARNE, (-2, 0, -1), (13, 16, 10), seg=20, ring=12); return p


# ---------------------------------------------------------------- IL MONTAGGIO (uguale a Terra/EyeBarracksLook.cpp)
PETALI = 7
def petalo_pos(i, apri):
    a = math.radians(i * 360.0 / PETALI + 90); u = V(0, math.cos(a), math.sin(a)); M = np.stack([V(1, 0, 0), V(0, -u[2], u[1]) * 1.0, u], 1)   # X avanti, Z in fuori
    if np.linalg.det(M) < 0: M[:, 1] *= -1
    return M @ Ry(-apri), V(14, 0, 0) + u * 74


def monta(chi, pitch=0.0, fase=0.0):
    """Lista (nome, pezzo, R, t, specchiato)."""
    if chi == "R":
        H = V(0, 0, 300); P = Ry(-pitch); return [("Base", R_base, np.eye(3), V(0, 0, 0), 0), ("Corpo", R_corpo, np.eye(3), V(0, 0, 0), 0), ("Testa", R_testa, P, H, 0)] + [("Canne", R_canne, P @ Rx(fase * (57 if s > 0 else -57)), H + P @ V(96, s * 78, 0), 0) for s in SY]
    if chi == "O":
        H = V(0, 0, 362); P = Ry(-pitch); out = [("Base", O_base, np.eye(3), V(0, 0, 0), 0), ("Occhio", O_occhio, P, H, 0)]
        for k, (r, inc, v) in enumerate(((108, 14, 1.0), (133, 20, -.7), (159, 25, .45))): out.append(("Anello%d" % (k + 1), lambda r=r, k=k: O_anello(r, (6, 8, 10)[k]), P @ Rx(fase * v * 57) @ Ry(90 + inc) @ Rz(fase * 40 * v), H, 0))
        return out + [("Ala", O_ala, P @ Rx(s * math.sin(fase) * 5) @ np.diag([1.0, s, 1.0]), H + P @ V(-136, s * 44, 19), s < 0) for s in SY]
    H = V(*COLLO); P = Ry(-pitch); apri = 34 + 16 * math.sin(fase); out = [("Base", V_base, np.eye(3), V(0, 0, 0), 0), ("Gambo", V_gambo, np.eye(3), V(0, 0, 0), 0), ("Testa", V_testa, P, H, 0)]
    for i in range(PETALI): M, o = petalo_pos(i, apri); out.append(("Petalo", V_petalo, P @ M, H + P @ o, 0))
    return out


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, chi, out = a[0], a[1], a[2]; os.makedirs(out, exist_ok=True); clear(); fatti = {}
    def pezzo(nome, fn):
        if nome not in fatti: fatti[nome] = fn(); print("PEZZO", chi, nome, "punti", fatti[nome].n, "facce", len(fatti[nome].f), flush=True)
        return fatti[nome]
    if modo == "prova":   # niente si compenetra, in nessuna posa: i pezzi che si muovono l'uno rispetto all'altro
        tocca = {("Testa", "Corpo"), ("Occhio", "Ala"), ("Testa", "Gambo"), ("Testa", "Petalo"), ("Testa", "Canne"), ("Gambo", "Base"), ("Corpo", "Base")}; mali = {}
        for pitch in ((0, 19, 38) if chi == 'V' else (0, 25, 50)):
            for fase in (0, 1.1, 2.6, 4.7):
                L = [(n, BVHTree.FromPolygons([Vector(q) for q in pezzo(n, f).pos() @ np.asarray(R).T + t], pezzo(n, f).f)) for n, f, R, t, sp in monta(chi, pitch, fase)]
                for i in range(len(L)):
                    for j in range(i + 1, len(L)):
                        if (L[j][0], L[i][0]) in tocca or (L[i][0], L[j][0]) in tocca: continue
                        k = len(L[i][1].overlap(L[j][1]))
                        if k: mali.setdefault((L[i][0], L[j][0]), []).append((pitch, fase, k))
        for k, v in mali.items(): print("COMPENETRA", chi, k, v[:6], "in tutto", len(v))
        print("PROVA", chi, "coppie che si toccano:", len(mali)); return
    L = monta(chi, 14, .6); [pezzo(n, f) for n, f, *_ in L]
    if modo == "fbx":
        obs = []
        for n, q in fatti.items(): finish(q, ao_rays=26, ao_dist=26); obs.append(to_object(q, "SM_TOR_%s_%s" % (chi, n)))
        export_fbx(obs, out); return
    for q in fatti.values(): finish(q, ao_rays=12, ao_dist=26)
    for n, f, R, t, sp in L:
        x = Pezzo().join(fatti[n], R=R, t=t); o = to_object(x, n); o.data.materials.append(preview_material())
    pav = Pezzo(); box(pav, Mat((.035, .036, .04), .5), (0, 0, -5), (3000, 3000, 10)); q = to_object(finish(pav, ao_rays=1), "Pav"); q.data.materials.append(preview_material())
    bpy.context.scene.eevee.use_ssr = True; bpy.context.scene.eevee.use_gtao = True
    photo(os.path.join(out, "torretta_%s.png" % chi), (60, 0, 245), 1330, yaw=float(os.environ.get('YAW', 38)), pitch=9, size=(1400, 1050), lens=55, sky=(.03, .034, .042), samples=48)


if __name__ == "__main__": main()

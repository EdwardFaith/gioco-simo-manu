# EYE IN THE SKY - (Claude di Simo) GLI OGGETTI DA CAMPO DI BATTAGLIA (Terra/EyeFieldProps.cpp), scelti da Simo sui disegni il 28/12/2026.
#   Cinque per fazione: CB_<R|O|V>_<Nome>_<n>. Ogni n e' un pezzo che si stacca da solo; tutti i pezzi di un oggetto hanno la stessa origine:
#   a terra, in mezzo. Il davanti guarda verso +X, la larghezza e' lungo Y. Misure in cm, a grandezza vera.
# Uso: blender -b -t 2 --factory-startup --python Tools/campo_blender.py -- <cartella fbx> <cartella foto> [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import classi_fedeli_blender as FD
import classi_fnord_blender as FN
import cacciatrice_blender as CA
from classi_seguaci_blender import lastra, tubone, RUGGINE, LAMIERA, RUGG_S, LAM_S, BRUCIO, RAME, ROVENTE
from incursore_blender import pistone, cavo, occhio, FERRO, FERRO_S, GOMMA, OTTONE, CROMO

SY = (-1, 1)
VETRI = [Mat((0.07, 0.20, 0.45), 0.2, glow=0.18), Mat((0.45, 0.05, 0.05), 0.2, glow=0.18), Mat((0.08, 0.34, 0.18), 0.2, glow=0.18), Mat((0.50, 0.32, 0.06), 0.2, glow=0.18)]
SETA = Mat((0.70, 0.72, 0.62), 0.45, edge=(0.92, 0.94, 0.86), groove=0.6)
CENERE = Mat((0.05, 0.045, 0.04), 0.9)
TERRA_V = Mat((0.17, 0.20, 0.09), 0.55, edge=(0.34, 0.38, 0.20), var=0.4, groove=0.6)
BOLLA = Mat((0.27, 0.44, 0.09), 0.10, glow=0.10, edge=(0.55, 0.78, 0.22), var=0.35)
VENA = Mat((0.20, 0.05, 0.07), 0.35, edge=(0.42, 0.16, 0.14))


def giro(r, n, z=0.0, f=0.0): return [V(r * math.cos(a), r * math.sin(a), z) for a in np.linspace(f, f + 2 * PI, n, endpoint=False)]


# ---------------------------------------------------------------- SEGUACI
def barricata():
    """Tre lastre di mezzi rottamati saldate su cavalletti: ognuna cade da sola."""
    out = []
    for k, y in enumerate((-105, 0, 105)):
        p = Pezzo(); h = (122, 138, 112)[k]; t = (-9, -13, -7)[k]; R = rot(t, 0, (3, -2, 4)[k])
        lastra(p, (RUGGINE, LAMIERA, RUGG_S)[k], (0, y, h / 2 + 4), (9, 108, h), R, viti=True, n=(1, 0, 0))
        lastra(p, FERRO_S, (8, y + 12, h * 0.42), (5, 62, 34), R, viti=True, n=(1, 0, 0)); lastra(p, (LAMIERA, RUGGINE, BRUCIO)[k], (7, y - 22, h * 0.76), (4, 46, 26), rot(t, 0, 8), viti=True, n=(1, 0, 0))
        for s in SY:
            tubone(p, FERRO, (-72, y + s * 36, 3), (-4, y + s * 36, h * 0.86), 4.2, 3); tubone(p, FERRO_S, (-74, y + s * 36, 4), (34, y + s * 36, 4), 4.6, 3)
        for i in range(4): yy = y - 42 + 28 * i; loft(p, FERRO, [V(-14, yy, h - 6), V(-4, yy + 3, h + 12), V(9, yy + 4, h + 34)], [(3.4, 3.4), (2.6, 2.6), (0.3, 0.3)], (0, 1, 0), 8)
        cavo(p, [(4, y - 50, h - 14), (13, y, h - 26), (4, y + 50, h - 12)], 1.5, GOMMA, 26); out.append(p)
    return out


def generatore():
    """Il generatore: la cassa coi radiatori, l'occhio che guarda, i due scarichi."""
    a = Pezzo(); lastra(a, FERRO_S, (0, 0, 9), (150, 150, 18), viti=True, n=(0, 0, 1)); lastra(a, RUGGINE, (0, 0, 74), (118, 122, 112), viti=True, n=(1, 0, 0)); lastra(a, LAMIERA, (0, 0, 134), (96, 104, 12), viti=True, n=(0, 0, 1))
    for s in SY:
        for i in range(7): lastra(a, FERRO, (-40 + 13 * i, s * 66, 72), (5, 12, 84), n=(0, s, 0))
        cavo(a, [(52, s * 50, 30), (72, s * 58, 20), (66, s * 70, 6)], 4.5, GOMMA, 26); tubone(a, OTTONE, (-62, s * 38, 22), (-62, s * 38, 122), 7, 5)
    b = Pezzo(); cyl(b, FERRO, (56, 0, 78), (76, 0, 78), 44, 40, 36); ring_tube(b, OTTONE, [V(77, q[0], 78 + q[1]) for q in giro(38, 30)], 3.4, 10); occhio(b, (74, 0, 78), 31)
    for i in range(8): q = giro(43, 8)[i]; cyl(b, CROMO, (74, q[0], 78 + q[1]), (80, q[0], 78 + q[1]), 3.4, None, 6)
    out = [a, b]
    for s in SY:
        c = Pezzo(); tubone(c, BRUCIO, (-24, s * 30, 138), (-24, s * 30, 212), 12, 4); cyl(c, FERRO, (-24, s * 30, 206), (-24, s * 30, 222), 16, 14, 24); cyl(c, ROVENTE, (-24, s * 30, 219), (-24, s * 30, 223), 10, None, 20); out.append(c)
    return out


def braccio():
    """Il braccio da officina: base girevole, due segmenti coi pistoni, la pinza con la saldatrice."""
    a = Pezzo(); lastra(a, FERRO_S, (0, 0, 12), (156, 156, 24), viti=True, n=(0, 0, 1)); cyl(a, RUGGINE, (0, 0, 24), (0, 0, 58), 50, 42, 34); cyl(a, OTTONE, (0, 0, 36), (0, 0, 42), 51, None, 34)
    for s in SY: lastra(a, RUGG_S, (0, s * 24, 82), (46, 10, 56), viti=True, n=(0, s, 0)); lastra(a, LAMIERA, (-58, s * 50, 40), (32, 34, 38), viti=True, n=(-1, 0, 0))
    b = Pezzo(); cyl(b, CROMO, (0, -34, 96), (0, 34, 96), 13, None, 26); loft(b, RUGGINE, [V(0, 0, 96), V(-30, 0, 160), V(-52, 0, 226)], [(20, 15), (17, 13), (14, 11)], (1, 0, 0), 18, 4); pistone(b, (18, 0, 104), (-26, 0, 214), 7); cyl(b, OTTONE, (-52, -24, 228), (-52, 24, 228), 17, None, 28)
    cavo(b, [(-16, 16, 90), (-58, 20, 150), (-60, 14, 220)], 3.2, GOMMA, 30)
    c = Pezzo(); loft(c, LAMIERA, [V(-50, 0, 228), V(20, 0, 246), V(88, 0, 226)], [(15, 12), (12, 10), (10, 9)], (0, 0, 1), 18, 4); pistone(c, (-30, 0, 212), (62, 0, 214), 5); cyl(c, FERRO, (88, -15, 226), (88, 15, 226), 12, None, 24); cyl(c, FERRO_S, (88, 0, 222), (90, 0, 190), 8, 10, 20)
    for i in range(3): d = giro(1, 3, 0, 0.5)[i]; loft(c, FERRO, [V(90, 0, 194) + d * 9, V(90, 0, 178) + d * 22, V(90, 0, 154) + d * 8], [(4.5, 3.4), (4, 3), (0.6, 0.6)], (0, 0, 1), 10)
    cyl(c, ROVENTE, (90, 0, 190), (90, 0, 170), 3.6, 1.2, 14); return [a, b, c]


def bobina():
    """La bobina: i giri di rame intorno al nucleo, la sfera in cima. Se scoppia da' la scossa."""
    a = Pezzo(); lastra(a, FERRO_S, (0, 0, 10), (132, 132, 20), viti=True, n=(0, 0, 1)); cyl(a, FERRO, (0, 0, 20), (0, 0, 236), 17, 13, 26)
    for i in range(4): d = giro(1, 4, 0, PI / 4)[i]; loft(a, RUGGINE, [d * 78 + V(0, 0, 18), d * 32 + V(0, 0, 66)], [(8, 6), (6, 5)], (0, 0, 1), 12, 4); lastra(a, LAMIERA, d * 58 + V(0, 0, 24), (26, 26, 14), rot(0, 45, 0), viti=True, n=(0, 0, 1))
    b = Pezzo(); T = np.linspace(0, 1, 260); tube(b, RAME, [V((44 - 14 * t) * math.cos(t * 26 * PI), (44 - 14 * t) * math.sin(t * 26 * PI), 62 + 150 * t) for t in T], 4.2, 3.4, 10, 520)
    for z in (56, 134, 216): cyl(b, OTTONE, (0, 0, z), (0, 0, z + 6), 50 - (z - 56) * 0.09, None, 32)
    c = Pezzo(); ball(c, CROMO, (0, 0, 266), 31, seg=34, ring=24); ring_tube(c, OTTONE, giro(40, 36, 266), 5, 12); cyl(c, FERRO, (0, 0, 232), (0, 0, 242), 22, 26, 26)
    for i in range(6): d = giro(1, 6)[i]; loft(c, RAME, [d * 38 + V(0, 0, 268), d * 60 + V(0, 0, 282)], [(3, 3), (0.3, 0.3)], (0, 0, 1), 8)
    return [a, b, c]


def guscio_robot(p, c, seme):
    """Un corpo di robot spento, appeso per le spalle."""
    c = V(*c); rg = np.random.RandomState(seme); w = rg.uniform(-8, 8)
    loft(p, RUGGINE, [c + V(0, 0, 0), c + V(0, 0, -26), c + V(0, 0, -62)], [(17, 27), (18, 26), (11, 15)], (1, 0, 0), 20, 3.2); lastra(p, LAMIERA, c + V(16, 0, -22), (6, 38, 28), viti=True, n=(1, 0, 0)); ball(p, FERRO_S, c + V(8, w * 0.4, 14), (12, 11, 14), seg=22, ring=14); cyl(p, CENERE, c + V(18, w * 0.4, 15), c + V(21, w * 0.4, 15), 5, None, 14)
    for s in SY:
        if rg.uniform() < 0.75: cyl(p, FERRO, c + V(0, s * 32, -4), c + V(4 + w, s * 36, -46), 6.5, 5.5, 14); cyl(p, RUGG_S, c + V(4 + w, s * 36, -46), c + V(12, s * 34, -88), 7, 5, 14)
        else: cavo(p, [c + V(0, s * 30, -4), c + V(3, s * 34, -18), c + V(0, s * 31, -32)], 1.4, GOMMA, 14)
        cyl(p, FERRO, c + V(0, s * 10, -62), c + V(5 * s, s * 12, -108), 8, 6.5, 14); cyl(p, RUGGINE, c + V(5 * s, s * 12, -108), c + V(2, s * 13, -158), 8.5, 6, 14); lastra(p, FERRO_S, c + V(7, s * 13, -162), (28, 13, 8), n=(1, 0, 0))


def gru():
    """La gru dei corpi: il palo, il braccio e tre robot spenti appesi ai ganci (pezzi 2, 3, 4: cadono da soli)."""
    a = Pezzo(); lastra(a, FERRO_S, (0, 0, 14), (150, 150, 28), viti=True, n=(0, 0, 1))
    for x in SY:
        for y in SY: tubone(a, RUGGINE, (x * 24, y * 24, 26), (x * 17, y * 17, 500), 5.5, 6)
    for i in range(9):
        z = 40 + 50 * i; r = 24 - i * 0.8; s = SY[i % 2]
        for q in SY: cyl(a, FERRO, (s * r, q * r, z), (-s * r, q * r, z + 48), 2.6, None, 8); cyl(a, FERRO, (q * r, s * r, z), (q * r, -s * r, z + 48), 2.6, None, 8)
    lastra(a, RUGG_S, (0, 0, 506), (62, 62, 26), viti=True, n=(1, 0, 0))
    for y in (-13, 13): tubone(a, LAMIERA, (-96, y, 526), (330, y, 526), 6.5, 8)
    for i in range(12): cyl(a, FERRO, (-80 + 34 * i, -13, 526), (-62 + 34 * i, 13, 526), 2.6, None, 8)
    lastra(a, FERRO_S, (-94, 0, 500), (56, 58, 56), viti=True, n=(-1, 0, 0)); cavo(a, [(0, 0, 560), (150, 0, 556), (320, 0, 534)], 2.2, GOMMA, 20); cavo(a, [(0, 0, 560), (-50, 0, 552), (-92, 0, 534)], 2.2, GOMMA, 12); cyl(a, FERRO, (0, 0, 518), (0, 0, 564), 7, 5, 14)
    out = [a]
    for i, x in enumerate((120, 210, 300)):
        p = Pezzo(); top = (420, 380, 430)[i]
        for k in range(int((518 - top - 30) / 11)): z = 516 - 11 * k; q = giro(4.6, 10); ring_tube(p, FERRO, [V(x + (c[0] if k % 2 else 0), 0 if k % 2 else c[0], z + c[1] * 1.5) for c in q], 1.4, 6)
        tube(p, CROMO, [V(x, 0, top + 34), V(x + 9, 0, top + 24), V(x, 0, top + 14), V(x - 9, 0, top + 20)], 2.6, 1.2, 9, 24); cavo(p, [(x, -24, top), (x, 0, top + 16), (x, 24, top)], 1.8, FERRO, 16); guscio_robot(p, (x, 0, top - 4), 3 + i); out.append(p)
    return out


# ---------------------------------------------------------------- FEDELI
def muro_ali():
    """Due ali di marmo piegate a scudo, una per parte, e lo zoccolo d'oro nel mezzo."""
    z = Pezzo(); box(z, FD.MARMO, (0, 0, 14), (62, 340, 28), bev=0.1); box(z, FD.ORO, (0, 0, 30), (54, 328, 5), bev=0.2); box(z, FD.MARMO, (0, 0, 74), (34, 40, 90), bev=0.1); ball(z, FD.ANIMA, (20, 0, 92), 11, seg=24, ring=16); band_ring(z, FD.ORO, (19, 0, 92), 15, 4, 3, rot(90, 0, 0), 34); out = [z]
    for s in SY:
        p = Pezzo(); [box(p, FD.MARMO, (-5, s * (31 + 26 * i), 30 + (92 + 16 * math.sin(PI * (i + 0.6) / 6)) / 2), (9, 26.5, 92 + 16 * math.sin(PI * (i + 0.6) / 6)), bev=0.12) for i in range(5)]; loft(p, FD.MARMO, [V(-2, s * 18, 118), V(4, s * 78, 146), V(0, s * 138, 128), V(-4, s * 166, 92)], [(11, 9), (12, 9), (9, 7), (4, 3)], (1, 0, 0), 20); loft(p, FD.ORO, [V(6, s * 20, 124), V(14, s * 78, 153), V(8, s * 138, 134)], [(3, 2.4), (3.4, 2.6), (1.4, 1.2)], (1, 0, 0), 12)
        for r in range(3):
            n = 11 - r
            for i in range(n): u = (i + 0.5) / n; a = V(3 + 4 * r, s * (20 + 140 * u), 124 + 26 * math.sin(PI * min(1, u * 1.2)) - 12 * r); b = V(8 + 5 * r, s * (24 + 150 * u), max(30, 32 + 44 * r + 10 * u)); FD.piuma(p, a, b, 13, (1, 0, 0), 10 * r + i, 1.0)
        out.append(p)
    return out


def braciere():
    """Il braciere: il tripode d'oro e la coppa col fuoco sacro (la fiamma viva la fa il gioco)."""
    a = Pezzo(); box(a, FD.MARMO, (0, 0, 8), (116, 116, 16), bev=0.12)
    for i in range(3):
        d = giro(1, 3)[i]; tube(a, FD.ORO, [d * 48 + V(0, 0, 14), d * 30 + V(0, 0, 60), d * 38 + V(0, 0, 118)], 5.5, 4.2, 14, 40); ball(a, FD.ORO, d * 49 + V(0, 0, 20), (10, 10, 7), seg=18, ring=12); ball(a, FD.ORO, d * 39 + V(0, 0, 122), 7, seg=18, ring=12)
    ring_tube(a, FD.ORO, giro(31, 36, 62), 2.8, 10); ball(a, FD.MARMO, (0, 0, 62), 9, seg=20, ring=14)
    b = Pezzo(); loft(b, FD.MARMO, [V(0, 0, 100), V(0, 0, 108), V(0, 0, 124), V(0, 0, 142), V(0, 0, 146)], [9, 30, 48, 56, 55], (1, 0, 0), 44); ring_tube(b, FD.ORO, giro(56, 48, 144), 4, 12); cyl(b, CENERE, (0, 0, 141), (0, 0, 148), 49, 44, 32)
    for i in range(12): q = giro(rnd(i) * 34, 12, 149)[i]; ball(b, FD.ANIMA if i % 2 else CENERE, q, 7, seg=10, ring=8)
    for i in range(9): q = giro(55, 9, 124)[i]; ball(b, FD.ORO, q * V(0.93, 0.93, 1), 4, seg=12, ring=8)
    return [a, b]


def rnd(i): return 0.35 + 0.6 * abs(math.sin(i * 12.9))


def campana():
    """La campana caduta dal campanile: inclinata, incrinata, col batacchio di fuori."""
    R = rot(-28, 14, 0); O = V(0, 0, 30); g = lambda x, y, z: O + R @ V(x, y, z)
    a = Pezzo(); P = [(0, 88), (8, 90), (22, 78), (60, 64), (110, 54), (146, 42), (160, 20), (164, 3)]
    loft(a, FD.ORO, [g(0, 0, z) for z, _ in P], [r for _, r in P], R @ V(1, 0, 0), 52)
    for z, r in ((10, 91), (30, 75), (108, 56), (142, 45)): ring_tube(a, FD.ORO, [g(q[0], q[1], z) for q in giro(r, 46)], 2.8, 10)
    for i in range(10): q = giro(62, 10)[i]; ball(a, FD.MARMO, g(q[0], q[1], 72), 5.5, seg=14, ring=10); q = giro(68, 10, 0, 0.31)[i]; ball(a, FD.ORO, g(q[0], q[1], 52), 4, seg=12, ring=8)
    for s in SY: tube(a, FD.ORO, [g(s * 20, 0, 158), g(s * 18, 0, 180), g(0, 0, 188)], 5, 5, 12, 20)
    b = Pezzo()
    for i, (x, y, l) in enumerate(((-86, -60, 48), (74, 82, 40), (-40, 104, 34), (96, -44, 30), (-104, 30, 36))): box(b, FD.MARMO, (x, y, l * 0.3), (l, l * 0.8, l * 0.6), rot(9 * i, 6 * i, 37 * i), 0.14)
    loft(b, FERRO, [g(20, 0, -26), g(34, 0, -70)], [(5, 5), (7, 7)], (0, 1, 0), 14); ball(b, FERRO, g(36, 0, -76) + V(0, 0, 24), 15, seg=22, ring=16); return [a, b]


def angelo():
    """La statua: il corpo col panneggio, la testa, due ali e un braccio con la spada; ognuno si stacca."""
    a = Pezzo(); box(a, FD.MARMO, (0, 0, 22), (150, 150, 44), bev=0.08); box(a, FD.ORO, (0, 0, 46), (138, 138, 5), bev=0.2); Z = np.linspace(48, 218, 12)
    loft(a, FD.MARMO, [V(3 * math.sin(z * 0.03), 0, z) for z in Z], [(48 - 27 * math.sin((z - 48) / 170 * PI * 0.55), 54 - 30 * math.sin((z - 48) / 170 * PI * 0.55)) for z in Z], (1, 0, 0), 48, disp=None)
    for i in range(18): c = giro(1, 18)[i]; k = 0.75 + 0.25 * math.sin(i * 7.0); tube(a, FD.MARMO, [V(c[0] * 47, c[1] * 53, 50), V(c[0] * 35, c[1] * 40, 118), V(c[0] * 25 * k, c[1] * 28 * k, 190)], 5.6, 1.8, 10, 30)
    loft(a, FD.MARMO, [V(0, 0, 204), V(4, 0, 236), V(5, 0, 268), V(2, 0, 288)], [(19, 23), (23, 32), (22, 38), (9, 11)], (1, 0, 0), 34); band_ring(a, FD.ORO, (2, 0, 208), 26, 7, 3, None, 44); tube(a, FD.ORO, [V(14, -34, 276), V(27, 0, 244), V(12, 28, 212)], 3, 3, 10, 26)
    tube(a, FD.MARMO, [V(4, 38, 272), V(20, 52, 234), V(44, 24, 226)], 10, 7, 16, 28); b = Pezzo(); loft(b, FD.MARMO, [V(2, 0, 284), V(3, 0, 300)], [(9, 9), (8.5, 8.5)], (1, 0, 0), 20); ball(b, FD.MARMO, (6, 0, 320), (17, 14, 21), seg=34, ring=24); loft(b, FD.MARMO, [V(21, 0, 324), V(26, 0, 317), V(21, 0, 314)], [(2, 2), (3, 2.6), (2, 2)], (0, 1, 0), 10)
    for s in SY: ball(b, FD.ANIMA, (20, s * 5.6, 323), (2.4, 3.4, 1.5), seg=14, ring=10)
    for i in range(14): t = i / 13.0; q = PI * (0.5 + t); tube(b, FD.MARMO, [V(2 - 14 * abs(math.cos(q)) * 0.4, 14 * math.sin(q * 2), 338), V(-13, 15 * math.sin(q * 2 + 0.4), 322), V(-12, 13 * math.sin(q * 2 + 0.9), 298)], 3.4, 1.2, 8, 18)
    band_ring(b, FD.ORO, (-4, 0, 334), 27, 4, 2.4, rot(90, 0, 0), 48); out = [a, b]
    for s in SY:
        w = Pezzo(); H = (404, 330)[0 if s < 0 else 1]; tube(w, FD.MARMO, [V(-16, s * 12, 262), V(-32, s * 54, 330), V(-28, s * 104, H)], 10, 5, 16, 34)
        for r in range(2):
            for i in range(9 - r): u = (i + 0.6) / (9 - r); A = V(-18, s * 14, 266) * (1 - u) + V(-28, s * 104, H - 6) * u + V(0, 0, 18 * math.sin(PI * u)); FD.piuma(w, A, A + V(-8 + 6 * r, s * (18 + 42 * u), -(96 + 62 * u) * (1 - 0.42 * r)), 15, (1, 0, 0), 20 * r + i, 1.0)
        out.append(w)
    q = Pezzo(); tube(q, FD.MARMO, [V(4, -38, 272), V(24, -60, 300), V(46, -54, 338)], 10, 7, 16, 28); ball(q, FD.MARMO, (47, -54, 344), 9, seg=18, ring=12); loft(q, FD.ORO, [V(47, -78, 356), V(47, -30, 356)], [(4, 4), (4, 4)], (0, 0, 1), 12); loft(q, FD.MARMO, [V(47, -54, 358), V(47, -54, 440), V(47, -54, 462)], [(3, 9), (2.4, 7), (0.3, 0.3)], (1, 0, 0), 4); out.append(q); return out


def reliquiario():
    """Il reliquiario: la teca coi quattro vetri colorati, la guglia, la luce dentro (se si rompe acceca)."""
    a = Pezzo(); box(a, FD.MARMO, (0, 0, 16), (142, 142, 32), bev=0.1); box(a, FD.MARMO, (0, 0, 46), (112, 112, 30), bev=0.1); box(a, FD.ORO, (0, 0, 64), (120, 120, 7), bev=0.25)
    b = Pezzo(); ball(b, FD.ANIMA, (0, 0, 126), 22, seg=30, ring=20); R4 = [rot(0, 90 * i, 0) if False else np.array([[math.cos(i * PI / 2), -math.sin(i * PI / 2), 0], [math.sin(i * PI / 2), math.cos(i * PI / 2), 0], [0, 0, 1.0]]) for i in range(4)]
    for i, R in enumerate(R4):
        cyl(b, FD.ORO, R @ V(46, 46, 66), R @ V(46, 46, 186), 6, 5, 18); ball(b, FD.ORO, R @ V(46, 46, 192), 8, seg=16, ring=12)
        for r in range(3):
            for c in range(2): box(b, VETRI[(i + r + c) % 4], R @ V(45, -19 + 38 * c, 86 + 37 * r), (3, 35, 34), R, 0.1)
        for z in (68, 104, 141, 179): cyl(b, FD.ORO, R @ V(46, -44, z), R @ V(46, 44, z), 2.4, None, 10)
        cyl(b, FD.ORO, R @ V(47, 0, 68), R @ V(47, 0, 179), 2.2, None, 10)
    c = Pezzo(); box(c, FD.ORO, (0, 0, 190), (112, 112, 8), bev=0.25); loft(c, FD.MARMO, [V(0, 0, 194), V(0, 0, 224), V(0, 0, 276)], [(56, 56), (34, 34), (6, 6)], (1, 0, 0), 4); ball(c, FD.ORO, (0, 0, 280), 9, seg=20, ring=14); cyl(c, FD.ORO, (0, 0, 284), (0, 0, 322), 2.8, None, 12); cyl(c, FD.ORO, (0, -13, 308), (0, 13, 308), 2.6, None, 12)
    for R in R4: tube(c, FD.ORO, [R @ V(52, 52, 194), R @ V(30, 30, 226), R @ V(6, 6, 274)], 3.4, 2, 10, 20)
    return [a, b, c]


# ---------------------------------------------------------------- FNORD
def costole():
    """Cinque costole di bestia piantate a terra: fra l'una e l'altra ci passa lo sputo."""
    out = []
    for i in range(5):
        p = Pezzo(); y = -152 + 76 * i; h = (150, 196, 214, 186, 142)[i]; s = SY[i % 2]
        tube(p, FN.OSSO if hasattr(FN, "OSSO") else CA.OSSO, [V(-10, y, -10), V(-22, y + 5 * s, h * 0.4), V(-4, y + 4 * s, h * 0.8), V(38, y, h)], 13.5, 2.0, 18, 46, 5, 0.10); ball(p, CA.LACCA, (-9, y, 4), (30, 36, 20), seg=26, ring=16); ball(p, TERRA_V, (6, y + 14 * s, 2), (24, 22, 13), seg=22, ring=14)
        for k in range(3): FN.corno(p, V(-24 + 6 * k, y, h * (0.30 + 0.17 * k)), V(-1, 0, 0.5), 15, 3.0, (0.2, 0, 0.6))
        ball(p, CA.ACIDO, (14, y - 20 * s, 12), 6, seg=16, ring=12); out.append(p)
    return out


def sacche():
    """Le sacche d'acido: quattro bolle verdi strette dalle vene, sopra un letto di carne."""
    a = Pezzo(); ball(a, TERRA_V, (0, 0, 2), (108, 112, 20), seg=44, ring=20)
    for i in range(11): d = giro(1, 11)[i]; tube(a, CA.LACCA, [d * 54 + V(0, 0, 16), d * 96 + V(0, 0, 14), d * (122 + 14 * (i % 3)) + V(0, 0, 0)], 6, 1.2, 10, 24)
    out = [a]
    for i, (x, y, r, h) in enumerate(((-20, -44, 42, 48), (-26, 44, 38, 44), (46, 6, 34, 36), (-14, 2, 40, 92))):
        p = Pezzo(); ball(p, BOLLA, (x, y, h), (r, r, r * 1.12), seg=36, ring=24)
        for k in range(9):
            q = i + k * 2 * PI / 9; L = [V(x, y, h) + V(math.cos(q + 0.5 * math.sin(e * 2 + k)) * math.sin(e), math.sin(q + 0.5 * math.sin(e * 2 + k)) * math.sin(e), -1.12 * math.cos(e)) * r * 1.01 for e in np.linspace(0.35, 2.95, 9)]
            tube(p, VENA, L, 3.6, 1.1, 9, 44); tube(p, VENA, [L[4], (L[4] + L[6]) / 2 + unit(L[5] - V(x, y, h)) * r * 0.10 + V(0, 0, 0), L[6] + V(math.cos(q + 1.4), math.sin(q + 1.4), 0) * r * 0.22], 1.8, 0.6, 7, 18)
        for k in range(5): d = unit(V(math.cos(k * 2.4 + i), math.sin(k * 2.4 + i), 0.5 * math.sin(k * 1.7))); ball(p, CA.ACIDO, V(x, y, h) + d * V(1, 1, 1.12) * r * 0.97, r * 0.13, seg=14, ring=10)
        ball(p, CA.CARNE, (x, y, h + r * 1.10), (9, 9, 6), seg=16, ring=10); out.append(p)
    return out


def bozzolo():
    """Il bozzolo appeso a un arco d'osso: dentro si vede qualcosa che si muove."""
    a = Pezzo(); oss = CA.OSSO if hasattr(CA, "OSSO") else FN.OSSO; tube(a, oss, [V(0, -92, -8), V(0, -88, 130), V(0, -40, 236), V(0, 0, 252), V(0, 40, 236), V(0, 88, 130), V(0, 92, -8)], 15, 15, 18, 90, 6, 0.1)
    for s in SY:
        ball(a, CA.LACCA, (0, s * 91, 4), (32, 30, 22), seg=26, ring=16)
        for k in range(4): FN.corno(a, V(0, s * (90 - 8 * k), 80 + 38 * k), V(0, s, 0.5), 20, 3.6, (0, 0.2 * s, 0.6))
    b = Pezzo(); Z = [(246, 3), (228, 10), (206, 26), (172, 39), (134, 42), (100, 32), (78, 14), (68, 2)]; loft(b, SETA, [V(0, 0, z) for z, _ in Z], [r for _, r in Z], (1, 0, 0), 40)
    for i in range(16): t0 = i * 0.39; T = np.linspace(0, 1, 26); tube(b, SETA, [V((np.interp(z, [68, 78, 100, 134, 172, 206, 228, 246], [2, 14, 32, 42, 39, 26, 10, 3]) + 1.2) * math.cos(t0 + t * (2.4 if i % 2 else -2.4)), (np.interp(z, [68, 78, 100, 134, 172, 206, 228, 246], [2, 14, 32, 42, 39, 26, 10, 3]) + 1.2) * math.sin(t0 + t * (2.4 if i % 2 else -2.4)), z) for t in T for z in [244 - 174 * t]], 1.5, 1.5, 7, 60)
    ball(b, CA.ACIDO, (30, 0, 140), (15, 17, 28), seg=26, ring=18); ball(b, CA.LACCA, (39, 2, 142), (8, 8, 18), seg=20, ring=14); return [a, b]


def colonna():
    """La colonna di seta: il fusto stretto in vita, la corona di spuntoni a cui il gioco attacca i fili."""
    a = Pezzo(); Z = [(-6, 82), (18, 60), (80, 34), (160, 24), (230, 27)]; loft(a, SETA, [V(4 * math.sin(z * 0.02), 0, z) for z, _ in Z], [r for _, r in Z], (1, 0, 0), 36)
    for i in range(14): d = giro(1, 14)[i]; tube(a, SETA, [d * 104 + V(0, 0, -2), d * 56 + V(0, 0, 26), d * 33 + V(4, 0, 92), d * 26 + V(2, 0, 200)], 5, 2.2, 10, 40)
    b = Pezzo(); Z = [(224, 27), (300, 28), (356, 40), (392, 58), (402, 40)]; loft(b, SETA, [V(4 * math.sin(z * 0.02), 0, z) for z, _ in Z], [r for _, r in Z], (1, 0, 0), 36)
    for i in range(8): d = giro(1, 8)[i]; FN.corno(b, d * 48 + V(0, 0, 384), d + V(0, 0, 0.5), 46, 6.0, (0, 0, 0.7)); tube(b, SETA, [d * 26 + V(0, 0, 236), d * 30 + V(0, 0, 310), d * 54 + V(0, 0, 384)], 2.4, 4, 10, 30)
    for i in range(5): d = giro(1, 5, 0, 0.4)[i]; ball(b, CA.ACIDO, d * 35 + V(0, 0, 336 + 6 * i), 7, seg=16, ring=12)
    return [a, b]


def funghi():
    """Quattro funghi che fanno luce: il cappello e' un pezzo a parte per ognuno (il gioco lo chiude se passa qualcuno)."""
    a = Pezzo(); D = ((0, 0, 186, 62), (68, 58, 112, 40), (-54, 70, 82, 32), (30, -78, 132, 46)); ball(a, TERRA_V, (6, 6, 0), (104, 108, 15), seg=40, ring=16); oss = CA.OSSO if hasattr(CA, "OSSO") else FN.OSSO
    for x, y, h, r in D: tube(a, oss, [V(x * 0.8, y * 0.8, -4), V(x * 1.06, y, h * 0.5), V(x, y, h - 8)], r * 0.24, r * 0.14, 18, 30, 6, 0.08)
    out = [a]
    for x, y, h, r in D:
        p = Pezzo(); c = V(x, y, h); loft(p, CA.LACCA, [c + V(0, 0, -r * 0.18), c + V(0, 0, -r * 0.05), c + V(0, 0, r * 0.26), c + V(0, 0, r * 0.52), c + V(0, 0, r * 0.62)], [r * 0.95, r, r * 0.80, r * 0.42, 1.0], (1, 0, 0), 44); cyl(p, CA.ACIDO, c + V(0, 0, -r * 0.24), c + V(0, 0, -r * 0.14), r * 0.80, r * 0.90, 40)
        for i in range(22): d = giro(1, 22)[i]; loft(p, CA.CARNE, [c + d * r * 0.16 + V(0, 0, -r * 0.20), c + d * r * 0.9 + V(0, 0, -r * 0.18)], [(1.0, r * 0.07), (0.7, r * 0.03)], np.cross(d, V(0, 0, 1)), 6)
        for i in range(9): d = giro(1, 9, 0, r)[i]; k = rnd(i + int(r)); ball(p, CA.ACIDO, c + d * r * (0.88 - 0.55 * (1 - k)) + V(0, 0, r * (0.18 + 0.30 * (1 - k))), r * 0.075, seg=12, ring=8)
        out.append(p)
    return out


# nome: (funzione, triangoli per pezzo)
PEZZI = {"R_Barricata": (barricata, 7000), "R_Generatore": (generatore, 9000), "R_Braccio": (braccio, 8000), "R_Bobina": (bobina, 9000), "R_Gru": (gru, 9000),
         "O_Muro": (muro_ali, 11000), "O_Braciere": (braciere, 8000), "O_Campana": (campana, 9000), "O_Angelo": (angelo, 11000), "O_Reliquiario": (reliquiario, 9000),
         "V_Costole": (costole, 4500), "V_Sacche": (sacche, 6000), "V_Bozzolo": (bozzolo, 10000), "V_Colonna": (colonna, 9000), "V_Funghi": (funghi, 5000)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; foto = "foto" in a[2:]; nomi = [x for x in a[2:] if x != "foto"]
    for n, (f, tri) in PEZZI.items():
        if nomi and n not in nomi: continue
        clear()
        try: parti = f()
        except Exception as e: import traceback; traceback.print_exc(); print("CAMPO GUASTO", n, repr(e), flush=True); continue
        ogg = []; lo = V(1e9, 1e9, 1e9); hi = -lo
        for i, p in enumerate(parti):
            P = np.vstack(p.v); lo = np.minimum(lo, P.min(0)); hi = np.maximum(hi, P.max(0)); print("CAMPO %s_%d min %s max %s" % (n, i + 1, P.min(0).astype(int), P.max(0).astype(int)), flush=True)
            finish(p, 4 if foto else 8, ao_dist=40.0, salto=6 if foto else 1); o = IB.to_obj(p, "SM_CB_%s_%d" % (n, i + 1)); ogg.append(o)
            if foto: o.data.materials.append(IB.mat_foto())
        if foto: IB.photo(os.path.abspath(os.path.join(a[1], n + ".png")), tuple((lo + hi) / 2), float(np.linalg.norm(hi - lo)) * 1.7, yaw=32, pitch=12, size=(560, 560), samples=24)
        else:
            for o in ogg: k = IB.decima(o, tri); IB.esporta([o], os.path.abspath(a[0])); print("CAMPO", o.name, k, flush=True)


if __name__ == "__main__": main()

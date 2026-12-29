# EYE IN THE SKY - (Claude delle costruzioni) I MOBILI DELLE CASERME, unici per fazione (scelti da Simo: culla di ricarica, nicchia, alveare).
#   SM_MOB_<R|O|V>_<nome>: davanti = +X, il muro dietro (-X), origine a terra in mezzo. Misure massime: EyeBase::PropSize (EyeBarracksPlan.cpp), in cm:
#   Giaciglio 95 x 110 x 225, Rastrelliera 50 x 150 x 170, Armadio 60 x 100 x 190, Lettino 210 x 90 x 90, Medicine 50 x 110 x 190
#   blender -b --factory-startup --python Tools/mobili_blender.py -- <foto|fbx> <cartella> [pezzi]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
from scolpito import scolpisci, rum, cresta
import tempio_blender as TE, sale_fazioni_blender as SA
TE.scolpisci = SA.scolpisci = lambda p, *a, **k: p   # le figure si scolpiscono una volta sola, col mobile
MISURE = {"Giaciglio": (95, 110, 225), "Rastrelliera": (50, 150, 170), "Armadio": (60, 100, 190), "Lettino": (210, 90, 90), "Medicine": (50, 110, 190),
          "Barile": (60, 60, 95), "Casse": (120, 120, 120), "Console": (80, 150, 160), "Scaffale": (50, 160, 210), "Mappa": (190, 250, 110), "Divano": (90, 190, 90), "Trono": (90, 90, 200)}
GH, FE, RU, OT, BR, OCC = SA.GHISA, SA.FERRO, SA.RUGG, SA.OTT, SA.BRACE, SA.OCCHIO
MA, MS, OA, OS_, LU, PI_ = TE.MARMO, TE.MARMOS, TE.ORO, TE.OROS, TE.LUCE, PIETRA
CH = Mat((0.046, 0.050, 0.026), 0.30, 0.15, edge=(0.15, 0.13, 0.07), var=0.4); CR = Mat((0.100, 0.028, 0.024), 0.40, 0.0, edge=(0.18, 0.065, 0.05), var=0.5)
RES = Mat((0.20, 0.15, 0.045), 0.16, 0.0, edge=(0.34, 0.27, 0.10), var=0.45); AC = Mat((0.105, 0.21, 0.022), 0.10, 0.0, glow=0.20, edge=(0.20, 0.36, 0.05), var=0.75); OSS = Mat((0.34, 0.29, 0.20), 0.5, 0.0, edge=(0.46, 0.41, 0.31), var=0.3); BUIO = Mat((0.012, 0.010, 0.009), 0.8, 0.0, var=0.1)
FRED = Mat((0.115, 0.105, 0.098), 0.42, 0.85, edge=(0.30, 0.27, 0.24), var=0.35); SPENTO = Mat((0.36, 0.075, 0.028), 0.4, 0.0, glow=0.16, var=0.2)
TR = {id(m): 'ferro' for m in (GH, FE, RU, FRED)}; TO = {id(m): 'marmo' for m in (MA, MS)}; TV = {id(CH): 'chitina', id(CR): 'carne', id(OSS): 'osso'}
bul = SA.bullone


def robot():
    """Il soldato Seguace spento (184 cm, piedi a z 4): figura dello stampo, piu' mani, giunti, cavi e piastre rifinite."""
    p = SA.massa(FRED, SPENTO, SPENTO)
    for s in SY:
        w = V(16, s * 37, 66); cyl(p, OT, w + V(-1, 0, 5), w + V(0, 0, -1), 7.4, seg=20); cuscino(p, FRED, w + V(1.5, 0, -7), (10, 7, 12))
        for k in range(4):   # le dita, a due falangi con lo snodo
            b = w + V(-3.6 + 3.0 * k, -s * .5, -12.5); m = b + V(.8, -s * .6, -5.4 + .5 * abs(k - 1.4)); loft(p, FRED, [b, m], [(1.35, 1.6)] * 2, (1, 0, 0), 10, exp=4); ball(p, OT, m, (1.4, 1.5, 1.4), seg=10, ring=8); loft(p, FRED, [m, m + V(.6, -s * 1.8, -4.8)], [(1.2, 1.4), (.8, .9)], (1, 0, 0), 10, exp=4)
        loft(p, FRED, [w + V(6, 0, -6), w + V(9.5, -s * 1, -11), w + V(9.5, -s * 1.8, -15)], [(1.8, 1.9), (1.5, 1.6), (.9, 1.0)], (0, 1, 0), 10, exp=4)
        for r, d in ((9.5, 0), (6.5, 1.4)): cyl(p, GH if d else RU, (0, s * (49.2 + d), 138), (0, s * (50.4 + d), 138), r, seg=26)
        bul(p, (0, s * 51.5, 138), (0, s, 0), 2.6); cyl(p, OT, (0, s * 45, 98), (0, s * 47.5, 98), 5.5, seg=20); cyl(p, OT, (1, s * 26, 44), (1, s * 28.5, 44), 6, seg=20); cyl(p, OT, (-2, s * 24, 88), (-2, s * 28, 88), 7, seg=22)
        cyl(p, OT, (-9, s * 40, 122), (-8, s * 41, 110), 2.6, seg=12); cyl(p, SA.ALBERO, (-8, s * 41, 111), (-3, s * 41, 98), 1.4, seg=10); cyl(p, OT, (-10, s * 16, 74), (-9, s * 16, 60), 3, seg=12); cyl(p, SA.ALBERO, (-9, s * 16, 61), (-6, s * 16, 44), 1.6, seg=10)
        for k in range(3): tube(p, GH, [(-11 + 3 * k, s * (12 - 2 * k), 150), (-9 + 6 * k, s * (12 - 2 * k), 155), (-7 + 5 * k, s * (8 - 1.5 * k), 160)], 1.2, seg=8, n=18, ridges=12, depth=.16); tube(p, OT, [(6, s * (13 - 3 * k), 111), (11 - k, s * (11 - 3 * k), 101), (6, s * (13 - 3 * k), 91)], 1.3, seg=8, n=20, ridges=9, depth=.14)
        [bul(p, (18.4, s * y, z), (1, 0, 0), 1.0) for y, z in ((15, 119), (3.5, 119), (15, 136.5), (3.5, 129))]; [bul(p, (14.2, s * (15 + e * 5.5), z), (1, 0, 0), .9) for e in SY for z in (56, 70)]; cuscino(p, RU, (10, s * 15, 34), (7, 14, 11)); cuscino(p, RU, (16.6, s * 9, 128), (2.4, 9, 3))
    cuscino(p, GH, (4, 0, 90), (24, 24, 9)); [cuscino(p, RU, (15.6, y, 90), (2.4, 9, 6)) for y in (-10, 0, 10)]; ring_tube(p, OT, np.array([(18.6, 8.6 * math.cos(a), 130 + 8.6 * math.sin(a)) for a in np.arange(26) * PI / 13]), 1.3, 8); return p


def unisci(p, q, t=(0, 0, 0), R=None, s=1.0): return p.join(q, R=(np.eye(3) if R is None else R) * s, t=V(*t))


# ---------------------------------------------------------------- Seguaci
def R_Giaciglio():
    """La culla di ricarica: il robot spento sta in piedi, agganciato ai cavi."""
    p = Pezzo(); cuscino(p, GH, (0, 0, 7), (92, 106, 14)); cuscino(p, FE, (6, 0, 15), (58, 60, 5)); box(p, GH, (-38, 0, 112), (12, 78, 196), bev=.2)
    for s in SY:
        loft(p, RU, [(-30, s * 45, 12), (-30, s * 45, 200)], [(9, 7)] * 2, (1, 0, 0), 14, exp=6); loft(p, FE, spline([(-30, s * 45, 196), (-14, s * 45, 214), (16, s * 40, 217), (34, s * 30, 206)], 14), [(7, 6)] * 14, (0, 1, 0), 12, exp=4)
        for z in range(24, 200, 25): bul(p, (-21, s * 45, z), (1, 0, 0), 3)
        cyl(p, OT, (-22, s * 45, 60), (-22, s * 45, 118), 6.5, seg=16); cyl(p, SA.ALBERO, (-22, s * 45, 116), (-22, s * 45, 142), 3.4, seg=12); cuscino(p, FE, (-8, s * 43, 143), (32, 12, 13)); loft(p, FE, [(6, s * 42, 143), (16, s * 36, 143), (17, s * 27, 141)], [(6, 5), (6, 4), (4, 2.5)], (0, 0, 1), 12, exp=4)   # i bracci che tengono le spalle
        for k, (z0, z1, y) in enumerate(((188, 172, 8), (168, 152, 13), (150, 112, 15), (96, 100, 12))):
            tube(p, OT if k % 2 else GH, [(-33, s * (30 - 4 * k), z0), (-20, s * (36 - 2 * k), z0 + 4), (-17, s * (30 - 3 * k), (z0 + z1) / 2 - 8), (-10, s * y, z1)], 2.8, 2.2, seg=9, n=34, ridges=16, depth=.14)
        ring_tube(p, FE, np.array([(-31 + .5 * math.cos(a), s * 24 + 9 * math.cos(a), 34 + 9 * math.sin(a)) for a in np.arange(24) * PI / 12]), 2, 8); cuscino(p, BR, (-31.5, s * 24, 34), (3, 13, 13))
        for k in range(4): cuscino(p, BR if k < 3 else SPENTO, (44.6, s * (7 + 7 * k), 8), (3, 4.6, 4)); bul(p, (25 - 19 * k, s * 52, 8), (0, s, 0), 2.4)
        cuscino(p, FE, (4, s * 15, 21), (40, 21, 7)); loft(p, RU, [(-14, s * 25, 18), (-14, s * 26, 38), (-6, s * 25, 48)], [(4, 3)] * 3, (1, 0, 0), 10, exp=4)   # i fermi dei piedi
    cuscino(p, FE, (30, 0, 207), (16, 66, 15)); cuscino(p, OCC, (38.5, 0, 207), (2.4, 44, 4.5)); [bul(p, (38, y, 207), (1, 0, 0), 2.4) for y in (-28, 28)]
    cyl(p, GH, (-8, 0, 219), (-8, 0, 206), 15, seg=24); cyl(p, OT, (-8, 0, 207), (-8, 0, 202), 11, 8, seg=20); [tube(p, GH, [(-10 + 4 * math.cos(a), 6 * math.sin(a), 206), (-13 + 6 * math.cos(a), 9 * math.sin(a), 198), (-9, 5 * math.sin(a), 191)], 1.7, 1.4, seg=7, n=16) for a in (0, 2.1, 4.2)]
    for k in range(9): box(p, GH, (-30.5, 0, 60 + 14 * k), (4, 34 - 8 * (k % 2), 7), bev=.25)
    for z in (104, 118): cuscino(p, BR, (-28.6, -13, z), (2, 5, 5)); cuscino(p, SPENTO, (-28.6, 13, z), (2, 5, 5))
    unisci(p, robot(), (2, 0, 24), None, .93); return scolpisci(p, TR, 5, 60000, .55, 2.2)


def fucile(p, c, R, m, n, l):
    """Un fucile in piedi, 120 cm: m il corpo, n la canna, l la luce."""
    q = Pezzo(); loft(q, m, [(0, 0, 0), (2, 0, 14), (0, 0, 30), (0, 0, 66)], [(8, 3.4), (6, 3), (6.5, 4), (5.5, 4)], (1, 0, 0), 14, exp=4); cyl(q, n, (0, 0, 64), (0, 0, 116), 2.4, 2.1, seg=14); [ring_tube(q, m, np.array([(3.6 * math.cos(a), 3.6 * math.sin(a), z) for a in np.arange(16) * PI / 8]), 1.1, 6) for z in (72, 80, 88, 96, 114)]
    loft(q, n, [(-6, 0, 34), (-14, 0, 26), (-16, 0, 20)], [(3.4, 2.6), (3.4, 2.6), (2, 2)], (0, 0, 1), 12, exp=3); cuscino(q, n, (8, 0, 50), (9, 5, 22)); cuscino(q, l, (6.2, 0, 34), (1.4, 5, 3)); cyl(q, n, (6, 0, 60), (6, 0, 76), 2.4, seg=12); unisci(p, q, c, R)


def R_Rastrelliera():
    p = Pezzo(); cuscino(p, GH, (0, 0, 6), (48, 146, 12)); box(p, GH, (-20, 0, 88), (7, 140, 156), bev=.25); cuscino(p, FE, (-4, 0, 164), (38, 146, 11))
    for s in SY: loft(p, RU, [(-8, s * 69, 10), (-8, s * 69, 162)], [(12, 4)] * 2, (1, 0, 0), 14, exp=7); [bul(p, (5, s * 69, 22 + 22 * k), (1, 0, 0), 2.6) for k in range(7)]
    for z, x in ((22, 16), (106, 13)): cuscino(p, RU, (-6, 0, z), (2 * x, 132, 7))
    for i in range(5): y = -52 + 26 * i; fucile(p, (0, y, 25), rot(0, 0, 0) @ rot(3, 0, 0) if False else np.eye(3), FRED, GH, BR); [loft(p, OT, [(6, y + s * 5, 107), (13, y + s * 6, 109), (15, y + s * 1.5, 110)], [(2, 2), (2, 2), (1, 1)], (0, 0, 1), 9) for s in SY]; cuscino(p, BR, (17, y, 6.5), (3, 11, 3.5)); tube(p, GH, [(-16, y, 146), (-6, y + 4, 141), (-3, y, 130)], 1.6, 1.3, seg=8, n=18)
    cuscino(p, OCC, (15.5, 0, 164), (2.4, 60, 3.4)); [bul(p, (15, y, 164), (1, 0, 0), 2.6) for y in (-62, -46, 46, 62)]; ingr(p, (-15, 0, 134), 15, OT); return scolpisci(p, TR, 5, 34000, .5, 2.2)


def ingr(p, c, r, m, n=14):
    c = V(*c); cyl(p, m, c, c + V(4, 0, 0), r, seg=36); cyl(p, GH, c, c + V(6.5, 0, 0), r * .35, seg=18); [box(p, m, c + V(2, (r + 1.5) * math.cos(a), (r + 1.5) * math.sin(a)), (4, 5, r * .24), R=rot_x(a)) for a in np.arange(n) * 2 * PI / n]


def rot_x(a): c, s = math.cos(a), math.sin(a); return np.array([[1, 0, 0], [0, c, -s], [0, s, c.real]])


def R_Armadio():
    p = Pezzo(); cuscino(p, GH, (-2, 0, 95), (52, 96, 186), exp=16, n=8); cuscino(p, GH, (0, 0, 5), (58, 98, 10))
    for s in SY:
        cuscino(p, RU, (25, s * 23.5, 94), (6, 43, 164), exp=16, n=8); [loft(p, FE, [(28.5, s * 23.5 - 15, z), (28.5, s * 23.5 + 15, z)], [(1.6, 2.4)] * 2, (1, 0, 0), 10, exp=4) for z in (132, 139, 146, 153)]; [bul(p, (27.5, s * 23.5 + a * 18, z), (.0 + 1, 0, 0), 1.9) for a in SY for z in (18, 56, 94, 122, 170)]
        [cyl(p, FE, (25, s * 46, z), (25, s * 46, z + 15), 3, seg=12) for z in (30, 88, 146)]; cuscino(p, BR, (28.4, s * 23.5, 165), (1.6, 9, 3)); cyl(p, OT, (27, s * 8, 94), (28, s * 8, 94), 6, seg=16); tube(p, OT, [(27, s * 8, 78), (29, s * 8, 82), (29, s * 8, 106), (27, s * 8, 110)], 1.5, seg=8, n=20)
        box(p, FE, (28, s * 23.5, 74), (2.5, 41, 7)); box(p, FE, (28, s * 23.5, 36), (2.5, 41, 7))
    ingr(p, (24, 0, 104), 11, OT); [tube(p, GH, [(-14 + 9 * k, -30 + 20 * k, 186), (-10 + 6 * k, -20 + 14 * k, 187.5), (-24, 0, 184)], 2, seg=8, n=16) for k in range(3)]; return scolpisci(p, TR, 5, 26000, .5, 2.2)


def R_Lettino():
    """Il banco di riparazione: un robot smontato a meta', il braccio che salda."""
    p = Pezzo(); cuscino(p, FE, (0, 0, 46), (204, 84, 8), exp=16, n=8); [cuscino(p, RU, (0, s * 40, 50), (204, 5, 8)) for s in SY]
    for x in (-82, 82):
        for s in SY: loft(p, GH, [(x, s * 32, 0), (x, s * 32, 6), (x * .94, s * 30, 44)], [(10, 9), (6, 5), (6, 5)], (1, 0, 0), 12, exp=4); bul(p, (x, s * 42.5, 50), (0, s, 0), 1.6)
        loft(p, RU, [(x * .97, -30, 18), (x * .97, 30, 18)], [(3, 4)] * 2, (0, 0, 1), 10, exp=4)
    cuscino(p, GH, (-10, 0, 20), (96, 50, 26)); [cuscino(p, BR, (-46 + 16 * k, -25.6, 24), (8, 1.4, 3)) for k in range(5)]; [cyl(p, OT, (-40 + 30 * k, 22, 18), (-40 + 30 * k, 28, 18), 6, seg=18) for k in range(3)]
    unisci(p, robot(), (88, 0, 61), np.array([[0, 0, -1.0], [0, 1, 0], [1, 0, 0]]), .86)
    q = spline([(-88, 34, 50), (-92, 34, 70), (-70, 30, 84), (-40, 20, 84), (-24, 10, 80)], 20); loft(p, OT, q, [(4 - .09 * i,) * 2 for i in range(20)], (0, 1, 0), 12); [ball(p, GH, tuple(q[i]), (5.5, 5.5, 5.5), seg=14, ring=10) for i in (4, 10, 16)]; loft(p, FE, [q[-1], q[-1] + V(4, -3, -8)], [(2, 2), (.5, .5)], (1, 0, 0), 9)
    return scolpisci(p, TR, 5, 44000, .5, 2.2)


def R_Medicine():
    """La parete dei ricambi: olio, teste, braccia, ingranaggi."""
    p = Pezzo(); box(p, GH, (-20, 0, 95), (8, 106, 186), bev=.2); [cuscino(p, RU, (0, s * 51, 95), (46, 7, 188), exp=12) for s in SY]; [cuscino(p, FE, (0, 0, z), (46, 100, 5), exp=12) for z in (6, 52, 98, 144, 186)]
    for i in range(4): y = -34 + 22 * i; cyl(p, OT if i % 2 else FE, (2, y, 9), (2, y, 38), 9, seg=22); cyl(p, GH, (2, y, 38), (2, y, 46), 4.5, seg=14); cuscino(p, SPENTO, (10.4, y, 24), (2, 5, 14))
    for s in (-1, 0, 1): y = 30 * s; box(p, FRED, (2, y, 68), (24, 21, 23), bev=.28); box(p, SPENTO if s else BR, (14.5, y, 70), (2.5, 14, 4)); cyl(p, GH, (2, y, 54), (2, y, 58), 8, seg=16)
    ingr(p, (0, -30, 118), 14, OT); ingr(p, (6, -8, 114), 10, RU); [loft(p, FRED, [(4, 14 + 13 * k, 103), (0, 14 + 13 * k, 122), (3, 14 + 13 * k, 139)], [(6, 5), (4.5, 4.5), (5.5, 4.5)], (1, 0, 0), 12, exp=3) for k in range(3)]
    for i in range(6): y = -38 + 15 * i; cyl(p, OT, (0, y, 147), (0, y, 166 + 6 * (i % 3)), 5, seg=16); ball(p, BR if i % 3 == 1 else SPENTO, (0, y, 169 + 6 * (i % 3)), 4.4, seg=14, ring=10)
    [bul(p, (23, s * 51, z), (1, 0, 0), 2) for s in SY for z in range(16, 186, 21)]; return scolpisci(p, TR, 5, 34000, .5, 2.2)


# ---------------------------------------------------------------- Fedeli
def arco_marmo(p, w, h, x0, x1, spess, m=MA, oro=True):
    """Una nicchia: due stipiti e l'arco (luce 2w, alta h)."""
    zc = h - w; q = [(-w - spess / 2, z) for z in np.linspace(6, zc, 7)] + [((w + spess / 2) * -math.cos(a), zc + (w + spess / 2) * math.sin(a)) for a in np.linspace(.12, PI - .12, 24)] + [(w + spess / 2, z) for z in np.linspace(zc, 6, 7)]
    loft(p, m, [((x0 + x1) / 2, y, z) for y, z in q], [((x1 - x0) / 2, spess / 2)] * len(q), (1, 0, 0), 20, exp=7)
    if oro: loft(p, OA, [(x1 + .6, y * (w - .5) / (w + spess / 2), zc + (z - zc) * ((w - .5) / (w + spess / 2) if z > zc else 1)) for y, z in q], [(1.6, 1.6)] * len(q), (1, 0, 0), 10); loft(p, OS_, [(x1 + .2, y * (w + spess * .62) / (w + spess / 2), zc + (z - zc) * ((w + spess * .62) / (w + spess / 2) if z > zc else 1)) for y, z in q], [(1.2, 1.0)] * len(q), (1, 0, 0), 8)


def O_Giaciglio():
    """La nicchia: la statua dorme in piedi, sotto la conchiglia."""
    p = Pezzo(); cornice(p, MA, [(-46, 0), (47, 0), (47, 5), (43, 9), (43, 12), (-46, 12)], -55, 55); arco_marmo(p, 41, 214, -40, 36, 12); zc = 173
    U = np.linspace(-PI / 2, PI / 2, 60)[:, None]; Z = np.linspace(12, zc, 30)[None]; P = np.stack(np.broadcast_arrays(-40 * np.cos(U) - 0, 41 * np.sin(U), Z), -1); pelle(p, MS, P, np.stack(np.broadcast_arrays(np.cos(U), -np.sin(U), 0 * Z), -1), spess=4)
    a, r = np.meshgrid(np.linspace(0, PI, 90), np.linspace(.03, 1, 26), indexing='ij'); sc = np.abs(np.sin(a * 5.5 + PI / 2 * 0)); P = np.stack([-40 * np.sqrt(np.maximum(0, 1 - r ** 2)) + 4 * r * (sc ** .7 - .5), -41 * r * np.cos(a), zc + 41 * r * np.sin(a)], -1); pelle(p, MA, P, V(1, 0, 0), .65 + .4 * sc, spess=3)
    for s in SY:   # i fianchi: uno specchio incorniciato con una palma in rilievo
        X, Z = np.meshgrid(np.linspace(-36, 30, 44), np.linspace(16, 160, 96), indexing='ij'); e = np.maximum(np.abs(X + 3) - 26, np.abs(Z - 88) - 64); u_ = (Z - 40) / 100; pal = (np.abs(X + 3) < 20 * np.sin(np.clip(u_, 0, 1) * PI) ** .6) * (np.abs(np.sin((Z - np.abs(X + 3) * 1.5) * .22)) ** .7 * 2.6 + 1.2 * np.exp(-((X + 3) / 1.8) ** 2)); H = 1.4 * orlo(e, 3) + 1.0 * orlo(e + 7, 1.6) + pal
        pelle(p, MA, np.stack([X, s * (52.4 + H * .55), Z], -1), V(0, s, 0), .74 + .12 * H, spess=5)
        cyl(p, MS, (38, s * 49, 24), (38, s * 49, 158), 5.0, 4.4, seg=24); [ring_tube(p, OA, np.array([(38 + 5.4 * math.cos(b), s * 49 + 5.4 * math.sin(b), z) for b in np.arange(20) * PI / 10]), 1.2, 7) for z in (28, 152)]; cuscino(p, MA, (38, s * 49, 18), (15, 11.5, 11)); cuscino(p, MA, (38, s * 49, 166), (15, 11.5, 8)); [foglia(p, OA, (38 + 3.6 * math.cos(b), s * 49 + 3.6 * math.sin(b), 153), 11, 3, R=TE.rotz(b)) for b in (-.8, .3, 1.3)]
    ball(p, OA, (38, 0, 218), (5, 6, 6), seg=20, ring=14); ball(p, LU, (42, 0, 218), (2, 3, 3), seg=14, ring=10); [foglia(p, OA, (36, s * 5, 214), 14, 4, R=np.array([[1.0, 0, 0], [0, .3, s * .95], [0, -s * .95, .3]])) for s in SY]
    # la statua che dorme: capo chino, mani raccolte
    c = Pezzo(); unisci(c, TE.corpo()); cp = math.cos(.24); sp = math.sin(.24); unisci(c, TE.testa(), (0, 0, 164), np.array([[cp, 0, sp], [0, 1, 0], [-sp, 0, cp]]), .86); b = TE.braccio(); ca, sa = math.cos(.62), math.sin(.62)
    for s in SY: rz = TE.rotz(s * -.30); unisci(c, b, (2, s * 22, 152), rz @ np.array([[ca, 0, -sa], [0, 1, 0], [sa, 0, ca]]) @ np.diag([1.0, s, 1.0]))
    unisci(p, c, (1, 0, 12), None, .93); return scolpisci(p, TO, 6, 60000, .35, 2.0)


def lancia(p, c, oro):
    """Una lancia-fucile dei Fedeli, 145 cm."""
    x, y, z = c; cyl(p, MA, (x, y, z), (x, y, z + 104), 1.9, 1.7, seg=14); [ring_tube(p, OA, np.array([(x + 2.4 * math.cos(b), y + 2.4 * math.sin(b), z + h) for b in np.arange(14) * PI / 7]), .8, 6) for h in (8, 40, 46, 88)]; loft(p, OA, [(x, y, z + 100), (x, y, z + 110), (x, y, z + 142)], [(3, 3.6), (2.4, 6.5), (.2, .2)], (1, 0, 0), 4 if False else 14, exp=1.4); ball(p, LU, (x + 2.2, y, z + 111), (1.2, 2, 3), seg=12, ring=8)
    for s in SY: loft(p, OA, spline([(x, y + s * 2, z + 100), (x, y + s * 9, z + 106), (x, y + s * 10, z + 118)], 9), np.stack([np.linspace(1.8, .3, 9)] * 2, 1), (1, 0, 0), 9)


def O_Rastrelliera():
    p = Pezzo(); cornice(p, MA, [(-24, 0), (24, 0), (24, 5), (19, 9), (19, 14), (-24, 14)], -75, 75)
    rilievo(p, MA, -72, 72, 12, 160, lambda Y, Z: 5 * np.maximum(orlo(np.abs(((Y + 72) % 48) - 24) - 21, 3), 0) - 3 * (np.abs(((Y + 72) % 48) - 24) < 19) * (Z > 22) * (Z < 146), 2.6, None, -18, spess=5)
    for i in range(4): cyl(p, MA, (-10, -72 + 48 * i, 14), (-10, -72 + 48 * i, 152), 3.2, 2.8, seg=16); cuscino(p, OA, (-10, -72 + 48 * i, 154), (10, 6 if i in (0, 3) else 9, 5))
    cornice(p, MA, [(-24, 156), (0, 156), (3, 160), (8, 162), (10, 169), (-24, 169)], -75, 75); ovoli(p, OA, 158.5, -70, 70, 7, 2.6, 3)
    for z in (42, 104): loft(p, OA, [(4, -73, z), (4, 73, z)], [(2.4, 2.4)] * 2, (1, 0, 0), 12)
    for i in range(5): y = -56 + 28 * i; lancia(p, (8.5, y, 14), 0); [ring_tube(p, OS_, np.array([(8.5 + 3.4 * math.cos(b), y + 3.4 * math.sin(b), z) for b in np.arange(14) * PI / 7]), .9, 6) for z in (42, 104)]
    return scolpisci(p, TO, 5, 30000, .3, 2.0)


def O_Armadio():
    """L'armadio e' uno scrigno di marmo a due ante, con l'occhio nel timpano."""
    p = Pezzo(); cuscino(p, MA, (-3, 0, 84), (50, 90, 156), exp=20, n=8); cornice(p, MA, [(-28, 0), (29, 0), (29, 5), (25, 8), (25, 12), (-28, 12)], -49, 49); cornice(p, MA, [(-28, 158), (24, 158), (27, 162), (29, 168), (-28, 168)], -50, 50); ovoli(p, OA, 159.5, -45, 45, 6, 2.2, 25)
    for s in SY:
        rilievo(p, MA, min(s * 2, s * 42), max(s * 2, s * 42), 16, 154, lambda Y, Z, s=s: 3 + 2.4 * orlo(np.maximum(np.abs(np.abs(Y) - 22) - 17, np.abs(Z - 85) - 66), 2.2) + 1.6 * np.abs(np.sin(np.arctan2(Z - 85, (np.abs(Y) - 22) * 3) * 8)) ** .6 * np.exp(-(((np.abs(Y) - 22) / 11) ** 2 + ((Z - 85) / 34) ** 2) ** 2), 2.2, None, 22, spess=4)
        ball(p, OA, (27.5, s * 22, 85), (2.4, 5, 7), seg=18, ring=12); ball(p, LU, (29, s * 22, 85), (1.0, 2, 3), seg=12, ring=8); tube(p, OA, [(26, s * 4.5, 74), (29.5, s * 5, 78), (29.5, s * 5, 92), (26, s * 4.5, 96)], 1.1, seg=8, n=18); cyl(p, MS, (25, s * 46.5, 14), (25, s * 46.5, 156), 2.8, seg=16)
    loft(p, MA, [(-27, 0, 170), (26, 0, 170)], [(47, 3), (47, 3)], (0, 1, 0), 16, exp=8); q = [V(22, -46 + 92 * t, 171 + 17 * math.sin(t * PI) ** .8) for t in np.linspace(0, 1, 26)]; loft(p, OA, q, [(3, 1.6)] * 26, (1, 0, 0), 10); [loft(p, MA, [(x, -44, 170), (x, -26, 177), (x, 0, 183), (x, 26, 177), (x, 44, 170)], [(9, 2), (9, 6), (9, 5), (9, 6), (9, 2)], (1, 0, 0), 12, exp=4) for x in (-10, 8)]; ball(p, OA, (18, 0, 179), (4, 8, 6), seg=20, ring=12); ball(p, LU, (21.4, 0, 179), (1.4, 3, 3), seg=12, ring=8)
    return scolpisci(p, TO, 5, 26000, .3, 2.0)


def O_Lettino():
    """L'altare che risana: la lastra con la luce nelle crepe e il drappo di marmo."""
    p = Pezzo(); cuscino(p, MA, (0, 0, 60), (206, 86, 10), exp=14, n=10); cornice_giro(p, OA, 101, 41, 60, 1.6); cuscino(p, MA, (0, 0, 26), (150, 48, 50), exp=14, n=8); cuscino(p, MA, (0, 0, 4), (176, 66, 8), exp=14)
    for x in (-86, 86):
        for s in SY: loft(p, MA, spline([(x, s * 30, 0), (x * .96, s * 32, 14), (x * .9, s * 26, 34), (x, s * 32, 55)], 16), np.stack([np.interp(np.linspace(0, 1, 16), [0, .1, .4, 1], [9, 7, 5, 9])] * 2, 1), (1, 0, 0), 16, exp=3); [loft(p, OA, spline([(x + 3.4 * k, s * 33, 9), (x + 4.4 * k, s * 38.5, 7), (x + 4.8 * k, s * 41, 1)], 9), [(2.0 - .16 * i, 2.2 - .2 * i) for i in range(9)], (1, 0, 0), 10) for k in (-1, 0, 1)]
    for s in SY: [foglia(p, OA, (-50 + 25 * k, s * 24.5, 10), 32, 8, R=TE.rotz(s * PI / 2)) for k in range(5)]
    f = lambda u, w: (lambda y: (V(-40 + 66 * u + 3 * math.sin(y * .1 + u * 9), y, 66.4 + .7 * math.sin(u * 40 + y * .06) if abs(y) < 42 else 0) if abs(y) < 42 else V(-40 + 66 * u + 3 * math.sin(y * .1 + u * 9), math.copysign(43.4 + 1.3 * math.sin(u * 40), y), 66 - (abs(y) - 42)), V(0, 0, 1) if abs(y) < 42 else V(0, math.copysign(1, y), 0)))(-66 + 132 * w)
    grid_plate(p, MA, f, 60, 70, 1.0, trim=OA, trim_r=.7); loft(p, MA, [(-86, y, 71) for y in np.linspace(-30, 30, 40)], [(11 - 5 * abs(t) ** 6, 6 - 2.5 * abs(t) ** 6) for t in np.linspace(-1, 1, 40)], (1, 0, 0), 40, exp=2.3, disp=None);
    for s in SY:   # il bordo della lastra: ovoli d'oro e una fascia; sui lunghi del basamento un occhio fra due ali di foglie
        [ball(p, OA, (x, s * 42.6, 60), (2.3, 1.6, 3.2), seg=12, ring=8) for x in np.linspace(-92, 92, 32) if not -44 < x < 30]; [ball(p, OA, (s * 102.2, y, 60), (1.2, 2.3, 3.2), seg=12, ring=8) for y in np.linspace(-32, 32, 12)]; cuscino(p, MA, (0, s * 24, 50), (154, 6, 5)); cuscino(p, MA, (0, s * 24, 9), (154, 8, 5))
        ball(p, OA, (s * 75, 0, 30), (3, 11, 8), seg=26, ring=16); ball(p, LU, (s * 77.4, 0, 30), (1.4, 4.4, 4.4), seg=18, ring=12); [foglia(p, OA, (s * 75, e * 9, 30), 13, 4.6, R=np.array([[s, 0, 0], [0, .25 * s, e * .97], [0, -e * s * .97, .25]]), piega_=.3) for e in SY]
    [tube(p, OA, [(-97, s * 28, 70), (-88, s * 29.5, 75), (-78, s * 28, 70)], 1.2, seg=8, n=14) for s in SY]
    r = np.random.RandomState(3)
    def crepa(q, d, n, w):   # la lastra e' spaccata: l'oro ha richiuso le crepe, in fondo passa la luce
        pts = [V(*q)]
        for k in range(n):
            d += r.uniform(-.55, .55); g = pts[-1] + V(math.cos(d), math.sin(d), 0) * r.uniform(4, 8)
            if not (28 < g[0] < 96 and abs(g[1]) < 36): break
            pts.append(g)
            if k and w > .5 and r.rand() < .5: crepa(g, d + r.choice([-1, 1]) * r.uniform(.6, 1.1), n - k - 1, w * .6)
        if len(pts) > 1: tube(p, OA, pts, w * 1.7, w * .7, seg=8, n=len(pts) * 4); tube(p, LU, [g + V(0, 0, w * 1.25) for g in pts], w * .75, w * .2, seg=6, n=len(pts) * 4)
    for t in (.3, 1.7, 2.9, 4.1, 5.3): crepa((62, 0, 65.0), t, 9, .95)
    return scolpisci(p, TO, 5, 34000, .3, 2.0)


def cornice_giro(p, m, a, b, z, r):
    q = [V(math.copysign(abs(math.cos(t)) ** .22, math.cos(t)) * a, math.copysign(abs(math.sin(t)) ** .22, math.sin(t)) * b, z) for t in np.linspace(0, 2 * PI, 97)[:-1]]; ring_tube(p, m, np.array(q), r, 8)


def O_Medicine():
    """La teca delle ampolle: luce d'anima in bottiglia."""
    p = Pezzo(); cornice(p, MA, [(-24, 0), (24, 0), (24, 6), (20, 10), (-24, 10)], -54, 54); arco_marmo(p, 43, 182, -22, 16, 9); box(p, MS, (-21, 0, 92), (4, 86, 164), bev=.2)
    for k, z in enumerate((48, 88, 128)):
        cuscino(p, MA, (-3, 0, z), (34, 86, 4), exp=14); loft(p, OA, [(14.4, -42, z), (14.4, 42, z)], [(1.1, 1.6)] * 2, (1, 0, 0), 8)
    for z, n in ((10, 5), (50, 5), (90, 4), (130, 3)):
        for i in range(n):
            y = (i - (n - 1) / 2) * 76 / n; h = 15 + 5 * ((i * 7 + int(z)) % 3); g = (i + int(z) // 40) % 3 == 0; tornio(p, LU if g else MA, [(.3, 0), (5.2, .4), (6, h * .3), (4.6, h * .62), (2, h * .74), (2, h * .9), (2.8, h), (.3, h)], V(-2, y, z + .4), 22); ring_tube(p, OA, np.array([(-2 + 2.6 * math.cos(b), y + 2.6 * math.sin(b), z + h * .78) for b in np.arange(14) * PI / 7]), .8, 6); ball(p, OA, (-2, y, z + h + 1.6), (1.9, 1.9, 2.3), seg=12, ring=8)
    ball(p, OA, (14, 0, 184), (4, 6, 5.5), seg=20, ring=12); ball(p, LU, (17.4, 0, 184), (1.4, 2.6, 2.6), seg=12, ring=8); return scolpisci(p, TO, 5, 30000, .3, 2.0)


def O_Casse():
    """Tre forzieri di marmo impilati, con le maniglie ad anello."""
    p = Pezzo()
    for (x, y, z, a, k) in ((-22, -26, 0, .06, 1.0), (20, 28, 0, -.10, .92), (-8, 2, 56, .22, .84)):
        q = Pezzo(); cuscino(q, MA, (0, 0, 24), (62, 56, 44), exp=16, n=8); cuscino(q, MA, (0, 0, 3), (66, 60, 6), exp=16); cuscino(q, MA, (0, 0, 49), (67, 61, 7), exp=16); loft(q, MA, [(-32, 0, 52), (32, 0, 52)], [(28, 5)] * 2, (0, 1, 0), 24, exp=3)
        for u, n_ in ((V(0, 1, 0), V(1, 0, 0)), (V(0, 1, 0), V(-1, 0, 0)), (V(1, 0, 0), V(0, 1, 0)), (V(1, 0, 0), V(0, -1, 0))):
            h = 31 if abs(n_[0]) else 28; o = n_ * (h + .4); g = [o + u * e * 23 + V(0, 0, zz) for e, zz in ((-1, 9), (1, 9), (1, 41), (-1, 41))]; ring_tube(q, OA, np.array([g[i] * (1 - t) + g[(i + 1) % 4] * t for i in range(4) for t in np.linspace(0, 1, 7)[:-1]]), 1.1, 8); ball(q, OA, o + V(0, 0, 25), tuple(np.abs(n_) * 2.2 + np.abs(u) * 7 + V(0, 0, 7)), seg=22, ring=14); ball(q, LU, o + n_ * 2 + V(0, 0, 25), tuple(np.abs(n_) * 1.0 + np.abs(u) * 2.6 + V(0, 0, 2.6)), seg=14, ring=10); ring_tube(q, OS_, np.array([o + n_ * (2.6 + .6 * math.sin(t)) + u * 5.6 * math.cos(t) + V(0, 0, 15.4 + 5.6 * math.sin(t)) for t in np.arange(24) * PI / 12]), .9, 8)
        unisci(p, q, (x, y, z), TE.rotz(a), k)
    return scolpisci(p, TO, 5, 30000, .3, 2.0)


def O_Divano():
    """La panca: due sfingi alate senza volto reggono la lastra."""
    p = Pezzo(); cuscino(p, MA, (4, 0, 45), (72, 182, 8), exp=16, n=12); cuscino(p, PI_, (4, 0, 3), (74, 170, 6), exp=14); [ball(p, OA, (40.4, y, 45), (1.4, 2.2, 3), seg=12, ring=8) for y in np.linspace(-82, 82, 30)]
    loft(p, MA, [(-35.5, y, 84 - (y / 88) ** 2 * 34) for y in np.linspace(-90, 90, 41)], [(6, 4.4)] * 41, (1, 0, 0), 18, exp=4); [ring_tube(p, OA, np.array([(-35 + 4 * math.cos(t) * .5, e * (90 + 0 * t) - e * (5 - .55 * t) * math.cos(t), 52 + (5 - .55 * t) * math.sin(t)) for t in np.linspace(0, 6.2, 40)]), 1.2, 7) for e in SY]; rilievo(p, MA, -84, 84, 49, 80, lambda Y, Z: 2.4 * np.abs(np.sin(Y / 9)) ** .6 * (Z < 82 - (Y / 84) ** 2 * 30), 2.2, buco=lambda Y, Z: Z > 83 - (Y / 88) ** 2 * 32, base=-34, spess=5)
    ball(p, OA, (-28, 0, 72), (5, 10, 8), seg=26, ring=16); ball(p, LU, (-24, 0, 72), (1.6, 3.6, 3.6), seg=14, ring=10); [foglia(p, OA, (-29, e * 8, 72), 24, 6, R=np.array([[1.0, 0, 0], [0, .28, e * .96], [0, -e * .96, .28]]), piega_=.2) for e in SY]
    for s in SY:
        y = s * 66; loft(p, MA, spline([(-26, y, 6), (-22, y, 22), (0, y, 28), (18, y, 26), (26, y, 34), (24, y, 42)], 30), np.stack([np.interp(np.linspace(0, 1, 30), [0, .25, .6, .85, 1], [9, 11, 10, 9, 8]), np.interp(np.linspace(0, 1, 30), [0, .25, .6, .85, 1], [8, 10, 9, 8, 9])], 1), (0, 1, 0), 24)
        for e in SY: loft(p, MA, spline([(20, y + e * 6, 26), (24, y + e * 7, 14), (30, y + e * 7, 7)], 14), np.stack([np.linspace(6, 4, 14)] * 2, 1), (0, 1, 0), 16); [tube(p, OA, [(32, y + e * 7 + 2.4 * j, 9), (36.5, y + e * 7 + 2.6 * j, 6.5)], 1.4, .7, seg=8, n=6) for j in (-1, 0, 1)]; [loft(p, MA if j % 3 else OA, [V(12 - 3 * j, y + e * 9, 30), V(0 - 5 * j, y + e * 11.5, 37 - j), V(-14 - 3.4 * j, y + e * 11, 39 - 3.4 * j)], [(4, 1.2), (4.4, 1.3), (.8, .5)], (0, 0, 1), 12) for j in range(5)]
    return scolpisci(p, TO, 5, 34000, .3, 2.0)


# ---------------------------------------------------------------- Seguaci, il resto
def R_Barile():
    p = Pezzo(); tornio(p, GH, [(1, 0), (25, 0), (26, 3), (24.5, 6), (24.5, 28), (26.5, 30), (26.5, 33), (24.5, 35), (24.5, 58), (26.5, 60), (26.5, 63), (24.5, 65), (24.5, 85), (26, 88), (26, 91), (23, 92), (22, 88), (1, 88)], seg=64, smusso=1.0, onda=lambda t: 1 + .012 * math.sin(3 * t) - .035 * math.exp(-((t - 1.1) / .25) ** 2))
    for z in (4, 31.5, 61.5, 89): ring_tube(p, RU, np.array([(26.6 * math.cos(a), 26.6 * math.sin(a), z) for a in np.arange(64) * PI / 32]), 1.8, 9)
    cyl(p, OT, (11, 6, 87), (11, 6, 93), 5, 4.4, seg=6); cyl(p, FE, (-11, -8, 87), (-11, -8, 91), 3, seg=16); tube(p, FE, [(-16, 8, 88), (-16, 8, 93), (-6, 14, 93), (-6, 14, 88)], 1.3, seg=8, n=20); box(p, RU, (24.6, 0, 47), (2.4, 20, 18), bev=.2); [bul(p, (25.6, a * 7.6, 47 + b * 6.6), (1, 0, 0), 1.1) for a in SY for b in SY]; cuscino(p, SPENTO, (26, 0, 47), (1.4, 9, 6)); cyl(p, OT, (22, 12, 14), (29, 14, 14), 3, seg=14); tube(p, OT, [(28, 13.8, 17), (28, 10, 20), (28, 18, 20)], 1.1, seg=7, n=12)
    for k in range(5): a = 2.2 + .5 * k; loft(p, BUIO, [(25 * math.cos(a), 25 * math.sin(a), 87), (25.0 * math.cos(a), 25.0 * math.sin(a), 74 - 5 * (k % 3)), (25 * math.cos(a), 25 * math.sin(a), 66 - 12 * (k % 3))], [(1, 3), (1, 1.8), (.6, 1.4)], (math.cos(a), math.sin(a), 0), 9)   # l'olio colato
    return scolpisci(p, TR, 4, 22000, .5, 2.4)


def R_Casse():
    p = Pezzo()
    for (x, y, z, a, sx, sy, sz) in ((-20, -24, 0, .04, 68, 60, 52), (24, 30, 0, -.12, 60, 54, 44), (-14, 4, 54, .20, 62, 56, 44)):
        q = Pezzo(); cuscino(q, GH, (0, 0, sz / 2), (sx - 6, sy - 6, sz - 4), exp=20, n=8)
        for zz in (3, sz - 3): [box(q, RU, (0, e * (sy / 2 - 3), zz), (sx, 6, 6), bev=.22) for e in SY]; [box(q, RU, (e * (sx / 2 - 3), 0, zz), (6, sy, 6), bev=.22) for e in SY]
        for ex in SY:
            for ey in SY: box(q, RU, (ex * (sx / 2 - 3), ey * (sy / 2 - 3), sz / 2), (6.4, 6.4, sz), bev=.22); [bul(q, (ex * (sx / 2 + .1), ey * (sy / 2 - 3), zz), (ex, 0, 0), 1.3) for zz in (8, sz / 2, sz - 8)]; [bul(q, (ex * (sx / 2 - 3), ey * (sy / 2 + .1), zz), (0, ey, 0), 1.3) for zz in (8, sz / 2, sz - 8)]
        for e in SY: L_ = math.hypot(sy - 10, sz - 10); box(q, FE, (e * (sx / 2 - 2.6), 0, sz / 2), (2.4, L_, 5), R=rot_x(math.atan2(sz - 10, sy - 10) * e), bev=.2); box(q, FE, (0, e * (sy / 2 - 1.6), sz / 2), (18, 3, 12), bev=.25); cuscino(q, BR if z else SPENTO, (0, e * (sy / 2 + .2), sz / 2), (9, 1.4, 3))
        tube(q, OT, [(-10, 0, sz), (-9, 0, sz + 4), (9, 0, sz + 4), (10, 0, sz)], 1.5, seg=8, n=20); unisci(p, q, (x, y, z), TE.rotz(a))
    return scolpisci(p, TR, 5, 28000, .5, 2.2)


def quadrante(p, c, r, ago=.6):
    c = V(*c); ring_tube(p, OT, np.array([c + V(1.2, r * math.cos(a), r * math.sin(a)) for a in np.arange(36) * PI / 18]), r * .14, 9); ball(p, SPENTO, c, (1.2, r * .95, r * .95), seg=26, ring=12); [box(p, BUIO, c + V(1.3, r * .74 * math.cos(a), r * .74 * math.sin(a)), (.6, r * .2, r * .07), R=rot_x(a)) for a in np.linspace(-.5, PI + .5, 9)]
    loft(p, BUIO, [c + V(1.7, 0, 0), c + V(1.7, r * .66 * math.cos(ago), r * .66 * math.sin(ago))], [(.5, r * .07), (.3, .2)], (1, 0, 0), 8); ball(p, OT, c + V(1.6, 0, 0), (1.2, r * .13, r * .13), seg=12, ring=8)


def R_Console():
    """Il banco dei comandi: il grande occhio della IA, quadranti, leve, tasti."""
    p = Pezzo(); box(p, GH, (-26, 0, 78), (22, 142, 154), bev=.12); loft(p, FE, [(-14, 0, 6), (-8, 0, 62), (4, 0, 78)], [(12, 65), (16, 65), (21, 65)], (1, 0, 0), 24, exp=12); [box(p, RU, (-10, s * 70, 44), (48, 7, 86), bev=.15) for s in SY]
    q = Pezzo(); cuscino(q, RU, (0, 0, 0), (40, 132, 5), exp=16, n=8)
    for i in range(12):
        for j in range(3): cuscino(q, BR if (i * 5 + j * 3) % 7 == 0 else (SPENTO if (i + j) % 3 == 0 else GH), (-9 + 8 * j, -50 + 9.1 * i, 4), (5.6, 6.6, 4), exp=5, n=4)
    for i in range(4): y = -45 + 30 * i; cuscino(q, GH, (15, y, 3.4), (5, 16, 2.4)); cyl(q, OT, (15, y, 3), (12 + 5 * (i % 2), y, 15), 1.3, seg=10); ball(q, OCC if i == 1 else GH, (12 + 5 * (i % 2), y, 16), 2.7, seg=16, ring=12)
    c, s_ = math.cos(.30), math.sin(.30); unisci(p, q, (14, 0, 86), np.array([[c, 0, -s_], [0, 1, 0], [s_, 0, c]]) @ np.diag([1.0, 1, 1]))
    ring_tube(p, OT, np.array([(-13, 27 * math.cos(a), 124 + 27 * math.sin(a)) for a in np.arange(60) * PI / 30]), 3.4, 12); ball(p, GH, (-16, 0, 124), (7, 26, 26), seg=44, ring=20); ring_tube(p, RU, np.array([(-9, 17 * math.cos(a), 124 + 17 * math.sin(a)) for a in np.arange(40) * PI / 20]), 2, 9); ball(p, OCC, (-11, 0, 124), (5, 13, 13), seg=36, ring=20); ball(p, BUIO, (-6.4, 0, 124), (2, 4.4, 9), seg=20, ring=14)
    for k in range(10): a = k * PI / 5; d = V(0, math.cos(a), math.sin(a)); loft(p, FE, [V(-13, 0, 124) + d * 26, V(-9, 0, 124) + d * 20, V(-7, 0, 124) + d * 15], [(2, 3.6), (1.6, 3), (.6, 1)], (1, 0, 0), 10, exp=4)
    for s in SY: quadrante(p, (-14, s * 46, 136), 11, .4 + s * .9); quadrante(p, (-14, s * 40, 110), 7.5, 1.9 - s * .6); quadrante(p, (-14, s * 58, 113), 6.5, 2.2); [tube(p, OT if k % 2 else GH, [(-20, s * (30 + 11 * k), 154), (-22, s * (30 + 11 * k), 158 - k), (-30, s * (34 + 9 * k), 156 - k), (-36, s * (34 + 9 * k), 146)], 2.4, seg=9, n=22) for k in range(3)]; [bul(p, (-14.6, s * 66, 92 + 14 * k), (1, 0, 0), 1.8) for k in range(5)]
    cuscino(p, FE, (6, 0, 34), (6, 60, 34), exp=14); [box(p, BUIO, (9.4, 0, 24 + 5 * k), (1.6, 48, 2), bev=.2) for k in range(5)]; return scolpisci(p, TR, 5, 40000, .45, 2.2)


def R_Scaffale():
    """Lo scaffale delle memorie: bobine e valvole al posto dei libri."""
    p = Pezzo(); box(p, GH, (-21, 0, 104), (6, 152, 204), bev=.2); [loft(p, RU, [(0, s * 76, 0), (0, s * 76, 208)], [(23, 3.6)] * 2, (1, 0, 0), 14, exp=8) for s in SY]; [cuscino(p, FE, (0, 0, z), (46, 150, 5), exp=14, n=8) for z in (5, 55, 105, 155, 206)]
    [bul(p, (22.5, s * 76, 14 + 20 * k), (1, 0, 0), 2) for s in SY for k in range(10)]; r = np.random.RandomState(4)
    for j, z in enumerate((7.5, 57.5, 107.5, 157.5)):
        y = -68
        while y < 58:
            t = (j + int(abs(y))) % 3
            if t == 0: cyl(p, GH, (4, y + 9, z + 17), (14, y + 9, z + 17), 15.5 if False else 9, seg=28); [cyl(p, OT, (x, y + 9, z + 17), (x + 1.6, y + 9, z + 17), 14, seg=36) for x in (2, 15)]; [box(p, GH, (17, y + 9 + 9 * math.cos(a), z + 17 + 9 * math.sin(a)), (1.2, 5, 5), bev=.3) for a in np.arange(3) * 2.094]; cuscino(p, FE, (8, y + 9, z + 2), (18, 16, 4)); y += 31
            elif t == 1: w_ = 15; cuscino(p, FE, (3, y + w_ / 2, z + 17), (32, w_ - 1.5, 34), exp=14); cuscino(p, RU, (19.4, y + w_ / 2, z + 17), (1.8, w_ - 5, 27)); cuscino(p, BR if r.rand() < .4 else SPENTO, (20.6, y + w_ / 2, z + 26), (1.2, 6, 2.4)); cyl(p, OT, (20, y + w_ / 2, z + 11), (23, y + w_ / 2, z + 11), 1.8, seg=10); y += w_ + 1
            else: [(cyl(p, OT, (e * 7 + 2, y + 6, z), (e * 7 + 2, y + 6, z + 7), 4.4, seg=16), ball(p, SPENTO, (e * 7 + 2, y + 6, z + 17), (4.6, 4.6, 11), seg=18, ring=12), cyl(p, GH, (e * 7 + 2, y + 6, z + 6), (e * 7 + 2, y + 6, z + 19), 1.3, seg=8)) for e in SY]; y += 13
    return scolpisci(p, TR, 5, 40000, .45, 2.2)


def R_Mappa():
    """Il tavolo tattico: la citta' in rilievo di ferro, le strade accese, le pedine."""
    p = Pezzo(); cuscino(p, GH, (0, 0, 74), (184, 242, 14), exp=18, n=12); [box(p, RU, (s * 90, 0, 80), (8, 246, 10), bev=.2) for s in SY]; [box(p, RU, (0, s * 120, 80), (186, 8, 10), bev=.2) for s in SY]; cuscino(p, BUIO, (0, 0, 80), (172, 230, 5), exp=18, n=8); r = np.random.RandomState(7)
    for x in SY:
        for y in SY: loft(p, FE, [(x * 62, y * 88, 0), (x * 62, y * 88, 6), (x * 66, y * 92, 40), (x * 72, y * 98, 68)], [(13, 13), (9, 9), (6, 6), (11, 11)], (1, 0, 0), 14, exp=4); bul(p, (x * 94, y * 60, 80), (x, 0, 0), 2.4); bul(p, (x * 94, y * 20, 80), (x, 0, 0), 2.4); bul(p, (x * 45, y * 124, 80), (0, y, 0), 2.4)
    cyl(p, GH, (0, 0, 0), (0, 0, 68), 26, 20, seg=30); [cyl(p, RU, (0, 0, z), (0, 0, z + 6), 29 - z * .06, seg=30) for z in (4, 34, 60)]
    for i in range(7):
        for j in range(9):
            if (i, j) in ((3, 4), (3, 3), (3, 5)): continue
            x, y = -72 + 24 * i, -100 + 25 * j; h = 4 + 16 * r.rand() ** 1.6; cuscino(p, FE if r.rand() < .6 else RU, (x, y, 82 + h / 2), (17 - 4 * r.rand(), 18 - 4 * r.rand(), h), exp=14, n=3); a_, b_ = 8.0, 8.4
            if h > 9: cuscino(p, GH, (x, y, 82 + h), (15, 16, 2), exp=14, n=3); cuscino(p, FE, (x, y, 84.5 + h), (9, 10, 5), exp=10, n=3); cyl(p, GH, (x + 3, y - 3, 84 + h), (x + 3, y - 3, 92 + h), 1.3, 1.0, seg=9); cyl(p, OT, (x + 3, y - 3, 90 + h), (x + 3, y - 3, 91.4 + h), 1.8, seg=9); [cuscino(p, BR if (i + j + k) % 3 else SPENTO, (x + a_ * .98, y - 4 + 4 * k, 82 + h * .55), (1.2, 1.8, 3.2), exp=6, n=2) for k in range(3)]; [cuscino(p, BR if (i * j + k) % 3 == 0 else SPENTO, (x - 4 + 4 * k, y + e * b_, 82 + h * .55), (1.8, 1.6, 3.2), exp=6, n=2) for k in range(3) for e in SY]
            else: cuscino(p, RU, (x, y, 82 + h), (12, 13, 1.6), exp=12, n=3); [cyl(p, OT if k else GH, (x - 3 + 6 * k, y + 2, 82 + h), (x - 3 + 6 * k, y + 2, 86 + h), 1.5, seg=9) for k in range(2)]
    [cuscino(p, BR, (-84 + 24 * i + 0, 0, 82.8), (1.6, 226, 1)) for i in range(1, 7, 2)]; [cuscino(p, BR, (0, -112.5 + 25 * j, 82.8), (168, 1.6, 1)) for j in range(1, 9, 3)]
    cyl(p, RU, (0, 0, 82), (0, 0, 92), 14, 10, seg=24); cyl(p, GH, (0, 0, 92), (0, 0, 104), 7, 6, seg=20); ball(p, OCC, (0, 0, 104), 4.6, seg=18, ring=12)
    for k in range(9): x, y = -72 + 24 * r.randint(0, 7), -88 + 25 * r.randint(0, 8); tornio(p, OT if k % 2 else GH, [(.3, 0), (3.6, 0), (3.4, 1.4), (1.4, 3), (1.2, 8), (2.4, 9), (2.0, 12), (.3, 13)], (x + 12, y, 83), 16)
    return scolpisci(p, TR, 6, 46000, .45, 2.2)


def R_Divano():
    """La panca: due balestre d'acciaio, la seduta a rulli, lo schienale di lamiera."""
    p = Pezzo(); [cyl(p, FE, (-26 + 11 * k, -84, 45), (-26 + 11 * k, 84, 45), 5, seg=20) for k in range(7)]; [box(p, RU, (6, s * 86, 45), (76, 7, 14), bev=.2) for s in SY]; [bul(p, (-26 + 11 * k, s * 90, 45), (0, s, 0), 2) for k in range(7) for s in SY]
    for s in SY:
        for k in range(4): loft(p, GH if k % 2 else FE, [(-34 + 5 * k, s * 60, 38 - 3 * k), (4, s * 60, 26 - 4.2 * k), (40 - 5 * k, s * 60, 38 - 3 * k)], [(1.6, 7)] * 3, (0, 0, 1), 10, exp=5)
        cuscino(p, RU, (4, s * 60, 20), (14, 20, 22), exp=9); cuscino(p, GH, (4, s * 60, 4), (66, 24, 8), exp=12); bul(p, (11.4, s * 60, 20), (1, 0, 0), 2.6); loft(p, RU, [(-32, s * 72, 40), (-38, s * 72, 66), (-41, s * 72, 88)], [(4, 5)] * 3, (1, 0, 0), 12, exp=5)
    [cuscino(p, FE, (-34 - 2.4 * k, 0, 58 + 11 * k), (4, 164, 9.5), exp=12, n=8) for k in range(3)]; [bul(p, (-31.5 - 2.4 * k, s * 72, 58 + 11 * k), (1, 0, 0), 1.8) for k in range(3) for s in SY]; return scolpisci(p, TR, 5, 26000, .5, 2.2)


def R_Trono():
    """Il trono del comandante: fatto di canne di fucile e ingranaggi, con l'Occhio in cima."""
    p = Pezzo(); cuscino(p, GH, (0, 0, 6), (88, 88, 12), exp=12); cuscino(p, RU, (2, 0, 16), (74, 74, 8), exp=12); cuscino(p, FE, (4, 0, 44), (56, 50, 9), exp=9); box(p, GH, (0, 0, 30), (44, 42, 22), bev=.15); [cuscino(p, BR, (22.6, -12 + 8 * k, 30), (1.6, 3.4, 11)) for k in range(4)]
    for k in range(9): y = -26 + 6.5 * k; h = 148 + 34 * math.cos((k - 4) * .33) ** 2; cyl(p, FE if k % 2 else GH, (-30, y, 40), (-34, y, h), 3.1, 2.7, seg=16); [ring_tube(p, OT, np.array([(-34 + 3.6 * math.cos(a), y + 3.6 * math.sin(a), h - z) for a in np.arange(16) * PI / 8]), .9, 7) for z in (2, 9)]; cyl(p, BUIO, (-34, y, h - .5), (-34, y, h + .3), 1.7, seg=12)
    for z in (70, 112): cuscino(p, RU, (-29, 0, z), (7, 62, 8), exp=9); [bul(p, (-25, y, z), (1, 0, 0), 1.8) for y in (-24, -12, 0, 12, 24)]
    cuscino(p, FE, (-24, 0, 91), (7, 40, 30), exp=6); ingr(p, (-34, 0, 150), 20, OT, 18); ring_tube(p, RU, np.array([(-27, 13 * math.cos(a), 150 + 13 * math.sin(a)) for a in np.arange(32) * PI / 16]), 2, 9); ball(p, OCC, (-28, 0, 150), (4, 10, 10), seg=30, ring=18); ball(p, BUIO, (-24.4, 0, 150), (1.6, 3, 7), seg=18, ring=12)
    for s in SY:
        loft(p, FE, spline([(-26, s * 32, 74), (0, s * 33, 72), (26, s * 32, 70), (34, s * 32, 62)], 20), np.stack([np.linspace(5, 6, 20), np.linspace(4.4, 5, 20)], 1), (0, 1, 0), 14, exp=4); loft(p, RU, [(22, s * 32, 66), (26, s * 32, 40), (20, s * 32, 18)], [(5, 4)] * 3, (1, 0, 0), 12, exp=4); [loft(p, GH, [(32, s * 32 + 3 * j, 64), (39, s * 32 + 3.4 * j, 60), (40, s * 32 + 3.4 * j, 54)], [(1.6, 1.4), (1.4, 1.2), (.4, .4)], (0, 1, 0), 9) for j in (-1, 0, 1)]
        tube(p, OT, [(-36, s * 22, 24), (-42, s * 30, 70), (-41, s * 28, 120), (-36, s * 17, 146)], 2.6, seg=9, n=40, ridges=18, depth=.14); cyl(p, OT, (-10, s * 37, 20), (-10, s * 37, 52), 4, seg=16); cyl(p, SA.ALBERO, (-10, s * 37, 50), (-10, s * 35, 70), 2, seg=12)
    return scolpisci(p, TR, 5, 40000, .45, 2.2)


# ---------------------------------------------------------------- Fnord
def esa(c, a, b, n=60, k=.0):
    """Un esagono dai vertici tondi nel piano yz: mezza larghezza a, mezza altezza b."""
    t = np.linspace(0, 2 * PI, n, endpoint=False); s = np.abs(((t + PI / 6 * 0) % (PI / 3)) - PI / 6); r = math.cos(PI / 6) / np.cos(s); r = .72 * (r / r.max()) + .28 * .93; return np.stack([0 * t, a * r * np.cos(t), b * r * np.sin(t)], 1) + V(*c)


def dorme(p, c, R, s=1.0):
    """Un Fnord raggomitolato: dorso a piastre, testa china, zampe piegate."""
    CH = Mat((0.085, 0.090, 0.042), 0.26, 0.12, edge=(0.24, 0.21, 0.11), var=0.45); q = Pezzo(); sp = spline([(0, 36, -8), (-3, 20, 6), (-4, -2, 13), (0, -22, 6), (3, -30, -6)], 30); t = np.linspace(0, 1, 30); loft(q, CR, sp, np.stack([np.interp(t, [0, .25, .6, 1], [9, 15, 14, 7]), np.interp(t, [0, .25, .6, 1], [7, 13, 12, 7])], 1), (1, 0, 0), 24)
    for k in range(7): i = 3 + 4 * k; a, b = sp[i], sp[min(29, i + 4)]; w = np.interp(i / 29, [0, .25, .6, 1], [10, 16.5, 15.5, 9]); loft(q, CH, [a, a * .5 + b * .5 + V(0, 0, 1.6), b], [(w * .96, w * .84), (w * 1.05, w * .95), (w * .86, w * .74)], (1, 0, 0), 24)
    ball(q, CH, (8, -30, -11), (12, 10, 10), seg=28, ring=18, disp=lambda d: 1 + .04 * math.sin(d[2] * 14)); [ball(q, AC, (16.5, -30 + e * 5.6, -9), (3.2, 3.8, 2.0), seg=16, ring=10) for e in SY]; [loft(q, OSS, spline([(15, -30 + e * 6, -16), (21, -30 + e * 6, -20), (20, -30 + e * 1.5, -24)], 9), np.stack([np.linspace(2.6, .3, 9)] * 2, 1), (0, 1, 0), 9) for e in SY]
    for e in SY: tube(q, CH, [(10, -30 + e * 5, -2), (14, -24 + e * 8, 10), (10, -6 + e * 8, 20), (5, 10 + e * 6, 23)], 1.3, .5, seg=7, n=22)
    for k in range(3): y = -16 + 16 * k; loft(q, CH, spline([(12, y, 2), (21, y + 7, 8), (23, y + 2, -6), (17, y - 10, -14), (12, y - 14, -16)], 20), np.stack([np.interp(np.linspace(0, 1, 20), [0, .3, .4, .75, 1], [4.4, 3.4, 4, 2.4, .8])] * 2, 1), (0, 1, 0), 12); [loft(q, OSS, [(22, y + 5 - 3 * j, 4 - 5 * j), (27, y + 4 - 3 * j, 5 - 5 * j)], [(1.3, 1.3), (.2, .2)], (0, 1, 0), 7) for j in range(3)]
    unisci(p, q, c, R, s)


def cella(p, c, a, b, piena):
    """Una cella: l'orlo di resina, il fondo di carne, chi dorme e la membrana (intera a meta', o strappata)."""
    y0, z0 = c; r = np.random.RandomState(int(z0) + 3)
    for x, k, w, m in ((36, 1.0, 6.6, RES), (30, .93, 5.0, CH), (14, .90, 5.0, RES), (-8, .86, 5, CR), (-28, .80, 6, CR)): ring_tube(p, m, esa((x, y0, z0), a * k, b * k) + np.stack([1.6 * np.sin(np.arange(60) * .73 + x), 0 * np.arange(60), 0 * np.arange(60)], 1), w, 10)
    u, v = np.meshgrid(np.linspace(0, 2 * PI, 73), np.linspace(0, 1, 16), indexing='ij'); E = esa((0, 0, 0), a, b, 72); E = np.vstack([E, E[:1]]); P = np.stack([32 - 66 * v, E[:, 1:2] * (.96 - .22 * v ** 2) + y0, E[:, 2:3] * (.96 - .22 * v ** 2) + z0], -1); N = np.stack([0 * v, -np.cos(u), -np.sin(u)], -1); f = np.abs(np.sin(v * PI * 5)) ** .6; pelle(p, CR, P + N * (2.4 * f)[..., None], N, .55 + .5 * f, spess=2)
    ball(p, CR, (-34, y0, z0), (5, a * .80, b * .80), seg=40, ring=20, disp=lambda d: 1 + .02 * math.sin(d[1] * 19) * math.sin(d[2] * 17)); [ball(p, AC, (-28, y0 + a * .55 * math.cos(t), z0 + b * .55 * math.sin(t)), (3, 3.6 + 2 * (i % 2), 4.2), seg=14, ring=10) for i, t in enumerate(np.arange(5) * 2 * PI / 5 + .6)]
    dorme(p, (-6, y0 + 1, z0 - 7), np.diag([1.0, 1 if piena else -1, 1]), .94)
    # la membrana: fili e veli di resina tirati fra gli orli
    for i in range(9 if piena else 5): t = r.uniform(0, 2 * PI); t2 = t + PI + r.uniform(-1.1, 1.1); A, B_ = V(33, y0 + a * .9 * math.cos(t), z0 + b * .88 * math.sin(t)), V(33, y0 + a * .9 * math.cos(t2), z0 + b * .88 * math.sin(t2)); B_ = B_ if piena else A + (B_ - A) * .25; tube(p, RES, [A, A * .7 + B_ * .3 + V(1.5, 0, -3), A * .3 + B_ * .7 + V(1.5, 0, -4), B_], 1.9, 1.3 if piena else .3, seg=7, n=22)
    for i in range(7 if piena else 5):   # i brandelli attaccati all'orlo
        t = 2 * PI * i / 7 + .3; l = r.uniform(.25, .52) if piena else r.uniform(.14, .26); fn = lambda u_, w_, t=t, l=l: (lambda q, h: (V(32 + 2.5 * math.sin(w_ * 3), y0 + a * .95 * h * math.cos(q), z0 + b * .95 * h * math.sin(q)), V(1, 0, 0)))(t + (u_ - .5) * .92 * (1 - .75 * w_), 1 - l * w_ * (1 + .18 * math.sin(u_ * 17))); grid_plate(p, RES, fn, 16, 10, .6)
    for i in range(3): y = y0 + r.uniform(-.5, .5) * a; z = z0 - b * .97; L = r.uniform(5, 11); loft(p, RES, [(38, y, z), (38, y, z - L * .5), (38, y, z - L)], [(3, 3), (1.1, 1.1), (1.9, 2.4)], (1, 0, 0), 9)


def sfondo(p, w, z1, prof, m=RES, k=1.0):
    """La massa di resina e carne attaccata al muro."""
    cuscino(p, CR, (-prof / 2 - 1, 0, z1 / 2), (prof - 4, w - 3, z1 - 2), exp=9, n=10)


def V_Giaciglio():
    """L'alveare: un solo blocco di resina colata con due celle; in una si dorme sotto la membrana, l'altra e' strappata."""
    p = Pezzo(); CE = ((0, 58), (0, 162)); A_, B_ = 45, 45
    a, z = np.meshgrid(np.radians(np.linspace(-156, 156, 190)), np.linspace(0, 224, 170), indexing='ij'); c, s = np.cos(a), np.sin(a); strozza = 1 - .035 * np.cos(z / 224 * 4 * PI) + .05 * np.exp(-z / 9)
    x, y = 36 * np.sign(c) * np.abs(c) ** .45, 49.5 * np.sign(s) * np.abs(s) ** .33 * np.clip(strozza, .9, 1.04); P = np.stack([x, y, z], -1); N = np.stack([np.sign(c) * np.abs(c) ** 1.4, np.sign(s) * np.abs(s) ** 1.4, 0 * a], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True)
    d = np.full(a.shape, 9.0)
    for cy, cz in CE: t = np.arctan2((z - cz) / B_, (y - cy) / A_); q = np.abs((t % (PI / 3)) - PI / 6); r = math.cos(PI / 6) / np.cos(q); r = .72 * r + .28 * .93; d = np.where(c > .2, np.minimum(d, np.hypot((y - cy) / A_, (z - cz) / B_) / r), d)
    cola = np.abs(np.sin(y * .16 + 1.6 * rum(P, .02, 2) + a * 2)) ** 2.2; H = 2.2 * rum(P, .035, 1) + 3.0 * cola * (.4 + .6 * np.abs(np.sin(z * .028))) + 5.5 * gob(d, 1.10, .10) - 2.6 * gob(d, 1.30, .09) + .9 * rum(P, .16, 3) - 1.5; po = np.exp(-((rum(P, .085, 6) - .60) / .07) ** 2); H = H - 3.4 * po
    sh = .55 + .30 * cola + .5 * gob(d, 1.10, .12) - .35 * po + .25 * rum(P, .05, 9); pelle(p, RES, P + N * H[..., None], N, sh, d < .98, 5)
    for (cy, cz), piena in zip(CE, (True, False)): cella(p, (cy, cz), A_, B_, piena)
    loft(p, RES, [(-34, 0, 219), (-10, 0, 222), (20, 0, 220), (34, 0, 214)], [(44, 5), (49, 4.5), (46, 5), (38, 5)], (0, 1, 0), 28, exp=4); r = np.random.RandomState(1)
    for s_ in SY:   # le vene di carne che salgono dal pavimento e nutrono le celle
        for k in range(4): q = spline([(36 - 14 * k, s_ * 52, 0), (38 - 13 * k, s_ * 50, 34 + 9 * k), (36 - 12 * k, s_ * (50 - 3 * (k == 0)), 84 + 22 * k), (39 - 14 * k, s_ * (46 + k), 118 + 26 * k)], 26); loft(p, CR, q, np.stack([np.linspace(4.2, 1.0, 26) * (1 + .12 * np.sin(np.arange(26) * 1.1))] * 2, 1), (1, 0, 0), 11)
    for i in range(12): y_ = r.uniform(-36, 36); z_ = (110, 214)[i % 2] + r.uniform(-2, 4); L = r.uniform(6, 15); loft(p, RES, [(33, y_, z_ + 5), (37.5, y_, z_), (39, y_, z_ - L * .5), (39, y_, z_ - L)] if z_ > 20 else [(38, y_, 8), (42, y_, 5), (44, y_, 2), (45, y_, .4)], [(3.0, 4.5), (1.8, 2.2), (.7, .7), (1.3, 1.3)], (1, 0, 0), 12)
    cuscino(p, CR, (0, 0, 3), (88, 104, 6)); return scolpisci(p, TV, 5, 70000, .5, 2.0)


def V_Rastrelliera():
    """Costole che tengono i fucili d'osso."""
    p = Pezzo(); cuscino(p, CR, (-2, 0, 6), (46, 146, 11)); cuscino(p, CR, (-20, 0, 80), (8, 140, 150), exp=5, n=10)
    for z in (46, 112): loft(p, OSS, spline([(-14, -72, z - 6), (8, -48, z + 2), (12, 0, z + 5), (8, 48, z + 2), (-14, 72, z - 6)], 40), [(4 + .6 * math.sin(i * .8), 5) for i in range(40)], (1, 0, 0), 14)
    for i in range(6): y = -65 + 26 * i; loft(p, CH, spline([(-18, y, 8), (-10, y, 60), (-12, y, 120), (2, y, 162)], 24), np.stack([np.linspace(6, 1.6, 24), np.linspace(5, 1.6, 24)], 1), (1, 0, 0), 14); [ball(p, CR, (-8, y, z), (6, 5, 7), seg=14, ring=10) for z in (46, 112)]
    for i in range(5):
        y = -52 + 26 * i; q = spline([(6, y, 14), (4, y, 34), (9, y, 54), (4, y, 86), (6, y, 140)], 34); t = np.linspace(0, 1, 34); loft(p, OSS, q, np.stack([np.interp(t, [0, .15, .4, .55, 1], [8, 6, 8, 4, 1.6]), np.interp(t, [0, .15, .4, .55, 1], [4, 3.4, 5, 3, 1.4])], 1), (1, 0, 0), 16); ball(p, AC, (14, y, 50), (4, 3.6, 8), seg=16, ring=12); [ring_tube(p, CR, np.array([(4.6 + (5.2 - .5 * k) * math.cos(b), y + (4.2 - .5 * k) * math.sin(b), 74 + 14 * k) for b in np.arange(16) * PI / 8]), 1.3, 7) for k in range(4)]
    return scolpisci(p, TV, 5, 34000, .45, 2.2)


def V_Armadio():
    """Un baccello di chitina a due valve, chiuso, con la luce nella fessura."""
    p = Pezzo(); cuscino(p, CR, (0, 0, 5), (56, 92, 10)); ball(p, AC, (6, 0, 98), (17, 8, 78), seg=24, ring=24)
    for s in SY:
        fn = lambda u, w, s=s: (lambda a, r: (V(-6 + 33 * r * math.sin(a) - 0, s * (3.5 + 42 * r * (1 - math.cos(a)) / 1.55), 10 + 172 * w), unit(V(math.sin(a) + .2, s * -math.cos(a) * -1 + s * .2, .15 * (w - .5)))))(u * 2.2 + .35, (max(1e-3, math.sin(PI * min(1, .12 + .88 * w * .985))) ** .55) * (1 + .05 * abs(math.sin(w * 22)) ** .5))
        grid_plate(p, CH, fn, 34, 60, 2.4, trim=RES, trim_r=1.3); [loft(p, OSS, [(20 - 3 * abs(k - 2), s * 8, 40 + 28 * k), (27 - 3 * abs(k - 2), s * 1.5, 42 + 28 * k)], [(3, 3), (.5, .5)], (0, 0, 1), 9) for k in range(5)]
        for k in range(3): tube(p, CR, [(8, s * 42, 4), (-4, s * (40 + 3 * k), 30 + 20 * k), (-14, s * 40, 70 + 34 * k)], 4, 1.6, seg=9, n=24)
    return scolpisci(p, TV, 5, 26000, .5, 2.0)


def V_Lettino():
    """La culla dove il nido ricuce i feriti: un guscio pieno di gel, con le zampette che cuciono."""
    p = Pezzo(); u, v = np.meshgrid(np.linspace(0, 2 * PI, 90), np.linspace(0, 1, 20), indexing='ij'); k = np.sin(v * PI / 2); P = np.stack([99 * k * np.cos(u), 40 * k * np.sin(u), 12 + 46 * (1 - np.cos(v * PI / 2)) ** .8], -1); N = -np.stack([np.cos(u) * k * .5, np.sin(u) * k, -(1 - k * .7)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True)
    pelle(p, CR, P, N, spess=3); f = np.abs(np.sin(u * 7)) ** .5; pelle(p, CH, P - N * (4 + 2 * f)[..., None] , -N, .7 + .35 * f, spess=2.5); ring_tube(p, RES, np.array([(99 * math.cos(a), 40 * math.sin(a), 59 + 2 * math.sin(a * 6)) for a in np.arange(80) * PI / 40]), 4, 10); ball(p, AC, (0, 0, 42), (88, 34, 6), seg=44, ring=14, disp=lambda d: 1 + .015 * math.sin(d[0] * 23))
    for x in (-66, 0, 66):
        for s in SY: loft(p, CH, spline([(x, s * 26, 22), (x * 1.08, s * 40, 30), (x * 1.12, s * 38, 0)], 14), np.stack([np.linspace(7, 2, 14)] * 2, 1), (1, 0, 0), 12)
    for i in range(3):
        for s in SY: x = -44 + 44 * i; loft(p, CH, spline([(x, s * 40, 56), (x + 5, s * 39, 78), (x + 4, s * 24, 86), (x, s * 10, 66)], 18), np.stack([np.linspace(3.6, .4, 18)] * 2, 1), (1, 0, 0), 10); ball(p, CR, (x + 5, s * 38, 78), 4.2, seg=14, ring=10); tube(p, RES, [(x, s * 10, 66), (x + 5, 0, 60), (x + 9, s * -9, 48)], .7, seg=6, n=12)
    return scolpisci(p, TV, 5, 32000, .5, 2.0)


def V_Medicine():
    """Un grappolo di vesciche piene di succhi, attaccate a un tronco di carne."""
    p = Pezzo(); q = spline([(-10, 0, 0), (-8, 8, 50), (-12, -8, 100), (-8, 4, 150), (-14, 0, 187)], 40); t = np.linspace(0, 1, 40); loft(p, CR, q, np.stack([np.interp(t, [0, .1, .5, 1], [13, 11, 9, 5]), np.interp(t, [0, .1, .5, 1], [40, 20, 14, 9])], 1), (1, 0, 0), 26); r = np.random.RandomState(8); GI = Mat((0.15, 0.065, 0.012), 0.10, 0.0, glow=0.10, edge=(0.30, 0.16, 0.04), var=0.8)

    def sacca(m, c, d, i):   # una goccia di pelle tesa: pesa in basso, scura in alto, con le vene e il colletto
        ball(p, m, c, (d * .92, d * .96, d * 1.32), seg=40, ring=30, disp=lambda g: (1 - .30 * max(0, g[2]) ** 1.3 + .10 * max(0, -g[2])) * (1 + .035 * abs(math.sin(math.atan2(g[1], g[0]) * 4 + g[2] * 2 + i)) ** .6))
        z = (p.v[-1][:, 2] - c[2]) / d; p.c[-1] = p.c[-1] * np.interp(z, [-1.4, -.4, .4, 1.1], [1.5, .95, .45, .22])[:, None]; p.d[-1][:, 0] *= np.interp(z, [-1.4, 0, .8], [1.5, .5, 0])
        for k in range(6): a = k * PI / 3 + i; w = lambda h, a=a: V(*c) + V(d * .95 * math.cos(a + .5 * math.sin(h * 3 + i)) * math.sqrt(max(.02, 1 - h * h)), d * .99 * math.sin(a + .5 * math.sin(h * 3 + i)) * math.sqrt(max(.02, 1 - h * h)), d * 1.33 * h) * 1.0; hs = np.linspace(.70, -.55 + .3 * (k % 2), 8); tube(p, CR, [w(h) * V(1, 1, 1) - V(0, 0, 0) for h in hs], .95, .25, seg=7, n=22)
        for k in range(3): ring_tube(p, CR, np.array([(c[0] + d * (.34 + .14 * k) * math.cos(b) * (1 + .1 * math.sin(3 * b)), c[1] + d * (.34 + .14 * k) * math.sin(b), c[2] + d * (1.12 - .13 * k) + .06 * d * math.sin(4 * b)) for b in np.arange(24) * PI / 12]), 1.5 - .2 * k, 8)
    for i in range(13):
        z = 30 + 11.8 * i; s = 1 if i % 2 else -1; y = s * r.uniform(17, 38); d = r.uniform(8, 12.5); x = r.uniform(-3, 6); m = (AC, GI, RES)[i % 3]; sacca(m, (x, y, z), d, i); tube(p, CR, [q[min(39, int(z / 187 * 39))], (x - 4, y * .6, z + d * 1.5), (x, y, z + d * 1.1)], 3.4, 2.4, seg=9, n=18)
    for k in range(5): a = -1.5 + .75 * k; tube(p, CR, [(-6, 14 * math.sin(a), 14), (6 * math.cos(a), 34 * math.sin(a), 6), (18 * math.cos(a), 50 * math.sin(a), 2.5)], 5, 1.6, seg=9, n=18)
    return scolpisci(p, TV, 5, 34000, .5, 2.2)


CATALOGO = {n: f for n, f in list(globals().items()) if n[:2] in ("R_", "O_", "V_") and n[2:] in MISURE}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, out = a[0], a[1]; solo = a[2].split(",") if len(a) > 2 else None; os.makedirs(out, exist_ok=True); clear(); L = []; Y = 0
    for n, f in CATALOGO.items():
        if solo and n not in solo and n[0] not in solo: continue
        q = f(); P = q.pos(); lo, hi = P.min(0), P.max(0); m = MISURE[n[2:]]; ok = max(-lo[0], hi[0]) <= m[0] / 2 + .6 and max(-lo[1], hi[1]) <= m[1] / 2 + .6 and lo[2] >= -.8 and hi[2] <= m[2] + .6
        if not ok:   # deve stare nella sua scatola: si stringe quel tanto che serve
            k = np.minimum(1, np.array([m[0] / 2 / max(-lo[0], hi[0]), m[1] / 2 / max(-lo[1], hi[1]), m[2] / (hi[2] - min(0, lo[2]))])); q.v = [(v - V(0, 0, min(0, lo[2]))) * k for v in q.v]
        print("PEZZO", n, len(q.f), lo.round(), hi.round(), "OK" if ok else "stretto %s" % k.round(2), flush=True); L.append((n, q, Y + m[1] / 2)); Y += m[1] + 24
    if modo == "fbx":
        obs = [to_object(finish(q, ao_rays=18, ao_dist=26), "SM_MOB_" + n) for n, q, y in L]
        for o in obs:   # non deve pesare: al massimo 80 mila triangoli da vicino, poi ci pensano i 4 livelli
            k = sum(len(f.vertices) - 2 for f in o.data.polygons)
            if k > 80000: bpy.context.view_layer.objects.active = o; m = o.modifiers.new("meno", "DECIMATE"); m.ratio = 80000 / k; bpy.ops.object.modifier_apply(modifier="meno")
            print("TRIANGOLI", o.name, k, "->", sum(len(f.vertices) - 2 for f in o.data.polygons), flush=True)
        export_fbx(obs, out); return
    if modo == "vicino":
        for n, q, y in L: m = MISURE[n[2:]]; foto_di([(q, np.eye(3), (0, 0, 0), 1)], os.path.join(out, "v_%s.png" % n), (0, 0, m[2] * .52), max(m) * 1.62, yaw=26, pitch=8, size=(900, 1000), ao=10); [bpy.data.objects.remove(o) for o in list(bpy.data.objects) if o.type == 'MESH']
        return
    foto_di([(q, np.eye(3), (0, y - Y / 2, 0), 1) for n, q, y in L], os.path.join(out, "mobili_%s.png" % (solo[0] if solo else "tutti")), (0, 0, 96), Y * 1.25 + 160, yaw=24, pitch=9, size=(1500, 760), ao=8)


if __name__ == "__main__": main()

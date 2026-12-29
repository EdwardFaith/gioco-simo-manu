# EYE IN THE SKY - (Claude delle costruzioni) I GENERATORI DEGLI SCUDI, scelti da Simo (29 dicembre 2026, "B B B"), al posto dei primi nuclei.
#   R  la torre del fulmine: bobina di rame, traliccio, l'occhio del nucleo di Manu in mezzo, la testa a ciambella che gira, i pali che prendono le saette
#   O  la campana dell'anima: due angeli di marmo reggono il giogo, la campana dondola, il battaglio e' un'anima (la sfera di luce di prima)
#   V  l'alveare: un favo vivo appeso a cinque zampe, che respira; nelle celle acido, larve e gli occhi del nucleo di prima
# Stesso posto e stessa altezza dei primi nuclei (Tools/nucleo_blender.py): origine al suolo, X verso fuori citta', 11 metri e mezzo, sotto terra due metri.
# Ogni pezzo che si muove e' un modello a parte; gli snodi stanno in SNODI (uguali in Terra/EyeShieldLook.cpp).
#   blender -b --factory-startup --python Tools/generatori_blender.py -- <foto|fbx|prova> <R|O|V> <cartella> [pezzi]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
from scolpito import scolpisci, rum, cresta

E3 = np.eye(3); giro = lambda n, o=0.0: [2 * PI * (k + o) / n for k in range(n)]; P2 = lambda a, r, z: V(math.cos(a) * r, math.sin(a) * r, z); gr = math.degrees
RAME = Mat((0.30, 0.115, 0.050), 0.34, 0.85, edge=(0.60, 0.28, 0.14), var=0.3); ROV = Mat((1.0, 0.17, 0.035), 0.4, glow=0.75, var=0.25); ARCO = Mat((1.0, 0.42, 0.20), 0.3, glow=1.0, var=0.0)
CERA = Mat((0.085, 0.034, 0.020), 0.16, 0.0, edge=(0.20, 0.10, 0.06), var=0.25); QUADR = Mat((0.42, 0.39, 0.32), 0.45, 0.0, var=0.3); BUIO = Mat((0.012, 0.011, 0.012), 0.6, 0.1)
ANIMA = Mat((1.0, 0.90, 0.72), 0.3, glow=0.95, var=0.0); ANIMA2 = Mat((1.0, 0.76, 0.42), 0.3, glow=0.62, var=0.15); ANIMA3 = Mat((0.95, 0.55, 0.20), 0.3, glow=0.40, var=0.25); ANIMA4 = Mat((0.70, 0.42, 0.17), 0.25, 0.3, glow=0.18, var=0.3); ACI = Mat((0.34, 0.70, 0.07), 0.2, 0.0, glow=0.80, var=0.3); ACID = Mat((0.16, 0.34, 0.035), 0.16, 0.0, glow=0.28, var=0.4)
CHITV = Mat((0.046, 0.050, 0.026), 0.30, 0.15, edge=(0.15, 0.13, 0.07), var=0.4); CERAV = Mat((0.24, 0.135, 0.070), 0.30, 0.0, edge=(0.38, 0.25, 0.14), var=0.45); LARVA = Mat((0.36, 0.31, 0.21), 0.24, 0.0, edge=(0.48, 0.42, 0.30), var=0.2)
FER = {id(FERRO): 'ferro', id(GHISA): 'ferro', id(RUGG): 'ferro'}; MAR = {id(MARMO): 'marmo', id(MARMOS): 'marmo'} if 'MARMOS' in globals() else {id(MARMO): 'marmo'}; VIV = {id(CHITV): 'chitina', id(CARNE): 'carne', id(CERAV): 'carne', id(OSSO): 'osso', id(PALLIDA): 'carne'}
FOND = -200.0
cerchio = lambda r, z, n=96, c=(0, 0, 0): np.array([V(*c) + P2(a, r, z) for a in giro(n)])
_torn = tornio
def tornio(p, mat, prof, *a, **k):
    """Un profilo che non arriva all'asse e' un anello: si richiude su se stesso, senza tappi."""
    if min(prof[0][0], prof[-1][0]) <= 1: return _torn(p, mat, prof, *a, **k)
    r = _torn(p, mat, list(prof) + ([prof[0]] if tuple(prof[0]) != tuple(prof[-1]) else []), *a, **k); del p.f[-2:]; return r
def verso(z):
    z = unit(V(*z)); x = unit(np.cross(V(0, 1, 0) if abs(z[1]) < .9 else V(1, 0, 0), z)); return np.stack([x, np.cross(z, x), z], 1)


# ================================================================================================ SEGUACI: LA TORRE DEL FULMINE
SF = V(0, 0, 620.0)                                     # l'occhio
PALI = (62.0, 180.0, 298.0); PALO_R, PALO_Z = 388.0, 560.0; TORO = (252.0, 950.0, 60.0)


def quadrante(p, c, R, r=20, ago=40):
    tornio(p, OTT, [(.1, 0), (r + 5, 0), (r + 6, 5), (r + 3, 9), (r, 9), (r, 5), (.1, 5)], c, 40, R, 1); tornio(p, QUADR, [(.1, 4), (r, 4), (r, 5.6), (.1, 5.6)], c, 36, R, .3)
    for k in range(11): a = math.radians(-40 + k * 26); q = V(math.cos(a), math.sin(a), 0); loft(p, NERO, [V(*c) + R @ (q * r * .72 + V(0, 0, 6)), V(*c) + R @ (q * r * .92 + V(0, 0, 6))], [.9, .9], tuple(R[:, 2]), 5)
    a = math.radians(ago); q = V(math.cos(a), math.sin(a), 0); loft(p, BRACE, [V(*c) + R @ (q * -r * .25 + V(0, 0, 7.2)), V(*c) + R @ (q * r * .82 + V(0, 0, 7.2))], [1.7, .5], tuple(R[:, 2]), 6); tornio(p, OTT, [(.1, 5), (3, 5), (3, 9), (.1, 9)], c, 14, R, .5)


def volantino(p, c, R, r=20):
    ring_tube(p, RUGG, np.array([V(*c) + R @ V(r * math.cos(a), r * math.sin(a), 14) for a in giro(40)]), 2.8, 12); tornio(p, FERRO, [(.1, 0), (5, 0), (5, 18), (3, 20), (.1, 20)], c, 18, R, 1)
    for a in giro(5): loft(p, RUGG, [V(*c) + R @ V(0, 0, 13), V(*c) + R @ V(r * math.cos(a), r * math.sin(a), 14)], [2.4, 1.7], tuple(R[:, 2]), 8)


def R_Torre():
    p = Pezzo()
    # il basamento: fondazione di ghisa, corona di lastre ribattute, il ponte di grata
    tornio(p, GHISA, [(.1, FOND), (452, FOND), (452, 8), (446, 16), (446, 44), (436, 54), (.1, 54)], seg=96, smusso=3)
    for k, a in enumerate(giro(24)):
        R = Rz(gr(a)); lastra(p, (RUGG, FERRO, GHISA)[k % 3], P2(a, 447, 24), (9, 100, 44), R); [ball(p, FERRO, P2(a, 453, 24) + R @ V(0, y, z), 2.6, seg=8, ring=6) for y in (-24, 0, 24) for z in (-16, 16)]
        if k % 4 == 2: cuscino(p, GHISA, P2(a, 470, -4), (62, 34, 56), R, exp=9); bulloni(p, P2(a, 482, 24), 9, 4, g=4)   # gli arpioni che lo tengono a terra
    for k, a in enumerate(giro(36, .5)): R = Rz(gr(a)); loft(p, FERRO if k % 5 else RUGG, [P2(a, 334, 60), P2(a, 428, 60)], [(4, 24.5), (4, 32)], (0, 0, 1), 16, exp=9); [cuscino(p, GHISA, P2(a, r, 64.6) + R @ V(0, y, 0), (9, 4, 2), R @ Rz(45 if (j + i) % 2 else -45), n=2) for i, r in enumerate(np.arange(346, 424, 13.0)) for j, y in enumerate((-14, 0, 14))]
    # il tamburo: costoloni, bocche di fuoco con le sbarre, quadranti, volantini
    tornio(p, GHISA, [(.1, 54), (322, 54), (322, 70), (308, 80), (300, 168), (312, 176), (312, 190), (292, 198), (.1, 198)], seg=96, smusso=3); bulloni(p, (0, 0, 190), 303, 36, g=4.5)
    for k, a in enumerate(giro(12)):
        R = Rz(gr(a)); loft(p, RUGG, [P2(a, 342, 56), P2(a, 336, 96), P2(a, 318, 150), P2(a, 308, 196)], [(20, 13), (18, 12), (13, 11), (12, 14)], tuple(R @ V(1, 0, 0)), 18, exp=6); [tornio(p, FERRO, [(.1, 0), (6, 0), (6, 4), (4, 6), (.1, 6)], P2(a, x, z), 6, R @ Ry(82), .6) for x, z in ((358, 78), (349, 112), (332, 150))]
        b = a + PI / 12; R = Rz(gr(b)); o = P2(b, 305, 122); q = R @ Ry(90)
        if k % 3 == 0:
            cuscino(p, FERRO, P2(b, 304, 122), (16, 116, 82), R, exp=9); cuscino(p, ROV, P2(b, 311, 122), (6, 92, 58), R, exp=6); [loft(p, GHISA, [P2(b, 317, 88) + R @ V(0, y, 0), P2(b, 320, 122) + R @ V(0, y, 0), P2(b, 317, 156) + R @ V(0, y, 0)], [(3.4, 4.6)] * 3, tuple(R @ V(1, 0, 0)), 10, exp=4) for y in np.arange(-38, 39, 15.2)]; [cuscino(p, FERRO, P2(b, 316, 122 + s * 37), (12, 104, 9), R, exp=9) for s in SY]
        elif k % 3 == 1: quadrante(p, P2(b, 304, 132) + R @ V(0, -26, 0), q, 24, 70 + 40 * k); quadrante(p, P2(b, 305, 108) + R @ V(0, 34, 0), q, 16, 20 * k); tubo(p, [P2(b, 303, 90) + R @ V(0, -26, 0), P2(b, 322, 80) + R @ V(0, -6, 0), P2(b, 318, 84) + R @ V(0, 34, 0)], 4.5, OTT)
        else: volantino(p, P2(b, 306, 128), q, 27); [loft(p, FERRO, [P2(b, 304, 82 + 7 * j) + R @ V(0, -46, 0), P2(b, 304, 82 + 7 * j) + R @ V(0, 46, 0)], [(6, 1.6)] * 2, tuple(R @ V(1, 0, .5)), 8, exp=4) for j in range(3)]
    # la bobina grossa, sui pettini di bachelite
    for j in range(8): ring_tube(p, ROV if j in (2, 6) else RAME, cerchio(244 - j * 5, 216 + j * 25, 120), 11.5, 14)
    for a in giro(6, .5):
        R = Rz(gr(a)); loft(p, NERO, [P2(a, 262, 198), P2(a, 222, 412)], [(8, 11)] * 2, tuple(R @ V(1, 0, 0)), 14, exp=5); [cuscino(p, OTT, P2(a, 258 - j * 5, 216 + j * 25), (8, 30, 7), R, exp=6) for j in range(8)]
    # l'albero: il filo fitto di rame
    tornio(p, BUIO, [(.1, 190), (136, 190), (118, 470), (.1, 470)], seg=64)
    for k in range(46): r = 140 - k * .40; ring_tube(p, RAME if k % 11 else OTT, cerchio(r, 204 + k * 5.6, 72), 2.9, 8)
    tornio(p, FERRO, [(100, 452), (176, 452), (184, 460), (184, 470), (170, 478), (100, 478)], seg=80, smusso=2.5); bulloni(p, (0, 0, 477), 168, 24, g=4)
    # il ballatoio con la ringhiera e la scala dietro
    for k, a in enumerate(giro(40)):
        if abs(math.sin(a - PI / 4) * math.cos(a - PI / 4)) < .06: continue
        loft(p, FERRO, [P2(a, 184, 466), P2(a, 240, 466)], [(2.4, 6)] * 2, (0, 0, 1), 8, exp=6)
    ring_tube(p, GHISA, cerchio(242, 466, 120), 6, 12)
    for a in giro(20, .5): cyl(p, FERRO, P2(a, 240, 468), P2(a, 242, 516), 2.4, seg=10); ball(p, OTT, P2(a, 242, 518), 3.6, seg=10, ring=7)
    for z in (492, 514): ring_tube(p, FERRO, cerchio(242, z, 120), 2.0, 8)
    for s in SY: loft(p, FERRO, [V(-344, s * 21, 62), V(-262, s * 21, 470), V(-256, s * 21, 520)], [(4, 3)] * 3, (0, 1, 0), 10, exp=5)
    for j in range(17): t = j / 17; x = -344 + 82 * t; z = 74 + 400 * t; cyl(p, FERRO, (x, -21, z), (x, 21, z), 2.2, seg=8)
    # la gabbia dell'occhio: due mezzi gusci di piastre, aperti davanti
    for i, (az, w) in enumerate(((-128, 34), (-62, 28), (62, 28), (128, 34), (180, 20))):
        for e0, e1, m in ((-62, -18, RUGG), (-15, 15, FERRO), (18, 64, RUGG)): shell(p, m if i != 4 else GHISA, SF, (206, 206, 206), (az - w, az + w), (e0, e1), 9, FERRO, 3.0, nu=22, nv=12)
        for e in (-40, 0, 41): [ball(p, FERRO, SF + V(math.cos(math.radians(e)) * math.cos(math.radians(az + u)), math.cos(math.radians(e)) * math.sin(math.radians(az + u)), math.sin(math.radians(e))) * 212, 4.4, seg=10, ring=6) for u in (-w * .82, 0, w * .82)]
    tornio(p, GHISA, [(.1, 460), (120, 470), (150, 486), (120, 520), (88, 496), (60, 480), (.1, 470)], seg=64, smusso=4); tornio(p, GHISA, [(.1, 764), (60, 748), (108, 728), (142, 760), (150, 800), (128, 822), (.1, 822)], seg=64, smusso=4); bulloni(p, (0, 0, 818), 118, 16, g=5)
    RV = AX; tornio(p, FERRO, [(128, 146), (152, 140), (160, 168), (160, 186), (148, 196), (134, 196), (126, 176)], SF, 72, RV, 3); tornio(p, OTT, [(116, 168), (134, 176), (134, 190), (124, 194), (114, 182)], SF, 72, RV, 2); bulloni(p, SF + V(194, 0, 0), 142, 24, RV, 5, 4)
    for s, z in ((1, 1), (-1, -1)):   # le palpebre di ferro
        loft(p, RUGG, spline([SF + V(150, -150, 26 * z), SF + V(188, -92, 88 * z), SF + V(204, 0, 118 * z), SF + V(188, 92, 88 * z), SF + V(150, 150, 26 * z)], 40), [(8, 26)] * 40, (0, 0, 1), 18, 6.0); rivetti(p, [SF + V(211 - abs(y) * .16, y, z * (118 - (abs(y) / 92) ** 2 * 30)) for y in np.linspace(-88, 88, 9)], 9, 4)
    # i quattro tralicci
    for k, a in enumerate(giro(4, .5)):
        R = Rz(gr(a)); f = lambda x, y, z: R @ V(x, y, z); xz = lambda t: (330 - 88 * t, 198 + 648 * t)
        for s in SY: loft(p, FERRO, [f(xz(t)[0], s * (30 - 9 * t), xz(t)[1]) for t in (0, .33, .66, 1)], [(9, 8), (8, 7), (7.4, 6.4), (8, 7)], tuple(R @ V(1, 0, 0)), 14, exp=6)
        for j in range(9):
            t0, t1 = j / 9, (j + 1) / 9
            for s in SY: x0, z0 = xz(t0); x1, z1 = xz(t1); loft(p, RUGG if j % 2 else FERRO, [f(x0, s * (28 - 9 * t0), z0 + 6), f(x1, -s * (28 - 9 * t1), z1)], [(2.6 + s * .5, 4)] * 2, tuple(R @ V(1, 0, 0)), 8, exp=5)
            x0, z0 = xz(t0); cuscino(p, GHISA, f(x0 + 3, 0, z0 + 6), (17, 78 - 22 * t0, 13), R @ Ry(-7), exp=8, n=4); [tornio(p, FERRO, [(.1, 0), (3.6, 0), (3.6, 3), (.1, 4)], f(x0 + 11, s * (29 - 9 * t0), z0 + 6), 6, R @ Ry(83), .4) for s in SY]
        cuscino(p, GHISA, f(330, 0, 204), (58, 96, 20), R, exp=9); bulloni(p, f(330, 0, 213), 24, 4, g=5); loft(p, FERRO, [f(242, 0, 840), f(200, 0, 852), f(140, 0, 806)], [(14, 26), (11, 20), (10, 22)], (0, 0, 1), 16, exp=5)
        tubo(p, [f(300, 46, 180), f(332, 58, 260), f(300, 56, 420), f(262, 44, 640), f(230, 30, 836)], 8, OTT, n=60); flessibile(p, [f(316, -48, 90), f(352, -66, 200), f(296, -60, 380), f(252, -46, 600), f(196, -20, 826)], 7)
    tornio(p, FERRO, [(214, 834), (262, 834), (268, 842), (268, 858), (258, 866), (214, 866)], seg=96, smusso=3); bulloni(p, (0, 0, 865), 240, 28, g=5); tornio(p, OTT, [(60, 820), (96, 820), (96, 880), (60, 880)], seg=48, smusso=3)
    # i pali: isolatori di ceramica bruna, la sfera di rame
    for g_ in PALI:
        o = P2(math.radians(g_), PALO_R, 0); R = Rz(g_); tornio(p, GHISA, [(.1, 58), (50, 58), (50, 74), (36, 84), (28, 128), (34, 134), (34, 144), (.1, 144)], o, 40, None, 3); bulloni(p, o + V(0, 0, 73), 42, 8, g=4.4)
        for j in range(4): loft(p, RUGG, [o + Rz(90 * j + 45) @ V(46, 0, 74), o + Rz(90 * j + 45) @ V(27, 0, 126)], [(9, 4), (4, 3)], tuple(Rz(90 * j + 45) @ V(1, 0, 0)), 10, exp=5)
        for j in range(9): w = 37 - j * 1.6; tornio(p, CERA, [(12, 0), (w, 7), (w + 2.5, 11), (w, 16), (17, 24), (15, 35), (12, 35)], o + V(0, 0, 142 + j * 35), 44, None, 2.4)
        tornio(p, OTT, [(.1, 455), (20, 455), (24, 462), (18, 476), (12, 482), (12, 530), (.1, 530)], o, 32, None, 2); ball(p, RAME, o + V(0, 0, PALO_Z - 8), (29, 29, 29), seg=40, ring=28); ring_tube(p, OTT, np.array([o + V(0, 0, PALO_Z - 8) + P2(a, 29.5, 0) for a in giro(48)]), 2.6, 10)
        tubo(p, [o + R @ V(-20, 0, 100), o + R @ V(-52, 6, 84), o + R @ V(-80, 0, 112)], 8, OTT); flessibile(p, [o + R @ V(-10, 26, 90), o + R @ V(-40, 46, 76), o + R @ V(-74, 40, 104)], 6)
    return scolpisci(p, FER, 13.0, 150000, 1.0, .55)


def R_Occhio():
    """Il bulbo: guarda chi si avvicina. Origine nel centro."""
    p = Pezzo(); ball(p, GHISA, (0, 0, 0), (128, 128, 128), Ry(90), seg=72, ring=48); P0 = p.pos(); p.f = [q for q in p.f if not all(P0[i][0] > 0 and math.hypot(P0[i][1], P0[i][2]) < 60 for i in q)]; ball(p, BUIO, (62, 0, 0), (34, 72, 72), seg=36, ring=20); tornio(p, FERRO, [(62, 104), (90, 90), (96, 104), (84, 116), (66, 120)], seg=64, R=AX, smusso=2); tornio(p, OTT, [(52, 112), (66, 112), (68, 120), (58, 126), (50, 120)], seg=64, R=AX, smusso=1.4)
    for i in range(16): a = i * PI / 8; R = Rx(gr(a)); loft(p, RUGG if i % 2 else FERRO, [R @ V(124, 0, 58), R @ V(121, 9, 43), R @ V(116, 17, 29)], [(2.2, 17), (2.2, 13), (1.8, 3)], (1, 0, 0), 12)
    ball(p, IRIDE, (92, 0, 0), (27, 53, 53), seg=72, ring=30, disp=lambda d: 1 + .035 * math.sin(24 * math.atan2(d[2], d[1])) * (1 - abs(d[0]))); ball(p, OCCHIO, (104, 0, 0), (21, 27, 27), seg=36, ring=22); ball(p, NERO, (118, 0, 0), (9, 5.5, 21), seg=20, ring=14)
    for i in range(36): a = 2 * PI * i / 36; R = Rx(gr(a)); loft(p, OCCHIO if i % 3 == 0 else IRIDE, [R @ V(117.5, 0, 22), R @ V(113, 0, 38), R @ V(100, 0, 52)], [(1.2, 1.4), (1.6, 1.8), (.8, 1.0)], (0, 1, 0), 6)
    tornio(p, OTT, [(54, 100), (62, 104), (62, 112), (57, 114), (52, 106)], R=AX, seg=64, smusso=1)
    for i in range(9): a = 2 * PI * i / 9 + .2; R = Rx(gr(a)); tube(p, BRACE, [R @ V(math.sqrt(128.6 ** 2 - h * h), .18 * (h - 92) * math.sin(i * 2.1), h) for h in (94, 104, 113, 121)], 2.0, .7, seg=6, n=14)
    return scolpisci(p, FER, 8.0, 40000, .7, .9)


def R_Testa():
    """La testa a ciambella: gira piano. Origine sull'asse, alla quota del toro grande."""
    p = Pezzo(); R0, Z0, w = TORO
    def toro(r, z, w, n, m1, m2):
        for k in range(n):   # spicchi battuti, con la giunta e i ribattini
            a0, a1 = 2 * PI * k / n + .012, 2 * PI * (k + 1) / n - .012; t = np.linspace(a0, a1, 7); loft(p, m1 if k % 3 else m2, np.array([P2(a, r, z) for a in t]), np.interp(t, [a0, (a0 + a1) / 2, a1], [w * .985, w * 1.01, w * .985]), (0, 0, 1), 36)
            d = P2(a0 - .012, 1, 0); ring_tube(p, GHISA, np.array([d * r + V(0, 0, z) + (d * math.cos(t_) + V(0, 0, math.sin(t_))) * (w + 1.4) for t_ in giro(40)]), w * .06, 8)
            for e in np.arange(-70, 250, 40): q = P2(a0 + .05, 1, 0); ball(p, FERRO, q * r + V(0, 0, z) + (q * math.cos(math.radians(e)) + V(0, 0, math.sin(math.radians(e)))) * (w + .5), w * .045, seg=8, ring=5)
    toro(R0, 0, w, 24, FERRO, RUGG); toro(168, 92, 38, 18, RUGG, FERRO); toro(104, 146, 24, 14, FERRO, OTT)
    tornio(p, GHISA, [(.1, -66), (54, -66), (90, -52), (194, -22), (194, 8), (120, 60), (130, 92), (84, 122), (74, 150), (40, 158), (24, 168), (.1, 168)], seg=64, smusso=4)
    for a in giro(8): R = Rz(gr(a)); loft(p, FERRO, [P2(a, 60, -48), P2(a, 140, -44), P2(a, 200, -26)], [(9, 7), (8, 6), (8, 8)], (0, 0, 1), 12, exp=5)
    for a in giro(12, .5): d = P2(a, 1, 0); loft(p, GHISA, [d * (R0 + 44) + V(0, 0, 34), d * (R0 + 66) + V(0, 0, 50), d * (R0 + 78) + V(0, 0, 78)], [8, 5, .6], (0, 0, 1), 12); tornio(p, OTT, [(.1, 0), (11, 0), (11, 5), (8, 8), (.1, 8)], d * (R0 + 40) + V(0, 0, 31), 18, verso(d * .7 + V(0, 0, .6)), 1)
    ball(p, ROV, (0, 0, 176), (30, 30, 33), seg=36, ring=24)
    for k in range(4): R = Rz(45 * k); ring_tube(p, GHISA, np.array([R @ V(35 * math.cos(t), 0, 176 + 38 * math.sin(t)) for t in giro(48)]), 3.4, 10)
    tornio(p, FERRO, [(.1, 206), (12, 208), (12, 214), (5, 220), (.1, 224)], seg=24, smusso=1)
    return scolpisci(p, FER, 9.0, 90000, 1.0, .7)


def saette(seme):
    """Una scarica verso i tre pali: tre versioni, il gioco le alterna."""
    p = Pezzo(); g = np.random.default_rng(seme)
    def ramo(a, b, r, storto, n, rami):
        L = np.linalg.norm(b - a); t = np.linspace(0, 1, n); w = np.zeros((n, 3))
        for k in (2, 5, 11, 21): w += np.stack([np.interp(t, np.linspace(0, 1, k + 2), np.r_[0, g.normal(size=k), 0]) for _ in range(3)], 1) * L * storto / k ** .75
        Q = a + (b - a) * t[:, None] + w; loft(p, ARCO, Q, np.linspace(r, r * .55, n) * (1 + .25 * np.sin(t * 60)), (0, 0, 1), 6)
        for _ in range(rami): i = g.integers(4, n - 5); d = unit(unit(Q[i + 3] - Q[i]) + g.normal(size=3) * .55); ramo(Q[i], Q[i] + d * L * g.uniform(.12, .3), r * .45, storto * 1.1, max(8, n // 2), 1 if r > 3 else 0)
    for g_ in PALI: b = math.radians(g_); o = P2(b, PALO_R, PALO_Z + 21); a = b + g.uniform(-.22, .22); ramo(P2(a, TORO[0] + 48, TORO[1] - 40), o, 4.2, .085, 40, 4); ramo(P2(a + .3, TORO[0] + 40, TORO[1] - 46), o + V(4, 3, -4), 2.2, .13, 34, 2)
    return p


# ================================================================================================ FEDELI: LA CAMPANA DELL'ANIMA
import tempio_blender as TB
GIOGO = V(0, 0, 868.0); ANG_Y, ANG_Z, ANG_S = 306.0, 132.0, 3.15


def O_Base():
    p = Pezzo()
    tornio(p, MARMO, [(.1, FOND), (452, FOND), (452, 10), (446, 18), (446, 34), (454, 42), (454, 52), (446, 58), (.1, 58)], seg=128, smusso=3); tornio(p, MARMO, [(.1, 58), (408, 58), (408, 66), (398, 74), (396, 104), (406, 114), (406, 124), (398, 132), (.1, 132)], seg=128, smusso=3)
    for r, z in ((449, 26), (456, 47), (408, 119), (400, 62)): ring_tube(p, ORO, cerchio(r, z, 180), 3.0, 10)
    q = Pezzo(); ovoli(q, MARMO, 40, 0, 2 * PI * 452, 26, 10); piega(q, 446); p.join(q); fr = Pezzo(); n = 16; C = 2 * PI * 398 / n
    for k in range(n):   # il fregio: un occhio fra due ali, e fra i pannelli una foglia
        y = (k + .5) * C; mandorla(fr, V(4, y, 91), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 13, MARMO, LUCE)
        for s in SY: [penna(fr, V(3, y + s * (17 + 3 * j), 86 + 2 * j), V(3.5 - .4 * j, y + s * (62 - 7 * j), 82 + 9 * j), 6.5 - .5 * j, MARMO, curva=(4, 0, 5), sp=2.2, asse=(1, 0, 0), bordo=j == 0) for j in range(4)]
        foglia(fr, MARMO, V(-3, k * C, 72), 40, 15, None, .5); ball(fr, ORO, (3, k * C, 116), (4, 4, 4), seg=12, ring=8)
    piega(fr, 398); p.join(fr)
    tornio(p, MARMO, [(.1, 132), (232, 132), (232, 140), (222, 148), (222, 164), (228, 172), (228, 182), (220, 190), (.1, 190)], seg=112, smusso=3); [ring_tube(p, ORO, cerchio(r, z, 140), w, 10) for r, z, w in ((224, 156, 2.6), (229, 177, 2.4), (150, 190.5, 2.6), (84, 190.5, 2.2))]
    for k in range(24): a = 2 * PI * k / 24; loft(p, ORO, [P2(a, 88, 190.5), P2(a, 118 if k % 2 else 146, 190.5)], [(1.4, 3.0), (1.2, .5)], (0, 0, 1), 8)   # la stella intarsiata sotto la campana
    tornio(p, LUCE, [(.1, 189), (60, 189), (60, 191.5), (.1, 191.5)], seg=60, smusso=.6); tornio(p, ORO, [(58, 188), (72, 188), (72, 194), (66, 198), (58, 194)], seg=72, smusso=1.4)
    ped = Pezzo(); tornio(ped, MARMO, [(.1, 126), (124, 126), (124, 136), (116, 142), (.1, 142)], seg=88, smusso=2); ring_tube(ped, ORO, cerchio(121, 139, 110), 2.4, 8)
    st = TB.corpo(); te = TB.testa(); br = TB.braccio()
    for s in SY:
        o = V(0, s * ANG_Y, 0); p.join(ped, t=o); Rg = Rz(-90 * s); base = o + V(0, 0, ANG_Z + 8); p.join(st, R=Rg, t=base, s=ANG_S); p.join(te, R=Rg @ Ry(14), t=base + Rg @ V(0, 0, 163) * ANG_S, s=ANG_S)
        for e in SY:   # le braccia alzate verso il giogo
            Q = Rg @ Rx(-e * 11) @ Ry(-158) @ np.diag(V(1, e, 1)); p.join(br, R=Q, t=base + Rg @ V(1, e * 21, 151) * ANG_S, s=ANG_S)
        # le ali grandi, aperte dietro: quattro file di penne vere
        for e in SY:
            sc = base + Rg @ V(-16, e * 9, 146) * ANG_S; osso = spline([sc, sc + Rg @ V(-34, e * 70, 88), sc + Rg @ V(-52, e * 132, 210), sc + Rg @ V(-58, e * 150, 300)], 30)
            loft(p, MARMO, osso, np.interp(np.linspace(0, 1, 30), [0, .3, 1], [24, 19, 7]), (1, 0, 0), 24); [tornio(p, ORO, [(12, -5), (22 - i * .4, -4), (22 - i * .4, 4), (12, 5)], osso[i], 32, verso(osso[i + 1] - osso[i - 1]), 1.2) for i in (6, 14, 22)]
            for fila, (n_, L0, L1, w0, a0, a1, sx) in enumerate(((17, 400, 250, 25, 84, -64, -5), (15, 262, 160, 21, 80, -58, 7), (13, 160, 100, 17, 76, -52, 17), (11, 92, 60, 14, 72, -46, 25))):
                for i in range(n_):
                    u = i / (n_ - 1); b = osso[int((1 - u * .95) * 29)] + Rg @ V(sx, 0, 0); g = math.radians(a0 + (a1 - a0) * u); L = L0 + (L1 - L0) * u ** .8; d = Rg @ V(-.10, e * math.cos(g), math.sin(g)); penna(p, b, b + d * L, w0 * (1 - .15 * u), MARMO, curva=Rg @ V(-L * .05, e * L * .03, -L * .05 * (1 - u)), asse=tuple(unit(np.cross(Rg @ V(1, 0, 0), d))), sp=3.0, bordo=fila < 2)
    # il giogo d'oro fra le quattro mani, con l'occhio in mezzo
    Y = ANG_Y - 88; P = spline([V(0, -Y, 806), V(0, -Y * .62, 852), V(0, 0, GIOGO[2] + 6), V(0, Y * .62, 852), V(0, Y, 806)], 60); loft(p, ORO, P, np.stack([np.interp(np.linspace(0, 1, 60), [0, .12, .5, .88, 1], [9, 13, 19, 13, 9]), np.interp(np.linspace(0, 1, 60), [0, .12, .5, .88, 1], [9, 15, 26, 15, 9])], 1), (1, 0, 0), 28, exp=3, disp=lambda t, th: 1 + .05 * np.sin(t * 150))
    for s in SY: cyl(p, ORO, (-74, s * Y, 806), (74, s * Y, 806), 11, seg=24); [ball(p, ORO, (e * 78, s * Y, 806), 15, seg=22, ring=14) for e in SY]
    for s in SY: mandorla(p, V(s * 17, 0, GIOGO[2] + 6), V(0, s, 0), V(0, 0, 1), V(s, 0, 0), 21, MARMO, LUCE)
    for i in (0, 1, 2, 3, 6, 7, 8, 9): u = (i - 4.5) / 4.5; loft(p, ORO, spline([V(0, u * 74, 880 - 14 * u * u), V(0, u * 98, 914 - 20 * u * u), V(0, u * 128, 962 - 52 * u * u)], 14), np.interp(np.linspace(0, 1, 14), [0, .5, 1], [6, 5, .6]), (1, 0, 0), 12)
    return scolpisci(p, MAR, 16.0, 170000, 1.0, .7)


def O_Campana():
    """Origine nel perno del giogo: dondola."""
    p = Pezzo(); K = 1.22; pr = [(20, -70), (62, -74), (84, -92), (96, -124), (102, -176), (110, -232), (124, -288), (150, -334), (178, -362), (184, -374), (176, -382), (160, -372), (128, -338), (104, -288), (92, -230), (84, -170), (76, -120), (50, -98), (20, -92)]
    def onda(a): return 1 + .004 * math.cos(24 * a)
    tornio(p, MARMO, pr + [pr[0]], seg=192, smusso=3, onda=onda); rag = lambda z: float(np.interp(-z, [92, 124, 176, 232, 288, 334, 362], [84, 96, 102, 110, 124, 150, 178]))
    for z, w in ((-108, 7), (-150, 5), (-214, 5), (-262, 6), (-318, 6), (-352, 7)): tornio(p, ORO, [(rag(z) - 2, z - w * .5), (rag(z) + 4.5, z - w * .5), (rag(z) + 5.5, z), (rag(z) + 4.5, z + w * .5), (rag(z) - 2, z + w * .5)], seg=140, smusso=1)
    for k in range(12):   # gli occhi, le ali in rilievo, le lettere del canto
        R = Rz(30 * k); r = rag(-182) + 1; mandorla(p, R @ V(r, 0, -182), R @ V(0, 1, 0), V(0, 0, 1), R @ V(1, 0, .10), 13.5, ORO, LUCE)
        R2 = Rz(30 * k + 15); r = rag(-238); [penna(p, R2 @ V(r - 1 + j * .3, s * 3, -256 + 3 * j), R2 @ V(r + 1.5, s * (26 - 5 * j), -224 + 4 * j), 5.0, MARMO, curva=(0, 0, 4), sp=2, asse=tuple(R2 @ V(1, 0, 0)), bordo=j == 0) for s in SY for j in range(4)]
    g = np.random.default_rng(4)
    for k in range(44):
        a = 2 * PI * k / 44; r = rag(-290) + 1.2; f = lambda u, v: Rz(gr(a) + gr(u / r)) @ V(r + (v + 290) * -.42, 0, v); t = g.integers(0, 4); loft(p, ORO, [f(0, -302), f(0, -278)], [1.5, 1.5], (0, 0, 1) if False else tuple(P2(a, 1, 0)), 7)
        loft(p, ORO, [[f(-4, -284), f(4, -278)], [f(-4, -296), f(4, -290), ], [f(-4, -279), f(4, -279)], [f(-3.5, -290), f(3.5, -290)]][t], [1.3, 1.3], tuple(P2(a, 1, 0)), 7)
    for k in range(6):   # le crepe chiuse in oro
        a = g.uniform(0, 2 * PI); z = -345.0; pts = []
        while z < -300 + 26 * k: pts.append(P2(a, rag(z) + .8, z)); a += g.uniform(-.10, .10); z += g.uniform(5, 11)
        if len(pts) > 2: tube(p, ORO, pts, 1.5, .5, seg=7, n=len(pts) * 4)
    tornio(p, ORO, [(.1, -96), (44, -90), (52, -78), (44, -66), (26, -58), (20, -42), (.1, -38)], seg=56, smusso=2)
    for a in giro(8): d = P2(a, 1, 0); loft(p, ORO, spline([d * 40 + V(0, 0, -72), d * 60 + V(0, 0, -78), d * 74 + V(0, 0, -96)], 12), np.interp(np.linspace(0, 1, 12), [0, .6, 1], [5, 6, 1]), tuple(V(-d[1], d[0], 0)), 12)
    ring_tube(p, ORO, np.array([V(50 * math.sin(t), 0, 5 + 51 * math.cos(t)) for t in giro(72)]), 7.5, 18)
    return scolpisci(p, MAR, 8.0, 90000, 1.0, 1.0)


def O_Anima():
    """Il battaglio: un'anima accesa, senza forma: un cuore bianco, lingue d'oro che si attorcigliano, veli sottili. Origine nel perno del giogo."""
    p = Pezzo(); C = V(0, 0, -352); g = np.random.default_rng(9); f = lambda d: 1 + .10 * math.sin(d[2] * 7 + math.atan2(d[1], d[0]) * 3) + .05 * math.sin(d[0] * 11 + d[2] * 4)
    ball(p, ANIMA, C, (30, 30, 42), seg=48, ring=34, disp=f); loft(p, ANIMA2, spline([C + V(0, 0, 30), C + V(7, 5, 120), C + V(-3, 3, 190), V(0, 0, -108)], 40), np.interp(np.linspace(0, 1, 40), [0, .25, 1], [22, 8, 2.5]), (1, 0, 0), 18, disp=lambda t, th: 1 + .18 * np.sin(th * 3 + t * 20))
    for k in range(26):   # le lingue: nascono dal cuore, girano attorno, si assottigliano; fuori sono d'oro, dentro quasi bianche
        a = 2 * PI * k / 26 + g.uniform(-.1, .1); u = (k * 7 % 26) / 25; r = 20 + 30 * u; L = g.uniform(120, 215) * (1 - .35 * u); gi = g.uniform(1.4, 2.8); t = np.linspace(0, 1, 34); q = np.array([C + P2(a + gi * x, r * (.55 + 1.05 * math.sin(PI * min(1, x * 1.25 + .12)) ** .8 * (1 - .55 * x)), 44 - 60 * u - L * x) for x in t]); w = (13 - 6 * u) * np.interp(t, [0, .18, .5, 1], [.35, 1, .62, .03]); loft(p, (ANIMA2, ANIMA3, ANIMA4)[min(2, int(u * 3))], q, np.stack([w, w * .42], 1), (0, 0, 1), 14, disp=lambda t, th, k=k: 1 + .12 * np.sin(th * 2 + t * 26 + k))
    for k in range(5): a = 2 * PI * k / 5; tube(p, ORO, [C + P2(a + t * 5.4, 54 + 9 * math.sin(t * PI), 40 - 118 * t) for t in np.linspace(0, 1, 16)], 1.5, .4, seg=8, n=60)   # i fili d'oro che la legano
    for k in range(40): x = C + V(*(np.clip(g.normal(size=3), -1.6, 1.6) * V(30, 30, 62) + V(0, 0, -50))); ball(p, ANIMA3, x, tuple(V(1, 1, 1.5) * g.uniform(1.0, 2.8)), seg=8, ring=6)
    return p


def O_Aureola(r, occhi, raggi):
    """Un cerchio inciso con gli occhi: gira sull'asse Z. Origine nel centro."""
    p = O_anello(r, occhi)
    for i in range(raggi): a = 2 * PI * (i + .5) / raggi; d = P2(a, 1, 0); loft(p, ORO, [d * (r + 4), d * (r + (24 if i % 2 else 38))], [(2.6, 2.0), (.4, .4)], (0, 0, 1), 8)
    return p


# ================================================================================================ FNORD: L'ALVEARE
def zampa(k): a = math.radians(72 * k + 36); return spline([P2(a, 62, 905), P2(a, 190, 1050), P2(a, 352, 960), P2(a, 418, 640), P2(a, 402, 300), P2(a, 424, 96), P2(a, 436, -30)], 90), a


def V_Base():
    p = Pezzo(); g = np.random.default_rng(5)
    # la carne del suolo: un tumulo con le pieghe, le radici, le pozze di resina
    n, m = 220, 60; A, U = np.meshgrid(np.linspace(0, 2 * PI, n + 1), np.linspace(0, 1, m), indexing='ij'); r = 446 * (1 - U) + 70 * U; z = -70 + 200 * np.sin(np.clip(U * 1.15, 0, 1) * PI / 2) ** 1.4 + 90 * sm(.72, 1, U); H = 9 * np.abs(np.sin(A * 9 + 2.2 * np.sin(U * 5 + A * 2))) ** .7 * (1 - U * .5) + 7 * rum(np.stack([r * np.cos(A), r * np.sin(A), z], -1), .02, 3); H[-1] = H[0]
    P = np.stack([(r + H * .4) * np.cos(A), (r + H * .4) * np.sin(A), z + H], -1); pelle(p, CARNE, P, unit(V(0, 0, 1)), .6 + .05 * H, spess=40)
    tornio(p, CARNE, [(.1, FOND), (430, FOND), (444, -60), (436, -40), (.1, -40)], seg=80, smusso=6)
    for k in range(15):
        a = 2 * PI * k / 15 + g.uniform(-.1, .1); w = g.uniform(-.3, .3); L = g.uniform(430, 470); q = spline([P2(a, 96, 210), P2(a + w * .3, 210, 150), P2(a + w, 340, 78), P2(a + w * 1.7, L, -14)], 34); loft(p, (CARNE, GOLA, PALLIDA)[k % 3], q, np.interp(np.linspace(0, 1, 34), [0, .5, .85, 1], [34, 26, 15, 5]) * g.uniform(.7, 1.1), (0, 0, 1), 20, disp=lambda t, th, k=k: 1 + .10 * np.sin(t * 44 + th * 2 + k) + .06 * np.cos(th * 5))
    for k in range(16):   # le bolle d'acido e le uova di resina a terra
        a, r0 = g.uniform(0, 2 * PI), g.uniform(250, 420); s = g.uniform(13, 27); o = P2(a, r0, -70 + 200 * math.sin(min(1, (446 - r0) / 376 * 1.15) * PI / 2) ** 1.4 + 8); ball(p, ACID if k % 3 else ACI, o, (s, s, s * .72), seg=26, ring=18); ring_tube(p, GOLA, np.array([o + P2(t, s * .98, 0) for t in giro(28)]), s * .20, 9)
    for k in range(5):   # le zampe: segmenti accavallati, giunti, spine, setole, l'artiglio piantato
        Q, a = zampa(k); T_ = V(-math.sin(a), math.cos(a), 0); seg = ((0, 16, 30, 25), (14, 34, 36, 27), (32, 56, 39, 25), (54, 76, 33, 21), (74, 90, 26, 3))
        for j, (i0, i1, r0, r1) in enumerate(seg):
            q = Q[i0:i1]; t = np.linspace(0, 1, len(q)); loft(p, CHITV, q, np.stack([np.interp(t, [0, .12, .45, 1], [r0 * .62, r0, (r0 + r1) / 2 * 1.02, r1]), np.interp(t, [0, .12, .45, 1], [r0 * .55, r0 * .86, (r0 + r1) / 2 * .84, r1 * .9])], 1), tuple(T_), 34, exp=2.3, disp=lambda t, th: 1 + .14 * np.exp(-(((th - PI * 1.5) + PI) % (2 * PI) - PI) ** 2 / .10) + .03 * np.sin(t * 40))
            if j: ball(p, GOLA, Q[i0 + 1], r0 * .80, seg=28, ring=18); ring_tube(p, CHIT2, np.array([Q[i0 + 2] + verso(Q[i0 + 3] - Q[i0 + 1]) @ V(r0 * .84 * math.cos(t), r0 * .84 * math.sin(t), 0) for t in giro(36)]), r0 * .15, 9)
        for i in range(10, 84, 4):
            d = unit(np.cross(T_, Q[i + 1] - Q[i - 1])); d = d if d @ (Q[i] - V(0, 0, 500)) > 0 else -d; L = g.uniform(34, 62) if i % 3 else 84; o = Q[i] + d * 24; loft(p, OSSO if i % 3 == 0 else CHIT2, [o, o + d * L * .55 + V(0, 0, -5), o + d * L + V(0, 0, -20)], [9, 5.5, .7], tuple(T_), 14)
            for s in SY: [loft(p, CHIT2, [Q[i] + T_ * s * 20 + d * u, Q[i] + T_ * s * (42 + 9 * g.random()) + d * (u + 6) + V(0, 0, -8)], [1.8, .3], (0, 0, 1), 6) for u in (-8, 6)]
        for j in range(8):   # i tendini molli che tengono il favo
            A0 = Q[8 + j * 4]; e = a + (j - 3.5) * .10; B0 = P2(e, 118 + 15 * j, 900 - 34 * j); M0 = (A0 + B0) / 2 + V(0, 0, -40 - 10 * j); TT = spline([A0, M0, B0], 34); M0 = TT[17]; loft(p, CARNE if j % 3 else GOLA, TT, 5 + 9 * np.abs(np.linspace(-1, 1, 34)) ** 3, (0, 0, 1), 12)
            if j % 2: loft(p, ACID, spline([M0 + V(0, 0, 2), M0 + V(2, 1, -34), M0 + V(0, 2, -56 - 9 * j)], 14), np.interp(np.linspace(0, 1, 14), [0, .55, .85, 1], [6, 1.8, 5, 1]), (1, 0, 0), 10)   # la bava
    return scolpisci(p, VIV, 14.0, 160000, 1.3, .55)


def V_Favo():
    """Il favo vivo. Origine a 560 cm: li' respira (si gonfia)."""
    p = Pezzo(); g = np.random.default_rng(3); z0 = 560.0; S0 = 110
    q = spline([V(0, 0, 150), V(16, -10, 240), V(-22, 12, 420), V(18, 20, 600), V(-10, 0, 770), V(22, -10, 890), V(6, 4, 968)], S0) - V(0, 0, z0); ss = np.linspace(0, 1, S0); rr = np.interp(ss, [0, .08, .22, .42, .60, .76, .88, .96, 1], [92, 74, 150, 206, 214, 160, 104, 66, 30])
    onda = lambda s, a: 1 + .055 * np.sin(s * 44 + np.sin(a * 3) * 1.4) + .06 * np.sin(a * 5 + s * 9) + .03 * np.sin(a * 2 - s * 21)
    loft(p, CERAV, q, rr, (1, 0, 0), 150, disp=lambda t, th: onda(t, th)); lungo = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    b = p.bvh(); BOC = (.50, 0.0); cb = np.array([np.interp(BOC[0], ss, q[:, i]) for i in range(3)]); h0 = V(*b.ray_cast(Vector(cb + V(600, 0, 0)), Vector((-1, 0, 0)), 700)[0]); A_ = p.v[0]; dv = np.where(A_[:, 0] > cb[0], 70 * np.exp(-(((A_[:, 1] - h0[1]) / 66) ** 2 + ((A_[:, 2] - h0[2]) / 92) ** 2) ** 2), 0); A_[:, 0] -= dv
    # la stessa superficie, letta dal modello: (s, angolo) -> punto
    b = p.bvh()
    def sup(s, a): c = np.array([np.interp(s, ss, q[:, i]) for i in range(3)]); d = P2(a, 1, 0); h = b.ray_cast(Vector(c + d * 600), Vector(-d), 700); return V(*h[0]) if h[0] is not None else c + d * np.interp(s, ss, rr)
    def norma(s, a): return unit(np.cross(sup(s, a + .05) - sup(s, a - .05), sup(s + .014, a) - sup(s - .014, a)))
    esa = lambda t: 1 / max(math.cos(((t + PI / 6) % (PI / 3)) - PI / 6), .87) ** .9 * .95
    passo = 50.0; nc = 0
    for riga in range(22):
        s = np.interp(96 + riga * passo * .80, lungo, ss)
        if s > .95: break
        r = np.interp(s, ss, rr); n = max(5, int(2 * PI * r / passo))
        for k in range(n):
            a = 2 * PI * (k + .5 * (riga % 2)) / n; da = (a + PI) % (2 * PI) - PI
            if (da * r / 104) ** 2 + ((s - BOC[0]) * lungo[-1] / 132) ** 2 < 1 or g.random() < .05: continue   # davanti c'e' la bocca
            o = sup(s, a); N = norma(s, a); N = N if N @ P2(a, 1, 0) > 0 else -N; w = passo * .50 * g.uniform(.90, 1.05); al = g.uniform(9, 24); ZZ = verso(N) @ Rz(g.uniform(-9, 9)); m = CERAV if g.random() < .55 else (CARNE if g.random() < .6 else PALLIDA); nc += 1
            tornio(p, m, [(.1, -14), (w * 1.08, -14), (w * 1.02, al * .55), (w * .95, al * .9), (w * .86, al), (w * .76, al * .80), (w * .68, -4), (.1, -5)], o, 30, ZZ, 2.2, onda=esa); c = g.random()
            if c < .52: ball(p, ACI if g.random() < .6 else ACID, o - N * 2, (w * .78, w * .78, w * .34), ZZ, seg=22, ring=12)
            elif c < .68:   # una larva arrotolata
                L = [o + ZZ @ V(w * .40 * math.cos(t), w * .40 * math.sin(t), 2 + t * 1.6) for t in np.linspace(0, 5.0, 22)]; tornio(p, BUIO, [(.1, -3), (w * .74, -3), (.1, -2)], o, 18, ZZ); loft(p, LARVA, L, np.interp(np.linspace(0, 1, 22), [0, .2, .8, 1], [.16, .27, .25, .13]) * w, tuple(N), 14, disp=lambda t, th: 1 + .13 * np.sin(t * 60)); ball(p, NERO, L[0] + N * w * .1, w * .09, seg=8, ring=6)
            elif c < .82:   # gli occhi del nucleo di prima
                ball(p, LARVA, o + N * 1, (w * .70, w * .70, w * .50), ZZ, seg=26, ring=18); ball(p, ACI, o + N * w * .26, (w * .42, w * .42, w * .33), ZZ, seg=22, ring=14); ball(p, NERO, o + N * w * .50, (w * .10, w * .30, w * .14), ZZ, seg=14, ring=10)
            else: tornio(p, BUIO, [(.1, -4), (w * .78, -4), (.1, -2)], o, 18, ZZ)
    print("CELLE", nc)
    # (la fossa della bocca e' scavata prima: vedi sopra)
    # la bocca da cui escono gli sciami: labbra, tre giri di denti, la gola accesa
    o = h0; N = V(1, 0, 0); M = np.stack([N, V(0, 1, 0), V(0, 0, 1)], 1); el = lambda t, k, x: o + V(x, 74 * k * math.cos(t), 100 * k * math.sin(t))
    ball(p, ACI, o + V(-44, 0, 0), (24, 62, 88), seg=48, ring=32, disp=lambda d: 1 + .07 * math.sin(d[1] * 9 + d[2] * 5) + .05 * math.sin(d[2] * 13)); ring_tube(p, CARNE, np.array([el(t, .62 + .03 * math.sin(7 * t), -26) for t in giro(80)]), 15, 14); ring_tube(p, GOLA, np.array([el(t, .84, 2) for t in giro(90)]), 21, 18); ring_tube(p, CARNE, np.array([el(t, 1.08 + .03 * math.sin(9 * t), 10) for t in giro(120)]), 22, 20); ring_tube(p, CERAV, np.array([el(t, 1.36 + .03 * math.sin(7 * t), -2) for t in giro(120)]), 19, 18)
    for giro_, (n_, k0, L, x0) in enumerate(((26, .96, 58, 24), (22, .84, 44, 10), (18, .74, 30, -4))):
        for k in range(n_): t = 2 * PI * (k + .5 * (giro_ % 2)) / n_; c = el(t, k0, x0); u = -unit(V(0, 74 * math.cos(t), 100 * math.sin(t))); l = L * g.uniform(.7, 1.05); loft(p, OSSO, spline([c - u * 9, c + u * l * .45 + V(14, 0, 0), c + u * l + V(8 - 12 * giro_, 0, 0)], 12), np.interp(np.linspace(0, 1, 12), [0, .3, 1], [6.5, 5.5, .5]), (1, 0, 0), 12)
    for k in range(9): t = g.uniform(0, 2 * PI); c = el(t, .62, -2); tube(p, GOLA, [el(t, .9, 6), c + V(6, 0, -8), el(t + g.uniform(2.4, 3.8), .88, 6)], 2.6, 1.6, seg=8, n=26)
    # le cortine di cera che colano e le spine in cima
    for k in range(26):
        a = g.uniform(.5, 2 * PI - .5); s = g.uniform(.20, .85); c = sup(s, a); N = P2(a, 1, 0); L = g.uniform(40, 120); loft(p, CERAV if k % 3 else ACID, spline([c - N * 6, c + N * 20 + V(0, 0, -10), c + N * 24 + V(0, 0, -L * .6), c + N * 18 + V(0, 0, -L)], 18), np.stack([np.interp(np.linspace(0, 1, 18), [0, .4, .85, 1], [16, 9, 6, 1.5]), np.interp(np.linspace(0, 1, 18), [0, .4, .85, 1], [9, 5, 5, 1.5])], 1), (-math.sin(a), math.cos(a), 0), 12)
    for k in range(11): a = 2 * PI * k / 11; c = P2(a, 40, 372); loft(p, OSSO if k % 2 else CHITV, spline([c, c + P2(a, 22, 54), c + P2(a, 12, 104 + 22 * (k % 3))], 16), np.interp(np.linspace(0, 1, 16), [0, .4, 1], [13, 9, .7]), (-math.sin(a), math.cos(a), 0), 14)
    return scolpisci(p, VIV, 9.0, 190000, 1.0, .8)


def V_Insetto():
    """Una locusta da guerra: quella degli sciami (nel gioco si muove col materiale). Lunga 40 cm, X avanti. Le ali: due per parte. Meno di 300 triangoli: sono piu' di mille."""
    p = Pezzo(); q = spline([V(-26, 0, 1), V(-14, 0, 0), V(0, 0, 2), V(9, 0, 3)], 7); loft(p, CHITV, q, [.7, 3.0, 3.8, 3.5, 4.0, 4.7, 2.8], (0, 0, 1), 6); ball(p, CARNE, (12.5, 0, 2.4), (4.0, 3.6, 3.4), seg=6, ring=4)
    for s in SY:
        ball(p, ACI, (14.2, s * 2.5, 3.6), (1.7, 1.5, 1.9), seg=5, ring=3); loft(p, OSSO, [V(14.5, s * 1.4, .6), V(18.5, s * 2.0, -1.2), V(19.5, s * .3, -2)], [1.0, .7, .2], (0, 0, 1), 3); loft(p, CHIT2, [V(14, s * 1.2, 5), V(25, s * 6, 9)], [.5, .15], (0, 0, 1), 3)
        for x, y, z in ((6, 9, -7), (1, 11, -8), (-5, 13, -4)): loft(p, CHIT2, [V(x, s * 2.5, 0), V(x - 1, s * y * .7, 3 if x < 0 else 0), V(x - 6 if x < 0 else x, s * y, z)], [.9, .65, .2], (0, 0, 1), 3)
    return p


ALA_ = Mat((0.24, 0.27, 0.16), 0.2, 0.0, glow=0.05, var=0.3)
PEZZI = {"R": {"Torre": R_Torre, "Occhio": R_Occhio, "Testa": R_Testa, "Saette1": lambda: saette(1), "Saette2": lambda: saette(2), "Saette3": lambda: saette(3)},
         "O": {"Base": O_Base, "Campana": O_Campana, "Anima": O_Anima, "Cerchio": lambda: O_Aureola(208, 10, 20), "Aureola": lambda: O_Aureola(150, 8, 32)}, "V": {"Base": V_Base, "Favo": V_Favo}}
SNODI = {"Occhio": SF, "Testa": V(0, 0, TORO[1]), "Campana": GIOGO, "Anima": GIOGO, "Cerchio": V(0, 0, 676), "Aureola": V(0, 0, 1040), "Favo": V(0, 0, 560)}


def leggero(o, tri):
    """Non piu' di tri triangoli: toglie quelli che non cambiano la forma."""
    n = sum(len(f.vertices) - 2 for f in o.data.polygons)
    if n > tri: bpy.context.view_layer.objects.active = o; m = o.modifiers.new("dec", 'DECIMATE'); m.ratio = tri / n; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.modifier_apply(modifier="dec")
    print("LEGGERO", o.name, n, "->", sum(len(f.vertices) - 2 for f in o.data.polygons), flush=True); return o


def main():
    if 'prova' in sys.argv: globals()['scolpisci'] = lambda p, *a, **k: p
    a = sys.argv[sys.argv.index("--") + 1:]; modo, chi, out = a[:3]; solo = a[3].split(",") if len(a) > 3 else None; os.makedirs(out, exist_ok=True); clear(); Q = {n: f() for n, f in PEZZI[chi].items() if (not solo or n in solo) and not (modo != "fbx" and n in ("Saette2", "Saette3"))}
    for n, q in Q.items(): print("PEZZO", chi, n, "punti", q.n, "triangoli", sum(len(f) - 2 for f in q.f), flush=True)
    if modo == "fbx": export_fbx([leggero(to_object(finish(q, ao_rays=20, ao_dist=70), "SM_GEN_%s_%s" % (chi, n)), 300000 if n in ("Base", "Torre", "Favo") else 110000) for n, q in Q.items()], out); return
    if modo == "prova":   # nessun pezzo mobile tocca gli altri, in tutto il suo giro
        MV = {"Occhio": [Rz(y) @ Ry(e) for y in (-28, 0, 28) for e in (-18, 0, 18)], "Testa": [Rz(g) for g in (0, 7, 13)], "Campana": [Rx(g) for g in (-7, 0, 7)], "Anima": [Rx(g * 1.35) for g in (-7, 0, 7)], "Cerchio": [Rz(g) @ Rx(3) for g in (0, 9, 18, 40)], "Aureola": [Rz(g) @ Rx(4) for g in (0, 11, 22)], "Favo": [E3, E3 * 1.025]}
        _al = {}
        def alb(n, R): k = (n, np.asarray(R).tobytes()); _al[k] = _al[k] if k in _al else alb0(n, R); return _al[k]
        def alb0(n, R): P = Q[n].pos() @ np.asarray(R).T + SNODI.get(n, V(0, 0, 0)); return BVHTree.FromPolygons([Vector(x) for x in P], Q[n].f)
        nomi = [n for n in Q if not n.startswith("Saette")]; male = 0
        for i, n in enumerate(nomi):
            for m in nomi[i + 1:]:
                if n == "Base" and m == "Favo" and chi == "V": continue   # (il favo e' attaccato alla carne e ai tendini: li' si fondono apposta)
                cop = [(A, B_) for A in MV.get(n, [E3]) for B_ in MV.get(m, [E3])] if (n, m) != ("Campana", "Anima") else list(zip(MV[n], MV[m]))
                L = max(((alb(n, A).overlap(alb(m, B_)), A) for A, B_ in cop), key=lambda x: len(x[0])); k = len(L[0]); male += k > 0; print("PROVA", chi, n, m, "facce che si toccano", k)
                if k: X = np.array([(Q[n].pos()[list(Q[n].f[f])] @ np.asarray(L[1]).T + SNODI.get(n, V(0, 0, 0))).mean(0) for f, _ in L[0]]); print("PROVA    dove: da", X.min(0).round(), "a", X.max(0).round())
        print("PROVA", chi, "coppie che si toccano:", male); return
    pz = [(q, E3, SNODI.get(n, V(0, 0, 0)), 1.0) for n, q in Q.items()]
    foto_di(pz, os.path.join(out, "GEN_%s.png" % chi), (0, 0, 530), 2350, yaw=26, pitch=9, size=(1150, 1350), ao=6)
    for nome, look, dist, yaw, pitch in {"R": (("occhio", (0, 0, 640), 900, 18, 4), ("base", (300, 60, 120), 620, 30, 18)), "O": (("campana", (0, 0, 640), 950, 16, 2), ("base", (300, 60, 150), 700, 34, 16)), "V": (("bocca", (0, 0, 590), 950, 14, 3), ("base", (330, 60, 160), 760, 34, 14))}[chi]: photo(os.path.join(out, "GEN_%s_%s.png" % (chi, nome)), look, dist, yaw=yaw, pitch=pitch, size=(1300, 900), lens=40, sky=(.10, .11, .135), samples=24)


if __name__ == "__main__": main()

# EYE IN THE SKY - (Claude delle costruzioni) LA GRU-RAGNO dei costruttori Seguaci (scelta A di Simo, 28 dicembre 2026).
# A pezzi, ognuno con l'origine nel suo snodo: li monta e li fa camminare il cantiere. Misure in cm, X avanti.
#   Corpo (origine sotto la pancia: le anche a +-95, +-75, 0);  Femore lungo X 194;  Tibia lungo X 392;  Piede;
#   Torre (gira su Z, a 20, 0, 95);  Braccio (si alza, a 130, 0, 440 della Torre, lungo X 372);  Gancio;  Pannello.
#   blender -b --factory-startup --python Tools/gru_blender.py -- <foto|fbx|prova> <cartella>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from torrette_blender import *
ANCHE = [(sx * 95, s * 75) for sx in SY for s in SY]
L1, L2 = 194.0, 392.0


def traliccio(p, a, b, wa, wb, n, su=(0, 1, 0)):
    """Quattro correnti a L, diagonali e traversi con le piastre ai nodi e i bulloni."""
    a, b = V(*a), V(*b); d = unit(b - a); u = unit(V(*su) - d * np.dot(su, d)); v = np.cross(d, u); ang = ((1, 1), (1, -1), (-1, -1), (-1, 1)); q = lambda t, k: a + (b - a) * t + (u * ang[k][0] + v * ang[k][1]) * (wa + (wb - wa) * t)
    w = max(wa, wb)
    for k in range(4):
        loft(p, FERRO, [q(t, k) for t in np.linspace(0, 1, n + 1)], [w * .17] * (n + 1), tuple(u), 12, 6.0)
        for i in range(n):
            k2 = (k + 1) % 4; t0, t1 = i / n, (i + 1) / n; x, y = (k, k2) if i % 2 else (k2, k); cyl(p, RUGG, q(t0, x), q(t1, y), w * .085, seg=10); cyl(p, FERRO, q(t0, k), q(t0, k2), w * .085, seg=10)
            m = np.stack([unit(q(t0, k) + q(t0, k2) - 2 * (a + (b - a) * t0)), unit(q(t0, k2) - q(t0, k)), d], 1); cuscino(p, GHISA, q(t0, k) + (q(t0, k2) - q(t0, k)) * .12 + m[:, 0] * w * .12, (w * .10, w * .42, w * .5), R=m, exp=9, n=4); ball(p, FERRO, q(t0, k) + (q(t0, k2) - q(t0, k)) * .16 + m[:, 0] * w * .19, w * .05, seg=8, ring=5)
        cyl(p, FERRO, q(1, k), q(1, (k + 1) % 4), w * .1, seg=10)


def anelli_catena(p, a, b, r=5):
    """Maglie vere, una di piatto e una di taglio."""
    a, b = V(*a), V(*b); L = np.linalg.norm(b - a); d = (b - a) / L; x = unit(np.cross(d, V(.2, 1, .1))); y = np.cross(d, x); n = max(2, int(L / (r * 2.5)))
    for i in range(n):
        c = a + (b - a) * (i + .5) / n; s = x if i % 2 else y; ring_tube(p, GHISA, np.array([c + d * (r * 1.0 * np.sign(math.sin(t)) + r * .85 * math.sin(t)) + s * r * .85 * math.cos(t) for t in np.arange(14) * PI / 7 + .1]), r * .34, 6)


def snodo(p, c, r, l):
    """Un perno lungo Y con le borchie imbullonate."""
    tornio(p, GHISA, [(1, -l), (r, -l), (r, l), (1, l)], c, 36, AYY, 2)
    for s in SY: R = AYY if s > 0 else Rx(90); tornio(p, FERRO, [(1, l), (r * .86, l), (r * .86, l + 5), (r * .5, l + 9), (1, l + 9)], c, 32, R); bulloni(p, V(*c) + V(0, s * (l + 5), 0), r * .68, 8, R, 3, 2.4); tornio(p, OTT, [(1, l + 8), (r * .34, l + 8), (r * .34, l + 13), (1, l + 14)], c, 20, R)


def Corpo():
    p = Pezzo(); sez = [(-168, 60, 26), (-150, 92, 42), (-60, 106, 50), (60, 106, 50), (138, 86, 42), (160, 58, 28)]
    loft(p, GHISA, spline([(x, 0, 0) for x, *_ in sez], 26), np.stack([np.interp(np.linspace(0, 5, 26), range(6), [q[k] for q in sez]) for k in (1, 2)], 1), (0, 1, 0), 56, 6.0)
    for x, w, h in ((-108, 101, 47), (-36, 109, 52), (36, 109, 52), (106, 97, 47)):   # le centine
        loft(p, FERRO, [(x - 6, 0, 0), (x + 6, 0, 0)], [(w + 3, h + 3)] * 2, (0, 1, 0), 56, 6.0)
        for s in SY: rivetti(p, [(x, s * (w + 3.5), z) for z in (-24, -8, 8, 24)], 4, 2.8); rivetti(p, [(x, s * y, h + 3.5) for y in (25, 50, 75)], 3, 2.8)
    for s in SY:
        for x, l in ((-72, 56), (0, 56), (71, 54)): lastra(p, RUGG, (x, s * 107, 0), (7, l, 52), R=Rz(90 * s)); [cuscino(p, NERO, (x + (k - 1) * 13, s * 112, 0), (6, 2.5, 30), exp=8) for k in range(3)] if x == 0 else None
        tubo(p, [(-140, s * 72, -30), (-90, s * 110, -42), (90, s * 108, -42), (132, s * 74, -28)], 6, OTT)
        cuscino(p, FERRO, (0, s * 60, 54), (230, 26, 10), exp=9)   # la passerella
        for x in np.arange(-105, 110, 14.0): cuscino(p, GHISA, (x, s * 60, 59.5), (4, 22, 2.5), exp=8, n=3)
        for x in (-105, -35, 35, 105): cyl(p, FERRO, (x, s * 78, 52), (x, s * 80, 92), 2.6, seg=10)
        for z in (74, 92): tube(p, FERRO, [(-107, s * 79, z), (107, s * 79, z)], 2.2, seg=8, n=8)
    for sx, s in ANCHE: tornio(p, FERRO, [(1, -44), (34, -44), (38, -36), (38, 36), (34, 44), (1, 44)], (sx, s, 0), 36); bulloni(p, (sx, s, 44), 27, 8, None, 4)
    O = V(158, 0, 4)   # il muso: l'occhio grande e i due piccoli
    tornio(p, OTT, [(1, -16), (46, -16), (48, 2), (48, 14), (42, 20), (36, 20), (34, 8), (1, 8)], O, 56, AX); bulloni(p, O + V(14, 0, 0), 45, 14, AX, 2.8, 2)
    for i in range(12): R = Rx(i * 30); loft(p, FERRO, [O + R @ V(13, 0, 33), O + R @ V(12, 6, 24), O + R @ V(10, 10, 16)], [(1.6, 10), (1.6, 8), (1.2, 2)], (1, 0, 0), 10)
    ball(p, IRIDE, O + V(0, 0, 0), (13, 28, 28), seg=36, ring=20); ball(p, OCCHIO, O + V(7, 0, 0), (11, 14, 14), seg=28, ring=16)
    for s in SY: q = V(142, s * 62, 14); tornio(p, OTT, [(1, -14), (18, -14), (19, 8), (15, 12), (13, 4), (1, 4)], q, 32, AX); ball(p, OCCHIO, q + V(4, 0, 0), (6, 11, 11), seg=20, ring=12); q = V(150, s * 48, -26); tornio(p, FERRO, [(1, -10), (11, -10), (12, 7), (9, 7), (8, 3), (1, 3)], q, 24, AX); ball(p, BRACE, q + V(3, 0, 0), (2, 7, 7), seg=16, ring=8)
    # la caldaia sulla groppa, coi camini
    c = V(-118, 0, 44); tornio(p, RUGG, [(1, 0), (56, 0), (62, 8), (62, 74), (52, 90), (30, 99), (1, 101)], c, 56)
    for z in (12, 42, 70): tornio(p, FERRO, [(60, z - 4), (66, z - 4), (66, z + 4), (60, z + 4)], c, 56); [ball(p, FERRO, c + V(66.5 * math.cos(a), 66.5 * math.sin(a), z), 2.4, seg=8, ring=5) for a in np.arange(26) * PI / 13]
    tornio(p, FERRO, [(1, 98), (16, 98), (16, 106), (8, 110), (1, 110)], c, 28)
    for s, h, r in ((-1, 185, 16), (1, 140, 13)):
        a = c + V(-14, s * 34, 80); cyl(p, GHISA, a, a + V(0, 0, h), r, seg=28)
        for t in (.15, .42, .69): tornio(p, FERRO, [(r - 1, h * t), (r + 3, h * t), (r + 3, h * t + 6), (r - 1, h * t + 6)], a, 28)
        b = a + V(0, 0, h); tornio(p, RUGG, [(r - 3, -8), (r + 6, -8), (r + 6, 8), (r - 2, 8)], b, 28); tornio(p, NERO, [(.5, 4), (r - 1, 4), (r - 1, 6), (.5, 6)], b, 20)
        [cyl(p, FERRO, b + V((r + 2) * math.cos(q), (r + 2) * math.sin(q), 6), b + V((r + 2) * math.cos(q), (r + 2) * math.sin(q), 22), 1.8, seg=6) for q in np.arange(4) * PI / 2 + .4]; tornio(p, GHISA, [(.5, 32), (r + 9, 21), (r + 9, 24), (.5, 36)], b, 28)
        tubo(p, [c + V(40, s * 44, 60), (-54, s * 58, 88), (-46, s * 66, 62)], 6)
    tornio(p, OTT, [(1, 46), (82, 46), (82, 62), (70, 70), (1, 70)], (20, 0, 0), 64); n = 40; tornio(p, FERRO, [(70, 68), (84, 68), (84, 86), (70, 86)], (20, 0, 0), n * 4, onda=lambda t: 1 + .04 * (1 if math.cos(t * n) > 0 else -1), smusso=.6); tornio(p, GHISA, [(1, 68), (72, 68), (72, 92), (1, 92)], (20, 0, 0), 56)
    return p


def Femore():
    p = Pezzo(); snodo(p, (0, 0, 0), 30, 24)
    for s in SY: loft(p, FERRO, spline([(0, s * 17, 0), (50, s * 18, 4), (140, s * 17, 4), (L1, s * 17, 0)], 16), np.stack([np.interp(np.linspace(0, 1, 16), [0, .3, .8, 1], [27, 24, 20, 25]), np.full(16, 6)], 1), (0, 0, 1), 24, 6.0); lastra(p, RUGG, (98, s * 26, 3), (6, 74, 26), R=Rz(90 * s))
    for x in (52, 98, 142): cuscino(p, GHISA, (x, 0, 2), (12, 30, 30), exp=8)
    pistone(p, (30, 0, 30), (L1 - 34, 0, 25), 9); flessibile(p, [(20, 10, 34), (70, 16, 44), (140, 12, 38), (L1 - 16, 10, 28)], 3.4); snodo(p, (L1, 0, 0), 28, 24); return p


def Tibia():
    p = Pezzo(); n = 26; t = np.linspace(0, 1, n)
    for s in SY: loft(p, FERRO, [(0, s * 33, 0), (24, s * 33, 0), (62, s * 20, 0)], [(24, 6), (24, 6), (18, 7)], (0, 0, 1), 22, 6.0)   # la forcella che abbraccia il ginocchio
    loft(p, RUGG, spline([(48, 0, 0), (120, 0, 6), (230, 0, 5), (L2 - 24, 0, 0)], n), np.stack([np.interp(t, [0, .2, .6, 1], [22, 27, 20, 12]), np.interp(t, [0, .2, 1], [24, 23, 12])], 1), (0, 0, 1), 32, 5.0)
    for x, a, b in ((112, 31, 27), (176, 28, 24), (240, 24, 21), (304, 19, 18)): loft(p, FERRO, [(x - 6, 0, 5), (x + 6, 0, 5)], [(a, b)] * 2, (0, 0, 1), 32, 5.0); [ball(p, FERRO, (x, s * (b + .5), 5), 2.6, seg=8, ring=5) for s in SY]
    pistone(p, (74, 0, 32), (270, 0, 25), 9); cyl(p, FERRO, (L2 - 50, 0, 0), (L2, 0, 0), 9, seg=20); molla(p, (L2 - 26, 0, 0), (L2 - 6, 0, 0), 12, 4, 2.0); flessibile(p, [(60, 20, 10), (120, 28, 0), (230, 23, 0), (330, 15, 0)], 3.2); ball(p, GHISA, (L2, 0, 0), 15, seg=24, ring=16); return p


def Piede():
    p = Pezzo(); tornio(p, GHISA, [(1, -20), (44, -20), (46, -14), (40, -6), (22, -2), (19, 8), (12, 9), (1, 2)], (0, 0, 0), 48)
    for i in range(6): a = i * PI / 3; f = lambda r, z: V(r * math.cos(a), r * math.sin(a), z); loft(p, RUGG, [f(16, -4), f(36, -5), f(50, -11), f(56, -20)], [(10, 5), (11, 6), (9, 6), (5, 3)], (-math.sin(a), math.cos(a), 0), 16, 5.0); cyl(p, FERRO, f(33, -2), f(33, 4), 4.5, seg=6)
    return p


def Torre():
    """Il traliccio che gira, la cabina di comando, il verricello. Origine nella ralla."""
    p = Pezzo(); tornio(p, FERRO, [(1, 0), (66, 0), (66, 12), (54, 20), (1, 20)], seg=56); bulloni(p, (0, 0, 13), 58, 16, None, 4)
    traliccio(p, (0, 0, 16), (130, 0, 440), 30, 23, 7); snodo(p, (130, 0, 440), 34, 40)
    c = V(-44, 0, 58); cuscino(p, GHISA, c, (74, 84, 66), exp=9, n=10); tornio(p, FERRO, [(1, -42), (24, -42), (24, 42), (1, 42)], c + V(0, 0, 44), 36, AYY)
    for y in np.arange(-34, 38, 6.2): tornio(p, NERO, [(23, y - 2.4), (27, y - 2.4), (27, y + 2.4), (23, y + 2.4)], c + V(0, 0, 44), 36, AYY, 1)   # il cavo avvolto
    for s in SY: R = AYY if s > 0 else Rx(90); lastra(p, RUGG, c + V(0, s * 43, 0), (6, 52, 46), R=Rz(90 * s)); tornio(p, OTT, [(1, 42), (33, 42), (33, 48), (1, 50)], c + V(0, 0, 44), 36, R); bulloni(p, c + V(0, s * 48, 44), 24, 8, R, 3)
    for z in (-14, -2, 10): box(p, BRACE, c + V(-37, 0, z), (3, 46, 4))
    for y in np.arange(-18, 20, 9.0): cyl(p, GHISA, c + V(-39.5, y, -20), c + V(-39.5, y, 18), 1.8, seg=8)
    pistone(p, (34, 0, 30), (112, 0, 320), 13); tubo(p, [(-10, 30, 60), (30, 36, 110), (72, 34, 230), (112, 30, 380)], 4.5); ball(p, OCCHIO, (130, 0, 482), 6, seg=16, ring=10); cyl(p, GHISA, (130, 0, 470), (130, 0, 480), 3, seg=10)
    return p


def Braccio():
    p = Pezzo(); traliccio(p, (24, 0, 0), (350, 0, 0), 20, 14, 8)
    for s in SY: loft(p, FERRO, [(-4, s * 47, 0), (18, s * 47, 0), (46, s * 22, 0)], [(20, 5), (20, 5), (15, 5)], (0, 0, 1), 18, 6.0); lastra(p, GHISA, (-34, s * 47, -2), (6, 60, 30), R=Rz(90 * s))
    cuscino(p, GHISA, (-78, 0, -4), (56, 104, 62), exp=9, n=10)   # il contrappeso
    for k in range(3): lastra(p, RUGG, (-107, (k - 1) * 33, -4), (6, 28, 50), R=Rz(180))
    tornio(p, FERRO, [(1, -20), (27, -20), (27, -12), (21, -9), (21, 9), (27, 12), (27, 20), (1, 20)], (372, 0, 0), 40, AYY)
    for s in SY: loft(p, GHISA, [(338, s * 24, 0), (372, s * 24, 0), (392, s * 24, 0)], [(17, 4), (19, 4), (10, 4)], (0, 0, 1), 18, 5.0); tornio(p, OTT, [(1, 27), (10, 27), (10, 32), (1, 33)], (372, 0, 0), 20, AYY if s > 0 else Rx(90))
    tube(p, NERO, [(-60, 0, 32), (120, 0, 27), (366, 0, 24)], 2.6, seg=8, n=20); [tornio(p, OTT, [(1, -8), (9, -8), (6, 0), (9, 8), (1, 8)], (x, 0, 22), 20, AYY) for x in (70, 180, 290)]
    q = V(330, 0, -24); tornio(p, FERRO, [(1, -9), (12, -9), (15, 7), (12, 9), (10, 5), (1, 5)], q, 28, Ry(125)); ball(p, BRACE, q + Ry(125) @ V(0, 0, 5), 8, seg=16, ring=10); return p


def Gancio():
    """Il bozzello col gancio. Origine dove arriva il cavo."""
    p = Pezzo(); cuscino(p, GHISA, (0, 0, -22), (40, 30, 44), exp=8, n=8)
    for s in SY: tornio(p, OTT, [(1, 13), (15, 13), (15, 18), (6, 20), (1, 20)], (0, 0, -20), 28, AYY if s > 0 else Rx(90)); lastra(p, RUGG, (s * 20, 0, -22), (4, 24, 32), R=Rz(0 if s > 0 else 180))
    cyl(p, FERRO, (0, 0, -42), (0, 0, -56), 9, seg=18); loft(p, FERRO, spline([(0, 0, -52), (2, 0, -66), (20, 0, -80), (16, 0, -104), (-6, 0, -110), (-22, 0, -96), (-20, 0, -84)], 34), np.interp(np.linspace(0, 1, 34), [0, .5, 1], [7, 9.5, 2]), (0, 1, 0), 18); return p


def Pannello():
    """Un pezzo di muro pronto da montare, con le due finestre: quello che la gru porta. Origine in alto al centro."""
    p = Pezzo(); cuscino(p, RUGG, (0, 0, -75), (20, 220, 150), exp=14, n=12)
    for y in (-104, 0, 104): cuscino(p, FERRO, (0, y, -75), (28, 12, 154), exp=12)
    for z in (-6, -144): cuscino(p, FERRO, (0, 0, z), (28, 222, 12), exp=12)
    for s in SY:
        for x in SY:
            for a, b, w, h in ((0, 37, 74, 7), (0, -37, 74, 7), (35, 0, 7, 80), (-35, 0, 7, 80)): cuscino(p, GHISA, (x * 11, s * 52 + a, -75 + b), (8, w, h), exp=9)
            box(p, BRACE, (x * 10, s * 52, -75), (3, 62, 66)); [cyl(p, FERRO, (x * 13, s * 52 + q, -110), (x * 13, s * 52 + q, -40), 2, seg=8) for q in (-16, 0, 16)]
        ring_tube(p, FERRO, np.array([(0, s * 90 + 12 * math.cos(t), 6 + 14 * math.sin(t)) for t in np.arange(20) * PI / 10]), 3.4, 10)
    for x in SY:
        for y in (-104, 104):
            for z in (-6, -40, -75, -110, -144): ball(p, OTT, (x * 14.5, y, z), 3.2, seg=8, ring=6)
    return p


def Cavo():
    """Un metro di fune doppia: quattro trefoli attorcigliati per parte. Origine sotto (al gancio), sale lungo Z; nel gioco si allunga."""
    p = Pezzo()
    for s in SY:
        for k in range(4): tube(p, FERRO if k % 2 else GHISA, [V(math.cos(a + k * PI / 2) * 1.7, s * 9 + math.sin(a + k * PI / 2) * 1.7, z) for z, a in zip(np.linspace(0, 100, 60), np.linspace(0, 8 * PI, 60))], 1.35, 1.35, seg=7, n=120)
    return p


def Brache():
    """Le due catene dal gancio agli anelli del pannello. Origine dove il gancio riceve il cavo."""
    p = Pezzo(); [anelli_catena(p, V(0, 0, -106), V(0, s * 90, -156), 4) for s in SY]; return p


def zampa(anca, verso, piede):
    """Due ossa: (R femore, R tibia, ginocchio). verso: angolo in pianta."""
    a = math.radians(verso); h = V(math.cos(a), math.sin(a), 0); d = V(*piede) - V(*anca); x = np.dot(d, h); z = d[2]; L = min(math.hypot(x, z), L1 + L2 - 1)
    g = math.atan2(z, x) + math.acos((L1 ** 2 + L * L - L2 ** 2) / (2 * L1 * L)); k = V(math.cos(g) * L1, math.sin(g) * L1); t = math.atan2(z - k[1], x - k[0]); R = Rz(verso); return R @ Ry(-math.degrees(g)), R @ Ry(-math.degrees(t)), V(*anca) + R @ V(k[0], 0, k[1])


def monta_gru(passo=0.0, gira=0.0, alza=-8.0):
    A = 300.0; I = np.eye(3); out = [("Corpo", Corpo, I, V(0, 0, A))]
    for i, (sx, s) in enumerate(ANCHE):
        v = math.degrees(math.atan2(s, sx * .95)); f = V(math.cos(math.radians(v)), math.sin(math.radians(v)), 0); su = math.sin(passo + (0 if i in (0, 3) else PI)); pi = V(sx, s, 0) + f * 282 + V(38 * math.cos(passo + (0 if i in (0, 3) else PI)), 0, 20 + 60 * max(0, su))
        # il piede si sposta in avanti: la zampa gira in pianta verso di lui
        d = pi - V(sx, s, A); v = math.degrees(math.atan2(d[1], d[0])); RF, RT, K = zampa((sx, s, A), v, pi); out += [("Femore", Femore, RF, V(sx, s, A)), ("Tibia", Tibia, RT, K), ("Piede", Piede, I, pi)]
    RT = Rz(gira); T = V(20, 0, A + 95); RB = RT @ Ry(-alza); B = T + RT @ V(130, 0, 440); P = B + RB @ V(398, 0, 0); return out + [("Torre", Torre, RT, T), ("Braccio", Braccio, RB, B), ("Gancio", Gancio, RT, P - V(0, 0, 190)), ("Pannello", Pannello, RT, P - V(0, 0, 356))]


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, out = a[0], a[1]; os.makedirs(out, exist_ok=True); clear(); fatti = {}
    for n, f, *_ in monta_gru():
        if n not in fatti: fatti[n] = f(); print("PEZZO", n, fatti[n].n, flush=True)
    if modo == "prova":
        ok = {("Corpo", "Femore"), ("Femore", "Tibia"), ("Tibia", "Piede"), ("Corpo", "Torre"), ("Torre", "Braccio"), ("Gancio", "Pannello")}; mali = {}
        for passo in np.arange(8) * PI / 4:
            for gira, alza in ((0, -8), (90, 10), (180, -8), (-70, 25)):
                L = [(n, BVHTree.FromPolygons([Vector(q) for q in fatti[n].pos() @ np.asarray(R).T + t], fatti[n].f)) for n, f, R, t in monta_gru(passo, gira, alza)]
                for i in range(len(L)):
                    for j in range(i + 1, len(L)):
                        if (L[i][0], L[j][0]) in ok: continue
                        k = len(L[i][1].overlap(L[j][1]))
                        if k: mali.setdefault((L[i][0], L[j][0]), []).append((round(passo, 1), gira, k))
        for k, v in mali.items(): print("COMPENETRA", k, v[:6], len(v))
        print("PROVA gru, coppie che si toccano:", len(mali)); return
    if modo == "fbx":
        obs = []
        fatti.update(Cavo=Cavo(), Brache=Brache())
        for n, q in fatti.items():
            if len(a) > 2 and n not in a[2:]: continue
            finish(q, ao_rays=26, ao_dist=30); obs.append(to_object(q, "SM_GRU_" + n))
        export_fbx(obs, out); return
    for q in fatti.values(): finish(q, ao_rays=10, ao_dist=30)
    for n, f, R, t in monta_gru(.9, -24, -8): o = to_object(Pezzo().join(fatti[n], R=R, t=t), n); o.data.materials.append(preview_material())
    RT = Rz(-24); P = V(20, 0, 395) + RT @ V(130, 0, 440) + RT @ Ry(8) @ V(398, 0, 0); q = Pezzo(); anelli_catena(q, P, P - V(0, 0, 188), 5); [anelli_catena(q, P - V(0, 0, 296), P - V(0, 0, 346) + RT @ V(0, s * 90, 0), 4) for s in SY]; o = to_object(finish(q, ao_rays=1), "Catene"); o.data.materials.append(preview_material())
    pav = Pezzo(); box(pav, Mat((.035, .036, .04), .5), (0, 0, -5), (6000, 6000, 10)); q = to_object(finish(pav, ao_rays=1), "Pav"); q.data.materials.append(preview_material())
    bpy.context.scene.eevee.use_ssr = True; bpy.context.scene.eevee.use_gtao = True
    photo(os.path.join(out, "gru.png"), (90, 0, 400), 2150, yaw=30, pitch=7, size=(1400, 1150), lens=55, sky=(.035, .04, .05), samples=48)


if __name__ == "__main__": main()

# EYE IN THE SKY - (Claude delle costruzioni) I MODELLI DELLE SALE DELLE FAZIONI (Terra/EyeFactionHalls.*): cuori e posti dove si nasce.
#   Fonderia dei Seguaci. Misure in cm, origine a terra in mezzo, il davanti (il becco) verso +X.
#   SM_CS_R_Crog_Vasca / _Fuso / _Piede / _Colata    il crogiolo: raggio 210, alto 500 (nel gioco si scala con la misura della caserma)
#   SM_CS_R_Stampo_Telaio / _Pressa / _Massa         lo stampo: 190 x 190 x 300; la pressa scende da sola, la massa e' il robot ancora rovente
# Uso: blender -b --factory-startup --python Tools/sale_fazioni_blender.py -- foto|fbx <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
from scolpito import scolpisci, rum, cresta

SY = (-1, 1)
FERRO = Mat((0.050, 0.048, 0.050), 0.45, 0.85, edge=(0.24, 0.23, 0.23), var=0.3)
GHISA = Mat((0.030, 0.029, 0.031), 0.62, 0.7, edge=(0.16, 0.15, 0.15), var=0.35)
RUGG = Mat((0.155, 0.062, 0.030), 0.78, 0.35, edge=(0.30, 0.17, 0.10), var=0.45)
OTT = Mat((0.24, 0.13, 0.05), 0.38, 0.9, edge=(0.50, 0.33, 0.16), var=0.3)
FUSO = Mat((0.80, 0.105, 0.012), 0.6, glow=0.09, var=0.0)
CROSTA = Mat((0.045, 0.016, 0.012), 0.9, glow=0.02, var=0.5)
BRACE = Mat((0.85, 0.09, 0.02), 0.6, glow=0.42, var=0.0)
OCCHIO = Mat((1.0, 0.04, 0.02), 0.3, glow=0.9)


def tornio(p, mat, prof, c=(0, 0, 0), seg=56, disp=None):
    """Un solido tornito: prof = [(raggio, z), ...] chiuso su se stesso."""
    n = len(prof); vs = []
    for i in range(seg):
        a = 2 * PI * i / seg
        for r, z in prof:
            k = disp(a, z) if disp else 0.0
            vs.append(V((r + k) * math.cos(a) + c[0], (r + k) * math.sin(a) + c[1], z + c[2]))
    F = [(i * n + k, i * n + (k + 1) % n, ((i + 1) % seg) * n + (k + 1) % n, ((i + 1) % seg) * n + k) for i in range(seg) for k in range(n)]
    return p.add(vs, F, mat)


TIPI = {id(GHISA): 'ferro', id(FERRO): 'ferro', id(RUGG): 'ferro'}
ALBERO = Mat((0.30, 0.29, 0.29), 0.2, 1.0, var=0.05)


def bullone(p, c, d, r):
    c, d = V(*c), unit(V(*d)); cyl(p, FERRO, c, c + d * r * .35, r * 1.5, seg=14); cyl(p, OTT, c + d * r * .3, c + d * r * 1.1, r, seg=6)


def rivetti(p, r, z, n, d=5.0, mat=OTT):
    for i in range(n):
        a = 2 * PI * (i + 0.5) / n
        ball(p, mat, (r * math.cos(a), r * math.sin(a), z), (d, d, d * 0.9), seg=8, ring=6)


def vasca():
    p = Pezzo(); z0 = 130
    amm = lambda a, z: 2.6 * math.sin(a * 3 + z * 0.02) + 1.6 * math.sin(a * 7 - z * 0.05)     # ammaccature
    fuori = [(0.5, 0), (92, 0), (124, 18), (150, 60), (172, 130), (186, 210), (195, 290), (201, 345)]
    dentro = [(178, 345), (172, 290), (163, 210), (150, 130), (126, 66), (0.5, 44)]
    tornio(p, GHISA, [(r, z + z0) for r, z in fuori + dentro], disp=lambda a, z: amm(a, z) if 0 < z - z0 < 340 else 0.0, seg=72)
    for z, r, w in ((66, 156, 20), (150, 178, 24), (246, 193, 24)):
        band_ring(p, FERRO, (0, 0, z + z0), r, w, 11, seg=72); rivetti(p, r + 10, z + z0, 24)
    band_ring(p, FERRO, (0, 0, 338 + z0), 196, 30, 16, seg=72); rivetti(p, 211, 338 + z0, 30, 5.5)
    for i in range(16):                                    # le costole fra una fascia e l'altra
        a = 2 * PI * i / 16; d = V(math.cos(a), math.sin(a), 0)
        if abs(d[1]) > 0.96:
            continue
        loft(p, RUGG, [d * 160 + V(0, 0, 80 + z0), d * 180 + V(0, 0, 150 + z0), d * 193 + V(0, 0, 240 + z0), d * 201 + V(0, 0, 326 + z0)], [(7, 11)] * 4, tuple(V(-d[1], d[0], 0)), 8, exp=4)
    for i in range(9):                                     # crepe calde dove la ghisa e' sottile
        a = 2 * PI * i / 9 + 0.3; pts = []
        for k in range(5):
            z = 78 + k * 15; r = np.interp(z, [60, 130], [150, 172]) + 2.0
            aa = a + 0.05 * math.sin(k * 2.3 + i); pts.append((r * math.cos(aa), r * math.sin(aa), z + z0))
        tube(p, BRACE, pts, 2.6, 0.9, seg=6, n=12)
    for s in SY:                                           # i becchi e gli orecchioni
        loft(p, GHISA, [V(s * 176, 0, 316 + z0), V(s * 214, 0, 338 + z0), V(s * 246, 0, 352 + z0)], [(46, 17), (35, 13), (25, 8)], (0, 1, 0), 18, exp=3)
        loft(p, FUSO, [V(s * 168, 0, 333 + z0), V(s * 214, 0, 350 + z0), V(s * 247, 0, 361 + z0)], [(26, 4), (20, 4), (14, 3)], (0, 1, 0), 12)
        cyl(p, FERRO, (0, s * 180, 215 + z0), (0, s * 236, 215 + z0), 30, 28, seg=24)
        cyl(p, OTT, (0, s * 204, 215 + z0), (0, s * 214, 215 + z0), 46, 46, seg=28)
        for i in range(8):
            a = 2 * PI * i / 8; ball(p, FERRO, (36 * math.cos(a), s * 216, 215 + z0 + 36 * math.sin(a)), 5, seg=8, ring=6)
        for q in (-1, 1): tube(p, OTT, [(q * 60, s * 176, 120 + z0), (q * 70, s * 188, 180 + z0), (q * 62, s * 200, 262 + z0), (q * 44, s * 206, 318 + z0)], 6, 6, seg=10, n=24)
    for i in range(14):                                    # le piastre rattoppate
        a = 2 * PI * (i + .5) / 14; z = (108, 198, 292)[i % 3]; r = float(np.interp(z, [60, 130, 210, 290], [152, 174, 188, 197]))
        if abs(math.sin(a)) > .93: continue
        d = V(math.cos(a), math.sin(a), 0); box(p, RUGG if i % 2 else FERRO, d * (r + 2) + V(0, 0, z + z0), (7, 40, 46), R=rot(0, math.degrees(a), 0), bev=.2); [ball(p, OTT, d * (r + 6) + V(-d[1], d[0], 0) * u * 14 + V(0, 0, z + z0 + v * 17), 2.6, seg=7, ring=5) for u in SY for v in SY]
    for i in range(20): a = 2 * PI * i / 20 + .1; d = V(math.cos(a), math.sin(a), 0); loft(p, CROSTA, [d * 199 + V(0, 0, 348 + z0), d * 208 + V(0, 0, 340 + z0), d * 207 + V(0, 0, (300 - 23 * (i % 3)) + z0)], [(6, 9), (5, 8), (1.2, 2)], tuple(d), 9)   # le colature raffreddate
    return scolpisci(p, TIPI, 11, 60000)


def fuso():
    """Il metallo: croste scure che galleggiano. Origine al livello del metallo (z 0), nel gioco sale e scende."""
    p = Pezzo()
    tornio(p, FUSO, [(0.5, 0), (90, 1.5), (168, 0), (168, -10), (0.5, -10)], seg=48)
    rng = np.random.RandomState(5)
    for i in range(15):
        r, a = 145 * math.sqrt(rng.uniform(0.03, 1)), rng.uniform(0, 2 * PI); s = rng.uniform(14, 32)
        if r + s > 160: r = 160 - s
        n = 9; an = np.sort(rng.uniform(0, 2 * PI, n)); rr = s * rng.uniform(0.65, 1.0, n); c = V(r * math.cos(a), r * math.sin(a), 0)
        su = [c + V(q * math.cos(b), q * math.sin(b), 3.5) for b, q in zip(an, rr)]; giu = [v - V(0, 0, 5) for v in su]
        p.add(su + giu, [tuple(range(n)), tuple(range(2 * n - 1, n - 1, -1))] + [(k, n + k, n + (k + 1) % n, (k + 1) % n) for k in range(n)], CROSTA)
    return p


def piede():
    """Il cavalletto: due spalle d'acciaio, la ruota dentata che inclina la vasca, le bocche del fuoco sotto."""
    p = Pezzo()
    for s in SY:
        y = s * 252
        for k in SY:
            loft(p, FERRO, [V(k * 112, y, 0), V(k * 78, y, 150), V(k * 34, y, 330)], [(20, 17), (17, 15), (15, 14)], (0, 1, 0), 12, exp=5)
            box(p, RUGG, (k * 112, y, 9), (66, 58, 18)); [ball(p, OTT, (k * 112 + i * 22, y + s * 18, 19), 5, seg=8, ring=6) for i in (-1, 1)]
        box(p, FERRO, (0, y, 122), (170, 15, 20)); box(p, RUGG, (0, y, 214), (112, 13, 16))
        cyl(p, FERRO, (0, y - s * 15, 345), (0, y + s * 21, 345), 44, 44, seg=28); cyl(p, OTT, (0, y + s * 19, 345), (0, y + s * 27, 345), 24, 22, seg=20)
        tube(p, RUGG, [(-100, y, 32), (-62, y - s * 30, 22), (-20, s * 140, 26), (0, s * 92, 34)], 9, 9, seg=12, n=16)
    gy = 292                                                # la ruota dentata, da un lato solo
    cyl(p, GHISA, (0, gy - 9, 345), (0, gy + 9, 345), 74, 74, seg=40)
    for i in range(20):
        a = 2 * PI * i / 20; box(p, GHISA, (80 * math.cos(a), gy, 345 + 80 * math.sin(a)), (17, 16, 12), R=rot(math.degrees(a), 0, 0))
    cyl(p, FERRO, (98, gy - 12, 288), (98, gy + 12, 288), 22, 22, seg=20); box(p, RUGG, (118, gy, 252), (58, 38, 52)); box(p, FERRO, (112, gy, 113), (22, 24, 226)); ball(p, OCCHIO, (147, gy, 258), 6, seg=12, ring=8)
    band_ring(p, GHISA, (0, 0, 50), 100, 34, 14, seg=40)    # il bruciatore
    for i in range(10):
        a = 2 * PI * i / 10; d = V(math.cos(a), math.sin(a), 0); cyl(p, FERRO, d * 78 + V(0, 0, 58), d * 62 + V(0, 0, 100), 9, 7, seg=10); ball(p, BRACE, d * 61 + V(0, 0, 103), 6.5, seg=10, ring=7)
    tornio(p, GHISA, [(0.5, 0), (118, 0), (118, 12), (104, 22), (0.5, 22)], seg=40)
    for i in range(6):
        a = 2 * PI * i / 6 + 0.5; box(p, FERRO, (92 * math.cos(a), 92 * math.sin(a), 30), (12, 26, 30), R=rot(0, math.degrees(a), 0))
    for s in SY:                                            # i pistoni, i tubi, i bulloni, le molle
        y = s * 252
        for k in SY:
            cyl(p, GHISA, (k * 66, y + s * 22, 24), (k * 54, y + s * 22, 128), 12, seg=16); cyl(p, ALBERO, (k * 54, y + s * 22, 122), (k * 42, y + s * 22, 214), 7, seg=14); [bullone(p, (k * (106 - 9 * j), y + s * 17, 40 + 46 * j), (0, s, 0), 5) for j in range(5)]
            tube(p, OTT, [(k * 104, y - s * 14, 20), (k * 92, y - s * 22, 90), (k * 60, y - s * 22, 190), (k * 26, y - s * 20, 300)], 5, 5, seg=9, n=26)
        for j in range(8): a = 2 * PI * j / 8; bullone(p, (34 * math.cos(a), y + s * 21, 345 + 34 * math.sin(a)), (0, s, 0), 4)
        for x in (-60, 0, 60): bullone(p, (x, y + s * 7, 122), (0, s, 0), 5); bullone(p, (x * .7, y + s * 6, 214), (0, s, 0), 4.5)
    for i in range(10): a = 2 * PI * i / 10 + .3; bullone(p, (110 * math.cos(a), 110 * math.sin(a), 13), (0, 0, 1), 5)
    return scolpisci(p, TIPI, 9, 60000)


def colata():
    """Il filo di metallo che cade: alto 100 (si allunga nel gioco), origine in alto."""
    p = Pezzo(); z = np.linspace(0, -100, 14)
    loft(p, FUSO, np.stack([1.2 * np.sin(z * 0.11), 1.0 * np.cos(z * 0.13), z], 1), [(9 - 0.03 * abs(q) + 1.1 * math.sin(q * 0.35), 7 + 0.9 * math.cos(q * 0.3)) for q in z], (1, 0, 0), 12)
    return p


def telaio():
    p = Pezzo()
    for x in SY:
        for y in SY:
            cyl(p, FERRO, (x * 76, y * 76, 0), (x * 76, y * 76, 262), 9, 9, seg=14); cyl(p, OTT, (x * 76, y * 76, 0), (x * 76, y * 76, 14), 15, 13, seg=14); cyl(p, OTT, (x * 76, y * 76, 232), (x * 76, y * 76, 246), 14, 14, seg=14)
    box(p, GHISA, (0, 0, 263), (186, 186, 26), bev=0.2)
    for s in SY:
        box(p, RUGG, (0, s * 58, 281), (172, 20, 14)); box(p, RUGG, (s * 58, 0, 281), (20, 92, 13))
        box(p, FERRO, (s * 92, 0, 60), (8, 150, 12)); tube(p, RUGG, [(-84, s * 40, 262), (-93, s * 40, 190), (-91, s * 52, 90), (-88, s * 60, 6)], 5, 5, seg=10, n=16)
    cyl(p, FERRO, (0, 0, 274), (0, 0, 300), 34, 30, seg=24); [ball(p, OTT, (26 * math.cos(a), 26 * math.sin(a), 297), 4, seg=8, ring=6) for a in np.linspace(0, 2 * PI, 7)[:-1]]
    box(p, GHISA, (91, 60, 150), (12, 34, 46)); ball(p, OCCHIO, (96.5, 60, 160), (3.5, 6, 6), seg=12, ring=8); box(p, OTT, (97, 60, 140), (4, 20, 5))
    for x in SY:                                            # le colonne vere: manicotti, bulloni, molle, tubi dell'olio
        for y in SY:
            c = V(x * 76, y * 76, 0); [cyl(p, FERRO, c + V(0, 0, z), c + V(0, 0, z + 7), 13.5, seg=18) for z in (22, 118, 214)]; u = np.linspace(0, 1, 60); tube(p, RUGG, [c + V(12.5 * math.cos(q * 44), 12.5 * math.sin(q * 44), 32 + 82 * q) for q in u], 1.7, 1.7, seg=6, n=170); bullone(p, c + V(0, 0, 276), (0, 0, 1), 9)
            for j in range(4): a = j * PI / 2 + .78; bullone(p, c + V(17 * math.cos(a), 17 * math.sin(a), 276), (0, 0, 1), 3)
        for k in range(7): bullone(p, (x * 93.5, -72 + 24 * k, 263), (x, 0, 0), 4); bullone(p, (-72 + 24 * k, x * 93.5, 263), (0, x, 0), 4)
        box(p, RUGG, (x * 94, 0, 246), (5, 120, 9)); tube(p, OTT, [(-40, x * 88, 276), (-20, x * 98, 292), (30, x * 98, 292), (58, x * 80, 288)], 4, 4, seg=9, n=24); tube(p, GHISA, [(34 * x, 20, 292), (56 * x, 34, 304), (74 * x, 44, 298), (86 * x, 52, 276)], 5, 5, seg=9, n=30, ridges=14)
        for z in (92, 176): box(p, GHISA, (-92, x * 46, z), (7, 22, 14))
    for k in range(6): box(p, FERRO, (97.2, 60, 131 - 3.4 * k), (2, 20, 1.5))
    cyl(p, GHISA, (-106, 0, 120), (-106, 0, 214), 11, seg=20); [cyl(p, OTT, (-106, 0, z), (-106, 0, z + 6), 13, seg=20) for z in (126, 164, 202)]; tube(p, OTT, [(-106, 0, 214), (-106, 0, 240), (-90, 0, 256)], 6, 6, seg=10, n=14)
    return scolpisci(p, TIPI, 8, 56000, .8, 1.4)


def pressa():
    """Origine sulla faccia di sotto; scende di 150 lungo le quattro guide."""
    p = Pezzo()
    box(p, GHISA, (0, 0, 14), (168, 168, 28), bev=0.18)
    for x in SY:
        for y in SY: cyl(p, OTT, (x * 76, y * 76, -8), (x * 76, y * 76, 36), 16, 16, seg=16)
    for s in SY: box(p, RUGG, (0, s * 44, 32), (120, 12, 12)); box(p, BRACE, (s * 40, 0, -1), (34, 90, 3))
    cyl(p, FERRO, (0, 0, 24), (0, 0, 46), 26, 22, seg=20); cyl(p, Mat((0.30, 0.29, 0.29), 0.2, 1.0, var=0.05), (0, 0, 40), (0, 0, 96), 13, 13, seg=20)
    for s in SY:
        for k in range(6): bullone(p, (-70 + 28 * k, s * 84.5, 14), (0, s, 0), 4.5)
        for k in range(4): loft(p, FERRO, [V(s * 20, -54 + 36 * k, 27), V(s * 50, -54 + 36 * k, 40), V(s * 74, -54 + 36 * k, 27)], [(4, 5)] * 3, (0, 1, 0), 10, exp=4)
        tube(p, OTT, [(s * 26, 20, 34), (s * 40, 44, 46), (s * 62, 58, 36)], 4, 4, seg=9, n=18)
    cyl(p, FERRO, (0, 0, 27), (0, 0, 33), 40, seg=30); [bullone(p, (33 * math.cos(a), 33 * math.sin(a), 32), (0, 0, 1), 3.6) for a in np.arange(8) * PI / 4]
    return scolpisci(p, TIPI, 8, 24000, .7, 1.4)


def massa(K=None, L=BRACE, O=OCCHIO):
    """Il robot appena colato: figura intera, ancora in un blocco solo, crosta scura e luce nelle giunture."""
    p = Pezzo(); K = K or Mat((0.10, 0.020, 0.010), 0.75, 0.2, glow=0.07, edge=(0.75, 0.13, 0.025), var=0.45)
    for s in SY:
        loft(p, K, [V(4, s * 15, 4), V(0, s * 15, 40), V(2, s * 14, 46), V(0, s * 12, 88)], [(11, 13), (8, 9), (10, 10), (13, 14)], (1, 0, 0), 14, exp=4); box(p, K, (9, s * 15, 6), (36, 18, 12))
        ball(p, K, (0, s * 34, 138), (15, 13, 16), exp=3); loft(p, K, [V(0, s * 37, 128), V(3, s * 40, 100), V(8, s * 39, 95), V(16, s * 37, 66)], [(7, 7), (6, 6), (8, 8), (8, 7)], (1, 0, 0), 12, exp=3)
        ball(p, L, (1, s * 40, 98), 6.5, seg=10, ring=8); ball(p, L, (3, s * 15, 44), 7.5, seg=10, ring=8); ball(p, L, (0, s * 26, 136), 7, seg=10, ring=8)
    loft(p, K, [V(0, 0, 84), V(0, 0, 100), V(0, 0, 122), V(0, 0, 148)], [(13, 20), (11, 14), (17, 24), (13, 21)], (1, 0, 0), 20, exp=4)
    ball(p, L, (0, 0, 104), (11.5, 15, 7)); ball(p, O, (17, 0, 130), (4, 7, 7), seg=14, ring=10)
    cyl(p, L, (0, 0, 146), (1, 0, 156), 7, 6, seg=12); box(p, K, (3, 0, 166), (24, 21, 23), bev=0.28); box(p, O, (15.5, 0, 168), (3, 14, 4))
    for s in SY:                                            # le piastre appena stampate, con la luce nelle fughe
        for z, r in ((112, 15), (122, 18), (133, 18)): box(p, K, (13, s * 9, z), (9, 15, 8.4), bev=.25)
        for z in (20, 56, 70): box(p, K, (9, s * 15, z), (8, 15, 11), bev=.25)
        box(p, K, (0, s * 45, 143), (22, 10, 17), bev=.3); cyl(p, K, (0, s * 8, 176), (-3, s * 11, 188), 3, 2, seg=10); tube(p, L, [(14, s * 2, 142), (17, s * 6, 134), (16, s * 17, 126)], 1.3, .8, seg=6, n=14)
        for i in range(4): ball(p, K, (17.5, s * (4 + 4 * i), 142), 1.8, seg=8, ring=5)
    box(p, K, (15, 0, 158), (8, 15, 7), bev=.3); [box(p, O, (18.7, y, 158), (1.5, 1.4, 5)) for y in (-4.5, -1.5, 1.5, 4.5)]
    return scolpisci(p, {id(K): 'ferro'}, 4, 22000, .5, 2.6)


PEZZI = [("SM_CS_R_Crog_Vasca", vasca), ("SM_CS_R_Crog_Fuso", fuso), ("SM_CS_R_Crog_Piede", piede), ("SM_CS_R_Crog_Colata", colata), ("SM_CS_R_Stampo_Telaio", telaio), ("SM_CS_R_Stampo_Pressa", pressa), ("SM_CS_R_Stampo_Massa", massa)]


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = {}
    for n, f in PEZZI:
        if a[0] == "misura": break
        p = f(); finish(p, ao_rays=14, ao_dist=70.0, salto=3 if a[0] == "foto" else 1); O[n] = IB.to_obj(p, n); print("PEZZO", n, len(p.f), [round(float(x)) for x in p.pos().min(0)], [round(float(x)) for x in p.pos().max(0)])
    if a[0] == "misura":
        from mathutils import Vector, bvhtree
        T, P_, tot = telaio(), pressa(), 0; tb = T.bvh(); pv = P_.pos()
        for z in range(35, 186, 15):
            q = bvhtree.BVHTree.FromPolygons([Vector(v + V(0, 0, z)) for v in pv], P_.f); w = [i for i, j in q.overlap(tb) if min(np.linalg.norm(np.abs(pv[P_.f[i][0]][:2]) - 76), 99) > 22]; tot += len(set(w)); print('MISURA pressa a', z, 'facce che toccano il telaio', len(set(w)), pv[P_.f[w[0]][0]].round() if w else '')
        return
    if a[0] == "fbx":
        IB.esporta(list(O.values()), a[1]); return
    mat = preview_material(); os.makedirs(a[1], exist_ok=True)
    for o in O.values(): o.data.materials.clear(); o.data.materials.append(mat)
    def solo(nomi):
        for n, o in O.items(): o.hide_render = n not in nomi
    O["SM_CS_R_Crog_Fuso"].location.z = 4.45
    solo(["SM_CS_R_Crog_Vasca", "SM_CS_R_Crog_Fuso", "SM_CS_R_Crog_Piede"]); photo(os.path.join(a[1], "crogiolo.png"), (0, 0, 240), 1150, 38, 20, (900, 800), samples=24)
    O["SM_CS_R_Stampo_Pressa"].location.z = 2.0
    solo(["SM_CS_R_Stampo_Telaio", "SM_CS_R_Stampo_Pressa", "SM_CS_R_Stampo_Massa"]); photo(os.path.join(a[1], "stampo.png"), (0, 0, 145), 720, 30, 12, (700, 800), samples=24)


if __name__ == "__main__": main()

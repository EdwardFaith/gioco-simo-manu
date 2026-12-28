# EYE IN THE SKY - (Claude di Simo) I TRENTA PEZZI DEI SEGUACI per l'editor (disegni approvati da Simo il 28/12/2026): vedi pezzi_blender.py.
# Teste: origine al collo, la faccia verso +X. Spalle: la destra (+Y), posata sopra l'origine. Schiena: tutta dietro l'origine (x < 0).
from modelli_lib import *
from classi_seguaci_blender import lastra, tubone, soffietto, RUGGINE, LAMIERA, RUGG_S, LAM_S, BRUCIO, RAME, FUSO, ROVENTE
from incursore_blender import pistone, cavo, occhio, giunto, FERRO, FERRO_S, GOMMA, OTTONE, CROMO, LENTE, SPIA, CUOIO

SY = (-1, 1)
VETRO = Mat((0.03, 0.05, 0.05), 0.08, 0.2, var=0.05)
SCHERMO = Mat((0.06, 0.20, 0.10), 0.12, 0.0, glow=0.20, var=0.1)
LINEA = Mat((0.35, 1.0, 0.45), 0.2, 0.0, glow=0.9, var=0)
GIALLO = Mat((0.50, 0.33, 0.045), 0.55, 0.1, edge=(0.45, 0.42, 0.38), var=0.4, groove=0.7)
TELA = Mat((0.16, 0.025, 0.02), 0.85, 0.0, edge=(0.26, 0.07, 0.05), var=0.35)


def anello(p, mat, c, r, asse, t, seg=8, n=36):
    c, a = V(*c), unit(V(*asse)); u = unit(np.cross(a, V(0.21, 0.13, 1) if abs(a[2]) < 0.9 else V(1, 0, 0))); w = np.cross(a, u)
    return ring_tube(p, mat, [c + (u * math.cos(k) + w * math.sin(k)) * r for k in np.linspace(0, 2 * PI, n, endpoint=False)], t, seg)


def corona(c, r, asse, n, f=0.0):
    c, a = V(*c), unit(V(*asse)); u = unit(np.cross(a, V(0.21, 0.13, 1) if abs(a[2]) < 0.9 else V(1, 0, 0))); w = np.cross(a, u)
    return [(c + (u * math.cos(k) + w * math.sin(k)) * r, u * math.cos(k) + w * math.sin(k)) for k in np.linspace(f, f + 2 * PI, n, endpoint=False)]


def collo(p, r=8.0, z=-1.0): soffietto(p, (-1, 0, z - 7.5), (-1, 0, z + 2), r, 4); cyl(p, OTTONE, (-1, 0, z), (-1, 0, z + 2.4), r * 1.16, None, 28)


def lente(p, c, r, d=(1, 0, 0), ghiera=OTTONE, vetro=LENTE):
    c, d = V(*c), unit(V(*d)); cyl(p, FERRO_S, c - d * r * 0.6, c + d * r * 0.35, r * 1.18, None, 24); anello(p, ghiera, c + d * r * 0.35, r * 1.06, d, r * 0.17); ball(p, vetro, c + d * r * 0.18, r * 0.86, seg=18, ring=12)


def sega(p, c, r, asse, denti=22, sp=0.9, buco=0.24):
    """Una lama tonda coi denti inclinati."""
    c, a = V(*c), unit(V(*asse)); cyl(p, CROMO, c - a * sp / 2, c + a * sp / 2, r * 0.9, None, 40, 0.02); cyl(p, FERRO_S, c - a * sp, c + a * sp, r * 0.42, None, 26); cyl(p, OTTONE, c - a * sp * 1.9, c + a * sp * 1.9, r * buco, None, 6)
    for q, d in corona(c, r * 0.86, a, denti): t = np.cross(a, d); loft(p, CROMO, [q - d * r * 0.02, q + d * r * 0.09 + t * r * 0.02, q + d * r * 0.19 + t * r * 0.10], [(sp * 0.5, r * 0.10), (sp * 0.45, r * 0.07), (0.05, 0.05)], a, 6)


# ---------------------------------------------------------------- teste
def t_occhio():
    p = Pezzo(); collo(p); ball(p, RUGGINE, (-1.5, 0, 9), (13.2, 13.4, 13.2), seg=30, ring=20)
    for a in range(0, 360, 45): shell(p, LAMIERA if a % 90 else RUGG_S, (-1.5, 0, 9), 13.6, (a + 4, a + 41), (22, 78), 0.9, FERRO_S, 0.3, 8, 7)
    lente(p, (9.4, 0, 9), 8.6)
    for q, d in corona((12.6, 0, 9), 7.6, (1, 0, 0), 7): loft(p, FERRO, [q + d * 1.2, q - d * 2.2 + V(0.7, 0, 0)], [(0.4, 2.6), (0.25, 1.2)], (1, 0, 0), 8)
    for q, d in corona((8.6, 0, 9), 11.0, (1, 0, 0), 10): cyl(p, CROMO, q, q + V(1.4, 0, 0), 0.75, None, 6)
    for s in SY: cavo(p, [(4, s * 12.4, 14), (-6, s * 15.6, 9), (-5, s * 9, -3)], 1.0, GOMMA, 22)
    return p


def t_saldatore():
    p = Pezzo(); collo(p); ball(p, CUOIO, (-2.5, 0, 9), (12.4, 12, 13), seg=26, ring=18); anello(p, FERRO, (-1.5, 0, 14.5), 12.4, (0.12, 0, 1), 1.0)
    shell(p, LAMIERA, (-1.5, 0, 8), (14.2, 13.6, 17.0), (-78, 78), (-58, 62), 1.2, FERRO, 0.7, 26, 20, exp=3.0)
    lastra(p, FERRO_S, (13.7, 0, 12.4), (2.6, 17, 8.2)); cuscino(p, VETRO, (14.9, 0, 12.4), (1.2, 13.6, 5.2)); cuscino(p, FUSO, (15.3, 2.4, 12.0), (0.7, 4.6, 1.0), rot(0, 0, 24))
    for k in range(5): cyl(p, BRUCIO, (12.2, -5 + 2.5 * k, -1.2), (13.6, -5 + 2.5 * k, -1.8), 0.62, None, 8)
    for s in SY: giunto(p, (-1.5, s * 13.2, 14.5), 3.4, 2.4); lastra(p, RUGGINE, (11.0, s * 8.6, 1.4), (1.6, 5.4, 6.6), rot(-10, s * 34, 0))
    return p


def t_antenne():
    p = Pezzo(); collo(p); lastra(p, LAMIERA, (-0.5, 0, 9), (22, 21, 17)); lastra(p, RUGG_S, (-1, 0, 18.4), (19, 18, 3.4), n=(0, 0, 1))
    for s in SY: lente(p, (10.8, s * 4.9, 10), 3.7)
    for k in range(4): cuscino(p, FERRO_S, (11.0, 0, 5.4 - 1.5 * k), (1.0, 11, 0.8))
    for i, (x, y, h, t) in enumerate(((-5, -7.5, 25, -0.12), (-5, 7.5, 29, 0.16), (3, -8, 15, -0.22), (3, 8, 13, 0.2), (-8, 0, 20, 0.0))):
        a = V(x, y, 19); b = a + V(-0.12 * h, t * h, h); cyl(p, OTTONE, a - V(0, 0, 1), a + V(0, 0, 3), 1.7, 1.3, 12); cyl(p, CROMO, a, a + (b - a) * 0.55, 0.62, None, 8); cyl(p, FERRO, a + (b - a) * 0.5, b, 0.38, 0.24, 8); ball(p, SPIA if i % 2 else LENTE, b, 1.15, seg=12, ring=8)
    d = unit(V(0.8, 0.2, 0.55)); shell(p, FERRO, (0.5, 0, 26), 5.6, (0, 360), (-90, -28), 0.4, OTTONE, 0.35, 22, 8, np.stack([unit(np.cross(V(0, 1, 0), d)), V(0, 1, 0) - d * d[1], d], 1)); cyl(p, FERRO, (0.5, 0, 19), (0.5, 0, 21.5), 1.0); cyl(p, CROMO, (0.5, 0, 21), V(0.5, 0, 22) + d * 6, 0.35)
    for s in SY: lastra(p, RUGGINE, (-1, s * 11.4, 8), (12, 2.2, 11), n=(0, s, 0)); cavo(p, [(-8, s * 8, 14), (-13, s * 9, 6), (-7, s * 6, -3)], 0.8, GOMMA, 18)
    return p


def t_grata():
    p = Pezzo(); collo(p, 8.6); loft(p, RUGGINE, [V(-1, 0, z) for z in (-1, 2, 9, 17, 20.5)], [(12, 12), (13.4, 13.2), (13.2, 13), (11.5, 11.8), (7, 8)], (1, 0, 0), 26, 4.5)
    cuscino(p, BRUCIO, (11.6, 0, 4.2), (4, 19, 10.4)); cuscino(p, ROVENTE, (12.6, 0, 3.8), (2.4, 15.5, 7.4))
    for k in range(7): cyl(p, FERRO, (14.4, -8.4 + 2.8 * k, -1.0), (14.4, -8.4 + 2.8 * k, 9.2), 0.72, None, 10)
    for z in (-1.2, 9.4): cuscino(p, LAMIERA, (13.4, 0, z), (4.0, 21, 2.2))
    cuscino(p, FERRO_S, (11.8, 0, 13.8), (3.4, 20, 4.4)); cuscino(p, SPIA, (13.2, 0, 13.8), (1.1, 15, 1.2))
    for s in SY: lastra(p, LAM_S, (-1, s * 12.9, 8), (15, 2.4, 13), n=(0, s, 0)); tubone(p, BRUCIO, (-9.5, s * 7.4, 12), (-11.5, s * 8.4, 27), 2.4, 2)
    return p


def t_treocchi():
    p = Pezzo(); collo(p); loft(p, LAMIERA, [V(-13, 0, 9), V(-10, 0, 9), V(4, 0, 9), V(9.5, 0, 9)], [(8, 8), (12.2, 12.4), (12.4, 12.8), (10.6, 11.2)], (0, 0, 1), 30, 3.2); anello(p, OTTONE, (-3, 0, 9), 12.9, (1, 0, 0), 0.9); anello(p, OTTONE, (4, 0, 9), 12.9, (1, 0, 0), 0.9)
    lente(p, (9.8, 0, 15), 4.8); lente(p, (9.8, -5.7, 5.6), 4.0); lente(p, (9.8, 5.7, 5.6), 4.0); cyl(p, CROMO, (9.4, 0, 8.6), (13.4, 0, 8.6), 1.1, None, 6)
    for q, d in corona((-1, 0, 9), 13.0, (1, 0, 0), 12, 0.2): cyl(p, FERRO, q - d * 0.6, q + d * 0.9, 0.7, None, 6)
    for s in SY: tube(p, RAME, [(8, s * 10.6, 6), (3, s * 15.0, 2), (-8, s * 12.4, 1), (-9, s * 6, -3)], 0.9, 0.9, 10, 22)
    lastra(p, RUGG_S, (-3, 0, 22.2), (13, 7, 3), n=(0, 0, 1))
    return p


def t_palombaro():
    p = Pezzo(); cyl(p, OTTONE, (-0.5, 0, -7.5), (-0.5, 0, -2.5), 13.0, 12.2, 34); ball(p, OTTONE, (-0.5, 0, 9), (14.2, 14.2, 14.2), seg=34, ring=22); anello(p, RAME, (-0.5, 0, -2.2), 12.4, (0, 0, 1), 1.0)
    for q, d in corona((-0.5, 0, -5), 13.0, (0, 0, 1), 12): cyl(p, CROMO, q - d * 0.5, q + d * 1.0, 0.95, None, 6)
    for d, r in ((V(1, 0, 0.02), 7.0), (V(0.1, 1, 0.1), 4.8), (V(0.1, -1, 0.1), 4.8), (V(0.75, 0, 1.0), 3.6)):
        d = unit(d); c = V(-0.5, 0, 9) + d * 13.0; cyl(p, RAME, c - d * 2, c + d * 1.8, r, None, 28); cyl(p, VETRO, c + d * 1.6, c + d * 2.1, r * 0.8, None, 24); u = unit(np.cross(d, V(0, 0, 1) if abs(d[2]) < 0.9 else V(1, 0, 0))); w = np.cross(d, u)
        for t in (-0.3, 0.3): cyl(p, OTTONE, c + d * 2.8 + (u * t + w * 0.8) * r, c + d * 2.8 + (u * t - w * 0.8) * r, 0.42, None, 8); cyl(p, OTTONE, c + d * 2.8 + (w * t + u * 0.8) * r, c + d * 2.8 + (w * t - u * 0.8) * r, 0.42, None, 8)
        ball(p, FUSO, c + d * 0.9, (r * 0.35,) * 3, seg=10, ring=8)
    cyl(p, RAME, (-6, 0, 20), (-8.5, 0, 26), 2.4, 2.0, 16); anello(p, FERRO, (-8.8, 0, 26.6), 3.4, (-0.38, 0, 1), 0.5); cavo(p, [(-14, 0, 13), (-19, 0, 8), (-14, 0, -4)], 1.9, GOMMA, 24)
    return p


def t_teschio():
    p = Pezzo(); collo(p, 7.4); g = lambda u, y, z, a, b: math.exp(-((u[1] - y) / a) ** 2 - ((u[2] - z) / b) ** 2) if u[0] > 0 else 0.0
    ball(p, LAMIERA, (-1.5, 0, 11.5), (13.6, 11.8, 12.4), seg=44, ring=32, disp=lambda u: 1 + 0.05 * g(u, 0, 0.30, 0.6, 0.10) - 0.20 * (g(u, 0.42, -0.02, 0.21, 0.19) + g(u, -0.42, -0.02, 0.21, 0.19)) - 0.12 * g(u, 0, -0.36, 0.10, 0.16) + 0.06 * (g(u, 0.62, -0.36, 0.16, 0.10) + g(u, -0.62, -0.36, 0.16, 0.10)))
    for s in SY:
        ball(p, LENTE, (8.3, s * 5.0, 11.3), 2.0, seg=14, ring=10); anello(p, FERRO_S, (9.2, s * 5.0, 11.3), 3.2, (1, s * 0.35, 0), 0.5); pistone(p, (0, s * 9.8, 8), (3, s * 8.6, -2), 1.1); giunto(p, (-1, s * 10.6, 5.5), 2.4, 1.8)
    loft(p, FERRO_S, [V(9.2, 0, 2.6), V(8.2, 0, -1.4)], [(3.4, 6.8), (3.2, 6.2)], (1, 0, 0), 18, 3.0)
    tube(p, LAM_S, [(-1, -9.4, 3), (5, -8.4, -4.4), (11.2, -3.4, -5.6), (11.2, 3.4, -5.6), (5, 8.4, -4.4), (-1, 9.4, 3)], 1.7, 1.7, 12, 26)
    for i in range(7): y = -5.4 + 1.8 * i; x = 12.0 - 0.10 * y * y; cuscino(p, CROMO, (x, y, 1.0), (1.4, 1.45, 3.2)); cuscino(p, CROMO, (x, y, -2.9), (1.3, 1.35, 2.7))
    for y in (-3, 0, 3): tube(p, STR, [(8, y * 1.3, 21), (0, y * 1.6, 24.2), (-9, y * 1.4, 20)], 0.5, 0.5, 6, 14)
    return p


STR = Mat((0.300, 0.290, 0.280), 0.30, 0.90, edge=(0.60, 0.58, 0.56), var=0.4)


def t_televisore():
    p = Pezzo(); collo(p); cuscino(p, RUGGINE, (-1.5, 0, 10.5), (23, 27, 22), None, 1.0, 10); loft(p, RUGG_S, [V(-12, 0, 10.5), V(-17.5, 0, 10.5), V(-20, 0, 10.5)], [(8.4, 10.4), (6.6, 8), (4.6, 5.4)], (0, 0, 1), 20, 4)
    cuscino(p, FERRO_S, (10.4, -2.4, 11), (1.8, 20, 18), None, 1.0, 9); ball(p, SCHERMO, (9.4, -2.4, 11), (3.2, 8.7, 7.7), None, 28, 18, None, 4.0)
    y = [-10, -6.6, -5.2, -4.0, -2.6, -1.4, 0.0, 5.4]; z = [11, 11, 13, 11, 15.6, 6.2, 11, 11]
    for i in range(7): cyl(p, LINEA, (12.7, y[i], z[i]), (12.7, y[i + 1], z[i + 1]), 0.38, None, 6)
    for k, zz in enumerate((17, 12.6)): cyl(p, OTTONE, (9.8, 10.6, zz), (11.8, 10.6, zz), 1.6, 1.4, 14); cuscino(p, FERRO, (12.0, 10.6, zz), (0.7, 0.5, 2.4), rot(0, 0, 40 * k))
    for k in range(4): cuscino(p, FERRO_S, (10.4, 10.6, 8.4 - 1.5 * k), (0.8, 3.6, 0.7))
    for s in SY: cyl(p, CROMO, (-3, s * 1.5, 21), (-6, s * 15, 41), 0.42, 0.28, 8); ball(p, CROMO, (-6, s * 15, 41), 0.95, seg=10, ring=8); tubone(p, FERRO_S, (-2, s * 12.6, 6), (-2, s * 15.2, 6), 3.0, 1)
    ball(p, FERRO, (-3, 0, 21.4), (4, 4, 2.2), seg=16, ring=8)
    return p


def t_antigas():
    p = Pezzo(); collo(p); ball(p, GOMMA, (-1.5, 0, 9.5), (13.0, 12.4, 13.6), seg=30, ring=20); shell(p, CUOIO, (-1.5, 0, 9.5), (13.4, 12.8, 14), (-82, 82), (-52, 66), 0.9, FERRO_S, 0.45, 26, 18)
    for s in SY:
        lente(p, (9.4, s * 5.6, 12.6), 4.3, (1, s * 0.30, 0.05), FERRO, SPIA); cavo(p, [(10.6, s * 5.4, 1.8), (8, s * 13.6, -3), (-6, s * 15.4, -1), (-13, s * 9, 2)], 1.9, GOMMA, 40)
        for t in np.linspace(0.08, 0.92, 13): q = spline([(10.6, s * 5.4, 1.8), (8, s * 13.6, -3), (-6, s * 15.4, -1), (-13, s * 9, 2)], 60); i = int(t * 59); anello(p, FERRO_S, q[i], 1.95, q[min(i + 1, 59)] - q[i - 1], 0.36, 6, 16)
        for z in (15.5, 19): tube(p, CUOIO, [(7, s * 9, z), (-2, s * 12.8, z + 1.2), (-12, s * 6, z)], 0.8, 0.8, 6, 16)
    cyl(p, FERRO, (10, 0, 2.6), (14.4, 0, 1.2), 5.4, 5.0, 26); cyl(p, OTTONE, (14.2, 0, 1.3), (16.6, 0, 0.6), 4.6, None, 26)
    for q, d in corona((16.8, 0, 0.5), 2.6, (1, 0, -0.28), 8): cyl(p, BRUCIO, q, q + V(0.4, 0, -0.1), 0.6, None, 8)
    tubone(p, LAMIERA, (-14.5, 0, -2), (-14.5, 0, 10), 4.2, 3)
    return p


def t_cresta():
    p = Pezzo(); collo(p); ball(p, RUGG_S, (-1.5, 0, 9), (13.2, 12.4, 12.6), seg=30, ring=20)
    for s in SY: shell(p, LAMIERA, (-1.5, 0, 9), (13.6, 12.8, 13), (s * 12, s * 168), (-8, 74), 1.1, OTTONE, 0.45, 22, 12); lastra(p, FERRO_S, (6.4, s * 9.2, 2.4), (9, 2.4, 9), rot(0, s * 28, 0), n=(0, s, 0))
    sega(p, (-1.5, 0, 15.5), 17.5, (0, 1, 0), 26, 1.0, 0.16)
    for x, z in ((9.5, 17), (-12.6, 17)): lastra(p, FERRO, (x, 0, z), (5, 6.4, 5), n=(1, 0, 0) if x > 0 else (-1, 0, 0))
    cuscino(p, FERRO_S, (11.4, 0, 8.6), (3, 19, 5)); cuscino(p, LENTE, (12.8, 0, 8.6), (1.0, 15.5, 1.7))
    for k in range(3): cuscino(p, FERRO, (11.8, 0, 3.6 - 2.0 * k), (1.8, 11 - k, 1.1))
    return p


# ---------------------------------------------------------------- spalle (la destra)
def piatto(p, mat=RUGGINE, r=11.0): shell(p, mat, (0, 2, -4), (r, r * 0.95, r * 0.80), (-80, 260), (24, 90), 1.2, FERRO_S, 0.5, 26, 9)


def s_scarichi():
    p = Pezzo(); piatto(p)
    for i, (x, h) in enumerate(((-6.5, 21), (0, 26), (6.5, 17))): tubone(p, BRUCIO if i % 2 else LAM_S, (x, 4, 3), (x - 2, 7 + h * 0.16, h), 2.7, 3); cyl(p, ROVENTE, (x - 2, 7 + h * 0.16, h + 0.4), (x - 2, 7 + h * 0.16, h + 0.9), 1.7, None, 14)
    cavo(p, [(-9, 6, 4), (0, 13, 4), (9, 6, 4)], 0.9, RAME, 18); return p


def s_pistoni():
    p = Pezzo(); piatto(p, LAMIERA)
    for x in (-7, 0, 7): pistone(p, (x, 2, 4), (x * 1.15, 13, 17), 1.9); lastra(p, FERRO_S, (x * 1.15, 13.6, 17.8), (5.2, 4, 4), n=(0, 1, 0))
    cyl(p, OTTONE, (-11, 13.4, 18), (11, 13.4, 18), 1.2, None, 12); return p


def s_lama():
    p = Pezzo(); piatto(p, LAM_S); lastra(p, FERRO, (0, 6, 7), (6, 7, 9), n=(0, 1, 0)); cyl(p, CROMO, (0, 6, 11), (0, 16, 14), 1.9, None, 14); sega(p, (0, 14.5, 13.6), 13.0, (0, 1, 0.3), 24, 0.9)
    shell(p, RUGGINE, (0, 12.6, 13.0), 15.2, (-20, 200), (-9, 9), 0.9, FERRO_S, 0.4, 26, 5, np.stack([V(1, 0, 0), unit(V(0, -0.3, 1)), unit(V(0, 1, 0.3))], 1)); return p


def s_faro():
    p = Pezzo(); piatto(p); cyl(p, FERRO, (0, 5, 3), (0, 6, 9), 2.4, None, 14); cyl(p, FERRO, (0, -3, 14), (0, 15, 14), 1.4, None, 12); loft(p, LAMIERA, [V(-10, 6, 14), V(-7, 6, 14), V(3, 6, 14), V(8, 6, 14)], [(3, 3), (6, 6), (7.4, 7.4), (8.2, 8.2)], (0, 0, 1), 28); anello(p, OTTONE, (8, 6, 14), 8.0, (1, 0, 0), 0.9); cyl(p, FUSO, (7.6, 6, 14), (8.3, 6, 14), 7.2, None, 28)
    for t in (-3, 3): cyl(p, FERRO_S, (9.2, 6 + t, 7), (9.2, 6 + t, 21), 0.45, None, 8); cyl(p, FERRO_S, (9.2, -1, 14 + t), (9.2, 13, 14 + t), 0.45, None, 8)
    return p


def s_cingolo():
    p = Pezzo(); O = spline([V(x, 0, z) for x, z in ((-14, -3), (-12, 7), (-5, 12.5), (5, 12.5), (12, 7), (14, -3))], 13)
    for i, q in enumerate(O): t = unit(O[min(i + 1, 12)] - O[max(i - 1, 0)]); a = math.degrees(math.atan2(t[2], t[0])); lastra(p, FERRO_S if i % 2 else FERRO, q + V(0, 7, 0), (3.5, 14, 2.2), rot(a), viti=False); cuscino(p, LAM_S, q + V(0, 7, 0) + np.cross(t, V(0, 1, 0)) * -1.8, (1.2, 13, 1.7), rot(a))
    for y in (0.4, 13.6): tube(p, RUGGINE, O + V(0, y, 0), 0.9, 0.9, 8, 30)
    for x, z in ((-8.5, 1.5), (0, 5.4), (8.5, 1.5)): cyl(p, RUGG_S, (x, 1.5, z), (x, 12.5, z), 4.0, None, 22); cyl(p, OTTONE, (x, 0.9, z), (x, 13.4, z), 1.3, None, 6)
    return p


def s_punte():
    p = Pezzo(); piatto(p, RUGG_S, 11.6); lastra(p, LAMIERA, (0, 7, 5.4), (15, 9, 2), rot(0, 0, -28), n=(0, 0, 1))
    for i, (x, y, d, h) in enumerate(((0, 6, (0, 0.55, 1), 21), (-6, 8, (-0.45, 0.8, 0.8), 16), (6, 8, (0.45, 0.8, 0.8), 17), (-5, 1, (-0.4, 0.1, 1), 13), (5, 1, (0.4, 0.1, 1), 12), (0, 11, (0, 1, 0.35), 14))):
        d = unit(V(*d)); a = V(x, y, 3.4); anello(p, BRUCIO, a + d * 2.2, 2.3, d, 0.75, 6, 14); loft(p, CROMO if i % 2 else LAMIERA, [a, a + d * h * 0.4, a + d * h], [(2.2, 2.2), (1.5, 1.5), (0.08, 0.08)], (1, 0, 0.1), 6)
    return p


def s_serbatoio():
    p = Pezzo(); piatto(p, LAM_S); loft(p, GIALLO, [V(x, 6, 10) for x in (-15, -13.4, -10, 10, 13.4, 15)], [(1.5, 1.5), (5.2, 5.2), (6.8, 6.8), (6.8, 6.8), (5.2, 5.2), (1.5, 1.5)], (0, 0, 1), 28)
    for x in (-7, 7): anello(p, FERRO, (x, 6, 10), 7.0, (1, 0, 0), 0.8); lastra(p, FERRO_S, (x, 5, 3.2), (3, 9, 5), n=(0, 1, 0))
    cyl(p, OTTONE, (0, 6, 16), (0, 6, 20), 1.6, None, 12); anello(p, RUGGINE, (0, 6, 20.6), 3.2, (0, 0, 1), 0.55); cavo(p, [(14, 6, 10), (18, 4, 6), (12, 1, 2)], 0.9, GOMMA, 18); return p


def s_gancio():
    p = Pezzo(); piatto(p, LAMIERA); lastra(p, GIALLO, (0, 7, 9), (9, 7, 10), n=(0, 1, 0)); cyl(p, CROMO, (-6, 7, 12), (6, 7, 12), 2.2, None, 14)
    loft(p, FERRO, spline([V(0, 9, 12), V(0, 16, 15), V(0, 23, 11), V(0, 22.5, 3), V(0, 16.5, 0), V(0, 12.8, 3.6)], 34), np.interp(np.linspace(0, 1, 34), [0, 0.35, 0.8, 1], [1.7, 2.3, 1.9, 0.12]), (1, 0, 0), 14, 2.6)
    for i in range(6): anello(p, CROMO, (-8 + 3.2 * i, 2.2, 6.4 + (i % 2) * 0.5), 1.9, (0, 1, 0) if i % 2 else (0, 0, 1), 0.5, 6, 14)
    return p


def s_targa():
    p = Pezzo(); piatto(p, FERRO_S); R = rot(0, 0, -24); lastra(p, GIALLO, (0, 10, 8), (23, 2, 14), R, n=(0, 1, 0)); o = V(0, 10, 8) + R @ V(0, 1.5, 0)
    segm = lambda x, S: [cuscino(p, BRUCIO, o + R @ V(x + a, 0, b), (w, 0.7, h), R) for k, (a, b, w, h) in enumerate(((0, 3.6, 4, 1), (0, 0, 4, 1), (0, -3.6, 4, 1), (-1.9, 1.8, 1, 3.6), (1.9, 1.8, 1, 3.6), (-1.9, -1.8, 1, 3.6), (1.9, -1.8, 1, 3.6))) if S[k]]
    segm(-6.6, (1, 1, 1, 1, 1, 1, 1)); segm(0, (1, 0, 1, 1, 1, 1, 1)); segm(6.6, (1, 1, 1, 1, 1, 1, 1))
    for x in (-8, 8): cyl(p, FERRO, (x, 3, 4), (x, 9, 9), 1.0, None, 10)
    return p


def s_bombole():
    p = Pezzo(); piatto(p, RUGG_S)
    for i, x in enumerate((-7.2, 0, 7.2)):
        loft(p, (RUGGINE, GIALLO, LAMIERA)[i], [V(x, 7, z) for z in (0.5, 2, 16, 19, 20.5)], [(2.4, 2.4), (3.4, 3.4), (3.4, 3.4), (2.2, 2.2), (0.9, 0.9)], (1, 0, 0), 22); cyl(p, OTTONE, (x, 7, 20), (x, 7, 23), 1.1, None, 10); cavo(p, [(x, 7, 22.6), (x + 1, 1.5, 21), (x * 0.5, -1.5, 5)], 0.55, GOMMA, 18)
    for z in (6, 13): cuscino(p, FERRO, (0, 10.6, z), (22, 1.0, 1.8)); cuscino(p, FERRO, (0, 3.4, z), (22, 1.0, 1.8))
    return p


# ---------------------------------------------------------------- schiena
def zaino(p, mat=RUGGINE, w=26, h=34, d=8, z=0): lastra(p, mat, (-d / 2 - 0.5, 0, z), (d, w, h), n=(-1, 0, 0)); [lastra(p, FERRO_S, (-d - 0.9, 0, z + k * h * 0.40), (1.8, w * 0.92, 3.4), n=(-1, 0, 0)) for k in SY]


def d_ciminiere():
    p = Pezzo(); zaino(p, RUGG_S, 30, 30)
    for i, (y, h) in enumerate(((-10, 48), (0, 60), (10, 42))): tubone(p, (RUGGINE, LAM_S, RUGGINE)[i], (-13, y, -12), (-15, y * 1.12, h), 4.3, 4); loft(p, FERRO, [V(-15, y * 1.12, h), V(-15.2, y * 1.13, h + 4)], [(4.6, 4.6), (6.0, 6.0)], (1, 0, 0), 22); cyl(p, ROVENTE, (-15.2, y * 1.13, h + 3.4), (-15.2, y * 1.13, h + 4.3), 4.4, None, 20)
    cuscino(p, FUSO, (-10.2, 0, -10), (2, 18, 3)); return p


def d_bobina():
    p = Pezzo(); zaino(p, LAM_S, 24, 26, 7, -4); cyl(p, FERRO, (-15, 0, -14), (-15, 0, 40), 3.0, 2.4, 18)
    for k in range(13): anello(p, RAME, (-15, 0, -8 + 3.1 * k), 8.4 - 0.32 * k, (0, 0, 1), 1.25, 8, 28)
    for z in (-13, 33.5): cyl(p, GOMMA, (-15, 0, z), (-15, 0, z + 2.4), 10.4 if z < 0 else 6.4, None, 26)
    ball(p, CROMO, (-15, 0, 44), 6.4, seg=24, ring=16); anello(p, OTTONE, (-15, 0, 44), 7.0, (0, 0, 1), 0.8); [cavo(p, [(-8, s * 8, 6), (-13, s * 15, -4), (-15, s * 8, -12)], 1.0, GOMMA, 20) for s in SY]; return p


def d_caldaia():
    p = Pezzo(); zaino(p, FERRO_S, 22, 24, 5); loft(p, OTTONE, [V(-16, 0, z) for z in (-22, -19, -15, 15, 19, 22)], [(4, 4), (9, 9), (11, 11), (11, 11), (9, 9), (4, 4)], (1, 0, 0), 32)
    for z in (-13, 0, 13): anello(p, RUGGINE, (-16, 0, z), 11.2, (0, 0, 1), 0.9); [cyl(p, FERRO, q, q + d * 0.9, 0.7, None, 6) for q, d in corona((-16, 0, z), 11.6, (0, 0, 1), 14)]
    cyl(p, FERRO, (-26, 0, 6.6), (-28.2, 0, 6.6), 4.6, None, 24); cyl(p, FUSO, (-28.1, 0, 6.6), (-28.5, 0, 6.6), 3.6, None, 20); cuscino(p, BRUCIO, (-28.7, 0.8, 7.6), (0.4, 0.6, 3.6), rot(0, 0, 40)); tubone(p, RAME, (-16, 0, 20), (-16, 0, 40), 3.0, 3)
    cuscino(p, FERRO, (-26.6, 0, -7), (2.4, 10, 8)); cuscino(p, ROVENTE, (-27.6, 0, -7), (1.2, 7, 5)); [cyl(p, FERRO, (-28.4, y, -10), (-28.4, y, -4), 0.5, None, 6) for y in (-2.4, 0, 2.4)]; return p


def d_braccia():
    p = Pezzo(); zaino(p, LAMIERA, 24, 26, 7)
    for s in SY:
        for k, (z, e, m) in enumerate(((8, V(-24, s * 34, 26), V(-20, s * 48, 52)), (-8, V(-26, s * 32, -16), V(-24, s * 47, -36)))):
            a = V(-10, s * 9, z); giunto(p, a, 4.0, 4.4, (1, 0, 0)); cyl(p, RUGGINE if k else RUGG_S, a, e, 2.7, 2.2, 14); giunto(p, e, 3.2, 4.4, (1, 0, 0)); cyl(p, LAM_S, e, m, 2.2, 1.7, 14); pistone(p, a + V(-3, 0, 2), e + V(-3, 0, 1), 1.0); d = unit(m - e); u = unit(np.cross(d, V(1, 0, 0)))
            cyl(p, FERRO, m - d, m + d * 2, 2.8, None, 14)
            for q in (u, -u, V(-1, 0, 0)): loft(p, CROMO, spline([m + d * 1.5 + q * 1.6, m + d * 6 + q * 5, m + d * 12 + q * 1.8], 14), np.linspace(1.3, 0.12, 14), (1, 0, 0.1), 8)
    return p


def d_turbina():
    p = Pezzo(); zaino(p, LAM_S, 24, 24, 6)
    for s in SY:
        loft(p, LAMIERA, [V(-17, s * 15, z) for z in (20, 17, 4, -12, -18)], [(8.0, 8.0), (10.4, 10.4), (10.8, 10.8), (8.6, 8.6), (6.4, 6.4)], (1, 0, 0), 30); anello(p, OTTONE, (-17, s * 15, 19.6), 8.6, (0, 0, 1), 1.1); cyl(p, BRUCIO, (-17, s * 15, 19.8), (-17, s * 15, 20.5), 7.6, None, 26); ball(p, CROMO, (-17, s * 15, 21), (2.6, 2.6, 4), seg=16, ring=10)
        for q, d in corona((-17, s * 15, 21), 4.8, (0, 0, 1), 12): cuscino(p, FERRO, q, (5.4, 2.0, 0.5), np.stack([d, np.cross(V(0, 0, 1), d), V(0, 0, 1)], 1) @ rot(0, 0, 32))
        cyl(p, FUSO, (-17, s * 15, -18), (-17, s * 15, -18.8), 5.0, None, 22); cyl(p, FERRO, (-6, s * 6, 2), (-12, s * 12, 2), 2.6, None, 12)
    return p


def d_rotori():
    p = Pezzo(); zaino(p, RUGG_S, 22, 24, 6)
    for s in SY:
        a = V(-8, s * 8, 6); b = V(-18, s * 33, 30); cyl(p, FERRO, a, b, 2.4, 2.0, 14); pistone(p, a + V(0, 0, -7), a + (b - a) * 0.6, 1.0); ax = unit(V(-0.18, s * 0.16, 1)); cyl(p, OTTONE, b - ax * 3, b + ax * 4, 3.0, 2.6, 18); ball(p, CROMO, b + ax * 4.4, 1.9, seg=14, ring=8)
        for q, d in corona(b + ax * 2.6, 9.5, ax, 4, 0.5): cuscino(p, CROMO, q, (17, 3.0, 0.6), np.stack([d, np.cross(ax, d), ax], 1) @ rot(0, 0, 14))
        anello(p, RUGGINE, b + ax * 2.6, 19.6, ax, 0.9, 8, 40)
    return p


def d_radiatore():
    p = Pezzo(); lastra(p, FERRO_S, (-5, 0, 2), (9, 40, 42), n=(-1, 0, 0))
    for i in range(11): cuscino(p, LAMIERA, (-10.6, 0, -15 + 3.4 * i), (3.6, 32, 1.5))
    for i in range(7): cyl(p, RAME, (-10.2, -13.5 + 4.5 * i, -17), (-10.2, -13.5 + 4.5 * i, 21), 0.95, None, 10)
    for z in (-19.5, 23.5): loft(p, RUGGINE, [V(-9.5, y, z) for y in (-20, -18.5, 18.5, 20)], [(1.5, 1.5), (3.6, 4.4), (3.6, 4.4), (1.5, 1.5)], (0, 0, 1), 18, 3)
    cyl(p, OTTONE, (-9.5, 11, 26), (-9.5, 11, 30), 2.8, None, 6); [cavo(p, [(-8, s * 19, 20), (-7, s * 24, 6), (-6, s * 19, -15)], 1.5, GOMMA, 22) for s in SY]; cuscino(p, ROVENTE, (-9.0, 0, 2), (1.6, 28, 30)); return p


def d_motore():
    p = Pezzo(); lastra(p, FERRO_S, (-8, 0, -2), (15, 20, 32), n=(-1, 0, 0))
    for s in SY:
        for k in range(3):
            o = V(-10, s * 9, 10 - 10 * k); d = unit(V(-0.25, s, 0.42)); cyl(p, LAM_S, o, o + d * 13, 4.2, None, 20); [cyl(p, LAMIERA, o + d * t, o + d * (t + 0.8), 5.2, None, 20) for t in (3, 5, 7, 9)]; cyl(p, RUGGINE, o + d * 12, o + d * 15.5, 4.8, 4.0, 6); tube(p, BRUCIO, [o + d * 9 + V(-3, 0, 0), o + d * 8 + V(-9, s * 2, -4), V(-19, s * (12 + 1.5 * k), -16), V(-19, s * (12 + 1.5 * k), -27)], 1.5, 1.5, 10, 22)
    cyl(p, OTTONE, (-15, 0, -8), (-18.5, 0, -8), 7.4, None, 28); cyl(p, FERRO, (-18.3, 0, -8), (-19.6, 0, -8), 2.4, None, 6); anello(p, GOMMA, (-17, 0, 0.6), 11.4, (1, 0, 0), 0.9, 6, 30); cyl(p, FERRO, (-15, 0, 9), (-18.5, 0, 9), 3.4, None, 20); return p


def d_attrezzi():
    p = Pezzo(); lastra(p, CUOIO, (-4, 0, 0), (7, 30, 36), n=(-1, 0, 0)); [lastra(p, OTTONE, (-8, 0, z), (2, 31, 2.8), n=(-1, 0, 0)) for z in (-9, 9)]
    # chiave inglese, martello, tenaglia, piede di porco, cacciavite
    a, b = V(-10.6, -11, -20), V(-10.6, -13, 27); cyl(p, CROMO, a, b, 1.5, None, 12); [loft(p, CROMO, spline([b, b + V(0, s * 4.4, 3), b + V(0, s * 3.4, 8.6)], 10), np.linspace(1.9, 1.2, 10), (1, 0, 0), 8, 3) for s in SY]
    cyl(p, RUGG_S, (-10.6, -3.6, -22), (-10.6, -3.6, 26), 1.5, None, 12); lastra(p, FERRO, (-11, -3.6, 28), (6.6, 11, 6.6), n=(0, 1, 0))
    [loft(p, FERRO, spline([V(-10.6, 4 + s * 3.4, -18), V(-10.6, 4 + s * 2, 2), V(-10.6, 4, 14), V(-10.6, 4 - s * 2.8, 20), V(-10.6, 4 - s * 0.5, 27)], 22), np.linspace(1.2, 0.8, 22), (1, 0, 0), 8, 3) for s in SY]
    loft(p, RUGGINE, spline([V(-10.6, 11.5, -24), V(-10.6, 12, 20), V(-10.6, 13, 31), V(-10.6, 18, 35), V(-10.6, 21.5, 31)], 34), np.linspace(1.3, 0.9, 34), (1, 0, 0), 6); anello(p, RAME, (-13.6, 0, -9), 7.4, (1, 0, 0), 1.3); anello(p, RAME, (-14.8, 0, -9), 6.4, (1, 0, 0), 1.2)
    return p


def d_bandiera():
    p = Pezzo(); zaino(p, LAM_S, 18, 22, 6); a, b = V(-10, -7, -22), V(-15, -9, 78); cyl(p, FERRO, a, b, 1.7, 1.3, 14); loft(p, OTTONE, [b, b + V(-0.2, 0, 4), b + V(-0.5, 0, 12)], [(2.2, 2.2), (3.0, 1.2), (0.1, 0.1)], (0, 1, 0), 10); [lastra(p, FERRO_S, (-9, -7, z), (5, 5, 4), n=(-1, 0, 0)) for z in (-9, 8)]
    # lamiera ondulata, il fondo strappato, l'occhio dipinto
    def fn(u, w): y = -8 + 35 * u; z = 74 - 42 * w * (1 - 0.10 * math.sin(u * 9) ** 2 * w); x = -14.6 + 2.6 * w - 2.2 * math.sin(u * 7.5 + w); n = unit(V(-1, 2.2 * 7.5 / 35 * -math.cos(u * 7.5 + w), 0)); return V(x, y, z), n
    grid_plate(p, RUGGINE, fn, 34, 22, 0.8, FERRO_S, 0.55); c, n = fn(0.52, 0.45)
    for q, dd in corona((0, 0, 0), 1.0, (1, 0, 0), 14):
        u = 0.52 + dd[1] * 0.27; w = 0.45 + dd[2] * 0.17; P0, N0 = fn(u, w); ball(p, LAMIERA, P0 + N0 * 1.0, (0.6, 1.8, 1.2), seg=8, ring=6)
    ball(p, LENTE, c + n * 1.0, (0.9, 4.0, 4.0), seg=18, ring=10); return p


TESTE = [t_occhio, t_saldatore, t_antenne, t_grata, t_treocchi, t_palombaro, t_teschio, t_televisore, t_antigas, t_cresta]
SPALLE = [s_scarichi, s_pistoni, s_lama, s_faro, s_cingolo, s_punte, s_serbatoio, s_gancio, s_targa, s_bombole]
SCHIENE = [d_ciminiere, d_bobina, d_caldaia, d_braccia, d_turbina, d_rotori, d_radiatore, d_motore, d_attrezzi, d_bandiera]
METALLO = FERRO

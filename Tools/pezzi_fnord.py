# EYE IN THE SKY - (Claude di Simo) I TRENTA PEZZI DEI FNORD per l'editor (disegni approvati da Simo il 28/12/2026): vedi pezzi_blender.py.
# Teste: origine al collo, il muso verso +X (il cranio e' attorno a (8, 0, 4)). Spalle e schiena: posate sopra l'origine; la schiena si allunga verso -X.
from modelli_lib import *
import classi_fnord_blender as FN
from classi_fnord_blender import corno, uovo, VELO
from cacciatrice_blender import CARNE, SETA, LACCA, LACCA_C, OSSO, TEND, ACIDO, PELLE, LARVA, BUIO
from pezzi_seguaci import anello, corona

SY = (-1, 1)
OCCHI = Mat((0.10, 0.012, 0.008), 0.06, edge=(0.4, 0.1, 0.06), glow=0.06, var=0.1); OCCHI_V = Mat((0.42, 0.80, 0.12), 0.08, glow=0.5, var=0.1)
CHELA = Mat((0.30, 0.10, 0.045), 0.32, edge=(0.55, 0.30, 0.16), var=0.35, groove=0.7); MUSCO = Mat((0.10, 0.16, 0.035), 0.95, edge=(0.22, 0.32, 0.08), var=0.5, groove=0.8)
CARAP = Mat((0.20, 0.13, 0.06), 0.42, edge=(0.45, 0.34, 0.18), var=0.4, groove=0.8); FUNGO = Mat((0.42, 0.11, 0.055), 0.45, edge=(0.6, 0.3, 0.2), var=0.35); GAMBO = Mat((0.56, 0.50, 0.36), 0.7, edge=(0.72, 0.68, 0.52), var=0.3, groove=0.7)
FALENA = Mat((0.30, 0.22, 0.12), 0.9, edge=(0.48, 0.38, 0.24), var=0.4, groove=0.7); MIELE = Mat((0.62, 0.33, 0.045), 0.15, glow=0.16, edge=(0.8, 0.5, 0.12), var=0.3)
ALA_V = Mat((0.40, 0.48, 0.36), 0.12, edge=(0.6, 0.68, 0.5), glow=0.05, var=0.25)
C0 = V(8, 0, 4)


def g2(u, y, z, a, b): return math.exp(-((u[1] - y) / a) ** 2 - ((u[2] - z) / b) ** 2) if u[0] > 0 else 0.0
def collo(p, r=6.5):
    for i in range(4): cyl(p, LACCA, (-3.5 + 2.2 * i, 0, -8 + 1.9 * i), (-0.9 + 2.2 * i, 0, -5.8 + 1.9 * i), r * (1 + 0.05 * i), r * 0.94, 24, 0.3)
def cranio(p, r=(13.5, 10.6, 9.6), mat=LACCA, c=C0): ball(p, mat, c, r, None, 40, 28, lambda u: 1 + 0.05 * abs(u[1]) * math.sin(u[0] * 9) + 0.05 * math.exp(-(u[1] / 0.10) ** 2) * (u[2] > 0) - 0.07 * (g2(u, 0.55, 0.20, 0.24, 0.24) + g2(u, -0.55, 0.20, 0.24, 0.24)))
def mandibole(p, x=17, y=5, z=-2, L=11, r=1.9, mat=OSSO): [loft(p, mat, spline([V(x, s * y, z), V(x + L * 0.5, s * (y + 2.6), z - 1.5), V(x + L, s * 1.4, z - 2.4)], 22), r * (1 - np.linspace(0, 1, 22)) ** 0.7 + 0.08, (0, 0, 1), 12) for s in SY]
def palpi(p, x=17, z=-4): [tube(p, TEND, [(x, s * k, z), (x + 3, s * (k + 1), z - 3), (x + 2.4, s * k * 0.8, z - 6.5)], 0.9, 0.35, 8, 12) for s in SY for k in (2, 4)]
def coppie(p, c, r, d, mat=OCCHI): c, d = V(*c), unit(V(*d)); cyl(p, LACCA_C, c - d * r * 0.7, c + d * r * 0.1, r * 1.22, r * 1.1, 20, 0.3); ball(p, mat, c + d * r * 0.1, r, seg=18, ring=12)


# ---------------------------------------------------------------- teste
def t_cervo():
    p = Pezzo(); collo(p); cranio(p); mandibole(p); palpi(p); [coppie(p, (14.5, s * 8.2, 7), 3.2, (0.6, s, 0.35)) for s in SY]
    for s in SY:
        P = spline([V(4, s * 5.4, 11), V(-1, s * 13, 21), V(2, s * 21, 31), V(9, s * 21.5, 42)], 40); loft(p, OSSO, P, np.linspace(2.6, 0.12, 40) * (1 + 0.08 * np.sin(np.linspace(0, 60, 40))), (0.2, 1, 0.1), 12)
        for i, d, L in ((8, (0.9, 0.1, 0.6), 12), (18, (0.5, 0.7, 0.75), 13), (27, (-0.6, 0.35, 0.8), 11), (33, (0.75, -0.55, 0.5), 8)): corno(p, P[i], (d[0], s * d[1], d[2]), L, 1.55 - i * 0.02, (0, 0, 0.25))
    return p


def t_occhi():
    p = Pezzo(); collo(p); cranio(p, (12.8, 11.4, 11.2)); palpi(p, 18, -4); mandibole(p, 17, 4, -3, 7, 1.4); rg = np.random.RandomState(5); messi = []
    for k in range(600):
        d = unit(rg.normal(size=3) + V(0.7, 0, 0.35)); r = rg.choice((4.4, 3.2, 2.3, 1.6)) if len(messi) < 6 else rg.choice((2.3, 1.6, 1.2)); q = C0 + d * V(12.6, 11.2, 11.0)
        if d[0] < -0.45 or d[2] < -0.35 or any(np.linalg.norm(q - a) < (r + b) * 1.12 for a, b in messi): continue
        messi.append((q, r)); coppie(p, q, r, d / V(1, 0.9, 0.9), (OCCHI, OCCHI_V, OCCHI)[len(messi) % 3])
        if len(messi) >= 26: break
    return p


def t_mantide():
    p = Pezzo(); collo(p, 5.6); loft(p, LACCA_C, spline([V(-4, 0, 9), V(4, 0, 8), V(12, 0, 3), V(20, 0, -5), V(23, 0, -9)], 26), np.stack([np.interp(np.linspace(0, 1, 26), [0, 0.3, 0.7, 1], [2.5, 7.4, 5.4, 1.6]), np.interp(np.linspace(0, 1, 26), [0, 0.3, 0.7, 1], [4, 11.5, 6, 1.8])], 1), (0, 0, 1), 28, 2.3)
    for s in SY:
        ball(p, OCCHI_V, (6, s * 11.8, 10.5), (5.0, 4.4, 6.4), rot(0, s * 25, s * -28), 26, 18); anello(p, LACCA, (6, s * 9.4, 9.4), 5.0, (0.1, s, 0.5), 0.9); ball(p, BUIO, (9.8, s * 14.2, 11), 0.9, seg=8, ring=6)
        tube(p, LACCA, [(12, s * 2.4, 9), (18, s * 7, 20), (12, s * 16, 33), (0, s * 22, 38)], 0.75, 0.16, 8, 32); loft(p, OSSO, spline([V(19.5, s * 3, -5), V(23, s * 4, -9.5), V(22, s * 0.8, -13)], 14), np.linspace(1.3, 0.1, 14), (1, 0, 0), 9)
    for y in (-3, 0, 3): ball(p, OCCHI, (13.2, y, 9.5 - abs(y) * 0.2), 0.95, seg=10, ring=8)
    return p


def t_mandibole():
    p = Pezzo(); collo(p, 7.2); cranio(p, (12.6, 12.4, 9.8), LACCA); shell(p, LACCA_C, C0, (13.2, 13.0, 10.4), (-110, 110), (18, 78), 1.2, OSSO, 0.5, 26, 12)
    for s in SY:
        P = spline([V(15, s * 9, 0), V(25, s * 17.5, -1), V(36, s * 13, -3), V(40, s * 3.4, -4.4)], 40); loft(p, OSSO, P, np.stack([np.linspace(4.2, 0.2, 40), np.linspace(3.2, 0.15, 40)], 1), (0, 0, 1), 16)
        for i in range(12, 34, 5): d = unit(V(-0.1, -s, 0) + unit(P[i + 1] - P[i - 1]) * 0.35); corno(p, P[i], d, 5.2 - i * 0.08, 1.4, (0, 0, 0))
        [coppie(p, q, r, d) for q, r, d in (((14, s * 8.8, 8.6), 2.8, (0.6, s * 0.7, 0.6)), ((9, s * 10.6, 9.4), 1.7, (0.2, s, 0.7)))]
    palpi(p, 18, -5); return p


def t_rinoceronte():
    p = Pezzo(); collo(p, 7.4); cranio(p, (13.5, 12.2, 10.2)); shell(p, LACCA, (6, 0, 4), (13.8, 13.8, 12.6), (30, 330), (0, 82), 1.4, OSSO, 0.6, 32, 14)
    P = spline([V(17, 0, 6), V(27, 0, 10), V(34, 0, 21), V(34, 0, 35)], 44); loft(p, OSSO, P, np.linspace(4.8, 1.3, 44) * (1 + 0.05 * np.sin(np.linspace(0, 70, 44))), (0, 1, 0), 18); [corno(p, P[-2], (0.1, s * 0.75, 0.7), 7.5, 1.35, (0, 0, 0)) for s in SY]
    corno(p, (3, 0, 15), (0.55, 0, 0.9), 15, 3.0, (0.12, 0, 0.3)); [corno(p, (0, s * 11, 8), (0.1, s, 0.55), 9, 2.0) for s in SY]; [coppie(p, (15, s * 9, 4.6), 2.5, (0.7, s, 0.1)) for s in SY]; palpi(p); return p


def t_falena():
    p = Pezzo(); collo(p, 6.0); cranio(p, (11.4, 10.6, 10.2), FALENA); rg = np.random.RandomState(3)
    for k in range(150):
        d = unit(rg.normal(size=3) + V(-0.4, 0, 0.1)); q = C0 + d * V(11, 10.2, 9.8)
        if d[0] < 0.55: tube(p, FALENA, [q, q + d * 2.6 + V(-1.4, 0, 0), q + d * 4.0 + V(-3.6, 0, -1.2)], 0.95, 0.12, 5, 5)
    for s in SY:
        coppie(p, (12.4, s * 7.6, 5.6), 5.0, (0.7, s * 0.8, 0.1), OCCHI); P = spline([V(11, s * 3, 13), V(16, s * 9, 23), V(13, s * 18, 34), V(5, s * 24, 41)], 44); loft(p, OSSO, P, np.linspace(0.8, 0.15, 44), (1, 0, 0), 7)
        for i in range(4, 43, 2): L = 7.0 * math.sin(PI * (i + 3) / 48) + 0.8; t = unit(P[i] - P[i - 1]); n = unit(np.cross(t, V(1, 0, 0))); [tube(p, FALENA, [P[i], P[i] + n * q * L * 0.6 + t * L * 0.25, P[i] + n * q * L + t * L * 0.75], 0.34, 0.10, 5, 5) for q in SY]
    a = np.linspace(0, 4.4 * PI, 40); tube(p, TEND, [V(17.5, 0, 0)] + [V(20.5 + (3.4 - 0.2 * t) * math.sin(t), 0, -4.5 + (3.4 - 0.2 * t) * math.cos(t)) for t in a], 0.75, 0.3, 8, 90); return p


def t_preda():
    p = Pezzo(); collo(p); c = V(8, 0, 6)
    ball(p, OSSO, c + V(-1, 0, 1), (11.4, 10.2, 10.0), None, 48, 34, lambda u: 1 - 0.26 * (g2(u, 0.46, 0.05, 0.20, 0.20) + g2(u, -0.46, 0.05, 0.20, 0.20)) + 0.06 * (g2(u, 0.45, 0.34, 0.24, 0.07) + g2(u, -0.45, 0.34, 0.24, 0.07)))
    loft(p, OSSO, [V(14, 0, 4), V(20, 0, 2), V(27, 0, 0), V(30.5, 0, -0.6)], [(5.4, 6.4), (3.9, 4.6), (2.9, 3.4), (1.6, 2.2)], (0, 0, 1), 22, 2.6); [ball(p, BUIO, (28.4, s * 1.5, 1.7), (1.5, 0.9, 1.1), seg=10, ring=8) for s in SY]
    for s in SY:
        ball(p, OCCHI_V, (14.9, s * 5.0, 7.6), 1.7, seg=12, ring=8); [loft(p, OSSO, [V(16 + 2 * i, s * (4.8 - 0.3 * i), -0.8), V(16.3 + 2 * i, s * (4.7 - 0.3 * i), -3.6 - (2.6 if i == 5 else 0))], [(0.8, 0.7), (0.12, 0.12)], (1, 0, 0), 7) for i in range(7)]
        tube(p, OSSO, [(1, s * 8.4, 1), (10, s * 8.2, -5.4), (20, s * 4.6, -7.0), (28, s * 1.6, -6.4)], 1.8, 1.1, 10, 26); [loft(p, OSSO, [V(17 + 2.1 * i, s * (5.4 - 0.45 * i), -5.8), V(17 + 2.1 * i, s * (5.2 - 0.45 * i), -3.4)], [(0.7, 0.6), (0.1, 0.1)], (1, 0, 0), 6) for i in range(5)]
        tube(p, TEND, [(2, s * 8, 3), (6, s * 9.2, -0.5), (10, s * 8.0, -5)], 1.5, 0.9, 8, 14); corno(p, (1, s * 7, 13), (-0.55, s * 0.5, 0.8), 15, 2.4, (-0.3, 0, 0.1))
    return p


def fungo(p, o, d, h, r, mat=FUNGO, punti=True, seme=0):
    o, d = V(*o), unit(V(*d)); u = unit(np.cross(d, V(0.3, 1, 0.1))); R = np.stack([u, np.cross(d, u), d], 1); c = o + d * h; loft(p, GAMBO, spline([o, o + d * h * 0.5 + u * h * 0.06, c], 10), np.linspace(r * 0.30, r * 0.22, 10), (1, 0.1, 0), 12)
    shell(p, mat, c - d * r * 0.10, (r, r, r * 0.72), (0, 360), (-4, 90), r * 0.10, None, 0.4, 26, 10, R); [grid_plate(p, GAMBO, lambda a, b, t=t: (c + R @ V(math.cos(t) * r * (0.24 + 0.68 * a), math.sin(t) * r * (0.24 + 0.68 * a), -r * 0.02 + r * 0.22 * b * (1 - a) + r * 0.03), R @ V(-math.sin(t), math.cos(t), 0)), 4, 3, 0.22) for t in np.linspace(0, 2 * PI, 14, endpoint=False)]
    if punti: rg = np.random.RandomState(seme); [ball(p, GAMBO, c - d * r * 0.10 + R @ (V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), 0.72 * math.sin(e)) * r * 1.04), r * rg.uniform(0.07, 0.13), seg=8, ring=6) for a, e in zip(rg.uniform(0, 6.28, 9), rg.uniform(0.35, 1.4, 9))]


def t_fungo():
    p = Pezzo(); collo(p); cranio(p, (12.4, 10.4, 9.4), GAMBO); [coppie(p, (16.0, s * 6.8, 5), 2.5, (1, s * 0.75, 0.1), OCCHI_V) for s in SY]; mandibole(p, 17, 4, -2, 6, 1.3, GAMBO); fungo(p, (6, 0, 9), (0.02, 0, 1), 9.5, 20, FUNGO, True, 2)
    [fungo(p, q, d, h, r, FUNGO, True, i) for i, (q, d, h, r) in enumerate((((-2, 8, 6), (-0.4, 0.9, 0.35), 6, 4.6), ((-3, -7.6, 3), (-0.5, -0.9, 0.3), 5, 3.8), ((3, -10, 1), (0, -1, 0.15), 4, 2.8)))]; return p


def t_sanguisuga():
    p = Pezzo(); collo(p, 7.0); P = spline([V(-3, 0, 3), V(4, 0, 6.5), V(12, 0, 6), V(20, 0, 2)], 40); loft(p, TEND, P, np.interp(np.linspace(0, 1, 40), [0, 0.4, 0.8, 1], [6.5, 10.4, 9.4, 11.4]) * (1 + 0.045 * np.sin(np.linspace(0, 80, 40))), (0, 1, 0), 30)
    a = unit(P[-1] - P[-3]); c = P[-1]; R = np.stack([unit(np.cross(V(0, 1, 0), a)), V(0, 1, 0), a], 1); anello(p, CARNE, c + a * 0.6, 10.2, a, 2.0, 12, 40); cyl(p, BUIO, c, c + a * 0.5, 9.0, None, 30)
    for f, (r, n, L) in enumerate(((8.8, 20, 4.4), (6.4, 15, 3.8), (4.0, 10, 3.2))): [loft(p, OSSO, [q, q + a * L * 0.5 - d * L * 0.25, q + a * L * 0.35 - d * L * 0.9], [(0.85, 0.6), (0.55, 0.4), (0.05, 0.05)], tuple(np.cross(a, d)), 7) for q, d in corona(c + a * 0.7, r, a, n, f * 0.2)]
    [ball(p, OCCHI, (7 + 3.4 * i, s * (6.6 - 0.3 * i), 12.6 - 0.8 * i), 1.15, seg=10, ring=8) for s in SY for i in range(4)]; return p


def t_cresta():
    p = Pezzo(); collo(p); cranio(p); mandibole(p, 17, 5, -2, 9, 1.8); palpi(p); [coppie(p, (14.8, s * 8, 6), 2.9, (0.7, s, 0.25), OCCHI_V) for s in SY]
    for f, (y, k) in enumerate(((0, 1.0), (4.6, 0.72), (-4.6, 0.72))):
        for i in range(7): t = i / 6; o = V(17 - 21 * t, y, 11.4 - 5 * (t - 0.4) ** 2 - abs(y) * 0.25); corno(p, o, (0.35 - 1.1 * t, y * 0.09, 1), (12 + 15 * math.sin(t * 2.4)) * k, 1.8 * k + 0.3, (-0.16, 0, 0.12))
    [corno(p, (-1, s * 9.6, 3 - 3 * i), (-0.8, s * 0.8, 0.1 - 0.3 * i), 9 - 1.5 * i, 1.4) for s in SY for i in range(3)]; return p


# ---------------------------------------------------------------- spalle (la destra)
def gobba(p, mat=LACCA, r=9.5): shell(p, mat, (0, 1.5, -3.5), (r * 1.1, r * 0.95, r * 0.78), (-80, 260), (22, 90), 1.3, OSSO, 0.45, 26, 9)


def s_aculei():
    p = Pezzo(); gobba(p); rg = np.random.RandomState(2)
    for i in range(17): a = rg.uniform(-0.9, 4.0); e = rg.uniform(0.55, 1.5); d = V(math.cos(a) * math.cos(e), abs(math.sin(a) * math.cos(e)) + 0.12, math.sin(e)); o = V(0, 1.5, -3.5) + d * V(9.6, 8.4, 6.8); corno(p, o, unit(d + V(-0.15, 0.3, 0.1)), rg.uniform(9, 21), rg.uniform(0.8, 1.6), (0, 0, 0.1))
    return p


def s_lumaca():
    p = Pezzo(); gobba(p, PELLE); t = np.linspace(0, 1, 90); a = t * 2 * PI * 2.6; r = 11.0 * (1 - t) ** 1.15 + 0.4; P = np.stack([r * np.cos(a), 7 + 5.0 * t, 12 + r * np.sin(a)], 1); loft(p, CARAP, P, 5.4 * (1 - t) ** 1.05 + 0.5, (0, 1, 0), 20, 2.0, lambda u, th: 1 + 0.05 * np.sin(u * 260) * np.ones_like(th))
    [tube(p, PELLE, [(9, 3 + 2 * s, 3), (15, 4 + 4 * s, 7), (17, 4 + 5 * s, 12)], 0.9, 0.5, 8, 12) for s in SY]; [ball(p, OCCHI, (17, 4 + 5 * s, 12.6), 1.1, seg=10, ring=8) for s in SY]; return p


def s_sacche():
    p = Pezzo(); gobba(p, TEND)
    for (x, y, z), r, i in (((0, 6, 9), 7.0, 0), ((-8.5, 4, 5.5), 5.0, 1), ((8.5, 4.5, 5), 4.7, 2), ((-2, 12, 3.5), 4.4, 3), ((5, 1, 13.5), 3.8, 4), ((5.5, 11.5, 6.5), 3.2, 5)): ball(p, PELLE, (x, y, z), (r, r, r * 1.08), None, 22, 16, lambda u, i=i: 1 + 0.035 * math.sin(u[0] * 8 + i) * math.sin(u[1] * 7)); ball(p, ACIDO, V(x, y, z) + V(0, 0.3, 0.62) * r, (r * 0.52, r * 0.52, r * 0.42), seg=14, ring=10); [tube(p, TEND, [V(x, y, z) + V(math.cos(a + j * 0.2) * math.sin(w), math.sin(a + j * 0.2) * math.sin(w), 1.08 * math.cos(w)) * r * 1.02 for j, w in enumerate((2.4, 1.8, 1.2, 0.7))], 0.4, 0.14, 6, 12) for a in np.linspace(0, 6.28, 6)[:-1]]
    return p


def s_zampette():
    p = Pezzo(); gobba(p, LACCA_C)
    for i in range(7): x = -9 + 3 * i; k = 1 - 0.05 * abs(i - 3); a = V(x, 4, 4.6); b = V(x * 1.25, 13 * k, 12.5 * k); c = V(x * 1.4, 19 * k, 1 + 0.6 * i); loft(p, LACCA, spline([a, (a + b) / 2 + V(0, -0.6, 1.0), b], 12), np.linspace(1.5, 1.0, 12), (1, 0, 0), 10); ball(p, LACCA_C, b, 1.2, seg=10, ring=8); loft(p, OSSO, spline([b, (b + c) / 2 + V(0, 1.4, 0), c], 14), np.linspace(1.0, 0.08, 14), (1, 0, 0), 9)
    return p


def s_occhi():
    p = Pezzo(); gobba(p, PELLE)
    for q, r, d in (((0, 6.5, 7.5), 5.6, (0.35, 0.8, 0.7)), ((-7.5, 4, 5), 3.4, (-0.3, 0.7, 0.8)), ((8, 4.2, 4.6), 3.2, (0.8, 0.6, 0.6)), ((2, 0, 9.4), 2.6, (0.3, 0, 1)), ((-3.6, 11, 2.2), 2.4, (0, 1, 0.2)), ((6.5, 10.4, 1.6), 2.0, (0.5, 1, 0.1))):
        d = unit(V(*d)); q = V(*q); ball(p, OSSO, q, r, seg=22, ring=16); ball(p, OCCHI_V, q + d * r * 0.62, r * 0.56, seg=16, ring=10); ball(p, BUIO, q + d * r * 1.04, r * 0.24, seg=10, ring=8); u = unit(np.cross(d, V(0.2, 0.1, 1))); shell(p, TEND, q, r * 1.07, (-95, 95), (22, 88), 0.5, None, 0.3, 16, 8, np.stack([d, u, np.cross(d, u)], 1))
    return p


def s_chela():
    p = Pezzo(); gobba(p, CHELA); cyl(p, CHELA, (0, 4, 4), (1, 9, 9), 3.4, 3.0, 18); ball(p, CHELA, (4, 13, 12), (10.5, 6.0, 6.6), rot(24, 22, 0), 28, 20, lambda u: 1 + 0.03 * math.sin(u[0] * 14) * math.sin(u[2] * 11))
    for z, k in ((3.2, 1), (-2.4, -1)):
        P = spline([V(11, 16, 15 + z), V(18, 18.5, 18 + z + 4.0 * k), V(25, 20, 18.5 + z * 0.3)], 26); loft(p, CHELA, P, np.stack([np.linspace(3.6, 0.3, 26), np.linspace(2.8, 0.25, 26)], 1), (0, 0, 1), 14); [ball(p, OSSO, P[i] + V(0, 0, -k * (3.0 - i * 0.10)), 0.9, seg=8, ring=6) for i in range(5, 21, 4)]
    [corno(p, (x, 15 + x * 0.4, 18 + x * 0.35), (0, 0.5, 1), 4, 1.0, (0, 0, 0)) for x in (-2, 3, 8)]; return p


def s_muschio():
    p = Pezzo(); shell(p, CARAP, (0, 1.5, -3.5), (10.6, 9.4, 8.0), (-80, 260), (22, 90), 1.6, None, 0.4, 28, 10); rg = np.random.RandomState(9)
    for i in range(95): a = rg.uniform(0, 6.28); e = rg.uniform(0.45, 1.5); d = V(math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)); o = V(0, 1.5, -3.5) + d * V(10.4, 9.2, 8.4); ball(p, MUSCO, o, rg.uniform(1.0, 2.3), None, 8, 6)
    for i in range(12): y = rg.uniform(3, 9); x = rg.uniform(-8, 8); tube(p, MUSCO, [(x, y, 3), (x * 1.1, y + 5, 0), (x * 1.1 + rg.uniform(-1, 1), y + 5.6, -rg.uniform(7, 15))], 0.75, 0.2, 6, 10)
    [fungo(p, q, d, h, r, FUNGO, True, 4) for q, d, h, r in (((-3, 5, 4), (-0.1, 0.3, 1), 8, 4.6), ((4.5, 4, 4), (0.3, 0.2, 1), 5.5, 3.2), ((1, 9, 2), (0.1, 0.8, 0.8), 4.5, 2.5))]; return p


def s_costole():
    p = Pezzo(); tube(p, OSSO, [(-13, 1, 6), (0, 1, 8.6), (13, 1, 6)], 2.0, 1.5, 12, 26); [ball(p, OSSO, (x, 0.6, 8.8 - x * x * 0.015 + 1.0), (1.7, 1.6, 2.6), seg=10, ring=8) for x in np.arange(-11, 12, 3.7)]
    for i in range(6): x = -11 + 4.4 * i; k = 1 - 0.06 * abs(i - 2.5); loft(p, OSSO, spline([V(x, 2, 7.6), V(x * 1.05, 10 * k, 9.4 * k), V(x * 1.1, 15.5 * k, 1), V(x * 1.02, 13.4 * k, -9 * k)], 26), np.stack([np.linspace(1.7, 0.7, 26), np.linspace(1.0, 0.5, 26)], 1), (1, 0, 0), 11)
    [tube(p, TEND, [(-11 + 4.4 * i, 8, 8.8), (-8.8 + 4.4 * i, 9, 7.6), (-6.6 + 4.4 * i, 8, 8.8)], 0.55, 0.55, 6, 8) for i in range(5)]; return p


def s_alveare():
    p = Pezzo(); gobba(p, CARAP)
    for i, (r, z) in enumerate(((7.6, 4), (9.4, 7.4), (9.8, 11), (8.6, 14.6), (6.0, 17.8), (3.0, 20.2))): ring_tube(p, GAMBO if i % 2 else FALENA, [V(r * math.cos(a), 5 + r * 0.86 * math.sin(a), z) for a in np.linspace(0, 6.283, 34, endpoint=False)], 2.4, 10)
    ball(p, FALENA, (0, 5, 11.5), (8.6, 7.4, 9.4), seg=22, ring=14)
    for i in range(26): a = 0.2 + i * 0.62; z = 6 + (i * 5 % 12); r = 10.6 - 0.05 * (z - 10) ** 2; d = V(math.cos(a), 0.86 * math.sin(a), 0); q = V(0, 5, z) + d * r; cyl(p, GAMBO, q, q + d * 1.6, 1.9, 1.75, 6); cyl(p, MIELE, q + d * 1.2, q + d * 1.75, 1.3, None, 6)
    [tube(p, MIELE, [(x, 5 + y, 5), (x * 1.05, 5.4 + y, 1), (x * 1.02, 5.2 + y, -4 - abs(x) * 0.3)], 0.9, 1.2, 8, 10) for x, y in ((-5, 7.4), (1, 9), (6, 6.6))]; return p


def s_ragnatela():
    p = Pezzo(); gobba(p, LACCA); R = [(V(0, 3, 4), V(math.cos(a) * 17, 6 + abs(math.sin(a)) * 7, 11 + 11 * math.sin(a))) for a in np.linspace(-0.35, PI + 0.35, 8)]
    for a, b in R: loft(p, OSSO, spline([a, (a + b) / 2 + V(0, 1.6, 1), b], 14), np.linspace(1.1, 0.35, 14), (0, 1, 0), 8)
    for t in np.linspace(0.36, 0.97, 7):
        for i in range(7): f = lambda k: R[k][0] + (R[k][1] - R[k][0]) * t; m = (f(i) + f(i + 1)) / 2 + V(0, -0.8, -1.0 * t); tube(p, SETA, [f(i), m, f(i + 1)], 0.30, 0.30, 6, 8)
    ball(p, LACCA_C, (3.5, 10.2, 13), (2.0, 1.6, 2.8), seg=14, ring=10); [tube(p, LACCA_C, [(3.5, 10.2, 13), (3.5 + 3.4 * math.cos(a), 11.6, 13 + 3.4 * math.sin(a)), (3.5 + 5.2 * math.cos(a), 10, 13 + 5.6 * math.sin(a))], 0.4, 0.14, 6, 8) for a in np.linspace(0.3, 6.0, 8)]; return p


# ---------------------------------------------------------------- schiena (sopra l'origine, verso -X)
def d_elitre():
    p = Pezzo()
    for s in SY:
        def fn(u, w, s=s): x = 9 - 62 * w; k = math.sin(min(1, w * 1.25 + 0.16) * PI * 0.5) * (1 - 0.72 * max(0, w - 0.62) / 0.38); y = (1.4 + 18 * u * k + 9 * w); z = 4 + 13 * math.sin(w * 2.3 + 0.2) * (1 - 0.72 * u * u) + 10 * w; return V(x, s * y, z), unit(V(-0.25, s * (0.2 + 0.9 * u), 1.0 - 0.3 * u))
        grid_plate(p, LACCA_C, fn, 22, 36, 1.3, OSSO, 0.55, 0.0, lambda u, w: 0.80 + 0.28 * abs(math.sin(u * 15)))
        def al(u, w, s=s): x = -4 - 66 * w; y = 3 + 15 * w + 15 * u * math.sin(w * 2.6 + 0.3); return V(x, s * y, 3.4 + 9.5 * w - 1.6 * u), V(0, 0, 1)
        grid_plate(p, ALA_V, al, 12, 24, 0.25, LACCA, 0.3)
    ball(p, LACCA, (6, 0, 4), (6, 9, 5), seg=22, ring=14); return p


def d_covata():
    p = Pezzo(); shell(p, TEND, (-10, 0, -4), (22, 17, 9), (0, 360), (18, 90), 1.6, None, 0.4, 30, 10); rg = np.random.RandomState(6)
    for i, (x, y, r) in enumerate(((-4, -6, 6.2), (-5, 7, 6.6), (-15, 0, 7.8), (-17, -11, 5.2), (-17, 11.5, 5.0), (-26, -5, 5.4), (-26, 6.4, 5.0), (4, 0.6, 4.8), (-9, -14, 4.0), (-8, 15, 3.8))): uovo(p, V(x, y, 3.4 - abs(y) * 0.15), V(0, y * 0.03, 1), r, i)
    return p


def alain(p, a, tip, w, mat, nerv=LACCA, n=9, pieno=1.0):
    """Un'ala d'insetto: la membrana e le nervature."""
    a, tip = V(*a), V(*tip); d = tip - a; L = np.linalg.norm(d); d = d / L; t = unit(np.cross(d, unit(V(0.1, 0, 1)) if abs(d[2]) < 0.8 else V(1, 0, 0))); up = np.cross(t, d); fn = lambda u, v: (a + d * L * v + t * w * (u - 0.35) * (math.sin(min(1, v * 1.2 + 0.05) * PI * 0.85) ** 0.6 * pieno + 0.05) + up * (1.2 * math.sin(v * 3 + u * 2)), up)
    grid_plate(p, mat, fn, 14, 30, 0.28, nerv, 0.42); [tube(p, nerv, [fn(u, v)[0] + up * 0.25 for v in np.linspace(0.02, 0.96, 12)], 0.34, 0.12, 6, 20) for u in (0.2, 0.42, 0.64, 0.82)]; [tube(p, nerv, [fn(u, v)[0] + up * 0.25 for u in np.linspace(0.02, 0.98, 6)], 0.18, 0.18, 5, 8) for v in np.linspace(0.18, 0.88, n)]


def d_libellula():
    p = Pezzo(); ball(p, LACCA_C, (-6, 0, 4), (12, 7, 6), seg=24, ring=16)
    for s in SY: alain(p, (1, s * 4, 7), (-10, s * 56, 25), 15, ALA_V); alain(p, (-11, s * 4, 6), (-30, s * 50, 15), 17, ALA_V)
    return p


def d_scorpione():
    p = Pezzo(); P = spline([V(-4, 0, 2), V(-24, 0, 10), V(-36, 0, 32), V(-28, 0, 56), V(-8, 0, 66)], 80)
    for i in range(8): a, b = P[i * 9 + 1], P[min(79, i * 9 + 10)]; r = 7.4 - 0.55 * i; d = unit(b - a); loft(p, CHELA if i % 2 else CARAP, [a, a + (b - a) * 0.25, a + (b - a) * 0.8, b], [(r * 0.72, r * 0.78), (r, r * 1.1), (r * 0.94, r * 1.02), (r * 0.66, r * 0.7)], (0, 0, 1) if abs(d[2]) < 0.8 else (1, 0, 0), 20); [corno(p, a + (b - a) * 0.6 + unit(np.cross(d, V(0, 1, 0))) * r * 0.85 + V(0, s * r * 0.5, 0), unit(np.cross(d, V(0, 1, 0))) + V(0, s * 0.5, 0), 4.0, 1.0, (0, 0, 0)) for s in SY]
    ball(p, PELLE, P[-3] + V(3, 0, 0), (6.4, 5.4, 5.4), seg=22, ring=16); ball(p, ACIDO, P[-3] + V(3, 0, 3), (3.6, 3.4, 2.6), seg=14, ring=10); loft(p, OSSO, spline([P[-1] + V(6, 0, 0), P[-1] + V(15, 0, 1), P[-1] + V(20, 0, -9)], 22), np.linspace(2.6, 0.08, 22), (0, 1, 0), 12); return p


def d_tartaruga():
    p = Pezzo(); ball(p, CARAP, (-14, 0, 2), (30, 24, 17), None, 46, 26, lambda u: 1 if u[2] > -0.05 else 0.72); ring_tube(p, OSSO, [V(-14 + 31.5 * math.cos(a), 25.4 * math.sin(a), 1.4) for a in np.linspace(0, 6.283, 48, endpoint=False)], 1.9, 10)
    C = [(0, 0), (0.40, 0), (-0.40, 0)] + [(0.22 + 0.42 * k, s * 0.46) for s in SY for k in (0, -1)] + [(0.68, 0.0), (-0.70, 0.0)] + [(x, s * 0.74) for s in SY for x in (0.40, 0, -0.40)]
    for i, (a, b) in enumerate(C): q = V(a, b, math.sqrt(max(0.02, 1 - a * a - b * b))); n = unit(q / V(30, 24, 17)); c = V(-14, 0, 2) + q * V(30, 24, 17); u = unit(np.cross(n, V(0, 1, 0))); [cyl(p, m, c - n * 1.2, c + n * h, r, r * 0.72, 6) for m, h, r in ((LACCA_C, 1.3, 6.2 if i < 7 else 4.6), (CARAP, 2.4, 3.8 if i < 7 else 2.8))]; i % 3 or corno(p, c + n * 2, n, 7, 1.7, (-0.1, 0, 0))
    return p


def d_ragno():
    p = Pezzo(); ball(p, LACCA, (-7, 0, 4), (13, 9, 7), None, 28, 20); [ball(p, OCCHI_V, (-16.5, s * 3, 7), 1.4, seg=10, ring=8) for s in SY]
    for s in SY:
        for i in range(4): a = V(1 - 5 * i, s * 7, 6); k = V(4 - 11 * i, s * (28 - 1.5 * i), 32 + 3 * i); e = V(4 - 15 * i, s * (47 - 2 * i), 6 + 10 * i); loft(p, LACCA, spline([a, (a + k) / 2 + V(0, s * 1.5, 2), k], 18), np.linspace(2.5, 1.5, 18), (1, 0, 0), 12); ball(p, LACCA_C, k, 2.0, seg=12, ring=10); loft(p, LACCA_C, spline([k, (k + e) / 2 + V(0, s * 3, 1), e], 20), np.linspace(1.7, 0.1, 20), (1, 0, 0), 11); [corno(p, k + (e - k) * t, V(0, s, 0.6), 3.4, 0.55, (0, 0, 0)) for t in (0.2, 0.4, 0.6)]
    return p


def d_falena():
    p = Pezzo(); ball(p, FALENA, (-5, 0, 4), (11, 8, 6), None, 26, 18)
    for s in SY:
        for (a, tip, w, m) in (((2, s * 4, 7), (-20, s * 46, 39), 36, 1.0), ((-9, s * 4, 6), (-42, s * 34, 13), 31, 1.0)):
            a, tip = V(*a), V(*tip); d = unit(tip - a); L = np.linalg.norm(tip - a); t = unit(np.cross(d, V(0.35, 0, 1))) * -s; up = unit(np.cross(d, t)); up = up if up[2] > 0 else -up
            fn = lambda u, v: (a + d * L * v * (1 - 0.10 * math.sin(u * PI * 5) * (v > 0.85)) + t * w * (u - 0.22) * (0.10 + 0.90 * v ** 0.75) * (1 - 0.35 * max(0, v - 0.75) / 0.25) + up * (1.6 * math.sin(v * 2.6 + u)), up); grid_plate(p, FALENA, fn, 24, 30, 0.5, CARAP, 0.6, 0, lambda u, v: 0.78 + 0.35 * (0.5 + 0.5 * math.sin(v * 22 + math.sin(u * 5))))
            [tube(p, CARAP, [fn(u, v)[0] + up * 0.45 for v in np.linspace(0.03, 0.95, 10)], 0.55, 0.2, 6, 16) for u in (0.12, 0.32, 0.55, 0.78)]
            c = fn(0.52, 0.66)[0]; [cyl(p, q, c + up * (0.2 + h), c + up * (0.7 + h), r, None, 26) for q, r, h in ((OSSO, 6.4, 0), (BUIO, 5.0, 0.25), (MIELE, 3.4, 0.5), (BUIO, 1.7, 0.75))]
    return p


def d_spina():
    p = Pezzo(); P = spline([V(11, 0, 4), V(-2, 0, 7), V(-18, 0, 6), V(-34, 0, 10), V(-46, 0, 20)], 60)
    for i in range(11): q = P[i * 5 + 3]; d = unit(P[i * 5 + 5] - P[i * 5 + 1]); k = 1 - 0.055 * i; cyl(p, OSSO, q - d * 2.0, q + d * 2.0, 3.4 * k, 3.1 * k, 16, 0.3); up = unit(np.cross(d, V(0, 1, 0))); up = up if up[2] > 0 else -up; corno(p, q + up * 2.4, up + V(-0.35, 0, 0), (12 + 9 * math.sin(i * 0.33)) * k, 1.9 * k, (-0.16, 0, 0)); [corno(p, q + V(0, s * 2.6 * k, 0), V(-0.45, s, 0.22), 8.5 * k, 1.35 * k, (-0.1, 0, -0.1)) for s in SY]
    [tube(p, TEND, P[2:56:9] + V(0, s * 2.7, -0.8), 0.8, 0.5, 7, 40) for s in SY]; return p


def d_bozzolo():
    p = Pezzo(); ball(p, SETA, (-12, 0, 13), (22, 13.5, 13), None, 40, 28, lambda u: 1 + 0.035 * math.sin(u[0] * 19 + 5 * u[1]) + 0.03 * math.sin(u[1] * 15 - u[2] * 9)); ball(p, ACIDO, (-10, 0, 20.4), (11, 6.4, 6.2), seg=20, ring=14); ball(p, LARVA, (-9, 0, 22.4), (8.6, 3.6, 4.9), None, 22, 16, lambda u: 1 + 0.08 * math.sin(u[0] * 16)); rg = np.random.RandomState(12)
    for i in range(22): a = rg.uniform(0, 6.28); t = rg.uniform(-0.75, 0.75); P = [V(-12, 0, 13) + V(22 * (t + 0.10 * j - 0.3) * 1.0, 13.8 * math.cos(a + j * 0.5) * math.sqrt(max(0.05, 1 - (t + 0.10 * j - 0.3) ** 2)), 13.3 * math.sin(a + j * 0.5) * math.sqrt(max(0.05, 1 - (t + 0.10 * j - 0.3) ** 2))) for j in range(6)]; P[-1][2] > -20 and tube(p, SETA, P, 0.42, 0.25, 6, 20)
    return p


def d_tentacoli():
    p = Pezzo(); ball(p, TEND, (-7, 0, 2), (12, 11, 6), None, 26, 18, lambda u: 1 + 0.04 * math.sin(u[0] * 11) * math.sin(u[1] * 9))
    for i, (y, b, c, e) in enumerate(((-6, (-14, -20, 24), (-10, -34, 40), (4, -30, 52)), (6, (-14, 20, 26), (-12, 33, 44), (0, 27, 58)), (-3, (-22, -9, 30), (-30, -16, 50), (-20, -8, 66)), (3, (-24, 10, 26), (-38, 19, 40), (-40, 10, 58)), (-8, (-22, -23, 12), (-36, -38, 16), (-42, -46, 32)), (8, (-22, 23, 12), (-36, 38, 18), (-40, 47, 34)))):
        P = spline([V(-6, y, 4), V(*b), V(*c), V(*e)], 46); r = np.linspace(3.1, 0.35, 46); loft(p, CARNE if i % 2 else TEND, P, r * (1 + 0.04 * np.sin(np.linspace(0, 90, 46))), (0.2, 0.9, 0.1), 14)
        for k in range(5, 44, 3): d = unit(P[k + 1] - P[k - 1]); n = unit(np.cross(d, V(0.9, 0.2, 0.1))); cyl(p, OSSO, P[k] + n * r[k] * 0.8, P[k] + n * r[k] * 1.22, r[k] * 0.46, r[k] * 0.38, 9, 0.3)
    return p


TESTE = [t_cervo, t_occhi, t_mantide, t_mandibole, t_rinoceronte, t_falena, t_preda, t_fungo, t_sanguisuga, t_cresta]
SPALLE = [s_aculei, s_lumaca, s_sacche, s_zampette, s_occhi, s_chela, s_muschio, s_costole, s_alveare, s_ragnatela]
SCHIENE = [d_elitre, d_covata, d_libellula, d_scorpione, d_tartaruga, d_ragno, d_falena, d_spina, d_bozzolo, d_tentacoli]
METALLO = LACCA

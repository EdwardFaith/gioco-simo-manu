# EYE IN THE SKY - (Claude di Simo) LA VEDOVA: il corpo nuovo dei Fnord, scelto da Simo (proposta C, "ma solo le zampe che attaccano
# hanno artigli lunghi"). Niente braccia e niente armi: due falci davanti, sei zampe corte per camminare, il ventre pieno d'acido e uova,
# la filiera della seta, la vela ripiegata sulla schiena. Pezzi staccabili, stesse origini del ragno di prima (V_*):
#   W_Corpo (78 cm da terra)  W_Testa (22,0,+2)  W_Addome (-28,0,+2)  W_PalpoD/S  W_Zampa (anca a 73 cm, va verso +X)
#   W_FalceSu (attacco; va in su e in avanti fino al gomito GOMITO)   W_FalceGiu (origine nel gomito: la lama)
#   W_Falci (le due falci gia' montate, per la folla)
# Uso: blender -b --factory-startup --python Tools/vedova_blender.py -- <cartella fbx> [cartella foto] [nomi... | foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

CHIT = Mat((0.066, 0.080, 0.056), 0.36, 0.10, edge=(0.20, 0.25, 0.16), var=0.35, groove=0.6)
CHIT_C = Mat((0.125, 0.148, 0.098), 0.44, 0.06, edge=(0.28, 0.33, 0.21), var=0.35, groove=0.6)
CARNE = Mat((0.085, 0.060, 0.050), 0.45, 0.0, edge=(0.20, 0.15, 0.12), var=0.3, groove=0.8)
OSSO = Mat((0.36, 0.33, 0.255), 0.34, 0.0, edge=(0.60, 0.56, 0.45), var=0.3, groove=0.6)
ACIDO = Mat((0.36, 0.66, 0.10), 0.12, 0.0, glow=0.30, var=0.25)
ACIDO_V = Mat((0.62, 0.95, 0.24), 0.12, 0.0, glow=0.60, var=0.1)
VENA = Mat((0.22, 0.42, 0.06), 0.15, 0.0, glow=0.10, var=0.25)
MEMB = Mat((0.13, 0.155, 0.085), 0.35, 0.0, edge=(0.24, 0.28, 0.16), var=0.4, groove=0.5)
OCCHIO = Mat((0.70, 0.92, 0.38), 0.06, 0.0, glow=0.42, var=0.1)
SETA = Mat((0.62, 0.64, 0.60), 0.4, 0.0, var=0.1)
SY = (-1, 1)


def peli(p, P, num, lun, seme, mat=CHIT_C, r=0.34, giu=0.35):
    """Setole rigide sparse attorno a una curva."""
    rng = np.random.RandomState(seme); P = np.asarray(P)
    for k in range(num):
        i = rng.randint(1, len(P) - 1); d = unit(P[i + 1] - P[i - 1]); e = unit(np.cross(d, rng.normal(size=3)))
        loft(p, mat, [P[i] + e * lun * 0.25, P[i] + e * lun + d * lun * giu], [r, 0.05], d, 4)


def segmento(p, a, b, ra, rb, mat=CHIT, su=(0, 0, 1), spine=5, seme=0, panc=0.25):
    """Un tratto di zampa: corazza a goccia, cresta di spine sopra, solco di lato, carne alle giunture."""
    a, b = V(*a), V(*b); d = unit(b - a); L = np.linalg.norm(b - a); s = unit(np.cross(d, V(*su))); u = np.cross(s, d)
    t = np.linspace(0, 1, 26); P = np.array([a + (b - a) * q + u * L * 0.035 * math.sin(q * PI) for q in t])
    r = np.interp(t, [0, 0.07, 0.3, 0.8, 0.94, 1], [ra * 0.62, ra, ra * (1 + panc), (ra + rb) / 2, rb * 1.12, rb * 0.62])
    def solchi(q, th): return 1 - 0.13 * np.exp(-((np.abs(np.sin(th)) - 1) / 0.05) ** 2) + 0.12 * np.maximum(0, np.cos(th)) ** 6 - 0.05 * (np.abs(math.sin(q * 34)) < 0.18)
    loft(p, mat, P, np.stack([r * 1.12, r * 0.86], 1), u, 24, disp=solchi)
    for k in range(spine):
        i = int(3 + k * 19 / max(1, spine - 1)); o = P[i] + u * r[i] * 1.05
        loft(p, CHIT_C, [o - u * 1.0, o + u * (r[i] * 0.55 + 1.2) + d * 2.4], [r[i] * 0.30, 0.08], d, 6)
    ball(p, CARNE, a, (ra * 0.86,) * 3, seg=12, ring=8); peli(p, P, 9, ra * 1.9, seme)


def zampa():
    """Zampa per camminare: ginocchio alto, punta corta e tozza a due uncini. Anca nell'origine, il piede a (82,0,-73)."""
    p = Pezzo()
    ball(p, CHIT, (2, 0, 0), (7.4, 6.4, 6.8), seg=20, ring=12)
    segmento(p, (4, 0, 2), (42, 0, 43), 5.2, 4.0, CHIT, (-0.7, 0, 0.7), 6, 1)
    segmento(p, (42, 0, 43), (50, 0, 40), 4.4, 3.8, CHIT_C, (0, 0, 1), 2, 2, 0.1)
    segmento(p, (50, 0, 40), (75, 0, -26), 3.9, 2.5, CHIT, (0.9, 0, 0.4), 6, 3)
    segmento(p, (75, 0, -26), (81, 0, -64), 2.4, 1.9, CHIT_C, (1, 0, 0.1), 3, 4, 0.1)
    for s in SY: loft(p, OSSO, spline([V(81, 0, -63), V(84, s * 1.8, -68.5), V(84.5, s * 3.0, -73)], 8), np.linspace(1.5, 0.25, 8), (1, 0, 0), 8)
    ball(p, CARNE, (81.4, 0, -67), (2.0, 2.0, 2.6), seg=10, ring=7)
    return p


GOMITO = V(34, 0, 44)      # dalla spalla della falce


def falce_su():
    p = Pezzo()
    ball(p, CHIT, (0, 0, 0), (8.2, 7.4, 8.0), seg=22, ring=14)
    segmento(p, (1, 0, 2), GOMITO, 6.6, 5.0, CHIT, (-0.8, 0, 0.6), 7, 11, 0.32)
    shell(p, CHIT_C, (14, 0, 21), (9.2, 8.6, 17), (90, 270), (-52, 62), 1.2, OSSO, 0.45, nu=16, nv=14, R=rot(-38))
    ball(p, CARNE, GOMITO, (4.6, 4.4, 4.6), seg=14, ring=10)
    return p


def falce_giu():
    """L'avambraccio e la lama lunga: origine nel gomito, avanti e in giu'. Il filo sta sotto, coi denti."""
    p = Pezzo()
    segmento(p, (0, 0, 0), (26, 0, -10), 5.0, 5.6, CHIT, (0.3, 0, 1), 4, 21, 0.2)
    shell(p, CHIT_C, (22, 0, -8), (12, 7.6, 8.4), (-180, 180), (8, 80), 1.2, OSSO, 0.4, nu=26, nv=9, R=rot(-20))
    # la lama: 86 cm, a falce, sezione a goccia col filo sotto
    K = spline([V(24, 0, -8), V(48, 0, -7), V(74, 0, -21), V(94, 0, -45), V(103, 0, -72)], 64); n = 64; T = np.gradient(K, axis=0)
    largo = np.interp(np.linspace(0, 1, n), [0, 0.12, 0.35, 0.7, 1], [4.6, 7.0, 7.6, 5.2, 0.15]); spesso = np.interp(np.linspace(0, 1, n), [0, 0.12, 0.6, 1], [3.0, 2.4, 1.5, 0.08])
    prof = [(0.55, 0.0), (0.46, 0.62), (0.16, 1.0), (-0.22, 0.62), (-0.80, 0.16), (-1.0, 0.0), (-0.80, -0.16), (-0.22, -0.62), (0.16, -1.0), (0.46, -0.62)]; m = len(prof); vs = []
    for i in range(n):
        d = unit(T[i]); u = np.cross(V(0, 1, 0), d) * -1; u = u if u[2] > 0 else -u
        dente = 1.0 - (0.20 * (i % 4) / 3 if 12 < i < 46 else 0)
        for a, b in prof: vs.append(K[i] + u * a * largo[i] * (dente if a < -0.5 else 1) + V(0, b * spesso[i], 0))
    F = [(i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j) for i in range(n - 1) for j in range(m)] + [tuple(range(m - 1, -1, -1)), tuple((n - 1) * m + j for j in range(m))]
    vs = np.array(vs); p.add(vs, F, OSSO)
    k = np.clip((np.tile([q[0] for q in prof], n) + 0.15) / 0.6, 0, 1)[:, None] * np.clip(1.25 - np.repeat(np.linspace(0, 1, n), m)[:, None] * 1.1, 0, 1); p.c[-1] = OSSO.col[None] * (1 - k * 0.85) + CHIT.col[None] * k * 0.85     # il dorso scuro, il filo d'osso
    for s in SY:      # la vena d'acido che cola lungo la lama
        loft(p, VENA, [K[i] + V(0, s * (spesso[i] * 0.98), 0) + V(0, 0, 0.9) for i in range(6, 50, 4)], np.linspace(0.75, 0.15, 11), (0, 0, 1), 6)
    for i in (6, 11, 17): loft(p, CHIT_C, [K[i] + V(0, 0, largo[i] * 0.4), K[i] + V(-3.5, 0, largo[i] * 0.5 + 5)], [1.3, 0.1], (0, 1, 0), 6)
    return p


SPALLA = V(17, 11, -2)     # l'attacco delle falci, dal centro del corpo


def gira(g): a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[c, 0, -s], [0, 1, 0], [s, 0, c]])


def falci():
    p = Pezzo()
    for s in SY:
        q = Pezzo(); q.join(falce_su()); q.join(falce_giu(), gira(-6), GOMITO); p.join(q, rot(0, s * 16), SPALLA * V(1, s, 1))
    return p


def corpo():
    """Il torace: scudo a placche, la vela ripiegata, gli attacchi delle zampe."""
    p = Pezzo()
    def scudo(d): return 1 + 0.09 * abs(math.sin(math.atan2(d[1], d[0]) * 4)) * max(0, d[2] + 0.2) - 0.10 * math.exp(-(d[1] / 0.09) ** 2) * max(0, d[2])
    ball(p, CHIT, (0, 0, 2), (27, 20.5, 14.5), None, 56, 30, scudo)
    ball(p, CARNE, (0, 0, -7), (23, 15, 10), None, 28, 14)
    for k in range(4):                                         # le placche sovrapposte del dorso
        X = 14 - 10.5 * k; ry, rz = 20.8 - 1.3 * abs(k - 1.3) ** 1.6, 17.4 - 1.0 * abs(k - 1.3) ** 1.6; A = np.linspace(math.radians(18), math.radians(162), 26); vs = []
        for j, (dx, h) in enumerate(((5.8, -1.6), (3.0, 0.4), (-2.5, 1.3), (-5.6, 1.8), (-5.8, 0.3))):
            for a in A: g = 1 + 0.05 * math.sin(a * 13 + k); vs.append(V(X + dx - 2.5 * math.sin(a) ** 6, (ry + h) * math.cos(a) * g, 2 + (rz + h) * math.sin(a) * g))
        nA = len(A); p.add(np.array(vs), [(j * nA + i, (j + 1) * nA + i, (j + 1) * nA + i + 1, j * nA + i + 1) for j in range(4) for i in range(nA - 1)], CHIT_C if k % 2 else CHIT)
        for i in (4, 8, 13, 17, 21): o = np.array(vs[3 * nA + i]); loft(p, CHIT_C, [o + V(2, 0, -0.8), o + V(-4.5, 0, 3.2) + V(0, 0.12 * o[1], 0)], [1.3, 0.1], (0, 1, 0), 6)
    # le anche
    for a in (50, 92, 138):
        for s in SY:
            q = math.radians(a); o = V(21 * math.cos(q) + 1, s * 17.5 * math.sin(q), -5); d = V(math.cos(q), s * math.sin(q), 0)
            loft(p, CARNE, [o - d * 7, o + d * 1.5], [6.4, 5.6], (0, 0, 1), 16); shell(p, CHIT_C, o - d * 1, (7.6, 7.6, 7.6), (a * s - 80, a * s + 80), (5, 85), 1.0, nu=14, nv=8)
    for s in SY: loft(p, CARNE, [SPALLA * V(1, s, 1) - V(6, s * 2, 0), SPALLA * V(1, s, 1)], [7.6, 6.8], (0, 0, 1), 18)
    # la vela: due membrane ripiegate all'indietro sulla schiena, con le stecche
    for s in SY:
        R0 = V(4, s * 5, 18); dita = [V(-34, s * 9, 34), V(-41, s * 15, 26), V(-43, s * 20, 17), V(-38, s * 23, 9)]
        Q = [spline([R0, (R0 + d) / 2 + V(0, s * 2, 7), d], 14) for d in dita]
        for c in Q: loft(p, CHIT_C, c, np.linspace(1.5, 0.35, 14), (0, 0, 1), 7)
        for a, b in zip(Q[:-1], Q[1:]):
            vs = [];
            for i in range(14):
                for w in np.linspace(0, 1, 5): vs.append(a[i] * (1 - w) + b[i] * w - V(0, 0, 1.5 * math.sin(w * PI) * i / 13) + V(2.5 * math.sin(w * PI) * (i == 13), 0, 0))
            vs = np.array(vs); F = [(i * 5 + j, i * 5 + j + 1, i * 5 + j + 6, i * 5 + j + 5) for i in range(13) for j in range(4)]; k = len(vs); p.add(np.vstack([vs, vs - V(0, 0, 0.4)]), F + [tuple(k + x for x in f[::-1]) for f in F], MEMB)
    return p


def addome():
    """Il ventre gonfio: vescica d'acido con le uova in trasparenza, costole di chitina, la filiera in fondo."""
    p = Pezzo(); C = V(-34, 0, 9); r = V(37, 30, 28)
    loft(p, CARNE, [V(8, 0, -2), V(-2, 0, 1), V(-10, 0, 5)], [6, 7, 13], (0, 0, 1), 20)
    ball(p, ACIDO, C, r, None, 64, 40, lambda d: 1 + 0.02 * math.sin(d[0] * 9) * math.sin(d[1] * 8 + 1) * math.sin(d[2] * 7))
    c = (p.v[-1] - C) / r; sf = (0.5 + 0.5 * np.sin(c[:, 0] * 11 + 2 * np.sin(c[:, 1] * 6)) * np.sin(c[:, 2] * 9 + 1))[:, None]; giu = np.clip(0.55 - 0.75 * c[:, 2:3], 0.12, 1)
    p.c[-1] = (V(0.10, 0.20, 0.035) * (1 - sf) + V(0.34, 0.60, 0.10) * sf) * (0.35 + 0.65 * giu); p.d[-1][:, 0] = (0.05 + 0.26 * giu * (0.4 + 0.6 * sf))[:, 0]
    rng = np.random.RandomState(4)
    for k in range(26):                                        # le uova attaccate sotto la pelle
        a = rng.uniform(-PI, PI); h = rng.uniform(-0.72, 0.20); d = V(math.cos(a) * math.sqrt(1 - h * h), math.sin(a) * math.sqrt(1 - h * h), h)
        if d[0] > 0.72: continue
        ball(p, ACIDO_V, C + d * r * 0.965, (3.4, 3.4, 4.4), None, 12, 8); p.d[-1][:, 0] = 0.34; ball(p, CHIT, C + d * r * 1.045, (1.3, 1.3, 1.7), None, 8, 6)
    for k in range(6):                                         # le costole, larghe sopra e sottili sotto
        x = -0.80 + 0.31 * k; q = math.sqrt(1 - x * x); A = np.linspace(-0.62 * PI, 0.62 * PI, 34); mz = 5.6 if k < 5 else 4.0
        vs = []
        for a in A:
            w = mz * (0.18 + 0.82 * math.cos(a * 0.80) ** 1.5); o = C + V(x * r[0] * 1.02 - 1.5 * math.cos(a), q * r[1] * math.sin(a) * 1.03, q * r[2] * math.cos(a) * 1.04); n = unit(V(x / r[0], q * math.sin(a) / r[1], q * math.cos(a) / r[2]))
            for dx, h in ((-w, -0.6), (-w * 0.9, 1.0), (0, 2.1), (w * 0.8, 0.9), (w, -0.6)): vs.append(o + V(dx, 0, 0) + n * h)
        p.add(np.array(vs), [(i * 5 + j, (i + 1) * 5 + j, (i + 1) * 5 + j + 1, i * 5 + j + 1) for i in range(33) for j in range(4)], CHIT if k % 2 else CHIT_C)
        for a in (-0.7, -0.25, 0.25, 0.7): n = V(x * 0.6, math.sin(a), math.cos(a)); o = C + V(x * r[0], q * r[1] * math.sin(a), q * r[2] * math.cos(a)); loft(p, CHIT_C, [o + n, o + n * 6.5 + V(-4, 0, 0)], [1.7, 0.1], (0, 1, 0), 6)
    # la filiera: quattro ugelli d'osso e il filo che pende
    F = C + V(-35, 0, -7); ball(p, CARNE, F, (8, 9, 8), None, 20, 12)
    for y, z in ((-3.6, 2.4), (3.6, 2.4), (-2.6, -3.2), (2.6, -3.2)): loft(p, OSSO, [F + V(-4, y, z), F + V(-11, y * 1.15, z - 1.5)], [2.6, 1.1], (0, 0, 1), 12)
    for y in (-2, 2.5): loft(p, SETA, spline([F + V(-11, y, 0), F + V(-15, y * 0.6, -14), F + V(-13, y * 0.2, -30)], 12), np.linspace(0.42, 0.10, 12), (1, 0, 0), 5)
    return p


def testa():
    """La testa bassa e larga: otto occhi, le ghiandole dell'acido sotto la gola, le zanne."""
    p = Pezzo()
    ball(p, CHIT, (4, 0, 2), (16, 15, 12), None, 44, 26, lambda d: 1 + 0.08 * max(0, d[2]) * abs(math.sin(d[1] * 7)) - 0.10 * max(0, d[0]) * math.exp(-(d[1] / 0.12) ** 2))
    for s in SY:
        shell(p, CHIT_C, (3, 0, 3), (17.5, 16.5, 13.5), (s * 14, s * 150), (12, 72), 1.2, OSSO, 0.35, nu=20, nv=12)
        for x, y, z, r in ((17.6, 4.0, 5.6, 3.3), (14.6, 9.4, 6.4, 2.3), (18.6, 3.0, 0.2, 1.9), (15.6, 9.0, 0.6, 1.5)):
            ring_tube(p, CARNE, np.array([V(x - 0.4, s * y, z) + rot(0, s * y * 5) @ V(0, r * 1.08 * math.cos(a), r * 1.08 * math.sin(a)) for a in np.linspace(0, 2 * PI, 14, endpoint=False)]), 0.6, 6); ball(p, OCCHIO, (x - 0.3, s * y, z), r, None, 14, 10); ball(p, CHIT, V(x - 0.3, s * y, z) + unit(V(1, s * 0.12 * y, 0.1)) * r * 0.62, (r * 0.45, r * 0.20, r * 0.62), None, 8, 6)
        # la ghiandola: una sacca lucida sotto la mascella
        ball(p, ACIDO_V, (6, s * 8.5, -9.5), (7.5, 5.2, 6.4), None, 20, 14, lambda d: 1 + 0.05 * math.sin(d[0] * 12) * math.sin(d[2] * 11)); p.d[-1][:, 0] = 0.40
        for k in range(3): ring_tube(p, CARNE, np.array([V(2 + 4 * k, s * 8.5 + 5.6 * math.cos(a) * (1 - 0.08 * abs(k - 1)), -9.5 + 6.8 * math.sin(a) * (1 - 0.08 * abs(k - 1))) for a in np.linspace(0, 2 * PI, 18, endpoint=False)]), 0.5, 5)
        # le zanne
        loft(p, CHIT, [V(14, s * 4.2, -3), V(20, s * 5.0, -5)], [4.2, 3.6], (0, 1, 0), 14)
        loft(p, OSSO, spline([V(20, s * 5.0, -5), V(23.5, s * 5.2, -10), V(21.5, s * 3.0, -17)], 14), np.linspace(2.5, 0.12, 14), (0, 1, 0), 10)
        for k in range(3): loft(p, CHIT_C, [V(6 - 6 * k, s * 9, 11 - k), V(2 - 8 * k, s * (12 + k), 17 - 2 * k)], [1.6, 0.1], (0, 1, 0), 6)
    # la bocca che sputa: un ugello di carne fra le zanne
    loft(p, CARNE, [V(14, 0, -5), V(20, 0, -6.5), V(23, 0, -6.8)], [4.0, 3.2, 3.6], (0, 0, 1), 16); ball(p, ACIDO_V, (22.4, 0, -6.8), (1.2, 2.5, 2.5), None, 12, 8)
    return p


def palpo():
    """Il palpo destro: corto, tiene pulite le zanne. Origine all'attacco."""
    p = Pezzo(); segmento(p, (0, 0, 0), (10, 4, 2), 2.6, 2.0, CHIT, (0, 0, 1), 3, 31); segmento(p, (10, 4, 2), (17, 1, -7), 2.0, 1.0, CHIT_C, (1, 0, 0.4), 3, 32)
    loft(p, OSSO, [V(17, 1, -7), V(17.5, -0.4, -10.5)], [0.9, 0.1], (0, 1, 0), 6); return p


def tutto():
    p = Pezzo(); p.join(corpo()); p.join(addome(), None, V(-28, 0, 2)); p.join(testa(), None, V(24, 0, 2)); p.join(falci()); a = palpo(); p.join(a, None, V(39, 11, -2)); p.join(mirror(a), None, V(39, -11, -2)); z = zampa()
    for i, a in enumerate((50, 92, 138)):
        for s in SY: q = math.radians(a); p.join(z, rot(0, s * (a + (6 if i % 2 else -6))), V(21 * math.cos(q) + 1, s * 17.5 * math.sin(q), -5))
    return p


PEZZI = {"W_Corpo": (corpo, 15000), "W_Testa": (testa, 15000), "W_Addome": (addome, 18000), "W_PalpoD": (palpo, 1500), "W_PalpoS": (lambda: mirror(palpo()), 1500), "W_Zampa": (zampa, 4500), "W_FalceSu": (falce_su, 3500), "W_FalceGiu": (falce_giu, 5000), "W_Falci": (falci, 12000)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    if "foto" in nomi:
        clear(); p = tutto(); finish(p, 8, ao_dist=30.0); o = IB.to_obj(p, "foto"); o.data.materials.append(IB.mat_foto())
        for n, look, dist, yaw, pitch in (("davanti", (0, 0, -5), 470, 28, 10), ("muso", (30, 0, 6), 230, 20, 8), ("lato", (0, 0, -5), 470, 82, 6), ("dietro", (-20, 0, 0), 430, 145, 18)):
            IB.photo(os.path.abspath(os.path.join(a[1], "Vedova_" + n + ".png")), look, dist, yaw=yaw, pitch=pitch, size=(800, 620), lens=50, sky=(0.12, 0.13, 0.15), samples=12)
        nomi.remove("foto")
    for n in nomi:
        clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 10, ao_dist=20.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri)
        print("VEDOVA", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

# EYE IN THE SKY - (Claude di Simo) I TRE COMPAGNI CHE SI EVOCANO CON U (Terra/EyeSpiderBot.cpp), scelti da Simo:
#   EV_R = Seguaci, IL FALCO DRONE: mezzo rapace mezzo macchina, esce dallo zaino.  Corpo, Testa, Ala (destra), Coda, Artiglio
#   EV_O = Fedeli, LA MASCHERA ALATA: marmo crepato con la luce dentro, esce dall'aureola.  Maschera, Scheggia, Ala (destra alta), AlaBassa, Aureola
#   EV_V = Fnord, LO SCARABEO: corazza e corno, esce dalla terra.  Corpo, Testa, Elitra (destra), AlaVelo (destra), Coscia, Zampa
# Cm veri, +X avanti, +Y destra, origine sulla giuntura. Uso: blender -b --factory-startup --python Tools/evocati_blender.py -- foto|fbx <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mezzi_blender import *

C, SN = math.cos, math.sin


def lama(p, a, b, w, nrm, mat, orlo):
    """Una penna di metallo: lama sottile col filo chiaro."""
    a, b = V(*a), V(*b); t = unit(b - a); n = unit(V(*nrm) - np.dot(V(*nrm), t) * t); s = np.cross(n, t); L = np.linalg.norm(b - a); K = np.linspace(0, 1, 9)
    W = w * np.array([0.55, 0.85, 1.0, 1.0, 0.96, 0.88, 0.72, 0.46, 0.04]); vs = []
    for k, r in zip(K, W): c = a + (b - a) * k + n * 0.05 * L * SN(k * PI); vs += [c + s * r * 0.5, c + n * 0.7 * (1 - k * 0.7), c - s * r * 0.5, c - n * 0.35]
    F = [(i * 4 + j, i * 4 + (j + 1) % 4, i * 4 + 4 + (j + 1) % 4, i * 4 + 4 + j) for i in range(8) for j in range(4)] + [(3, 2, 1, 0), (32, 33, 34, 35)]
    p.add(vs, F, mat); tube(p, orlo, [a + (b - a) * k + n * (0.05 * L * SN(k * PI) + 0.5) for k in np.linspace(0.02, 0.9, 6)], 0.5, 0.2, 5)


# ---------------------------------------------------------------- il falco drone
def falco_corpo():
    p = Pezzo(); loft(p, FERRO, [V(-30, 0, -2), V(-16, 0, 0), V(4, 0, 0), V(20, 0, 5), V(30, 0, 11)], [(8, 8), (13, 14), (15, 16), (11, 11), (6, 6)], ref=(0, 0, 1), seg=26, exp=2.5)
    grid_plate(p, ROSSO, lambda u, v: (lambda a: (V(-24 + 44 * u, SN(a) * (11 + 6.5 * SN(u * 2.7)), 1.5 + 7 * max(0, u - 0.6) + C(a) * (9.5 + 6 * SN(u * 2.7))), V(0, SN(a), C(a))))(math.radians(-82 + 164 * v)), 20, 24, 1.1, trim=ACCIAIO, trim_r=0.6)      # la schiena corazzata
    for k in range(5): box(p, FERRO_S, (-18 + k * 8, 0, 18.4 + 1.2 * SN(k)), (5, 3.2, 3.4), bev=0.25)
    ball(p, CARNE_V, (14, 0, -8), (13, 10.5, 8), disp=lambda d: 1 + 0.06 * SN(d[0] * 22)); ring_tube(p, FERRO_S, [V(14 + 13 * C(a), 10.8 * SN(a), -5) for a in np.arange(24) / 24 * 2 * PI], 1.2, 7)      # il petto di carne
    for s in SY:
        cyl(p, FERRO_S, (-8, s * 13, 5), (-8, s * 19, 6), 5.4, 5.0, 16, 0.15); cyl(p, CROMO, (-8, s * 19, 6), (-8, s * 21, 6), 3.4, 2.6, 10); cyl(p, FERRO_S, (-24, s * 7, -4), (-37, s * 8, -5), 4.6, 5.4, 16, 0.1); cyl(p, BRACE, (-36.6, s * 8, -5), (-37.4, s * 8, -5), 4.0, 3.8, 14)
        for k in range(3): tube(p, OTTONE if k == 1 else GOMMA, [V(-20, s * (9 + k), -9 + k * 2), V(-4, s * (13 + k * 0.8), -10 + k * 2), V(14, s * (10 + k * 0.6), -4 + k * 2), V(25, s * 6, 5 + k)], 0.8, 0.8, 6, 18)
    for s in SY: cyl(p, OTTONE, (-2, s * 5, -13), (-2, s * 5, -19), 3.0, 2.4, 12, 0.2)
    return p


def falco_testa():
    """La testa di rapace: becco d'acciaio, un occhio vivo e uno a lente. Origine sul collo."""
    p = Pezzo(); cyl(p, GOMMA, (-6, 0, -4), (2, 0, 0), 6, 6.4, 18, 0.1); ball(p, FERRO, (9, 0, 3), (12, 9.4, 9.6), exp=2.4)
    grid_plate(p, ROSSO, lambda u, v: (lambda a: (V(-3 + 23 * u, SN(a) * (10.2 - 4.8 * u ** 2), 3.2 + C(a) * (10.4 - 4.6 * u ** 2)), V(0.2, SN(a), C(a))))(math.radians(-74 + 148 * v)), 14, 20, 0.9, trim=ACCIAIO, trim_r=0.5)
    q = [V(16, 0, 4), V(25, 0, 4.5), V(33, 0, 0), V(35, 0, -8)]; loft(p, ACCIAIO, spline(q, 18), [(5.4 * (1 - t ** 1.7) + 0.2, 5.0 * (1 - t ** 1.3) + 0.2) for t in np.linspace(0, 1, 18)], ref=(0, 1, 0), seg=14)
    loft(p, FERRO_S, [V(14, 0, -3), V(23, 0, -4), V(29, 0, -6)], [(3.8, 2.2), (2.8, 1.7), (0.4, 0.4)], ref=(0, 1, 0), seg=12)
    ball(p, OSSO, (13, 7.4, 5), (4.2, 3.0, 4.2)); ball(p, BRACE, (14.2, 9.4, 5.2), (2.3, 1.3, 2.3)); ball(p, BUIO, (14.8, 10.4, 5.3), (1.0, 0.6, 1.4)); tube(p, CARNE_V, [V(9, 8, 8.4), V(13, 10.2, 9.2), V(17.6, 8, 7)], 1.3, 1.0, 7, 10)
    cyl(p, OTTONE, (12, -6, 5), (15.5, -10.6, 5.4), 4.4, 4.0, 18, 0.12); cyl(p, LENTE, (15.4, -10.5, 5.4), (16.0, -11.2, 5.5), 3.1, 3.0, 16)
    for k in range(5): lama(p, (-2, (k - 2) * 3.4, 10), (-19 - 2 * (2 - abs(k - 2)), (k - 2) * 5.0, 16 - abs(k - 2) * 2), 4.6, (0.3, 0, 1), ROSSO_S if k % 2 else FERRO_S, ACCIAIO)
    return p


def falco_ala():
    """L'ala destra: braccio a pistoni, dodici lame. Origine alla spalla."""
    p = Pezzo(); J = [V(0, 0, 0), V(9, 30, 7), V(-1, 62, 4)]
    for a, b, r in ((J[0], J[1], 3.4), (J[1], J[2], 2.6)): cyl(p, FERRO, a, b, r, r * 0.86, 14, 0.06); cyl(p, CROMO, a + V(-4, 2, 1.8), a * 0.35 + b * 0.65 + V(-3, 0, 1.4), 1.0, 1.0, 10); cyl(p, FERRO_S, a + V(-4, 2, 1.8), a * 0.6 + b * 0.4 + V(-3.6, 0, 1.6), 1.8, 1.8, 12)
    for j in J: cyl(p, OTTONE, j - V(0, 0, 3.4), j + V(0, 0, 3.6), 4.0, 3.8, 16, 0.2)
    lamiera(p, (5, 15, 7), (14, 27, 1.6), R=rot(0, -17, 13), mat=ROSSO)
    for i in range(12):
        t = i / 11; o = J[0] + (J[1] - J[0]) * min(1, t * 2) if t < 0.5 else J[1] + (J[2] - J[1]) * (t * 2 - 1); g = math.radians(172 - 96 * t ** 1.25); L = 40 + 24 * SN(t * 2.6)
        lama(p, o + V(-1, 0, -0.6 - 0.18 * i), o + V(C(g), SN(g), -0.10) * L + V(0, 0, -0.18 * i), 9.4 - 2.6 * t, (0, 0, 1), ROSSO_S if i % 3 == 0 else FERRO_S, ACCIAIO)
    for i in range(8): t = i / 7; o = J[0] + (J[2] - J[0]) * t + V(5 * SN(t * PI), 0, 4.6 + 4 * SN(t * PI)); g = math.radians(176 - 70 * t); lama(p, o, o + V(C(g), SN(g), -0.16) * 23, 8, (0, 0, 1), ROSSO, ACCIAIO)
    return p


def falco_coda():
    p = Pezzo(); cyl(p, FERRO, (3, 0, 0), (-7, 0, 0), 6, 5, 16, 0.12)
    for k in range(7): g = math.radians(180 + (k - 3) * 11); lama(p, (-4, (k - 3) * 1.2, 0.4 * (k % 2)), (-4 + C(g) * 40, SN(g) * 40, -5 + 0.4 * (k % 2)), 9, (0, 0, 1), ROSSO_S if k % 2 else FERRO_S, ACCIAIO)
    return p


def falco_artiglio():
    p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (-3, 0, -13), 2.4, 1.8, 12, 0.1); cyl(p, CROMO, (2.4, 0, -1), (0, 0, -12), 0.8, 0.8, 8); ball(p, OTTONE, (-3, 0, -14), 2.8, seg=14, ring=9)
    for g in (-32, 0, 32, 180): a = math.radians(g); q = V(C(a), SN(a), 0); tube(p, ACCIAIO, [V(-3, 0, -14), V(-3, 0, -14) + q * 7 + V(0, 0, -1), V(-3, 0, -14) + q * 11 + V(0, 0, -6), V(-3, 0, -14) + q * 10 + V(0, 0, -10)], 1.7, 0.2, 8, 14)
    return p


# ---------------------------------------------------------------- la maschera alata
def viso(u, v):
    """Il volto: u da sinistra a destra (-1..1), v dal mento alla fronte (0..1)."""
    w = 21 * (0.50 + 0.52 * SN(min(1, v * 1.16 + 0.10) * PI * 0.62)) * (1 if v < 0.8 else (1 - ((v - 0.8) / 0.2) ** 2.6 * 0.35)); y = u * w; z = -30 + 62 * v; x = 15 * math.sqrt(max(0, 1 - (u * 0.96) ** 2)) * (0.72 + 0.28 * SN(v * PI))
    g = lambda cu, cv, su, sv: math.exp(-((abs(u) - cu) / su) ** 2 - ((v - cv) / sv) ** 2)
    x += 8.0 * math.exp(-(u / 0.13) ** 2) * math.exp(-((v - 0.50) / 0.105) ** 2) * (1.15 if v < 0.5 else 1) + 3.0 * math.exp(-(u / 0.10) ** 2 - ((v - 0.60) / 0.10) ** 2) - 5.0 * g(0.42, 0.600, 0.19, 0.055) + 2.2 * g(0.42, 0.675, 0.26, 0.030) + 2.4 * g(0.52, 0.47, 0.17, 0.08)
    x += 3.0 * math.exp(-(u / 0.24) ** 2) * (math.exp(-((v - 0.315) / 0.026) ** 2) + math.exp(-((v - 0.262) / 0.028) ** 2)) - 1.0 * math.exp(-(u / 0.26) ** 2 - ((v - 0.289) / 0.012) ** 2) + 2.6 * math.exp(-(u / 0.20) ** 2 - ((v - 0.12) / 0.07) ** 2)
    return V(x, y, z)


def faccia(p, tieni, nu=70, nv=90, mat=MARMO):
    U, W = np.linspace(-1, 1, nu), np.linspace(0, 1, nv); vs = np.array([viso(u, w) for u in U for w in W]); back = vs * V(0.90, 0.95, 0.96) - V(2.4, 0, 0); n = nu * nv; F, bordo = [], {}
    for i in range(nu - 1):
        for j in range(nv - 1):
            u, w = (U[i] + U[i + 1]) / 2, (W[j] + W[j + 1]) / 2
            if not tieni(u, w): continue
            q = (i * nv + j, (i + 1) * nv + j, (i + 1) * nv + j + 1, i * nv + j + 1); F += [q, tuple(n + k for k in q[::-1])]
            for a, b in zip(q, q[1:] + q[:1]): bordo[(a, b)] = 1
    for a, b in list(bordo):
        if (b, a) not in bordo: F.append((b, a, n + a, n + b))
    us = sorted({k for q in F for k in q}); m = {k: i for i, k in enumerate(us)}; p.add(np.vstack([vs, back])[us], [tuple(m[k] for k in q) for q in F], mat)


OCCHI = lambda u, w: ((abs(u) - 0.42) / 0.205) ** 2 + ((w - 0.603 - 0.05 * (abs(u) - 0.42)) / 0.026) ** 2 < 1
CREPA = lambda w: 0.16 + 0.30 * noise.noise(Vt((w * 6.0, 3.1, 0))) + 0.34 * (w - 0.5)
FALLA = lambda u, w: u > CREPA(w) + 0.32 and w < 0.56 + 0.10 * noise.noise(Vt((u * 7, 1.7, 0)))


def maschera():
    p = Pezzo(); faccia(p, lambda u, w: not OCCHI(u, w) and not FALLA(u, w) and abs(u - CREPA(w)) > 0.018)
    ball(p, LUCE, (-3, 0, 2), (9, 14, 23), disp=lambda d: 1 + 0.05 * SN(d[2] * 9))      # la luce chiusa dentro
    for k in range(9): a = (k - 4) * 0.30; c = V(6 - 5 * abs(a), SN(a) * 20, 31 + C(a) * 3); cyl(p, ORO, c, c + V(-4, SN(a) * 12, 13 + 7 * (k % 2 == 0)), 1.9, 0.3, 7, 0.02)      # la corona
    tube(p, ORO, [viso(u, 0.93) + V(0.8, 0, 0) for u in np.linspace(-0.95, 0.95, 20)], 1.5, 1.5, 8); ball(p, LUCE, viso(0, 0.93) + V(1.6, 0, 0), (1.8, 2.6, 2.6), seg=14, ring=9)
    for s in SY:
        if s < 0: tube(p, ORO, [viso(s * 0.42, 0.57) + V(0.5, 0, 0), viso(s * 0.44, 0.47) + V(0.6, 0, 0), viso(s * 0.40, 0.36) + V(0.6, 0, 0), viso(s * 0.42, 0.26) + V(0.6, 0, 0)], 0.7, 0.3, 7, 20)      # la lacrima d'oro
        tube(p, ORO, [viso(s * (0.42 + 0.23 * C(a)), 0.603 + 0.034 * SN(a)) + V(0.4, 0, 0) for a in np.linspace(0, 2 * PI, 22)], 0.42, 0.42, 6)
    return p


def scheggia(k):
    """I pezzi di guancia che galleggiano accanto alla falla."""
    p = Pezzo(); q = Pezzo(); lim = [(0.0, 0.20), (0.20, 0.37), (0.37, 0.70)][k]; faccia(q, lambda u, w: FALLA(u - 0.03, w) and lim[0] + 0.012 < w + 0.05 * noise.noise(Vt((u * 9, k * 3.0, 0))) < lim[1] - 0.012); P = q.pos(); p.join(q, None, -P.mean(0)); return p


def maschera_schegge():
    p = Pezzo()
    for k, (t, r) in enumerate((((12, 15, -23), (8, 14, -10)), ((15, 21, -10), (-6, 22, 6)), ((13, 24, 6), (10, 18, 16)))): p.join(scheggia(k), rot(*r), V(*t), 0.9)
    return p


def maschera_ala(bassa=False):
    p = Pezzo(); n = 9 if not bassa else 7; A, B = V(0, 0, 0), V(-6, 26, 16) if not bassa else V(-6, 20, -14)
    for i in range(n):
        t = i / (n - 1); o = A + (B - A) * t; g = math.radians((-24 + 92 * t) if not bassa else (-104 + 66 * t)); L = (42 + 20 * SN(t * 2.4)) * (1 if not bassa else 0.8); SA.piuma(p, o + V(-0.5 * i, 0, 0), o + V(-7 - 0.5 * i, C(g) * L, SN(g) * L), 8.2, V(1, 0, 0.05), i + 90 + 20 * bassa, chiaro=1.0)
    for i in range(6): t = i / 5; o = A + (B - A) * t + V(2.4, 0, 0); g = math.radians((-14 + 86 * t) if not bassa else (-100 + 62 * t)); SA.piuma(p, o, o + V(-2, C(g) * 22, SN(g) * 22), 7.0, V(1, 0, 0.05), i + 130, chiaro=1.0)
    tube(p, ORO, [A + V(3, -1, 0), (A + B) / 2 + V(4.4, 0, 2), B + V(3, 1, 1)], 2.2, 1.2, 9, 18); return p


def maschera_aureola():
    p = Pezzo()
    for r, k in ((33, 1.7), (27, 0.8)): ring_tube(p, ORO, [V(0, C(a) * r, SN(a) * r) for a in np.arange(48) / 48 * 2 * PI], k, 9)
    for i in range(24): a = i / 24 * 2 * PI; q = V(0, C(a), SN(a)); cyl(p, ORO, q * 33, q * (47 if i % 3 == 0 else 40), 1.3, 0.2, 6, 0.02)
    for i in range(8): a = (i + 0.5) / 8 * 2 * PI; ball(p, LUCE, (0.6, C(a) * 30, SN(a) * 30), (1.0, 1.9, 1.9), seg=12, ring=8)
    return p


# ---------------------------------------------------------------- lo scarabeo
def scarabeo_corpo():
    p = Pezzo(); ball(p, TEND, (-10, 0, -3), (44, 32, 15), exp=2.4)
    for k in range(5):
        x = -44 + k * 15; tube(p, LACCA_C, [V(x, SN(a) * (31 - 2.2 * abs(k - 2.4)), -3 - C(a) * 14.5) for a in np.linspace(-1.35, 1.35, 16)], 3.6, 3.6, 8)
        for s in SY: ball(p, ACIDO, (x + 7, s * 29.5, -6), (2.4, 1.2, 1.8), seg=12, ring=8)
    f = lambda u, v: (lambda a: (V(6 + 36 * u, SN(a) * (35 - 9 * u ** 2), -4 + C(a) * (24 - 5 * u ** 2)), unit(V(0.25 * u, SN(a), C(a)))))(math.radians(-88 + 176 * v))
    grid_plate(p, LACCA, f, 18, 34, 2.2, trim=OSSO, trim_r=1.2)      # lo scudo del torace
    for s in SY:
        q, n = f(0.72, 0.5 + s * 0.17); tube(p, OSSO, [q, q + n * 9 + V(9, 0, 0), q + n * 14 + V(23, 0, 0), q + n * 13 + V(33, -s * 2, 0)], 4.2, 0.4, 10, 20)
        for k in range(3): q, n = f(0.25 + 0.26 * k, 0.5 + s * 0.34); cyl(p, OSSO, q, q + n * 7 + V(-3, 0, 0), 2.0, 0.2, 7, 0.02)
    return p


def scarabeo_testa():
    """La testa a pala, il corno lungo, i due occhi. Origine sul collo."""
    p = Pezzo(); ball(p, LACCA_C, (9, 0, -3), (14, 15, 9), exp=2.5)
    grid_plate(p, LACCA, lambda u, v: (V(6 + 25 * u * (1 - 0.25 * (2 * v - 1) ** 2), (2 * v - 1) * (15 + 4 * SN(u * PI)), 6 - 11 * u ** 1.5 - 3 * (2 * v - 1) ** 2), unit(V(0.45, 0, 1))), 14, 22, 1.8, trim=OSSO, trim_r=1.1)      # la pala per scavare
    for k in range(7): y = (k - 3) * 4.8; cyl(p, OSSO, (28 - 0.12 * y * y * 0.4, y, -6), (36 - 0.14 * y * y * 0.4, y * 1.1, -9), 2.2, 0.4, 7, 0.02)
    q = [V(12, 0, 5), V(24, 0, 20), V(42, 0, 34), V(60, 0, 38)]; loft(p, OSSO, spline(q, 26), [(5.2 * (1 - t) ** 0.8 + 0.3, 4.6 * (1 - t) ** 0.8 + 0.3) for t in np.linspace(0, 1, 26)], ref=(0, 1, 0), seg=16)
    for s in SY: tube(p, OSSO, [V(43, 0, 34.5), V(50, s * 5, 42), V(55, s * 8, 51)], 2.4, 0.3, 8, 12); ball(p, BUIO, (13, s * 13, 2), 4.4, seg=18, ring=12); ball(p, ACIDO, (16, s * 15.4, 3.4), 1.6, seg=10, ring=7); tube(p, LACCA_C, [V(16, s * 11, -4), V(27, s * 19, 0), V(36, s * 24, 7)], 1.3, 0.8, 6, 12); [ball(p, OSSO, (36 + 2.4 * k, s * (24 + 1.6 * k), 8 + 2.2 * k), (2.6, 1.2, 2.0), seg=10, ring=6) for k in range(3)]
    return p


def scarabeo_elitra():
    p = Pezzo(); f = lambda u, v: (V(-58 * u, 0.6 + v * 33 * (1 - 0.62 * max(0, u - 0.45) ** 1.6 * 2.2) * (0.94 + 0.1 * SN(u * 3)), 20 - 24 * v ** 2.2 - 19 * u ** 2.6 + 0.8 * abs(SN(v * 11)) ** 0.5), unit(V(-0.3 * u, v * 0.9, 1)))
    grid_plate(p, LACCA, f, 28, 20, 2.0, trim=OSSO, trim_r=1.0)
    for k in range(6): q, n = f(0.12 + 0.13 * k, 0.36 + 0.14 * (k % 2)); ball(p, PELLE, q + n * 1.2, (4.6 - 0.4 * k, 3.4 - 0.3 * k, 1.6), seg=12, ring=8)
    for k in range(4): q, n = f(0.14 + 0.2 * k, 0.05); cyl(p, OSSO, q, q + n * 5 + V(-3, 0, 0), 1.6, 0.2, 7, 0.02)
    return p


def scarabeo_velo():
    p = Pezzo(); grid_plate(p, LARVA, lambda u, v: (V(-70 * u, 2 + v * 24 * SN(min(1, u * 1.1 + 0.12) * PI * 0.8), 0.5 * SN(u * 14 + v * 6)), V(0, 0, 1)), 20, 9, 0.4, trim=LACCA_C, trim_r=0.7)
    for v in (0.3, 0.65): tube(p, LACCA_C, [V(-70 * u, 2 + v * 24 * SN(min(1, u * 1.1 + 0.12) * PI * 0.8), 0.6 + 0.5 * SN(u * 14 + v * 6)) for u in np.linspace(0.02, 0.95, 12)], 0.7, 0.3, 5)
    return p


def scarabeo_coscia():
    p = Pezzo(); loft(p, LACCA_C, [V(0, 0, 0), V(11, 0, 7), V(26, 0, 11), V(34, 0, 9)], [(5, 4), (7.4, 5), (5.4, 4), (3.4, 3)], ref=(0, 0, 1), seg=16); ball(p, TEND, (34, 0, 9), 4.0, seg=14, ring=9)
    for k in range(3): cyl(p, OSSO, (10 + k * 7, 0, 12), (8 + k * 7, 0, 18), 1.7, 0.2, 7, 0.02)
    return p


def scarabeo_zampa():
    p = Pezzo(); loft(p, LACCA, [V(0, 0, 0), V(7, 0, -12), V(13, 0, -28), V(15, 0, -36)], [(3.6, 3.4), (4.4, 5.6), (3.4, 4.6), (1.6, 1.6)], ref=(1, 0, 0), seg=14)
    for k in range(4): z = -9 - k * 7; [cyl(p, OSSO, (5 + k * 2.6, s * 3, z), (8 + k * 2.6, s * 8.6, z - 3), 1.6, 0.2, 7, 0.02) for s in SY]
    for s in SY: tube(p, OSSO, [V(15, 0, -36), V(19, s * 3, -39), V(24, s * 4.4, -42)], 1.7, 0.2, 7, 10)
    return p


PEZZI = {
    "falco": {"EV_R_Corpo": (falco_corpo, 8000), "EV_R_Testa": (falco_testa, 5000), "EV_R_Ala": (falco_ala, 6000), "EV_R_Coda": (falco_coda, 1800), "EV_R_Artiglio": (falco_artiglio, 1200)},
    "maschera": {"EV_O_Maschera": (maschera, 14000), "EV_O_Schegge": (maschera_schegge, 3500), "EV_O_Ala": (maschera_ala, 6000), "EV_O_AlaBassa": (lambda: maschera_ala(True), 5000), "EV_O_Aureola": (maschera_aureola, 4500)},
    "scarabeo": {"EV_V_Corpo": (scarabeo_corpo, 9000), "EV_V_Testa": (scarabeo_testa, 6000), "EV_V_Elitra": (scarabeo_elitra, 4000), "EV_V_AlaVelo": (scarabeo_velo, 1500), "EV_V_Coscia": (scarabeo_coscia, 1500), "EV_V_Zampa": (scarabeo_zampa, 1800)},
}


def monta(chi):
    f = {n: q[0]() for n, q in PEZZI[chi].items()}; p = Pezzo(); m = lambda n, t=(0, 0, 0), R=None, s=1: p.join(f[n], (np.diag([1, s, 1]) if s < 0 else np.eye(3)) @ (np.eye(3) if R is None else np.asarray(R)), V(*t))
    if chi == "falco": m("EV_R_Corpo"); m("EV_R_Testa", (31, 0, 13)); m("EV_R_Coda", (-31, 0, 1)); [m("EV_R_Ala", (-8, s * 20, 6), gira(0.30, "x"), s) for s in SY]; [m("EV_R_Artiglio", (-2, s * 6, -18), None, s) for s in SY]
    if chi == "maschera": m("EV_O_Aureola", (-15, 0, 12)); m("EV_O_Maschera"); m("EV_O_Schegge", (5, 5, -2)); [m("EV_O_Ala", (-9, s * 14, 9), None, s) for s in SY]; [m("EV_O_AlaBassa", (-12, s * 12, -7), None, s) for s in SY]
    if chi == "scarabeo":
        m("EV_V_Corpo"); m("EV_V_Testa", (42, 0, 0)); [m("EV_V_Elitra", (6, s * 0.4, 0), None, s) for s in SY]
        for s in SY:
            for x, g in ((28, 42), (2, 92), (-22, 136)): a = math.radians(g); m("EV_V_Coscia", (x, s * 24, -7), gira(a, "z"), s); m("EV_V_Zampa", V(x, s * 24, -7) + V(C(a) * 34, s * SN(a) * 34, 9), gira(a, "z"), s)
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart = a[0], os.path.abspath(a[1]); clear(); os.makedirs(cart, exist_ok=True)
    for chi in a[2:] or list(PEZZI):
        if modo == "fbx":
            for n, (fn, tri) in PEZZI[chi].items():
                o = to_object(finish(fn(), 14, 6.0), "SM_" + n); t = sum(len(q.vertices) - 2 for q in o.data.polygons)
                if t > tri: o.modifiers.new("D", 'DECIMATE').ratio = tri / t
                export_fbx([o], cart); print("EVOCATI", n, t, flush=True); bpy.data.objects.remove(o)
            continue
        clear(); to_object(finish(monta(chi), 10, 8.0), chi).data.materials.append(preview_material()); photo(os.path.join(cart, "evocato_%s.png" % chi), (0, 0, 2), 300 if chi == "falco" else 240, yaw=30, pitch=16, size=(1100, 760), lens=50, sky=(0.20, 0.21, 0.24), samples=24); print("EVOCATI foto", chi, flush=True)


if __name__ == "__main__": main()

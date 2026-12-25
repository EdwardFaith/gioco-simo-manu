# EYE IN THE SKY - (Claude di Manu) I FEDELI: anelli d'oro pieni d'occhi, nucleo di luce, ali e braccia di energia.
# Riferimenti/15-oro-anelli-di-occhi-con-fucili.jpg. Lo usa Tools/soldati_blender.py (non si lancia da solo).
#
# Tutti i Fedeli sono cosi': soldati, giocatore, costruttori (attrezzi al posto dei fucili), civili (piu' piccoli, mani vuote).
# Il centro sta a CENTRO cm da terra; ogni pezzo ha l'origine nel centro, tranne le ali (origine all'attacco).
import math
import numpy as np
from modelli_lib import *

CENTRO = 118.0
ORO = Mat((0.95, 0.62, 0.22), 0.28, 0.88, edge=(1.0, 0.88, 0.55), var=0.28, glow=0.004)
ORO_S = Mat((0.30, 0.17, 0.045), 0.42, 0.9, edge=(0.85, 0.58, 0.22), var=0.35)
BIANCO = Mat((0.86, 0.80, 0.72), 0.12, 0, glow=0.10, var=0.05)
IRIDE = Mat((0.46, 0.20, 0.05), 0.10, 0.1, glow=0.10, var=0.35)
IRIDE_L = Mat((1.0, 0.58, 0.16), 0.10, 0, glow=0.45, var=0.2)
PUPILLA = Mat((0.004, 0.003, 0.003), 0.05, 0, var=0)
LUCE = Mat((1.0, 0.62, 0.20), 0.3, 0, glow=0.9, var=0)
LUCE_B = Mat((0.35, 0.62, 1.0), 0.3, 0, glow=0.75, var=0)
ENERGIA = Mat((0.10, 0.30, 0.95), 0.18, 0, glow=0.10, var=0.10, groove=0.5)
PIUMA = Mat((1.0, 0.92, 0.80), 0.35, 0, glow=0.05, var=0.10)
RACHIDE = Mat((1.0, 0.70, 0.30), 0.4, 0, glow=0.30, var=0)


def tingi(p, col, glow=None):
    """Cambia i colori dell'ultima forma aggiunta (uno per punto): le sfumature."""
    p.c[-1] = np.asarray(col, dtype=float)
    if glow is not None: p.d[-1][:, 0] = glow


def occhio(p, c, n, t, w):
    """Un occhio incastonato: c centro, n verso fuori, t lungo la fascia, w mezza larghezza."""
    n, t = unit(n), unit(t); b = np.cross(n, t)
    R = np.stack([n, t, b], 1)
    # la palpebra: una mandorla d'oro
    A = np.linspace(0, 2 * PI, 20, endpoint=False)
    m = np.array([c + n * (0.35 + 0.35 * abs(math.sin(a))) + t * w * 1.18 * math.cos(a) + b * w * 0.66 * math.sin(a) * abs(math.sin(a)) ** 0.25 for a in A])
    ring_tube(p, ORO, m, w * 0.11, 5)
    ball(p, BIANCO, c - n * 0.1, (w * 0.34, w * 1.08, w * 0.58), R, 14, 8)
    ball(p, IRIDE, c + n * w * 0.12, (w * 0.30, w * 0.46, w * 0.46), R, 26, 9)
    q = (p.v[-1] - (c + n * w * 0.12)) @ R; a = np.arctan2(q[:, 2], q[:, 1]); tingi(p, IRIDE.col[None] * (0.55 + 0.9 * np.abs(np.sin(a * 9 + np.sin(a * 4))))[:, None])   # i raggi dell'iride
    ball(p, IRIDE_L, c + n * w * 0.19, (w * 0.26, w * 0.30, w * 0.30), R, 12, 6)
    ball(p, PUPILLA, c + n * w * 0.27, (w * 0.22, w * 0.18, w * 0.18), R, 10, 6)


def cerchio(occhi=16, rad=58.0, w=14.5, t=3.0, seg=224):
    """Un anello (asse Z): fascia incisa coi bordi rialzati e gli occhi tutt'intorno, fuori e dentro."""
    p = Pezzo()
    prof = [(0.0, -w / 2), (t * 0.7, -w / 2), (t, -w / 2 + 0.6), (t, -w * 0.40), (t * 0.45, -w * 0.36), (t * 0.45, 0.0), (t * 0.45, w * 0.36), (t, w * 0.40), (t, w / 2 - 0.6), (t * 0.7, w / 2), (0.0, w / 2),
            (-0.5, w * 0.40), (0.2, w * 0.34), (0.2, -w * 0.34), (-0.5, -w * 0.40)]
    m = len(prof); vs, sh = [], []
    for i in range(seg):
        a = 2 * PI * i / seg; d = V(math.cos(a), math.sin(a), 0)
        for k, (dr, z) in enumerate(prof):
            g = 0.0
            if k in (3, 7): g = 0.5 * ((i // 2) % 2)                 # le tacche sul bordo (le scritte)
            if k in (4, 6): g = 0.4 * ((i // 4) % 2)
            vs.append(d * (rad + dr - g) + V(0, 0, z)); sh.append((0.42 if (i // 4) % 2 else 0.6) if k in (4, 5, 6) else 0.6 if k in (12, 13) else (0.7 if g else 1.0))
    F = [(i * m + k, i * m + (k + 1) % m, ((i + 1) % seg) * m + (k + 1) % m, ((i + 1) % seg) * m + k) for i in range(seg) for k in range(m)]
    p.add(np.array(vs), F, ORO, sh)
    for i in range(occhi):
        a = 2 * PI * i / occhi; d = V(math.cos(a), math.sin(a), 0); tt = V(-math.sin(a), math.cos(a), 0)
        occhio(p, d * (rad + t * 0.55), d, tt, w * 0.40)
        a += PI / occhi; d = V(math.cos(a), math.sin(a), 0); tt = V(-math.sin(a), math.cos(a), 0)
        R = np.stack([d, tt, V(0, 0, 1)], 1)
        box(p, ORO_S, d * (rad + t * 0.5), (1.6, 2.6, 2.6), R @ rot(0, 0, 45), 0.3)     # il rombo fra un occhio e l'altro
        ball(p, LUCE, d * (rad + t * 0.85), (0.7, 0.8, 0.8), R, 6, 4)
        if i % 2 == 0: occhio(p, d * (rad - 0.1), -d, tt, w * 0.22)                      # anche verso il nucleo
    return p


def fulmine(p, a, b, r, seme, jag=5.0, n=9, mat=LUCE_B):
    rng = np.random.RandomState(seme)
    P = np.linspace(0, 1, n)[:, None] * (V(*b) - V(*a)) + V(*a)
    P[1:-1] += rng.normal(size=(n - 2, 3)) * jag
    loft(p, mat, P, np.linspace(r, r * 0.35, n), (0.3, 0.5, 0.8), 4)


def nucleo():
    """La luce nel mezzo: una palla incandescente, gusci spezzati e fulmini."""
    p = Pezzo()
    ball(p, LUCE, (0, 0, 0), 13, None, 24, 14, lambda u: 1 + 0.10 * math.sin(u[0] * 9 + 2) * math.sin(u[1] * 8) * math.sin(u[2] * 7 + 1))
    tingi(p, np.tile(V(1.0, 0.74, 0.34), (len(p.v[-1]), 1)))
    # Diaframma dorato attorno al nucleo.
    for k in range(12):
        a = k * math.pi / 6
        d = V(0,math.cos(a),math.sin(a))
        t = V(0,-math.sin(a),math.cos(a))
        tube(p, ORO, [d*13+V(7,0,0),d*18+t*4,d*24+t*3],1.7,0.28,7,6)
        ball(p, LUCE_B, d*18+t*4, 1.05, seg=8, ring=5)
    rng = np.random.RandomState(5)
    for k in range(9):          # i petali di luce che girano intorno
        R = rot(rng.uniform(-90, 90), rng.uniform(0, 360), rng.uniform(0, 360))
        shell(p, Mat((1.0, 0.58, 0.18), 0.3, 0, glow=0.35, var=0), (0, 0, 0), 19 + (k % 3) * 2.5, (-38, 38), (-9, 9), 0.5, None, nu=12, nv=4, R=R, lo=lambda s: 9 * s * s, hi=lambda s: -9 * s * s)
    for k in range(22):
        d = unit(rng.normal(size=3)); e = unit(d + rng.normal(size=3) * 0.5)
        fulmine(p, d * 11, e * rng.uniform(26, 50), 0.7, 50 + k, 1.7, 12, LUCE_B if k % 2 else LUCE)
    return p


def piuma(p, a, b, w, nrm, seme, rosa=0.0, n=11, m=5, curva=0.10, glow=0.05):
    """Una piuma morbida da a a b: punta tonda, barbe, rachide luminoso, colori di madreperla."""
    a, b = V(*a), V(*b); L = np.linalg.norm(b - a); d = (b - a) / L
    nrm = unit(nrm - np.dot(nrm, d) * d); s = np.cross(nrm, d)
    rng = np.random.RandomState(seme); ph = rng.uniform(0, 6)
    vs, col, gl = [], [], []
    for i in range(n):
        u = (i / (n - 1)) ** 0.8
        prof = min(1.0, 0.35 + u * 4.2) * (1 - max(0, (u - 0.45) / 0.55) ** 2.6) ** 0.62 if u < 1 else 0.0
        c = a + d * L * u + s * L * curva * u * u + nrm * L * 0.05 * math.sin(u * PI)
        for j in range(m):
            q = 2 * j / (m - 1) - 1
            barb = 1 + ((0.05 * math.sin(u * 46 + ph) - 0.16 * max(0.0, math.sin(u * 13 + ph * 3)) ** 12) if abs(q) == 1 else 0)   # le barbe e qualche spacco
            vs.append(c + s * q * w * 0.5 * prof * barb * (1.12 if q > 0 else 0.88) - nrm * abs(q) * w * 0.07)
            ir = 0.5 + 0.5 * math.sin(u * 5.5 + q * 1.6 + ph)
            iri = V(1.0, 0.50, 0.46) * ir + V(0.42, 0.66, 1.0) * (1 - ir)
            base = V(0.92, 0.60, 0.26) * (1 - u) ** 2 + V(1.0, 0.86, 0.64) * (1 - (1 - u) ** 2)
            base = base * (1 - 0.7 * u * u) + iri * 0.7 * u * u
            base = base * (1 - 0.5 * rosa) + V(0.86, 0.66, 0.38) * 0.5 * rosa
            col.append(base * (0.55 + 0.45 * (1 - abs(q)) ** 0.7) * (1 + 0.10 * math.sin(u * 60 - abs(q) * 9))); gl.append(glow * (1.6 - 1.1 * u + 0.5 * u ** 4))
    k = len(vs)
    vs = np.array(vs); bot = vs - nrm * 0.35
    I = lambda i, j: i * m + j
    F = []
    for i in range(n - 1):
        for j in range(m - 1):
            F.append((I(i, j), I(i + 1, j), I(i + 1, j + 1), I(i, j + 1))); F.append((k + I(i, j), k + I(i, j + 1), k + I(i + 1, j + 1), k + I(i + 1, j)))
    edge = [I(i, 0) for i in range(n)] + [I(n - 1, j) for j in range(1, m)] + [I(i, m - 1) for i in range(n - 2, -1, -1)] + [I(0, j) for j in range(m - 2, 0, -1)]
    for x in range(len(edge)):
        e, f = edge[x], edge[(x + 1) % len(edge)]; F.append((e, k + e, k + f, f))
    p.add(np.vstack([vs, bot]), F, PIUMA); tingi(p, np.array(col + col), np.array(gl + gl))
    q = [vs[I(i, m // 2)] + nrm * 0.15 for i in range(0, n - 1, 2)]
    loft(p, RACHIDE, np.array(q), np.linspace(w * 0.045, w * 0.015, len(q)), nrm, 4)


def ala(L0=118.0, su=True):
    """L'ala destra (Y+). Origine all'attacco, il dorso guarda avanti. Tre strati di piume."""
    p = Pezzo(); n0 = V(1, 0.12, 0.10)
    if su: osso = [V(0, 0, 0), V(-6, 20, 20), V(-10, 42, 44), V(-13, 72, 62), V(-15, 98, 68)]; an = (-62, 33)
    else: osso = [V(0, 0, 0), V(-6, 20, 4), V(-9, 42, 8), V(-11, 66, 6), V(-12, 84, 0)]; an = (-82, -6)
    loft(p, PIUMA, spline(osso, 16), np.linspace(5.5, 2.0, 16), n0, 10)
    P = spline(osso, 40); sd = 100 if su else 400
    if su:
        tube(p, ORO, [v+V(4,0,2) for v in P],1.7,0.38,8)
        for j in range(6):
            o=P[4+j*5]+V(4.5,0,2)
            ball(p, ORO_S, o,(1.8,3.8,3.2),seg=12,ring=7)
            ball(p, IRIDE_L, o+V(1.6,0,0),(0.7,2.2,1.65),seg=10,ring=6)
            ball(p, PUPILLA, o+V(2.2,0,0),(0.42,0.65,1.42),seg=8,ring=5)
    def fila(num, u0, u1, lun, w, da, a0, a1, xoff, gl, ro, n=14, m=7):
        for k in range(num):
            u = k / (num - 1); o = P[int((u0 + (u1 - u0) * u) * 39)]
            a = math.radians(a0 + (a1 - a0) * u ** 0.85); d = V(-0.10, math.cos(a), math.sin(a))
            piuma(p, o + V(xoff, 0, 0), o + V(xoff, 0, 0) + unit(d) * lun(u), w * (0.9 + 0.2 * u), n0, sd + da + k, ro, n, m, -0.10, gl)
    fila(15, 0.06, 1.0, lambda u: L0 * (0.46 + 0.54 * math.sin(min(1, u * 1.12) * PI * 0.52)), 15.0, 0, an[0], an[1], -2.0, 0.12, 0.0, 26, 9)     # le remiganti
    fila(14, 0.04, 0.98, lambda u: L0 * (0.34 + 0.26 * u), 13.0, 40, an[0] + 4, an[1] + 3, 0.2, 0.10, 0.25)                                         # le secondarie
    fila(15, 0.02, 0.97, lambda u: L0 * (0.20 + 0.10 * u), 11.5, 80, an[0] + 8, an[1] + 8, 1.8, 0.085, 0.5, 13, 7)                                     # le copritrici
    fila(15, 0.02, 0.97, lambda u: L0 * (0.11 + 0.05 * u), 10.0, 120, an[0] + 14, an[1] + 14, 3.2, 0.07, 0.3, 11, 7)
    return p


MANO = V(40, 86, 0)      # dove sta il pugno (l'impugnatura dell'arma), dal centro: il braccio sta nel piano XY, si gira intorno a X


def braccio(aperta=False):
    """Un braccio umano fatto di energia, dalla luce del nucleo al pugno: origine nel centro."""
    p = Pezzo()
    K = [V(2, 12, 0), V(-6, 34, -1), V(-9, 53, -4), V(2, 66, -6), V(18, 77, -4), V(33, 84.6, -1)]
    P = spline(K, 67); t = np.linspace(0, 1, 67); SG = 34
    rr = np.interp(t, [0, 0.10, 0.22, 0.36, 0.48, 0.56, 0.66, 0.78, 0.92, 1.0], [2.5, 6.0, 7.0, 6.6, 4.9, 5.2, 5.7, 4.7, 3.1, 3.0])
    def fasci(u, th): return 1.0 - 0.10 * (1 - np.abs(np.sin(th * 2.5 + 2.2 * math.sin(u * 7)))) ** 2 * math.sin(max(u, 0.02) * PI)
    loft(p, ENERGIA, P, np.stack([rr, rr * 0.90], 1), (0, 0, 1), SG, disp=fasci)
    u = np.repeat(t, SG); u = np.concatenate([u, [0, 1]])
    caldo, freddo = V(1.0, 0.60, 0.22), V(0.10, 0.32, 1.0)
    k = np.clip(1 - u * 1.7, 0, 1)[:, None]; w = (0.5 + 0.5 * np.sin(u * 17))[:, None] * 0.25
    tingi(p, caldo * k + freddo * (1 - k) * (1 - w) + V(0.55, 0.62, 1.0) * (1 - k) * w, 0.07 + 0.22 * np.clip(1 - u * 1.6, 0, 1) + 0.05 * np.sin(u * 23) ** 2)
    B = p.bvh()
    # i fulmini che corrono sotto la pelle
    for j, (a, z) in enumerate(((1, 0), (1, 2.2), (-1, 0.6), (-1, -2.4), (0, 1), (0, -1))):
        S = P[4:66:6].copy(); rng = np.random.RandomState(20 + j); S += rng.normal(size=S.shape) * 0.6
        ax = V(-a, 0, 0) if a else V(0, 0, -z); S[:, 2] += z if a else 0
        Q = on_surface(B, S, ax if a else V(0, 0, -z), 0.10); run = []
        for q in Q:
            if run and np.linalg.norm(q - run[-1]) > 10: break
            run.append(q)
        if len(run) > 3: loft(p, LUCE_B, spline(run, len(run) * 2), np.linspace(0.6, 0.35, len(run) * 2), (0.2, 0.3, 0.9), 4)
    # la mano: palmo, pollice e quattro dita (chiuse sull'impugnatura, o aperte)
    G = MANO; m = Mat((0.22, 0.46, 1.0), 0.2, 0, glow=0.12, var=0.08)
    ball(p, m, G + V(-3.2, 0.2, 0.4), (4.4, 2.5, 4.6), rot(0, 12), 16, 10, None, 2.6)
    for i in range(4):
        z = 3.4 - i * 2.15; l = (1.0, 1.08, 1.0, 0.82)[i]
        if aperta: D = [V(0, 0.6, z), V(4.2 * l, 1.6, z * 1.18), V(7.6 * l, 1.2, z * 1.3), V(10.2 * l, -0.2, z * 1.36)]
        else: D = [V(-1.2, 2.2, z), V(2.4, 2.5, z), V(3.4, -0.4, z), V(1.6, -2.3, z), V(-0.8, -2.0, z)]
        loft(p, m, spline([G + q for q in D], 11), np.linspace(1.12, 0.85, 11) * (1 if i < 3 else 0.88), (0, 0, 1), 8)
    D = [V(-3.5, -1.8, 3.6), V(-0.6, -3.0, 4.6), V(2.6, -2.9, 3.8)] if not aperta else [V(-3.5, -1.8, 3.8), V(-0.8, -3.6, 6.4), V(2.2, -4.6, 8.6)]
    loft(p, m, spline([G + q for q in D], 8), np.linspace(1.35, 0.95, 8), (0, 0, 1), 8)
    for j in range(3): fulmine(p, V(4, 16, 0) + V(0, j * 18, 0), V(-12, 44, 8) + V(j * 12, j * 18, -j * 9), 0.28, 300 + j, 1.6, 11)
    return p


# i posti delle braccia: quanto sono girate intorno a X (gradi; 0 = a destra, 90 = in alto)
POSTI = (38, 8, -24, -58, 142, 172, 204, 238)
POSTI_C = (-12, -48, 192, 228)


def gira(e, yaw=0.0):
    """Porta il braccio al posto e: gira intorno all'asse X (avanti resta avanti)."""
    a = math.radians(e); c, s = math.cos(a), math.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]]) @ rot(0, yaw)


def armate(br, armi, posti=POSTI, s=1.0):
    """Tutte le braccia insieme, ognuna col suo arnese dritto (per la folla)."""
    p = Pezzo()
    for k, e in enumerate(posti):
        R = gira(e, (-4, 5, -2, 6)[k % 4])
        p.join(br, R, None, s)
        if armi: p.join(armi[k % len(armi)], rot((4, -3, 2, -8)[k % 4], (3, -4, 5, -2)[k % 4]), R @ MANO * s, 1.0)
    return p


# come sono messi i tre cerchi quando sta fermo (nel gioco girano)
CERCHI = ((rot(0, 0, 0) @ rot(78, 20, 0), 1.0), (rot(52, -62, 0), 0.93), (rot(-40, 35, 24), 0.865), (rot(8, 0, 62), 0.80))

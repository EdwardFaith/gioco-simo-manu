# EYE IN THE SKY - (Claude di Simo) LE MANI NUOVE IN PRIMA PERSONA, quelle dei corpi nuovi (statua, cacciatrice, veterano).
# Stesse giunture di Tools/mani_blender.py (FpHand in Terra/EyeSurvivorFaction.cpp): cambiano solo i modelli, le mosse restano.
#   IM = Seguaci, la destra: metallo.  IC = Seguaci, la sinistra: carne col mezzo guanto.  S = Fedeli: marmo e oro.  W = Fnord: le chele piccole sotto le falci.
#   Con la R in fondo (IMR, ICR, SR, WR) = guscio saltato: niente giaccone, marmo spaccato con la luce dentro, chitina aperta.
# Pezzi: Braccio (x -27..-3), Omero (gomito x 0 .. spalla x -30), Palmo, Dito (4.4), Punta (3.9), Pollice (5.6). Dorso = -Z, palmo = +Z.
# Uso: blender -b --factory-startup --python Tools/prima_blender.py -- foto|fbx <cartella> [IM IC S W IMR ICR SR WR]
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mani_blender as MB
from modelli_lib import *
from mathutils import noise, Vector as Vt
import bpy
import numpy as np
from incursore_blender import FERRO, FERRO_S, CROMO, CUOIO_S, GOMMA, OTTONE, SPIA, BRACE
from veterano_blender import ROSSO, ROSSO_S, ACCIAIO, PELLE_G, PELLE_B, FIBRA
from cacciatrice_blender import LACCA, LACCA_C, OSSO, TEND, ACIDO
from statua_blender import MARMO, MARMO_D, ORO, LUCE

UOMO = Mat((0.40, 0.225, 0.155), 0.46, 0.0, edge=(0.55, 0.34, 0.25), var=0.14, groove=0.8)
UOMO_S = Mat((0.30, 0.13, 0.10), 0.5, 0.0, var=0.2, groove=0.6)
UNGHIA = Mat((0.46, 0.33, 0.26), 0.28, 0.0, var=0.1)
CICATR = Mat((0.46, 0.20, 0.16), 0.4, 0.0, var=0.2)
SY = (1, -1)


def arto(p, mat, x0, x1, ry, rz, exp=2.1, n=26, seg=28, muovi=None):
    """Un segmento lungo X; ry, rz(t) i raggi; muovi(dir) la superficie."""
    xs = np.linspace(x0, x1, n); t = np.linspace(0, 1, n)
    loft(p, mat, [V(x, 0, 0) for x in xs], np.stack([rz(t), ry(t)], 1), ref=(0, 0, 1), seg=seg, exp=exp)
    if muovi is not None:
        P = p.v[-1]; p.v[-1] = np.array([q + (q - V(q[0], 0, 0)) * muovi(q) for q in P])


def rug(k, amp, s=0): return lambda q: amp * noise.noise(Vt((q[0] * k + s, q[1] * k * 1.4 - s, q[2] * k * 1.4)))


def pieghe(amp=0.05, k=1.0, s=0): return lambda q: amp * math.sin(q[0] * k + 1.3 * math.atan2(q[1], q[2]) + 2.2 * noise.noise(Vt((q[0] * 0.13 + s, q[1] * 0.2, q[2] * 0.2)))) + 0.5 * amp * noise.noise(Vt((q[0] * 0.5, q[1] * 0.5, q[2] * 0.5 + s)))


def falange(p, mat, L, r0, r1, nocca=0.10, seme=0, polpa=0.0):
    """Una falange vera: nocca larga, stretta in mezzo, polpastrello."""
    n = 13; xs = np.linspace(-0.45, L, n); t = np.linspace(0, 1, n); r = (r0 + (r1 - r0) * t) * (1 + nocca * (np.exp(-(t / 0.16) ** 2) + 0.7 * np.exp(-((t - 0.95) / 0.14) ** 2)) - 0.05 * np.sin(t * PI))
    loft(p, mat, [V(x, 0, polpa * math.sin(a * PI)) for x, a in zip(xs, t)], np.stack([r * 0.90, r], 1), ref=(0, 0, 1), seg=18, exp=2.2); ball(p, mat, (L, 0, 0), (r1 * 0.98, r1, r1 * 0.90), seg=16, ring=9)


def crepe(p, C, seme, n=5, r=0.16):
    """Le crepe del marmo con la luce dentro: C(u, a) -> punto sulla superficie."""
    rs = np.random.RandomState(seme)
    for k in range(n):
        u, a = rs.uniform(0.08, 0.8), rs.uniform(-2.6, 2.6); q = []
        for i in range(6): q.append(C(min(0.97, u), a)); u += rs.uniform(0.02, 0.07); a += rs.normal() * 0.42
        tube(p, LUCE, q, r, r * 0.35, 5, 16)


# ---------------------------------------------------------------- SEGUACI
def giacca(p, x0, x1, r0, r1, seme, polsino=False):
    arto(p, PELLE_G, x0, x1, lambda t: r0 + (r1 - r0) * t, lambda t: (r0 + (r1 - r0) * t) * 0.92, 2.2, 44, 34, pieghe(0.055, 0.85, seme))
    if polsino:
        arto(p, PELLE_B, x1 - 4.2, x1 + 0.5, lambda t: r1 + 0.35 + 0 * t, lambda t: (r1 + 0.35) * 0.94 + 0 * t, 2.3, 8, 34, pieghe(0.012, 1.2, seme)); ring_tube(p, PELLE_B, [V(x1 + 0.4, C_(a) * (r1 + 0.25), S_(a) * (r1 + 0.2) * 0.94) for a in np.arange(30) / 30 * 2 * PI], 0.34, 6)
        for k in range(2): cyl(p, OTTONE, (x1 - 3.1 + k * 2.0, 0.6, -(r1 + 0.35) * 0.94), (x1 - 3.1 + k * 2.0, 0.6, -(r1 + 0.75) * 0.94), 0.55, 0.45, 12, 0.2)
    # la cucitura lunga
    for i in range(int(abs(x1 - x0) / 1.1)): x = x0 + (i + 0.5) * 1.1 * (1 if x1 > x0 else -1); r = r0 + (r1 - r0) * (x - x0) / (x1 - x0); box(p, CUOIO_S, (x, r * 0.99, 0.6), (0.62, 0.18, 0.16), bev=0.3)


C_, S_ = math.cos, math.sin


def seguace(ferro, nudo):
    out = {}; b = Pezzo(); m = Pezzo(); p = Pezzo(); d, q, th = Pezzo(), Pezzo(), Pezzo()
    if ferro:
        for s in SY: cyl(b, ACCIAIO, (-27, s * 1.6, -0.4), (-3.4, s * 1.25, -0.2), 0.95, 0.85, 14)
        for k, (y, z, r) in enumerate(((0, -2.3, 1.35), (2.4, 0.3, 1.2), (-2.4, 0.3, 1.2), (0, 2.1, 1.25))):
            tube(b, FIBRA, [V(-26, y * 1.1, z * 1.1), V(-17, y * 1.35, z * 1.35), V(-9, y * 0.95, z * 0.95), V(-4, y * 0.6, z * 0.6)], r, 0.5, 9, 22, 7, 0.12)
        for s in SY: cyl(b, FERRO_S, (-24, s * 3.5, -1.5), (-14, s * 3.1, -1.6), 0.85, 0.85, 12, 0.1); cyl(b, CROMO, (-14, s * 3.1, -1.6), (-5, s * 2.3, -1.4), 0.42, 0.42, 10)
        for x, r in ((-4.6, 2.9), (-3.4, 3.2), (-2.4, 2.9)): cyl(b, FERRO if r < 3 else CROMO, (x - 0.5, 0, 0), (x + 0.5, 0, 0), r, r, 26, 0.2)
        if not nudo:
            giacca(b, -27.5, -11.5, 5.5, 4.7, 3, True)
            grid_plate(b, ROSSO, lambda u, v: (lambda a: (V(-21 + 8 * u, S_(a) * 5.75, -C_(a) * 5.5), V(0, S_(a), -C_(a))))(math.radians(-62 + 124 * v)), 10, 16, 0.6, trim=ACCIAIO, trim_r=0.22)
            for x in (-20, -14): [ball(b, CROMO, (x, S_(a) * 6.3, -C_(a) * 6.05), 0.42, seg=10, ring=6) for a in (-0.8, 0.8)]
        # il palmo: telaio di ferro, tendini, piastra sul dorso
        ball(p, FERRO, (1.0, 0, 0), (5.0, 3.7, 1.35), seg=26, ring=14, exp=3.0); box(p, ROSSO_S, (0.9, 0, -1.45), (5.6, 5.8, 0.6), bev=0.35); box(p, FERRO_S, (0.9, 0, -1.8), (3.0, 3.0, 0.4), bev=0.3); cyl(p, SPIA, (0.9, 0, -1.95), (0.9, 0, -2.1), 0.55, 0.5, 12)
        for k in range(4): y = -2.85 + k * 1.9; cyl(p, CROMO, (5.0, y - 0.75, -0.1), (5.0, y + 0.75, -0.1), 0.95, 0.95, 16, 0.12); tube(p, ACCIAIO, [V(-2.6, y * 0.55, -1.2), V(1, y * 0.85, -1.75), V(4.6, y, -1.05)], 0.22, 0.2, 6, 10)
        box(p, GOMMA, (1.4, 0, 1.25), (5.6, 5.4, 0.6), bev=0.4); ball(p, FERRO_S, (-0.8, -2.9, 0.6), (2.2, 1.4, 1.2), seg=18, ring=10); cyl(p, CROMO, (-3.6, 0, 0), (-2.5, 0, 0), 2.7, 2.9, 24, 0.15)
        def dita(o, L, r0, r1, punta):
            box(o, FERRO, (L * 0.5, 0, 0), (L * 0.74, r0 * 1.55, r0 * 1.5), bev=0.35, taper=r1 / r0)
            for x in (0.0, L * 0.94): cyl(o, CROMO, (x, -r0 * 0.94, 0), (x, r0 * 0.94, 0), r0 * 0.74, r0 * 0.74, 14, 0.14)
            box(o, ROSSO_S, (L * 0.48, 0, -r0 * 0.88), (L * 0.6, r0 * 1.3, 0.3), bev=0.35); cyl(o, ACCIAIO, (0.2, 0, r0 * 0.75), (L * 0.85, 0, r0 * 0.62), 0.2, 0.2, 8)
            if punta: ball(o, GOMMA, (L * 0.92, 0, 0.12), (1.15, r1 * 0.98, r1 * 0.86), seg=16, ring=10); box(o, ACCIAIO, (L * 0.96, 0, -r1 * 0.72), (1.4, r1 * 1.3, 0.24), bev=0.3)
        dita(d, 4.4, 0.98, 0.90, False); dita(q, 3.6, 0.90, 0.78, True); dita(th, 5.4, 1.12, 0.92, True)
        # l'omero: fascio d'acciaio, gomito a snodo
        cyl(m, FERRO, (0, -3.1, 0), (0, 3.1, 0), 3.1, 3.1, 26, 0.12); cyl(m, CROMO, (0, -3.6, 0), (0, 3.6, 0), 1.5, 1.5, 16, 0.2); arto(m, FERRO_S, -2, -30, lambda t: 3.4 + 1.0 * t, lambda t: 3.2 + 1.0 * t, 2.6, 16, 22)
        for s in SY: cyl(m, CROMO, (-3, s * 3.0, -2.0), (-14, s * 4.0, -2.4), 0.6, 0.6, 10); cyl(m, FERRO, (-13, s * 4.0, -2.4), (-27, s * 4.6, -2.2), 1.1, 1.1, 14, 0.1)
    else:
        # la carne: avambraccio con muscoli, vene, cicatrice cucita
        arto(b, UOMO, -27, -2.4, lambda t: 4.5 - 1.75 * t ** 1.25 + 0.25 * np.sin(t * 6), lambda t: 3.8 - 1.45 * t ** 1.1, 2.05, 36, 34, rug(0.22, 0.05, 4)); B = b.bvh()
        for y, s in ((0.6, 61), (-1.3, 77), (1.9, 12)): vein(b, UOMO_S, B, [V(-24, y, -50), V(-15, y * 0.5 - 0.5, -50), V(-5, y * 0.8, -50)], V(0, 0, 1), 0.20, 18, 0.5, s)
        T = [w for w in on_surface(B, [V(-10 + 0.9 * i, -1.6 + 0.28 * i, -50) for i in range(6)], V(0, 0, 1), 0.05) if w is not None]; tube(b, CICATR, T, 0.30, 0.22, 7, 14)
        for w in T: tube(b, CUOIO_S, [w + V(0.35, -0.8, 0.1), w + V(0, 0, -0.32), w + V(-0.35, 0.8, 0.1)], 0.09, 0.09, 5, 8)
        if not nudo: giacca(b, -27.5, -10.5, 5.5, 4.7, 9, True)
        else: arto(b, PELLE_B, -27.4, -21.5, lambda t: 5.0 - 0.1 * t, lambda t: 4.5 - 0.1 * t, 2.2, 16, 30, pieghe(0.10, 1.6, 5))      # lo straccio che resta
        guanto = PELLE_B
        ball(p, UOMO, (1.0, 0, 0), (5.1, 3.75, 1.5), seg=30, ring=16, exp=2.6); ball(p, UOMO, (-0.8, -2.4, 0.65), (3.1, 1.8, 1.45), seg=20, ring=12); ball(p, UOMO, (-0.6, 2.2, 0.6), (3.0, 1.5, 1.1), seg=18, ring=10)
        if not nudo:
            f = lambda u, v: (lambda a: (V(-3.2 + 6.6 * u, S_(a) * (3.55 + 0.45 * S_(u * 2.6)), -C_(a) * (1.55 + 0.30 * S_(u * PI)) - 0.02), V(0, S_(a) * 0.7, -C_(a))))(math.radians(-104 + 208 * v)); grid_plate(p, guanto, f, 16, 40, 0.35, trim=CUOIO_S, trim_r=0.22)
            tube(p, CUOIO_S, [V(3.0, 3.9 * C_(q), 1.95 * S_(q) + 0.1) for q in np.linspace(-0.2, PI + 0.2, 16)], 0.42, 0.42, 7)      # la cinghia sul palmo
            box(p, CUOIO_S, (-2.0, 0, -1.95), (1.5, 4.4, 0.35), bev=0.3); cyl(p, OTTONE, (-2.0, 1.2, -2.1), (-2.0, 1.2, -2.35), 0.5, 0.42, 12)
        for k in range(4):
            y = -2.85 + k * 1.9; ball(p, UOMO, (4.95, y, -0.42), (1.05, 0.88, 0.86), seg=14, ring=9); tube(p, UOMO, [V(-1.4, y * 0.5, -1.35), V(2, y * 0.85, -1.52), V(4.6, y, -1.0)], 0.26, 0.30, 7, 12)
        falange(d, UOMO, 4.4, 0.93, 0.85, 0.10); [box(d, UOMO_S, (4.0 + 0.22 * i, 0, -0.80), (0.07, 0.8, 0.07), bev=0.3) for i in range(3)]
        falange(q, UOMO, 3.5, 0.84, 0.74, 0.08, polpa=0.06); ball(q, UNGHIA, (3.35, 0, -0.55), (0.72, 0.56, 0.20), seg=14, ring=8)
        falange(th, UOMO, 5.2, 1.10, 0.90, 0.12); ball(th, UNGHIA, (5.0, 0, -0.68), (0.85, 0.68, 0.22), seg=14, ring=8)
        arto(m, UOMO, 0.6, -30, lambda t: 4.3 + 1.5 * np.sin(np.clip(t * 1.2, 0, 1) * PI) ** 1.2 + 1.0 * t, lambda t: 3.9 + 1.5 * np.sin(np.clip(t * 1.2, 0, 1) * PI) ** 1.2 + 1.0 * t, 2.05, 30, 32, rug(0.2, 0.04, 8)); ball(m, UOMO, (0, 0, 0), (4.5, 4.4, 4.0), seg=22, ring=14)
    if not nudo: giacca(m, 2.0, -30, 5.7, 6.9, 14); ball(m, PELLE_G, (0.6, 0, 0), (5.4, 5.7, 5.2), seg=26, ring=16)
    out.update(Braccio=b, Omero=m, Palmo=p, Dito=d, Punta=q, Pollice=th); return out


# ---------------------------------------------------------------- FEDELI: marmo scolpito, giunture e nocche d'oro
def fedele(rotto):
    out = {}; b, m, p, d, q, th = [Pezzo() for _ in range(6)]
    fy, fz = (lambda t: 4.1 - 1.55 * t ** 1.2 + 0.35 * np.sin(np.clip(t * 1.5, 0, 1) * PI)), (lambda t: 3.6 - 1.35 * t ** 1.1 + 0.25 * np.sin(np.clip(t * 1.5, 0, 1) * PI))
    if rotto:      # spezzato in anelli storti attorno a un filo di luce
        for i, (a, e) in enumerate(((-27, -20.5), (-19.6, -13.0), (-12.0, -7.4), (-6.6, -2.6))):
            z = Pezzo(); arto(z, MARMO, a, e, lambda t, a=a, e=e: fy((a + (e - a) * t + 27) / 24.6) * 0.98, lambda t, a=a, e=e: fz((a + (e - a) * t + 27) / 24.6) * 0.98, 2.1, 10, 30, rug(0.9, 0.12, i * 7)); c = V((a + e) / 2, 0, 0); R = rot(*(np.random.RandomState(i).normal(size=3) * 4)); b.join(z, R, c - R @ c + V(0, 0.3 * (-1) ** i, 0.2 * (-1) ** i))
        tube(b, LUCE, [V(-27, 0, 0), V(-16, 0.4, -0.3), V(-3, 0, 0)], 1.9, 1.4, 10, 20)
        for k in range(12): r = np.random.RandomState(40 + k); a = r.uniform(0, 6.28); x = r.uniform(-25, -4); box(b, MARMO, (x, C_(a) * 5.0, S_(a) * 4.6), r.uniform(0.4, 1.2, 3), rot(*r.uniform(0, 180, 3)), 0.3)
    else: arto(b, MARMO, -27, -2.6, fy, fz, 2.1, 38, 36, rug(0.25, 0.028, 2))
    S = lambda u, a: V(-27 + 24 * u, C_(a) * (fy(np.array(u)) + 0.02), S_(a) * (fz(np.array(u)) + 0.02)); crepe(b, S, 3, 9 if rotto else 3, 0.17)
    for x, r in ((-5.0, 2.95), (-3.4, 2.8)): cyl(b, ORO, (x - 0.55, 0, 0), (x + 0.55, 0, 0), r, r * 0.98, 32, 0.25)
    if not rotto:      # il bracciale traforato: due cerchi, i raggi, l'occhio
        for x in (-19.5, -12.0): cyl(b, ORO, (x - 0.5, 0, 0), (x + 0.5, 0, 0), float(fy(np.array((x + 27) / 24.6))) + 0.45, float(fy(np.array((x + 27) / 24.6))) + 0.4, 36, 0.25)
        for i in range(12): a = i / 12 * 2 * PI; tube(b, ORO, [S(0.32, a) * V(1, 1.05, 1.05), S(0.46, a + 0.26) * V(1, 1.06, 1.06), S(0.60, a) * V(1, 1.07, 1.07)], 0.26, 0.26, 6, 12)
        ball(b, ORO, (-15.8, 0, -4.0), (1.9, 1.5, 0.8), seg=18, ring=10); ball(b, LUCE, (-15.8, 0, -4.55), (0.8, 0.8, 0.45), seg=14, ring=9)
    gy, gz = (lambda t: 4.0 + 1.3 * np.sin(np.clip(t * 1.2, 0, 1) * PI) + 0.9 * t), (lambda t: 3.7 + 1.3 * np.sin(np.clip(t * 1.2, 0, 1) * PI) + 0.8 * t)
    arto(m, MARMO, -1.5, -30, gy, gz, 2.1, 34, 34, rug(0.25, 0.028, 9)); ball(m, ORO, (0, 0, 0), (3.9, 4.2, 3.8), seg=26, ring=16); ring_tube(m, ORO, [V(-3.2, C_(a) * 4.5, S_(a) * 4.2) for a in np.arange(30) / 30 * 2 * PI], 0.5, 8)
    crepe(m, lambda u, a: V(-1.5 - 28.5 * u, C_(a) * (gy(np.array(u)) + 0.02), S_(a) * (gz(np.array(u)) + 0.02)), 8, 8 if rotto else 3, 0.18); cyl(m, ORO, (-22.6, 0, 0), (-21.2, 0, 0), 5.6, 5.6, 36, 0.25)
    ball(p, MARMO, (1.0, 0, 0), (5.1, 3.7, 1.5), seg=30, ring=16, exp=2.6); ball(p, MARMO, (-0.8, -2.35, 0.65), (3.0, 1.75, 1.4), seg=20, ring=12); ball(p, MARMO, (-0.6, 2.2, 0.55), (3.0, 1.45, 1.05), seg=18, ring=10)
    for k in range(4): y = -2.85 + k * 1.9; ball(p, ORO, (5.0, y, -0.1), (0.98, 0.90, 0.96), seg=16, ring=10); tube(p, MARMO, [V(-1.6, y * 0.45, -1.32), V(2, y * 0.85, -1.5), V(4.4, y, -1.0)], 0.24, 0.28, 7, 12)
    ring_tube(p, ORO, [V(1.2 + 1.5 * C_(a), 1.5 * S_(a), -1.55 - 0.06 * C_(2 * a)) for a in np.arange(28) / 28 * 2 * PI], 0.20, 6); ball(p, LUCE, (1.2, 0, -1.42), (0.85, 0.85, 0.36), seg=16, ring=9)      # lo stigma di luce
    ball(p, LUCE, (1.2, 0, 1.28), (1.0, 1.0, 0.36), seg=16, ring=9)
    crepe(p, lambda u, a: V(-3 + 8 * u, 3.0 * S_(a * 0.4), -1.40 - 0.16 * C_(a)), 5, 6 if rotto else 2, 0.12)
    falange(d, MARMO, 4.4, 0.90, 0.82, 0.08); cyl(d, ORO, (2.0, 0, 0), (2.7, 0, 0), 0.96, 0.96, 24, 0.25); ball(q, ORO, (0, 0, 0), (0.86, 0.88, 0.84), seg=16, ring=10); falange(q, MARMO, 3.6, 0.80, 0.68, 0.04); ball(q, ORO, (3.4, 0, -0.48), (0.7, 0.5, 0.20), seg=14, ring=8)
    falange(th, MARMO, 5.3, 1.06, 0.86, 0.10); cyl(th, ORO, (2.6, 0, 0), (3.4, 0, 0), 1.10, 1.08, 24, 0.25); ball(th, ORO, (5.0, 0, -0.64), (0.8, 0.6, 0.22), seg=14, ring=8)
    if rotto: crepe(d, lambda u, a: V(4.2 * u, 0.86 * C_(a), 0.80 * S_(a)), 1, 3, 0.09); crepe(q, lambda u, a: V(3.4 * u, 0.76 * C_(a), 0.70 * S_(a)), 2, 3, 0.08); crepe(th, lambda u, a: V(5 * u, 1.0 * C_(a), 0.9 * S_(a)), 3, 3, 0.09)
    out.update(Braccio=b, Omero=m, Palmo=p, Dito=d, Punta=q, Pollice=th); return out


# ---------------------------------------------------------------- FNORD: le chele piccole, chitina a placche, artigli d'osso
def fnord(nudo):
    out = {}; b, m, p, d, q, th = [Pezzo() for _ in range(6)]; G = TEND if nudo else LACCA_C
    arto(b, G, -27, -2.4, lambda t: 3.7 - 1.5 * t, lambda t: 3.3 - 1.25 * t, 2.2, 26, 26, rug(0.4, 0.06, 1)); arto(m, G, 0, -30, lambda t: 3.6 + 1.6 * t, lambda t: 3.4 + 1.5 * t, 2.2, 24, 26, rug(0.4, 0.06, 5)); ball(m, TEND, (0, 0, 0), (4.0, 4.0, 3.8), seg=20, ring=12)
    for o, X, r0, r1 in ((b, np.linspace(-26, -6.5, 5), 4.6, 3.0), (m, np.linspace(-4, -27, 5), 4.9, 6.2)):
        for k, x in enumerate(X):
            if nudo and k in (1, 2, 4): continue
            r = r0 + (r1 - r0) * k / 4; grid_plate(o, LACCA, lambda u, v, x=x, r=r: (lambda a: (V(x - 2.6 + 6.4 * u, S_(a) * r * (1.10 - 0.14 * u), -C_(a) * r * (1.04 - 0.14 * u)), V(-0.1, S_(a), -C_(a))))(math.radians(-118 + 236 * v)), 10, 26, 0.45, trim=OSSO, trim_r=0.24)
            tube(o, OSSO, [V(x - 1, 0, -r * 1.05), V(x - 2.6, 0, -r * 1.05 - 2.0), V(x - 5.0, 0, -r * 1.05 - 2.9)], 0.62, 0.08, 7, 10)
    for s in SY: ball(b, ACIDO, (-8, s * 2.9, 0.8), (1.5, 0.8, 1.1), seg=14, ring=9)
    if nudo: [tube(b, TEND, [V(-25, 2.6 * C_(a), 2.4 * S_(a)), V(-14, 2.9 * C_(a + 0.4), 2.6 * S_(a + 0.4)), V(-3, 1.8 * C_(a + 0.6), 1.7 * S_(a + 0.6))], 0.75, 0.4, 7, 18) for a in np.arange(7) / 7 * 2 * PI]
    ball(p, G, (1.0, 0, 0), (5.0, 3.6, 1.6), seg=26, ring=14, exp=2.4); ball(p, TEND, (1.2, 0, 0.7), (4.2, 3.0, 1.2), seg=20, ring=12)
    if not nudo: grid_plate(p, LACCA, lambda u, v: (V(-3.4 + 8.4 * u, (2 * v - 1) * (3.3 + 0.7 * S_(u * 2.6)), -1.75 + 1.1 * (2 * v - 1) ** 2), unit(V(0, (2 * v - 1) * 0.6, -1))), 16, 20, 0.4, trim=OSSO, trim_r=0.24)
    for k in range(4): y = -2.85 + k * 1.9; ball(p, TEND, (5.0, y, -0.1), (0.95, 0.88, 0.92), seg=14, ring=9); cyl(p, OSSO, (3.8, y, -1.4), (3.0, y, -2.7), 0.36, 0.05, 6, 0.02)
    falange(d, LACCA_C, 4.4, 0.90, 0.76, 0.16); cyl(d, OSSO, (3.4, 0, -0.7), (2.6, 0, -1.6), 0.28, 0.04, 6, 0.02); falange(q, LACCA, 2.0, 0.80, 0.66, 0.12); tube(q, OSSO, [V(1.6, 0, -0.1), V(3.4, 0, -0.2), V(5.0, 0, 0.5), V(6.2, 0, 1.9)], 0.68, 0.05, 9, 20)
    falange(th, LACCA_C, 4.0, 1.04, 0.80, 0.14); tube(th, OSSO, [V(3.6, 0, -0.1), V(5.2, 0, 0), V(6.8, 0, 1.2)], 0.72, 0.05, 9, 16)
    out.update(Braccio=b, Omero=m, Palmo=p, Dito=d, Punta=q, Pollice=th); return out


STILI = {"IM": lambda: seguace(True, False), "IMR": lambda: seguace(True, True), "IC": lambda: seguace(False, False), "ICR": lambda: seguace(False, True), "S": lambda: fedele(False), "SR": lambda: fedele(True), "W": lambda: fnord(False), "WR": lambda: fnord(True)}
TRI = dict(Braccio=6500, Omero=5000, Palmo=4500, Dito=1100, Punta=1100, Pollice=1500)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart, st = a[0], os.path.abspath(a[1]), a[2:] or list(STILI); clear(); os.makedirs(cart, exist_ok=True)
    if modo == "fbx":
        for s in st:
            for k, p in STILI[s]().items():
                o = to_object(finish(p, 12, 3.0), "SM_FP%s_%s" % (s, k)); t = sum(len(f.vertices) - 2 for f in o.data.polygons)
                if t > TRI[k]: o.modifiers.new("D", 'DECIMATE').ratio = TRI[k] / t
                export_fbx([o], cart); bpy.data.objects.remove(o)
            print("PRIMA", s, flush=True)
        return
    # la foto: come si vedono giocando, le due mani dal basso
    for nome, (sx, dx) in {"seguaci": ("IC", "IM"), "seguaci_rotto": ("ICR", "IMR"), "fedeli": ("S", "S"), "fedeli_rotto": ("SR", "SR"), "fnord": ("W", "W"), "fnord_rotto": ("WR", "WR")}.items():
        if a[2:] and nome not in a[2:]: continue
        clear(); t = Pezzo()
        for st_, sg, g in ((sx, -1, 28), (dx, 1, 62)):
            h = MB.mano(STILI[st_](), g, 18); R = rot(20, -14 * sg, 0) @ np.diag([1, 1, 1]); R = R @ (np.diag([1, 1, 1]) if sg < 0 else np.diag([1, -1, 1])); t.join(h, R, V(30, sg * 13, -14))
        to_object(finish(t, 10, 3.0), nome).data.materials.append(preview_material()); photo(os.path.join(cart, "prima_%s.png" % nome), (32, 0, -11), 52, yaw=180, pitch=20, size=(1100, 620), lens=34, sky=(0.20, 0.21, 0.24), samples=24); print("PRIMA foto", nome, flush=True)


if __name__ == "__main__": main()

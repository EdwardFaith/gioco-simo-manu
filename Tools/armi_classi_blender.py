# EYE IN THE SKY - (Claude di Simo) LE 27 ARMI DELLE CLASSI, a pezzi che si ricompongono (scelte da Simo il 28/12/2026).
#   Seguaci: le piastre dell'avambraccio si aprono e i pezzi diventano l'arma.  Fedeli: schegge che si incastrano.  Fnord: la muta.
# Pezzi: N il nucleo, M quello che gira o rincula, A B C D le piastre (o le schegge) che si muovono da sole. Terra/EyeMorphArms.cpp li anima.
# Qui si modella comodo: +X avanti, +Z in su, polso a x -3; in fondo il pezzo si gira come le mani (dorso = -Z).
# Uso: blender -b --factory-startup --python Tools/armi_classi_blender.py -- foto|fbx <cartella> [KF1 KF2 ...]
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mani_classi_blender import *

VERN = {"KF": LAMIERA, "KA": OLIVA, "KN": Mat((0.115, 0.125, 0.135), 0.34, 0.55, edge=(0.52, 0.50, 0.44), var=0.28, groove=0.8)}
FUSO_C = Mat((1.0, 0.62, 0.16), 0.3, 0.0, glow=1.0, var=0.1)
RAME = Mat((0.46, 0.20, 0.095), 0.30, 0.95, edge=(0.80, 0.48, 0.28), var=0.3, groove=0.7)
BLU = Mat((0.20, 0.55, 1.0), 0.2, 0.0, glow=0.9, var=0.05)
VETRO = Mat((0.55, 0.030, 0.022), 0.05, 0.10, glow=0.30, var=0.15)
CARBONE = Mat((0.028, 0.029, 0.032), 0.62, 0.45, edge=(0.17, 0.17, 0.18), var=0.35)


def P5(): return {k: Pezzo() for k in "NMABCD"}


def tubo(p, m, x0, x1, r, y=0.0, z=0.0, r2=None, seg=28, bev=0.12): cyl(p, m, (x0, y, z), (x1, y, z), r, r2, seg, bev)


def canna(p, m, x0, x1, r, y=0.0, z=0.0, foro=0.62, seg=28):
    """Una canna vera: parete, bocca col bordo, buco nero profondo."""
    a = np.arange(seg) / seg * 2 * PI; c, s = np.cos(a), np.sin(a); prof = [(x0, r), (x1 - r * 0.25, r), (x1 - r * 0.08, r * 1.0), (x1, r * 0.90), (x1, r * foro * 1.08), (x1 - r * 0.10, r * foro), (x1 - r * 3.2, r * foro)]
    v = np.vstack([np.stack([np.full(seg, x), y + c * q, z + s * q], 1) for x, q in prof]); n = len(prof)
    F = [(i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j) for i in range(n - 1) for j in range(seg)]
    p.add(v, F, m, np.repeat([1.0, 1.0, 1.15, 1.25, 1.0, 0.4, 0.08], seg)); cyl(p, CARBONE, (x1 - r * 3.3, y, z), (x1 - r * 3.1, y, z), r * foro * 1.05, None, seg, 0.02)


def giro(p, m, x, r, g, y=0.0, z=0.0, seg=6): ring_tube(p, m, [V(x, y + C_(a) * r, z + S_(a) * r) for a in np.linspace(0, 2 * PI, 40, endpoint=False)], g, seg)


def viti(p, m, x, r, n, g=0.34, a0=0.0, y=0.0, z=0.0):
    for i in range(n): a = a0 + i / n * 2 * PI; d = V(0, C_(a), S_(a)); c = V(x, y, z) + d * r; cyl(p, m, c - d * 0.2, c + d * 0.34, g, g * 0.86, 6, 0.05)


def molla(p, m, x0, x1, R, r, giri, y=0.0, z=0.0): tube(p, m, [V(x0 + (x1 - x0) * t, y + C_(t * giri * 2 * PI) * R, z + S_(t * giri * 2 * PI) * R) for t in np.linspace(0, 1, giri * 9)], r, r, 6, giri * 14)


def pistone(p, x0, x1, y, z, r=0.9, corsa=0.55, m=FERRO):
    x = x0 + (x1 - x0) * corsa; tubo(p, m, x0, x, r, y, z); giro(p, OTTONE, x - 0.3, r * 1.03, 0.16, y, z); tubo(p, CROMO, x, x1, r * 0.55, y, z); ball(p, FERRO_S, (x1, y, z), r * 0.85, seg=14, ring=9)


def cavo(p, m, pts, r=0.34):
    q = spline([V(*x) for x in pts], 30); tube(p, m, q, r, r, 8)
    for e, f in ((q[0], q[2]), (q[-1], q[-3])): d = unit(f - e); cyl(p, OTTONE, e - d * 0.2, e + d * 1.0, r * 1.45, None, 12, 0.05)


def guscio(p, m, x0, x1, r, a0, a1, th=0.7, orlo=FERRO_S, muso=0.0):
    """Una piastra curva coi solchi, il bordo spesso, i bulloni e una nervatura. Gli angoli si misurano dall'alto."""
    f = lambda u, v: (lambda a, q: (V(x0 + (x1 - x0) * u, S_(a) * q, C_(a) * q), V(0, S_(a), C_(a))))(math.radians(a0 + (a1 - a0) * v), r - muso * u ** 2 - 0.22 * math.exp(-((u - 0.30) / 0.035) ** 2) - 0.22 * math.exp(-((u - 0.74) / 0.035) ** 2))
    grid_plate(p, m, f, 26, 20, th, trim=orlo, trim_r=0.20)
    for u in (0.12, 0.52, 0.90):
        for v in (0.12, 0.88): q, d = f(u, v); cyl(p, CROMO, q + d * th * 0.6, q + d * (th + 0.34), 0.36, 0.30, 6, 0.05)
    q = [f(u, 0.5) for u in np.linspace(0.36, 0.68, 6)]; tube(p, orlo, [a + d * (th + 0.05) for a, d in q], 0.34, 0.34, 8, 14)


def quattro(o, m, x0, x1, r, th=0.75, orlo=OTTONE, muso=0.6, apre=78):
    """Le quattro piastre che si aprono: sopra, sotto, i due fianchi."""
    for k, a in zip("ABCD", (0, 90, 180, 270)): guscio(o[k], m, x0, x1, r, a - apre / 2, a + apre / 2, th, orlo, muso)


def telaio(p, r=4.4, x0=-26, x1=-2):
    """L'anima dell'avambraccio: due montanti, tre centine, i tubi, un cuore scuro."""
    tubo(p, FERRO_S, x0, x1, r * 0.50); [giro(p, FERRO, x, r * 0.84, 0.52) for x in np.linspace(x0 + 1, x1 - 1, 4)]
    for i in range(6): a = i / 6 * 2 * PI + 0.3; tube(p, (FERRO, RAME, FERRO, GOMMA, FERRO, RAME)[i], [V(x0, C_(a) * r * 0.80, S_(a) * r * 0.80), V((x0 + x1) / 2, C_(a + 0.12) * r * 0.90, S_(a + 0.12) * r * 0.90), V(x1, C_(a) * r * 0.78, S_(a) * r * 0.78)], 0.50, 0.50, 8, 20)
    viti(p, CROMO, x1 - 1, r * 0.86, 8, 0.30)


def KF1():
    """IL MAGLIO: una testa di pressa sui due pistoni, con la faccia a denti e l'incudine rovente dietro."""
    o = P5(); n, m = o["N"], o["M"]; telaio(n, 5.4); [pistone(n, -25, -3, s * 5.2, 0.0, 1.35, 0.7) for s in SY]; tubo(n, FERRO, -4, 1, 5.4); viti(n, OTTONE, -1.5, 5.4, 10, 0.4); quattro(o, LAMIERA, -26, -5, 7.0)
    [tubo(m, CROMO, -14, 6, 1.15, s * 3.0, 0) for s in SY]; tubo(m, CROMO, -14, 6, 1.5, 0, 0); box(m, FERRO, (6.5, 0, 0), (3.0, 11.5, 11.5), bev=0.6); box(m, LAMIERA, (12.5, 0, 0), (9.0, 14.5, 14.0), bev=1.1); box(m, FERRO_S, (17.8, 0, 0), (2.4, 15.6, 15.2), bev=0.5)
    for y in np.linspace(-5.6, 5.6, 4):
        for z in np.linspace(-5.4, 5.4, 4): cyl(m, CROMO, (18.9, y, z), (20.7, y, z), 1.45, 0.75, 4, 0.12)
    for s in SY:
        box(m, OTTONE, (12.5, s * 7.35, 0), (6.4, 0.7, 5.6), bev=0.25); box(m, FUSO, (12.5, s * 7.6, 0), (4.8, 0.5, 1.0), bev=0.1); box(m, FUSO, (12.5, s * 7.6, 2.0), (4.8, 0.5, 0.7), bev=0.1); box(m, FUSO, (12.5, s * 7.6, -2.0), (4.8, 0.5, 0.7), bev=0.1)
        [cyl(m, CROMO, (x, s * 5.4, 6.9), (x, s * 5.4, 7.7), 0.62, 0.52, 6, 0.08) for x in (9.4, 12.5, 15.6)]
    for x in (9.2, 15.8): box(m, OTTONE, (x, 0, 7.1), (0.9, 9.0, 0.5), bev=0.15)
    cavo(n, GOMMA, [(-22, 2.0, 5.4), (-12, 3.4, 8.6), (-4, 2.4, 6.0)], 0.6); return o


def KF2():
    """LA RIVETTATRICE: canna corta e grossa, il pistone sopra che batte, il nastro di rivetti che entra di lato."""
    o = P5(); n, m = o["N"], o["M"]; telaio(n, 4.8); quattro(o, LAMIERA, -26, -7, 6.3); box(n, FERRO, (3.0, 0, 0.3), (14.0, 8.0, 8.6), bev=0.9); box(n, LAMIERA, (3.0, 0, 4.9), (10.5, 6.6, 0.9), bev=0.35); box(n, FERRO_S, (3.0, -4.2, 0.0), (6.4, 0.9, 4.6), bev=0.25)
    canna(n, FERRO_S, 9.0, 25.0, 2.7); [giro(n, OTTONE, x, 2.75, 0.34) for x in (11.0, 13.4, 15.8)]; tubo(n, FERRO, 20.0, 23.6, 3.5); viti(n, CROMO, 21.8, 3.5, 8, 0.32)
    for s in SY: tubo(n, FERRO, 9.0, 20.5, 0.75, s * 3.5, -1.6); box(n, OTTONE, (16.0, s * 3.2, -1.2), (1.2, 1.6, 1.6), bev=0.2)
    pistone(m, -5, 15, 0, 6.9, 1.7, 0.62, RAME); molla(m, CROMO, 7.4, 14.0, 1.4, 0.24, 7, 0, 6.9); box(n, FERRO, (15.6, 0, 5.6), (2.2, 3.4, 4.6), bev=0.35)
    pt = spline([V(3.0, -4.6, 0), V(2.4, -8.6, -1.2), V(-1.0, -10.4, -6.0), V(-8.0, -8.8, -9.0), V(-15, -5.4, -6.8)], 17)
    for i in range(16): q = pt[i]; d = V(1, 0, 0); cyl(n, OTTONE, q - d * 1.7, q + d * 1.4, 0.58, None, 12, 0.08); ball(n, RAME, q + d * 1.5, (0.66, 0.78, 0.78), seg=12, ring=7); (tube(n, FERRO_S, [q, pt[i + 1]], 0.30, 0.30, 6, 4))
    ball(n, FUSO, (24.2, 0, 0), (0.6, 1.45, 1.45), seg=16, ring=8); return o


def KF3():
    """LA COLATA: il crogiolo aperto pieno di metallo fuso, il becco, i tubi caldi."""
    o = P5(); n, m = o["N"], o["M"]; telaio(n, 4.8); quattro(o, LAMIERA, -26, -7, 6.3, muso=0.2)
    f = lambda u, v: (lambda a, r: (V(6.0 + C_(a) * r * 1.35, S_(a) * r, -5.4 + 11.4 * u), V(C_(a), S_(a), 0)))(v * 2 * PI, 3.6 + 2.9 * u ** 0.6 + (0.4 if u > 0.9 else 0)); grid_plate(n, CARBONE, f, 16, 48, 0.8, trim=FERRO, trim_r=0.42)
    ball(n, CARBONE, (6, 0, -5.0), (5.0, 3.7, 1.6), seg=24, ring=10); ball(m, FUSO_C, (6, 0, 4.3), (7.6, 5.7, 0.9), seg=32, ring=9, disp=None)
    for i in range(7): a = i * 0.9; ball(m, FUSO, (6 + C_(a) * 4.8, S_(a) * 3.4, 4.95), (1.3, 1.0, 0.35), seg=10, ring=6)
    for x in (-3.0, 6.0, 15.0): pass
    [tube(n, OTTONE, [V(6 + C_(a) * 7.4, S_(a) * 5.4, z) for a in np.linspace(0, 2 * PI, 40)], 0.42, 0.42, 8, 44) for z in (-1.6, 2.4)]
    g = lambda u, v: (lambda a: (V(12.0 + 14.0 * u, S_(a) * (2.9 - 0.9 * u), 4.6 - 1.8 * u - C_(a) * (2.6 - 0.8 * u)), V(0, S_(a), -C_(a))))(math.radians(-100 + 200 * v)); grid_plate(n, CARBONE, g, 16, 18, 0.65, trim=FERRO, trim_r=0.32)
    loft(m, FUSO_C, [V(10, 0, 4.0), V(17, 0, 2.9), V(25.6, 0, 1.6), V(27.0, 0, -0.6)], [1.9, 1.7, 1.3, 0.35], seg=14); [cavo(n, RAME, [(-10, s * 3.6, 3), (-4, s * 7.4, 3.6), (3, s * 6.4, -2)], 0.75) for s in SY]; [giro(n, FUSO, x, 3.4, 0.45) for x in (-5.6, -3.8)]; tubo(n, FERRO, -7, -0.6, 3.4); return o


def KA1():
    """L'OBICE: cannone corto e larghissimo, culatta, due molle di rinculo, le tacche dell'alzo."""
    o = P5(); n, m = o["N"], o["M"]; telaio(n, 5.4); quattro(o, OLIVA, -26, -7, 7.1, orlo=FERRO_S); tubo(n, FERRO, -6, 2.5, 6.0); viti(n, CROMO, -2, 6.0, 10, 0.42); [giro(n, GIALLO, x, 6.05, 0.30) for x in (-4.8, 1.4)]
    canna(m, FERRO, 0.0, 26.0, 5.6, foro=0.80, seg=40); tubo(m, OLIVA, 4.0, 15.0, 6.3, seg=40); [giro(m, FERRO_S, x, 6.35, 0.40) for x in (4.4, 9.5, 14.6)]; tubo(m, FERRO_S, 21.6, 25.2, 6.5, seg=40, bev=0.4); giro(m, GIALLO, 23.4, 6.55, 0.34)
    m.v = m.v; viti(m, CROMO, 12.0, 6.3, 8, 0.40, 0.4)
    for s in SY: molla(n, CROMO, 1.5, 17.0, 1.35, 0.30, 11, s * 7.6, 0); tubo(n, FERRO, -5.0, 18.0, 0.62, s * 7.6, 0); box(m, FERRO, (17.6, s * 7.0, 0), (1.8, 3.4, 2.6), bev=0.35); box(n, FERRO, (0.4, s * 6.9, 0), (2.4, 3.2, 3.0), bev=0.35)
    box(m, FERRO_S, (10, 0, 6.9), (8.0, 1.6, 1.0), bev=0.2); [box(m, GIALLO, (7 + i * 1.5, 0, 7.5), (0.28, 1.3, 0.25), bev=0.05) for i in range(5)]; return o


def KA2():
    """LA ROTANTE: sei canne che girano, il tamburo dei colpi sull'avambraccio, il nastro."""
    o = P5(); n, m = o["N"], o["M"]; telaio(n, 5.0); quattro(o, OLIVA, -26, -8, 6.5, orlo=FERRO_S); tubo(n, FERRO, -8, 0.0, 5.4); viti(n, CROMO, -4, 5.4, 9, 0.38); tubo(n, FERRO_S, 0, 1.6, 4.6)
    for i in range(6): a = i / 6 * 2 * PI; canna(m, FERRO_S, 1.0, 34.0, 1.05, C_(a) * 2.75, S_(a) * 2.75, 0.60, 18); canna(m, FUSO, 29.5, 33.4, 1.09, C_(a) * 2.75, S_(a) * 2.75, 0.99, 18) if 0 else None
    tubo(m, FERRO, 1.0, 30.0, 0.9)
    for x, r in ((3.0, 4.4), (14.0, 4.1), (28.0, 4.2)): tubo(m, FERRO, x, x + 1.8, r, seg=36); viti(m, CROMO, x + 0.9, r, 6, 0.30, PI / 6); giro(m, OTTONE, x + 1.9, r - 0.3, 0.18)
    cyl(n, OLIVA, (-7.5, 0, 8.4), (3.5, 0, 8.4), 4.6, None, 36, 0.4); [giro(n, FERRO_S, x, 4.65, 0.34, 0, 8.4) for x in (-6.4, -2.0, 2.4)]; cyl(n, FERRO, (3.5, 0, 8.4), (4.3, 0, 8.4), 3.4, 3.0, 30, 0.2); viti(n, GIALLO, -4.2, 4.6, 7, 0.36, 0, 0, 8.4)
    pt = spline([V(1.6, 4.4, 8.6), V(2.4, 8.0, 5.6), V(1.6, 7.8, 1.0), V(0.0, 4.6, -1.4)], 13); [(cyl(n, OTTONE, q - V(1.9, 0, 0), q + V(1.4, 0, 0), 0.50, None, 10, 0.06), cyl(n, RAME, q + V(1.4, 0, 0), q + V(2.7, 0, 0), 0.42, 0.10, 10, 0.02)) for q in pt]; return o


def KA3():
    """IL CONTRACCOLPO: il compressore con le alette, lo stantuffo e la tromba d'acciaio."""
    o = P5(); n, m = o["N"], o["M"]; telaio(n, 5.0); quattro(o, OLIVA, -26, -8, 6.5, orlo=FERRO_S); tubo(n, FERRO, -8, 4, 5.0); [tubo(n, CROMO if i % 2 else FERRO, -6.6 + i * 1.25, -6.0 + i * 1.25, 6.0, seg=36, bev=0.08) for i in range(8)]
    f = lambda u, v: (lambda a, r: (V(4 + 17 * u, C_(a) * r, S_(a) * r), V(-0.3, C_(a), S_(a))))(v * 2 * PI, 3.4 + 1.2 * u + 6.0 * u ** 3.0); grid_plate(n, CROMO, f, 26, 56, 0.55, trim=GIALLO, trim_r=0.62)
    for i in range(8): a = i / 8 * 2 * PI; tube(n, FERRO_S, [V(4 + 17 * u, C_(a) * (3.9 + 1.2 * u + 6.0 * u ** 3), S_(a) * (3.9 + 1.2 * u + 6.0 * u ** 3)) for u in np.linspace(0, 0.97, 12)], 0.42, 0.32, 6, 22)
    ball(m, FERRO_S, (10, 0, 0), (3.6, 2.7, 2.7), seg=26, ring=14); tubo(m, CROMO, -6, 10, 1.1); [giro(m, BLU, x, r, 0.22) for x, r in ((9.4, 2.70), (11.4, 2.45))]
    for s in SY: pistone(n, -24, 3.4, s * 7.0, 1.6, 1.25, 0.6, FERRO); cavo(n, GOMMA, [(-14, s * 4, -5.4), (-5, s * 5.6, -8.2), (2.6, s * 3.0, -5.2)], 0.62)
    cyl(n, GIALLO, (-14, 0, 7.4), (-3, 0, 7.4), 2.5, None, 28, 0.9); [giro(n, FERRO_S, x, 2.55, 0.3, 0, 7.4) for x in (-11.4, -5.6)]; return o


def KN1():
    """L'IMPULSO: due binari magnetici lunghi, le bobine di rame, la luce azzurra in mezzo."""
    o = P5(); n, m = o["N"], o["M"]; v = VERN["KN"]; telaio(n, 3.5); quattro(o, v, -26, -7, 4.8, 0.55, OTTONE); box(n, FERRO, (-1.5, 0, 0), (11, 5.6, 6.4), bev=0.7)
    for s in SY:
        box(n, FERRO_S, (22, 0, s * 2.35), (40, 2.6, 1.7), bev=0.35); box(n, CROMO, (22, 0, s * 1.42), (39, 1.5, 0.35), bev=0.06); box(n, v, (14, 0, s * 3.45), (20, 2.9, 0.7), bev=0.25)
        [box(n, OTTONE, (x, 0, s * 3.2), (0.5, 2.8, 0.5), bev=0.08) for x in (30, 33, 36)]; box(n, FERRO, (41.0, 0, s * 2.6), (2.6, 3.0, 2.3), bev=0.4)
    for i in range(5):
        x = 6 + i * 5.2; [ring_tube(m, RAME, [V(x + k * 0.55, C_(a) * 2.5 * (abs(C_(a)) ** -0.25 if abs(C_(a)) > 0.3 else 1.35) * 0.82, S_(a) * 4.3) for a in np.linspace(0, 2 * PI, 32, endpoint=False)], 0.30, 6) for k in range(3)]; box(m, BLU, (x + 0.55, 0, 4.85), (1.5, 0.8, 0.35), bev=0.08)
    tubo(m, BLU, 3.5, 39.5, 0.34); cyl(n, FERRO_S, (-2, 0, 5.6), (11, 0, 5.6), 1.35, None, 24, 0.15); canna(n, FERRO_S, 6, 12.6, 1.9, 0, 5.6, 0.86, 26); ball(n, VETRO, (12.0, 0, 5.6), (0.5, 1.6, 1.6), seg=18, ring=9); box(n, FERRO, (3, 0, 4.0), (2.0, 1.4, 1.8), bev=0.2); return o


def KN2():
    """L'ARTIGLIO A RAZZO: tre dita d'acciaio, il razzo dietro, la catena sul rocchetto."""
    o = P5(); n, m = o["N"], o["M"]; v = VERN["KN"]; telaio(n, 3.5); quattro(o, v, -26, -7, 4.8, 0.55, OTTONE); tubo(n, FERRO, -7, 1, 4.0); viti(n, CROMO, -3, 4.0, 8, 0.32); giro(n, OTTONE, 0.8, 3.8, 0.35)
    cyl(n, FERRO, (-4, -2.4, 5.8), (-4, 2.4, 5.8), 3.0, None, 30, 0.2); [tube(n, CROMO, [V(-4 + C_(a) * 3.2, y, 5.8 + S_(a) * 3.2) for a in np.linspace(0, 2 * PI, 30)], 0.46, 0.46, 7, 34) for y in (-1.6, -0.5, 0.6, 1.7)]
    tubo(m, v, 1.5, 11, 3.2, seg=30, bev=0.5); [giro(m, OTTONE, x, 3.25, 0.3) for x in (3.2, 9.4)]; [(cyl(m, FERRO_S, (4.6, C_(a) * 3.8, S_(a) * 3.8), (0.4, C_(a) * 4.3, S_(a) * 4.3), 1.0, 1.35, 18, 0.1), ball(m, FUSO, (0.7, C_(a) * 4.3, S_(a) * 4.3), (0.5, 1.0, 1.0), seg=12, ring=7)) for a in (PI / 6, 5 * PI / 6, 3 * PI / 2)]
    tubo(m, FERRO, 11, 13, 3.6); ball(m, SPIA, (13.3, 0, 0), (0.7, 1.3, 1.3), seg=18, ring=9)
    for i in range(3):
        R = rot(0, 0, i * 120); d = Pezzo(); box(d, FERRO, (13.5, 0, 3.4), (3.2, 2.2, 2.2), bev=0.35); cyl(d, CROMO, (14.4, -1.5, 4.0), (14.4, 1.5, 4.0), 0.75, None, 16, 0.08); loft(d, v, spline([V(14.4, 0, 4.2), V(19, 0, 7.4), V(24, 0, 7.8)], 14), [(1.15, 1.0)] * 14, ref=(0, 1, 0), seg=14, exp=3.4)
        cyl(d, CROMO, (24, -1.3, 7.8), (24, 1.3, 7.8), 0.8, None, 16, 0.08); loft(d, CROMO, spline([V(24, 0, 7.8), V(29, 0, 6.6), V(33.5, 0, 2.6)], 16), [(1.1 * (1 - 0.92 * t), 0.95 * (1 - 0.85 * t) + 0.03) for t in np.linspace(0, 1, 16)], ref=(0, 1, 0), seg=12); pistone(d, 14.8, 22.6, 0, 5.4, 0.45, 0.55); m.join(d, R)
    return o


def KN3():
    """IL FASCIO: l'occhio di vetro a iride fra tre punte."""
    o = P5(); n, m = o["N"], o["M"]; v = VERN["KN"]; telaio(n, 3.5); quattro(o, v, -26, -7, 4.8, 0.55, OTTONE); tubo(n, FERRO, -7, 3, 4.4); viti(n, CROMO, -2, 4.4, 9, 0.32); giro(n, OTTONE, 2.8, 4.5, 0.42); canna(n, FERRO_S, 1, 9.0, 4.9, foro=0.88, seg=40); giro(n, OTTONE, 8.9, 4.6, 0.32)
    for i in range(9):
        a = i / 9 * 2 * PI; R = rot(0, 0, math.degrees(a)); d = Pezzo(); f = lambda u, w: (lambda q, r: (V(6.4 + 0.10 * i + 0.5 * u, C_(q) * r, S_(q) * r), V(1, 0, 0)))(0.95 * w - 0.1 + 0.5 * u, 4.4 - 2.3 * u); grid_plate(d, FERRO, f, 6, 9, 0.12, trim=CROMO, trim_r=0.07); m.join(d, R)
    ball(n, VETRO, (4.2, 0, 0), (3.0, 3.5, 3.5), seg=36, ring=20); ball(n, SPIA, (6.4, 0, 0), (0.7, 1.4, 1.4), seg=20, ring=10)
    for i in range(3):
        d = Pezzo(); R = rot(0, 0, 90 + i * 120); loft(d, v, spline([V(-1, 0, 5.4), V(8, 0, 7.4), V(18, 0, 6.6), V(26, 0, 3.0)], 26), [(1.5 * (1 - 0.86 * t ** 1.4), 1.25 * (1 - 0.8 * t ** 1.3) + 0.05) for t in np.linspace(0, 1, 26)], ref=(0, 1, 0), seg=14, exp=3.2); tube(d, OTTONE, spline([V(2, 0, 7.4), V(9, 0, 8.7), V(18, 0, 7.6)], 14), 0.24, 0.2, 7); ball(d, SPIA, (25.6, 0, 2.9), 0.62, seg=14, ring=9); box(d, FERRO, (1.0, 0, 5.6), (4.0, 3.0, 1.8), bev=0.4)
        cavo(d, RAME, [(-6, 1.4, 4.2), (-1, 2.6, 6.9), (5, 1.6, 7.0)], 0.32); n.join(d, R)
    return o


ARMI = {f.__name__: f for f in (KF1, KF2, KF3, KA1, KA2, KA3, KN1, KN2, KN3)}


# ---------------------------------------------------------------- I FEDELI: marmo e oro, in schegge che si incastrano
PIUMA = (2.5, (0, 0, 1), 3, 0.9, 10, 5)
PIUMA_D = (2.5, (1, 0, 0.1), 5, 0.9, 10, 5)
LUCE_F = Mat((1.0, 0.84, 0.48), 0.3, 0.0, glow=0.9, var=0.05)


def incisa(p, m, prof, seg=40, c=(0, 0, 0), asse="x", solchi=0, prof_s=0.05):
    """Un corpo tornito (anche vuoto dentro): prof = (lungo l'asse, raggio)."""
    q = np.array(prof, float); a = np.arange(seg) / seg * 2 * PI; n = len(q); r = q[:, 1][:, None] * (1 - prof_s * (0.5 + 0.5 * np.cos(a * solchi))[None] if solchi else np.ones((1, seg))); x = np.repeat(q[:, 0][:, None], seg, 1)
    A, B = r * np.cos(a)[None], r * np.sin(a)[None]; v = np.stack([x, A, B] if asse == "x" else [A, B, x], -1).reshape(-1, 3) + V(*c)
    F = [(i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j) for i in range(n - 1) for j in range(seg)]
    if asse != "x": F = [f[::-1] if 0 else f for f in F]
    p.add(v, F, m)


def catena(p, m, pts, passo=2.0, g=0.34, L=1.25):
    """Anelli veri, uno dentro l'altro, girati di novanta gradi."""
    q = np.array(pts, float); q = spline([V(*x) for x in q], 120); d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]); n = int(d[-1] / passo)
    for i in range(n + 1):
        s = min(d[-1], i * passo); k = min(118, int(np.searchsorted(d, s))); c = q[k]; t = unit(q[k + 1] - q[max(0, k - 1)]); u = unit(np.cross(t, V(0, 0, 1) if abs(t[2]) < 0.9 else V(0, 1, 0))); w = np.cross(t, u); e = u if i % 2 else w
        ring_tube(p, m, [c + t * C_(a) * L + e * S_(a) * L * 0.62 for a in np.linspace(0, 2 * PI, 18, endpoint=False)], g, 6)


def fregio(p, m, x0, x1, r, giri, g=0.22, y=0.0, z=0.0): tube(p, m, [V(x0 + (x1 - x0) * t, y + C_(t * giri * 2 * PI) * r, z + S_(t * giri * 2 * PI) * r) for t in np.linspace(0, 1, giri * 14)], g, g, 6, giri * 18)


def punta(p, m, orlo, x0, L, W, T, seg=40):
    """La punta di marmo scheggiata: foglia con la costola e il filo d'oro."""
    u = np.linspace(0, 1, 26); rg = np.random.RandomState(5); w = W * np.sin(np.clip(u * 1.18 + 0.16, 0, 1) ** 0.8 * PI) ** 0.75; w[-1] = 0.03; w[3:-3] *= 1 - 0.10 * rg.rand(20); t = T * (1 - u) ** 0.6 + 0.04
    v = []
    for i in range(26): v += [V(x0 + L * u[i], 0, t[i]), V(x0 + L * u[i], w[i] * 0.55, t[i] * 0.50), V(x0 + L * u[i], w[i], 0), V(x0 + L * u[i], w[i] * 0.55, -t[i] * 0.50), V(x0 + L * u[i], 0, -t[i]), V(x0 + L * u[i], -w[i] * 0.55, -t[i] * 0.50), V(x0 + L * u[i], -w[i], 0), V(x0 + L * u[i], -w[i] * 0.55, t[i] * 0.50)]
    F = [(i * 8 + j, i * 8 + (j + 1) % 8, (i + 1) * 8 + (j + 1) % 8, (i + 1) * 8 + j) for i in range(25) for j in range(8)] + [tuple(range(7, -1, -1))]; p.add(np.array(v), F, m)
    for s in SY: tube(p, orlo, [V(x0 + L * u[i], 0, s * (t[i] + 0.05)) for i in range(0, 25)], 0.24, 0.08, 6, 26)


def FG1():
    """LA LANCIA: l'asta d'oro scanalata, la punta di marmo spezzato, le ali piccole alla base."""
    o = P5(); n = o["N"]; incisa(n, ORO, [(-14, 0.2), (-14, 1.25), (14, 1.25), (14, 0.2)], 40, solchi=10, prof_s=0.16); [incisa(n, ORO, [(x - 1.1, 1.2), (x - 0.7, 1.75), (x, 1.95), (x + 0.7, 1.75), (x + 1.1, 1.2)], 32) for x in (-13, 0, 13)]; benda(n, -8, 8, lambda x: 1.32, lambda x: 1.32, 9, 7)
    a = o["A"]; incisa(a, ORO, [(14, 0.2), (14, 1.2), (38, 1.05), (38, 0.2)], 36, solchi=10, prof_s=0.16); fregio(a, FE.INCISO, 16, 36, 1.15, 5); [incisa(a, ORO, [(x - 0.8, 1.1), (x, 1.8), (x + 0.8, 1.1)], 30) for x in (15, 26, 37)]
    b = o["B"]; incisa(b, ORO, [(-46, 0.1), (-43, 0.9), (-40, 1.5), (-38, 1.0), (-14, 1.2), (-14, 0.2)], 36, solchi=0); fregio(b, FE.INCISO, -36, -17, 1.15, 5); ball(b, LUCE_F, (-41, 0, 0), (1.9, 1.75, 1.75), seg=20, ring=12)
    m = o["M"]; incisa(m, ORO, [(38, 1.0), (40, 2.0), (42.5, 2.9), (45, 1.6), (46, 1.0)], 34, solchi=8, prof_s=0.10); punta(m, ORO, ORO, 0, 0.01, 0.01, 0.01) if 0 else None; punta(m, MARMO, ORO, 43.5, 30, 4.9, 1.9)
    for k, s in (("C", 1), ("D", -1)):
        for i in range(5): FE.piuma(o[k], V(41 - i * 0.9, s * 2.0, 0.2), V(47 - i * 5.4, s * (10.5 - i * 0.4), 0.6 - i * 0.2), *PIUMA)
    return o


def FG2():
    """LA BILANCIA: l'asta alta, il giogo, i due piatti appesi alle catenelle, l'occhio in cima."""
    o = P5(); n, m = o["N"], o["M"]; incisa(n, ORO, [(-11, 0.2), (-11, 2.6), (-10, 2.8), (-9, 1.3), (-2, 1.0), (0, 1.7), (2, 1.0), (13, 0.85), (13.6, 1.8), (15, 1.8), (15.6, 0.7)], 36, (6, 0, 0), "z", 9, 0.10)
    ball(m, LUCE_F, (6, 0, 18.4), (1.9, 1.9, 1.9), seg=24, ring=14); [ring_tube(m, ORO, [V(6, 0, 18.4) + rot(0, i * 60, 90 * (i % 2)) @ V(C_(a) * 2.8, S_(a) * 2.8, 0) for a in np.linspace(0, 2 * PI, 40, endpoint=False)], 0.22, 6) for i in range(3)]
    loft(m, ORO, spline([V(6, -13.5, 13.2), V(6, -8, 15.4), V(6, 0, 14.4), V(6, 8, 15.4), V(6, 13.5, 13.2)], 40), [(0.75, 0.95)] * 40, ref=(1, 0, 0), seg=14)
    for k, k2, s in (("A", "C", 1), ("B", "D", -1)):
        c = V(6, s * 13.5, 1.0); f = lambda u, v: (lambda a, r: (c + V(C_(a) * r, S_(a) * r, 1.9 * (r / 6.2) ** 2 - 1.9), V(0, 0, 1)))(v * 2 * PI, 0.1 + 6.1 * u); grid_plate(o[k], ORO, f, 10, 48, 0.35, trim=ORO, trim_r=0.42); [ball(o[k], MARMO, c + V(C_(a) * 6.2, S_(a) * 6.2, 0.3), 0.55, seg=10, ring=7) for a in np.linspace(0, 2 * PI, 12, endpoint=False)]
        ball(o[k], LUCE_F, c + V(0, 0, -0.7), (2.6, 2.6, 1.3), seg=22, ring=12)
        for i in range(3): a = i / 3 * 2 * PI + 0.5; catena(o[k2], ORO, [c + V(C_(a) * 5.8, S_(a) * 5.8, 0.5), c + V(C_(a) * 2.6, S_(a) * 2.6, 6.4), c + V(0, 0, 11.6)], 1.25, 0.17, 0.80)
        ring_tube(o[k2], ORO, [c + V(C_(a) * 0.9, 0, 12.2 + S_(a) * 0.9) for a in np.linspace(0, 2 * PI, 20, endpoint=False)], 0.26, 6)
    return o


def FG3():
    """LE CATENE: il bracciale inciso, tre catene coi loro uncini d'oro."""
    o = P5(); n = o["N"]; incisa(n, ORO, [(-17, 4.4), (-17.4, 5.1), (-16, 5.5), (-9, 5.0), (-7.6, 5.2), (-7.4, 4.3)], 48, solchi=0); [ball(n, LUCE_F if i % 2 else MARMO, (-12.4, C_(a) * 5.3, S_(a) * 5.3), 0.95, seg=14, ring=9) for i, a in enumerate(np.linspace(0, 2 * PI, 12, endpoint=False))]; [ring_tube(n, FE.INCISO, [V(x, C_(a) * 5.5, S_(a) * 5.5) for a in np.linspace(0, 2 * PI, 48, endpoint=False)], 0.20, 6) for x in (-15.6, -9.4)]
    for k, a in (("A", 90), ("B", 210), ("C", 330)):
        q = math.radians(a); d = V(0, C_(q), S_(q)); w = V(0, -S_(q), C_(q)); ring_tube(o[k], ORO, [V(-8, 0, 0) + d * 5.9 + d * C_(t) * 1.1 + V(1, 0, 0) * S_(t) * 1.1 for t in np.linspace(0, 2 * PI, 20, endpoint=False)], 0.34, 6)
        e = V(17, 0, 0) + d * 6.6; catena(o[k], ORO, [V(-7, 0, 0) + d * 6.4, V(1, 0, 0) + d * 8.8 + w * 1.2, V(9, 0, 0) + d * 8.2 - w * 1.0, e], 1.9, 0.36, 1.25)
        loft(o[k], ORO, spline([e, e + V(4, 0, 0), e + V(9, 0, 0) - d * 0.6, e + V(11, 0, 0) - d * 4.2, e + V(7.6, 0, 0) - d * 5.6], 26), [(0.85 * (1 - 0.9 * t ** 2) + 0.05) for t in np.linspace(0, 1, 26)], ref=w, seg=12); loft(o[k], MARMO, spline([e + V(8.5, 0, 0) - d * 0.4, e + V(11.5, 0, 0) + d * 1.8, e + V(15.5, 0, 0) + d * 1.6], 14), [(0.75 * (1 - 0.95 * t) + 0.03) for t in np.linspace(0, 1, 14)], ref=w, seg=10); ball(o[k], ORO, e, 1.15, seg=16, ring=10)
    return o


def FA1():
    """LE PIUME LAMA: sei penne di marmo dal filo d'oro, a ventaglio sul dorso della mano."""
    o = P5(); incisa(o["N"], ORO, [(-9, 3.7), (-9.3, 4.3), (-7, 4.6), (-5, 4.2), (-4.8, 3.6)], 44, solchi=0); [ball(o["N"], LUCE_F, (-7, C_(a) * 4.5, S_(a) * 4.5), 0.6, seg=12, ring=8) for a in np.linspace(0, 2 * PI, 9, endpoint=False)]
    for i, k in enumerate("ABMCD"):
        g = (i - 2) * 17; a, L = math.radians(g), 34 - abs(i - 2) * 4.5; d = V(C_(a), S_(a), 0.10 - 0.05 * abs(i - 2)); r = V(-5 + 2.0 * (2 - abs(i - 2)), S_(a) * 4.0, 4.9 - abs(i - 2) * 0.5)
        for e, (l, w, z) in enumerate(((L, 2.5, 0), (L * 0.72, 2.0, 0.55))): q = r + V(0, 0, z); FE.lama(o[k], q, q + d * l, w, (0, 0, 1) if 0 else tuple(np.cross(d, V(0, 0, 1))), MARMO if not e else ORO, 0.34)
        tube(o[k], ORO, [r + V(0, 0, 0.35), r + d * L * 0.5 + V(0, 0, 0.5), r + d * L * 0.95 + V(0, 0, 0.1)], 0.42, 0.10, 8, 20); ball(o[k], ORO, r, (1.3, 1.0, 0.9), seg=16, ring=10)
    return o


def FA2():
    """L'AUREOLA TAGLIENTE: il disco d'oro coi raggi affilati, davanti al palmo; gira."""
    o = P5(); m = o["M"]; c = V(14, 0, 0); R = 11.5
    for r, g, mt in ((R, 0.95, ORO), (R - 2.4, 0.42, ORO), (R - 1.2, 0.30, LUCE_F), (4.2, 0.55, ORO)): ring_tube(m, mt, [c + V(C_(a) * r, S_(a) * r, 0) for a in np.linspace(0, 2 * PI, 72, endpoint=False)], g, 10)
    for i in range(16):
        a = i / 16 * 2 * PI; d = V(C_(a), S_(a), 0); L = 6.4 if i % 2 == 0 else 3.8; e = unit(V(C_(a + 0.55), S_(a + 0.55), 0)); FE.lama(m, c + d * (R + 0.4), c + d * (R + 0.4) + e * L, 1.35 if i % 2 == 0 else 0.95, tuple(np.cross(e, V(0, 0, 1))), MARMO if i % 2 == 0 else ORO, 0.34); tube(m, ORO, [c + d * 4.3, c + d * (R - 2.4)], 0.26, 0.26, 6, 5) if i % 2 == 0 else None
    ball(m, LUCE_F, c, (2.2, 2.2, 1.3), seg=26, ring=14); incisa(o["N"], ORO, [(-9, 3.7), (-9.3, 4.3), (-7, 4.6), (-5, 4.2), (-4.8, 3.6)], 44); return o


def FA3():
    """LA STELLA CADENTE: la stella nella sfera armillare, sul palmo."""
    o = P5(); m = o["M"]; c = V(12, 0, 3); ball(m, LUCE_F, c, 2.6, seg=30, ring=18)
    for i in range(14): g = i * 2.39996; z = 1 - 2 * (i + 0.5) / 14; r = math.sqrt(1 - z * z); d = V(C_(g) * r, S_(g) * r, z); cyl(m, ORO, c + d * 2.1, c + d * (6.4 if i % 2 else 4.6), 0.85, 0.04, 4, 0.02)
    for k, R, E in (("A", 9.6, rot(20, 0, 30)), ("B", 8.4, rot(-50, 30, 10)), ("C", 10.8, rot(70, 10, -30))):
        f = lambda u, v: (lambda a: (c + E @ V(C_(a) * R, S_(a) * R, (u - 0.5) * 1.7), E @ V(C_(a), S_(a), 0)))(v * 2 * PI); grid_plate(o[k], ORO, f, 4, 72, 0.34, trim=ORO, trim_r=0.20); [ball(o[k], MARMO if i % 3 else LUCE_F, c + E @ V(C_(a) * (R + 0.4), S_(a) * (R + 0.4), 0), 0.42, seg=10, ring=7) for i, a in enumerate(np.linspace(0, 2 * PI, 24, endpoint=False))]
    n = o["N"]; incisa(n, ORO, [(-9, 3.7), (-9.3, 4.3), (-7, 4.6), (-5, 4.2), (-4.8, 3.6)], 44); return o


def FC1():
    """LA VOCE: la maschera d'oro con la bocca spalancata e i raggi attorno."""
    o = P5(); n = o["N"]; c = V(12, 0, 0)
    def f(u, v):
        y, z = (v - 0.5) * 2, (u - 0.5) * 2; q = y * y * 1.0 + z * z * 0.9; w = 7.4 * (1 - 0.24 * max(0, -z) ** 2) * math.sqrt(max(0.02, 1 - 0.42 * z * z)); d = 5.6 * math.sqrt(max(0, 1 - 0.80 * min(1.2, q)))
        d += 1.5 * math.exp(-(y / 0.13) ** 2 - ((z - 0.08) / 0.26) ** 2) + 0.9 * math.exp(-((abs(y) - 0.40) / 0.22) ** 2 - ((z - 0.42) / 0.09) ** 2) + 0.6 * math.exp(-((abs(y) - 0.52) / 0.18) ** 2 - ((z + 0.05) / 0.2) ** 2) - 1.5 * math.exp(-((abs(y) - 0.38) / 0.17) ** 2 - ((z - 0.24) / 0.10) ** 2) - 2.6 * math.exp(-(y / 0.27) ** 2 - ((z + 0.45) / 0.23) ** 2)
        return c + V(d - 3, y * w, z * 9.6), unit(V(1, y * 0.8, z * 0.8))
    grid_plate(n, ORO, f, 54, 46, 0.55, trim=ORO, trim_r=0.42); [ring_tube(n, ORO, [f(0.5 + 0.5 * (-0.45 + S_(a) * 0.27), 0.5 + 0.5 * C_(a) * 0.31)[0] + V(0.45, 0, 0) for a in np.linspace(0, 2 * PI, 34, endpoint=False)], 0.55, 8)]; ball(o["M"], LUCE_F, f(0.275, 0.5)[0] + V(-0.2, 0, 0), (1.3, 1.7, 2.1), seg=22, ring=12); [ball(o["M"], LUCE_F, f(0.62, 0.5 + s * 0.19)[0] + V(0.15, 0, 0), (0.4, 1.0, 0.42), seg=14, ring=8) for s in SY]
    for i, a in enumerate(np.linspace(math.radians(-35), math.radians(215), 15)): k = "ABCD"[i * 4 // 15]; d = V(-0.15, C_(a), S_(a)); q = c + V(-2.6, C_(a) * 7.4, S_(a) * 9.4); FE.lama(o[k], q, q + d * (9.5 if i % 2 == 0 else 6.0), 1.25, tuple(np.cross(d, V(1, 0, 0))), ORO if i % 2 == 0 else MARMO, 0.36)
    return o


def FC2():
    """LA CAMPANA: bronzo e oro, le fasce incise, il battaglio, il giogo."""
    o = P5(); n, m = o["N"], o["M"]; c = (13, 0, -4)
    incisa(n, ORO, [(9.6, 0.1), (9.6, 2.2), (9.0, 4.2), (7.4, 5.4), (4.0, 6.0), (0.0, 6.8), (-3.6, 8.3), (-6.0, 10.6), (-6.7, 10.8), (-6.8, 9.9), (-4.0, 7.4), (0.0, 5.9), (4, 5.1), (7, 4.4), (8.2, 0.1)], 64, c, "z")
    for z, r, g, mt in ((-5.6, 10.3, 0.36, FE.INCISO), (-2.6, 7.95, 0.30, ORO), (-1.6, 7.45, 0.22, FE.INCISO), (5.0, 5.95, 0.30, ORO), (6.2, 5.8, 0.22, FE.INCISO)): ring_tube(n, mt, [V(*c) + V(C_(a) * r, S_(a) * r, z) for a in np.linspace(0, 2 * PI, 64, endpoint=False)], g, 7)
    [ball(n, LUCE_F if i % 2 else MARMO, V(*c) + V(C_(a) * 6.55, S_(a) * 6.55, 1.8), 0.75, seg=12, ring=8) for i, a in enumerate(np.linspace(0, 2 * PI, 14, endpoint=False))]
    tubo_z = lambda p, mt, z0, z1, r: cyl(p, mt, V(*c) + V(0, 0, z0), V(*c) + V(0, 0, z1), r, None, 16, 0.1); tubo_z(m, FERRO, -5, 8, 0.6); ball(m, ORO, V(*c) + V(0, 0, -7.4), (2.5, 2.5, 2.9), seg=22, ring=14)
    for k, s in (("A", 1), ("B", -1)): loft(o[k], ORO, spline([V(*c) + V(0, s * 1.2, 9.4), V(*c) + V(0, s * 3.8, 11.6), V(*c) + V(0, s * 2.6, 14.8), V(*c) + V(0, 0, 15.8)], 22), [0.85] * 22, ref=(1, 0, 0), seg=12)
    for k, s in (("C", 1), ("D", -1)): [FE.piuma(o[k], V(*c) + V(0, s * 2.4, 13.0 - i * 0.8), V(*c) + V(-1 - i, s * (12 - i * 1.5), 17 - i * 2.6), *PIUMA_D) for i in range(4)]
    return o


def FC3():
    """L'ORGANO: cinque canne d'oro a ventaglio dietro il polso, il mantice, le valvole."""
    o = P5(); n = o["N"]; box(n, MARMO, (-9, 0, 5.4), (8, 13, 3.4), bev=0.7); box(n, ORO, (-9, 0, 7.3), (8.6, 13.6, 0.6), bev=0.2); [ball(n, LUCE_F, (-4.8, y, 5.4), (0.45, 0.8, 0.8), seg=14, ring=9) for y in (-4.4, 0, 4.4)]; [box(n, FE.INCISO, (-9, s * 6.7, 5.4), (6.0, 0.3, 1.8), bev=0.1) for s in SY]
    for i, k in enumerate("ABMCD"):
        s = i - 2; b = V(-9 + abs(s) * 0.2, s * 2.7, 7.5); L = 25 - abs(s) * 4.0; d = unit(V(1.0, s * 0.30, 0.34 + 0.10 * (2 - abs(s)))); FE.FC.canna(o[k], b, b + d * L, 1.45 - 0.12 * abs(s)); [ring_tube(o[k], ORO, [b + d * (L * t) + (lambda u, w: u * C_(a) * 1.62 + w * S_(a) * 1.62)(unit(np.cross(d, V(0, 0, 1))), unit(np.cross(d, np.cross(d, V(0, 0, 1))))) for a in np.linspace(0, 2 * PI, 26, endpoint=False)], 0.24, 6) for t in (0.10, 0.55)]
    return o


# ---------------------------------------------------------------- I FNORD: una zampa intera nuova (la punta in 0,0,0, come il pezzo Lama); A e B sono la pelle vecchia
VETRO_N = Mat((0.010, 0.013, 0.014), 0.06, 0.05, edge=(0.22, 0.40, 0.26), var=0.3, groove=0.9)
SACCA = Mat((0.27, 0.40, 0.075), 0.10, 0.0, edge=(0.62, 0.78, 0.30), glow=0.05, var=0.6, groove=0.9)
UOVO = Mat((0.66, 0.72, 0.34), 0.14, 0.0, glow=0.22, var=0.35)
GOLA = Mat((0.16, 0.012, 0.020), 0.16, 0.0, var=0.5)


def zampa(k, o, fin=(-62, 0, 17), dir_=(1, 0, 0), seme=1, gola=1.0):
    """Il braccio di carne e chitina fino a dove nasce l'arma."""
    W, T, X, D, (r0, r1), np_, st = LAMA[k]; f = 1.35 if k == "QV" else 1.0; G = V(fin[0] * f, fin[1], fin[2] * f); x = np.linspace(0, 1, 44); up = V(0, 0, 1)
    arto_vivo(o["N"], k, spline([V(-104 * f, 0, -14), V(-86 * f, 0, 1), G], 44), r0 * (0.95 + 0.25 * np.sin(x * PI) - 0.15 * x), up, 5, False, seme); gengiva(o["N"], k, G, V(*dir_), up, r0 * 0.92 * gola, seme + 3); return G, r0


def muta(k, o, P, r, seme):
    """La pelle vecchia: due mezzi gusci sottili, asciutti, con lo strappo in mezzo."""
    r = np.ones(len(P)) * r
    for q, s in (("A", 1), ("B", -1)): scaglia(o[q], CHIT[k], P, r, (0, s, 0.1), 0.02, 0.99, 1.45, seme + s, 1, False, 0.5)


def curva(k, G, punti, n=72): f = 1.35 if k == "QV" else 1.0; return spline([G] + [V(x * f, y, z * f) for x, y, z in punti], n)


def vescica(p, m, c, R, seme, vene=7, su=(0, 0, 1)):
    """Una sacca tesa con le vene sopra."""
    c, R = V(*c), V(*R); rg = np.random.RandomState(seme); ball(p, m, c, tuple(R), seg=34, ring=22, disp=None)
    for i in range(vene):
        a, z, q = rg.uniform(0, 6.28), 1.0, []
        for t in range(12): z -= 0.15; a += rg.uniform(-0.35, 0.35); r = math.sqrt(max(0.0, 1 - z * z)); q.append(c + V(z * R[0], C_(a) * r * R[1], S_(a) * r * R[2]) * 1.0 + V(0, C_(a), S_(a)) * 0.10)
        tube(p, VENA_S if i % 2 else FASCIO, q, 0.30, 0.10, 6, 22)


def QR1():
    """LE FALCI REALI: larghe il doppio, a sega, con le vene verdi."""
    o = P5(); G, r = zampa("QR", o, seme=5); Q = curva("QR", G, [(-46, 0, 26), (-20, 0, 19), (3, 0, -3)], 96); lama(o["N"], "QR", Q, 9.6, 2.5, (0, 0, -1), False, 13, 3); [tube(o["N"], ACIDO, [Q[i] + V(0, s * 1.75 * (1 - i / 110), 1.4 + 0.8 * S_(i * 0.3)) for i in range(8, 78, 5)], 0.36, 0.10, 6, 40) for s in SY]
    for i in range(6)[::-1]: a = 0.02 + 0.10 * i; scaglia(o["N"], CHIT["QR"], Q + V(0, 0, 2.6), np.array([2.9] * 96) * (1 - 0.5 * np.linspace(0, 1, 96)), V(0, 0, 1), a, a + 0.115, 1.4, 40 + i, 2, False, 1.1)
    muta("QR", o, Q, 5.0 * (1 - 0.75 * np.linspace(0, 1, 96)), 60); return o


def QR2():
    """LE LARVE: la sacca d'uova che pulsa, il condotto da cui escono."""
    o = P5(); G, r = zampa("QR", o, seme=6, gola=1.15); P = curva("QR", G, [(-46, 0, 18), (-26, 0, 11), (-9, 0, 3)], 60); arto_vivo(o["N"], "QR", P, np.interp(np.linspace(0, 1, 60), [0, 0.3, 0.7, 1], [6.0, 5.2, 4.6, 5.6]), V(0, 0, -1), 4, False, 8, 1.2)
    m = o["M"]; vescica(m, SACCA, (-34, 0, 22.5), (15, 9.2, 8.4), 3, 10); rg = np.random.RandomState(6)
    for i in range(11): a, z = rg.uniform(0, 6.28), rg.uniform(-0.75, 0.8); q = math.sqrt(1 - z * z); FN.uovo(m, V(-34 + z * 14, C_(a) * q * 8.4, 22.5 + abs(S_(a)) * q * 7.8), V(z * 0.5, C_(a) * q, abs(S_(a)) * q + 0.2), rg.uniform(2.0, 2.9), i)
    e = P[-1]; d = unit(P[-1] - P[-4]); [loft(o["N"], (FASCIO, CARNE_V)[i % 2], spline([e - d * 2 + V(0, C_(a), S_(a)) * 4.6, e + d * 2.4 + V(0, C_(a), S_(a)) * 6.2, e + d * 5.0 + V(0, C_(a), S_(a)) * 4.4], 14), [1.5 * (1 - 0.6 * t) for t in np.linspace(0, 1, 14)], seg=10) for i, a in enumerate(np.linspace(0, 2 * PI, 11, endpoint=False))]; ball(o["N"], GOLA, e + d * 0.6, (2.2, 4.4, 4.4), seg=24, ring=12); FN.uovo(m, e + d * 2.0, d, 2.7, 3)
    muta("QR", o, P, 8.0, 61); return o


def QR3():
    """L'AGO ACIDO: il pungiglione lunghissimo, scanalato, col bulbo d'acido che si vede in trasparenza."""
    o = P5(); G, r = zampa("QR", o, seme=7); Q = curva("QR", G, [(-44, 0, 13), (-18, 0, 5), (14, 0, 0)], 90); u = np.linspace(0, 1, 90); R = np.interp(u, [0, 0.10, 0.26, 0.34, 0.6, 0.93, 1], [4.6, 5.2, 3.6, 2.4, 1.5, 0.5, 0.05])
    loft(o["N"], CHIT["QR"], Q, R * (1 + 0.10 * np.sin(u * 90) * (u < 0.55)), ref=(0, 1, 0), seg=26); [tube(o["N"], ACIDO, [Q[i] + V(0, C_(a) * R[i], S_(a) * R[i]) * 1.02 for i in range(30, 84, 4)], 0.34, 0.10, 6, 40) for a in (0.6, 2.5, 4.7)]
    for i in range(4)[::-1]: a = 0.02 + 0.075 * i; scaglia(o["N"], CHIT["QR"], Q, R * 1.10, V(0, 0, 1), a, a + 0.12, 1.7, 80 + i, 2, False, 1.2)
    vescica(o["M"], SACCA, (-44, 0, 20.5), (8.5, 5.0, 4.6), 5, 9); [tube(o["M"], FASCIO if i % 2 else TENDINE, spline([V(-44 + 7 * C_(a), s * 4.4, 20 + S_(a)), V(-38 + 5 * C_(a), s * 5.6, 15.5), V(-32, s * 2.6, 12)], 16), 0.7, 0.4, 7) for i, (a, s) in enumerate(((0.2, 1), (0.2, -1), (2.8, 1), (2.8, -1)))]
    ball(o["M"], ACIDO, (14.4, 0, 0), 0.65, seg=14, ring=9); muta("QR", o, Q, R * 1.35 + 0.8, 62); return o


def QV1():
    """LE DOPPIE FALCI: due lame sottili e nere come il vetro, che si incrociano."""
    o = P5(); G, r = zampa("QV", o, seme=9); v = CHIT["QV"]; CHIT["QV"] = VETRO_N
    a = curva("QV", G, [(-44, 1.5, 25), (-19, 1.0, 17), (2, 0, -2)], 96); b = curva("QV", G, [(-46, -1.8, 9), (-22, -1.2, 1), (-3, 0, -9)], 96); lama(o["N"], "QV", a, 4.6, 1.0, (0, 0, -1), False, 0, 5); lama(o["M"], "QV", b, 3.8, 0.9, (0, 0, -1), False, 0, 6); CHIT["QV"] = v
    [tube(p, ACIDO, [q[i] + V(0, s * 0.72 * (1 - i / 120), 1.5) for i in range(6, 86, 6)], 0.20, 0.05, 5, 40) for p, q in ((o["N"], a), (o["M"], b)) for s in SY]; gengiva(o["N"], "QV", G, V(1, 0, 0.1), V(0, 0, 1), r * 1.15, 4); muta("QV", o, (a + b) / 2, 5.0 * (1 - 0.7 * np.linspace(0, 1, 96)), 63); return o


def QV2():
    """IL FILO: le filiere che tirano la seta, il gomitolo teso fra due uncini."""
    o = P5(); G, r = zampa("QV", o, seme=10); P = curva("QV", G, [(-42, 0, 12), (-18, 0, 5)], 60); arto_vivo(o["N"], "QV", P, np.interp(np.linspace(0, 1, 60), [0, 0.4, 0.75, 1], [3.6, 3.0, 4.2, 3.0]), V(0, 0, 1), 5, False, 11, 1.4); e = P[-1]
    for s in SY:
        for j in range(2): q = spline([e + V(-4, s * 2.2, j * 1.6), e + V(6, s * (6.0 + j * 1.5), 2.5 + j * 3), e + V(20 - j * 5, s * (3.6 + j * 2), -1 + j * 4)], 24); loft(o["N"], CHIT["QV"], q, [1.35 * (1 - 0.88 * t) for t in np.linspace(0, 1, 24)], seg=12); ball(o["M"], FN.SETA, q[-1], 0.55, seg=10, ring=7)
    f = lambda i, s: e + V(6 + i * 1.7, s * (5.4 - i * 0.22), 2.2 - i * 0.40); [tube(o["M"], FN.SETA, [f(i, 1), f(i, 0) + V(0, 0, 0.5), f((i + 1) % 9, -1)], 0.11, 0.11, 5, 10) for i in range(9)]; [tube(o["M"], FN.SETA, [f(0, s), f(4, s) + V(0, 0, 0.3), f(8, s)], 0.14, 0.14, 5, 12) for s in (-1, -0.4, 0.4, 1)]
    ball(o["M"], FN.SETA, e + V(3.4, 0, 1.0), (2.6, 2.4, 2.2), seg=26, ring=16); [ring_tube(o["M"], TENDINE, [e + V(3.4, 0, 1) + rot(i * 40, i * 25, i * 70) @ V(C_(a) * 2.55, S_(a) * 2.45, 0) for a in np.linspace(0, 2 * PI, 26, endpoint=False)], 0.13, 5) for i in range(6)]; muta("QV", o, P, 5.6, 64); return o


def QV3():
    """IL DARDO: la cerbottana di chitina, tre spine pronte in fila, la sacca del veleno."""
    o = P5(); G, r = zampa("QV", o, seme=12); Q = curva("QV", G, [(-42, 0, 11), (-18, 0, 4), (4, 0, 0)], 80); u = np.linspace(0, 1, 80); R = np.interp(u, [0, 0.12, 0.3, 0.9, 0.96, 1], [3.6, 3.9, 2.5, 1.8, 2.6, 2.4]) * (1 + 0.09 * np.maximum(0, np.sin(u * 75)) ** 4); loft(o["N"], CHIT["QV"], Q, R, ref=(0, 1, 0), seg=26); d = unit(Q[-1] - Q[-3]); cyl(o["N"], GOLA, Q[-1] - d * 0.4, Q[-1] + d * 0.15, 1.75, None, 22, 0.02)
    for i in range(3): q = Q[26 + i * 13]; [loft(o["N"], CHIT["QV"], spline([q + V(0, s * 2.0, 0), q + V(1, s * 2.6, 3.6), q + V(2, s * 1.1, 5.4)], 12), [0.55 * (1 - 0.6 * t) for t in np.linspace(0, 1, 12)], seg=8) for s in SY]; cyl(o["M"], OSSO, q + V(-6, 0, 4.4), q + V(9, 0, 3.2), 0.95, 0.05, 14, 0.02); ball(o["M"], ACIDO, q + V(-5.6, 0, 4.4), (1.7, 1.3, 1.3), seg=16, ring=10); tube(o["M"], ACIDO, [q + V(-4, 0, 5.2), q + V(5, 0, 4.1)], 0.22, 0.05, 5, 8)
    vescica(o["M"], SACCA, (-74, 0, 27), (8.5, 4.2, 4.0), 8, 7); muta("QV", o, Q, R * 1.6 + 0.6, 65); return o


def QP1():
    """LA FALCE UNCINATA: la lama col gancio rovesciato, la bocca alla base."""
    o = P5(); G, r = zampa("QP", o, seme=14, gola=1.2); Q = curva("QP", G, [(-46, 1.4, 25), (-22, -1.2, 23), (-2, 0.6, 9), (-1, 0, -7), (-13, 0, -10)], 110); lama(o["N"], "QP", Q, 5.4, 1.8, (0, 0, -1), False, 7, 8)
    for i in range(5)[::-1]: a = 0.02 + 0.10 * i; scaglia(o["N"], CHIT["QP"], Q + V(0, 0, 1.4), np.array([2.6] * 110) * (1 - 0.5 * np.linspace(0, 1, 110)), V(0, 0, 1), a, a + 0.115, 1.45, 90 + i, 2, False, 1.3)
    m = o["M"]; c = V(-54, 0, 14.5); ball(m, GOLA, c, (6.4, 4.8, 3.4), seg=26, ring=14); ring_tube(m, FASCIO, [c + V(C_(a) * 6.6, S_(a) * 5.0, -1.4) for a in np.linspace(0, 2 * PI, 40, endpoint=False)], 1.25, 9); [cyl(m, OSSO, c + V(C_(a) * 5.8, S_(a) * 4.3, -1.8), c + V(C_(a) * 3.6, S_(a) * 2.6, -5.6), 0.72, 0.04, 9, 0.02) for a in np.linspace(0, 2 * PI, 15, endpoint=False)]; loft(m, FASCIO, spline([c, c + V(4, 0, -5), c + V(10, 1, -7), c + V(15, 0, -5)], 20), [1.5 * (1 - 0.7 * t) for t in np.linspace(0, 1, 20)], seg=12)
    muta("QP", o, Q[:80], 5.4 * (1 - 0.5 * np.linspace(0, 1, 80)), 66); return o


def QP2():
    """LA BAVA: quattro petali con le zanne attorno a una gola piena d'acido."""
    o = P5(); G, r = zampa("QP", o, seme=15, gola=1.2); P = curva("QP", G, [(-44, 0.8, 16), (-24, 0, 8)], 60); arto_vivo(o["N"], "QP", P, np.interp(np.linspace(0, 1, 60), [0, 0.4, 0.8, 1], [5.4, 4.7, 6.4, 6.0]), V(0, 0, 1), 4, False, 16, 1.4); e, d = P[-1], unit(P[-1] - P[-5]); A = unit(np.cross(d, V(0, 0, 1))); B = np.cross(A, d)
    ball(o["M"], ACIDO, e + d * 1.8, (3.0, 4.7, 4.7), seg=28, ring=16); [ball(o["M"], ACIDO, e + d * 4.0 + A * C_(i * 1.3) * 2.6 + B * S_(i * 1.3) * 2.6, 0.9 + 0.3 * (i % 3), seg=12, ring=8) for i in range(6)]
    for i in range(4):
        a = i * PI / 2 + PI / 4; w = A * C_(a) + B * S_(a); q = spline([e + w * 4.8, e + d * 7 + w * 9.6, e + d * 17 + w * 9.2, e + d * 24 + w * 4.4], 30); t = np.linspace(0, 1, 30); loft(o["N"], CARNE_V, q - w[None] * 0.7, [(3.9 * math.sin(min(1, x * 0.9 + 0.22) * PI) ** 0.7 + 0.15, 0.9 * (1 - 0.6 * x)) for x in t], ref=np.cross(d, w), seg=18); scaglia(o["N"], CHIT["QP"], q + w[None] * 0.3, 2.9 * np.sin(np.clip(t * 0.9 + 0.22, 0, 1) * PI) ** 0.7 + 0.2, w, 0.0, 0.97, 1.25, 100 + i, 3, False, 1.0)
        [cyl(o["N"], OSSO, q[j] + np.cross(d, w) * s * 2.3 * math.sin(min(1, t[j] * 0.9 + 0.22) * PI) ** 0.7 - w * 0.6, q[j] - w * 4.0 + np.cross(d, w) * s * 1.2, 0.62, 0.04, 8, 0.02) for j in (9, 14, 19, 24) for s in SY]
    muta("QP", o, P, 8.4, 67); return o


def QP3():
    """LE ZECCHE: l'alveare di carne coi buchi, le zecche che si affacciano."""
    o = P5(); G, r = zampa("QP", o, seme=17, gola=1.1); P = curva("QP", G, [(-44, 0.8, 15), (-20, 0, 7), (-6, 0, 3)], 60); arto_vivo(o["N"], "QP", P, np.interp(np.linspace(0, 1, 60), [0, 0.5, 1], [5.2, 5.8, 3.4]), V(0, 0, -1), 4, False, 18, 1.2)
    c = V(-28, 0, 15); R = V(17, 10.5, 9.6); ball(o["N"], FASCIO, c, tuple(R), seg=44, ring=28); rg = np.random.RandomState(2)
    for i in range(34):
        z = 1 - 2 * (i + 0.5) / 34; a = i * 2.39996; q = math.sqrt(1 - z * z); n_ = V(z, C_(a) * q, S_(a) * q); s = c + n_ * R
        if s[2] < 10: continue
        w = unit(n_ / R); x = unit(np.cross(w, V(0.3, 0.2, 1))); y = np.cross(w, x); g = 1.75 + 0.35 * rg.rand(); ring_tube(o["N"], CHIT["QP"], [s + (x * C_(t) + y * S_(t)) * g + w * 0.3 for t in np.linspace(0, 2 * PI, 18, endpoint=False)], 0.55, 7); ball(o["N"], GOLA, s, (g * 0.95,) * 3, seg=14, ring=8)
        if i % 3 == 0: ball(o["M"], CHIT["QR"], s + w * 1.0, (1.35, 1.35, 1.35), seg=16, ring=10); [ball(o["M"], ACIDO, s + w * 2.1 + x * e * 0.55, 0.28, seg=8, ring=5) for e in SY]; [tube(o["M"], CHIT["QP"], [s + w * 1.0, s + w * 1.9 + (x * C_(t) + y * S_(t)) * 1.7, s + w * 0.7 + (x * C_(t) + y * S_(t)) * 2.7], 0.20, 0.07, 5, 8) for t in np.linspace(0, 2 * PI, 6, endpoint=False)]
    muta("QP", o, spline([c - V(18, 0, 0), c + V(0, 0, 1), c + V(19, 0, -4)], 60), 10.8, 68); return o


ARMI.update({f.__name__: f for f in (FG1, FG2, FG3, FA1, FA2, FA3, FC1, FC2, FC3, QR1, QR2, QR3, QV1, QV2, QV3, QP1, QP2, QP3)})

MANO = np.diag([1.0, -1.0, -1.0])
MAX = dict(N=22000, M=16000, A=3200, B=3200, C=3200, D=3200)


def fine(s, o):
    """I graffi, le perle di saldatura, le toppe: gli stessi dettagli fini dei corpi."""
    G = np.array([[0, 0, -1.0], [0, 1.0, 0], [1.0, 0, 0]]); Z = 3.2
    for k in ("A", "C"):
        if s[0] == "K" and o[k].v: q = Pezzo(); q.join(o[k], G * Z); d = DE.robot(q, sum(map(ord, s + k)), VERN[s[:2]], FERRO_S, CROMO, OTTONE, 0.35); o[k].join(d, G.T / Z)
    return {k: p for k, p in o.items() if p.v}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart, st = a[0], os.path.abspath(a[1]), a[2:] or list(ARMI); os.makedirs(cart, exist_ok=True)
    for s in st:
        clear(); o = fine(s, ARMI[s]())
        if modo == "fbx":
            for k, p in o.items():
                q = Pezzo(); q.join(p, MANO if s[0] != 'Q' else None); b = to_object(finish(q, 12, 3.0), "SM_AW_%s_%s" % (s, k)); t = sum(len(f.vertices) - 2 for f in b.data.polygons)
                if t > MAX[k]: b.modifiers.new("D", 'DECIMATE').ratio = MAX[k] / t
                export_fbx([b], cart); bpy.data.objects.remove(b)
        else:
            t = Pezzo(); [t.join(p) for k, p in o.items() if not (s[0] == "Q" and k in "AB")]
            to_object(finish(t, 8, 3.0), s).data.materials.append(preview_material()); photo(os.path.join(cart, "Arma_%s.png" % s), {"K": (4, 0, 0), "F": (10, 0, 2), "Q": (-42, 0, 4)}[s[0]], {"K": 92, "F": 92, "Q": 175}[s[0]], yaw=52, pitch=24, size=(800, 450), lens=50, sky=(0.20, 0.21, 0.24), samples=24)
        print("ARMA", s, flush=True)


if __name__ == "__main__": main()

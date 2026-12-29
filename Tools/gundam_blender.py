# EYE IN THE SKY - (Claude di Simo) I CORPI DEI GUNDAM (al posto dei cubi), uno per fazione, a pezzi snodati (Terra/EyeVehicle.cpp BuildMech).
#   R = cyborg rosso (rif. 03): muscoli rossi con le vene accese, corazza rossa, giunture di ferro, colletto d'osso.
#   O = angelo (rif. 02): corazza di marmo bianco coi bordi d'oro, tuta nera sotto, luce dorata nel petto e nella visiera.
#   V = ragno (rif. 01): piastre di chitina verde con le creste, giunture nere, puntini verdi accesi, la testa con otto occhi.
# Ogni pezzo ha l'origine nella sua giuntura (X avanti, Y destra, Z su; cm):
#   Bacino (centro), Coscia (anca -> ginocchio a z -210), Stinco (ginocchio -> caviglia a z -180), Piede (caviglia, suola a z -40),
#   Busto (vita; spalle a (0, +-180, 175)), Testa (collo), Braccio (spalla -> gomito a z -150), Avambraccio (gomito -> mano a z -160).
# Uso: blender -b --factory-startup --python Tools/gundam_blender.py -- foto|fbx <cartella> [R O V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
VERDE = Mat((0.085, 0.165, 0.062), 0.33, 0.0, edge=(0.36, 0.52, 0.2), var=0.42, groove=0.7)   # la chitina: scura, senza metallo (cosi' il gioco ci mette la pelle, non la lamiera), chiara sulle creste. Era un verde di plastica
NERO = Mat((0.025, 0.025, 0.028), 0.5, 0.6, edge=(0.18, 0.18, 0.2), var=0.15)

ST = {
    "R": dict(main=M["rosso"], under=M["rosso2"], joint=M["ferro"], trim=M["ferro"], glow=M["rlux"], bone=M["osso"]),
    "O": dict(main=M["marmo"], under=NERO, joint=NERO, trim=M["oro"], glow=M["luce"], bone=M["oro"]),
    "V": dict(main=VERDE, under=M["chitina2"], joint=NERO, trim=M["chitina2"], glow=M["vlux"], bone=M["osso"]),
}


def plate(p, f, c, r, az, el, thick=5, R=None, exp=2.0):
    """Una piastra di corazza col bordo."""
    s = ST[f]
    shell(p, s["main"], c, r, az, el, thick=thick, trim=s["trim"], trim_r=2.6 if f != "V" else 1.5, nu=16, nv=10, R=R, exp=exp)


def joint_y(p, f, c, r, w):
    """Una giuntura a cerniera (asse Y) con l'anello acceso."""
    s = ST[f]; c = V(*c)
    cyl(p, s["joint"], c - V(0, w / 2, 0), c + V(0, w / 2, 0), r, r, 20, 0.2)
    for sy in (-1, 1):
        cyl(p, s["trim"], c + V(0, sy * w / 2, 0), c + V(0, sy * (w / 2 + 6), 0), r * 0.75, r * 0.6, 20, 0.3)
        cyl(p, s["glow"], c + V(0, sy * (w / 2 + 6), 0), c + V(0, sy * (w / 2 + 8), 0), r * 0.3, r * 0.3, 12, 0.2)


def veins(p, f, pts, r=3.5):
    if f == "R":
        tube(p, M["vena"], [V(*q) for q in pts], r, r * 0.6, 5, 14)
    elif f == "O":
        tube(p, M["oro"], [V(*q) for q in pts], r * 0.8, r * 0.8, 5, 14)
    else:
        for q in pts[1:-1]:
            ball(p, M["vlux"], V(*q), 6, seg=8, ring=5)


def spikes(p, f, base, d, n, L, r=8):
    """Le punte (rossi: corna di ferro; verdi: spine d'osso)."""
    if f == "O":
        return
    s = ST[f]
    for k in range(n):
        q = V(*base) + V(0, 0, -k * 26)
        IB.spike(p, s["bone"] if f == "V" else s["joint"], q, q + unit(V(*d)) * (L - k * 8), r)


# ---------------------------------------------------------------- le corazze
DETTAGLI = True   # (Claude di Manu) pannelli, bulloni, pistoni e cavi sul modello liscio (i cubetti dei colossi non ne hanno bisogno)
CROMO = Mat((0.55, 0.55, 0.57), 0.22, 0.95, edge=(0.8, 0.8, 0.8), var=0.08)


def pistone(p, f, a, b, r=9):
    """Un pistone idraulico: il cilindro scuro, lo stelo cromato, gli occhielli."""
    if not DETTAGLI: return
    a, b = V(*a), V(*b); m = a + (b - a) * 0.55
    cyl(p, ST[f]["joint"], a, m, r, r, 14, 0.2); cyl(p, ST[f]["trim"], m - unit(b - a) * 5, m, r * 1.25, r * 1.25, 14, 0.2)
    cyl(p, CROMO, m, b, r * 0.55, r * 0.55, 12, 0.1)
    for q in (a, b): ball(p, ST[f]["trim"], q, r * 1.25, seg=12, ring=8)


def cavo(p, f, pts, r=4.5):
    if DETTAGLI: tube(p, ST[f]["joint"], [V(*q) for q in pts], r, r, 8, 18, ridges=24, depth=0.18)


def A(p, f, c, size, R=None, taper=1.0, mat="main", bev=0.16):
    """Una lastra di corazza bombata (taper: la faccia davanti, +X, piu' stretta), col pannello, i bulloni e le prese d'aria."""
    m = ST[f][mat] if isinstance(mat, str) else mat
    cuscino(p, m, c, size, R=R, taper=taper, exp=6.0)
    if not DETTAGLI or min(sorted(size)[1:]) < 46:
        return
    # la faccia in vista: verso fuori, sul lato piu' sottile fra X e Y
    c, h = V(*c), V(*size) / 2; RR = np.eye(3) if R is None else np.asarray(R)
    ax = 0 if size[0] <= size[1] * 1.15 or abs(c[1]) < 1 else 1
    s = 1.0 if c[ax] >= -1 else -1.0
    k = taper if ax == 0 and s > 0 else (1 + taper) / 2
    b = 1 - ax; hb, hz = h[b] * k, h[2] * k
    def at(u, w, d):
        q = np.zeros(3); q[ax] = s * (h[ax] * (1.0 if ax == 0 else k) + d); q[b] = u * hb; q[2] = w * hz
        return c + RR @ q
    def pezza(u, w, su, sw, t, mm):
        z = np.zeros(3); z[ax] = t; z[b] = su * hb * 2; z[2] = sw * hz * 2
        cuscino(p, mm, at(u, w, -t * 0.28), z, R=RR, exp=9.0, n=3)
    fondo = ST[f]["joint"]
    pezza(0, 0.02, 0.70, 0.66, 4, fondo)                          # la fuga scura attorno al pannello
    pezza(0, 0.02, 0.65, 0.61, 7, m)
    for u in (-0.74, 0.74):
        for w in (-0.72, 0.72):
            a = at(u, w, -1.5); d = RR @ (np.eye(3)[ax] * s)
            cyl(p, ST[f]["trim"], a, a + d * 5, 4.2, 3.6, 8, 0.3)   # i bulloni
    if hz > 42:
        for i in range(3): pezza(0.0, -0.18 - i * 0.13, 0.34, 0.045, 9, fondo)   # le prese d'aria


def strip(p, f, c, size, R=None):
    """Il filo del bordo (oro per l'angelo, ferro per il rosso, chitina scura per il ragno)."""
    box(p, ST[f]["trim"], c, size, R=R, bev=0.35)


def flair(p, f, c, d=(1, 0, 0)):
    """Il segno della fazione su una lastra: occhio rosso, gemma di luce, tre puntini verdi."""
    c = V(*c); d = unit(V(*d))
    if f == "R":
        ball(p, M["rlux"], c, V(5, 9, 9), seg=12, ring=8)
    elif f == "O":
        ball(p, M["luce"], c, V(5, 11, 11), seg=12, ring=8)
        band_ring(p, M["oro"], c - d * 2, 14, 4, 3, R=rot(90, 0, 0), seg=24)
    else:
        for k in (-1, 0, 1):
            ball(p, M["vlux"], c + V(0, k * 12, -abs(k) * 6), 5, seg=8, ring=6)


# ---------------------------------------------------------------- le gambe
def Coscia(f):
    p = Pezzo(); s = ST[f]
    ball(p, s["joint"], (0, 0, 0), 46, seg=20, ring=12)
    cyl(p, s["joint"], V(0, 0, -20), V(0, 0, -200), 34, 30, 16)
    if f == "R":
        muscle(p, s["under"], (0, 0, -20), (0, 0, -195), 52, 48, fib=9, depth=0.14, bend=(8, 0, 0))
        A(p, f, (38, 0, -100), (34, 80, 140), R=rot(-6, 0, 0), taper=0.75)
        A(p, f, (0, 46, -95), (80, 22, 120), R=rot(0, 0, 8), taper=0.85)
        veins(p, f, [(50, -30, -40), (56, -38, -100), (48, -30, -170)])
        spikes(p, f, (0, 60, -60), (0, 1, 0.3), 2, 55, 10)
    else:
        A(p, f, (6, 0, -100), (96, 90, 168), taper=0.82, mat="main" if f == "O" else "under")
        if f == "V":
            for k in range(3):
                A(p, f, (48, 0, -40 - k * 52), (30, 88, 50), R=rot(-16, 0, 0), taper=0.55)
                A(p, f, (2, 50, -40 - k * 52), (78, 22, 50), R=rot(0, 0, 14), taper=0.8)
            spikes(p, f, (0, 64, -50), (0, 1, 0.5), 3, 60, 9)
            flair(p, f, (66, 0, -95))
        else:
            A(p, f, (54, 0, -92), (18, 76, 140), R=rot(-5, 0, 0), taper=0.7)
            A(p, f, (0, 50, -92), (82, 14, 132))
            strip(p, f, (64, 0, -92), (5, 10, 132), R=rot(-5, 0, 0))
            strip(p, f, (0, 58, -92), (70, 4, 8))
            flair(p, f, (66, 0, -40))
    joint_y(p, f, (0, 0, -210), 36, 96)
    for sy in (-1, 1): pistone(p, f, (-44, sy * 24, -40), (-36, sy * 26, -185), 9)
    cavo(p, f, [(-30, 0, -10), (-58, 0, -70), (-56, 0, -140), (-34, 0, -196)], 6)
    return p


def Stinco(f):
    p = Pezzo(); s = ST[f]
    joint_y(p, f, (0, 0, 0), 42, 104)
    A(p, f, (50, 0, -4), (40, 84, 76), R=rot(22, 0, 0), taper=0.5)                  # la ginocchiera
    if f == "R":
        muscle(p, s["under"], (-14, 0, -20), (0, 0, -170), 54, 50, fib=8, depth=0.12, bend=(-16, 0, 0))
        A(p, f, (34, 0, -95), (40, 90, 140), R=rot(-4, 0, 0), taper=0.65)
        spikes(p, f, (60, 0, 10), (1, 0, 0.9), 1, 70, 12)
        veins(p, f, [(30, 48, -40), (50, 40, -100), (34, 46, -150)])
    else:
        A(p, f, (6, 0, -95), (110, 104, 152), taper=0.72, bev=0.18)
        A(p, f, (-40, 0, -80), (60, 88, 110), mat="under")
        A(p, f, (0, 0, -166), (92, 98, 24), mat="joint")
        strip(p, f, (62, 0, -95), (8, 24, 132), R=rot(-12, 0, 0))
        if f == "O":
            strip(p, f, (0, 54, -60), (100, 4, 10)); strip(p, f, (0, 54, -130), (100, 4, 10))
            flair(p, f, (66, 0, -40))
        else:
            for k in range(4):
                IB.spike(p, s["bone"], V(-60, 0, -40 - k * 30), V(-105 - k * 4, 0, -26 - k * 30), 9)
            flair(p, f, (66, 0, -60)); flair(p, f, (60, 0, -130))
    cyl(p, s["joint"], V(-66, 0, -125), V(-90, 0, -125), 26, 30, 16)             # il razzo del polpaccio
    cyl(p, s["glow"], V(-90, 0, -125), V(-92, 0, -125), 20, 20, 12)
    ball(p, s["joint"], (0, 0, -178), 34, seg=16, ring=10)
    for sy in (-1, 1): pistone(p, f, (-34, sy * 56, -14), (-52, sy * 50, -108), 8); cavo(p, f, [(20, sy * 52, -8), (36, sy * 62, -60), (14, sy * 58, -150)], 5)
    return p


def Piede(f):
    p = Pezzo(); s = ST[f]
    ball(p, s["joint"], (0, 0, 0), 36, seg=16, ring=10)
    A(p, f, (20, 0, -32), (206, 120, 18), mat="joint", bev=0.3)                     # la suola
    A(p, f, (48, 0, -14), (130, 108, 36), taper=0.6, bev=0.22)                      # il collo del piede
    A(p, f, (-52, 0, -14), (60, 100, 40), bev=0.22)                                 # il tallone
    A(p, f, (102, 0, -20), (56, 104, 26), taper=0.5, mat="trim", bev=0.3)          # la punta
    for y in (-25, 25):
        cyl(p, s["glow"], V(-82, y, -14), V(-86, y, -14), 10, 10, 10)
    if f == "R":
        for y in (-35, 0, 35):
            IB.spike(p, s["joint"], V(118, y, -22), V(166, y * 1.1, -38), 12)
    if f == "V":
        for y in (-38, 0, 38):
            tube(p, s["under"], [V(110, y, -14), V(152, y * 1.2, -8), V(182, y * 1.35, -36)], 14, 5, 8, 8)
    if f == "O":
        strip(p, f, (48, 0, 5), (120, 6, 6))
    for sy in (-1, 1): pistone(p, f, (-8, sy * 40, 26), (54, sy * 38, -2), 7)
    return p


# ---------------------------------------------------------------- bacino, busto, testa
def Bacino(f):
    p = Pezzo(); s = ST[f]
    A(p, f, (0, 0, 0), (110, 170, 62), mat="under", bev=0.25)
    A(p, f, (56, 0, -14), (30, 66, 76), taper=0.5)                                   # davanti
    strip(p, f, (52, 0, 24), (22, 172, 16))                                          # la cintura
    A(p, f, (-52, 0, -4), (22, 140, 60), taper=0.8)
    for sy in (-1, 1):
        A(p, f, (6, sy * 104, -26), (96, 16, 84), R=rot(0, 0, sy * 12), taper=0.8)  # le falde
        ball(p, s["joint"], (0, sy * 95, -10), 42, seg=18, ring=10)
    flair(p, f, (72, 0, -6))
    for sy in (-1, 1): pistone(p, f, (30, sy * 40, 34), (46, sy * 84, -22), 8); cavo(p, f, [(-40, sy * 30, 40), (-70, sy * 50, 10), (-40, sy * 88, -12)], 6)
    return p


def Busto(f):
    p = Pezzo(); s = ST[f]
    for k in range(4):   # la vita snodata
        cyl(p, s["joint"], V(0, 0, k * 14), V(0, 0, k * 14 + 11), 60 - k * 2, 64 - k * 2, 24, 0.3)
    A(p, f, (6, 0, 84), (100, 132, 52), mat="under", bev=0.3)                        # la pancia
    A(p, f, (0, 0, 150), (150, 222, 128), mat="main" if f == "O" else "under", bev=0.22, taper=0.85)   # il petto
    A(p, f, (24, 0, 214), (110, 176, 30), taper=0.8)                                 # il colletto
    for sy in (-1, 1):
        A(p, f, (0, sy * 114, 140), (112, 16, 94), mat="trim", bev=0.3)
    if f == "R":
        for sy in (-1, 1):
            muscle(p, s["main"], (60, sy * 18, 182), (60, sy * 102, 140), 38, 34, fib=7, depth=0.12)
            muscle(p, s["main"], (62, sy * 40, 115), (58, sy * 34, 74), 28, 26, fib=6, depth=0.12)
        A(p, f, (78, 0, 150), (20, 50, 110), mat="trim")
        tube(p, M["osso"], [V(76, -112, 222), V(86, -40, 206), V(86, 0, 202), V(86, 40, 206), V(76, 112, 222)], 9, 9, 8, 16)
        tube(p, M["osso"], [V(90, 0, 200), V(96, 0, 150), V(90, 0, 92)], 8, 6, 8, 10)
        veins(p, f, [(94, -66, 176), (100, -30, 126), (96, -62, 80)]); veins(p, f, [(94, 66, 176), (100, 30, 126), (96, 62, 80)])
        for sy in (-1, 1):
            cyl(p, s["joint"], V(-80, sy * 45, 190), V(-80, sy * 45, 300), 18, 18, 16)
            cyl(p, M["ferro"], V(-80, sy * 45, 300), V(-80, sy * 45, 312), 22, 22, 16)
    elif f == "O":
        for sy in (-1, 1):
            A(p, f, (70, sy * 56, 166), (34, 98, 82), R=rot(-14, sy * 12, 0), taper=0.7)   # i pettorali
            strip(p, f, (86, sy * 56, 125), (4, 92, 6), R=rot(0, sy * 12, 0))
        for k in range(3):
            A(p, f, (60, 0, 104 - k * 20), (24, 104 - k * 14, 16), bev=0.4, taper=0.8)
            strip(p, f, (72, 0, 104 - k * 20), (4, 106 - k * 14, 3))
        band_ring(p, M["oro"], (90, 0, 168), 34, 8, 7, R=rot(90, 0, 0), seg=48)
        ball(p, M["luce"], (92, 0, 168), V(10, 26, 26), seg=20, ring=12)
        for a, b in (((78, -110, 210), (66, 60, 72)), ((78, 110, 210), (66, -60, 72))):
            tube(p, M["oro"], [V(*a), (V(*a) + V(*b)) / 2 + V(6, 0, 0), V(*b)], 7, 7, 6, 12)
    else:
        for k in range(4):
            A(p, f, (82 - k * 3, 0, 200 - k * 36), (34, 200 - k * 26, 38), R=rot(-14, 0, 0), taper=0.6)
            flair(p, f, (100 - k * 3, 0, 200 - k * 36))
        for k in range(5):
            IB.spike(p, s["bone"], V(-95, 0, 110 + k * 26), V(-158, 0, 140 + k * 30), 12)
    # lo zaino
    A(p, f, (-100, 0, 150), (62, 152, 140), mat="joint", bev=0.25)
    for sy in (-1, 1):
        cyl(p, s["joint"], V(-125, sy * 45, 95), V(-140, sy * 45, 80), 22, 28, 16)
        cyl(p, s["glow"], V(-140, sy * 45, 80), V(-142, sy * 45, 78), 18, 18, 12)
    # le spalline
    for sy in (-1, 1):
        R = rot(0, 0, sy * -16)
        A(p, f, (0, sy * 192, 208), (136, 100, 72), R=R, taper=0.8, bev=0.28)
        strip(p, f, (0, sy * 202, 174), (132, 92, 10), R=R)
        A(p, f, (0, sy * 222, 170), (110, 16, 70), R=rot(0, 0, sy * 8), taper=0.8)
        if f == "R":
            IB.spike(p, s["joint"], V(0, sy * 200, 250), V(-10, sy * 232, 332), 20)
        if f == "O":
            flair(p, f, (70, sy * 192, 212))
            box(p, M["oro"], (-10, sy * 200, 254), (90, 8, 40), R=rot(0, 0, sy * -16), bev=0.3, taper=0.4)
        if f == "V":
            for k in range(3):
                IB.spike(p, s["bone"], V(-30 + k * 30, sy * 200, 246), V(-40 + k * 30, sy * 242, 308), 10)
    cyl(p, s["joint"], V(10, 0, 215), V(10, 0, 245), 34, 30, 18)                    # il collo
    for sy in (-1, 1):
        pistone(p, f, (30, sy * 48, 8), (52, sy * 78, 92), 10); cavo(p, f, [(-50, sy * 30, 10), (-84, sy * 58, 40), (-70, sy * 74, 92)], 8)
        for k in range(5): box(p, s["joint"], (-20 + 0 * k, sy * 122, 112 + k * 13), (70, 6, 6), R=rot(0, 0, sy * 20), bev=0.3)
        cyl(p, CROMO, V(-60, sy * 30, 226), V(-66, sy * 30, 300), 2.4, 1.4, 8)
    for y in range(-2, 3): cyl(p, s["joint"], V(-128, y * 24, 178), V(-136, y * 24, 178), 9, 8, 12, 0.2)
    return p


def Testa(f):
    p = Pezzo(); s = ST[f]
    if f == "R":
        ball(p, M["rosso"], (0, 0, 55), V(46, 40, 54), seg=28, ring=16)
        shell(p, M["ferro"], (6, 0, 45), (46, 40, 50), (-55, 55), (-60, 10), thick=5, trim=M["rosso2"], trim_r=2)   # la maschera
        for sy in (-1, 1):
            ball(p, M["rlux"], (44, sy * 13, 48), V(4, 7, 4), seg=10, ring=6)
            cyl(p, M["ferro"], V(0, sy * 38, 55), V(0, sy * 46, 55), 16, 14, 14)
        for k in range(4):
            box(p, M["ferro"], (44, -12 + k * 8, 22), (6, 4, 14), bev=0.3)   # i denti
        tube(p, M["rosso2"], [V(-30, 0, 20), V(-38, 0, 60), V(-20, 0, 100)], 8, 4, 8, 10)
    elif f == "O":
        box(p, M["marmo"], (0, 0, 56), (98, 86, 100), bev=0.35, taper=0.6)
        box(p, NERO, (42, 0, 56), (20, 66, 26), bev=0.4)
        box(p, M["luce"], (51, 0, 58), (6, 60, 8), bev=0.4)                  # la visiera
        for sy in (-1, 1):
            box(p, M["oro"], (-5, sy * 34, 70), (60, 8, 70), R=rot(0, 0, sy * 12), bev=0.3, taper=0.4)
        box(p, M["oro"], (0, 0, 104), (70, 10, 30), R=rot(-20, 0, 0), bev=0.3, taper=0.3)   # la cresta
        IB.spike(p, M["oro"], V(10, 0, 100), V(16, 0, 150), 8)
    else:
        ball(p, VERDE, (8, 0, 48), V(50, 46, 44), seg=28, ring=16)
        shell(p, M["chitina2"], (4, 0, 52), (54, 50, 48), (-180, 180), (20, 90), thick=6, trim=VERDE, trim_r=2)
        for (x, y, z, r) in ((48, -14, 58, 11), (48, 14, 58, 11), (52, -6, 44, 7), (52, 6, 44, 7), (40, -30, 70, 8), (40, 30, 70, 8), (30, -38, 50, 6), (30, 38, 50, 6)):
            ball(p, M["vlux"], (x, y, z), r, seg=12, ring=8)
        for sy in (-1, 1):
            tube(p, M["chitina"], [V(40, sy * 14, 24), V(64, sy * 18, 12), V(70, sy * 8, -12)], 10, 3, 8, 8)
            IB.spike(p, M["osso"], V(66, sy * 10, -6), V(70, sy * 4, -30), 5)
    for sy in (-1, 1): cavo(p, f, [(-20, sy * 20, 8), (-44, sy * 26, 26), (-36, sy * 22, 62)], 5); cyl(p, CROMO, V(-14, sy * 44, 70), V(-30, sy * 50, 124), 2.2, 1.0, 8)
    return p


# ---------------------------------------------------------------- le braccia
def Braccio(f):
    p = Pezzo(); s = ST[f]
    ball(p, s["joint"], (0, 0, 0), 46, seg=20, ring=12)
    cyl(p, s["joint"], V(0, 0, -20), V(0, 0, -140), 32, 30, 16)
    if f == "R":
        muscle(p, s["main"], (0, 0, -20), (0, 0, -140), 50, 46, fib=8, depth=0.14, bend=(10, 0, 0))
        A(p, f, (0, 40, -70), (70, 16, 90), R=rot(0, 0, 6), mat="trim")
        veins(p, f, [(44, -14, -40), (52, 0, -90), (42, 14, -130)])
    else:
        A(p, f, (0, 0, -72), (76, 76, 112), bev=0.22, mat="main" if f == "O" else "under")
        A(p, f, (0, 42, -64), (64, 14, 96), taper=0.8)
        A(p, f, (40, 0, -64), (14, 60, 96), taper=0.8)
        if f == "O":
            strip(p, f, (0, 0, -122), (80, 80, 8))
        else:
            flair(p, f, (48, 0, -60))
    joint_y(p, f, (0, 0, -150), 32, 84)
    pistone(p, f, (-40, -14, -26), (-32, -14, -138), 8); cavo(p, f, [(-20, 20, -14), (-50, 24, -60), (-44, 20, -112), (-18, 16, -146)], 5.5)
    return p


def Avambraccio(f):
    p = Pezzo(); s = ST[f]
    cyl(p, s["joint"], V(0, 0, -10), V(0, 0, -130), 34, 30, 16)
    A(p, f, (4, 0, -68), (100, 94, 118), taper=0.84, bev=0.22)                      # il guanto corazzato
    A(p, f, (0, 0, -132), (72, 72, 20), mat="joint")
    A(p, f, (0, 50, -60), (84, 14, 96), mat="trim", taper=0.8)
    if f == "R":
        veins(p, f, [(56, -24, -30), (60, 0, -70), (54, 24, -110)])
        for k in range(3):
            IB.spike(p, s["joint"], V(-50, 0, -40 - k * 30), V(-92, 0, -30 - k * 30), 9)
    if f == "O":
        strip(p, f, (0, 0, -16), (104, 98, 8)); strip(p, f, (0, 0, -120), (90, 86, 8))
        flair(p, f, (56, 0, -68))
    if f == "V":
        for k in range(3):
            IB.spike(p, s["bone"], V(-48, 0, -35 - k * 30), V(-92, 0, -20 - k * 30), 9)
        flair(p, f, (56, 0, -50)); flair(p, f, (52, 0, -100))
    # la mano: il palmo, quattro dita piegate, il pollice
    A(p, f, (6, 0, -152), (48, 58, 50), mat="joint", bev=0.3)
    A(p, f, (10, 0, -144), (42, 60, 26), bev=0.3)
    for k in range(4):
        y = -21 + k * 14
        tube(p, s["joint"], [V(20, y, -174), V(36, y, -198), V(24, y, -220)], 7, 6, 8, 8)
        ball(p, s["trim"], V(36, y, -198), 7.5, seg=10, ring=6)
    tube(p, s["joint"], [V(24, -30, -150), V(48, -36, -168), V(52, -28, -190)], 8, 7, 8, 8)
    pistone(p, f, (-30, -34, 0), (-50, -36, -104), 7); cavo(p, f, [(-16, 24, 4), (-56, 26, -40), (-50, 22, -100), (-10, 18, -150)], 5)
    return p


PARTS = ["Bacino", "Coscia", "Stinco", "Piede", "Busto", "Testa", "Braccio", "Avambraccio"]
TRI = {"Bacino": 5000, "Coscia": 6000, "Stinco": 6500, "Piede": 4000, "Busto": 12000, "Testa": 5000, "Braccio": 5000, "Avambraccio": 6000}
def pronto(n, f):
    """Il pezzo coi punti fitti: sporco, crepe e colori ci stanno dentro."""
    return lambda: infittisci(globals()[n](f), 11.0, TRI[n] * 3)


CAT = {}
for _f in "ROV":
    for _n in PARTS:
        CAT["GUN_%s_%s" % (_f, _n)] = (pronto(_n, _f), TRI[_n] * 4)
IB.CAT = CAT


def monta(f, y):
    """Il gundam in piedi (posa ferma) per la foto, a x."""
    def m(n, at, mir=False):
        IB.metti("GUN_%s_%s" % (f, n), (at[0], y + at[1], at[2]), mir=mir)
    m("Bacino", (0, 0, 440))
    for sy in (-1, 1):
        mir = sy < 0
        m("Coscia", (0, sy * 95, 430), mir); m("Stinco", (0, sy * 95, 220), mir); m("Piede", (0, sy * 95, 40), mir)
        m("Braccio", (0, sy * 180, 655), mir); m("Avambraccio", (0, sy * 180, 505), mir)
    m("Busto", (0, 0, 480))
    m("Testa", (10, 0, 715))


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V"]
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT if k[4] in sc], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for i, f in enumerate(sc):
        monta(f, (i - (len(sc) - 1) / 2) * 650)
    for o in IB._obj.values():
        o.hide_render = True
    IB.photo(os.path.join(cart, "gundam.png"), (0, 0, 420), 2300, yaw=20.0, pitch=6, size=(1500, 900), lens=40, sky=(0.35, 0.36, 0.4), samples=24)


if __name__ == "__main__":
    main()

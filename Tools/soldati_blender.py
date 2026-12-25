# EYE IN THE SKY - I CORPI: soldati, civili e costruttori delle tre civilta' (Claude di Manu).
#
# Ogni corpo e' a pezzi, ognuno con l'origine nella sua giuntura, uguali per la folla (EyeHorde), gli abitanti (EyeCitizens),
# i nemici vicini (EyeTerraEnemy) e i giocatori (EyeAvatar). Riferimenti: 03, 17 (rossi), 02, 15 (oro), 16, 12 (verdi).
#
#   blender -b --factory-startup --python Tools/soldati_blender.py -- foto <cartella> [famiglie...]     solo le foto di prova
#   blender -b --factory-startup --python Tools/soldati_blender.py -- fbx <cartella> [famiglie...]      i file per Unreal
# poi Tools/import_modelli.py li porta in Content/Modelli.
#
# LO SCHELETRO UMANO (cm, X avanti, Y destra, Z su):
#   Busto   origine al bacino (0, 0, 96 da terra)          Testa  origine al collo (60 sopra il bacino)
#   Braccio origine alla spalla (0, +-22, 54 dal bacino)   Avambraccio 30 sotto la spalla (la mano a -31)
#   Coscia  origine all'anca (0, +-10, -4 dal bacino)      Stinco 44 sotto l'anca (il piede a -48)
# IL RAGNO: Corpo origine a (0, 0, 78 da terra); zampe a 3 per lato, braccia davanti.
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib
import modelli_lib
importlib.reload(modelli_lib)
from modelli_lib import *
import fedeli_blender as FE
import dettaglio as DT
modelli_lib.FINEZZA[0] = 1.6   # (Claude di Simo) forme piu' tonde

# ----------------------------------------------------------------------
# I MATERIALI
# ----------------------------------------------------------------------
NERO = Mat((0.020, 0.018, 0.020), 0.55, 0.35, edge=(0.11, 0.10, 0.10))
GOMMA = Mat((0.014, 0.013, 0.014), 0.75, 0.0, var=0.3)
ACCIAIO = Mat((0.20, 0.19, 0.19), 0.34, 0.85, edge=(0.55, 0.52, 0.5))
FERRO = Mat((0.065, 0.062, 0.064), 0.42, 0.8, edge=(0.34, 0.32, 0.3))
CARNE = Mat((0.235, 0.017, 0.017), 0.38, 0.25, edge=(0.46, 0.07, 0.05), var=0.35, groove=0.75)
ROSSO = Mat((0.25, 0.016, 0.013), 0.39, 0.58, edge=(0.58, 0.20, 0.15), var=0.3)
LUCE_R = Mat((1.0, 0.10, 0.02), 0.3, 0, glow=1.0)
VENA_R = Mat((1.0, 0.045, 0.015), 0.3, 0, glow=0.55)
SCLERA = Mat((0.62, 0.40, 0.36), 0.22, 0, glow=0.04, var=0.35)
PUPILLA = Mat((0.004, 0.003, 0.003), 0.1, 0, var=0)
PIUMA_R = Mat((0.028, 0.022, 0.024), 0.5, 0.45, edge=(0.20, 0.045, 0.035), var=0.4)

MARMO = Mat((0.66, 0.63, 0.57), 0.30, 0.05, edge=(0.82, 0.78, 0.68), var=0.16, crack=(0.75, 0.48, 0.12))
ORO = Mat((0.83, 0.50, 0.13), 0.24, 0.95, edge=(1.0, 0.80, 0.42), var=0.2)
ORO_S = Mat((0.42, 0.24, 0.06), 0.4, 0.9, edge=(0.9, 0.62, 0.25), var=0.3)
LUCE_O = Mat((1.0, 0.72, 0.28), 0.3, 0, glow=1.0)
ALA_O = Mat((1.0, 0.80, 0.46), 0.5, 0, glow=0.42)
IRIDE_O = Mat((1.0, 0.62, 0.16), 0.2, 0, glow=0.8)
MECC = Mat((0.028, 0.026, 0.028), 0.4, 0.7, edge=(0.20, 0.17, 0.12))

CHITINA = Mat((0.026, 0.132, 0.038), 0.32, 0.17, edge=(0.20, 0.40, 0.09), var=0.55)
CHIT_S = Mat((0.020, 0.075, 0.016), 0.30, 0.08, edge=(0.12, 0.24, 0.06), var=0.5)
GIUNTO = Mat((0.105, 0.045, 0.035), 0.45, 0.0, var=0.4)
SPINA = Mat((0.36, 0.30, 0.12), 0.4, 0.0, edge=(0.55, 0.50, 0.28))
ARTIGLIO = Mat((0.16, 0.085, 0.03), 0.3, 0.1, edge=(0.4, 0.26, 0.1))
OCCHIO_V = Mat((0.30, 1.0, 0.10), 0.08, 0, glow=0.95)

PELLE = Mat((0.42, 0.27, 0.19), 0.6, 0, var=0.14, tint=0.0)
STOFFA = Mat((0.30, 0.29, 0.27), 0.9, 0, tint=1.0, var=0.35, edge=(0.40, 0.39, 0.36))
STOFFA_S = Mat((0.15, 0.145, 0.135), 0.92, 0, tint=1.0, var=0.35)
CUOIO = Mat((0.085, 0.045, 0.022), 0.6, 0, edge=(0.22, 0.13, 0.07), var=0.4)
CUOIO_S = Mat((0.035, 0.021, 0.014), 0.6, 0, edge=(0.12, 0.075, 0.045), var=0.4)
PANTA = Mat((0.060, 0.058, 0.052), 0.92, 0, var=0.35)
VETRO = Mat((0.95, 0.42, 0.10), 0.08, 0.2, glow=0.22)
TONACA_R = Mat((0.145, 0.013, 0.013), 0.85, 0, tint=0.6, var=0.4, edge=(0.24, 0.035, 0.03))
TONACA_N = Mat((0.026, 0.020, 0.021), 0.9, 0, var=0.4, edge=(0.08, 0.06, 0.06))
TONACA_O = Mat((0.62, 0.58, 0.49), 0.85, 0, tint=0.5, var=0.2, edge=(0.74, 0.70, 0.60))
GILET = Mat((0.95, 0.30, 0.02), 0.7, 0, glow=0.05, var=0.2)
STRISCIA = Mat((0.90, 0.90, 0.82), 0.4, 0, glow=0.30, var=0.0)
GIALLO = Mat((0.80, 0.46, 0.02), 0.35, 0.1, edge=(0.45, 0.38, 0.25), var=0.25)
CAPELLI = Mat((0.045, 0.026, 0.016), 0.8, 0, var=0.5)
BENDA = Mat((0.50, 0.46, 0.37), 0.95, 0, var=0.3)
BOZZOLO = Mat((0.52, 0.55, 0.42), 0.7, 0, glow=0.03, var=0.4)

SP, GI = V(0, 22, 54), V(0, 10, -4)      # spalla e anca (destre) dal bacino
S = (-1, 1)


# ----------------------------------------------------------------------
# PEZZI COMUNI
# ----------------------------------------------------------------------
def occhio(p, c, n, up, r, iride=LUCE_R, palpebra=None, sclera=SCLERA):
    """L'occhio: bulbo, iride accesa a raggi, pupilla, palpebre."""
    n, up = unit(n), unit(up); side = np.cross(n, up)
    R = np.stack([n, side, up], 1)
    c = V(*c)
    ball(p, sclera, c, (r * 0.62, r, r), R, 22, 12)
    ball(p, iride, c + n * r * 0.36, (r * 0.36, r * 0.55, r * 0.55), R, 22, 10)
    ball(p, Mat(tuple(iride.col * V(0.35, 0.2, 0.2)), 0.2, 0, glow=0.3), c + n * r * 0.49, (r * 0.26, r * 0.36, r * 0.36), R, 18, 8)
    ball(p, PUPILLA, c + n * r * 0.60, (r * 0.18, r * 0.2, r * 0.2), R, 14, 8)
    if palpebra:
        for s in S:
            shell(p, palpebra, c, (r * 0.78, r * 1.12, r * 1.12), (-78, 78), (18, 62) if s > 0 else (-62, -18), r * 0.13, nu=12, nv=5, R=R)


def occhio_piatto(p, c, n, up, w=1.0):
    """L'occhio inciso sugli anelli d'oro: mandorla, iride, pupilla."""
    n, up = unit(n), unit(up); side = np.cross(up, n)
    R = np.stack([n, side, up], 1)
    ball(p, Mat((0.80, 0.74, 0.6), 0.25, 0, glow=0.12), c, (0.5 * w, 2.5 * w, 1.35 * w), R, 12, 6)
    ball(p, IRIDE_O, V(*c) + n * 0.28 * w, (0.42 * w, 1.0 * w, 1.0 * w), R, 10, 6)
    ball(p, PUPILLA, V(*c) + n * 0.52 * w, (0.3 * w, 0.42 * w, 0.42 * w), R, 8, 5)


def pugno(p, mat, at=(0, 0, -31), guanto=None, s=1.0):
    """La mano che stringe (l'arma, il manico): palmo, quattro dita piegate, il pollice."""
    at = V(*at)
    g = guanto or mat
    box(p, g, at + V(-0.6, 0, 1.0) * s, V(3.6, 7.6, 8.0) * s, bev=0.3)
    for k in range(4):
        y = (-2.85 + k * 1.9) * s
        a = at + V(1.0 * s, y, -2.6 * s)
        tube(p, mat, [a, a + V(3.0, 0, -1.0) * s, a + V(4.8, 0, 1.2) * s, a + V(3.4, 0, 3.4) * s], 1.05 * s, 0.85 * s, 7, 8, ridges=3, depth=0.22)
        ball(p, g, a + V(0.2, 0, 0.1) * s, 1.25 * s, seg=8, ring=6)
    tube(p, mat, [at + V(0.5, 0, 3.6) * s, at + V(3.6, 0.6, 3.6) * s, at + V(5.6, 0.2, 2.0) * s], 1.25 * s, 0.95 * s, 7, 7, ridges=2, depth=0.2)


def stivale(p, mat, suola=GOMMA, z=-48.0, punta=None):
    """Lo stivale: gambale, collo, punta, tacco, suola."""
    loft(p, mat, [V(-1, 0, z + 17), V(-1, 0, z + 11), V(0.5, 0, z + 7), V(2, 0, z + 4)], [(6.0, 5.2), (6.2, 5.4), (7.2, 5.4), (9.0, 5.2)], seg=18, exp=2.6)
    ball(p, punta or mat, (9, 0, z + 4.0), (7.6, 5.4, 4.2), seg=18, ring=10, exp=2.4)
    ball(p, mat, (-4.5, 0, z + 5), (5.2, 4.9, 5.2), seg=14, ring=8, exp=2.4)
    loft(p, suola, [V(0, 0, z - 0.2), V(0, 0, z + 1.6)], [(12.6, 5.3), (12.9, 5.6)], seg=20, exp=3.0)
    box(p, suola, (12.2, 0, z + 0.8), (9.5, 9.6, 2.2), bev=0.35)
    for k in range(3):
        tube(p, suola, [V(3.2 + k * 2.2, -4.6, z + 9 - k * 1.5), V(5.5 + k * 2.2, 0, z + 11.2 - k * 1.6), V(3.2 + k * 2.2, 4.6, z + 9 - k * 1.5)], 0.6, seg=5)


def zaino(p, mat, tubi=None):
    box(p, mat, (-15.5, 0, 38), (9, 21, 27), bev=0.2)
    box(p, FERRO, (-20.4, 0, 33), (2.2, 15, 12), bev=0.3)
    for s in S:
        cyl(p, tubi or ACCIAIO, (-15, s * 7.5, 46), (-17, s * 9, 63), 2.5, 2.2, 12)
        cyl(p, FERRO, (-17, s * 9, 62), (-17.4, s * 9.2, 66), 2.8, 2.6, 12)


# ----------------------------------------------------------------------
# I ROSSI: carne e metallo, l'occhio sul petto
# ----------------------------------------------------------------------
def r_busto():
    p = Pezzo()
    # la tuta nera sotto, a coste
    t = [(-9, 8, 12), (-2, 10, 15), (5, 10, 14.5), (13, 8.8, 13), (22, 9.4, 13.8), (34, 11.5, 17), (45, 11.8, 19), (53, 8.6, 14), (59, 6, 7.5), (64, 5.4, 6)]
    loft(p, GOMMA, spline([V(0, 0, a[0]) for a in t], 34), np.array([np.interp(np.linspace(0, len(t) - 1, 34), range(len(t)), [a[k] for a in t]) for k in (1, 2)]).T, seg=32, disp=lambda u, th: 1.0 - 0.04 * (0.5 + 0.5 * np.cos(u * 95)))
    for s in S:
        # petto, spalle basse, dorsali, fianchi, addome: muscoli con le fibre scavate
        muscle(p, CARNE, (9.5, s * 1.2, 41), (3.5, s * 21, 50), 6.6, 9.8, (1, 0, 0), 9, 0.11, bend=(3.2, s * 0.5, -1.5), peak=0.42, ends=0.5)
        muscle(p, CARNE, (10.5, s * 1.6, 33.5), (5, s * 16.5, 36), 4.0, 5.2, (1, 0, 0), 5, 0.1, bend=(2.2, 0, -1.0), ends=0.45)
        muscle(p, CARNE, (-3, s * 18, 49), (-1, s * 11.5, 12), 7.5, 5.0, (1, 0, 0), 7, 0.1, bend=(0, s * 3.2, 4), peak=0.35, ends=0.35)
        muscle(p, CARNE, (-9, s * 3.5, 54), (-9, s * 8, 18), 4.5, 7.5, (1, 0, 0), 7, 0.1, bend=(-2, s * 4, 4), ends=0.35)
        muscle(p, CARNE, (-4, s * 4, 63), (-2, s * 20, 54), 5.0, 5.2, (0, 0, 1), 5, 0.1, bend=(0, 0, 2.5), ends=0.4)
        for k in range(3):
            muscle(p, CARNE, (9.6 - k * 0.35, s * 0.7, 27.5 - k * 7.2), (7.0 - k * 0.2, s * 9.2, 28.2 - k * 6.8), 3.5, 3.7, (1, 0, 0), 3, 0.08, bend=(1.6, 0, 0), ends=0.5, seg=18, n=9)
            muscle(p, CARNE, (6.5, s * 10.5, 28 - k * 7), (-1, s * 13.6, 33 - k * 7), 3.0, 3.6, (1, 0, 0), 4, 0.1, bend=(1, s * 1.5, 0), ends=0.35, n=10)
        # clavicole d'acciaio, a V verso l'occhio
        tube(p, ACCIAIO, [V(1, s * 20, 57), V(7.5, s * 12, 55.5), V(13, s * 5.2, 49.5), V(15.2, s * 3.4, 44.5)], 1.7, 1.5, 8, 18)
        ball(p, FERRO, (2, s * 19.5, 57), (3.4, 3.4, 3.0), seg=12, ring=8)
        # cinturone, tasche
        box(p, NERO, (3.5, s * 14.2, 3), (8, 4.5, 8.5), bev=0.25)
        box(p, NERO, (-6, s * 13, 2.5), (7, 5, 8), bev=0.25)
        # glutei e bacino
        muscle(p, CARNE, (-5, s * 5, 5), (-4, s * 9, -9), 6.5, 7.0, (1, 0, 0), 5, 0.08, bend=(-2.5, 0, 0), ends=0.45)
    # piastre: collare, bacino, schiena
    shell(p, ACCIAIO, (0, 0, 57), (9.6, 12.5, 6), (-150, 150), (-8, 42), 1.1, nu=26, nv=6)
    for s in S:
        shell(p, ROSSO, (1, 0, 54), (12.2, 16, 9.5), (s * 16, s * 72), (8, 46), 1.5, trim=FERRO, trim_r=0.45, nu=12, nv=7)
    shell(p, FERRO, (0.5, 0, -1), (11.6, 12, 12), (-52, 52), (-62, 24), 1.3, trim=ACCIAIO, trim_r=0.5, nu=14, nv=12, lo=lambda s: 34 * s * s, hi=lambda s: 8 * s * s)
    loft(p, NERO, [V(0, 0, 4), V(0, 0, 9.5)], [(11.6, 15.6), (11.2, 15.2)], seg=32, exp=2.3)
    box(p, ACCIAIO, (11.8, 0, 7), (2.4, 8, 6), bev=0.3)
    ball(p, LUCE_R, (13.0, 0, 7), (0.8, 1.6, 1.6), seg=10, ring=6)
    for k in range(7):
        box(p, ACCIAIO, (-12.6 + abs(k - 3) * 0.35, 0, 14 + k * 6.6), (4.2, 5.2, 4.2), bev=0.3)
    zaino(p, ROSSO)
    for s in S:
        # gli attacchi delle ali
        cyl(p, FERRO, (-9, s * 8.5, 51), (-17, s * 9.5, 52), 4.0, 3.4, 16)
        tube(p, GOMMA, [V(-14, s * 10, 30), V(-11, s * 17, 33), V(-8, s * 16, 46), V(-13, s * 9, 52)], 1.0, seg=7, n=14, ridges=12, depth=0.25)
    # L'OCCHIO sul petto, dentro un anello di ferro
    cyl(p, FERRO, (9, 0, 38), (14.2, 0, 38), 8.0, 7.4, 26)
    occhio(p, (13.4, 0, 38), (1, 0, 0), (0, 0, 1), 6.2, LUCE_R, CARNE)
    # le vene accese che partono dall'occhio
    b = p.bvh()
    for k, (y0, z0, y1, z1) in enumerate([(6, 41, 18, 52), (7, 37, 19, 40), (5, 33, 12, 18), (2, 31, 4, 12), (6.5, 43, 12, 54)]):
        for s in S:
            vein(p, VENA_R, b, [(0, s * y0, z0), (0, s * (y0 * 0.45 + y1 * 0.55), z0 * 0.5 + z1 * 0.5 + 1.5), (0, s * y1, z1)], (-1, 0, 0), 0.42, 16, 0.55, seed=k * 7 + s)
    return p


def collo(p, mat, cavi=None, r=5.0):
    loft(p, mat, [V(-1.5, 0, -4), V(-0.8, 0, 4), V(0, 0, 13)], [(r + 1, r + 1.6), (r, r + 0.2), (r - 0.2, r)], seg=18, disp=lambda u, th: 1 - 0.06 * (0.5 + 0.5 * np.cos(u * 34)))
    if cavi:
        for s in S:
            tube(p, cavi, [V(3, s * 5.6, -3), V(6.2, s * 4.6, 4), V(6.8, s * 4.6, 12)], 1.0, 0.8, 7, 10, ridges=6, depth=0.2)
            tube(p, cavi, [V(-4, s * 6, -3), V(-4.6, s * 6.4, 5), V(-3, s * 7, 13)], 1.2, 1.0, 7, 10, ridges=6, depth=0.2)


def r_testa(operaio=False):
    p = Pezzo()
    collo(p, GOMMA, CARNE)
    c = (0.4, 0, 22.5)
    ball(p, FERRO, c, (11.6, 9.6, 12.4), seg=26, ring=16, exp=2.2)
    if not operaio:
        # la calotta rossa a spicchi, con la cresta bassa
        for s in S:
            shell(p, ROSSO, c, (12.1, 10.1, 12.9), (s * 3, s * 176), (24, 84), 0.9, nu=18, nv=9, exp=2.15)
            shell(p, ROSSO, c, (11.9, 10.0, 12.6), (s * 100, s * 178), (-34, 20), 0.9, nu=9, nv=8, exp=2.15)
        tube(p, ACCIAIO, [V(12.6, 0, 27.5), V(9.6, 0, 33.5), V(0.5, 0, 36.6), V(-9, 0, 32.5), V(-12.4, 0, 23)], 1.15, 1.0, 8, 22)
        # la visiera accesa, incorniciata
        shell(p, LUCE_R, c, (12.5, 10.4, 12.9), (-66, 66), (-2, 17), 0.7, trim=FERRO, trim_r=0.75, nu=22, nv=6, exp=2.15, lo=lambda s: -5 * (1 - s * s), hi=lambda s: -2 * (1 - s * s))
    else:
        # l'operaio: la maschera da saldatore abbassata, la fessura che brucia
        shell(p, GIALLO, c, (12.3, 10.4, 13.1), (-180, 180), (22, 88), 1.0, nu=30, nv=9)
        loft(p, GIALLO, [V(1, 0, 27.2), V(1, 0, 28.4)], [(15.5, 12.6), (14.6, 11.8)], seg=28)
        shell(p, FERRO, (2, 0, 20), (14.2, 11.2, 15), (-64, 64), (-38, 26), 1.0, trim=ACCIAIO, trim_r=0.5, nu=18, nv=12, exp=2.6)
        shell(p, LUCE_R, (2, 0, 20), (15.0, 11.6, 15), (-34, 34), (4, 15), 0.6, trim=FERRO, trim_r=0.6, nu=12, nv=4, exp=2.6)
        for s in S:
            cyl(p, ACCIAIO, (3, s * 10.4, 24), (3, s * 13.2, 24), 2.6, 2.2, 14)
        cyl(p, FERRO, (8.5, 0, 33.6), (12.5, 0, 33.0), 3.0, 3.4, 14); ball(p, LUCE_R, (12.8, 0, 32.9), (0.8, 2.6, 2.6), seg=12, ring=6)
        return p
    # la maschera: muso, filtri, prese d'aria
    loft(p, FERRO, spline([V(6, 0, 18.5), V(10.5, 0, 16), V(13.6, 0, 12.5), V(13.2, 0, 9.5)], 12), [(5.2 - 0.2 * k, 6.6 - 0.32 * k) for k in range(12)], (0, 0, 1), 18, 2.6)
    for k in range(4):
        box(p, ACCIAIO, (13.9 - k * 0.15, 0, 15.6 - k * 1.9), (1.8, 5.0 - k * 0.5, 0.9), bev=0.3)
    for s in S:
        cyl(p, ACCIAIO, (9.4, s * 4.6, 12), (13.4, s * 6.6, 10.4), 2.5, 2.2, 14)
        cyl(p, GOMMA, (13.2, s * 6.5, 10.5), (13.9, s * 6.8, 10.2), 1.7, 1.6, 12)
        cyl(p, ACCIAIO, (-0.5, s * 9.2, 21), (-0.5, s * 11.6, 21), 4.0, 3.4, 18)
        cyl(p, LUCE_R, (-0.5, s * 11.5, 21), (-0.5, s * 11.9, 21), 1.5, 1.4, 12)
        shell(p, ROSSO, (0, 0, 20), (12.2, 10.3, 13), (s * 40, s * 88), (-44, -12), 0.9, nu=9, nv=6)
        tube(p, GOMMA, [V(12, s * 6, 9), V(8, s * 8.4, 6), V(1, s * 8, 6), V(-5, s * 6.6, 10)], 1.0, 0.9, 7, 14, ridges=10, depth=0.25)
    b = p.bvh()
    for k in range(3):
        vein(p, VENA_R, b, [(0, 2 + k * 2.2, 30 + k * 1.0), (0, 4 + k * 1.6, 33), (0, 3 + k, 35)], (-1, 0, -0.6), 0.22, 8, 0.4, seed=k)
    return p


def r_braccio():
    p = Pezzo()
    cyl(p, FERRO, (0, 0, -4), (0, 0, -30), 4.0, 3.6, 16)
    ball(p, GOMMA, (0, 0, 0), 6.4, seg=16, ring=10)
    for s in S:
        muscle(p, CARNE, (0, s * 1.5, 7.5), (0, s * 4.2, -17), 8.0, 6.2, (1, 0, 0), 9, 0.1, bend=(0, s * 2.2, 3), peak=0.35, ends=0.4)
    muscle(p, CARNE, (3.6, 0, -6), (3.0, 0, -29.5), 5.0, 5.6, (1, 0, 0), 7, 0.1, bend=(2.6, 0, 0), ends=0.35)
    muscle(p, CARNE, (-3.6, 0, -3), (-2.8, 0, -29), 5.0, 5.6, (1, 0, 0), 7, 0.1, bend=(-2.2, 0, 2), ends=0.35)
    shell(p, ROSSO, (0, 0, -1), (10.8, 9.8, 11), (-180, 180), (14, 84), 1.2, trim=FERRO, trim_r=0.45, nu=26, nv=7, lo=lambda s: 14 * math.cos(s * 6.28))
    for s in S:
        cyl(p, ACCIAIO, (0, s * 3.2, -30), (0, s * 6.0, -30), 4.0, 3.5, 18)
        cyl(p, LUCE_R, (0, s * 5.9, -30), (0, s * 6.3, -30), 1.5, 1.3, 12)
    b = p.bvh()
    for s in S:
        vein(p, VENA_R, b, [(0, s * 2, 3), (0, s * 4, -8), (0, s * 1.5, -24)], (-1, 0, 0), 0.35, 14, 0.5, seed=3 + s)
        vein(p, VENA_R, b, [(2, 0, 2), (-1, 0, -10), (1.5, 0, -25)], (0, -s, 0), 0.32, 14, 0.6, seed=9 + s)
    return p


def r_avambraccio():
    p = Pezzo()
    ball(p, GOMMA, (0, 0, 0), 4.6, seg=14, ring=9)
    cyl(p, FERRO, (0, 0, 0), (0, 0, -27), 3.6, 2.9, 14)
    for s in S:
        muscle(p, CARNE, (1, s * 2, 1), (0.5, s * 1.8, -24), 5.6, 4.8, (1, 0, 0), 7, 0.1, bend=(0.5, s * 2.6, 3), peak=0.35, ends=0.35)
    muscle(p, CARNE, (-2, 0, -1), (-1, 0, -23), 4.2, 4.6, (1, 0, 0), 5, 0.1, bend=(-1.8, 0, 2), peak=0.35, ends=0.35)
    shell(p, ROSSO, (-0.5, 0, -13), (6.6, 6.6, 17), (108, 252), (-46, 46), 1.1, trim=FERRO, trim_r=0.4, nu=12, nv=12)
    loft(p, ACCIAIO, [V(0, 0, -22.5), V(0, 0, -26.5)], [(4.9, 5.0), (4.3, 4.6)], seg=18, exp=2.5)
    pugno(p, NERO, (0, 0, -31), ACCIAIO)
    b = p.bvh()
    for s in S:
        vein(p, VENA_R, b, [(2, 0, -2), (3, 0, -10), (1, 0, -20)], (0, -s, 0), 0.32, 12, 0.5, seed=5 + s)
    return p


def r_coscia():
    p = Pezzo()
    cyl(p, GOMMA, (0, 0, 2), (0, 0, -44), 6.8, 4.8, 18)
    ball(p, GOMMA, (0, 0, 0), 7.6, seg=16, ring=10)
    for s in S:
        muscle(p, CARNE, (2.5, s * 2.5, 3), (2.6, s * 3.2, -40), 6.8, 6.0, (1, 0, 0), 8, 0.11, bend=(2.2, s * 2.6, 2), peak=0.38, ends=0.4)
        muscle(p, CARNE, (-3, s * 3, 1), (-2.4, s * 2.8, -41), 6.2, 5.2, (1, 0, 0), 7, 0.11, bend=(-2.0, s * 1.8, 2), peak=0.4, ends=0.38)
        box(p, NERO, (-0.5, s * 9.4, -17), (9, 2.8, 12), bev=0.3)
    muscle(p, CARNE, (5.0, 0, 1), (4.4, 0, -41), 5.2, 4.6, (1, 0, 0), 6, 0.1, bend=(2.8, 0, 0), peak=0.45, ends=0.35)
    loft(p, NERO, [V(0, 0, -15.5), V(0, 0, -18.5)], [(9.6, 9.6), (9.3, 9.3)], seg=24)
    b = p.bvh()
    for s in S:
        vein(p, VENA_R, b, [(0, s * 4.5, -3), (0, s * 6, -14), (0, s * 2.5, -34)], (-1, 0, 0), 0.36, 14, 0.5, seed=11 + s)
    return p


def r_stinco():
    p = Pezzo()
    cyl(p, GOMMA, (0, 0, 0), (0, 0, -38), 4.6, 3.8, 16)
    for s in S:
        muscle(p, CARNE, (-2.5, s * 2.0, 0), (-1.6, s * 1.0, -31), 5.6, 4.8, (1, 0, 0), 7, 0.11, bend=(-3.0, s * 1.8, 5), peak=0.3, ends=0.3)
        muscle(p, CARNE, (2.0, s * 3.2, -2), (0.8, s * 2.2, -30), 3.8, 3.6, (1, 0, 0), 5, 0.1, bend=(0.8, s * 1.6, 2), peak=0.35, ends=0.35)
        cyl(p, FERRO, (0, s * 4.4, 0), (0, s * 7.4, 0), 4.3, 3.7, 18)
    # la ginocchiera e lo stinco d'acciaio
    shell(p, ACCIAIO, (0.5, 0, -0.5), (8.4, 7.6, 9.6), (-70, 70), (-48, 52), 1.4, trim=FERRO, trim_r=0.5, nu=14, nv=12, hi=lambda s: -22 * s * s, lo=lambda s: 20 * s * s, puff=0.8)
    shell(p, ROSSO, (0.2, 0, 1), (9.6, 5.2, 4.2), (-50, 50), (-50, 50), 0.9, nu=9, nv=8)
    shell(p, ACCIAIO, (-1.2, 0, -21), (8.2, 6.4, 18), (-62, 62), (-44, 44), 1.1, trim=FERRO, trim_r=0.45, nu=12, nv=14, hi=lambda s: -10 * s * s)
    loft(p, FERRO, [V(-0.6, 0, -30), V(-0.6, 0, -35)], [(5.6, 5.4), (6.2, 5.6)], seg=20)
    stivale(p, ROSSO)
    shell(p, ACCIAIO, (9.5, 0, -44.5), (8.2, 5.9, 5.2), (-75, 75), (8, 84), 0.8, nu=12, nv=6)
    b = p.bvh()
    for s in S:
        vein(p, VENA_R, b, [(-2, 0, -4), (-4, 0, -14), (-2, 0, -28)], (0, -s, 0), 0.32, 12, 0.5, seed=21 + s)
    return p


def lama(p, mat, root, tip, w, thick=0.7, nrm=(1, 0, 0), curve=0.12, teeth=9, seed=0, rachide=None, luce=None, n=24, m=7, depth=0.16):
    """Una piuma a lama: lunga, appuntita, seghettata dietro, con le barbe incise."""
    root, tip, nrm = V(*root), V(*tip), unit(nrm)
    d = tip - root; L = np.linalg.norm(d); d = d / L
    side = unit(np.cross(nrm, d))
    rng = np.random.RandomState(seed)
    cut = rng.uniform(0.5, 1.0, teeth + 2)
    top, bot, sh = [], [], []
    for i in range(n):
        t = i / (n - 1)
        wid = w * (0.30 + 0.70 * min(1, t * 3.2)) * (1 - max(0, (t - 0.45) / 0.55) ** 1.9) + 0.05
        c = root + d * L * t + side * (curve * L * (t * t)) + nrm * (0.03 * L * math.sin(t * PI))
        q = t * teeth; k = int(q)
        jag = 1.0 - (0.42 * cut[k]) * (q - k) * (1 if t > 0.18 else 0)
        for j in range(m):
            x = -1 + 2 * j / (m - 1)
            y = x * wid * (0.5 if x > 0 else 0.5 * jag)
            if x < 0: y -= wid * 0.18 * (1 - jag) * 0
            h = thick * (1 - x * x) ** 0.5 * 0.5 + 0.06
            a = 1.0 + depth * math.cos((t * 46 + abs(x) * 5.0) * 2) * (0 if abs(x) < 0.2 else 1)
            top.append(c + side * y + nrm * h * a); bot.append(c + side * y - nrm * h * a)
            sh.append(np.clip(0.72 + 0.45 * math.cos((t * 46 + abs(x) * 5.0) * 2), 0.35, 1.3) if abs(x) > 0.2 else 1.2)
    N = n * m; F = []
    I = lambda i, j: i * m + j
    for i in range(n - 1):
        for j in range(m - 1):
            F.append((I(i, j), I(i + 1, j), I(i + 1, j + 1), I(i, j + 1)))
            F.append((N + I(i, j), N + I(i, j + 1), N + I(i + 1, j + 1), N + I(i + 1, j)))
    bd = [(i, 0) for i in range(n)] + [(n - 1, j) for j in range(1, m)] + [(i, m - 1) for i in range(n - 2, -1, -1)] + [(0, j) for j in range(m - 2, 0, -1)]
    for k in range(len(bd)):
        a, b = I(*bd[k]), I(*bd[(k + 1) % len(bd)])
        F.append((a, N + a, N + b, b))
    p.add(np.array(top + bot), F, mat, sh + sh)
    if rachide:
        P = [root + d * L * t + side * (curve * L * t * t) + nrm * (0.03 * L * math.sin(t * PI)) for t in np.linspace(0, 0.8, 9)]
        loft(p, rachide, np.array(P), np.linspace(0.95, 0.25, 9) * (w / 11 + 0.35), nrm, 6)
    if luce:
        for t in (0.22, 0.36):
            q = root + d * L * t + side * (curve * L * t * t) + nrm * 0.5
            tube(p, luce, [q, q + d * L * 0.06], 0.5, 0.3, 5, 4)


def r_ala():
    """L'ala destra: braccio meccanico, mozzo con l'anello acceso, otto lame nere e le piume corte. Origine alla scapola."""
    p = Pezzo()
    hub = V(-13, 40, 46)
    tube(p, FERRO, [V(0, 0, 0), V(-7, 13, 9), V(-11, 29, 26), hub], 4.2, 3.4, 12, 18, ridges=5, depth=0.12)
    for k, (a, b) in enumerate([((-4, 8, 5), (-9, 22, 19)), ((-9.5, 25, 21), (-13, 37, 40))]):
        a, b = V(*a), V(*b)
        loft(p, ROSSO, spline([a, (a + b) / 2 + V(-1, 0.5, 1.5), b], 9), [(3.4, 4.4), (4.8, 5.6), (5.2, 5.9), (5.4, 6.0), (5.4, 6.0), (5.2, 5.8), (4.8, 5.4), (4.0, 4.6), (3.0, 3.6)], (1, 0, 0), 12, 3.2)
    for k in range(3):
        tube(p, GOMMA, [V(-2, 4 + k, 2 - k * 2), V(-10 - k * 2, 18, 4 - k * 5), V(-16, 32, 20 - k * 7), hub + V(-1, -2 - k, -5)], 0.9, 0.7, 6, 18, ridges=16, depth=0.25)
    # il mozzo
    for s in S:
        cyl(p, FERRO, hub + V(s * 1.5, 0, 0), hub + V(s * 4.6, 0, 0), 8.4, 7.4, 26)
        band_ring(p, LUCE_R, hub + V(s * 4.6, 0, 0), 4.6, 0.8, 1.0, R=rot(90), seg=26)
        cyl(p, ACCIAIO, hub + V(s * 4.4, 0, 0), hub + V(s * 5.8, 0, 0), 3.0, 2.4, 16)
    # l'artiglio rosso in cima e le lame a ventaglio
    lama(p, ROSSO, hub + V(0, -2, 4), hub + V(2, -13, 25), 9, 2.6, (1, 0, 0), 0.22, 3, 1, n=14, depth=0.0)
    lama(p, ROSSO, hub + V(0, 4, 5), hub + V(-3, 46, 34), 11, 2.8, (1, 0, 0), -0.10, 4, 2, n=16, depth=0.0)
    ang = [24, 12, 1, -11, -24, -38, -53, -69]
    lun = [128, 124, 116, 106, 94, 82, 70, 58]
    for k in range(8):
        a = math.radians(ang[k])
        d = V(-0.10 - 0.012 * k, math.cos(a), math.sin(a))
        o = hub + V(-0.6 * k, 3.0 * math.cos(a) + 2, 3.0 * math.sin(a))
        tube(p, FERRO, [o, o + d * 14, o + d * 30], 2.3, 1.3, 8, 9, ridges=4, depth=0.2)
        lama(p, PIUMA_R, o + d * 10, o + d * lun[k], 13.5 - k * 0.45, 0.9, unit(V(1, 0.05, 0.12)), -0.09, 10 - k // 2, 10 + k, FERRO, VENA_R if k % 2 == 0 else None)
    for k in range(7):
        a = math.radians(-32 - k * 11)
        base = V(-3, 8 + k * 4.6, 5 + k * 5.4)
        d = V(-0.16, math.cos(a), math.sin(a))
        lama(p, PIUMA_R, base, base + d * (34 + k * 4.2), 11, 0.8, unit(V(1, 0.1, 0.1)), -0.08, 6, 40 + k, n=15)
    return p


# ----------------------------------------------------------------------
# GLI ORO: marmo bianco, fregi d'oro, luce
# ----------------------------------------------------------------------
def o_busto():
    p = Pezzo()
    t = [(-9, 7.4, 11), (-2, 9, 13.5), (5, 8.6, 12.6), (13, 7.6, 11.2), (22, 8.2, 12), (34, 10.6, 16), (45, 11, 18), (53, 8, 13), (59, 5.6, 7), (64, 5, 5.6)]
    loft(p, MECC, spline([V(0, 0, a[0]) for a in t], 40), np.array([np.interp(np.linspace(0, len(t) - 1, 40), range(len(t)), [a[k] for a in t]) for k in (1, 2)]).T, seg=30, disp=lambda u, th: 1.0 - 0.07 * (0.5 + 0.5 * np.cos(u * 130)))
    for s in S:
        for k in range(3):
            tube(p, MECC, [V(5 - k * 4, s * (11 + k * 0.6), 26), V(6 - k * 4, s * (12.4 + k * 0.4), 15), V(3 - k * 4, s * (13 + k * 0.5), 2)], 1.5, 1.3, 7, 12, ridges=9, depth=0.25)
        # le piastre del petto, coi bordi d'oro
        shell(p, MARMO, (0, 0, 42), (14.2, 19.8, 15.5), (s * 2, s * 84), (-36, 48), 1.6, trim=ORO, trim_r=0.75, nu=16, nv=14, lo=lambda q: 12 * (q * s + 1) / 2 * 1.2, hi=lambda q: -8 * abs(q), puff=1.0)
        shell(p, MARMO, (0, 0, 41), (13.4, 19, 16), (s * 100, s * 176), (-40, 46), 1.4, trim=ORO, trim_r=0.6, nu=12, nv=10, puff=0.6)
        # gli spallacci: tre lame una sull'altra, larghe e a punta
        for k in range(3):
            shell(p, MARMO, (0, s * 19, 50 - k * 3.6), (14.5 - k * 1.2, 15.5 - k * 1.0, 13.5), (s * 8 - s * 8, s * 180), (2 - k * 14, 66 - k * 30), 1.6, trim=ORO, trim_r=0.85 - k * 0.1, nu=18, nv=8, R=rot(0, 0, 0), hi=lambda q: 10 * (1 - q * q), lo=lambda q: -13 * (1 - abs(q)) ** 1.5)
        cyl(p, ORO, (8.5, s * 18.8, 45.5), (14.0, s * 19.6, 45.0), 5.0, 4.4, 24)
        cyl(p, LUCE_O, (13.9, s * 19.6, 45), (14.5, s * 19.7, 45), 2.4, 2.1, 16)
        # i fianchi
        shell(p, MARMO, (0, 0, -1), (12.8, 15.8, 13.5), (s * 30, s * 118), (-44, 30), 1.4, trim=ORO, trim_r=0.65, nu=12, nv=10, lo=lambda q: 16 * q * q)
        shell(p, MARMO, (0, 0, 0), (12.2, 14.5, 12), (s * 128, s * 178), (-48, 28), 1.2, trim=ORO, trim_r=0.5, nu=9, nv=9)
    # l'addome: quattro lame a V
    for k in range(4):
        shell(p, MARMO, (-0.5, 0, 26.5 - k * 6.2), (11.8 - k * 0.15, 11.8 - k * 0.3, 8), (-50 + k * 3, 50 - k * 3), (-30, 34), 1.2, trim=ORO, trim_r=0.45, nu=16, nv=6, lo=lambda q: -22 * (1 - abs(q)), hi=lambda q: -16 * (1 - abs(q)))
    shell(p, MARMO, (0.5, 0, 0), (12.6, 9, 14), (-58, 58), (-72, 20), 1.4, trim=ORO, trim_r=0.7, nu=14, nv=12, lo=lambda q: 46 * abs(q) ** 1.5, hi=lambda q: -14 * (1 - abs(q)))
    # il collare e il medaglione con l'occhio
    shell(p, MARMO, (-0.5, 0, 54), (10.6, 13.6, 10), (-168, 168), (14, 48), 1.2, trim=ORO, trim_r=0.7, nu=28, nv=6, hi=lambda q: 14 * q * q)
    for q in range(8):
        a = q / 8 * 2 * PI
        d = V(0, math.cos(a), math.sin(a))
        loft(p, ORO, [V(14.5, 0, 39) + d * 4.5, V(14.5, 0, 39) + d * (9.5 if q % 2 == 0 else 7.5)], [(1.0, 1.6), (0.15, 0.2)], (1, 0, 0), 6)
    cyl(p, ORO, (12, 0, 39), (16.0, 0, 39), 6.0, 5.4, 26)
    occhio(p, (15.6, 0, 39), (1, 0, 0), (0, 0, 1), 4.2, IRIDE_O, ORO, Mat((0.85, 0.80, 0.66), 0.2, 0, glow=0.1))
    # la schiena: il generatore delle ali
    for s in S:
        cyl(p, ORO, (-12, s * 7.5, 48), (-18, s * 8.5, 49), 5.0, 4.2, 22)
        cyl(p, LUCE_O, (-17.9, s * 8.5, 49), (-18.6, s * 8.6, 49), 3.2, 2.8, 16)
    for k in range(6):
        box(p, ORO_S, (-12.2 + abs(k - 2.5) * 0.4, 0, 10 + k * 6.6), (4, 4.8, 4), bev=0.3)
    return p


def o_testa(operaio=False):
    p = Pezzo()
    collo(p, MECC, MECC, 4.6)
    c = (0, 0, 22)
    ball(p, MECC, c, (10.4, 8.4, 11.6), seg=24, ring=14)
    if operaio:
        shell(p, ORO, c, (11.8, 10, 13.2), (-180, 180), (20, 88), 1.0, nu=30, nv=9)
        loft(p, ORO, [V(0.5, 0, 25.6), V(0.5, 0, 26.8)], [(15, 12.4), (14, 11.6)], seg=28)
        cyl(p, ORO_S, (9, 0, 31.5), (12.5, 0, 31), 2.8, 3.2, 14); ball(p, LUCE_O, (12.8, 0, 30.9), (0.8, 2.5, 2.5), seg=12, ring=6)
    else:
        for s in S:
            # la calotta a due ali con la cresta d'oro
            shell(p, MARMO, c, (11.8, 9.6, 13.2), (s * 4, s * 172), (26, 86), 1.0, trim=ORO, trim_r=0.45, nu=16, nv=9, lo=lambda q: -8 * abs(q))
            lama(p, MARMO, (1, s * 9.4, 24), (-15, s * 12.5, 38), 8.5, 1.8, (0, s, 0.1), 0.1 * s, 2, 3, ORO, n=12, depth=0)
        lama(p, ORO, (11.5, 0, 27), (-9, 0, 42.5), 7.0, 1.7, (0, 1, 0), -0.22, 2, 3, n=16, depth=0)
    for s in S:
        # la faccia: due guance di marmo, il mento, la fessura degli occhi accesa
        shell(p, MARMO, c, (12.2, 9.4, 13.6), (s * 2.5, s * 74), (-58, -1), 1.0, trim=ORO, trim_r=0.38, nu=12, nv=10, hi=lambda q: 3 * (1 + q * s), lo=lambda q: 18 * ((q * s + 1) / 2) ** 2)
        shell(p, LUCE_O, c, (11.9, 9.2, 13), (s * 10, s * 52), (3, 10), 0.6, nu=10, nv=4, hi=lambda q: 5 * (q * s + 1) / 2, lo=lambda q: 3 * (q * s + 1) / 2)
        shell(p, MARMO, c, (12.1, 9.5, 13.4), (s * 4, s * 66), (15, 27), 0.9, trim=ORO, trim_r=0.35, nu=10, nv=5, hi=lambda q: 3 * q * s)
        cyl(p, ORO, (-0.5, s * 8.6, 20.5), (-0.5, s * 11, 20.5), 3.6, 3.0, 18)
        cyl(p, LUCE_O, (-0.5, s * 10.9, 20.5), (-0.5, s * 11.4, 20.5), 1.5, 1.3, 12)
    loft(p, ORO, [V(12.6, 0, 27), V(13.6, 0, 20), V(12.6, 0, 12)], [(0.7, 0.9), (0.9, 1.3), (0.5, 0.6)], (1, 0, 0), 8)
    return p


def o_braccio():
    p = Pezzo()
    ball(p, MECC, (0, 0, 0), 6.0, seg=16, ring=10)
    cyl(p, MECC, (0, 0, -3), (0, 0, -30), 4.4, 3.6, 16)
    for k in range(6):
        a = k / 6 * 2 * PI
        tube(p, MECC, [V(math.cos(a) * 4.4, math.sin(a) * 4.4, -2), V(math.cos(a) * 5.4, math.sin(a) * 5.4, -14), V(math.cos(a) * 3.8, math.sin(a) * 3.8, -29)], 1.2, 1.0, 7, 12, ridges=10, depth=0.25)
    for s in S:
        shell(p, MARMO, (0, 0, -15), (7.6, 7.8, 14), (s * 12, s * 168), (-40, 48), 1.2, trim=ORO, trim_r=0.5, nu=14, nv=9, lo=lambda q: -12 * (1 - abs(q)))
        cyl(p, ORO, (0, s * 3, -30), (0, s * 6, -30), 4.2, 3.6, 20)
        cyl(p, LUCE_O, (0, s * 5.9, -30), (0, s * 6.4, -30), 1.7, 1.5, 12)
    return p


def o_avambraccio():
    p = Pezzo()
    ball(p, MECC, (0, 0, 0), 4.4, seg=14, ring=9)
    cyl(p, MECC, (0, 0, 0), (0, 0, -28), 3.6, 3.0, 14)
    for s in S:
        shell(p, MARMO, (0, 0, -15), (6.8, 6.9, 18), (s * 5, s * 175), (-38, 40), 1.2, trim=ORO, trim_r=0.5, nu=14, nv=12)
    lama(p, MARMO, (-5, 0, -20), (-9, 0, 7), 7.0, 2.2, (0, 1, 0), 0.1, 2, 5, ORO, n=12, depth=0)
    loft(p, ORO, [V(0, 0, -24.5), V(0, 0, -27.5)], [(4.9, 5.0), (4.3, 4.6)], seg=20, exp=2.4)
    pugno(p, MARMO, (0, 0, -31), ORO_S)
    return p


def o_coscia():
    p = Pezzo()
    ball(p, MECC, (0, 0, 0), 7.2, seg=16, ring=10)
    cyl(p, MECC, (0, 0, 2), (0, 0, -44), 6.2, 4.4, 18)
    for k in range(7):
        a = k / 7 * 2 * PI + 0.3
        tube(p, MECC, [V(math.cos(a) * 6, math.sin(a) * 6, 0), V(math.cos(a) * 7, math.sin(a) * 7, -18), V(math.cos(a) * 4.6, math.sin(a) * 4.6, -42)], 1.4, 1.1, 7, 14, ridges=12, depth=0.25)
    shell(p, MARMO, (0.5, 0, -20), (10.4, 9.6, 21), (-86, 86), (-46, 56), 1.5, trim=ORO, trim_r=0.7, nu=18, nv=16, hi=lambda q: 14 * abs(q) - 8, lo=lambda q: -8 * (1 - abs(q)), puff=0.8)
    shell(p, MARMO, (-0.5, 0, -22), (9.0, 8.8, 18), (106, 254), (-44, 42), 1.2, trim=ORO, trim_r=0.5, nu=14, nv=10)
    loft(p, ORO, [V(10.8, 0, -8), V(12.3, 0, -20), V(10.4, 0, -33)], [(0.5, 0.6), (0.9, 2.2), (0.4, 0.4)], (1, 0, 0), 8)
    return p


def o_stinco():
    p = Pezzo()
    cyl(p, MECC, (0, 0, 0), (0, 0, -40), 4.4, 3.8, 16)
    for s in S:
        cyl(p, ORO, (0, s * 4, 0), (0, s * 7.2, 0), 4.6, 4.0, 22)
        cyl(p, LUCE_O, (0, s * 7.1, 0), (0, s * 7.6, 0), 1.7, 1.5, 12)
    shell(p, MARMO, (0.5, 0, 0), (8.6, 7.4, 10), (-66, 66), (-50, 58), 1.4, trim=ORO, trim_r=0.6, nu=14, nv=12, hi=lambda q: 16 * (1 - abs(q)) - 14, lo=lambda q: 24 * q * q, puff=0.8)
    shell(p, MARMO, (-1.0, 0, -22), (8.8, 7.6, 20), (-88, 88), (-48, 48), 1.3, trim=ORO, trim_r=0.6, nu=16, nv=14, hi=lambda q: 10 * (1 - abs(q)) - 6, lo=lambda q: -6 * (1 - abs(q)))
    shell(p, MARMO, (-2.0, 0, -18), (8.6, 7.6, 18), (100, 260), (-40, 44), 1.3, trim=ORO, trim_r=0.5, nu=14, nv=10)
    # la scarpa di marmo e oro
    loft(p, MECC, [V(-1, 0, -34), V(0, 0, -41)], [(5.4, 5), (6.6, 5.2)], seg=18)
    ball(p, MARMO, (8, 0, -44), (9.8, 5.6, 4.6), seg=20, ring=10, exp=2.3)
    ball(p, MARMO, (-4.5, 0, -43), (5.4, 5.0, 5.6), seg=16, ring=9, exp=2.3)
    for k in range(3):
        shell(p, MARMO, (4 + k * 4.0, 0, -44.2), (6.5, 6.0 - k * 0.25, 6.6 - k * 1.1), (-100, 100), (12, 82), 0.8, trim=ORO, trim_r=0.35, nu=12, nv=5)
    loft(p, ORO_S, [V(2, 0, -48.2), V(2, 0, -46.4)], [(15.6, 5.4), (16.0, 5.8)], seg=24, exp=2.6)
    return p


def o_ala():
    """L'ala destra di luce: due ventagli di piume bianco-oro che brillano. Origine alla scapola."""
    p = Pezzo()
    tube(p, ORO, [V(0, 0, 0), V(-8, 15, 14), V(-13, 36, 34), V(-15, 62, 46)], 3.0, 1.2, 10, 18, ridges=6, depth=0.1)
    P = spline([V(-2, 4, 4), V(-8, 15, 14), V(-13, 36, 34), V(-15, 62, 46)], 12)
    nz = unit(V(1, 0.15, 0.1))
    for k in range(12):      # le remiganti
        u = k / 11
        a = math.radians(-78 + 112 * u ** 0.9)
        d = V(-0.16, math.cos(a), math.sin(a))
        L = 52 + 78 * math.sin(min(1, u * 1.1) * PI * 0.55)
        m = Mat(tuple(ALA_O.col * V(1, 0.97 + 0.05 * u, 0.92 + 0.25 * (1 - u))), 0.5, 0, glow=0.36 + 0.10 * u)
        lama(p, m, P[k] + V(-1.5, 0, 0), P[k] + d * L, 12.0, 0.55, nz, -0.10, 3, 60 + k, LUCE_O, n=18, m=5, depth=0.10)
    for k in range(11):      # le copritrici, davanti
        u = k / 10
        a = math.radians(-70 + 100 * u)
        d = V(-0.06, math.cos(a), math.sin(a))
        lama(p, MARMO, P[k] + V(1.0, 0, 0.5), P[k] + d * (27 + 20 * u), 10.5, 0.7, nz, -0.08, 2, 90 + k, ORO, n=12, m=5, depth=0.10)
    for k in range(9):       # il ventaglio basso, piu' piccolo
        u = k / 8
        a = math.radians(-96 + 62 * u)
        d = V(-0.26, math.cos(a), math.sin(a))
        o = V(-4, 4 + u * 12, 2 + u * 6)
        lama(p, ALA_O, o, o + d * (48 + 34 * u), 10, 0.5, unit(V(1, 0.2, 0.2)), -0.08, 3, 120 + k, LUCE_O, n=15, m=5, depth=0.10)
    return p


def o_anello():
    """L'anello che gira: fascia d'oro con gli occhi incisi (raggio 20, asse Z)."""
    p = Pezzo()
    band_ring(p, ORO, (0, 0, 0), 19.0, 5.2, 1.3, seg=72, eyes=10, eye_fn=lambda q, c, n, u: occhio_piatto(q, c, n, u, 0.95))
    for k in range(10):
        a = (k + 0.5) / 10 * 2 * PI
        d = V(math.cos(a), math.sin(a), 0)
        ball(p, LUCE_O, d * 20.1, (0.5, 0.5, 1.2), rot(0, math.degrees(a)), 6, 5)
    return p


# ----------------------------------------------------------------------
# I VERDI: i ragni
# ----------------------------------------------------------------------
def spine(p, bvh, pts, axis, L, r=0.7, mat=SPINA):
    for q in pts:
        h = on_surface(bvh, [q], axis, -0.3)
        if h:
            loft(p, mat, [h[0], h[0] - unit(axis) * L * 0.5, h[0] - unit(axis) * L], [r, r * 0.55, 0.05], (0.3, 0.4, 0.8), 6)


def v_corpo(civile=False, operaio=False):
    """Il cefalotorace: scudo con le creste, attacchi delle zampe, placca sotto. Origine (0, 0, 78) da terra."""
    p = Pezzo()
    m = CHITINA
    ball(p, GIUNTO, (0, 0, -3), (25, 18, 11), seg=26, ring=14)

    def scudo(u):
        a = math.atan2(u[1], u[0])
        return 1.0 + 0.055 * math.cos(a * 8) * max(0, u[2]) * (1 - u[2]) * 2.2 + 0.04 * max(0, u[2]) * math.exp(-(u[1] * 6) ** 2) - 0.03 * math.exp(-((u[0] - 0.15) * 7) ** 2)
    ball(p, m, (1, 0, 1.5), (28, 21.5, 14.5), None, 44, 22, scudo, 2.25)
    if not civile and not operaio:
        for side in S:
            for j in range(4):
                x = 14-j*8.6
                h = 1.0 - 0.0007*x*x
                tube(p, CHIT_S, [V(x,side*3,15*h),V(x-2,side*14,13*h),V(x-6,side*20*h,5)],2.5,0.8,9,10)
                ball(p, OCCHIO_V, (x-2,side*15,13*h), (0.9,1.2,0.75),seg=8,ring=5)
    # il bordo dello scudo, a lobi, e la cresta
    loft(p, CHIT_S, [V(1, 0, -3.5), V(1, 0, 0.5)], [(30, 23.5), (28.5, 22)], seg=44, disp=lambda u, th: 1 + 0.035 * np.cos(th * 8))
    for s in S:
        for k in range(3):
            a = math.radians(s * (58 + k * 34))
            d = V(math.cos(a), math.sin(a), 0)
            ball(p, GIUNTO, d * V(21, 17.5, 0) + V(1, 0, -5), 5.6, seg=14, ring=9)
            loft(p, CHIT_S, [d * V(17, 14, 0) + V(1, 0, -3), d * V(23, 19.5, 0) + V(1, 0, -4.5)], [(6.4, 6.6), (5.4, 5.8)], (0, 0, 1), 14, disp=lambda u, th: 1 + 0.05 * np.cos(th * 5))
        ball(p, GIUNTO, (20, s * 12, -6), 5.4, seg=14, ring=9)
    ball(p, GIUNTO, (-26, 0, 2), (7, 7, 6), seg=14, ring=9)
    b = p.bvh()
    if not civile and not operaio:
        spine(p, b, [V(x, s * y, 0) for s in S for x, y in ((12, 9), (0, 13), (-12, 11), (-18, 5), (4, 4))], (0, 0, -1), 5.0, 0.8)
        # le piastre da guerra sulla groppa
        for s in S:
            shell(p, CHIT_S, (0, 0, 1), (29.5, 23, 16.5), (s * 42, s * 128), (14, 52), 1.6, trim=ARTIGLIO, trim_r=0.5, nu=14, nv=8)
    if operaio:
        for s in S:
            shell(p, GILET, (0, 0, 1), (29, 22.6, 15.8), (s * 22, s * 158), (12, 72), 0.9, trim=STRISCIA, trim_r=0.7, nu=20, nv=9)
        box(p, CUOIO, (-9, 0, 19), (18, 20, 9), bev=0.2); box(p, ACCIAIO, (-9, 0, 24.4), (4, 9, 2), bev=0.3)
        for k in range(3):
            cyl(p, ACCIAIO, (-14 + k * 5, -11.5, 17), (-12 + k * 5, -12.5, 30), 1.0, 0.8, 8)
    if civile:
        # la coperta a strisce legata sulla schiena, coi fagotti
        for s in S:
            shell(p, STOFFA, (0, 0, 1), (28.8, 22.4, 15.6), (s * 2, s * 178), (28, 88), 0.8, trim=CUOIO, trim_r=0.5, nu=22, nv=8)
    return p


def v_testa(operaio=False, civile=False):
    """La testa: otto occhi accesi, cheliceri e zanne. Origine al collo (22, 0, 2 dal corpo)."""
    p = Pezzo()

    def dsp(u):
        return 1.0 + 0.05 * math.cos(u[1] * 12) * max(0, u[2]) - 0.05 * math.exp(-(u[1] * 9) ** 2) * max(0, u[2])
    if not civile and not operaio:
        for side in S:
            for j in range(3):
                base = V(12-5*j,side*10,8)
                tip = V(4-6*j,side*(15+1.5*j),17-2*j)
                tube(p, CHITINA, [base,base+V(0,side*4,4),tip],3.1,0.25,10,9,ridges=3)
                tube(p, SPINA, [tip,tip+V(-4,side,2)],0.72,0.04,7)
                ball(p, OCCHIO_V, base+V(0,side*3,1), (1.3,0.65,0.65),seg=8,ring=5)
    ball(p, CHITINA, (9, 0, 2), (15.5, 14.5, 12.0), None, 36, 20, dsp, 2.2)
    ball(p, GIUNTO, (0, 0, 0), (7, 8, 7), seg=14, ring=9)
    for s in S:
        shell(p, CHIT_S, (9, 0, 2), (16.2, 15.2, 12.8), (s * 34, s * 150), (-6, 36), 1.3, trim=ARTIGLIO, trim_r=0.4, nu=14, nv=7)
    occhi = [(0.30, 0.26, 3.5), (0.92, 0.22, 2.9), (0.36, 0.66, 1.9), (0.86, 0.62, 1.7)]
    for az, el, r in occhi:
        for s in S:
            d = V(math.cos(el) * math.cos(az), s * math.cos(el) * math.sin(az), math.sin(el))
            c = V(9, 0, 2) + d * V(15.4, 14.4, 12.2)
            N = unit(d)
            R = np.stack([N, unit(np.cross(V(0, 0, 1), N)), np.cross(N, unit(np.cross(V(0, 0, 1), N)))], 1)
            cyl(p, GIUNTO, c - N * 1.6, c + N * 0.5, r * 1.28, r * 1.16, 18)
            ball(p, OCCHIO_V, c + N * 0.2, r, R, 16, 10)
    for s in S:
        # i cheliceri, le zanne, i palpi
        muscle(p, CHIT_S, (19, s * 3.8, -3), (23, s * 4.4, -14), 4.4, 4.0, (1, 0, 0), 5, 0.06, bend=(3.0, 0, 0), ends=0.6)
        tube(p, ARTIGLIO, [V(23.5, s * 4.4, -13), V(25.5, s * 4.0, -19), V(22.5, s * 2.0, -24)], 2.0, 0.2, 9, 10)
        tube(p, CHIT_S, [V(15, s * 9, -5), V(24, s * 11, -8), V(28, s * 9, -15)], 2.4, 1.3, 9, 10, ridges=3, depth=0.2)
        tube(p, ARTIGLIO, [V(28, s * 9, -15), V(29, s * 8, -18)], 1.2, 0.2, 7, 4)
    b = p.bvh()
    if operaio:
        shell(p, GIALLO, (6, 0, 5), (16, 15.6, 13.5), (-180, 180), (34, 88), 1.0, nu=28, nv=8)
        loft(p, GIALLO, [V(6, 0, 12.4), V(6, 0, 13.6)], [(17.5, 16.4), (16.6, 15.6)], seg=30)
        cyl(p, FERRO, (17, 0, 17), (21, 0, 16), 2.8, 3.2, 14); ball(p, STRISCIA, (21.3, 0, 15.9), (0.8, 2.5, 2.5), seg=12, ring=6)
    elif civile:
        # il fazzoletto annodato
        shell(p, STOFFA, (6, 0, 4), (15.8, 15.6, 12.6), (-180, 180), (38, 88), 0.8, nu=24, nv=7)
    else:
        spine(p, b, [V(6, s * 4, 0) for s in S] + [V(0, s * 7, 0) for s in S], (0, 0, -1), 4.5, 0.7)
    return p


def v_addome(civile=False):
    """L'addome: una sfera lucida a spicchi, con le cuciture scure e gli aculei. Origine all'attacco (-28, 0, 2 dal corpo)."""
    p = Pezzo()
    R = rot(16)

    def dsp(u):
        a = math.atan2(u[1], u[2])
        g = 0.0
        for k in range(5):
            g = max(g, math.exp(-((u[0] - (0.72 - k * 0.36)) * 13) ** 2))
        g = max(g, math.exp(-(u[1] * 11) ** 2) * (1 if u[2] > 0 else 0))
        g = max(g, math.exp(-((abs(u[1]) - 0.62) * 11) ** 2) * 0.7)
        return 1.0 - 0.045 * g
    ball(p, CHITINA, (-27, 0, 11), (33, 28, 27), R, 60, 36, dsp, 2.08)
    if not civile:
        for side in S:
            for j in range(5):
                x = 18-j*9
                h = math.sqrt(1-(x/33)**2)
                root=V(-27,0,11)+R@V(x,side*25.8*h,10*h)
                ball(p,CHIT_S,root,(4.5,2.4,3.8),R,12,7)
                ball(p,OCCHIO_V,root+V(0,side*1.9,0),(2.3,0.7,1.2),R,10,6)
    cyl(p, GIUNTO, (2, 0, 0), (-6, 0, 3), 6, 8, 16)
    ball(p, GIUNTO, (-57, 0, 1), (6, 6, 5), seg=14, ring=9)
    for s in S:
        tube(p, ARTIGLIO, [V(-59, s * 2.5, 0), V(-66, s * 3.5, -3)], 1.6, 0.4, 8, 5)
    b = p.bvh()
    if civile:
        # i bozzoli (la roba di casa) legati sull'addome
        for k, (x, y, z, r) in enumerate([(-24, 9, 37, 9.5), (-36, -7, 36, 10.5), (-19, -10, 37, 8)]):
            ball(p, BOZZOLO, (x, y, z), (r * 1.25, r, r * 0.95), rot(10, k * 50), 20, 12, lambda u: 1 + 0.03 * math.sin(u[0] * 26))
        for s in S:
            tube(p, CUOIO, [V(-12, s * 20, 24), V(-20, s * 14, 42), V(-28, 0, 49), V(-34, -s * 16, 40), V(-36, -s * 24, 24)], 0.9, seg=6, n=22)
    else:
        spine(p, b, [V(-27 + 20 * math.cos(a), 15 * math.sin(a), 0) for a in np.linspace(0, 2 * PI, 9)[:-1]] + [V(-27, 0, 0), V(-40, 6, 0), V(-40, -6, 0)], (0, 0, -1), 6.5, 0.8)
    return p


def v_femore():
    """Dall'anca (0,0,0) in fuori e in su fino al ginocchio (X = in fuori): (46, 0, 34)."""
    p = Pezzo()
    K = V(46, 0, 34)
    tube(p, GIUNTO, [V(0, 0, 0), V(6, 0, 3)], 4.8, 4.2, 12, 5, ridges=2, depth=0.15)
    loft(p, CHITINA, spline([V(4, 0, 1.5), V(16, 0, 14), V(32, 0, 26), K * 0.97], 16), np.array([(4.4, 4.6), (5.2, 5.4), (5.7, 5.8), (5.9, 6.0), (5.8, 6.0), (5.6, 5.8), (5.4, 5.6), (5.1, 5.4), (4.9, 5.1), (4.7, 4.9), (4.5, 4.7), (4.5, 4.7), (4.7, 4.9), (5.1, 5.3), (5.0, 5.1), (3.9, 4.0)]), (0, 0, 1), 16, 2.2, disp=lambda u, th: 1 - 0.07 * np.exp(-((th - PI / 2) * 5) ** 2) - 0.07 * np.exp(-((th - 1.5 * PI) * 5) ** 2))
    ball(p, GIUNTO, K, (4.6, 4.6, 4.6), seg=14, ring=9)
    b = p.bvh()
    spine(p, b, [V(14, 1.5, 0), V(22, -1.5, 0), V(30, 1.5, 0), V(37, -1, 0)], (0.3, 0, -1), 4.2, 0.55)
    return p


def v_tibia():
    """Dal ginocchio (0,0,0) giu' fino a terra: (30, 0, -112), con l'artiglio."""
    p = Pezzo()
    ball(p, CHIT_S, (0.5, 0, 1), (5.6, 5.4, 5.4), seg=16, ring=10)
    A, B, C, D = V(1, 0, -1), V(17, 0, -42), V(27, 0, -84), V(30, 0, -112)
    loft(p, CHITINA, spline([A, (A + B) / 2 + V(1.5, 0, 0), B], 12), [(4.2, 4.4), (4.8, 5.0), (4.9, 5.1), (4.7, 4.9), (4.5, 4.7), (4.3, 4.4), (4.1, 4.2), (3.9, 4.0), (3.8, 3.9), (4.0, 4.1), (4.2, 4.3), (3.3, 3.4)], (1, 0, 0), 14, 2.2, disp=lambda u, th: 1 - 0.06 * np.exp(-((th - PI / 2) * 5) ** 2) - 0.06 * np.exp(-((th - 1.5 * PI) * 5) ** 2))
    tube(p, GIUNTO, [B - V(0.6, 0, -1.6), B + V(0.8, 0, -3)], 3.5, 3.2, 12, 5, ridges=2, depth=0.18)
    loft(p, CHIT_S, spline([B + V(0.6, 0, -2), (B + C) / 2 + V(0.8, 0, 0), C], 11), np.linspace(3.5, 2.5, 11) * (1 + 0.06 * np.cos(np.linspace(0, 12, 11))), (1, 0, 0), 12)
    tube(p, ARTIGLIO, [C + V(0, 0, 1.5), C + V(3.6, 0, -11), C + V(4.2, 0, -20), D], 2.5, 0.3, 10, 12)
    b = p.bvh()
    spine(p, b, [V(0, 0, -14), V(0, 1, -24), V(0, -1, -34), V(0, 0.6, -52), V(0, -0.6, -64)], (-1, 0, 0), 4.6, 0.5)
    spine(p, b, [V(0, 0, -20), V(0, 1, -45), V(0, 0, -58)], (1, 0, 0), 3.6, 0.45)
    return p


def v_braccio():
    """Il braccio davanti (dalla spalla in giu', -Z, lungo 30) come quello umano ma di chitina."""
    p = Pezzo()
    ball(p, GIUNTO, (0, 0, 0), 5.0, seg=14, ring=9)
    loft(p, CHITINA, spline([V(0, 0, 1), V(0.6, 0, -14), V(0, 0, -28)], 13), [(4.0, 4.2), (5.4, 5.4), (5.9, 5.8), (6.0, 5.9), (5.8, 5.7), (5.5, 5.4), (5.1, 5.1), (4.8, 4.8), (4.6, 4.6), (4.6, 4.6), (4.9, 4.8), (5.0, 5.0), (3.8, 3.8)], (1, 0, 0), 16, 2.2, disp=lambda u, th: 1 - 0.07 * np.exp(-((th - PI) * 4) ** 2))
    ball(p, GIUNTO, (0, 0, -30), 4.2, seg=14, ring=9)
    b = p.bvh()
    spine(p, b, [V(0, 0, -9), V(0, 1, -16), V(0, -1, -23)], (1, 0, 0), 4.2, 0.55)
    return p


def v_avambraccio():
    p = Pezzo()
    ball(p, CHIT_S, (0, 0, 0), 4.8, seg=14, ring=9)
    loft(p, CHITINA, spline([V(0, 0, 0), V(-0.8, 0, -12), V(0, 0, -25)], 12), [(4.0, 4.2), (5.4, 5.4), (6.0, 6.0), (6.2, 6.0), (5.9, 5.7), (5.4, 5.3), (4.9, 4.9), (4.4, 4.5), (4.0, 4.1), (3.8, 4.0), (3.9, 4.1), (3.2, 3.4)], (1, 0, 0), 16, 2.2, disp=lambda u, th: 1 - 0.06 * np.exp(-((th - PI / 2) * 4) ** 2) - 0.06 * np.exp(-((th - 1.5 * PI) * 4) ** 2))
    tube(p, GIUNTO, [V(0, 0, -23.5), V(0, 0, -27)], 3.6, 3.4, 12, 5, ridges=2, depth=0.15)
    # la mano: quattro dita di chitina con gli artigli
    ball(p, CHITINA, (0, 0, -30), (3.4, 4.2, 4.4), seg=14, ring=9)
    for k in range(4):
        y = -3.0 + k * 2.0
        tube(p, CHIT_S, [V(0.8, y, -33), V(4.0, y * 1.1, -34.5), V(6.2, y, -32)], 1.25, 1.0, 7, 8, ridges=2, depth=0.2)
        tube(p, ARTIGLIO, [V(6.2, y, -32), V(6.0, y, -29.6), V(4.2, y * 0.9, -27.8)], 1.0, 0.15, 7, 6)
    tube(p, CHIT_S, [V(1.0, 0, -27), V(4.6, 0.8, -26.6), V(6.4, 0.2, -28.4)], 1.4, 0.9, 7, 8, ridges=2, depth=0.2)
    b = p.bvh()
    spine(p, b, [V(0, 0, -6), V(0, 1, -12), V(0, -1, -18)], (1, 0, 0), 5.0, 0.6)
    return p


# ----------------------------------------------------------------------
# LA GENTE: predoni, sopravvissuti, civili e costruttori umani
# ----------------------------------------------------------------------
def pieghe(n1=7, n2=11, d=0.05):
    return lambda u, th: 1.0 + d * (np.sin(th * n1 + u * 4.0) * 0.6 + np.sin(th * n2 - u * 7.0) * 0.4) * (0.35 + 0.65 * u)


def p_busto(civile=False, operaio=False, zainone=False):
    """Giacca consunta aperta, cintura, tasche. civile: senza cartucce; operaio: gilet a strisce e cintura degli attrezzi."""
    p = Pezzo()
    t = [(-8, 9, 13), (0, 10.4, 15), (8, 10, 14.4), (18, 9.6, 14), (30, 10.8, 16.4), (42, 11.4, 18.6), (51, 9.2, 16), (57, 6.6, 9), (62, 5.4, 6)]
    zz = np.linspace(0, len(t) - 1, 36)
    W = lambda k, e=0.0: np.interp(zz, range(len(t)), [a[k] + e for a in t])
    loft(p, PANTA, [V(0, 0, -10), V(0, 0, 0), V(0, 0, 9)], [(8.6, 12.6), (10.4, 15), (10.2, 14.6)], seg=28)
    loft(p, STOFFA_S, np.stack([0 * zz, 0 * zz, W(0)], 1)[8:], np.stack([W(1), W(2)], 1)[8:], seg=30, disp=lambda u, th: 1 + 0.022 * np.sin(u * 44 + np.sin(th * 3) * 1.4))
    for s in S:
        # i lembi della giacca, aperti davanti
        shell(p, STOFFA, (0, 0, 24), (12.6, 18.2, 37), (s * 17, s * 180), (-44, 58), 1.3, trim=CUOIO_S, trim_r=0.4, nu=18, nv=20, shade=lambda u, w: 1 + 0.16 * math.sin(w * 22 + u * 7) * math.sin(u * 11 + 1))
        muscle(p, STOFFA, (1, s * 6, 57), (0, s * 21, 51), 6.5, 5.6, (1, 0, 0), 0, bend=(0, 0, 1.5), ends=0.5)
        shell(p, STOFFA, (0.5, 0, 55), (10.4, 11.5, 8.6), (s * 20, s * 178), (6, 46), 1.0, nu=14, nv=5)
        for z in (17, 33):
            box(p, STOFFA, (12.2, s * 9.5, z), (2.4, 7.4, 8), rot(0, s * 22), 0.25)
            box(p, CUOIO_S, (13.4, s * 9.9, z + 3), (1.2, 7.8, 2.2), rot(0, s * 22), 0.3)
        box(p, CUOIO, (3, s * 15.4, 4), (9, 5, 9), bev=0.25)
        tube(p, CUOIO, [V(12.8, s * 8, 14), V(13.0, s * 8, 36), V(7, s * 9.5, 54), V(-6, s * 9, 56), V(-12, s * 8, 40)], 1.1, seg=6, n=20)
    loft(p, CUOIO, [V(0, 0, 5), V(0, 0, 9.5)], [(12, 16.4), (11.8, 16.2)], seg=30)
    box(p, ACCIAIO, (12.3, 0, 7.2), (1.6, 6, 5.4), bev=0.3)
    if not civile and not operaio:
        # la bandoliera e le piastre di recupero
        Q = spline([V(9, -14, 52), V(14.4, -4, 38), V(13.4, 7, 22), V(8, 15, 10)], 12)
        tube(p, CUOIO, Q, 1.6, seg=6, n=22)
        for q in Q[1:-1]:
            cyl(p, ORO_S, q + V(1.0, -0.6, -2.4), q + V(1.0, 0.6, 2.8), 1.0, 0.8, 8)
        shell(p, Mat((0.17, 0.10, 0.065), 0.55, 0.6, edge=(0.4, 0.3, 0.2), var=0.6), (0, -19, 47), (12, 12.5, 13), (-175, -5), (4, 72), 1.4, trim=FERRO, trim_r=0.5, nu=14, nv=8)
        box(p, CUOIO_S, (-14, 0, 34), (8, 22, 24), bev=0.2); cyl(p, STOFFA_S, (-15, -14, 50), (-15, 14, 50), 5, 5, 14)
    if operaio:
        for s in S:
            shell(p, GILET, (0, 0, 26), (14.0, 19.4, 34), (s * 9, s * 179), (-34, 54), 0.9, trim=CUOIO_S, trim_r=0.35, nu=18, nv=14)
            for z in (14, 30):
                shell(p, STRISCIA, (0, 0, 26), (14.7, 20.1, 34.5), (s * 10, s * 178), ((z - 26) * 1.75 - 3, (z - 26) * 1.75 + 3), 0.6, nu=18, nv=3)
            cyl(p, CUOIO_S, (2, s * 17.5, 4), (2, s * 18.5, -7), 3.4, 3.0, 12)
            cyl(p, ACCIAIO, (1, s * 18.5, -2), (2, s * 18.2, 11), 0.9, 0.9, 8)
        cyl(p, GIALLO, (-16, -6, 18), (-16, -6, 46), 5.0, 5.0, 18); cyl(p, GIALLO, (-16, 6, 18), (-16, 6, 46), 5.0, 5.0, 18)
        for s in S: cyl(p, ACCIAIO, (-16, s * 6, 45), (-16, s * 6, 50), 2, 1.6, 10)
    if civile:
        if zainone:
            box(p, CUOIO, (-21, 0, 34), (17, 30, 42), bev=0.18); cyl(p, STOFFA, (-21, -19, 60), (-21, 19, 60), 7.5, 7.5, 18)
            cyl(p, ACCIAIO, (-28, 14, 20), (-28, 14, 30), 6.5, 7, 16); box(p, CUOIO_S, (-30.5, -4, 28), (4, 16, 18), bev=0.2)
            cyl(p, FERRO, (-27, -18, 40), (-27, -18, 43), 4, 4, 12); cyl(p, LUCE_O, (-27, -18, 32), (-27, -18, 40), 3.0, 3.0, 12); cyl(p, FERRO, (-27, -18, 30), (-27, -18, 32), 4, 4, 12)
        else:
            box(p, CUOIO, (-2, 20, 2), (15, 7, 14), bev=0.2); box(p, CUOIO_S, (-2, 23.8, 5), (15.4, 1.4, 8), bev=0.3)
            tube(p, CUOIO, [V(-2, 19, 9), V(11, 8, 28), V(8, -12, 52), V(-8, -10, 50), V(-12, 8, 26), V(-4, 19, 9)], 1.0, seg=6, n=26)
    return p


def viso(p, barba=False):
    """Una faccia semplice: cranio, mascella, naso, occhi infossati, orecchie."""
    ball(p, PELLE, (0, 0, 23), (9.8, 8.0, 11.2), seg=28, ring=18)
    ball(p, PELLE, (3.0, 0, 15.0), (7.2, 6.4, 6.2), seg=22, ring=12)
    ball(p, PELLE, (8.6, 0, 11.6), (2.6, 3.0, 2.2), seg=12, ring=8)
    loft(p, PELLE, spline([V(8.8, 0, 25), V(10.8, 0, 20.8), V(9.4, 0, 18.6)], 8), [(0.9, 0.9), (1.1, 1.0), (1.3, 1.2), (1.6, 1.5), (1.9, 1.8), (1.9, 2.0), (1.5, 1.8), (0.8, 1.0)], (1, 0, 0), 10)
    for s in S:
        ball(p, Mat((0.14, 0.075, 0.055), 0.7, 0), (8.0, s * 3.6, 23.4), (1.6, 2.3, 1.6), seg=12, ring=8)
        ball(p, Mat((0.55, 0.52, 0.46), 0.2, 0), (8.2, s * 3.5, 23.3), (1.6, 1.7, 1.1), seg=12, ring=8)
        ball(p, PUPILLA, (9.6, s * 3.4, 23.3), (0.4, 0.75, 0.75), seg=8, ring=6)
        muscle(p, CAPELLI, (9.4, s * 1.2, 26.0), (7.6, s * 5.6, 26.2), 0.9, 0.8, (1, 0, 0), 0, bend=(0.6, 0, 0.5), n=7, seg=8)
        ball(p, PELLE, (6.6, s * 4.8, 19.4), (2.8, 2.4, 2.4), seg=12, ring=8)
        ball(p, PELLE, (-0.5, s * 8.1, 21.5), (2.4, 1.1, 3.4), seg=10, ring=8)
    muscle(p, Mat((0.30, 0.12, 0.09), 0.5, 0), (9.6, -2.9, 15.2), (9.6, 2.9, 15.2), 0.8, 0.7, (1, 0, 0), 0, bend=(0.8, 0, 0), n=7, seg=8)
    if barba:
        shell(p, CAPELLI, (2.4, 0, 16), (8.8, 7.6, 8.6), (-86, 86), (-72, 6), 1.4, nu=18, nv=10, hi=lambda s: -24 * (1 - s * s) + 10, shade=lambda u, w: 0.8 + 0.3 * math.sin(u * 60))


def p_testa(tipo):
    """predone: maschera antigas e cappuccio; a: sciarpa e occhiali; b: berretto e barba; c: cappello largo; operaio: casco giallo."""
    p = Pezzo()
    collo(p, PELLE, None, 4.6)
    if tipo == "predone":
        ball(p, CUOIO_S, (0, 0, 22), (10.4, 8.6, 11.8), seg=24, ring=14)
        loft(p, GOMMA, spline([V(5, 0, 19), V(10, 0, 17), V(13, 0, 13)], 9), [(6.4 - 0.25 * k, 7.0 - 0.3 * k) for k in range(9)], (0, 0, 1), 18, 2.4)
        cyl(p, FERRO, (12, 0, 13), (17, 0, 10.6), 4.0, 3.7, 18); cyl(p, GOMMA, (16.8, 0, 10.7), (17.6, 0, 10.3), 2.8, 2.7, 14)
        for s in S:
            cyl(p, FERRO, (8.2, s * 4.4, 23), (12.2, s * 5.2, 23), 3.8, 3.5, 18); ball(p, VETRO, (12.0, s * 5.2, 23), (1.1, 2.8, 2.8), seg=14, ring=8)
        for s in S:
            shell(p, STOFFA, (-1.5, 0, 22), (12.6, 11.4, 14.6), (s * 34, s * 180), (-50, 88), 1.1, trim=CUOIO_S, trim_r=0.5, nu=16, nv=16, shade=lambda u, w: 1 + 0.15 * math.sin(u * 12 + w * 9))
        shell(p, STOFFA, (-1.5, 0, 22), (12.6, 11.4, 14.6), (-36, 36), (46, 88), 1.1, nu=10, nv=6)
        loft(p, STOFFA, [V(-1, 0, 2), V(-1, 0, 8)], [(11.5, 12), (9, 9)], seg=24, disp=pieghe(5, 9, 0.05))
        return p
    viso(p, tipo == "b")
    if tipo == "a":
        # la sciarpa sul viso e gli occhiali da polvere
        loft(p, STOFFA, spline([V(-0.5, 0, 1), V(0.5, 0, 8), V(1.5, 0, 14), V(1.8, 0, 18.6)], 12), [(11.5, 11.5), (12, 11.6), (11.8, 11), (11.2, 10.2), (10.9, 9.7), (10.7, 9.3), (10.5, 9.1), (10.4, 9.0), (10.4, 8.9), (10.3, 8.9), (10.1, 8.8), (9.6, 8.5)], seg=28, disp=lambda u, th: 1 + 0.035 * np.sin(u * 30 + np.sin(th * 2) * 2))
        for s in S:
            cyl(p, CUOIO, (7.6, s * 4.1, 23.6), (11.0, s * 4.8, 23.6), 3.5, 3.2, 16); ball(p, VETRO, (10.9, s * 4.8, 23.6), (1.0, 2.6, 2.6), seg=12, ring=8)
        loft(p, CUOIO_S, [V(0, 0, 22.4), V(0, 0, 25)], [(10.4, 8.7), (10.4, 8.7)], seg=26)
        for s in S:
            shell(p, STOFFA_S, (-1.2, 0, 22.5), (12.0, 10.4, 14), (s * 40, s * 180), (-46, 88), 1.0, nu=16, nv=14, shade=lambda u, w: 1 + 0.15 * math.sin(u * 12 + w * 9))
        shell(p, STOFFA_S, (-1.2, 0, 22.5), (12.0, 10.4, 14), (-42, 42), (40, 88), 1.0, nu=10, nv=6)
    elif tipo == "b":
        shell(p, STOFFA, (-0.6, 0, 24), (10.9, 9.2, 13.2), (-180, 180), (18, 88), 1.0, nu=30, nv=9, shade=lambda u, w: 0.85 + 0.2 * math.sin(u * 190))
        loft(p, STOFFA_S, [V(-0.4, 0, 26.2), V(-0.4, 0, 29.6)], [(11.6, 9.9), (11.4, 9.7)], seg=30)
        shell(p, CAPELLI, (-0.8, 0, 22), (10.6, 8.8, 11.8), (70, 290), (-30, 18), 0.8, nu=20, nv=7, shade=lambda u, w: 0.8 + 0.3 * math.sin(u * 90))
        loft(p, STOFFA, [V(-1, 0, 2), V(-0.4, 0, 8.4)], [(10.5, 10.8), (8, 7.8)], seg=24, disp=pieghe(5, 9, 0.05))
    elif tipo == "c":
        loft(p, CUOIO, [V(0, 0, 28.6), V(0, 0, 30.0)], [(18.5, 16.5), (18.0, 16.0)], seg=34, disp=lambda u, th: 1 + 0.03 * np.sin(th * 3))
        loft(p, CUOIO, [V(0, 0, 29), V(0, 0, 33), V(0, 0, 38), V(0, 0, 40)], [(11, 9.4), (10.8, 9.2), (9.8, 8.0), (7.4, 6.0)], seg=26)
        loft(p, CUOIO_S, [V(0, 0, 30), V(0, 0, 32.4)], [(11.4, 9.8), (11.3, 9.7)], seg=26)
        shell(p, CAPELLI, (-0.8, 0, 21), (10.8, 9.0, 12.4), (66, 294), (-62, 30), 1.0, nu=22, nv=11, shade=lambda u, w: 0.8 + 0.3 * math.sin(u * 90))
        loft(p, STOFFA, [V(-0.5, 0, 1), V(0, 0, 6), V(1, 0, 11)], [(11.5, 11.6), (10.8, 10.4), (8.6, 8.0)], seg=26, disp=pieghe(5, 9, 0.05))
    elif tipo == "operaio":
        shell(p, GIALLO, (0, 0, 24), (12.2, 10.4, 13.2), (-180, 180), (18, 88), 1.0, nu=32, nv=10)
        loft(p, GIALLO, [V(1.2, 0, 27.4), V(1.2, 0, 28.6)], [(15.2, 12.0), (14.4, 11.4)], seg=30)
        tube(p, GIALLO, [V(11, 0, 31), V(2, 0, 38.2), V(-9, 0, 34)], 1.1, seg=7, n=14)
        for s in S:
            cyl(p, FERRO, (-0.5, s * 8.6, 21.5), (-0.5, s * 12.0, 21.5), 3.6, 3.2, 16)
            cyl(p, CUOIO, (7.6, s * 4.1, 23.4), (10.8, s * 4.6, 23.4), 3.3, 3.0, 14); ball(p, VETRO, (10.7, s * 4.6, 23.4), (0.9, 2.5, 2.5), seg=12, ring=7)
        shell(p, CAPELLI, (-0.8, 0, 22), (10.6, 8.8, 11.8), (70, 290), (-34, 18), 0.8, nu=20, nv=7)
        loft(p, GILET, [V(-1, 0, 2), V(-0.4, 0, 8.4)], [(10.2, 10.6), (7.8, 7.6)], seg=24, disp=pieghe(5, 9, 0.05))
    return p


def p_braccio(m=STOFFA):
    p = Pezzo()
    loft(p, m, spline([V(0, 0, 6), V(0.4, 0, -6), V(0, 0, -18), V(0, 0, -31)], 18), np.stack([np.interp(np.linspace(0, 1, 18), [0, .12, .35, .7, 1], a) for a in ([3.4, 6.6, 6.8, 5.8, 5.4], [3.4, 6.2, 6.4, 5.6, 5.2])], 1), seg=22, disp=lambda u, th: 1 + 0.045 * np.sin(u * 30 + np.sin(th * 2 + 1) * 2.2))
    return p


def p_avambraccio(m=STOFFA, mano=PELLE, guanto=None, polso=CUOIO_S):
    p = Pezzo()
    loft(p, m, spline([V(0, 0, 3), V(0, 0, -10), V(0, 0, -26)], 16), np.stack([np.interp(np.linspace(0, 1, 16), [0, .15, .5, .85, 1], a) for a in ([4.2, 5.8, 5.6, 4.6, 5.0], [4.0, 5.6, 5.4, 4.6, 5.0])], 1), seg=22, disp=lambda u, th: 1 + 0.045 * np.sin(u * 26 + np.sin(th * 2) * 2.2))
    if polso:
        loft(p, polso, [V(0, 0, -23), V(0, 0, -26.6)], [(5.2, 5.2), (4.8, 4.9)], seg=20)
    pugno(p, mano, (0, 0, -31), guanto or mano, 0.94)
    return p


def p_coscia(m=PANTA):
    p = Pezzo()
    loft(p, m, spline([V(0, 0, 6), V(0.6, 0, -10), V(0.4, 0, -28), V(0, 0, -45)], 20), np.stack([np.interp(np.linspace(0, 1, 20), [0, .15, .4, .8, 1], a) for a in ([6, 8.8, 8.6, 6.8, 6.4], [6, 8.4, 8.0, 6.6, 6.4])], 1), seg=24, disp=lambda u, th: 1 + 0.035 * np.sin(u * 34 + np.sin(th * 2) * 2.4))
    for s in S:
        box(p, m, (0, s * 8.2, -22), (9, 2.4, 11), bev=0.3)
    return p


def p_stinco(m=PANTA, st=CUOIO_S, gin=CUOIO):
    p = Pezzo()
    loft(p, m, spline([V(0, 0, 3), V(-0.8, 0, -12), V(-0.6, 0, -33)], 17), np.stack([np.interp(np.linspace(0, 1, 17), [0, .12, .4, .85, 1], a) for a in ([5.2, 6.8, 6.8, 5.6, 6.6], [5.2, 6.4, 6.4, 5.4, 6.2])], 1), seg=24, disp=lambda u, th: 1 + 0.045 * np.sin(u * 26 + np.sin(th * 2) * 2.4))
    if gin:
        shell(p, gin, (0.4, 0, -1.5), (7.8, 7.4, 8.6), (-60, 60), (-50, 50), 1.2, trim=CUOIO_S, trim_r=0.4, nu=12, nv=9, lo=lambda s: 14 * s * s, hi=lambda s: -14 * s * s)
    stivale(p, st)
    loft(p, CUOIO, [V(-1, 0, -31), V(-1, 0, -34)], [(7.0, 6.2), (6.9, 6.1)], seg=20)
    return p


def gonna(p, m, orlo, z0=6, z1=-74, r0=(12, 16), r1=(21, 25), n=22, cut=0.0):
    """La tonaca: a pieghe, fin sotto il ginocchio, aperta in fondo (l'orlo e' girato verso dentro)."""
    zz = np.linspace(z0, z1, n)
    path = [V(0, 0, z) for z in zz] + [V(0, 0, z1 + 0.8), V(0, 0, z1 + 14)]
    rr = [(r0[0] + (r1[0] - r0[0]) * k ** 0.8, r0[1] + (r1[1] - r0[1]) * k ** 0.8) for k in np.linspace(0, 1, n)]
    rr += [(r1[0] - 1.6, r1[1] - 1.6), (r1[0] - 5, r1[1] - 5)]
    loft(p, m, np.array(path), rr, seg=56, disp=lambda u, th: 1 + (0.02 + 0.07 * min(1, u * 1.1)) * np.sin(th * 13 + np.sin(u * 3) * 1.2))
    if orlo:
        th = np.linspace(0, 2 * PI, 90, endpoint=False)
        k = 1 + 0.085 * np.sin(th * 13 + math.sin(0.92 * 3) * 1.2)
        ring_tube(p, orlo, np.stack([np.cos(th) * (r1[0] + 0.2) * k, np.sin(th) * (r1[1] + 0.2) * k, 0 * th + z1 + 1.2], 1), 1.0)


def c_busto(civ, operaio=False):
    """civ 'r': tonaca rosso scura con la mantellina nera e l'occhio al collo. 'o': tunica bianca coi bordi d'oro.
    operaio: grembiule di cuoio, cintura degli attrezzi, bombole, strisce."""
    p = Pezzo()
    red = civ == "r"
    m, m2, tr = (TONACA_R, TONACA_N, FERRO) if red else (TONACA_O, MARMO, ORO)
    t = [(0, 11, 15), (10, 10.4, 14.4), (22, 10.4, 14.6), (34, 11.4, 17), (45, 11.4, 18.6), (53, 8.8, 14.5), (59, 6.6, 8), (63, 5.6, 6)]
    zz = np.linspace(0, len(t) - 1, 30)
    loft(p, m, np.stack([0 * zz, 0 * zz, np.interp(zz, range(len(t)), [a[0] for a in t])], 1), np.stack([np.interp(zz, range(len(t)), [a[k] for a in t]) for k in (1, 2)], 1), seg=34, disp=lambda u, th: 1 + 0.02 * np.sin(th * 9 + u * 5) + 0.012 * np.sin(u * 40 + np.sin(th * 2) * 2))
    if operaio:
        gonna(p, m, tr, 6, -38, (12, 16), (16, 20), 16)
        # grembiule
        shell(p, CUOIO if red else MARMO, (0, 0, 4), (15.2, 19.5, 44), (-48, 48), (-66, 52), 1.1, trim=tr, trim_r=0.55, nu=16, nv=22, hi=lambda s: -10 * s * s)
        for s in S:
            for z in (12, 34):
                shell(p, STRISCIA if red else LUCE_O, (0, 0, 20), (14.0, 19.8, 40), (s * 52, s * 178), (z - 22, z - 18), 0.6, nu=14, nv=3)
            cyl(p, CUOIO_S, (3, s * 17, 4), (3, s * 18, -8), 3.4, 3.0, 12); cyl(p, ACCIAIO, (2, s * 18, -3), (3, s * 17.6, 11), 0.9, 0.9, 8)
            cyl(p, ROSSO if red else ORO, (-15.5, s * 6, 18), (-15.5, s * 6, 47), 5.0, 5.0, 18); cyl(p, FERRO, (-15.5, s * 6, 46), (-15.5, s * 6, 51), 2.2, 1.6, 10)
            tube(p, GOMMA, [V(-15.5, s * 6, 51), V(-12, s * 14, 58), V(2, s * 14, 57), V(9, s * 7, 50)], 1.0, seg=7, n=16, ridges=14, depth=0.25)
    else:
        gonna(p, m, tr)
        # la stola davanti
        shell(p, m2, (0, 0, -8), (17.6, 22, 68), (-17, 17), (-62, 58), 0.8, trim=tr, trim_r=0.5, nu=8, nv=26)
    # la mantellina
    for s in S:
        shell(p, m2 if red else m, (0, 0, 40), (14.6, 24, 20), (s * 10, s * 180), (-26, 58), 1.1, trim=tr, trim_r=0.6, nu=20, nv=10, lo=lambda q: 6 * math.sin(q * 9), shade=lambda u, w: 1 + 0.14 * math.sin(u * 26) * (1 - w))
    loft(p, CUOIO if red else ORO, [V(0, 0, 5), V(0, 0, 9)], [(12.6, 16.6), (12.2, 16.2)], seg=32)
    if red:
        cyl(p, FERRO, (13, 0, 41), (15.6, 0, 41), 4.4, 4.0, 20); occhio(p, (15.2, 0, 41), (1, 0, 0), (0, 0, 1), 3.0)
        for s in S: tube(p, FERRO, [V(14.5, s * 2.5, 44), V(10.5, s * 7, 54), V(0, s * 8.6, 59)], 0.6, seg=6, n=12, ridges=14, depth=0.4)
        for k in range(2): tube(p, GOMMA, [V(-10, -6 + k * 12, 52), V(-14, -5 + k * 10, 62), V(-9, -3 + k * 6, 70)], 1.3, 1.0, 7, 12, ridges=10, depth=0.25)
    else:
        for k in range(8):
            a = k / 8 * 2 * PI; d = V(0, math.cos(a), math.sin(a))
            loft(p, ORO, [V(14.2, 0, 41) + d * 2.5, V(14.2, 0, 41) + d * 6.0], [(0.8, 1.1), (0.1, 0.1)], (1, 0, 0), 6)
        cyl(p, ORO, (12.8, 0, 41), (15.2, 0, 41), 3.4, 3.0, 18); ball(p, LUCE_O, (15.2, 0, 41), (0.9, 2.0, 2.0), seg=12, ring=7)
    return p


def c_testa(civ):
    """rossi: cappuccio nero-rosso e mezza maschera di ferro con un occhio acceso; oro: cappuccio bianco, maschera di marmo, aureola."""
    p = Pezzo()
    red = civ == "r"
    collo(p, GOMMA if red else PELLE, CARNE if red else None, 4.6)
    if red:
        viso(p)
        shell(p, FERRO, (0.4, 0, 21), (10.9, 8.9, 12.6), (3, 100), (-56, 44), 0.9, trim=ACCIAIO, trim_r=0.35, nu=14, nv=14, exp=2.15)
        cyl(p, FERRO, (8.2, 3.9, 23.4), (11.6, 4.6, 23.4), 3.0, 2.7, 16); ball(p, LUCE_R, (11.5, 4.6, 23.4), (0.9, 2.0, 2.0), seg=12, ring=7)
        for k in range(3): box(p, GOMMA, (10.6 - k * 0.3, 3.2, 14.6 - k * 1.6), (1.4, 4.4, 0.7), bev=0.3)
    else:
        ball(p, MECC, (0, 0, 21.5), (9.4, 7.8, 11), seg=22, ring=14)
        for s in S:
            shell(p, MARMO, (0, 0, 21.5), (11.0, 8.8, 13), (s * 2, s * 84), (-56, 0), 0.9, trim=ORO, trim_r=0.32, nu=12, nv=9, lo=lambda q: 12 * ((q * s + 1) / 2) ** 2)
            shell(p, MARMO, (0, 0, 21.5), (11.0, 8.8, 13), (s * 2, s * 84), (12, 56), 0.9, trim=ORO, trim_r=0.32, nu=12, nv=7)
            shell(p, LUCE_O, (0, 0, 21.5), (10.6, 8.5, 12.4), (s * 10, s * 46), (3, 9), 0.5, nu=8, nv=4)
        band_ring(p, LUCE_O, (-9, 0, 30), 15.5, 1.4, 0.9, R=rot(78), seg=56)
    m, tr = (TONACA_R, FERRO) if red else (TONACA_O, ORO)
    for s in S:
        shell(p, m, (-1.6, 0, 22), (13.4, 11.6, 15.6), (s * 38, s * 180), (-58, 88), 1.1, trim=tr, trim_r=0.5, nu=16, nv=17, shade=lambda u, w: 1 + 0.14 * math.sin(u * 13 + w * 8))
    shell(p, m, (-1.6, 0, 22), (13.4, 11.6, 15.6), (-40, 40), (44, 88), 1.1, nu=10, nv=6)
    loft(p, m, [V(-1, 0, 1), V(-1, 0, 8)], [(12.5, 14), (9.6, 10)], seg=28, disp=pieghe(5, 9, 0.05))
    return p


def c_braccio(civ):
    p = Pezzo()
    m, tr = (TONACA_R, FERRO) if civ == "r" else (TONACA_O, ORO)
    loft(p, m, spline([V(0, 0, 6), V(0.4, 0, -6), V(0, 0, -18), V(0, 0, -32)], 18), np.stack([np.interp(np.linspace(0, 1, 18), [0, .12, .35, .7, 1], a) for a in ([3.4, 6.8, 7.2, 7.4, 7.8], [3.4, 6.4, 6.8, 7.0, 7.4])], 1), seg=26, disp=lambda u, th: 1 + 0.05 * np.sin(th * 7 + u * 5))
    return p


def c_avambraccio(civ):
    p = Pezzo()
    red = civ == "r"
    m, tr = (TONACA_R, FERRO) if red else (TONACA_O, ORO)
    P = [V(0, 0, 3), V(0, 0, -6), V(0, 0, -15), V(0, 0, -23), V(0, 0, -22.4), V(0, 0, -14)]
    loft(p, m, P, [(5.2, 5.0), (7.6, 7.2), (8.6, 8.0), (9.8, 9.0), (8.6, 7.8), (6, 5.6)], seg=28, disp=lambda u, th: 1 + 0.05 * np.sin(th * 7 + 2))
    th = np.linspace(0, 2 * PI, 48, endpoint=False); k = 1 + 0.05 * np.sin(th * 7 + 2)
    ring_tube(p, tr, np.stack([np.cos(th) * 9.8 * k, np.sin(th) * 9.0 * k, 0 * th - 22.8], 1), 0.7)
    cyl(p, FERRO if red else MARMO, (0, 0, -12), (0, 0, -28), 3.2, 2.8, 14)
    pugno(p, FERRO if red else PELLE, (0, 0, -31), ROSSO if red else PELLE, 0.94)
    return p


# ----------------------------------------------------------------------
# LE ARMI E GLI ATTREZZI (origine all'impugnatura, la canna verso X)
# ----------------------------------------------------------------------
GRIP = V(0, 0, 0)
FORE = V(26, 0, 3)      # dove va l'altra mano


def arma(tipo, stile="n"):
    """stile n: nera di metallo; o: d'oro e avorio con le rune accese; v: nera con chitina e gas verde."""
    p = Pezzo()
    M = {"n": FERRO, "o": ORO_S, "v": FERRO}[stile]; K = {"n": NERO, "o": ORO, "v": NERO}[stile]
    G = {"n": LUCE_R, "o": LUCE_O, "v": OCCHIO_V}[stile]; W = {"n": NERO, "o": MARMO, "v": CHIT_S}[stile]
    z = 6.0
    def impugnatura(x=0.0):
        box(p, K, (x - 1.0, 0, -0.5), (4.2, 3.4, 11), rot(-14), 0.3)
        tube(p, M, [V(x + 2, 0, 2.5), V(x + 5, 0, -1.8), V(x + 8.5, 0, 2.5)], 0.5, seg=5, n=10)
    if tipo == "fucile":
        impugnatura()
        box(p, M, (5, 0, z), (24, 5, 8.5), bev=0.2); box(p, K, (4, 0, z + 4.6), (26, 3.2, 2.4), bev=0.3)
        box(p, W, (26, 0, z + 0.5), (21, 5.6, 7.2), bev=0.25)
        for s in S:
            for k in range(4): box(p, GOMMA, (19.5 + k * 4.4, s * 2.7, z + 1.4), (2.8, 0.7, 2.0), rot(0, 0, 0), 0.3)
            box(p, G, (3, s * 2.55, z + 1.6), (7, 0.4, 0.9), bev=0.3)
        for k in range(11): box(p, M, (-6 + k * 3.8, 0, z + 6.0), (2.0, 2.8, 0.9), bev=0.3)
        cyl(p, M, (34, 0, z + 1), (51, 0, z + 1), 1.5, 1.3, 12); cyl(p, K, (49, 0, z + 1), (56, 0, z + 1), 2.2, 2.0, 12)
        cyl(p, M, (33, 0, z - 2.4), (43, 0, z - 2.4), 1.9, 1.9, 12)
        loft(p, K, spline([V(9, 0, z - 3), V(10, 0, z - 10), V(13, 0, z - 17)], 8), [(3.4, 1.7)] * 8, (1, 0, 0), 12, 4)
        box(p, M, (-12, 0, z + 1), (13, 3.2, 4), bev=0.3); box(p, W, (-21, 0, z - 1.6), (9, 4.6, 10.5), rot(8), 0.25)
        cyl(p, K, (1, 0, z + 9), (13, 0, z + 9), 2.3, 2.6, 14); ball(p, G, (13.0, 0, z + 9), (0.5, 2.0, 2.0), seg=12, ring=6); box(p, M, (7, 0, z + 6.6), (5, 2.4, 3), bev=0.3)
    elif tipo == "mitra":
        impugnatura()
        box(p, M, (8, 0, z + 0.5), (34, 8.5, 11), bev=0.2); box(p, K, (8, 0, z + 7), (28, 5, 3), bev=0.3)
        for k in range(6):
            a = k / 6 * 2 * PI
            cyl(p, M, (24, math.cos(a) * 3.0, z + 1 + math.sin(a) * 3.0), (66, math.cos(a) * 3.0, z + 1 + math.sin(a) * 3.0), 1.15, 1.1, 8)
        for x in (28, 43, 60): cyl(p, K, (x, 0, z + 1), (x + 3, 0, z + 1), 5.2, 5.2, 18)
        cyl(p, W, (6, 0, z - 14), (6, 0, z - 5), 7.6, 7.6, 20); cyl(p, G, (6, 0, z - 10.5), (6, 0, z - 9.2), 7.8, 7.8, 20)
        tube(p, ORO_S, [V(6, 5, z - 8), V(9, 8, z - 2), V(10, 5, z + 2)], 2.0, seg=6, n=14, ridges=10, depth=0.35)
        box(p, M, (-15, 0, z), (14, 4, 5), bev=0.3); box(p, W, (-24, 0, z - 1.5), (9, 5.6, 12), bev=0.25)
        tube(p, M, [V(16, 0, z + 8), V(20, 0, z + 14), V(28, 0, z + 14), V(31, 0, z + 7)], 1.0, seg=7, n=16)
    elif tipo == "razzo":
        impugnatura()
        cyl(p, W, (-34, 0, z + 5), (34, 0, z + 5), 5.6, 5.6, 22); cyl(p, M, (32, 0, z + 5), (44, 0, z + 5), 6.6, 7.4, 22); cyl(p, M, (-44, 0, z + 5), (-33, 0, z + 5), 8.0, 6.2, 22)
        cyl(p, GOMMA, (43.8, 0, z + 5), (44.4, 0, z + 5), 5.8, 5.8, 20); cyl(p, G, (41, 0, z + 5), (47.5, 0, z + 5), 3.6, 0.6, 16)
        for x in (-20, 0, 18): cyl(p, K, (x, 0, z + 5), (x + 3, 0, z + 5), 6.3, 6.3, 22)
        box(p, K, (4, -8, z + 9), (12, 5, 6), bev=0.25); ball(p, G, (10.2, -8, z + 9), (0.5, 1.8, 1.8), seg=10, ring=6)
        box(p, M, (26, 0, z - 3), (4, 3.4, 9), bev=0.3)
    elif tipo == "cecchino":
        impugnatura()
        box(p, M, (4, 0, z), (28, 4.6, 7), bev=0.2); box(p, W, (24, 0, z - 0.6), (24, 4.8, 5.6), bev=0.25)
        cyl(p, M, (30, 0, z + 1.4), (84, 0, z + 1.4), 1.5, 1.2, 12); cyl(p, K, (82, 0, z + 1.4), (92, 0, z + 1.4), 2.4, 2.2, 12)
        cyl(p, K, (-6, 0, z + 9), (20, 0, z + 9), 2.3, 2.3, 14); cyl(p, K, (18, 0, z + 9), (26, 0, z + 9), 2.6, 3.6, 14); ball(p, G, (26, 0, z + 9), (0.6, 2.9, 2.9), seg=12, ring=6)
        for x in (0, 14): box(p, M, (x, 0, z + 5.6), (2.4, 2.4, 4), bev=0.3)
        box(p, K, (9, 0, z - 6.5), (6, 3, 8), bev=0.25); box(p, W, (-20, 0, z - 1), (24, 4.4, 8), bev=0.25); box(p, K, (-19, 0, z + 4.4), (12, 3.6, 2.6), bev=0.3)
        for s in S: cyl(p, M, (36, s * 1.6, z - 2.4), (52, s * 2.6, z - 4), 0.8, 0.7, 7)
    elif tipo == "pistola":
        impugnatura()
        box(p, M, (8, 0, z), (24, 4.4, 6.4), bev=0.2); box(p, W, (9, 0, z + 2.6), (25, 4.8, 3.4), bev=0.25); cyl(p, K, (19, 0, z + 0.6), (27, 0, z + 0.6), 1.7, 1.5, 12)
        for s in S: box(p, G, (9, s * 2.35, z), (11, 0.4, 0.9), bev=0.3)
    if stile == "o" and tipo != "pistola":
        cyl(p, ORO, (4, -4.4, z), (4, 4.4, z), 3.8, 3.8, 18)
        for s in S: occhio_piatto(p, V(4, s * 4.5, z), V(0, s, 0), V(0, 0, 1), 1.0)
    if stile == "v" and tipo != "pistola":
        cyl(p, OCCHIO_V, (-9, -4.6, z - 3), (1, -4.6, z - 3), 1.9, 1.9, 12)
    return p


def martello():
    p = Pezzo()
    cyl(p, CUOIO, (-12, 0, 0), (8, 0, 0), 1.7, 1.6, 12); cyl(p, ACCIAIO, (7, 0, 0), (36, 0, 0), 1.3, 1.3, 10)
    box(p, FERRO, (39, 0, 1), (8, 7, 17), bev=0.2); box(p, ACCIAIO, (39, 0, 10.5), (9, 8, 4), bev=0.25); box(p, GIALLO, (39, 0, -8.5), (9, 8, 4), bev=0.25)
    return p


def saldatore():
    """La fiamma ossidrica: manico, becco curvo, la punta accesa."""
    p = Pezzo()
    cyl(p, GOMMA, (0, 0, -6), (0, 0, 5), 1.5, 1.3, 10); cyl(p, ORO_S, (0, 0, 5), (3, 0, 8), 1.7, 1.2, 10)
    tube(p, ACCIAIO, [V(3, 0, 8), V(12, 0, 10), V(20, 0, 7), V(24, 0, 2)], 0.75, 0.55, 8, 14)
    cyl(p, ORO, (23.6, 0, 2.8), (25.4, 0, -0.6), 1.2, 0.7, 10); ball(p, Mat((0.55, 0.80, 1.0), 0.3, 0, glow=1.0), (26.2, 0, -2.2), (0.8, 0.8, 2.6), rot(-28), 8, 6)
    return p


def chiave():
    """La chiave inglese."""
    p = Pezzo()
    box(p, ACCIAIO, (4, 0, 0), (34, 1.5, 2.6)); 
    for z in (1, -1): box(p, ACCIAIO, (24, 0, z * 3.2), (9, 2.2, 2.4), rot(z * -12)); 
    box(p, ACCIAIO, (19.5, 0, 0), (4.5, 2.2, 7.5)); ring_tube(p, ACCIAIO, np.array([V(-13 + 2.6 * math.cos(a), 0, 2.6 * math.sin(a)) for a in np.linspace(0, 2 * PI, 16, endpoint=False)]), 1.0)
    return p


def stendardo():
    """La bandiera (il telo prende la tinta): asta lungo Z, origine alla mano."""
    p = Pezzo()
    cyl(p, FERRO, (0, 0, -70), (0, 0, 190), 1.9, 1.6, 12); loft(p, ORO_S, [V(0, 0, 188), V(0, 0, 196), V(0, 0, 210)], [(1.6, 1.6), (1.4, 4.2), (0.1, 0.1)], (1, 0, 0), 8)
    cyl(p, ORO_S, (0, -44, 182), (0, 44, 182), 1.2, 1.2, 10)
    tela = Mat((0.62, 0.62, 0.62), 0.85, 0, tint=1.0, var=0.3)
    def fn(u, w):
        y = -40 + 80 * u; zz = 180 - 105 * w
        x = 4.0 * math.sin(u * 7 + w * 2) * (0.25 + w) + 2
        return V(x, y, zz - (14 * (1 - abs(2 * u - 1)) if w > 0.97 else 0)), V(1, 0, 0)
    grid_plate(p, tela, fn, 26, 22, 0.8, ORO_S, 0.8)
    for s in S:
        occhio_piatto(p, V(s * 2.2 + 2.5, 0, 130), V(s, 0, 0), V(0, 0, 1), 7.5)
    return p


# ----------------------------------------------------------------------
# LE POSE (uguali a quelle del gioco: Terra/EyeBodies.cpp)
# ----------------------------------------------------------------------
def osso(d, avanti):
    """La rotazione che porta -Z (l'osso) lungo d, con X verso 'avanti'."""
    z = -unit(d)
    x = unit(V(*avanti) - np.dot(V(*avanti), z) * z)
    return np.stack([x, np.cross(z, x), z], 1)


def due_ossa(spalla, mano, gomito_verso, l1=30.0, l2=31.0):
    """Spalla e mano -> (R braccio, punto del gomito, R avambraccio)."""
    spalla, mano = V(*spalla), V(*mano)
    d = mano - spalla; L = min(np.linalg.norm(d), (l1 + l2) * 0.999); u = unit(d)
    a = (l1 * l1 - l2 * l2 + L * L) / (2 * L); h = math.sqrt(max(0.0, l1 * l1 - a * a))
    k = unit(V(*gomito_verso) - np.dot(V(*gomito_verso), u) * u)
    g = spalla + u * a + k * h
    av = -k + u * 0.01
    return osso(g - spalla, av), g, osso(spalla + u * L - g, av)


ARMA_AT = V(19, 8, 18)     # l'impugnatura, dal bacino


def braccia(br, av, sp=SP, at=None, fore=FORE, gom=0.75):
    """Le due braccia che tengono il fucile, in un pezzo solo per la folla. Origine: il mezzo delle spalle (0, 0, 54)."""
    at = ARMA_AT if at is None else at
    p = Pezzo()
    for s, mano in ((1, at + V(0, 0, 1)), (-1, at + fore)):
        sh = sp * V(1, s, 1)
        R1, g, R2 = due_ossa(sh, mano, (-0.35, s * gom, -1.0))
        o = V(0, 0, sp[2])
        p.join(br, R1, sh - o); p.join(av, R2, g - o)
    return p


def braccio_intero(br, av, piega=18):
    """Un braccio che pende, appena piegato (folla: chi ha le mani libere)."""
    p = Pezzo()
    p.join(br); p.join(av, rot(piega), V(0, 0, -30))
    return p


def zampa_intera(fe, ti):
    p = Pezzo()
    p.join(fe); p.join(ti, None, V(46, 0, 34))
    return p


# ----------------------------------------------------------------------
# GLI UMANI VERI (Tools/umani_blender.py): soldato rosso, predoni, civili, costruttori
# ----------------------------------------------------------------------
_umani = {}


def umani():
    if not _umani:
        import umani_blender as UM
        M = {k: v for k, v in globals().items() if isinstance(v, Mat)}; M["occhio"] = occhio
        _umani.update(pronti("rossi", lambda: {"R_" + k.capitalize(): q for k, q in UM.rosso_soldato(M).items()}))
        if not SOLO_R: _umani.update(pronti("gente", lambda: UM.gente(M)))
    return _umani


SOLO_R = sys.argv[-1] in ("R", "R_")


def pronti(nome, fn):
    """(Claude di Simo) I corpi con la stoffa simulata ci mettono minuti: si tengono pronti in Saved/Modelli finche' gli script non cambiano."""
    import pickle, hashlib
    qui = os.path.dirname(os.path.abspath(__file__)); h = hashlib.md5(b"".join(open(os.path.join(qui, x), "rb").read() for x in ("umani_blender.py", "umani_base.py", "modelli_lib.py"))).hexdigest()[:10]
    fn_ = os.path.join(qui, "..", "Saved", "Modelli", "pronti_%s_%s.pkl" % (nome, h))
    if os.path.exists(fn_): return pickle.load(open(fn_, "rb"))
    d = fn()
    with open(fn_ + str(os.getpid()), "wb") as o: pickle.dump(d, o)
    os.replace(fn_ + str(os.getpid()), fn_)
    return d


def UMS():
    import umani_blender as UM
    return UM


ARMA_U = V(14, 9, 24)     # l'impugnatura (umani veri), dal bacino
FORE_U = V(22, -2, 3)     # dove va l'altra mano, dall'impugnatura


def braccia_u(br, av, at=None, fore=None, gom=0.75):
    """Le due braccia vere che tengono l'arma (la sinistra e' lo specchio). Origine: l'altezza delle spalle sopra il bacino."""
    UM = UMS(); at = ARMA_U if at is None else at; fore = FORE_U if fore is None else fore
    p = Pezzo()
    for s, mano in ((1, at + V(0, 0, 1)), (-1, at + fore)):
        sh = UM.SPALLA * V(1, s, 1)
        R1, g, R2 = due_ossa(sh, mano, (-0.35, s * gom, -1.0), UM.L1, UM.L2)
        o = V(0, 0, UM.SPALLA[2])
        b1, a1 = (br, av) if s > 0 else (mirror(br), mirror(av))
        p.join(b1, R1, sh - o); p.join(a1, R2, g - o)
    return p


def braccio_u(br, av, piega=14):
    """Un braccio vero che pende, appena piegato (destro; il sinistro e' lo specchio)."""
    p = Pezzo(); p.join(br); p.join(av, rot(piega), V(0, 0, -UMS().L1)); return p


# ----------------------------------------------------------------------
# L'ELENCO
# ----------------------------------------------------------------------
def famiglie():
    """nome -> (funzione, triangoli al massimo da vicino)."""
    C = {}
    def U(k, fn, tri): C[k] = (fn, tri)
    # rossi
    U("R_Busto", r_busto, 15000); U("R_Testa", r_testa, 7000); U("R_Braccio", r_braccio, 3600); U("R_Avambraccio", r_avambraccio, 3600)
    U("R_Coscia", r_coscia, 3400); U("R_Stinco", r_stinco, 4400); U("R_AlaD", r_ala, 8000); U("R_AlaS", lambda: mirror(get("R_AlaD")), 8000)
    U("R_Braccia", lambda: braccia(get("R_Braccio"), get("R_Avambraccio")), 9000); U("R_Mano", lambda: braccio_intero(get("R_Braccio"), get("R_Avambraccio")), 5000)
    # oro: i Fedeli sono anelli d'occhi (Tools/fedeli_blender.py)
    U("O_Cerchio", FE.cerchio, 18000); U("O_Nucleo", FE.nucleo, 5000); U("O_Mano", FE.braccio, 3600); U("O_ManoAperta", lambda: FE.braccio(True), 3600)
    U("O_AlaD", FE.ala, 8000); U("O_AlaS", lambda: mirror(get("O_AlaD")), 8000)
    U("O_AlaBassaD", lambda: FE.ala(96.0, False), 7000); U("O_AlaBassaS", lambda: mirror(get("O_AlaBassaD")), 7000)
    U("O_Armi", lambda: FE.armate(get("O_Mano"), [get("AN_Fucile")]), 30000)
    U("OO_Armi", lambda: FE.armate(get("O_Mano"), [get("Martello"), get("Saldatore"), get("Chiave")], FE.POSTI[::2] + (8, 172)), 18000)
    U("OC_Armi", lambda: FE.armate(get("O_ManoAperta"), None, FE.POSTI_C), 11000)
    # verdi
    U("V_Corpo", v_corpo, 8000); U("V_Testa", v_testa, 8000); U("V_Addome", v_addome, 7000); U("V_Femore", v_femore, 1500); U("V_Tibia", v_tibia, 1800)
    U("V_Braccio", v_braccio, 1800); U("V_Avambraccio", v_avambraccio, 3000)
    U("V_Zampa", lambda: zampa_intera(get("V_Femore"), get("V_Tibia")), 2600)
    U("V_Braccia", lambda: braccia(get("V_Braccio"), get("V_Avambraccio"), V(20, 12, -6), V(36, 5, -22), FORE, 1.0), 7000)
    U("V_Mano", lambda: braccio_intero(get("V_Braccio"), get("V_Avambraccio"), 55), 3600)
    U("VC_Corpo", lambda: v_corpo(civile=True), 6500); U("VC_Testa", lambda: v_testa(civile=True), 7000); U("VC_Addome", lambda: v_addome(True), 7000)
    U("VO_Corpo", lambda: v_corpo(operaio=True), 7500); U("VO_Testa", lambda: v_testa(operaio=True), 7500)
    # predoni e gente
    U("P_Busto", p_busto, 10000); U("P_Testa", lambda: p_testa("predone"), 5500)
    U("P_Braccio", p_braccio, 900); U("P_Avambraccio", p_avambraccio, 2600); U("P_Coscia", p_coscia, 1300); U("P_Stinco", p_stinco, 2800)
    U("P_Braccia", lambda: braccia(get("P_Braccio"), get("P_Avambraccio")), 6000); U("P_Mano", lambda: braccio_intero(get("P_Braccio"), get("P_Avambraccio")), 3000)
    U("PC_Busto", lambda: p_busto(civile=True), 9000); U("PC_Busto2", lambda: p_busto(civile=True, zainone=True), 9000); U("PO_Busto", lambda: p_busto(operaio=True), 10000)
    for k, t in (("PC_TestaA", "a"), ("PC_TestaB", "b"), ("PC_TestaC", "c"), ("PO_Testa", "operaio")): U(k, lambda t=t: p_testa(t), 6000)
    # civili e costruttori rossi e oro
    for k, c, n in (("R", "r", 0),):
        U(k + "C_Busto", lambda c=c: c_busto(c), 10000); U(k + "O_Busto", lambda c=c: c_busto(c, True), 10000); U(k + "C_Testa", lambda c=c: c_testa(c), 7000)
        U(k + "O_Testa", (lambda: r_testa(True)) if c == "r" else (lambda: o_testa(True)), 7000)
        U(k + "C_Braccio", lambda c=c: c_braccio(c), 900); U(k + "C_Avambraccio", lambda c=c: c_avambraccio(c), 2400)
        U(k + "C_Mano", lambda k=k: braccio_intero(get(k + "C_Braccio"), get(k + "C_Avambraccio")), 3000)
    # (Claude di Manu) gli umani veri al posto di quelli fatti a blocchi
    for k, tri in (("R_Busto", 16000), ("R_Testa", 6000), ("R_Braccio", 3600), ("R_Avambraccio", 5000), ("R_Coscia", 3600), ("R_Stinco", 4400),
                   ("P_Busto", 9000), ("P_Testa", 6000), ("P_Braccio", 1800), ("P_Avambraccio", 4000), ("P_Coscia", 2200), ("P_Stinco", 3600),
                   ("PC_Busto", 8000), ("PC_Busto2", 9000), ("PO_Busto", 9000), ("PC_Braccio", 1800), ("PC_Avambraccio", 4000),
                   ("PC_TestaA", 6000), ("PC_TestaB", 6000), ("PC_TestaC", 6000), ("PO_Testa", 6000),
                   ("RC_Busto", 9000), ("RC_Testa", 6000), ("RC_Braccio", 1800), ("RC_Avambraccio", 4000),
                   ("RO_Busto", 9000), ("RO_Testa", 6000), ("RO_Braccio", 1800), ("RO_Avambraccio", 4000)):
        U(k, lambda k=k: umani()[k], tri)
    for k in ("R_Coscia", "R_Stinco", "P_Coscia", "P_Stinco"):
        U(k + "S", lambda k=k: mirror(get(k)), C[k][1])
    U("R_Braccia", lambda: braccia_u(get("R_Braccio"), get("R_Avambraccio")), 12000)
    U("P_Braccia", lambda: braccia_u(get("P_Braccio"), get("P_Avambraccio")), 9000)
    for k in ("R", "P", "PC", "RC", "RO"):
        U(k + "_Mano", lambda k=k: braccio_u(get(k + "_Braccio"), get(k + "_Avambraccio")), 5000)
        U(k + "_ManoS", lambda k=k: mirror(get(k + "_Mano")), 5000)
        # (Claude di Manu) braccio e avambraccio sinistri, per piegare il gomito nel gioco
        U(k + "_BraccioS", lambda k=k: mirror(get(k + "_Braccio")), C[k + "_Braccio"][1] if (k + "_Braccio") in C else 2400)
        U(k + "_AvambraccioS", lambda k=k: mirror(get(k + "_Avambraccio")), C[k + "_Avambraccio"][1] if (k + "_Avambraccio") in C else 4000)
    # armi
    for st, nm in (("n", "N"), ("o", "O"), ("v", "V")):
        for t in ("fucile", "mitra", "razzo", "cecchino", "pistola"):
            U("A%s_%s" % (nm, t.capitalize()), lambda t=t, st=st: arma(t, st), 3600)
    U("Martello", martello, 900); U("Saldatore", saldatore, 900); U("Chiave", chiave, 700); U("Stendardo", stendardo, 2600)
    return C


_cat, _cache = None, {}
MIRATI = ()


def materiali():
    M = {k: v for k, v in globals().items() if isinstance(v, Mat)}
    M["occhio"] = occhio
    M.update({"F_" + k: v for k, v in vars(FE).items() if isinstance(v, Mat)})
    return M


# (Claude di Simo) LA GRANA: come si scava la superficie di ogni materiale (Tools/dettaglio.py)
for _m, _g in ((CHITINA, "chitina"), (CHIT_S, "chitina"), (ACCIAIO, "lamiera"), (FERRO, "lamiera"), (ROSSO, "lamiera"), (NERO, "lamiera"), (PIUMA_R, "lamiera"), (CARNE, "carne"), (GIUNTO, "carne"), (FE.ORO, "oro"), (FE.ORO_S, "oro"), (STOFFA, "stoffa"), (STOFFA_S, "stoffa")):
    _m.grana = _g
# quanti triangoli da vicino e quanto e' fitta la superficie (cm); da lontano restano quelli di prima (import: EYE_LODTRI)
FINI = {"R_Busto": (42000, 1.0), "R_Testa": (24000, 0.7), "R_Braccio": (9000, 0.9), "R_Avambraccio": (13000, 0.8), "R_Coscia": (10000, 1.0), "R_Stinco": (13000, 1.0), "R_AlaD": (22000, 1.8),
        "O_Cerchio": (38000, 1.2), "O_Nucleo": (18000, 1.0), "O_Mano": (9000, 1.0), "O_ManoAperta": (9000, 1.0), "O_AlaD": (26000, 3.0), "O_AlaBassaD": (22000, 3.0), "O_Armi": (52000, 2.2),
        "V_Corpo": (32000, 0.9), "V_Testa": (32000, 0.75), "V_Addome": (36000, 1.1), "V_Zampa": (15000, 0.9), "V_Braccia": (18000, 0.9), "V_Mano": (10000, 0.9),
        "P_Busto": (30000, 1.0), "P_Testa": (18000, 0.7), "P_Braccio": (5000, 0.9), "P_Avambraccio": (9000, 0.8), "P_Coscia": (6000, 1.0), "P_Stinco": (9000, 1.0)}


def fine(k):
    b = {"S": "D"}.get(k[-1], "") if k[:-1] in ("R_Ala", "O_Ala", "O_AlaBassa") else ""
    q = k[:-1] + b if b else (k[:-1] if k.endswith("S") else k)
    if q in FINI: return FINI[q]
    f, _, n = q.partition("_")
    if f in ("PC", "PO", "RC", "RO"): return FINI.get("P_" + ("Testa" if n.startswith("Testa") else "Busto" if n.startswith("Busto") else n))
    if f in ("VC", "VO"): return FINI.get("V_" + n)
    if n in ("Braccia",): return (26000, 0.9)
    if n == "Mano": return (13000, 0.9)
    return None


def get(k):
    """Il pezzo gia' fatto (grezzo, senza finitura)."""
    global _cat
    if _cat is None:
        _cat = famiglie()
    if k not in _cache:
        _cache[k] = _cat[k][0]()
        if k not in MIRATI: DT.arricchisci(_cache[k], k, materiali())
    return _cache[k]


def decima(o, tri):
    n = sum(len(f.vertices) - 2 for f in o.data.polygons)
    if n > tri:
        m = o.modifiers.new("dec", 'DECIMATE'); m.ratio = tri / n
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
        bpy.ops.object.modifier_apply(modifier="dec")
    return n


_obj = {}


def oggetto(k):
    """Il pezzo finito come oggetto di Blender (una volta sola)."""
    if k not in _obj:
        src = get(k)
        p = Pezzo().join(src); p.mats = list(src.mats)
        from abisso import decorate
        if k != "R_Busto": decorate(p,k)   # (il busto rosso ha la corazza nuova, in dettaglio.py)
        F = fine(k)
        if F: DT.dettaglia(p, F[1], F[0] * 1.9)
        finish(p, 3 if os.environ.get("EYE_BOZZA") else 10 if len(p.f) > 60000 else 14 if len(p.f) > 25000 else 20)
        o = to_object(p, "SM_" + k)
        bonus = 2000 if k in ("R_Testa","R_Busto","P_Testa","P_Busto","O_Cerchio","R_AlaD","R_AlaS","V_Testa","V_Corpo","V_Addome","O_Nucleo") or k.startswith(("AN_","AO_","AV_")) else 0
        n = decima(o, F[0] if F else min(23000, _cat[k][1]+bonus))
        print("MODELLO %-16s %6d -> %6d triangoli" % (k, n, sum(len(f.vertices) - 2 for f in o.data.polygons)), flush=True)
        o.data.materials.append(preview_material())
        _obj[k] = o
    return _obj[k]


def pulisci():
    """Via la scena di prima, ma i pezzi finiti (nascosti) restano."""
    tieni = set(o.name for o in _obj.values())
    for o in list(bpy.data.objects):
        if o.name not in tieni: bpy.data.objects.remove(o)


def metti(k, at, R=None, s=1.0):
    """Una copia del pezzo nella scena della foto (coordinate di Unreal)."""
    src = oggetto(k); src.hide_render = True
    o = bpy.data.objects.new(k + "_c", src.data)
    bpy.context.scene.collection.objects.link(o)
    F = np.diag([1.0, -1.0, 1.0])
    R = np.eye(3) if R is None else R
    M = F @ R @ F * s
    from mathutils import Matrix
    T = Matrix([[*M[0], at[0] * 0.01], [*M[1], -at[1] * 0.01], [*M[2], at[2] * 0.01], [0, 0, 0, 1]])
    o.matrix_world = T
    return o


def monta(tipo, x=0, y=0, passo=0.0, arma_k=None, ali=True, yaw=0.0):
    """Una persona intera in posa, per le foto."""
    RY = rot(0, yaw)
    def M(k, at, R=None):
        at = RY @ V(*at) + V(x, y, 0); R = RY @ (np.eye(3) if R is None else R)
        metti(k, at, R)
    B = V(0, 0, 96)
    if tipo in ("V", "VC", "VO"):
        c = V(0, 0, 78)
        M({"V": "V_Corpo", "VC": "VC_Corpo", "VO": "VO_Corpo"}[tipo], c); M({"V": "V_Testa", "VC": "VC_Testa", "VO": "VO_Testa"}[tipo], c + V(22, 0, 2), rot(-6)); M("VC_Addome" if tipo == "VC" else "V_Addome", c + V(-28, 0, 2))
        for s in S:
            for k in range(3):
                a = (50, 92, 138)[k]
                M("V_Zampa", c + V(21 * math.cos(math.radians(a)) + 1, s * 17.5 * math.sin(math.radians(a)), -5), rot(0, s * (a + (6 if k % 2 else -6))))
        if tipo == "V":
            M("V_Braccia", c + V(0, 0, -6)); M(arma_k or "AV_Fucile", c + V(36, 5, -22))
        else:
            for s in S: M("V_Mano", c + V(20, s * 12, -6), rot(25, -s * 8))
            if tipo == "VO": M("Martello", c + V(46, 7, -38), rot(60))
        return
    if tipo in ("O", "OO", "OC"):
        k = {"O": 1.0, "OO": 0.9, "OC": 0.74}[tipo]; c = V(0, 0, FE.CENTRO * (1.0 if tipo == "O" else 0.96))
        def N(n, at, R=None, q=1.0): metti(n, RY @ (c + V(*at) * k) + V(x, y, 0), RY @ (np.eye(3) if R is None else R), k * q)
        for R, q in FE.CERCHI[:3 if tipo == "O" else 2 if tipo == "OC" else 3]: N("O_Cerchio", (0, 0, 0), R, q)
        N("O_Nucleo", (0, 0, 0)); N({"O": "O_Armi", "OO": "OO_Armi", "OC": "OC_Armi"}[tipo], (0, 0, 0))
        for s_, l in ((1, "D"), (-1, "S")):
            N("O_Ala" + l, (-20, s_ * 24, 20), rot(0, s_ * -10))
            if tipo != "OC": N("O_AlaBassa" + l, (-20, s_ * 24, -8), rot(0, s_ * -14))
        return
    set_ = {"R": ("R_Busto", "R_Testa", "R_Coscia", "R_Stinco", "R_Braccia"), "P": ("P_Busto", "P_Testa", "P_Coscia", "P_Stinco", "P_Braccia"),
            "RC": ("RC_Busto", "RC_Testa", "P_Coscia", "P_Stinco", "RC_Mano"), "RO": ("RO_Busto", "RO_Testa", "P_Coscia", "P_Stinco", "RO_Mano"),
            "PA": ("PC_Busto", "PC_TestaA", "P_Coscia", "P_Stinco", "PC_Mano"), "PB": ("PC_Busto", "PC_TestaB", "P_Coscia", "P_Stinco", "PC_Mano"), "PC": ("PC_Busto2", "PC_TestaC", "P_Coscia", "P_Stinco", "PC_Mano"), "PO": ("PO_Busto", "PO_Testa", "P_Coscia", "P_Stinco", "PC_Mano")}[tipo]
    UM = UMS()
    M(set_[0], B); M(set_[1], B + UM.COLLO)
    for s in S:
        h = s * passo * 24; kn = -max(0, -s * passo) * 30 - 4
        R1 = rot(h); R2 = rot(h + kn); lato = "" if s > 0 else "S"
        M(set_[2] + lato, B + UM.ANCA * V(1, s, 1), R1); M(set_[3] + lato, B + UM.ANCA * V(1, s, 1) + R1 @ V(0, 0, -UM.LC), R2)
    if tipo == "O":
        for s in S:
            M("O_Mano", B + SP * V(1, s, 1), rot(14, 0, -s * 16)); M(arma_k or "AO_Fucile", B + V(30, s * 62, 46), rot(0, s * -4))
        M("O_Anello", B + V(0, 0, 98), rot(8, 0, 6)); metti("O_Anello", RY @ (B + V(0, 0, 34)) + V(x, y, 0), RY @ rot(24, 0, 34), 1.75)
    elif set_[4].endswith("Braccia"):
        M(set_[4], B + V(0, 0, UM.SPALLA[2])); M(arma_k or "AN_Fucile", B + ARMA_U)
    else:
        for s in S: M(set_[4] + ("" if s > 0 else "S"), B + UM.SPALLA * V(1, s, 1), rot(6 * s * passo * 3 + 4, 0, -s * 4))
        if tipo in ("RO", "OO", "PO"): M("Martello", B + V(8, 27, -6), rot(50))
    if ali and tipo in ("R", "O"):
        for s, k in ((1, "D"), (-1, "S")): M(tipo + "_Ala" + k, B + V(-19 if tipo == "R" else -17, s * 9, 50))


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, scelte = a[0], os.path.abspath(a[1]), a[2:]
    clear()
    cat = famiglie(); global _cat; _cat = cat
    if modo == "fbx":
        ks = [k for k in cat if not scelte or any(k.startswith(s) for s in scelte)]
        export_fbx([oggetto(k) for k in ks], cart)
        return
    os.makedirs(cart, exist_ok=True)
    def scena(nome, figure, look, dist, **kw):
        pulisci()
        for f in figure: monta(*f[0], **f[1])
        bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, 0))
        g = bpy.context.active_object; m = bpy.data.materials.get("Terra") or bpy.data.materials.new("Terra"); m.use_nodes = True
        m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.03, 0.03, 0.034, 1); m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.35
        g.data.materials.append(m)
        photo(os.path.join(cart, nome + ".png"), look, dist, **kw)
    for t in scelte or ["R", "O", "V", "gente", "operai", "armi"]:
        if t == "R":
            scena("rosso", [(("R", 0, 0), {"passo": 0.6})], (0, 0, 118), 520, yaw=24, size=(1200, 1000), lens=48)
            scena("rosso_vicino", [(("R", 0, 0), {"passo": 0.6})], (0, 0, 142), 230, yaw=-28, size=(1000, 1000))
        elif t == "O":
            scena("oro", [(("O", 0, 0), {})], (0, 0, 135), 640, yaw=20, size=(1700, 1150), lens=43, sky=(0.02, 0.025, 0.04))
            scena("oro_vicino", [(("O", 0, 0), {})], (0, 0, 122), 270, yaw=-24, size=(1200, 1200), lens=45, sky=(0.02, 0.025, 0.04))
        elif t == "Og":
            scena("oro_gente", [(("OO", 0, -150), {"yaw": 10}), (("OC", 0, 130), {"yaw": -8})], (0, 0, 125), 640, yaw=8, size=(1800, 1000), lens=43, sky=(0.02, 0.025, 0.04))
        elif t == "V":
            scena("verde", [(("V", 0, 0), {})], (0, 0, 72), 520, yaw=34, pitch=14, size=(1200, 900), lens=50)
            scena("verde_vicino", [(("V", 0, 0), {})], (20, 0, 78), 260, yaw=-22, pitch=10, size=(1000, 1000))
        elif t == "gente":
            scena("civili", [((k, 0, (i - 3) * 105), {"passo": 0.4, "yaw": 12 - i * 5}) for i, k in enumerate(("P", "RC", "OC", "PA", "PB", "PC"))] + [(("VC", -40, 360), {"yaw": -15})], (0, 30, 92), 900, yaw=6, pitch=6, size=(1800, 800), lens=52)
        elif t == "operai":
            scena("operai", [((k, 0, (i - 1) * 120), {"passo": 0.4}) for i, k in enumerate(("RO", "OO", "PO"))] + [(("VO", -20, 270), {"yaw": -10})], (0, 60, 92), 640, yaw=10, pitch=6, size=(1600, 900), lens=50)
        elif t == "armi":
            pulisci()
            for j, st in enumerate("NOV"):
                for i, w in enumerate(("Fucile", "Mitra", "Razzo", "Cecchino", "Pistola")):
                    metti("A%s_%s" % (st, w), V(-50 + j * 130, 0, 120 - i * 26), np.eye(3))
            photo(os.path.join(cart, "armi.png"), (80, 0, 66), 620, yaw=90, pitch=4, size=(1600, 700), lens=50)


if __name__ == "__main__":
    main()

# EYE IN THE SKY - (Claude di Simo) LE ARMI DEI DISEGNI, per la nota 148 di Manu: "le armi che sono sul modello sono le armi
# che si devono vedere nelle loro mani". Rifa' SM_A{N,O,V}_{Fucile,Mitra,Razzo,Cecchino,Pistola} con gli STESSI nomi, la stessa
# origine (l'impugnatura), la canna verso X, l'altra mano a FORE (26, 0, 3): il gioco le usa da solo (soldati, folla, giocatori).
#   N = rossi (rif. 03, 17): fucilone grosso e squadrato, metallo scuro, CANNA DOPPIA, mirino e fessure rosse, bossoli.
#   O = oro   (rif. 02, 15): fucili lunghi bianco avorio e oro, canna nera, ANELLO D'ORO con gli occhi attorno alla canna, rune.
#   V = verdi (rif. 01, 16): fucile d'assalto nero vero (calcio a tubo, caricatore curvo, guardia forata, mirino olografico,
#       cinghia) e MITRAGLIATRICE ROTANTE col nastro di proiettili.
#
# Uso:
#   blender -b --factory-startup --python Tools/armi_blender.py -- foto <cartella>
#   blender -b --factory-startup --python Tools/armi_blender.py -- fbx <cartella>
# poi (editor chiuso) EYE_FBX=<cartella> UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=Tools/import_incrociatori.py
# ATTENZIONE: Tools/soldati_blender.py fa ancora le sue armi con gli stessi nomi: se lo si rilancia con "fbx" senza famiglie,
# le sovrascrive. Lanciarlo coi nomi delle famiglie che servono (o togliere le A* dal suo elenco).
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy
import numpy as np

S = (1, -1)
Z = 6.0             # l'altezza della canna sopra l'impugnatura

# i materiali di ogni fazione: corpo, scuro, luce, dettaglio, canna
STILI = {
    "n": dict(corpo=Mat((0.05, 0.045, 0.045), 0.42, 0.85, edge=(0.3, 0.27, 0.26), var=0.22),
              scuro=Mat((0.018, 0.016, 0.016), 0.55, 0.4, edge=(0.14, 0.12, 0.12), var=0.2),
              luce=Mat((1.0, 0.1, 0.04), 0.3, 0.0, glow=1.0),
              det=Mat((0.3, 0.035, 0.03), 0.4, 0.4, edge=(0.5, 0.2, 0.18), var=0.2),
              canna=Mat((0.03, 0.028, 0.028), 0.35, 0.9, edge=(0.35, 0.33, 0.32), var=0.15)),
    "o": dict(corpo=Mat((0.88, 0.85, 0.78), 0.3, 0.05, edge=(0.6, 0.55, 0.45), var=0.06),
              scuro=Mat((0.03, 0.03, 0.035), 0.4, 0.7, edge=(0.25, 0.24, 0.22), var=0.15),
              luce=Mat((1.0, 0.85, 0.45), 0.3, 0.0, glow=1.0),
              det=Mat((0.95, 0.62, 0.17), 0.22, 1.0, edge=(1.0, 0.9, 0.6), var=0.08),
              canna=Mat((0.035, 0.033, 0.035), 0.35, 0.9, edge=(0.4, 0.38, 0.35), var=0.12)),
    "v": dict(corpo=Mat((0.025, 0.026, 0.026), 0.55, 0.55, edge=(0.22, 0.22, 0.21), var=0.2),
              scuro=Mat((0.012, 0.013, 0.013), 0.7, 0.2, edge=(0.1, 0.1, 0.1), var=0.15),
              luce=Mat((0.35, 1.0, 0.2), 0.3, 0.0, glow=1.0),
              det=Mat((0.04, 0.09, 0.04), 0.35, 0.25, edge=(0.12, 0.2, 0.08), var=0.3),
              canna=Mat((0.03, 0.03, 0.03), 0.35, 0.9, edge=(0.35, 0.35, 0.33), var=0.12)),
}
OTTONE = Mat((0.75, 0.5, 0.18), 0.3, 1.0, edge=(0.95, 0.8, 0.5), var=0.1)
CUOIO = Mat((0.06, 0.05, 0.035), 0.8, 0.0, var=0.25)
VETRO = Mat((0.2, 0.9, 0.3), 0.1, 0.0, glow=0.5)


# ----------------------------------------------------------------------
# I PEZZI COMUNI
# ----------------------------------------------------------------------
def impugnatura(p, k, x=0.0, ang=-16):
    box(p, k["scuro"], (x - 1.6, 0, -1.0), (4.4, 3.2, 11.5), rot(ang), 0.3)
    ax, fw = V(-math.sin(math.radians(ang)), 0, math.cos(math.radians(ang))), V(math.cos(math.radians(ang)), 0, math.sin(math.radians(ang)))
    for i in range(4):
        box(p, k["corpo"], V(x - 1.6, 0, -1.0) + ax * (-1.0 - i * 1.5) + fw * 2.1, (0.8, 3.5, 0.8), rot(ang), 0.4)
    tube(p, k["corpo"], [V(x + 2.4, 0, 2.6), V(x + 5.2, 0, -2.2), V(x + 9.0, 0, 2.6)], 0.55, seg=6, n=10)
    box(p, k["canna"], (x + 4.6, 0, 1.6), (0.8, 0.6, 2.6), rot(-10), 0.3)        # il grilletto


def volata(p, k, x, r=1.6):
    """Lo spegnifiamma a gabbia."""
    cyl(p, k["canna"], (x, 0, Z), (x + 6, 0, Z), r * 1.35, r * 1.35, 12)
    for i in range(4):
        a = i / 4 * 2 * PI + PI / 4
        box(p, k["scuro"], (x + 3.4, math.cos(a) * r * 1.38, Z + math.sin(a) * r * 1.38), (3.2, 0.5, 0.5), None, 0.3)


def anello_occhi(p, k, x, rad=5.2):
    """L'anello d'oro dei Fedeli attorno alla canna, con gli occhi."""
    def occhio(pp, c, n, up):
        ball(pp, Mat((0.95, 0.92, 0.85), 0.3, 0), c + n * 0.1, (0.7, 0.9, 0.9), seg=8, ring=5)
        ball(pp, Mat((0.4, 0.22, 0.05), 0.3, 0, glow=0.4), c + n * 0.55, (0.3, 0.45, 0.45), seg=6, ring=4)
    band_ring(p, k["det"], (x, 0, Z), rad, 2.4, 0.9, rot(90, 0, 0), 32, eyes=6, eye_fn=occhio)


def cinghia(p, a, b, sag=8.0):
    a, b = V(*a), V(*b)
    m = (a + b) / 2 + V(0, 2.5, -sag)
    tube(p, CUOIO, [a, (a + m) / 2 + V(0, 0, -sag * 0.3), m, (m + b) / 2 + V(0, 0, -sag * 0.3), b], 0.45, seg=5, n=16)


def proiettili(p, pts, n, r=0.55):
    """Un nastro di cartucce lungo la curva."""
    P = spline([V(*q) for q in pts], n)
    for i in range(n - 1):
        c = P[i]; d = unit(P[i + 1] - P[i])
        up = unit(np.cross(d, V(1, 0, 0))) if abs(d[0]) < 0.9 else V(0, 1, 0)
        cyl(p, OTTONE, c - up * 1.6, c + up * 1.4, r, r * 0.6, 6, 0.1)
        box(p, STILI["v"]["scuro"], c - up * 0.2, (1.2, 1.2, 1.2), None, 0.3)


# ----------------------------------------------------------------------
# ROSSI: grosso, squadrato, canna doppia
# ----------------------------------------------------------------------
def n_arma(tipo):
    p = Pezzo(); k = STILI["n"]
    lun = {"fucile": 1.0, "mitra": 1.15, "cecchino": 1.35, "razzo": 1.0, "pistola": 0.45}[tipo]
    impugnatura(p, k)
    if tipo == "pistola":
        box(p, k["corpo"], (8, 0, Z), (25, 4.8, 7.4), bev=0.15); box(p, k["scuro"], (8, 0, Z + 3.8), (23, 3.6, 1.4), bev=0.3)
        for s in S:
            cyl(p, k["canna"], (19, s * 1.2, Z - 0.6), (25, s * 1.2, Z - 0.6), 1.2, 1.2, 10)
            box(p, k["luce"], (8, s * 2.45, Z + 1.2), (12, 0.3, 0.7), bev=0.3)
        box(p, k["scuro"], (1, 0, -5), (4.6, 3.0, 9), rot(-16), 0.3)
        return p
    if tipo == "razzo":
        box(p, k["corpo"], (2, 0, Z + 4), (70, 11, 12), bev=0.12)
        for s in S:
            cyl(p, k["canna"], (36, s * 2.8, Z + 4), (44, s * 2.8, Z + 4), 2.6, 2.6, 14)
            cyl(p, k["luce"], (43.6, s * 2.8, Z + 4), (44.2, s * 2.8, Z + 4), 1.8, 1.8, 12)
            box(p, k["det"], (0, s * 5.7, Z + 4), (60, 0.8, 6), bev=0.3)
        box(p, k["scuro"], (-36, 0, Z + 4), (6, 12.5, 13.5), bev=0.2)
        box(p, k["scuro"], (6, -7, Z + 10), (14, 4, 5), bev=0.3); ball(p, k["luce"], (13.2, -7, Z + 10), (0.4, 1.6, 1.6), seg=10, ring=6)
        box(p, k["scuro"], (24, 0, Z - 5), (4, 3.4, 9), bev=0.3)
        return p
    L = 30 * lun
    # il castello squadrato con le piastre a gradini (rif. 17)
    box(p, k["corpo"], (6, 0, Z), (28, 6.4, 10), bev=0.12)
    box(p, k["corpo"], (6, 0, Z + 5.6), (24, 5.0, 2.4), bev=0.25, taper=0.85)
    box(p, k["det"], (6, 0, Z - 1.8), (22, 6.8, 2.6), bev=0.25)
    for s in S:
        for i in range(3):
            box(p, k["scuro"], (-2 + i * 6.5, s * 3.35, Z + 1.2), (4.6, 0.6, 3.2), bev=0.3)
        box(p, k["luce"], (12, s * 3.45, Z + 3.4), (9, 0.25, 0.6), bev=0.3)
    # l'astina larga e la CANNA DOPPIA
    box(p, k["corpo"], (20 + L * 0.35, 0, Z - 0.4), (L * 0.75, 6.0, 7.6), bev=0.15, taper=0.92)
    for i in range(int(L / 6)):
        for s in S:
            box(p, k["scuro"], (24 + i * 5.2, s * 3.05, Z), (2.4, 0.4, 1.6), bev=0.3)
    xe = 20 + L * 0.75
    for zz in (Z + 1.4, Z - 1.6):
        cyl(p, k["canna"], (xe - 4, 0, zz), (xe + 10 * lun, 0, zz), 1.25, 1.2, 12)
    box(p, k["scuro"], (xe + 10 * lun, 0, Z - 0.1), (5, 3.6, 6.6), bev=0.25)        # la volata doppia
    for zz in (Z + 1.4, Z - 1.6):
        cyl(p, k["luce"], (xe + 12.6 * lun, 0, zz), (xe + 12.7 * lun, 0, zz), 0.8, 0.8, 10)
    # il caricatore dritto e grosso
    box(p, k["scuro"], (11, 0, Z - 10), (6.4, 4.2, 14), rot(-6), 0.2)
    box(p, k["det"], (11.4, 0, Z - 16.4), (7.2, 4.8, 2.2), rot(-6), 0.3)
    # il calcio a scheletro
    box(p, k["corpo"], (-14, 0, Z + 0.5), (16, 4.4, 6), bev=0.2)
    box(p, k["scuro"], (-24, 0, Z - 1.5), (5, 4.8, 13), rot(6), 0.2)
    tube(p, k["corpo"], [V(-8, 0, Z - 2.5), V(-16, 0, Z - 6.5), V(-22, 0, Z - 6.5)], 0.9, seg=6, n=8)
    # il mirino con la lente rossa (rif. 17)
    box(p, k["scuro"], (6, 0, Z + 8.2), (10, 3.4, 3.4), bev=0.25)
    cyl(p, k["scuro"], (10, 0, Z + 9), (13, 0, Z + 9), 2.1, 2.3, 14)
    ball(p, k["luce"], (13.1, 0, Z + 9), (0.4, 1.8, 1.8), seg=12, ring=6)
    # la finestra dei bossoli, con un bossolo che esce
    box(p, k["scuro"], (8, 3.3, Z + 2), (6, 0.4, 2.4), bev=0.3)
    cyl(p, OTTONE, (8, 3.5, Z + 2.5), (8.6, 6.2, Z + 4.6), 0.55, 0.55, 8)
    if tipo == "mitra":
        cyl(p, k["scuro"], (12, -1, Z - 14), (12, -1, Z - 6), 7.2, 7.2, 20)         # il tamburo
        cyl(p, k["luce"], (12, -1, Z - 10.6), (12, -1, Z - 9.8), 7.4, 7.4, 20)
        for s in S:
            tube(p, k["canna"], [V(28, s * 2, Z - 3), V(30, s * 7, Z - 12), V(32, s * 8, Z - 18)], 0.6, seg=5, n=8)  # il bipiede
        box(p, k["scuro"], (6, 0, Z + 10.4), (8, 1.4, 3.6), bev=0.3)                 # la maniglia
    if tipo == "cecchino":
        cyl(p, k["scuro"], (-4, 0, Z + 9.4), (18, 0, Z + 9.4), 2.0, 2.0, 14)
        cyl(p, k["scuro"], (17, 0, Z + 9.4), (24, 0, Z + 9.4), 2.3, 3.2, 14)
        ball(p, k["luce"], (24.1, 0, Z + 9.4), (0.4, 2.6, 2.6), seg=12, ring=6)
    return p


# ----------------------------------------------------------------------
# ORO: avorio e oro, lungo, l'anello con gli occhi
# ----------------------------------------------------------------------
def o_arma(tipo):
    p = Pezzo(); k = STILI["o"]
    impugnatura(p, k)
    if tipo == "pistola":
        loft(p, k["corpo"], spline([V(-2, 0, Z), V(10, 0, Z + 0.5), V(22, 0, Z)], 8), [(2.4, 3.4), (2.6, 3.6), (2.0, 2.6)] * 2 + [(2.0, 2.6)] * 2, (0, 0, 1), 12, 3)
        cyl(p, k["canna"], (20, 0, Z), (27, 0, Z), 1.2, 1.1, 10)
        band_ring(p, k["det"], (22, 0, Z), 3.0, 1.4, 0.6, rot(90, 0, 0), 24)
        for s in S: box(p, k["luce"], (9, s * 2.5, Z + 0.6), (12, 0.3, 0.6), bev=0.3)
        return p
    lun = {"fucile": 1.0, "mitra": 0.85, "cecchino": 1.5, "razzo": 1.0}[tipo]
    if tipo == "razzo":
        loft(p, k["corpo"], spline([V(-38, 0, Z + 4), V(0, 0, Z + 4), V(40, 0, Z + 4)], 10), [(6.0, 6.0)] * 10, (0, 0, 1), 18, 2)
        cyl(p, k["det"], (36, 0, Z + 4), (44, 0, Z + 4), 6.6, 7.6, 22); cyl(p, k["luce"], (43.8, 0, Z + 4), (44.2, 0, Z + 4), 5.4, 5.4, 20)
        for x in (-24, 14): anello_occhi(p, k, x, 7.0)
        box(p, k["det"], (24, 0, Z - 4), (4, 3.4, 9), bev=0.3)
        for s in S: box(p, k["luce"], (-6, s * 6.0, Z + 4), (36, 0.3, 0.8), bev=0.3)
        return p
    L = 34 * lun
    # il corpo lungo e affusolato, avorio, coi fregi d'oro
    loft(p, k["corpo"], spline([V(-28, 0, Z - 0.5), V(-8, 0, Z + 0.8), V(12, 0, Z + 0.6), V(18 + L, 0, Z)], 14),
         [(2.6, 6.0), (2.9, 6.8), (3.3, 5.6), (3.4, 5.2), (3.2, 4.8), (3.0, 4.4), (2.8, 4.0), (2.6, 3.8), (2.5, 3.6), (2.4, 3.4), (2.3, 3.2), (2.2, 3.0), (2.1, 2.8), (2.0, 2.6)],
         (0, 0, 1), 14, 2.6)
    for s in S:
        tube(p, k["det"], [V(-26, s * 2.9, Z + 0.5), V(-4, s * 3.4, Z + 2.0), V(14, s * 3.5, Z + 1.0), V(16 + L, s * 2.3, Z + 0.4)], 0.42, seg=5, n=20)
        for i in range(5):
            box(p, k["luce"], (-2 + i * 6.0, s * 3.45, Z - 1.2), (3.2, 0.28, 0.5), rot(0, 0, 0), 0.3)   # le rune accese
    cyl(p, k["canna"], (14 + L, 0, Z), (26 + L, 0, Z), 1.3, 1.1, 12)
    cyl(p, k["det"], (25 + L, 0, Z), (29 + L, 0, Z), 1.9, 1.4, 12)
    cyl(p, k["luce"], (28.8 + L, 0, Z), (29.1 + L, 0, Z), 0.9, 0.9, 10)
    anello_occhi(p, k, 10 + L * 0.6)
    # caricatore d'oro sottile e curvo
    loft(p, k["det"], spline([V(11, 0, Z - 3), V(12, 0, Z - 10), V(15.5, 0, Z - 16)], 8), [(1.5, 3.0)] * 8, (1, 0, 0), 10, 3)
    # il mirino: un piccolo occhio d'oro
    cyl(p, k["det"], (0, 0, Z + 7.2), (12, 0, Z + 7.2), 1.6, 1.8, 14); box(p, k["det"], (6, 0, Z + 5), (6, 1.6, 3), bev=0.3)
    ball(p, k["luce"], (12.1, 0, Z + 7.2), (0.4, 1.4, 1.4), seg=10, ring=6)
    if tipo == "mitra":
        cyl(p, k["det"], (8, 0, Z - 13), (8, 0, Z - 5), 6.0, 6.0, 20)
        band_ring(p, k["luce"], (8, 0, Z - 9), 6.1, 1.0, 0.3, None, 24)
    if tipo == "cecchino":
        cyl(p, k["corpo"], (-6, 0, Z + 8.6), (20, 0, Z + 8.6), 2.1, 2.1, 14); cyl(p, k["det"], (19, 0, Z + 8.6), (26, 0, Z + 8.6), 2.4, 3.2, 14)
        ball(p, k["luce"], (26.1, 0, Z + 8.6), (0.4, 2.6, 2.6), seg=12, ring=6)
    return p


# ----------------------------------------------------------------------
# VERDI: il fucile d'assalto vero (rif. 16) e la mitragliatrice rotante (rif. 01)
# ----------------------------------------------------------------------
def guardia(p, k, x0, x1, r=2.3):
    """La guardia a sezione ottagonale con le asole e la slitta sopra."""
    cyl(p, k["corpo"], (x0, 0, Z), (x1, 0, Z), r, r, 8, 0.05)
    n = int((x1 - x0) / 3.4)
    for i in range(n):
        x = x0 + 2 + i * 3.4
        for s in S:
            box(p, k["scuro"], (x, s * r * 0.95, Z), (2.0, 0.4, 0.9), bev=0.4)
        box(p, k["corpo"], (x, 0, Z + r + 0.4), (1.5, 2.2, 0.8), bev=0.25)            # i denti della slitta
    box(p, k["corpo"], ((x0 + x1) / 2, 0, Z + r + 0.1), (x1 - x0, 1.8, 0.6), bev=0.3)


def v_fucile(p, k, lun=1.0):
    impugnatura(p, k)
    # castello inferiore e superiore
    box(p, k["corpo"], (5, 0, Z - 1.6), (19, 3.8, 5.6), bev=0.15)
    box(p, k["corpo"], (6, 0, Z + 2.2), (22, 3.6, 4.2), bev=0.2)
    box(p, k["corpo"], (6, 0, Z + 4.7), (20, 1.8, 0.8), bev=0.3)
    for i in range(10): box(p, k["corpo"], (-3 + i * 2.0, 0, Z + 5.3), (1.0, 2.2, 0.7), bev=0.3)
    box(p, k["scuro"], (9, 1.95, Z + 2.2), (6, 0.3, 2.0), bev=0.3)                     # la finestra
    cyl(p, k["scuro"], (-4, 1.6, Z + 3), (-4, 2.6, Z + 3), 0.9, 0.9, 8)                # la leva
    # caricatore curvo
    loft(p, k["scuro"], spline([V(10.5, 0, Z - 4), V(11.5, 0, Z - 11), V(15.5, 0, Z - 18)], 9), [(1.4, 3.1)] * 9, (1, 0, 0), 8, 4)
    box(p, k["corpo"], (15.8, 0, Z - 18.6), (4.6, 3.0, 1.0), rot(-28), 0.3)
    # guardia lunga, canna e spegnifiamma
    xg = 17 + 24 * lun
    guardia(p, k, 16, xg)
    cyl(p, k["canna"], (xg, 0, Z), (xg + 7 * lun, 0, Z), 0.9, 0.9, 10)
    box(p, k["corpo"], (xg + 2, 0, Z + 1.8), (1.4, 1.4, 3.0), bev=0.3)                 # il mirino davanti
    volata(p, k, xg + 7 * lun, 1.0)
    # calcio a tubo e calciolo
    cyl(p, k["corpo"], (-4, 0, Z + 1), (-20, 0, Z + 1), 1.3, 1.3, 10)
    box(p, k["scuro"], (-15, 0, Z - 0.6), (11, 3.4, 5.2), rot(-4), 0.2, taper=0.8)
    box(p, k["scuro"], (-22, 0, Z - 1.2), (2.4, 3.6, 9), rot(4), 0.25)
    # il mirino olografico (rif. 16)
    box(p, k["scuro"], (6, 0, Z + 6.6), (6, 2.6, 2.0), bev=0.3)
    for s in S: box(p, k["scuro"], (6.5, s * 1.9, Z + 9.6), (5, 0.5, 5), bev=0.3)
    box(p, k["scuro"], (6.5, 0, Z + 12.0), (5, 4.3, 0.6), bev=0.3)
    box(p, VETRO, (8.6, 0, Z + 9.4), (0.2, 3.3, 3.8), bev=0.2)
    ball(p, k["luce"], (8.4, 0, Z + 9.4), (0.2, 0.35, 0.35), seg=6, ring=4)
    # la cinghia
    cinghia(p, (-21, 1.6, Z - 3), (20, 2.6, Z - 2), 9.0)
    # la chitina dei Fnord sulla guardia: due placche con l'occhio verde
    for s in S:
        box(p, k["det"], (22, s * 2.5, Z - 0.5), (8, 0.8, 3.4), rot(0, 0, s * 8), 0.4, taper=0.8)
        ball(p, k["luce"], (24, s * 2.95, Z - 0.3), (0.5, 0.35, 0.5), seg=8, ring=5)
    return p


def v_arma(tipo):
    p = Pezzo(); k = STILI["v"]
    if tipo == "fucile":
        return v_fucile(p, k)
    if tipo == "cecchino":
        v_fucile(p, k, 1.7)
        cyl(p, k["scuro"], (-4, 0, Z + 9.4), (18, 0, Z + 9.4), 1.8, 1.8, 14)
        cyl(p, k["scuro"], (17, 0, Z + 9.4), (24, 0, Z + 9.4), 2.0, 2.9, 14)
        cyl(p, k["scuro"], (-4, 0, Z + 9.4), (-8, 0, Z + 9.4), 1.9, 2.4, 14)
        ball(p, VETRO, (24.1, 0, Z + 9.4), (0.3, 2.4, 2.4), seg=12, ring=6)
        for s in S: tube(p, k["canna"], [V(40, s * 1, Z - 2), V(42, s * 4, Z - 9), V(43, s * 5, Z - 15)], 0.55, seg=5, n=8)
        return p
    if tipo == "pistola":
        impugnatura(p, k)
        box(p, k["corpo"], (8, 0, Z + 0.8), (22, 3.4, 4.6), bev=0.15)
        for i in range(6): box(p, k["scuro"], (-1 + i * 1.3, 0, Z + 1.6), (0.5, 3.6, 2.6), bev=0.3)
        cyl(p, k["canna"], (19, 0, Z + 1), (21, 0, Z + 1), 0.9, 0.9, 10)
        ball(p, k["luce"], (1, 1.8, Z + 2.4), (0.4, 0.3, 0.4), seg=6, ring=4)
        return p
    if tipo == "razzo":
        impugnatura(p, k)
        cyl(p, k["det"], (-34, 0, Z + 5), (32, 0, Z + 5), 5.4, 5.4, 18)
        for x in range(-28, 30, 8):
            cyl(p, k["corpo"], (x, 0, Z + 5), (x + 2.5, 0, Z + 5), 5.9, 5.9, 18)
        cyl(p, k["corpo"], (32, 0, Z + 5), (42, 0, Z + 5), 6.2, 7.0, 18)
        ball(p, k["luce"], (40, 0, Z + 5), (2.0, 4.6, 4.6), seg=14, ring=8)          # la testata di gas verde
        box(p, k["scuro"], (4, -7.6, Z + 8), (12, 4, 5), bev=0.3); box(p, VETRO, (10.2, -7.6, Z + 8), (0.3, 3.0, 3.6), bev=0.2)
        box(p, k["scuro"], (24, 0, Z - 3), (4, 3.0, 9), bev=0.3)
        return p
    # la MITRAGLIATRICE ROTANTE col nastro (rif. 01)
    impugnatura(p, k)
    box(p, k["corpo"], (8, 0, Z + 0.5), (26, 10, 12), bev=0.15)
    box(p, k["scuro"], (8, 0, Z + 7.4), (20, 6, 2.4), bev=0.3)
    for s in S:
        for i in range(4): box(p, k["scuro"], (1 + i * 5, s * 5.05, Z + 1), (3, 0.4, 7), bev=0.3)
    cyl(p, k["corpo"], (21, 0, Z + 1), (25, 0, Z + 1), 5.6, 5.0, 18)
    for i in range(6):
        a = i / 6 * 2 * PI
        cyl(p, k["canna"], (24, math.cos(a) * 3.0, Z + 1 + math.sin(a) * 3.0), (64, math.cos(a) * 3.0, Z + 1 + math.sin(a) * 3.0), 1.05, 1.0, 8)
    for x in (34, 50, 61):
        cyl(p, k["corpo"], (x, 0, Z + 1), (x + 2.6, 0, Z + 1), 4.8, 4.8, 18)
    cyl(p, k["scuro"], (24, 0, Z + 1), (63, 0, Z + 1), 1.1, 1.1, 8)
    # la cassetta delle munizioni sotto e il NASTRO che sale nell'arma
    box(p, k["det"], (6, -3, Z - 16), (16, 9, 11), bev=0.15)
    box(p, k["scuro"], (6, -3, Z - 10.2), (16.6, 9.6, 1.2), bev=0.3)
    ball(p, k["luce"], (14.2, -3, Z - 15), (0.4, 1.4, 1.4), seg=8, ring=5)
    proiettili(p, [(9, 1.5, Z - 10.4), (13, 6.5, Z - 8), (14, 7.5, Z - 2), (11, 5.5, Z + 3)], 12)
    # maniglia sopra (si tiene con l'altra mano)
    tube(p, k["corpo"], [V(14, 0, Z + 8), V(18, 0, Z + 14), V(28, 0, Z + 14), V(31, 0, Z + 7)], 1.0, seg=7, n=16)
    return p


# ----------------------------------------------------------------------
CAT = {}
for _f, _fn in (("N", n_arma), ("O", o_arma), ("V", v_arma)):
    for _t in ("fucile", "mitra", "razzo", "cecchino", "pistola"):
        CAT["A%s_%s" % (_f, _t.capitalize())] = (lambda fn=_fn, t=_t: fn(t), 3600)
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart = a[0], os.path.abspath(a[1])
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for i, k in enumerate(CAT):
        row, col = "NOV".index(k[1]), i % 5
        IB.metti(k, ((col - 2) * 110, 0, -row * 36))
    for o in IB._obj.values():
        o.hide_render = True
    IB.photo(os.path.join(cart, "armi.png"), (0, 0, -36), 600, yaw=90.0, pitch=0, size=(2000, 760), lens=50, sky=(0.5, 0.52, 0.55), samples=24)
    for o in list(bpy.data.objects):
        if o.name.endswith("_c"):
            bpy.data.objects.remove(o)
    for j, k in enumerate(("AN_Fucile", "AO_Fucile", "AV_Fucile", "AV_Mitra")):
        IB.metti(k, (0, (j - 1.5) * 26, 0), (0, 0, 0))
    IB.photo(os.path.join(cart, "armi_lato.png"), (15, 0, 5), 200, yaw=25.0, pitch=30, size=(1800, 800), lens=40, sky=(0.5, 0.52, 0.55), samples=24)


if __name__ == "__main__":
    main()

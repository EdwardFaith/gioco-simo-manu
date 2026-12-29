# EYE IN THE SKY - (Claude di Manu) LE NAVI-CASA DELLE FAZIONI E LE NAVETTE (disegni "navi occhio", "navi angelo", "navi fnord").
# Misure vere (cm), X avanti (prua), Z su, Y a sinistra; lo stesso giro di Tools/interni_blender.py (modelli_lib).
# Terra/EyeShipLook.cpp li attacca alla nave-casa a cubetti (in volo la seguono, a terra restano fermi) e mette la navetta
# nell'hangar. I pezzi con un lato (ali, zampe, occhi laterali) sono fatti per il lato destro (+Y): l'altro e' lo specchio.
#   NAV_R_*: lo SQUALO dei Seguaci, rosso ferro e carne, il grande OCCHIO a prua, le ali a lama.
#   NAV_O_*: l'ANGELO dei Fedeli, marmo bianco e oro, gli ANELLI incisi che girano, le ali di piume di luce.
#   NAV_V_*: la MOSCA dei Fnord, corazza verde a piastre, gli OCCHI a nido d'ape, le ali trasparenti con le vene, le zampe.
# Uso: blender -b --factory-startup --python Tools/navi_blender.py -- foto|fbx <cartella> [R|O|V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy
import numpy as np

S = (1, -1)
M = IB.M
VETRO_R = Mat((1.0, 0.2, 0.12), 0.12, 0.0, glow=0.45)
VETRO_O = Mat((0.95, 0.72, 0.3), 0.08, 0.6, glow=0.25)
VETRO_V = Mat((0.25, 0.95, 0.45), 0.1, 0.0, glow=0.6)
ALA_V = Mat((0.55, 0.9, 0.7), 0.15, 0.0, glow=0.28, var=0.05)
VENA_V = Mat((0.12, 0.5, 0.22), 0.3, 0.1, glow=0.5)
PIASTRA_V = Mat((0.085, 0.165, 0.062), 0.33, 0.0, edge=(0.36, 0.52, 0.2), var=0.42, groove=0.7, crack=(0.05, 0.08, 0.04))   # la chitina dei Fnord (come VERDE in gundam_blender.py)
NERO = Mat((0.03, 0.03, 0.035), 0.4, 0.8, edge=(0.2, 0.2, 0.2), var=0.2)
CARNE = Mat((0.45, 0.1, 0.09), 0.5, 0.0, edge=(0.6, 0.25, 0.2), var=0.3, groove=0.6)
SCLERA = Mat((0.85, 0.75, 0.7), 0.3, 0.0, var=0.12)
GIALLO = Mat((0.9, 0.65, 0.1), 0.4, 0.3)


def occhio_rosso(p, c, r, look=(1, 0, 0)):
    """Un occhio rosso acceso: bianco, iride di fuoco a raggi, pupilla nera."""
    c = V(*c); d = unit(V(*look))
    ball(p, SCLERA, c, (r, r, r), seg=28, ring=16)
    ball(p, M["iride"], c + d * r * 0.8, (r * 0.3, r * 0.72, r * 0.72), seg=24, ring=12)
    ball(p, M["pupilla"], c + d * r * 0.98, (r * 0.14, r * 0.3, r * 0.3), seg=16, ring=8)
    u = unit(np.cross(d, V(0, 0, 1)) if abs(d[2]) < 0.9 else np.cross(d, V(0, 1, 0))); w = np.cross(d, u)
    for i in range(18):   # i raggi dell'iride
        a = i / 18 * 2 * PI
        q = u * math.cos(a) + w * math.sin(a)
        tube(p, M["rlux"], [c + d * r * 0.93 + q * r * 0.3, c + d * r * 0.86 + q * r * 0.55], r * 0.035, r * 0.02, 4, 4)


# ======================================================================
# ROSSI: lo squalo con l'occhio
# ======================================================================
def R_Occhio():
    """Il grande occhio a prua della nave-casa (origine: il centro dell'occhio, guarda +X; diametro ~3,6 m)."""
    p = Pezzo()
    occhio_rosso(p, (0, 0, 0), 150)
    # la palpebra corazzata a lamelle tutto intorno, coi rivetti accesi
    for k in range(3):
        band_ring(p, M["rosso"] if k != 1 else M["ferro"], (-30 - k * 34, 0, 0), 160 + k * 26, 44, 22, rot(90, 0, 0), 48)
    for i in range(12):
        a = i / 12 * 2 * PI
        ball(p, M["rlux"], (-8, math.cos(a) * 178, math.sin(a) * 178), (9, 9, 9), seg=8, ring=5)
        cyl(p, M["ferro"], (-120, math.cos(a) * 205, math.sin(a) * 205), (-200, math.cos(a) * 190, math.sin(a) * 190), 16, 12, 8)
    # le vene di carne che lo legano allo scafo
    for i in range(7):
        a = i / 7 * 2 * PI + 0.3
        tube(p, CARNE, [V(-60, math.cos(a) * 190, math.sin(a) * 190), V(-140, math.cos(a + 0.2) * 230, math.sin(a + 0.2) * 230), V(-230, math.cos(a + 0.1) * 200, math.sin(a + 0.1) * 200)], 16, 9, 8, 12, 5, 0.3)
    return p


def R_Ala():
    """L'ala a lama (lato destro, +Y). Origine: la radice sul fianco. Apertura ~8 m, spazzata all'indietro."""
    p = Pezzo()

    def wing(u, w):
        y = 40 + 780 * u
        lead = 260 - 520 * u ** 1.15
        trail = -260 - 260 * u
        x = lead + (trail - lead) * w
        z = 30 * u + 70 * u * u - 18 * math.sin(w * PI) * (1 - u)
        return V(x, y, z), V(0, 0, 1)
    grid_plate(p, M["rosso"], wing, 16, 8, 18, M["ferro"], 5)
    # le strisce nere e la nervatura in rilievo
    for k in range(4):
        u = 0.15 + k * 0.2
        a, _ = wing(u, 0.08); b, _ = wing(u + 0.08, 0.9)
        tube(p, NERO, [a + V(0, 0, 14), b + V(0, 0, 14)], 9, 5, 6, 6)
    a, _ = wing(0.0, 0.3); b, _ = wing(1.0, 0.25)
    tube(p, M["ferro"], [a + V(0, 0, 18), (a + b) / 2 + V(0, 0, 26), b + V(0, 0, 14)], 14, 6, 8, 14)
    # la luce rossa sulla punta e i due cannoncini sotto
    tip, _ = wing(1.0, 0.05)
    ball(p, M["rlux"], tip + V(10, 0, 6), (22, 12, 12), seg=10, ring=6)
    for y in (260, 480):
        cyl(p, M["ferro"], (60, y, -20), (320 - y * 0.25, y, -24), 11, 8, 10)
        cyl(p, M["rlux"], (320 - y * 0.25, y, -24), (326 - y * 0.25, y, -24), 6, 6, 8)
    # la pinna in piedi
    def fin(u, w):
        return V(-80 - 160 * u - 120 * w, 420 + 20 * u, 30 + 240 * u), V(0, 1, 0)
    grid_plate(p, M["rosso"], fin, 8, 5, 10, M["ferro"], 3)
    return p


def R_Motore():
    """Il motore di poppa (origine: la presa sullo scafo, ugello verso -X)."""
    p = Pezzo()
    cyl(p, M["rosso"], (60, 0, 0), (-260, 0, 0), 110, 130, 24)
    for x in (-40, -120, -200):
        band_ring(p, M["ferro"], (x, 0, 0), 128, 26, 14, rot(90, 0, 0), 40)
    cyl(p, M["ferro"], (-260, 0, 0), (-330, 0, 0), 132, 118, 24)
    cyl(p, M["fuoco"], (-326, 0, 0), (-332, 0, 0), 96, 96, 24)
    for i in range(8):   # le branchie accese
        a = i / 8 * 2 * PI
        box(p, M["rlux"], (-80, math.cos(a) * 112, math.sin(a) * 112), (120, 8, 10), rot(0, 0, math.degrees(a)), 0.3)
    return p


def R_Navetta():
    """La navetta rossa (dentro l'hangar): uno squaletto con l'occhio. ~5,2 m. Origine: sotto, al centro dei pattini."""
    p = Pezzo()
    loft(p, M["rosso"], spline([V(-260, 0, 120), V(-60, 0, 132), V(160, 0, 118), V(270, 0, 96)], 14),
         [(55, 62), (70, 78), (80, 86), (84, 90), (82, 88), (76, 82), (68, 74), (58, 62), (48, 50), (36, 38), (24, 24), (10, 10), (4, 4), (2, 2)], (0, 0, 1), 20, 2.6)
    occhio_rosso(p, (205, 0, 92), 46)
    band_ring(p, M["ferro"], (192, 0, 92), 52, 16, 10, rot(90, 0, 0), 32)
    for s in S:
        occhio_rosso(p, (120, s * 70, 70), 13, (0.6, s * 0.8, 0))
        occhio_rosso(p, (40, s * 58, 165), 10, (0.5, s * 0.4, 0.7))
        # le alette a lama
        def wing(u, w, s=s):
            y = s * (60 + 300 * u); x = 40 - 210 * u - 160 * w * (1 - 0.3 * u)
            return V(x, y, 110 + 50 * u), V(0, 0, 1)
        grid_plate(p, M["rosso"], wing, 10, 6, 10, M["ferro"], 3)
        tip, _ = wing(1, 0)
        ball(p, M["rlux"], tip, (12, 8, 8), seg=8, ring=5)
        cyl(p, M["ferro"], (-150, s * 48, 108), (-300, s * 48, 108), 26, 30, 14)
        cyl(p, M["fuoco"], (-300, s * 48, 108), (-306, s * 48, 108), 20, 20, 14)
        for x in (150, -150):   # i pattini
            cyl(p, M["ferro"], (x, s * 40, 70), (x, s * 52, 6), 6, 6, 8)
        box(p, NERO, (0, s * 52, 4), (360, 18, 8), bev=0.3)
        cyl(p, M["ferro"], (140, s * 30, 52), (300, s * 30, 52), 7, 5, 8)   # i cannoncini
        for k in range(4):   # le branchie
            box(p, M["rlux"], (60 - k * 22, s * 80, 112), (8, 6, 36), rot(0, 0, s * 10), 0.3)
    # la pinna dorsale e la cupola scura
    def fin(u, w):
        return V(-40 - 120 * u - 90 * w, 0, 190 + 110 * u), V(0, 1, 0)
    grid_plate(p, M["rosso"], fin, 6, 4, 8, M["ferro"], 2)
    ball(p, Mat((0.12, 0.02, 0.02), 0.1, 0.4, glow=0.15), (90, 0, 178), (70, 32, 22), seg=16, ring=8)
    return p


# ======================================================================
# ORO: l'angelo bianco e oro
# ======================================================================
def O_Anello():
    """L'anello inciso che gira attorno allo scafo (asse X, origine al centro; raggio ~5,6 m)."""
    p = Pezzo()

    def eye(p, c, d, z):
        ball(p, M["bianco"], c, (16, 16, 16), seg=10, ring=6)
        ball(p, M["azzurro"], c + d * 12, (6, 8, 8), seg=8, ring=5)
    band_ring(p, M["oro"], (0, 0, 0), 560, 70, 26, rot(90, 0, 0), 96, 12, eye)
    band_ring(p, M["oro"], (-60, 0, 0), 520, 22, 12, rot(90, 0, 0), 80)
    band_ring(p, M["luce"], (32, 0, 0), 548, 8, 4, rot(90, 0, 0), 80)
    for i in range(24):   # le rune incise
        a = i / 24 * 2 * PI + 0.13
        box(p, M["luce"], (0, math.cos(a) * 588, math.sin(a) * 588), (40, 10, 26), rot(0, 0, math.degrees(a) + 90), 0.3)
    return p


def O_AlaLuce():
    """L'ala di piume di luce (lato destro). Origine: la spalla. Apertura ~10 m, alzata."""
    p = Pezzo()
    # l'osso d'oro dell'ala
    bone = [V(0, 40, 0), V(-60, 300, 160), V(-200, 600, 300), V(-420, 900, 340)]
    tube(p, M["oro"], bone, 22, 8, 10, 24)
    tube(p, M["marmo"], [b + V(0, 0, -14) for b in bone[:3]], 16, 10, 10, 16)
    P = spline(bone, 18)
    for i in range(18):   # le remiganti: lunghe piume che scendono all'indietro
        u = i / 17
        root = P[min(17, i)]
        L = 320 + 380 * math.sin(u * PI * 0.85)
        d = unit(V(-0.9 - 0.4 * u, 0.25 + 0.35 * u, -0.55 + 0.25 * u))
        tip = root + d * L
        side = unit(np.cross(d, V(0, 0, 1)))
        def feather(uu, w, root=root, tip=tip, side=side, L=L):
            width = 95 * math.sin(min(1, uu * 2.0) * PI * 0.5) * (1 - uu * 0.55)
            return root + (tip - root) * uu + side * (w - 0.5) * width * 2, unit(np.cross(tip - root, side))
        grid_plate(p, M["piuma"], feather, 8, 3, 3)
        tube(p, M["oro"], [root, tip], 2.4, 1, 4, 6)
    for i in range(10):   # le copritrici, piu' corte
        root = P[1 + i]
        tip = root + V(-160, 40, -40)
        box(p, M["luce"], (root + tip) / 2, (220, 90, 5), rot(-10, -20, 0), 0.5)
    for k in range(6):   # le scintille
        ball(p, M["luce"], P[3 * k] + V(-30, 20, 40), (10, 10, 10), seg=8, ring=5)
    return p


def O_Motore():
    p = Pezzo()
    cyl(p, M["marmo"], (80, 0, 0), (-200, 0, 0), 96, 110, 24)
    band_ring(p, M["oro"], (40, 0, 0), 104, 28, 12, rot(90, 0, 0), 40)
    band_ring(p, M["oro"], (-150, 0, 0), 114, 30, 12, rot(90, 0, 0), 40)
    cyl(p, M["oro"], (-200, 0, 0), (-260, 0, 0), 112, 96, 24)
    cyl(p, M["luce"], (-256, 0, 0), (-262, 0, 0), 84, 84, 24)
    for i in range(6):
        a = i / 6 * 2 * PI
        tube(p, M["oro"], [V(60, math.cos(a) * 100, math.sin(a) * 100), V(-80, math.cos(a + 0.4) * 112, math.sin(a + 0.4) * 112), V(-200, math.cos(a) * 112, math.sin(a) * 112)], 5, 5, 6, 10)
    return p


def O_Navetta():
    """La navetta d'avorio con l'anello e le alette di luce. ~5 m. Origine: sotto, al centro."""
    p = Pezzo()
    loft(p, M["marmo"], spline([V(-250, 0, 112), V(-40, 0, 128), V(180, 0, 116), V(280, 0, 96)], 12),
         [(50, 56), (66, 70), (74, 78), (76, 80), (72, 76), (64, 68), (54, 56), (42, 44), (30, 30), (18, 18), (8, 8), (3, 3)], (0, 0, 1), 18, 2.3)
    ball(p, VETRO_O, (110, 0, 170), (96, 34, 30), seg=18, ring=8)
    tube(p, M["oro"], [V(30, 0, 196), V(110, 0, 204), V(190, 0, 186)], 5, 3, 6, 10)
    band_ring(p, M["oro"], (-30, 0, 118), 150, 24, 10, rot(90, 0, 0), 56, 6, None)
    band_ring(p, M["oro"], (-60, 0, 118), 130, 12, 6, rot(90, 0, 0), 48)
    for s in S:
        def wing(u, w, s=s):
            y = s * (60 + 280 * u); x = 70 - 220 * u - 130 * w * (1 - 0.5 * u)
            return V(x, y, 118 + 40 * u), V(0, 0, 1)
        grid_plate(p, M["marmo"], wing, 10, 6, 9, M["oro"], 3)
        for k in range(5):
            box(p, M["piuma"], (-120 - k * 36, s * (230 + k * 26), 160 + k * 10), (170, 12, 4), rot(0, s * (58 + k * 7)), 0.4)
        cyl(p, M["oro"], (-180, s * 46, 112), (-290, s * 46, 112), 26, 30, 14)
        cyl(p, M["luce"], (-290, s * 46, 112), (-296, s * 46, 112), 20, 20, 14)
        cyl(p, M["oro"], (120, s * 36, 84), (300, s * 36, 84), 5, 3, 8)
        for x in (150, -140):
            cyl(p, M["oro"], (x, s * 44, 80), (x, s * 54, 6), 5, 5, 8)
        box(p, M["oro"], (0, s * 54, 4), (340, 14, 8), bev=0.3)
    return p


# ======================================================================
# FNORD: la mosca corazzata
# ======================================================================
def faccette(p, c, r, look, mat_on=None, mat_off=None, n=11, ghiera=True):
    """Un occhio a nido d'ape: tante faccette esagonali su una cupola, accese a caso."""
    c = V(*c); d = unit(V(*look)); E = V(*np.broadcast_to(r, 3)); r = float(E.mean())   # E: anche un occhio ovale
    ball(p, NERO, c, E * 0.97, seg=24, ring=14)
    u = unit(np.cross(d, V(0, 0, 1))); w = np.cross(d, u)
    if w[2] < 0:
        u, w = -u, -w
    rng = np.random.default_rng(7)
    # Come l'occhio di una libellula: lenti fitte, scure e lucide, bruno-rosse in alto e verde smeraldo in basso, con le bande;
    # la luce e' dentro (il punto acceso che ti guarda, e qualche lente qua e la'). Prima erano perline turchesi tutte accese.
    m2 = n * 1.45; tmax = math.radians(98); passo = tmax / m2; R0 = passo * 0.60 * r
    alto, basso = V(0.17, 0.055, 0.018), V(0.018, 0.13, 0.055)
    lenti = {}
    def lente(k, g):
        if (k, g) not in lenti:
            lenti[(k, g)] = Mat(tuple(basso + (alto - basso) * (k / 5.0)), 0.08, 0.0, glow=(0.0, 0.10, 0.45)[g], var=0.10, groove=0.1) if g < 2 else Mat((0.35, 0.95, 0.35), 0.08, 0.0, glow=0.55, var=0.05)
        return lenti[(k, g)]
    N = int(m2) + 2
    for i in range(-N, N + 1):
        for j in range(-N, N + 1):
            x = (i + 0.5 * (j % 2)) / m2; y = j * 0.866 / m2
            ro = math.hypot(x, y)
            if ro > 1.0:
                continue
            t = ro * tmax; f = math.atan2(y, x)
            q = unit(d * math.cos(t) + (u * math.cos(f) + w * math.sin(f)) * math.sin(t))
            k = int(np.clip(round((0.5 + 0.62 * y + 0.10 * math.sin(y * 17.0)) * 5), 0, 5))
            pupilla = math.hypot(x - 0.05, y - 0.02)
            g = 2 if pupilla < 0.085 or rng.random() < 0.012 else (1 if pupilla < 0.30 or rng.random() < 0.10 else 0)
            a1 = unit(np.cross(w, q)) if abs(np.dot(w, q)) < 0.95 else unit(np.cross(q, u)); a2 = np.cross(q, a1)
            ball(p, lente(k, g), c + q * E * 0.985, (r * 0.050, R0, R0), R=np.column_stack([q, a2, a1]), seg=6, ring=3)
    if ghiera: band_ring(p, PIASTRA_V, c - d * r * 0.25, r * 0.98, r * 0.22, r * 0.12, np.column_stack([u, w, d]), 40)


def V_Occhio():
    """L'occhio composto (lato destro), origine al centro, guarda avanti e di lato. Raggio ~1,7 m."""
    p = Pezzo()
    faccette(p, (0, 0, 0), 170, (0.75, 0.66, 0.05), VETRO_V, Mat((0.06, 0.25, 0.1), 0.2, 0.1, glow=0.25), 13)
    return p


def V_Ala():
    """L'ala trasparente con le vene (lato destro). Origine: l'attacco sul dorso. Lunga ~9 m, all'indietro e in su."""
    p = Pezzo()

    def wing(u, w):
        L = 900
        x = -L * u * 0.82 + 60 * math.sin(w * PI)
        y = 60 + L * u * 0.45 + (w - 0.5) * 300 * math.sin(min(1, u * 1.3) * PI * 0.6) * (1.15 - u * 0.6)
        z = 80 + 220 * u
        return V(x, y, z), V(0.1, -0.4, 0.9)
    grid_plate(p, ALA_V, wing, 18, 9, 3, VENA_V, 4)
    for k in range(7):   # le vene lungo l'ala e le traverse
        w = (k + 0.5) / 7
        pts = [wing(u, w)[0] + V(0, 0, 4) for u in (0.03, 0.3, 0.6, 0.95)]
        tube(p, VENA_V, pts, 3.2, 1.4, 5, 16)
    for k in range(9):
        u = 0.1 + k * 0.1
        tube(p, VENA_V, [wing(u, 0.05)[0] + V(0, 0, 4), wing(u + 0.03, 0.5)[0] + V(0, 0, 5), wing(u, 0.95)[0] + V(0, 0, 4)], 2.0, 2.0, 4, 8)
    # l'attacco meccanico
    cyl(p, PIASTRA_V, (0, 0, 0), (0, 40, 70), 60, 40, 16)
    band_ring(p, NERO, (0, 30, 60), 46, 18, 10, rot(-30, 0, 0), 24)
    ball(p, M["vlux"], (0, 44, 76), (22, 22, 22), seg=12, ring=8)
    return p


def V_Zampa():
    """La zampa col pattino (lato destro). Origine: l'anca sotto la pancia. Arriva giu' di ~3 m."""
    p = Pezzo()
    hip, knee, foot = V(0, 0, 0), V(40, 160, 40), V(60, 220, -290)
    tube(p, PIASTRA_V, [hip, (hip + knee) / 2 + V(0, 0, 30), knee], 34, 26, 10, 10, 4, 0.2)
    tube(p, NERO, [knee, (knee + foot) / 2 + V(10, 10, 20), foot], 24, 16, 10, 10, 5, 0.25)
    ball(p, PIASTRA_V, knee, (38, 38, 38), seg=14, ring=8)
    ball(p, M["vlux"], knee + V(0, 30, 10), (12, 12, 12), seg=8, ring=5)
    box(p, NERO, foot + V(0, 0, -8), (200, 40, 16), bev=0.35)
    box(p, PIASTRA_V, foot + V(90, 0, 0), (40, 36, 24), bev=0.35)
    return p


def V_Motore():
    """Il reattore laterale con la turbina accesa (origine: la presa, ugello a -X)."""
    p = Pezzo()
    cyl(p, PIASTRA_V, (100, 0, 0), (-240, 0, 0), 100, 112, 24)
    for x in (60, -40, -140):
        band_ring(p, NERO, (x, 0, 0), 110, 22, 12, rot(90, 0, 0), 40)
    cyl(p, NERO, (104, 0, 0), (110, 0, 0), 92, 92, 24)
    for i in range(12):   # la turbina davanti
        a = i / 12 * 2 * PI
        box(p, M["ferro"], (112, math.cos(a) * 46, math.sin(a) * 46), (6, 12, 80), rot(0, 0, math.degrees(a)), 0.3)
    ball(p, M["vlux"], (118, 0, 0), (14, 26, 26), seg=12, ring=8)
    cyl(p, M["vlux"], (-240, 0, 0), (-246, 0, 0), 86, 86, 24)
    for x in (20, -100):
        box(p, GIALLO, (x, 0, 112), (40, 20, 6), bev=0.3)
    return p


def V_Navetta():
    """La navetta-mosca: corpo a piastre, due grandi occhi, ali, sei zampette coi pattini. ~4,6 m. Origine: sotto i pattini."""
    p = Pezzo()
    loft(p, PIASTRA_V, spline([V(-230, 0, 150), V(-60, 0, 160), V(120, 0, 150), V(200, 0, 140)], 12),
         [(70, 74), (86, 90), (92, 96), (94, 98), (92, 96), (86, 90), (78, 80), (68, 70), (56, 58), (44, 44), (30, 30), (12, 12)], (0, 0, 1), 18, 3.2)
    for s in S:
        faccette(p, (190, s * 52, 152), 62, (0.7, s * 0.7, 0.05), VETRO_V, Mat((0.06, 0.25, 0.1), 0.2, 0.1, glow=0.25), 7)
        # le ali
        def wing(u, w, s=s):
            x = -40 - 380 * u * 0.85 + 30 * math.sin(w * PI)
            y = s * (60 + 160 * u + (w - 0.5) * 120 * math.sin(min(1, u * 1.3) * PI * 0.6))
            return V(x, y, 250 + 120 * u), V(0, 0, 1)
        grid_plate(p, ALA_V, wing, 10, 5, 2, VENA_V, 2)
        # le zampette coi pattini
        for k, x in enumerate((110, 10, -90)):
            knee = V(x + 20, s * 110, 110)
            tube(p, NERO, [V(x, s * 60, 110), knee], 10, 8, 8, 6)
            tube(p, NERO, [knee, V(x + 30, s * 110, 10)], 8, 6, 8, 6)
        box(p, NERO, (10, s * 110, 4), (300, 22, 8), bev=0.3)
        # i reattori ai lati e i cannoni sotto
        cyl(p, PIASTRA_V, (-40, s * 100, 140), (-220, s * 100, 140), 36, 40, 16)
        cyl(p, M["vlux"], (-220, s * 100, 140), (-226, s * 100, 140), 28, 28, 16)
        cyl(p, NERO, (80, s * 32, 70), (290, s * 32, 70), 9, 7, 10)
        for k in range(3):
            box(p, GIALLO, (-60 + k * 50, s * 92, 182), (30, 6, 6), bev=0.3)
    for s in S:   # le antenne
        tube(p, NERO, [V(200, s * 20, 210), V(250, s * 40, 280), V(300, s * 60, 300)], 3, 2, 5, 8)
    return p


CAT = {
    "NAV_R_Occhio": (R_Occhio, 14000), "NAV_R_Ala": (R_Ala, 6000), "NAV_R_Motore": (R_Motore, 6000), "NAV_R_Navetta": (R_Navetta, 20000),
    "NAV_O_Anello": (O_Anello, 12000), "NAV_O_AlaLuce": (O_AlaLuce, 12000), "NAV_O_Motore": (O_Motore, 6000), "NAV_O_Navetta": (O_Navetta, 12000),
    "NAV_V_Occhio": (V_Occhio, 32000), "NAV_V_Ala": (V_Ala, 8000), "NAV_V_Zampa": (V_Zampa, 4000), "NAV_V_Motore": (V_Motore, 6000), "NAV_V_Navetta": (V_Navetta, 25000),
}
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, scelte = a[0], os.path.abspath(a[1]), a[2:]
    clear()
    ks = [k for k in CAT if not scelte or k[4] in scelte]
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in ks], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for i, k in enumerate(ks):
        IB.metti(k, ((i // 4) * -1600, ((i % 4) - 1.5) * 1700, 0))
    for o in IB._obj.values():
        o.hide_render = True
    IB.photo(os.path.join(cart, "navi_%s.png" % "".join(scelte or ["tutte"])), (-1600, 0, 200), 5200, yaw=30.0, pitch=20, size=(1800, 1100), lens=40, sky=(0.35, 0.37, 0.4), samples=24)


if __name__ == "__main__":
    main()

# EYE IN THE SKY - (Claude di Manu) LA CABINA DI GUIDA (Terra/EyeCockpit), una per fazione, al posto delle scatole a cubetti.
#   CAB_<R|O|V>_Base     sedile, cruscotto, consolle, pedali, tubi (origine sul pavimento sotto il sedile, X avanti)
#   CAB_<R|O|V>_Cloche   la leva (origine sul perno)        CAB_<R|O|V>_Manetta  il gas (origine sul perno)
#   CAB_<R|O|V>_Telaio   i montanti del vetro (solo nella navetta: lo scafo attorno, da dentro, non si disegna)
# Gli schermi e le spie li mette il gioco (si accendono col pilota): qui ci sono le loro cornici.
# Uso: blender -b --factory-startup --python Tools/cabina_blender.py -- <cartella fbx> [foto.png]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import gundam_blender as GB
import velivoli_blender as VB
from modelli_lib import *

M, NERO, SY = IB.M, GB.NERO, (-1, 1)
PELLE = {"R": Mat((0.075, 0.022, 0.02), 0.8, 0.0, edge=(0.17, 0.07, 0.06), var=0.3, groove=0.5),
         "O": Mat((0.5, 0.42, 0.3), 0.82, 0.0, edge=(0.7, 0.62, 0.48), var=0.2, groove=0.4),
         "V": Mat((0.06, 0.07, 0.035), 0.8, 0.0, edge=(0.15, 0.18, 0.08), var=0.35, groove=0.5)}
BORDO = {"R": M["rosso"], "O": M["oro"], "V": M["ferro"]}
CH = Mat((0.125, 0.165, 0.088), 0.30, 0.0, edge=(0.42, 0.50, 0.28), var=0.30, groove=0.7)     # la chitina dei Fnord
CORPO = {"R": M["ferro"], "O": M["marmo"], "V": CH}   # (era il verde liscio della vernice: una lastra di plastica)
GOMMA = Mat((0.30, 0.09, 0.07), 0.38, 0.0, edge=(0.5, 0.2, 0.15), var=0.35, groove=0.8)    # la carne della guaina
def A(p, f, c, size, R=None, bev=0.12, mat=None):
    """Le lastre della cabina: per i Fnord sono gusci di chitina con le creste, non pannelli verniciati."""
    if f != "V" or mat == "joint": return GB.A(p, f, c, size, R=R, bev=bev, **({"mat": mat} if mat else {}))
    cuscino(p, CH, c, size, R=R, exp=6.0); i = int(np.argmax(size)); j = int(np.argmin(size)); k = 3 - i - j; Rm = np.eye(3) if R is None else np.asarray(R)
    e = np.eye(3)
    for s in (-1, 1):
        for t in np.arange(-0.4, 0.41, 0.2):
            o = V(*c) + Rm @ (e[i] * size[i] * t); tube(p, CH, [o + Rm @ (e[k] * size[k] * u + e[j] * s * size[j] * (0.5 - 0.16 * (2 * u) ** 4)) for u in (-0.46, -0.25, 0, 0.25, 0.46)], size[i] * 0.03, size[i] * 0.03, 8, 16)


SPIA = {"R": M["rlux"], "O": M["luce"], "V": M["vlux"]}


CX, CY, CZ = 54, 17, 84   # il perno di cloche (destra) e manetta (sinistra): lo stesso punto sta in Terra/EyeCockpit.h (GripAt)


def viti(p, pts, r=0.9, d=(0, 0, 1)):
    d = V(*d)
    for q in pts: cyl(p, M["ferro"], V(*q) - d * 0.3, V(*q) + d * 0.55, r, r * 0.85, 8, 0.2)


def Schiena(p, f, q, R):
    """IL RETRO DELLO SCHIENALE: chi entra in plancia (e chi si risveglia sulla nave) ce l'ha davanti agli occhi, ed era una lastra liscia.
    q = dal sistema dello schienale al mondo (x < 0 = verso chi guarda da dietro, z = altezza), R = la sua inclinazione."""
    C, B, L, S = (CH if f == "V" else CORPO[f]), BORDO[f], PELLE[f], SPIA[f]; Fe = M["ferro"]
    # il guscio sagomato: stretto in vita, largo alle spalle, che sale nel poggiatesta
    Z = (-6, 4, 18, 34, 52, 68, 80, 88, 96, 105, 110); W = (19, 23, 25, 27, 29, 28.5, 24, 19, 17.5, 16.5, 11); D = (4, 5.4, 5, 4.6, 5.4, 6.4, 5.6, 4.4, 4.6, 4.4, 2.6)
    ox = (-9, -9.6, -9.4, -9.2, -10, -10.8, -10.4, -10, -10.4, -10.4, -9.4)
    loft(p, C, [q(ox[k], 0, Z[k]) for k in range(11)], [(W[k], D[k]) for k in range(11)], ref=(0, 1, 0), seg=44, exp=3.6)
    def w(z): return float(np.interp(z, Z, W))
    def dietro(z): return float(np.interp(z, Z, [a - b for a, b in zip(ox, D)]))      # la x della faccia dietro
    Rd = R @ rot(0, 180, 0)
    if f == "R":
        # la spina di ferro a vertebre, i pistoni, il pacco batteria, i cavi, le griglie roventi
        for k in range(11):
            z = 2 + k * 8.1; box(p, Fe if k % 2 else NERO, q(dietro(z) - 2.2, 0, z), (5.4, 13 - abs(k - 5) * 0.6, 6.6), R=R, bev=0.3)
            box(p, B, q(dietro(z) - 4.9, 0, z), (1.4, 5, 2.6), R=R, bev=0.35)
        for s in SY:
            for a, b, r in ((6, 38, 2.9), (38, 70, 1.7)): cyl(p, Fe if r < 2 else NERO, q(dietro(a) - 3.4, s * 13, a), q(dietro(b) - 3.4, s * 14.5, b), r, r, 18)
            for z in (6, 37, 70): box(p, Fe, q(dietro(z) - 2.4, s * (13 + z * 0.02), z), (5.6, 7.4, 4.4), R=R, bev=0.3)
            box(p, NERO, q(dietro(27) - 0.6, s * 21, 26), (3.4, 7.6, 30), R=R, bev=0.25)
            for k in range(7): box(p, Fe, q(dietro(27) - 2.6, s * 21, 14 + k * 4), (1.6, 7.4, 1.5), R=R @ rot(24, 0, 0), bev=0.3)
            box(p, S, q(dietro(27) - 1.9, s * 21, 26), (0.9, 5.4, 25), R=R, bev=0.2)
            box(p, C, q(dietro(58) - 1.6, s * 22, 57), (4, 9.6, 20), R=R, bev=0.25); box(p, B, q(dietro(58) - 3.8, s * 22, 63), (0.9, 7, 2), R=R, bev=0.3)
            viti(p, [q(dietro(z) - 3.4, s * y, z) for z in (50, 58, 65) for y in (19, 25.4)], 0.75, Rd @ V(1, 0, 0))
            for k in range(3): tube(p, (NERO, M["rosso"], NERO)[k], [q(dietro(74) - 1.4, s * (7 + k * 2.2), 78), q(dietro(60) - 5.6, s * (9.6 + k * 1.6), 58), q(dietro(30) - 6 - k, s * (8.6 + k * 1.2), 28), q(dietro(4) - 3, s * (10 + k * 2), 1), V(-34, s * (13 + k * 3), 20), V(-22, s * (16 + k * 3), 2)], 1.25, 1.25, 10, 46, ridges=0 if k == 1 else 40)
        for r, m, t in ((10.4, Fe, 2.6), (7, B, 1.8)): band_ring(p, m, q(dietro(92) - 1.4, 0, 94), r, 2.6, t, R=R @ rot(90, 0, 0), seg=40)      # l'Occhio sul poggiatesta
        ball(p, NERO, q(dietro(92) + 0.6, 0, 94), 6.4, seg=26, ring=16); ball(p, S, q(dietro(92) - 4.4, 0, 94), 2.5, seg=18, ring=12)
        viti(p, [q(dietro(92) - 1.6, 12.4 * math.cos(a), 94 + 12.4 * math.sin(a)) for a in np.arange(8) * PI / 4 + PI / 8], 0.8, Rd @ V(1, 0, 0))
    elif f == "O":
        # le ali chiuse sullo schienale: tre file di penne di marmo col filo d'oro; al centro la colonna scanalata, sopra l'aureola
        for s in SY:
            def ala(y): return 40 + 1.62 * y - 0.0125 * y * y            # il bordo d'attacco: dal fianco della colonna sale verso la spalla
            for riga, (giu, lung, n) in enumerate(((0, 23, 8), (13, 28, 8), (27, 30, 8))):
                for k in range(n):
                    y = 6.4 + k * 20.5 / (n - 1); z0 = ala(y) - giu; a = math.radians(6 + k * 7.0); ln = lung * (0.82 + 0.05 * k); xb = dietro(max(z0, 0)) - 4.2 + riga * 1.1
                    pts = [q(xb + 0.8, s * y, z0 + 4), q(xb - 0.7, s * (y + math.sin(a) * ln * 0.35), z0 - math.cos(a) * ln * 0.35), q(xb - 0.3, s * (y + math.sin(a) * ln * 0.72), z0 - math.cos(a) * ln * 0.72), q(xb + 1.4, s * (y + math.sin(a) * ln), z0 - math.cos(a) * ln)]
                    loft(p, C, spline(pts, 12), [(2.5 * min(1, 0.55 + u * 1.6) * min(1, (1.04 - u) * 2.6), 0.8 * min(1, (1.08 - u) * 3)) for u in np.linspace(0, 1, 12)], ref=(0, 1, 0), seg=14, exp=2.6)
                    tube(p, B, [V(*t) + Rd @ V(0.9, 0, 0) for t in pts], 0.40, 0.2, 6, 14)
            tube(p, B, [q(dietro(max(ala(y), 0)) - 5.4 + (y > 26) * 2, s * y, ala(y) + 3) for y in (5, 11, 17, 23, 29)], 1.5, 2.3, 12, 26, ridges=16)
            ball(p, B, q(dietro(80) - 1.4, s * 29.6, ala(29.6) + 3.6), 3.1, seg=18, ring=12)
        for k in range(5): a = (k - 2) * 1.9; tube(p, C, [q(dietro(2) - 1.4, a, 0), q(dietro(40) - 4.6, a, 38), q(dietro(74) - 3.4, a, 74)], 1.15, 1.15, 10, 20)
        for z in (3, 20, 37, 54, 74): box(p, B, q(dietro(z) - (2.4 if z < 10 else 4.0), 0, z), (4.4, 12.4, 2.6), R=R, bev=0.35)
        band_ring(p, B, q(dietro(92) - 2.4, 0, 95), 14, 3, 1.8, R=R @ rot(90, 0, 0), seg=56); band_ring(p, S, q(dietro(92) - 2.4, 0, 95), 11.6, 0.9, 0.9, R=R @ rot(90, 0, 0), seg=56)
        for k in range(16):
            a = k * PI / 8; r1 = 21 if k % 2 == 0 else 18; loft(p, B, [q(dietro(92) - 2.4, r * math.cos(a), 95 + r * math.sin(a)) for r in (15, 17.4, r1)], [(1.0, 1.0), (0.8, 0.8), (0.15, 0.15)], ref=(1, 0, 0), seg=8)
        ball(p, C, q(dietro(92) - 0.4, 0, 95), 7, seg=28, ring=16); ball(p, B, q(dietro(92) - 4.8, 0, 95), 3.7, seg=20, ring=12); ball(p, NERO, q(dietro(92) - 7.2, 0, 95), 1.9, seg=16, ring=10)
    else:
        # il dorso di un insetto: vertebre d'osso, costole di chitina che abbracciano il guscio, uova che brillano tra una costola e l'altra, tendini
        Os = M["osso"]
        for k in range(12):
            z = 0 + k * 8.4; g = 1 - abs(k - 6) * 0.055; ball(p, Os, q(dietro(z) - 1.8, 0, z), (4.6 * g, 6 * g, 3.7), R=R, seg=20, ring=12)
            loft(p, CH, [q(dietro(z) - 4, 0, z + 1), q(dietro(z) - 8 * g, 0, z - 1.5), q(dietro(z) - 11.5 * g, 0, z - 6.4)], [(1.9 * g, 1.7 * g), (1.3 * g, 1.2 * g), (0.12, 0.12)], ref=(0, 1, 0), seg=12)
        for s in SY:
            for k in range(8):
                z = 5 + k * 9.6; ww = w(z)
                tube(p, CH, [q(dietro(z) - 2, s * 4, z), q(dietro(z) - 5.2, s * ww * 0.45, z + 3.4), q(dietro(z) - 3.6, s * ww * 0.86, z + 3.0), q(dietro(z) + 4, s * (ww + 1.6), z - 1), q(-3, s * (ww - 1.5), z - 4.4)], 2.3, 0.9, 12, 26)
            for k in range(7):
                z = 10.4 + k * 9.6; ww = w(z)
                for y, r in ((0.36 + 0.05 * (k % 2), 2.5), (0.66 - 0.04 * (k % 2), 1.9)): ball(p, S, q(dietro(z) - 0.2, s * ww * y, z), (r * 0.9, r, r * 1.25), R=R, seg=16, ring=10)
            for k in range(3): tube(p, GOMMA, [q(dietro(86) - 1, s * (5 + k * 3), 90), q(dietro(70) - 5.6, s * (8 + k * 4.4), 66), q(dietro(38) - 6, s * (6.4 + k * 3), 34), q(dietro(4) - 3, s * (9 + k * 2.6), 0), V(-36, s * (14 + k * 3), 22), V(-20, s * (17 + k * 3), 2)], 1.0, 1.5, 9, 44, ridges=26)
            loft(p, CH, [q(-10, s * 14, 100), q(-13, s * 21, 108), q(-12, s * 24, 119), q(-7, s * 21, 128)], [(3.4, 3.0), (2.8, 2.4), (1.8, 1.5), (0.15, 0.15)], ref=(1, 0, 0), seg=14)      # le corna del trono
        for a, r in ((0, 3.6), (1, 2.4), (-1, 2.4)): ball(p, S, q(dietro(94) - 1.4, a * 7.4, 96 - abs(a) * 3), (r * 0.8, r, r), R=R, seg=18, ring=12)


def Base(f):
    p = Pezzo(); L, C, B = PELLE[f], CORPO[f], BORDO[f]
    # il sedile: la colonna ammortizzata, la conca, i cuscini cuciti, le cinture
    cyl(p, M["ferro"], (-2, 0, 0), (-2, 0, 5), 24, 21, 28); cyl(p, NERO, (-2, 0, 4), (-2, 0, 40), 9, 9, 20)
    for k in range(7): band_ring(p, M["ferro"], (-2, 0, 10 + k * 4), 11.5, 2, 1.6, seg=28)
    box(p, C, (-3, 0, 41), (54, 56, 6), bev=0.4)
    for k in range(4): cuscino(p, L, (17 - k * 12.4, 0, 48), (12.6, 42, 9))
    for s in SY: cuscino(p, L, (-2, s * 24.5, 51), (50, 8, 12))
    R = rot(12, 0, 0); o = V(-24, 0, 50)
    def q(x, y, z): return o + R @ V(x, y, z)
    Schiena(p, f, q, R)
    for k in range(6): cuscino(p, L, q(-3, 0, 9 + k * 12.6), (9, 38, 12.8), R=R)
    for s in SY:
        cuscino(p, L, q(1, s * 23.5, 40), (12, 9, 74), R=R)
        tube(p, B, [q(-8, s * 29, 4), q(-7, s * 30, 40), q(-9, s * 27, 82), q(-10, s * 15, 104)], 2.2, 2, 10, 16)
        tube(p, NERO, [q(3, s * 9, 84), q(6.2, s * 9, 60), q(5.6, s * 11, 30), q(4, s * 17, 6)], 2.4, 2.4, 6, 14)   # le cinture
        box(p, M["ferro"], q(6.6, s * 9.4, 52), (2, 6.4, 5), R=R, bev=0.3)
        box(p, C, (8, s * 32, 62), (46, 6, 8), bev=0.35); cuscino(p, L, (4, s * 32, 67.4), (36, 9.5, 5))
        tube(p, M["ferro"], [V(-12, s * 32, 60), V(-14, s * 30, 46), V(-8, s * 27, 41)], 2.6, 2.6, 10, 10)
    cuscino(p, L, q(-4, 0, 94), (11, 31, 20), R=R)
    # i pedali
    for s in SY:
        box(p, M["ferro"], (74, s * 15, 14), (3, 13, 20), R=rot(-32, 0, 0), bev=0.25)
        for k in range(4): box(p, NERO, V(72.4, s * 15, 14) + rot(-32, 0, 0) @ V(-0.6, 0, -7 + k * 4.6), (1.4, 12, 1.6), R=rot(-32, 0, 0), bev=0.3)
        tube(p, M["ferro"], [V(75, s * 15, 8), V(84, s * 15, 4), V(92, s * 15, 8)], 2, 2, 8, 8)
    # il cruscotto: la pancia sagomata, il piano inclinato con le cornici degli schermi, la palpebra
    A(p, f, (106, 0, 31), (34, 140, 60), bev=0.12, mat="joint")
    for y, w in ((-47, 42), (0, 46), (47, 42)): A(p, f, (87, y, 32), (7, w, 48), R=rot(8, 0, 0), bev=0.25)
    T = rot(38, 0, 0); t0 = V(90, 0, 68)
    def z(x, y, h): return t0 + T @ V(x, y, h)
    box(p, NERO, z(0, 0, -1), (42, 138, 6), R=T, bev=0.3)
    for y, w, d in ((0, 40, 26), (-46, 34, 24), (46, 34, 24)):   # le cornici
        for s in SY:
            box(p, B, z(s * (d / 2 + 1.6), y, 3), (3, w + 6, 3.4), R=T, bev=0.35); box(p, B, z(0, y + s * (w / 2 + 1.6), 3), (d, 3, 3.4), R=T, bev=0.35)
        viti(p, [z(a * (d / 2 + 1.6), y + b * (w / 2 + 1.4), 4.7) for a in SY for b in SY], 0.8, T @ V(0, 0, 1))
    for k in range(9): cyl(p, M["ferro"], z(-18.4, -36 + k * 9, 1), z(-18.4, -36 + k * 9, 5), 1.1, 0.8, 8)   # gli interruttori
    loft(p, L, [V(118 - abs(y) * 0.13, y, 81) for y in (-74, -50, -25, 0, 25, 50, 74)], [(9, 3), (13, 4.4), (14, 5), (14, 5), (14, 5), (13, 4.4), (9, 3)], ref=(1, 0, 0), seg=18, exp=3)
    tube(p, B, [V(104, -74, 80), V(104.5, -40, 82), V(104.5, 0, 82.4), V(104.5, 40, 82), V(104, 74, 80)], 1.3, 1.3, 10, 24)
    # le consolle ai lati, coi tasti, le manopole e i tubi
    for s in SY:
        A(p, f, (44, s * 66, 29), (64, 18, 58), bev=0.16)
        box(p, NERO, (44, s * 64, 59), (62, 17, 3), bev=0.3)
        for k in range(4): box(p, B, (26 + k * 12, s * 62, 59.8), (8.4, 11.4, 1.6), bev=0.3)
        for k in range(3): cyl(p, M["ferro"], (70, s * (59 + k * 5), 60), (70, s * (59 + k * 5), 63.4), 1.7, 1.4, 12)
        tube(p, NERO, [V(14, s * 70, 12), V(30, s * 78, 20), V(60, s * 79, 16), V(88, s * 74, 26)], 3, 3, 10, 18, ridges=14)
        tube(p, B, [V(14, s * 72, 22), V(34, s * 80, 30), V(62, s * 80, 27), V(90, s * 74, 38)], 1.8, 1.8, 8, 18)
        viti(p, [(18 + k * 17, s * 75.2, z1) for k in range(4) for z1 in (12, 48)], 1.1, (0, s, 0))
    # (Manu) davanti agli occhi non ci va niente: via l'occhio, l'anello e le uova che stavano sul cruscotto e coprivano la rotta
    if f == "R":
        for s in SY: tube(p, M["vena"], [V(96, s * 70, 70), V(80, s * 76, 60), V(50, s * 77, 56), V(12, s * 74, 50)], 1.5, 1.2, 8, 20)
    # LE COLONNE DEI COMANDI: escono dai braccioli e portano cloche e manetta davanti al petto, dove il pilota le vede e le stringe
    for s in SY:
        loft(p, C, [V(24, s * 33, 61), V(35, s * 31.5, 62), V(46, s * 25, 69), V(CX, s * CY, CZ - 5)], [(6, 5), (5.4, 4.6), (5, 4.4), (6.5, 6.5)], ref=(0, 0, 1), seg=18, exp=2.8)
        tube(p, B, [V(22, s * 38, 60), V(34, s * 37, 60.5), V(47, s * 29, 66), V(CX + 2, s * (CY + 6.5), CZ - 6)], 1.1, 1.1, 8, 18)
        tube(p, NERO, [V(20, s * 28, 58), V(34, s * 26, 56), V(48, s * 20, 62), V(CX, s * CY, CZ - 7)], 1.5, 1.5, 8, 18, ridges=10)
        cyl(p, C, (CX, s * CY, CZ - 8), (CX, s * CY, CZ - 1.6), 7.4, 6.8, 26, 0.2)
        viti(p, [(CX + 5.4 * math.cos(a), s * CY + 5.4 * math.sin(a), CZ - 1.6) for a in (0.8, 2.36, 3.93, 5.5)], 0.7)
        for k in range(4): band_ring(p, NERO, (CX, s * CY, CZ - 1.4 + k * 1.5), 5.6 - k * 0.8, 1.7, 1.4, seg=24)   # il soffietto
    return p


def Presa(p, d):
    """I Fnord non hanno mani: la zampa si infila in una guaina di carne stretta da due uncini di chitina (d = verso dove si apre)."""
    d = unit(V(*d)); c = V(0, 0, 20); R = rot(math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])), 0)
    loft(p, CH, [V(0, 0, -1), V(1.5, 0, 6), V(1.2, 0, 13), c - d * 4], [(3.0, 2.8), (2.2, 2.0), (2.6, 2.4), (4.4, 4.2)], ref=(1, 0, 0), seg=18)
    loft(p, GOMMA, [c - d * 5, c - d * 2, c + d * 3, c + d * 5], [(2.5, 2.5), (5.4, 5.2), (5.6, 5.4), (4.2, 4.0)], ref=(0, 1, 0), seg=22)
    ball(p, NERO, c + d * 3.4, 3.4, seg=16, ring=10)
    for k in range(4):
        a = math.pi / 4 + k * math.pi / 2; o = R @ V(0, math.cos(a), math.sin(a))
        tube(p, CH, [c - d * 4 + o * 3.5, c + o * 6.8, c + d * 5 + o * 6.6, c + d * 8.6 + o * 4.4], 1.3, 0.25, 8, 14)
    for k in range(3): band_ring(p, SPIA["V"], (1.4, 0, 6 + k * 3), 2.5, 0.5, 0.4, seg=20)


def Cloche(f):
    p = Pezzo(); L, B = PELLE[f], BORDO[f]
    if f == "V": Presa(p, (-0.55, 0.25, 0.8)); return p
    cyl(p, M["ferro"], (0, 0, -1), (0, 0, 14), 1.7, 1.5, 14)
    loft(p, NERO, [V(0, 0, 11), V(-0.6, 0, 15), V(-0.4, 0, 20), V(0.8, 0, 25), V(1.8, 0, 28)], [(2.2, 2), (2.7, 2.4), (2.5, 2.3), (3, 2.7), (2.2, 2.2)], ref=(1, 0, 0), seg=18, exp=2.6)
    for k in range(4): box(p, L, (2.2, 0, 14.6 + k * 2.6), (1.6, 3.2, 1.8), bev=0.4)
    band_ring(p, B, (0, 0, 11.4), 2.9, 1.2, 0.9, seg=24); box(p, B, (3.6, 0, 24.4), (1.2, 1.4, 4), R=rot(-14, 0, 0), bev=0.3)   # il grilletto
    for y in (-1.5, 1.5): cyl(p, M["ferro"], (0, y, 27), (0.3, y, 28.6), 0.7, 0.6, 10)
    return p


def Manetta(f):
    p = Pezzo(); B = BORDO[f]
    if f == "V": Presa(p, (-0.55, -0.25, 0.8)); return p
    for s in SY: box(p, M["ferro"], (0, s * 2.2, 8), (2.6, 1.4, 19), bev=0.3)
    loft(p, NERO, [V(0, y, 19) for y in (-6.4, -5, 0, 5, 6.4)], [(2, 1.6), (3, 2.4), (2.8, 2.4), (3, 2.4), (2, 1.6)], ref=(1, 0, 0), seg=18, exp=2.6)
    for y in (-3.6, 0, 3.6): band_ring(p, B, (0, y, 19), 3, 0.8, 0.6, R=rot(0, 0, 90), seg=22)
    cyl(p, M["ferro"], (0, -4, 1), (0, 4, 1), 2, 2, 14)
    return p


def Telaio(f):
    """Il guscio visto da dentro: i montanti del vetro, l'arco dietro la testa, le murate basse."""
    p = Pezzo(); C, B = CORPO[f], BORDO[f]
    for s in SY:
        loft(p, C, [V(128, s * 74, 78), V(112, s * 72, 104), V(86, s * 62, 138), V(48, s * 44, 166), V(6, s * 34, 176)], [(5, 3.4)] * 5, ref=(1, 0, 0), seg=14, exp=3)
        tube(p, B, [V(126, s * 71, 80), V(110, s * 69, 105), V(85, s * 59, 137), V(48, s * 41.5, 163.5), V(6, s * 31.5, 173)], 0.9, 0.9, 8, 24)
        loft(p, C, [V(-40, s * 88, 74), V(20, s * 90, 76), V(80, s * 86, 78), V(130, s * 74, 78)], [(7, 6)] * 4, ref=(0, 0, 1), seg=14, exp=3.4)
        for x in (-30, 10, 50, 90): A(p, f, (x, s * 93, 38), (38, 6, 70), bev=0.2)
        viti(p, [V(x, s * 81.5, 77) for x in (-24, 0, 24, 48, 72)], 1.2, (0, -s, 0))
        loft(p, C, [V(-34, s * 88, 78), V(-32, s * 78, 128), V(-28, s * 50, 164), V(-26, 0, 178)], [(6, 4)] * 4, ref=(1, 0, 0), seg=14, exp=3)
    loft(p, C, [V(6, y, 176 + (34 - abs(y)) * 0.06) for y in (-34, -17, 0, 17, 34)], [(5, 3.2)] * 5, ref=(1, 0, 0), seg=12, exp=3)
    A(p, f, (-46, 0, 84), (8, 172, 164), bev=0.1, mat="joint")
    A(p, f, (46, 0, -3), (176, 184, 6), bev=0.1, mat="joint")
    loft(p, C, [V(128 + (74 - abs(y)) * 0.12, y, 76) for y in (-74, -37, 0, 37, 74)], [(6, 5)] * 5, ref=(1, 0, 0), seg=14, exp=3.4)
    return p


TRI = {"Base": 92000, "Cloche": 5000, "Manetta": 5000, "Telaio": 26000}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = []
    for f in "ROV":
        for n, fn in (("Base", Base), ("Cloche", Cloche), ("Manetta", Manetta), ("Telaio", Telaio)):
            p = fn(f); finish(p, 10, ao_dist=30.0); o = IB.to_obj(p, "SM_CAB_%s_%s" % (f, n)); n0 = IB.decima(o, TRI[n])
            print("CABINA", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); O.append(o)
    IB.esporta(O, os.path.abspath(a[0]))
    if len(a) > 1:
        for i, o in enumerate(O):
            k = i // 4; y = -(k - 1) * 2.1
            o.location = [(0, y, 0), (0.5, y - 0.24, 0.72), (0.5, y + 0.24, 0.72), (0, y, 0)][i % 4]
            if i % 4 == 3: o.hide_render = True
        IB.photo(os.path.abspath(a[1]), (40, 0, 60), 560, yaw=205.0, pitch=28, size=(1500, 820), lens=36, sky=(0.35, 0.36, 0.4), samples=12)


if __name__ == "__main__": main()

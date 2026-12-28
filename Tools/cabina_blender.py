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

M, A, NERO, SY = IB.M, GB.A, GB.NERO, (-1, 1)
PELLE = {"R": Mat((0.075, 0.022, 0.02), 0.8, 0.0, edge=(0.17, 0.07, 0.06), var=0.3, groove=0.5),
         "O": Mat((0.5, 0.42, 0.3), 0.82, 0.0, edge=(0.7, 0.62, 0.48), var=0.2, groove=0.4),
         "V": Mat((0.06, 0.07, 0.035), 0.8, 0.0, edge=(0.15, 0.18, 0.08), var=0.35, groove=0.5)}
CORPO = {"R": M["ferro"], "O": M["marmo"], "V": GB.VERDE}
BORDO = {"R": M["rosso"], "O": M["oro"], "V": M["ferro"]}
CH = Mat((0.125, 0.165, 0.088), 0.30, 0.0, edge=(0.42, 0.50, 0.28), var=0.30, groove=0.7)     # la chitina dei Fnord
GOMMA = Mat((0.30, 0.09, 0.07), 0.38, 0.0, edge=(0.5, 0.2, 0.15), var=0.35, groove=0.8)    # la carne della guaina
SPIA = {"R": M["rlux"], "O": M["luce"], "V": M["vlux"]}


CX, CY, CZ = 54, 17, 84   # il perno di cloche (destra) e manetta (sinistra): lo stesso punto sta in Terra/EyeCockpit.h (GripAt)


def viti(p, pts, r=0.9, d=(0, 0, 1)):
    d = V(*d)
    for q in pts: cyl(p, M["ferro"], V(*q) - d * 0.3, V(*q) + d * 0.55, r, r * 0.85, 8, 0.2)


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
    box(p, C, q(-10, 0, 42), (6, 56, 92), R=R, bev=0.4)
    for k in range(6): cuscino(p, L, q(-3, 0, 9 + k * 12.6), (9, 38, 12.8), R=R)
    for s in SY:
        cuscino(p, L, q(1, s * 23.5, 40), (12, 9, 74), R=R)
        tube(p, B, [q(-8, s * 29, 4), q(-7, s * 30, 40), q(-9, s * 27, 82), q(-10, s * 15, 104)], 2.2, 2, 10, 16)
        tube(p, NERO, [q(3, s * 9, 84), q(6.2, s * 9, 60), q(5.6, s * 11, 30), q(4, s * 17, 6)], 2.4, 2.4, 6, 14)   # le cinture
        box(p, M["ferro"], q(6.6, s * 9.4, 52), (2, 6.4, 5), R=R, bev=0.3)
        box(p, C, (8, s * 32, 62), (46, 6, 8), bev=0.35); cuscino(p, L, (4, s * 32, 67.4), (36, 9.5, 5))
        tube(p, M["ferro"], [V(-12, s * 32, 60), V(-14, s * 30, 46), V(-8, s * 27, 41)], 2.6, 2.6, 10, 10)
    cuscino(p, L, q(-4, 0, 94), (11, 31, 20), R=R)
    box(p, C, q(-10, 0, 94), (5, 34, 24), R=R, bev=0.4)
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


TRI = {"Base": 60000, "Cloche": 5000, "Manetta": 5000, "Telaio": 26000}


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

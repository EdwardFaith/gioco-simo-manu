# EYE IN THE SKY - (Claude di Manu) IL NUCLEO DELLA CITTA' (Terra/EyeCityShield.cpp): il reattore che tiene su lo scudo, uno per fazione.
# Origine al suolo, X verso fuori dalla citta', alto circa 11 metri e mezzo; il basamento scende due metri sotto terra.
#   NUC_R Seguaci: il reattore di ferro con l'occhio;  NUC_O Fedeli: marmo, oro e gli anelli con gli occhi;  NUC_V Fnord: il cuore vivo.
#
# blender -b --factory-startup --python Tools/nucleo_blender.py -- <cartella fbx> [foto.png]
# poi Tools/import_modelli.py con EYE_FBX = la cartella
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
import incrociatori_blender as IB
from modelli_lib import *
from incrociatori_blender import M, spike, eye, to_obj, esporta, decima, mat_foto

H = 620.0        # dove sta il cuore


def P2(a, r, z):
    return V(math.cos(a) * r, math.sin(a) * r, z)


def giro(n, off=0.0):
    return [2 * PI * (k + off) / n for k in range(n)]


def R_Nucleo():
    p = Pezzo()
    # il basamento a gradoni, con le piastre e i bulloni
    cyl(p, M["ferro"], (0, 0, -200), (0, 0, 60), 452, 452, seg=48, bevel=0.03)
    cyl(p, M["rosso2"], (0, 0, 55), (0, 0, 190), 385, 345, seg=48, bevel=0.05)
    for a in giro(12):
        R = rot(0, math.degrees(a), 0)
        box(p, M["rosso"], P2(a, 395, 110), (60, 150, 120), R=R, bev=0.2, taper=0.8)
        box(p, M["ferro"], P2(a, 440, 70), (40, 60, 46), R=R, bev=0.2)
        cyl(p, M["ferro"], P2(a + 0.2, 418, 55), P2(a + 0.2, 418, 78), 14, seg=8)
        box(p, M["rlux"], P2(a, 428, 118), (6, 70, 12), R=R)
    # il collo coi pistoni
    cyl(p, M["ferro"], (0, 0, 180), (0, 0, 400), 200, 165, seg=40, bevel=0.05)
    for z in (230, 280, 330):
        band_ring(p, M["rosso"], (0, 0, z), 192, 26, 18, seg=64)
    for a in giro(6, 0.5):
        cyl(p, M["ferro"], P2(a, 300, 170), P2(a, 250, 420), 34, 26, seg=16)
        cyl(p, M["rosso"], P2(a, 300, 170), P2(a, 278, 280), 46, 42, seg=16)
    # il cuore: il globo che brucia dentro la gabbia di ferro, l'occhio che guarda fuori
    ball(p, M["fuoco"], (0, 0, H), 215, seg=40, ring=24)
    for a in giro(8, 0.5):
        pts = [P2(a, 265 * math.cos(e), H + 285 * math.sin(e)) for e in np.linspace(-1.15, 1.15, 9)]
        tube(p, M["rosso"], pts, 30, 30, seg=8, n=28)
        tube(p, M["ferro"], [q + V(math.cos(a), math.sin(a), 0) * 26 for q in pts], 11, 11, seg=6, n=28)
    band_ring(p, M["ferro"], (0, 0, H - 160), 250, 34, 30, seg=80)
    band_ring(p, M["ferro"], (0, 0, H + 160), 250, 34, 30, seg=80)
    eye(p, (205, 0, H), 120, slit=False)
    band_ring(p, M["rosso"], (232, 0, H), 132, 60, 34, R=rot(90, 0, 0), seg=56)
    band_ring(p, M["ferro"], (262, 0, H), 122, 18, 16, R=rot(90, 0, 0), seg=56)
    # la corona: le punte e i condotti che salgono
    cyl(p, M["rosso2"], (0, 0, 850), (0, 0, 950), 215, 120, seg=40, bevel=0.08)
    cyl(p, M["ferro"], (0, 0, 945), (0, 0, 1090), 80, 46, seg=24)
    ball(p, M["rlux"], (0, 0, 1105), 42)
    for a in giro(6):
        spike(p, M["ferro"], P2(a, 170, 860), P2(a, 260, 1110), 30)
    for a in giro(9, 0.3):
        if abs(math.sin(a / 2)) < 0.35: continue
        tube(p, M["ferro"], [P2(a, 380, 150), P2(a, 370, 380), P2(a + 0.1, 330, 640), P2(a + 0.05, 230, 860)], 16, 13, seg=8, ridges=22, depth=0.2)
        tube(p, M["vena"], [P2(a + 0.12, 372, 160), P2(a + 0.2, 330, 420), P2(a + 0.15, 300, 640), P2(a + 0.1, 205, 850)], 8, 5, seg=6)
    return p


def O_Nucleo():
    p = Pezzo()
    cyl(p, M["marmo"], (0, 0, -200), (0, 0, 50), 452, 452, seg=64, bevel=0.03)
    cyl(p, M["marmo"], (0, 0, 45), (0, 0, 115), 405, 400, seg=64, bevel=0.04)
    cyl(p, M["marmo"], (0, 0, 110), (0, 0, 190), 355, 335, seg=64, bevel=0.05)
    for z, r in ((50, 446), (115, 398), (185, 334)):
        band_ring(p, M["oro"], (0, 0, z - 8), r, 14, 8, seg=96)
    for a in giro(16):
        box(p, M["luce"], P2(a, 402, 80), (6, 36, 10), R=rot(0, math.degrees(a), 0))
    # la colonna scanalata col capitello d'oro
    cyl(p, M["marmo"], (0, 0, 185), (0, 0, 385), 150, 128, seg=48, bevel=0.04)
    for a in giro(14):
        cyl(p, M["marmo"], P2(a, 150, 200), P2(a, 130, 370), 17, 15, seg=10)
    band_ring(p, M["oro"], (0, 0, 205), 160, 26, 20, seg=72)
    band_ring(p, M["oro"], (0, 0, 372), 144, 30, 24, seg=72)
    for a in giro(10):
        tube(p, M["oro"], [P2(a, 140, 372), P2(a, 200, 410), P2(a, 212, 455), P2(a, 180, 470)], 13, 5, seg=8)
    # il sole, e gli anelli coperti d'occhi che gli girano attorno
    ball(p, M["luce"], (0, 0, H), 160, seg=48, ring=28)
    for a in giro(22):
        for e in (-0.55, 0.0, 0.55):
            d = V(math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e))
            spike(p, M["oro"], V(0, 0, H) + d * 150, V(0, 0, H) + d * 196, 9)

    def occhio(q, c, n, u):
        ball(q, M["bianco"], c + n * 6, 25, seg=18, ring=12)
        ball(q, M["azzurro"], c + n * 24, V(12, 12, 12), seg=12, ring=8)
        band_ring(q, M["oro"], c + n * 14, 25, 8, 7, R=np.column_stack([unit(np.cross(u, n)), unit(u), n]) if abs(np.dot(u, n)) < 0.9 else None, seg=24)
    for r, R, w, n in ((276, rot(90, 0, 0), 64, 14), (245, rot(90, 62, 0), 50, 12), (216, rot(24, 20, 0), 42, 10)):
        band_ring(p, M["oro"], (0, 0, H), r, w, 17, R=R, seg=128, eyes=n, eye_fn=occhio)
        band_ring(p, M["marmo"], (0, 0, H), r - 9, w * 0.66, 9, R=R, seg=128)
    # le quattro ali di marmo che tengono gli anelli, e l'aureola in cima
    for a in giro(4, 0.5):
        tube(p, M["marmo"], [P2(a, 330, 150), P2(a, 395, 420), P2(a, 370, 700), P2(a, 240, 900)], 34, 14, seg=12, n=30)
        tube(p, M["oro"], [P2(a, 362, 160), P2(a, 428, 420), P2(a, 400, 700), P2(a, 256, 905)], 9, 6, seg=8, n=30)
        for k in range(7):
            t = k / 6.0
            z = 330 + 480 * t
            r = 402 - 90 * t * t
            grid_piuma(p, P2(a, r, z), a, 150 - 60 * t)
    cyl(p, M["oro"], (0, 0, 890), (0, 0, 1090), 26, 7, seg=16)
    band_ring(p, M["oro"], (0, 0, 905), 236, 26, 14, seg=96)
    band_ring(p, M["luce"], (0, 0, 1010), 130, 12, 9, seg=96)
    ball(p, M["luce"], (0, 0, 1112), 30)
    for a in giro(4, 0.5):
        tube(p, M["oro"], [P2(a, 236, 905), P2(a, 90, 940), P2(a, 22, 1000)], 9, 7, seg=8)
        tube(p, M["oro"], [P2(a, 130, 1010), P2(a, 16, 1030)], 5, 5, seg=6)
    return p


def grid_piuma(p, c, a, L):
    d = V(math.cos(a), math.sin(a), 0)
    tip = c + d * L * 0.35 + V(0, 0, L * 0.85)
    loft(p, M["marmo"], np.array([c + (tip - c) * t for t in (0, 0.2, 0.5, 0.8, 1.0)]), np.array([(7, 20), (9, 30), (8, 27), (5, 16), (1.5, 3)]), ref=tuple(d), seg=12)


def V_Nucleo():
    p = Pezzo()
    rng = np.random.RandomState(7)
    # la radice: una collina di carapace nel terreno
    ball(p, M["chitina2"], (0, 0, -40), V(450, 450, 170), seg=48, ring=20, disp=None)
    for a in giro(9):
        j = rng.uniform(-0.1, 0.1)
        tube(p, M["chitina"], [P2(a + j, 180, 210), P2(a, 330, 170), P2(a - j, 420, 60), P2(a + 0.15, 448, -190)], 62, 40, seg=14, n=26, ridges=9, depth=0.18)
        spike(p, M["osso"], P2(a, 330, 210), P2(a, 440, 330 + 60 * rng.rand()), 24)
    # il gambo di tendini
    cyl(p, M["chitina2"], (0, 0, 80), (0, 0, 430), 165, 130, seg=32)
    for a in giro(11, 0.4):
        tube(p, M["chitina"], [P2(a, 210, 110), P2(a + 0.3, 165, 270), P2(a + 0.5, 190, 420)], 26, 20, seg=10, n=22, ridges=12, depth=0.2)
    # il cuore: la sacca d'uova che brilla, stretta fra le costole
    ball(p, M["uovo"], (0, 0, H), V(222, 222, 250), seg=44, ring=28)
    for k in range(46):
        u = rng.uniform(-0.85, 0.85); a = rng.uniform(0, 2 * PI); c = math.sqrt(1 - u * u)
        r = rng.uniform(26, 52)
        ball(p, M["vlux"] if k % 4 == 0 else M["uovo"], V(math.cos(a) * c * 208, math.sin(a) * c * 208, H + u * 235), r, seg=16, ring=10)
    for a in giro(7, 0.5):
        pts = [P2(a, 185, 370), P2(a, 285, 500), P2(a, 305, 650), P2(a, 255, 800), P2(a, 140, 905)]
        tube(p, M["osso"], pts, 32, 17, seg=12, n=34, ridges=8, depth=0.14)
        for q in (1, 2, 3):
            spike(p, M["osso"], pts[q], pts[q] + V(math.cos(a), math.sin(a), 0.5) * 75, 14)
    for k in range(18):
        a = rng.uniform(0, 2 * PI)
        tube(p, M["tela"], [P2(a, 300, 480 + 40 * rng.rand()), P2(a + 0.45, 262, H), P2(a + 0.9, 280, 780 - 60 * rng.rand())], 5, 3, seg=6)
    # gli occhi del ragno, davanti
    for y, z, r in ((-62, 60, 46), (62, 60, 46), (-128, 105, 30), (128, 105, 30), (-46, 140, 26), (46, 140, 26), (-108, 0, 24), (108, 0, 24)):
        c = V(math.sqrt(max(0.0, 262.0 ** 2 - y * y)) - 12, y, H + z - 30)
        ball(p, M["chitina2"], c - V(14, 0, 0), r * 1.35, seg=18, ring=12)
        ball(p, M["vlux"], c + V(12, 0, 0), r, seg=20, ring=12)
        ball(p, M["pupilla"], c + V(12 + r * 0.8, 0, 0), V(r * 0.3, r * 0.2, r * 0.55), seg=12, ring=8)
    # la corona: la bocca di zanne verso il cielo
    ball(p, M["chitina"], (0, 0, 890), V(175, 175, 70), seg=36, ring=14)
    for a in giro(7):
        tube(p, M["chitina"], [P2(a, 130, 880), P2(a, 215, 970), P2(a, 190, 1070), P2(a, 95, 1135)], 34, 5, seg=10, n=22, ridges=7, depth=0.15)
    ball(p, M["vlux"], (0, 0, 945), 60, seg=24, ring=14)
    return p


CAT = {"NUC_R": R_Nucleo, "NUC_O": O_Nucleo, "NUC_V": V_Nucleo}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    clear()
    objs = []
    for i, (k, fn) in enumerate(CAT.items()):
        q = fn()
        finish(q, 16, ao_dist=70.0)
        o = to_obj(q, "SM_" + k)
        n = decima(o, 60000)
        print("MODELLO %-8s %6d -> %6d triangoli" % (k, n, sum(len(f.vertices) - 2 for f in o.data.polygons)), flush=True)
        o.data.materials.append(mat_foto())
        objs.append(o)
    esporta(objs, os.path.abspath(a[0]))
    if len(a) > 1:
        for i, o in enumerate(objs): o.location = (0, -(i - 1) * 11.5, 0)
        photo(os.path.abspath(a[1]), (0, 0, 470), 3600, yaw=18, pitch=8, size=(1800, 900), lens=40, sky=(0.12, 0.14, 0.18), samples=32)


if __name__ == "__main__":
    main()

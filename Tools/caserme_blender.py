# EYE IN THE SKY - (Claude di Simo) CASERME, CONTRAEREA E GENERATORI DELLE FAZIONI (Terra/EyeBarracksLook.cpp).
#
# La caserma vera resta quella a cubetti di Terra/EyeBarracks.cpp (nascosta: prende i colpi, e' cava, si entra dalla porta);
# questi pezzi si vedono al suo posto e hanno LE STESSE MISURE: porta verso +X larga 3,2 m e alta 4 m, muri a 5,5-6 m dal centro.
#   CAS_<F>_Muri         le mura cave col tetto (origine al centro, a terra)
#   CAS_R_Torre / CAS_R_Occhio / CAS_R_Tetto               Seguaci: fortezza di ferro con l'occhio sulla porta
#   CAS_O_Colonna / CAS_O_Frontone / CAS_O_Cupola          Fedeli: tempio di marmo e oro
#   CAS_V_Guglia / CAS_V_Uova / CAS_V_Corona               Fnord: alveare di chitina
#   CAS_<F>_Contraerea   la torretta (bocche dei cannoni a x 480, z 300)     CAS_<F>_Generatore  il pilone dello scudo
# Qui le misure sono quelle vere in cm; i file escono a 1/4 (nel gioco x4), cosi' ombre e graffi hanno la grana giusta.
# Uso: blender -b --factory-startup --python Tools/caserme_blender.py -- foto|fbx <cartella> [R O V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import velivoli_blender as VB      # (abbassa anche i colori accesi, che nel gioco diventano bianchi)
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
ST, A, strip, flair, veins = GB.ST, GB.A, GB.strip, GB.flair, GB.veins
NERO, SY = GB.NERO, (-1, 1)
lens_eye = VB.lens_eye
K = 0.25


import copy
MB = copy.copy(M["marmo"]); MB.crack = None; MB.var = 0.1        # il marmo dei muri: senza macchie


def slab(p, mat, c, size, R=None, bev=0.06, taper=1.0, step=95.0):
    """Una lastra. Quelle grandi hanno le facce a griglia: ombre e colori stanno nei vertici, su una faccia intera verrebbero nere."""
    if mat is M["marmo"]:
        mat = MB
    if max(size) < 240:
        return box(p, mat, c, size, R=R, bev=bev, taper=taper)
    c, h = V(*c), V(*size) / 2
    for ax in range(3):
        u, v = (ax + 1) % 3, (ax + 2) % 3
        nu, nv = max(1, int(round(size[u] / step))), max(1, int(round(size[v] / step)))
        for s in (-1, 1):
            vs, F = [], []
            for j in range(nv + 1):
                for i in range(nu + 1):
                    q = V(0, 0, 0); q[ax] = s * h[ax]; q[u] = -h[u] + size[u] * i / nu; q[v] = -h[v] + size[v] * j / nv
                    vs.append(q)
            for j in range(nv):
                for i in range(nu):
                    a = j * (nu + 1) + i
                    q = (a, a + 1, a + nu + 2, a + nu + 1)
                    F.append(q if s > 0 else q[::-1])
            vs = np.array(vs)
            if R is not None:
                vs = vs @ np.asarray(R).T
            p.add(vs + c, F, mat)


def walls(p, mat, x0, x1, y, z0, z1, th, door=170, doorh=460):
    """Quattro muri cavi con la porta verso +X."""
    zc, h = (z0 + z1) / 2, z1 - z0
    slab(p, mat, (x0, 0, zc), (th, 2 * y, h), bev=0.04)
    for sy in SY:
        slab(p, mat, ((x0 + x1) / 2, sy * y, zc), (x1 - x0 + th, th, h), bev=0.04)
        w = y - door
        slab(p, mat, (x1, sy * (door + w / 2), zc), (th, w, h), bev=0.04)
    slab(p, mat, (x1, 0, (doorh + z1) / 2), (th, 2 * door + 10, z1 - doorh), bev=0.04)


# ================================================================ MURI
def Muri(f):
    p = Pezzo(); s = ST[f]
    if f == "R":
        slab(p, M["ferro"], (0, 0, 30), (1350, 1350, 60))
        walls(p, M["rosso2"], -550, 550, 550, 50, 660, 100)
        slab(p, M["ferro"], (0, 0, 700), (1260, 1260, 90))
        for sy in SY:
            for i in range(5):                                       # i contrafforti e le lastre a scaglie
                x = -380 + i * 190
                slab(p, M["ferro"], (x, sy * 616, 330), (54, 70, 560), R=rot(0, 0, -sy * 5), bev=0.15)
                for j in range(3):
                    slab(p, M["rosso"], (x + 95, sy * 612, 190 + j * 150), (150, 30, 170), R=rot(0, 0, sy * 9), taper=0.9, bev=0.12)
                    if j == 1:
                        ball(p, M["rlux"], (x + 95, sy * 636, 340), V(34, 9, 9), seg=12, ring=8)
                y = -380 + i * 190
                slab(p, M["ferro"], (-616, y, 330), (70, 54, 560), R=rot(5, 0, 0), bev=0.15)
                slab(p, M["rosso"], (-612, y + 95, 330), (30, 150, 440), bev=0.12) if i < 4 else None
            tube(p, M["vena"], [V(-500, sy * 640, 560), V(-250, sy * 655, 430), V(0, sy * 640, 590), V(260, sy * 655, 440), V(500, sy * 640, 570)], 13, 9, 8, 30)
            slab(p, M["rlux"], (0, sy * 634, 640), (1240, 12, 18), bev=0.2)
            # la porta: stipiti a zanna, stendardi
            loft(p, M["ferro"], [V(600, sy * 215, 50), V(640, sy * 225, 250), V(660, sy * 190, 430), V(700, sy * 120, 520)], [(50, 44), (46, 40), (36, 30), (8, 7)], ref=(1, 0, 0), seg=12, exp=2.8)
            slab(p, M["rlux"], (608, sy * 178, 250), (10, 12, 380), bev=0.2)
            slab(p, M["rosso"], (612, sy * 390, 400), (16, 170, 440), bev=0.05)
            slab(p, M["ferro"], (616, sy * 390, 625), (30, 200, 22), bev=0.3)
            lens_eye(p, (622, sy * 390, 430), 42)
            IB.spike(p, M["ferro"], V(612, sy * 390, 190), V(616, sy * 390, 100), 40)
            for k in range(7):
                IB.spike(p, M["ferro"], V(-540 + k * 180, sy * 610, 735), V(-540 + k * 180, sy * 690, 830), 20)
    elif f == "O":
        for k in range(3):
            slab(p, M["marmo"], (20 - k * 5, 0, 16 + k * 32), (1420 - k * 50, 1320 - k * 50, 34), bev=0.1)
            slab(p, M["oro"], (20 - k * 5, 0, 30 + k * 32), (1424 - k * 50, 1324 - k * 50, 5), bev=0.1)
        walls(p, M["marmo"], -560, 300, 450, 90, 705, 100, door=150, doorh=500)
        slab(p, M["marmo"], (-130, 0, 735), (980, 1040, 60))
        for sy in SY:
            for i in range(5):                                       # lesene, finestre alte con l'arco
                x = -520 + i * 190
                slab(p, M["marmo"], (x, sy * 512, 390), (52, 34, 590), bev=0.1)
                slab(p, M["oro"], (x, sy * 516, 672), (74, 46, 24), bev=0.2); slab(p, M["oro"], (x, sy * 516, 112), (74, 46, 24), bev=0.2)
                if i < 4:
                    slab(p, M["azzurro"], (x + 95, sy * 503, 360), (64, 10, 300), bev=0.1)
                    ball(p, M["azzurro"], (x + 95, sy * 503, 510), V(32, 6, 34), seg=18, ring=10)
                    pts = [V(x + 95 + math.cos(a) * 40, sy * 508, 510 + math.sin(a) * 42) for a in np.linspace(0, PI, 12)]
                    tube(p, M["oro"], [V(x + 135, sy * 508, 205)] + pts + [V(x + 55, sy * 508, 205)], 7, 7, 8, 30)
            slab(p, M["oro"], (-130, sy * 512, 708), (960, 30, 14), bev=0.2)
            slab(p, M["oro"], (358, sy * 165, 300), (18, 26, 420), bev=0.2)
            IB.eye(p, (372, sy * 320, 420), 40, (1, 0, 0), iris="luce")
            band_ring(p, M["oro"], (366, sy * 320, 420), 62, 14, 8, R=rot(90, 0, 0), seg=40)
        slab(p, M["oro"], (358, 0, 516), (20, 370, 28), bev=0.2)
        for i in range(4):
            slab(p, M["azzurro"], (-614, -330 + i * 220, 380), (8, 70, 340), bev=0.1)
    else:
        for (az, el) in (((21, 180), (0, 90)), ((180, 339), (0, 90)), ((-22, 22), (27, 90))):
            shell(p, M["chitina"], (0, 0, 0), (462, 462, 802), az, el, thick=95, trim=M["chitina2"], trim_r=10, nu=26, nv=22)
        for k in range(12):                                          # le costole d'osso, dal suolo alla cima
            a = math.radians(30 + k * 300 / 11)
            pts = [V(math.cos(a) * 575 * math.cos(e), math.sin(a) * 575 * math.cos(e), 912 * math.sin(e)) for e in np.linspace(0, 1.32, 9)]
            tube(p, M["osso"] if k % 2 else GB.VERDE, pts, 34, 10, 10, 22, ridges=12)
            for j in (2, 4, 6):
                if k < 11:
                    a2 = a + math.radians(13.6); e = 0.16 * j + 0.05
                    q = V(math.cos(a2) * 566 * math.cos(e), math.sin(a2) * 566 * math.cos(e), 905 * math.sin(e))
                    ball(p, M["uovo"], q, V(42, 42, 54) * (1.15 - j * 0.09), seg=18, ring=12)
        for z, r in ((205, 560), (470, 495), (690, 375)):            # gli anelli di carne
            a0 = 0.42 if z < 430 else 0.0
            tube(p, GB.VERDE, [V(math.cos(a) * r, math.sin(a) * r, z) for a in np.linspace(a0, 2 * PI - a0, 22)], 26, 26, 10, 80, ridges=40)
        for sy in SY:                                                # la bocca: labbra, denti, mandibole
            tube(p, M["chitina2"], [V(560, sy * 205, 0), V(590, sy * 215, 200), V(570, sy * 175, 390), V(545, 0, 460)], 52, 44, 12, 18, ridges=9)
            for k in range(4):
                IB.spike(p, M["osso"], V(600, sy * 190, 90 + k * 85), V(618, sy * 128, 78 + k * 85), 17)
            tube(p, M["osso"], [V(590, sy * 250, 60), V(740, sy * 300, 150), V(830, sy * 200, 260)], 34, 6, 10, 14)
        for k in range(5):
            q = -100 + k * 50
            IB.spike(p, M["osso"], V(590, q, 440), V(612, q, 372), 15)
        for k in range(5):
            ball(p, M["vlux"], (560 - abs(k - 2) * 6, (k - 2) * 62, 560 + (30 if k % 2 else 0)), 30 - abs(k - 2) * 5, seg=18, ring=12)
    return p


# ================================================================ I SEGUACI
def Torre(f):
    """La torre d'angolo: origine al suolo, al centro."""
    p = Pezzo()
    slab(p, M["rosso2"], (0, 0, 480), (210, 210, 960), bev=0.12)
    for sx in SY:
        for sy in SY:
            loft(p, M["ferro"], [V(sx * 140, sy * 140, 0), V(sx * 112, sy * 112, 320), V(sx * 108, sy * 108, 900), V(sx * 150, sy * 150, 1050), V(sx * 170, sy * 170, 1190)],
                 [(46, 46), (30, 30), (26, 26), (20, 20), (4, 4)], ref=(1, 0, 0), seg=10, exp=2.6)
    for j in range(5):
        for a in range(4):
            R = rot(0, a * 90, 0)
            q = R @ V(112, 0, 160 + j * 165)
            box(p, M["rosso"], q, (24, 150, 176), R=R @ rot(8, 0, 0), bev=0.12, taper=0.9)
    slab(p, M["ferro"], (0, 0, 985), (270, 270, 60), bev=0.2)
    for a in range(4):
        R = rot(0, a * 90, 0)
        lens_eye(p, R @ V(122, 0, 1060), 46, R @ V(1, 0, 0))
    slab(p, M["rosso2"], (0, 0, 1070), (200, 200, 130), bev=0.2)
    cyl(p, M["ferro"], (0, 0, 1130), (0, 0, 1160), 110, 80, 4)
    IB.spike(p, M["ferro"], V(0, 0, 1150), V(0, 0, 1460), 62)
    ball(p, M["rlux"], (0, 0, 1200), V(56, 56, 14), seg=20, ring=8)
    return p


def Occhio(f):
    """L'OCCHIO sopra la porta: origine al centro dell'occhio."""
    p = Pezzo()
    ball(p, M["ferro"], (-40, 0, 0), V(80, 270, 150), seg=36, ring=16)
    IB.eye(p, (-8, 0, 0), 112, (1, 0, 0), slit=True)
    for s in SY:                                                     # le palpebre corazzate
        pts = [V(60 + 46 * math.cos(t), math.sin(t) * 262, s * (18 + 104 * math.cos(t))) for t in np.linspace(-1.5, 1.5, 11)]
        loft(p, M["rosso"], pts, [(26 + 20 * math.cos(t), 34 + 24 * math.cos(t)) for t in np.linspace(-1.5, 1.5, 11)], ref=(0, 0, 1), seg=12, exp=2.6)
        for k in range(7):
            t = -1.2 + k * 0.4
            IB.spike(p, M["ferro"], V(84, math.sin(t) * 240, s * (56 + 98 * math.cos(t))), V(118, math.sin(t) * 300, s * (100 + 175 * math.cos(t))), 19)
        tube(p, M["vena"], [V(70, s * 250, 0), V(30, s * 340, 40), V(10, s * 460, 20), V(6, s * 560, 60)], 15, 6, 8, 16)
    return p


def Tetto(f):
    """La piramide a gradoni con la guglia e il globo: origine sul tetto."""
    p = Pezzo()
    for k, (w, z) in enumerate(((760, 40), (560, 130), (370, 220))):
        slab(p, M["rosso2"] if k % 2 else M["ferro"], (0, 0, z), (w, w, 100), bev=0.1)
        for a in range(4):
            R = rot(0, a * 90, 0)
            for i in range(-2, 3):
                box(p, M["rosso"], R @ V(w / 2 + 4, i * w * 0.19, z), (18, w * 0.17, 84), R=R @ rot(12, 0, 0), bev=0.15)
            slabq = R @ V(w / 2 + 8, 0, z + 52)
            box(p, M["rlux"], slabq, (8, w * 0.9, 8), R=R, bev=0.2)
    for a in range(4):
        d = V(math.cos(a * PI / 2 + PI / 4), math.sin(a * PI / 2 + PI / 4), 0)
        loft(p, M["ferro"], [d * 210 + V(0, 0, 240), d * 170 + V(0, 0, 400), d * 90 + V(0, 0, 520), d * 104 + V(0, 0, 720)], [(40, 40), (30, 30), (24, 24), (4, 4)], ref=(0, 0.3, 1), seg=10)
    cyl(p, M["ferro"], (0, 0, 260), (0, 0, 480), 80, 46, 8)
    ball(p, M["ferro"], (0, 0, 590), 104, seg=28, ring=16)
    for a in range(4):
        d = V(math.cos(a * PI / 2), math.sin(a * PI / 2), 0)
        lens_eye(p, V(0, 0, 590) + d * 84, 56, d)
    IB.spike(p, M["ferro"], V(0, 0, 680), V(0, 0, 960), 30)
    return p


# ================================================================ I FEDELI
def Colonna(f):
    p = Pezzo()
    slab(p, M["marmo"], (0, 0, 16), (170, 170, 34), bev=0.15)
    cyl(p, M["oro"], (0, 0, 32), (0, 0, 58), 76, 66, 28)
    cyl(p, M["marmo"], (0, 0, 55), (0, 0, 570), 55, 48, 28, 0.02)
    for k in range(14):
        a = 2 * PI * k / 14; d = V(math.cos(a), math.sin(a), 0)
        tube(p, M["marmo"], [d * 55 + V(0, 0, 70), d * 48 + V(0, 0, 556)], 7, 6, 6, 4)
    for z in (180, 430):
        band_ring(p, M["oro"], (0, 0, z), 62, 16, 6, seg=36)
    cyl(p, M["oro"], (0, 0, 560), (0, 0, 590), 54, 80, 28)
    for k in range(8):                                               # le foglie del capitello
        a = 2 * PI * k / 8; d = V(math.cos(a), math.sin(a), 0)
        tube(p, M["oro"], [d * 50 + V(0, 0, 545), d * 74 + V(0, 0, 580), d * 94 + V(0, 0, 575)], 11, 5, 6, 8)
    slab(p, M["marmo"], (0, 0, 606), (176, 176, 34), bev=0.15)
    return p


def Frontone(f):
    """L'architrave e il timpano: origine sopra le colonne (x 560, z 720)."""
    p = Pezzo()
    slab(p, M["marmo"], (-130, 0, 36), (400, 1170, 76), bev=0.08)
    slab(p, M["oro"], (-130, 0, 82), (420, 1190, 16), bev=0.1)
    prof = [V(0, -590, 92), V(0, 0, 330), V(0, 590, 92)]
    for x in (56, -300):
        for a, b in ((prof[0], prof[1]), (prof[1], prof[2])):
            tube(p, M["marmo"], [a + V(x, 0, 0), b + V(x, 0, 0)], 26, 26, 8, 4)
            tube(p, M["oro"], [a + V(x + 18, 0, 18), b + V(x + 18, 0, 18)], 9, 9, 6, 4)
    for k in range(5):
        slab(p, M["marmo"], (-120, 0, 112 + k * 42), (330, 1090 - k * 212, 44), bev=0.04)
    for sy in SY:                                                     # le falde
        L = math.hypot(590, 238); an = math.degrees(math.atan2(238, 590))
        box(p, M["marmo"], (-120, sy * 295, 218), (400, L, 20), R=rot(0, 0, sy * an), bev=0.1)
    IB.eye(p, (62, 0, 176), 52, (1, 0, 0), iris="luce")
    pts = [V(72, -120, 118), V(72, 0, 272), V(72, 120, 118)]
    tube(p, M["oro"], pts[:2], 9, 9, 6, 4); tube(p, M["oro"], pts[1:], 9, 9, 6, 4); tube(p, M["oro"], [pts[2], pts[0]], 9, 9, 6, 4)
    for k in range(11):
        a = math.radians(20 + k * 14)
        tube(p, M["luce"], [V(66, math.cos(a) * 96, 176 + math.sin(a) * 70), V(66, math.cos(a) * 150, 176 + math.sin(a) * 104)], 5, 2, 6, 3)
    for k in range(9):
        flair(p, f, (74, -480 + k * 120, 36), (1, 0, 0))
    return p


def Cupola(f):
    """La cupola d'oro col lanternino e l'aureola: origine sul tetto, al centro della cupola."""
    p = Pezzo()
    cyl(p, MB, (0, 0, 0), (0, 0, 110), 470, 455, 48, 0.02)
    for k in range(20):
        a = 2 * PI * k / 20; d = V(math.cos(a), math.sin(a), 0)
        cyl(p, M["oro"], d * 468 + V(0, 0, 4), d * 468 + V(0, 0, 108), 13, 11, 10)
        a2 = a + PI / 20; d2 = V(math.cos(a2), math.sin(a2), 0)
        box(p, M["azzurro"], d2 * 460 + V(0, 0, 58), (8, 60, 66), R=rot(0, math.degrees(a2), 0), bev=0.15)
    band_ring(p, M["oro"], (0, 0, 118), 470, 26, 16, seg=80)
    shell(p, MB, (0, 0, 118), (450, 450, 400), (-180, 180), (0, 88), thick=16, nu=48, nv=16)
    for k in range(12):
        a = 2 * PI * k / 12
        tube(p, M["oro"], [V(math.cos(a) * 456 * math.cos(e), math.sin(a) * 456 * math.cos(e), 118 + 406 * math.sin(e)) for e in np.linspace(0, 1.45, 8)], 12, 7, 8, 20)
    cyl(p, M["oro"], (0, 0, 500), (0, 0, 530), 110, 92, 28)
    for k in range(8):
        a = 2 * PI * k / 8
        cyl(p, M["marmo"], V(math.cos(a) * 74, math.sin(a) * 74, 525), V(math.cos(a) * 74, math.sin(a) * 74, 625), 11, 10, 10)
    ball(p, M["luce"], (0, 0, 575), V(42, 42, 48), seg=20, ring=12)
    ball(p, M["oro"], (0, 0, 630), V(100, 100, 74), seg=28, ring=14)
    IB.spike(p, M["oro"], V(0, 0, 690), V(0, 0, 1090), 18)
    band_ring(p, M["oro"], (0, 0, 850), 200, 24, 12, R=rot(90, 0, 0), seg=72)
    band_ring(p, M["luce"], (0, 0, 850), 218, 8, 6, R=rot(90, 0, 0), seg=72)
    for k in range(16):
        a = 2 * PI * k / 16; L = 300 if k % 2 == 0 else 264
        IB.spike(p, M["oro"], V(0, math.cos(a) * 212, 850 + math.sin(a) * 212), V(0, math.cos(a) * L, 850 + math.sin(a) * L), 9)
    return p


# ================================================================ GLI FNORD
def Guglia(f):
    """La guglia storta: origine al suolo, pende verso -X (il gioco la gira verso il centro); alta 1200."""
    p = Pezzo()
    pts = [V(40, 0, -20), V(10, 20, 330), V(-50, -10, 660), V(-80, 26, 940), V(-150, 0, 1180)]
    tube(p, M["chitina"], pts, 118, 26, 16, 34, ridges=15, depth=0.2)
    P = spline(pts, 13)
    for k in range(1, 12):
        r = 118 - 7.2 * k
        a = k * 2.1; d = V(math.cos(a), math.sin(a), 0.5)
        IB.spike(p, M["osso"], P[k] + d * r * 0.8, P[k] + d * (r + 80), 16)
        if k % 2:
            d2 = V(math.cos(a + 2), math.sin(a + 2), 0)
            ball(p, M["uovo"], P[k] + d2 * r * 0.92, V(24, 24, 34), seg=14, ring=10)
    ball(p, M["vlux"], V(-154, 0, 1200), V(56, 56, 72), seg=22, ring=14)
    for k in range(5):
        a = 2 * PI * k / 5; d = V(math.cos(a), math.sin(a), 0)
        tube(p, M["osso"], [V(-146, 0, 1130) + d * 30, V(-152, 0, 1200) + d * 84, V(-158, 0, 1300) + d * 30], 13, 3, 8, 10)
    return p


def Uova(f):
    """Il nido di uova: origine a terra."""
    p = Pezzo()
    for (x, y, r, h) in ((0, 0, 92, 150), (-140, 110, 74, 120), (60, 150, 60, 96), (120, -40, 50, 78), (-110, -90, 56, 90)):
        ball(p, M["uovo"], (x, y, h * 0.85), V(r, r, h), seg=24, ring=16)
        for k in range(5):
            a = 2 * PI * k / 5 + x
            tube(p, M["chitina"], [V(x + math.cos(a) * r * 1.02 * math.cos(e), y + math.sin(a) * r * 1.02 * math.cos(e), h * 0.85 + math.sin(e) * h * 1.02) for e in (-0.9, -0.3, 0.3, 0.8)], 13, 4, 8, 10)
    for k in range(9):
        a = 2 * PI * k / 9
        tube(p, GB.VERDE, [V(math.cos(a) * 60, math.sin(a) * 60, 20), V(math.cos(a) * 200, math.sin(a) * 200, 30), V(math.cos(a + 0.3) * 270, math.sin(a + 0.3) * 270, 0)], 22, 8, 8, 10)
    return p


def Corona(f):
    """La cima dell'alveare: gli occhi e le spine; origine in cima (z 850)."""
    p = Pezzo()
    ball(p, GB.VERDE, (0, 0, 20), V(210, 210, 120), seg=32, ring=16, disp=lambda d: 1 + 0.06 * math.sin(d[0] * 9) * math.sin(d[1] * 8))
    for k in range(8):
        a = 2 * PI * k / 8; d = V(math.cos(a), math.sin(a), 0)
        ball(p, M["ferro"], d * 172 + V(0, 0, 60), 46, seg=18, ring=12); ball(p, M["vlux"], d * 182 + V(0, 0, 63), 42, seg=20, ring=12)
        a += PI / 8; d = V(math.cos(a), math.sin(a), 0)
        tube(p, M["osso"], [d * 150 + V(0, 0, 90), d * 250 + V(0, 0, 220), d * 190 + V(0, 0, 420)], 30, 4, 10, 14)
    ball(p, M["uovo"], (0, 0, 130), V(84, 84, 110), seg=24, ring=14)
    return p


# ================================================================ LA CONTRAEREA E IL GENERATORE
def Contraerea(f):
    p = Pezzo(); s = ST[f]
    cyl(p, NERO, (0, 0, 0), (0, 0, 56), 200, 186, 36)
    cyl(p, s["trim"], (0, 0, 50), (0, 0, 78), 176, 160, 36)
    for k in range(8):
        a = 2 * PI * k / 8 + PI / 8; d = V(math.cos(a), math.sin(a), 0)
        if f == "V":
            tube(p, M["chitina"], [d * 90 + V(0, 0, 100), d * 190 + V(0, 0, 130), d * 235 + V(0, 0, 0)], 22, 8, 8, 12)
        else:
            box(p, s["main"], d * 172 + V(0, 0, 44), (64, 80, 70), R=rot(0, math.degrees(a), 0), bev=0.2)
    cyl(p, s["main"], (0, 0, 74), (0, 0, 215), 96, 80, 28)
    if f == "R":
        slab(p, M["rosso"], (-10, 0, 295), (270, 230, 150), bev=0.22, taper=0.8)
        for sy in SY:
            for k in range(3):
                box(p, M["rosso"], (-90 + k * 74, sy * 122, 300), (84, 20, 140), R=rot(0, 0, sy * 10), bev=0.2)
            IB.spike(p, M["ferro"], V(-100, sy * 80, 360), V(-190, sy * 130, 500), 24)
        lens_eye(p, (122, 0, 312), 50)
        lens_eye(p, (20, 0, 372), 26, (0.6, 0, 0.8))
        veins(p, f, [(100, 60, 366), (0, 90, 376), (-110, 70, 370)], 7); veins(p, f, [(100, -60, 366), (0, -90, 376), (-110, -70, 370)], 7)
    elif f == "O":
        ball(p, M["marmo"], (-10, 0, 285), V(150, 130, 98), seg=32, ring=16, exp=2.5)
        band_ring(p, M["oro"], (-10, 0, 285), 146, 24, 10, seg=56)
        ball(p, M["oro"], (-20, 0, 350), V(80, 74, 56), seg=26, ring=12)
        IB.eye(p, (112, 0, 300), 44, (1, 0, 0), iris="luce")
        band_ring(p, M["oro"], (-90, 0, 340), 190, 18, 10, R=rot(90, 0, 0), seg=64); band_ring(p, M["luce"], (-90, 0, 340), 204, 6, 5, R=rot(90, 0, 0), seg=64)
        for sy in SY:
            for k in range(5):
                R = rot(48 - k * 15, 180 - sy * 40, 0)
                ball(p, M["piuma"], V(-70, sy * 110, 320) + R @ V(120 - k * 10, 0, 0), V(120 - k * 12, 5, 20), R=R, seg=18, ring=8)
    else:
        ball(p, GB.VERDE, (-20, 0, 285), V(160, 130, 100), seg=32, ring=18, disp=lambda d: 1 + 0.05 * math.sin(d[0] * 9) * math.sin(d[1] * 8))
        for k in range(4):
            shell(p, M["chitina2"], (-60 + k * 34, 0, 285), (128, 136, 108), (-180, 180), (24, 90), thick=9, trim=M["osso"], trim_r=3) if k < 2 else None
            IB.spike(p, M["osso"], V(-130 + k * 50, 0, 372), V(-160 + k * 50, 0, 480 - k * 14), 17)
        for sy in SY:
            for (x, y, z, r) in ((124, 32, 318, 30), (100, 74, 330, 21), (128, 22, 272, 16), (66, 104, 322, 15)):
                ball(p, M["ferro"], (x - 4, sy * y, z), r * 1.1, seg=16, ring=10); ball(p, M["vlux"], (x + 4, sy * y, z), r, seg=18, ring=12)
    glow = {"R": M["rlux"], "O": M["luce"], "V": M["vlux"]}[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    for sy in SY:                                                     # i due cannoni, bocca a x 480
        y = sy * 65
        slab(p, s["main"] if f != "V" else M["osso"], (120, y, 292), (150, 62, 62), bev=0.25, taper=0.85)
        cyl(p, metal, (180, y, 300), (440, y, 300), 22, 17, 18)
        for k in range(4):
            cyl(p, NERO if f != "O" else M["marmo"], (215 + k * 44, y, 300), (233 + k * 44, y, 300), 29, 29, 18)
        cyl(p, metal, (430, y, 300), (484, y, 300), 30, 27, 18)
        cyl(p, glow, (482, y, 300), (488, y, 300), 17, 17, 14)
    slab(p, NERO, (-150, 0, 330), (30, 150, 84), R=rot(12, 0, 0), bev=0.15)
    for k in range(4):
        slab(p, glow, (-168, -52 + k * 35, 330), (6, 12, 56), R=rot(12, 0, 0), bev=0.2)
    return p


def Generatore(f):
    p = Pezzo(); s = ST[f]
    glow = {"R": M["rlux"], "O": M["luce"], "V": M["vlux"]}[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    slab(p, NERO, (0, 0, 34), (320, 320, 68), bev=0.12)
    slab(p, s["main"], (0, 0, 92), (240, 240, 56), bev=0.18)
    giallo = Mat((0.95, 0.65, 0.05), 0.5, 0.1, glow=0.08)
    for sy in SY:
        for k in range(-2, 3):
            box(p, giallo, (k * 58, sy * 161, 36), (26, 6, 52), R=rot(24, 0, 0), bev=0.1)
    cyl(p, metal, (0, 0, 112), (0, 0, 180), 66, 40, 24)
    ball(p, glow, (0, 0, 290), V(66, 66, 92), seg=28, ring=16)
    for z in (225, 290, 355):
        band_ring(p, metal, (0, 0, z), 78 if z == 290 else 62, 12, 7, seg=44)
    for sx in SY:
        for sy in SY:
            q = V(sx * 92, sy * 92, 0)
            if f == "V":
                tube(p, M["osso"], [q + V(0, 0, 100), q * 1.3 + V(0, 0, 260), q * 0.8 + V(0, 0, 430), q * 0.25 + V(0, 0, 500)], 24, 7, 10, 18, ridges=8)
                ball(p, M["uovo"], q * 1.28 + V(0, 0, 230), V(20, 20, 30), seg=14, ring=10)
            elif f == "O":
                cyl(p, M["marmo"], q + V(0, 0, 115), q + V(0, 0, 400), 23, 20, 20)
                for z in (130, 250, 390):
                    band_ring(p, M["oro"], q + V(0, 0, z), 27, 14, 5, seg=24)
            else:
                loft(p, M["rosso"], [q + V(0, 0, 100), q * 1.15 + V(0, 0, 260), q * 0.9 + V(0, 0, 410), q * 1.3 + V(0, 0, 520)], [(28, 28), (26, 26), (20, 20), (4, 4)], ref=(1, 0, 0), seg=10, exp=2.8)
                tube(p, M["vena"], [q * 1.2 + V(0, 0, 130), q * 1.42 + V(0, 0, 260), q * 1.12 + V(0, 0, 400)], 7, 5, 6, 12)
    if f != "V":
        cyl(p, metal, (0, 0, 405), (0, 0, 440), 140, 120, 8 if f == "R" else 32)
        cyl(p, glow, (0, 0, 436), (0, 0, 450), 70, 64, 28)
    if f == "R":
        IB.spike(p, M["ferro"], V(0, 0, 440), V(0, 0, 560), 34)
    elif f == "O":
        band_ring(p, M["oro"], (0, 0, 500), 74, 12, 7, R=rot(90, 0, 0), seg=44); ball(p, M["luce"], (0, 0, 500), 24, seg=16, ring=10)
    else:
        ball(p, M["vlux"], (0, 0, 480), V(38, 38, 46), seg=20, ring=12)
    return p


def Scudo(f):
    """La cupola dello scudo: una rete sottile di esagoni di luce (11,5 m di raggio, 19,5 di altezza); origine a terra."""
    p = Pezzo()
    glow = {"R": M["rlux"], "O": M["luce"], "V": M["vlux"]}[f]
    q = lambda a, e: V(math.cos(a) * math.cos(e) * 1150, math.sin(a) * math.cos(e) * 1150, math.sin(e) * 1950)
    n, rows = 18, 8
    pt = lambda i, j: q(2 * PI * (i + 0.5 * (j % 2)) / n, 1.42 * (j / rows) ** 0.92)
    for j in range(rows):
        for i in range(n):
            a = pt(i, j)
            k = i if j % 2 == 0 else i + 1
            if (i + j // 2) % 3 != 0:
                tube(p, glow, [a, pt(k, j + 1)], 4.0, 4.0, 4, 2)
            if (i + j // 2) % 3 != 2:
                tube(p, glow, [a, pt(k - 1, j + 1)], 4.0, 4.0, 4, 2)
            if (i + j) % 3 == 0:
                tube(p, glow, [a, pt(i + 1, j)], 4.0, 4.0, 4, 3)
    return p


CAT = {}
PEZZI = {"R": ("Muri", "Torre", "Occhio", "Tetto", "Contraerea", "Generatore", "Scudo"), "O": ("Muri", "Colonna", "Frontone", "Cupola", "Contraerea", "Generatore", "Scudo"),
         "V": ("Muri", "Guglia", "Uova", "Corona", "Contraerea", "Generatore", "Scudo")}
TRI = {"Muri": 16000, "Torre": 5000, "Tetto": 7000, "Cupola": 10000, "Contraerea": 8000, "Generatore": 6000}
for _f in "ROV":
    for _n in PEZZI[_f]:
        CAT["CAS_%s_%s" % (_f, _n)] = ((lambda n, f: (lambda: Pezzo().join(globals()[n](f), s=K)))(_n, _f), TRI.get(_n, 5000))
IB.CAT = CAT


# dove vanno i pezzi (cm veri): (nome, x, y, z, giro, scala). Le STESSE misure sono in Terra/EyeBarracksLook.cpp
POSTI = {
    "R": [("Muri", 0, 0, 0, 0, 1)] + [("Torre", sx * 560, sy * 560, 0, 0, 1) for sx in SY for sy in SY] + [("Occhio", 622, 0, 590, 0, 1), ("Tetto", -60, 0, 745, 0, 1)],
    "O": [("Muri", 0, 0, 0, 0, 1)] + [("Colonna", 560, y, 98, 0, 1) for y in (-480, -160, 160, 480)] + [("Frontone", 560, 0, 720, 0, 1), ("Cupola", -150, 0, 762, 0, 1)],
    "V": [("Muri", 0, 0, 0, 0, 1), ("Guglia", -300, -300, 0, 225, 1), ("Guglia", -260, 330, 0, 128, 1.2), ("Guglia", 150, -360, 0, -67, 0.88), ("Uova", 640, 480, 0, 0, 1), ("Uova", 610, -510, 0, 200, 1), ("Corona", 0, 0, 850, 0, 1)],
}


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V"]
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT if k[4] in sc], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for f in sc:
        for o in list(bpy.data.objects):
            if o.name.endswith("_c"):
                bpy.data.objects.remove(o)
        for (n, x, y, z, yaw, s) in POSTI[f]:
            IB.metti("CAS_%s_%s" % (f, n), (x * K, y * K, z * K), R=(0, yaw, 0), s=s)
        IB.metti("CAS_%s_Scudo" % f, (0, 0, 0)); IB.metti("CAS_%s_Contraerea" % f, (500 * K, -1350 * K, 0)); IB.metti("CAS_%s_Generatore" % f, (500 * K, 1250 * K, 0))
        for o in IB._obj.values():
            o.hide_render = True
        IB.photo(os.path.join(cart, "cas_" + f + ".png"), (0, 0, 130), 1150, yaw=28.0, pitch=13, size=(1500, 900), lens=38, sky=(0.35, 0.36, 0.4), samples=16)


if __name__ == "__main__":
    main()

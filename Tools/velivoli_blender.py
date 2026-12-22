# EYE IN THE SKY - (Claude di Simo) CACCIA, NAVI DA SBARCO E CAPSULE DELLE FAZIONI (Terra/EyeSkyCraft.cpp), rif. 11, 13, 14.
#   VOL_<F>_Caccia   la fusoliera (X avanti, origine al centro). Nel gioco x4 in cielo (circa 44 m), x1 nelle pattuglie dello spazio
#   VOL_<F>_Ala      l'ala destra (+Y, origine sull'attacco); per l'oro c'e' gia' INC_O_Ala
#   VOL_<F>_Motore   il motore destro (origine al centro), con la fiamma
#   VOL_<F>_Sbarco   lo scafo della nave da sbarco, con la stiva aperta sotto (nel gioco x10: 110 m)
#   VOL_<F>_Gondola  un reattore della nave da sbarco, puntato a terra (origine al centro)
#   VOL_<F>_Capsula  la capsula di un soldato (origine a terra, alta 270)
#   VOL_<F>_Cassa    la cassa da sbarco di un mezzo (origine a terra, 700 x 460, alta 380)
# Uso: blender -b --factory-startup --python Tools/velivoli_blender.py -- foto|fbx <cartella> [R O V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
ST, A, strip, flair, veins = GB.ST, GB.A, GB.strip, GB.flair, GB.veins
NERO = GB.NERO
SY = (-1, 1)
# in gioco i colori accesi al massimo diventano bianchi: qui brillano meno e tengono la tinta
for _k, _g in (("rlux", 0.24), ("iride", 0.3), ("fuoco", 0.5), ("vlux", 0.24), ("uovo", 0.1), ("luce", 0.36), ("azzurro", 0.3), ("piuma", 0.3)):
    M[_k].glow = _g


def lens_eye(p, c, r, d=(1, 0, 0)):
    """L'occhio-obiettivo dei rossi (rif. 14): la ghiera di ferro, l'iride a raggi, la pupilla tonda."""
    c = V(*c); d = unit(V(*d))
    R = rot(math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])), 0)
    cyl(p, M["ferro"], c - d * r * 0.7, c + d * r * 0.1, r * 1.28, r * 1.18, 28, 0.15)
    cyl(p, M["rosso2"], c + d * r * 0.05, c + d * r * 0.2, r * 1.1, r * 1.0, 28, 0.2)
    ball(p, M["rlux"], c + d * r * 0.1, V(r * 0.3, r * 0.86, r * 0.86), R=R, seg=28, ring=12)
    for k in range(14):
        a = 2 * PI * k / 14
        q = c + d * r * 0.34 + R @ V(0, math.cos(a), math.sin(a)) * r * 0.5
        ball(p, M["iride"], q, V(r * 0.08, r * 0.22, r * 0.06), R=R @ rot(0, 0, math.degrees(a)), seg=8, ring=6)
    ball(p, M["pupilla"], c + d * r * 0.36, V(r * 0.12, r * 0.3, r * 0.3), R=R, seg=16, ring=8)


def flame(p, mat, c, r, L, d=(-1, 0, 0)):
    c = V(*c); d = unit(V(*d))
    cyl(p, M["fuoco"] if mat != M["vlux"] else mat, c, c + d * L * 0.25, r * 0.8, r * 0.7, 14, 0.1)
    cyl(p, mat, c + d * L * 0.2, c + d * L, r * 0.68, r * 0.06, 14, 0.05)


def wing(p, mat, edge, root, tip, cr, ct, thick, sweep_pts=9):
    """Un'ala piena: root/tip (attacco e punta), cr/ct (corda), col bordo davanti scuro."""
    root, tip = V(*root), V(*tip)
    ts = np.linspace(0, 1, sweep_pts)
    path = [root + (tip - root) * t for t in ts]
    loft(p, mat, path, [((cr + (ct - cr) * t) / 2, max(3.0, thick * (1 - 0.75 * t))) for t in ts], ref=(1, 0, 0), seg=14, exp=1.5)
    lead = [q + V((cr + (ct - cr) * t) * 0.47, 0, 0) for q, t in zip(path, ts)]
    tube(p, edge, lead, thick * 0.55, thick * 0.25, seg=8, n=sweep_pts)


# ================================================================ I CACCIA
def Caccia(f):
    p = Pezzo(); s = ST[f]
    if f == "R":
        xs = [-430, -330, -180, 0, 170, 300, 390]
        loft(p, M["rosso"], [V(x, 0, z) for x, z in zip(xs, (18, 20, 22, 20, 12, 4, 0))],
             [(62, 70), (88, 104), (104, 132), (108, 140), (98, 124), (84, 100), (70, 80)], ref=(0, 0, 1), seg=22, exp=2.8)
        lens_eye(p, (398, 0, 0), 62)
        for sy in SY:
            lens_eye(p, (318, sy * 104, 34), 22, (0.85, sy * 0.5, 0.1))
            lens_eye(p, (250, sy * 116, -58), 26, (0.9, sy * 0.4, -0.1))
            # le mandibole sotto l'occhio, i cannoni
            loft(p, M["rosso"], [V(120, sy * 120, -40), V(250, sy * 118, -92), V(380, sy * 84, -104), V(500, sy * 44, -92)],
                 [(34, 26), (34, 24), (24, 18), (5, 4)], ref=(0, 0, 1), seg=12, exp=2.6)
            cyl(p, M["ferro"], (240, sy * 150, -84), (520, sy * 150, -84), 13, 10, 14)
            cyl(p, M["ferro"], (470, sy * 150, -84), (530, sy * 150, -84), 17, 17, 12)
            # le costole scoperte coi muscoli accesi
            for k in range(6):
                tube(p, M["ferro"], [V(60 - k * 34, sy * 118, 60), V(64 - k * 34, sy * 150, 6), V(60 - k * 34, sy * 120, -52)], 8, 8, 8, 10)
                tube(p, M["vena"], [V(43 - k * 34, sy * 118, 48), V(47 - k * 34, sy * 140, 4), V(43 - k * 34, sy * 118, -44)], 7, 7, 6, 8)
            # le lastre a scaglie sul dorso
            for k in range(5):
                A(p, f, (240 - k * 118, sy * 66, 104 + (8 if 0 < k < 4 else -6)), (128, 92, 22), R=rot(-3, 0, sy * 26), taper=0.72, bev=0.25)
            A(p, f, (-250, sy * 126, 10), (190, 26, 92), taper=0.7, bev=0.25)
            veins(p, f, [(330, sy * 60, 78), (200, sy * 104, 88), (60, sy * 120, 92), (-150, sy * 118, 90), (-330, sy * 80, 76)], 5)
        A(p, f, (40, 0, 132), (210, 70, 22), mat="joint", bev=0.3)
        for k in range(5):
            strip(p, f, (-30 + k * 34, 0, 146), (10, 74, 6))
        lens_eye(p, (-110, 0, 140), 22, (0.5, 0, 0.86))
        # la gobba col motore di mezzo e la pinna
        loft(p, M["rosso"], [V(-140, 0, 110), V(-260, 0, 132), V(-400, 0, 126)], [(30, 40), (52, 60), (48, 54)], ref=(0, 0, 1), seg=16, exp=2.4)
        cyl(p, M["ferro"], (-395, 0, 126), (-440, 0, 126), 50, 42, 20)
        flame(p, M["rlux"], (-440, 0, 126), 38, 190)
        wing(p, M["rosso"], M["ferro"], (-280, 0, 160), (-420, 0, 330), 170, 60, 14)
        cyl(p, M["ferro"], (-420, 0, 18), (-470, 0, 18), 66, 56, 22)
        flame(p, M["rlux"], (-470, 0, 18), 50, 260)
    elif f == "O":
        xs = [-400, -300, -150, 20, 200, 370, 500, 570]
        loft(p, M["marmo"], [V(x, 0, z) for x, z in zip(xs, (10, 10, 8, 4, -4, -14, -22, -26))],
             [(40, 52), (62, 100), (72, 130), (70, 116), (58, 86), (42, 58), (24, 32), (6, 8)], ref=(0, 0, 1), seg=26, exp=2.3)
        ball(p, M["oro"], (210, 0, 40), V(150, 52, 44), R=rot(-6, 0, 0), seg=28, ring=14)              # la cupola d'oro
        for k in range(3):
            band_ring(p, M["marmo"], (130 + k * 74, 0, 38 - k * 5), 55 - abs(k - 1) * 5, 7, 5, R=rot(90, 0, 0), seg=32)
        tube(p, M["oro"], [V(80, 0, 78), V(210, 0, 88), V(350, 0, 44)], 5, 4, 8, 12)
        tube(p, M["oro"], [V(360, 0, 30), V(450, 0, 8), V(560, 0, -20)], 5, 3, 8, 10)
        for sy in SY:
            # le prese d'aria coi bordi d'oro, i motori accanto
            loft(p, M["marmo"], [V(150, sy * 104, -8), V(20, sy * 138, -4), V(-160, sy * 130, 4), V(-330, sy * 92, 10)],
                 [(34, 32), (48, 48), (50, 46), (36, 34)], ref=(0, 0, 1), seg=16, exp=2.8)
            band_ring(p, M["oro"], (152, sy * 104, -8), 35, 14, 6, R=rot(90, 0, 0), seg=32)
            ball(p, NERO, (148, sy * 104, -8), V(8, 28, 28), seg=16, ring=8)
            flair(p, f, (30, sy * 184, -2), (0, sy, 0.2))
            cyl(p, M["oro"], (-320, sy * 92, 12), (-390, sy * 88, 12), 38, 30, 20)
            flame(p, M["luce"], (-390, sy * 88, 12), 27, 220)
            # le lance d'oro
            cyl(p, M["oro"], (170, sy * 150, -46), (300, sy * 150, -46), 15, 12, 14)
            cyl(p, M["oro"], (290, sy * 150, -46), (560, sy * 150, -46), 6, 3, 10)
            ball(p, M["luce"], (300, sy * 150, -46), 13, seg=12, ring=8)
            veins(p, f, [(420, sy * 36, 4), (300, sy * 72, 12), (180, sy * 92, 30), (0, sy * 108, 46), (-200, sy * 92, 52)], 4)
            veins(p, f, [(430, sy * 40, -34), (260, sy * 78, -44), (60, sy * 90, -56)], 4)
            # le pinne a V dietro, sopra e sotto
            wing(p, M["marmo"], M["oro"], (-250, sy * 60, 44), (-430, sy * 170, 210), 130, 34, 10)
            wing(p, M["marmo"], M["oro"], (-250, sy * 60, -40), (-410, sy * 150, -200), 110, 30, 9)
        cyl(p, M["oro"], (-395, 0, 10), (-430, 0, 10), 48, 40, 22)
        flame(p, M["luce"], (-430, 0, 10), 36, 280)
    else:
        # LA MOSCA CANNONIERA (rif. 11)
        xs = [-470, -390, -250, -80, 100, 220, 300]
        loft(p, GB.VERDE, [V(x, 0, z) for x, z in zip(xs, (36, 40, 46, 44, 30, 14, 4))],
             [(24, 30), (66, 74), (96, 112), (112, 134), (110, 130), (98, 112), (70, 84)], ref=(0, 0, 1), seg=20, exp=3.0)
        for k in range(5):
            A(p, f, (-300 + k * 104, 0, 138 + (12 if 0 < k < 4 else -4)), (112, 150, 24), R=rot(-5, 0, 0), taper=0.74, bev=0.25)
            for sy in SY:
                A(p, f, (-300 + k * 104, sy * 116, 74), (108, 24, 88), R=rot(0, 0, sy * 22), taper=0.8, bev=0.25)
        for k in range(5):
            box(p, NERO, (-120 + k * 24, 0, 164), (12, 84, 10), bev=0.3)
        for sy in SY:
            # gli occhi sfaccettati
            ball(p, M["ferro"], (262, sy * 72, 26), V(86, 70, 92), seg=28, ring=16)
            ball(p, M["uovo"], (276, sy * 82, 28), V(84, 66, 86), seg=28, ring=16)
            for i in range(9):
                for j in range(-4, 5):
                    az = -8 + i * 13 + (6.5 if j % 2 else 0); el = j * 16
                    d = V(math.cos(math.radians(el)) * math.cos(math.radians(az)), sy * math.cos(math.radians(el)) * math.sin(math.radians(az)), math.sin(math.radians(el)))
                    ball(p, M["vlux"], V(276, sy * 82, 28) + d * V(84, 66, 86), V(4, 8, 8), R=rot(el, sy * az, 0), seg=6, ring=5)
            # le mitragliatrici sotto il muso
            A(p, f, (250, sy * 56, -92), (150, 40, 38), mat="joint")
            for q in (-9, 9):
                cyl(p, M["ferro"], (310, sy * 56 + q, -92), (500, sy * 56 + q, -92), 7, 6, 10)
            cyl(p, M["ferro"], (470, sy * 56, -92), (496, sy * 56, -92), 18, 18, 14)
            # le antenne, le zampe coi pattini
            tube(p, M["ferro"], [V(200, sy * 26, 116), V(250, sy * 40, 180), V(330, sy * 60, 220)], 4, 2, 6, 10)
            for x in (150, -10, -170):
                tube(p, M["ferro"], [V(x, sy * 90, -44), V(x + 20, sy * 176, -70), V(x - 10, sy * 190, -150)], 15, 9, 10, 14)
                ball(p, NERO, (x + 20, sy * 176, -70), 20, seg=14, ring=8)
                box(p, M["ferro"], (x, sy * 192, -158), (100, 26, 10), bev=0.4)
            ball(p, NERO, (20, sy * 118, 118), 34, seg=18, ring=10)                                      # l'attacco delle ali
            band_ring(p, M["vlux"], (20, sy * 118, 118), 30, 6, 5, R=rot(0, 0, sy * -50), seg=24)
        A(p, f, (280, 0, -30), (90, 60, 70), mat="joint")
        ball(p, NERO, (300, 0, 78), V(40, 26, 30), seg=16, ring=10)
        cyl(p, NERO, (-455, 0, 36), (-490, 0, 36), 42, 34, 18)
        flame(p, M["vlux"], (-490, 0, 36), 30, 200)
    return p


def Ala(f):
    p = Pezzo()
    if f == "R":
        # freccia in avanti, la punta accesa, la fascia scura (rif. 14)
        wing(p, M["rosso"], M["ferro"], (0, -10, 0), (-40, 170, 40), 230, 190, 26)
        wing(p, M["rosso"], M["ferro"], (-40, 160, 38), (-260, 520, -20), 200, 46, 20)
        for k in range(4):
            t = k / 4
            A(p, "R", (-60 - t * 190, 190 + t * 300, 48 - t * 55), (120 - t * 70, 76, 12), R=rot(0, -30, 6), taper=0.8, bev=0.3)
        for k in range(5):
            t = k / 5
            box(p, M["ferro"], (-130 - t * 170, 200 + t * 280, 34 - t * 50), (60 - t * 26, 58, 26 - t * 12), R=rot(0, -30, 6), bev=0.3)
        ball(p, M["rlux"], (-268, 530, -22), V(30, 14, 12), seg=14, ring=8)
        veins(p, "R", [(60, 0, 26), (20, 110, 50), (-60, 220, 42), (-170, 380, 12)], 6)
    elif f == "V":
        # L'ALA DI LIBELLULA: il braccio di ferro, la lamina che brilla, le nervature (rif. 11)
        tip = V(-250, 640, 210)
        arm = [V(0, 0, 0), V(20, 160, 66), V(-60, 400, 150), tip]
        tube(p, M["ferro"], arm, 17, 4, 10, 16)
        for t in (0.0, 0.33):
            q = spline(arm, 10)[int(t * 9)]
            ball(p, NERO, q, 25 - t * 20, seg=16, ring=10)
        for (a0, L, W, an, dz) in ((0.16, 560, 86, 0, 0), (0.05, 330, 58, -34, -16)):
            R = rot(18, 112 - an, 0)
            c = V(-40, 70, 40 + dz) + R @ V(L * 0.55, 0, 0) + V(-70, 0, 0)
            ball(p, M["uovo"], c, V(L * 0.5, W, 2.2), R=R, seg=36, ring=6)
            rim = [c + R @ V(math.cos(u) * L * 0.5, math.sin(u) * W, 0) for u in np.linspace(0, 2 * PI, 40, endpoint=False)]
            ring_tube(p, GB.VERDE, rim, 4.5, 6)
            for k in range(6):
                u = -0.75 + k * 0.3
                a = c + R @ V(-L * 0.48, 0, 0); b = c + R @ V(math.cos(u) * L * 0.46, math.sin(u) * W * 0.95, 0)
                tube(p, M["vlux"], [a, (a + b) / 2 + R @ V(0, math.sin(u) * W * 0.35, 0), b], 3.2, 1.6, 5, 10)
            for k in range(5):
                x = -0.25 + k * 0.15; w = W * math.sqrt(max(0, 1 - (2 * x) ** 2)) * 0.95
                tube(p, M["vlux"], [c + R @ V(x * L, -w, 0), c + R @ V(x * L + 14, 0, 0), c + R @ V(x * L, w, 0)], 1.8, 1.8, 5, 8)
    return p


def Motore(f):
    p = Pezzo(); s = ST[f]
    glow = M["rlux"] if f == "R" else M["vlux"]
    main = s["main"]
    xs = np.linspace(130, -120, 10)
    loft(p, main, [V(x, 0, 0) for x in xs], [46 + 18 * math.sin(PI * min(1, i / 9 * 1.15)) for i in range(10)], ref=(0, 0, 1), seg=24, exp=2.2)
    band_ring(p, M["ferro"], (130, 0, 0), 48, 24, 8, R=rot(90, 0, 0), seg=32)
    ball(p, NERO, (124, 0, 0), V(10, 42, 42), seg=20, ring=8)
    for k in range(10):
        a = 2 * PI * k / 10
        box(p, M["ferro"], (134, math.cos(a) * 24, math.sin(a) * 24), (6, 34, 7), R=rot(0, 0, math.degrees(a)) @ rot(0, 0, 0), bev=0.3)
    ball(p, glow, (136, 0, 0), V(12, 13, 13), seg=14, ring=8)
    cyl(p, M["ferro"], (-115, 0, 0), (-160, 0, 0), 52, 42, 22)
    for k in range(12):
        a = 2 * PI * k / 12
        box(p, M["ferro"], (-140, math.cos(a) * 50, math.sin(a) * 50), (44, 12, 7), R=rot(0, 0, math.degrees(a) + 90), bev=0.3)
    flame(p, glow, (-160, 0, 0), 38, 260)
    A(p, f, (10, -50, 0), (110, 60, 54), mat="joint")                                                    # l'attacco
    if f == "R":
        for a in (60, -50, -5):
            d = V(-0.55, math.cos(math.radians(a)), math.sin(math.radians(a)))
            wing(p, M["rosso"], M["ferro"], V(-60, 0, 0) + d * 45, V(-60, 0, 0) + d * 190, 110, 26, 9)
        for k in range(4):
            tube(p, M["ferro"], [V(110 - k * 5, -30 + k * 16, 60), V(60, -60 + k * 20, 78), V(0, -40 + k * 16, 66)], 6, 6, 6, 8)
    else:
        # l'aletta coi missili
        wing(p, GB.VERDE, M["ferro"], (0, 50, -14), (-90, 300, -50), 150, 80, 11)
        for (y, x) in ((130, 0), (200, -22), (268, -46)):
            z = -44 - (y - 50) * 0.14
            cyl(p, M["ferro"], (x - 60, y, z - 14), (x + 60, y, z - 14), 11, 11, 12)
            cyl(p, M["osso"], (x + 60, y, z - 14), (x + 96, y, z - 14), 11, 2, 12)
            box(p, M["ferro"], (x - 50, y, z - 14), (26, 44, 4), bev=0.3); box(p, M["ferro"], (x - 50, y, z - 14), (26, 4, 44), bev=0.3)
            box(p, NERO, (x, y, z + 2), (50, 8, 20), bev=0.3)
        flair(p, "V", (60, 0, 66), (0, 0, 1))
    return p


# ================================================================ LA NAVE DA SBARCO (circa 1/10: 1100 x 480)
def Sbarco(f):
    p = Pezzo(); s = ST[f]
    if f == "R":
        loft(p, M["rosso2"], [V(-600, 0, 0), V(-480, 0, 0), V(-100, 0, 10), V(300, 0, 6), V(520, 0, -20)],
             [(80, 150), (124, 210), (136, 236), (126, 214), (84, 130)], ref=(0, 0, 1), seg=20, exp=4.0)
        for k in range(8):
            for sy in SY:
                A(p, f, (-470 + k * 128, sy * 128, 142 - (k == 7) * 20), (142, 176, 26), R=rot(-4, 0, sy * 16), taper=0.74, bev=0.22)
                A(p, f, (-470 + k * 128, sy * 236, 30), (136, 26, 150), R=rot(0, 0, sy * 9), taper=0.8, bev=0.22)
                box(p, M["rlux"], (-420 + k * 118, sy * 246, -54), (56, 8, 12), bev=0.3)
        lens_eye(p, (520, 0, -10), 92)
        for sy in SY:
            lens_eye(p, (470, sy * 150, 40), 34, (0.85, sy * 0.5, 0))
            loft(p, M["rosso"], [V(330, sy * 200, -70), V(500, sy * 190, -130), V(660, sy * 120, -140), V(780, sy * 40, -110)],
                 [(54, 40), (48, 36), (32, 24), (6, 5)], ref=(0, 0, 1), seg=14, exp=2.8)
            cyl(p, M["ferro"], (380, sy * 90, 150), (640, sy * 90, 150), 14, 11, 14)
            A(p, f, (360, sy * 90, 148), (120, 60, 50), mat="joint")
            veins(p, f, [(440, sy * 100, 110), (250, sy * 180, 140), (0, sy * 210, 150), (-250, sy * 200, 142), (-500, sy * 150, 110)], 8)
            for k in range(4):
                IB.spike(p, M["ferro"], V(-420 + k * 190, sy * 60, 160), V(-470 + k * 190, sy * 90, 270), 15)
        A(p, f, (-260, 0, 200), (280, 190, 110), taper=0.72, bev=0.25)                                       # il ponte
        box(p, M["rlux"], (-124, 0, 214), (10, 110, 22), bev=0.3)
    elif f == "O":
        loft(p, M["marmo"], [V(-600, 0, 20), V(-450, 0, 10), V(-100, 0, 0), V(300, 0, 0), V(500, 0, 0), V(600, 0, 0)],
             [(56, 90), (110, 190), (132, 236), (122, 210), (98, 150), (74, 104)], ref=(0, 0, 1), seg=30, exp=2.6)
        for k, (x, ry, rz) in enumerate(((-420, 204, 118), (-140, 240, 136), (160, 230, 134), (420, 168, 104))):
            pts = [V(x, math.cos(a) * ry, math.sin(a) * rz) for a in np.linspace(0, 2 * PI, 56, endpoint=False)]
            ring_tube(p, M["oro"], pts, 11, 8)
        # la navata: colonne, finestre alte, la cupola con l'occhio
        A(p, f, (-150, 0, 160), (560, 170, 90), taper=0.86, bev=0.2)
        strip(p, f, (-150, 0, 206), (560, 172, 8))
        for k in range(8):
            for sy in SY:
                cyl(p, M["oro"], (-390 + k * 66, sy * 84, 124), (-390 + k * 66, sy * 84, 206), 8, 7, 12)
                box(p, M["azzurro"], (-357 + k * 66, sy * 82, 166), (26, 8, 54), bev=0.4)
                box(p, M["luce"], (-440 + k * 118, sy * 232, 0), (50, 10, 14), bev=0.4)
        ball(p, M["oro"], (-150, 0, 210), V(92, 80, 70), seg=32, ring=16)
        IB.spike(p, M["oro"], V(-150, 0, 270), V(-150, 0, 420), 10)
        band_ring(p, M["oro"], (-150, 0, 330), 60, 10, 6, R=rot(20, 0, 0), seg=48)
        # la prua: l'occhio d'oro nell'aureola coi raggi
        cyl(p, M["oro"], (590, 0, 0), (622, 0, 0), 92, 78, 36)
        ball(p, NERO, (620, 0, 0), V(22, 66, 66), seg=28, ring=12)
        ball(p, M["luce"], (632, 0, 0), V(20, 46, 46), seg=28, ring=12)
        ball(p, M["pupilla"], (650, 0, 0), V(8, 10, 34), seg=16, ring=8)
        band_ring(p, M["oro"], (600, 0, 0), 168, 26, 10, R=rot(90, 0, 0), seg=64)
        band_ring(p, M["luce"], (600, 0, 0), 180, 8, 5, R=rot(90, 0, 0), seg=64)
        for k in range(16):
            a = 2 * PI * k / 16
            IB.spike(p, M["oro"], V(600, math.cos(a) * 172, math.sin(a) * 172), V(585, math.cos(a) * (250 if k % 2 == 0 else 214), math.sin(a) * (250 if k % 2 == 0 else 214)), 10)
        for sy in SY:
            veins(p, f, [(580, sy * 90, 30), (440, sy * 160, 44), (200, sy * 206, 60), (-100, sy * 220, 70), (-450, sy * 170, 60)], 7)
            wing(p, M["marmo"], M["oro"], (-460, sy * 120, 60), (-690, sy * 300, 300), 220, 60, 16)
    else:
        gro = lambda d: 1.0 + 0.05 * math.sin(d[0] * 9) + 0.03 * math.sin(d[1] * 11)
        ball(p, M["chitina2"], (-60, 0, 0), V(600, 236, 134), seg=40, ring=20, disp=gro)
        for k in range(8):                                                                                   # il carapace a segmenti
            x = -500 + k * 122; w = math.sqrt(max(0.05, 1 - ((x + 60) / 610) ** 2))
            shell(p, GB.VERDE, (x, 0, 6), (100, 244 * w, 150 * w), (-180, 180), (14, 90), thick=10, trim=M["chitina2"], trim_r=5)
            for sy in SY:
                IB.spike(p, M["osso"], V(x, sy * 150 * w, 110 * w), V(x - 40, sy * 230 * w, 230 * w), 13)
                ball(p, M["uovo"], (x + 50, sy * 226 * w, -10), V(26, 16, 26), seg=16, ring=10)
            IB.spike(p, M["osso"], V(x, 0, 150 * w), V(x - 50, 0, 150 * w + 90), 14)
        ball(p, GB.VERDE, (520, 0, 0), V(150, 140, 96), seg=30, ring=16)
        for sy in SY:
            for (x, y, z, r) in ((610, 56, 40, 34), (560, 104, 34, 24), (650, 22, 20, 17), (530, 84, 74, 16)):
                ball(p, M["ferro"], (x - 6, sy * y, z), r * 1.08, seg=20, ring=12); ball(p, M["vlux"], (x + 5, sy * y, z), r, seg=20, ring=12)
            tube(p, M["osso"], [V(610, sy * 90, -40), V(740, sy * 130, -80), V(820, sy * 50, -110)], 26, 5, 10, 14)   # le chele
            for x in (300, 60, -200, -420):                                                                     # le zampe raccolte
                tube(p, M["chitina"], [V(x, sy * 190, -50), V(x + 30, sy * 330, 60), V(x - 20, sy * 400, -120), V(x - 40, sy * 380, -240)], 21, 7, 10, 20, ridges=9)
        tube(p, M["chitina"], [V(-600, 0, 0), V(-760, 0, 40), V(-900, 0, 150)], 60, 14, 14, 18, ridges=8)
        ball(p, M["vlux"], (-910, 0, 158), 24, seg=16, ring=10)
    # la stiva aperta sotto: il bordo, le guide accese
    box(p, NERO, (0, 0, -136), (560, 260, 40), bev=0.12)
    for sy in SY:
        box(p, s["trim"], (0, sy * 138, -152), (590, 22, 22), bev=0.3)
        for k in range(9):
            box(p, s["glow"], (-240 + k * 60, sy * 112, -158), (34, 8, 6), bev=0.3)
    for sx in SY:
        box(p, s["trim"], (sx * 288, 0, -152), (22, 290, 22), bev=0.3)
    return p


def Gondola(f):
    """Un reattore puntato a terra: braccio verso lo scafo (-Y), ugello e fiamma in giu'."""
    p = Pezzo(); s = ST[f]
    glow = {"R": M["rlux"], "O": M["luce"], "V": M["vlux"]}[f]
    zs = np.linspace(120, -100, 9)
    loft(p, s["main"], [V(0, 0, z) for z in zs], [52 + 30 * math.sin(PI * min(1, i / 8 * 1.1)) for i in range(9)], ref=(1, 0, 0), seg=24, exp=2.3)
    band_ring(p, s["trim"], (0, 0, 118), 56, 20, 10, seg=36)
    ball(p, NERO, (0, 0, 118), V(48, 48, 14), seg=20, ring=8)
    cyl(p, M["ferro"] if f != "O" else M["oro"], (0, 0, -92), (0, 0, -136), 74, 60, 24)
    flame(p, glow, (0, 0, -136), 54, 210, (0, 0, -1))
    A(p, f, (0, -90, 10), (100, 130, 56), mat="joint")
    if f == "R":
        for k in range(6):
            a = PI * k / 5
            A(p, f, (math.cos(a) * 74, math.sin(a) * 74, 6), (22, 62, 150), R=rot(0, math.degrees(a), 0), bev=0.25)
        lens_eye(p, (0, 84, 20), 26, (0, 1, 0))
        IB.spike(p, M["ferro"], V(0, 50, 100), V(-30, 90, 230), 16)
    elif f == "O":
        for z in (70, 0, -60):
            band_ring(p, M["oro"], (0, 0, z), 84 - abs(z) * 0.12, 14, 8, seg=40)
        band_ring(p, M["oro"], (0, 0, 10), 130, 18, 9, R=rot(12, 0, 8), seg=64)
        for k in range(12):
            a = 2 * PI * k / 12
            ball(p, M["luce"], V(math.cos(a) * 134, math.sin(a) * 134, 10 + math.cos(a) * 26), 8, seg=8, ring=6)
    else:
        for k in range(7):
            a = PI * k / 6
            IB.spike(p, M["osso"], V(math.cos(a) * 60, math.sin(a) * 60, 80), V(math.cos(a) * 120, math.sin(a) * 120, 190), 13)
            ball(p, M["uovo"], (math.cos(a) * 76, math.sin(a) * 76, -10), V(14, 14, 30), seg=12, ring=8)
        tube(p, M["chitina"], [V(0, -150, 30), V(0, -90, 60), V(0, -40, 40)], 30, 24, 10, 10, ridges=5)
    return p


# ================================================================ CAPSULA E CASSA
def Capsula(f):
    p = Pezzo(); s = ST[f]
    prof = [(0, 34), (26, 62), (70, 76), (150, 78), (215, 66), (252, 40), (270, 12)]
    if f == "V":
        # L'UOVO: guscio di chitina aperto a spicchi, dentro brilla, le zampette che si piantano
        ball(p, M["uovo"], (0, 0, 138), V(66, 66, 122), seg=28, ring=18)
        for k in range(5):
            shell(p, GB.VERDE, (0, 0, 138), (77, 77, 134), (k * 72 + 6, k * 72 + 62), (-78, 74), thick=7, trim=M["osso"], trim_r=3)
            a = math.radians(k * 72 + 34); d = V(math.cos(a), math.sin(a), 0)
            tube(p, M["chitina"], [d * 40 + V(0, 0, 60), d * 104 + V(0, 0, 90), d * 112 + V(0, 0, 0)], 9, 4, 8, 12)
            IB.spike(p, M["osso"], d * 46 + V(0, 0, 236), d * 74 + V(0, 0, 300), 7)
    else:
        loft(p, s["main"], [V(0, 0, z) for z, r in prof], [r for z, r in prof], ref=(1, 0, 0), seg=26, exp=2.4 if f == "R" else 2.0)
        # il portello davanti con la feritoia
        A(p, f, (72, 0, 128), (22, 84, 170), mat="main", bev=0.25)
        strip(p, f, (84, 0, 212), (6, 84, 6)); strip(p, f, (84, 0, 46), (6, 84, 6))
        for sy in SY:
            strip(p, f, (84, sy * 42, 128), (6, 6, 170))
        for z in (28, 232):
            band_ring(p, s["trim"], (0, 0, z), 66 if z == 28 else 58, 18, 7, seg=40)
            band_ring(p, s["glow"], (0, 0, z), 72 if z == 28 else 64, 6, 4, seg=40)
        if f == "R":
            lens_eye(p, (86, 0, 160), 25)
            for k in range(6):
                a = 2 * PI * k / 6 + PI / 6; d = V(math.cos(a), math.sin(a), 0)
                A(p, f, d * 78 + V(0, 0, 118), (16, 50, 170), R=rot(0, math.degrees(a), 0), bev=0.25)
                IB.spike(p, M["ferro"], d * 64 + V(0, 0, 40), d * 92 + V(0, 0, -6), 9)
                IB.spike(p, M["ferro"], d * 52 + V(0, 0, 236), d * 70 + V(0, 0, 300), 9)
            veins(p, f, [(60, 60, 60), (40, 76, 120), (58, 58, 190)], 4); veins(p, f, [(60, -60, 60), (40, -76, 120), (58, -58, 190)], 4)
        else:
            flair(p, f, (86, 0, 160), (1, 0, 0))
            for sy in SY:
                for k in range(5):                                                                        # le alette di luce chiuse
                    R = rot(66 - k * 9, 180 - sy * 46, 0)
                    ball(p, M["piuma"], V(-36, sy * 74, 120) + R @ V(80 - k * 6, 0, 0), V(80 - k * 8, 3, 13), R=R, seg=16, ring=6)
            band_ring(p, M["oro"], (0, 0, 290), 44, 8, 5, R=rot(0, 0, 0), seg=40)
            ball(p, M["luce"], (0, 0, 290), 13, seg=14, ring=8)
            for k in range(8):
                a = 2 * PI * k / 8
                tube(p, M["oro"], [V(math.cos(a) * 64, math.sin(a) * 64, 34), V(math.cos(a) * 80, math.sin(a) * 80, 130), V(math.cos(a) * 60, math.sin(a) * 60, 226)], 4, 4, 6, 12)
    cyl(p, M["ferro"] if f != "O" else M["oro"], (0, 0, 0), (0, 0, 26), 40, 56, 20)
    return p


def Cassa(f):
    p = Pezzo(); s = ST[f]
    if f == "V":
        ball(p, M["uovo"], (0, 0, 190), V(320, 206, 160), seg=36, ring=18)
        for k in range(6):
            x = -270 + k * 108; w = math.sqrt(max(0.08, 1 - (x / 345) ** 2))
            shell(p, GB.VERDE, (x, 0, 180), (66, 232 * w, 196 * w), (-180, 180), (-30, 90), thick=9, trim=M["osso"], trim_r=4)
            IB.spike(p, M["osso"], V(x, 0, 180 + 194 * w), V(x - 30, 0, 260 + 194 * w), 11)
        for sx in SY:
            for sy in SY:
                tube(p, M["chitina"], [V(sx * 190, sy * 170, 130), V(sx * 300, sy * 270, 190), V(sx * 330, sy * 290, 0)], 22, 8, 10, 14, ridges=6)
    else:
        A(p, f, (0, 0, 190), (660, 420, 300), bev=0.14)
        for sx in SY:
            for sy in SY:
                A(p, f, (sx * 300, sy * 190, 180), (90, 90, 350), mat="under" if f == "R" else "main", bev=0.25)
                cyl(p, M["ferro"] if f == "R" else M["oro"], (sx * 300, sy * 190, 40), (sx * 300, sy * 190, 0), 40, 58, 18)
                flair(p, f, (sx * 300, sy * 236, 300), (0, sy, 0))
        for sy in SY:
            for k in range(5):
                A(p, f, (-200 + k * 100, sy * 212, 190), (78, 16, 220), bev=0.25)
                box(p, s["glow"], (-200 + k * 100, sy * 221, 100), (50, 5, 10), bev=0.3)
            strip(p, f, (0, sy * 214, 330), (560, 14, 14)); strip(p, f, (0, sy * 214, 52), (560, 14, 14))
        A(p, f, (334, 0, 180), (20, 280, 250), mat="joint")                                                  # il portellone
        for k in range(5):
            strip(p, f, (346, 0, 84 + k * 48), (8, 270, 10))
        for k in range(3):
            strip(p, f, (-180 + k * 180, 0, 342), (24, 420, 12))
        if f == "R":
            lens_eye(p, (0, 0, 344), 60, (0, 0, 1)); lens_eye(p, (346, 0, 250), 34)
        else:
            ball(p, M["oro"], (0, 0, 336), V(90, 90, 40), seg=28, ring=12); ball(p, M["luce"], (0, 0, 372), 20, seg=14, ring=8)
            band_ring(p, M["oro"], (0, 0, 400), 120, 16, 8, seg=56)
    return p


CAT = {}
for _f in "ROV":
    for _n, _t in (("Caccia", 13000), ("Ala", 5000), ("Motore", 5000), ("Sbarco", 20000), ("Gondola", 6000), ("Capsula", 6000), ("Cassa", 9000)):
        if _f == "O" and _n in ("Ala", "Motore"):
            continue
        CAT["VOL_%s_%s" % (_f, _n)] = ((lambda n, f: (lambda: globals()[n](f)))(_n, _f), _t)
CAT["INC_O_Ala"] = (IB.O_Ala, 9000)          # solo per le foto: nel gioco ci sono gia'
CAT["INC_O_Anello"] = (IB.O_Anello, 9000)
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V"]
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT if k.startswith("VOL_") and k[4] in sc], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for f in sc:
        for o in list(bpy.data.objects):
            if o.name.endswith("_c"):
                bpy.data.objects.remove(o)
        P = "VOL_%s_" % f
        z = 420
        IB.metti(P + "Caccia", (0, -900, z))
        for mir in (False, True):
            sy = -1 if mir else 1
            if f == "O":
                IB.metti("INC_O_Ala", (-60, -900 + sy * 130, z + 20), s=0.42, mir=mir)
            else:
                IB.metti(P + "Ala", (-20, -900 + sy * 118, z + (10 if f == "R" else 118)), mir=mir)
                IB.metti(P + "Motore", (-190, -900 + sy * 210, z - 20), mir=mir)
            for x in (360, -360):
                IB.metti(P + "Gondola", (x, 750 + sy * 390, z), mir=mir)
        if f == "O":
            IB.metti("INC_O_Anello", (-20, -900, z), s=0.42); IB.metti("INC_O_Anello", (-70, -900, z), s=0.32)
        IB.metti(P + "Sbarco", (0, 750, z))
        IB.metti(P + "Capsula", (560, -60, 0)); IB.metti(P + "Cassa", (520, -900, 0), s=0.6)
        for o in IB._obj.values():
            o.hide_render = True
        IB.photo(os.path.join(cart, "vol_" + f + ".png"), (0, 0, 330), 2900, yaw=32.0, pitch=16, size=(1500, 820), lens=36, sky=(0.35, 0.36, 0.4), samples=16)


if __name__ == "__main__":
    main()

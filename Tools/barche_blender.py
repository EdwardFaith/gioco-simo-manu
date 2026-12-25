# EYE IN THE SKY - (Claude di Simo) BARCHE E SOTTOMARINI (Terra/EyeVehicleBoat.cpp).
#   BAR_<F>_Scafo   la barca, 9 m: origine sul pelo dell'acqua al centro, prua verso +X, il ponte a z 30. F = R O V, e P = i pirati del mare
#   BAR_<F>_Mitra   la mitragliera di prua: origine sul perno, canne verso +X (bocca a x 190, z 40)
#   BAR_<F>_Motore  il motore di poppa destro: origine sull'attacco
#   BAR_<F>_Bombe   la rastrelliera delle bombe di profondita': origine sul ponte
#   SOT_<F>_Scafo   il sottomarino, 11 m: origine in basso al centro (la chiglia a z 20, la torretta a z 400)
#   SOT_<F>_Siluri  il tubo lanciasiluri destro: origine sull'attacco    SOT_<F>_Elica  gira sull'asse X    SOT_<F>_Pinna  la pinna destra
#   SIL_N_Siluro, SIL_N_Bomba   quello che lanciano
# Uso: blender -b --factory-startup --python Tools/barche_blender.py -- foto|fbx <cartella> [R O V P N]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import velivoli_blender as VB
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
NERO, SY = GB.NERO, (-1, 1)
RUGGINE = Mat((0.24, 0.1, 0.045), 0.78, 0.35, edge=(0.42, 0.24, 0.13), var=0.5, groove=0.6, crack=(0.05, 0.03, 0.02))
LEGNO = Mat((0.2, 0.12, 0.065), 0.8, 0.0, edge=(0.36, 0.25, 0.15), var=0.4)
STRACCIO = Mat((0.05, 0.045, 0.045), 0.95, 0.0, edge=(0.12, 0.1, 0.1), var=0.4)
GIALLO = Mat((0.72, 0.42, 0.03), 0.5, 0.2, edge=(0.3, 0.2, 0.1), var=0.3)
VETRO = Mat((0.05, 0.16, 0.2), 0.08, 0.3, glow=0.05, var=0.05)
CABINA = Mat((0.35, 0.85, 1.0), 0.15, 0.1, glow=0.3, var=0.05)
ST = dict(GB.ST)
ST["P"] = dict(main=RUGGINE, under=M["ferro"], joint=M["ferro"], trim=LEGNO, glow=M["fuoco"], bone=M["osso"])
veins, wing, lens_eye = GB.veins, VB.wing, VB.lens_eye


def A(p, f, c, size, R=None, taper=1.0, mat="main", bev=0.2):
    if f == "P":
        box(p, ST[f][mat] if isinstance(mat, str) else mat, c, size, R=R, taper=taper, bev=0.12)
    else:
        GB.A(p, f, c, size, R=R, taper=taper, mat=mat, bev=bev)


def liscia(xs, ys, x):
    """Una curva morbida per quei punti (come spline, ma y in funzione di x)."""
    q = spline([V(a, b, 0) for a, b in zip(xs, ys)], 200)
    return float(np.interp(x, q[:, 0], q[:, 1]))


def carena(p, mat, xs, largo, chiglia, bordo, ponte=30.0, n=34, spigolo=2.4, muro=13.0):
    """Uno scafo aperto: fuori la carena, dentro il ponte incassato. largo, chiglia, bordo: un valore per ogni xs."""
    X = np.linspace(xs[0], xs[-1], n); m = 9
    vs, sh = [], []
    for i, x in enumerate(X):
        b, k, g = (liscia(xs, q, x) for q in (largo, chiglia, bordo))
        b = max(b, 3.0); giro = []
        for j in range(2 * m + 1):                                              # dal bordo sinistro, sotto, al bordo destro
            t = j / (2 * m) * 2 - 1
            y = np.sign(t) * abs(t) ** 0.72 * b
            z = g - (g - k) * (1 - abs(t) ** spigolo) ** 0.8
            giro.append(V(x, y * (0.9 + 0.1 * (z - k) / max(g - k, 1)), z))
        w = max(b - muro, 1.0)
        h = ponte if 0 < i < n - 1 and b > 40 else g - 2
        h = min(h, g - 2)
        giro += [V(x, w, g), V(x, max(w - 3, 0.6), h), V(x, -max(w - 3, 0.6), h), V(x, -w, g)]
        vs += giro; sh += [1.0] * (2 * m + 1) + [1.0, 0.75, 0.75, 1.0]
    c = 2 * m + 5; F = []
    for i in range(n - 1):
        for j in range(c):
            j2 = (j + 1) % c
            F.append((i * c + j, i * c + j2, (i + 1) * c + j2, (i + 1) * c + j))
    for s in (0, n - 1):
        F.append(tuple(s * c + j for j in range(c)))
    p.add(np.array(vs), F, mat, sh)


def orlo(p, mat, xs, largo, bordo, r, su=2.0, n=26):
    """Il corrimano lungo il bordo."""
    for sy in SY:
        tube(p, mat, [V(x, sy * max(liscia(xs, largo, x) - 5, 0), liscia(xs, bordo, x) + su) for x in np.linspace(xs[0], xs[-1], n)], r, r, 8, n)


def volante(p, mat, c, r=17):
    band_ring(p, mat, c, r, 4, 4, R=rot(62, 0, 0), seg=28)
    for k in range(3):
        a = 2 * PI * k / 3
        tube(p, mat, [V(*c), V(*c) + rot(62, 0, 0) @ V(math.cos(a), math.sin(a), 0) * r], 1.8, 1.8, 6, 3)
    cyl(p, mat, V(*c), V(*c) + V(22, 0, -12), 4, 4, 10)


def posti(p, f, imb):
    """Il posto di guida (a sinistra), quello accanto e i due dietro."""
    s = ST[f]
    for x, y in ((-34, -44), (-34, 44), (-140, -44), (-140, 44)):
        box(p, s["under"], (x, y, 48), (44, 46, 34), bev=0.15)
        cuscino(p, imb, (x + 2, y, 69), (50, 50, 14), exp=4)
        cuscino(p, imb, (x - 28, y, 100), (13, 48, 58), R=rot(-10, 0, 0), exp=4)
    A(p, f, (48, 0, 62), (56, 170, 66), taper=0.86)                             # il cruscotto
    box(p, NERO, (22, 0, 88), (12, 140, 26), R=rot(-24, 0, 0), bev=0.2)
    for y in (-66, -20, 26, 62):
        ball(p, s["glow"], (15, y, 90), V(3, 7, 7), seg=12, ring=8)
    volante(p, s["trim"] if f != "P" else M["ferro"], (6, -44, 102))


XB = (-450, -380, -220, 0, 180, 320, 420, 480)


def Scafo(f):
    p = Pezzo(); s = ST[f]
    if f == "R":
        # SEGUACI: la motovedetta corazzata, l'occhio in prua
        largo, chig, bordo = (138, 146, 150, 150, 140, 104, 52, 6), (-46, -52, -58, -60, -56, -40, -8, 46), (84, 84, 84, 86, 94, 106, 118, 126)
        carena(p, M["rosso2"], XB, largo, chig, bordo, spigolo=3.4)
        orlo(p, M["ferro"], XB, largo, bordo, 7)
        for sy in SY:
            for k in range(5):
                x = -370 + k * 142
                A(p, f, (x, sy * (liscia(XB, largo, x) + 1), 46), (134, 18, 62), R=rot(0, -sy * (0 if k < 3 else (k - 2) * 9), 0), taper=0.9, bev=0.25)
            veins(p, f, [(-430, sy * 148, 20), (-250, sy * 158, 12), (-20, sy * 160, 18), (200, sy * 146, 30), (380, sy * 90, 62)], 6)
            for k in range(3):
                IB.spike(p, M["ferro"], V(-300 + k * 80, sy * 140, 84), V(-338 + k * 80, sy * 178, 128), 9)
            tube(p, M["ferro"], [V(80, sy * 118, 88), V(20, sy * 116, 172), V(-60, sy * 112, 178)], 6, 6, 8, 14)
        box(p, M["ferro"], (-20, 0, 178), (70, 232, 8), bev=0.3)
        box(p, VETRO, (92, 0, 112), (6, 190, 32), R=rot(-32, 0, 0), bev=0.2)
        lens_eye(p, (448, 0, 74), 36, (0.95, 0, 0.1))
        A(p, f, (300, 0, 98), (190, 150, 26), taper=0.45)
        cyl(p, M["ferro"], (-20, 0, 182), (-20, 0, 250), 5, 4, 10); lens_eye(p, (-14, 0, 258), 13)
        imb = STRACCIO
    elif f == "O":
        # FEDELI: la barca processionale, prua alta e anello del sole
        largo, chig, bordo = (92, 126, 146, 146, 128, 84, 36, 5), (-10, -40, -56, -58, -52, -30, 20, 96), (128, 98, 84, 84, 96, 122, 158, 196)
        carena(p, M["marmo"], XB, largo, chig, bordo, spigolo=2.2)
        orlo(p, M["oro"], XB, largo, bordo, 8)
        tube(p, M["oro"], [V(420, 0, 40), V(478, 0, 120), V(496, 0, 214), V(462, 0, 280), V(420, 0, 262)], 11, 5, 10, 24)
        ball(p, M["luce"], (424, 0, 252), 15, seg=18, ring=12)
        IB.eye(p, (450, 0, 118), 24, (0.96, 0, 0.1), iris="luce")
        tube(p, M["oro"], [V(-440, 0, 60), V(-492, 0, 140), V(-470, 0, 214)], 10, 4, 10, 18)
        band_ring(p, M["oro"], (-300, 0, 206), 92, 13, 7, R=rot(90, 0, 0), seg=60)
        band_ring(p, M["luce"], (-300, 0, 206), 74, 5, 4, R=rot(90, 0, 0), seg=60)
        for k in range(16):
            a = 2 * PI * k / 16
            IB.spike(p, M["oro"], V(-300, math.cos(a) * 98, 206 + math.sin(a) * 98), V(-300, math.cos(a) * 136, 206 + math.sin(a) * 136), 6)
        for sy in SY:
            tube(p, M["oro"], [V(-300, sy * 70, 34), V(-300, sy * 84, 130), V(-300, sy * 76, 158)], 7, 6, 8, 12)
            for k in range(7):
                x = -350 + k * 104
                band_ring(p, M["oro"], (x, sy * (liscia(XB, largo, x) - 2), 34), 19, 6, 4, R=rot(0, 0, 90), seg=26)
                ball(p, M["azzurro"] if k % 2 else M["luce"], (x, sy * (liscia(XB, largo, x) - 1), 34), V(11, 6, 11), seg=14, ring=8)
            tube(p, M["oro"], [V(x, sy * (liscia(XB, largo, x) + 1), 62 + max(0, x - 180) * 0.24) for x in range(-420, 420, 60)], 4, 4, 6, 26)
            wing(p, M["marmo"], M["oro"], (150, sy * 96, 88), (20, sy * 168, 158), 120, 40, 7)
        box(p, VETRO, (92, 0, 108), (5, 160, 28), R=rot(-30, 0, 0), bev=0.2)
        tube(p, M["oro"], [V(96, -84, 96), V(84, -84, 124), V(84, 84, 124), V(96, 84, 96)], 5, 5, 8, 20)
        imb = Mat((0.55, 0.42, 0.18), 0.8, 0.0, edge=(0.8, 0.65, 0.35), var=0.15)
    elif f == "V":
        # FNORD: il coleottero d'acqua, con le zampe a galleggiante
        largo, chig, bordo = (84, 130, 152, 150, 132, 104, 72, 26), (-20, -46, -60, -62, -56, -44, -24, 6), (76, 86, 88, 88, 92, 98, 98, 84)
        carena(p, GB.VERDE, XB, largo, chig, bordo, spigolo=2.7)
        orlo(p, M["chitina2"], XB, largo, bordo, 10)
        for sy in SY:
            for k in range(6):
                x = -380 + k * 124; b = liscia(XB, largo, x)
                A(p, f, (x, sy * (b - 1), 44), (132, 22, 74), R=rot(0, -sy * (0 if k < 4 else (k - 3) * 10), sy * 8), taper=0.8, bev=0.25)
                IB.spike(p, M["osso"], V(x, sy * (b - 4), 88), V(x - 46, sy * (b + 26), 128), 8)
            ball(p, M["uovo"], (404, sy * 60, 84), V(56, 42, 46), seg=24, ring=14)
            for i in range(6):
                for j in range(-3, 4):
                    az = 5 + i * 17 + (8 if j % 2 else 0); el = j * 20
                    d = V(math.cos(math.radians(el)) * math.cos(math.radians(az)), sy * math.cos(math.radians(el)) * math.sin(math.radians(az)), math.sin(math.radians(el)))
                    ball(p, M["vlux"], V(404, sy * 60, 84) + d * V(56, 42, 46), 5.5, seg=6, ring=5)
            tube(p, M["osso"], [V(440, sy * 26, 60), V(540, sy * 52, 40), V(576, sy * 12, 34)], 15, 3, 8, 12)
            for x in (180, -40, -260):                                          # le zampe
                tube(p, M["chitina"], [V(x, sy * 138, 70), V(x + 20, sy * 206, 112), V(x + 6, sy * 236, 10)], 13, 8, 10, 16, ridges=7)
                ball(p, NERO, (x + 20, sy * 206, 112), 16, seg=14, ring=8)
                ball(p, M["chitina2"], (x + 6, sy * 236, -2), V(66, 16, 13), seg=18, ring=10)
            tube(p, M["ferro"], [V(430, sy * 18, 110), V(480, sy * 44, 178), V(560, sy * 70, 206)], 4, 2, 6, 10)
        shell(p, VETRO, (60, 0, 78), (70, 116, 52), (-62, 62), (4, 44), thick=4, trim=M["chitina2"], trim_r=4)
        tube(p, M["chitina"], [V(-440, 0, 60), V(-540, 0, 90), V(-590, 0, 160)], 26, 7, 10, 14, ridges=7)
        ball(p, M["vlux"], (-592, 0, 166), 14, seg=14, ring=8)
        imb = M["chitina2"]
    else:
        # I PIRATI DEL MARE: lamiere, legno e gomme vecchie, il teschio in prua
        largo, chig, bordo = (128, 134, 134, 128, 112, 78, 40, 6), (-38, -44, -50, -52, -46, -28, 4, 60), (78, 76, 76, 80, 92, 112, 128, 138)
        carena(p, RUGGINE, XB, largo, chig, bordo, spigolo=3.0)
        orlo(p, LEGNO, XB, largo, bordo, 7)
        rng = np.random.RandomState(4)
        for sy in SY:
            for k in range(9):
                x = -410 + k * 88
                box(p, (M["ferro"], RUGGINE, GIALLO)[rng.randint(3)], (x, sy * (liscia(XB, largo, x) + 1), 40 + rng.uniform(-12, 14)), (rng.uniform(60, 96), 8, rng.uniform(36, 58)), R=rot(rng.uniform(-9, 9), -sy * (0 if k < 6 else (k - 5) * 10), 0), bev=0.2)
            for k in range(4):                                                  # i parabordi: gomme
                x = -360 + k * 150
                ring_tube(p, NERO, [V(x + math.cos(a) * 26, sy * (liscia(XB, largo, x) + 10), 34 + math.sin(a) * 26) for a in np.linspace(0, 2 * PI, 26, endpoint=False)], 9, 8)
                tube(p, STRACCIO, [V(x, sy * (liscia(XB, largo, x) + 4), 58), V(x, sy * (liscia(XB, largo, x) - 4), 84)], 3, 3, 6, 4)
            tube(p, M["ferro"], [V(-250, sy * 108, 78), V(-250, sy * 104, 190), V(-250, 0, 214)], 6, 6, 8, 18)
            tube(p, M["ferro"], [V(-250, sy * 104, 190), V(60, sy * 96, 150), V(110, sy * 90, 96)], 5, 5, 8, 16)
        for k in range(9):
            box(p, LEGNO, (-400 + k * 78, 0, 31), (70, 226 if k < 7 else 190, 6), bev=0.2)
        # il teschio con le ossa
        ball(p, M["osso"], (452, 0, 118), V(34, 30, 33), seg=24, ring=16)
        box(p, M["osso"], (470, 0, 88), (30, 34, 22), taper=0.8, bev=0.3)
        for sy in SY:
            ball(p, NERO, (478, sy * 12, 118), V(10, 9, 10), seg=14, ring=10)
            ball(p, M["rlux"], (482, sy * 12, 118), 4, seg=8, ring=6)
            tube(p, M["osso"], [V(424, sy * 66, 78), V(444, 0, 96 - 6 * sy)], 8, 8, 8, 6)
            IB.spike(p, M["ferro"], V(410, sy * 44, 110), V(520, sy * 74, 130), 9)
        for k in range(4):
            box(p, NERO, (485, -9 + k * 6, 84), (4, 2, 14), bev=0.2)
        # la bandiera nera, strappata
        cyl(p, M["ferro"], (-250, 0, 210), (-250, 0, 420), 5, 4, 10)

        def telo(u, w):
            return V(-256 - u * 150, 14 * math.sin(u * 6 + w * 2) * u, 412 - w * 96 * (1 - 0.18 * u) - u * 18 + 5 * math.sin(u * 19) * w), V(0, 1, 0)
        grid_plate(p, STRACCIO, telo, 20, 12, 1.6)
        ball(p, M["osso"], (-322, 6, 352), V(16, 5, 16), seg=14, ring=10); box(p, M["osso"], (-322, 6, 332), (18, 8, 12), bev=0.3)
        imb = STRACCIO
    posti(p, f, imb)
    cyl(p, s["joint"], (250, 0, 60), (250, 0, 122), 26, 20, 20)                 # la colonna della mitragliera
    for sy in SY:
        ball(p, s["glow"], (392, sy * liscia(XB, largo, 392) * 0.98, 92 if f != "O" else 126), V(9, 6, 6), seg=12, ring=8)
        box(p, s["under"], (-438, sy * 70, 70), (40, 66, 40), bev=0.15)         # dove si attaccano i motori
    return p


def Mitra(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    cyl(p, metal, (0, 0, -12), (0, 0, 16), 24, 20, 20)
    box(p, s["main"], (0, 0, 38), (86, 40, 34), bev=0.2)
    for sy in SY:
        box(p, metal, (0, sy * 27, 26), (30, 10, 40), bev=0.2)
        cyl(p, metal, (40, sy * 13, 40), (186, sy * 13, 40), 6.5, 5.5, 14)
        cyl(p, NERO, (92, sy * 13, 40), (150, sy * 13, 40), 9, 9, 14)
        cyl(p, metal, (172, sy * 13, 40), (194, sy * 13, 40), 9, 8, 14)
        A(p, f, (38, sy * 46, 44), (12, 62, 74), R=rot(0, sy * 16, 0))          # lo scudo
        tube(p, metal, [V(-40, sy * 12, 38), V(-78, sy * 18, 34), V(-84, sy * 18, 54)], 4, 4, 8, 8)
        box(p, s["under"], (-4, sy * 40, 34), (44, 22, 32), bev=0.2)
    ball(p, s["glow"], (48, 0, 58), V(5, 8, 8), seg=12, ring=8)
    if f == "R":
        lens_eye(p, (40, 0, 74), 13)
    elif f == "O":
        band_ring(p, M["oro"], (42, 0, 44), 34, 6, 4, R=rot(90, 0, 0), seg=36)
    elif f == "V":
        for sy in SY:
            tube(p, M["osso"], [V(40, sy * 26, 20), V(120, sy * 40, 14), V(160, sy * 20, 20)], 9, 2, 8, 10)
    else:
        tube(p, STRACCIO, [V(-10, -44, 52), V(-30, -70, 30), V(-24, -84, 2)], 5, 4, 6, 10)
    return p


def Motore(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    box(p, metal, (-4, 0, 0), (44, 34, 40), bev=0.2)
    if f == "V":
        ball(p, M["chitina"], (-52, 0, 26), V(58, 38, 46), seg=22, ring=14)
        for k in range(4):
            ring_tube(p, M["chitina2"], [V(-84 + k * 22, math.cos(a) * 37, 26 + math.sin(a) * 45) for a in np.linspace(0, 2 * PI, 26, endpoint=False)], 5, 6)
        ball(p, M["uovo"], (-60, 0, 66), V(24, 16, 12), seg=14, ring=10)
    elif f == "O":
        ball(p, M["marmo"], (-50, 0, 28), V(54, 36, 46), seg=26, ring=16)
        band_ring(p, M["oro"], (-50, 0, 28), 47, 10, 5, R=rot(0, 0, 90), seg=36)
        IB.spike(p, M["oro"], V(-50, 0, 70), V(-58, 0, 112), 7)
    else:
        A(p, f, (-50, 0, 30), (104, 66, 74), taper=0.86)
        for k in range(4):
            box(p, NERO, (-82 + k * 20, 0, 68), (9, 50, 8), bev=0.3)
        if f == "P":
            tube(p, M["ferro"], [V(-30, 30, 50), V(-44, 48, 92), V(-90, 52, 108)], 8, 8, 10, 12)
    box(p, metal, (-54, 0, -34), (34, 20, 90), taper=0.9, bev=0.2)
    ball(p, metal, (-60, 0, -78), V(38, 13, 14), seg=16, ring=10)
    for k in range(4):                                                          # l'elica
        a = 2 * PI * k / 4
        box(p, metal, V(-98, math.cos(a) * 18, -78 + math.sin(a) * 18), (5, 30, 14), R=rot(24, 0, 0) @ rot(0, 0, -math.degrees(a)), bev=0.3)
    ball(p, s["glow"], (-104, 0, 30), V(4, 16, 9), seg=12, ring=8)
    return p


def bomba(p, mat, trim, glow, c, asse=(0, 1, 0)):
    c, d = V(*c), unit(asse)
    cyl(p, mat, c - d * 30, c + d * 30, 20, 20, 20, 0.15)
    for k in (-1, 1):
        cyl(p, trim, c + d * k * 18 - d * 3, c + d * k * 18 + d * 3, 22, 22, 20, 0.1)
        ball(p, glow, c + d * k * 31, 6, seg=10, ring=6)


def Bombe(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    for sy in SY:
        box(p, metal, (0, sy * 40, 20), (120, 8, 10), R=rot(-14, 0, 0), bev=0.2)
        for x in (-50, 50):
            box(p, metal, (x, sy * 40, 6 + (12 if x < 0 else -4)), (9, 9, 30), bev=0.2)
    mat = M["uovo"] if f == "V" else (GIALLO if f == "P" else s["main"])
    for k, (x, z) in enumerate(((-42, 56), (2, 45), (46, 34), (-20, 84), (24, 73))):
        bomba(p, mat, metal, s["glow"], (x, 0, z))
    return p


# ================================================================ I SOTTOMARINI
def SScafo(f):
    p = Pezzo(); s = ST[f]
    xs = [-560, -480, -330, -120, 120, 300, 420, 500]
    zc = 150
    if f == "R":
        loft(p, M["rosso2"], [V(x, 0, zc) for x in xs], [(20, 22), (66, 70), (112, 118), (130, 134), (130, 134), (118, 122), (94, 98), (62, 66)], ref=(0, 0, 1), seg=26, exp=2.9)
        lens_eye(p, (500, 0, zc), 62)
        for k in range(5):
            x = -390 + k * 172
            for sy in SY:
                A(p, f, (x, sy * 72, zc + 100 - (18 if k in (0, 4) else 0)), (164, 110, 24), R=rot((k == 0) * 7 - (k == 4) * 7, 0, sy * 34), taper=0.88, bev=0.22)
                A(p, f, (x, sy * (126 - (16 if k in (0, 4) else 0)), zc), (160, 22, 92), R=rot(0, sy * ((k == 0) * 8 - (k == 4) * 8), 0), taper=0.9, bev=0.22)
        for sy in SY:
            veins(p, f, [(440, sy * 90, zc + 34), (200, sy * 138, zc + 54), (-100, sy * 140, zc + 54), (-400, sy * 96, zc + 44)], 6)
            for k in range(4):
                ball(p, M["rlux"], (250 - k * 120, sy * 137, zc + 20), V(17, 6, 17), seg=16, ring=10)
                band_ring(p, M["ferro"], (250 - k * 120, sy * 136, zc + 20), 19, 7, 5, R=rot(0, 0, 90), seg=24)
        A(p, f, (0, 0, 316), (210, 86, 110), taper=0.72, bev=0.2)
        lens_eye(p, (92, 0, 328), 21); box(p, M["ferro"], (-6, 0, 374), (150, 66, 10), bev=0.3)
        for y, h in ((-14, 452), (14, 480)):
            cyl(p, M["ferro"], (-30, y, 374), (-30, y, h), 5, 4, 10)
        lens_eye(p, (-24, 14, 486), 9)
        for k in range(4):
            IB.spike(p, M["ferro"], V(-160 - k * 80, 0, 268), V(-206 - k * 80, 0, 330), 11)
        wing(p, M["rosso"], M["ferro"], (-440, 0, 200), (-540, 0, 336), 130, 60, 12)
        wing(p, M["rosso"], M["ferro"], (-450, 0, 100), (-540, 0, 10), 110, 60, 11)
    elif f == "O":
        loft(p, M["marmo"], [V(x, 0, zc) for x in xs], [(16, 18), (58, 62), (106, 110), (128, 130), (126, 128), (110, 112), (92, 94), (72, 74)], ref=(0, 0, 1), seg=34, exp=2.05)
        ball(p, CABINA, (490, 0, zc), V(78, 82, 82), seg=34, ring=20)          # la grande cupola di vetro
        band_ring(p, M["oro"], (486, 0, zc), 84, 24, 9, R=rot(90, 0, 0), seg=60)
        for k in range(4):
            a = PI * k / 4
            ring = [V(490 + math.cos(t) * 80, math.sin(t) * 84 * math.cos(a), zc + math.sin(t) * 84 * math.sin(a)) for t in np.linspace(-PI / 2, PI / 2, 18)]
            tube(p, M["oro"], ring, 4, 4, 6, 24)
        for x, r in ((330, 112), (120, 132), (-120, 133), (-330, 112), (-470, 70)):
            band_ring(p, M["oro"], (x, 0, zc), r, 15, 6, R=rot(90, 0, 0), seg=60)
        for sy in SY:
            for k in range(4):
                x = 225 - k * 118
                ball(p, CABINA, (x, sy * 125, zc + 18), V(24, 8, 24), seg=20, ring=12)
                band_ring(p, M["oro"], (x, sy * 126, zc + 18), 27, 9, 6, R=rot(0, 0, 90), seg=32)
            tube(p, M["oro"], [V(300, sy * 104, zc + 66), V(100, sy * 116, zc + 74), V(-120, sy * 116, zc + 74), V(-400, sy * 74, zc + 60)], 5, 5, 8, 24)
        ball(p, M["marmo"], (0, 0, 286), V(110, 62, 70), seg=28, ring=16)
        ball(p, M["oro"], (0, 0, 346), V(52, 40, 34), seg=26, ring=14)
        IB.spike(p, M["oro"], V(0, 0, 372), V(0, 0, 470), 8)
        band_ring(p, M["luce"], (0, 0, 414), 46, 6, 5, R=rot(14, 0, 0), seg=44)
        IB.eye(p, (100, 0, 292), 20, (1, 0, 0), iris="luce")
        for sz in SY:
            wing(p, M["marmo"], M["oro"], (-430, 0, zc + sz * 50), (-570, 0, zc + sz * 170), 130, 40, 10)
    else:
        loft(p, GB.VERDE, [V(x, 0, zc) for x in xs], [(18, 20), (62, 78), (100, 126), (116, 144), (116, 142), (102, 128), (82, 108), (54, 78)], ref=(0, 0, 1), seg=24, exp=2.4)
        for k in range(8):                                                      # gli anelli del guscio, come un trilobite
            x = -450 + k * 116; r = liscia(xs, (18, 62, 100, 116, 116, 102, 82, 54), x)
            shell(p, M["chitina"], (x, 0, zc), (92, r * 1.34 + 6, r + 16), (-180, 180) if False else (0, 360), (6, 88), thick=9, trim=M["chitina2"], trim_r=4, nu=34, nv=7)
            IB.spike(p, M["osso"], V(x, 0, zc + r + 14), V(x - 62, 0, zc + r + 74), 11)
        for sy in SY:
            ball(p, M["uovo"], (470, sy * 58, zc + 34), V(56, 44, 48), seg=24, ring=14)
            for i in range(6):
                for j in range(-3, 4):
                    az = -6 + i * 18 + (9 if j % 2 else 0); el = j * 20
                    d = V(math.cos(math.radians(el)) * math.cos(math.radians(az)), sy * math.cos(math.radians(el)) * math.sin(math.radians(az)), math.sin(math.radians(el)))
                    ball(p, M["vlux"], V(470, sy * 58, zc + 34) + d * V(56, 44, 48), 6, seg=6, ring=5)
            for x in (260, 80, -100, -280):                                     # le zampe remo
                tube(p, M["chitina"], [V(x, sy * 124, 100), V(x - 14, sy * 196, 74), V(x - 74, sy * 232, 34)], 15, 5, 10, 14, ridges=6)
                ball(p, NERO, (x - 14, sy * 196, 74), 14, seg=12, ring=8)
            for k in range(5):
                ball(p, M["uovo"], (200 - k * 96, sy * 138, zc - 6), V(17, 10, 17), seg=14, ring=10)
            tube(p, M["osso"], [V(480, sy * 44, 92), V(580, sy * 70, 72), V(626, sy * 18, 74)], 19, 4, 8, 14)
            tube(p, M["ferro"], [V(500, sy * 22, 214), V(560, sy * 60, 292), V(660, sy * 96, 318)], 5, 2, 6, 12)
        ball(p, M["chitina"], (0, 0, 300), V(104, 54, 78), seg=22, ring=14)
        ball(p, M["uovo"], (66, 0, 320), V(44, 34, 36), seg=18, ring=12)
        tube(p, M["chitina"], [V(-40, 0, 360), V(-50, 0, 430), V(0, 0, 468)], 12, 6, 8, 12, ridges=6); ball(p, M["vlux"], (6, 0, 470), 12, seg=12, ring=8)
        wing(p, M["chitina"], M["osso"], (-440, 0, 220), (-570, 0, 330), 120, 40, 9)
    # il portello sulla torretta e le luci di prua
    cyl(p, s["trim"], (-46, 0, 368 if f != "V" else 352), (-46, 0, 384 if f != "V" else 372), 27, 25, 22)
    for sy in SY:
        cyl(p, s["trim"], (380, sy * 84, 72), (420, sy * 84, 68), 20, 24, 20); ball(p, CABINA, (420, sy * 84, 68), V(8, 20, 20), seg=18, ring=10)
    return p


def Siluri(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    box(p, metal, (0, -4, 0), (120, 34, 30), bev=0.25)
    cyl(p, s["main"], (-150, 30, 0), (130, 30, 0), 34, 34, 26, 0.12)
    for x in (-146, -20, 118):
        band_ring(p, metal, (x, 30, 0), 34, 14, 5, R=rot(90, 0, 0), seg=30)
    cyl(p, NERO, (128, 30, 0), (134, 30, 0), 28, 28, 22)
    ball(p, M["osso"] if f == "V" else s["glow"], (130, 30, 0), V(24, 19, 19), seg=18, ring=12)
    cyl(p, metal, (-148, 30, 0), (-176, 30, 0), 26, 16, 20)
    return p


def Elica(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else (M["osso"] if f == "V" else M["ferro"])
    cyl(p, s["trim"], (30, 0, 0), (-16, 0, 0), 22, 20, 20); ball(p, s["glow"], (-20, 0, 0), V(16, 14, 14), seg=14, ring=10)
    n = 5
    for k in range(n):
        R = rot(0, 0, 360.0 * k / n)
        loft(p, metal, [R @ V(6, 12, 0), R @ V(2, 40, 6), R @ V(-6, 70, 12), R @ V(-16, 92, 16)], [(6, 13), (4, 23), (3.4, 25), (2, 10)], ref=R @ V(1, 0, 0.55), seg=12)
    return p


def Pinna(f):
    p = Pezzo(); s = ST[f]
    edge = M["oro"] if f == "O" else (M["osso"] if f == "V" else M["ferro"])
    wing(p, s["main"], edge, (0, -10, 0), (-70, 150, -6 if f != "V" else 30), 130, 58, 11)
    ball(p, s["joint"], (0, 0, 0), 20, seg=16, ring=10)
    if f != "O":
        for k in range(3):
            IB.spike(p, edge, V(-60 - k * 14, 50 + k * 34, 0), V(-116 - k * 16, 62 + k * 38, 0), 6)
    return p


def Siluro(_=None):
    p = Pezzo()
    cyl(p, M["ferro"], (-90, 0, 0), (70, 0, 0), 15, 15, 20, 0.1); ball(p, GIALLO, (70, 0, 0), V(26, 15, 15), seg=20, ring=12)
    cyl(p, NERO, (-90, 0, 0), (-118, 0, 0), 15, 7, 18)
    for k in range(4):
        box(p, GIALLO, V(-104, 0, 0) + rot(0, 0, 90 * k + 45) @ V(0, 17, 0), (28, 24, 3), R=rot(0, 0, 90 * k + 45), bev=0.2)
    band_ring(p, M["fuoco"], (30, 0, 0), 15, 6, 2, R=rot(90, 0, 0), seg=24); ball(p, M["fuoco"], (-122, 0, 0), V(12, 6, 6), seg=10, ring=8)
    return p


def Bomba(_=None):
    p = Pezzo(); bomba(p, M["ferro"], GIALLO, M["fuoco"], (0, 0, 0)); return p


CAT = {}
for _f in "ROVP":
    for _n, _t in (("Scafo", 20000), ("Mitra", 3500), ("Motore", 3000), ("Bombe", 3000)):
        CAT["BAR_%s_%s" % (_f, _n)] = ((lambda n, f: (lambda: globals()[n](f)))(_n, _f), _t)
for _f in "ROV":
    for _n, _g, _t in (("Scafo", SScafo, 18000), ("Siluri", Siluri, 2200), ("Elica", Elica, 2000), ("Pinna", Pinna, 1200)):
        CAT["SOT_%s_%s" % (_f, _n)] = ((lambda g, f: (lambda: g(f)))(_g, _f), _t)
CAT["SIL_N_Siluro"] = (Siluro, 1500); CAT["SIL_N_Bomba"] = (Bomba, 900)
IB.CAT = CAT

# le stesse posizioni sono in Terra/EyeVehicleBoat.cpp
MITRA, BOMBE = (250, 0, 122), (-330, 0, 32)


def barca(f, y=0.0):
    m = IB.metti
    m("BAR_%s_Scafo" % f, (0, y, 0)); m("BAR_%s_Mitra" % f, (MITRA[0], y, MITRA[2])); m("BAR_%s_Bombe" % f, (BOMBE[0], y, BOMBE[2]))
    for sy in SY: m("BAR_%s_Motore" % f, (-462, y + sy * 70, 66), mir=(sy < 0))


def sotto(f, y=0.0):
    m = IB.metti
    m("SOT_%s_Scafo" % f, (0, y, 0)); m("SOT_%s_Elica" % f, (-586, y, 150))
    for sy in SY: m("SOT_%s_Siluri" % f, (60, y + sy * 142, 70), mir=(sy < 0)); m("SOT_%s_Pinna" % f, (-400, y + sy * 84, 150), mir=(sy < 0))


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V", "P", "N"]
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT if k[4] in sc], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for f in sc:
        for cosa, fn, dist, z in (("barca", barca, 1350, 110), ("sotto", sotto, 1500, 180)):
            if f == "N" or (cosa == "sotto" and f == "P"): continue
            for o in list(bpy.data.objects):
                if o.name.split(".")[0].endswith("_c"): bpy.data.objects.remove(o)
            fn(f)
            if cosa == "sotto": IB.metti("SIL_N_Siluro", (420, 330, 70)); IB.metti("SIL_N_Bomba", (200, 330, 70))
            for o in IB._obj.values(): o.hide_render = True
            IB.photo(os.path.join(cart, cosa + "_" + f + ".png"), (0, 0, z), dist, yaw=36.0, pitch=20, size=(1000, 620), lens=42, sky=(0.35, 0.36, 0.4), samples=16)


if __name__ == "__main__":
    main()

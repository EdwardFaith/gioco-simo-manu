# EYE IN THE SKY - (Claude di Simo) I MOSTRI GIGANTI DEI PIANETI (Terra/EyeBeast.cpp), a cubetti come i colossi:
#   M1 = il VERME DELLE SABBIE (Ruggine): la testa con quattro petali di denti e la gola accesa, gli anelli corazzati, la coda.
#   M4 = lo YETI (Gelo): pelo bianco, corna, pugni di ghiaccio, il cuore di ghiaccio nel petto.
#   M6 = la SALAMANDRA (Brace): crosta nera spaccata dalla lava, branchie di fuoco, la sacca della gola e la bocca di lava sulla schiena.
# Stessi file di Tools/colossi_blender.py (COL1). Misure in cm VERI (K = 1). +X avanti, +Y destra (il gioco specchia le sinistre).
# I segni d'occhio (1) sono i PUNTI DEBOLI. Uso: blender -b --factory-startup --python Tools/mostri_blender.py -- foto|col <cartella> [M1 M4 M6]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colossi_blender as C
import incrociatori_blender as IB
import cubetti_blender as CU
from modelli_lib import *
import bpy
import numpy as np
from mathutils import Matrix

C.K = 1.0
C.GR.update({"M1": 50.0, "M4": 34.0, "M6": 34.0})
C.DENTRO.update({"M1": ((0.42, 0.07, 0.05), 0.04), "M4": ((0.4, 0.05, 0.06), 0.03), "M6": ((1.0, 0.24, 0.03), 0.5)})
spike = IB.spike

PELLE = Mat((0.44, 0.2, 0.1), 0.75, 0.0, var=0.25)
PIASTRA = Mat((0.2, 0.075, 0.04), 0.5, 0.1, edge=(0.6, 0.32, 0.16), var=0.25)
DENTE = Mat((0.8, 0.72, 0.56), 0.5, 0.0, var=0.15)
CARNE = Mat((0.5, 0.06, 0.05), 0.4, 0.0, var=0.2)
GOLA = Mat((1.0, 0.42, 0.06), 0.3, 0.0, glow=0.9)
PELO = Mat((0.8, 0.86, 0.92), 0.9, 0.0, var=0.1)
PELO2 = Mat((0.5, 0.6, 0.72), 0.9, 0.0, var=0.15)
CUOIO = Mat((0.13, 0.17, 0.24), 0.7, 0.0, var=0.2)
CORNO = Mat((0.1, 0.09, 0.1), 0.5, 0.0, var=0.2)
GHIACCIO = Mat((0.3, 0.68, 0.95), 0.15, 0.0, glow=0.22, var=0.15)
CUOREG = Mat((0.25, 0.8, 1.0), 0.2, 0.0, glow=0.95)
CROSTA = Mat((0.05, 0.035, 0.035), 0.75, 0.0, edge=(0.2, 0.1, 0.07), var=0.3)
CROSTA2 = Mat((0.13, 0.05, 0.035), 0.7, 0.0, var=0.3)
LAVA = Mat((1.0, 0.24, 0.03), 0.3, 0.0, glow=0.85)
BRACE = Mat((1.0, 0.5, 0.1), 0.3, 0.0, glow=1.0)


# ------------------------------------------------------------------ il verme (raggio 5 m, anelli da 6 m)
def W_Testa():
    p = Pezzo()
    loft(p, PELLE, [V(-60, 0, 0), V(150, 0, 0), V(360, 0, 0), V(470, 0, 0)], [(470, 470), (520, 520), (490, 490), (400, 400)], ref=(0, 0, 1), seg=36)
    ball(p, CARNE, (450, 0, 0), V(90, 390, 390), seg=30, ring=18)
    ball(p, GOLA, (500, 0, 0), V(80, 250, 250), seg=28, ring=16)
    for k in range(4):   # la corazza dietro i petali
        shell(p, PIASTRA, (160, 0, 0), (330, 560, 560), (-86, 86), (4, 86), thick=60, nu=22, nv=10, R=rot(0, 0, 45 + 90 * k) @ rot(0, 0, 0))
    for r, n, l in ((370, 18, 230), (290, 12, 170)):   # due corone di denti attorno alla gola
        for k in range(n):
            a = 2 * PI * k / n
            d = V(0, math.cos(a), math.sin(a))
            spike(p, DENTE, V(440, 0, 0) + d * r, V(440 + l, 0, 0) + d * (r - 110), 42)
    return p


def W_Petalo():
    """Un quarto di bocca: la cerniera e' lo 0, chiuso arriva al centro (Z -430)."""
    p = Pezzo()
    loft(p, PIASTRA, spline([V(-40, 0, 0), V(200, 0, 30), V(440, 0, -70), V(620, 0, -250), V(700, 0, -400)], 14), np.stack([np.linspace(75, 35, 14), np.interp(np.linspace(0, 1, 14), (0, 0.3, 0.7, 1), (300, 350, 230, 40))], 1), ref=(0, 0, 1), seg=20, exp=2.6)
    loft(p, CARNE, spline([V(0, 0, -50), V(200, 0, -20), V(420, 0, -120), V(580, 0, -290)], 12), np.stack([np.full(12, 45.0), np.interp(np.linspace(0, 1, 12), (0, 0.3, 0.7, 1), (250, 290, 180, 40))], 1), ref=(0, 0, 1), seg=18)
    for x, z, w, n in ((110, -70, 200, 4), (270, -90, 230, 5), (430, -170, 140, 3), (560, -290, 60, 2)):
        for k in range(n):
            y = w * (2 * k / (n - 1) - 1)
            spike(p, DENTE, V(x, y, z), V(x + 40, y * 0.8, z - 170), 36)
    for k in range(3):   # la cresta fuori
        spike(p, DENTE, V(60 + k * 170, 0, 90 - k * 25), V(20 + k * 170, 0, 230 - k * 45), 50)
    return p


def W_Anello():
    """Un anello lungo 6 m; il perno al centro."""
    p = Pezzo()
    loft(p, PELLE, [V(-360, 0, 0), V(-300, 0, 0), V(-100, 0, 0), V(200, 0, 0), V(330, 0, 0)], [(330, 330), (430, 430), (480, 480), (480, 480), (380, 380)], ref=(0, 0, 1), seg=36)
    for k in range(6):   # sei piastre
        R = rot(0, 0, 60 * k)
        loft(p, PIASTRA, [R @ V(270, 0, 440), R @ V(60, 0, 500), R @ V(-220, 0, 535), R @ V(-330, 0, 505)], [(40, 130), (62, 215), (62, 225), (30, 150)], ref=R @ V(0, 0, 1), seg=14, exp=3.0)
        spike(p, DENTE, R @ V(-150, 0, 560), R @ V(-330, 0, 720), 62)
    return p


def W_Coda():
    p = Pezzo()
    loft(p, PELLE, [V(330, 0, 0), V(200, 0, 0), V(-200, 0, 0), V(-650, 0, 0), V(-1050, 0, 0)], [(370, 370), (450, 450), (360, 360), (190, 190), (30, 30)], ref=(0, 0, 1), seg=30)
    for i, (x, r) in enumerate(((60, 440), (-260, 350), (-560, 240))):
        for k in range(5):
            R = rot(0, 0, 72 * k + 36 * i)
            loft(p, PIASTRA, [R @ V(x + 170, 0, r * 0.95), R @ V(x, 0, r + 30), R @ V(x - 190, 0, r * 0.95)], [(35, r * 0.3), (55, r * 0.5), (30, r * 0.3)], ref=R @ V(0, 0, 1), seg=12, exp=3.0)
            spike(p, DENTE, R @ V(x - 60, 0, r + 40), R @ V(x - 220, 0, r + 150), 44)
    return p


# ------------------------------------------------------------------ lo yeti (18 m)
def ciuffi(p, c, r, n, L, w, giu=0.9, seme=1, mats=(PELO, PELO, PELO2), dove=None):
    """Il pelo: ciocche che partono da un ellissoide e pendono."""
    rng = np.random.RandomState(seme)
    c = V(*c); r = V(*np.broadcast_to(r, 3))
    for i in range(n):
        z = 1 - 2 * (i + 0.5) / n; a = i * 2.39996
        d = V(math.sqrt(1 - z * z) * math.cos(a), math.sqrt(1 - z * z) * math.sin(a), z)
        if dove is not None and not dove(d): continue
        q = c + d * r * 0.93
        t = unit(d * 0.75 + V(0, 0, -giu) + rng.uniform(-0.2, 0.2, 3))
        spike(p, mats[i % len(mats)], q, q + t * L * rng.uniform(0.7, 1.2), w)


def Y_Bacino():
    p = Pezzo()
    ball(p, PELO, (0, 0, 0), V(270, 330, 230), seg=26, ring=16)
    ciuffi(p, (0, 0, 0), (270, 330, 220), 90, 210, 62, seme=2)
    return p


def Y_Busto():
    """Il perno e' la vita; gobbo, il petto in avanti."""
    p = Pezzo()
    loft(p, PELO, spline([V(0, 0, -60), V(20, 0, 160), V(70, 0, 400), V(60, 0, 620), V(120, 0, 760)], 16), np.stack([np.interp(np.linspace(0, 1, 16), (0, 0.5, 0.8, 1), (260, 380, 330, 150)), np.interp(np.linspace(0, 1, 16), (0, 0.5, 0.8, 1), (320, 500, 470, 200))], 1), ref=(1, 0, 0), seg=30)
    ciuffi(p, (60, 0, 400), (380, 490, 390), 230, 250, 70, seme=3, dove=lambda d: not (d[0] > 0.55 and abs(d[1]) < 0.62 and abs(d[2]) < 0.6))
    for sy in (-1, 1):   # i pettorali di cuoio, scoperti
        ball(p, CUOIO, (330, sy * 165, 470), V(150, 180, 140), seg=20, ring=12)
        for k in range(2):
            ball(p, CUOIO, (330 - k * 25, sy * 95, 285 - k * 110), V(95, 95, 62), seg=16, ring=10)
        for k in range(4):   # le schegge di ghiaccio sulle spalle e sulla schiena
            b = V(-60 - k * 70, sy * (330 - k * 60), 690 - k * 60)
            spike(p, GHIACCIO, b, b + V(-90, sy * 130, 330 - k * 35), 78)
    ball(p, GHIACCIO, (440, 0, 420), V(110, 135, 165), seg=8, ring=6)
    ball(p, CUOREG, (490, 0, 420), V(100, 100, 130), seg=8, ring=6)
    for k in range(6):
        a = 2 * PI * k / 6
        d = V(0.35, math.cos(a), math.sin(a))
        spike(p, GHIACCIO, V(430, 0, 420) + d * 110, V(450, 0, 420) + d * 270, 45)
    return p


def Y_Testa():
    p = Pezzo()
    ball(p, PELO, (60, 0, 110), V(220, 215, 230), seg=26, ring=16)
    ciuffi(p, (40, 0, 110), (220, 220, 230), 80, 170, 48, seme=4, dove=lambda d: d[0] < 0.35)
    ball(p, CUOIO, (170, 0, 95), V(150, 165, 175), seg=22, ring=14)       # il muso
    box(p, CUOIO, (235, 0, 190), (120, 300, 66), R=rot(-14, 0, 0), bev=0.35)  # le sopracciglia
    for sy in (-1, 1):
        ball(p, CUOREG, (292, sy * 84, 140), V(40, 50, 34), seg=12, ring=8)
        spike(p, CUOIO, V(300, sy * 30, 95), V(340, sy * 40, 60), 30)
        # le corna da ariete
        tube(p, CORNO, [V(20, sy * 170, 230), V(-90, sy * 330, 320), V(-60, sy * 430, 180), V(90, sy * 430, 90), V(230, sy * 370, 130)], 82, 22, 14, 20, ridges=9, depth=0.25)
        spike(p, DENTE, V(285, sy * 88, 10), V(330, sy * 96, -110), 32)       # le zanne
    box(p, CARNE, (240, 0, -25), (150, 220, 90), bev=0.3)
    box(p, CUOIO, (200, 0, -110), (240, 250, 80), R=rot(-10, 0, 0), bev=0.35)
    for k in range(5): spike(p, DENTE, V(308, -88 + k * 44, -85), V(316, -88 + k * 44, -5), 20)
    ciuffi(p, (170, 0, -120), (130, 140, 60), 36, 220, 45, seme=5, dove=lambda d: d[2] < 0.2)
    return p


def Y_Braccio():
    p = Pezzo()
    loft(p, PELO, [V(0, 0, 120), V(0, 0, 0), V(0, 0, -200), V(0, 0, -440)], [(130, 130), (215, 200), (200, 185), (140, 140)], ref=(1, 0, 0), seg=22)
    ciuffi(p, (0, 0, -150), (195, 185, 300), 95, 220, 60, seme=6)
    for k in range(3): spike(p, GHIACCIO, V(-30 + k * 40, 150, 40 - k * 60), V(-60 + k * 50, 330, 210 - k * 70), 55)
    return p


def Y_Avambraccio():
    """Dal gomito al pugno (Z -560)."""
    p = Pezzo()
    loft(p, PELO, [V(0, 0, 60), V(0, 0, -120), V(0, 0, -300), V(0, 0, -400)], [(130, 130), (190, 180), (190, 180), (140, 140)], ref=(1, 0, 0), seg=22)
    ciuffi(p, (0, 0, -170), (185, 175, 220), 80, 230, 58, seme=7)
    box(p, CUOIO, (20, 0, -500), (270, 240, 230), bev=0.3)
    for k in range(4):
        box(p, CUOIO, (140, -90 + k * 60, -560), (120, 54, 130), bev=0.3)
        spike(p, GHIACCIO, V(150, -90 + k * 60, -530), V(290, -100 + k * 66, -600), 38)   # le nocche di ghiaccio
    for k in range(3): spike(p, GHIACCIO, V(-60 + k * 60, 130, -330), V(-90 + k * 70, 300, -250), 50)
    return p


def Y_Coscia():
    p = Pezzo()
    loft(p, PELO, [V(0, 0, 110), V(0, 0, -60), V(0, 0, -260), V(0, 0, -400)], [(150, 140), (215, 195), (180, 165), (130, 130)], ref=(1, 0, 0), seg=22)
    ciuffi(p, (0, 0, -140), (205, 185, 230), 80, 210, 58, seme=8)
    return p


def Y_Stinco():
    """Dal ginocchio alla suola (Z -400)."""
    p = Pezzo()
    loft(p, PELO, [V(0, 0, 60), V(0, 0, -100), V(0, 0, -240), V(0, 0, -330)], [(125, 125), (165, 155), (150, 145), (130, 130)], ref=(1, 0, 0), seg=20)
    ciuffi(p, (0, 0, -120), (160, 150, 170), 60, 190, 52, seme=9)
    box(p, CUOIO, (90, 0, -345), (400, 250, 110), bev=0.3, taper=0.95)
    for k in range(4): spike(p, CORNO, V(270, -90 + k * 60, -360), V(380, -100 + k * 66, -385), 34)
    return p


# ------------------------------------------------------------------ la salamandra (45 m con la coda)
def crepe(p, c, r, n, seme, m=LAVA, w=20):
    """Le crepe di lava sulla crosta."""
    rng = np.random.RandomState(seme); c = V(*c); r = V(*r) * 1.0
    for i in range(n):
        a, e = rng.uniform(0, 2 * PI), rng.uniform(-0.2, 1.3)
        pts = []
        for k in range(5):
            pts.append(c + r * V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)))
            a += rng.uniform(-0.28, 0.28); e += rng.uniform(-0.24, 0.24)
        tube(p, m, pts, w, w * 0.6, 6, 14)


def scaglie(p, c, r, n, seme, dove=lambda d: d[2] > -0.1, s=85):
    rng = np.random.RandomState(seme); c = V(*c); r = V(*r)
    for i in range(n):
        z = 1 - 2 * (i + 0.5) / n; a = i * 2.39996
        d = V(math.sqrt(1 - z * z) * math.cos(a), math.sqrt(1 - z * z) * math.sin(a), z)
        if not dove(d): continue
        q = c + d * r
        ball(p, CROSTA if i % 3 else CROSTA2, q, V(s * 1.15, s, s * 0.42) * rng.uniform(0.8, 1.15), R=rot(-90 + math.degrees(math.asin(d[2])) + 0, math.degrees(math.atan2(d[1], d[0])), 0) @ rot(0, 0, 0), seg=8, ring=6)


def S_Torace():
    p = Pezzo()
    ball(p, LAVA, (30, 0, 0), V(470, 262, 222), seg=34, ring=20)
    scaglie(p, (30, 0, 0), (470, 265, 225), 170, 1, lambda d: d[2] > -0.75 and not (d[2] > 0.8 and abs(d[0]) < 0.45))
    # la bocca di lava sulla schiena: il punto debole di chi le salta sopra
    cyl(p, CROSTA2, V(0, 0, 170), V(0, 0, 300), 210, 150, 22, 0.15)
    cyl(p, BRACE, V(0, 0, 230), V(0, 0, 312), 118, 110, 20, 0.1)
    for sy in (-1, 1):
        for k in range(3): spike(p, CROSTA, V(260 - k * 220, sy * 140, 190), V(200 - k * 220, sy * 220, 370), 50)
    return p


def S_Ventre():
    """Il perno e' davanti, va verso -X (lungo 8 m)."""
    p = Pezzo()
    loft(p, LAVA, [V(90, 0, 0), V(-120, 0, 0), V(-420, 0, 0), V(-760, 0, 0), V(-840, 0, 0)], [(180, 210), (208, 238), (205, 240), (165, 185), (120, 130)], ref=(0, 0, 1), seg=26)
    scaglie(p, (-370, 0, 0), (480, 250, 214), 150, 2, lambda d: d[2] > -0.75)
    for k in range(4): spike(p, CROSTA, V(-60 - k * 200, 0, 195 - k * 8), V(-160 - k * 200, 0, 400 - k * 25), 66)
    return p


def coda(i):
    def fn():
        p = Pezzo()
        r0, r1 = 178 - i * 42, 178 - (i + 1) * 42
        loft(p, LAVA, [V(50, 0, 0), V(-60, 0, 0), V(-430, 0, 0), V(-480, 0, 0)], [(r0 * 0.8, r0 * 0.8), (r0, r0), (r1, r1), (r1 * 0.75, r1 * 0.75)], ref=(0, 0, 1), seg=20)
        n = 5
        for k in range(n):
            u = (k + 0.5) / n; x = 20 - 470 * u; r = r0 + (r1 - r0) * u
            for j in range(7):
                a = -0.6 + (PI + 1.2) * j / 6
                q = V(x, math.cos(a) * r, math.sin(a) * r)
                ball(p, CROSTA if (j + k) % 3 else CROSTA2, q, V(62, r * 0.36 + 16, r * 0.24 + 20), R=rot(0, 0, 0), seg=8, ring=6)
            spike(p, CROSTA, V(x, 0, r), V(x - 90, 0, r + 60 + r * 0.8), 26 + r * 0.16)
        if i == 3: ball(p, BRACE, (-510, 0, 0), V(110, 78, 78), seg=14, ring=10)
        return p
    return fn


def S_Testa():
    """Il perno e' il collo; piatta e larga, come una salamandra."""
    p = Pezzo()
    loft(p, CROSTA2, [V(-60, 0, 10), V(120, 0, 20), V(360, 0, 20), V(560, 0, 0), V(660, 0, -10)], [(150, 180), (165, 260), (135, 270), (90, 190), (50, 95)], ref=(0, 0, 1), seg=28, exp=2.5)
    scaglie(p, (300, 0, 25), (370, 262, 150), 110, 3, lambda d: d[2] > 0.12, s=66)
    crepe(p, (300, 0, 20), (375, 280, 172), 10, 4)
    for sy in (-1, 1):
        ball(p, CROSTA, (350, sy * 190, 130), V(95, 78, 78), seg=14, ring=10)
        ball(p, BRACE, (385, sy * 212, 142), V(66, 56, 52), seg=12, ring=8)
        ball(p, IB.M["pupilla"], (436, sy * 232, 142), V(16, 24, 40), seg=8, ring=6)
        for k in range(3):   # le branchie di fuoco, come un axolotl
            a = V(-10 - k * 20, sy * 200, 40 + k * 55); b = V(-190 - k * 40, sy * (470 - k * 60), 60 + k * 190)
            tube(p, CROSTA2, [a, (a + b) / 2 + V(20, sy * 30, 20), b], 44, 20, 8, 10)
            for j in range(5):
                q = a + (b - a) * (0.3 + 0.16 * j)
                spike(p, LAVA, q, q + V(-150, sy * 20, 40), 30)
        for k in range(7): spike(p, DENTE, V(180 + k * 66, sy * (240 - k * k * 3.2), -60), V(190 + k * 66, sy * (235 - k * k * 3.2), -150), 22)
    return p


def S_Mandibola():
    """Il perno e' la cerniera (dietro); sotto, la sacca della gola piena di lava."""
    p = Pezzo()
    loft(p, CROSTA2, [V(-20, 0, 0), V(150, 0, -10), V(380, 0, 0), V(540, 0, 10)], [(48, 190), (52, 235), (45, 200), (32, 95)], ref=(0, 0, 1), seg=24, exp=2.6)
    ball(p, LAVA, (240, 0, 42), V(220, 170, 30), seg=20, ring=10)          # la lingua di fuoco
    ball(p, BRACE, (110, 0, -85), V(190, 175, 105), seg=22, ring=14)
    for sy in (-1, 1):
        for k in range(5): spike(p, DENTE, V(180 + k * 74, sy * (205 - k * k * 5), 20), V(190 + k * 74, sy * (205 - k * k * 5), 105), 20)
    return p


def S_Coscia():
    """Dalla spalla (0) al gomito (X 320)."""
    p = Pezzo()
    loft(p, LAVA, [V(-40, 0, 0), V(80, 0, 0), V(220, 0, 0), V(330, 0, 0)], [(95, 105), (118, 125), (92, 98), (76, 80)], ref=(0, 0, 1), seg=18)
    scaglie(p, (140, 0, 0), (215, 122, 116), 60, 5, lambda d: d[2] > -0.6, s=54)
    return p


def S_Zampa():
    """Dal gomito (0) alla pianta (X 400), con le dita."""
    p = Pezzo()
    loft(p, LAVA, [V(-30, 0, 0), V(90, 0, 0), V(250, 0, 0), V(370, 0, 0)], [(76, 80), (92, 92), (70, 74), (62, 70)], ref=(0, 0, 1), seg=16)
    scaglie(p, (150, 0, 0), (230, 90, 88), 56, 6, lambda d: True, s=46)
    ball(p, CROSTA, (375, 0, 20), V(48, 120, 120), seg=14, ring=10)
    for k in range(4):   # le dita: Z locale e' "avanti"
        a = math.radians(-54 + 36 * k); d = V(0, math.sin(a), math.cos(a))
        tube(p, CROSTA2, [V(370, 0, 30) + d * 60, V(352, 0, 30) + d * 170, V(385, 0, 30) + d * 250], 42, 26, 8, 8)
        spike(p, DENTE, V(382, 0, 30) + d * 240, V(400, 0, 30) + d * 330, 26)
    return p


C.PEZZI["M1"] = {"Testa": (W_Testa, [((520, 0, 0), 265)]), "Petalo": (W_Petalo, ()), "Anello": (W_Anello, ()), "Coda": (W_Coda, ())}
C.PEZZI["M4"] = {"Bacino": (Y_Bacino, ()), "Busto": (Y_Busto, [((490, 0, 420), 150)]), "Testa": (Y_Testa, [((300, sy * 84, 140), 52) for sy in (-1, 1)]),
                 "Coscia": (Y_Coscia, ()), "Stinco": (Y_Stinco, ()), "Braccio": (Y_Braccio, ()), "Avambraccio": (Y_Avambraccio, ())}
C.PEZZI["M6"] = {"Torace": (S_Torace, [((0, 0, 285), 125)]), "Ventre": (S_Ventre, ()), "Testa": (S_Testa, [((390, sy * 214, 142), 66) for sy in (-1, 1)]),
                 "Mandibola": (S_Mandibola, [((110, 0, -110), 175)]), "Coscia": (S_Coscia, ()), "Zampa": (S_Zampa, ()), **{"Coda%d" % (i + 1): (coda(i), ()) for i in range(4)}}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["M1", "M4", "M6"]
    clear(); os.makedirs(cart, exist_ok=True)
    mat = IB.mat_foto()
    for f in sc:
        pz = C.fai(f)
        if modo in ("col", "tutto"): C.scrivi(os.path.join(cart, f + ".col"), pz, C.GR[f])
        if modo == "col": continue
        ob = {}
        for n, (lo, pieno, su, col, seg) in pz.items():
            o = C.oggetto_foto(f + n, *CU.facce(lo, pieno, su, col, C.GR[f], 60)); o.data.materials.append(mat); o.hide_render = True; ob[n] = o
        fatti = []
        def m(n, at, R=None, mir=False):
            o = bpy.data.objects.new(n + "_c", ob[n].data); bpy.context.scene.collection.objects.link(o); fatti.append(o)
            R = np.eye(3) if R is None else np.asarray(R)
            F = np.diag([1.0, -1.0, 1.0]); X = F @ R @ F @ np.diag([1, -1 if mir else 1, 1])
            Mx = np.eye(4); Mx[:3, :3] = X; Mx[:3, 3] = V(*at) * V(0.01, -0.01, 0.01)
            o.matrix_world = Matrix(Mx.tolist())
        if f == "M1":
            # in piedi: un arco che esce dalla sabbia
            pts = spline([V(-900, 0, -500), V(-700, 0, 900), V(-300, 0, 2100), V(700, 0, 2700)], 60)
            L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
            def at(s):
                q = V(*[np.interp(s, L, pts[:, i]) for i in range(3)]); d = unit(V(*[np.interp(min(s + 40, L[-1]), L, pts[:, i]) - np.interp(min(s + 40, L[-1]) - 80, L, pts[:, i]) for i in range(3)]))
                return q, rot(math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])), 0)
            q, R = at(L[-1]); m("Testa", q, R)
            for k in range(4):
                Rk = R @ rot(0, 0, 90 * k + 45); m("Petalo", q + Rk @ V(430, 0, 430), Rk @ rot(38, 0, 0))
            for k in range(6): q, R = at(L[-1] - 350 - 600 * k); m("Anello", q, R @ rot(0, 0, 12 * k))
            m("Coda", (900, 1700, 300), rot(-25, 60, 0))
            see, dist = (0, 0, 1500), 7500
        elif f == "M4":
            m("Bacino", (0, 0, 760)); Rb = rot(-12, 0, 0); b = V(0, 0, 840); m("Busto", b, Rb); m("Testa", b + Rb @ V(200, 0, 700), rot(-4, 0, 0))
            for sy in (-1, 1):
                r = rot(12, 0, 0); h = V(0, sy * 200, 740); m("Coscia", h, r, sy < 0); k = h + r @ V(0, 0, -380); m("Stinco", k, rot(-8, 0, 0), sy < 0)
                r = rot(18, 0, sy * -16); h = b + Rb @ V(40, sy * 520, 560); m("Braccio", h, r, sy < 0); k = h + r @ V(0, 0, -430); m("Avambraccio", k, rot(42, 0, sy * 6), sy < 0)
            see, dist = (0, 0, 950), 4300
        else:
            H = 330; m("Torace", (0, 0, H)); m("Ventre", (-330, 0, H)); m("Testa", (400, 0, H + 30)); m("Mandibola", (470, 0, H - 45), rot(-22, 0, 0))
            q = V(-330 - 780, 0, H - 10); y = 0
            for i in range(4): y += 14; r = rot(6 - 2 * i, y, 0); m("Coda%d" % (i + 1), q, r); q = q + r @ V(-430, 0, 0)
            for x in (230, -640):
                for sy in (-1, 1):
                    h = V(x, sy * 215, H - 20); r = rot(18, sy * 68, 0); m("Coscia", h, r, sy < 0); k = h + r @ V(320, 0, 0)
                    d = V(60, sy * 40, -k[2]); X = unit(d); Z = unit(V(1, 0, 0) - X * X[0]); Y = np.cross(Z, X); m("Zampa", k, np.stack([X, Y, Z], 1), sy < 0)
            see, dist = (-350, 0, 300), 5600
        for nome, yaw, pit in (("a", 28, 8), ("b", 140, 22)):
            IB.photo(os.path.join(cart, "%s_%s.png" % (f, nome)), see, dist, yaw=yaw, pitch=pit, size=(900, 700), lens=42, sky=(0.35, 0.36, 0.4), samples=8)
        for o in fatti: bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()

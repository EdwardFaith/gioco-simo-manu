# EYE IN THE SKY - (Claude di Simo) I MOSTRI GIGANTI DEI PIANETI (Terra/EyeBeast.cpp), a cubetti come i colossi:
#   M1 = il VERME DELLE SABBIE (Ruggine): la testa con quattro petali di denti e la gola accesa, gli anelli corazzati, la coda.
#   M2 = la MANTA DEL CIELO (Gran Banda): vola, ali da 34 m, la sacca di spore accesa sotto la pancia.
#   M4 = lo YETI (Gelo): pelo bianco, corna, pugni di ghiaccio, il cuore di ghiaccio nel petto.
#   M5 = la REGINA DELL'ALVEARE (Velo): sei zampe, due falci, l'addome pieno di uova accese.
#   M7 = il GUARDIANO DEL TEMPIO (Selva): pietra, oro e radici, un occhio solo (stesse ossa dello yeti).
#   M9 = il LEVIATANO (Abisso): serpente di mare, testa, mandibola, anelli e coda (stessa strada del verme).
#   M6 = la SALAMANDRA (Brace): crosta nera spaccata dalla lava, branchie di fuoco, la sacca della gola e la bocca di lava sulla schiena.
# Stessi file di Tools/colossi_blender.py (COL1). Misure in cm VERI (K = 1). +X avanti, +Y destra (il gioco specchia le sinistre).
# I segni d'occhio (1) sono i PUNTI DEBOLI. Uso: blender -b --factory-startup --python Tools/mostri_blender.py -- foto|col <cartella> [M1 M2 M4 M5 M6 M7 M9]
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
C.GR.update({"M1": 50.0, "M4": 34.0, "M6": 34.0, "M5": 34.0, "M7": 34.0, "M9": 50.0, "M2": 34.0})
C.DENTRO.update({"M1": ((0.42, 0.07, 0.05), 0.04), "M4": ((0.4, 0.05, 0.06), 0.03), "M6": ((1.0, 0.24, 0.03), 0.5), "M5": ((0.6, 0.75, 0.1), 0.2), "M7": ((0.2, 0.6, 0.15), 0.2), "M9": ((0.45, 0.05, 0.08), 0.04), "M2": ((0.6, 0.12, 0.6), 0.2)})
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


# ------------------------------------------------------------------ la regina dell'alveare (Velo): 22 m, sei zampe, due falci
CHIT = Mat((0.24, 0.15, 0.03), 0.35, 0.15, edge=(0.75, 0.55, 0.12), var=0.25)
CHIT2 = Mat((0.09, 0.06, 0.025), 0.4, 0.1, var=0.25)
MOLLE = Mat((0.62, 0.5, 0.2), 0.5, 0.0, var=0.2)
UOVA = Mat((0.75, 1.0, 0.12), 0.25, 0.0, glow=0.85)
LAMA = Mat((0.85, 0.78, 0.5), 0.3, 0.1, var=0.12)
ALA = Mat((0.75, 0.7, 0.35), 0.3, 0.0, glow=0.1, var=0.2)


def Q_Torace():
    p = Pezzo()
    ball(p, CHIT2, (0, 0, 0), V(330, 225, 200), seg=30, ring=18)
    for i, x in enumerate((210, 30, -160)):     # tre scudi sovrapposti
        shell(p, CHIT, (x, 0, 0), (190, 255, 250), (-180, 180), (8, 88), thick=34, nu=24, nv=9)
        spike(p, CHIT, V(x, 0, 235), V(x - 150, 0, 430 - i * 40), 60)
    for sy in (-1, 1):   # le ali strappate, piegate sulla schiena
        for k in range(2):
            a = V(-40 - k * 90, sy * 110, 215); b = V(-620 - k * 120, sy * (420 + k * 150), 420 - k * 170)
            loft(p, ALA, [a, a + (b - a) * 0.4, a + (b - a) * 0.8, b], [(14, 40), (16, 150), (16, 170), (14, 60)], ref=V(0, 0, 1), seg=12, exp=3.0)
            tube(p, CHIT2, [a, (a + b) / 2 + V(0, 0, 40), b], 26, 14, 8, 10)
    return p


def Q_Addome():
    """Il perno e' davanti; va indietro 11 m, gonfio di uova."""
    p = Pezzo()
    loft(p, MOLLE, spline([V(80, 0, 0), V(-120, 0, 20), V(-480, 0, 90), V(-820, 0, 40), V(-1080, 0, -90), V(-1200, 0, -200)], 18), np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.2, 0.45, 0.7, 0.9, 1), a) for a in ((90, 190, 330, 290, 130, 30), (95, 210, 370, 320, 140, 30))], 1), ref=(0, 0, 1), seg=34)
    for k in range(5):   # le piastre sopra
        x = -150 - k * 200; z = (40, 85, 95, 50, -30)[k]; r = (235, 345, 372, 315, 210)[k]
        shell(p, CHIT, (x, 0, z), (150, r + 30, r + 10), (-180, 180), (38, 90), thick=38, nu=26, nv=8)
        spike(p, CHIT, V(x, 0, z + r), V(x - 130, 0, z + r + 170), 52)
    rng = np.random.RandomState(5)
    for sy in (-1, 1):   # le uova accese nei fianchi: il punto debole
        for k in range(9):
            x = -250 - (k % 5) * 130 - (k // 5) * 65; z = 20 - (k // 5) * 150 + rng.uniform(-20, 20)
            ball(p, UOVA, (x, sy * (300 - abs(x + 500) * 0.16 - (k // 5) * 50), z), V(74, 74, 84), seg=14, ring=10)
    spike(p, LAMA, V(-1170, 0, -180), V(-1420, 0, -420), 60)
    return p


def Q_Testa():
    p = Pezzo()
    loft(p, CHIT2, [V(-60, 0, 0), V(80, 0, 20), V(240, 0, 0), V(340, 0, -50)], [(95, 95), (150, 190), (130, 165), (60, 80)], ref=(0, 0, 1), seg=24)
    # la corona
    for k in range(7):
        a = math.radians(-66 + 22 * k)
        spike(p, CHIT, V(30, math.sin(a) * 150, 60 + math.cos(a) * 90), V(-170, math.sin(a) * 420, 130 + math.cos(a) * 330), 46)
    shell(p, CHIT, (90, 0, 10), (200, 205, 170), (-180, 180), (20, 88), thick=30, nu=22, nv=8)
    for sy in (-1, 1):
        ball(p, UOVA, (235, sy * 125, 50), V(80, 62, 66), seg=16, ring=12)
        for k in range(2): ball(p, UOVA, (315 - k * 50, sy * 50, 50 + k * 60), V(26, 26, 26), seg=10, ring=8)
        tube(p, CHIT2, [V(260, sy * 60, 110), V(430, sy * 170, 300), V(640, sy * 260, 240)], 22, 10, 8, 14)
    return p


def Q_Mandibola():
    """Destra; dal perno in avanti, si chiude verso l'interno (-Y)."""
    p = Pezzo()
    tube(p, CHIT, [V(-20, 0, 0), V(130, 80, -20), V(270, 60, -50), V(360, -50, -70)], 56, 20, 12, 16)
    for k in range(3): spike(p, LAMA, V(170 + k * 65, 60 - k * 32, -40 - k * 8), V(180 + k * 60, -30 - k * 25, -50), 24)
    return p


def Q_Braccio():
    """Dalla spalla al gomito (X 420)."""
    p = Pezzo()
    loft(p, CHIT, [V(-50, 0, 0), V(80, 0, 0), V(300, 0, 0), V(430, 0, 0)], [(80, 70), (105, 85), (90, 75), (70, 66)], ref=(0, 0, 1), seg=18)
    for k in range(3): spike(p, CHIT2, V(90 + k * 110, 0, 85), V(50 + k * 110, 0, 210), 34)
    return p


def Q_Falce():
    """Dal gomito alla punta (X 700, piegata in giu')."""
    p = Pezzo()
    pts = spline([V(-40, 0, 0), V(150, 0, 60), V(400, 0, 50), V(600, 0, -50), V(740, 0, -230)], 18)
    loft(p, LAMA, pts, np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.25, 0.6, 1), (60, 115, 85, 12)), np.interp(np.linspace(0, 1, 18), (0, 0.25, 0.6, 1), (55, 44, 34, 12))], 1), ref=(0, 0, 1), seg=16)
    tube(p, CHIT, [q + V(0, 0, 70 - i * 3) for i, q in enumerate(pts[:14])], 48, 24, 10, 20)
    for k in range(5): spike(p, LAMA, V(130 + k * 95, 0, -30 + (10 if k < 3 else -25)), V(100 + k * 100, 0, -150 - max(0, k - 2) * 25), 28)
    return p


def Q_Femore():
    p = Pezzo()
    loft(p, CHIT, [V(-40, 0, 0), V(90, 0, 0), V(330, 0, 0), V(490, 0, 0)], [(70, 66), (98, 84), (72, 64), (58, 54)], ref=(0, 0, 1), seg=16)
    for k in range(3): spike(p, CHIT2, V(110 + k * 130, 0, 78 - k * 8), V(150 + k * 130, 0, 180 - k * 15), 28)
    return p


def Q_Zampa():
    """Dal ginocchio alla punta (X 820)."""
    p = Pezzo()
    loft(p, CHIT2, [V(-30, 0, 0), V(80, 0, 0), V(420, 0, 0), V(700, 0, 0), V(820, 0, 0)], [(58, 54), (76, 66), (52, 48), (36, 34), (14, 14)], ref=(0, 0, 1), seg=14)
    loft(p, CHIT, [V(0, 0, 40), V(200, 0, 52), V(420, 0, 36)], [(28, 40), (36, 52), (18, 30)], ref=(0, 0, 1), seg=12)
    for k in range(4): spike(p, LAMA, V(250 + k * 120, 0, -40 + k * 5), V(320 + k * 120, 0, -120 + k * 14), 22)
    return p


# ------------------------------------------------------------------ il guardiano del tempio (Selva): pietra, oro, radici, un occhio solo. Stesse ossa dello yeti
PIETRA = Mat((0.3, 0.33, 0.27), 0.85, 0.0, edge=(0.5, 0.52, 0.42), var=0.25)
PIETRA2 = Mat((0.15, 0.17, 0.14), 0.85, 0.0, var=0.25)
RADICE = Mat((0.16, 0.085, 0.04), 0.9, 0.0, var=0.3)
MUSCHIO = Mat((0.11, 0.3, 0.05), 0.95, 0.0, var=0.35)
OROV = Mat((0.85, 0.52, 0.1), 0.3, 0.7, var=0.12)
RUNA = Mat((0.35, 1.0, 0.3), 0.2, 0.0, glow=0.9)
BIANCO = Mat((0.88, 0.86, 0.74), 0.3, 0.0, glow=0.12, var=0.05)
IRIDE = Mat((0.2, 0.95, 0.35), 0.2, 0.0, glow=0.85)
NEROP = Mat((0.01, 0.015, 0.01), 0.2, 0.0)


def radici(p, a, b, r, n, seme, w=30):
    """Radici che si attorcigliano da a a b attorno a un raggio r."""
    rng = np.random.RandomState(seme); a, b = V(*a), V(*b); d = unit(b - a)
    u = unit(np.cross(d, V(0.3, 1, 0.2))); v = np.cross(d, u)
    for i in range(n):
        f = 2 * PI * i / n + rng.uniform(-0.4, 0.4); g = rng.uniform(1.5, 3.0) * (1 if i % 2 else -1)
        tube(p, RADICE, [a + (b - a) * t + (u * math.cos(f + g * t) + v * math.sin(f + g * t)) * r * rng.uniform(0.92, 1.1) for t in np.linspace(0, 1, 6)], w, w * 0.6, 7, 16)


def muschio(p, c, r, n, seme, s=60):
    rng = np.random.RandomState(seme); c, r = V(*c), V(*r)
    for i in range(n):
        d = unit(rng.normal(size=3)); d[2] = abs(d[2]) * 0.8 + 0.2
        ball(p, MUSCHIO, c + unit(d) * r, V(s, s, s * 0.45) * rng.uniform(0.6, 1.3), seg=8, ring=6)


def G_Bacino():
    p = Pezzo()
    box(p, PIETRA2, (0, 0, 0), (360, 480, 260), bev=0.3)
    box(p, OROV, (0, 0, 105), (400, 520, 60), bev=0.3)
    box(p, PIETRA, (200, 0, -120), (60, 200, 320), bev=0.2, taper=0.8)
    box(p, RUNA, (236, 0, -110), (20, 60, 180), bev=0.2)
    radici(p, (0, 0, 130), (0, 0, -170), 250, 7, 1, 28)
    return p


def G_Busto():
    p = Pezzo()
    box(p, PIETRA2, (20, 0, 120), (420, 480, 330), bev=0.25)
    radici(p, (20, 0, -30), (30, 0, 330), 270, 10, 2, 34)
    box(p, PIETRA, (60, 0, 480), (640, 860, 460), bev=0.22, taper=0.86)
    box(p, PIETRA2, (90, 0, 300), (560, 700, 80), bev=0.2)
    box(p, OROV, (60, 0, 690), (600, 800, 50), bev=0.3)
    for sy in (-1, 1):   # le rune sul petto, le spalle come tetti di tempio
        for k in range(3): box(p, RUNA, (372, sy * (190 + k * 75), 560 - k * 80), (26, 34, 170 - k * 30), bev=0.2)
        for k in range(3): box(p, PIETRA if k % 2 == 0 else OROV, (20, sy * 480, 700 + k * 62), (460 - k * 110, 380 - k * 90, 64), bev=0.15)
        tube(p, RADICE, [V(-200, sy * 300, 700), V(-330, sy * 420, 900), V(-260, sy * 560, 1130)], 52, 20, 9, 14)
        ball(p, MUSCHIO, (-260, sy * 560, 1150), V(170, 170, 110), seg=14, ring=10)
    cyl(p, OROV, V(330, 0, 420), V(385, 0, 420), 150, 140, 26, 0.15)     # il cuore di linfa
    ball(p, RUNA, (385, 0, 420), V(60, 100, 100), seg=18, ring=12)
    muschio(p, (20, 0, 620), (300, 420, 130), 40, 3, 72)
    return p


def G_Testa():
    p = Pezzo()
    box(p, PIETRA, (20, 0, 130), (400, 460, 420), bev=0.3, taper=0.85)
    box(p, PIETRA2, (90, 0, 300), (420, 500, 90), bev=0.25)
    cyl(p, OROV, V(180, 0, 110), V(262, 0, 110), 205, 188, 34, 0.15)
    ball(p, BIANCO, (190, 0, 110), V(120, 162, 162), seg=32, ring=20)
    cyl(p, IRIDE, V(285, 0, 110), V(312, 0, 110), 100, 86, 26, 0.2)
    ball(p, NEROP, (300, 0, 110), V(26, 30, 62), seg=12, ring=10)
    for k in range(9):   # la corona di rami
        a = math.radians(-80 + 20 * k)
        d = V(-0.25, math.sin(a), math.cos(a))
        tube(p, RADICE, [V(0, 0, 200) + d * 190, V(-40, 0, 200) + d * 380, V(-20, math.sin(a) * 60, 230) + d * (560 - abs(k - 4) * 25)], 40, 12, 8, 12)
        if k % 2 == 0: ball(p, MUSCHIO, V(-20, math.sin(a) * 60, 230) + d * 530, V(85, 85, 60), seg=10, ring=8)
    for k in range(5): tube(p, RADICE, [V(150, -160 + k * 80, -60), V(200, -170 + k * 85, -200), V(170, -150 + k * 75, -330 + abs(k - 2) * 50)], 32, 12, 7, 10)
    return p


def G_Braccio():
    p = Pezzo()
    box(p, PIETRA, (0, 0, 10), (330, 300, 260), bev=0.25)
    box(p, OROV, (0, 0, -130), (300, 280, 40), bev=0.2)
    radici(p, (0, 0, -120), (0, 0, -440), 105, 7, 4, 46)
    loft(p, PIETRA2, [V(0, 0, -100), V(0, 0, -440)], [(100, 100), (90, 90)], ref=(1, 0, 0), seg=14)
    muschio(p, (0, 0, 60), (150, 140, 80), 12, 5, 55)
    return p


def G_Avambraccio():
    p = Pezzo()
    box(p, PIETRA, (0, 0, -170), (330, 310, 360), bev=0.22, taper=1.0)
    for k in range(2): box(p, OROV, (0, 0, -30 - k * 290), (356, 336, 40), bev=0.2)
    box(p, RUNA, (170, 0, -180), (20, 50, 190), bev=0.2)
    box(p, PIETRA2, (20, 0, -470), (350, 320, 240), bev=0.25)
    for k in range(4): box(p, PIETRA, (180, -114 + k * 76, -530), (110, 66, 150), bev=0.25)
    return p


def G_Coscia():
    p = Pezzo()
    box(p, PIETRA, (0, 0, -90), (320, 280, 320), bev=0.25)
    radici(p, (0, 0, -200), (0, 0, -400), 110, 7, 6, 40)
    loft(p, PIETRA2, [V(0, 0, -200), V(0, 0, -400)], [(105, 105), (100, 100)], ref=(1, 0, 0), seg=14)
    return p


def G_Stinco():
    p = Pezzo()
    box(p, PIETRA, (0, 0, -130), (300, 270, 340), bev=0.22)
    box(p, OROV, (0, 0, 20), (320, 290, 44), bev=0.2)
    box(p, PIETRA2, (60, 0, -345), (440, 330, 110), bev=0.25)
    for k in range(3): tube(p, RADICE, [V(180, -110 + k * 110, -330), V(300, -130 + k * 130, -360), V(400, -160 + k * 160, -385)], 36, 14, 8, 8)
    muschio(p, (0, 0, -20), (140, 130, 40), 9, 7, 50)
    return p


# ------------------------------------------------------------------ il leviatano (Abisso): 70 m di serpente di mare
SCAGLIA = Mat((0.03, 0.13, 0.2), 0.3, 0.2, edge=(0.12, 0.5, 0.55), var=0.25)
SCAGLIA2 = Mat((0.02, 0.06, 0.12), 0.35, 0.2, var=0.25)
VENTRE = Mat((0.55, 0.62, 0.55), 0.5, 0.0, var=0.15)
PINNA = Mat((0.1, 0.5, 0.52), 0.3, 0.0, glow=0.12, var=0.2)
LUCEM = Mat((0.2, 0.95, 1.0), 0.2, 0.0, glow=0.9)


def L_Testa():
    """Come la testa del verme: il muso arriva a X 900; la bocca si apre sotto."""
    p = Pezzo()
    loft(p, SCAGLIA, spline([V(-120, 0, 0), V(150, 0, 40), V(420, 0, 110), V(680, 0, 100), V(900, 0, 60)], 18), np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.3, 0.6, 1), a) for a in ((410, 400, 240, 90), (420, 470, 330, 130))], 1), ref=(0, 0, 1), seg=32, exp=2.4)
    ball(p, CARNE, (330, 0, -120), V(330, 260, 130), seg=22, ring=14)
    ball(p, LUCEM, (240, 0, -170), V(150, 190, 150), seg=22, ring=14)      # la gola accesa
    for sy in (-1, 1):
        ball(p, SCAGLIA2, (430, sy * 270, 260), V(150, 90, 90), seg=16, ring=10)
        ball(p, LUCEM, (470, sy * 310, 235), V(78, 52, 60), seg=14, ring=10)
        for k in range(8): spike(p, DENTE, V(330 + k * 78, sy * (300 - k * 24), -40 + k * 4), V(350 + k * 78, sy * (285 - k * 24), -210 + k * 6 - (110 if k == 6 else 0)), 40)
        for k in range(3):   # la gorgiera di pinne
            a, b = V(0, sy * 380, 120 - k * 150), V(-480, sy * (900 - k * 90), 420 - k * 330)
            loft(p, PINNA, [a, a + (b - a) * 0.5, b], [(26, 150), (24, 170), (16, 50)], ref=V(0.2, 0, 1), seg=12, exp=3.0)
            tube(p, SCAGLIA2, [a, (a + b) / 2 + V(0, sy * 60, 30), b], 46, 18, 8, 12)
        tube(p, SCAGLIA, [V(760, sy * 110, 130), V(860, sy * 260, 260), V(700, sy * 430, 330)], 38, 12, 8, 14)
        spike(p, DENTE, V(180, sy * 220, 380), V(-330, sy * 360, 760), 95)   # le corna
    for k in range(4): spike(p, PINNA, V(560 - k * 170, 0, 250 + k * 50), V(420 - k * 190, 0, 460 + k * 80), 70)
    return p


def L_Mandibola():
    """Il perno e' la cerniera (dietro); si apre verso il basso."""
    p = Pezzo()
    loft(p, SCAGLIA2, spline([V(-60, 0, 0), V(200, 0, -40), V(480, 0, -20), V(740, 0, 30)], 14), np.stack([np.interp(np.linspace(0, 1, 14), (0, 0.4, 1), a) for a in ((90, 110, 50), (270, 270, 90))], 1), ref=(0, 0, 1), seg=24, exp=2.5)
    ball(p, CARNE, (300, 0, 50), V(300, 190, 50), seg=18, ring=10)
    for sy in (-1, 1):
        for k in range(7): spike(p, DENTE, V(170 + k * 85, sy * (240 - k * 22), 40), V(190 + k * 85, sy * (230 - k * 22), 190 - k * 6), 36)
    for k in range(3): spike(p, PINNA, V(150 + k * 180, 0, -120), V(20 + k * 180, 0, -330 + k * 50), 56)
    return p


def L_Anello():
    p = Pezzo()
    loft(p, SCAGLIA2, [V(-360, 0, 0), V(-200, 0, 0), V(150, 0, 0), V(340, 0, 0)], [(400, 380), (440, 420), (440, 420), (395, 375)], ref=(0, 0, 1), seg=34)
    for j in range(3):   # le file di scaglie
        for k in range(9):
            a = math.radians(-112 + 28 * k + (14 if j % 2 else 0)); d = V(0, math.sin(a), math.cos(a))
            ball(p, SCAGLIA, V(200 - j * 200, 0, 0) + d * V(0, 415, 435), V(140, 120, 52), R=rot(0, 0, -math.degrees(a)) @ rot(6, 0, 0), seg=10, ring=6)
    for j in range(4): box(p, VENTRE, (240 - j * 160, 0, -425), (130, 420, 70), bev=0.35)
    loft(p, PINNA, [V(230, 0, 400), V(20, 0, 560), V(-260, 0, 760)], [(150, 24), (190, 22), (60, 14)], ref=V(1, 0, 0.6), seg=12, exp=3.0)
    spike(p, SCAGLIA2, V(120, 0, 400), V(-300, 0, 800), 52)
    for sy in (-1, 1): ball(p, LUCEM, (0, sy * 422, 40), V(90, 24, 34), seg=12, ring=8)
    return p


def L_Coda():
    p = Pezzo()
    loft(p, SCAGLIA2, [V(330, 0, 0), V(100, 0, 0), V(-400, 0, 0), V(-900, 0, 0)], [(395, 375), (390, 370), (240, 210), (70, 60)], ref=(0, 0, 1), seg=28)
    for j in range(5):
        r = 400 - j * 62
        for k in range(7):
            a = math.radians(-108 + 36 * k + (18 if j % 2 else 0)); d = V(0, math.sin(a), math.cos(a))
            ball(p, SCAGLIA, V(180 - j * 200, 0, 0) + d * r, V(135, r * 0.3, 44), R=rot(0, 0, -math.degrees(a)) @ rot(12, 0, 0), seg=10, ring=6)
    for s in (-1, 1):   # la pinna a mezzaluna
        loft(p, PINNA, [V(-780, 0, 0), V(-1050, 0, s * 330), V(-1450, 0, s * 720)], [(170, 40), (190, 28), (40, 14)], ref=V(1, 0, 0), seg=14, exp=3.0)
    for k in range(3): spike(p, PINNA, V(150 - k * 260, 0, 370 - k * 80), V(-60 - k * 260, 0, 620 - k * 110), 70)
    return p


# ------------------------------------------------------------------ la manta del cielo (Gran Banda): 34 m d'ali, luminosa come la giungla sotto le nubi
PELLEM = Mat((0.07, 0.05, 0.2), 0.45, 0.05, edge=(0.25, 0.2, 0.55), var=0.25)
PELLEM2 = Mat((0.035, 0.025, 0.1), 0.5, 0.0, var=0.25)
PANCIA = Mat((0.35, 0.3, 0.55), 0.6, 0.0, var=0.2)
OSSOM = Mat((0.75, 0.68, 0.5), 0.5, 0.0, var=0.15)
LUCEV = Mat((0.9, 0.2, 1.0), 0.2, 0.0, glow=0.8)
LUCEA = Mat((0.15, 0.9, 1.0), 0.2, 0.0, glow=0.85)
MEMBR = Mat((0.22, 0.08, 0.42), 0.4, 0.0, glow=0.06, var=0.2)


def B_Corpo():
    """Il perno e' il centro; lungo 12 m, schiena corazzata, sotto la sacca di spore accesa."""
    p = Pezzo()
    loft(p, PELLEM, spline([V(560, 0, 30), V(380, 0, 40), V(80, 0, 30), V(-280, 0, 10), V(-620, 0, 0)], 18), np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.25, 0.55, 0.8, 1), a) for a in ((90, 170, 215, 160, 70), (110, 240, 330, 240, 90))], 1), ref=(0, 0, 1), seg=34, exp=2.2)
    for k in range(6):   # la cresta di placche sulla schiena
        x = 400 - k * 170; r = (185, 235, 250, 225, 175, 110)[k]
        shell(p, PELLEM2, (x, 0, 10), (130, r * 1.25, r), (-180, 180), (48, 90), thick=36, nu=22, nv=7)
        spike(p, OSSOM, V(x, 0, r - 5), V(x - 150, 0, r + 190 - abs(k - 2) * 25), 48)
    ball(p, PANCIA, (60, 0, -110), V(420, 235, 130), seg=26, ring=14)
    ball(p, LUCEV, (40, 0, -190), V(250, 160, 95), seg=24, ring=14)       # la sacca: il punto debole
    for sy in (-1, 1):
        for k in range(5): ball(p, LUCEA, (330 - k * 170, sy * (215 + (0, 60, 75, 20, -60)[k]), 45), V(48, 26, 26), seg=10, ring=8)
        for k in range(2):   # quattro zampe piccole, ripiegate, con gli artigli
            a = V(230 - k * 480, sy * 200, -90); b = a + V(-110, sy * 110, -150); c = b + V(130, sy * 10, -170)
            tube(p, PELLEM2, [a, b, c], 62, 36, 10, 14)
            for j in range(3): spike(p, OSSOM, c + V(0, (j - 1) * 34, 10), c + V(110, (j - 1) * 60, -70), 24)
    return p


def B_Testa():
    p = Pezzo()
    loft(p, PELLEM, [V(-90, 0, 0), V(80, 0, 20), V(300, 0, 20), V(470, 0, -10), V(560, 0, -40)], [(105, 120), (140, 190), (105, 180), (62, 110), (30, 50)], ref=(0, 0, 1), seg=26, exp=2.4)
    for sy in (-1, 1):
        ball(p, LUCEA, (240, sy * 150, 75), V(74, 48, 44), seg=14, ring=10)
        ball(p, LUCEA, (120, sy * 170, 90), V(38, 30, 28), seg=10, ring=8)
        tube(p, OSSOM, [V(60, sy * 130, 110), V(-170, sy * 250, 260), V(-420, sy * 230, 300)], 58, 14, 10, 16, ridges=6, depth=0.2)
        for k in range(2):   # i baffi luminosi
            tube(p, PELLEM2, [V(430, sy * 90, -10), V(520, sy * (230 + k * 90), -60 + k * 90), V(300, sy * (400 + k * 90), -90 + k * 130)], 20, 9, 8, 14)
            ball(p, LUCEV, V(290, sy * (405 + k * 90), -92 + k * 130), V(42, 42, 42), seg=10, ring=8)
        for k in range(6): spike(p, OSSOM, V(200 + k * 58, sy * (150 - k * 18), -50), V(215 + k * 58, sy * (145 - k * 18), -140 + k * 6), 20)
    return p


def B_Mandibola():
    p = Pezzo()
    loft(p, PELLEM2, [V(-30, 0, 0), V(150, 0, -20), V(340, 0, -10), V(450, 0, 15)], [(48, 130), (58, 160), (44, 120), (24, 45)], ref=(0, 0, 1), seg=20, exp=2.4)
    ball(p, LUCEV, (170, 0, 28), V(190, 100, 28), seg=16, ring=8)
    for sy in (-1, 1):
        for k in range(5): spike(p, OSSOM, V(150 + k * 62, sy * (138 - k * 20), 15), V(165 + k * 62, sy * (134 - k * 20), 95), 18)
    return p


def ala(l, w0, w1, bordo, punta):
    """Un pezzo d'ala: dalla spalla (0) verso +Y, lungo l; la membrana e' dietro (-X)."""
    def fn():
        p = Pezzo()
        tube(p, PELLEM, [V(60, -30, 0), V(90, l * 0.5, 16), V(bordo, l + 20, 0)], 78 if not punta else 56, 50 if not punta else 16, 12, 22)
        n = 12
        pts = [V(60 - np.interp(t, (0, 1), (w0, w1)) * 0.5 + (bordo - 60) * t, l * t, -6) for t in np.linspace(0, 1, n)]
        loft(p, MEMBR, pts, [(np.interp(t, (0, 1), (w0, w1)) * 0.5, 20) for t in np.linspace(0, 1, n)], ref=(1, 0, 0), seg=18, exp=3.2)
        for k in range(4):   # le ossa della mano, con le luci in punta
            y = l * (0.14 + 0.25 * k); w = np.interp(y / l, (0, 1), (w0, w1)); x0 = 60 + (bordo - 60) * y / l
            tube(p, PELLEM2, [V(x0, y, 12), V(x0 - w * 0.5, y + 30, 22), V(x0 - w * 1.02, y + 50, 0)], 30, 12, 8, 12)
            ball(p, LUCEA, V(x0 - w * 0.96, y + 48, 4), V(44, 38, 30), seg=10, ring=8)
            if not punta: ball(p, LUCEV, V(x0 - w * 0.45, y + 85, 14), V(64, 40, 24), seg=10, ring=8)
        spike(p, OSSOM, V(bordo + 10, l - 10, 0), V(bordo + 190 if not punta else bordo - 260, l + (60 if not punta else 210), 30), 40)
        return p
    return fn


def coda_b(i):
    def fn():
        p = Pezzo()
        r0, r1 = 88 - i * 24, 88 - (i + 1) * 24
        loft(p, PELLEM, [V(40, 0, 0), V(-200, 0, 0), V(-420, 0, 0)], [(r0, r0 * 1.2), ((r0 + r1) / 2, (r0 + r1) * 0.6), (r1, r1 * 1.2)], ref=(0, 0, 1), seg=16)
        for k in range(3): spike(p, OSSOM, V(-40 - k * 130, 0, r0 * 0.9 - k * 5), V(-130 - k * 130, 0, r0 + 90 - i * 15), 24)
        for sy in (-1, 1): ball(p, LUCEA, (-200, sy * (r0 + r1) * 0.58, 0), V(36, 16, 20), seg=8, ring=6)
        if i == 2:
            for sy in (-1, 1): loft(p, MEMBR, [V(-330, sy * 10, 0), V(-480, sy * 170, 0), V(-700, sy * 330, 0)], [(110, 20), (130, 18), (30, 12)], ref=V(1, 0, 0), seg=12, exp=3.0)
            spike(p, OSSOM, V(-400, 0, 0), V(-640, 0, 0), 34)
        return p
    return fn


C.PEZZI["M1"] = {"Testa": (W_Testa, [((520, 0, 0), 265)]), "Petalo": (W_Petalo, ()), "Anello": (W_Anello, ()), "Coda": (W_Coda, ())}
C.PEZZI["M4"] = {"Bacino": (Y_Bacino, ()), "Busto": (Y_Busto, [((490, 0, 420), 150)]), "Testa": (Y_Testa, [((300, sy * 84, 140), 52) for sy in (-1, 1)]),
                 "Coscia": (Y_Coscia, ()), "Stinco": (Y_Stinco, ()), "Braccio": (Y_Braccio, ()), "Avambraccio": (Y_Avambraccio, ())}
C.PEZZI["M6"] = {"Torace": (S_Torace, [((0, 0, 285), 125)]), "Ventre": (S_Ventre, ()), "Testa": (S_Testa, [((390, sy * 214, 142), 66) for sy in (-1, 1)]),
                 "Mandibola": (S_Mandibola, [((110, 0, -110), 175)]), "Coscia": (S_Coscia, ()), "Zampa": (S_Zampa, ()), **{"Coda%d" % (i + 1): (coda(i), ()) for i in range(4)}}


C.PEZZI["M5"] = {"Torace": (Q_Torace, ()), "Addome": (Q_Addome, [((-480, 0, -10), 330)]), "Testa": (Q_Testa, [((250, 0, 55), 135)]), "Mandibola": (Q_Mandibola, ()),
                 "Braccio": (Q_Braccio, ()), "Falce": (Q_Falce, ()), "Femore": (Q_Femore, ()), "Zampa": (Q_Zampa, ())}
C.PEZZI["M7"] = {"Bacino": (G_Bacino, ()), "Busto": (G_Busto, [((420, 0, 420), 110)]), "Testa": (G_Testa, [((300, 0, 110), 130)]),
                 "Coscia": (G_Coscia, ()), "Stinco": (G_Stinco, ()), "Braccio": (G_Braccio, ()), "Avambraccio": (G_Avambraccio, ())}
C.PEZZI["M9"] = {"Testa": (L_Testa, [((260, 0, -190), 190)]), "Mandibola": (L_Mandibola, ()), "Anello": (L_Anello, ()), "Coda": (L_Coda, ())}
C.PEZZI["M2"] = {"Corpo": (B_Corpo, [((40, 0, -220), 200)]), "Testa": (B_Testa, [((240, sy * 155, 75), 62) for sy in (-1, 1)]), "Mandibola": (B_Mandibola, ()),
                 "Ala1": (ala(780, 760, 640, 40, False), ()), "Ala2": (ala(860, 640, 120, -330, True), ()), **{"Coda%d" % (i + 1): (coda_b(i), ()) for i in range(3)}}


# ------------------------------------------------------------------ I BOSS NASCOSTI DEI PIANETI-CASA (tane: Terra/EyeHiddenLairs)
# --- M0 il MASTINO DI FERRO (Terra): macchina della Edward Industries, la fornace nel petto, un faro per occhio. Ossa della salamandra, zampe dritte
FERRO = Mat((0.16, 0.17, 0.18), 0.5, 0.8, edge=(0.42, 0.42, 0.42), var=0.2)
FERRO2 = Mat((0.06, 0.062, 0.07), 0.55, 0.8, var=0.2)
RUGG = Mat((0.3, 0.12, 0.05), 0.85, 0.3, var=0.35)
ROSSOE = Mat((0.42, 0.035, 0.03), 0.5, 0.3, edge=(0.5, 0.4, 0.35), var=0.2)
ACCIAIO = Mat((0.55, 0.56, 0.58), 0.3, 0.9, var=0.1)
FORNACE = Mat((1.0, 0.36, 0.05), 0.3, 0.0, glow=0.95)
FARO = Mat((1.0, 0.12, 0.05), 0.2, 0.0, glow=0.95)


def bulloni(p, pts, r=20, m=None):
    for q in pts: ball(p, m or ACCIAIO, q, V(r, r, r), seg=8, ring=6)


def H_Torace():
    p = Pezzo()
    loft(p, FERRO2, [V(-330, 0, 0), V(-120, 0, 10), V(220, 0, 20), V(410, 0, 0)], [(170, 170), (225, 215), (255, 235), (160, 150)], ref=(0, 0, 1), seg=26, exp=3.2)
    for i, x in enumerate((-190, 20, 230)):      # tre fasce di corazza
        shell(p, ROSSOE if i == 1 else FERRO, (x, 0, 10), (125, 268 + i * 6, 275 + i * 8), (-180, 180), (8, 88), thick=34, nu=24, nv=9)
        bulloni(p, [V(x + 40, sy * 262, 40) for sy in (-1, 1)] + [V(x + 40, sy * 180, 215) for sy in (-1, 1)])
    # la fornace nel petto, dietro la grata: il punto debole
    cyl(p, RUGG, V(330, 0, -40), V(455, 0, -60), 165, 150, 22, 0.15)
    cyl(p, FORNACE, V(400, 0, -55), V(470, 0, -65), 122, 112, 20, 0.1)
    for k in range(3): tube(p, FERRO2, [V(480, -120, -115 + k * 52), V(500, 0, -118 + k * 52), V(480, 120, -115 + k * 52)], 13, 13, 8, 8)
    for sy in (-1, 1):   # le ciminiere
        tube(p, RUGG, [V(-40, sy * 120, 200), V(-110, sy * 150, 400), V(-240, sy * 165, 560)], 58, 52, 14, 14)
        cyl(p, FERRO2, V(-225, sy * 164, 540), V(-268, sy * 168, 600), 68, 72, 14, 0.2)
        cyl(p, FORNACE, V(-250, sy * 166, 575), V(-272, sy * 168, 606), 44, 44, 12, 0.1)
        cyl(p, FERRO, V(230, sy * 150, -20), V(230, sy * 285, -20), 120, 105, 18, 0.2)   # le spalle
        tube(p, FERRO2, [V(330, sy * 150, 130), V(420, sy * 205, 40), V(400, sy * 170, -90)], 24, 24, 8, 12)
    return p


def H_Ventre():
    p = Pezzo()
    loft(p, FERRO2, [V(90, 0, 0), V(-160, 0, 0), V(-380, 0, 5), V(-640, 0, 15), V(-820, 0, 5)], [(150, 150), (135, 130), (140, 135), (195, 195), (110, 110)], ref=(0, 0, 1), seg=22, exp=2.8)
    for k in range(5):   # le costole d'acciaio
        x = 10 - k * 95; tube(p, ACCIAIO, [V(x, math.cos(a) * 172, math.sin(a) * 168) for a in np.linspace(-0.9, PI + 0.9, 11)], 20, 20, 8, 20)
    for k in range(6): box(p, RUGG, (20 - k * 110, 0, 165 + (30 if k > 3 else 0)), (70, 74, 70), bev=0.3)
    shell(p, FERRO, (-640, 0, 10), (190, 232, 240), (-180, 180), (5, 88), thick=34, nu=24, nv=9)
    for sy in (-1, 1):
        cyl(p, FERRO, V(-640, sy * 140, -20), V(-640, sy * 270, -20), 112, 98, 18, 0.2)
        tube(p, ROSSOE, [V(60, sy * 150, 60), V(-250, sy * 175, 20), V(-520, sy * 180, 70)], 26, 26, 8, 16)
    return p


def H_Testa():
    """Il perno e' il collo. Un muso da mastino, un faro in mezzo alla fronte."""
    p = Pezzo()
    tube(p, FERRO2, [V(-120, 0, -30), V(20, 0, 20), V(130, 0, 40)], 120, 110, 16, 10, ridges=6, depth=0.18)
    loft(p, FERRO, [V(60, 0, 60), V(170, 0, 80), V(330, 0, 70), V(450, 0, 20), V(690, 0, 0), V(740, 0, -5)], [(110, 120), (170, 205), (165, 200), (98, 125), (82, 112), (55, 85)], ref=(0, 0, 1), seg=24, exp=3.6)
    box(p, ROSSOE, (560, 0, 92), (300, 120, 34), bev=0.3)
    cyl(p, FERRO2, V(330, 0, 150), V(440, 0, 135), 112, 104, 20, 0.15)
    cyl(p, FARO, V(400, 0, 140), V(456, 0, 132), 80, 74, 18, 0.1)
    for sy in (-1, 1):
        loft(p, FERRO, [V(170, sy * 150, 190), V(90, sy * 200, 330), V(-10, sy * 215, 470)], [(26, 90), (22, 66), (10, 16)], ref=V(1, 0, 0.3), seg=12, exp=3.0)   # le orecchie-lama
        cyl(p, RUGG, V(200, sy * 150, 0), V(200, sy * 232, 0), 82, 76, 16, 0.2)
        tube(p, ACCIAIO, [V(240, sy * 215, 40), V(420, sy * 160, 60), V(560, sy * 115, 40)], 18, 18, 8, 10)
        for k in range(6): spike(p, ACCIAIO, V(430 + k * 52, sy * (108 - k * 7), -55), V(440 + k * 52, sy * (106 - k * 7), -165 - (60 if k == 4 else 0)), 25)
    return p


def H_Mandibola():
    p = Pezzo()
    loft(p, FERRO, [V(-30, 0, 0), V(150, 0, -30), V(420, 0, -20), V(600, 0, 0)], [(60, 170), (66, 165), (44, 105), (32, 72)], ref=(0, 0, 1), seg=22, exp=3.4)
    ball(p, FORNACE, (150, 0, 30), V(150, 95, 32), seg=16, ring=8)
    for sy in (-1, 1):
        for k in range(6): spike(p, ACCIAIO, V(330 + k * 46, sy * (98 - k * 6), 5), V(340 + k * 46, sy * (96 - k * 6), 105 + (45 if k == 5 else 0)), 22)
    return p


def H_Coscia():
    p = Pezzo()
    loft(p, FERRO, [V(-60, 0, 0), V(70, 0, 0), V(230, 0, 0), V(330, 0, 0)], [(105, 80), (125, 88), (84, 66), (62, 58)], ref=(0, 0, 1), seg=16, exp=3.4)
    box(p, ROSSOE, (90, 82, 0), (190, 30, 150), bev=0.3)
    cyl(p, FERRO2, V(320, -85, 0), V(320, 85, 0), 72, 72, 16, 0.2)
    tube(p, ACCIAIO, [V(10, 0, -125), V(180, 0, -128), V(310, 0, -80)], 26, 18, 10, 10)
    return p


def H_Zampa():
    p = Pezzo()
    loft(p, FERRO2, [V(-20, 0, 0), V(80, 0, 0), V(260, 0, 0), V(350, 0, 0)], [(66, 58), (72, 60), (48, 46), (56, 56)], ref=(0, 0, 1), seg=14, exp=3.2)
    loft(p, FERRO, [V(20, 0, 55), V(150, 0, 62), V(290, 0, 44)], [(26, 62), (30, 66), (22, 46)], ref=(0, 0, 1), seg=12, exp=3.2)
    tube(p, ACCIAIO, [V(30, 0, -72), V(170, 0, -78), V(300, 0, -52)], 20, 14, 8, 8)
    box(p, RUGG, (366, 0, 50), (66, 175, 210), bev=0.3)
    for k in range(4): spike(p, ACCIAIO, V(365, (k - 1.5) * 50, 130), V(398, (k - 1.5) * 58, 265), 28)
    return p


def h_coda(i):
    def fn():
        p = Pezzo()
        for k in range(5):   # una catena di vertebre di ferro
            x = 10 - k * 92; r = 78 - (i * 5 + k) * 2.2
            cyl(p, FERRO if k % 2 else RUGG, V(x, 0, 0), V(x - 74, 0, 0), r, r * 0.86, 14, 0.25)
            spike(p, ACCIAIO, V(x - 30, 0, r * 0.8), V(x - 95, 0, r + 78), 22)
        tube(p, FERRO2, [V(40, 0, 0), V(-200, 0, 0), V(-450, 0, 0)], 40, 34, 10, 8)
        if i == 3:   # in fondo la mazza
            ball(p, FERRO, (-480, 0, 0), V(130, 118, 118), seg=18, ring=12)
            for d in ((0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1), (-1, 0, 0), (-.6, .6, .6), (-.6, -.6, .6), (-.6, .6, -.6), (-.6, -.6, -.6)):
                d = unit(V(*d)); spike(p, ACCIAIO, V(-480, 0, 0) + d * 95, V(-480, 0, 0) + d * 235, 38)
        return p
    return fn


# --- M3 lo SCORPIONE D'ORO (Corona): guardiano dei templi, marmo e oro, la gemma di luce sul dorso e nel pungiglione. Otto zampe, due chele
MARMO = Mat((0.82, 0.79, 0.72), 0.3, 0.0, edge=(0.95, 0.9, 0.8), var=0.1)
ORO = Mat((0.9, 0.55, 0.12), 0.25, 0.9, edge=(1.0, 0.78, 0.35), var=0.12)
ORO2 = Mat((0.42, 0.22, 0.05), 0.4, 0.85, var=0.2)
LUCEO = Mat((1.0, 0.8, 0.3), 0.2, 0.0, glow=0.95)
CIELO = Mat((0.2, 0.55, 1.0), 0.2, 0.0, glow=0.85)


def occhio(p, c, r, su=(0, 0, 1)):
    """Un occhio intarsiato: anello d'oro, bianco, iride azzurra."""
    n = unit(V(*su)); c = V(*c)
    cyl(p, ORO, c - n * r * 0.3, c + n * r * 0.18, r, r * 0.9, 20, 0.2)
    ball(p, MARMO, c + n * r * 0.1, V(r, r, r) * 0.66, seg=16, ring=10)
    ball(p, CIELO, c + n * r * 0.52, V(r, r, r) * 0.36, seg=12, ring=8)


def X_Torace():
    p = Pezzo()
    loft(p, ORO2, [V(-300, 0, 0), V(-80, 0, 0), V(220, 0, 0), V(400, 0, -10)], [(130, 260), (165, 330), (150, 300), (85, 190)], ref=(0, 0, 1), seg=28, exp=2.6)
    shell(p, MARMO, (60, 0, 0), (385, 350, 215), (-180, 180), (10, 88), thick=40, nu=30, nv=10)
    for sy in (-1, 1):
        tube(p, ORO, [V(400, sy * 120, 80), V(150, sy * 250, 165), V(-200, sy * 270, 130)], 26, 22, 10, 18)
        for k in range(3): occhio(p, (260 - k * 190, sy * 215, 142), 52, (0.1, sy * 0.75, 0.8))
    tube(p, ORO, [V(430, 0, 60), V(200, 0, 205), V(-280, 0, 205)], 34, 30, 10, 18)
    return p


def X_Ventre():
    """Il perno e' davanti (dietro al torace); lungo 6 m, la gemma sul dorso."""
    p = Pezzo()
    loft(p, ORO2, [V(80, 0, 0), V(-120, 0, 10), V(-380, 0, 20), V(-600, 0, 30)], [(120, 250), (170, 335), (160, 300), (90, 130)], ref=(0, 0, 1), seg=28, exp=2.5)
    for k in range(5):   # le piastre di marmo orlate d'oro
        x = 20 - k * 130; w = (300, 345, 340, 285, 195)[k]; h = (195, 225, 225, 200, 160)[k]
        shell(p, MARMO, (x, 0, 10), (96, w, h), (-180, 180), (8, 88), thick=34, nu=26, nv=8)
        tube(p, ORO, [V(x - 72, math.cos(a) * w * 0.98, 14 + math.sin(a) * h * 0.98) for a in np.linspace(0.1, PI - 0.1, 14)], 18, 18, 8, 20)
    cyl(p, ORO, V(-190, 0, 200), V(-190, 0, 285), 150, 128, 24, 0.15)
    ball(p, LUCEO, (-190, 0, 285), V(105, 105, 80), seg=20, ring=12)
    for k in range(8):
        a = 2 * PI * k / 8; d = V(math.cos(a), math.sin(a), 0); spike(p, ORO, V(-190, 0, 250) + d * 140, V(-190, 0, 330) + d * 235, 26)
    return p


def X_Testa():
    p = Pezzo()
    loft(p, MARMO, [V(-60, 0, 0), V(90, 0, 10), V(200, 0, 0), V(250, 0, -10)], [(85, 150), (105, 180), (75, 140), (40, 80)], ref=(0, 0, 1), seg=22, exp=2.6)
    occhio(p, (150, 0, 95), 74, (0.65, 0, 0.75))
    for sy in (-1, 1):
        occhio(p, (165, sy * 120, 50), 42, (0.6, sy * 0.7, 0.4))
        tube(p, ORO, [V(190, sy * 70, -30), V(320, sy * 110, -50), V(400, sy * 40, -90)], 48, 14, 10, 12)   # i cheliceri
        spike(p, ORO, V(20, sy * 130, 80), V(-190, sy * 250, 280), 42)
    return p


def X_Braccio():
    """Dalla spalla al polso (X 440)."""
    p = Pezzo()
    loft(p, ORO2, [V(-40, 0, 0), V(100, 0, 0), V(320, 0, 0), V(450, 0, 0)], [(80, 80), (108, 104), (92, 90), (74, 74)], ref=(0, 0, 1), seg=18)
    shell(p, MARMO, (210, 0, 0), (215, 122, 122), (-180, 180), (15, 88), thick=30, nu=22, nv=8)
    for x in (50, 370): cyl(p, ORO, V(x - 24, 0, 0), V(x + 24, 0, 0), 116, 116, 20, 0.2)
    for k in range(3): spike(p, ORO, V(110 + k * 95, 0, 118), V(80 + k * 95, 0, 215), 26)
    return p


def X_Pinza():
    """La chela, dal polso (0) alle punte (X 780): il dito fisso fuori (+Y), quello interno verso -Y."""
    p = Pezzo()
    loft(p, MARMO, [V(-50, 0, 0), V(80, 0, 0), V(260, 10, 0), V(400, 20, 0)], [(80, 90), (130, 175), (140, 205), (90, 165)], ref=(0, 0, 1), seg=22, exp=2.6)
    tube(p, ORO, [V(-20, 120, 60), V(180, 190, 80), V(380, 190, 60)], 24, 22, 8, 12)
    occhio(p, (190, 0, 128), 78)
    for y0, y1, y2 in ((130, 215, 60), (-110, -195, -25)):
        pts = spline([V(330, y0, 0), V(480, y1, 0), V(650, (y1 + y2) * 0.62, 0), V(790, y2, 0)], 14)
        loft(p, ORO, pts, np.stack([np.interp(np.linspace(0, 1, 14), (0, 0.4, 1), (78, 62, 10)), np.interp(np.linspace(0, 1, 14), (0, 0.4, 1), (70, 52, 10))], 1), ref=(0, 0, 1), seg=14)
        s = -1 if y0 > 0 else 1
        for k in range(4): q = pts[4 + 2 * k]; spike(p, MARMO, q, q + V(20, s * 85, 0), 24)
    return p


def x_coda(i):
    def fn():   # un segmento lungo 330, dal perno verso -X
        p = Pezzo(); r = 128 - i * 11
        loft(p, ORO2, [V(30, 0, 0), V(-60, 0, 0), V(-260, 0, 0), V(-345, 0, 0)], [(r * 0.6, r * 0.6), (r * 0.9, r * 0.9), (r * 0.9, r * 0.9), (r * 0.6, r * 0.6)], ref=(0, 0, 1), seg=18)
        shell(p, MARMO, (-160, 0, 0), (150, r * 1.12, r * 1.12), (-180, 180), (-88, 88), thick=26, nu=24, nv=14)
        for x in (-40, -280): cyl(p, ORO, V(x - 20, 0, 0), V(x + 20, 0, 0), r * 0.98, r * 0.98, 20, 0.2)
        for sy in (-1, 1): spike(p, ORO, V(-130, sy * r * 0.5, r * 0.9), V(-200, sy * r * 0.8, r * 1.75), 24)
        return p
    return fn


def X_Pungiglione():
    """Dal perno verso -X; la punta piega verso +Z, che a coda arrotolata e' in giu'."""
    p = Pezzo()
    ball(p, LUCEO, (-140, 0, 0), V(150, 118, 118), seg=22, ring=14)
    for k in range(4):   # la gabbia d'oro attorno alla luce
        R = rot(0, 0, 45 + 90 * k); tube(p, ORO, [R @ V(10, 0, 60), R @ V(-140, 0, 138), R @ V(-290, 0, 60)], 22, 18, 8, 14)
    tube(p, ORO, [V(-260, 0, 0), V(-400, 0, 15), V(-520, 0, 90), V(-570, 0, 200)], 72, 8, 14, 18)
    return p


def X_Femore():
    p = Pezzo()
    loft(p, MARMO, [V(-40, 0, 0), V(80, 0, 0), V(320, 0, 0), V(490, 0, 0)], [(62, 56), (88, 70), (66, 56), (50, 46)], ref=(0, 0, 1), seg=14)
    for x in (30, 440): cyl(p, ORO, V(x - 18, 0, 0), V(x + 18, 0, 0), 76, 76, 16, 0.2)
    spike(p, ORO, V(400, 0, 50), V(520, 0, 190), 30)
    return p


def X_Zampa():
    p = Pezzo()
    loft(p, ORO2, [V(-30, 0, 0), V(80, 0, 0), V(420, 0, 0), V(700, 0, 0)], [(50, 46), (62, 54), (44, 40), (28, 26)], ref=(0, 0, 1), seg=14)
    loft(p, MARMO, [V(20, 0, 34), V(220, 0, 44), V(460, 0, 28)], [(24, 38), (30, 46), (14, 26)], ref=(0, 0, 1), seg=12)
    cyl(p, ORO, V(470, 0, 0), V(505, 0, 0), 56, 56, 16, 0.2)
    spike(p, ORO, V(660, 0, 0), V(820, 0, 0), 34)
    return p


# --- M8 il MILLEPIEDI D'OSSA (Ossario): vertebre, costole-zampe e carne viva. Stessa strada del verme
OSSO = Mat((0.72, 0.65, 0.5), 0.65, 0.0, edge=(0.9, 0.85, 0.7), var=0.2)
OSSO2 = Mat((0.42, 0.34, 0.24), 0.75, 0.0, var=0.25)
VIVA = Mat((0.5, 0.05, 0.06), 0.3, 0.0, var=0.3)
VENA = Mat((0.95, 0.12, 0.14), 0.3, 0.0, glow=0.45)
SACCA = Mat((0.7, 1.0, 0.25), 0.25, 0.0, glow=0.85)


def O_Testa():
    """Un cranio lungo; la bocca si apre sotto (la mandibola a parte), la gola accesa di verde."""
    p = Pezzo()
    loft(p, OSSO, spline([V(-160, 0, 0), V(120, 0, 90), V(420, 0, 130), V(680, 0, 60), V(880, 0, -10)], 18), np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.3, 0.6, 1), a) for a in ((330, 380, 250, 80), (340, 450, 300, 130))], 1), ref=(0, 0, 1), seg=32, exp=2.3)
    ball(p, VIVA, (260, 0, -140), V(330, 270, 130), seg=22, ring=14)
    ball(p, SACCA, (270, 0, -190), V(160, 180, 135), seg=22, ring=14)
    for sy in (-1, 1):
        ball(p, IB.M["pupilla"], (480, sy * 265, 200), V(120, 90, 105), seg=18, ring=12)     # le orbite, con dentro una fiammella
        ball(p, SACCA, (520, sy * 300, 200), V(48, 40, 48), seg=12, ring=8)
        for k in range(3): ball(p, IB.M["pupilla"], (250 - k * 130, sy * (375 - k * 15), 215 - k * 30), V(52, 36, 46), seg=12, ring=8)
        tube(p, OSSO2, [V(560, sy * 260, 120), V(330, sy * 440, 60), V(60, sy * 470, 10)], 56, 40, 12, 16)   # lo zigomo
        # le tenaglie ai lati
        tube(p, OSSO, [V(180, sy * 430, -90), V(520, sy * 700, -140), V(880, sy * 620, -160), V(1090, sy * 260, -170)], 92, 16, 14, 24)
        for k in range(4): spike(p, OSSO, V(620 + k * 105, sy * (690 - k * 75), -150), V(610 + k * 110, sy * (560 - k * 80), -160), 36)
        for k in range(8): spike(p, DENTE, V(330 + k * 68, sy * (280 - k * 20), -60 + k * 2), V(345 + k * 68, sy * (268 - k * 20), -220 + k * 8), 34)
        for k in range(3): spike(p, OSSO, V(40 - k * 60, sy * (170 + k * 110), 390 - k * 70), V(-420 - k * 60, sy * (300 + k * 210), 720 - k * 160), 78)
    for k in range(5): spike(p, OSSO2, V(560 - k * 140, 0, 240 + (60 if 0 < k < 4 else 20)), V(440 - k * 150, 0, 430 + k * 45), 48)
    return p


def O_Mandibola():
    p = Pezzo()
    for sy in (-1, 1):
        tube(p, OSSO, [V(-60, sy * 260, 20), V(220, sy * 270, -60), V(520, sy * 170, -40), V(740, sy * 30, 10)], 82, 54, 14, 18)
        for k in range(6): spike(p, DENTE, V(230 + k * 88, sy * (255 - k * 38), 0), V(250 + k * 88, sy * (246 - k * 38), 165 - k * 5), 32)
    loft(p, VIVA, [V(-20, 0, 0), V(250, 0, -40), V(600, 0, -20)], [(46, 230), (52, 220), (30, 70)], ref=(0, 0, 1), seg=20, exp=2.4)
    for k in range(4): tube(p, VENA, [V(20 + k * 120, -170 + k * 22, 12), V(60 + k * 120, 0, 24), V(20 + k * 120, 170 - k * 22, 12)], 13, 13, 6, 8)
    return p


def O_Anello():
    """Una vertebra di 6 m: il nucleo di carne, la schiena d'osso, tre paia di costole che sono zampe."""
    p = Pezzo()
    loft(p, VIVA, [V(-340, 0, 0), V(-200, 0, 0), V(150, 0, 0), V(330, 0, 0)], [(230, 230), (300, 300), (300, 300), (225, 225)], ref=(0, 0, 1), seg=28)
    rng = np.random.RandomState(8)
    for k in range(7):   # le vene che pulsano
        a = 2 * PI * k / 7; tube(p, VENA, [V(x, math.cos(a + rng.uniform(-0.2, 0.2)) * r, math.sin(a + rng.uniform(-0.2, 0.2)) * r) for x, r in ((-300, 262), (-100, 306), (120, 306), (300, 250))], 20, 16, 8, 16)
    loft(p, OSSO, [V(-290, 0, 270), V(-60, 0, 330), V(200, 0, 330), V(310, 0, 270)], [(70, 170), (100, 250), (95, 240), (60, 150)], ref=(0, 0, 1), seg=20, exp=2.4)
    loft(p, OSSO, [V(140, 0, 380), V(-60, 0, 560), V(-330, 0, 720)], [(150, 48), (100, 40), (24, 14)], ref=V(1, 0, 0.6), seg=14, exp=2.6)
    for sy in (-1, 1):
        for x in (190, -10, -210):
            pts = [V(x, sy * 150, 330), V(x - 10, sy * 440, 210), V(x - 30, sy * 500, -90), V(x - 60, sy * 330, -380)]
            tube(p, OSSO, pts, 60, 30, 12, 20)
            spike(p, OSSO2, V(x - 58, sy * 340, -365), V(x - 20, sy * 480, -640), 44)
        spike(p, OSSO, V(40, sy * 230, 340), V(-190, sy * 420, 560), 46)
    ball(p, SACCA, (0, 0, -290), V(150, 105, 70), seg=16, ring=10)        # le uova sotto la pancia
    return p


def O_Coda():
    p = Pezzo()
    loft(p, VIVA, [V(320, 0, 0), V(80, 0, 0), V(-400, 0, 0), V(-760, 0, 0)], [(225, 225), (270, 270), (170, 170), (50, 50)], ref=(0, 0, 1), seg=24)
    for k in range(6):
        x = 210 - k * 170; r = 300 - k * 38
        loft(p, OSSO, [V(x + 80, 0, r * 0.75), V(x, 0, r), V(x - 90, 0, r * 0.75)], [(34, r * 0.5), (56, r * 0.72), (28, r * 0.45)], ref=(0, 0, 1), seg=14, exp=2.6)
        spike(p, OSSO, V(x, 0, r), V(x - 160, 0, r + 230 - k * 18), 44)
        for sy in (-1, 1): tube(p, OSSO, [V(x, sy * r * 0.4, r * 0.9), V(x - 20, sy * r * 1.35, r * 0.3), V(x - 50, sy * r * 1.2, -r * 0.9)], 42, 14, 10, 14)
    for sy in (-1, 1): tube(p, OSSO, [V(-690, sy * 30, 0), V(-960, sy * 300, 60), V(-1330, sy * 210, 40)], 70, 10, 12, 18)
    return p


C.GR.update({"M0": 34.0, "M3": 34.0, "M8": 50.0})
C.DENTRO.update({"M0": ((0.12, 0.1, 0.1), 0.05), "M3": ((0.9, 0.6, 0.2), 0.25), "M8": ((0.5, 0.05, 0.06), 0.05)})
C.PEZZI["M0"] = {"Torace": (H_Torace, [((450, 0, -60), 125)]), "Ventre": (H_Ventre, ()), "Testa": (H_Testa, [((440, 0, 134), 82)]), "Mandibola": (H_Mandibola, ()),
                 "Coscia": (H_Coscia, ()), "Zampa": (H_Zampa, ()), **{"Coda%d" % (i + 1): (h_coda(i), ()) for i in range(4)}}
C.PEZZI["M3"] = {"Torace": (X_Torace, ()), "Ventre": (X_Ventre, [((-190, 0, 300), 105)]), "Testa": (X_Testa, ()), "Braccio": (X_Braccio, ()), "Pinza": (X_Pinza, ()),
                 "Femore": (X_Femore, ()), "Zampa": (X_Zampa, ()), "Pungiglione": (X_Pungiglione, [((-140, 0, 0), 135)]), **{"Coda%d" % (i + 1): (x_coda(i), ()) for i in range(5)}}
C.PEZZI["M8"] = {"Testa": (O_Testa, [((280, 0, -210), 170)]), "Mandibola": (O_Mandibola, ()), "Anello": (O_Anello, ()), "Coda": (O_Coda, ())}


# (Claude di Simo) i dettagli nuovi dei dieci mostri
import mostri_ricchi
mostri_ricchi.applica(globals())
# (Claude di Manu) i cinque mostri usciti dalla trama: M10..M14
import mostri_trama
mostri_trama.applica(globals())


def ossa(H, F, A, B, piega):
    """Due ossa da H a F: gli assi (X lungo l'osso, Z verso la piega)."""
    D = F - H; L = min(np.linalg.norm(D), (A + B) * 0.998); D = unit(D); N = unit(V(*piega) - D * np.dot(V(*piega), D))
    c = (A * A + L * L - B * B) / (2 * A * L); X = D * c + N * math.sqrt(max(0, 1 - c * c)); k = H + X * A; X2 = unit(F - k)
    def base(X, Zv):
        Z = unit(V(*Zv) - X * np.dot(V(*Zv), X)); return np.stack([X, np.cross(Z, X), Z], 1)
    return k, X, X2, base


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["M1", "M2", "M4", "M5", "M6", "M7", "M9", "M0", "M3", "M8"]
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
        if f in ("M1", "M9", "M8", "M10"):
            # in piedi: un arco che esce dalla sabbia
            pts = spline([V(-900, 0, -500), V(-700, 0, 900), V(-300, 0, 2100), V(700, 0, 2700)], 60)
            L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
            def at(s):
                q = V(*[np.interp(s, L, pts[:, i]) for i in range(3)]); d = unit(V(*[np.interp(min(s + 40, L[-1]), L, pts[:, i]) - np.interp(min(s + 40, L[-1]) - 80, L, pts[:, i]) for i in range(3)]))
                return q, rot(math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])), 0)
            q, R = at(L[-1]); m("Testa", q, R)
            if f != "M1": m("Mandibola", q + R @ V(150, 0, -260), R @ rot(-34, 0, 0))
            else:
              for k in range(4):
                Rk = R @ rot(0, 0, 90 * k + 45); m("Petalo", q + Rk @ V(430, 0, 430), Rk @ rot(38, 0, 0))
            for k in range(6): q, R = at(L[-1] - 350 - 600 * k); m("Anello", q, R @ rot(0, 0, 12 * k if f == "M1" else 0))
            m("Coda", (900, 1700, 300), rot(-25, 60, 0))
            see, dist = (0, 0, 1500), 7500
        elif f in ("M4", "M7", "M13"):
            m("Bacino", (0, 0, 760)); Rb = rot(-12, 0, 0); b = V(0, 0, 840); m("Busto", b, Rb); m("Testa", b + Rb @ V(200, 0, 700), rot(-4, 0, 0))
            for sy in (-1, 1):
                r = rot(12, 0, 0); h = V(0, sy * 200, 740); m("Coscia", h, r, sy < 0); k = h + r @ V(0, 0, -380); m("Stinco", k, rot(-8, 0, 0), sy < 0)
                r = rot(18, 0, sy * -16); h = b + Rb @ V(40, sy * 520, 560); m("Braccio", h, r, sy < 0); k = h + r @ V(0, 0, -430); m("Avambraccio", k, rot(42, 0, sy * 6), sy < 0)
            see, dist = (0, 0, 950), 4300
        elif f in ("M2", "M12"):
            m("Corpo", (0, 0, 0)); m("Testa", (540, 0, 40), rot(-8, 0, 0)); m("Mandibola", (610, 0, -30), rot(-30, 0, 0))
            q = V(-600, 0, 0)
            for i in range(3): r = rot(4 + 6 * i, 8 * i, 0); m("Coda%d" % (i + 1), q, r); q = q + r @ V(-410, 0, 0)
            for sy in (-1, 1):
                r = rot(0, 0, -sy * 18); h = V(180, sy * 230, 60); m("Ala1", h, r, sy < 0); m("Ala2", h + r @ V(-20, sy * 780, 0), rot(0, 0, sy * 8), sy < 0)
            see, dist = (-250, 0, 0), 6400
        elif f == "M0":
            H = 560; m("Torace", (0, 0, H)); m("Ventre", (-330, 0, H)); hd = rot(-6, 0, 0); m("Testa", (400, 0, H + 30), hd); m("Mandibola", V(400, 0, H + 30) + hd @ V(70, 0, -75), hd @ rot(-22, 0, 0))
            q = V(-1110, 0, H - 10)
            for i in range(4): r = rot(-14 + 12 * i, 10 + 9 * i, 0); m("Coda%d" % (i + 1), q, r); q = q + r @ V(-430, 0, 0)
            for x, fx, pz_ in ((230, 330, -1), (-640, -700, 1)):
                for sy in (-1, 1):
                    h = V(x, sy * 215, H - 20); k, X, X2, base = ossa(h, V(fx, sy * 270, 0), 320, 395, (pz_, 0, 0.1)); m("Coscia", h, base(X, (1, 0, 0)), sy < 0); m("Zampa", k, base(X2, (1, 0, 0)), sy < 0)
            see, dist = (-350, 0, 450), 5400
        elif f in ("M3", "M11"):
            H = 420; m("Torace", (0, 0, H)); m("Ventre", (-300, 0, H + 10)); m("Testa", (390, 0, H + 10))
            q = V(-300 - 560, 0, H + 50)
            for i, a in enumerate((-35, -65, -95, -125, -150)): r = rot(a, 0, 0); m("Coda%d" % (i + 1), q, r); q = q + r @ V(-330, 0, 0)
            m("Pungiglione", q, rot(-172, 0, 0))
            for sy in (-1, 1):
                h = V(290, sy * 230, H); r = rot(6, sy * 42, 0); m("Braccio", h, r, sy < 0); m("Pinza", h + r @ V(440, 0, 0), rot(-6, -sy * 12, 0), sy < 0)
                for x, fx in ((170, 560), (20, 160), (-130, -300), (-260, -760)):
                    h = V(x, sy * 250, H - 30); k, X, X2, base = ossa(h, V(fx, sy * 1080, 0), 480, 820, (0, sy * 0.25, 1)); m("Femore", h, base(X, (0, 0, 1)), sy < 0); m("Zampa", k, base(X2, (0, sy, 0.3)), sy < 0)
            see, dist = (-150, 0, 600), 5600
        elif f in ("M5", "M14"):
            H = 430; m("Torace", (0, 0, H)); m("Addome", (-290, 0, H + 30), rot(-8, 0, 0)); m("Testa", (330, 0, H + 40), rot(-6, 0, 0))
            for sy in (-1, 1):
                m("Mandibola", (330 + 250, sy * 80, H - 20), rot(-6, 0, 0), sy < 0)
                h = V(240, sy * 190, H + 60); r = rot(48, sy * 24, 0); m("Braccio", h, r, sy < 0); m("Falce", h + r @ V(420, 0, 0), rot(-14, sy * 6, 0), sy < 0)
                for x, fx in ((180, 640), (-20, -60), (-220, -760)):
                    h = V(x, sy * 180, H - 40); F = V(fx, sy * 850, 0); D = F - h; L = np.linalg.norm(D); D = D / L; N = unit(V(0, 0, 1) - D * D[2])
                    c = (480 ** 2 + L ** 2 - 820 ** 2) / (2 * 480 * L); X = D * c + N * math.sqrt(1 - c * c); k = h + X * 480
                    for n, at, X in (("Femore", h, X), ("Zampa", k, unit(F - k))):
                        Z = unit(V(0, 0, 1) - X * X[2]); Y = np.cross(Z, X); m(n, at, np.stack([X, Y, Z], 1), sy < 0)
            see, dist = (-250, 0, 450), 5200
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

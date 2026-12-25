# EYE IN THE SKY - (Claude di Simo) I VEICOLI DELLE FAZIONI (Terra/EyeVehicle.cpp FactionLook), uno stile per fazione (rif. 04, 05).
#   CAR_<F>_Scafo    il carro: scafo, cingoli, ruote (origine a terra, al centro; lungo X)
#   CAR_<F>_Torretta la torretta (origine sul perno, z 132 dello scafo)
#   CAR_<F>_Cannone  la canna (origine sul mantelletto; la bocca a x ~430)
#   CAR_<F>_Jeep     la jeep corazzata senza ruote (le ruote restano quelle del gioco; origine a terra)
#   R = carne e metallo rosso a scaglie con le vene, l'occhio sulla torretta, cannone doppio, punte sui cingoli (rif. 05)
#   O = marmo bianco e fregi d'oro, l'occhio d'oro, canna lunga con gli anelli (le ali, l'astrolabio e i cannoni sospesi li monta il gioco, rif. 04)
#   V = chitina verde a segmenti, otto occhi verdi, la mitragliatrice a sei canne (le zampe di ragno le monta il gioco)
# Uso: blender -b --factory-startup --python Tools/veicoli_blender.py -- foto|fbx <cartella> [R O V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
ST, A, strip, flair, veins = GB.ST, GB.A, GB.strip, GB.flair, GB.veins


def wheel_y(p, f, c, r, w, hub=True):
    """Una ruota (asse Y): gomma scura, cerchione, mozzo acceso."""
    s = ST[f]; c = V(*c)
    cyl(p, M["ferro"] if f != "O" else NERO_G, c - V(0, w / 2, 0), c + V(0, w / 2, 0), r, r, 20, 0.25)
    sy = 1 if c[1] > 0 else -1
    cyl(p, s["trim"], c + V(0, sy * w / 2, 0), c + V(0, sy * (w / 2 + 4), 0), r * 0.7, r * 0.55, 16, 0.3)
    if hub:
        cyl(p, s["glow"], c + V(0, sy * (w / 2 + 4), 0), c + V(0, sy * (w / 2 + 6), 0), r * 0.22, r * 0.22, 10, 0.2)


NERO_G = GB.NERO


def tracks(p, f):
    """I cingoli coi denti, le ruote portanti, il pignone davanti."""
    s = ST[f]
    for sy in (-1, 1):
        y = sy * 150
        loft(p, GB.NERO, [V(-345, y, 46), V(-300, y, 10), V(300, y, 10), V(350, y, 50), V(300, y, 86), V(-300, y, 86), V(-345, y, 46)],
             [(36, 34)] * 7, ref=(0, 1, 0), seg=4, exp=6.0)
        for t in range(-15, 16):
            box(p, M["ferro"], (t * 21, y, 4), (9, 68, 6), bev=0.3)
            box(p, M["ferro"], (t * 21, y, 90), (9, 68, 6), bev=0.3)
        for i in range(6):
            wheel_y(p, f, (-250 + i * 100, sy * 186, 38), 32, 16, hub=(f != "R"))
        wheel_y(p, f, (330, sy * 186, 50), 30, 16)
        wheel_y(p, f, (-330, sy * 186, 50), 30, 16)


def Scafo(f):
    p = Pezzo(); s = ST[f]
    tracks(p, f)
    A(p, f, (-20, 0, 96), (600, 240, 80), mat="under" if f != "O" else "main", bev=0.12)        # lo scafo
    A(p, f, (300, 0, 100), (90, 240, 56), R=rot(-28, 0, 0), bev=0.15)                           # la piastra davanti
    A(p, f, (-270, 0, 140), (110, 220, 14), mat="joint")                                         # la grata del motore
    for g in range(-4, 5):
        strip(p, f, (-270, g * 24, 148), (100, 4, 3))
    for sy in (-1, 1):
        if f == "R":
            # le scaglie di carne sul parafango, le vene, le punte davanti ai cingoli
            for i in range(9):
                for j in range(2):
                    A(p, f, (-280 + i * 70 + j * 35, sy * 190, 100 - j * 34), (66, 16, 40), R=rot(0, 0, sy * (8 + j * 6)), taper=0.7, bev=0.3)
            veins(p, f, [(-300, sy * 200, 120), (-150, sy * 202, 90), (0, sy * 200, 118), (150, sy * 202, 86), (300, sy * 198, 112)], 4)
            for i in range(5):
                IB.spike(p, M["ferro"], V(350, sy * (120 + i * 16), 40), V(420, sy * (124 + i * 18), 24), 10)
            for i in range(6):
                IB.spike(p, M["ferro"], V(-250 + i * 100, sy * 196, 66), V(-250 + i * 100, sy * 226, 50), 8)
        elif f == "O":
            A(p, f, (0, sy * 190, 94), (640, 16, 74), taper=0.95)
            strip(p, f, (0, sy * 200, 128), (640, 6, 6)); strip(p, f, (0, sy * 200, 60), (640, 6, 6))
            for i in range(4):
                flair(p, f, (-200 + i * 140, sy * 200, 96), (0, sy, 0))
                strip(p, f, (-200 + i * 140, sy * 200, 96), (4, 4, 60))
        else:
            for i in range(7):
                A(p, f, (-270 + i * 90, sy * 188, 96), (84, 18, 78), R=rot(0, -sy * 8, sy * 10), taper=0.65, bev=0.3)
                IB.spike(p, ST[f]["bone"], V(-270 + i * 90, sy * 198, 130), V(-280 + i * 90, sy * 222, 170), 8)
            for i in range(5):
                flair(p, f, (-220 + i * 110, sy * 200, 70), (0, sy, 0))
    if f == "R":
        IB.eye(p, (340, 0, 110), 26, slit=True)
        for k in range(4):
            A(p, f, (-180 + k * 110, 0, 140), (100, 200, 16), R=rot(4, 0, 0), taper=0.8)
        veins(p, f, [(250, -90, 134), (100, -60, 140), (-50, -90, 142), (-200, -60, 140)], 3.5)
        veins(p, f, [(250, 90, 134), (100, 60, 140), (-50, 90, 142), (-200, 60, 140)], 3.5)
    elif f == "O":
        strip(p, f, (0, 0, 137), (580, 240, 4))
        A(p, f, (0, 0, 140), (560, 220, 8))
        flair(p, f, (330, 0, 112), (1, 0, 0.6))
        for sy in (-1, 1):
            box(p, M["luce"], (346, sy * 90, 118), (6, 30, 16), bev=0.3)
    else:
        for k in range(5):
            A(p, f, (-220 + k * 105, 0, 142), (96, 210, 18), R=rot(-8, 0, 0), taper=0.7)
            flair(p, f, (-180 + k * 105, 0, 152), (0, 0, 1))
        for sy in (-1, 1):
            ball(p, M["vlux"], (346, sy * 60, 116), 14, seg=12, ring=8)
            ball(p, M["vlux"], (340, sy * 100, 108), 9, seg=10, ring=6)
    return p


def Torretta(f):
    p = Pezzo(); s = ST[f]
    cyl(p, s["joint"], V(-10, 0, -4), V(-10, 0, 22), 100, 100, 32, 0.2)                           # l'anello
    if f == "R":
        ball(p, s["main"], (-10, 0, 40), V(140, 110, 56), seg=32, ring=14, exp=2.6)
        for k in range(6):
            A(p, f, (-80 + k * 30, 0, 86), (26, 150 - k * 8, 14), R=rot(0, 0, 0), taper=0.7, bev=0.4)
        band_ring(p, M["rosso2"], (112, 0, 46), 52, 26, 22, R=rot(90, 0, 0), seg=48)
        IB.eye(p, (106, 0, 46), 42, slit=True)                                                    # L'OCCHIO
        for sy in (-1, 1):
            veins(p, f, [(90, sy * 50, 80), (20, sy * 90, 70), (-80, sy * 100, 60), (-130, sy * 60, 70)], 4)
            for k in range(3):
                cyl(p, M["ferro"], V(-60 + k * 30, sy * 108, 56), V(-60 + k * 30, sy * 136, 74), 9, 9, 10)   # i lanciafumogeni
        for k in range(3):
            IB.spike(p, M["ferro"], V(-110 + k * 20, 0, 84), V(-150 + k * 20, 0, 160 - k * 20), 14)
        A(p, f, (-60, 70, 104), (40, 30, 26), mat="joint")                                         # la mitragliatrice in cima
        cyl(p, M["ferro"], V(-40, 70, 110), V(40, 70, 110), 5, 5, 10)
    elif f == "O":
        A(p, f, (-10, 0, 52), (260, 210, 92), taper=0.72, bev=0.18)
        A(p, f, (-150, 0, 46), (60, 180, 52), bev=0.2)
        A(p, f, (-30, 0, 106), (120, 120, 24), taper=0.8)
        strip(p, f, (-10, 0, 96), (250, 206, 5)); strip(p, f, (-10, 0, 14), (250, 202, 5))
        for sy in (-1, 1):
            flair(p, f, (-20, sy * 102, 48), (0, sy, 0))
            box(p, M["oro"], (-20, sy * 103, 48), (60, 3, 34), bev=0.3, taper=0.4)
            box(p, M["azzurro"], (-70, sy * 60, 96), (16, 10, 4), bev=0.3)
        IB.spike(p, M["oro"], V(-70, -40, 90), V(-70, -40, 190), 4)
    else:
        ball(p, ST[f]["main"], (-10, 0, 40), V(130, 110, 60), seg=32, ring=14)
        shell(p, M["chitina2"], (-10, 0, 44), (136, 116, 64), (-180, 180), (62, 90), thick=6, trim=GB.VERDE, trim_r=2)
        for (x, y, z, r) in ((112, -18, 52, 16), (112, 18, 52, 16), (118, -8, 30, 10), (118, 8, 30, 10), (96, -46, 70, 11), (96, 46, 70, 11), (84, -64, 44, 8), (84, 64, 44, 8)):
            ball(p, M["vlux"], (x, y, z), r, seg=14, ring=8)
        for sy in (-1, 1):
            tube(p, M["chitina"], [V(100, sy * 30, 14), V(136, sy * 36, -4), V(150, sy * 16, -30)], 14, 4, 8, 8)
        for k in range(4):
            IB.spike(p, M["osso"], V(-70 + k * 25, 0, 96), V(-80 + k * 25, 0, 140), 10)
    return p


def Cannone(f):
    p = Pezzo(); s = ST[f]
    A(p, f, (10, 0, 0), (44, 80, 50), mat="main")                                                  # il mantelletto
    if f == "R":
        for sy in (-1, 1):
            cyl(p, M["ferro"], V(20, sy * 20, 0), V(420, sy * 20, 0), 12, 11, 16)
            cyl(p, s["main"], V(30, sy * 20, 0), V(200, sy * 20, 0), 19, 16, 16)
            for k in range(5):
                cyl(p, M["ferro"], V(220 + k * 10, sy * 20, 0), V(225 + k * 10, sy * 20, 0), 15, 15, 14)
            cyl(p, M["ferro"], V(390, sy * 20, 0), V(436, sy * 20, 0), 17, 17, 14)
            for k in range(4):
                box(p, GB.NERO, (400 + k * 9, sy * 20, 0), (4, 36, 8), bev=0.3)
            veins(p, f, [(40, sy * 34, 8), (120, sy * 30, 14), (200, sy * 34, 6)], 3)
    elif f == "O":
        cyl(p, M["marmo"], V(20, 0, 0), V(420, 0, 0), 15, 12, 18)
        for k, x in enumerate((70, 160, 250, 340)):
            band_ring(p, M["oro"], (x, 0, 0), 18 - k, 10, 6, R=rot(0, 90, 90), seg=32)
        cyl(p, M["marmo"], V(380, 0, 0), V(440, 0, 0), 20, 20, 18)
        for k in range(3):
            box(p, M["luce"], (400 + k * 14, 0, 0), (5, 42, 10), bev=0.3)
        cyl(p, M["luce"], V(440, 0, 0), V(442, 0, 0), 11, 11, 12)
    else:
        # LA MITRAGLIATRICE A SEI CANNE (il gioco la fa girare)
        cyl(p, GB.NERO, V(20, 0, 0), V(120, 0, 0), 34, 34, 20)
        for k in range(6):
            a = 2 * math.pi * k / 6
            q = V(0, math.cos(a) * 18, math.sin(a) * 18)
            cyl(p, M["ferro"], V(110, 0, 0) + q, V(400, 0, 0) + q, 7, 7, 10)
        for x in (180, 300, 392):
            cyl(p, GB.VERDE, V(x, 0, 0), V(x + 12, 0, 0), 30, 30, 18)
        tube(p, M["ferro"], [V(60, 0, -34), V(40, 30, -60), V(-20, 40, -50)], 6, 6, 6, 12)
    return p


def Jeep(f):
    p = Pezzo(); s = ST[f]
    A(p, f, (0, 0, 54), (390, 150, 22), mat="joint")                                              # il telaio
    A(p, f, (-40, 0, 84), (300, 168, 40), mat="main", bev=0.18)                                   # la vasca
    A(p, f, (140, 0, 90), (110, 150, 38), taper=0.8, bev=0.2)                                     # il cofano
    for sy in (-1, 1):
        for x in (125, -125):
            A(p, f, (x, sy * 84, 84), (100, 36, 12), R=rot(0, 0, sy * 8), bev=0.3)               # i parafanghi
        cyl(p, GB.NERO, V(-75, sy * 78, 92), V(-75, sy * 78, 164), 4, 4, 8)                       # il roll-bar
        A(p, f, (-15, sy * 40, 94), (52, 50, 14), mat="under", bev=0.35)                          # i sedili
        A(p, f, (-42, sy * 40, 122), (10, 48, 52), R=rot(-10, 0, 0), mat="under", bev=0.35)
    cyl(p, GB.NERO, V(-75, -78, 164), V(-75, 78, 164), 4, 4, 8)
    A(p, f, (62, 0, 112), (24, 160, 22), mat="joint")                                              # il cruscotto
    A(p, f, (200, 0, 80), (10, 140, 50), mat="joint")                                              # la griglia
    if f == "R":
        for k in range(5):
            IB.spike(p, M["ferro"], V(204, -60 + k * 30, 62), V(260, -66 + k * 33, 56), 9)        # il rostro
        IB.eye(p, (206, 0, 96), 16)
        veins(p, f, [(180, -70, 100), (60, -80, 100), (-100, -84, 102), (-190, -70, 96)], 3)
        veins(p, f, [(180, 70, 100), (60, 80, 100), (-100, 84, 102), (-190, 70, 96)], 3)
        for k in range(3):
            IB.spike(p, M["ferro"], V(-120 + k * 50, 0, 106), V(-130 + k * 50, 0, 150), 8)
    elif f == "O":
        strip(p, f, (-40, 0, 105), (302, 170, 4)); strip(p, f, (140, 0, 110), (108, 6, 4))
        flair(p, f, (204, 0, 96))
        for sy in (-1, 1):
            box(p, M["oro"], (-190, sy * 70, 140), (80, 6, 90), R=rot(-30, 0, sy * -20), bev=0.3, taper=0.3)   # le pinne ad ala
            box(p, M["luce"], (-188, sy * 74, 140), (70, 2, 70), R=rot(-30, 0, sy * -20), bev=0.3, taper=0.3)
            box(p, M["luce"], (204, sy * 55, 98), (6, 26, 10), bev=0.3)
    else:
        for k in range(4):
            A(p, f, (-150 + k * 60, 0, 110), (54, 170, 14), R=rot(-10, 0, 0), taper=0.7)
        for sy in (-1, 1):
            tube(p, M["chitina"], [V(20, sy * 80, 100), V(-30, sy * 110, 190), V(-120, sy * 90, 200), V(-200, sy * 70, 110)], 7, 5, 8, 14)   # zampe di ragno come roll-bar
            for k in range(3):
                ball(p, M["vlux"], (204, sy * (20 + k * 22), 96 - k * 6), 8 - k, seg=10, ring=6)
            IB.spike(p, M["osso"], V(-30, sy * 110, 190), V(-30, sy * 140, 230), 6)
    return p


# --- (Claude di Manu) L'AUTO DELLA GENTE (CAR_C_Auto, la vernice la da' il gioco) e la ruota di auto e jeep (CAR_C_Ruota: asse Y, raggio 38)
VERNICE = Mat((0.62, 0.62, 0.62), 0.3, 0.45, tint=1.0, edge=(0.25, 0.24, 0.23), var=0.1, groove=0.5)
CROMO = Mat((0.62, 0.62, 0.6), 0.16, 1.0, edge=(0.8, 0.8, 0.78), var=0.06)
GOMMA = Mat((0.025, 0.025, 0.027), 0.85, 0.0, var=0.12)
PELLE = Mat((0.2, 0.13, 0.08), 0.6, 0.0, edge=(0.3, 0.2, 0.13), var=0.15)
SCURO = Mat((0.03, 0.03, 0.032), 0.55, 0.2, var=0.1)
FANALE = Mat((0.7, 0.04, 0.03), 0.2, 0.0, glow=0.35)


def Auto(f):
    p = Pezzo()
    # la carrozzeria: una scatola morbida, piu' stretta e bassa sul muso e in coda
    xs = [-222, -214, -190, -140, -60, 40, 100, 150, 195, 216, 223]
    hh = [12, 19, 24, 27, 28, 28, 27, 25, 22, 17, 10]
    ww = [70, 82, 88, 90, 91, 91, 90, 88, 85, 78, 66]
    loft(p, VERNICE, [V(x, 0, 62) for x in xs], list(zip(hh, ww)), ref=(0, 0, 1), seg=40, exp=5.0)
    loft(p, SCURO, [V(x, 0, 34) for x in (-205, -100, 0, 100, 205)], [(6, 78)] * 5, ref=(0, 0, 1), seg=16, exp=6.0)
    loft(p, VERNICE, [V(82, 0, 88), V(110, 0, 90), V(150, 0, 88), V(190, 0, 83), V(212, 0, 76)], [(9, 80), (11, 80), (10, 78), (8, 74), (3, 64)], ref=(0, 0, 1), seg=32, exp=4.0)   # il cofano
    for sy in (-1, 1):
        tube(p, VERNICE, [V(95, sy * 34, 99), V(150, sy * 32, 97), V(200, sy * 28, 88)], 2.6, 1.4, 8, 12)     # le nervature
    loft(p, VERNICE, [V(-214, 0, 78), V(-195, 0, 86), V(-160, 0, 89), V(-132, 0, 90)], [(3, 66), (8, 76), (10, 80), (10, 80)], ref=(0, 0, 1), seg=32, exp=4.0)   # il baule
    loft(p, VERNICE, [V(-124, 0, 150), V(-112, 0, 155), V(-60, 0, 159), V(0, 0, 159), V(50, 0, 155), V(64, 0, 151)], [(2, 66), (4, 72), (5, 76), (5, 76), (4, 72), (2, 66)], ref=(0, 0, 1), seg=32, exp=4.0)   # il tetto
    for sy in (-1, 1):
        for P in ([V(110, sy * 80, 92), V(86, sy * 77, 124), V(58, sy * 70, 153)], [V(-34, sy * 86, 86), V(-36, sy * 82, 122), V(-38, sy * 73, 156)], [V(-152, sy * 80, 92), V(-136, sy * 77, 122), V(-116, sy * 69, 152)]):
            tube(p, VERNICE, P, 4.6, 4.0, 10, 10)
        tube(p, CROMO, [V(108, sy * 86, 90), V(0, sy * 90, 90.5), V(-150, sy * 86, 90)], 1.5, 1.5, 6, 16)       # il filo cromato
        for x in (140, -140):
            tube(p, VERNICE, [V(x + math.cos(a) * 45, sy * 89, 34 + math.sin(a) * 45) for a in np.linspace(0.02, math.pi - 0.02, 13)], 5.0, 5.0, 10, 26)   # l'arco della ruota
            cyl(p, SCURO, V(x, sy * 60, 34), V(x, sy * 91.6, 34), 42, 42, 28, 0.02)
        for x in (60, -36, -112):
            tube(p, SCURO, [V(x, sy * 90.6, 86), V(x, sy * 91.4, 62), V(x, sy * 90.2, 42)], 0.9, 0.9, 5, 8)      # le fughe delle porte
        for x in (-22, -98):
            box(p, CROMO, (x, sy * 92.5, 78), (16, 3, 3.4), bev=0.4)                                              # le maniglie
        ball(p, VERNICE, (84, sy * 98, 103), (6, 11, 7), seg=16, ring=10); box(p, CROMO, (78.5, sy * 98, 103), (1.4, 17, 10), bev=0.3)
        tube(p, SCURO, [V(88, sy * 84, 98), V(85, sy * 94, 101)], 1.8, 1.8, 6, 4)
        cyl(p, CROMO, V(208, sy * 60, 77), V(220, sy * 60, 77), 17, 16, 28, 0.2)                                  # i fari
        ball(p, FANALE, (-217, sy * 60, 72), (6, 17, 8), seg=16, ring=8, exp=3.0)
        loft(p, PELLE, [V(-48, sy * 40, 88), V(-22, sy * 40, 91), V(6, sy * 40, 90)], [(7, 24), (8, 26), (6, 24)], ref=(0, 0, 1), seg=20, exp=3.5)
        loft(p, PELLE, [V(-44, sy * 40, 92), V(-52, sy * 40, 116), V(-60, sy * 40, 138)], [(6, 25), (7, 25), (5, 20)], ref=(1, 0, 0), seg=20, exp=3.5)
    loft(p, PELLE, [V(-108, y, 100) for y in (-72, 0, 72)], [(10, 22)] * 3, ref=(0, 0, 1), seg=16, exp=3.5)
    loft(p, SCURO, [V(80, y, 97) for y in (-80, -40, 0, 40, 80)], [(7, 14)] * 5, ref=(0, 0, 1), seg=24, exp=5.0)   # il cruscotto, gli strumenti, la radio
    for y in (-50, -30):
        cyl(p, CROMO, V(67, y, 99), V(64.5, y, 99), 6.4, 6.2, 24, 0.2); cyl(p, SCURO, V(66, y, 99), V(64.2, y, 99), 5.2, 5.2, 24, 0.1)
        box(p, FANALE, (64, y, 100.5), (0.8, 0.8, 5), R=rot(0, 0, 35), bev=0.2)
    box(p, CROMO, (65.5, 4, 98), (2, 20, 5), bev=0.25)
    for x in (226, -226):
        loft(p, CROMO, [V(x * 0.955, -92, 54), V(x, -78, 54), V(x * 1.012, 0, 54), V(x, 78, 54), V(x * 0.955, 92, 54)], [(6, 4)] * 5, ref=(0, 0, 1), seg=14, exp=3.0)   # i paraurti
    for k in range(6):
        box(p, CROMO, (221, 0, 66 + k * 4.2), (4, 78 - k * 2, 1.7), bev=0.4)                                       # la griglia
    box(p, CROMO, (-223, 0, 66), (2, 40, 11), bev=0.3)
    cyl(p, CROMO, V(-206, -52, 34), V(-228, -52, 34), 3.6, 3.6, 12)
    return p


def Volante(f):
    """Il volante (asse Z, raggio 18)."""
    p = Pezzo()
    ring_tube(p, SCURO, [V(math.cos(a) * 18, math.sin(a) * 18, 0) for a in np.linspace(0, 2 * math.pi, 40, endpoint=False)], 1.5, 10)
    for a in (0, 120, 240):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        tube(p, CROMO, [V(c * 3, s * 3, -1), V(c * 10, s * 10, -0.6), V(c * 17.4, s * 17.4, 0)], 1.3, 0.9, 8, 8)
    cyl(p, SCURO, V(0, 0, -3), V(0, 0, 1), 4.6, 4.0, 20, 0.3); cyl(p, SCURO, V(0, 0, -26), V(0, 0, -2), 2.2, 2.2, 12)
    return p


def Ruota(f):
    p = Pezzo()
    prof = [(28, 30, 11.5), (31, 34, 12.5)]
    cyl(p, GOMMA, V(0, -12.5, 0), V(0, 12.5, 0), 36.6, 36.6, 40, 0.22)
    for k in range(30):
        a = k / 30.0 * 2 * math.pi
        for sy in (-1, 1):
            box(p, GOMMA, (math.cos(a) * 36.8, sy * 6.2, math.sin(a) * 36.8), (3.2, 10.5, 4.6), R=rot(math.degrees(a), 0, 0), bev=0.25)   # il battistrada
    for sy in (-1, 1):
        cyl(p, CROMO, V(0, sy * 11.8, 0), V(0, sy * 13.4, 0), 25, 23.5, 32, 0.2)
        cyl(p, SCURO, V(0, sy * 12.8, 0), V(0, sy * 13.7, 0), 20.5, 20.5, 32, 0.1)
        for k in range(5):
            a = k / 5.0 * 2 * math.pi
            box(p, CROMO, (math.cos(a) * 12, sy * 13.6, math.sin(a) * 12), (21, 2.4, 6.5), R=rot(math.degrees(a), 0, 0), bev=0.3)
        ball(p, CROMO, (0, sy * 13.6, 0), (6, 2.6, 6), seg=16, ring=8)
    return p


CAT = {}
for _n, _t in (("Auto", 14000), ("Ruota", 4000), ("Volante", 2000)):
    CAT["CAR_C_%s" % _n] = ((lambda n: (lambda: globals()[n]("C")))(_n), _t)
for _f in "ROV":
    for _n, _t in (("Scafo", 16000), ("Torretta", 9000), ("Cannone", 5000), ("Jeep", 9000)):
        CAT["CAR_%s_%s" % (_f, _n)] = ((lambda n, f: (lambda: globals()[n](f)))(_n, _f), _t)
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V"]
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT if k[4] in sc], cart)
        return
    os.makedirs(cart, exist_ok=True)
    if sc == ["C"]:
        IB.metti("CAR_C_Auto", (0, 0, 0))
        for x in (140, -140):
            for y in (-86, 86): IB.metti("CAR_C_Ruota", (x, y, 34))
        for o in IB._obj.values(): o.hide_render = True
        IB.photo(os.path.join(cart, "auto.png"), (0, 0, 80), 900, yaw=35.0, pitch=18, size=(1200, 700), lens=50, sky=(0.35, 0.36, 0.4), samples=24)
        return
    for i, f in enumerate(sc):
        y = (i - (len(sc) - 1) / 2) * 900
        IB.metti("CAR_%s_Scafo" % f, (0, y, 0))
        IB.metti("CAR_%s_Torretta" % f, (10, y, 132))
        IB.metti("CAR_%s_Cannone" % f, (138, y, 170))
        IB.metti("CAR_%s_Jeep" % f, (-700, y, 0))
    for o in IB._obj.values():
        o.hide_render = True
    IB.photo(os.path.join(cart, "veicoli.png"), (-250, 0, 120), 2600, yaw=35.0, pitch=22, size=(1500, 900), lens=40, sky=(0.35, 0.36, 0.4), samples=24)


if __name__ == "__main__":
    main()

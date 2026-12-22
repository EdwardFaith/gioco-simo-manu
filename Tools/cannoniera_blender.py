# EYE IN THE SKY - (Claude di Simo) LA CANNONIERA GUIDABILE DELLE FAZIONI (Terra/EyeVehicleGunship.cpp).
#   CAN_<F>_Scafo   lo scafo, 11 m: origine a terra al centro, muso verso +X, portelloni ai lati a x -40 (ci stanno i passeggeri)
#   CAN_<F>_Mitra   la torretta sotto il muso: origine sul perno, canne verso +X (bocca a x 230)
#   CAN_<F>_Razzi   il lanciarazzi sotto l'ala destra: origine sull'attacco in alto
# Ali, motori e anelli sono quelli dei caccia (VOL_*, INC_O_*). Seguaci: elicottero blindato con l'occhio (rif. 14); Fedeli: scafo di
# marmo con la cupola e gli anelli (rif. 13); Fnord: la mosca cannoniera (rif. 11).
# Uso: blender -b --factory-startup --python Tools/cannoniera_blender.py -- foto|fbx <cartella> [R O V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import velivoli_blender as VB
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
ST, A, strip, flair, veins = GB.ST, GB.A, GB.strip, GB.flair, GB.veins
NERO, SY = GB.NERO, (-1, 1)
lens_eye, wing, flame = VB.lens_eye, VB.wing, VB.flame
VOLCAT = dict(VB.CAT)


def portello(p, f):
    """Il portellone aperto (buio, col bordo e la panca) e la pedana."""
    s = ST[f]
    for sy in SY:
        box(p, NERO, (-40, sy * 122, 205), (230, 24, 140), bev=0.1)
        for z in (128, 282):
            box(p, s["trim"], (-40, sy * 130, z), (256, 26, 16), bev=0.3)
        for x in (-162, 82):
            box(p, s["trim"], (x, sy * 130, 205), (16, 26, 160), bev=0.3)
        box(p, s["glow"], (-40, sy * 138, 272), (170, 6, 6), bev=0.3)
        box(p, M["ferro"], (-40, sy * 150, 112), (240, 50, 9), bev=0.3)


def Scafo(f):
    p = Pezzo(); s = ST[f]
    if f == "R":
        xs = [-560, -430, -300, -150, 40, 200, 330, 430]
        loft(p, M["rosso2"], [V(x, 0, z) for x, z in zip(xs, (262, 250, 226, 206, 202, 196, 180, 168))],
             [(34, 40), (58, 58), (92, 96), (112, 118), (116, 122), (106, 112), (84, 92), (60, 66)], ref=(0, 0, 1), seg=22, exp=3.2)
        lens_eye(p, (436, 0, 170), 58)
        for sy in SY:
            for k in range(3):                                                  # i vetri accesi della cabina
                box(p, M["rlux"], (330 - k * 52, sy * (86 + k * 9), 236 - k * 2), (40, 8, 26), R=rot(0, sy * 10, sy * 14), bev=0.3)
            for k in range(4):
                A(p, f, (320 - k * 170, sy * 62, 302 - (k == 0) * 30 + (k == 3) * 12), (180, 104, 22), R=rot(-4 + (k == 3) * 8, 0, sy * 24), taper=0.74, bev=0.22)
            A(p, f, (190, sy * 116, 190), (170, 24, 120), taper=0.75, bev=0.22)
            A(p, f, (-250, sy * 104, 220), (170, 24, 120), R=rot(0, -sy * 8, 0), taper=0.8, bev=0.22)
            loft(p, M["rosso"], [V(180, sy * 92, 110), V(320, sy * 96, 74), V(430, sy * 70, 66), V(530, sy * 30, 84)], [(34, 26), (32, 24), (22, 17), (4, 4)], ref=(0, 0, 1), seg=12, exp=2.6)
            veins(p, f, [(400, sy * 50, 236), (250, sy * 100, 288), (20, sy * 112, 300), (-220, sy * 98, 306), (-480, sy * 44, 292)], 7)
            wing(p, M["rosso"], M["ferro"], (-470, sy * 40, 262), (-600, sy * 190, 300), 130, 50, 12)
            # i pattini
            for x in (180, -200):
                tube(p, M["ferro"], [V(x, sy * 84, 100), V(x + 10, sy * 138, 70), V(x, sy * 152, 14)], 13, 9, 8, 10)
            tube(p, M["ferro"], [V(-320, sy * 152, 14), V(0, sy * 152, 8), V(290, sy * 152, 8), V(350, sy * 152, 40)], 11, 9, 8, 18)
            for k in range(3):
                IB.spike(p, M["ferro"], V(-60 - k * 130, sy * 50, 318), V(-120 - k * 130, sy * 74, 400), 13)
        wing(p, M["rosso"], M["ferro"], (-450, 0, 290), (-600, 0, 460), 170, 64, 14)
        lens_eye(p, (120, 0, 326), 30, (0.5, 0, 0.86))
        A(p, f, (-140, 0, 334), (240, 110, 50), mat="joint", bev=0.25)
        cyl(p, M["ferro"], (-556, 0, 262), (-590, 0, 262), 44, 36, 20); flame(p, M["rlux"], (-590, 0, 262), 30, 150)
    elif f == "O":
        xs = [-560, -420, -260, -60, 140, 300, 420, 500]
        loft(p, M["marmo"], [V(x, 0, z) for x, z in zip(xs, (250, 232, 212, 204, 200, 190, 176, 166))],
             [(22, 26), (62, 66), (98, 106), (114, 124), (108, 116), (84, 90), (52, 56), (14, 16)], ref=(0, 0, 1), seg=28, exp=2.4)
        ball(p, M["oro"], (250, 0, 256), V(150, 74, 56), R=rot(-10, 0, 0), seg=30, ring=14)
        for k in range(3):
            band_ring(p, M["marmo"], (180 + k * 70, 0, 262 - k * 14), 72 - abs(k - 1) * 6, 8, 5, R=rot(80, 0, 0), seg=36)
        ball(p, M["oro"], (-120, 0, 312), V(86, 74, 60), seg=30, ring=14)
        IB.spike(p, M["oro"], V(-120, 0, 365), V(-120, 0, 470), 9)
        band_ring(p, M["luce"], (-120, 0, 410), 52, 7, 5, R=rot(18, 0, 0), seg=44)
        IB.eye(p, (486, 0, 176), 34, (1, 0, 0), iris="luce")
        band_ring(p, M["oro"], (470, 0, 176), 62, 16, 7, R=rot(90, 0, 0), seg=44)
        for k in range(12):
            a = 2 * PI * k / 12
            IB.spike(p, M["oro"], V(466, math.cos(a) * 66, 176 + math.sin(a) * 66), V(448, math.cos(a) * 104, 176 + math.sin(a) * 104), 6)
        for x, ry, rz in ((110, 116, 124), (-200, 114, 120), (-400, 70, 74)):
            ring_tube(p, M["oro"], [V(x, math.cos(a) * ry, 204 + (x < -300) * 26 + math.sin(a) * rz) for a in np.linspace(0, 2 * PI, 44, endpoint=False)], 8, 8)
        for sy in SY:
            veins(p, f, [(450, sy * 36, 200), (300, sy * 84, 214), (160, sy * 108, 250), (-100, sy * 106, 290), (-400, sy * 60, 280)], 5)
            wing(p, M["marmo"], M["oro"], (-440, sy * 40, 260), (-620, sy * 160, 400), 140, 40, 11)
            for x in (170, -210):                                               # i piedi: colonnine con la base d'oro
                cyl(p, M["marmo"], (x, sy * 96, 120), (x, sy * 134, 22), 15, 12, 14)
                cyl(p, M["oro"], (x, sy * 134, 26), (x, sy * 134, 0), 26, 36, 20)
            flair(p, f, (200, sy * 112, 190), (0, sy, 0))
        cyl(p, M["oro"], (-540, 0, 250), (-580, 0, 250), 34, 28, 20); flame(p, M["luce"], (-580, 0, 250), 24, 170)
    else:
        xs = [-560, -450, -300, -110, 90, 230, 320]
        loft(p, GB.VERDE, [V(x, 0, z) for x, z in zip(xs, (246, 236, 220, 208, 200, 190, 182))],
             [(18, 24), (66, 72), (100, 112), (116, 130), (112, 126), (98, 108), (70, 84)], ref=(0, 0, 1), seg=20, exp=2.9)
        for k in range(6):
            A(p, f, (-400 + k * 116, 0, 312 + (14 if 0 < k < 4 else -8)), (126, 156, 24), R=rot(-5, 0, 0), taper=0.74, bev=0.25)
            IB.spike(p, M["osso"], V(-430 + k * 100, 0, 322), V(-480 + k * 100, 0, 390 + (14 if 0 < k < 4 else 0)), 12)
        for sy in SY:
            ball(p, M["ferro"], (306, sy * 78, 206), V(92, 76, 98), seg=28, ring=16)
            ball(p, M["uovo"], (322, sy * 88, 208), V(90, 72, 92), seg=28, ring=16)
            for i in range(9):
                for j in range(-4, 5):
                    az = -8 + i * 13 + (6.5 if j % 2 else 0); el = j * 16
                    d = V(math.cos(math.radians(el)) * math.cos(math.radians(az)), sy * math.cos(math.radians(el)) * math.sin(math.radians(az)), math.sin(math.radians(el)))
                    ball(p, M["vlux"], V(322, sy * 88, 208) + d * V(90, 72, 92), V(4, 9, 9), R=rot(el, sy * az, 0), seg=6, ring=5)
            tube(p, M["osso"], [V(330, sy * 50, 120), V(440, sy * 70, 96), V(500, sy * 24, 84)], 20, 4, 8, 12)
            tube(p, M["ferro"], [V(240, sy * 26, 300), V(300, sy * 44, 380), V(400, sy * 66, 420)], 4, 2, 6, 10)
            for k in range(4):
                ball(p, M["uovo"], (-240 - k * 74, sy * (96 - k * 13), 216 + k * 9), V(24, 12, 24), seg=14, ring=10)
            for x in (170, -10, -190):                                          # le zampe coi pattini
                tube(p, M["chitina"], [V(x, sy * 88, 130), V(x + 26, sy * 190, 128), V(x - 6, sy * 206, 16)], 17, 9, 10, 16, ridges=7)
                ball(p, NERO, (x + 26, sy * 190, 128), 21, seg=14, ring=8)
                box(p, M["ferro"], (x, sy * 206, 8), (110, 30, 12), bev=0.4)
            ball(p, NERO, (30, sy * 104, 290), 32, seg=18, ring=10)
        ball(p, NERO, (350, 0, 262), V(44, 28, 32), seg=16, ring=10)
        tube(p, M["chitina"], [V(-540, 0, 246), V(-650, 0, 262), V(-740, 0, 330)], 30, 7, 10, 14, ridges=7)
        ball(p, M["vlux"], (-742, 0, 336), 17, seg=14, ring=8)
    portello(p, f)
    return p


def Mitra(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    cyl(p, metal, (0, 0, 10), (0, 0, -14), 44, 38, 24)
    ball(p, s["main"], (4, 0, -28), V(56, 46, 36), seg=24, ring=12)
    for sy in SY:
        cyl(p, metal, (20, sy * 40, -34), (90, sy * 40, -34), 22, 20, 16)
        for k in range(6):                                                      # le canne rotanti
            a = 2 * PI * k / 6
            q = V(0, sy * 40 + math.cos(a) * 11, -34 + math.sin(a) * 11)
            cyl(p, metal, q + V(80, 0, 0), q + V(228, 0, 0), 4.4, 4.0, 8)
        for x in (130, 215):
            cyl(p, NERO, (x, sy * 40, -34), (x + 9, sy * 40, -34), 18, 18, 16)
    if f == "R":
        lens_eye(p, (54, 0, -26), 17)
    else:
        ball(p, s["glow"], (56, 0, -26), 13, seg=14, ring=10)
    return p


def Razzi(f):
    p = Pezzo(); s = ST[f]
    metal = M["oro"] if f == "O" else M["ferro"]
    box(p, metal, (0, 0, -16), (90, 16, 36), bev=0.2)
    cyl(p, s["main"], (-110, 0, -64), (100, 0, -64), 42, 42, 24, 0.06)
    for x in (-108, -30, 92):
        band_ring(p, metal, (x, 0, -64), 43, 14, 5, R=rot(90, 0, 0), seg=28)
    cyl(p, NERO, (98, 0, -64), (104, 0, -64), 37, 37, 24)
    for k in range(7):
        a = 2 * PI * k / 6; r = 0 if k == 6 else 23
        q = V(0, math.cos(a) * r, -64 + math.sin(a) * r)
        cyl(p, metal, q + V(98, 0, 0), q + V(110, 0, 0), 10, 10, 12)
        cyl(p, M["osso"] if f == "V" else s["glow"], q + V(104, 0, 0), q + V(130, 0, 0), 7, 1.5, 10)
    cyl(p, metal, (-108, 0, -64), (-136, 0, -64), 34, 24, 20)
    return p


CAT = {}
for _f in "ROV":
    for _n, _t in (("Scafo", 16000), ("Mitra", 3500), ("Razzi", 2500)):
        CAT["CAN_%s_%s" % (_f, _n)] = ((lambda n, f: (lambda: globals()[n](f)))(_n, _f), _t)
TUTTI = dict(VOLCAT); TUTTI.update(CAT)
TUTTI["INC_O_Ala"] = (IB.O_Ala, 6000); TUTTI["INC_O_Anello"] = (IB.O_Anello, 6000)
IB.CAT = TUTTI

# le stesse posizioni sono in Terra/EyeVehicleGunship.cpp: (nome, x, y, z, scala) da ogni lato
LATI = {"R": [("VOL_R_Ala", -60, 108, 262, 0.72), ("VOL_R_Motore", -190, 300, 262, 1.0)],
        "O": [("INC_O_Ala", -120, 118, 250, 0.42)],
        "V": [("VOL_V_Ala", 20, 104, 290, 1.0), ("VOL_V_Motore", -240, 200, 190, 0.9)]}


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
        IB.metti("CAN_%s_Scafo" % f, (0, 0, 0))
        IB.metti("CAN_%s_Mitra" % f, (270 if f != "V" else 290, 0, 92))
        for sy in SY:
            IB.metti("CAN_%s_Razzi" % f, (20, sy * 210, 150 if f != "R" else 236))
            for n, x, y, z, s in LATI[f]:
                IB.metti(n, (x, sy * y, z), s=s, mir=(sy < 0))
        if f == "O":
            IB.metti("INC_O_Anello", (-20, 0, 204), s=0.36); IB.metti("INC_O_Anello", (-330, 0, 224), s=0.29)
        for o in IB._obj.values():
            o.hide_render = True
        IB.photo(os.path.join(cart, "can_" + f + ".png"), (-40, 0, 220), 1500, yaw=32.0, pitch=14, size=(1300, 760), lens=42, sky=(0.35, 0.36, 0.4), samples=16)


if __name__ == "__main__":
    main()

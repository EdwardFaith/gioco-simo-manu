# EYE IN THE SKY - (Claude di Simo) GLI INTERNI DEGLI INCROCIATORI (rif. 24, 25, 26), fatti con Tools/modelli_lib.py.
# Misure vere (cm). Dentro lo scafo a cubetti (Terra/EyeSkyWar.cpp HollowCapital) un piano e' alto 800 cm (rossi e oro) o
# 1000 (verdi); Terra/EyeCruiserInside.cpp li mette sui pavimenti, alle pareti e al soffitto. Origine: dove toccano
# (il pavimento per quelli a terra, il soffitto per quelli appesi), X avanti (verso il centro della sala).
#   R (rif. 25): OCCHIO appeso al soffitto con le vene, VASCA coi cloni nel liquido rosso, COLONNA di ferro con le vene, CARRO rosso.
#   O (rif. 24): LAMPADARIO ad anelli d'oro col sole, PILASTRO gotico bianco e oro, STENDARDO con l'occhio, CACCIA d'avorio.
#   V (rif. 26): RAGNO appeso coi fili, UOVA che brillano, ARCO d'osso, RAGNATELA.
# Uso: blender -b --factory-startup --python Tools/interni_blender.py -- foto|fbx <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy
import numpy as np

S = (1, -1)
M = IB.M
VETRO_R = Mat((1.0, 0.18, 0.1), 0.15, 0.0, glow=0.35)
VERDE = Mat((0.1, 0.32, 0.08), 0.3, 0.25, edge=(0.25, 0.5, 0.15), var=0.3, groove=0.55)
CARNE = Mat((0.45, 0.1, 0.09), 0.5, 0.0, edge=(0.6, 0.25, 0.2), var=0.3, groove=0.6)
SCLERA = Mat((0.85, 0.75, 0.7), 0.3, 0.0, var=0.12)
TELA = Mat((0.75, 0.85, 0.72), 0.8, 0.0, glow=0.18, var=0.05)


def occhio(p, c, r, look=(1, 0, 0)):
    c = V(*c); d = unit(V(*look))
    ball(p, SCLERA, c, (r, r, r), seg=24, ring=14)
    ball(p, M["iride"], c + d * r * 0.78, (r * 0.3, r * 0.55, r * 0.55), seg=20, ring=10)
    ball(p, M["pupilla"], c + d * r * 0.93, (r * 0.12, r * 0.22, r * 0.22), seg=14, ring=8)
    for i in range(7):   # le vene sul bianco
        a = i / 7 * 2 * PI
        q = [c + (unit(V(-0.2, math.cos(a), math.sin(a))) * (1.0 + 0.01 * k) * r) for k in range(1)]
        tube(p, M["vena"], [c + unit(V(-0.6, math.cos(a), math.sin(a))) * r * 1.01, c + unit(V(0.1, math.cos(a + 0.2), math.sin(a + 0.2))) * r * 1.01,
                            c + unit(V(0.55, math.cos(a), math.sin(a))) * r * 1.01], r * 0.025, seg=4, n=8)


# ----------------------------------------------------------------------
# ROSSI
# ----------------------------------------------------------------------
def R_OcchioSoffitto():
    p = Pezzo()
    # la presa di ferro al soffitto, i bracci e i tubi di carne che scendono
    cyl(p, M["ferro"], (0, 0, 0), (0, 0, -60), 160, 120, 20)
    for i in range(6):
        a = i / 6 * 2 * PI
        tube(p, M["ferro"], [V(math.cos(a) * 130, math.sin(a) * 130, -30), V(math.cos(a) * 190, math.sin(a) * 190, -150), V(math.cos(a) * 120, math.sin(a) * 120, -300)], 18, 12, 8, 10)
        tube(p, CARNE, [V(math.cos(a + 0.5) * 90, math.sin(a + 0.5) * 90, -40), V(math.cos(a + 0.5) * 150, math.sin(a + 0.5) * 150, -200), V(math.cos(a + 0.3) * 60, math.sin(a + 0.3) * 60, -470)], 12, 5, 7, 14, 6, 0.3)
    shell(p, CARNE, (0, 0, -280), 165, (-PI, PI), (-PI / 2, 0.6), 18, M["ferro"], 0.8, nu=24, nv=10)
    occhio(p, (0, 0, -290), 140, (0.3, 0, -1))
    for i in range(10):
        a = i / 10 * 2 * PI
        ball(p, M["rlux"], (math.cos(a) * 168, math.sin(a) * 168, -230), (10, 10, 10), seg=8, ring=5)
    return p


def R_Vasca():
    p = Pezzo()
    cyl(p, M["ferro"], (0, 0, 0), (0, 0, 60), 130, 120, 24)
    cyl(p, M["ferro"], (0, 0, 380), (0, 0, 450), 120, 135, 24)
    for i in range(8):   # il vetro a lastre: fra una e l'altra si vede il clone
        a = i / 8 * 2 * PI
        box(p, VETRO_R, (math.cos(a) * 104, math.sin(a) * 104, 220), (5, 58, 320), rot(0, math.degrees(a)), 0.3)
    cyl(p, M["rlux"], (0, 0, 60), (0, 0, 66), 100, 100, 24)
    for i in range(4):   # le costole che tengono il vetro
        a = i / 4 * 2 * PI + PI / 4
        box(p, M["ferro"], (math.cos(a) * 108, math.sin(a) * 108, 220), (22, 22, 320), rot(0, math.degrees(a)), 0.2)
    # il clone dentro (una sagoma scura: testa, busto, braccia, gambe)
    ball(p, M["rosso2"], (0, 0, 315), (22, 20, 26), seg=12, ring=8)
    box(p, M["rosso2"], (0, 0, 245), (34, 56, 80), bev=0.35)
    for s in S:
        box(p, M["rosso2"], (0, s * 38, 235), (18, 16, 80), rot(0, 0, s * 8), 0.4)
        box(p, M["rosso2"], (0, s * 14, 145), (20, 20, 100), bev=0.4)
    ball(p, M["rlux"], (14, 0, 318), (6, 14, 4), seg=8, ring=5)
    # i tubi che escono dal tappo
    for s in S:
        tube(p, CARNE, [V(-60, s * 60, 440), V(-150, s * 90, 470), V(-200, s * 110, 600), V(-160, s * 80, 800)], 14, 10, 8, 14, 6, 0.25)
    box(p, M["rlux"], (128, 0, 30), (6, 60, 14), bev=0.3)
    return p


def R_Colonna():
    p = Pezzo()
    loft(p, M["ferro"], spline([V(0, 0, 0), V(-30, 0, 300), V(-10, 0, 600), V(60, 0, 800)], 12), [(70, 90), (55, 70), (50, 60), (48, 58), (46, 56), (46, 56), (48, 58), (50, 62), (55, 66), (60, 72), (70, 82), (80, 95)], (1, 0, 0), 12, 3)
    for k in range(5):
        a = (k - 2) * 0.45
        tube(p, M["vena"], [V(math.cos(a) * 92, math.sin(a) * 92, 0), V(-30 + math.cos(a + 0.2) * 70, math.sin(a + 0.2) * 70, 250), V(-10 + math.cos(a) * 64, math.sin(a) * 64, 520), V(60 + math.cos(a - 0.2) * 82, math.sin(a - 0.2) * 82, 790)], 7, 5, 5, 18)
    for z in (120, 420, 700):
        box(p, M["rlux"], (40 + (z > 600) * 30, 0, z), (8, 30, 30), bev=0.35)
    return p


def R_Carro():
    p = Pezzo()
    box(p, M["rosso"], (0, 0, 120), (620, 300, 110), bev=0.12, taper=0.85)
    box(p, M["rosso"], (-20, 0, 205), (480, 260, 70), bev=0.2, taper=0.8)
    for s in S:
        box(p, M["ferro"], (0, s * 165, 75), (640, 80, 120), bev=0.25)
        for i in range(7):
            cyl(p, M["ferro"], (-270 + i * 90, s * 165, 60), (-270 + i * 90, s * 205, 60), 42, 42, 14)
        box(p, M["rlux"], (305, s * 110, 135), (8, 40, 16), bev=0.3)
    box(p, M["rosso"], (-40, 0, 275), (240, 190, 90), bev=0.2, taper=0.75)
    cyl(p, M["ferro"], (60, 0, 280), (420, 0, 280), 18, 15, 12)
    cyl(p, M["ferro"], (400, 0, 280), (440, 0, 280), 26, 26, 12)
    occhio(p, (-40, 0, 325), 26, (1, 0, 0.3))
    return p


# ----------------------------------------------------------------------
# ORO
# ----------------------------------------------------------------------
def O_Lampadario():
    p = Pezzo()
    for s in S:
        cyl(p, M["oro"], (0, s * 40, 0), (0, s * 20, -170), 4, 4, 8)
    band_ring(p, M["oro"], (0, 0, -330), 210, 34, 12, rot(0, 0, 0), 64)
    band_ring(p, M["oro"], (0, 0, -330), 170, 26, 10, rot(70, 0, 0), 56)
    band_ring(p, M["oro"], (0, 0, -330), 135, 22, 9, rot(0, 0, 65), 48)
    for i in range(16):   # le rune accese sull'anello grande
        a = i / 16 * 2 * PI
        box(p, M["luce"], (math.cos(a) * 222, math.sin(a) * 222, -330), (3, 18, 14), rot(0, math.degrees(a)), 0.3)
    ball(p, M["luce"], (0, 0, -330), (60, 60, 60), seg=20, ring=12)
    for i in range(4):
        a = i / 4 * 2 * PI
        cyl(p, M["oro"], (0, 0, -170), (math.cos(a) * 205, math.sin(a) * 205, -316), 3, 3, 6)
    return p


def O_Pilastro():
    p = Pezzo()
    box(p, M["marmo"], (0, 0, 40), (190, 190, 80), bev=0.12)
    box(p, M["oro"], (0, 0, 86), (170, 170, 14), bev=0.3)
    for s in S:   # il fascio di colonnine gotiche
        for t in S:
            cyl(p, M["marmo"], (s * 45, t * 45, 90), (s * 45, t * 45, 700), 26, 22, 12)
    cyl(p, M["marmo"], (0, 0, 90), (0, 0, 720), 55, 48, 16)
    for z in (300, 520):
        cyl(p, M["oro"], (0, 0, z), (0, 0, z + 14), 82, 82, 20)
    # il capitello che si apre in archi verso il soffitto
    for i in range(4):
        a = i / 4 * 2 * PI
        tube(p, M["marmo"], [V(0, 0, 690), V(math.cos(a) * 120, math.sin(a) * 120, 760), V(math.cos(a) * 260, math.sin(a) * 260, 800)], 30, 18, 10, 10)
        tube(p, M["oro"], [V(0, 0, 700), V(math.cos(a) * 125, math.sin(a) * 125, 772), V(math.cos(a) * 262, math.sin(a) * 262, 790)], 6, 4, 6, 10)
    # una lampada a forma d'occhio d'oro, verso la sala
    cyl(p, M["oro"], (55, 0, 450), (85, 0, 450), 30, 34, 18)
    ball(p, M["luce"], (86, 0, 450), (10, 22, 22), seg=14, ring=8)
    return p


def O_Stendardo():
    p = Pezzo()
    cyl(p, M["oro"], (0, -110, -30), (0, 110, -30), 7, 7, 10)
    for s in S: cyl(p, M["oro"], (0, s * 80, 0), (0, s * 100, -30), 3, 3, 6)
    def fn(u, w):
        y = -95 + 190 * u; z = -40 - 520 * w
        x = 10 * math.sin(u * 5 + w * 3) * w
        if w > 0.85:
            z += 90 * (1 - abs(2 * u - 1)) * (w - 0.85) / 0.15
        return V(x, y, z), V(1, 0, 0)
    grid_plate(p, M["marmo"], fn, 14, 18, 3, M["oro"], 3.5)
    band_ring(p, M["oro"], (6, 0, -240), 55, 10, 4, rot(90, 0, 0), 40)
    ball(p, M["luce"], (8, 0, -240), (6, 30, 18), seg=14, ring=8)
    ball(p, Mat((0.4, 0.25, 0.05), 0.3, 0.0), (12, 0, -240), (4, 11, 11), seg=10, ring=6)
    return p


def O_Caccia():
    p = Pezzo()
    loft(p, M["marmo"], spline([V(-300, 0, 120), V(-50, 0, 140), V(250, 0, 125), V(400, 0, 110)], 12),
         [(45, 50), (60, 60), (70, 68), (72, 70), (70, 66), (64, 60), (56, 52), (46, 44), (36, 34), (26, 24), (16, 14), (4, 4)], (0, 0, 1), 16, 2.4)
    ball(p, Mat((0.6, 0.8, 1.0), 0.1, 0.3, glow=0.3), (120, 0, 175), (90, 30, 26), seg=16, ring=8)
    for s in S:
        def wing(u, w, s=s):
            y = s * (60 + 380 * u); x = 60 - 260 * u - 140 * w * (1 - 0.5 * u)
            return V(x, y, 125 + 60 * u), V(0, 0, 1)
        grid_plate(p, M["marmo"], wing, 10, 6, 10, M["oro"], 4)
        for k in range(4):   # le piume di luce
            box(p, M["piuma"], (-120 - k * 40, s * (260 + k * 30), 195 + k * 8), (160, 14, 4), rot(0, s * (60 + k * 8)), 0.4)
        cyl(p, M["oro"], (-300, s * 45, 120), (-260, s * 45, 120), 32, 36, 14)
        cyl(p, M["luce"], (-305, s * 45, 120), (-300, s * 45, 120), 24, 24, 14)
        for x in (180, -150):
            cyl(p, M["oro"], (x, s * 50, 90), (x, s * 60, 0), 6, 6, 8)
            box(p, M["oro"], (x, s * 60, 4), (40, 16, 8), bev=0.3)
    band_ring(p, M["luce"], (40, 0, 260), 70, 8, 3, None, 40)
    return p


# ----------------------------------------------------------------------
# VERDI
# ----------------------------------------------------------------------
def V_RagnoAppeso():
    p = Pezzo()
    for a in (0.6, 2.2, 3.8, 5.2):
        tube(p, TELA, [V(math.cos(a) * 60, math.sin(a) * 60, 0), V(math.cos(a) * 35, math.sin(a) * 35, -250), V(math.cos(a) * 20, math.sin(a) * 20, -520)], 2.2, 2.2, 4, 8)
    ball(p, VERDE, (-40, 0, -600), (120, 100, 80), seg=20, ring=12)
    ball(p, VERDE, (80, 0, -610), (70, 70, 55), seg=18, ring=10)
    for s in S:
        for k in range(4):
            ang = (k - 1.5) * 0.55
            r0 = V(40 + k * -20, s * 60, -610)
            kn = r0 + V(math.sin(ang) * 120, s * 150, 90)
            ft = kn + V(math.sin(ang) * 150, s * 80, -230)
            tube(p, VERDE, [r0, kn], 15, 11, 8, 6)
            tube(p, VERDE, [kn, ft], 11, 5, 8, 8)
        for k in range(3):
            ball(p, M["vlux"], (138, s * (16 + k * 14), -585 + k * 6), (8, 8, 8), seg=8, ring=5)
    ball(p, M["vlux"], (-40, 0, -525), (40, 30, 10), seg=12, ring=6)
    return p


def V_Uova():
    p = Pezzo()
    rng = np.random.default_rng(3)
    for i in range(9):
        a = rng.uniform(0, 2 * PI); d = rng.uniform(0, 110); s = rng.uniform(0.7, 1.2)
        c = V(math.cos(a) * d, math.sin(a) * d, 55 * s)
        ball(p, M["uovo"], c, (45 * s, 45 * s, 62 * s), seg=16, ring=10)
        ball(p, M["vlux"], c + V(0, 0, -5), (20 * s, 20 * s, 30 * s), seg=10, ring=6)
    for i in range(7):
        a = i / 7 * 2 * PI
        tube(p, TELA, [V(math.cos(a) * 160, math.sin(a) * 160, 0), V(math.cos(a) * 60, math.sin(a) * 60, 150), V(0, 0, 200)], 2.5, 2.0, 4, 8)
    shell(p, M["chitina2"], (0, 0, 0), 175, (-PI, PI), (0, 0.25), 8, None, nu=20, nv=4)
    return p


def V_Arco():
    p = Pezzo()
    pts = [V(0, 0, 0), V(-60, 0, 300), V(-20, 0, 650), V(150, 0, 900), V(420, 0, 1000)]
    tube(p, M["osso"], pts, 55, 38, 12, 24, 8, 0.12)
    for k, z in enumerate((150, 420, 700)):   # le giunture gonfie
        ball(p, M["osso"], spline(pts, 30)[int(z / 1000 * 29)], (80, 80, 70), seg=14, ring=8)
    tube(p, M["chitina"], [V(40, 30, 0), V(10, 40, 350), V(40, 30, 700), V(200, 20, 930)], 18, 10, 8, 20, 6, 0.3)
    for z in (260, 560):
        ball(p, M["vlux"], spline(pts, 30)[int(z / 1000 * 29)] + V(60, 0, 0), (24, 30, 36), seg=10, ring=6)
    for k in range(5):   # i fili della ragnatela verso il muro
        tube(p, TELA, [spline(pts, 30)[6 + k * 4], V(-150, (k - 2) * 120, 200 + k * 150)], 2.0, 2.0, 4, 4)
    return p


def V_Ragnatela():
    p = Pezzo()
    for i in range(12):
        a = i / 12 * 2 * PI
        tube(p, TELA, [V(0, 0, 0), V(math.cos(a) * 420, math.sin(a) * 420, -20 * math.sin(a * 2))], 2.0, 1.4, 4, 4)
    for r in range(1, 8):
        pts = []
        for i in range(25):
            a = i / 24 * 2 * PI
            pts.append(V(math.cos(a) * r * 55 * (1 + 0.05 * math.sin(a * 6)), math.sin(a) * r * 55, -18 * math.sin(a * 2) - (8 if i % 2 else 0)))
        tube(p, TELA, pts, 1.6, 1.6, 4, 50)
    ball(p, M["vlux"], (0, 0, 0), (24, 24, 24), seg=10, ring=6)
    return p


CAT = {
    "INT_R_Occhio": (R_OcchioSoffitto, 9000), "INT_R_Vasca": (R_Vasca, 6000), "INT_R_Colonna": (R_Colonna, 3000), "INT_R_Carro": (R_Carro, 5000),
    "INT_O_Lampadario": (O_Lampadario, 6000), "INT_O_Pilastro": (O_Pilastro, 6000), "INT_O_Stendardo": (O_Stendardo, 3000), "INT_O_Caccia": (O_Caccia, 6000),
    "INT_V_Ragno": (V_RagnoAppeso, 7000), "INT_V_Uova": (V_Uova, 12000), "INT_V_Arco": (V_Arco, 5000), "INT_V_Ragnatela": (V_Ragnatela, 5000),
}
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart = a[0], os.path.abspath(a[1])
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for i, k in enumerate(CAT):
        row, col = i // 4, i % 4
        appeso = k.split("_")[2] in ("Occhio", "Lampadario", "Stendardo", "Ragno", "Ragnatela")
        IB.metti(k, (-row * 1400, (col - 1.5) * 1300, 1000 if appeso else 0))
    for o in IB._obj.values():
        o.hide_render = True
    IB.photo(os.path.join(cart, "interni.png"), (-1400, 0, 400), 6500, yaw=30.0, pitch=22, size=(1800, 1100), lens=40, sky=(0.35, 0.37, 0.4), samples=24)


if __name__ == "__main__":
    main()

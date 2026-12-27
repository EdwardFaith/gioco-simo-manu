# EYE IN THE SKY - (Claude di Simo) I MEZZI DI MARE DELLE FAZIONI scelti da Simo. Stesse regole di mezzi_blender.py.
#   VELOCI: R Lo Squalo sega, O La Mano, V Il Pattinatore.  PESANTI: R La Baleniera, O L'Arca dalle cento mani, V Il Granchio nido.
#   SOTT'ACQUA: R Il Palombaro, O La Manta di vetrate, V L'Abissale.
# Cm veri, +X avanti, +Y destra. z 0 = il pelo dell'acqua (per i sottomarini: il centro). Uso: ... -- foto|fbx <cartella> [squalo mano ...]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mezzi_blender import *
import mezzi_blender as MB
import mezzi_aria_blender as MA
from mezzi_aria_blender import anello, sega, velo


DENTE = Mat((0.46, 0.44, 0.34), 0.18, 0.0, edge=(0.62, 0.60, 0.48), var=0.3)
GOLA = Mat((0.11, 0.022, 0.03), 0.28, 0.0, edge=(0.2, 0.05, 0.05), var=0.5)


def fila(p, mat, pts, rr, ref=(0, 1, 0), seg=28, exp=None):
    loft(p, mat, [V(*q) for q in pts], rr, ref=ref, seg=seg, **({"exp": exp} if exp else {}))


def denti(p, a, b, n, d, l, r, mat=OSSO):
    a, b, d = V(*a), V(*b), unit(V(*d))
    for i in range(n): c = a + (b - a) * (i / max(1, n - 1)); cyl(p, mat, c, c + d * l * (0.8 + 0.3 * (i % 2)), r, r * 0.08, 7, 0.02)


# ================================================================ SEGUACI: LO SQUALO SEGA
def squalo_scafo():
    """Un motoscafo a forma di squalo: muso basso, branchie di lamiera, pinna, due posti scoperti, motori a vista."""
    p = Pezzo(); fila(p, ROSSO, [(330, 0, 44), (290, 0, 42), (200, 0, 40), (60, 0, 42), (-120, 0, 44), (-250, 0, 46), (-300, 0, 48)], [(14, 10), (44, 24), (72, 38), (88, 46), (90, 48), (80, 44), (62, 34)], seg=34, exp=2.7)
    fila(p, FERRO_S, [(310, 0, 22), (180, 0, 12), (-60, 0, 10), (-290, 0, 18)], [(18, 8), (52, 16), (70, 20), (58, 14)], seg=26, exp=2.6)
    for x, w in ((228, 66), (150, 80), (-40, 90), (-190, 87)): ring_tube(p, FERRO, [V(x, C(a) * (w + 1), 42 + SN(a) * (0.53 * w + 1)) for a in np.arange(36) / 36 * PI2], 3.2, 7)
    for s in SY:
        for k in range(4): lamiera(p, (124 - k * 18, s * (84 + k * 1.2), 50), (5, 5, 40), R=rot(-18, 0, 0), mat=FERRO, bull=False)
        ball(p, FERRO, (252, s * 48, 60), (17, 11, 13), seg=20, ring=12); ball(p, BRACE, (258, s * 54, 62), (10, 8, 9), seg=18, ring=12); lamiera(p, (250, s * 54, 76), (44, 22, 4), R=rot(-14, 0, s * 18), mat=ROSSO_S)
        denti(p, (318, s * 12, 30), (232, s * 56, 24), 12, (0.2, s * 0.25, -1), 17, 4.2); denti(p, (306, s * 14, 14), (236, s * 48, 12), 9, (0.1, s * 0.2, 1), 11, 3.4)
        ferraglia(p, -230, -60, s * 88, 34, 66, 6, 40 + s, k=0.45); tube(p, FERRO, [V(200, s * 72, 78), V(60, s * 90, 90), V(-150, s * 90, 92), V(-280, s * 70, 84)], 4, 4, 9, 30)
        for k in range(3): cyl(p, CROMO, (-212 - k * 22, s * (42 + k * 4), 84), (-250 - k * 26, s * (70 + k * 6), 118 - k * 5), 7, 9, 12, 0.1); cyl(p, BRACE, (-250 - k * 26, s * (70 + k * 6), 117.6 - k * 5), (-250.6 - k * 26, s * (70.4 + k * 6), 118.4 - k * 5), 7, 7, 10)
    box(p, FERRO, (-216, 0, 98), (92, 62, 40), bev=0.15)
    for i in range(5):
        for s in SY: cyl(p, ACCIAIO, (-250 + i * 17, s * 12, 116), (-252 + i * 17, s * 30, 142), 7, 7, 12, 0.2); cyl(p, OTTONE, (-252 + i * 17, s * 30, 142), (-252.6 + i * 17, s * 33, 147), 4, 3, 8)
    # la pinna, i posti, il cruscotto
    grid_plate(p, ROSSO_S, lambda u, v: (V(-60 - 116 * u - 46 * v * (1 - u) - 30 * v, 0, 90 + 122 * v * (1 - 0.35 * u)), V(0, 1, 0)), 16, 14, 9, trim=FERRO, trim_r=3)
    for x in (62, -38): box(p, CUOIO, (x - 2, 0, 90), (46, 46, 14), bev=0.35); box(p, CUOIO, (x - 28, 0, 114), (12, 46, 44), R=rot(-14, 0, 0), bev=0.35); ring_tube(p, FERRO_S, [V(x - 4 + 48 * C(a), 38 * SN(a), 87) for a in np.arange(30) / 30 * PI2], 4, 8)
    lamiera(p, (118, 0, 96), (6, 74, 30), R=rot(-32, 0, 0), mat=FERRO); [cyl(p, LENTE, (113, y, 99), (110, y, 101), 7, 7, 14) for y in (-22, 0, 22)]; ring_tube(p, GOMMA, [V(100 + 5 * C(a), 17 * SN(a), 104 + 16 * C(a)) for a in np.arange(24) / 24 * PI2], 2.4, 8); tube(p, CROMO, [V(116, 0, 94), V(100, 0, 104)], 2, 2, 8)
    cyl(p, FERRO, (166, 0, 78), (166, 0, 98), 15, 12, 18, 0.15); catena(p, (150, 60, 82), (-90, 88, 92), 24, 6, 16); return p


def squalo_rostro():
    """La sega sul muso, come un pesce sega: lama lunga coi denti sui fianchi. Origine dove entra nello scafo."""
    p = Pezzo(); fila(p, ACCIAIO, [(-20, 0, 0), (40, 0, 0), (150, 0, 2), (236, 0, 4), (262, 0, 5)], [(26, 7), (24, 6), (19, 5), (13, 4), (4, 1.6)], seg=20, exp=3.4); box(p, FERRO, (4, 0, 0), (40, 64, 22), bev=0.2); bulloni(p, (-6, -26, 11), (-6, 26, 11), 4, 2.6); bulloni(p, (14, -26, 11), (14, 26, 11), 4, 2.6)
    for i in range(13):
        x = 32 + i * 17; w = 24 - (x / 262) ** 1.5 * 14
        for s in SY: box(p, FERRO_S, (x, s * (w - 1), 1 + x * 0.012), (11, 8, 10), bev=0.2); cyl(p, CROMO, (x, s * w, 1 + x * 0.012), (x + 7, s * (w + 25 - i * 0.7), 1 + x * 0.012), 5.6, 0.5, 8, 0.02)
    tube(p, FERRO, [V(0, 0, 8), V(120, 0, 8), V(232, 0, 8)], 4, 2, 8, 18); return p


def squalo_ala():
    """L'aliscafo destro: gamba di ferro e lama nell'acqua. Origine all'attacco sul fianco; la lama sta a z -70."""
    p = Pezzo(); fila(p, FERRO, [(0, -6, 6), (-4, 24, -14), (-10, 44, -52), (-12, 48, -72)], [(20, 7), (17, 6), (14, 5), (14, 5)], ref=(1, 0, 0), seg=16); tube(p, CROMO, [V(20, 0, 4), V(8, 34, -44)], 4, 3, 10); fila(p, ACCIAIO, [(-6, -12, -72), (-10, 48, -74), (-20, 116, -66), (-28, 140, -54)], [(24, 4), (26, 4.4), (17, 3), (6, 1.4)], ref=(1, 0, 0), seg=18); bulloni(p, (-14, 2, 13), (14, 2, 13), 3, 3); return p


def squalo_elica():
    """L'elica di poppa nella gabbia. Origine sull'asse, gira attorno a X."""
    p = Pezzo(); cyl(p, FERRO, (22, 0, 0), (-10, 0, 0), 11, 9, 16, 0.15); cyl(p, CROMO, (-10, 0, 0), (-26, 0, 0), 8, 1, 14, 0.05)
    for k in range(5):
        R = gira(k * PI2 / 5, "x"); grid_plate(p, OTTONE, lambda u, v: ((R @ V(-6 + 20 * (v - 0.5) * (0.6 + u), (v - 0.5) * (18 + 28 * SN(PI * min(1, u * 0.9 + 0.1))), 7 + 38 * u)), R @ V(0.8, 0.6, 0)), 10, 8, 2.2, trim=OTTONE, trim_r=1.0)
    return p


# ================================================================ SEGUACI: LA BALENIERA (nave da 34 m)
def bale_scafo():
    """Un macello galleggiante: scafo rattoppato, castello di prua, ponte di comando, ciminiere, costole di balena, l'occhio vivo a prua."""
    p = Pezzo(); H = 260
    def fianco(u, v, s): x = -1650 + 3300 * u; w = 430 * (1 - max(0, (u - 0.62) / 0.38) ** 2.1) * (0.86 + 0.14 * min(1, u * 6)); k = 0.42 + 0.58 * v ** 0.55; return V(x + 90 * v * max(0, u - 0.6), s * max(3, w * k), -190 + (H + 190 + 110 * max(0, u - 0.7) / 0.3) * v), unit(V(0.2 * max(0, u - 0.6), s, -0.25))
    for s in SY:
        grid_plate(p, ROSSO_S, lambda u, v: fianco(u, v, s), 60, 20, 16, trim=FERRO, trim_r=9)
        for k in range(22):
            u, v = 0.04 + (k % 11) * 0.082, 0.52 + 0.27 * (k // 11); q, n = fianco(u, v, s); lamiera(p, q + n * 6, (230, 12, 118), R=rot(0, -s * 100 * max(0, u - 0.66), 0), mat=(ROSSO, ROSSO_S, FERRO)[(k * 5 + (s > 0)) % 3])
        for v in (0.44, 0.96): tube(p, FERRO, [fianco(u, v, s)[0] + fianco(u, v, s)[1] * 8 for u in np.linspace(0.01, 0.97, 40)], 13, 13, 8)
        ferraglia(p, -1450, 300, s * 446, 60, 210, 16, 50 + s, k=1.7)
        for k in range(9): x = -1500 + k * 290; cyl(p, FERRO_S, (x, s * (424 if k < 7 else 370), H), (x, s * (424 if k < 7 else 370), H + 84), 5, 5, 8)
        for z in (44, 82): tube(p, FERRO_S, [V(-1500, s * 424, H + z), V(240, s * 424, H + z), V(820, s * 372, H + z)], 4, 4, 7, 24)
        # le costole di una balena vera saldate ai fianchi
        for k in range(6): x = -900 + k * 200; tube(p, OSSO, [V(x, s * 430, 20), V(x + 20, s * 520, 180), V(x + 20, s * 500, 400), V(x - 10, s * 330, 560)], 24, 7, 12, 30)
        ball(p, OSSO, (1420, s * 170, 190), (72, 34, 72)); ball(p, CARNE_V, (1428, s * 176, 190), (86, 28, 86)); ball(p, OSSO, (1440, s * 188, 192), (60, 28, 60)); ball(p, BRACE, (1454, s * 208, 194), (28, 14, 30)); ball(p, BUIO, (1460, s * 219, 194), (8, 6, 22))
        catena(p, (1500, s * 130, 300), (1380, s * 262, -20), 14, 22, 20); cyl(p, FERRO, (1380, s * 262, -10), (1380, s * 268, -130), 13, 13, 10); tube(p, FERRO, [V(1300, s * 270, -80), V(1380, s * 272, -140), V(1460, s * 270, -80)], 15, 6, 9, 16)
    box(p, FERRO_S, (-420, 0, H - 14), (2440, 850, 26), bev=0.1); box(p, FERRO_S, (1080, 0, H + 6), (620, 560, 30), bev=0.1, taper=0.9)
    denti(p, (1640, -60, 40), (1640, 60, 40), 4, (1, 0, -0.5), 90, 20)
    # il castello di prua e il ponte di comando
    lamiera(p, (900, 0, H + 70), (420, 520, 130), mat=ROSSO, bev=0.08, taper=0.9); lamiera(p, (-1180, 0, H + 130), (560, 640, 260), mat=ROSSO, bev=0.06, taper=0.94); lamiera(p, (-1180, 0, H + 272), (620, 700, 22), mat=FERRO); lamiera(p, (-1120, 0, H + 360), (330, 460, 160), mat=ROSSO_S, bev=0.08, taper=0.92); lamiera(p, (-1120, 0, H + 448), (380, 510, 18), mat=FERRO)
    for y in (-165, -55, 55, 165): box(p, BRACE, (-957, y, H + 380), (12, 84, 40), bev=0.1)
    for s in SY: ferraglia(p, -1420, -940, s * 322, H + 30, H + 230, 9, 60 + s, k=1.3); [box(p, BRACE, (x, s * 232, H + 380), (84, 10, 40), bev=0.1) for x in (-1210, -1070)]
    for k, (x, y, h) in enumerate(((-1330, -120, 420), (-1330, 120, 440), (-1430, 0, 500))): cyl(p, FERRO_S, (x, y, H + 270), (x - 30, y, H + 270 + h), 58, 50, 22, 0.05); cyl(p, ROSSO, (x - 12, y, H + 470), (x - 16, y, H + 540), 60, 59, 22, 0.1); cyl(p, FERRO, (x - 29, y, H + 255 + h), (x - 31, y, H + 285 + h), 60, 62, 22, 0.2); cyl(p, BRACE, (x - 31, y, H + 280 + h), (x - 31.4, y, H + 287 + h), 44, 44, 18)
    # il ponte del macello: paranchi, barili, rotoli di corda, un pezzo di balena appeso
    for x in (-560, 300): cyl(p, FERRO, (x, 0, H), (x, 0, H + 560), 26, 20, 14, 0.1); box(p, FERRO, (x, 0, H + 540), (44, 560, 36), bev=0.15); [tube(p, FERRO_S, [V(x, 0, H + 380), V(x, s * 200, H + 526)], 9, 9, 8, 6) for s in SY]; [catena(p, (x, s * 220, H + 520), (x, s * 220, H + 330), 9, 15) for s in SY]
    ball(p, CARNE_V, (-560, 220, H + 210), (74, 66, 128), disp=lambda d: 1 + 0.16 * rum(*(d * 60), 0.05)); ball(p, OSSO, (-560, 220, H + 120), (36, 34, 46)); ball(p, CARNE_V, (300, -220, H + 230), (84, 60, 104), disp=lambda d: 1 + 0.18 * rum(*(d * 60), 0.05, 4))
    for k in range(11): a = k * 2.4; cyl(p, (CUOIO_S, FERRO, ROSSO_S)[k % 3], (-200 + 130 * C(a), 250 * SN(a * 0.7), H), (-200 + 130 * C(a), 250 * SN(a * 0.7), H + 88), 34, 34, 16, 0.12); cyl(p, OTTONE, (-200 + 130 * C(a), 250 * SN(a * 0.7), H + 40), (-200 + 130 * C(a), 250 * SN(a * 0.7), H + 48), 36, 36, 16, 0.2)
    for x, y in ((520, 170), (520, -170), (-800, 0)): [ring_tube(p, CUOIO, [V(x + 48 * C(a), y + 48 * SN(a), H + 8 + k * 15) for a in np.arange(22) / 22 * PI2], 9, 7) for k in range(4)]
    return p


def bale_arpione():
    """La torretta dell'arpione: affusto, molla, l'arpione carico. Origine sul perno; punta a x ~330."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, 22), 74, 70, 26, 0.12); cyl(p, FERRO_S, (0, 0, 22), (0, 0, 74), 40, 32, 20, 0.1); box(p, ROSSO, (-6, 0, 98), (128, 62, 56), bev=0.15); [lamiera(p, (34, s * 70, 104), (10, 84, 118), R=rot(-10, s * 16, 0), mat=ROSSO_S) for s in SY]
    cyl(p, FERRO, (40, 0, 104), (176, 0, 108), 22, 19, 20, 0.08); [cyl(p, OTTONE, (56 + k * 34, 0, 104.6 + k), (66 + k * 34, 0, 105 + k), 26, 26, 20, 0.2) for k in range(4)]; cyl(p, ACCIAIO, (170, 0, 108), (282, 0, 111), 7, 7, 12); cyl(p, CROMO, (278, 0, 111), (350, 0, 113), 15, 0.8, 8, 0.02)
    for a in range(3): d = V(0, C(a * PI2 / 3), SN(a * PI2 / 3)); tube(p, CROMO, [V(318, 0, 112) + d * 6, V(296, 0, 111) + d * 26, V(268, 0, 110) + d * 34], 5, 1, 7, 12)
    for s in SY: molla(p, (-40, s * 40, 104), (90, s * 34, 106), 9, 9); cyl(p, CUOIO_S, (-78, s * 22, 100), (-112, s * 26, 92), 6, 6, 10)
    cyl(p, CUOIO, (-24, -34, 142), (-24, 34, 142), 26, 26, 18, 0.2); [cyl(p, FERRO, (-24, s * 34, 142), (-24, s * 41, 142), 36, 36, 20, 0.2) for s in SY]; tube(p, CUOIO, [V(-2, 0, 160), V(80, 4, 146), V(170, 8, 122), V(214, 4, 112)], 4, 4, 7, 24); return p


def bale_ruota():
    """La ruota a pale destra, coi denti. Origine sull'asse, gira attorno a Y; il pezzo sta da y 0 a 150."""
    p = Pezzo(); cyl(p, FERRO, (0, -6, 0), (0, 156, 0), 34, 34, 20, 0.12)
    for y in (12, 138):
        ring_tube(p, FERRO, [V(C(a) * 235, y, SN(a) * 235) for a in np.arange(48) / 48 * PI2], 13, 8); ring_tube(p, FERRO_S, [V(C(a) * 128, y, SN(a) * 128) for a in np.arange(36) / 36 * PI2], 9, 7)
        for k in range(12): a = k / 12 * PI2; tube(p, FERRO_S, [V(C(a) * 28, y, SN(a) * 28), V(C(a) * 236, y, SN(a) * 236)], 9, 8, 7, 4)
    for k in range(12): a = k / 12 * PI2; box(p, ROSSO_S if k % 2 else ROSSO, (C(a) * 226, 75, SN(a) * 226), (96, 140, 12), R=gira(-a), bev=0.12); [cyl(p, CROMO, (C(a) * 266, y, SN(a) * 266), (C(a) * 306, y, SN(a) * 306), 12, 1, 7, 0.02) for y in (30, 75, 120)]
    return p


# ================================================================ SEGUACI: IL PALOMBARO
def palo_corpo():
    """Una batisfera grande come una stanza con la testa da palombaro: oblo' davanti, bombole, tubi, zavorre."""
    p = Pezzo(); ball(p, OTTONE, (0, 0, 0), (150, 142, 148), seg=54, ring=34); cyl(p, OTTONE, (0, 0, 104), (0, 0, 160), 100, 84, 36, 0.1); ball(p, OTTONE, (0, 0, 172), (82, 80, 58), seg=36, ring=20)
    for a in np.arange(3): R = gira(a * PI / 3, "z"); ring_tube(p, FERRO, [R @ V(C(t) * 153, 0, SN(t) * 151) for t in np.arange(56) / 56 * PI2], 6.5, 8)
    ring_tube(p, FERRO, [V(C(t) * 153, SN(t) * 145, 0) for t in np.arange(56) / 56 * PI2], 9, 9); [ball(p, CROMO, (C(t) * 159, SN(t) * 151, 0), 4.2, seg=8, ring=6) for t in np.arange(30) / 30 * PI2]
    cyl(p, FERRO, (126, 0, 12), (168, 0, 14), 84, 78, 36, 0.12); ring_tube(p, FERRO_S, anello((170, 0, 14), 68, 40), 9, 9); ball(p, BRACE, (164, 0, 14), (13, 62, 62), seg=36, ring=18); [tube(p, FERRO, [V(176, y, 14 - z), V(186, y, 14), V(176, y, 14 + z)], 5, 5, 8, 10) for y, z in ((-34, 58), (0, 68), (34, 58))]; tube(p, FERRO, [V(176, -68, 14), V(186, 0, 14), V(176, 68, 14)], 5, 5, 8, 12); [ball(p, CROMO, (170, C(t) * 74, 14 + SN(t) * 74), 4.6, seg=8, ring=6) for t in np.arange(12) / 12 * PI2]
    for s in SY:
        cyl(p, FERRO, (58, s * 116, 40), (66, s * 148, 46), 34, 30, 22, 0.12); cyl(p, LENTE, (66, s * 147, 46), (66.6, s * 149, 46.4), 23, 23, 20); cyl(p, FERRO, (-10, s * 128, -10), (-10, s * 168, -14), 46, 40, 24, 0.12)
        cyl(p, ROSSO, (-150, s * 58, -76), (-150, s * 58, 108), 38, 38, 24, 0.14); [cyl(p, FERRO, (-150, s * 58, z), (-150, s * 58, z + 9), 41, 41, 24, 0.2) for z in (-44, 20, 78)]; cyl(p, OTTONE, (-150, s * 58, 106), (-150, s * 58, 132), 9, 7, 10); tube(p, GOMMA, [V(-150, s * 58, 130), V(-120, s * 66, 180), V(-60, s * 60, 190), V(-30, s * 50, 176)], 7, 7, 9, 26)
        lamiera(p, (0, s * 66, -156), (190, 54, 34), mat=FERRO); [box(p, FERRO_S, (-66 + k * 44, s * 66, -182), (34, 48, 20), bev=0.15) for k in range(4)]
        cyl(p, FERRO, (96, s * 74, 112), (126, s * 82, 116), 17, 22, 18, 0.12); cyl(p, BRACE, (125, s * 82, 116), (128, s * 82.6, 116.3), 18, 18, 16)
    [lamiera(p, V(C(a) * 143, SN(a) * 135, -52), (5, 62, 40), R=rot(0, math.degrees(a), 0) @ rot(-20, 0, 0), mat=(OTTONE, FERRO, ROSSO_S)[k % 3]) for k, a in enumerate((0.75, -0.75, 1.5, -1.5, 2.3, -2.3))]; cyl(p, FERRO, (0, 0, 218), (0, 0, 240), 40, 38, 24, 0.15); ring_tube(p, FERRO, [V(C(t) * 26, SN(t) * 26, 250) for t in np.arange(20) / 20 * PI2], 4, 7); cyl(p, FERRO, (-150, 0, 0), (-206, 0, 0), 44, 34, 24, 0.1)
    for i in range(7): t = i * 0.9; q = V(C(t), SN(t) * 0.9, -0.55 + 0.1 * (i % 3)); tube(p, CARNE_V, [q * 146, q * 156 + V(0, 0, 26), q * 150 + V(-18, 10, 56)], 6, 1.6, 7, 14)
    return p


def palo_braccio():
    """Il braccio di ferro: pistoni e una pinza a tre dita. Origine alla spalla, arriva a x ~250."""
    p = Pezzo(); ball(p, FERRO, (0, 0, 0), 36, seg=24, ring=16); cyl(p, ROSSO, (16, 6, -8), (110, 26, -34), 25, 22, 20, 0.1); ball(p, FERRO, (118, 28, -36), 28, seg=22, ring=14); cyl(p, ROSSO_S, (128, 27, -34), (200, 10, -12), 21, 19, 20, 0.1); cyl(p, FERRO, (198, 10, -12), (216, 6, -7), 27, 25, 20, 0.15)
    for d in (-18, 18): cyl(p, CROMO, (24, 6 + d, 16), (104, 26 + d, -8), 5, 5, 10); cyl(p, OTTONE, (20, 6 + d, 17), (62, 16 + d, 5), 8, 8, 12, 0.1)
    for k in range(3): a = k * PI2 / 3 + 0.5; d = V(-0.1, C(a), SN(a)); o = V(214, 6, -7); q = [o + d * 18, o + d * 46 + V(36, 0, 0), o + d * 40 + V(74, 0, 0), o + d * 8 + V(100, 0, 0)]; tube(p, FERRO, q, 11, 4, 9, 20); cyl(p, CROMO, q[2], q[3] + V(8, 0, 0), 7, 0.6, 7, 0.02); ball(p, OTTONE, q[1], 12, seg=14, ring=9)
    tube(p, GOMMA, [V(-6, 0, 30), V(60, 40, 24), V(130, 56, -20), V(200, 26, 6)], 5, 5, 8, 26); return p


def palo_carne():
    """Il braccio di carne: gonfio, cucito, con le unghie. Origine alla spalla."""
    p = Pezzo(); d = lambda q: 1 + 0.10 * rum(*(q * 50), 0.06); ball(p, FERRO, (0, 0, 0), (30, 40, 40), seg=22, ring=14); fila(p, CARNE_V, [(6, 0, 0), (50, 12, -14), (96, 24, -34), (124, 26, -40)], [(34, 34), (44, 42), (34, 32), (27, 26)], seg=26); fila(p, PELLE_G, [(116, 26, -40), (150, 24, -34), (196, 10, -16), (220, 4, -8)], [(28, 27), (35, 32), (26, 22), (20, 15)], seg=26)
    for k in range(5): x = 24 + k * 22; tube(p, GOMMA, [V(x, 6 + k * 4 - 26, 24 - k * 7), V(x + 5, 6 + k * 4, 33 - k * 7), V(x + 10, 6 + k * 4 + 26, 24 - k * 7)], 2.2, 2.2, 6, 10)
    for k in range(4): tube(p, CARNE_V, [V(20, -20 + k * 14, 26), V(70, -8 + k * 14, 22), V(120, 10 + k * 9, -8), V(190, -4 + k * 8, 6)], 4, 1.6, 7, 22)
    ball(p, PELLE_G, (232, 2, -4), (28, 32, 17), disp=d)
    for k in range(5): a = (k - 2) * 0.36 if k < 4 else -1.2; o = V(238, 2 + SN(a) * 26, -4); q = [o, o + V(30 * C(a), 26 * SN(a), 6), o + V(56 * C(a), 38 * SN(a), -4), o + V(70 * C(a), 38 * SN(a), -20)]; tube(p, PELLE_G, q, 10, 6, 10, 20); cyl(p, OSSO, q[2] + V(6, 0, -6), q[3] + V(6, 0, -14), 6, 0.8, 7, 0.02)
    return p


# ================================================================ FEDELI: LA MANO
def mano_palmo():
    """Il palmo aperto all'insu', dove si siede chi guida; il polso spezzato dietro, coi bracciali d'oro. z 0 = l'acqua."""
    p = Pezzo(); gob = lambda d: 1 + 0.035 * rum(*(d * 60), 0.05); ball(p, MARMO, (20, 0, 40), (160, 132, 42), exp=2.7, seg=48, ring=28, disp=gob)
    for s, x, y, a, b in ((1, -40, 70, 104, 52), (-1, -30, -74, 96, 44), (1, 118, 0, 48, 112)): ball(p, MARMO, (x, y, 62), (a, b, 26), seg=32, ring=18, disp=gob)
    fila(p, MARMO, [(-110, 0, 42), (-170, 0, 44), (-230, 0, 48), (-268, 0, 50)], [(104, 40), (80, 42), (78, 46), (84, 50)], seg=34)
    for x, r in ((-176, 84), (-226, 82)): ring_tube(p, ORO, [V(x, C(a) * r, 46 + SN(a) * (r * 0.58)) for a in np.arange(40) / 40 * PI2], 8, 9); [ball(p, LUCE if k % 2 else ORO, (x, C(a) * (r + 8), 46 + SN(a) * (r * 0.58 + 8)), 5, seg=10, ring=7) for k, a in enumerate(np.arange(14) / 14 * PI2)]
    for i in range(9): a = i * 0.7; pietra(p, (-276 - 7 * (i % 3), C(a) * 50, 50 + SN(a) * 28), (40, 38, 30), 80 + i, rotto=0.4, fitta=7)
    # le linee della mano sono d'oro, l'anima traspare dalle crepe
    for q in ([(104, 84, 92), (56, 56, 92), (10, 58, 92), (-60, 72, 92)], [(142, -84, 90), (112, -40, 91), (106, 20, 91), (136, 84, 90)], [(-100, -60, 88), (-40, -84, 91), (30, -80, 91), (90, -84, 91)]): tube(p, ORO, [V(*c) for c in q], 2.6, 1.6, 8, 40)
    for k in range(6): a = k * 1.05; tube(p, LUCE, [V(-40 + 90 * C(a), 118 * SN(a), 30), V(-30 + 110 * C(a), 126 * SN(a), 40), V(-20 + 96 * C(a + 0.2), 118 * SN(a + 0.2), 56)], 2.4, 0.7, 6, 12)
    pietra(p, (-34, 0, 88), (74, 72, 24), 5); pietra(p, (-78, 0, 128), (22, 76, 84), 6); arco(p, -66, 0, 98, 44, 60, r=3, vetro=6, asse="x"); ring_tube(p, ORO, [V(-90, C(a) * 52, 168 + SN(a) * 52) for a in np.arange(40) / 40 * PI2], 3.6, 9); [cyl(p, ORO, (-90, C(a) * 55, 168 + SN(a) * 55), (-90, C(a) * 74, 168 + SN(a) * 74), 2.6, 0.3, 6, 0.02) for a in np.arange(18) / 18 * PI2]
    for s in SY: tube(p, ORO, [V(-10, s * 40, 90), V(10, s * 44, 124), V(20, s * 34, 132)], 3, 2.4, 8, 14); ball(p, LUCE, (22, s * 32, 133), 6, seg=14, ring=9)
    return p


def dito(p, L, r, piega, seme):
    f = [V(0, 0, 0)]; a = 0.0; nodi = []
    for k, l in enumerate((0.42, 0.32, 0.26)):
        a += piega[k]; f.append(f[-1] + V(C(a), 0, SN(a)) * L * l); nodi.append(a)
    loft(p, MARMO, spline(f, 26), [(r * (1 - 0.34 * t) * (1 + 0.08 * C(t * 19)), r * 0.92 * (1 - 0.36 * t) * (1 + 0.07 * C(t * 19))) for t in np.linspace(0, 1, 26)], ref=(0, 1, 0), seg=22)
    e = f[-1]; d = V(C(a), 0, SN(a)); n = V(-SN(a), 0, C(a)); ball(p, MARMO, e, r * 0.63, seg=20, ring=14); ball(p, LUCE, e + d * r * 0.62, r * 0.2, seg=12, ring=8)
    ball(p, MARMO_D, e - n * r * 0.44 + d * r * 0.1, (r * 0.52, r * 0.40, r * 0.2), R=gira(-a), seg=16, ring=10)      # l'unghia, sotto
    for k in (1, 2): c = f[k]; ring_tube(p, ORO, [c + V(0, C(t), 0) * r * 0.93 + V(-SN(nodi[k - 1]), 0, C(nodi[k - 1])) * SN(t) * r * 0.86 for t in np.arange(28) / 28 * PI2], r * 0.09, 7)
    tube(p, LUCE, [f[0] + V(10, r * 0.86, r * 0.3), (f[0] + f[1]) / 2 + V(0, r * 0.9, r * 0.1), f[1] + V(-6, r * 0.8, r * 0.4)], 1.8, 0.6, 6, 12)


def mano_dito(): p = Pezzo(); dito(p, 230, 31, (-0.02, 0.20, 0.30), 1); return p
def mano_pollice(): p = Pezzo(); dito(p, 176, 36, (0.10, 0.22, 0.26), 2); return p


# ================================================================ FEDELI: L'ARCA DALLE CENTO MANI (nave da 34 m)
def arca_scafo():
    """Un'arca di marmo con un tempio sul ponte; a prua un angelo con le ali aperte."""
    p = Pezzo(); H = 270
    def fn(u, v, s): x = -1500 + 3000 * u; w = 390 * (1 - max(0, (u - 0.58) / 0.42) ** 2.3) * (1 - 0.72 * max(0, (0.24 - u) / 0.24) ** 2); k = 0.34 + 0.66 * v ** 0.5; return V(x + 160 * (v - 0.5) * (2 * u - 1) * abs(2 * u - 1), s * max(4, w * k), -170 + (H + 170 + 200 * abs(2 * u - 1) ** 3) * v), unit(V(0.4 * (2 * u - 1), s, -0.3))
    for s in SY:
        grid_plate(p, MARMO, lambda u, v: fn(u, v, s), 64, 22, 26, trim=ORO, trim_r=12)
        for v in (0.40, 0.62, 0.84): tube(p, ORO, [fn(u, v, s)[0] + fn(u, v, s)[1] * 28 for u in np.linspace(0.01, 0.97, 44)], 9, 9, 8)
        for k in range(9): q, n = fn(0.14 + k * 0.09, 0.73, s); ring_tube(p, ORO, [q + n * 28 + V(C(a), 0, SN(a)) * 40 for a in np.arange(26) / 26 * PI2], 7, 8); ball(p, VETRO[k % 5], q + n * 22, (36, 12, 36), seg=22, ring=12)
        bordo = lambda u: fn(u, 1, s)[0] - V(0, s * 16, 0)
        for u in np.linspace(0.05, 0.95, 34): cyl(p, MARMO, bordo(u) - V(0, 0, 10), bordo(u) + V(0, 0, 66), 11, 14, 10, 0.2)
        tube(p, MARMO, [bordo(u) + V(0, 0, 74) for u in np.linspace(0.04, 0.96, 40)], 17, 17, 8); tube(p, ORO, [bordo(u) + V(0, s * 16, 82) for u in np.linspace(0.04, 0.96, 40)], 5, 5, 7)
        for k in range(5): x = -620 + k * 230; arco(p, x, s * 226, H + 26, 124, 260, r=10, vetro=30 + k + s); cyl(p, MARMO, (x + 115, s * 250, H + 20), (x + 115, s * 250, H + 330), 26, 23, 18, 0.05); cyl(p, ORO, (x + 115, s * 250, H + 318), (x + 115, s * 250, H + 338), 31, 34, 18, 0.2); guglia(p, (x + 115, s * 250, H + 350), 150, 18)
        grid_plate(p, MARMO_D, lambda u, v: (V(-760 + 1220 * u, s * (270 - 270 * v), H + 350 + 170 * v ** 0.9), V(0, s * 0.55, 0.8)), 36, 12, 14, trim=ORO, trim_r=5)
    pietra(p, (-1490, 0, 60), (70, 210, 460), 7, fitta=16)
    grid_plate(p, MARMO_D, lambda u, v: (V(-1440 + 2800 * u, (2 * v - 1) * max(6, abs(fn(u, 0.93, 1)[0][1]) - 8), H + 160 * abs(2 * u - 1) ** 3), V(0, 0, 1)), 40, 16, 18); pietra(p, (-150, 0, H + 180), (1180, 420, 330), 5, fitta=22); [cyl(p, ORO, (-740 + k * 109, 0, H + 512), (-740 + k * 109, 0, H + (610 if k % 2 else 570)), 7, 0.8, 7, 0.02) for k in range(12)]
    arco(p, 462, 0, H + 20, 150, 240, r=11, vetro=41, asse="x"); ring_tube(p, ORO, anello((470, 0, H + 380), 70, 40), 9, 9); ball(p, LUCE, (462, 0, H + 380), (16, 52, 52)); pietra(p, (440, 0, H + 200), (50, 520, 380), 6, fitta=18)
    # l'angelo di prua: busto, capo coperto, ali, la luce tra le mani
    b = V(1470, 0, 560); fila(p, MARMO, [b + V(-110, 0, -300), b + V(-50, 0, -170), b + V(0, 0, -40), b + V(16, 0, 60), b + V(18, 0, 104)], [(120, 90), (80, 66), (70, 52), (84, 48), (28, 26)], seg=30); ball(p, MARMO, b + V(34, 0, 150), (38, 33, 46), seg=26, ring=18); shell(p, MARMO_D, b + V(20, 0, 150), 54, (0, 360), (-6, 88), 7, nu=36, nv=14); ring_tube(p, ORO, [b + V(-20, C(a) * 82, 170 + SN(a) * 82) for a in np.arange(40) / 40 * PI2], 6, 9)
    for s in SY: tube(p, MARMO, [b + V(10, s * 78, 60), b + V(50, s * 110, -20), b + V(120, s * 60, -40), b + V(150, s * 16, -10)], 24, 13, 14, 30); w = Pezzo(); MA.ala(w, 520, 14, 700 + s, k=1.6); p.join(w, np.diag([1, s, 1]) @ gira(0.35, "z"), b + V(-40, s * 40, 60))
    ball(p, LUCE, b + V(168, 0, 6), 26, seg=22, ring=14); [cyl(p, LUCE, b + V(168, 0, 6), b + V(168 + 60 * C(a), 60 * SN(a), 6), 3, 0.3, 6, 0.02) for a in np.arange(10) / 10 * PI2]
    for k in range(5): a = (k - 2) * 0.42; tube(p, MARMO_D, [V(-1480, SN(a) * 120, 330), V(-1640, SN(a) * 200, 520), V(-1600, SN(a) * 230, 700 - 60 * abs(k - 2))], 30, 6, 10, 26); ball(p, ORO, (-1600, SN(a) * 230, 706 - 60 * abs(k - 2)), 14, seg=14, ring=9)
    return p


def arca_remo():
    """Un braccio di marmo lungo che rema con la mano aperta (destro). Origine alla spalla, la mano a (0, 330, -330)."""
    p = Pezzo(); ball(p, MARMO, (0, 0, 0), 48, seg=26, ring=18); ring_tube(p, ORO, [V(C(a) * 44, 26, SN(a) * 44) for a in np.arange(30) / 30 * PI2], 7, 8); fila(p, MARMO, [(0, 10, 0), (4, 80, 10), (6, 160, -20), (4, 205, -60)], [(38, 38), (44, 42), (34, 32), (28, 28)], ref=(1, 0, 0), seg=26); fila(p, MARMO, [(4, 200, -56), (8, 235, -120), (6, 270, -200), (4, 292, -256)], [(30, 30), (38, 35), (27, 25), (19, 17)], ref=(1, 0, 0), seg=26); ball(p, MARMO, (4, 204, -60), 31, seg=22, ring=14)
    for t, r in ((0.5, 30), (0.8, 25)): c = V(4, 200 + 92 * t, -56 - 200 * t); u = unit(V(0, 92, -200)); w = np.cross(u, V(1, 0, 0)); ring_tube(p, ORO, [c + V(1, 0, 0) * C(a) * r * 1.16 + w * SN(a) * r * 1.1 for a in np.arange(28) / 28 * PI2], 5, 8)
    ball(p, MARMO, (4, 306, -290), (38, 17, 42), R=rot(0, 0, 24), seg=26, ring=16)
    for k in range(4): x = -26 + k * 20; tube(p, MARMO, [V(x, 316, -316), V(x * 1.35, 328, -356), V(x * 1.5, 330, -392), V(x * 1.5, 326, -416 + 8 * abs(k - 1.5))], 11, 6, 10, 18)
    tube(p, MARMO, [V(36, 300, -282), V(62, 312, -308), V(72, 322, -340)], 12, 7, 10, 14); tube(p, LUCE, [V(34, 60, 24), V(42, 110, 6), V(36, 150, -8), V(36, 190, -40)], 3, 1, 6, 18); return p


def arca_vela():
    """La vela: un rosone di vetro alto dieci metri. Origine al piede dell'albero."""
    p = Pezzo(); cyl(p, MARMO, (0, 0, 0), (0, 0, 420), 34, 26, 22, 0.04); [cyl(p, ORO, (0, 0, z), (0, 0, z + 16), 38, 38, 22, 0.2) for z in (0, 190, 396)]; c = V(0, 0, 780); R = 360
    for r, t in ((R, 20), (R * 0.68, 12), (R * 0.32, 12)): ring_tube(p, ORO if r < R else MARMO, [c + V(0, C(a), SN(a)) * r for a in np.arange(64) / 64 * PI2], t, 10)
    ring_tube(p, ORO, [c + V(14, C(a) * R, SN(a) * R) for a in np.arange(64) / 64 * PI2], 6, 8)
    for k in range(16):
        a = (k + 0.5) / 16 * PI2; tube(p, MARMO, [c + V(0, C(a), SN(a)) * R * 0.32, c + V(0, C(a), SN(a)) * R], 8, 8, 8, 4)
        for r0, r1, m in ((0.34, 0.66, k), (0.70, 0.97, k + 2)): grid_plate(p, VETRO[m % 5], lambda u, v: (c + V(0, C(a + (v + 0.08) * PI2 / 16 * 0.86), SN(a + (v + 0.08) * PI2 / 16 * 0.86)) * R * (r0 + (r1 - r0) * u), V(1, 0, 0)), 5, 5, 6)
    ball(p, LUCE, c, (18, R * 0.27, R * 0.27), seg=32, ring=16); [guglia(p, c + V(0, C(a) * (R + 14), SN(a) * (R + 14)), 110 if a > 1.5 else 90, 14) for a in (0.6, 1.1, 1.57, 2.04, 2.54)]; return p


# ================================================================ FEDELI: LA MANTA DI VETRATE
def manta_f(u, v): x = 190 - 60 * v - 300 * u + 150 * u * v ** 1.6 - 60 * v ** 2; return V(x, 40 + 330 * v, 26 * (1 - v) * SN(PI * min(1, u * 0.9 + 0.08)) + 34 * v ** 2)


def vetrata(p, f, nu, nv, sp=5.0, seme=0):
    """Una superficie di vetri colorati tenuti da piombi d'oro. f(u, v) -> punto."""
    rs = np.random.RandomState(seme); e = 1e-3
    def nr(u, v): return unit(np.cross(f(u + e, v) - f(u - e, v), f(u, v + e) - f(u, v - e)))
    sg = 1 if nr(0.5, 0.5)[2] > 0 else -1
    for i in range(nu):
        for j in range(nv): grid_plate(p, VETRO[rs.randint(5)], lambda u, v: (f((i + 0.06 + 0.88 * u) / nu, (j + 0.06 + 0.88 * v) / nv), sg * nr((i + 0.5) / nu, (j + 0.5) / nv)), 3, 3, sp)
    for i in range(nu + 1): tube(p, ORO, [f(i / nu, v) for v in np.linspace(0, 1, 18)], sp * 0.75, sp * 0.55, 7)
    for j in range(nv + 1): tube(p, ORO, [f(u, j / nv) for u in np.linspace(0, 1, 18)], sp * 0.75, sp * 0.75, 7)


def manta_corpo():
    """Il corpo: spina di marmo, cabina a vetrata, le due corna davanti, la bocca di luce."""
    p = Pezzo(); fila(p, MARMO, [(230, 0, 0), (180, 0, 2), (60, 0, 6), (-80, 0, 4), (-190, 0, 0), (-240, 0, 0)], [(38, 14), (64, 30), (76, 46), (62, 38), (34, 22), (16, 12)], seg=36, exp=2.4); vetrata(p, lambda u, v: V(150 - 170 * u, C(PI * v) * 52 * (0.55 + 0.45 * SN(PI * (0.15 + 0.8 * u))), 30 + SN(PI * v) * 46 * SN(PI * (0.12 + 0.8 * u))), 5, 7, 4, 3)
    for k in range(9): x = -40 - k * 22; cyl(p, ORO, (x, 0, 44 - k * 2.6), (x - 16, 0, 78 - k * 5), 6, 0.6, 8, 0.02)
    for s in SY:
        tube(p, MARMO, [V(196, s * 52, 0), V(248, s * 64, -6), V(292, s * 54, -16), V(312, s * 36, -22)], 19, 6, 14, 26); tube(p, ORO, [V(204, s * 62, 6), V(250, s * 76, 0), V(292, s * 64, -12)], 3, 2, 8, 18); ball(p, LUCE, (150, s * 66, 8), (15, 10, 12), seg=20, ring=12); ring_tube(p, ORO, [V(150 + C(a) * 19, s * 70, 8 + SN(a) * 16) for a in np.arange(24) / 24 * PI2], 3, 8)
        lettere(p, -120, 60, s * 60, -14, 9, 13, 8 + s, giu=True); [tube(p, LUCE, [V(20 - k * 20, s * 40, -34), V(14 - k * 20, s * 58, -26), V(18 - k * 20, s * 68, -14)], 2.6, 1, 6, 10) for k in range(5)]
    for k in range(5): tube(p, ORO, [V(150 + k * 14, C(a) * (70 - k * 4), 4 + SN(a) * (35 - k * 3.4)) for a in np.linspace(0.25, PI - 0.25, 18)], 2.0, 2.0, 7)
    ball(p, BUIO, (222, 0, -4), (14, 34, 10)); ball(p, LUCE, (226, 0, -4), (12, 24, 5)); return p


def manta_ala():
    """L'ala destra di vetrata, orlata di marmo. Origine sul fianco."""
    p = Pezzo(); f = lambda u, v: manta_f(u, v) - V(0, 40, 0); vetrata(p, f, 7, 8, 5, 11); tube(p, MARMO, [f(0, v) for v in np.linspace(0, 1, 20)], 13, 4, 12); tube(p, MARMO, [f(1, v) for v in np.linspace(0, 1, 20)], 7, 3, 10); [cyl(p, ORO, f(0, v), f(0, v) + V(24, 7, 0), 4.4, 0.3, 7, 0.02) for v in np.linspace(0.12, 0.96, 12)]; [SA.piuma(p, f(1, v), f(1, v) + V(-62 - 26 * SN(v * PI), 20 * v, 4), 17, V(0, 0, 1), 900 + int(v * 99), chiaro=1.0) for v in np.linspace(0.04, 0.98, 18)]; return p


def manta_coda():
    p = Pezzo(); tube(p, MARMO, [V(10, 0, 0), V(-90, 0, 4), V(-210, 0, -4), V(-330, 0, 8)], 13, 3, 12, 40); [ring_tube(p, ORO, anello((-30 - k * 44, 0, 2), 14 - k * 1.3, 18), 2.4, 7) for k in range(7)]; cyl(p, CROMO, (-326, 0, 8), (-400, 0, 14), 7, 0.5, 8, 0.02); [grid_plate(p, VETRO[k], lambda u, v: (V(-20 - 60 * u - 26 * v, s * (8 + 40 * v) * (1 - 0.3 * u), 4 + 10 * v), V(0, 0, 1)), 6, 5, 4, trim=ORO, trim_r=2.4) for k, s in enumerate(SY)]; return p


# ================================================================ FNORD: IL PATTINATORE
def patti_corpo():
    """Un insetto che cammina sull'acqua: corpo stretto e lungo, due selle vive sul dorso. z 0 = l'acqua, il corpo a z ~110."""
    p = Pezzo(); fila(p, LACCA_C, [(150, 0, 112), (100, 0, 116), (0, 0, 118), (-120, 0, 112), (-240, 0, 106), (-300, 0, 112)], [(26, 20), (42, 30), (46, 32), (38, 27), (22, 16), (5, 4)], seg=30)
    for k in range(9): x = 110 - k * 42; w = 45 - 0.0004 * (x - 10) ** 2 * (1 if x > 0 else 0.9); grid_plate(p, LACCA, lambda u, v: (lambda a: (V(x + 24 - 50 * u, SN(a) * max(9, w) * (1.06 + 0.06 * u), 116 + C(a) * max(8, w * 0.72) * (1.04 + 0.1 * u)), unit(V(-0.2, SN(a), C(a)))))(math.radians(-104 + 208 * v)), 7, 22, 3, trim=OSSO, trim_r=1.5)
    for x in (52, -44): ring_tube(p, OSSO, [V(x + 34 * C(a), 25 * SN(a), 152 + 3 * SN(3 * a)) for a in np.arange(30) / 30 * PI2], 3.6, 8); ball(p, CARNE_V, (x, 0, 148), (32, 23, 7)); [tube(p, OSSO, [V(x + 28, s * 14, 150), V(x + 38, s * 17, 170), V(x + 32, s * 12, 186)], 3.2, 1.2, 8, 12) for s in SY]
    for s in SY:
        [ball(p, ACIDO, (70 - k * 44, s * 42, 104), (9, 5, 6), seg=14, ring=9) for k in range(5)]; [ball(p, TEND, (x, s * 34, 98), (17, 14, 13), seg=18, ring=12) for x in (92, 24, -46)]; tube(p, LACCA, [V(-286, s * 4, 112), V(-330, s * 16, 124), V(-372, s * 22, 148)], 4, 0.6, 7, 14)
    for k in range(8):
        for s in SY: cyl(p, OSSO, (96 - k * 40, s * (24 - k), 146 - 0.0002 * (k * 40) ** 2), (76 - k * 40, s * (34 - k), 166 - 0.0002 * (k * 40) ** 2), 4.6, 0.5, 7, 0.02)
    setole(p, (-60, 0, 114), (190, 46, 34), 150, 31, 9, -0.9, r=0.6); return p


def patti_testa():
    """La testa col becco che sputa acido. Origine sul collo."""
    p = Pezzo(); ball(p, LACCA_C, (24, 0, 0), (32, 27, 21), seg=28, ring=18); grid_plate(p, LACCA, lambda u, v: (V(-6 + 52 * u, (v - 0.5) * 52 * (1 - 0.5 * u * u), 17 + 6 * SN(PI * v) - 12 * u * u), V(0.2, 0, 1)), 12, 14, 3, trim=OSSO, trim_r=1.6)
    for s in SY: occhio(p, (32, s * 25, 6), (17, 13, 15), None, BUIO, 0.2); ball(p, ACIDO, (44, s * 32, 12), 3, seg=8, ring=6); tube(p, LACCA_C, [V(44, s * 9, 14), V(86, s * 26, 46), V(140, s * 48, 52), V(184, s * 60, 40)], 2.6, 0.5, 7, 24); tube(p, OSSO, [V(46, s * 13, -10), V(68, s * 20, -16), V(84, s * 8, -20)], 5, 0.8, 8, 14)
    tube(p, OSSO, [V(48, 0, -8), V(74, 0, -20), V(104, 0, -26)], 8, 2.6, 10, 18); ball(p, ACIDO, (105, 0, -26), 4, seg=10, ring=7); setole(p, (22, 0, 0), (32, 27, 21), 60, 32, 7, -0.4, r=0.5); return p


def patti_zampa():
    """La zampa lunga destra che pattina: il piede sta piatto sull'acqua. Origine all'anca (z 98), il piede a (20, 330, -98)."""
    p = Pezzo(); fila(p, LACCA_C, [(0, 0, 0), (4, 60, 46), (8, 130, 74), (10, 166, 74)], [(12, 10), (13, 10), (9, 8), (8, 8)], ref=(1, 0, 0), seg=16); ball(p, TEND, (10, 168, 73), 10, seg=16, ring=10); fila(p, LACCA, [(10, 168, 73), (12, 230, 10), (14, 290, -60), (16, 322, -94)], [(9, 8), (8, 7), (5, 5), (3.4, 3.4)], ref=(1, 0, 0), seg=14); ball(p, TEND, (16, 322, -94), 6, seg=12, ring=8)
    fila(p, OSSO, [(-34, 326, -97), (10, 330, -98), (70, 332, -98), (108, 330, -92)], [(3, 2), (9, 3), (8, 3), (2, 1)], seg=12)
    for i in range(15): c = V(-26 + i * 9, 330, -98); [cyl(p, OSSO, c, c + V(-5, s * 15, 1), 1.1, 0.15, 5, 0.02) for s in SY]
    for i in range(12): t = i / 12; c = V(10 + 5 * t, 172 + 140 * t, 68 - 150 * t); cyl(p, OSSO, c, c + V(-9, 6, 5), 1.4, 0.2, 5, 0.02)
    return p


# ================================================================ FNORD: IL GRANCHIO NIDO (corazza da 18 m)
def gran_corpo():
    """La corazza larga col nido sopra: crateri vivi da cui escono i soldati, coralli d'osso, spugne. Origine a terra; il ventre a z ~330."""
    p = Pezzo(); Z = 470; ball(p, LACCA_C, (0, 0, Z - 30), (660, 800, 150), exp=2.5, seg=64, ring=30)
    r = lambda a: 1 + 0.05 * abs(SN(a * 7)); fc = lambda u, v: (lambda a: (V(C(a) * 720 * u * r(a), SN(a) * 880 * u * r(a), Z + 210 * (1 - u ** 2.6) + 14 * SN(u * 16) * C(a * 9) * u), unit(V(C(a) * u, SN(a) * u, 0.7))))(v * PI2); grid_plate(p, LACCA, fc, 34, 96, 18, trim=OSSO, trim_r=11)
    for i in range(14): tube(p, LACCA_C, [fc(u, (i + 0.5) / 14 + 0.012 * SN(u * 9 + i))[0] + V(0, 0, 9) for u in np.linspace(0.30, 0.97, 16)], 15, 9, 8)      # le coste
    for k, u0 in enumerate((0.52, 0.76)): tube(p, OSSO, [fc(u0 + 0.025 * SN(i * 1.7), i / 56)[0] + V(0, 0, 8) for i in range(57)], 7, 7, 7)
    for i in range(60): u, v = 0.36 + 0.6 * ((i * 0.618) % 1), (i * 0.377) % 1; q, n = fc(u, v); ball(p, LACCA_C if i % 3 else OSSO, q, (26 + 12 * (i % 4), 24 + 9 * (i % 3), 20), seg=12, ring=8)
    for i in range(26): a = i / 26 * PI2; q = fc(0.99, i / 26)[0]; d = V(C(a), SN(a), 0.25); cyl(p, OSSO, q - d * 10, q + d * (74 + 34 * (i % 3)), 21, 1.6, 9, 0.02)
    # il nido
    for i, (x, y, k) in enumerate(((60, 0, 150), (-260, 270, 110), (-260, -270, 110), (-440, 0, 96), (190, 380, 90), (190, -380, 90))):
        z = Z + 200 - 0.0003 * (x * x + y * y); loft(p, TEND, [V(x, y, z - 50), V(x, y, z + 20), V(x, y, z + 80), V(x, y, z + 104)], [(k * 1.35, k * 1.35), (k * 1.12, k * 1.12), (k * 0.96, k * 0.96), (k * 0.84, k * 0.84)], ref=(1, 0, 0), seg=30); ring_tube(p, OSSO, [V(x + k * 0.86 * C(a), y + k * 0.86 * SN(a), z + 104 + 6 * SN(5 * a)) for a in np.arange(36) / 36 * PI2], 13, 9); ball(p, CARNE_V, (x, y, z + 92), (k * 0.8, k * 0.8, 24), seg=26, ring=12)
        for g in range(4): a = g * 1.6 + i; ball(p, LARVA, (x + k * 1.25 * C(a), y + k * 1.25 * SN(a), z + 20), (30, 26, 36), seg=18, ring=12); ball(p, ACIDO, (x + k * 0.42 * C(a), y + k * 0.42 * SN(a), z + 108), (17, 17, 13), seg=14, ring=9)
    rs = np.random.RandomState(8)
    for i in range(34):
        u, v = 0.35 + 0.55 * rs.rand(), rs.rand(); q, n = fc(u, v); h = 40 + 70 * rs.rand()
        if i % 3 == 0: [tube(p, OSSO, [q, q + n * h * 0.6 + V(C(g) * 14, SN(g) * 14, 0), q + n * h * 1.3 + V(C(g) * 40, SN(g) * 40, 0)], 8, 2, 7, 12) for g in (0, 2.1, 4.2)]
        else: [cyl(p, PELLE if i % 2 else OSSO, q + V(g * 17 - 17, (g % 2) * 15, -6), q + V(g * 17 - 17, (g % 2) * 15, 0) + n * h * (0.35 + 0.12 * g), 13, 9, 10, 0.12) for g in range(3)]
    # il muso: bocca a piastre, barbigli, gola d'acido
    for s in SY: [box(p, LACCA, (690, s * (38 + k * 58), Z - 40 - k * 6), (44, 50, 110 - k * 14), R=rot(0, s * (8 + k * 12), 0), bev=0.3) for k in range(3)]; [tube(p, TEND, [V(700, s * (20 + k * 34), Z - 96), V(748, s * (26 + k * 40), Z - 150), V(744, s * (18 + k * 34), Z - 214)], 10, 2, 8, 16) for k in range(4)]; [ball(p, TEND, (260 - k * 190, s * 700, Z - 60), (76, 70, 58), seg=20, ring=12) for k in range(4)]; tube(p, LACCA_C, [V(690, s * 200, Z + 30), V(860, s * 300, Z + 130), V(1040, s * 420, Z + 120)], 11, 1.6, 8, 24)
    ball(p, ACIDO, (712, 0, Z - 40), (16, 30, 40), seg=20, ring=12); setole(p, (0, 0, Z - 60), (640, 780, 130), 170, 33, 46, -0.95, r=3.4); return p


def gran_occhio():
    """L'occhio sul peduncolo (destro). Origine alla base."""
    p = Pezzo(); fila(p, LACCA_C, [(0, 0, 0), (26, 10, 60), (44, 18, 120)], [(26, 26), (20, 20), (25, 25)], ref=(0, 1, 0), seg=18); occhio(p, (54, 20, 156), (44, 42, 48), None, BUIO, 0.15); ring_tube(p, OSSO, [V(46 + 40 * C(a), 19 + 40 * SN(a), 126) for a in np.arange(28) / 28 * PI2], 6, 8); ball(p, ACIDO, (92, 26, 170), (8, 10, 12), seg=12, ring=8); setole(p, (24, 10, 60), (26, 26, 60), 34, 34, 22, -0.8, r=1.6); return p


def gran_chela():
    """La chela enorme destra (il pezzo fisso e il dito). Origine alla spalla; punta a x ~900."""
    p = Pezzo(); fila(p, LACCA_C, [(0, 0, 0), (120, 110, 40), (260, 190, 30), (340, 200, 10)], [(72, 66), (90, 80), (74, 70), (60, 58)], seg=26); ball(p, TEND, (350, 200, 8), 66, seg=24, ring=16); ball(p, LACCA, (520, 170, 6), (210, 120, 150), exp=2.4, seg=44, ring=26)
    q = [V(650, 210, -40), V(780, 214, -70), V(900, 170, -50), V(960, 110, -10)]; tube(p, LACCA, q, 74, 8, 16, 36); w = [V(620, 130, 86), V(760, 116, 130), V(890, 96, 100), V(958, 90, 30)]; tube(p, LACCA_C, w, 64, 7, 16, 36); ball(p, TEND, (620, 130, 80), (60, 56, 52), seg=20, ring=13)
    for i in range(8): t = i / 7; a = q[0] + (q[2] - q[0]) * t; b = w[0] + (w[2] - w[0]) * t; ball(p, OSSO, a + V(0, -24, 54 - 20 * t), (20, 17, 24 - 8 * t), seg=12, ring=8); ball(p, OSSO, b + V(0, 14, -42 + 16 * t), (18, 15, 22 - 7 * t), seg=12, ring=8)
    for i in range(9): a = i * 0.7; c = V(420 + i * 24, 170 + 116 * C(a), 6 + 146 * abs(SN(a))); cyl(p, OSSO, c, c + V(-10, 40 * C(a), 46 * abs(SN(a)) + 6), 15, 1.4, 8, 0.02)
    setole(p, (520, 170, 6), (210, 120, 150), 70, 35, 36, -0.7, r=2.4); return p


def gran_zampa():
    """Una zampa destra, alta 4 metri. Origine all'anca (z ~410), la punta a (0, 640, -410)."""
    p = Pezzo(); fila(p, LACCA_C, [(0, 0, 0), (0, 150, 120), (0, 290, 190), (0, 370, 180)], [(56, 48), (62, 50), (50, 42), (40, 38)], ref=(1, 0, 0), seg=22); ball(p, TEND, (0, 380, 176), 46, seg=20, ring=13); fila(p, LACCA, [(0, 384, 176), (0, 470, 60), (0, 560, -140), (0, 600, -240)], [(44, 40), (46, 38), (30, 28), (24, 22)], ref=(1, 0, 0), seg=20); ball(p, TEND, (0, 600, -240), 28, seg=16, ring=11); fila(p, OSSO, [(0, 600, -240), (0, 626, -320), (0, 640, -416)], [(24, 22), (17, 15), (2, 2)], ref=(1, 0, 0), seg=14)
    for i in range(7): t = i / 7; c = V(0, 410 + 170 * t, 170 - 350 * t); cyl(p, OSSO, c, c + V(0, 52, 30), 11, 1, 7, 0.02); [cyl(p, OSSO, c, c + V(s * 50, 20, 6), 8, 0.8, 7, 0.02) for s in SY]
    setole(p, (0, 200, 130), (54, 190, 60), 50, 36, 30, -0.9, r=2.0); return p


# ================================================================ FNORD: L'ABISSALE
def abis_corpo():
    """Un pesce di fondale gonfio: pelle molle, piastre, occhi piccoli, la gola dove si sta dentro. Origine al centro."""
    p = Pezzo(); ball(p, LACCA_C, (-30, 0, 10), (260, 158, 168), seg=60, ring=36, disp=lambda d: (1 - 0.30 * max(0, -d[0]) ** 2) * (1 + 0.06 * rum(*(d * 90), 0.05) + 0.022 * rum(*(d * 90), 0.16, 5)) * (1 - 0.18 * max(0, d[0]) * max(0, -d[2] + 0.2)))
    for k in range(6): x = 120 - k * 58; w = 1.03 - 0.0000055 * (x + 30) ** 2; grid_plate(p, LACCA, lambda u, v: (lambda a: (V(x - 62 * u, SN(a) * 158 * w * (1 + 0.05 * u) * (1 - 0.30 * max(0, (-x - 60 + 62 * u) / 260) ** 1.3), 12 + C(a) * 168 * w * (1 + 0.05 * u) * (1 - 0.30 * max(0, (-x - 60 + 62 * u) / 260) ** 1.3)), unit(V(-0.2, SN(a), C(a)))))(math.radians(-74 + 148 * v)), 8, 34, 7, trim=OSSO, trim_r=3.4); cyl(p, OSSO, (x - 40, 0, 172 * w - k * 4), (x - 84, 0, 232 * w - k * 12), 11, 0.9, 8, 0.02)
    # la bocca di sopra: gengiva, denti lunghissimi, il palato
    q = [V(150 + 78 * C(a), 132 * SN(a), 14 - 14 * C(a)) for a in np.linspace(-1.75, 1.75, 40)]; tube(p, LACCA_C, [c + V(2.4 * C(i * 1.9), 0, 5 + 2 * SN(i * 2.3)) for i, c in enumerate(q)], 14, 14, 10); tube(p, CARNE_V, [c + V(-9, 0, -8) for c in q], 9, 9, 9); ball(p, GOLA, (112, 0, 0), (92, 114, 44)); ball(p, ACIDO, (70, 0, -14), (34, 52, 22), seg=22, ring=12)
    for i in range(27): a = -1.6 + i * 3.2 / 26; h = 0.5 + 0.8 * ((i * 7) % 5) / 4; c = V(150 + 76 * C(a), 130 * SN(a), 8 - 14 * C(a)); tube(p, DENTE, [c, c + V(18 * C(a), 12 * SN(a), -42 * h), c + V(4 * SN(i * 3.0), 0, -96 * h)], 4.4 + 1.6 * h, 0.4, 7, 14)
    for s in SY:
        ball(p, TEND, (138, s * 112, 88), (27, 20, 25), seg=24, ring=16); ball(p, LARVA, (146, s * 122, 90), (17, 13, 16), seg=22, ring=14); ball(p, BUIO, (156, s * 130, 91), (6, 5, 7), seg=12, ring=8); [tube(p, LACCA, [V(112 + 13 * k, s * 108, 112 + 5 * SN(k)), V(120 + 13 * k, s * 126, 117), V(130 + 13 * k, s * 136, 108)], 7, 2, 7, 10) for k in range(4)]; [tube(p, TEND, [V(160 - k * 60, s * (126 + k * 12), -10), V(120 - k * 60, s * (146 + k * 6), 22 + 12 * k), V(60 - k * 60, s * (152 - k * 8), 60)], 5, 1.4, 7, 20) for k in range(3)]; [tube(p, ACIDO, [V(90, s * (60 + 22 * k), -20), V(60, s * (72 + 20 * k), -10), V(10, s * (70 + 20 * k), -14)], 3, 1, 6, 12) for k in range(3)]
        [tube(p, TEND, [V(20 - k * 24, s * 146, 40), V(6 - k * 24, s * 163, 0), V(20 - k * 24, s * 146, -46)], 7, 4, 8, 16) for k in range(4)]; [ball(p, ACIDO, (60 - k * 46, s * (148 - k * k * 1.6), -44 - 6 * SN(k * 1.4)), (9, 5, 9), seg=12, ring=8) for k in range(7)]; [tube(p, TEND, [V(90 - k * 40, s * 60, -142), V(84 - k * 40, s * 72, -188), V(60 - k * 40, s * 64, -226)], 6, 0.9, 7, 14) for k in range(5)]
    rs = np.random.RandomState(6); [ball(p, PELLE, (-30 + 262 * C(a) * C(b), 160 * SN(a) * C(b), 10 + 168 * SN(b)), (13 + 9 * k, 11 + 7 * k, 11 + 7 * k), seg=12, ring=8) for a, b, k in zip(rs.uniform(1.0, 5.2, 34), rs.uniform(-1.1, 0.2, 34), rs.rand(34))]; return p


def abis_mandibola():
    """La mandibola: larga, i denti verso l'alto. Origine alla cerniera (dietro), si apre girando."""
    p = Pezzo(); q = [V(20 + 196 * C(a), 138 * SN(a), -10 - 34 * C(a)) for a in np.linspace(-1.6, 1.6, 40)]; tube(p, LACCA_C, [c + V(2 * C(i * 2.1), 0, 2 * SN(i * 1.7)) for i, c in enumerate(q)], 23, 23, 14); tube(p, CARNE_V, [c + V(-8, 0, 22) for c in q], 10, 10, 9); ball(p, LACCA_C, (70, 0, -52), (150, 122, 36), seg=36, ring=18); ball(p, GOLA, (90, 0, -26), (112, 96, 20), seg=26, ring=14)
    for i in range(25): a = -1.5 + i * 3.0 / 24; h = 0.5 + 0.8 * ((i * 11) % 7) / 6; c = V(18 + 192 * C(a), 134 * SN(a), 8 - 34 * C(a)); tube(p, DENTE, [c, c + V(20 * C(a), 13 * SN(a), 48 * h), c + V(-4 + 4 * SN(i * 2.0), 0, 112 * h)], 4.6 + 1.6 * h, 0.4, 7, 14)
    [tube(p, TEND, [V(150 - k * 34, s * (30 + k * 20), -78), V(160 - k * 34, s * (36 + k * 22), -112), V(146 - k * 34, s * (34 + k * 20), -146)], 6, 0.8, 7, 14) for k in range(4) for s in SY]; setole(p, (70, 0, -52), (150, 122, 36), 60, 37, 14, -0.99, r=0.9); return p


def abis_lenza():
    """La lenza con l'esca accesa. Origine sulla fronte."""
    p = Pezzo(); q = [V(0, 0, 0), V(20, 0, 90), V(90, 0, 160), V(170, 0, 150), V(206, 0, 104)]; tube(p, LACCA_C, q, 9, 3, 10, 40); [ball(p, OSSO, V(*c), 8, seg=12, ring=8) for c in ((12, 0, 60), (54, 0, 132), (130, 0, 162))]; ball(p, ACIDO, (208, 0, 82), (25, 25, 29), seg=28, ring=18); [tube(p, TEND, [V(208 + 14 * C(a), 14 * SN(a), 104), V(208 + 31 * C(a), 31 * SN(a), 80), V(208 + 20 * C(a), 20 * SN(a), 34)], 3, 0.6, 6, 14) for a in np.arange(7) / 7 * PI2]; return p


def abis_pinna():
    """Una pinna destra a raggi. Origine sul fianco."""
    p = Pezzo(); f = lambda u, v: V(30 - 190 * u * (0.4 + 0.6 * v) + 10 * v, 150 * v * (1 - 0.25 * abs(u - 0.4)), -20 * v ** 2 + 6 * SN(u * 22) * v); grid_plate(p, TEND, lambda u, v: (f(u, v), V(0, 0, 1)), 26, 16, 3.4, trim=LACCA_C, trim_r=2.4); [tube(p, OSSO, [f(u, v) + V(0, 0, 3) for v in np.linspace(0, 1.12, 12)], 4.4, 0.8, 7) for u in np.linspace(0, 1, 8)]; return p


def abis_coda():
    """La coda che batte. Origine davanti, dove si attacca al corpo."""
    p = Pezzo(); fila(p, LACCA_C, [(20, 0, 0), (-60, 0, 2), (-130, 0, 4), (-170, 0, 4)], [(70, 84), (44, 58), (22, 36), (14, 30)], seg=30); f = lambda u, v: V(-140 - 150 * u, 6 * SN(v * 26) * u, 4 + (v - 0.5) * (60 + 230 * u) * (1 + 0.10 * C(v * 40) * u)); grid_plate(p, TEND, lambda u, v: (f(u, v), V(0, 1, 0)), 16, 34, 3.6, trim=LACCA_C, trim_r=2.6); [tube(p, OSSO, [f(u, v) + V(0, 4, 0) for u in np.linspace(0, 1.08, 10)], 5, 0.9, 7) for v in np.linspace(0, 1, 9)]; [ring_tube(p, OSSO, [V(-20 - k * 44, C(a) * (58 - k * 15), 1 + SN(a) * (74 - k * 15)) for a in np.arange(30) / 30 * PI2], 4, 8) for k in range(3)]; return p


PEZZI = {
    "squalo": {"MZ_R5_Scafo": (squalo_scafo, 22000), "MZ_R5_Rostro": (squalo_rostro, 4000), "MZ_R5_Ala": (squalo_ala, 1500), "MZ_R5_Elica": (squalo_elica, 2500)},
    "baleniera": {"MZ_R6_Scafo": (bale_scafo, 60000), "MZ_R6_Arpione": (bale_arpione, 7000), "MZ_R6_Ruota": (bale_ruota, 8000)},
    "palombaro": {"MZ_R7_Corpo": (palo_corpo, 24000), "MZ_R7_Braccio": (palo_braccio, 5000), "MZ_R7_Carne": (palo_carne, 7000)},
    "mano": {"MZ_O5_Palmo": (mano_palmo, 22000), "MZ_O5_Dito": (mano_dito, 4000), "MZ_O5_Pollice": (mano_pollice, 4000)},
    "arca": {"MZ_O6_Scafo": (arca_scafo, 64000), "MZ_O6_Remo": (arca_remo, 5000), "MZ_O6_Vela": (arca_vela, 12000)},
    "manta": {"MZ_O7_Corpo": (manta_corpo, 20000), "MZ_O7_Ala": (manta_ala, 14000), "MZ_O7_Coda": (manta_coda, 4000)},
    "pattinatore": {"MZ_V5_Corpo": (patti_corpo, 18000), "MZ_V5_Testa": (patti_testa, 9000), "MZ_V5_Zampa": (patti_zampa, 2500)},
    "granchio": {"MZ_V6_Corpo": (gran_corpo, 56000), "MZ_V6_Occhio": (gran_occhio, 4000), "MZ_V6_Chela": (gran_chela, 9000), "MZ_V6_Zampa": (gran_zampa, 4000)},
    "abissale": {"MZ_V7_Corpo": (abis_corpo, 26000), "MZ_V7_Mandibola": (abis_mandibola, 9000), "MZ_V7_Lenza": (abis_lenza, 3000), "MZ_V7_Pinna": (abis_pinna, 3500), "MZ_V7_Coda": (abis_coda, 6000)},
}


def altri(n):
    """I pezzi in comune coi mezzi di terra e di cielo (solo per le foto)."""
    return MB.pz(n) if n[4] in "12" else MA.pz(n)


def monta(chi):
    L = []; m = lambda n, t=(0, 0, 0), R=None, s=1: L.append((n, t, R, s))
    if chi == "squalo": m("MZ_R5_Scafo", (0, 0, 40)); m("MZ_R5_Rostro", (318, 0, 84)); m("MZ_R5_Elica", (-318, 0, 56)); m("MZ_R1_Mitra", (166, 0, 138)); [(m("MZ_R5_Ala", (150, s * 76, 76), None, s), m("MZ_R5_Ala", (-200, s * 80, 78), None, s)) for s in SY]
    if chi == "baleniera": m("MZ_R6_Scafo"); m("MZ_R6_Arpione", (930, 0, 400)); [m("MZ_R6_Arpione", (560, s * 300, 262), gira(s * 0.4, "z")) for s in SY]; m("MZ_R4_Torre", (-1120, 0, 718)); [m("MZ_R6_Ruota", (-500, s * 450, 60), None, s) for s in SY]
    if chi == "palombaro": m("MZ_R7_Corpo"); m("MZ_R7_Braccio", (20, 176, -14)); m("MZ_R7_Carne", (20, -176, -14), None, -1); m("MZ_R5_Elica", (-222, 0, 0))
    if chi == "mano": m("MZ_O5_Palmo"); [m("MZ_O5_Dito", (150 - abs(k - 1.2) * 12, -84 + k * 56, 50), gira((k - 1.5) * 0.10, "z")) for k in range(4)]; m("MZ_O5_Pollice", (-20, 112, 52), gira(0.95, "z"))
    if chi == "arca": m("MZ_O6_Scafo"); m("MZ_O6_Vela", (760, 0, 270)); m("MZ_O6_Vela", (-980, 0, 270)); [m("MZ_O6_Remo", (-960 + k * 240, s * 356, 190), gira(0.22 * SN(k * 1.1), "z"), s) for k in range(9) for s in SY]
    if chi == "manta": m("MZ_O7_Corpo"); m("MZ_O7_Coda", (-236, 0, 0)); [m("MZ_O7_Ala", (0, s * 44, 4), None, s) for s in SY]
    if chi == "pattinatore": m("MZ_V5_Corpo"); m("MZ_V5_Testa", (150, 0, 114)); [m("MZ_V5_Zampa", (x, s * 34, 98), gira(a, "z"), s) for x, a in ((92, -0.75), (24, -0.1), (-46, 0.62)) for s in SY]
    if chi == "granchio": m("MZ_V6_Corpo"); [(m("MZ_V6_Occhio", (640, s * 170, 520), None, s), m("MZ_V6_Chela", (480, s * 520, 430), None, s), [m("MZ_V6_Zampa", (260 - k * 190, s * 700, 410), gira((k - 1.5) * 0.30, "z"), s) for k in range(4)]) for s in SY]
    if chi == "abissale": m("MZ_V7_Corpo"); m("MZ_V7_Mandibola", (40, 0, -70), gira(0.30)); m("MZ_V7_Lenza", (110, 0, 158)); m("MZ_V7_Coda", (-262, 0, 14)); [m("MZ_V7_Pinna", (-60, s * 138, -30), gira(-0.3, "x"), s) for s in SY]
    return L


VISTA = {"squalo": ((90, 0, 90), 1500, 36, 14), "baleniera": ((0, 0, 330), 6200, 38, 14), "palombaro": ((40, 0, 20), 1300, 30, 8), "mano": ((60, 0, 80), 1150, 40, 24), "arca": ((0, 0, 520), 6400, 38, 12), "manta": ((0, 0, 0), 1450, 34, 34), "pattinatore": ((0, 0, 90), 1350, 38, 20), "granchio": ((100, 0, 420), 4600, 34, 20), "abissale": ((0, 0, 40), 1650, 34, 8)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart = a[0], os.path.abspath(a[1]); clear(); os.makedirs(cart, exist_ok=True)
    for chi in a[2:] or list(PEZZI):
        gr = chi in ("baleniera", "arca", "granchio")
        if modo == "fbx":
            for n, (fn, tri) in PEZZI[chi].items():
                o = to_object(finish(fn(), 14, 60.0 if gr else 20.0), "SM_" + n); t = sum(len(q.vertices) - 2 for q in o.data.polygons)
                if t > tri: o.modifiers.new("D", 'DECIMATE').ratio = tri / t
                export_fbx([o], cart); print("MEZZI", n, t, "->", min(t, tri), flush=True); bpy.data.objects.remove(o)
            continue
        clear(); p = Pezzo(); fatti = {}
        for n, t, R, s in monta(chi):
            if n not in fatti: fatti[n] = PEZZI[chi][n][0]() if n in PEZZI[chi] else (squalo_elica() if n == "MZ_R5_Elica" else altri(n))
            p.join(fatti[n], (np.diag([1, s, 1]) if s < 0 else np.eye(3)) @ (np.eye(3) if R is None else np.asarray(R)), V(*t))
        P = p.pos(); print("MEZZI", chi, "misure", P.min(0).round(), P.max(0).round(), "facce", len(p.f), flush=True); 
        to_object(finish(p, 8, 90.0 if gr else 24.0), chi).data.materials.append(preview_material()); c, d, y, z = VISTA[chi]
        photo(os.path.join(cart, "mezzo_%s.png" % chi), c, d, yaw=y, pitch=z, size=(1100, 760), lens=50, sky=(0.20, 0.21, 0.24), samples=20)


if __name__ == "__main__":
    main()

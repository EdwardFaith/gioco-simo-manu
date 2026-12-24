# EYE IN THE SKY - (Claude di Manu) L'ARREDO DELLE CASERME (Terra/EyeBarracksPlan.h EProp), fatto con Tools/modelli_lib.py.
# Diciannove mobili per quattro stili: R Seguaci dell'Occhio (ferro nero, tela rossa, occhi viola), O Fedeli (avorio, noce, oro),
# V Fnord (osso, legno torto, muschio che brilla), P predoni (lamiera arrugginita, assi, teloni, neon).
# Misure vere (cm): PropSize in Terra/EyeBarracksPlan.cpp (li' sono mezze misure in voxel da 50). Il davanti guarda verso +X,
# l'origine e' a terra in mezzo; stendardi e lampadari sono appesi: l'origine e' il gancio, il mobile sta sotto.
# Uso: blender -b --factory-startup --python Tools/arredi_blender.py -- foto|fbx <cartella>
#      poi Tools/cubetti_blender.py -- fbx <cartella> <cubetti>  e  Tools/import_cubetti.py con EYE_FBX=<cubetti> EYE_SOLO=ARR_
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

S = (1, -1)


class Stile:
    def __init__(io, **k): io.__dict__.update(k)


# m la struttura, l il piano (legno o lamiera), t le finiture, f la stoffa, f2 la seconda stoffa, g la luce, d lo scuro, s lo schermo, q la lampada
ST = {
    "R": Stile(m=Mat((0.10, 0.10, 0.12), 0.45, 0.7, edge=(0.4, 0.4, 0.42)), l=Mat((0.20, 0.19, 0.20), 0.6, 0.35, edge=(0.42, 0.40, 0.38)), t=Mat((0.36, 0.05, 0.05), 0.5, 0.2, edge=(0.6, 0.2, 0.15)),
               f=Mat((0.42, 0.05, 0.05), 0.9), f2=Mat((0.28, 0.28, 0.29), 0.95), g=Mat((0.62, 0.18, 1.0), 0.3, glow=0.75), d=Mat((0.03, 0.03, 0.035), 0.5, 0.3), s=Mat((1.0, 0.22, 0.12), 0.2, glow=0.6), q=Mat((1.0, 0.62, 0.4), 0.3, glow=0.95), cor=1.0),
    "O": Stile(m=Mat((0.78, 0.74, 0.64), 0.45, edge=(0.95, 0.92, 0.84)), l=Mat((0.32, 0.17, 0.07), 0.5, edge=(0.55, 0.34, 0.16)), t=Mat((0.86, 0.60, 0.16), 0.25, 0.9, edge=(1.0, 0.85, 0.45)),
               f=Mat((0.55, 0.06, 0.08), 0.9), f2=Mat((0.88, 0.85, 0.77), 0.95), g=Mat((1.0, 0.80, 0.32), 0.3, glow=0.75), d=Mat((0.14, 0.08, 0.04), 0.6), s=Mat((1.0, 0.85, 0.5), 0.2, glow=0.55), q=Mat((1.0, 0.86, 0.6), 0.3, glow=0.95), cor=1.0),
    "V": Stile(m=Mat((0.62, 0.57, 0.43), 0.7, edge=(0.85, 0.8, 0.66), groove=0.6), l=Mat((0.19, 0.13, 0.07), 0.85, edge=(0.34, 0.25, 0.14), groove=0.7), t=Mat((0.12, 0.30, 0.09), 0.6, edge=(0.3, 0.55, 0.2)),
               f=Mat((0.16, 0.30, 0.12), 0.95), f2=Mat((0.44, 0.40, 0.28), 0.95), g=Mat((0.35, 1.0, 0.25), 0.3, glow=0.75), d=Mat((0.05, 0.07, 0.03), 0.8), s=Mat((0.4, 1.0, 0.35), 0.2, glow=0.55), q=Mat((0.65, 1.0, 0.45), 0.3, glow=0.95), cor=1.0),
    "P": Stile(m=Mat((0.36, 0.17, 0.08), 0.85, 0.35, edge=(0.6, 0.36, 0.18), groove=0.6, var=0.35), l=Mat((0.36, 0.25, 0.14), 0.9, edge=(0.55, 0.42, 0.26), var=0.35), t=Mat((0.85, 0.62, 0.05), 0.7, edge=(0.95, 0.85, 0.4)),
               f=Mat((0.30, 0.33, 0.24), 0.95), f2=Mat((0.46, 0.38, 0.27), 0.95), g=Mat((1.0, 0.45, 0.08), 0.3, glow=0.75), d=Mat((0.07, 0.06, 0.05), 0.8), s=Mat((0.25, 0.9, 1.0), 0.2, glow=0.55), q=Mat((1.0, 0.7, 0.3), 0.3, glow=0.95), cor=1.0),
}
FERRO = Mat((0.12, 0.12, 0.13), 0.35, 0.8, edge=(0.4, 0.4, 0.42))
OTTONE = Mat((0.65, 0.42, 0.12), 0.3, 0.9)
CARTA = Mat((0.86, 0.80, 0.64), 0.9)
BIANCO = Mat((0.86, 0.86, 0.84), 0.7)
CROCE = Mat((0.75, 0.05, 0.05), 0.6)
VETRO = Mat((0.45, 0.75, 0.9), 0.15, glow=0.12)
CIBO = [Mat((0.75, 0.42, 0.14), 0.7), Mat((0.65, 0.10, 0.08), 0.5), Mat((0.30, 0.50, 0.12), 0.6)]
LIBRI = [Mat((0.45, 0.08, 0.07), 0.8), Mat((0.10, 0.20, 0.35), 0.8), Mat((0.16, 0.30, 0.13), 0.8), Mat((0.55, 0.42, 0.2), 0.8)]


def B(p, m, x, y, z, sx, sy, sz, R=None, bev=0.12): box(p, m, (x, y, z + sz / 2), (sx, sy, sz), R, bev)


def gamba(p, k, x, y, h, r=4.5):
    """Una gamba: tonda e tornita (oro), osso (verdi), ferro quadro (rossi), tubo o asse (predoni)."""
    s = ST[k]
    if k == "O":
        cyl(p, s.l, (x, y, 0), (x, y, h), r * 0.8, r * 0.8, 12)
        ball(p, s.t, (x, y, r * 1.1), (r * 1.4,) * 3, seg=12, ring=8); ball(p, s.l, (x, y, h * 0.62), (r * 1.35,) * 3, seg=12, ring=8)
    elif k == "V":
        cyl(p, s.m, (x, y, 0), (x, y, h), r * 0.75, r * 0.75, 10)
        for z in (r * 0.8, h - r * 0.8): ball(p, s.m, (x, y, z), (r * 1.5, r * 1.5, r * 1.1), seg=10, ring=8)
    elif k == "P": cyl(p, s.m, (x, y, 0), (x, y, h), r, r, 10)
    else: B(p, s.m, x, y, 0, r * 1.8, r * 1.8, h)


def simbolo(p, k, c, r, su=(1, 0, 0)):
    """Il segno della fazione, rivolto verso +X: l'occhio, il sole, il teschio, la mano di vernice."""
    c = V(*c); s = ST[k]
    if k == "R":
        cyl(p, s.t, c, c + V(4, 0, 0), r, r, 24, 0.05); cyl(p, s.g, c + V(2, 0, 0), c + V(6, 0, 0), r * 0.68, r * 0.68, 20, 0.05); cyl(p, s.d, c + V(4, 0, 0), c + V(8, 0, 0), r * 0.32, r * 0.32, 14, 0.05)
    elif k == "O":
        cyl(p, s.t, c, c + V(5, 0, 0), r * 0.55, r * 0.55, 24, 0.05); ball(p, s.g, c + V(4, 0, 0), (r * 0.2, r * 0.34, r * 0.34), seg=16, ring=10)
        for i in range(12):
            a = i / 12 * 2 * PI
            box(p, s.t, c + V(2, math.cos(a) * r * 0.8, math.sin(a) * r * 0.8), (4, r * 0.34, r * 0.13), rot(0, 0, -math.degrees(a)), 0.1)
    elif k == "V":
        ball(p, s.m, c + V(3, 0, r * 0.12), (r * 0.42, r * 0.62, r * 0.66), seg=16, ring=12); B(p, s.m, c[0] + 3, c[1], c[2] - r * 0.85, r * 0.42, r * 0.62, r * 0.36)
        for q in S: ball(p, s.g, c + V(r * 0.36, q * r * 0.25, r * 0.08), (r * 0.12, r * 0.17, r * 0.19), seg=10, ring=8)
    else:
        for q in S: box(p, s.t, c + V(2, 0, 0), (4, r * 0.26, r * 2.0), rot(0, 0, q * 45), 0.1)
        cyl(p, s.g, c + V(1, 0, 0), c + V(5, 0, 0), r * 0.32, r * 0.32, 14, 0.05)


def cuscino(p, m, c, sz): box(p, m, c, sz, bev=0.42)


def candela(p, k, x, y, z, h=14):
    cyl(p, CARTA, (x, y, z), (x, y, z + h), 2.6, 2.6, 8); ball(p, ST[k].q, (x, y, z + h + 4), (2.6, 2.6, 4.5), seg=8, ring=6)


# ------------------------------------------------------------------ i mobili (k = lo stile)
def Branda(k):
    # il letto a castello: lungo X (210), largo 105, alto 180
    p = Pezzo(); s = ST[k]
    for x in (-98, 98):
        for y in (-46, 46): gamba(p, k, x, y, 176, 4)
        for z in (38, 118): B(p, s.m, x, 0, z, 6, 92, 7)
        B(p, s.m, x, 0, 165, 5, 92, 6)
    for z in (36, 116):
        for y in S: B(p, s.l, 0, y * 46, z, 196, 6, 11)
        B(p, s.d, 0, 0, z + 2, 194, 88, 4)
        cuscino(p, s.f2, (0, 0, z + 14), (192, 86, 17)); cuscino(p, s.f, (-22, 0, z + 19), (146, 92, 14)); cuscino(p, BIANCO, (76, 0, z + 26), (34, 62, 14))
        B(p, s.f2, 47, 0, z + 21, 12, 93, 6)
    for z in range(20, 176, 26): B(p, s.m, 40, 50, z, 34, 4, 4)
    for x in (24, 56): B(p, s.m, x, 50, 0, 4, 4, 170)
    simbolo(p, k, (101, 0, 90), 15)
    B(p, s.d, -20, 0, 0, 62, 70, 24); B(p, s.t, 12, 0, 8, 4, 16, 6)
    return p


def Armadio(k):
    # 60 x 100 x 190: due ante
    p = Pezzo(); s = ST[k]; m = s.l if k in "OP" else s.m
    B(p, m, -2, 0, 6, 52, 96, 178); B(p, s.d, -2, 0, 0, 46, 88, 8)
    B(p, s.t if k != "P" else s.m, -2, 0, 182, 58, 100, 8)
    for y in S:
        B(p, s.l, 25, y * 24, 12, 5, 44, 166); B(p, m, 28, y * 24, 98, 4, 34, 70); B(p, m, 28, y * 24, 20, 4, 34, 66)
        for i in range(4): B(p, s.d, 30, y * 24, 146 + i * 6, 3, 24, 3)
        ball(p, s.t, (32, y * 6, 92), (4, 3, 7), seg=8, ring=6)
    simbolo(p, k, (29, 0, 172), 9)
    if k == "P": box(p, s.t, (30, 14, 60), (3, 20, 70), rot(0, 0, 35))
    return p


def Tavolo(k):
    # 170 x 240 x 85: il tavolo della mensa con le panche
    p = Pezzo(); s = ST[k]
    for i in range(5): B(p, s.l, -36 + i * 18, 0, 72, 17, 232, 7)
    for y in (-96, 96):
        for x in (-32, 32): gamba(p, k, x, y, 72, 5)
        B(p, s.m, 0, y, 26, 62, 6, 6)
    B(p, s.m, 0, 0, 28, 6, 190, 6)
    if k in "OR": B(p, s.f, 0, 0, 79, 34, 236, 2)
    for x in S:
        B(p, s.l, x * 68, 0, 40, 28, 224, 7)
        for y in (-92, 0, 92): gamba(p, k, x * 68, y, 40, 4)
        for j, y in enumerate((-78, -26, 28, 80)):
            cyl(p, BIANCO if k == "O" else FERRO, (x * 30, y, 80), (x * 30, y, 82), 12, 12, 16)
            ball(p, CIBO[(j + (x > 0)) % 3], (x * 30, y, 84), (7, 7, 4), seg=10, ring=6)
            cyl(p, s.t if k != "P" else FERRO, (x * 16, y + 17, 80), (x * 16, y + 17, 91), 4, 4.6, 10)
    candela(p, k, 0, -40, 80); candela(p, k, 0, 44, 80); cyl(p, OTTONE, (0, 4, 80), (0, 4, 98), 9, 6, 14)
    return p


def Rastrelliera(k):
    # 50 x 150 x 170: sei fucili in fila
    p = Pezzo(); s = ST[k]
    B(p, s.l, -18, 0, 0, 8, 146, 160); B(p, s.m, 0, 0, 0, 48, 150, 14); B(p, s.t, -14, 0, 158, 20, 150, 10); B(p, s.m, -6, 0, 96, 14, 146, 7)
    for i in range(6):
        y = -60 + i * 24
        B(p, s.l if k != "R" else s.d, 4, y, 15, 14, 6, 34); B(p, FERRO, 1, y, 46, 11, 7, 34); cyl(p, FERRO, (0, y, 78), (0, y, 132), 2.6, 2.4, 10)
        B(p, FERRO, 9, y, 52, 8, 5, 16); B(p, s.g if i % 2 else s.t, 7, y, 70, 3, 5, 5); cyl(p, FERRO, (0, y, 88), (0, y, 91), 4.2, 4.2, 10)
    simbolo(p, k, (-13, 0, 144), 11)
    B(p, s.d, 14, 0, 14, 14, 120, 10)
    for i in range(9): cyl(p, OTTONE, (14, -52 + i * 13, 24), (14, -52 + i * 13, 32), 3.4, 2.4, 8)
    return p


def Scaffale(k):
    # 50 x 160 x 210: ripiani pieni
    p = Pezzo(); s = ST[k]
    import random; r = random.Random(7 + ord(k))
    for y in (-76, 76):
        for x in (-20, 20): gamba(p, k, x, y, 206, 3.6)
    B(p, s.l, -22, 0, 4, 4, 154, 200)
    for z in (8, 58, 108, 158, 202):
        B(p, s.l, 0, 0, z, 46, 158, 6)
        if z > 200: continue
        y = -68
        while y < 60:
            q = r.random()
            if q < 0.4 and k in "OV":
                for i in range(r.randint(3, 6)):
                    h = r.randint(24, 36); B(p, LIBRI[r.randint(0, 3)], 2, y, z + 6, 26, 6, h); y += 7
                y += 6
            elif q < 0.65: cyl(p, r.choice([s.t, OTTONE, s.m]), (2, y + 9, z + 6), (2, y + 9, z + 32), 9, 9, 14); y += 24
            elif q < 0.9: B(p, r.choice([s.t, s.l, s.f, s.d]), 0, y + 14, z + 6, 34, 28, r.randint(18, 32)); y += 34
            else: ball(p, s.g, (2, y + 8, z + 16), (8, 8, 10), seg=12, ring=8); y += 22
    return p


def Mappa(k):
    # 190 x 250 x 110: il tavolo di guerra con la mappa in rilievo
    p = Pezzo(); s = ST[k]
    import random; r = random.Random(3)
    B(p, s.m, 0, 0, 0, 130, 190, 12); B(p, s.l, 0, 0, 12, 110, 168, 52); B(p, s.m, 0, 0, 64, 184, 244, 10); B(p, s.t, 0, 0, 74, 190, 250, 8)
    B(p, CARTA if k != "R" else s.d, 0, 0, 80, 172, 232, 4)
    for i in range(26):   # le citta': palazzetti, i colori delle parti
        x, y = r.uniform(-70, 70), r.uniform(-100, 100); h = r.uniform(5, 18)
        B(p, r.choice([s.m, s.m, s.l, s.t]), x, y, 84, r.uniform(7, 14), r.uniform(7, 14), h)
    for i, m in enumerate((ST["R"].f, ST["O"].t, ST["V"].t, s.g, ST["R"].f, ST["O"].t)):   # le bandierine
        x, y = -56 + 40 * (i % 3) + 8, -70 + 96 * (i // 3) + i * 6; cyl(p, FERRO, (x, y, 84), (x, y, 108), 1.4, 1.4, 6); B(p, m, x, y + 7, 98, 2, 13, 9)
    for x in S:
        for y in S: cyl(p, s.t, (x * 86, y * 116, 82), (x * 86, y * 116, 92), 6, 4, 12); ball(p, s.g, (x * 86, y * 116, 95), (5, 5, 5), seg=10, ring=8)
    simbolo(p, k, (56, 0, 38), 20)
    return p


def Console(k):
    # 80 x 150 x 160: la postazione radio, gli schermi verso +X
    p = Pezzo(); s = ST[k]
    B(p, s.m, -10, 0, 0, 56, 146, 74); B(p, s.l, 16, 0, 70, 44, 150, 8); B(p, s.m, -24, 0, 78, 28, 146, 76); B(p, s.t, -24, 0, 152, 34, 150, 6)
    for i, (y, w) in enumerate(((-48, 40), (0, 46), (48, 40))):
        B(p, s.d, -8, y, 94, 6, w, 44); B(p, s.s, -5, y, 98, 4, w - 8, 36)
        for j in range(3): B(p, s.d, -2.5, y - w * 0.25 + j * 4, 104 + j * 9, 2, w * 0.4, 3)
    for i in range(22): B(p, [s.g, s.t, s.d, BIANCO][i % 4], 12 + (i % 2) * 12, -62 + i * 6, 78, 7, 4, 4)
    for y in S: cyl(p, s.t, (20, y * 40, 20), (24, y * 40, 20), 13, 13, 18, 0.05); cyl(p, s.d, (22, y * 40, 20), (26, y * 40, 20), 9, 9, 16, 0.05)
    cyl(p, FERRO, (-28, 60, 156), (-28, 60, 160), 2, 2, 8)
    simbolo(p, k, (18, 0, 44), 13)
    return p


def Scrivania(k):
    # 100 x 200 x 90
    p = Pezzo(); s = ST[k]
    B(p, s.l, 0, 0, 70, 98, 198, 8); B(p, s.t, 0, 0, 67, 100, 200, 4)
    for y in S:
        B(p, s.l, 0, y * 72, 4, 82, 46, 64)
        for z in (12, 32, 50): B(p, s.m, -43, y * 72, z, 4, 38, 14); ball(p, s.t, (-46, y * 72, z + 7), (3, 6, 3), seg=8, ring=6)
        for x in S: ball(p, s.t, (x * 36, y * 72, 3), (6, 6, 5), seg=10, ring=6)
    B(p, s.l, 38, 0, 10, 6, 100, 58); simbolo(p, k, (42, 0, 40), 18)
    B(p, s.f, 6, 0, 78, 56, 84, 1.5); B(p, CARTA, -4, 6, 79, 24, 34, 3); B(p, CARTA, 10, -40, 79, 26, 20, 5)
    for i in range(3): B(p, LIBRI[i], 20, 74, 78 + i * 6, 26, 34, 6)
    cyl(p, s.t, (10, -78, 78), (10, -78, 82), 10, 10, 14); cyl(p, s.t, (10, -78, 80), (10, -78, 104), 2, 2, 8); ball(p, s.q, (10, -78, 106), (11, 11, 8), seg=14, ring=8)
    return p


def Trono(k):
    # 90 x 90 x 200
    p = Pezzo(); s = ST[k]
    B(p, s.m, 0, 0, 0, 90, 90, 12); B(p, s.l, 0, 0, 12, 74, 76, 36); cuscino(p, s.f, (4, 0, 54), (68, 64, 16))
    B(p, s.l, -34, 0, 40, 14, 78, 128); cuscino(p, s.f, (-24, 0, 112), (12, 58, 88))
    for y in S:
        B(p, s.t, 6, y * 38, 74, 62, 12, 8); cyl(p, s.t, (30, y * 38, 12), (30, y * 38, 76), 5, 5, 12); ball(p, s.t, (38, y * 38, 82), (9, 9, 9), seg=12, ring=8)
        cyl(p, s.t, (-34, y * 38, 40), (-34, y * 38, 178), 7, 5, 12); ball(p, s.g, (-34, y * 38, 184), (8, 8, 9), seg=12, ring=8)
        if k == "V":
            for i in range(3): tube(p, s.m, [V(-34, y * 20, 160), V(-38, y * (34 + i * 8), 176 + i * 4), V(-30, y * (40 + i * 7), 194 + i)], 4, 1.5, 7, 8)
    simbolo(p, k, (-28, 0, 176), 21)
    return p


def Lettino(k):
    # 210 x 90 x 90
    p = Pezzo(); s = ST[k]
    for x in (-88, 88):
        for y in S: cyl(p, FERRO, (x, y * 38, 8), (x, y * 38, 56), 2.6, 2.6, 8); cyl(p, s.d, (x, y * 38 - 3, 8), (x, y * 38 + 3, 8), 8, 8, 14, 0.05)
    B(p, s.m, 0, 0, 52, 200, 84, 7); cuscino(p, BIANCO, (-10, 0, 66), (180, 80, 15)); cuscino(p, BIANCO, (80, 0, 76), (32, 60, 15)); cuscino(p, s.f, (-44, 0, 71), (98, 84, 12))
    B(p, s.m, 100, 0, 52, 5, 84, 36); B(p, s.m, -100, 0, 52, 5, 84, 22)
    B(p, CROCE, -44, 0, 77, 10, 34, 2); B(p, CROCE, -44, 0, 77, 34, 10, 2.2)
    cyl(p, FERRO, (94, 42, 50), (94, 42, 88), 1.8, 1.8, 8)
    return p


def Medicine(k):
    # 50 x 110 x 190
    p = Pezzo(); s = ST[k]
    B(p, BIANCO if k in "RO" else s.m, -4, 0, 4, 42, 106, 182); B(p, s.t, -4, 0, 184, 48, 110, 6); B(p, s.d, -4, 0, 0, 36, 96, 6)
    for y in S:
        B(p, s.d, 18, y * 26, 84, 3, 46, 92)
        for z in (88, 118, 148):
            B(p, BIANCO, 19, y * 26, z - 3, 5, 46, 3)
            for i in range(4): cyl(p, [VETRO, CROCE, s.g, s.t][(i + z) % 4], (20, y * 26 - 16 + i * 11, z), (20, y * 26 - 16 + i * 11, z + 14 + (i * 5) % 9), 4, 3.2, 10)
        B(p, BIANCO, 18, y * 26, 12, 4, 48, 66); ball(p, FERRO, (22, y * 6, 46), (3, 2.5, 7), seg=8, ring=6)
    B(p, CROCE, 21, -26, 38, 3, 26, 8); B(p, CROCE, 21, -26, 29, 3, 8, 26)
    return p


def Cucina(k):
    # 80 x 240 x 180
    p = Pezzo(); s = ST[k]
    B(p, s.m, -4, 0, 6, 68, 236, 78); B(p, s.l, 0, 0, 84, 78, 240, 6); B(p, s.d, -4, 0, 0, 58, 226, 8); B(p, s.m, -34, 0, 90, 8, 236, 70)
    B(p, s.t, 30, -70, 16, 4, 74, 56); B(p, s.g, 32, -70, 32, 3, 46, 26)   # il forno acceso
    for y in (10, 60, 104): B(p, s.l, 30, y, 16, 4, 42, 60); ball(p, s.t, (33, y + 14, 48), (3, 2.5, 7), seg=8, ring=6)
    for x, y in ((-12, -92), (-12, -50), (16, -92), (16, -50)): cyl(p, s.g if y < -60 else s.d, (x, y, 90), (x, y, 92), 13, 13, 18, 0.05)
    cyl(p, OTTONE, (-10, -90, 92), (-10, -90, 120), 16, 15, 20); cyl(p, s.d, (-10, -90, 120), (-10, -90, 122), 13, 13, 18, 0.05); cyl(p, FERRO, (14, -50, 92), (14, -50, 104), 14, 14, 20)
    B(p, s.d, 0, 60, 88, 40, 60, 3); cyl(p, FERRO, (-24, 60, 90), (-24, 60, 112), 2.4, 2.4, 8); cyl(p, FERRO, (-24, 60, 111), (-6, 60, 111), 2.2, 2.2, 8)
    B(p, s.l, -22, 60, 140, 28, 112, 6)
    for i in range(6): cyl(p, [BIANCO, s.t, OTTONE][i % 3], (-22, 14 + i * 18, 146), (-22, 14 + i * 18, 160 + (i * 7) % 12), 7, 6, 12)
    B(p, s.m, -14, -70, 146, 48, 92, 14); B(p, s.m, -18, -70, 158, 30, 50, 22)
    for i, m in enumerate(CIBO): ball(p, m, (18, 108 - i * 12, 95), (7, 7, 6), seg=10, ring=6)
    return p


def Barile(k):
    p = Pezzo(); s = ST[k]
    m = s.t if k in "RVP" else s.l
    if k in "OV":
        for i in range(12):
            a = i / 12 * 2 * PI
            tube(p, s.l, [V(math.cos(a) * 22, math.sin(a) * 22, 2), V(math.cos(a) * 27, math.sin(a) * 27, 46), V(math.cos(a) * 22, math.sin(a) * 22, 90)], 7.6, 7.6, 6, 8)
        cyl(p, s.l, (0, 0, 2), (0, 0, 88), 24, 24, 20)
        for z in (14, 46, 76): cyl(p, s.t if k == "O" else FERRO, (0, 0, z), (0, 0, z + 6), 31 + (3 if z == 46 else 0), None, 24, 0.05)
    else:
        cyl(p, m, (0, 0, 0), (0, 0, 92), 27, 27, 24)
        for z in (4, 32, 60, 86): cyl(p, s.m, (0, 0, z), (0, 0, z + 5), 30, 30, 24, 0.05)
        cyl(p, s.d, (10, 0, 92), (10, 0, 95), 5, 5, 10)
        for i in range(6): box(p, s.d if i % 2 else ST["P"].t, (27.5, -15 + i * 6, 48), (4, 6, 16), bev=0.05)
    return p


def Casse(k):
    # 120 x 120 x 120: una pila
    p = Pezzo(); s = ST[k]
    def cassa(x, y, z, w, h, a, m):
        R = rot(0, a)
        box(p, m, (x, y, z + h / 2), (w - 4, w - 4, h - 4), R, 0.05)
        for q in S:
            for t in S:
                o = R @ V(q * (w / 2 - 3), t * (w / 2 - 3), 0); box(p, s.t if k != "O" else s.l, (x + o[0], y + o[1], z + h / 2), (7, 7, h), R, 0.1)
            for zz in (3, h - 3):
                for ax in (0, 1):
                    o = R @ (V(q * (w / 2 - 3), 0, 0) if ax == 0 else V(0, q * (w / 2 - 3), 0))
                    box(p, s.m, (x + o[0], y + o[1], z + zz), (6, w, 6) if ax == 0 else (w, 6, 6), R, 0.1)
        o = R @ V(w / 2 - 1, 0, 0); box(p, s.g if (x > 0) else s.t, (x + o[0], y + o[1], z + h / 2), (4, w * 0.3, h * 0.3), R, 0.1)
    cassa(-22, -24, 0, 66, 60, 4, s.l); cassa(-20, 36, 0, 46, 42, -9, s.f if k == "R" else s.l); cassa(34, 22, 0, 48, 44, 12, s.l); cassa(-20, -18, 60, 52, 48, -14, s.l if k != "R" else s.f)
    cassa(36, -34, 0, 36, 32, 20, s.f)
    return p


def Stendardo(k):
    # appeso: 100 di larghezza (Y), 250 di altezza, sotto il gancio
    p = Pezzo(); s = ST[k]
    cyl(p, s.t, (0, -50, -6), (0, 50, -6), 3.5, 3.5, 12)
    for y in S: ball(p, s.t, (0, y * 50, -6), (6, 6, 6), seg=10, ring=8)
    for i in range(12):   # la tela ondeggia
        z = -10 - i * 19; w = 84 if i < 9 else (84 - (i - 8) * 20)
        box(p, s.f, (2.0 * math.sin(i * 0.9), 0, z - 9.5), (4, w, 20), bev=0.05)
        for y in S: box(p, s.t, (2.0 * math.sin(i * 0.9), y * (w / 2 - 3), z - 9.5), (6, 6, 20), bev=0.05)
    simbolo(p, k, (3, 0, -96), 30)
    return p


def Lampadario(k):
    # appeso: 220 x 220 x 130
    p = Pezzo(); s = ST[k]
    cyl(p, s.t, (0, 0, 0), (0, 0, -34), 3, 3, 10); ball(p, s.t, (0, 0, -40), (12, 12, 12), seg=14, ring=10)
    n = 8
    for r, z, m in ((92, -96, s.t), (52, -66, s.m if k != "O" else s.t)):
        tube(p, m, [V(math.cos(i / 32 * 2 * PI) * r, math.sin(i / 32 * 2 * PI) * r, z) for i in range(33)], 5, 5, 8, 64)
        for i in range(n):
            a = i / n * 2 * PI + (0.2 if r < 60 else 0)
            tube(p, s.m, [V(math.cos(a) * 8, math.sin(a) * 8, -40), V(math.cos(a) * r * 0.6, math.sin(a) * r * 0.6, z + 26), V(math.cos(a) * r, math.sin(a) * r, z)], 2.4, 2.4, 6, 10)
            cyl(p, s.t, (math.cos(a) * r, math.sin(a) * r, z + 4), (math.cos(a) * r, math.sin(a) * r, z + 9), 8, 9, 12)
            ball(p, s.q, (math.cos(a) * r, math.sin(a) * r, z + 17), (7, 7, 10), seg=12, ring=8)
    if k == "R": ball(p, BIANCO, (0, 0, -100), (28, 28, 26), seg=20, ring=14); cyl(p, s.g, (0, 0, -122), (0, 0, -127), 14, 14, 18, 0.05); cyl(p, s.d, (0, 0, -125), (0, 0, -129), 6, 6, 12, 0.05)
    else: ball(p, s.g, (0, 0, -104), (20, 20, 24), seg=18, ring=12)
    return p


def Lampada(k):
    # 40 x 40 x 190: la lampada da terra
    p = Pezzo(); s = ST[k]
    cyl(p, s.m, (0, 0, 0), (0, 0, 8), 19, 16, 18); cyl(p, s.t, (0, 0, 8), (0, 0, 12), 10, 8, 14); cyl(p, s.m, (0, 0, 10), (0, 0, 146), 3.6, 3, 10); ball(p, s.t, (0, 0, 80), (6, 6, 8), seg=12, ring=8)
    if k == "V":
        for i in range(4):
            a = i * PI / 2; tube(p, s.l, [V(0, 0, 130), V(math.cos(a) * 16, math.sin(a) * 16, 148), V(math.cos(a) * 12, math.sin(a) * 12, 182)], 2.6, 1.6, 6, 8)
    else:
        cyl(p, s.t, (0, 0, 144), (0, 0, 149), 15, 15, 16); cyl(p, s.t, (0, 0, 182), (0, 0, 188), 15, 8, 16)
        for i in range(4): a = i * PI / 2 + PI / 4; cyl(p, s.t, (math.cos(a) * 13, math.sin(a) * 13, 148), (math.cos(a) * 13, math.sin(a) * 13, 183), 1.8, 1.8, 6)
    ball(p, s.q, (0, 0, 165), (11, 11, 15), seg=16, ring=12)
    return p


def Idolo(k):
    # 140 x 140 x 275: la statua della sala
    p = Pezzo(); s = ST[k]
    cyl(p, s.m, (0, 0, 0), (0, 0, 16), 68, 66, 32, 0.06); cyl(p, s.l, (0, 0, 16), (0, 0, 60), 48, 44, 28, 0.06); cyl(p, s.t, (0, 0, 60), (0, 0, 70), 54, 54, 32, 0.06)
    simbolo(p, k, (46, 0, 38), 15)
    if k == "R":   # l'occhio nel cielo sul suo anello
        ball(p, BIANCO, (0, 0, 170), (52, 52, 50), seg=28, ring=18); cyl(p, s.g, (44, 0, 170), (52, 0, 170), 28, 26, 24, 0.1); cyl(p, s.d, (50, 0, 170), (57, 0, 170), 12, 11, 16, 0.1)
        tube(p, s.t, [V(0, math.cos(i / 40 * 2 * PI) * 66, 170 + math.sin(i / 40 * 2 * PI) * 66) for i in range(41)], 7, 7, 10, 80)
        for i in range(12): a = i / 12 * 2 * PI; tube(p, s.t, [V(0, math.cos(a) * 66, 170 + math.sin(a) * 66), V(0, math.cos(a) * 92, 170 + math.sin(a) * 92)], 6, 1, 8, 6)
        cyl(p, s.m, (0, 0, 70), (0, 0, 120), 16, 24, 16)
    elif k == "O":   # l'angelo con le ali
        cyl(p, s.m, (0, 0, 70), (0, 0, 190), 32, 14, 24); ball(p, s.m, (0, 0, 184), (18, 25, 22), seg=18, ring=12); ball(p, s.m, (0, 0, 219), (13, 12, 16), seg=16, ring=12)
        for y in S:
            for i in range(7):
                a = math.radians(20 + i * 17); tube(p, s.m if i % 2 else s.t, [V(-12, y * 12, 186), V(-20, y * (12 + math.cos(a) * 34), 186 + math.sin(a) * 34), V(-22, y * (12 + math.cos(a) * 60), 180 + math.sin(a) * 66)], 7, 3, 8, 10)
            tube(p, s.m, [V(0, y * 22, 194), V(16, y * 28, 170), V(28, y * 4, 160)], 7, 5, 8, 10)
        tube(p, s.g, [V(math.cos(i / 32 * 2 * PI) * 20, math.sin(i / 32 * 2 * PI) * 20, 246) for i in range(33)], 2.8, 2.8, 8, 64); cyl(p, s.t, (30, 0, 90), (30, 0, 216), 3, 3, 10); ball(p, s.g, (30, 0, 222), (7, 7, 9), seg=12, ring=8)
    elif k == "V":   # il teschio enorme fra le radici
        ball(p, s.m, (0, 0, 180), (52, 48, 52), seg=26, ring=18); B(p, s.m, 14, 0, 100, 60, 60, 38, bev=0.3)
        for y in S: ball(p, s.g, (44, y * 20, 176), (12, 14, 15), seg=14, ring=10); tube(p, s.m, [V(-6, y * 36, 206), V(-14, y * 66, 230), V(6, y * 58, 266)], 13, 2, 10, 14)
        for i in range(6): B(p, s.d, 45, -20 + i * 8, 102, 3, 5, 18)
        for i in range(8): a = i / 8 * 2 * PI; tube(p, s.l, [V(math.cos(a) * 60, math.sin(a) * 60, 6), V(math.cos(a) * 44, math.sin(a) * 44, 70), V(math.cos(a + 0.6) * 40, math.sin(a + 0.6) * 40, 130), V(math.cos(a + 1.1) * 48, math.sin(a + 1.1) * 48, 186)], 7, 2.5, 8, 16)
    else:   # il totem di gomme e lamiera
        for i in range(3): tube(p, s.d, [V(math.cos(j / 24 * 2 * PI) * 36, math.sin(j / 24 * 2 * PI) * 36, 86 + i * 25) for j in range(25)], 13, 13, 10, 48); cyl(p, FERRO, (0, 0, 78 + i * 25), (0, 0, 94 + i * 25), 20, 20, 16)
        cyl(p, s.m, (0, 0, 70), (0, 0, 246), 8, 8, 12); B(p, s.l, 0, 0, 190, 12, 120, 14); ball(p, BIANCO, (6, 0, 238), (22, 24, 25), seg=18, ring=12); B(p, BIANCO, 14, 0, 204, 22, 26, 14)
        for y in S: ball(p, s.g, (25, y * 9, 236), (5, 6, 7), seg=10, ring=8); ball(p, s.g, (0, y * 58, 210), (9, 9, 12), seg=12, ring=8)
    return p


def Divano(k):
    # 90 x 190 x 90
    p = Pezzo(); s = ST[k]
    B(p, s.l, 0, 0, 10, 80, 180, 20)
    for x in S:
        for y in S: cyl(p, s.t, (x * 32, y * 80, 0), (x * 32, y * 80, 11), 4, 5, 10)
    for y in S: cuscino(p, s.f, (8, y * 38, 40), (66, 74, 22)); cuscino(p, s.f, (-28, y * 38, 68), (20, 74, 44)); cuscino(p, s.f if k != "P" else s.f2, (2, y * 84, 46), (78, 20, 38)); cuscino(p, s.f2, (-8, y * 52, 62), (18, 34, 32))
    B(p, s.t, -40, 0, 84, 10, 184, 6)
    return p


TIPI = [Branda, Armadio, Tavolo, Rastrelliera, Scaffale, Mappa, Console, Scrivania, Trono, Lettino, Medicine, Cucina, Barile, Casse, Stendardo, Lampadario, Lampada, Idolo, Divano]
CAT = {"ARR_%s_%s" % (k, f.__name__): ((lambda f=f, k=k: f(k)), 6000) for k in "ROVP" for f in TIPI}
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart = a[0], os.path.abspath(a[1])
    solo = a[2].split(",") if len(a) > 2 else None
    nomi = [k for k in CAT if not solo or any(x in k for x in solo)]
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in nomi], cart)
        return
    os.makedirs(cart, exist_ok=True)
    for i, k in enumerate(nomi):
        row, col = i // 10, i % 10
        appeso = k.split("_")[2] in ("Lampadario", "Stendardo")
        IB.metti(k, (-row * 420, (col - 4.5) * 330, 260 if appeso else 0))
    for o in IB._obj.values():
        o.hide_render = True
    n = (len(nomi) - 1) // 10
    IB.photo(os.path.join(cart, "arredi.png"), (-n * 210, 0, 60), 4200, yaw=0.0, pitch=32, size=(2400, 1500), lens=42, sky=(0.35, 0.37, 0.4), samples=16)


if __name__ == "__main__":
    main()

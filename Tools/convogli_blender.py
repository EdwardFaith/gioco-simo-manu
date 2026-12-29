# EYE IN THE SKY - (Claude di Manu) IL CARICO DEI CONVOGLI (Terra/EyeConvoy): il rimorchio di ogni fazione, tirato dal suo mezzo veloce.
#   CNV_R  il cassone corazzato dei Seguaci: fusti accesi, casse, catene, l'occhio dietro
#   CNV_O  l'arca dei Fedeli: una lastra di marmo sospesa, lo scrigno d'oro col tetto, i ceri
#   CNV_V  la slitta di uova degli Fnord: costole che stringono la covata, trascinata sul ventre
# +X verso chi tira, origine a terra in mezzo. Uso: blender -b --factory-startup --python Tools/convogli_blender.py -- <cartella fbx> [foto.png]
import sys, os, math, bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

M, SY, SX = IB.M, (-1, 1), (-1, 1)
VERNICE = Mat((0.30, 0.045, 0.035), 0.5, 0.4, edge=(0.30, 0.26, 0.24), var=0.3, groove=0.5)
LAMIERA = Mat((0.085, 0.08, 0.08), 0.48, 0.85, edge=(0.42, 0.39, 0.37), var=0.35, groove=0.5)
RUGGINE = Mat((0.24, 0.105, 0.045), 0.85, 0.35, edge=(0.42, 0.24, 0.12), var=0.45, groove=0.6)
GOMMA = Mat((0.025, 0.024, 0.024), 0.9, 0.0, var=0.3)
GIALLO = Mat((0.62, 0.40, 0.03), 0.55, 0.1, edge=(0.2, 0.17, 0.12), var=0.3)
rng = np.random.default_rng(41)


def catena(p, mat, a, b, calo, n, r=3.2):
    a, b = V(*a), V(*b)
    for i in range(n):
        t = (i + 0.5) / n; c = a + (b - a) * t - V(0, 0, 4 * calo * t * (1 - t)); d = unit((b - a) - V(0, 0, 4 * calo * (1 - 2 * t)))
        s = np.cross(d, V(0, 0, 1)); s = unit(s) if np.linalg.norm(s) > 0.1 else V(0, 1, 0); u = np.cross(s, d); w = s if i % 2 else u
        L = np.linalg.norm(b - a) / n * 0.72
        ring_tube(p, mat, np.array([c + d * math.cos(q) * L + w * math.sin(q) * L * 0.6 for q in np.linspace(0, 2 * PI, 12, endpoint=False)]), r * 0.5)


def Seguaci():
    p = Pezzo()
    # il telaio, i longheroni, il timone verso chi tira
    cuscino(p, LAMIERA, (0, 0, 72), (350, 168, 34), exp=9)
    for s in SY:
        box(p, LAMIERA, (0, s * 76, 58), (372, 16, 30), bev=0.2)
        tube(p, LAMIERA, [(176, s * 58, 66), (222, s * 20, 62), (262, 0, 60)], 8, 7, 10)
    band_ring(p, LAMIERA, (270, 0, 60), 12, 9, 5, seg=24)
    # tre ruote per parte, coi mozzi e i bulloni
    for s in SY:
        for x in (-118, 0, 118):
            cyl(p, GOMMA, (x, s * 74, 44), (x, s * 112, 44), 45, 45, 34, 0.14)
            for k in range(18):
                a = 2 * PI * k / 18; box(p, GOMMA, (x + math.cos(a) * 45, s * 93, 44 + math.sin(a) * 45), (9, 36, 7), R=rot(-math.degrees(a) + 90, 0, 0), bev=0.2)
            cyl(p, RUGGINE, (x, s * 108, 44), (x, s * 118, 44), 25, 21, 24); cyl(p, M["ferro"], (x, s * 114, 44), (x, s * 124, 44), 9, 7, 16)
            for k in range(6): a = 2 * PI * k / 6; ball(p, M["ferro"], (x + math.cos(a) * 16, s * 119, 44 + math.sin(a) * 16), 3, seg=8, ring=6)
        # i parafanghi, a scaglie
        for k in range(6): cuscino(p, VERNICE, (-150 + k * 60, s * 100, 96 + (4 if k % 2 else 0)), (64, 40, 8), R=rot(0, 0, s * -10), exp=6)
    # il cassone: sponde a piastre coi rinforzi e i bulloni, il bordo a strisce
    for s in SY:
        for k in range(5):
            x = -140 + k * 70; cuscino(p, VERNICE, (x, s * 84, 142), (66, 10, 92), R=rot(0, 0, s * rng.uniform(-1.5, 1.5)), exp=8)
            box(p, LAMIERA, (x + 35, s * 90, 142), (9, 10, 104), bev=0.2)
            for z in (106, 178): ball(p, M["ferro"], (x + 35, s * 96, z), 3.6, seg=8, ring=6)
        for k in range(12): box(p, GIALLO if k % 2 else GOMMA, (-165 + k * 30, s * 88, 192), (30, 17, 9), bev=0.1)
    for s in SX: cuscino(p, VERNICE, (s * 172, 0, 138), (11, 164, 88), exp=8); box(p, LAMIERA, (s * 176, 0, 186), (16, 176, 12), bev=0.2)
    box(p, RUGGINE, (0, 0, 94), (336, 158, 12), bev=0.1)
    # i fusti: due file, col liquido acceso nelle finestre
    for i, x in enumerate((-138, -78, -18)):
        for s in SY:
            z0 = 100; y = s * 39; m = (RUGGINE, LAMIERA, VERNICE)[(i + (s > 0)) % 3]
            cyl(p, m, (x, y, z0), (x, y, z0 + 116), 28, 28, 30, 0.1)
            for z in (z0 + 8, z0 + 40, z0 + 76, z0 + 108): band_ring(p, LAMIERA, (x, y, z), 28.5, 6, 2.5, seg=30)
            for k in range(3): a = s * PI / 2 + (k - 1) * 0.7; box(p, M["rlux"], (x + math.cos(a) * 27.6, y + math.sin(a) * 27.6, z0 + 58), (4, 9, 24), R=rot(0, math.degrees(a), 0), bev=0.2)
            cyl(p, M["ferro"], (x + 10, y, z0 + 114), (x + 10, y, z0 + 123), 6, 5, 12)
    # davanti: le casse e la bobina di cavo
    for c, d, m in (((92, -36, 132), (96, 76, 62), LAMIERA), ((92, 40, 126), (100, 66, 50), RUGGINE), ((84, 6, 190), (84, 92, 50), VERNICE)):
        cuscino(p, m, c, d, R=rot(0, rng.uniform(-5, 5), 0), exp=9)
        for s in SY: box(p, M["ferro"], V(*c) + V(s * d[0] * 0.3, 0, 0), (7, d[1] + 3, d[2] + 3), bev=0.2)
        box(p, M["rlux"], V(*c) + V(d[0] * 0.5 + 1, 0, 6), (3, 22, 5), bev=0.2)
    # le cinghie e le catene
    for x in (-108, -48, 60):
        catena(p, LAMIERA, (x, -86, 194), (x, 0, 236), 0, 9); catena(p, LAMIERA, (x, 0, 236), (x, 86, 194), 0, 9)
    # dietro: l'occhio che guarda chi insegue, i fanali, il gancio
    cyl(p, LAMIERA, (-182, 0, 150), (-200, 0, 150), 32, 28, 32); IB.eye(p, V(-196, 0, 150), 23, look=(-1, 0, 0))
    for s in SY:
        box(p, M["rlux"], (-181, s * 66, 166), (5, 22, 9), bev=0.2); tube(p, M["ferro"], [(-150, s * 60, 80), (-190, s * 70, 76), (-206, s * 62, 96)], 6, 5, 10)
    return p


def Fedeli():
    p = Pezzo()
    # la lastra: marmo a gradini, il bordo d'oro, sotto le lame di luce che la tengono su
    cuscino(p, M["marmo"], (0, 0, 74), (352, 172, 26), exp=10); cuscino(p, M["marmo"], (0, 0, 97), (322, 146, 20), exp=10)
    for z, a, b in ((62, 176, 86), (88, 168, 80)):
        ring_tube(p, M["oro"], np.array([V(np.sign(math.cos(t)) * abs(math.cos(t)) ** 0.22 * a, np.sign(math.sin(t)) * abs(math.sin(t)) ** 0.22 * b, z) for t in np.linspace(0, 2 * PI, 90, endpoint=False)]), 3.4, 8)
    for x in (-110, 0, 110):
        for s in SY:
            cuscino(p, M["marmo"], (x, s * 46, 54), (58, 40, 20), exp=5); ball(p, M["luce"], (x, s * 46, 41), (22, 14, 5), seg=20, ring=8); band_ring(p, M["oro"], (x, s * 46, 45), 22, 5, 3, seg=30)
    # il giogo: due ali d'oro verso chi tira
    for s in SY: tube(p, M["oro"], [(168, s * 60, 82), (216, s * 34, 88), (262, 0, 80)], 7, 5, 12)
    band_ring(p, M["oro"], (270, 0, 80), 13, 9, 4, seg=30)
    # lo scrigno: zoccolo, colonnine tortili, pannelli con gli occhi, il tetto a scaglie
    cuscino(p, M["marmo"], (0, 0, 113), (236, 106, 16), exp=9)
    cuscino(p, M["marmo"], (0, 0, 154), (208, 82, 74), exp=10)
    for x in (-108, -36, 36, 108):
        for s in SY:
            pts = [V(x + math.cos(t * 9) * 2.6, s * 47 + math.sin(t * 9) * 2.6, 120 + 70 * t) for t in np.linspace(0, 1, 26)]
            tube(p, M["oro"], pts, 5.4, 5.4, 10, 40)
            for z in (121, 190): cuscino(p, M["oro"], (x, s * 47, z), (17, 17, 7), exp=5)
    for x in (-72, 0, 72):
        for s in SY:
            band_ring(p, M["oro"], (x, s * 42, 154), 25, 6, 4, R=rot(0, 0, 90), seg=36); IB.eye(p, V(x, s * 38, 154), 15, look=(0, s, 0), slit=False, iris="azzurro")
    for s in SX: band_ring(p, M["oro"], (s * 105, 0, 154), 27, 6, 4, R=rot(90, 0, 0), seg=36); ball(p, M["luce"], (s * 101, 0, 154), (8, 17, 17), seg=20, ring=12)
    cuscino(p, M["oro"], (0, 0, 196), (244, 114, 10), exp=9)
    for s in SY:
        for r in range(4):
            for k in range(13):
                x = -114 + k * 19 + (9.5 if r % 2 else 0)
                if abs(x) > 116: continue
                y, z = s * (52 - r * 13.5), 203 + r * 11.5
                cuscino(p, M["oro"] if (k + r) % 4 == 0 else M["marmo"], (x, y, z), (20, 20, 4), R=rot(0, 0, s * -41), exp=4, n=4)
    tube(p, M["oro"], [(-122, 0, 246), (0, 0, 249), (122, 0, 246)], 5, 5, 10)
    for s in SX: cyl(p, M["oro"], (s * 122, 0, 244), (s * 134, 0, 268), 5, 1, 10)
    # l'aureola sopra, i ceri agli angoli, le corde di perle
    band_ring(p, M["oro"], (0, 0, 292), 40, 8, 4, seg=64); ball(p, M["luce"], (0, 0, 292), 11, seg=18, ring=12)
    for a in np.linspace(0, 2 * PI, 12, endpoint=False): cyl(p, M["oro"], (math.cos(a) * 43, math.sin(a) * 43, 292), (math.cos(a) * (62 if a % 1 < 0.5 else 54), math.sin(a) * (62 if a % 1 < 0.5 else 54), 292), 2.4, 0.4, 8)
    cyl(p, M["oro"], (0, 0, 248), (0, 0, 283), 3, 2, 10)
    for x in SX:
        for s in SY:
            for k, (dx, dy, h) in enumerate(((0, 0, 58), (15, 8, 40), (-12, 10, 30))):
                q = V(x * 143 + dx * -x, s * 56 + dy * -s, 107); cyl(p, M["osso"], q, q + V(0, 0, h), 7.5, 6.6, 16); cyl(p, M["luce"], q + V(0, 0, h - 1), q + V(0, 0, h + 15), 4, 0.5, 10)
    for s in SY:
        for a, b in ((-108, -36), (-36, 36), (36, 108)):
            for t in np.linspace(0.08, 0.92, 11): ball(p, M["oro"], (a + (b - a) * t, s * 59, 190 - 4 * 17 * t * (1 - t)), 3.2, seg=10, ring=8)
    return p


def Fnord():
    p = Pezzo()
    # il ventre: anelli di chitina che strisciano
    for k in range(9):
        x = -152 + k * 38; r = 1.0 - 0.16 * abs(k - 4) / 4
        ball(p, M["chitina2"] if k % 2 else M["chitina"], (x, 0, 48), (31, 86 * r, 46), seg=30, ring=16, disp=lambda u: 1 + 0.05 * math.sin(u[1] * 14))
        for s in SY: IB.spike(p, M["osso"], V(x, s * 74 * r, 34), V(x - 26, s * 116 * r, 6), 8)
    tube(p, M["chitina"], [(-150, 0, 60), (-198, 0, 58), (-236, 0, 86), (-246, 0, 122)], 40, 5, 14, 26, ridges=8, depth=0.18)
    for s in SY: tube(p, M["chitina"], [(150, s * 46, 50), (206, s * 34, 46), (264, s * 6, 58)], 15, 7, 12, 20, ridges=7, depth=0.16)
    # il nido: il letto di tela, poi la covata
    ball(p, M["tela"], (0, 0, 84), (166, 80, 34), seg=36, ring=16, disp=lambda u: 1 + 0.06 * math.sin(u[0] * 19 + u[1] * 11))
    U = [(-112, -30, 122, 34), (-104, 34, 120, 32), (-46, -40, 126, 38), (-38, 34, 128, 40), (26, -38, 126, 39), (34, 36, 124, 36), (94, -28, 120, 34), (98, 34, 118, 31), (-76, 2, 168, 37), (-6, -2, 176, 43), (62, 2, 166, 36), (-34, 20, 214, 23), (22, -18, 214, 21), (128, 2, 114, 24), (-142, 4, 114, 25)]
    for x, y, z, r in U: ball(p, M["uovo"], (x, y, z), (r, r * 0.94, r * 1.22), R=rot(rng.uniform(-16, 16), rng.uniform(0, 360), rng.uniform(-16, 16)), seg=28, ring=20)
    for k in range(26):
        a = rng.uniform(0, 2 * PI); ball(p, M["vlux"] if k % 5 == 0 else M["uovo"], (math.cos(a) * 146 * rng.uniform(0.75, 1), math.sin(a) * 72, 104 + rng.uniform(-6, 12)), rng.uniform(7, 13), seg=14, ring=10)
    # le costole che la stringono, con le spine e i fili di seta
    for k in range(6):
        x = -132 + k * 53
        for s in SY:
            pts = [(x, s * 74, 52), (x + 5, s * 96, 118), (x + 8, s * 78, 192), (x + 12, s * 34, 238), (x + 14, s * 9, 246)]
            tube(p, M["osso"], pts, 11, 4.5, 12, 30, ridges=9, depth=0.14); IB.spike(p, M["osso"], V(*pts[1]), V(*pts[1]) + V(-14, s * 34, 16), 7); IB.spike(p, M["osso"], V(*pts[2]), V(*pts[2]) + V(-12, s * 24, 30), 6)
    tube(p, M["chitina"], [(-136, 0, 238), (0, 0, 250), (150, 0, 240)], 11, 9, 12, 40, ridges=16, depth=0.18)
    for k in range(34):
        x = rng.uniform(-130, 130); s = SY[k % 2]; x2 = x + rng.uniform(-50, 50)
        tube(p, M["tela"], [(x, s * 88, rng.uniform(90, 150)), ((x + x2) / 2, s * rng.uniform(50, 74), rng.uniform(150, 190)), (x2, s * 16, 240)], 1.7, 1.1, 5, 14)
    # la testa cieca davanti: due occhi verdi
    ball(p, M["chitina"], (160, 0, 74), (34, 54, 40), seg=26, ring=16)
    for s in SY: ball(p, M["vlux"], (184, s * 24, 88), 8, seg=14, ring=10); ball(p, M["vlux"], (178, s * 40, 78), 5, seg=12, ring=8)
    return p


CAT = {"CNV_R": Seguaci, "CNV_O": Fedeli, "CNV_V": Fnord}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); objs = []
    for k, fn in CAT.items():
        q = fn(); finish(q, 12, ao_dist=45.0); o = IB.to_obj(q, "SM_" + k); n = IB.decima(o, 42000)
        print("CONVOGLI", k, n, flush=True); o.data.materials.append(IB.mat_foto()); objs.append(o)
    IB.esporta(objs, os.path.abspath(a[0]))
    if len(a) > 1:
        for i, o in enumerate(objs): o.location = (0, -(i - 1) * 4.6, 0)
        photo(os.path.abspath(a[1]), (0, 0, 120), 1500, yaw=48, pitch=16, size=(1700, 760), lens=48, sky=(0.32, 0.34, 0.4), samples=20)


if __name__ == "__main__": main()

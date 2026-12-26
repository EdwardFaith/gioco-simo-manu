# EYE IN THE SKY - (Claude di Manu) LE TRINCEE DEI FRONTI (Terra/EyeFronts): prima erano due scatoloni color sabbia.
#   TRN_Sacchi   7,8 m di sacchi di sabbia veri uno sull'altro, due feritoie, assi e pali dietro, una cassa, i cavalletti col filo spinato davanti
#   TRN_Asta_<R|O|V>   l'asta con lo stendardo della fazione che si muove al vento (scolpito a onda)
# +X verso il nemico, origine a terra in mezzo. Uso: blender -b --factory-startup --python Tools/trincea_blender.py -- <cartella fbx> [foto.png]
import sys, os, math, bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

M, SY = IB.M, (-1, 1)
JUTA = [Mat(c, 0.95, 0.0, edge=(0.62, 0.54, 0.38), var=0.35, groove=0.4) for c in ((0.40, 0.33, 0.21), (0.34, 0.28, 0.18), (0.44, 0.37, 0.25), (0.30, 0.26, 0.17))]
TERRA = Mat((0.12, 0.09, 0.06), 0.98, 0.0, var=0.4)
LEGNO = Mat((0.2, 0.125, 0.065), 0.8, 0.0, edge=(0.36, 0.25, 0.14), var=0.35, groove=0.5)
FERRO = Mat((0.2, 0.13, 0.09), 0.6, 0.8, edge=(0.42, 0.36, 0.32), var=0.4)
VERDE = Mat((0.09, 0.105, 0.05), 0.55, 0.35, edge=(0.32, 0.31, 0.27), var=0.3, groove=0.5)
rng = np.random.default_rng(12)
BUCHI = (-150, 120)


def sacco(p, c, lungo_y=True, L=66, W=42, H=27):
    R = rot(rng.uniform(-3, 3), (90 if lungo_y else 0) + rng.uniform(-6, 6), rng.uniform(-4, 4)); m = JUTA[int(rng.integers(4))]
    c = V(*c) + rng.uniform(-1.6, 1.6, 3); cuscino(p, m, c, (L * rng.uniform(0.96, 1.05), W, H), R=R, exp=3.6, n=5)
    # l'orlo cucito, la bocca legata
    e = c + R @ V(L * 0.5, 0, 0); box(p, m, e, (5, W * 0.62, 5), R=R, bev=0.4)


def Sacchi():
    p = Pezzo()
    box(p, TERRA, (0, 0, 55), (104, 740, 112), bev=0.1); box(p, TERRA, (0, 0, -52), (190, 786, 136), bev=0.1)
    for k in range(5):
        z = 14 + k * 24; off = 32 if k % 2 else 0
        for x in (-60, 60):
            for j in range(-6, 7):
                y = j * 64 + off - 16
                if abs(y) < 384: sacco(p, (x - math.copysign(k * 2.2, x), y, z))
        for s in SY: sacco(p, (0, s * 372, z), False, 74)
    for k in range(3):
        z = 134 + k * 23
        for x in ((-34, 22) if k < 2 else (-6,)):
            for j in range(-6, 7):
                y = j * 62 + (30 if k % 2 else 0) - 14
                if abs(y) > 366 or any(abs(y - b) < 62 for b in BUCHI): continue
                sacco(p, (x, y, z), True, 64)
    # le feritoie: una trave sopra i lati, il fondo di assi
    for b in BUCHI:
        for s in SY: box(p, LEGNO, (0, b + s * 48, 150), (118, 8, 52), bev=0.2)
        box(p, LEGNO, (0, b, 124.5), (118, 92, 5), bev=0.2)
    # dietro: i pali e le assi che reggono, la pedana
    for j in range(-3, 4):
        cyl(p, LEGNO, (-92, j * 118, -110), (-86, j * 118 + rng.uniform(-3, 3), 168), 7, 6, 12)
    for k in range(4):
        for s in SY: box(p, LEGNO, (-82, s * 190, 24 + k * 34), (4.5, 378, 25), R=rot(0, 0, rng.uniform(-0.7, 0.7)), bev=0.15)
    for k in range(15): box(p, LEGNO, (-150, -366 + k * 52, 4), (104, 40, 5), R=rot(0, rng.uniform(-3, 3), 0), bev=0.15)
    # la cassa di munizioni e i bossoli
    box(p, VERDE, (-140, 90, 31), (60, 92, 46), bev=0.05)
    for y in (56, 124): box(p, FERRO, (-140, y, 31), (62.5, 5, 48.5), bev=0.2)
    box(p, FERRO, (-171, 90, 34), (3, 16, 12), bev=0.2)
    # davanti: i cavalletti a croce e tre spire di filo spinato
    for k in range(-3, 4):
        x, y = 700 + (k & 1) * 60, k * 120
        for s in SY: cyl(p, FERRO, (x - s * 62, y, -60), (x + s * 34, y + 6 * s, 128), 4.2, 3.8, 8)
        cyl(p, LEGNO, (x, y, -80), (x, y + rng.uniform(-6, 6), 142), 5.5, 4.5, 10)
    for x, z, r in ((716, 40, 36), (744, 44, 38), (730, 96, 32)):
        n = 26 * 14; pts = [V(x + math.cos(t) * r, -400 + 800 * i / n + math.sin(t * 0.37) * 3, z + math.sin(t) * r) for i in range(n + 1) for t in (2 * PI * i / 14,)]
        tube(p, FERRO, pts, 0.75, 0.75, 4, n)
        for i in range(5, n, 7):
            q = pts[i]; d = rng.normal(0, 1, 3); d = d / np.linalg.norm(d) * 4.6
            cyl(p, FERRO, q - d, q + d, 0.5, 0.2, 4)
    return p


def Asta(f):
    p = Pezzo(); st, bordo = {"R": (M["rosso"], M["ferro"]), "O": (M["marmo"], M["oro"]), "V": (M["chitina"], M["osso"])}[f]
    st = Mat(tuple(st.color[:3]) if hasattr(st, "color") else {"R": (0.36, 0.03, 0.03), "O": (0.78, 0.72, 0.58), "V": (0.06, 0.2, 0.05)}[f], 0.85, 0.0, var=0.15)
    cyl(p, LEGNO, (-120, 0, -100), (-120, 0, 590), 7, 5, 14)
    for z in (30, 300, 470): band_ring(p, bordo, (-120, 0, z), 7.5, 7, 2, seg=24)
    cyl(p, bordo, (-120, -14, 596), (-120, 196, 590), 4, 3, 10); ball(p, bordo, (-120, 0, 606), 11, seg=18, ring=12)
    cyl(p, bordo, (-120, 0, 612), (-120, 0, 650), 7, 0.6, 8)
    onda = lambda u, w: 16 * u ** 0.8 * math.sin(u * 7.5 + w * 1.7) * (0.35 + 0.65 * w)
    def telo(u, w):   # u lungo il telo, w verso il basso
        coda = 34 * abs(2 * u - 1) if w > 0.85 else 0
        P = V(-120 + onda(u, w), 8 + 178 * u, 588 - 262 * w + coda * (w - 0.85) / 0.15)
        e = 0.01; T1 = V(onda(u + e, w) - onda(u, w), 178 * e, 0); T2 = V(onda(u, w + e) - onda(u, w), 0, -262 * e); N = np.cross(T1, T2)
        return P, N / np.linalg.norm(N)
    grid_plate(p, st, telo, 34, 26, 1.6, trim=bordo, trim_r=2.4)
    # il segno della fazione, su tutte e due le facce
    for s in SY:
        def su(y, z, off=2.4): u, w = (y - 8) / 178, (588 - z) / 262; P, N = telo(u, w); return P + N * s * off
        if f == "O":
            tube(p, bordo, [su(97, z) for z in range(400, 561, 10)], 6, 6, 8, 40); tube(p, bordo, [su(y, 512) for y in range(50, 145, 8)], 6, 6, 8, 30)
        else:
            for r in (46, 30): tube(p, bordo, [su(97 + math.cos(a) * r * 1.15, 480 + math.sin(a) * r) for a in np.linspace(0, 2 * PI, 40)], 3.6, 3.6, 6, 80)
            ball(p, M["rlux" if f == "R" else "vlux"], su(97, 480), V(5, 15, 15), seg=16, ring=10)
            if f == "V":
                for k in range(8): a = 2 * PI * k / 8 + 0.2; tube(p, bordo, [su(97 + math.cos(a) * r * 1.1, 480 + math.sin(a) * r) for r in (46, 58, 70)], 3, 1, 6, 10)
    return p


CAT = {"TRN_Sacchi": (Sacchi, 26000), **{"TRN_Asta_" + f: ((lambda f=f: Asta(f)), 7000) for f in "ROV"}}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = {}
    for n, (fn, tri) in CAT.items():
        p = fn(); finish(p, 10, ao_dist=60.0); o = IB.to_obj(p, "SM_" + n); print("TRINCEA", n, IB.decima(o, tri), flush=True); o.data.materials.append(IB.mat_foto()); O[n] = o
    IB.esporta(list(O.values()), os.path.abspath(a[0]))
    if len(a) > 1:
        for i, f in enumerate("ROV"): O["TRN_Asta_" + f].location = [0, (i - 1) * 2.6, 0]
        IB.photo(os.path.abspath(a[1]), (150, 0, 200), 1500, yaw=150.0, pitch=14, size=(1500, 760), lens=36, sky=(0.35, 0.36, 0.4), samples=12)


if __name__ == "__main__": main()

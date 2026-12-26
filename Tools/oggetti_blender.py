# EYE IN THE SKY - (Claude di Manu) LE COSE DA RACCOGLIERE per terra (Terra/EyeTerraDirector, SpawnPickup): prima erano scatolette e palline accese.
#   OGG_Colpi     la cassetta delle munizioni, aperta, coi colpi in fila     OGG_Granate   tre granate legate
#   OGG_Siringa   la siringa della cura, col liquido che brilla                OGG_Medica    la borsa del medico
#   OGG_Risorse   la cassa delle risorse di guerra                            OGG_Denti     il mucchietto di denti d'oro
# Uso: blender -b --factory-startup --python Tools/oggetti_blender.py -- <cartella fbx> [foto.png]
import sys, os, math, bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import velivoli_blender as VB
from modelli_lib import *

M, SY = IB.M, (-1, 1)
VERDE = Mat((0.09, 0.105, 0.05), 0.55, 0.35, edge=(0.32, 0.31, 0.27), var=0.3, groove=0.5)
ACCIAIO = Mat((0.3, 0.3, 0.31), 0.3, 1.0, edge=(0.6, 0.6, 0.6), var=0.15)
OTTONE = Mat((0.75, 0.48, 0.16), 0.25, 1.0, edge=(1.0, 0.8, 0.45), var=0.15)
RAME = Mat((0.6, 0.25, 0.12), 0.3, 1.0, edge=(0.9, 0.5, 0.3), var=0.15)
TELA = Mat((0.24, 0.2, 0.13), 0.9, 0.0, edge=(0.4, 0.34, 0.24), var=0.3)
CUOIO = Mat((0.11, 0.05, 0.025), 0.7, 0.0, edge=(0.26, 0.14, 0.07), var=0.3)
LEGNO = Mat((0.2, 0.115, 0.055), 0.75, 0.0, edge=(0.36, 0.23, 0.12), var=0.35, groove=0.5)
BIANCO = Mat((0.78, 0.77, 0.72), 0.7, 0.0, var=0.08)
ROSSO = Mat((0.55, 0.03, 0.025), 0.5, 0.0, var=0.12)
VETRO = Mat((0.35, 0.95, 0.5), 0.1, 0.0, glow=0.35)


def colpo(p, x, y, z, h=5.0, r=0.75):
    cyl(p, OTTONE, (x, y, z), (x, y, z + h * 0.68), r, r, 12); cyl(p, OTTONE, (x, y, z + h * 0.68), (x, y, z + h * 0.76), r, r * 0.68, 12)
    tube(p, RAME, [V(x, y, z + h * 0.74), V(x, y, z + h * 0.9), V(x, y, z + h * 1.06)], r * 0.66, r * 0.12, 10, 6)


def Colpi():
    p = Pezzo()
    box(p, VERDE, (0, 0, -1), (28, 15, 15), bev=0.05)
    for z in (-6, 4.6): box(p, VERDE, (0, 0, z), (29, 16, 1.6), bev=0.3)
    for s in SY:
        for x in (-8, 0, 8): box(p, VERDE, (x, s * 7.6, -1), (1.4, 0.9, 10), bev=0.3)
        box(p, OTTONE, (0, s * 7.75, 0.5), (11, 0.5, 4.5), bev=0.15)
        cyl(p, ACCIAIO, (s * 11, -8.2, 5.2), (s * 11, -9.4, 5.2), 1.1, 1.1, 12)
    box(p, M["pupilla"], (0, 0, 6.2), (25, 12, 1.0), bev=0.2)
    for i in range(11):
        for j in range(4): colpo(p, -11 + i * 2.2, -4.3 + j * 2.9, 5.6 + (0.5 if (i * 7 + j * 3) % 5 == 0 else 0))
    # il coperchio, aperto all'indietro
    R = rot(0, 0, -62); box(p, VERDE, V(0, 13.2, 10.8), (29, 15, 2.4), R=R, bev=0.3)
    for x in (-9, 9): box(p, ACCIAIO, (x, 8.1, 5.6), (3, 1.2, 2.4), bev=0.3)
    box(p, ACCIAIO, (-14.8, 0, 1), (0.8, 6, 5), bev=0.2); tube(p, ACCIAIO, [V(14.2, -4, 2), V(17, -4, 0), V(17, 4, 0), V(14.2, 4, 2)], 0.5, 0.5, 8, 20)
    return p


def Granate():
    p = Pezzo()
    for k in range(3):
        a = 2 * PI * k / 3; c = V(math.cos(a) * 5.4, math.sin(a) * 5.4, 0); d = V(math.cos(a), math.sin(a), 0)
        loft(p, VERDE, [c + V(0, 0, z) for z in (-6.2, -5.4, -3, 0, 3, 5.2, 6)], [2.2, 3.7, 4.7, 5, 4.7, 3.4, 2.2], (1, 0, 0), 20)
        for z in (-3.6, -1.2, 1.2, 3.6): band_ring(p, VERDE, c + V(0, 0, z), 4.85, 1.0, 0.7, seg=28)
        for j in range(8): b = 2 * PI * j / 8; tube(p, VERDE, [c + V(math.cos(b) * r, math.sin(b) * r, z) for r, z in ((4.1, -4.6), (5.1, 0), (4.1, 4.6))], 0.42, 0.42, 6, 8)
        cyl(p, ACCIAIO, c + V(0, 0, 5.6), c + V(0, 0, 8.6), 2.1, 1.8, 16); cyl(p, ACCIAIO, c + V(0, 0, 8.6), c + V(0, 0, 9.8), 2.5, 2.3, 16)
        tube(p, ACCIAIO, [c + V(0, 0, 9.8) + d, c + V(0, 0, 9.4) + d * 4.3, c + V(0, 0, 4) + d * 5.8, c + V(0, 0, -1) + d * 5.8], 0.62, 0.5, 6, 16)
        band_ring(p, OTTONE, c - d * 3.4 + V(0, 0, 9.0), 1.7, 0.45, 0.45, R=rot(90, 0, 0), seg=20)
    for z in (-2.4, 2.4): band_ring(p, CUOIO, (0, 0, z), 10.7, 1.8, 0.7, seg=48)
    return p


def Siringa():
    p = Pezzo()
    cyl(p, VETRO, (0, 0, -7), (0, 0, 6), 2.5, 2.5, 24)
    for z in (-7.4, 6.4): cyl(p, ACCIAIO, (0, 0, z - 0.9), (0, 0, z + 0.9), 3.3, 3.3, 24)
    for k in range(4): a = PI / 4 + k * PI / 2; cyl(p, ACCIAIO, (math.cos(a) * 3, math.sin(a) * 3, -7), (math.cos(a) * 3, math.sin(a) * 3, 6), 0.45, 0.45, 8)
    for k in range(6): band_ring(p, BIANCO, (0, 0, -5 + k * 1.9), 2.62, 0.22, 0.12, seg=24)
    cyl(p, ACCIAIO, (0, 0, 7), (0, 0, 13), 0.9, 0.9, 12); cyl(p, ACCIAIO, (0, 0, 13), (0, 0, 14), 3, 3, 24)
    box(p, ACCIAIO, (0, 0, 7.6), (11, 2.6, 1), bev=0.4)
    for s in SY: band_ring(p, ACCIAIO, (s * 6.6, 0, 7.6), 1.9, 0.8, 0.7, R=rot(0, 0, 90), seg=20)
    cyl(p, OTTONE, (0, 0, -8), (0, 0, -10.4), 2, 1, 16); cyl(p, ACCIAIO, (0, 0, -10.2), (0, 0, -18), 0.28, 0.12, 8)
    return p


def Medica():
    p = Pezzo(); cuscino(p, TELA, (0, 0, 0), (26, 13, 18), exp=6)
    cuscino(p, TELA, (0, -1.2, 5.4), (26.6, 13.6, 9), exp=6)
    for x in (-8, 8): box(p, CUOIO, (x, -7.2, 1), (2.4, 1.1, 13), bev=0.3); box(p, OTTONE, (x, -8, -1.4), (3.4, 0.7, 3), bev=0.25)
    cyl(p, BIANCO, (0, -7.4, 3.4), (0, -8.3, 3.4), 4.6, 4.4, 28)
    box(p, ROSSO, (0, -8.5, 3.4), (6, 0.5, 1.9), bev=0.12); box(p, ROSSO, (0, -8.5, 3.4), (1.9, 0.5, 6), bev=0.12)
    tube(p, CUOIO, [V(-9, 0, 9), V(-7, 0, 13), V(7, 0, 13), V(9, 0, 9)], 0.95, 0.95, 10, 24)
    for s in SY: cuscino(p, TELA, (s * 14, 0, -2), (4.5, 10, 11), exp=6)
    return p


def Risorse():
    p = Pezzo()
    box(p, M["pupilla"], (0, 0, 0), (25, 17, 14), bev=0.2)
    for s in SY:
        for k in range(3): box(p, LEGNO, (0, s * 8.8, -5 + k * 5), (27, 1.3, 4.5), bev=0.25); box(p, LEGNO, (s * 13, 0, -5 + k * 5), (1.3, 17, 4.5), bev=0.25)
        for x in SY: box(p, ACCIAIO, (x * 12.9, s * 8.9, 0), (3, 3, 17), bev=0.12)
        for x in SY:
            for z in (-6.6, 6.6): ball(p, OTTONE, (x * 12.9, s * 10.5, z), 0.55, seg=8, ring=5)
    # quello che trabocca: lingotti, un ingranaggio, cristalli
    for k, (x, y, r) in enumerate(((-7, -3, 12), (-6, 3.4, -8), (-6.6, 0, 80))): box(p, M["oro"], (x, y, 8.4 + (k == 2) * 2.8), (9, 4.6, 3), R=rot(0, r, 0), bev=0.5, taper=0.9)
    band_ring(p, ACCIAIO, (4.4, -2.4, 9.6), 4.1, 2, 2.2, R=rot(0, 0, 24), seg=36)
    for k in range(10): a = 2 * PI * k / 10; box(p, ACCIAIO, V(4.4, -2.4, 9.6) + rot(0, 0, 24) @ V(math.cos(a) * 5, math.sin(a) * 5, 0), (1.8, 1.5, 1.8), R=rot(0, 0, 24) @ rot(0, math.degrees(a), 0), bev=0.2)
    for (x, y, h, t) in ((8, 4, 10, 10), (5, 5, 7.5, -14), (10, 1.6, 6, 26)): d = rot(t, 0, t * 0.6) @ V(0, 0, 1); cyl(p, M["azzurro"], V(x, y, 6), V(x, y, 6) + d * h * 0.72, 1.7, 1.5, 6); cyl(p, M["azzurro"], V(x, y, 6) + d * h * 0.72, V(x, y, 6) + d * h, 1.5, 0.1, 6)
    return p


def Denti():
    p = Pezzo(); rng = np.random.default_rng(4)
    for k in range(17):
        a = k * 2.4; r = 1.5 * math.sqrt(k); z = 5.4 - 0.75 * r; c = V(math.cos(a) * r, math.sin(a) * r, z); R = rot(*(rng.uniform(-70, 70, 3)))
        f = lambda q: c + R @ V(*q)
        loft(p, M["oro"], [f((0, 0, h)) for h in (2.2, 1.7, 0.7, -0.4, -1.0)], [0.9, 1.6, 1.75, 1.45, 1.2], R @ V(1, 0, 0), 14, exp=2.8)
        for x in SY: ball(p, M["oro"], f((x * 0.75, 0.6, 1.9)), 0.72, seg=10, ring=6); ball(p, M["oro"], f((x * 0.75, -0.6, 1.9)), 0.72, seg=10, ring=6); tube(p, M["oro"], [f((x * 0.6, 0, -0.6)), f((x * 0.95, 0, -2.2)), f((x * 0.7, 0, -3.6))], 0.8, 0.22, 8, 8)
    return p


CAT = {"OGG_Colpi": Colpi, "OGG_Granate": Granate, "OGG_Siringa": Siringa, "OGG_Medica": Medica, "OGG_Risorse": Risorse, "OGG_Denti": Denti}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = {}
    for n, fn in CAT.items():
        p = fn(); finish(p, 12, ao_dist=8.0); o = IB.to_obj(p, "SM_" + n); print("OGGETTO", n, IB.decima(o, 6000), flush=True); o.data.materials.append(IB.mat_foto()); O[n] = o
    IB.esporta(list(O.values()), os.path.abspath(a[0]))
    if len(a) > 1:
        for i, o in enumerate(O.values()): o.location = [0, -(i - 2.5) * 0.4, 0.2]
        IB.photo(os.path.abspath(a[1]), (0, 0, 20), 190, yaw=35.0, pitch=18, size=(1500, 560), lens=36, sky=(0.35, 0.36, 0.4), samples=12)


if __name__ == "__main__": main()

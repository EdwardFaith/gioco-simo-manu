# EYE IN THE SKY - (Claude di Simo) LA FINE DELLA CITTA' (scelta da Simo il 28/12/2026): dopo la conquista qualcosa la distrugge.
#   Seguaci, LA COLATA: il crogiolo appeso alla nave (Vasca, si inclina; Giogo, sta fermo).  Fedeli, IL SOLE CHE SCENDE: Anello, Raggi, Cuore.
#   Fnord, IL DIVORATORE: usa il verme che c'e' gia' (SM_COL_W_*).  Terra/EyeCityFall.cpp li muove; nel gioco sono ingranditi venti volte.
# Uso: blender -b --factory-startup --python Tools/fine_citta_blender.py -- foto|fbx <cartella> [CF_Vasca ...]
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from armi_classi_blender import *


def cerchio(r, z=0.0, n=72): return [V(C_(a) * r, S_(a) * r, z) for a in np.linspace(0, 2 * PI, n, endpoint=False)]


def CF_Vasca():
    """Il crogiolo: un secchio di ghisa spesso, le fasce rivettate, il becco davanti, il metallo che bolle dentro. Il perno e' nell'origine."""
    p = Pezzo()
    incisa(p, CARBONE, [(-38, 3), (-37, 15), (-30, 21), (-12, 25), (8, 28), (16, 29.5), (18, 31), (20, 30.5), (20, 27), (15, 25.8), (-8, 21.5), (-26, 17), (-30, 6)], 56, (0, 0, 0), "z", 0)
    for z, r in ((-26, 22.6), (-9, 25.9), (8, 28.4)):
        ring_tube(p, FERRO_S, cerchio(r, z), 1.5, 8)
        [cyl(p, OTTONE, V(C_(a) * (r + 0.9), S_(a) * (r + 0.9), z), V(C_(a) * (r + 2.3), S_(a) * (r + 2.3), z), 0.75, 0.6, 8, 0.1) for a in np.linspace(0, 2 * PI, 28, endpoint=False)]
    for i in range(12): a = i * PI / 6 + 0.13; tube(p, FERRO_S, [V(C_(a) * 21.5, S_(a) * 21.5, -30), V(C_(a) * 25.2, S_(a) * 25.2, -12), V(C_(a) * 29.2, S_(a) * 29.2, 12)], 1.1, 1.1, 8, 8)
    tube(p, CARBONE, [V(24, 0, 15), V(32, 0, 17.5), V(39, 0, 17)], 6.2, 4.4, 14, 14); tube(p, FUSO_C, [V(20, 0, 17.6), V(31, 0, 20.2), V(40, 0, 19.4)], 4.6, 3.2, 12, 14)
    cyl(p, FUSO_C, (0, 0, 13.5), (0, 0, 15.0), 25.6, 25.6, 56, 0.2); rg = np.random.RandomState(4)
    [ball(p, FUSO_C, V(C_(a) * r, S_(a) * r, 15), (g, g, g * 0.6), seg=14, ring=8) for a, r, g in zip(rg.rand(22) * 2 * PI, 22 * np.sqrt(rg.rand(22)), 0.8 + 2.4 * rg.rand(22))]
    for s in SY: cyl(p, FERRO, (0, s * 26, 0), (0, s * 38, 0), 4.4, 4.4, 24, 0.4); ring_tube(p, OTTONE, [V(C_(a) * 5.4, s * 31, S_(a) * 5.4) for a in np.linspace(0, 2 * PI, 32, endpoint=False)], 1.0, 8)
    return p


def CF_Giogo():
    """Le due braccia che tengono il crogiolo, i pistoni e le catene che salgono alla nave."""
    p = Pezzo()
    for s in SY:
        cyl(p, FERRO_S, (0, s * 35, 0), (0, s * 45, 0), 7.6, 7.6, 28, 0.5)
        [cyl(p, OTTONE, V(C_(a) * 5.6, s * 45, S_(a) * 5.6), V(C_(a) * 5.6, s * 46.4, S_(a) * 5.6), 0.9, 0.7, 8, 0.1) for a in np.linspace(0, 2 * PI, 10, endpoint=False)]
        for x in SY: catena(p, FERRO_S, [V(x * 12, s * 22, 60 + 6 * k) for k in range(12)], 5.0, 0.95, 3.2); tube(p, CROMO, [V(x * 6.2, s * 40, 4), V(x * 7.5, s * 33, 34)], 1.5, 1.5, 8, 10); tube(p, FERRO_S, [V(x * 7.5, s * 33, 32), V(x * 9, s * 24, 60)], 2.3, 2.3, 8, 12)
        cyl(p, FERRO_S, (-15, s * 23, 61), (15, s * 23, 61), 3.0, 3.0, 18, 0.4)
    loft(p, LAMIERA, spline([V(0, -40, -5), V(0, -41, 18), V(0, -37, 44), V(0, -22, 60), V(0, 0, 63), V(0, 22, 60), V(0, 37, 44), V(0, 41, 18), V(0, 40, -5)], 70), [(5.0, 6.2)] * 70, ref=V(1, 0, 0), seg=18); [cyl(p, CARBONE, (x * 9, y * 14, 62), (x * 9, y * 14, 74), 3.2, 2.6, 18, 0.4) for x in SY for y in SY]
    return p


def CF_Anello():
    """L'aureola immensa: tre cerchi d'oro cesellati, le piastre di marmo incastonate."""
    p = Pezzo()
    for r, z, g, m in ((50, 0, 2.6, ORO), (44.5, 1.6, 1.1, ORO), (55.5, -1.2, 1.2, ORO), (47.2, 0.6, 0.7, LUCE_F)): ring_tube(p, m, cerchio(r, z, 128), g, 12)
    for i in range(24):
        a = i * PI / 12; d = V(C_(a), S_(a), 0); t = V(-S_(a), C_(a), 0)
        loft(p, MARMO, [d * 50 + t * x + V(0, 0, 2.2) for x in np.linspace(-4.2, 4.2, 12)], [(2.6 * math.sin(PI * (0.08 + 0.84 * k)) + 0.2, 1.3) for k in np.linspace(0, 1, 12)], ref=d, seg=14); ball(p, LUCE_F, d * 50 + V(0, 0, 3.8), (1.0, 1.0, 0.7), seg=14, ring=8)
        tube(p, ORO, [d * 44.5 + V(0, 0, 1.6), d * 47 + t * 3 + V(0, 0, 3), d * 55.5 + V(0, 0, -1.2)], 0.55, 0.4, 12, 7)
    return p


def CF_Raggi():
    """La corona di lame di luce che gira al contrario."""
    p = Pezzo()
    for i in range(36):
        a = i * PI / 18; d = V(C_(a), S_(a), 0); L = (26, 11, 17)[i % 3]; FE.lama(p, d * 59, d * (59 + L), (2.7, 1.5, 2.1)[i % 3], (0, 0, 1), (ORO, MARMO, ORO)[i % 3], 0.9)
    ring_tube(p, ORO, cerchio(59, 0, 128), 0.9, 8); return p


def CF_Cuore():
    """Il cuore: un sole bianco dentro una gabbia d'oro."""
    p = Pezzo(); ball(p, LUCE_F, V(0, 0, 0), (17, 17, 17), seg=48, ring=28)
    for k in range(6): a = k * PI / 6; ring_tube(p, ORO, [V(C_(a) * C_(t) * 21, S_(a) * C_(t) * 21, S_(t) * 21) for t in np.linspace(0, 2 * PI, 72, endpoint=False)], 0.7, 8)
    ring_tube(p, ORO, cerchio(21, 0, 72), 1.2, 9)
    for i in range(8): a = i * PI / 4; d = V(C_(a), S_(a), 0); tube(p, ORO, [d * 21, d * 33 + V(0, 0, 2.5 * (1 if i % 2 else -1)), d * 44], 0.9, 0.6, 14, 8)
    return p


COSE = {f.__name__: f for f in (CF_Vasca, CF_Giogo, CF_Anello, CF_Raggi, CF_Cuore)}


def scene():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart, st = a[0], os.path.abspath(a[1]), a[2:]; os.makedirs(cart, exist_ok=True)
    if modo == "fbx":
        for s in st or list(COSE):
            clear(); b = to_object(finish(COSE[s](), 12, 3.0), "SM_" + s); t = sum(len(f.vertices) - 2 for f in b.data.polygons)
            if t > 40000: b.modifiers.new("D", 'DECIMATE').ratio = 40000 / t
            export_fbx([b], cart); print("COSA", s, t, flush=True)
        return
    for nome, pz, c, w, pt in (("Colata", ("CF_Vasca", "CF_Giogo"), (0, 0, 18), 250, 14), ("Sole", ("CF_Anello", "CF_Raggi", "CF_Cuore"), (0, 0, 0), 230, 32)):
        if st and nome not in st: continue
        clear(); t = Pezzo(); [t.join(COSE[k]()) for k in pz]; to_object(finish(t, 8, 3.0), nome).data.materials.append(preview_material())
        photo(os.path.join(cart, "Fine_%s.png" % nome), c, w, yaw=38, pitch=pt, size=(800, 600), lens=50, sky=(0.20, 0.21, 0.24), samples=20); print("FOTO", nome, flush=True)


if __name__ == "__main__": scene()

# EYE IN THE SKY - (Claude di Manu) I COMPAGNI che seguono il giocatore (Terra/EyeSpiderBot): il Serafino dei Fedeli e il Veggente dei
# Rossi (il Ragno dei Fnord c'era gia': ragni_blender.py). Prima erano forme semplici fatte a dadini.
#   SRF_O_Corpo  la sfera di marmo intagliata, l'aureola, la lanterna   SRF_O_Anello  un anello con gli occhi (raggio 56, asse Z)
#   SRF_O_Ala    tre penne vere (destra, +Y, origine all'attacco)
#   SRF_R_Corpo  il bulbo con le palpebre di carne e lo zaino           SRF_R_Ala  l'ala di pipistrello (destra)   SRF_R_Tentacolo
# L'occhio che parla lo mette il gioco (la sua luce cambia con la voce).
# Uso: blender -b --factory-startup --python Tools/compagni_blender.py -- <cartella fbx> [foto.png]
import sys, os, math, bpy
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import velivoli_blender as VB      # abbassa le luci: accese al massimo diventano bianche
from modelli_lib import *

M, SY = IB.M, (-1, 1)
CARNE = Mat((0.2, 0.022, 0.02), 0.42, 0.0, edge=(0.42, 0.08, 0.06), var=0.4, groove=0.6)
SCURA = Mat((0.075, 0.012, 0.014), 0.5, 0.0, edge=(0.25, 0.04, 0.035), var=0.4, groove=0.6)
MEMBRANA = Mat((0.13, 0.014, 0.014), 0.55, 0.0, edge=(0.34, 0.05, 0.04), var=0.5)
OSSO = Mat((0.42, 0.36, 0.27), 0.6, 0.0, edge=(0.6, 0.53, 0.42), var=0.3, groove=0.5)
CUOIO = Mat((0.12, 0.055, 0.025), 0.75, 0.0, edge=(0.26, 0.14, 0.07), var=0.35)
PENNA = Mat((0.72, 0.69, 0.62), 0.6, 0.0, edge=(0.85, 0.82, 0.76), var=0.12, groove=0.4)


def O_Corpo():
    p = Pezzo()
    ball(p, M["marmo"], (0, 0, 0), 33.5, seg=48, ring=30)
    # i gusci di marmo staccati, coi bordi d'oro: sotto si vede il nucleo
    for az in range(4):
        for el in SY: shell(p, M["marmo"], (0, 0, 0), 35, (45 + az * 90 - 33, 45 + az * 90 + 33), (16, 70) if el > 0 else (-70, -16), thick=1.8, trim=M["oro"], trim_r=0.7, nu=16, nv=10)
    band_ring(p, M["oro"], (0, 0, 0), 34, 9, 3.2, seg=96)
    for k in range(24):
        a = 2 * PI * k / 24
        ball(p, M["luce"] if k % 6 == 3 else M["oro"], (math.cos(a) * 37.6, math.sin(a) * 37.6, 0), 1.2, seg=10, ring=6)
    # la cornice dell'occhio
    band_ring(p, M["oro"], (31, 0, 4), 12.5, 6, 3, R=rot(90, 0, 0), seg=48); band_ring(p, M["marmo"], (33, 0, 4), 10.8, 3, 2, R=rot(90, 0, 0), seg=48)
    for k in range(8):
        a = 2 * PI * (k + 0.5) / 8; d = V(0, math.cos(a), math.sin(a))
        tube(p, M["oro"], [V(31, 0, 4) + d * 14, V(27, 0, 4) + d * 21], 1.3, 0.3, 8, 6)
    # l'aureola coi raggi, retta da due gambi sottili
    band_ring(p, M["oro"], (0, 0, 62), 33, 2.4, 2.6, seg=96); band_ring(p, M["luce"], (0, 0, 62), 36.2, 0.9, 0.9, seg=96)
    for k in range(24):
        a = 2 * PI * k / 24; d = V(math.cos(a), math.sin(a), 0)
        tube(p, M["oro"], [V(0, 0, 62) + d * 36.5, V(0, 0, 62) + d * (45 if k % 2 else 40.5)], 0.9, 0.15, 6, 4)
    for s in SY: tube(p, M["oro"], [V(-22, s * 16, 24), V(-30, s * 22, 42), V(-24, s * 24, 61)], 1.1, 0.8, 8, 14)
    # la lanterna (lo zaino): gabbia d'oro, cristallo acceso
    for k in range(5): band_ring(p, M["oro"], (0, 0, -37 - k * 2.6), 1.1, 0.8, 0.7, R=rot(90 * (k % 2), 0, 90 * (k % 2)), seg=14)
    cyl(p, M["oro"], (0, 0, -50), (0, 0, -52.5), 5, 11, 20); cyl(p, M["oro"], (0, 0, -73), (0, 0, -76), 11, 4, 20)
    ball(p, M["luce"], (0, 0, -63), V(6.5, 6.5, 9), seg=18, ring=12)
    for k in range(6):
        a = 2 * PI * k / 6; d = V(math.cos(a), math.sin(a), 0)
        tube(p, M["oro"], [V(0, 0, -52) + d * 9.5, V(0, 0, -63) + d * 11.5, V(0, 0, -73.5) + d * 9.5], 0.8, 0.8, 8, 10)
    return p


def O_Anello():
    p = Pezzo()
    def occhio(q, c, n, u):
        ball(q, M["oro"], c, 4.3, seg=16, ring=10); IB.eye(q, c + n * 1.2, 3.6, look=n)
    band_ring(p, M["oro"], (0, 0, 0), 56, 7, 2.6, seg=112, eyes=10, eye_fn=occhio)
    band_ring(p, M["marmo"], (0, 0, 0), 54.4, 4.2, 1.6, seg=112)
    for k in range(40):
        a = 2 * PI * k / 40
        if k % 4: box(p, M["luce"] if k % 4 == 2 else M["oro"], (math.cos(a) * 58.6, math.sin(a) * 58.6, 0), (0.8, 2.6, 1.6), R=rot(0, math.degrees(a), 0), bev=0.3)
    return p


def penna(p, base, d, up, L, W):
    """Una penna: il calamo, la lama a barbe un po' arcuata, la punta tonda."""
    side = np.cross(up, d); side /= np.linalg.norm(side)
    P = [base + d * L * t - up * (L * 0.10 * t * t) for t in np.linspace(0, 1, 12)]
    w = [W * (0.35 + 0.65 * math.sin(PI * min(1, 0.12 + t * 0.62))) * (1 if t < 0.8 else max(0.12, 1 - ((t - 0.8) / 0.2) ** 2)) for t in np.linspace(0, 1, 12)]
    loft(p, PENNA, P, [(a, 0.55) for a in w], ref=side, seg=12, exp=1.4, disp=None)
    tube(p, M["oro"], [q + up * 0.7 for q in P], 0.75, 0.2, 8, 14)
    for k in range(9):
        t = 0.16 + k * 0.085; q = base + d * L * t - up * (L * 0.10 * t * t) + up * 0.55
        for s in SY: tube(p, M["marmo"], [q, q + side * s * W * 0.72 + d * L * 0.07], 0.35, 0.12, 5, 4)


def O_Ala():
    p = Pezzo()
    ball(p, M["oro"], (0, 0, 0), 5.2, seg=18, ring=12)
    for i in range(3):
        a = math.radians(120 + i * 12); pit = math.radians(10 - i * 22)
        d = unit(V(math.cos(a) * math.cos(pit), math.sin(a) * math.cos(pit), math.sin(pit))); up = unit(np.cross(d, V(math.sin(a), -math.cos(a), 0)))
        up = up if up[2] > 0 else -up
        penna(p, d * 3, d, up, 86 - i * 8, 8.5)
        for j in range(3): penna(p, d * (4 + j * 2) + up * 1.4, unit(d + V(0.05 * (j - 1), 0.1 * (j - 1), 0.12)), up, 34 - j * 5, 6)
    return p


def R_Corpo():
    p = Pezzo()
    ball(p, CARNE, (-6, 0, 0), V(43, 42, 42), seg=44, ring=28)
    ball(p, M["bianco"], (8, 0, 0), V(37, 39, 39), seg=44, ring=28)
    ball(p, M["iride"], (36, 0, 0), V(10.5, 21, 21), seg=36, ring=18)
    for k in range(26):
        a = 2 * PI * k / 26; d = V(0, math.cos(a), math.sin(a))
        tube(p, M["rosso2"], [V(45.6, 0, 0) + d * 10, V(43, 0, 0) + d * 17, V(38.4, 0, 0) + d * 21], 0.9, 0.4, 5, 7)
        if k % 2: tube(p, M["vena"], [V(39, 0, 0) + d * 20.5, V(33, 0, 0) + rot(0, 0, 9) @ d * 28, V(24, 0, 0) + rot(0, 0, -6) @ d * 35.4], 0.55, 0.2, 5, 10)
    band_ring(p, SCURA, (35.5, 0, 0), 20.6, 2.4, 1.6, R=rot(90, 0, 0), seg=48)
    # le palpebre a pieghe, le ciglia d'osso
    for s in SY:
        for k in range(5):
            r0 = 43.5 - k * 0.9
            pts = [V(8, 0, 0) + rot(0, y, 0) @ V(math.cos(math.radians(38 + k * 9)) * r0, 0, 0) + V(0, 0, s * math.sin(math.radians(38 + k * 9)) * r0) for y in range(-84, 85, 14)]
            tube(p, CARNE if k % 2 else SCURA, pts, 4.8, 4.8, 10, 26)
        for y in range(-54, 55, 18):
            b = V(8, 0, 0) + rot(0, y, 0) @ V(math.cos(math.radians(34)) * 45, 0, 0) + V(0, 0, s * math.sin(math.radians(34)) * 45)
            d = unit(b - V(8, 0, 0)); tube(p, OSSO, [b - d * 2, b + d * 6, b + d * 12 + V(0, 0, s * 4)], 1.4, 0.15, 7, 8)
    for k in range(7):   # i muscoli che lo stringono dietro
        a = 2 * PI * k / 7; d = V(0, math.cos(a), math.sin(a))
        muscle(p, CARNE, V(4, 0, 0) + d * 39, V(-46, 0, 0) + d * 14, 7, 5, ref=(1, 0, 0), fib=6)
        tube(p, M["vena"], [V(0, 0, 0) + rot(0, 0, 25) @ d * 41, V(-24, 0, 0) + rot(0, 0, 32) @ d * 40, V(-46, 0, 0) + rot(0, 0, 22) @ d * 22], 1.0, 0.7, 7, 14)
    # lo zaino di cuoio con le cinghie
    cuscino(p, CUOIO, (-52, 0, 8), (24, 38, 32)); cuscino(p, CUOIO, (-54, 0, 24), (24, 36, 8))
    for y in (-10, 10): box(p, SCURA, (-54, y, 9), (24.6, 4, 34), bev=0.3); box(p, M["ferro"], (-66.6, y, 6), (1.6, 6, 5), bev=0.3)
    return p


def R_Ala():
    p = Pezzo()
    ball(p, OSSO, (0, 0, 0), 6, seg=18, ring=12)
    G, W = V(-4, 42, 20), V(-8, 84, 14)
    muscle(p, CARNE, V(0, 2, 0), G, 6, 3.4, ref=(1, 0, 0), fib=6); tube(p, OSSO, [G, (G + W) / 2 + V(0, 0, 3), W], 3.2, 2.4, 10, 12)
    ball(p, OSSO, G, 4.6, seg=14, ring=10); ball(p, OSSO, W, 3.6, seg=14, ring=10)
    tube(p, OSSO, [W, W + V(6, 3, 10), W + V(14, 2, 14)], 2.2, 0.2, 8, 8)
    tips = [V(-16, 128, -26), V(-30, 100, -58), V(-42, 66, -70), V(-40, 30, -56), V(-26, 4, -26)]
    dita = []
    for i, t in enumerate(tips[:4]):
        m = (W + t) / 2 + V(0, 6 - i * 3, 10 - i * 2); dita.append(spline([W, m, t], 14)); tube(p, OSSO, [W, m, t], 2.1, 0.5, 8, 14)
        tube(p, SCURA, [t, t + unit(t - m) * 7], 0.9, 0.1, 6, 4)
    dita.append(spline([G, V(-14, 24, 0), tips[4]], 14))
    for i in range(4):   # la membrana, tesa e scavata fra un dito e l'altro
        a, b = dita[i], dita[i + 1]
        def fn(u, v, a=a, b=b):
            k = u * 13; j = min(12, int(k)); f = k - j; A = a[j] * (1 - f) + a[j + 1] * f; B = b[j] * (1 - f) + b[j + 1] * f
            c = A * (1 - v) + B * v; m = math.sin(PI * v) * u
            return c + (W - c) * 0.16 * m + V(-5, 0, 0) * m
        grid_plate(p, MEMBRANA, lambda u, v: (fn(u, v), V(1, 0, 0)), 14, 9, 0.7)
        for v in (0.33, 0.66): tube(p, M["vena"], [fn(u, v) + V(0.8, 0, 0) for u in (0.1, 0.35, 0.6, 0.85)], 0.7, 0.25, 6, 12)
    return p


def R_Tentacolo():
    p = Pezzo(); P = [V(0, 0, 2), V(1, 0, -20), V(-3, 0, -42), V(-2, 0, -62), V(-7, 0, -80)]
    tube(p, CARNE, P, 4.4, 1.0, 14, 40, ridges=16, depth=0.18)
    for k in range(9):
        c = spline(P, 11)[k + 1]; ball(p, OSSO, c + V(3.7 - k * 0.3, 0, 0), V(0.9, 1.5 - k * 0.1, 1.5 - k * 0.1), seg=10, ring=6)
    ball(p, M["rlux"], (-7.4, 0, -81), 2.2, seg=14, ring=8)
    return p


CAT = {"SRF_O_Corpo": (O_Corpo, 24000), "SRF_O_Anello": (O_Anello, 12000), "SRF_O_Ala": (O_Ala, 9000), "SRF_R_Corpo": (R_Corpo, 26000), "SRF_R_Ala": (R_Ala, 9000), "SRF_R_Tentacolo": (R_Tentacolo, 3500)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = {}
    for n, (fn, tri) in CAT.items():
        p = fn(); finish(p, 12, ao_dist=22.0); o = IB.to_obj(p, "SM_" + n); print("COMPAGNO", n, IB.decima(o, tri), flush=True); o.data.materials.append(IB.mat_foto()); O[n] = o
    IB.esporta(list(O.values()), os.path.abspath(a[0]))
    if len(a) > 1:
        def cp(n, at, R=(0, 0, 0), s=1.0, mir=1):
            o = O[n].copy(); bpy.context.collection.objects.link(o); o.location = [at[0] / 100, -at[1] / 100, at[2] / 100]; o.rotation_euler = [math.radians(x) for x in R]; o.scale = (s, s * mir, s); o.hide_render = False
        for o in O.values(): o.hide_render = True
        cp("SRF_O_Corpo", (0, 110, 125))
        for r, R in enumerate(((0, 0, 0), (0, 90, 30), (90, 0, 50))): cp("SRF_O_Anello", (0, 110, 125), R, (56 + r * 9) / 56)
        cp("SRF_R_Corpo", (0, -130, 125))
        for s in SY:
            cp("SRF_O_Ala", (-20, 110 + s * 30, 135), mir=s); cp("SRF_R_Ala", (-14, -130 + s * 34, 143), mir=s)
        for t in range(4): cp("SRF_R_Tentacolo", (-16, -130 + (t - 1.5) * 16, 91))
        IB.photo(os.path.abspath(a[1]), (0, 0, 118), 560, yaw=20.0, pitch=8, size=(1500, 820), lens=36, sky=(0.35, 0.36, 0.4), samples=12)


if __name__ == "__main__": main()

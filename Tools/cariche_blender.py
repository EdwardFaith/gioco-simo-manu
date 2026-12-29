# EYE IN THE SKY - (Claude delle costruzioni) LE CARICHE DEL SABOTAGGIO (Terra/EyeSabotage.cpp), una per fazione: si piantano sul generatore di uno scudo e si difendono venti secondi.
#   R  la bomba a orologio: due bombole rivettate, morse di ferro, il rame attorcigliato, il quadrante con la pupilla rossa. Si muove: la corona dentata con la lancetta
#   O  il reliquiario: chiodi d'oro, petali di marmo, penne; dentro il vetro un pezzo di anima. Si muovono: due cerchi con gli occhi
#   V  la zecca: sei zampe a uncino piantate nella parete, la testa che morde. Si muove: la pancia gonfia d'acido
# Origine sulla parete, Z verso chi la pianta, larghe mezzo metro; le grinfie entrano 12 cm nella parete.
#   blender -b --factory-startup --python Tools/cariche_blender.py -- <foto|fbx> <R|O|V> <cartella>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from generatori_blender import *
from vesti_lib import *


def R_Fissa():
    p = Pezzo()
    tornio(p, GHISA, [(.1, -3), (21, -3), (22, -1.5), (22, 3), (20.5, 4.5), (15, 5), (14.5, 6.5), (.1, 6.5)], (0, 0, 0), 64, None, .5)
    for a in giro(12, .5): ball(p, FERRO, P2(a, 18.4, 4.6), (1.1, 1.1, .8), seg=10, ring=5)
    for a in giro(3, .25):   # le morse: braccio, molla, unghia che entra nel ferro
        d = P2(a, 1, 0); t = P2(a + PI / 2, 1, 0); q = spline([d * 15 + V(0, 0, 4), d * 24 + V(0, 0, 9), d * 31 + V(0, 0, 3), d * 29 + V(0, 0, -12)], 26)
        loft(p, RUGG, q, np.stack([np.interp(np.linspace(0, 1, 26), [0, .5, .85, 1], [3.6, 3.2, 2.2, .3]), np.interp(np.linspace(0, 1, 26), [0, .5, .85, 1], [2.2, 2.0, 1.5, .2])], 1), tuple(t), 12)
        for k in (.18, .62): c = q[int(k * 25)]; tornio(p, OTT, [(.1, -3.6), (1.7, -3.6), (1.7, 3.6), (.1, 3.6)], c, 14, verso(t), .3)
        ring = [d * (17 + 5.5 * s) + V(0, 0, 9.4 + 1.2 * math.sin(s * PI)) + t * 1.5 * math.cos(s * 40) + V(0, 0, 1.5 * math.sin(s * 40)) for s in np.linspace(0, 1, 90)]; loft(p, FERRO, ring, [.34] * 90, (0, 0, 1), 6)
    for s in SY:   # le due bombole, con le fasce, i tappi e la valvola
        R = Ry(90) @ E3; c = V(-15, s * 9.8, 13.5)
        tornio(p, RUGG if s > 0 else GHISA, [(.1, -1.5), (3, -1.2), (5.6, .6), (6.9, 3), (7, 5), (7, 25), (6.9, 27), (5.6, 29.4), (3, 31.2), (.1, 31.5)], c, 40, R, .5)
        for x in (5.4, 15, 24.6): tornio(p, FERRO, [(6.6, x - 1.3), (7.7, x - 1.3), (7.7, x + 1.3), (6.6, x + 1.3)], c, 40, R, .25); ball(p, OTT, c + V(x, s * 4.2, 6.2), (.9, .9, .9), seg=10, ring=5)
        tornio(p, OTT, [(.1, 31), (2.2, 31), (2.2, 33.5), (1.4, 34.2), (1.4, 36.4), (.1, 36.4)], c, 18, R, .25); ring_tube(p, ROV if s > 0 else RAME, [V(*c) + V(35.4, math.cos(a) * 3.2, math.sin(a) * 3.2) for a in giro(28)], .62, 8)
        for a in giro(3): loft(p, FERRO, [V(*c) + V(35.4, 0, 0), V(*c) + V(35.4, math.cos(a) * 3.2, math.sin(a) * 3.2)], [.45, .35], (1, 0, 0), 6)
    # il rame attorno e i fili che entrano nel quadrante
    for k in range(5): x = -7 + k * 3.4; loft(p, RAME, [V(x + .4 * math.sin(a * 3), math.sin(a) * 18.4, 12.5 + math.cos(a) * 8.6) for a in np.linspace(-2.15, 2.15, 44)], [.8] * 44, (1, 0, 0), 8)
    for k, m in enumerate((NERO, ROV, NERO, RAME)): a = .5 + k * 1.45; loft(p, m, spline([P2(a, 17, 5), P2(a + .2, 20, 13), P2(a + .5, 13, 23), P2(a + .7, 8.5, 21.5)], 26), [.62] * 26, (0, 0, 1), 8)
    tornio(p, FERRO, [(.1, 17), (10.5, 17), (11.8, 18.5), (12.2, 23), (13.4, 23.6), (13.4, 25.4), (12.2, 26.2), (11.2, 26.2), (11.0, 24.2), (.1, 24.2)], (0, 0, 0), 56, None, .4); tornio(p, QUADR, [(.1, 24), (11, 24), (11, 24.6), (.1, 24.6)], (0, 0, 0), 48, None, .1)
    for k in range(20): a = 2 * PI * k / 20; loft(p, NERO, [P2(a, 8.4 if k % 5 else 7.2, 24.7), P2(a, 10.4, 24.7)], [.34 if k % 5 else .6] * 2, (0, 0, 1), 5)
    ball(p, ROV, (0, 0, 24.4), (4.6, 4.6, 2.2), seg=32, ring=12); ball(p, NERO, (0, 0, 25.2), (.9, 3.4, 1.9), seg=14, ring=10); ring_tube(p, OTT, [P2(a, 5.0, 24.8) for a in giro(40)], .55, 8)
    for a in giro(4, .5): ball(p, FERRO, P2(a, 12.4, 26), (.8, .8, .6), seg=8, ring=4)
    scolpisci(p, {id(GHISA): 'ferro', id(RUGG): 'ferro'}, 1.4, 26000, .10); return p


def R_Viva():
    """La corona dentata attorno al quadrante e la lancetta: girano fino allo scoppio."""
    p = Pezzo(); O = []; n = 26
    for k in range(n):
        for f, r in ((0, 14.6), (.28, 14.6), (.38, 16.6), (.62, 16.6), (.72, 14.6)): O.append(P2(2 * PI * (k + f) / n, r, 0))
    I = [unit(V(q[0], q[1], 0)) * 13.7 for q in O]; m = len(O)
    i0 = p.n; p.add([V(*q) + V(0, 0, z) for L, z in ((I, 22.2), (O, 22.2), (O, 24.8), (I, 24.8)) for q in L], [(a * m + k, b * m + k, b * m + (k + 1) % m, a * m + (k + 1) % m) for a, b in ((0, 1), (1, 2), (2, 3), (3, 0)) for k in range(m)], OTT)
    loft(p, FERRO, [V(0, -5.5, 27.2), V(0, 0, 27.4), V(0, 9.8, 26.6)], np.array([[1.3, .4], [1.0, .5], [.25, .2]]), (0, 0, 1), 8); tornio(p, OTT, [(.1, 26.2), (1.7, 26.2), (1.7, 28.2), (.9, 28.9), (.1, 28.9)], (0, 0, 0), 18, None, .2)
    return p


def O_Fissa():
    p = Pezzo(); tornio(p, MARMO, [(.1, -3), (20, -3), (21.5, -1), (21, 2), (18.5, 3.5), (18, 5.5), (15.5, 7), (.1, 7)], (0, 0, 0), 72, None, .5); ring_tube(p, ORO, [P2(a, 20.9, 1.2) for a in giro(72)], .75, 10); ring_tube(p, ORO, [P2(a, 17.6, 5.6) for a in giro(72)], .55, 10)
    for a in giro(5, .1):   # i chiodi d'oro che entrano nella parete
        c = P2(a, 24.2, 0); tornio(p, ORO, [(.1, -13), (.5, -11), (1.5, 0), (1.6, 3), (3.4, 3.8), (3.6, 5.4), (2.4, 7.4), (.1, 8.4)], c, 20, None, .3); loft(p, ORO, spline([c + V(0, 0, 3.2), P2(a, 21.5, 5.6), P2(a, 17, 5)], 10), [1.1] * 10, (0, 0, 1), 8)
    for j, (n, r, L, w, al) in enumerate(((10, 14.5, 19, 7.2, 34), (10, 12.5, 15, 6.0, 60))):   # i petali di penne che reggono il vetro
        for k in range(n):
            a = 2 * PI * (k + .5 * j) / n; d = P2(a, 1, 0); u = d * math.cos(math.radians(al)) + V(0, 0, math.sin(math.radians(al))); q = spline([P2(a, r - 4, 3.5), P2(a, r + .5, 5.8), P2(a, r, 5.5) + u * L * .5, P2(a, r, 5.5) + u * L * .82 + V(0, 0, L * .22), P2(a, r - 1.0 * j, 5.5) + u * L * .9 + V(0, 0, L * .42)], 18); lar = np.sin(np.linspace(.12, 1, 18) * PI) ** .7 * w * .5 + .1
            loft(p, MARMO if j else ORO, q, np.stack([lar, np.full(18, .55)], 1), tuple(P2(a + PI / 2, 1, 0)), 12); loft(p, ORO, q + d * .5 + V(0, 0, .1), np.linspace(.5, .12, 18), (0, 0, 1), 6)
    tornio(p, ORO, [(.1, 7), (9.5, 7), (10.5, 8.2), (8.2, 9.6), (7.6, 11), (.1, 11)], (0, 0, 0), 48, None, .3)
    ball(p, ANIMA, (0, 0, 21), (5.4, 5.4, 6.2), seg=32, ring=20)
    for k in range(7): a = 2 * PI * k / 7; loft(p, ANIMA2 if k % 2 else ANIMA3, spline([P2(a, 3.0, 12.5), P2(a + .9, 7.2, 17), P2(a + 1.9, 7.0, 24), P2(a + 2.8, 2.6, 30), P2(a + 3.2, .6, 34)], 30), np.sin(np.linspace(.06, 1, 30) * PI) ** .8 * 1.0 + .06, (0, 0, 1), 8)
    for a in giro(5, .6): loft(p, ORO, [P2(a, 9.4, 9), P2(a, 10.6, 12), P2(a, 10.9, 16)], [.8, .6, .12], (0, 0, 1), 8)
    scolpisci(p, {id(MARMO): 'marmo'}, 1.4, 24000, .06); return p


def O_Viva():
    """I due cerchi con gli occhi che girano attorno all'anima (origine al centro dell'anima)."""
    p = Pezzo()
    for r, R, n in ((12.6, Rx(62), 4), (15.4, Ry(58) @ Rx(20), 6)):
        ring_tube(p, ORO, [R @ P2(a, r, 0) for a in giro(72)], .72, 10); ring_tube(p, ORO, [R @ P2(a, r, 1.1) for a in giro(72)], .28, 6)
        for a in giro(n): c = R @ P2(a, r + .6, 0); d = unit(c); ball(p, AVOR if 'AVOR' in globals() else MARMO, c, (1.9, 1.9, 1.9), seg=16, ring=10); ball(p, ANIMA2, c + d * 1.25, (1.0, 1.0, 1.0), seg=12, ring=8); ball(p, NERO, c + d * 1.95, (.48, .48, .48), seg=10, ring=6)
        for a in giro(n, .5): c = R @ P2(a, r, 0); loft(p, ORO, [c, c + unit(c) * 3.2], [.6, .08], tuple(R[:, 2]), 6)
    return p


PANCIA = V(-4.0, 0, 15.0)


def V_Fissa():
    p = Pezzo()
    q = spline([V(-9, 0, 9), V(3, 0, 9.5), V(13, 0, 9), V(20, 0, 5), V(23.5, 0, .5)], 24); loft(p, CHITV, q, np.stack([np.interp(np.linspace(0, 1, 24), [0, .3, .55, .62, .85, 1], [9, 11.5, 8, 6.4, 4.8, 2]), np.interp(np.linspace(0, 1, 24), [0, .3, .55, .62, .85, 1], [4, 5.6, 4.6, 4.2, 3.6, 1.5])], 1), (0, 1, 0), 26, exp=2.2, disp=lambda t, th: 1 + .06 * np.sin(t * 44))
    for s in SY:
        for i, (a, L) in enumerate(((38, 1.0), (88, 1.08), (136, 1.05))):   # le zampe: tre pezzi, spine, l'uncino dentro la parete
            A = math.radians(a) * s; d = P2(A, 1, 0); b = V(6 - i * 5.5, s * 7, 8); q = spline([b, b + d * 9 * L + V(0, 0, 9), b + d * 19 * L + V(0, 0, 5), b + d * 21 * L + V(0, 0, -5), b + d * 19.5 * L + V(0, 0, -20)], 40); loft(p, CHITV, q, np.interp(np.linspace(0, 1, 40), [0, .08, .3, .36, .42, .66, .72, .78, 1], [2.6, 2.9, 2.1, 1.5, 2.3, 1.6, 1.1, 1.7, .1]), tuple(P2(A + PI / 2, 1, 0)), 14, disp=lambda t, th: 1 + .05 * np.sin(t * 70))
            for k in range(6): j = 6 + k * 4; e = unit(q[j + 1] - q[j - 1]); o = unit(np.cross(P2(A + PI / 2, 1, 0), e)); o = o if o[2] > 0 or k > 3 else -o; loft(p, OSSO, [q[j] + o * 1.0, q[j] + o * 3.0 + e * .8, q[j] + o * 4.4 + e * 2.2], [.65, .4, .06], tuple(e), 7)
            ring_tube(p, CARNE, [q[13] + 2.0 * (math.cos(t) * P2(A + PI / 2, 1, 0) + math.sin(t) * unit(np.cross(P2(A + PI / 2, 1, 0), q[14] - q[12]))) for t in giro(18)], .55, 7)
        loft(p, OSSO, spline([V(19, s * 3.2, 5.5), V(25, s * 6.2, 4), V(28, s * 3.6, -1), V(26, s * .8, -9)], 20), np.linspace(1.7, .1, 20), (0, 0, 1), 10)   # le mandibole piantate nella parete
        for k, (x, y, z, r) in enumerate(((17.0, 4.3, 10.3, 2.1), (20.4, 3.0, 8.0, 1.5), (13.4, 5.6, 11.6, 1.3))): ball(p, ACI, (x, s * y, z), (r, r, r), seg=14, ring=9); ball(p, NERO, (x + .5 * r, s * (y + .35 * r), z + .62 * r), (.35 * r, .35 * r, .5 * r), seg=8, ring=5)
    for k in range(5): a = 2 * PI * k / 5 + .4; loft(p, CARNE, spline([V(-8, 0, 7) + P2(a, 8, 0), V(-8, 0, 2) + P2(a, 15, 0), V(-8, 0, -4) + P2(a, 18, 0)], 14), np.linspace(2.2, .5, 14), (0, 0, 1), 10)   # le radici di carne
    for k in range(3): x = 1.5 + k * 3.6; loft(p, CHIT2, spline([V(x, -10.5 + k, 8.5), V(x + .6, -6, 14.2 - k * .8), V(x + 1, 0, 15.6 - k), V(x + .6, 6, 14.2 - k * .8), V(x, 10.5 - k, 8.5)], 22), np.stack([np.full(22, 2.5), np.full(22, .7)], 1), (1, 0, 0), 10)
    scolpisci(p, {id(CHITV): 'chitina', id(CARNE): 'carne'}, 1.4, 30000, .10); return p


def V_Viva():
    """La pancia gonfia d'acido che pulsa sempre piu' in fretta (origine al suo attacco)."""
    p = Pezzo(); q = spline([V(4, 0, -3), V(-3, 0, 2), V(-13, 0, 6), V(-22, 0, 5), V(-27, 0, 2)], 34); r = np.interp(np.linspace(0, 1, 34), [0, .12, .35, .62, .86, 1], [4, 8, 14.5, 15.5, 9.5, .6]); loft(p, ACI, q, np.stack([r, r * .86], 1), (0, 1, 0), 40, disp=lambda t, th: 1 + .035 * np.sin(t * 34) + .02 * np.sin(th * 5 + t * 9))
    for k in range(9):   # le vene
        a = 2 * PI * k / 9 + .2; P = []
        for i in range(3, 33): b = a + .22 * math.sin(i * .55 + k); w = V(0, 1, 0) * math.cos(b) * r[i] + V(0, 0, 1) * math.sin(b) * r[i] * .86; P.append(q[i] + w * 1.05)
        loft(p, CARNE if k % 3 else PALLIDA, P, np.interp(np.linspace(0, 1, 30), [0, .5, 1], [1.25, .85, .2]), (1, 0, 0), 7)
    for k in range(3): i = 13 + k * 6; loft(p, CHITV, spline([q[i] + V(0, math.cos(b) * r[i] * 1.07, math.sin(b) * r[i] * .94) for b in np.linspace(.35, PI - .35, 9)], 26), np.stack([np.full(26, 2.7 - k * .3), np.sin(np.linspace(.1, PI - .1, 26)) * .9 + .1], 1), (1, 0, 0), 10)
    for k in range(7): b = .5 + k * .36; i = 10 + (k * 5) % 16; c = q[i] + V(0, math.cos(b) * r[i], math.sin(b) * r[i] * .86); ball(p, ACID, c, (1.6, 1.6, 1.6), seg=12, ring=8)
    scolpisci(p, {id(CHITV): 'chitina', id(CARNE): 'carne'}, 1.6, 20000, .08); return p


CARICHE = {"R": (R_Fissa, R_Viva, V(0, 0, 0)), "O": (O_Fissa, O_Viva, V(0, 0, 21)), "V": (V_Fissa, V_Viva, PANCIA)}
if __name__ == "__main__":
    modo, chi, out = sys.argv[sys.argv.index("--") + 1:][:3]; os.makedirs(out, exist_ok=True); clear(); fissa, viva, c = CARICHE[chi]; a, b = fissa(), viva()
    for n, q in (("", a), ("_Viva", b)): print("PEZZO", chi, n, "triangoli", sum(len(f) - 2 for f in q.f), flush=True)
    if modo == "fbx": export_fbx([leggero(to_object(finish(q, ao_rays=20, ao_dist=12), "SM_CAR_%s%s" % (chi, n)), 60000) for n, q in (("", a), ("_Viva", b))], out); sys.exit()
    foto_di([(a, E3, V(0, 0, 0), 1.0), (b, E3, c, 1.0)], os.path.join(out, "CAR_%s.png" % chi), (0, 0, 12), 92, yaw=38, pitch=38, size=(1100, 900), ao=8)

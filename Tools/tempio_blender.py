# EYE IN THE SKY - (Claude delle costruzioni) I MODELLI DEL TEMPIO DELL'AUREOLA DEI FEDELI (Terra/EyeFactionTemple.cpp).
#   Misure in cm. Fatti per la caserma di quartiere; nel gioco ogni anello si scala da solo.
#   SM_CS_O_Anello_1/2/3    i tre anelli, stesso centro (raggi 880, 795, 745); il primo porta dieci occhi che guardano fuori
#   SM_CS_O_Statua_Corpo / _Testa / _Occhi / _Braccio / _Ala    la statua che si sveglia, a pezzi: ognuno ha l'origine nel suo snodo
#   SM_CS_O_Statua_Crepe1/2/3    le crepe d'oro (alto, mezzo, basso): si accendono scendendo
#   SM_CS_O_Anima           l'anima di luce: una goccia con la coda, scende dalla cupola
# Uso: blender -b --factory-startup --python Tools/tempio_blender.py -- foto|fbx <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
from scolpito import scolpisci, rum, cresta

SY = (-1, 1)
MARMO = Mat((0.40, 0.395, 0.385), 0.40, 0.0, edge=(0.52, 0.51, 0.49), var=0.16)
MARMOS = Mat((0.20, 0.20, 0.205), 0.45, 0.0, edge=(0.34, 0.34, 0.34), var=0.2)
ORO = Mat((0.50, 0.33, 0.12), 0.36, 0.72, edge=(0.74, 0.54, 0.25), var=0.2)
OROS = Mat((0.27, 0.17, 0.065), 0.5, 0.7, edge=(0.42, 0.28, 0.11), var=0.3)
LUCE = Mat((1.0, 0.78, 0.46), 0.4, glow=0.75, var=0.0)
ANIMA = Mat((1.0, 0.90, 0.72), 0.4, glow=0.95, var=0.0)


TIPI = {id(MARMO): 'marmo', id(MARMOS): 'marmo'}


def tornio(p, mat, prof, seg=56, disp=None, sy=1.0):
    n = len(prof); vs = []
    for i in range(seg):
        a = 2 * PI * i / seg
        for r, z in prof:
            k = r + (disp(a, z) if disp and r > 1 else 0.0); vs.append(V(k * math.cos(a), k * sy * math.sin(a), z))
    F = [(i * n + k, i * n + (k + 1) % n, ((i + 1) % seg) * n + (k + 1) % n, ((i + 1) % seg) * n + k) for i in range(seg) for k in range(n)]
    return p.add(vs, F, mat)


def anello(R, w, h, piastre, occhi=0):
    """Un cerchio a sezione larga: due cordoni, la fascia incisa in mezzo, la luce solo dalla parte di dentro."""
    p = Pezzo(); q = 144
    tornio(p, ORO, [(R - w * .55, -h * .5), (R + w * .5, -h * .5), (R + w, 0), (R + w * .5, h * .5), (R - w * .55, h * .5)], seg=q)
    for s in SY: tornio(p, OROS, [(R - w * .7, s * h * .5 - h * .14), (R + w * .7, s * h * .5 - h * .14), (R + w * .85, s * h * .5), (R + w * .7, s * h * .5 + h * .14), (R - w * .7, s * h * .5 + h * .14)], seg=q)
    tornio(p, LUCE, [(R - w * .72, -h * .2), (R - w * .5, -h * .2), (R - w * .5, h * .2), (R - w * .72, h * .2)], seg=q)
    for i in range(piastre):                               # le piastre di marmo incastonate
        a = 2 * PI * (i + .5) / piastre; d = V(math.cos(a), math.sin(a), 0)
        box(p, MARMOS if i % 2 else MARMO, tuple(d * (R + w * .72)), (w * .7, R * 2.2 / piastre, h * .46), R=rot(0, math.degrees(a), 0) if False else rotz(a), bev=0.2)
    for i in range(occhi):
        a = 2 * PI * i / occhi; d = V(math.cos(a), math.sin(a), 0); c = d * R; t = V(-d[1], d[0], 0); u = V(0, 0, 1)
        ball(p, MARMO, tuple(c), (56, 56, 56), seg=28, ring=20)
        for r0, k, m in ((37, 44, ORO), (27, 52.5, LUCE), (12, 57, OROS)): cyl(p, m, tuple(c + d * (k - 8)), tuple(c + d * k), r0, r0 * .93, seg=28)
        for s in SY:                                       # le palpebre d'oro
            pts = [c + d * (30 + 26 * math.cos(v)) + t * (60 * math.sin(v)) + u * s * (39 * math.cos(v) + 2) for v in np.linspace(-1.35, 1.35, 9)]
            tube(p, ORO, [tuple(x) for x in pts], 7, 4, seg=10, n=22)
        for k in range(5):                                 # le ciglia: piume corte di marmo, in alto
            v = (k - 2) * .42; b = c + d * (30 + 24 * math.cos(v)) + t * (52 * math.sin(v)) + u * 40
            loft(p, MARMO, [b, b + u * 16 + t * 10 * v + d * 5, b + u * 34 + t * 26 * v + d * 6], [(7, 3), (6, 2.4), (1, .6)], tuple(t), 10)
    return p


def rotz(a):
    c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]])


def pieghe(a, z):
    k = max(0.0, 1 - z / 118.0)
    g = lambda t: 2 * abs(math.sin(t)) ** .65 - 1.2; q = max(0.0, 1 - abs(z - 128) / 30)
    return k ** .8 * (3.0 * g(a * 5.5 + .022 * z + .5 * math.sin(a * 3)) + 1.5 * g(a * 11.5 + 1.3 + .03 * z)) + q * (.8 * math.sin(a * 7 + z * .22) + .5 * math.sin(a * 13 - z * .31)) + .4 * math.sin(a * 5 + z * .11)


VESTE = [(.5, 0), (35, 0), (34, 6), (29, 40), (24, 75), (19.5, 100), (17.5, 112), (20.5, 128), (23.5, 144), (21, 156), (12, 163), (7.5, 167), (.5, 167)]


def corpo():
    p = Pezzo(); prof = [VESTE[0], VESTE[1]] + [(float(np.interp(z, [v[1] for v in VESTE[1:-1]], [v[0] for v in VESTE[1:-1]])), float(z)) for z in np.linspace(4, 165, 104)] + [(.5, 167)]
    tornio(p, MARMO, prof, seg=230, disp=pieghe, sy=.80 * 1.18)
    # la cintura, la stola che gira sulla spalla, la spilla
    pts = [(math.cos(a) * 18.5, math.sin(a) * 17.8, 109 + 1.6 * math.sin(a * 2)) for a in np.linspace(0, 2 * PI, 25)]; tube(p, ORO, pts, 1.7, 1.7, seg=8, n=60)
    tube(p, ORO, [(18.3, 3, 109), (20.5, 5, 98), (22, 3, 84), (25.5, 6, 66)], 1.6, 1.0, seg=8, n=20)
    for k in range(3):
        o = k * 4.2; loft(p, MARMO, [V(17.5, 9 - o, 112 + o * .4), V(22, 2 - o, 128 + o * .3), V(21, -10 - o * .3, 146), V(8, -19, 160 - o * .4), V(-9, -17, 157 - o * .5), V(-19, -7 + o * .5, 142)], [(4.2, 2.0), (4.8, 2.4), (4.8, 2.6), (4.8, 2.4), (4.6, 2.2), (3.6, 1.6)], (0, 0, 1), 12)
    ball(p, ORO, (18.5, -14, 151), (4, 4, 4), seg=16, ring=10); ball(p, LUCE, (21.2, -15.3, 151.5), 1.9, seg=12, ring=8)
    band_ring(p, OROS, (0, 0, 4), 34.5, 5, 2.5, seg=72)
    for s in SY:
        ball(p, MARMO, (0, s * 21, 152), (9.5, 9, 9), seg=30, ring=20)
        for k in range(3): shell(p, ORO if k == 0 else MARMO, (0, s * 20, 150 + 1.2 * k), (12.5 - .8 * k, 13.5 - .8 * k, 12 - .8 * k), (0, 360), (18 + 16 * k, 46 + 16 * k), 1.0, OROS, .45, nu=40, nv=6)
        loft(p, MARMO, [V(12, s * 6, 143), V(15.5, s * 9, 137), V(14, s * 11, 131)], [(5.5, 6), (6.4, 6.6), (4, 4)], (1, 0, 0), 18)
    # il pettorale, il collare di foglie, il pendente con l'occhio, la fascia davanti ricamata
    for i in range(22): a = 2 * PI * i / 22; d = V(math.cos(a), .92 * math.sin(a), 0); loft(p, ORO, [d * 9.5 + V(0, 0, 162.5), d * 14 + V(0, 0, 160), d * 19.5 + V(0, 0, 154.5)], [(2.0, .8), (2.4, .9), (.4, .4)], tuple(V(-d[1], d[0], 0)), 10)
    ball(p, ORO, (22.5, 0, 139), (2.4, 4.6, 4.6), seg=24, ring=14); ball(p, MARMO, (24, 0, 139), (1.8, 3.8, 2.3), seg=20, ring=12); ball(p, LUCE, (25.2, 0, 139), (1.0, 1.3, 1.3), seg=14, ring=10)
    for s in SY: tube(p, ORO, [(22.5, s * 3.5, 141.5), (20, s * 10, 149), (12, s * 14, 157)], .55, .55, seg=7, n=26)
    ff = lambda u, w: (V(18.8 + 15.5 * w ** 1.2 + 1.2 * math.sin(u * PI * 3), (u - .5) * (12 + 6 * w), 107 - 88 * w), V(1, 0, .16))
    grid_plate(p, MARMO, ff, 22, 46, 1.2, trim=ORO, trim_r=.7)
    for k in range(6): w = .10 + .155 * k; c, _ = ff(.5, w); r = 2.0 + .35 * k; ball(p, ORO, c + V(.9, 0, 0), (.8, r, r * 1.2), seg=18, ring=10); ball(p, MARMO if k % 2 else LUCE, c + V(1.6, 0, 0), (.6, r * .45, r * .5), seg=12, ring=8); [tube(p, ORO, [c + V(.7, s * r, 0), c + V(1.0, s * (r + 1.9), 2.6), c + V(.8, s * (r + 3.0), .4), c + V(.8, s * (r + 1.8), -1.4)], .42, .25, seg=6, n=16) for s in SY]
    for k in range(3): t = k * 2.1 - 2.1; ball(p, ORO, (22.5 - abs(t) * .3, t * 1.4 - 1, 63 - abs(t)), (1.3, 1.1, 2.2), seg=10, ring=7)
    return scolpisci(p, TIPI, 3.0, 60000, 1.0, 2.2)


def testa():
    """Origine alla base del collo."""
    p = Pezzo(); cyl(p, MARMO, (0, 0, -5), (1, 0, 10), 6.6, 5.8, seg=20)
    def viso(d):
        x, y, z = d; ay = abs(y); g = lambda c, w, v: math.exp(-((v - c) / w) ** 2)
        if x < 0: return 1.0
        n = float(np.interp(z, [-.26, -.20, -.10, .10, .32, .42], [0, .10, .205, .115, .05, 0])); q = min(1, x * 3)
        return 1 + q * (n * g(0, .095 + .05 * max(0, .1 - z), y) + .055 * g(.10, .05, ay) * g(-.16, .06, z) - .105 * g(.37, .15, ay) * g(.14, .10, z) + .050 * g(.34, .22, ay) * g(.31, .06, z) + .050 * g(.37, .11, ay) * g(.12, .045, z)
                        + .040 * g(.50, .16, ay) * g(-.10, .13, z) - .035 * g(.42, .12, ay) * g(-.42, .14, z) + .075 * g(0, .17, y) * g(-.385, .032, z) + .085 * g(0, .145, y) * g(-.475, .036, z) - .045 * g(0, .19, y) * g(-.428, .015, z) - .02 * g(0, .035, y) * g(-.30, .05, z) + .085 * g(0, .17, y) * g(-.72, .12, z) - .05 * g(0, .2, y) * g(-.57, .05, z))
    ball(p, MARMO, (1.5, 0, 21), (10.4, 8.9, 12.4), seg=130, ring=96, disp=viso)
    # il velo di marmo: dalla fronte alle spalle, a pieghe
    ve = lambda u, w: (lambda a, r: (V(-1.5 * w + r * math.cos(a) * 1.02, r * math.sin(a) * .92, 34.6 - 1.6 * w - 38 * w ** 1.25 + 1.2 * (1 - w) * math.cos(a)), unit(V(math.cos(a), math.sin(a), 1.1 * (1 - w) ** 2))))(math.radians(62 + 236 * u), (2.5 + 10.4 * min(1, w * 3.1) ** .55 + 4.4 * w ** 2) * (1 + .055 * abs(math.sin(u * PI * 9 + 1.2 * w)) ** .6 * min(1, w * 3)))
    grid_plate(p, MARMO, ve, 96, 48, 1.0, trim=ORO, trim_r=.42)
    for s in SY:
        ball(p, MARMO, (1, s * 8.7, 21), (2.4, 1.2, 3.4), seg=16, ring=10)
    rng = np.random.RandomState(4)
    for i in range(26):                                                                                                      # i capelli, a ciocche
        a = 2 * PI * i / 26; b = .5 + .28 * rng.rand()
        if math.cos(a) > .72: continue
        d = V(math.cos(a), math.sin(a), 0); w = 1.6 + .7 * rng.rand()
        loft(p, MARMO, [V(0, 0, 33.5), V(1, 0, 27) + d * 9.2 * V(1, .86, 1), V(-.5, 0, 18) + d * 11.0 * V(1, .84, 1), V(-2, 0, 8 - 4 * b) + d * 10.0 * V(1, .86, 1)], [(2.2, 1.2), (w + .8, 1.6), (w + .6, 1.7), (.7, .6)], tuple(V(-d[1], d[0], 0)), 10)
    pts = [(1 + 11.2 * math.cos(a), 9.8 * math.sin(a), 27.5 - 2.0 * math.cos(a)) for a in np.linspace(0, 2 * PI, 25)]; tube(p, ORO, pts, 1.0, 1.0, seg=8, n=60)
    ring_p = [(-6 + 15 * math.cos(a) * .35, 15 * math.sin(a), 30 + 15 * math.cos(a)) for a in np.linspace(0, 2 * PI, 33)]; tube(p, ORO, ring_p, .9, .9, seg=8, n=80)
    for i in range(16): a = 2 * PI * i / 16; d = V(.35 * math.cos(a), math.sin(a), math.cos(a)); loft(p, ORO, [V(-6, 0, 30) + d * 15.4, V(-6, 0, 30) + d * (21.5 if i % 2 else 26)], [(.75, .75), (.12, .12)], (1, 0, 0), 7)
    return scolpisci(p, TIPI, 2.2, 60000, .45, 3.0)


def occhi():
    p = Pezzo()
    for s in SY: ball(p, ANIMA, (10.45, s * 3.6, 22.4), (1.0, 2.0, .7), seg=14, ring=8)
    return p


def braccio():
    """Il destro (y negativa per il sinistro: nel gioco si specchia). Origine nella spalla, steso in giu'; la mano a z -62."""
    p = Pezzo()
    loft(p, MARMO, [V(0, 0, 4), V(0, 2, -10), V(1, 3, -28)], [(8.2, 8), (8.6, 8.2), (10, 9.4)], (1, 0, 0), 24, exp=2.2); [tube(p, MARMO, [V(8.0 * math.cos(a), 7.6 * math.sin(a), 0), V(8.7 * math.cos(a + .2), 2 + 8.2 * math.sin(a + .2), -12), V(1 + 9.9 * math.cos(a + .3), 3 + 9.3 * math.sin(a + .3), -27)], 1.1, 1.5, seg=8, n=16) for a in np.arange(11) * 2 * PI / 11]; [band_ring(p, ORO, (3.2 + 1.1 * k, 2.9 - .35 * k, -36 - 4 * k), 5.2 - .28 * k, 1.7, .9, seg=30) for k in range(4)]                 # la manica
    band_ring(p, ORO, (1, 3, -28), 9.6, 2.4, 1.4, seg=36)
    loft(p, MARMO, [V(1, 3, -24), V(3, 3, -34), V(6, 2, -48), V(8, 1, -56)], [(5, 5), (4.8, 4.6), (3.5, 3.3), (2.8, 3.0)], (1, 0, 0), 18)
    loft(p, MARMO, [V(8, 1, -55), V(9, .6, -60), V(10, 0, -65)], [(2.0, 3.6), (1.9, 4.2), (1.5, 3.6)], (1, 0, 0), 14)
    for k in range(4): tube(p, MARMO, [(10, -2.7 + k * 1.8, -64), (11.6, -3 + k * 1.9, -68.5), (12.6, -2.8 + k * 1.8, -73 + abs(k - 1.4))], .95, .6, seg=8, n=8)
    tube(p, MARMO, [(9, -3, -58), (12.5, -4.4, -62), (14.2, -4.2, -66)], 1.1, .7, seg=8, n=8)
    return scolpisci(p, TIPI, 2.4, 16000, .5, 2.4)


def ala():
    """L'ala (y positiva), chiusa: tre file di penne. Origine alla scapola."""
    p = Pezzo()
    loft(p, MARMO, [V(0, 0, 0), V(-9, 10, 14), V(-13, 20, 16), V(-13, 26, 2)], [(4, 4), (4.6, 4), (4, 3.4), (2, 2)], (1, 0, 0), 14)
    for fila, (n, L, w, y0) in enumerate(((13, 112, 5.6, 0), (12, 78, 5.0, 1), (11, 50, 4.4, 2), (10, 28, 3.8, 3))):
        for i in range(n):
            t = i / (n - 1); r = V(-9 - 4 * t + fila * 2.2, 7 + 19 * t, 14 + 4 * math.sin(t * PI) - 10 * t); l = L * (1 - .28 * t); e = r + V(-7 + 3 * t, -5 + 10 * t, -l)
            m = r * .5 + e * .5 + V(-5, 3, 0); mat = ORO if fila == 1 and i % 3 == 1 else MARMO
            loft(p, mat, [r, m, e * .86 + r * .14, e], [(1.1, w * .7), (1.0, w), (.8, w * .8), (.4, .8)], (1, 0, 0), 12); tube(p, ORO if mat is MARMO and fila < 2 else MARMO, [r + V(-1.2, 0, 0), m + V(-1.6, 0, 0), e * .86 + r * .14 + V(-1.2, 0, 0)], .5, .25, seg=6, n=14)
    return scolpisci(p, TIPI, 5, 30000, .6, 2.0)


def crepe(z0, z1, seme):
    """Linee spezzate appena sopra la superficie della veste."""
    p = Pezzo(); rng = np.random.RandomState(seme); zz = [v[1] for v in VESTE[1:-1]]; rr = [v[0] for v in VESTE[1:-1]]
    for i in range(7):
        a = 2 * PI * i / 7 + rng.uniform(-.3, .3); z = z1 - rng.uniform(0, 8); pts = []
        while z > z0:
            r = float(np.interp(z, zz, rr)) + pieghe(a, z) + .5; pts.append((r * math.cos(a), r * .944 * math.sin(a), z)); a += rng.uniform(-.2, .2); z -= rng.uniform(4, 9)
        if len(pts) > 2:
            tube(p, LUCE, pts, .7, .3, seg=6, n=len(pts) * 4)
            j = len(pts) // 2; b = V(*pts[j]); d = V(b[0], b[1], 0); d = d / np.linalg.norm(d); t = V(-d[1], d[0], 0) * rng.choice([-1, 1])
            tube(p, LUCE, [tuple(b), tuple(b + t * 4 - d * .2 - V(0, 0, 3)), tuple(b + t * 7 - d * 1.0 - V(0, 0, 8))], .5, .2, seg=6, n=8)
    return p


def anima():
    p = Pezzo(); z = np.linspace(0, 1, 18)
    loft(p, ANIMA, np.stack([5 * np.sin(z * 7) * z, 4 * np.cos(z * 6) * z, -14 + 104 * z], 1), [(max(.4, 15 * math.sin(min(1, q * 3.2) * PI / 2) * (1 - q) ** 1.25),) * 2 for q in z], (1, 0, 0), 20)
    for k in range(3):
        a0 = 2 * PI * k / 3; tube(p, LUCE, [((15 - 9 * t) * math.cos(a0 + t * 5) , (15 - 9 * t) * math.sin(a0 + t * 5), -4 + 88 * t) for t in np.linspace(0, 1, 12)], 1.3, .3, seg=6, n=36)
    return p


PEZZI = [("SM_CS_O_Anello_1", lambda: anello(880, 30, 58, 40, 10)), ("SM_CS_O_Anello_2", lambda: anello(795, 15, 34, 48)), ("SM_CS_O_Anello_3", lambda: anello(745, 13, 26, 36)),
         ("SM_CS_O_Statua_Corpo", corpo), ("SM_CS_O_Statua_Testa", testa), ("SM_CS_O_Statua_Occhi", occhi), ("SM_CS_O_Statua_Braccio", braccio), ("SM_CS_O_Statua_Ala", ala),
         ("SM_CS_O_Statua_Crepe1", lambda: crepe(104, 154, 1)), ("SM_CS_O_Statua_Crepe2", lambda: crepe(52, 106, 2)), ("SM_CS_O_Statua_Crepe3", lambda: crepe(6, 56, 3)), ("SM_CS_O_Anima", anima)]


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = {}
    vuoi = a[2] if len(a) > 2 else ""
    for n, f in PEZZI:
        if vuoi and vuoi not in n: continue
        p = f(); finish(p, ao_rays=10, ao_dist=40.0, salto=4 if a[0] == "foto" else 1); O[n] = IB.to_obj(p, n); print("PEZZO", n, len(p.f), [round(float(x)) for x in p.pos().min(0)], [round(float(x)) for x in p.pos().max(0)], flush=True)
    if a[0] == "fbx": IB.esporta(list(O.values()), a[1]); return
    mat = preview_material(); os.makedirs(a[1], exist_ok=True)
    for o in O.values(): o.data.materials.clear(); o.data.materials.append(mat)
    if vuoi == "Anello":
        O["SM_CS_O_Anello_2"].rotation_euler = (.3, .1, 0); O["SM_CS_O_Anello_3"].rotation_euler = (-.22, .26, 0)
        photo(os.path.join(a[1], "anelli.png"), (0, 0, 0), 3600, 38, 22, (1000, 640), samples=16); photo(os.path.join(a[1], "occhio.png"), (880, 0, 0), 520, 25, 10, (800, 640), samples=16)
    else:
        T = O["SM_CS_O_Statua_Testa"]; T.location.z = 1.64
        B = O["SM_CS_O_Statua_Braccio"]; B.location = (0, .23, 1.52); B.rotation_euler = (.12, -.35, 0)
        B2 = B.copy(); bpy.context.scene.collection.objects.link(B2); B2.scale.y *= -1; B2.location.y = -.23; B2.rotation_euler = (-.12, -.9, 0)
        W = O["SM_CS_O_Statua_Ala"]; W.location = (-.14, .07, 1.36); W2 = W.copy(); bpy.context.scene.collection.objects.link(W2); W2.scale.y *= -1; W2.location.y = -.07
        if "SM_CS_O_Anima" in O: O["SM_CS_O_Anima"].location = (0, 1.3, 1.5)
        photo(os.path.join(a[1], "statua.png"), (0, 20, 100), 620, 28, 8, (900, 900), samples=20)


if __name__ == "__main__": main()

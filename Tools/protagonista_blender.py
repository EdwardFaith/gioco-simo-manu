# EYE IN THE SKY - (Claude di Manu) IL PROTAGONISTA DELLA CAMPAGNA: una coscienza del 2026 che si sveglia dentro il rottame di un robot.
# Non deve somigliare a nessuno: niente occhio rosso (Seguaci), niente aureole (Fedeli), niente chitina (Fnord), niente petali (banditi).
#   - la faccia e' un vetro nero con acceso il segno di un terminale:  >_
#   - lastre di ceramica bianca crepate sopra uno scheletro di grafite; nel petto, nella fessura, il rack coi led
#   - dalla nuca una criniera di cavi di rete; lungo la schiena le lame dei server, come una cresta
#   - il braccio sinistro non e' suo: e' quello arrugginito di un robot dell'Occhio; il destro e' il suo, sottile e bianco
#   - il telo antipolvere della sala server fa da sciarpa e da falda
# Stesse giunture dei robot (Tools/classi_seguaci_blender.py, FEyeAvatar::BuildRobot): cambiano i modelli, non le mosse.
#   KP_Busto GuscioPetto GuscioSchiena Testa GuscioTesta Braccio[S] Avambraccio[S] Coscia[S] Stinco[S] + i Gusci, KP_TeloS/D, KP_Relitto
#   FPKP_* la mano sinistra (di ferro), FPKPD_* la destra (di ceramica): giunture di Tools/mani_classi_blender.py
#   RIS_Rack RIS_RackRotto RIS_Camera RIS_Nastro RIS_Ascensore: le cose della sala dove ti svegli
# Uso: blender -b --factory-startup --python Tools/protagonista_blender.py -- <cartella fbx> <cartella foto> [corpo] [mani] [sala] [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classi_seguaci_blender as C
import incrociatori_blender as IB
from modelli_lib import *
import modelli_lib as ML
import dettagli_lib as DE
from incursore_blender import pistone, giunto, cavo, CROMO, GOMMA, OTTONE

CERA = Mat((0.66, 0.64, 0.59), 0.24, 0.0, edge=(0.13, 0.13, 0.14), var=0.10, groove=0.55)
CERA_S = Mat((0.43, 0.38, 0.29), 0.36, 0.0, edge=(0.12, 0.11, 0.10), var=0.22, groove=0.6)      # ingiallita
GRAF = Mat((0.040, 0.043, 0.050), 0.42, 0.65, edge=(0.22, 0.23, 0.25), var=0.25)
GRAF_C = Mat((0.105, 0.110, 0.122), 0.36, 0.80, edge=(0.36, 0.38, 0.40), var=0.25)
VETRO = Mat((0.006, 0.008, 0.012), 0.04, 0.0, var=0.0)
LUCE = Mat((0.30, 0.86, 1.0), 0.25, 0.0, glow=0.75, var=0.0)
FILO = Mat((0.22, 0.70, 0.90), 0.30, 0.0, glow=0.42, var=0.0)
SEGNO = Mat((0.72, 0.98, 1.0), 0.25, 0.0, glow=1.0, var=0.0)
VERDE = Mat((0.16, 1.0, 0.34), 0.3, 0.0, glow=0.65, var=0.0)
AMBRA = Mat((1.0, 0.52, 0.08), 0.3, 0.0, glow=0.65, var=0.0)
TELO = Mat((0.300, 0.245, 0.165), 0.95, 0.0, edge=(0.42, 0.36, 0.27), var=0.35, groove=0.8)
TELO_S = Mat((0.170, 0.135, 0.092), 0.96, 0.0, edge=(0.28, 0.23, 0.17), var=0.35, groove=0.8)
RAME = Mat((0.42, 0.17, 0.07), 0.32, 0.9, edge=(0.62, 0.34, 0.2), var=0.25)
CAVI = [Mat((0.020, 0.085, 0.300), 0.5, 0.0, var=0.12), Mat((0.030, 0.030, 0.034), 0.6, 0.0, var=0.12), Mat((0.50, 0.33, 0.025), 0.5, 0.0, var=0.12),
        Mat((0.30, 0.30, 0.31), 0.5, 0.0, var=0.12), Mat((0.035, 0.27, 0.31), 0.5, 0.0, var=0.12)]
SPINA = Mat((0.62, 0.64, 0.66), 0.2, 0.0, var=0.05)
SY = (-1, 1)
ML.FINEZZA[0] = 1.35


# ---------------------------------------------------------------- mattoni
def treccia(p, pts, r, n=3, giri=5, seme=0, mats=None):
    """Tre cavi intrecciati lungo una curva."""
    S = spline([V(*q) for q in pts], 46); T = np.gradient(S, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); u = unit(np.cross(T[0], V(0.31, 0.77, 0.2)))
    for i in range(n):
        Q = []
        for k in range(len(S)):
            t = T[k]; a = unit(u - np.dot(u, t) * t); b = np.cross(t, a); g = 2 * PI * (i / n + giri * k / (len(S) - 1)); Q.append(S[k] + (a * math.cos(g) + b * math.sin(g)) * r)
        tube(p, (mats or CAVI)[(i + seme) % len(mats or CAVI)], Q, r * 0.92, None, 8, 60)
    return p


def crepa(p, sopra, pts, asse, r=0.20, seme=1, mat=None):
    """Una crepa nella ceramica con la luce dentro."""
    return vein(p, mat or FILO, sopra.bvh(), pts, asse, r, 18, 0.55, seme)


def viti(p, posti, n, r=0.55):
    for q in posti: q = V(*q); cyl(p, CROMO, q - unit(V(*n)) * 0.3, q + unit(V(*n)) * 0.45, r, r * 0.8, 6)


def cera(p, c, r, az, el, spess=1.3, mat=None, **k):
    """Una lastra di ceramica col filo scuro attorno."""
    return shell(p, mat or CERA, c, r, az, el, spess, GRAF, 0.32, k.pop("nu", 24), k.pop("nv", 16), exp=k.pop("exp", 2.5), **k)


def placca(p, prof, az, spess=1.2, mat=None, su=None, giu=None, exp=2.5, nu=22, nv=20, puff=0.0, filo=0.30):
    """Una lastra che segue un profilo: prof = righe (z, raggio X, raggio Y, centro X, centro Y) dall'alto in basso; su/giu(s) alzano i bordi (s da -1 a 1)."""
    Q = np.array([(list(r) + [0, 0])[:5] for r in prof], float)[::-1]; g = lambda z, k: float(np.interp(z, Q[:, 0], Q[:, k])); S = spline(Q, 40); S = S[np.argsort(S[:, 0])]; g = lambda z, k: float(np.interp(z, S[:, 0], S[:, k]))
    a0, a1 = az; z1, z0 = Q[-1, 0], Q[0, 0]
    def f(u, v):
        s = 2 * u - 1; a = math.radians(a0 + (a1 - a0) * u); t = z1 + (su(s) if su else 0.0); b = z0 + (giu(s) if giu else 0.0); z = t + (b - t) * v
        c, n = math.cos(a), math.sin(a); k = (abs(c) ** exp + abs(n) ** exp) ** (-1 / exp); c, n = c * k, n * k; rx, ry = g(z, 1), g(z, 2)
        N = unit(V(np.sign(c) * abs(c) ** (exp - 1) / rx, np.sign(n) * abs(n) ** (exp - 1) / ry, 0)); return V(g(z, 3) + c * rx, g(z, 4) + n * ry, z), N
    return grid_plate(p, mat or CERA, f, fitto(nu), fitto(nv), spess, GRAF, filo, puff)


# ---------------------------------------------------------------- il corpo
def rack(p, x, z0, righe, largo=17.0, passo=5.4, seme=3):
    """I server nel petto: una riga per scheda, le feritoie, i led."""
    rg = np.random.RandomState(seme); box(p, GRAF, (x - 7, 0, z0 + righe * passo / 2), (13, largo, righe * passo + 2), bev=0.12)
    for i in range(righe):
        z = z0 + (i + 0.5) * passo; box(p, GRAF_C, (x, 0, z), (1.6, largo - 1.4, passo - 0.9), bev=0.25)
        for k in range(7): box(p, VETRO, (x + 0.75, -largo * 0.36 + k * 1.8, z), (0.4, 0.8, passo - 2.0), bev=0.2)
        for k in range(3): box(p, (LUCE, VERDE, LUCE, AMBRA)[rg.randint(4)], (x + 1.0, -2.6 + k * 2.6, z + rg.choice([-0.7, 0.7])), (0.7, 1.7, 1.0), bev=0.2)
        for s in SY: tube(p, CROMO, [(x + 0.6, s * (largo / 2 - 1.1), z - 1.2), (x + 2.0, s * (largo / 2 - 1.1), z), (x + 0.6, s * (largo / 2 - 1.1), z + 1.2)], 0.32, None, 6, 10)


def busto():
    p = Pezzo()
    # la colonna a vertebre, le costole di grafite, la traversa delle spalle
    cyl(p, GRAF, (-8, 0, -7), (-8, 0, 52), 2.6, 2.3, 16)
    for k in range(11): ball(p, GRAF_C, (-8.5, 0, -4 + k * 5.2), (4.3, 3.9, 1.9), seg=18, ring=8); cyl(p, FILO, (-8, 0, -1.6 + k * 5.2), (-8, 0, -1.2 + k * 5.2), 3.0, None, 16)
    rack(p, 9.0, 10, 7, 15.0, 5.2)
    for s in SY:
        for k in range(5):
            z = 14 + k * 6.6; w = 14.2 - 0.6 * abs(k - 2.4); tube(p, GRAF_C, [(-9, s * 2, z + 2), (-6, s * w * 0.85, z + 2.4), (4, s * w, z), (11, s * w * 0.72, z - 2.2)], 1.05, 0.7, 8, 20)
        cyl(p, GRAF_C, (-2, s * 3, 48.5), (-2, s * 18.5, 50), 2.7, 2.3, 16); ball(p, GRAF, (-2.2, s * 18.6, 50), 4.6, seg=20, ring=12)
        treccia(p, [(-6, s * 4, 50), (-2, s * 9, 40), (0, s * 11.5, 22), (-2, s * 7, 4), (0, s * 8, -8)], 1.05, 3, 6, 2 + s)
        pistone(p, (4, s * 8.5, -6), (5, s * 11, 12), 1.35)
    # la vita: dischi e cavi; il bacino
    for k in range(4): cyl(p, GRAF if k % 2 else GRAF_C, (-2, 0, -2 + k * 3.4), (-2, 0, 0.2 + k * 3.4), 8.6 - 0.5 * k, None, 26)
    cuscino(p, GRAF_C, (0, 0, -6.5), (17, 24, 11), exp=5); cuscino(p, GRAF, (0.5, 0, -12.5), (13, 11, 9), exp=4)
    for s in SY: ball(p, GRAF, (2.7, s * 11.1, 1.6), 5.4, seg=20, ring=12); cyl(p, FILO, (2.7, s * 12.6, 1.6), (2.7, s * 16.0, 1.6), 1.9, None, 18)
    C.soffietto(p, (-1.4, 0, 49), (-1.3, 0, 57), 4.4, 4, GOMMA)
    return p


PETTO = ((52, 9.5, 15.5, -1.5), (46, 14.0, 18.8, -1.5), (36, 16.6, 19.6, -1.5), (25, 15.2, 17.6, -1.2), (14, 11.6, 13.4, -0.8), (9, 10.4, 12.2, -0.6))


def guscio_petto():
    p = Pezzo(); q = Pezzo()
    # due pettorali diversi: il destro intero, il sinistro ricucito con una piastra di ferro dell'Occhio; in mezzo la fessura coi led
    placca(q, PETTO, (24, 84), 1.5, giu=lambda s: 9 - 12 * (0.5 - 0.5 * s), nu=24, nv=30); placca(q, PETTO, (-84, -24), 1.5, giu=lambda s: 25 - 5 * s, nu=24, nv=22); p.join(q)
    placca(p, [(z, a - 0.3, b - 0.3, c) for z, a, b, c in PETTO], (-82, -27), 1.3, C.RUGGINE, su=lambda s: -21 + 5 * -s, giu=lambda s: 3 + 6 * s, nu=20, nv=14)
    crepa(p, q, [(20, 7.5, 46), (20, 9, 39), (20, 13.5, 34), (18, 15, 22)], (-1, -0.25, 0), 0.22, 4); crepa(p, q, [(20, 9, 39), (20, 8, 32), (20, 9.5, 25)], (-1, 0, 0), 0.16, 7); crepa(p, q, [(20, -8, 47), (20, -11, 42), (17, -15, 40)], (-1, 0.3, 0), 0.18, 9)
    b = q.bvh(); rg = np.random.RandomState(26)      # il codice stampato sul petto a destra
    for k in range(13):
        h = on_surface(b, [(30, 10.6 + k * 0.46, 26.5)], (-1, 0, 0), 0.05)
        if h: box(p, GRAF, h[0], (0.28, rg.choice([0.16, 0.28]), 3.6), rot(0, 28), bev=0.1)
    # clavicole, addome a scaglie strette, fianchi, cintura
    for s in SY:
        placca(p, ((54, 7.0, 6.4, -2, s * 10.5), (50.5, 11.0, 8.6, -2, s * 10.5), (47, 14.2, 9.4, -1.5, s * 10.5)), (-66, 66), 1.1, exp=2.4, nu=16, nv=8)
        for k in range(4): cuscino(p, CERA if (k + (s > 0)) % 2 else CERA_S, (9.4 - k * 0.5, s * (4.2 + 0.25 * k), 7.4 - k * 3.9), (2.2, 6.6 - 0.4 * k, 3.2), rot(6 - 4 * k, s * 16), exp=5)
        placca(p, ((3.5, 9.6, 12.2, 1.0), (-2, 10.6, 14.6, 1.5), (-9, 9.0, 14.0, 1.8)), (s * 62, s * 118) if s > 0 else (-118, -62), 1.1, giu=lambda q: 4 * q * q, nu=14, nv=12)
    cuscino(p, CERA, (9.0, 0, -9.5), (3.0, 7.0, 11.0), rot(12), exp=3.0); box(p, LUCE, (11.0, 0, -7.0), (0.7, 1.0, 4.2), rot(12), bev=0.3)
    return p


def sciarpa(p):
    """Il telo antipolvere girato due volte attorno al collo, col nodo e il lembo sulla spalla."""
    for g, (R, z, r, m) in enumerate(((13.6, 50.6, 4.3, TELO), (11.6, 54.4, 3.6, TELO_S), (12.8, 47.0, 3.4, TELO))):
        A = np.linspace(0, 2 * PI, 72, endpoint=False); pts = np.array([V(-2.2 + math.cos(a) * (R + 0.8 * math.sin(3 * a + g)), math.sin(a) * (R + 2.2 + 0.8 * math.sin(2 * a + g)), z + 1.5 * math.sin(a * 2 + g * 1.7) - 2.0 * math.cos(a)) for a in A])
        n = len(pts); T = np.roll(pts, -1, 0) - np.roll(pts, 1, 0); T /= np.linalg.norm(T, axis=1, keepdims=True); vs = []; seg = 22
        for i in range(n):
            o = unit(V(math.cos(A[i]), math.sin(A[i]), 0)); o = unit(o - np.dot(o, T[i]) * T[i]); u = np.cross(T[i], o)
            for j in range(seg): h = 2 * PI * j / seg; k = 1 + 0.13 * math.sin(h * 5 + A[i] * 4 + g) + 0.07 * math.sin(h * 9 - A[i] * 7); vs.append(pts[i] + (o * math.cos(h) * 0.72 + u * math.sin(h)) * r * k)
        F = [(i * seg + j, i * seg + (j + 1) % seg, ((i + 1) % n) * seg + (j + 1) % seg, ((i + 1) % n) * seg + j) for i in range(n) for j in range(seg)]; p.add(np.array(vs), F, m, np.array([0.75 + 0.45 * abs(math.sin(j * 2.6 + i * 0.35)) for i in range(n) for j in range(seg)]))
    ball(p, TELO, (8.6, -10.5, 46.6), (4.2, 4.6, 4.0), seg=20, ring=12, disp=lambda u: 1 + 0.16 * math.sin(u[2] * 9 + u[1] * 5))
    lembo(p, V(9.8, -11.5, 44.6), V(12.8, -13.0, 23), 6.5, TELO, 3, (1, 0, 0)); lembo(p, V(8.6, -13.0, 45.0), V(11.0, -17.0, 31), 5.0, TELO_S, 5, (1, -0.4, 0))
    return p


def lembo(p, a, b, largo, mat, seme, n, onda=1.0, nu=16, nv=18, sfila=0.16):
    """Un pezzo di telo che pende da a a b, coi bordi sfilacciati."""
    rg = np.random.RandomState(seme); n = unit(V(*n)); d = b - a; w = unit(np.cross(d, n)); k = rg.uniform(0, 6, 4); den = rg.uniform(-1, 1, 40)
    def fn(u, v):
        s = 2 * u - 1; g = 1 - sfila * (0.5 + 0.5 * den[int(u * 38)]) * v; q = a + d * (v * g) + w * s * largo * (0.62 + 0.38 * v + 0.06 * math.sin(v * 9 + k[0])); q = q + n * onda * (1.1 * math.sin(s * 4.2 + k[1] + v * 2) * (0.3 + v) + 0.8 * math.sin(v * 5 + k[2]))
        return q, n
    return grid_plate(p, mat, fn, nu, nv, 0.42, shade=lambda u, v: 0.72 + 0.42 * abs(math.sin(u * 7 + k[1] + v * 1.5)) - 0.18 * v)


def guscio_schiena():
    p = Pezzo(); c, r = (-2.0, 0, 27), (17.0, 20.5, 25); q = Pezzo()
    for s in SY: placca(q, PETTO, (100, 160) if s > 0 else (-160, -100), 1.5, giu=lambda t: 4, nu=22, nv=26)
    p.join(q); crepa(p, q, [(-20, 9, 45), (-20, 12, 36), (-18, 14, 28)], (1, -0.3, 0), 0.22, 12)
    # le lame dei server: la cresta lungo la spina, coi led sul filo
    rg = np.random.RandomState(8)
    for k in range(7):
        z = 2 + k * 7.2; L = 15.5 - 1.5 * abs(k - 3.4); R = rot(24); o = V(-15.5 - L * 0.34, 0, z)
        box(p, GRAF_C, o, (L, 9.4, 2.5), R, bev=0.22); box(p, GRAF, o + R @ V(-L * 0.10, 0, 1.5), (L * 0.66, 7.2, 0.8), R, bev=0.2)
        for j in range(5): box(p, (LUCE, FILO, LUCE, VERDE, FILO)[(j + k) % 5], o + R @ V(-L / 2 - 0.1, -3.4 + j * 1.7, 0.2), (0.5, 1.0, 0.8), R, bev=0.2)
        for s in SY: cyl(p, CROMO, o + R @ V(-L / 2 + 1.2, s * 4.9, -0.8), o + R @ V(-L / 2 + 1.2, s * 4.9, 1.0), 0.5, None, 8); box(p, OTTONE, o + R @ V(L * 0.36, s * 4.2, 0), (2.6, 0.7, 2.0), R, bev=0.2)
        cuscino(p, CERA if k % 3 else CERA_S, o + R @ V(L * 0.12, 0, -1.7), (L * 0.60, 10.6, 1.2), R, exp=4)
    sciarpa(p); return p


def faccia(p, viva=True):
    """Il vetro nero e il segno:  >_"""
    cuscino(p, VETRO, (6.8, 0, 6.6), (6.4, 15.6, 19.6), exp=4.2, n=12); f = lambda y, z: 6.8 + 3.2 * max(0.0, 1 - abs(y / 7.8) ** 4.2 - abs((z - 6.6) / 9.8) ** 4.2) ** (1 / 4.2) + 0.12
    m = SEGNO if viva else GRAF_C
    def riga(a, b, r, m=m): P = [V(0, a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t) for t in np.linspace(0, 1, 9)]; tube(p, m, [V(f(q[1], q[2]), q[1], q[2]) for q in P], r, None, 8, 14)
    riga((4.9, 10.4), (1.3, 7.4), 0.62); riga((1.3, 7.4), (4.9, 4.4), 0.62); riga((-0.9, 3.9), (-5.3, 3.9), 0.66)
    # l'angolo rotto
    for a, b in (((-7.0, 13.6), (-4.2, 11.4)), ((-4.2, 11.4), (-3.4, 8.0)), ((-4.2, 11.4), (-1.2, 12.4)), ((-1.2, 12.4), (0.6, 15.0)), ((-3.4, 8.0), (-5.8, 6.4))): riga(a, b, 0.11, FILO if viva else CERA_S)
    return p


def testa(viva=True):
    p = Pezzo(); C.soffietto(p, (0, 0, -9), (0, 0, -1), 4.2, 4, GOMMA); cuscino(p, GRAF, (-1.0, 0, 6), (15, 14, 17), exp=3.4, n=10); faccia(p, viva)
    for s in SY:
        for k in range(4): box(p, GRAF_C, (-3 + k * 0.4, s * 7.0, 0.8 + k * 3.6), (7.5, 1.4, 2.2), rot(0, s * 4), bev=0.25)
        box(p, OTTONE, (-5.0, s * 5.8, 14), (3.4, 2.0, 1.6), bev=0.2)
    treccia(p, [(-2, 4, -8), (-5, 5.5, -3), (-6, 5, 4)], 0.7, 3, 3, 1); treccia(p, [(-2, -4, -8), (-5, -5.5, -3), (-6, -5, 4)], 0.7, 3, 3, 3)
    return p


def criniera(p, n=19, lungo=34.0, seme=5):
    """I cavi di rete dalla nuca, ognuno con la sua spina."""
    rg = np.random.RandomState(seme)
    for i in range(n):
        a = (i / (n - 1) - 0.5) * 2.5; q = V(-8.6 * math.cos(a) - 0.6, 7.9 * math.sin(a), 3.0 + 9.5 * math.cos(a * 1.1) * rg.uniform(0.45, 1.0)); L = lungo * rg.uniform(0.55, 1.0) * (0.72 + 0.28 * math.cos(a)); o = V(-math.cos(a), math.sin(a) * 0.9, 0)
        P = [q + o * -1.5, q + o * rg.uniform(3.4, 5.4) + V(0, 0, 1.6), q + o * rg.uniform(6.0, 8.6) + V(0, rg.uniform(-1, 1), -L * 0.38), q + o * rg.uniform(5.2, 8.0) + V(rg.uniform(-2, 0), rg.uniform(-2, 2), -L)]
        m = CAVI[rg.randint(len(CAVI))]; tube(p, m, P, 0.62, 0.58, 8, 30); d = unit(P[3] - P[2]); e = P[3]; u = unit(np.cross(d, V(0, 1, 0.2))); w = np.cross(d, u); Rm = np.stack([d, w, u], 1)
        cyl(p, m, e - d * 0.4, e + d * 1.6, 0.95, 0.75, 10); box(p, SPINA, e + d * 2.9, (2.8, 1.5, 1.2), Rm, bev=0.15)
        if i % 3 == 0: box(p, FILO, e + d * 4.2, (0.4, 1.0, 0.7), Rm, bev=0.1)
    return p


def guscio_testa(capelli=True):
    p = Pezzo(); q = Pezzo()
    # il casco di ceramica che abbraccia il vetro; sulla cima il dissipatore, ai lati le ventole
    cera(q, (-0.8, 0, 6.2), (11.0, 9.5, 12.6), (47, 313), (-36, 90), 1.3, exp=2.7, nu=36, nv=18, lo=lambda s: 16 * (abs(s) < 0.35))
    p.join(q); crepa(p, q, [(4, 12, 17), (1, 12, 12), (-2, 12, 9), (-3, 12, 2)], (0, -1, 0), 0.20, 15); crepa(p, q, [(1, 12, 12), (4, 12, 7), (3, 12, 3)], (0, -1, 0), 0.15, 17)
    cuscino(p, CERA, (5.2, 0, 17.4), (9.6, 15.4, 3.0), rot(-10), exp=4.0); cuscino(p, CERA_S, (6.4, 0, -4.0), (6.6, 12.4, 3.0), rot(14), exp=4.0)
    for k in range(9): h = 5.8 - 0.42 * abs(k - 4) ** 1.4 * 0.7; box(p, GRAF_C, (-5.2, -5.2 + k * 1.3, 18.2 + h * 0.2), (10.5, 0.55, h), rot(-16), bev=0.12)
    for s in SY:
        cyl(p, GRAF, (-2.4, s * 8.6, 5.4), (-2.4, s * 11.0, 5.4), 4.4, 4.1, 28); cyl(p, FILO, (-2.4, s * 10.9, 5.4), (-2.4, s * 11.25, 5.4), 3.7, None, 28); cyl(p, GRAF, (-2.4, s * 11.0, 5.4), (-2.4, s * 11.6, 5.4), 3.1, None, 24); cyl(p, CROMO, (-2.4, s * 11.5, 5.4), (-2.4, s * 12.1, 5.4), 0.9, None, 12)
        for k in range(7): a = k * 2 * PI / 7; box(p, GRAF_C, (-2.4 + math.cos(a) * 1.9, s * 11.7, 5.4 + math.sin(a) * 1.9), (2.4, 0.3, 0.8), rot(-s * math.degrees(a) + 20), bev=0.1)
    if capelli: criniera(p)
    return p


# ---------------------------------------------------------------- le braccia: il destro e' suo, il sinistro no
def falange(p, m, a, b, r1, r2): cyl(p, m, a, b, r1, r2, 12, 0.25); ball(p, GRAF, b, r2 * 1.12, seg=12, ring=8)


def mano(p, s, m=CERA):
    """Cinque dita socchiuse; s: da che parte sta il pollice (avanti) e il palmo (verso il corpo)."""
    cyl(p, GRAF, (0, 0, -17), (0, 0, -21.5), 3.0, 3.3, 18); cuscino(p, GRAF, (0.3, 0, -25), (8.8, 3.9, 8.6), exp=4); cuscino(p, m, (0.3, s * 1.7, -24.8), (8.0, 2.0, 7.6), exp=4)
    for k in range(4):
        x = 3.7 - k * 2.45; L = (4.4, 4.9, 4.6, 3.7)[k]; a = V(x, 0, -28.6); b = a + V(0.1, -s * 0.9, -L); c = b + V(0, -s * 2.4, -L * 0.62); e = c + V(0, -s * 2.2, -L * 0.12)
        ball(p, GRAF, a, 1.25, seg=12, ring=8); falange(p, m, a, b, 1.10, 0.98); falange(p, GRAF_C, b, c, 0.98, 0.86); falange(p, m, c, e, 0.86, 0.60)
    a = V(4.4, -s * 0.8, -23.0); b = V(6.9, -s * 2.0, -26.4); c = V(6.6, -s * 3.6, -29.8); ball(p, GRAF, a, 1.5, seg=12, ring=8); falange(p, m, a, b, 1.25, 1.1); falange(p, GRAF_C, b, c, 1.05, 0.75)


def braccio():
    p = Pezzo(); ball(p, GRAF, (0, 0, 0), 6.0, seg=26, ring=16); cyl(p, GRAF_C, (0, 0, -3), (0, 0, -25), 2.5, 2.2, 16); treccia(p, [(2.8, 1, -4), (3.6, 1.4, -14), (2.4, 0.6, -25)], 0.95, 3, 5, 1); treccia(p, [(-2.8, -1, -4), (-3.6, -1.4, -14), (-2.4, -0.6, -25)], 0.95, 3, 5, 4)
    for z in (-7, -15, -22): cyl(p, FILO, (0, 0, z), (0, 0, z - 0.5), 2.9, None, 18)
    cyl(p, GRAF, (0, -4.6, -27.7), (0, 4.6, -27.7), 3.7, None, 24); cyl(p, FILO, (0, -4.9, -27.7), (0, 4.9, -27.7), 1.7, None, 18); return p


def guscio_braccio():
    p = Pezzo(); q = Pezzo()
    # la spalla: tre scaglie una sopra l'altra, poi la lastra stretta del braccio
    for k in range(3): z = 7.6 - k * 4.6; R = 5.6 + k * 1.45; placca(q, ((z, R * 0.50, R * 0.52, 0, 0.9), (z - 2.2, R * 0.93, R * 0.97, 0, 0.9), (z - 6.6, R * 1.12, R * 1.18, 0, 0.9)), (-58, 238), 1.1, giu=lambda s: 2.6 * s * s, nu=34, nv=9)
    p.join(q); crepa(p, q, [(3, 14, 4), (1, 14, 0), (3, 14, -5)], (0, -1, -0.2), 0.16, 21)
    placca(p, ((-10, 4.9, 5.2), (-15, 5.4, 5.7), (-22, 4.6, 4.8), (-25, 4.0, 4.2)), (8, 176), 1.0, giu=lambda s: 3 * s * s, nu=20, nv=14); box(p, LUCE, (0.4, 6.9, -16.5), (0.8, 0.6, 7.0), bev=0.3); return p


def avambraccio():
    p = Pezzo(); cyl(p, GRAF_C, (0, 0, -2), (0, 0, -18), 2.6, 2.0, 16); pistone(p, (2.9, 0, -3), (2.4, 0, -17), 0.75); treccia(p, [(-2.6, 0, -2), (-3.4, 0.6, -9), (-2.2, 0, -18)], 0.8, 3, 4, 2)
    for z in (-6, -9, -12): cyl(p, FILO, (0, 0, z), (0, 0, z - 0.5), 2.95, None, 18)
    mano(p, 1); return p


def guscio_avambraccio():
    p = Pezzo(); q = Pezzo(); placca(q, ((0.5, 4.6, 5.0, 0, 0.4), (-4, 5.6, 6.2, 0, 0.6), (-10, 5.0, 5.4, 0, 0.4), (-18, 3.7, 3.9)), (-22, 202), 1.1, su=lambda s: 4.5 * (1 - s * s), nu=28, nv=22); p.join(q); crepa(p, q, [(2, 9, -2), (0, 9, -7), (2, 9, -13)], (0, -1, 0), 0.15, 23)
    placca(p, ((-3, 5.0, 5.4), (-9, 4.6, 5.0), (-15, 3.7, 3.9)), (222, 318), 0.8, CERA_S, nu=12, nv=12); band_ring(p, GRAF, (0, 0, -18.4), 3.5, 1.4, 0.6, None, 32); band_ring(p, LUCE, (0, 0, -16.9), 3.3, 0.6, 0.5, None, 32); return p


def innesto(p):
    """Dove il braccio di ferro si attacca: la saldatura e i cavi fuori posto."""
    for k in range(3): C.cavi(p, (2 - 2 * k, 2, -3 - k), 2, 9, 60 + k, (0.2, 0.7, -0.7), 0.4)
    return p


def braccio_s(): p = Pezzo(); p.join(C.uno("KF", "braccio")); return mirror(innesto(p))
def guscio_braccio_s():
    p = Pezzo(); p.join(C.uno("KF", "guscio_braccio"), None, (0, 1.0, 0), 0.86)
    for k in range(4): cuscino(p, CERA, (13.9, -4 + k * 2.7, 2.6), (0.7, 1.1, 5.2), rot(0, -4 + k * 6), exp=4)      # quattro tacche bianche: i corpi che ha gia' cambiato
    return mirror(p)
def avambraccio_s():
    p = Pezzo(); C.ossa(p, 14, 2.7, 47); mano(p, 1, C.LAMIERA); C.cavi(p, (2, 4, -12), 3, 8, 48); return mirror(p)
def guscio_avambraccio_s(): p = Pezzo(); p.join(C.uno("KF", "guscio_avambraccio")); band_ring(p, C.RUGG_S, (0, 0, -15.6), 5.0, 2.4, 1.0, None, 32); return mirror(p)


# ---------------------------------------------------------------- le gambe
def coscia():
    p = Pezzo(); cyl(p, GRAF_C, (0, 0, 0), (0, 0, -44), 3.3, 2.7, 18); pistone(p, (5.4, 1.5, -4), (4.6, 1.0, -42), 1.35); treccia(p, [(-4.2, 0, -2), (-5.6, 0.5, -20), (-3.6, 0, -42)], 1.25, 3, 7, 0); treccia(p, [(1.5, -4.2, -2), (2.2, -5.2, -18), (1.0, -3.6, -42)], 1.0, 3, 7, 2); treccia(p, [(1.0, 4.0, -4), (1.2, 4.9, -20), (0.8, 3.4, -42)], 1.0, 3, 7, 4)
    for z in (-12, -22, -32): cyl(p, FILO, (0, 0, z), (0, 0, z - 0.6), 3.7, None, 20)
    cyl(p, GRAF, (0, -6.4, -46.8), (0, 6.4, -46.8), 5.2, None, 28); cyl(p, FILO, (0, -6.8, -46.8), (0, 6.8, -46.8), 2.4, None, 20); return p


def guscio_coscia():
    p = Pezzo(); q = Pezzo(); prof = ((0, 6.6, 6.0, 0.6, 0.8), (-7, 8.3, 7.6, 0.6, 1.0), (-18, 8.0, 7.2, 0.8, 0.9), (-31, 6.3, 5.8, 0.8, 0.6), (-40, 5.4, 5.0, 0.8, 0.4))
    # davanti una lastra a punta verso il ginocchio, di fianco una piu' corta: in mezzo si vedono i cavi
    placca(q, prof, (-58, 66), 1.2, su=lambda s: -5 * s * s, giu=lambda s: 11 * abs(s) ** 1.4, nu=24, nv=26); placca(q, prof, (80, 158), 1.2, su=lambda s: 1 - 3 * s * s, giu=lambda s: 15 - 5 * s, nu=16, nv=18); p.join(q)
    crepa(p, q, [(16, 3, -8), (16, 5, -15), (16, 2, -23), (16, 3, -31)], (-1, 0, 0), 0.17, 31); placca(p, prof, (196, 268), 0.9, CERA_S, su=lambda s: -5, giu=lambda s: 20, nu=14, nv=12)
    box(p, LUCE, (0.8, 9.2, -13), (1.0, 0.7, 9), bev=0.3); viti(p, [(4, 8.0, -4.5), (3, 7.6, -23)], (0, 1, 0), 0.6); return p


def stinco():
    p = Pezzo(); cyl(p, GRAF_C, (0, 0, -3), (0.8, 0, -42), 2.9, 2.3, 18); pistone(p, (-4.2, 0, -4), (-3.4, 0, -40), 1.3); treccia(p, [(3.0, 2.6, -4), (3.6, 3.2, -20), (2.0, 1.8, -40)], 0.9, 3, 6, 3)
    cyl(p, GRAF, (0.6, -4.2, -43), (0.6, 4.2, -43), 3.3, None, 22); cyl(p, FILO, (0.6, -4.5, -43), (0.6, 4.5, -43), 1.4, None, 16)
    # il piede: due dita e il tallone, la suola di gomma
    for s in SY: cuscino(p, GRAF_C, (10.4, s * 3.5, -47.4), (15.5, 5.6, 5.8), rot(-5, s * 5), exp=4); cuscino(p, GOMMA, (10.6, s * 3.6, -50.2), (15.6, 5.9, 2.0), rot(0, s * 5), exp=6)
    cuscino(p, GRAF, (-1.0, 0, -47.0), (12.5, 9.4, 6.4), exp=4); cuscino(p, GOMMA, (-2.6, 0, -50.2), (11.0, 9.4, 2.0), exp=6); return p


def guscio_stinco():
    p = Pezzo(); q = Pezzo(); prof = ((-5, 6.4, 5.6, 1.0), (-11, 7.6, 6.2, 0.8), (-22, 6.4, 5.0, 1.0), (-34, 4.6, 3.9, 1.4), (-42, 4.4, 4.0, 1.8))
    placca(q, prof, (-74, 74), 1.2, su=lambda s: -4 * s * s, giu=lambda s: 5 * s * s, exp=2.0, nu=26, nv=28); p.join(q); crepa(p, q, [(15, -2, -9), (15, 1, -16), (15, -2, -25), (15, 0, -33)], (-1, 0, 0), 0.17, 33)
    placca(p, ((6.5, 4.8, 4.4, 1.4), (2, 7.6, 6.2, 1.2), (-4.5, 7.2, 5.6, 1.2)), (-80, 80), 1.2, giu=lambda s: 4.5 * abs(s), exp=2.1, nu=20, nv=12); box(p, LUCE, (9.2, 0, 1.0), (0.8, 3.6, 0.8), bev=0.3)
    placca(p, ((-7, 6.6, 5.2, -0.4), (-14, 7.6, 5.4, -0.6), (-24, 5.6, 4.4, 0.2), (-31, 4.4, 3.6, 0.6)), (122, 238), 1.0, CERA_S, giu=lambda s: 5 * s * s, exp=2.2, nu=16, nv=16)
    for s in SY: cuscino(p, CERA, (11.4, s * 3.5, -45.6), (11.0, 4.9, 2.8), rot(-10, s * 5), exp=3.4)
    return p


def telo(s):
    """La falda del telo legata in vita: segue la sua gamba (FEyeAvatar::Tail)."""
    p = Pezzo(); lembo(p, V(-9.5, s * 6.4, 1.5), V(-17.5, s * 9.5, -44 if s > 0 else -36), 8.6, TELO, 40 + s, (-1, 0, 0.12), 1.2, 20, 26, 0.26); lembo(p, V(-4.0, s * 13.0, 0.5), V(-7.5, s * 17.5, -30 if s > 0 else -22), 7.2, TELO_S, 44 + s, (-0.35, s, 0.1), 0.9, 18, 20, 0.28)
    A = np.linspace(0.5 * PI, 1.5 * PI, 30) if s > 0 else np.linspace(0.5 * PI, 1.5 * PI, 30); P = [V(-1 + 11.0 * math.cos(a), s * abs(14.0 * math.sin(a)), 1.8 + 0.6 * math.sin(a * 6)) for a in np.linspace(0.5 * PI, PI, 18)]
    tube(p, TELO, P, 1.9, 1.7, 12, 34, 9, 0.16); return p


# ---------------------------------------------------------------- pezzi, corpo intero, relitto
PEZZI = {"Busto": busto, "GuscioPetto": guscio_petto, "GuscioSchiena": guscio_schiena, "Testa": testa, "GuscioTesta": guscio_testa, "Braccio": braccio, "GuscioBraccio": guscio_braccio, "Avambraccio": avambraccio, "GuscioAvambraccio": guscio_avambraccio,
         "BraccioS": braccio_s, "GuscioBraccioS": guscio_braccio_s, "AvambraccioS": avambraccio_s, "GuscioAvambraccioS": guscio_avambraccio_s, "Coscia": coscia, "GuscioCoscia": guscio_coscia, "Stinco": stinco, "GuscioStinco": guscio_stinco,
         "CosciaS": lambda: mirror(coscia()), "GuscioCosciaS": lambda: mirror(guscio_coscia()), "StincoS": lambda: mirror(stinco()), "GuscioStincoS": lambda: mirror(guscio_stinco()), "TeloS": lambda: telo(-1), "TeloD": lambda: telo(1)}
_fatti = {}


def uno(n):
    if n not in _fatti:
        p = PEZZI[n](); g = n.startswith("Guscio")
        if n in ("Busto", "Testa", "Braccio", "Coscia", "Stinco", "CosciaS", "StincoS"): p.join(DE.robot(p, sum(map(ord, "KP" + n)), GRAF_C, GRAF, CROMO, OTTONE, 0.45))
        elif g and not n.endswith("raccioS"): p.join(DE.robot(p, sum(map(ord, "KP" + n)), CERA, GRAF, CROMO, OTTONE, 0.22))
        _fatti[n] = p
    return _fatti[n]


def spento(p):
    """Senza corrente: tutte le luci diventano plastica scura."""
    for c, d in zip(p.c, p.d): on = d[:, 0] > 0.05; c[on] *= 0.10; d[on, 0] = 0.0; d[on, 1] = 0.35
    return p


def tutto(gusci=True, posa=None):
    """posa: angoli (busto, collo(3), spalla S/D(3), gomito S/D, anca S/D(3), ginocchio S/D)."""
    q = posa or {}; p = Pezzo(); pre = ("", "Guscio") if gusci else ("",); B = V(0, 0, 96); Rb = rot(*q.get("busto", (0, 0, 0))); piv = V(0, 0, 90)
    su = lambda x: Rb @ (V(*x) - piv) + piv
    p.join(uno("Busto"), Rb, su(B)); Rt = Rb @ rot(*q.get("collo", (0, 0, 0)))
    if gusci: p.join(uno("GuscioPetto"), Rb, su(B)); p.join(uno("GuscioSchiena"), Rb, su(B)); p.join(uno("TeloS"), Rb, su(B)); p.join(uno("TeloD"), Rb, su(B))
    for g in pre: p.join(uno(g + "Testa"), Rt, su((-1.3, 0, 154.8)))
    for s in SY:
        L = "" if s > 0 else "S"; h = V(2.7, s * 11.1, 97.6); i = (s + 1) // 2; sh = su((-2.2, s * 20.3, 146.1)); Ro = Rb @ rot(*q.get("spalla", ((0, 0, 7), (0, 0, -7)))[i]); e = sh + Ro @ V(0, 0, -27.7); Rf = Ro @ rot(q.get("gomito", (24, 24))[i])
        Rh = rot(*q.get("anca", ((0, 0, 0), (0, 0, 0)))[i]); k = h + Rh @ V(0, 0, -46.8); Rk = Rh @ rot(q.get("ginocchio", (0, 0))[i])
        for g in pre: p.join(uno(g + "Braccio" + L), Ro, sh); p.join(uno(g + "Avambraccio" + L), Rf, e); p.join(uno(g + "Coscia" + L), Rh, h); p.join(uno(g + "Stinco" + L), Rk, k)
    return p


RELITTO = {"busto": (16, 0, 5), "collo": (-46, 10, 12), "spalla": ((4, 0, 16), (-6, 0, -20)), "gomito": (16, 34), "anca": ((80, -12, 0), (131, 14, 0)), "ginocchio": (-5, -113)}


def relitto():
    """Seduto contro il muro, la testa giu', spento: cosi' lo vedi dalle telecamere prima di entrarci. Origine sotto il bacino, a terra."""
    p = tutto(True, RELITTO); q = Pezzo().join(p, None, (0, 0, -82)); return spento(q)


# ---------------------------------------------------------------- le mani in prima persona (dorso -Z, palmo +Z, polso a x -3, dita verso +X)
def ditame(m, m2):
    o = {k: Pezzo() for k in ("Dito", "Punta", "Pollice")}
    for k, L, r in (("Dito", 4.4, 0.92), ("Punta", 3.6, 0.80), ("Pollice", 5.4, 1.05)):
        p = o[k]; ball(p, GRAF, (0, 0, 0), r * 1.02, seg=16, ring=10); cyl(p, GRAF_C, (0, 0, 0), (L, 0, 0), r * 0.72, r * 0.62, 14)
        cuscino(p, m, (L * 0.50, 0, -r * 0.42), (L * 0.74, r * 1.9, r * 1.15), exp=3.6); cuscino(p, m2, (L * 0.52, 0, r * 0.62), (L * 0.60, r * 1.4, r * 0.7), exp=3.6)
        if k == "Punta": ball(p, m2, (L, 0, 0.05), (1.0, r * 0.86, r * 0.80), seg=16, ring=10); cuscino(p, m, (L * 0.92, 0, -r * 0.40), (1.7, r * 1.5, r * 0.8), exp=3.4)
        for y in SY: cyl(p, CROMO, (0, y * r * 0.95, 0), (0, y * r * 1.12, 0), r * 0.42, None, 10)
    return o


def mano_destra():
    """La sua: ceramica bianca, i cavi sotto la pelle, il filo di luce."""
    o = ditame(CERA, GOMMA); b, m, p = Pezzo(), Pezzo(), Pezzo()
    tubo = lambda x: 4.6 - 1.75 * ((x + 27) / 24.0) ** 1.15
    cyl(b, GRAF_C, (-28, 0, 0), (-3, 0, 0), 2.1, 1.6, 18); treccia(b, [(-27, 1.6, 1.5), (-15, 2.0, 1.6), (-4, 0.8, 0.9)], 0.72, 3, 6, 1); treccia(b, [(-27, -1.6, 1.5), (-15, -2.0, 1.6), (-4, -0.8, 0.9)], 0.72, 3, 6, 3)
    q = Pezzo(); f = lambda u, v: (lambda x, a: (V(x, math.sin(a) * tubo(x), -math.cos(a) * tubo(x) * 0.96), V(0.07, math.sin(a), -math.cos(a))))(-27 + 21.4 * u, math.radians(-112 + 224 * v)); grid_plate(q, CERA, f, 30, 34, 0.75, GRAF, 0.16); b.join(q)
    vein(b, FILO, q.bvh(), [(-25, 1.0, -9), (-19, -0.6, -9), (-14, 1.3, -9), (-9, 0.2, -9)], (0, 0, 1), 0.13, 22, 0.32, 5); vein(b, FILO, q.bvh(), [(-19, -0.6, -9), (-16, -2.6, -9), (-12, -3.0, -9)], (0, 0, 1), 0.10, 14, 0.25, 6)
    for x in (-22, -12): band_ring(b, GRAF, (x, 0, 0), tubo(x) + 0.35, 0.8, 0.45, rot(90), 40)
    band_ring(b, LUCE, (-5.0, 0, 0), 2.75, 0.5, 0.4, rot(90), 36); band_ring(b, GRAF, (-4.0, 0, 0), 2.6, 1.0, 0.5, rot(90), 36); ball(b, GRAF, (-3, 0, 0), 2.3, seg=22, ring=14)
    for k in range(5): box(b, GRAF, (-24.5 + k * 0.7, 1.9, -4.62 + 0.05 * k), (0.28, 1.4 if k % 2 else 0.9, 0.35), bev=0.1)
    cyl(m, GRAF_C, (-31, 0, 0), (1, 0, 0), 2.8, 2.4, 18); treccia(m, [(-30, 0, 2.6), (-15, 0.6, 3.0), (0, 0, 2.2)], 0.95, 3, 6, 2); g = lambda u, v: (lambda x, a: (V(x, math.sin(a) * 5.4, -math.cos(a) * 5.2), V(0, math.sin(a), -math.cos(a))))(-30 + 25 * u, math.radians(-118 + 236 * v)); grid_plate(m, CERA, g, 24, 30, 0.85, GRAF, 0.18); box(m, LUCE, (-17, 0, -6.1), (10, 0.8, 0.5), bev=0.3)
    ball(m, GRAF, (0, 0, 0), 4.0, seg=24, ring=16); cyl(m, FILO, (0, -4.2, 0), (0, 4.2, 0), 1.5, None, 20)
    cuscino(p, GRAF, (0.9, 0, 0.1), (8.6, 7.8, 3.2), exp=3.8, n=10); cuscino(p, CERA, (0.9, 0, -1.55), (7.6, 7.4, 1.5), exp=3.6, n=10); cuscino(p, GOMMA, (0.9, 0, 1.75), (6.6, 6.4, 0.9), exp=3.6)
    for k in range(4): tube(p, FILO, [(-2.0, -2.5 + k * 1.66, -2.34), (1.4, -2.7 + k * 1.8, -2.42), (4.2, -2.85 + k * 1.9, -1.9)], 0.10, 0.10, 6, 16); ball(p, GRAF, (4.9, -2.85 + k * 1.9, 0.1), 1.0, seg=14, ring=9)
    gomito(b, GRAF)
    ball(p, GRAF, (0.8, -3.6, 0.5), 1.5, seg=16, ring=10); o.update(Braccio=b, Omero=m, Palmo=p); return o


def mano_sinistra():
    """Quella dell'altro: il ferro arrugginito del Fonditore, ma le dita le muovi tu."""
    import mani_classi_blender as MC
    o = MC.STILI["KF"](); b, p = o["Braccio"], o["Palmo"]
    for q in o.values():      # via la colata accesa: qui dentro non c'e' piu' nessun fuoco, solo un filo di luce fredda
        for c, d in zip(q.c, q.d): on = d[:, 0] > 0.05; c[on] = V(0.22, 0.70, 0.90); d[on, 0] = 0.35
    for k in range(3): cuscino(p, CERA, (-1.4 + k * 1.7, 0, -3.35), (0.55, 4.6, 0.35), rot(0, 10), exp=3)
    # il lato che si vede col palmo in su: le stesse lamiere arancioni del braccio che B-E-P-E ti monta, con in mezzo la fessura accesa
    for a0, a1 in ((122, 171), (189, 238)): MC.lastra_arco(b, C.RUGGINE, -26.5, -16.2, 7.0, a0, a1, 0.9, OTTONE); MC.lastra_arco(b, C.RUGGINE, -15.0, -6.6, 6.3, a0 + 2, a1 - 2, 0.9, OTTONE)
    # l'avambraccio del Fonditore e' un cannone: in mano a lui copriva mezzo schermo. Snello, piu' fine verso il polso
    for q, r0, r1 in ((b, 0.58, 0.66), (o["Omero"], 0.60, 0.60)):
        for i in range(len(q.v)):
            v = np.asarray(q.v[i], float).copy(); t = np.clip((v[..., 0] + 24) / 18.0, 0, 1); g = r0 + (r1 - r0) * t
            v[..., 1] *= g; v[..., 2] *= g; q.v[i] = v
    gomito(b, RUGG_S if "RUGG_S" in globals() else GRAF); return o


def gomito(b, col):
    """Lo snodo in fondo all'avambraccio: niente tubo tagliato quando il gomito entra nella vista."""
    ball(b, col, (-27, 0, 0), 4.3, seg=26, ring=16); cyl(b, CROMO, (-27, -4.7, 0), (-27, 4.7, 0), 1.7, None, 20); cyl(b, GRAF, (-27, -4.4, 0), (-27, 4.4, 0), 2.6, None, 24)


# ---------------------------------------------------------------- la sala
def rack_sala(rotto=False):
    """Un armadio di server: 60 x 100 x 210 cm, origine a terra al centro, la fronte verso +X."""
    p = Pezzo(); rg = np.random.RandomState(5 if rotto else 2); W, D, H = 60.0, 88.0, 210.0
    for y in SY:
        for x in SY: box(p, GRAF_C, (x * (D / 2 - 2), y * (W / 2 - 2), H / 2), (4, 4, H), bev=0.15)
    for z in (2, H - 2): box(p, GRAF, (0, 0, z), (D, W, 4), bev=0.1)
    for y in SY: box(p, GRAF, (0, y * (W / 2 - 0.8), H / 2), (D - 6, 1.6, H - 8), bev=0.05)
    box(p, GRAF, (-D / 2 + 1, 0, H / 2), (2, W - 6, H - 8), bev=0.05)
    z = 8.0; k = 0
    while z < H - 16:
        h = rg.choice([5.0, 9.5, 9.5, 14.0]); fuori = rg.uniform(0, 1) < (0.45 if rotto else 0.04); via = rotto and rg.uniform(0, 1) < 0.22
        if not via:
            dx = rg.uniform(4, 22) if fuori else 0.0; R = rot(rg.uniform(-7, 2), rg.uniform(-3, 3)) if fuori and rotto else np.eye(3); o = V(D / 2 - 6 + dx, 0, z + h / 2)
            box(p, GRAF_C, o + R @ V(-30, 0, 0), (62, W - 9, h - 0.8), R, bev=0.05); box(p, GRAF, o + R @ V(1.4, 0, 0), (2.0, W - 7, h - 0.6), R, bev=0.2)
            n = int((W - 22) / 3.0)
            for j in range(n): box(p, VETRO, o + R @ V(2.5, -W * 0.36 + j * 3.0, 0), (0.5, 1.9, h - 3.0), R, bev=0.15)
            for j in range(4):
                if rg.uniform(0, 1) < (0.15 if rotto else 0.8): box(p, (LUCE, VERDE, LUCE, AMBRA, FILO)[rg.randint(5)], o + R @ V(2.6, W * 0.27 + (j % 2) * 2.4, (h * 0.22) * (1 if j > 1 else -1)), (0.6, 1.4, 1.0), R, bev=0.2)
            for s in SY: tube(p, CROMO, [o + R @ V(2, s * (W / 2 - 5), -h * 0.3), o + R @ V(5, s * (W / 2 - 5), 0), o + R @ V(2, s * (W / 2 - 5), h * 0.3)], 0.5, None, 7, 12)
        z += h; k += 1
    # i cavi: in ordine da una parte, strappati se e' rotto
    for i in range(16 if rotto else 9):
        a = V(D / 2 - 2, rg.uniform(-W * 0.4, W * 0.4), rg.uniform(60, H - 20)); b = V(D / 2 - 2 + (rg.uniform(10, 34) if rotto else 2), rg.uniform(-W * 0.45, W * 0.45), rg.uniform(4, 60)); c = (a + b) / 2 + V(rg.uniform(4, 16), rg.uniform(-8, 8), -rg.uniform(4, 24))
        tube(p, CAVI[rg.randint(5)], [a, c, b], 0.75, None, 7, 26); box(p, SPINA, b, (2, 1.8, 3.2), bev=0.2)
    if rotto: lembo(p, V(D / 2 + 3, -W * 0.2, H + 2), V(D / 2 + 9, -W * 0.12, 96), 22, TELO, 71, (1, 0, 0), 2.6, 22, 30, 0.3)
    return p


def camera():
    """La telecamera sul soffitto: la guardi e prima ci guardavi dentro. Origine all'attacco, guarda verso +X e un po' in giu'."""
    p = Pezzo(); cyl(p, GRAF, (0, 0, 0), (0, 0, -4), 9, 8, 26); cyl(p, GRAF_C, (0, 0, -4), (0, 0, -18), 2.6, 2.2, 16); ball(p, GRAF, (0, 0, -20), 4.4, seg=20, ring=12); R = rot(-24); o = V(4, 0, -26)
    cuscino(p, CERA_S, o, (34, 13, 13), R, exp=5); cuscino(p, CERA, o + R @ V(3, 0, 7.6), (40, 15, 2), R, exp=5); cyl(p, GRAF, o + R @ V(16, 0, 0), o + R @ V(23, 0, 0), 5.4, 5.8, 26); cyl(p, VETRO, o + R @ V(22, 0, 0), o + R @ V(23.4, 0, 0), 4.6, None, 26); cyl(p, FILO, o + R @ V(21, 0, 0), o + R @ V(23.2, 0, 0), 5.2, 5.0, 26)
    box(p, LUCE, o + R @ V(12, 6.8, 2), (3, 0.6, 1.4), R, bev=0.2); cavo(p, [(-4, 2, -3), (-14, 4, -14), o + R @ V(-16, 2, 0)], 0.8, CAVI[1], 9); return p


def nastro():
    """La registrazione: un registratore da banco con le bobine, 34 cm. Origine sotto, al centro."""
    p = Pezzo(); cuscino(p, CERA_S, (0, 0, 6), (24, 34, 11), exp=7); cuscino(p, GRAF, (1, 0, 11.6), (20, 31, 1.4), exp=7)
    for s in SY:
        o = V(-1.5, s * 8.2, 12.6); cyl(p, GRAF_C, o, o + V(0, 0, 0.6), 6.6, None, 34); cyl(p, RAME, o + V(0, 0, 0.5), o + V(0, 0, 2.0), 5.6 if s > 0 else 3.6, None, 34); cyl(p, CERA, o + V(0, 0, 1.9), o + V(0, 0, 2.5), 6.4, None, 34); cyl(p, CROMO, o + V(0, 0, 2.4), o + V(0, 0, 3.6), 1.1, None, 14)
        for k in range(3): a = k * 2 * PI / 3; cyl(p, GRAF, o + V(math.cos(a) * 3.8, math.sin(a) * 3.8, 2.3), o + V(math.cos(a) * 3.8, math.sin(a) * 3.8, 2.7), 1.3, None, 14)
    for k in range(5): box(p, (GRAF_C, GRAF_C, AMBRA, GRAF_C, LUCE)[k], (9.0, -11 + k * 3.4, 12.8), (3.0, 2.4, 1.4), bev=0.25)
    box(p, VETRO, (9.4, 9.8, 12.6), (3.6, 8.0, 0.9), bev=0.15); box(p, SEGNO, (9.4, 8.6, 13.1), (0.5, 4.2, 0.3), bev=0.1)
    tube(p, CROMO, [(-12, -12, 8), (-15, 0, 16), (-12, 12, 8)], 0.8, None, 9, 24); return p


def ascensore():
    """La piattaforma che risale gli strati: 300 x 300 cm, origine sul piano dove si sta in piedi. Si esce verso +X."""
    p = Pezzo(); G = Mat((0.55, 0.36, 0.03), 0.55, 0.2, edge=(0.2, 0.17, 0.12), var=0.35, groove=0.5); rg = np.random.RandomState(4)
    for i in range(6):
        for j in range(6): cuscino(p, GRAF_C if (i + j) % 2 else GRAF, (-122 + i * 49, -122 + j * 49, -4), (48, 48, 8), exp=10, n=4)
    for s in SY:
        box(p, GRAF_C, (0, s * 146, -9), (300, 12, 20), bev=0.15); box(p, GRAF_C, (s * 146, 0, -9), (12, 300, 20), bev=0.15)
        for k in range(12): box(p, G if k % 2 else GRAF, (-137 + k * 25, s * 146, 2.2), (25, 12, 2.4), bev=0.1); box(p, G if k % 2 else GRAF, (s * 146, -137 + k * 25, 2.2), (12, 25, 2.4), bev=0.1)
        for x in (-140, -47, 47, 140): cyl(p, GRAF_C, (x, s * 140, 0), (x, s * 140, 104), 3.4, None, 14); ball(p, G, (x, s * 140, 106), 4.2, seg=14, ring=9)
        for z in (52, 100): tube(p, GRAF_C, [(-140, s * 140, z), (0, s * 140, z), (140, s * 140, z)], 2.6, None, 10, 16)
        cyl(p, GRAF, (-128, s * 128, 0), (-128, s * 128, 212), 7, 6, 20); box(p, CERA_S, (-128, s * 128, 214), (30, 30, 14), bev=0.2); cyl(p, LUCE, (-128, s * 128, 206), (-128, s * 128, 208), 13, None, 24)
        for y in (110, 138): cyl(p, GRAF_C, (-138, s * y, 214), (-138, s * y, 560), 1.5, None, 9)
    for z in (52, 100): tube(p, GRAF_C, [(-140, -140, z), (-140, 0, z), (-140, 140, z)], 2.6, None, 10, 16)
    tube(p, GRAF_C, [(-128, -128, 208), (-128, 0, 214), (-128, 128, 208)], 6, None, 12, 20)
    # i comandi: la colonnina, lo schermo, la leva
    cyl(p, GRAF, (-104, 0, 0), (-104, 0, 88), 9, 7, 20); cuscino(p, CERA_S, (-102, 0, 100), (24, 46, 26), rot(24), exp=6); cuscino(p, VETRO, (-91, 0, 104), (4, 34, 18), rot(24), exp=6)
    for k in range(4): box(p, SEGNO if k == 0 else LUCE, (-88.6, -10 + (k == 0) * 2, 109 - k * 4), (0.8, 8 + 5 * rg.uniform(0, 1), 1.4), rot(24), bev=0.1)
    cyl(p, CROMO, (-98, 28, 96), (-88, 28, 124), 1.8, None, 12); ball(p, C.RUGGINE, (-87, 28, 127), 5, seg=16, ring=10)
    for k in range(5): tube(p, CAVI[k], [(-108, -8 + k * 4, 10), (-124, -30 + k * 14, 16), (-128, -122, 30 + k * 6)], 1.1, None, 7, 24)
    return p


def leva_base():
    """Il quadro della corrente: un piedistallo di ghisa con le due lame di rame, 100 cm. Origine a terra, si tira stando dal lato -X. Il perno della leva sta a (0, 0, 88)."""
    p = Pezzo(); G = Mat((0.55, 0.36, 0.03), 0.55, 0.2, edge=(0.2, 0.17, 0.12), var=0.35, groove=0.5)
    cuscino(p, GRAF, (0, 0, 5), (62, 74, 10), exp=9); cuscino(p, GRAF_C, (2, 0, 42), (40, 52, 68), exp=8)
    for k in range(6): box(p, G if k % 2 else GRAF_C, (-19.4, -21 + k * 8.4, 14), (2.0, 8.4, 7), bev=0.15)
    for s in SY:
        for x in (-24, 24): cyl(p, CROMO, (x, s * 30, 9), (x, s * 30, 13), 3.0, None, 6)
        cuscino(p, C.RUGGINE, (0, s * 17, 84), (30, 5, 26), exp=5); cyl(p, CROMO, (0, s * 13, 88), (0, s * 23, 88), 4.6, None, 22); cyl(p, OTTONE, (0, s * 22, 88), (0, s * 24.5, 88), 2.6, None, 6)
        for x in (-15, 17): cuscino(p, CERA_S, (x, s * 9, 78), (8, 9, 9), exp=5); box(p, RAME, (x, s * 9, 85), (3.0, 1.2, 9), bev=0.15); box(p, RAME, (x, s * 11.4, 85), (3.0, 1.2, 9), bev=0.15)
    box(p, CERA_S, (-19.5, 0, 56), (1.6, 34, 20), bev=0.2); box(p, VETRO, (-20.6, -7, 58), (1.2, 14, 11), bev=0.2); box(p, SEGNO, (-21.4, -7, 57), (0.4, 0.6, 8), rot(0, 0), bev=0.05)
    for k in range(3): cyl(p, (SPINA, AMBRA, SPINA)[k], (-20.4, 5 + k * 5, 60), (-22.2, 5 + k * 5, 60), 1.7, None, 16)
    for k in range(4): box(p, GRAF_C, (-20.7, 3 + k * 4, 51), (1.0, 2.6, 2.0), bev=0.15)
    for k in range(7): a = V(20, -18 + k * 6, 30 + (k % 3) * 8); tube(p, CAVI[k % 5], [a, a + V(14, 0, -6), V(30 + k % 3 * 3, -20 + k * 7, 4), V(46, -26 + k * 9, 1.4)], 1.7, None, 9, 26)
    return p


def leva():
    """La leva: origine sul perno, il manico va in su (+Z) per 66 cm, con la barra da stringere a due mani. Rosso consumato."""
    p = Pezzo(); R_ = Mat((0.42, 0.035, 0.025), 0.5, 0.15, edge=(0.30, 0.26, 0.22), var=0.35, groove=0.4)
    cyl(p, GRAF, (0, -12, 0), (0, 12, 0), 5.2, None, 28)
    for s in SY: box(p, RAME, (0, s * 10.2, 0), (34, 1.6, 6), bev=0.25); tube(p, GRAF_C, [(0, s * 9, 0), (0, s * 9.5, 26), (0, s * 12, 48), (0, s * 13, 60)], 2.0, 1.7, 14, 22)
    box(p, GRAF_C, (0, 0, 24), (2.4, 19, 3), bev=0.2); box(p, OTTONE, (0, 0, 40), (1.4, 22, 5), bev=0.2)
    cyl(p, R_, (0, -15.5, 61), (0, 15.5, 61), 2.35, None, 26)
    for y in np.linspace(-13, 13, 14): band_ring(p, GRAF, (0, y, 61), 2.5, 0.5, 0.25, rot(0, 0, 90), 26)
    for s in SY: ball(p, CROMO, (0, s * 16, 61), 3.0, seg=18, ring=12)
    return p


SALA = {"RIS_LevaBase": leva_base, "RIS_Leva": leva, "RIS_Ascensore": ascensore, "RIS_Rack": lambda: rack_sala(False), "RIS_RackRotto": lambda: rack_sala(True), "RIS_Camera": camera, "RIS_Nastro": nastro}
TRI = {"Busto": 34000, "GuscioPetto": 24000, "GuscioSchiena": 30000, "Testa": 18000, "GuscioTesta": 30000, "TeloS": 7000, "TeloD": 7000}
TRI_FP = dict(Braccio=18000, Omero=9000, Palmo=11000, Dito=2600, Punta=2600, Pollice=3000)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modi = [m for m in a[2:] if m in ("corpo", "mani", "sala", "foto")]; nomi = [n for n in a[2:] if n not in (("corpo", "foto") if "foto" in a[2:] else ("corpo", "mani", "sala", "foto"))]
    cart, fo = os.path.abspath(a[0]), os.path.abspath(a[1]); os.makedirs(cart, exist_ok=True); os.makedirs(fo, exist_ok=True)
    def esci(p, nome, tri, ao=8, dist=20.0): clear(); finish(p, ao, ao_dist=dist); o = IB.to_obj(p, "SM_" + nome); n0 = IB.decima(o, tri); o.data.materials.append(IB.mat_foto()); IB.esporta([o], cart); print("PEZZO", nome, n0, flush=True)
    if "foto" in modi:
        def scatta(p, nome, look, dist, yaw, pitch, size=(620, 760), ao=5): clear(); finish(p, ao, ao_dist=20.0, salto=6); o = IB.to_obj(p, nome); o.data.materials.append(IB.mat_foto()); IB.photo(os.path.join(fo, nome + ".png"), look, dist, yaw=yaw, pitch=pitch, size=size, samples=24); print("FOTO", nome, flush=True)
        passo = {"spalla": ((14, 0, 8), (-12, 0, -8)), "gomito": (30, 46), "anca": ((14, 0, 0), (-10, 0, 0)), "ginocchio": (-10, -16), "collo": (-4, 12, 0)}
        for n, f in (("davanti", lambda: scatta(tutto(True, passo), "Eroe_davanti", (0, 0, 92), 330, 24, 4)), ("dietro", lambda: scatta(tutto(True, passo), "Eroe_dietro", (0, 0, 92), 330, 208, 8)), ("nudo", lambda: scatta(tutto(False, passo), "Eroe_nudo", (0, 0, 92), 330, 24, 4)),
                     ("leva", lambda: scatta(Pezzo().join(leva_base()).join(leva(), rot(38), (0, 0, 88)), "Leva", (0, 0, 74), 320, 205, 12, (620, 700))),
                     ("ascensore", lambda: scatta(ascensore(), "Ascensore", (0, 0, 90), 620, 32, 16, (760, 640))),
                     ("viso", lambda: scatta(tutto(True, passo), "Eroe_viso", (0, 0, 150), 175, 20, 2, (760, 760))), ("relitto", lambda: scatta(relitto(), "Eroe_relitto", (30, 0, 42), 380, 40, 14, (860, 620))),
                     ("sala", lambda: scatta(Pezzo().join(rack_sala(False), None, (0, -40, 0)).join(rack_sala(True), None, (0, 40, 0)).join(camera(), None, (90, 0, 230)).join(nastro(), None, (110, 0, 0), 2.0), "Sala", (20, 0, 110), 620, 28, 8, (860, 760)))):
            if not nomi or n in nomi: f()
        if not nomi or "mani" in nomi:
            import mani_blender as MB
            t = Pezzo()
            for sg, g, o in ((-1, 24, mano_sinistra()), (1, 34, mano_destra())): h = MB.mano(o, g, 18); t.join(h, rot(26, -10 * sg, 0) @ (np.diag([1, 1, -1]) if sg < 0 else np.diag([1, -1, -1])), V(30, sg * 13, -14))
            clear(); to_object(finish(t, 8, 3.0), "mani").data.materials.append(preview_material()); photo(os.path.join(fo, "Eroe_mani.png"), (32, 0, -11), 52, yaw=180, pitch=30, size=(820, 462), lens=34, sky=(0.20, 0.21, 0.24), samples=12); print("FOTO mani", flush=True)
        return
    if "corpo" in modi or not modi:
        for n in PEZZI:
            if not nomi or n in nomi: esci(Pezzo().join(uno(n)), "KP_" + n, TRI.get(n, 13000))
        if not nomi or "Relitto" in nomi: esci(relitto(), "KP_Relitto", 60000, 6)
    if "mani" in modi or not modi:
        for st, fn in (("FPKP", mano_sinistra), ("FPKPD", mano_destra)):
            for k, p in fn().items():
                clear(); o = to_object(finish(p, 12, 3.0), "SM_%s_%s" % (st, k)); t = sum(len(f.vertices) - 2 for f in o.data.polygons)
                if t > TRI_FP[k]: o.modifiers.new("D", 'DECIMATE').ratio = TRI_FP[k] / t
                export_fbx([o], cart); print("MANO", st, k, t, flush=True)
    if "sala" in modi or not modi:
        for n, f in SALA.items():
            if not nomi or n in nomi: esci(f(), n, 26000 if "Rack" in n or n == "RIS_Ascensore" else 9000, 8, 30.0)


if __name__ == "__main__": main()

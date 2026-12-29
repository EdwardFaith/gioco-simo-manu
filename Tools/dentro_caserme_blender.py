# EYE IN THE SKY - (Claude di Manu) DENTRO LE CASERME: ogni fazione la sua vita (chiesto da Manu il 28/12).
#   V (Fnord)   il nido:             Uova, Regina (l'uovo gigante), Bozzolo (appeso), Nido
#   O (Fedeli)  la sala di preghiera: Altare, Banco, Candeliere, Fonte, Turibolo (appeso)
#   R (Seguaci) l'officina:          BancoLavoro, Culla (il robot smontato), Braccio (il saldatore), Motore (appeso), Ricarica
# Modelli lisci, misure vere in cm; le mezze misure in voxel stanno in Terra/EyeBarracksPlan.cpp (GPropSizes). Davanti = +X, origine a terra
# in mezzo; gli appesi hanno l'origine nel gancio. Diventano /Game/Modelli/SM_ARR_<stile>_<nome>.
# Uso: blender -b --factory-startup --python Tools/dentro_caserme_blender.py -- foto|fbx <cartella> [nomi]
#      poi Tools/materiale_vero.py con EYE_NOMAT=1 EYE_FBX=<cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
from mathutils import noise

S = (1, -1)
rng = np.random.RandomState(11)
def B(p, m, x, y, z, sx, sy, sz, R=None, bev=0.12): box(p, m, (x, y, z + sz / 2), (sx, sy, sz), R, bev)
def giro(n, r, z, da=0.0): return [V(math.cos(i / n * 2 * PI + da) * r, math.sin(i / n * 2 * PI + da) * r, z) for i in range(n)]
def anello(p, m, c, r, t, asse="z", seg=8):
    c = V(*c); f = {"z": lambda a: V(math.cos(a), math.sin(a), 0), "x": lambda a: V(0, math.cos(a), math.sin(a)), "y": lambda a: V(math.cos(a), 0, math.sin(a))}[asse]
    ring_tube(p, m, [c + f(i / 40 * 2 * PI) * r for i in range(40)], t, seg)

# ------------------------------------------------------------------ I FNORD
GUSCIO = Mat((0.155, 0.135, 0.062), 0.28, 0.0, edge=(0.34, 0.30, 0.16), var=0.45, groove=0.6)
GUSCIO2 = Mat((0.105, 0.125, 0.050), 0.25, 0.0, edge=(0.26, 0.32, 0.13), var=0.45, groove=0.6)
VENA = Mat((0.20, 0.060, 0.040), 0.30, 0.0, var=0.3)
DENTRO = Mat((0.35, 1.0, 0.20), 0.3, glow=0.62)
CARNE = Mat((0.24, 0.075, 0.060), 0.22, 0.0, edge=(0.42, 0.18, 0.14), var=0.4, groove=0.7)
SETA = Mat((0.46, 0.44, 0.36), 0.75, 0.0, edge=(0.66, 0.64, 0.54), var=0.25)
OSSO = Mat((0.42, 0.37, 0.26), 0.6, 0.0, edge=(0.66, 0.60, 0.46), var=0.35, groove=0.6)
CHITINA = Mat((0.045, 0.055, 0.032), 0.30, 0.1, edge=(0.16, 0.19, 0.10), var=0.4, groove=0.6)
BAVA = Mat((0.20, 0.26, 0.10), 0.08, 0.0, var=0.3)


def uovo(p, c, r, h, aperto=0.0, mat=GUSCIO, seme=0):
    """Un uovo di cuoio: bitorzoli, vene che salgono, la bocca a croce in cima (aperta: si vede la luce)."""
    c = V(*c); q = Vector((seme * 3.1, seme * 1.7, 0))
    def f(u): return 1.0 + 0.055 * noise.noise(Vector(u) * 2.3 + q) + 0.022 * noise.noise(Vector(u) * 7.0 + q) - 0.10 * max(0, u[2]) ** 3 * (1 - aperto)
    ball(p, mat, c + V(0, 0, h * 0.48), (r, r, h * 0.52), seg=34, ring=24, disp=f)
    for i in range(7):
        a = i * 0.9 + seme; P = []
        for k in range(9):
            e = -1.25 + 2.55 * k / 8; b = a + 0.32 * math.sin(k * 1.3 + seme + i); d = V(math.cos(e) * math.cos(b), math.cos(e) * math.sin(b), math.sin(e)); P.append(c + V(0, 0, h * 0.48) + d * f(d) * V(r, r, h * 0.52) * 1.005)
        tube(p, VENA, P, r * 0.045, r * 0.018, 6, 24)
    top = c + V(0, 0, h * 0.965)
    if aperto > 0:
        ball(p, DENTRO, top - V(0, 0, h * 0.03), (r * 0.34, r * 0.34, h * 0.05), seg=18, ring=10)
        for i in range(4):
            a = i * PI / 2 + 0.4 + seme; d = V(math.cos(a), math.sin(a), 0); t = V(-d[1], d[0], 0)
            def petalo(u, v, d=d, t=t):
                w = (1 - u) ** 0.6 * r * 0.36; s = 2 * v - 1; return top + d * r * (0.26 + 0.62 * aperto * u) + t * w * s + V(0, 0, h * (0.02 + 0.17 * math.sin(u * 2.0) * (1.15 - aperto) - 0.05 * u * u * aperto)), unit(V(0, 0, 1) - d * 0.8)
            grid_plate(p, CARNE, petalo, 9, 7, r * 0.07)
    else:
        for i in range(4): a = i * PI / 2 + 0.4 + seme; tube(p, CARNE, [top + V(0, 0, h * 0.0), top + V(math.cos(a) * r * 0.22, math.sin(a) * r * 0.22, -h * 0.004), top + V(math.cos(a) * r * 0.46, math.sin(a) * r * 0.46, -h * 0.06)], r * 0.07, r * 0.03, 8)


def tappeto(p, r, n=16, alto=14):
    """La carne del nido per terra: radici, bava, una cupola bassa irregolare."""
    ball(p, CARNE, (0, 0, -2), (r * 0.92, r * 0.92, alto), seg=36, ring=12, disp=lambda u: 1 + 0.16 * noise.noise(Vector(u) * 2.6))
    for i in range(n):
        a = i / n * 2 * PI + rng.uniform(-0.15, 0.15); L = r * rng.uniform(0.95, 1.12)
        tube(p, CARNE if i % 3 else CHITINA, [V(math.cos(a) * r * 0.35, math.sin(a) * r * 0.35, alto * 0.8), V(math.cos(a + 0.1) * r * 0.7, math.sin(a + 0.1) * r * 0.7, alto * 0.62), V(math.cos(a - 0.1) * L, math.sin(a - 0.1) * L, 1.0)], r * 0.07, r * 0.02, 8)
    for i in range(6): a = rng.uniform(0, 6.28); ball(p, BAVA, (math.cos(a) * r * 0.75, math.sin(a) * r * 0.75, 3), (r * 0.12, r * 0.10, 4), seg=14, ring=8)


def fili(p, dove, n, r=0.6):
    for i in range(n): a, b = dove(i); m = (a + b) / 2 - V(0, 0, np.linalg.norm(b - a) * 0.12); tube(p, SETA, [a, m, b], r, r * 0.7, 5, 10)


def Uova():
    p = Pezzo(); tappeto(p, 66)
    for i, (x, y, r, h, ap) in enumerate(((4, -6, 25, 104, 0.75), (-34, 18, 20, 78, 0.0), (32, 26, 19, 72, 0.0), (-26, -36, 18, 66, 0.0), (36, -30, 16, 56, 0.6), (4, 46, 14, 46, 0.0), (-52, -8, 12, 38, 0.0))): uovo(p, (x, y, 6), r, h, ap, GUSCIO if i % 2 else GUSCIO2, i)
    P = [V(4, -6, 60), V(-34, 18, 48), V(32, 26, 44), V(-26, -36, 40), V(36, -30, 34), V(4, 46, 28)]
    fili(p, lambda i: (P[i % 6] + rng.normal(size=3) * 9, P[(i * 5 + 1) % 6] + rng.normal(size=3) * 9), 12); return p


def Regina():
    """L'uovo gigante, stretto fra costole d'osso; dentro qualcosa si muove (la luce)."""
    p = Pezzo(); tappeto(p, 82, 20, 20); uovo(p, (0, 0, 8), 50, 196, 0.9, GUSCIO2, 3)
    for i in range(7):
        a = i / 7 * 2 * PI + 0.2; d = V(math.cos(a), math.sin(a), 0)
        tube(p, OSSO, [d * 76 + V(0, 0, 0), d * 80 + V(0, 0, 60), d * 62 + V(0, 0, 130), d * 30 + V(0, 0, 178)], 7.5, 1.6, 12, 26, ridges=9, depth=0.18)
        for k in range(3): z = 40 + 38 * k; ball(p, DENTRO, d * (50.5 - 0.0016 * (z - 90) ** 2) + V(0, 0, z + 8), (3.6, 3.6, 5.0), seg=12, ring=8)
    fili(p, lambda i: (V(math.cos(i * 0.9) * 78, math.sin(i * 0.9) * 78, 50 + (i % 4) * 14), V(math.cos(i * 0.9 + 0.9) * 78, math.sin(i * 0.9 + 0.9) * 78, 42 + (i % 3) * 18)), 16, 0.8); return p


def Bozzolo():
    """Appeso: una preda avvolta nella seta (si indovina la forma), i fili che salgono al soffitto."""
    p = Pezzo(); z = -150
    P = [V(0, 0, z + 98), V(2, 0, z + 74), V(3, 0, z + 40), V(-2, 1, z), V(-1, 0, z - 44), V(1, 0, z - 80)]
    loft(p, SETA, spline(P, 34), np.interp(np.linspace(0, 1, 34), [0, 0.10, 0.20, 0.30, 0.45, 0.62, 0.82, 1], [3, 14, 13, 24, 25, 20, 14, 3]), (1, 0, 0), 30, disp=lambda u, th: 1 + 0.05 * np.sin(th * 2 + u * 46) + 0.05 * np.sin(-th * 3 + u * 60) + 0.03 * np.sin(th * 9))
    for i in range(13):
        zc = z + 80 - i * 12.5; r = np.interp(i, [0, 1, 2, 4, 8, 12], [14, 15, 23, 26, 21, 9]); t = 0.5 * math.sin(i * 2.1); ring_tube(p, SETA, [V(math.cos(a) * r, math.sin(a) * r, zc + math.sin(a + i) * 6 * (1 + t)) for a in np.linspace(0, 2 * PI, 30)[:-1]], 1.1, 6)
    for i in range(9): a = i * 0.698; tube(p, SETA, [V(math.cos(a) * 9, math.sin(a) * 9, z + 84), V(math.cos(a) * 12, math.sin(a) * 12, -30), V(math.cos(a) * 34, math.sin(a) * 34, 0)], 1.3, 0.7, 6)
    for i in range(5): a = i * 1.3; tube(p, SETA, [V(math.cos(a) * 6, math.sin(a) * 6, z - 76), V(math.cos(a) * 9, math.sin(a) * 9, z - 96), V(math.cos(a) * 7, math.sin(a) * 7, z - 104 - 8 * (i % 3))], 1.2, 0.3, 5)
    ball(p, CHITINA, (22, 6, z + 26), (6, 5, 10), seg=12, ring=8); return p     # una mano che spunta


def Nido():
    """Il nido dove dormono: un anello di radici e ossa intrecciate, dentro muschio, seta e uova piccole."""
    p = Pezzo(); el = V(1.28, 0.92, 1)
    ball(p, CARNE, (0, 0, 4), (92, 66, 20), seg=34, ring=12, disp=lambda u: 1 + 0.12 * noise.noise(Vector(u) * 3)); ball(p, SETA, (0, 0, 16), (72, 48, 13), seg=30, ring=12, disp=lambda u: 1 + 0.10 * noise.noise(Vector(u) * 5))
    for k in range(26):
        a0 = k * 0.74; m = (OSSO, CHITINA, CARNE, CHITINA)[k % 4]; P = []
        for j in range(7): a = a0 + j * 0.34; r = 70 + 8 * math.sin(j * 1.7 + k); P.append(V(math.cos(a) * r, math.sin(a) * r, 8 + (k % 7) * 6.5 + 7 * math.sin(j * 1.1 + k * 2.0)) * el)
        tube(p, m, P, 5.6 if k % 3 else 4.0, 2.0, 8, 24)
    for k in range(11): a = k * 0.571; d = V(math.cos(a), math.sin(a), 0) * el; tube(p, OSSO, [d * 72 + V(0, 0, 30), d * 82 + V(0, 0, 62), d * 74 + V(0, 0, 88)], 4.5, 0.6, 8)
    for i, (x, y, r, h) in enumerate(((-46, 14, 13, 40), (-34, -18, 12, 36), (-60, -10, 10, 30))): uovo(p, (x, y, 14), r, h, 0.5 if i == 1 else 0.0, GUSCIO, i + 9)
    return p


# ------------------------------------------------------------------ I FEDELI
MARMO = Mat((0.62, 0.59, 0.52), 0.32, 0.0, edge=(0.78, 0.75, 0.68), var=0.16, groove=0.4)
MARMO2 = Mat((0.30, 0.27, 0.23), 0.28, 0.0, edge=(0.46, 0.42, 0.36), var=0.3)
ORO = Mat((0.62, 0.40, 0.10), 0.24, 0.95, edge=(0.90, 0.68, 0.28), var=0.25)
NOCE = Mat((0.115, 0.055, 0.024), 0.42, 0.0, edge=(0.24, 0.13, 0.06), var=0.4, groove=0.6)
LINO = Mat((0.66, 0.62, 0.52), 0.9, 0.0, var=0.12)
PORPORA = Mat((0.26, 0.020, 0.034), 0.85, 0.0, edge=(0.40, 0.05, 0.06), var=0.25)
CERA = Mat((0.72, 0.66, 0.50), 0.5, 0.0, var=0.12)
FIAMMA = Mat((1.0, 0.62, 0.20), 0.3, glow=0.95)
LUME = Mat((1.0, 0.80, 0.42), 0.3, glow=0.60)
CARTA = Mat((0.70, 0.62, 0.44), 0.9)
SCURO = Mat((0.02, 0.015, 0.012), 0.5)


def candela(p, x, y, z, h=16, r=2.6):
    cyl(p, CERA, (x, y, z), (x, y, z + h), r, r * 0.92, 12, 0.1)
    for i in range(4): a = i * 1.9 + x; tube(p, CERA, [V(x + math.cos(a) * r, y + math.sin(a) * r, z + h - 1), V(x + math.cos(a) * r * 1.12, y + math.sin(a) * r * 1.12, z + h * (0.7 - 0.12 * i))], r * 0.24, r * 0.32, 5)
    ball(p, FIAMMA, (x, y, z + h + r * 1.9), (r * 0.62, r * 0.62, r * 1.7), seg=10, ring=8, disp=lambda u: 1 - 0.45 * max(0, u[2]) ** 2)


def occhio(p, c, r):
    """Il sole con l'occhio, verso +X."""
    c = V(*c)
    for i in range(24):
        a = i / 24 * 2 * PI; L = r * (2.1 if i % 2 == 0 else 1.6); d = V(0, math.cos(a), math.sin(a)); t = V(0, -math.sin(a), math.cos(a))
        def raggio(u, v, d=d, t=t, L=L, i=i): return c + d * (r * 1.02 + (L - r) * u) + t * (r * 0.10 * (1 - u) * (2 * v - 1)) + t * (0 if i % 2 == 0 else r * 0.05 * math.sin(u * 7)), V(1, 0, 0)
        for s in (1, -1): grid_plate(p, ORO, lambda u, v, s=s, f=raggio: (f(u, v)[0], V(s, 0, 0)), 8, 3, 1.6)
    anello(p, ORO, c, r, r * 0.10, "x"); anello(p, ORO, c, r * 1.02, r * 0.05, "x"); ball(p, MARMO, c, (r * 0.34, r * 0.86, r * 0.86), seg=30, ring=20); ball(p, LUME, c + V(r * 0.20, 0, 0), (r * 0.24, r * 0.42, r * 0.42), seg=24, ring=14); ball(p, SCURO, c + V(r * 0.36, 0, 0), (r * 0.12, r * 0.10, r * 0.34), seg=16, ring=10)


def Altare():
    # 130 x 270 x 250
    p = Pezzo()
    for k, (a, b) in enumerate(((128, 268), (108, 244))): B(p, MARMO2 if k else MARMO, 0, 0, k * 10, a, b, 10, bev=0.08)
    B(p, MARMO, -14, 0, 20, 62, 190, 62, bev=0.05); B(p, ORO, -14, 0, 20, 66, 194, 5); B(p, MARMO, -14, 0, 82, 76, 210, 10, bev=0.1); B(p, ORO, -14, 0, 79, 72, 204, 4)
    for y in (-72, -36, 0, 36, 72):   # le nicchie dell'arca
        cyl(p, ORO, (18, y - 14, 26), (18, y - 14, 70), 2.4, 2.4, 12); cyl(p, ORO, (18, y + 14, 26), (18, y + 14, 70), 2.4, 2.4, 12); tube(p, ORO, [V(18, y - 14, 70), V(18, y - 8, 76), V(18, y, 78), V(18, y + 8, 76), V(18, y + 14, 70)], 1.8, 1.8, 8)
        ball(p, MARMO, (17.5, y, 44), (5, 7, 17), seg=16, ring=12); ball(p, MARMO, (18.5, y, 65), (4.4, 4.2, 5.2), seg=14, ring=10); anello(p, ORO, (16, y, 67), 6.6, 0.7, "x")
    def telo(u, v):   # la tovaglia ricamata che scende davanti
        y = (2 * u - 1) * 40; d = v * 60; x = (24.6 + 1.3 * math.sin(u * 26) * v) if d > 26 else 24.6 - 26 + d; z = 93.2 if d <= 26 else 93.2 - (d - 26); return V(x, y, z), (V(0, 0, 1) if d <= 26 else V(1, 0, 0))
    grid_plate(p, PORPORA, telo, 34, 26, 0.9, trim=ORO, trim_r=1.0); B(p, LINO, -14, 0, 92, 66, 176, 1.6)
    B(p, NOCE, -10, 0, 94, 26, 40, 4, rot(-14)); [box(p, CARTA, (-9, s * 9.5, 101.5), (24, 18.5, 4), rot(-14, 0, s * -7), 0.3) for s in S]; tube(p, PORPORA, [V(-2, 0, 104), V(9, 1, 101), V(16, 2, 95)], 1.0, 1.0, 5)
    for s in S:
        for i, y in enumerate((34, 50, 68, 84)): cyl(p, ORO, (-26, s * y, 93), (-26, s * y, 97 + i * 5), 4.4, 2.0, 14); candela(p, -26, s * y, 97 + i * 5, 20 - 2 * i, 2.4)
        cyl(p, ORO, (2, s * 60, 93), (2, s * 60, 99), 6, 3, 16); ball(p, ORO, (2, s * 60, 106), (7, 7, 8), seg=18, ring=12)
        cyl(p, MARMO, (-40, s * 92, 20), (-40, s * 92, 196), 8, 7, 22); cyl(p, ORO, (-40, s * 92, 20), (-40, s * 92, 28), 11, 9, 22); cyl(p, ORO, (-40, s * 92, 190), (-40, s * 92, 202), 8, 13, 22); ball(p, ORO, (-40, s * 92, 210), (8, 8, 9), seg=18, ring=12); ball(p, LUME, (-40, s * 92, 222), (4.5, 4.5, 6.5), seg=12, ring=8)
        for i in range(8):   # le ali di marmo che abbracciano il sole
            a = math.radians(6 + i * 13); L = 82 - i * 4; tube(p, MARMO if i % 2 else ORO, [V(-44, s * 20, 122), V(-48, s * (20 + math.cos(a) * L * 0.6), 122 + math.sin(a) * L * 0.62), V(-44, s * (18 + math.cos(a) * L), 116 + math.sin(a) * L * 1.12)], 5.5, 1.0, 9, 18)
    occhio(p, (-38, 0, 172), 34); return p


def Banco():
    # 95 x 230 x 100: la panca con l'inginocchiatoio e i libri
    p = Pezzo()
    for s in S:
        def fianco(u, v, s=s):
            z = 98 * u; x0 = -40 + 4 * math.sin(u * 3); x1 = -20 + 26 * math.exp(-((z - 40) / 26) ** 2) + 5 * math.sin(u * 9); return V(x0 + (x1 - x0) * v, s * 108, z), V(0, s, 0)
        for t in (1, -1): grid_plate(p, NOCE, lambda u, v, t=t, f=fianco: (f(u, v)[0] + V(0, t * 1.5, 0), V(0, t, 0)), 26, 8, 3.0)
        ball(p, NOCE, (-32, s * 108, 101), (6, 5, 6), seg=14, ring=10); cyl(p, ORO, (-26, s * 110, 66), (-26, s * 114, 66), 7, 7, 20); B(p, NOCE, 26, s * 86, 0, 30, 6, 18)
    B(p, NOCE, -14, 0, 40, 38, 214, 5, bev=0.3); box(p, NOCE, (-33, 0, 70), (4, 214, 46), rot(-8), 0.2); B(p, NOCE, -36, 0, 92, 8, 218, 6, bev=0.3); B(p, NOCE, -30, 0, 8, 6, 212, 8)
    for i in range(5): box(p, NOCE, (-30.4, -84 + 42 * i, 70), (2.4, 34, 34), rot(-8), 0.2)
    cuscino(p, PORPORA, (26, 0, 21), (24, 170, 8), exp=5.0); cuscino(p, PORPORA, (-13, 0, 47.5), (32, 206, 5), exp=5.0)
    B(p, NOCE, -44, 0, 80, 12, 206, 3); [(box(p, (PORPORA, SCURO, NOCE)[i % 3], (-45, y, 85), (9, 13, 5), rot(0, 0, 0), 0.2)) for i, y in enumerate((-78, -30, 24, 70))]; candela(p, -45, 98, 83, 9, 2.0); return p


def Candeliere():
    # 70 x 70 x 215: il candelabro da terra a undici fiamme
    p = Pezzo()
    for i in range(3): a = i * 2.094; tube(p, ORO, [V(0, 0, 24), V(math.cos(a) * 18, math.sin(a) * 18, 20), V(math.cos(a) * 26, math.sin(a) * 26, 4), V(math.cos(a) * 33, math.sin(a) * 33, 3)], 4.0, 3.0, 10, 18); ball(p, ORO, (math.cos(a) * 32, math.sin(a) * 32, 4), (5, 5, 4), seg=12, ring=8)
    cyl(p, ORO, (0, 0, 14), (0, 0, 170), 3.2, 2.2, 16)
    for z, r in ((26, 9), (60, 5), (66, 7), (72, 5), (120, 5), (126, 7.5), (132, 5), (168, 7)): ball(p, ORO, (0, 0, z), (r, r, r * 0.7), seg=18, ring=10)
    for piano, (z, R, n) in enumerate(((128, 32, 6), (160, 18, 4))):
        for i in range(n):
            a = i / n * 2 * PI + piano * 0.4; d = V(math.cos(a), math.sin(a), 0); tube(p, ORO, [V(0, 0, z), d * R * 0.5 + V(0, 0, z - 14), d * R * 0.95 + V(0, 0, z - 6), d * R + V(0, 0, z + 8)], 2.0, 1.5, 8, 16); e = d * R + V(0, 0, z + 8); cyl(p, ORO, e, e + V(0, 0, 2), 5.4, 6.4, 16); candela(p, e[0], e[1], e[2] + 2, 13, 2.2)
    cyl(p, ORO, (0, 0, 170), (0, 0, 173), 6, 7.5, 18); candela(p, 0, 0, 173, 20, 3.0); return p


def Fonte():
    # 100 x 100 x 120: la vasca con la luce liquida
    p = Pezzo(); cyl(p, MARMO, (0, 0, 0), (0, 0, 10), 46, 44, 8); cyl(p, MARMO2, (0, 0, 10), (0, 0, 16), 36, 32, 8)
    loft(p, MARMO, [V(0, 0, z) for z in (14, 20, 40, 60, 70, 80, 92, 98)], [24, 15, 11, 13, 20, 40, 47, 46], (1, 0, 0), 40, disp=lambda u, th: 1 + 0.05 * np.cos(th * 10) * (1 if u < 0.8 else 0)); anello(p, ORO, (0, 0, 97), 45, 3.2); cyl(p, LUME, (0, 0, 95), (0, 0, 99), 40, 40, 36, 0.02)
    for i in range(4):
        a = i * PI / 2 + 0.4; d = V(math.cos(a), math.sin(a), 0); ball(p, MARMO, d * 21 + V(0, 0, 44), (6, 6, 20), seg=16, ring=12); ball(p, MARMO, d * 22 + V(0, 0, 68), (5, 5, 6), seg=14, ring=10); anello(p, ORO, d * 22 + V(0, 0, 77), 6, 0.8)
        for s in S: b = a + s * 0.42; tube(p, ORO, [d * 20 + V(0, 0, 56), V(math.cos(b) * 28, math.sin(b) * 28, 62), V(math.cos(b) * 29, math.sin(b) * 29, 36)], 4.0, 0.8, 8)
    return p


def Turibolo():
    # appeso: l'incensiere d'oro con le catene
    p = Pezzo(); z = -190
    for i in range(3):
        a = i * 2.094; d = V(math.cos(a), math.sin(a), 0)
        for k in range(26): t = k / 25; c = d * (17 * (1 - t) ** 1.3 + 0.6) + V(0, 0, z + 12 + (178) * t); ring_tube(p, ORO, [c + (d if k % 2 else V(-d[1], d[0], 0)) * math.cos(q) * 1.7 + V(0, 0, 1) * math.sin(q) * 4.4 for q in np.linspace(0, 2 * PI, 11)[:-1]], 0.6, 5)
    ball(p, ORO, (0, 0, z), (20, 20, 15), seg=30, ring=18, disp=lambda u: 1 + 0.03 * math.cos(math.atan2(u[1], u[0]) * 12)); anello(p, ORO, (0, 0, z + 4), 20.5, 1.8)
    for i in range(10): a = i * 0.628; ball(p, LUME, (math.cos(a) * 17.5, math.sin(a) * 17.5, z + 9), (3, 3, 4), seg=10, ring=8)
    cyl(p, ORO, (0, 0, z + 12), (0, 0, z + 30), 14, 3, 20); ball(p, ORO, (0, 0, z + 33), (4, 4, 6), seg=14, ring=10); cyl(p, ORO, (0, 0, z - 22), (0, 0, z - 12), 2, 9, 18); ball(p, ORO, (0, 0, z - 24), (3, 3, 5), seg=12, ring=8); cyl(p, ORO, (0, 0, -8), (0, 0, 0), 7, 9, 18); return p


# ------------------------------------------------------------------ I SEGUACI (robot)
ACC = Mat((0.18, 0.18, 0.19), 0.34, 0.9, edge=(0.42, 0.42, 0.44), var=0.35, groove=0.5)
ACC_S = Mat((0.060, 0.060, 0.066), 0.42, 0.8, edge=(0.22, 0.22, 0.23), var=0.35, groove=0.5)
ROSSO = Mat((0.27, 0.040, 0.028), 0.45, 0.35, edge=(0.40, 0.22, 0.18), var=0.4, groove=0.6)
GIALLO = Mat((0.55, 0.33, 0.030), 0.50, 0.3, edge=(0.30, 0.28, 0.26), var=0.35, groove=0.6)
CROMO = Mat((0.46, 0.46, 0.48), 0.14, 1.0, var=0.15)
GOMMA = Mat((0.020, 0.020, 0.022), 0.75, var=0.2)
RAME = Mat((0.50, 0.21, 0.09), 0.30, 0.95, var=0.3)
SPIA = Mat((1.0, 0.13, 0.06), 0.3, glow=0.80)
SCHERMO = Mat((1.0, 0.30, 0.12), 0.2, glow=0.50)
LAMPO = Mat((0.55, 0.80, 1.0), 0.2, glow=0.95)
LEGNO = Mat((0.16, 0.095, 0.048), 0.8, 0.0, edge=(0.28, 0.18, 0.10), var=0.45, groove=0.7)


def bullone(p, c, d, r=1.4): c = V(*c); d = V(*d); cyl(p, CROMO, c, c + d * r, r, r * 0.9, 6)


def BancoLavoro():
    # 90 x 200 x 165: il banco con la morsa, gli attrezzi appesi, un braccio di robot aperto sopra
    p = Pezzo()
    for x in (-34, 34):
        for y in (-90, 90): B(p, ACC_S, x, y, 0, 8, 8, 78); B(p, ACC, x, y, 0, 13, 13, 3)
    B(p, LEGNO, 0, 0, 78, 86, 198, 7, bev=0.1); B(p, ACC, 42, 0, 77, 4, 200, 9); B(p, ACC_S, 0, 0, 18, 76, 184, 4)
    B(p, ROSSO, 8, 62, 24, 60, 56, 52, bev=0.05); [B(p, ACC, 39, 62, 28 + 16 * i, 3, 50, 13) for i in range(3)]; [cyl(p, CROMO, (43, 50, 35 + 16 * i), (43, 74, 35 + 16 * i), 1.2, 1.2, 8) for i in range(3)]
    for i, (y, h) in enumerate(((-70, 22), (-46, 30), (-20, 18))): cyl(p, (RAME, ACC, GIALLO)[i], (0, y, 22), (0, y, 22 + h), 11, 11, 20); anello(p, ACC_S, (0, y, 22 + h * 0.5), 11.2, 1.0)
    B(p, ACC_S, -38, 0, 85, 4, 196, 78)          # il pannello forato
    for i, y in enumerate(np.linspace(-86, 20, 10)):
        z = 142; L = 24 + 12 * ((i * 7) % 4) / 3; cyl(p, (ROSSO, GIALLO, GOMMA)[i % 3], (-33, y, z), (-33, y, z - 13), 2.2, 1.9, 10); cyl(p, CROMO, (-33, y, z - 13), (-33, y, z - L), 1.0, 0.8, 8)
        if i % 3 == 0: anello(p, CROMO, (-33, y, z - L - 4), 4, 1.4, "x")
    B(p, SCHERMO, -34, 62, 112, 3, 46, 32); B(p, ACC, -37, 62, 108, 5, 54, 40)
    for i in range(5): B(p, SPIA if i % 2 else ACC, -33, 44 + i * 9, 98, 2, 4, 4)
    B(p, ROSSO, 24, -64, 85, 22, 14, 9); B(p, ACC, 32, -64, 94, 6, 20, 13); B(p, ACC, 16, -64, 94, 6, 20, 13); cyl(p, CROMO, (6, -64, 98), (44, -64, 98), 2, 2, 12); cyl(p, CROMO, (43, -72, 98), (43, -56, 98), 1.1, 1.1, 8)   # la morsa
    # il braccio smontato
    cyl(p, ROSSO, (4, -30, 93), (6, 8, 93), 7.5, 6.5, 18); ball(p, ACC, (6, 12, 93), (8, 8, 8), seg=20, ring=14); cyl(p, ACC, (6, 16, 93), (14, 44, 91), 5.5, 4.2, 16)
    for k in range(4): tube(p, CROMO, [V(14 + (k - 1.5) * 2.6, 46, 91), V(14 + (k - 1.5) * 4.2, 54, 92), V(14 + (k - 1.5) * 4.6, 62, 88)], 1.5, 1.0, 7)
    for i in range(5): tube(p, (GOMMA, RAME, ROSSO)[i % 3], [V(4, -30, 93), V(6 + i * 2, -42, 97 - i), V(18 - i * 7, -50 + i * 2, 87)], 0.9, 0.7, 6)
    for i in range(9): bullone(p, (28 - 7 * (i % 3), 30 + 9 * (i // 3), 85), (0, 0, 1), 1.8)
    tube(p, ACC_S, [V(-36, 92, 160), V(-30, 92, 182), V(-4, 80, 184), V(10, 70, 166)], 1.8, 1.6, 8); cyl(p, GIALLO, (10, 70, 168), (13, 68, 154), 4, 11, 20); ball(p, Mat((1.0, 0.75, 0.45), 0.3, glow=0.85), (13, 68, 154), (7, 7, 4), seg=14, ring=8); return p


def _robot():
    """Il soldato dei Seguaci senza un braccio e una gamba (gli stessi pezzi del gioco), appeso nella culla."""
    import veterano_blender as VT
    p = Pezzo(); p.join(VT.uno(VT.busto), None, V(0, 0, 96)); p.join(VT.uno(VT.guscio_schiena), None, V(0, 0, 96)); p.join(VT.uno(VT.testa), rot(-16), V(-1.3, 0, 154.8))
    sp = VT.IN.SPALLA + V(0, 0, 96); p.join(VT.uno(VT.braccio), None, sp); p.join(VT.uno(VT.avambraccio), rot(24), sp + V(0, 0, -27.7)); p.join(VT.uno(VT.coscia), None, V(2.7, 11.1, 97.6)); p.join(VT.uno(VT.stinco), rot(-12), V(2.7, 11.1, 50.8)); p.join(mirror(VT.uno(VT.coscia)), rot(8), V(2.7, -11.1, 97.6)); return p


def Culla():
    # 130 x 140 x 250: il telaio che tiene su un robot mezzo aperto
    p = Pezzo(); cyl(p, ACC_S, (0, 0, 0), (0, 0, 12), 64, 60, 32, 0.05); anello(p, GIALLO, (0, 0, 12), 57, 2.6)
    for i in range(12): a = i * 0.5236; B(p, SPIA if i % 3 == 0 else ACC, math.cos(a) * 50, math.sin(a) * 50, 10, 5, 5, 4)
    for s in S:
        B(p, ACC, -38, s * 50, 10, 16, 14, 214, bev=0.1); B(p, ROSSO, -30, s * 50, 40, 6, 10, 150); [bullone(p, (-27, s * 50, 48 + 22 * i), (1, 0, 0), 2.0) for i in range(7)]
        tube(p, GOMMA, [V(-34, s * 58, 214), V(-20, s * 66, 170), V(-14, s * 40, 130), V(-10, s * 10, 142)], 2.4, 1.8, 9); tube(p, RAME, [V(-34, s * 44, 214), V(-26, s * 34, 190), V(-10, s * 8, 176)], 1.4, 1.2, 7)
        cyl(p, CROMO, (-34, s * 46, 148), (-6, s * 26, 148), 3.0, 3.0, 14); cyl(p, ACC_S, (-34, s * 46, 148), (-20, s * 36, 148), 5, 5, 14); anello(p, ACC, (-2, s * 22, 148), 11, 2.2, "y")
    B(p, ACC, -38, 0, 214, 22, 120, 16, bev=0.1); B(p, GIALLO, -24, 0, 217, 8, 116, 9); [box(p, GOMMA, (-19.6, y, 221.5), (1.0, 7, 12), rot(0, 0, 35), 0.1) for y in range(-50, 56, 16)]
    B(p, ACC_S, -14, 0, 224, 60, 26, 12); cyl(p, SPIA, (8, 0, 226), (8, 0, 219), 9, 8, 20); cyl(p, CROMO, (0, 0, 224), (-4, 0, 186), 2.4, 2.4, 12)
    p.join(_robot(), None, V(-4, 0, 22))
    cyl(p, CROMO, (6, -46, 13), (6, -46, 60), 3, 3, 14); B(p, ACC, 6, -46, 58, 40, 22, 4); cyl(p, ROSSO, (6, -56, 65), (8, -30, 66), 5, 4, 14); [bullone(p, (-6 + 6 * i, -48, 62), (0, 0, 1), 1.8) for i in range(4)]; return p


def Braccio():
    # 120 x 100 x 225: il saldatore automatico
    p = Pezzo(); cyl(p, ACC_S, (-26, 0, 0), (-26, 0, 14), 40, 38, 28); [bullone(p, (-26 + math.cos(a) * 33, math.sin(a) * 33, 14), (0, 0, 1), 2.6) for a in np.linspace(0, 2 * PI, 9)[:-1]]
    cyl(p, GIALLO, (-26, 0, 14), (-26, 0, 52), 27, 23, 28); [B(p, GIALLO, -26, s * 19, 48, 34, 8, 38, bev=0.3) for s in S]; g1 = V(-26, 0, 72); g2 = V(-50, 0, 168); g3 = V(26, 0, 196); g4 = V(46, 0, 138)
    for g, r, w in ((g1, 17, 30), (g2, 14, 26), (g3, 9, 18)): cyl(p, ACC, g - V(0, w, 0), g + V(0, w, 0), r, r, 26); cyl(p, ACC_S, g - V(0, w + 2, 0), g + V(0, w + 2, 0), r * 0.6, r * 0.6, 20); [bullone(p, g + V(math.cos(a) * r * 0.8, s * w, math.sin(a) * r * 0.8), (0, s, 0), 1.5) for a in np.linspace(0, 2 * PI, 7)[:-1] for s in S]
    loft(p, GIALLO, [g1, g1 * 0.5 + g2 * 0.5, g2], [(15, 13), (12, 10), (13, 11)], (1, 0, 0), 22, 4.0); loft(p, GIALLO, [g2, g2 * 0.4 + g3 * 0.6, g3], [(13, 11), (9, 8), (8, 8)], (0, 0, 1), 22, 4.0)
    cyl(p, CROMO, g1 + V(-20, 0, 10), g2 + V(-14, 0, -20), 3.4, 3.4, 14); cyl(p, ACC_S, g1 + V(-20, 0, 10), (g1 + g2) / 2 + V(-18, 0, -4), 5.4, 5.4, 14)
    loft(p, ACC, [g3, (g3 + g4) / 2, g4], [8, 6, 6.5], (0, 1, 0), 18); cyl(p, ACC_S, g4, g4 + V(4, 0, -14), 8, 5, 18); cyl(p, RAME, g4 + V(4, 0, -14), g4 + V(8, 0, -30), 3.4, 1.6, 12); ball(p, LAMPO, g4 + V(9, 0, -34), (3.2, 3.2, 4.4), seg=12, ring=8)
    tube(p, GOMMA, [g1 + V(0, 22, 0), V(-60, 26, 120), g2 + V(-6, 20, 16), V(-10, 20, 202), g3 + V(0, 14, 4), g4 + V(0, 9, 0)], 2.6, 2.0, 9, 50); tube(p, ROSSO, [g1 + V(-6, 24, 0), V(-66, 22, 118), g2 + V(-10, 16, 18), V(-10, 16, 208), g3 + V(2, 11, 8), g4 + V(2, 6, 2)], 1.4, 1.2, 7, 50)
    B(p, SPIA, -26, 0, 88, 8, 10, 4); return p


def Motore():
    # appeso a due catene: un motore d'astronave aperto
    p = Pezzo(); z = -168
    for y in (-24, 24):
        for k in range(20): c = V(0, y * (1 - 0.3 * k / 19), z + 34 + k * 6.9); ring_tube(p, ACC, [c + (V(1, 0, 0) if k % 2 else V(0, 1, 0)) * math.cos(q) * 2.6 + V(0, 0, 1) * math.sin(q) * 5.2 for q in np.linspace(0, 2 * PI, 11)[:-1]], 1.0, 6)
    B(p, GIALLO, 0, 0, -14, 26, 50, 14, bev=0.2); cyl(p, ACC, (0, -30, z + 30), (0, 30, z + 30), 3.4, 3.4, 14)
    cyl(p, ACC, (-46, 0, z), (30, 0, z), 26, 26, 34, 0.06); cyl(p, ROSSO, (-34, 0, z), (-12, 0, z), 28, 28, 34, 0.05); loft(p, ACC_S, [V(30, 0, z), V(40, 0, z), V(58, 0, z)], [18, 16, 25], (0, 0, 1), 34); cyl(p, SPIA, (50, 0, z), (56, 0, z), 14, 18, 28); [cyl(p, ACC_S, (56, math.cos(a) * 0, z), (57.5, 0, z), 8, 8, 20) for a in (0,)]
    for i in range(12): a = i * 0.5236; d = V(0, math.cos(a), math.sin(a)); cyl(p, CROMO, d * 29 + V(-10, 0, z), d * 29 + V(24, 0, z), 2.6, 2.6, 10); tube(p, RAME, [d * 28 + V(22, 0, z), d * 34 + V(30, 0, z), d * 22 + V(38, 0, z)], 1.8, 1.4, 8)
    for x in (-40, -8, 26): anello(p, ACC, (x, 0, z), 28, 2.0, "x")
    loft(p, ACC, [V(-46, 0, z), V(-54, 0, z), V(-60, 0, z)], [24, 20, 7], (0, 0, 1), 30); [box(p, CROMO, V(-56, math.cos(a) * 13, math.sin(a) * 13 + z), (2, 7, 16), rot(0, 0, -math.degrees(a) + 90) @ rot(0, 24, 0), 0.2) for a in np.linspace(0, 2 * PI, 11)[:-1]]
    for i in range(5): tube(p, (GOMMA, ROSSO, RAME)[i % 3], [V(-20 + 9 * i, 10 - 5 * i, z - 26), V(-16 + 9 * i, 12 - 6 * i, z - 42), V(-22 + 10 * i, 16 - 9 * i, z - 52 - 5 * (i % 3))], 1.5, 1.1, 7)
    return p


def Ricarica():
    # 100 x 110 x 235: la nicchia dove i robot dormono in piedi, attaccati alla corrente
    p = Pezzo(); B(p, ACC_S, -4, 0, 0, 96, 106, 12, bev=0.05); B(p, GIALLO, 42, 0, 12, 5, 96, 1.5); B(p, ACC, -40, 0, 12, 16, 100, 206, bev=0.05)
    for s in S:
        B(p, ACC, -18, s * 48, 12, 50, 9, 204, bev=0.1); B(p, ROSSO, 4, s * 48, 30, 8, 12, 160, bev=0.2); B(p, SPIA, 8.6, s * 48, 44, 1.6, 4, 130); [bullone(p, (8.5, s * 48, 36 + 150 * i), (1, 0, 0), 2.2) for i in range(2)]
        for k in range(4): tube(p, (GOMMA, RAME)[k % 2], [V(-30, s * (38 - 5 * k), 206), V(-14, s * (34 - 5 * k), 180 - 9 * k), V(-28, s * (24 - 4 * k), 150 - 12 * k)], 1.8, 1.5, 8)
        cyl(p, CROMO, (-34, s * 26, 128), (-2, s * 26, 128), 2.8, 2.8, 12); anello(p, ACC, (4, s * 24, 128), 9, 2.0)
    B(p, ACC, -14, 0, 212, 66, 106, 18, bev=0.15); B(p, SCHERMO, 19.4, 0, 215, 1.6, 60, 9); cyl(p, SPIA, (-8, 0, 212), (-8, 0, 208), 18, 16, 26)
    for i in range(9): B(p, ACC_S, -31, 0, 40 + 17 * i, 3, 60, 8)
    ball(p, LAMPO, (-29, 0, 118), (4, 8, 8), seg=16, ring=10); [cyl(p, ACC_S, (6, s * 18, 12), (6, s * 18, 14.5), 14, 13, 20) for s in S]; return p


T = {"V": (Uova, Regina, Bozzolo, Nido), "O": (Altare, Banco, Candeliere, Fonte, Turibolo), "R": (BancoLavoro, Culla, Braccio, Motore, Ricarica)}
TRI = {"Uova": 16000, "Regina": 18000, "Bozzolo": 9000, "Nido": 14000, "Altare": 26000, "Banco": 7000, "Candeliere": 11000, "Fonte": 9000, "Turibolo": 9000, "BancoLavoro": 13000, "Culla": 30000, "Braccio": 11000, "Motore": 12000, "Ricarica": 7000}
CAT = {"ARR_%s_%s" % (k, f.__name__): (f, TRI[f.__name__]) for k in T for f in T[k]}
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart = a[0], os.path.abspath(a[1]); solo = a[2].split(",") if len(a) > 2 else None
    nomi = [k for k in CAT if not solo or any(k.endswith("_" + x) for x in solo)]; clear()
    if modo == "fbx": IB.esporta([IB.oggetto(k) for k in nomi], cart); return
    os.makedirs(cart, exist_ok=True); x = 0
    for i, k in enumerate(nomi): r, c = divmod(i, 5); IB.metti(k, (-r * 420, (c - 2) * 290, 255 if k.split("_")[2] in ("Bozzolo", "Turibolo", "Motore") else 0))
    for o in IB._obj.values(): o.hide_render = True
    n = (len(nomi) - 1) // 5; IB.photo(os.path.join(cart, "dentro.png"), (-n * 210, 0, 60), 2100, yaw=22.0, pitch=24, size=(2000, 1500), lens=42, sky=(0.35, 0.37, 0.4), samples=16)


if __name__ == "__main__": main()

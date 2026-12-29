# EYE IN THE SKY - (Claude di Manu) B-E-P-E: il robottino che ti sveglia (campagna, Terra/EyeBepe.cpp).
# "Braccio Elettronico Per Emergenze". Non deve somigliare a nessun altro: e' uno scooter italiano di trecentomila anni fa diventato un amico.
#   una ruota sola col parafango, fianchi tondi verde menta, scudo color crema, un faro grande come occhio con due palpebre vere,
#   due specchietti cromati che muove come orecchie, una sella e una bisaccia coi ferri; a sinistra la pinza, a destra il saldatore
# Pezzi (cm, +X avanti, Z su), ognuno con l'origine sul suo perno, li muove il gioco:
#   BEP_Ruota (mozzo)  BEP_Corpo (mozzo)  BEP_Testa (collo: 6,0,34 dal mozzo)  BEP_Occhio BEP_Pupilla BEP_PalpebraSu BEP_PalpebraGiu (centro del faro: 5.5,0,9 dal collo)
#   BEP_Specchio (-2,+-8.6,15.5 dal collo)  BEP_Antenna (-6,0,18 dal collo)  BEP_Braccio (4,+-13.5,23 dal mozzo, lungo 12 verso +X)  BEP_Avambraccio (12)  BEP_Pinza BEP_Saldatore (polso)
#   RIS_Banco: il suo banco da lavoro, dove ti monta il braccio
# Uso: blender -b --factory-startup --python Tools/bepe_blender.py -- <cartella fbx> <cartella foto> [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import modelli_lib as ML
from incursore_blender import CROMO, GOMMA, OTTONE

MENTA = Mat((0.205, 0.430, 0.335), 0.26, 0.0, edge=(0.30, 0.29, 0.27), var=0.12, groove=0.5)
MENTA_S = Mat((0.130, 0.285, 0.225), 0.34, 0.0, edge=(0.26, 0.25, 0.23), var=0.18, groove=0.5)
CREMA = Mat((0.70, 0.60, 0.42), 0.28, 0.0, edge=(0.28, 0.25, 0.21), var=0.12, groove=0.5)
GRAF = Mat((0.040, 0.043, 0.050), 0.42, 0.65, edge=(0.22, 0.23, 0.25), var=0.25)
GRAF_C = Mat((0.120, 0.124, 0.134), 0.34, 0.80, edge=(0.40, 0.41, 0.43), var=0.25)
CUOIO = Mat((0.215, 0.082, 0.030), 0.62, 0.0, edge=(0.36, 0.18, 0.08), var=0.30, groove=0.7)
CUOIO_S = Mat((0.110, 0.042, 0.018), 0.70, 0.0, edge=(0.24, 0.12, 0.05), var=0.30, groove=0.7)
VETRO = Mat((0.010, 0.009, 0.008), 0.05, 0.0, var=0.0)
FARO = Mat((1.0, 0.70, 0.30), 0.25, 0.0, glow=0.92, var=0.0)
FARO_C = Mat((1.0, 0.88, 0.62), 0.25, 0.0, glow=1.0, var=0.0)
ROSSO = Mat((1.0, 0.07, 0.03), 0.3, 0.0, glow=0.55, var=0.0)
VERDE = Mat((0.20, 1.0, 0.40), 0.3, 0.0, glow=0.55, var=0.0)
ARCO = Mat((0.50, 0.85, 1.0), 0.3, 0.0, glow=0.9, var=0.0)
GIALLO = Mat((0.70, 0.42, 0.03), 0.40, 0.0, edge=(0.22, 0.18, 0.12), var=0.15)
LEGNO = Mat((0.200, 0.105, 0.045), 0.62, 0.0, edge=(0.32, 0.20, 0.10), var=0.35, groove=0.6)
SY = (-1, 1)
AX = rot(90)          # l'asse Z dell'anello diventa X
AY = rot(0, 0, 90)    # l'asse Z dell'anello diventa Y
ML.FINEZZA[0] = 1.5
C_, S_ = math.cos, math.sin

LETTERE = {"B": ("110", "101", "110", "101", "110"), "E": ("111", "100", "110", "100", "111"), "P": ("110", "101", "110", "100", "100"), "-": ("000", "000", "111", "000", "000")}


def scritta(p, m, testo, c, lato, R=None):
    """Lettere a quadretti in rilievo sulla targhetta (piano YZ, si leggono da +X)."""
    R = np.eye(3) if R is None else R; n = len(testo); w = (n * 4 - 1) * lato
    for i, ch in enumerate(testo):
        for r, riga in enumerate(LETTERE[ch]):
            for k, b in enumerate(riga):
                if b == "1": box(p, m, V(*c) + R @ V(0, w / 2 - (i * 4 + k + 0.5) * lato, (2 - r) * lato), (0.5, lato * 0.98, lato * 0.98), R, bev=0.12)


def cerchio(c, r, asse="y", n=48, a0=0.0, a1=360.0):
    q = [math.radians(a0 + (a1 - a0) * i / (n - (0 if a1 - a0 >= 359 else 1))) for i in range(n)]
    return [V(c[0] + r * C_(a), c[1], c[2] + r * S_(a)) if asse == "y" else V(c[0], c[1] + r * C_(a), c[2] + r * S_(a)) for a in q]


def ruota():
    p = Pezzo(); ring_tube(p, GOMMA, cerchio((0, 0, 0), 7.7, n=60), 3.3, 20)
    for k in range(22):
        a = 2 * PI * k / 22
        for s in SY: box(p, GOMMA, (C_(a) * 10.6, s * 1.35, S_(a) * 10.6), (1.0, 2.3, 1.5), rot(math.degrees(a), 0) @ rot(0, 0, 22 * s), bev=0.25)
    for s in SY:
        ring_tube(p, CREMA, cerchio((0, s * 2.55, 0), 7.5, n=60), 0.72, 8)                                                         # la fascia bianca della gomma
        ball(p, CREMA, (0, s * 1.5, 0), (5.6, 2.0, 5.6), seg=36, ring=16); cyl(p, CROMO, (0, s * 3.0, 0), (0, s * 4.3, 0), 1.9, 1.5, 24, 0.2); ring_tube(p, CROMO, cerchio((0, s * 2.5, 0), 5.3, n=48), 0.42, 8)
        for k in range(5): a = 2 * PI * k / 5; cyl(p, GRAF, (C_(a) * 3.6, s * 2.6, S_(a) * 3.6), (C_(a) * 3.6, s * 3.25, S_(a) * 3.6), 0.85, None, 14, 0.15)
    return p


def corpo():
    p = Pezzo()
    # la forcella e il mozzo
    cyl(p, GRAF_C, (0, -6.4, 0), (0, 6.4, 0), 1.5, None, 20)
    for s in SY:
        cuscino(p, GRAF, (-0.5, s * 5.9, 6.0), (4.6, 1.5, 15), rot(4), exp=4); cyl(p, CROMO, (0, s * 6.2, 0), (0, s * 7.5, 0), 2.0, 1.6, 20, 0.2)
        cyl(p, CROMO, (3.4, s * 6.2, 2.0), (4.6, s * 6.6, 11.5), 0.65, None, 12); cyl(p, GRAF, (3.9, s * 6.4, 6.6), (4.7, s * 6.6, 12.5), 1.05, None, 14)     # l'ammortizzatore
    # il parafango
    f = lambda u, v: (lambda a, y: (V(C_(a) * (12.7 - 0.050 * y * y), y, S_(a) * (12.7 - 0.050 * y * y)), unit(V(C_(a), 0.10 * y, S_(a)))))(math.radians(-6 + 196 * u), -5.0 + 10.0 * v)
    grid_plate(p, MENTA, f, 44, 14, 0.7, CROMO, 0.34)
    # il ventre e la coda
    ball(p, MENTA_S, (-1.5, 0, 19.0), (14.5, 9.6, 8.6), seg=40, ring=24, exp=2.7); ball(p, MENTA, (-3.0, 0, 21.0), (14.0, 9.0, 7.6), seg=40, ring=24, exp=2.4)
    # i fianchi tondi, come i cofani di uno scooter
    for s in SY:
        ball(p, MENTA, (-6.0, s * 8.6, 16.2), (13.0, 5.4, 8.8), rot(-9), seg=44, ring=26, exp=2.35)
        ring_tube(p, CROMO, [V(-6.0, s * 9.0, 16.2) + rot(-9) @ V(C_(a) * 13.0, 0, S_(a) * 8.9) for a in np.linspace(0, 2 * PI, 61)[:-1]], 0.36, 8)
        for k in range(5): cuscino(p, GRAF, V(-9.5 + k * 2.0, s * 13.7 - s * 0.10 * (k - 1.6) ** 2, 17.0 + k * 0.3), (0.85, 0.9, 5.6 - 0.5 * abs(k - 2)), rot(-9), exp=4)     # le feritoie
        cyl(p, GRAF_C, (4, s * 9.0, 23), (4, s * 13.2, 23), 2.7, 2.3, 24, 0.2); ring_tube(p, CROMO, cerchio((4, s * 12.6, 23), 2.5, n=32), 0.35, 8)            # le spalle
    # lo scudo davanti
    g = lambda u, v: (lambda a, z: (lambda w: (V(6.4 + C_(a) * (8.6 - 0.018 * (z - 17) ** 2) * 1.0, S_(a) * w, z), unit(V(C_(a), S_(a) * 0.8, 0.04 * (z - 17)))))(11.2 - 0.024 * (z - 19) ** 2))(math.radians(-88 + 176 * u), 7.0 + 21.5 * v)
    q = Pezzo(); grid_plate(q, CREMA, g, 40, 28, 0.9, CROMO, 0.42); p.join(q)
    # la targhetta col nome, l'altoparlante, i bottoni
    cuscino(p, GRAF, (15.3, 0, 22.6), (1.2, 13.2, 4.6), rot(6), exp=6); scritta(p, FARO_C, "B-E-P-E", (16.0, 0, 22.7), 0.44, rot(6))
    cyl(p, GRAF, (14.2, 0, 14.8), (15.7, 0, 14.8), 4.3, None, 34, 0.12); band_ring(p, CROMO, (15.4, 0, 14.8), 4.3, 0.8, 0.5, AX, 44)
    for k in range(-3, 4): cuscino(p, CROMO, (15.8, 0, 14.8 + k * 1.05), (0.5, 2 * math.sqrt(max(0.1, 3.7 ** 2 - (k * 1.05) ** 2)), 0.42), exp=4)
    for k, m in enumerate((ROSSO, FARO, VERDE)): cyl(p, m, (13.9, 7.0 + 0.0 * k, 17.6 - k * 2.5), (14.6, 7.35, 17.6 - k * 2.5), 0.78, None, 16, 0.2)
    # un cerotto di lamiera e tre viti: qualcuno lo ha riparato, tanto tempo fa
    cuscino(p, GRAF_C, (13.6, -7.2, 15.6), (0.7, 4.4, 3.4), rot(0, -32, 14), exp=6)
    for a, b in ((-1.6, 1.1), (1.6, 1.1), (1.6, -1.1), (-1.6, -1.1)): c = V(13.6, -7.2, 15.6) + rot(0, -32, 14) @ V(0.4, a, b); cyl(p, CROMO, c, c + rot(0, -32) @ V(0.35, 0, 0), 0.36, None, 6)
    # la sella e il fanalino
    cuscino(p, CUOIO, (-5.0, 0, 29.4), (17.0, 9.6, 3.6), rot(3), exp=3.2, n=14)
    for k in range(4): cuscino(p, CUOIO_S, (-10.5 + k * 3.6, 0, 31.1 + 0.18 * k), (0.32, 8.6, 0.5), rot(3), exp=3)
    ring_tube(p, CROMO, [V(-5.0, 0, 27.9) + rot(3) @ V(C_(a) * 8.6, S_(a) * 5.0, 0) for a in np.linspace(0, 2 * PI, 49)[:-1]], 0.4, 8)
    ball(p, ROSSO, (-16.8, 0, 20.6), (1.8, 2.6, 1.9), seg=22, ring=12); ring_tube(p, CROMO, cerchio((-16.4, 0, 20.6), 2.7, "x", 30), 0.42, 8)
    # la bisaccia coi ferri
    cuscino(p, CUOIO, (-16.0, 0, 29.0), (7.0, 13.0, 9.0), rot(-6), exp=4.5, n=12); cuscino(p, CUOIO_S, (-16.4, 0, 33.2), (7.8, 13.6, 2.4), rot(-6), exp=4)
    for s in SY: cuscino(p, CUOIO_S, (-19.7, s * 3.4, 29.6), (0.8, 1.5, 8.4), rot(-6), exp=4); cuscino(p, OTTONE, (-20.2, s * 3.4, 29.2), (0.6, 2.2, 1.8), rot(-6), exp=6)
    cyl(p, CROMO, (-15.5, -4.2, 33), (-17.0, -5.4, 41.5), 0.72, None, 12); ring_tube(p, CROMO, [V(-17.2, -5.5 + 1.8 * C_(a), 43.0 + 1.8 * S_(a)) for a in np.linspace(-1.1, 4.2, 20)], 0.62, 8)     # la chiave
    cyl(p, GIALLO, (-15.0, 1.0, 33), (-15.4, 1.4, 39.6), 1.05, 0.85, 14, 0.3); cyl(p, CROMO, (-15.4, 1.4, 39.6), (-15.5, 1.5, 40.8), 0.5, None, 10)
    cyl(p, GRAF_C, (-15.6, 4.4, 33), (-16.6, 5.6, 38.8), 0.6, None, 10); cuscino(p, ROSSO if False else GIALLO, (-16.7, 5.8, 39.3), (1.6, 4.4, 1.6), rot(0, 0, 14), exp=4)       # il martelletto
    ring_tube(p, Mat((0.035, 0.27, 0.31), 0.5, 0.0, var=0.12), [V(-9.0, 9.0, 27.2) + rot(0, 20, 60) @ V(3.6 * C_(a), 3.6 * S_(a), 0) for a in np.linspace(0, 2 * PI, 41)[:-1]], 0.75, 8)
    # il collo a soffietto
    for k in range(6): z = 27.5 + k * 1.15; ball(p, GOMMA, (6, 0, z), (3.9 - 0.18 * k, 3.9 - 0.18 * k, 0.85), seg=26, ring=8)
    cyl(p, CROMO, (6, 0, 26.0), (6, 0, 27.4), 4.9, 4.4, 30, 0.2)
    return p


def testa():
    p = Pezzo(); c = V(3.2, 0, 9.0)
    cyl(p, GRAF_C, (0, 0, -0.5), (0, 0, 2.0), 3.0, 3.4, 24, 0.2)
    # il guscio: una goccia, tagliata davanti dove sta il faro
    f = lambda u, v: (lambda a, t: (lambda r, x: (V(x, C_(a) * r, 9.0 + S_(a) * r * (1.0 + 0.04 * S_(a))), unit(V(-0.55 + 0.95 * (1 - t), C_(a), S_(a)))))(10.7 * math.sqrt(max(0.0, 1 - ((1 - t) * 1.0 - 0.0) ** 2.4 * 0.0 - (t) ** 3.0 * 0.992)), 6.6 - 19.0 * t))(2 * PI * u, v)
    grid_plate(p, MENTA, f, 56, 30, 0.7)
    band_ring(p, CROMO, (6.9, 0, 9.0), 10.4, 2.0, 0.9, AX, 72)
    ball(p, VETRO, (3.6, 0, 9.0), (6.4, 9.6, 9.6), seg=48, ring=26)
    # dietro: la presa di corrente, con la ghiera
    cyl(p, CREMA, (-10.6, 0, 9.0), (-13.0, 0, 9.0), 4.2, 3.2, 34, 0.2); ring_tube(p, CROMO, cerchio((-12.9, 0, 9.0), 3.1, "x", 34), 0.42, 8); cyl(p, GRAF, (-12.6, 0, 9.0), (-13.3, 0, 9.0), 2.5, None, 28, 0.1)
    for s in SY: cyl(p, OTTONE, (-13.2, s * 1.0, 9.0), (-13.6, s * 1.0, 9.0), 0.42, None, 12)
    # la visiera e la cresta crema
    g = lambda u, v: (lambda a, x: (V(x, C_(a) * (11.0 + 0.10 * (x - 4)), 9.0 + S_(a) * (11.3 + 0.10 * (x - 4))), unit(V(0.0, C_(a), S_(a)))))(math.radians(28 + 124 * u), 3.0 + (6.6 + 2.6 * S_(PI * u)) * v)
    grid_plate(p, CREMA, g, 34, 10, 0.55, CROMO, 0.26)
    cuscino(p, CREMA, (-3.0, 0, 18.6), (13.0, 2.4, 2.2), rot(14), exp=3); cuscino(p, CROMO, (3.6, 0, 20.4), (2.2, 1.6, 1.6), rot(14), exp=3)
    for s in SY:
        cyl(p, GRAF, (-1.4, s * 9.6, 9.0), (-1.4, s * 11.2, 9.0), 3.0, 2.6, 26, 0.2); ring_tube(p, CROMO, cerchio((-1.4, s * 11.0, 9.0), 2.7, n=32), 0.34, 8); cyl(p, CREMA, (-1.4, s * 11.0, 9.0), (-1.4, s * 11.6, 9.0), 1.7, 1.4, 20, 0.2)
        cyl(p, GRAF_C, (-2, s * 7.4, 14.2), (-2, s * 8.8, 15.8), 1.3, 1.0, 14)
        for k in range(3): cuscino(p, GRAF, (-8.6 - 0.9 * k, s * (6.6 - 1.2 * k), 9.0), (0.5, 0.8, 5.2 - k), rot(0, -s * 30), exp=4)
    return p


def calotta(m, a0, a1, r=9.75, su=0.0):
    """Un pezzo di sfera visto da davanti: anello fra due angoli dal centro dello sguardo."""
    p = Pezzo(); f = lambda u, v: (lambda a, b: (lambda n: (n * r + V(0, 0, 0), n))(V(C_(b), S_(b) * C_(a), S_(b) * S_(a))))(2 * PI * u, math.radians(max(0.05, a0) + (a1 - a0) * v)); grid_plate(p, m, f, 44, 10, 0.25); return p


def occhio():
    p = calotta(FARO, 21, 34, 9.70); p.join(calotta(FARO_C, 23.5, 27, 9.80)); p.join(calotta(MENTA_S, 40, 42.5, 9.66)); return p


def pupilla():
    p = calotta(VETRO, 0, 15, 9.76); q = calotta(FARO_C, 0, 3.6, 9.9); R = rot(13, -11); p.join(q, R); q = calotta(FARO_C, 0, 1.7, 9.9); p.join(q, rot(-9, 10)); return p


def palpebra(s):
    """Mezza sfera: chiusa va dal centro in su (s=1) o in giu' (s=-1); aperta il gioco la gira indietro dentro il guscio."""
    p = Pezzo(); f = lambda u, v: (lambda a, e: (lambda n: (n * 10.15, n))(V(C_(e) * C_(a), C_(e) * S_(a), s * S_(e))))(math.radians(-92 + 184 * u), math.radians(-3 + 88 * v)); grid_plate(p, MENTA, f, 44, 20, 0.45, CROMO, 0.24); return p


def specchio():
    p = Pezzo(); tube(p, CROMO, [V(0, 0, 0), V(-0.6, 1.6, 3.0), V(-0.4, 3.6, 6.4)], 0.55, 0.48, 12, 20); cyl(p, GRAF, (0, 0, -0.4), (0, 0.2, 0.9), 1.0, 0.8, 16, 0.2)
    c = V(-0.3, 5.0, 9.2); ball(p, MENTA, c + V(-0.5, 0, 0), (1.6, 4.0, 4.0), seg=34, ring=16); cyl(p, CROMO, c, c + V(1.0, 0, 0), 3.85, 3.6, 36, 0.1); cyl(p, Mat((0.75, 0.78, 0.80), 0.03, 1.0, var=0.0), c + V(0.9, 0, 0), c + V(1.12, 0, 0), 3.35, None, 36, 0.05); return p


def antenna():
    p = Pezzo(); cyl(p, GRAF, (0, 0, -0.6), (0, 0, 1.2), 1.1, 0.7, 16, 0.2)
    ring_tube_pts = [V(0.5 * C_(a), 0.5 * S_(a), 1.0 + a * 0.16) for a in np.linspace(0, 8 * PI, 60)]; tube(p, CROMO, ring_tube_pts, 0.16, 0.16, 6, 90)
    tube(p, GRAF_C, [V(0, 0, 1), V(-0.6, 0, 8), V(-2.0, 0, 15)], 0.22, 0.14, 8, 20); ball(p, ROSSO, (-2.1, 0, 15.4), 0.95, seg=18, ring=12); return p


def braccio():
    p = Pezzo(); ball(p, GRAF, (0, 0, 0), 2.2, seg=22, ring=14); cyl(p, GRAF_C, (0, 0, 0), (12, 0, 0), 1.15, 1.0, 18); cuscino(p, MENTA, (5.6, 0, 0), (7.4, 3.9, 3.9), exp=3.0, n=12)
    for x in (2.2, 9.0): band_ring(p, CROMO, (x, 0, 0), 1.35, 0.7, 0.35, AX, 28)
    cyl(p, CROMO, (12, -2.0, 0), (12, 2.0, 0), 1.5, None, 20, 0.2); ball(p, GRAF, (12, 0, 0), 1.7, seg=18, ring=12); return p


def avambraccio():
    p = Pezzo(); cyl(p, GRAF_C, (0, 0, 0), (12, 0, 0), 1.0, 0.95, 18); cuscino(p, CREMA, (5.4, 0, 0), (6.6, 3.5, 3.5), exp=3.0, n=12); cyl(p, CROMO, (1.0, 0, 1.9), (10.4, 0, 1.6), 0.42, None, 10); cyl(p, GRAF, (4.0, 0, 1.95), (9.2, 0, 1.7), 0.66, None, 12)
    tube(p, GOMMA, [V(0.4, 1.2, -1.0), V(5, 2.3, -1.4), V(11.6, 0.9, -0.8)], 0.34, 0.34, 8, 18); band_ring(p, CROMO, (10.4, 0, 0), 1.25, 1.0, 0.4, AX, 28); return p


def pinza():
    p = Pezzo(); ball(p, GRAF, (0, 0, 0), 1.6, seg=18, ring=12); cyl(p, CREMA, (0.6, 0, 0), (2.6, 0, 0), 1.9, 2.3, 26, 0.25)
    for k in range(3):
        R = rot(0, 0, 120 * k + 90); o = lambda x, z: R @ V(x, 0, z)
        cyl(p, CROMO, o(2.6, 1.6) + R @ V(0, -0.9, 0), o(2.6, 1.6) + R @ V(0, 0.9, 0), 0.72, None, 14); cuscino(p, GRAF_C, o(4.4, 2.5), (4.4, 1.4, 1.1), R @ rot(24), exp=4); cyl(p, CROMO, o(6.2, 3.2) + R @ V(0, -0.8, 0), o(6.2, 3.2) + R @ V(0, 0.8, 0), 0.6, None, 12); cuscino(p, GRAF_C, o(7.8, 2.5), (3.8, 1.3, 1.0), R @ rot(-22), exp=4); cuscino(p, GOMMA, o(9.0, 1.85), (1.7, 1.45, 1.1), R @ rot(-24), exp=3.4)
    return p


def saldatore():
    p = Pezzo(); ball(p, GRAF, (0, 0, 0), 1.6, seg=18, ring=12); cyl(p, OTTONE, (0.6, 0, 0), (4.6, 0, 0), 1.7, 1.9, 26, 0.2); cyl(p, GRAF, (4.6, 0, 0), (7.2, 0, 0), 1.35, 0.9, 22, 0.1); cyl(p, CROMO, (7.2, 0, 0), (10.0, 0, 0), 0.55, 0.32, 14); ball(p, ARCO, (10.1, 0, 0), 0.55, seg=14, ring=10)
    cyl(p, ROSSO, (2.0, 0, 1.7), (2.0, 0, 2.5), 0.6, None, 12, 0.2); cuscino(p, VETRO, (5.2, 0, 3.2), (0.5, 4.6, 4.2), rot(-12), exp=6); cyl(p, GRAF_C, (4.0, 0, 1.6), (5.0, 0, 2.4), 0.4, None, 8); tube(p, GOMMA, [V(-0.6, 0.6, -1.2), V(2.0, 1.6, -2.2), V(4.2, 0.5, -1.6)], 0.32, 0.32, 8, 16); return p


# ---------------------------------------------------------------- il banco da lavoro (180 x 74 x 200, origine a terra al centro, si lavora da +X)
def banco():
    p = Pezzo(); L, D, H = 180.0, 70.0, 84.0; rg = np.random.RandomState(9)
    for y in SY:
        for x in SY: box(p, GRAF_C, (x * (D / 2 - 4), y * (L / 2 - 5), H / 2), (6, 6, H), bev=0.12)
        box(p, GRAF_C, (0, y * (L / 2 - 5), 18), (D - 10, 4, 4), bev=0.15)
    box(p, GRAF_C, (-D / 2 + 5, 0, 18), (4, L - 12, 4), bev=0.15)
    for k in range(6): cuscino(p, LEGNO, (-D / 2 + 6 + k * 11.6, 0, H + 2.0 + rg.uniform(-0.2, 0.2)), (11.2, L, 4.2), exp=12, n=8)
    cuscino(p, MENTA_S, (4, -52, H - 14), (D - 14, 58, 26), exp=9)                                                      # la cassettiera
    for k in range(3): cuscino(p, MENTA, (D / 2 - 3.2, -52, H - 5.5 - k * 8.4), (2.2, 54, 7.4), exp=9); cyl(p, CROMO, (D / 2 - 0.4, -60, H - 5.5 - k * 8.4), (D / 2 - 0.4, -44, H - 5.5 - k * 8.4), 0.8, None, 12)
    # il pannello coi ferri appesi
    box(p, GRAF, (-D / 2 + 1, 0, H + 58), (3, L - 6, 92), bev=0.05); box(p, GRAF_C, (-D / 2 + 1, 0, H + 105), (5, L, 4), bev=0.15)
    X = -D / 2 + 4.4
    for k, l in enumerate((30, 26, 22, 18, 15)): y = -78 + k * 8.4; cyl(p, CROMO, (X, y, H + 92), (X, y, H + 92 - l), 1.1, 0.9, 12); ring_tube(p, CROMO, cerchio((X, y, H + 92 - l - 2.4), 2.3, "x", 20), 0.8, 8); ring_tube(p, CROMO, cerchio((X, y, H + 94.4), 2.3, "x", 20), 0.8, 8)
    for k in range(4): y = -30 + k * 8; cyl(p, (GIALLO, ROSSO, MENTA, CREMA)[k] if k != 1 else CUOIO, (X, y, H + 92), (X, y, H + 81), 1.9, 1.5, 14, 0.25); cyl(p, CROMO, (X, y, H + 81), (X, y, H + 64 + k * 2), 0.6, None, 10)
    cyl(p, LEGNO, (X + 1, 12, H + 60), (X + 1, 12, H + 92), 1.6, None, 14); cuscino(p, GRAF_C, (X + 1.5, 12, H + 94), (6, 15, 6), exp=5)
    for r, y, z, m in ((9, 40, 84, GOMMA), (7, 58, 88, GIALLO), (8, 74, 80, CUOIO)):
        for k in range(3): ring_tube(p, m, cerchio((X + 0.6 + k * 1.3, y, H + z), r - 0.5 * k, "x", 40), 1.0, 8)
    # una fila di pezzi di ricambio: occhi di robot, ognuno tenuto da conto
    box(p, LEGNO, (X + 5, 30, H + 44), (13, 108, 2.4), bev=0.15)
    for k in range(7): y = -16 + k * 15; cyl(p, GRAF_C, (X + 6, y, H + 45), (X + 6, y, H + 47.5), 4.0, 3.4, 22); ball(p, VETRO if k % 3 else ROSSO, (X + 6, y, H + 51), 4.4, seg=26, ring=16); band_ring(p, CROMO, (X + 8.4, y, H + 51), 3.7, 1.0, 0.5, AX, 30)
    # la morsa, col posto per il braccio
    cuscino(p, GIALLO, (12, 34, H + 9), (16, 12, 10), exp=5); cuscino(p, GIALLO, (12, 56, H + 9), (16, 9, 10), exp=5); cuscino(p, GRAF_C, (12, 40.6, H + 16), (18, 2.4, 9), exp=6); cuscino(p, GRAF_C, (12, 51.2, H + 16), (18, 2.4, 9), exp=6); cyl(p, CROMO, (12, 40, H + 8), (12, 74, H + 8), 1.6, None, 16); cyl(p, CROMO, (4, 72, H + 8), (20, 72, H + 8), 0.8, None, 10)
    for x in (4, 20): ball(p, GRAF, (x, 72, H + 8), 1.4, seg=14, ring=10)
    # la lampada a braccio
    cyl(p, GRAF, (-24, 80, H + 4), (-24, 80, H + 8), 7, 6, 28); tube(p, CREMA, [V(-24, 80, H + 8), V(-26, 78, H + 40), V(-24, 76, H + 62)], 1.3, None, 12, 20); ball(p, GRAF, (-24, 76, H + 62), 2.6); tube(p, CREMA, [V(-24, 76, H + 62), V(-6, 64, H + 74), V(8, 52, H + 72)], 1.2, None, 12, 20)
    cyl(p, MENTA, (8, 51, H + 74), (12, 47, H + 62), 4.5, 12.5, 34, 0.08); ball(p, FARO_C, (11.4, 47.6, H + 63.4), 5.2, seg=24, ring=14)
    # la tazza che non ha mai usato, la foto, le viti in fila
    cyl(p, CREMA, (20, -10, H + 4), (20, -10, H + 14), 4.2, 4.6, 28, 0.08); ring_tube(p, CREMA, [V(20, -15.0 - 2.6 * S_(a), H + 9.4 + 3.0 * C_(a)) for a in np.linspace(0, PI, 16)], 0.7, 8); cyl(p, VETRO, (20, -10, H + 13.2), (20, -10, H + 14.1), 4.0, None, 24, 0.05)
    cuscino(p, LEGNO, (-10, 4, H + 13), (2.4, 17, 21), rot(-14), exp=9); cuscino(p, CREMA, (-8.7, 4, H + 13.2), (0.6, 13, 17), rot(-14), exp=12); cuscino(p, GRAF, (-8.2, 1.4, H + 11.6), (0.5, 4.4, 10), rot(-14), exp=3); ball(p, GRAF, (-7.0, 1.4, H + 18.4), (0.6, 2.0, 2.2)); cuscino(p, MENTA, (-8.4, 7.2, H + 9.6), (0.5, 4.2, 5.4), rot(-14), exp=2.4)
    for k in range(14): cyl(p, CROMO, (27, -34 + k * 2.6, H + 4), (27, -34 + k * 2.6, H + 5.2 + (k % 3) * 0.5), 0.75, None, 6)
    for k in range(9): a = rg.uniform(0, 6.28); cuscino(p, GRAF_C if k % 2 else OTTONE, (rg.uniform(-14, 24), rg.uniform(-80, -34), H + 5.0), (rg.uniform(4, 10), rg.uniform(2, 5), 2), rot(0, math.degrees(a)), exp=5)
    return p


PEZZI = {"BEP_Ruota": (ruota, 7000), "BEP_Corpo": (corpo, 46000), "BEP_Testa": (testa, 20000), "BEP_Occhio": (occhio, 3000), "BEP_Pupilla": (pupilla, 2400), "BEP_PalpebraSu": (lambda: palpebra(1), 3600), "BEP_PalpebraGiu": (lambda: palpebra(-1), 3600),
         "BEP_Specchio": (specchio, 3600), "BEP_Antenna": (antenna, 2600), "BEP_Braccio": (braccio, 3600), "BEP_Avambraccio": (avambraccio, 3600), "BEP_Pinza": (pinza, 5000), "BEP_Saldatore": (saldatore, 3600), "RIS_Banco": (banco, 48000)}


def tutto(su=-74.0, giu=70.0, testa_r=(0, 0, 0), spalle=((-52, -14), (-46, 16)), gomiti=(74, 70), apri=1.0):
    """B-E-P-E intero in posa, per le foto (il gioco lo muove da solo)."""
    p = Pezzo(); o = V(0, 0, 11); p.join(ruota(), None, o); p.join(corpo(), None, o); R = rot(*testa_r); n = o + V(6, 0, 34); p.join(testa(), R, n); e = n + R @ V(5.5 - 1.9, 0, 9)
    p.join(occhio(), R, e); p.join(pupilla(), R, e); p.join(palpebra(1), R @ rot(su * -1), e); p.join(palpebra(-1), R @ rot(-giu), e)
    for s in SY: p.join(specchio() if s > 0 else mirror(specchio()), R @ rot(0, 0, 0), n + R @ V(-2, s * 8.6, 15.5))
    p.join(antenna(), R, n + R @ V(-6, 0, 18.4))
    for i, s in enumerate(SY):
        Q = rot(spalle[i][0], spalle[i][1]); a = o + V(4, s * 13.5, 23); p.join(braccio(), Q, a); b = a + Q @ V(12, 0, 0); G = Q @ rot(gomiti[i]); p.join(avambraccio(), G, b); p.join(pinza() if s < 0 else saldatore(), G, b + G @ V(12, 0, 0))
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cart, fo = os.path.abspath(a[0]), os.path.abspath(a[1]); os.makedirs(cart, exist_ok=True); os.makedirs(fo, exist_ok=True); nomi = [n for n in a[2:] if n != "foto"]
    if "foto" in a:
        def scatta(p, nome, look, dist, yaw, pitch, size=(700, 760)): clear(); finish(p, 5, ao_dist=9.0, salto=4); o = IB.to_obj(p, nome); o.data.materials.append(IB.mat_foto()); IB.photo(os.path.join(fo, nome + ".png"), look, dist, yaw=yaw, pitch=pitch, size=size); print("FOTO", nome, flush=True)
        for n, f in (("davanti", lambda: scatta(tutto(testa_r=(6, -8, 5)), "Bepe_davanti", (2, 0, 33), 150, 28, 8)), ("dietro", lambda: scatta(tutto(testa_r=(-4, 14, 0)), "Bepe_dietro", (-2, 0, 32), 155, 212, 14)), ("triste", lambda: scatta(tutto(su=-22, giu=60, testa_r=(-14, 0, -9)), "Bepe_triste", (2, 0, 33), 150, 12, 6)), ("banco", lambda: scatta(banco(), "Banco", (0, 0, 92), 560, 32, 14, (860, 760)))):
            if not nomi or n in nomi: f()
        return
    for n, (f, tri) in PEZZI.items():
        if nomi and n not in nomi: continue
        clear(); p = f(); finish(p, 8, ao_dist=9.0 if n[0] == "B" else 24.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri); o.data.materials.append(IB.mat_foto()); IB.esporta([o], cart); print("PEZZO", n, n0, flush=True)


if __name__ == "__main__": main()

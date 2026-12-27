# EYE IN THE SKY - (Claude di Simo) I TRE ROBOT DEI SEGUACI, guidati dall'IA "l'Occhio" (disegni approvati da Simo il 27/12/2026).
#   KF_ IL FONDITORE: un altoforno che cammina, ciminiere, pressa.   KA_ L'ARTIGLIERE: basso, largo, quattro zampe e l'obice sulla spalla.
#   KN_ IL FALCONIERE: sottile, antenne, l'Occhio in tre lenti.
# Ogni pezzo ha due strati: il GUSCIO intero e, sotto, il robot MOLTO rovinato (lamiere strappate, cavi che pendono, rame acceso, bruciature).
# Primo colpo: salta il guscio. Secondo: si stacca il pezzo. Stesse origini dei corpi I_* (Net/EyeAvatar::BuildRedBody), quindi stesse mosse.
#   K?_Busto GuscioPetto GuscioSchiena Testa GuscioTesta Braccio[S] Avambraccio[S] Coscia[S] Stinco[S], ognuno col suo Guscio
#   K?_Tamburo (gira nell'avambraccio destro) e K?_Arma1..3 (attorno al tamburo, a 120 gradi)      K?_Intero... = pezzo + guscio
# Uso: blender -b --factory-startup --python Tools/classi_seguaci_blender.py -- <cartella fbx> <cartella foto> [KF KA KN] [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import modelli_lib as ML
import dettagli_lib as DE
from incursore_blender import pistone, giunto, cavo, occhio, FERRO, FERRO_S, CROMO, GOMMA, OTTONE, LENTE, SPIA, BRACE

RUGGINE = Mat((0.420, 0.120, 0.045), 0.60, 0.15, edge=(0.42, 0.40, 0.38), var=0.45, groove=0.7)
RUGG_S = Mat((0.215, 0.070, 0.034), 0.66, 0.15, edge=(0.30, 0.28, 0.27), var=0.45, groove=0.7)
LAMIERA = Mat((0.360, 0.355, 0.345), 0.46, 0.45, edge=(0.52, 0.53, 0.55), var=0.35, groove=0.6)
LAM_S = Mat((0.170, 0.168, 0.165), 0.52, 0.45, edge=(0.34, 0.35, 0.36), var=0.35, groove=0.6)
BRUCIO = Mat((0.050, 0.040, 0.034), 0.85, 0.25, edge=(0.16, 0.13, 0.11), var=0.5, groove=0.9)
STRAPPO = Mat((0.300, 0.290, 0.280), 0.30, 0.90, edge=(0.60, 0.58, 0.56), var=0.4)
RAME = Mat((0.340, 0.130, 0.060), 0.35, 0.90, edge=(0.60, 0.32, 0.18), var=0.3)
FUSO = Mat((1.0, 0.36, 0.06), 0.35, 0.0, glow=0.85, var=0.35)
ROVENTE = Mat((0.95, 0.16, 0.03), 0.45, 0.2, glow=0.45, var=0.5)
SY = (-1, 1)
ML.FINEZZA[0] = 1.35


# ---------------------------------------------------------------- mattoni
def lastra(p, mat, c, size, R=None, viti=True, taper=1.0, n=(1, 0, 0)):
    """Una lastra bombata coi bulloni agli angoli della faccia che guarda verso n."""
    c = V(*c); size = V(*size); R = np.eye(3) if R is None else R; cuscino(p, mat, c, size, R, taper, 9.0, 7)
    if viti:
        n = V(*n); k = int(np.argmax(np.abs(n))); a, b = [i for i in range(3) if i != k]
        for sa in SY:
            for sb in SY:
                q = V(0, 0, 0); q[k] = n[k] * size[k] / 2; q[a] = sa * size[a] * 0.36; q[b] = sb * size[b] * 0.36; o = R @ q + c; cyl(p, FERRO, o - R @ n * 0.4, o + R @ n * 0.7, 0.62, 0.5, 6)
    return p


def squarcio(p, c, r, az, el, seme, mat=BRUCIO, spess=0.7, dente=16.0):
    """Quel che resta di una lastra: il bordo a denti, piegato in fuori, il metallo nudo dove si e' strappata."""
    rg = np.random.RandomState(seme); k = rg.uniform(-1, 1, 24)
    f = lambda s, o: dente * k[int((s + 1) * 5.4) + o] * (0.6 + 0.4 * math.sin(s * 17 + seme))
    shell(p, mat, c, r, az, el, spess, STRAPPO, 0.32, 26, 8, lo=lambda s: f(s, 0), hi=lambda s: f(s, 11), puff=0.25)


def cavi(p, o, n, lungo, seme, d=(0, 0, -1), r=0.42):
    """Cavi strappati che pendono: gomma, qualche giro di rame nudo e la punta accesa."""
    rg = np.random.RandomState(seme); o = V(*o); d = unit(V(*d))
    for i in range(n):
        L = lungo * rg.uniform(0.5, 1.1); a = o + rg.uniform(-1.6, 1.6, 3); s = rg.uniform(-1, 1, 3) * L * 0.35; m = a + d * L * 0.5 + s; e = a + d * L + s * rg.uniform(-0.6, 1.4) + V(0, 0, -L * 0.15)
        cavo(p, [a, m, e], r * rg.uniform(0.7, 1.3), GOMMA if i % 3 else RAME)
        for k in range(3): cavo(p, [e, e + rg.uniform(-1, 1, 3) * 1.1 + d * 1.2, e + rg.uniform(-1.6, 1.6, 3) + d * 2.4], 0.13, RAME)
        ball(p, SPIA, e + d * 0.4, 0.34, seg=8, ring=6)


def fori(p, centro, raggio, asse, n, seme):
    """Buchi di proiettile: il cratere nero e l'orlo alzato."""
    rg = np.random.RandomState(seme); a = unit(V(*asse)); u = unit(np.cross(a, V(0.2, 0.3, 1))); w = np.cross(a, u)
    for _ in range(n):
        q = V(*centro) + u * rg.uniform(-raggio, raggio) + w * rg.uniform(-raggio, raggio); s = rg.uniform(0.7, 1.4)
        cyl(p, STRAPPO, q - a * 0.5, q + a * 0.45, s * 1.25, s, 9); cyl(p, BRUCIO, q, q + a * 0.6, s * 0.8, None, 9)


def soffietto(p, a, b, r, n=7, mat=GOMMA):
    a, b = V(*a), V(*b)
    for i in range(n): t = (i + 0.5) / n; h = (b - a) / n * 0.42; c = a + (b - a) * t; cyl(p, mat, c - h, c + h, r, r * 0.97, 22, 0.28)
    cyl(p, FERRO_S, a, b, r * 0.8, None, 18)


def ossa(p, L, r, seme, x=0.0):
    """L'anima di un arto: trave, pistoni (uno spezzato), cavi, bruciature."""
    cyl(p, FERRO, (x, 0, -1), (x, 0, -L), r, r * 0.85, 16); pistone(p, (x + r * 1.7, r * 0.7, -2), (x + r * 1.3, r * 0.5, -L + 2), r * 0.42)
    q = V(x - r * 1.6, -r * 0.6, -3); cyl(p, FERRO, q, q + V(-0.6, -0.3, -L * 0.36), r * 0.42, None, 12); cyl(p, CROMO, q + V(-0.6, -0.3, -L * 0.36), q + V(-r * 1.1, -r * 0.6, -L * 0.52), r * 0.22, None, 10)   # spezzato
    cavo(p, [(x + r, -r * 1.4, -2), (x + r * 1.5, -r * 1.9, -L * 0.5), (x + r * 0.8, -r, -L + 1)], r * 0.22, GOMMA, 11); cavi(p, (x - r, r, -L * 0.42), 3, L * 0.28, seme)
    squarcio(p, (x, 0, -L * 0.30), (r * 2.3, r * 2.3, L * 0.30), (-70, 40), (-45, 30), seme); squarcio(p, (x, 0, -L * 0.72), (r * 2.1, r * 2.1, L * 0.26), (110, 215), (-40, 35), seme + 1)
    for z, k in ((-L * 0.2, 3), (-L * 0.8, 4)): cyl(p, LAM_S, (x, 0, z - 1), (x, 0, z + 1), r * 1.5, None, 20)


def tubone(p, mat, a, b, r, n=3, coda=0.0):
    """Una canna: corpo, anelli e bocca scavata."""
    a, b = V(*a), V(*b); d = unit(b - a); cyl(p, mat, a, b, r, r * 0.94, 24)
    for i in range(n): c = a + (b - a) * ((i + 0.6) / (n + 0.4)); cyl(p, FERRO_S, c - d * r * 0.35, c + d * r * 0.35, r * 1.18, None, 24)
    cyl(p, FERRO, b - d * r * 0.7, b + d * r * 0.25, r * 1.25, r * 1.18, 24); cyl(p, BRUCIO, b + d * r * 0.16, b + d * r * 0.30, r * 0.80, None, 20)


# ---------------------------------------------------------------- IL FONDITORE
class KF:
    altezza = 1.0

    def busto():
        p = Pezzo(); cyl(p, FERRO, (-3, 0, -6), (-3, 0, 52), 4.2, 3.8, 18)
        # la fornace: la bocca, il crogiolo, il metallo fuso che cola
        cyl(p, BRUCIO, (-9, 0, 26), (10.0, 0, 26), 13.5, 12.5, 30); cyl(p, ROVENTE, (9.5, 0, 26), (10.6, 0, 26), 11.2, None, 28); ball(p, FUSO, (9.6, 0, 24), (3.2, 8.4, 7.6), seg=20, ring=12)
        for k in range(5): cyl(p, FERRO, (11.6, -9.6, 18 + k * 4.2), (11.6, 9.6, 18 + k * 4.2), 0.75, None, 10)
        for y, l in ((-4, 9), (1.5, 14), (5, 7)): tube(p, FUSO, [V(11.5, y, 17), V(12.6, y * 1.05, 14), V(11.8, y * 1.1, 17 - l)], 0.9, 0.35, 8, 12)
        for s in SY:
            pistone(p, (3, s * 15, 6), (2, s * 17, 44), 1.9); cavo(p, [(-8, s * 9, 0), (-13, s * 14, 22), (-6, s * 10, 46)], 1.3, GOMMA, 17); cavi(p, (2, s * 15, 34), 5, 15, 11 + s, (0.5, s * 0.3, -1))
            squarcio(p, (0, 0, 28), (17, 21, 26), (s * 30, s * 95), (-20, 50), 21 + s); fori(p, (-12, s * 7, 30), 5, (-1, 0, 0), 4, 5 + s)
        soffietto(p, (-1, 0, -11), (-1, 0, 6), 9.0, 6); lastra(p, LAM_S, (0, 0, -8), (20, 27, 9)); lastra(p, BRUCIO, (-1, 0, 47), (19, 35, 8), viti=False)
        for y in (-9, 9): cyl(p, FERRO_S, (-1, y, 47), (-1, y * 1.05, 53), 2.2, 1.9, 14)
        return p

    def guscio_petto():
        p = Pezzo(); shell(p, RUGGINE, (-1, 0, 27), (19.5, 25, 27), (-88, -33), (-38, 62), 2.0, LAMIERA, 0.8, 16, 14, exp=3.2); shell(p, RUGGINE, (-1, 0, 27), (19.5, 25, 27), (33, 88), (-38, 62), 2.0, LAMIERA, 0.8, 16, 14, exp=3.2)
        band_ring(p, FERRO, (14.0, 0, 26), 14.6, 6.0, 2.6, rot(90), 40)
        for k in range(12): a = k * PI / 6; o = V(15.2, math.cos(a) * 14.6, 26 + math.sin(a) * 14.6); cyl(p, OTTONE, o, o + V(1.4, 0, 0), 1.05, 0.85, 6)
        lastra(p, RUGG_S, (9.5, 0, 47), (15, 27, 7), rot(-18), n=(0, 0, 1)); lastra(p, LAMIERA, (12.5, 0, 4), (6, 23, 9), rot(12))
        for y in (-7, 0, 7): lastra(p, LAM_S, (15.6, y, 4.5), (1.4, 4.6, 6.5), rot(12), viti=False)
        return p

    def guscio_schiena():
        p = Pezzo(); shell(p, RUGGINE, (-2, 0, 26), (18, 25, 27), (92, 268), (-35, 58), 2.0, LAMIERA, 0.8, 26, 14, exp=3.2)
        for s in SY:
            cyl(p, FERRO, (-17, s * 12, 14), (-18, s * 12.5, 74), 5.6, 5.0, 24); cyl(p, RUGGINE, (-18, s * 12.5, 70), (-18.2, s * 12.6, 79), 6.7, 6.3, 24); cyl(p, BRUCIO, (-18.2, s * 12.6, 78.4), (-18.2, s * 12.6, 79.4), 4.6, None, 20); cyl(p, ROVENTE, (-18.2, s * 12.6, 77.4), (-18.2, s * 12.6, 79.6), 2.8, None, 16)
            for z in (24, 40, 56): cyl(p, OTTONE, (-17.4, s * 12.2, z), (-17.4, s * 12.2, z + 2.4), 6.3, None, 24)
        lastra(p, RUGG_S, (-20, 0, 24), (7, 13, 32), n=(-1, 0, 0)); [cyl(p, FERRO_S, (-24, -5, 14 + k * 5), (-24, 5, 14 + k * 5), 0.9, None, 8) for k in range(5)]
        return p

    def testa():
        p = Pezzo(); soffietto(p, (0, 0, -9), (0, 0, 1), 4.6, 4); ball(p, BRUCIO, (0, 0, 6), (8.4, 8.2, 7.6), seg=24, ring=14, exp=3.0); occhio(p, (7.6, 0, 6.5), 3.6); squarcio(p, (0, 0, 7), (9.6, 9.6, 9), (50, 150), (-30, 55), 31); squarcio(p, (0, 0, 7), (9.6, 9.6, 9), (-140, -60), (-20, 60), 33)
        cavi(p, (3, 7, 3), 4, 8, 35, (0.3, 0.6, -1)); cavi(p, (-4, -7, 6), 3, 9, 36, (-0.3, -0.7, -0.8)); fori(p, (-7.6, 0, 8), 3, (-1, 0, 0.2), 3, 37); return p

    def guscio_testa():
        p = Pezzo(); shell(p, RUGGINE, (0, 0, 5), (11.6, 11.8, 12.5), (34, 326), (-32, 88), 1.6, LAMIERA, 0.6, 30, 14, exp=3.4); lastra(p, RUGG_S, (8.6, 0, 14.0), (7.5, 19, 3.4), rot(-14), n=(0, 0, 1)); lastra(p, LAMIERA, (9.4, 0, -2.2), (5.0, 16, 6.0), rot(14))
        for s in SY: lastra(p, RUGG_S, (9.0, s * 8.2, 5.6), (4.6, 4.4, 13), rot(0, s * 24), viti=False)
        for y in (-4, 0, 4): cyl(p, BRUCIO, (11.6, y, -2.4), (12.4, y, -2.4), 1.0, None, 10)
        return p

    def braccio(): p = Pezzo(); ball(p, FERRO, (0, 0, 0), 7.6, seg=24, ring=16); ossa(p, 26, 3.0, 41); giunto(p, (0, 0, -27.7), 5.0, 9.0); return p

    def guscio_braccio():
        p = Pezzo(); shell(p, RUGGINE, (0, 2.0, -2), (15.5, 14, 13.5), (-60, 240), (-18, 86), 2.2, LAMIERA, 0.9, 28, 12, exp=3.0); loft(p, LAMIERA, [(0, 0, -9), (0, 0, -12), (0, 0, -22), (0, 0, -24.5)], [(8.4, 8.4), (9.2, 9.0), (8.6, 8.4), (7.4, 7.2)], seg=26, exp=4.5)
        for a in range(0, 360, 60): r = math.radians(a); o = V(math.cos(r) * 8.6, math.sin(r) * 8.4, -17); cyl(p, FERRO, o, o * V(1.12, 1.12, 1), 0.9, 0.7, 6)
        return p

    def avambraccio(): p = Pezzo(); ossa(p, 13, 2.7, 45); cyl(p, FERRO_S, (0, 0, -11), (0, 0, -15), 6.4, None, 26); return p

    def guscio_avambraccio(): p = Pezzo(); loft(p, RUGGINE, [(0, 0, -1), (0, 0, -3), (0, 0, -11), (0, 0, -13.5)], [(8.0, 8.0), (9.4, 9.4), (10.2, 10.2), (9.0, 9.0)], seg=28, exp=4.0); cyl(p, OTTONE, (0, 0, -6), (0, 0, -8), 10.1, None, 28); return p

    def mano(p, dita=3, L=11.0, mat=LAM_S):
        """La pinza: tre dita d'acciaio attorno al palmo."""
        cyl(p, FERRO, (0, 0, -14), (0, 0, -21), 5.6, 6.4, 22); cyl(p, ROVENTE, (0, 0, -20.6), (0, 0, -21.8), 3.4, None, 18)
        for k in range(dita): a = 2 * PI * k / dita + 0.5; d = V(math.cos(a), math.sin(a), 0); q = V(0, 0, -20) + d * 5.6; e = q + d * 3.4 + V(0, 0, -L * 0.5); t = e - d * 3.6 + V(0, 0, -L * 0.55); cyl(p, mat, q, e, 2.0, 1.7, 12); ball(p, FERRO, e, 2.1, seg=12, ring=8); cyl(p, mat, e, t, 1.7, 0.7, 12)

    def avambraccio_s(): p = Pezzo(); ossa(p, 14, 2.7, 47); KF.mano(p); cavi(p, (2, 4, -12), 3, 8, 48); return p

    def coscia(): p = Pezzo(); ossa(p, 43, 4.0, 51); giunto(p, (0, 0, -46.8), 6.2, 11.0); return p

    def guscio_coscia(): p = Pezzo(); loft(p, RUGGINE, [(0, 1, -2), (0.5, 1, -6), (1.0, 0.8, -26), (0.8, 0.5, -38), (0.5, 0.5, -40)], [(9.5, 9), (12, 11), (11.5, 10.5), (9.8, 9.2), (8.6, 8.2)], seg=28, exp=4.0); lastra(p, LAMIERA, (11.8, 1, -17), (3, 13, 19)); lastra(p, RUGG_S, (0.5, 11.5, -19), (13, 3, 20), n=(0, 1, 0)); return p

    def stinco():
        p = Pezzo(); ossa(p, 40, 3.6, 55); lastra(p, LAM_S, (4, 0, -47), (27, 15, 7), viti=False); lastra(p, FERRO_S, (4, 0, -50.2), (29, 17, 2.6), viti=False); pistone(p, (9, 0, -22), (12, 0, -44), 1.5); return p

    def guscio_stinco():
        p = Pezzo(); loft(p, RUGGINE, [(1, 0, -3), (1.5, 0, -7), (1, 0, -28), (1.5, 0, -41), (1.5, 0, -43)], [(8.6, 8), (11.2, 10.4), (12.6, 11.6), (14.0, 12.6), (12.6, 11.4)], seg=28, exp=4.4); shell(p, LAMIERA, (3, 0, 0), (12, 10.5, 9), (-75, 75), (-50, 60), 1.8, FERRO, 0.6)
        lastra(p, LAMIERA, (13.6, 0, -24), (2.8, 13, 21)); lastra(p, RUGG_S, (12, 0, -45.5), (19, 21, 8.5), rot(-10), n=(0, 0, 1)); return p

    def arma1():
        """MAGLIO: la testa di una pressa col percussore rovente."""
        p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, -13), 3.0, 3.4, 18); pistone(p, (3.4, 0, -1), (3.4, 0, -14), 1.0); pistone(p, (-3.4, 0, -1), (-3.4, 0, -14), 1.0); lastra(p, RUGGINE, (0, 0, -19), (16, 14, 11), n=(0, 1, 0)); lastra(p, LAMIERA, (0, 0, -25), (18, 16, 3.4), viti=False)
        for x in (-5.4, 0, 5.4):
            for y in (-4.6, 0, 4.6): cyl(p, FERRO, (x, y, -26), (x, y, -29.4), 2.2, 0.7, 4)
        band_ring(p, ROVENTE, (0, 0, -14.0), 4.6, 1.2, 0.9, None, 28); return p

    def arma2():
        """RIVETTATRICE: canna corta, caricatore a nastro di rivetti."""
        p = Pezzo(); lastra(p, RUGGINE, (0, 0, -7), (8, 8, 14), n=(1, 0, 0)); tubone(p, LAMIERA, (0, 0, -13), (0, 0, -29), 2.5, 3)
        for k in range(9): a = k * 0.42; o = V(4.6 + 4.4 * math.sin(a), -4.4 * math.cos(a) + 1, -6 - k * 0.5); cyl(p, OTTONE, o, o + V(0, 0, -5), 0.85, 0.5, 8); cyl(p, OTTONE, o + V(0, 0, 0.6), o, 1.2, None, 8)
        return p

    def arma3():
        """COLATA: il becco del crogiolo, col metallo fuso dentro."""
        p = Pezzo(); loft(p, RUGG_S, [(0, 0, 0), (0, 0, -6), (0, 0, -15), (0, 0, -19)], [(4, 4), (6.4, 6.4), (5.4, 5.4), (4.4, 4.4)], seg=24); loft(p, FERRO, [(0, 0, -18), (1, 0, -23), (3.4, 0, -28)], [(4.2, 4.2), (3.8, 4.6), (3.4, 5.4)], seg=22, exp=2.8); ball(p, FUSO, (3.6, 0, -27.8), (2.6, 4.4, 1.2), seg=16, ring=8)
        cyl(p, ROVENTE, (0, 0, -8), (0, 0, -10), 6.5, None, 24); cavo(p, [(5, 0, -2), (9, 0, -8), (6, 0, -15)], 1.0, GOMMA, 9); return p


# ---------------------------------------------------------------- L'ARTIGLIERE
class KA:
    altezza = 0.93

    def busto():
        p = Pezzo(); cyl(p, FERRO, (0, 0, -6), (0, 0, 14), 13.5, 12.5, 32); cyl(p, FERRO_S, (0, 0, 12), (0, 0, 17), 15.5, None, 36)      # la ralla della torretta
        cyl(p, FERRO, (-2, 0, 15), (-2, 0, 50), 4.0, 3.4, 16); lastra(p, BRUCIO, (0, 0, 30), (23, 29, 25), viti=False)
        for s in SY: pistone(p, (6, s * 13, 18), (3, s * 15, 46), 1.8); squarcio(p, (0, 0, 30), (17, 21, 20), (s * 20, s * 110), (-40, 45), 61 + s); cavi(p, (6, s * 12, 28), 5, 16, 63 + s, (0.6, s * 0.4, -1)); cyl(p, OTTONE, (-9, s * 8, 20), (-9, s * 8, 42), 3.2, None, 16)
        for k in range(4): cyl(p, FERRO, (12.4, -9, 20 + k * 6), (12.4, 9, 20 + k * 6), 0.9, None, 8)
        cyl(p, ROVENTE, (12.0, 0, 29), (13.2, 0, 29), 3.2, None, 18); fori(p, (12.4, 0, 36), 7, (1, 0, 0), 5, 67); lastra(p, LAM_S, (0, 0, 47), (18, 32, 7), viti=False)
        # le zampe dietro (le davanti sono le gambe del corpo): si piantano a terra
        for s in SY:
            a, b, c = V(-9, s * 9, 0), V(-34, s * 21, -36), V(-42, s * 25, -93); cyl(p, LAM_S, a, b, 4.0, 3.4, 16); ball(p, FERRO, b, 5.0, seg=16, ring=10); cyl(p, LAM_S, b, c, 3.2, 2.4, 16); pistone(p, a + V(-3, 0, 5), b + V(3, 0, 12), 1.3); cyl(p, FERRO_S, c, c + V(0, 0, -2.6), 6.5, 7.5, 6)
        return p

    def guscio_petto():
        p = Pezzo(); shell(p, LAMIERA, (0, 0, 29), (20, 25, 25), (-86, 86), (-52, 52), 2.4, FERRO, 0.8, 30, 14, exp=4.0); lastra(p, RUGGINE, (20.6, 0, 40), (5, 34, 15), rot(-14)); lastra(p, LAM_S, (21.2, 0, 17), (5, 30, 12), rot(14))
        lastra(p, FERRO_S, (20.0, 0, 28.5), (4, 27, 7), viti=False)
        for k in range(7): cyl(p, FERRO if k % 2 else BRUCIO, (22.2, -11.4 + k * 3.8, 25.8), (22.2, -11.4 + k * 3.8, 31.2), 1.1, None, 8)
        for y in (-13, 13): lastra(p, LAMIERA, (18.6, y * 1.35, 28), (5, 5, 30), rot(0, y * 2.2))
        for s in SY: lastra(p, RUGG_S, (13, s * 14, 2), (12, 13, 11), rot(0, s * 34))
        return p

    def guscio_schiena():
        """La corazza dietro, il cassone dei proiettili e L'OBICE sulla spalla destra."""
        p = Pezzo(); shell(p, LAMIERA, (0, 0, 29), (19, 25, 25), (94, 266), (-52, 52), 2.4, FERRO, 0.8, 26, 14, exp=4.0); lastra(p, RUGG_S, (-24, -8, 28), (13, 22, 28), n=(-1, 0, 0))
        for k in range(4): cyl(p, OTTONE, (-24, -16 + k * 5.4, 42), (-24, -16 + k * 5.4, 48), 2.2, 0.8, 14)
        a, b = V(-26, 21, 52), V(50, 23, 78); d = unit(b - a); cyl(p, FERRO, V(-4, 17, 44), V(0, 21, 58), 5.4, 5.0, 20); cyl(p, RUGGINE, a, a + d * 34, 8.6, 7.6, 28); tubone(p, LAMIERA, a + d * 33, b, 5.6, 4); cyl(p, FERRO_S, a - d * 5, a, 7.4, 8.6, 28)
        pistone(p, a + d * 10 + V(0, 0, 9), a + d * 52 + V(0, 0, 7), 1.6); cyl(p, FERRO, b - d * 9, b + d * 1.5, 7.6, None, 8); return p

    def testa():
        p = Pezzo(); soffietto(p, (0, 0, -8), (0, 0, 0), 6.0, 3); lastra(p, BRUCIO, (0, 0, 4), (15, 17, 9), viti=False); occhio(p, (7.4, -2.6, 4.6), 3.3); cyl(p, FERRO_S, (6.8, 4.6, 6.2), (8.6, 4.6, 6.2), 1.9, None, 16); cyl(p, SPIA, (8.4, 4.6, 6.2), (9.0, 4.6, 6.2), 1.1, None, 12)
        squarcio(p, (0, 0, 4), (10.5, 11.5, 8), (60, 200), (-30, 50), 71); cavi(p, (-2, 7, 2), 4, 9, 72, (0, 0.7, -1)); cavi(p, (2, -8, 3), 3, 7, 73, (0.4, -0.7, -1)); return p

    def guscio_testa():
        p = Pezzo(); lastra(p, LAMIERA, (-1.5, 0, 10.4), (19, 22, 4.4), rot(-6), n=(0, 0, 1)); lastra(p, RUGGINE, (8.2, 0, -1.6), (5, 19, 5), rot(16))
        for s in SY: lastra(p, LAMIERA, (-0.5, s * 10.6, 4), (18, 3.4, 11), n=(0, s, 0)); lastra(p, RUGG_S, (-10, s * 5, 4), (3.2, 10, 11), n=(-1, 0, 0))
        cyl(p, FERRO, (-5, -7, 12), (-5, -7, 25), 0.7, 0.4, 8); return p

    def braccio(): p = Pezzo(); ball(p, FERRO, (0, 0, 0), 7.0, seg=24, ring=16); ossa(p, 26, 2.8, 81); giunto(p, (0, 0, -27.7), 4.8, 8.6); return p

    def guscio_braccio():
        p = Pezzo(); lastra(p, LAMIERA, (0, 6.5, -1), (24, 11, 21), rot(0, 0, -12), n=(0, 1, 0)); lastra(p, RUGGINE, (0, 12.4, -2), (16, 2.6, 13), rot(0, 0, -12), n=(0, 1, 0)); loft(p, LAM_S, [(0, 0, -10), (0, 0, -12), (0, 0, -22), (0, 0, -24)], [(7.2, 7.2), (8.2, 8.2), (7.8, 7.8), (6.8, 6.8)], seg=24, exp=5.0); return p

    def avambraccio(): p = Pezzo(); ossa(p, 13, 2.7, 85); cyl(p, FERRO_S, (0, 0, -11), (0, 0, -15), 6.2, None, 26); return p

    def guscio_avambraccio(): p = Pezzo(); loft(p, LAMIERA, [(0, 0, -1), (0, 0, -3), (0, 0, -11), (0, 0, -13.5)], [(7.8, 7.8), (9.2, 9.2), (9.8, 9.8), (8.6, 8.6)], seg=28, exp=6.0); lastra(p, RUGGINE, (0, 9.6, -7), (9, 2.4, 8), n=(0, 1, 0)); return p

    def avambraccio_s():
        """Il tamburo dei proiettili col braccio che li carica."""
        p = Pezzo(); ossa(p, 13, 2.7, 87); cyl(p, FERRO_S, (0, -6, -19), (0, 6, -19), 8.6, None, 30)
        for k in range(6): a = k * PI / 3; o = V(math.cos(a) * 5.4, 0, -19 + math.sin(a) * 5.4); cyl(p, OTTONE, o + V(0, 5.6, 0), o + V(0, 8.4, 0), 2.1, 1.0, 14); cyl(p, BRUCIO, o + V(0, -6.3, 0), o + V(0, -5.9, 0), 2.1, None, 14)
        for y in (-3, 3): cyl(p, LAM_S, (5, y, -26), (8, y * 1.1, -34), 1.6, 0.8, 10)
        cavi(p, (-3, 3, -11), 3, 8, 88); return p

    def coscia(): p = Pezzo(); ossa(p, 43, 3.7, 91); giunto(p, (0, 0, -46.8), 5.8, 10.0); return p

    def guscio_coscia(): p = Pezzo(); loft(p, LAMIERA, [(1, 1, -2), (1.5, 1, -6), (2, 1.2, -24), (1.2, 0.8, -38), (1, 0.8, -40)], [(8.6, 8), (11, 10), (10.4, 9.4), (8.4, 7.8), (7.4, 7)], seg=8, exp=2.6); lastra(p, RUGGINE, (12.4, 1.5, -17), (3, 12, 18)); return p

    def stinco():
        p = Pezzo(); ossa(p, 39, 3.4, 95); cyl(p, FERRO_S, (1, 0, -36), (2, 0, -43), 5, 6.5, 12); cyl(p, FERRO_S, (2, 0, -42), (2, 0, -47), 6.5, 11, 8); cyl(p, FERRO, (2, 0, -47), (2, 0, -51), 12.5, 12.5, 8)
        for a in range(4): r = a * PI / 2 + PI / 4; q = V(2 + math.cos(r) * 12, math.sin(r) * 12, -46); cyl(p, LAM_S, q, q + V(math.cos(r) * 5, math.sin(r) * 5, -5.2), 2.2, 0.7, 8)
        return p

    def guscio_stinco(): p = Pezzo(); loft(p, LAMIERA, [(1, 0, -4), (1.5, 0, -7), (1.5, 0, -24), (1.8, 0, -38), (1.8, 0, -40.5)], [(7.4, 7), (9.6, 9), (9.4, 8.6), (12.4, 11.4), (11.2, 10.2)], seg=8, exp=2.6); lastra(p, RUGGINE, (11.8, 0, -20), (3, 12, 24)); shell(p, FERRO, (3, 0, 0), (11, 10, 8.5), (-75, 75), (-50, 60), 1.8, LAMIERA, 0.6); return p

    def arma1(): p = Pezzo(); lastra(p, RUGGINE, (0, 0, -6), (10, 10, 12), n=(1, 0, 0)); tubone(p, LAMIERA, (0, 0, -11), (0, 0, -31), 4.3, 3); pistone(p, (5.6, 0, -4), (5.4, 0, -22), 1.0); return p   # OBICE

    def arma2():
        """ROTANTE: sei canne."""
        p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, -10), 5.0, 4.6, 24); cyl(p, FERRO_S, (0, 0, -10), (0, 0, -32), 1.0, None, 10)
        for k in range(6): a = k * PI / 3; o = V(math.cos(a) * 2.8, math.sin(a) * 2.8, 0); cyl(p, CROMO, o + V(0, 0, -9), o + V(0, 0, -34), 0.95, None, 10); cyl(p, BRUCIO, o + V(0, 0, -33.8), o + V(0, 0, -34.3), 0.6, None, 8)
        for z in (-16, -26, -32): cyl(p, FERRO_S, (0, 0, z), (0, 0, z - 1.8), 4.3, None, 24)
        lastra(p, OTTONE, (5.4, 0, -5), (5, 6, 8), viti=False); return p

    def arma3():
        """CONTRACCOLPO: la campana che spinge via."""
        p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, -9), 3.8, 4.4, 20); loft(p, RUGG_S, [(0, 0, -8), (0, 0, -13), (0, 0, -20), (0, 0, -23)], [(4.4, 4.4), (5.4, 5.4), (9.0, 9.0), (9.8, 9.8)], seg=28); cyl(p, BRUCIO, (0, 0, -22.6), (0, 0, -23.4), 8.4, None, 28); band_ring(p, ROVENTE, (0, 0, -23.4), 5.6, 0.9, 0.7, None, 30); ball(p, SPIA, (0, 0, -23.2), 2.0, seg=14, ring=8)
        for a in range(3): r = a * 2 * PI / 3; pistone(p, (math.cos(r) * 4.6, math.sin(r) * 4.6, -1), (math.cos(r) * 7.4, math.sin(r) * 7.4, -17), 0.8)
        return p


# ---------------------------------------------------------------- IL FALCONIERE
class KN:
    altezza = 1.06

    def busto():
        p = Pezzo()
        for k in range(9): z = -6 + k * 6.4; cyl(p, FERRO, (-3 + 1.6 * math.sin(k * 0.5), 0, z), (-3 + 1.6 * math.sin(k * 0.5), 0, z + 4.6), 3.4 - 0.08 * k, 2.8, 16); cyl(p, GOMMA, (-3, 0, z + 4), (-3, 0, z + 7), 2.0, None, 12)
        for k in range(5):
            z = 24 + k * 5.4; w = 13.5 - 1.1 * abs(k - 3)
            for s in SY:
                pts = [V(-5, s * 2, z + 2), V(-3, s * w, z + 1), V(7, s * w * 0.8, z - 2), V(9.5, s * 2.4, z - 3)]
                if (k, s) in ((1, 1), (3, -1)): pts = pts[:2] + [V(3, s * (w + 3), z - 4)]          # le costole spezzate
                tube(p, LAM_S, pts, 1.15, 0.8, 8, 14)
        ball(p, ROVENTE, (2.0, 0, 35), (5.0, 5.4, 7.0), seg=20, ring=14); band_ring(p, OTTONE, (2, 0, 35), 6.4, 1.6, 0.8, rot(90), 30); cavi(p, (6, 5, 26), 6, 20, 101, (0.5, 0.3, -1)); cavi(p, (3, -7, 32), 5, 18, 103, (0.3, -0.5, -1))
        lastra(p, LAM_S, (-1, 0, 50), (13, 30, 5), viti=False); lastra(p, FERRO_S, (-1, 0, -6), (12, 20, 9), viti=False); squarcio(p, (-1, 0, 34), (13, 17, 20), (30, 100), (0, 60), 105); squarcio(p, (-1, 0, 20), (11, 14, 18), (-120, -40), (-40, 30), 107); fori(p, (-1, 0, 53), 6, (0, 0, 1), 3, 109); return p

    def guscio_petto():
        p = Pezzo(); shell(p, LAMIERA, (-1, 0, 35), (12.5, 16.5, 20), (-82, 82), (-30, 58), 1.4, FERRO, 0.5, 28, 14, exp=2.5, lo=lambda s: -26 * (1 - abs(s)) ** 1.3); shell(p, RUGGINE, (-0.6, 0, 37), (13.8, 17.4, 18), (-26, 26), (-24, 52), 1.2, OTTONE, 0.5, 14, 12, exp=2.5)
        for z in (30, 36, 42): cyl(p, FERRO_S, (11.6, 0, z), (14.2, 0, z), 1.9, None, 16); cyl(p, LENTE, (14.0, 0, z), (14.6, 0, z), 1.2, None, 14)
        for k in range(3): shell(p, LAM_S, (-1, 0, 13 - k * 5), (10.5, 12.5 + k * 0.6, 5), (-80, 80), (-40, 40), 1.0, None, 0.4)
        return p

    def guscio_schiena():
        """Lo zaino con le antenne e il mantello di strisce di lamiera."""
        p = Pezzo(); shell(p, LAMIERA, (-1, 0, 35), (12.0, 16.5, 20), (98, 262), (-40, 58), 1.4, FERRO, 0.5, 24, 14, exp=2.5); lastra(p, RUGG_S, (-15, 0, 36), (9, 18, 25), n=(-1, 0, 0))
        for s in SY:
            for x, y, h, r in ((-15, 7, 60, 0.65), (-13, 3, 44, 0.5), (-17, 10.5, 36, 0.5)):
                a = V(x, s * y, 47); b = a + V(-6, s * h * 0.22, h); cyl(p, FERRO, a, b, r, r * 0.45, 8); ball(p, SPIA, b, 1.15, seg=10, ring=8)
                for q in (0.45, 0.7): c = a + (b - a) * q; cyl(p, FERRO_S, c - V(0, 3.4, 0), c + V(0, 3.4, 0), 0.32, None, 6)
        band_ring(p, OTTONE, (-20.4, 0, 40), 6.4, 1.4, 0.7, rot(90), 30); ball(p, LENTE, (-20.2, 0, 40), (1.0, 2.2, 2.2), seg=14, ring=10)
        for k in range(7): y = -13.5 + k * 4.5; grid_plate(p, RUGG_S if k % 2 else LAM_S, (lambda y: lambda u, w: (V(-12 - 11 * u - 3 * math.sin(u * 3), y * (1 + 0.45 * u) + (w - 0.5) * 4.7, 20 - (52 + 6 * math.sin(y)) * u), V(-0.95, 0, -0.2)))(y), 12, 4, 0.6, FERRO, 0.22)
        return p

    def testa():
        p = Pezzo(); soffietto(p, (0, 0, -10), (0, 0, 0), 3.0, 5); ball(p, BRUCIO, (-0.5, 0, 7), (7.6, 6.2, 9.0), seg=24, ring=16); occhio(p, (6.4, 0, 9), 2.6); occhio(p, (5.6, -3.6, 4.2), 1.35, (0.9, -0.35, -0.1)); occhio(p, (5.6, 3.6, 4.2), 1.35, (0.9, 0.35, -0.1))
        squarcio(p, (-0.5, 0, 7), (8.6, 7.4, 10), (40, 170), (-10, 65), 111); cavi(p, (-3, -5.5, 5), 5, 10, 112, (-0.2, -0.6, -1)); cavi(p, (1, 5, 0), 3, 7, 113); return p

    def guscio_testa():
        p = Pezzo(); shell(p, LAMIERA, (-0.5, 0, 6.5), (9.6, 8.4, 12.5), (42, 318), (-40, 88), 1.2, FERRO, 0.4, 28, 16, exp=2.2); shell(p, RUGGINE, (-0.2, 0, 7), (10.4, 8.8, 12.5), (-44, 44), (36, 86), 1.2, OTTONE, 0.4, 16, 8); shell(p, LAMIERA, (0, 0, 5.5), (9.4, 7.8, 11), (-42, 42), (-68, -24), 1.2, FERRO, 0.4, 14, 8)
        for s in SY: cyl(p, FERRO, (-2, s * 8, 9), (-2, s * 10.6, 9), 3.2, 2.7, 18); cyl(p, FERRO, (-2, s * 10, 9), (-9, s * 13, 31), 0.6, 0.25, 8)
        return p

    def braccio(): p = Pezzo(); ball(p, FERRO, (0, 0, 0), 4.6, seg=22, ring=14); ossa(p, 26, 1.7, 121); giunto(p, (0, 0, -27.7), 3.1, 5.6); return p

    def guscio_braccio(): p = Pezzo(); shell(p, LAMIERA, (0, 1, 0), (8.8, 8.6, 9.6), (-50, 230), (-26, 84), 1.2, OTTONE, 0.4, 24, 12); loft(p, RUGG_S, [(0, 0, -8), (0, 0, -10), (0, 0, -21), (0, 0, -23.5)], [(4.4, 4.4), (5.2, 5.0), (4.4, 4.3), (3.6, 3.6)], seg=22, exp=2.8); return p

    def avambraccio(): p = Pezzo(); ossa(p, 13, 1.7, 125); cyl(p, FERRO_S, (0, 0, -11), (0, 0, -15), 4.6, None, 24); return p

    def guscio_avambraccio(): p = Pezzo(); loft(p, LAMIERA, [(0, 0, -1), (0, 0, -3), (0, 0, -11), (0, 0, -13.5)], [(4.6, 4.6), (5.8, 5.6), (6.8, 6.6), (6.0, 5.8)], seg=24, exp=2.8); cyl(p, OTTONE, (0, 0, -9.4), (0, 0, -10.6), 6.9, None, 26); return p

    def avambraccio_s():
        """La mano lunga che regge il falco."""
        p = Pezzo(); ossa(p, 21, 1.6, 127); ball(p, LAM_S, (0, 0, -24.5), (2.6, 3.8, 4.4), seg=18, ring=12)
        for k in range(4): y = -3 + k * 2.0; a, b, c = V(0.4, y, -28), V(1.6, y * 1.25, -33.5), V(4.0, y * 1.2, -38); cyl(p, FERRO, a, b, 0.85, 0.7, 10); ball(p, OTTONE, b, 0.9, seg=10, ring=7); cyl(p, FERRO, b, c, 0.7, 0.28, 10)
        cyl(p, FERRO, (1, -3.6, -24), (4.6, -5.6, -29), 0.85, 0.4, 10); cavi(p, (-2, 1, -18), 3, 8, 128); return p

    def coscia(): p = Pezzo(); ossa(p, 43, 2.2, 131); giunto(p, (0, 0, -46.8), 3.8, 6.4); return p

    def guscio_coscia(): p = Pezzo(); loft(p, LAMIERA, [(0, 0.5, -3), (0.6, 0.5, -7), (1.0, 0.3, -26), (0.4, 0, -40), (0.2, 0, -42)], [(5.6, 5.4), (7.4, 6.8), (6.6, 6.0), (4.8, 4.6), (4.0, 4.0)], seg=24, exp=2.6); shell(p, RUGGINE, (1, 0, -20), (8.4, 7.4, 17), (-55, 55), (-50, 60), 1.2, OTTONE, 0.4); return p

    def stinco():
        p = Pezzo(); ossa(p, 38, 1.9, 135); cyl(p, LAM_S, (0, 0, -37), (4, 0, -47), 2.4, 2.0, 14)
        for y in (-3.4, 0, 3.4): cyl(p, FERRO, (3, y * 0.5, -46), (15, y * 1.7, -50), 1.7, 0.7, 10)
        cyl(p, FERRO, (3, 0, -46), (-8, 0, -50), 1.6, 0.7, 10); return p

    def guscio_stinco(): p = Pezzo(); loft(p, RUGGINE, [(0.5, 0, -3), (1.2, 0, -8), (0.2, 0, -24), (0, 0, -38), (0, 0, -40)], [(4.6, 4.4), (6.6, 6.0), (5.4, 5.0), (3.8, 3.6), (3.2, 3.2)], seg=24, exp=2.5); shell(p, LAMIERA, (1.6, 0, 0), (6.4, 5.6, 8.4), (-75, 75), (-55, 65), 1.2, OTTONE, 0.4); return p

    def arma1():
        """IMPULSO: due binari lunghi e il nucleo in mezzo."""
        p = Pezzo(); lastra(p, LAMIERA, (0, 0, -5), (6, 5, 10), viti=False)
        for s in SY: lastra(p, LAM_S, (0, s * 1.9, -23), (2.4, 1.4, 30), viti=False)
        for z in range(-12, -37, -4): cyl(p, RAME, (0, 0, z), (0, 0, z - 1.4), 1.5, None, 14)
        cyl(p, SPIA, (0, 0, -10), (0, 0, -37), 0.55, None, 10); cyl(p, FERRO, (4, 0, -6), (4, 0, -14), 1.3, None, 14); cyl(p, LENTE, (4, 0, -13.8), (4, 0, -14.6), 0.9, None, 12); return p

    def arma2():
        """ARTIGLIO A RAZZO: le tre dita chiuse a falce sul rocchetto del cavo; quello che vola e' AB_Artiglio."""
        p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, -14), 3.0, 3.6, 22); cyl(p, RUGGINE, (0, 0, -4), (0, 0, -9), 4.2, None, 22); cyl(p, OTTONE, (0, 0, -12), (0, 0, -14.5), 4.5, None, 24); cyl(p, RAME, (0, -3.6, -6.5), (0, 3.6, -6.5), 4.6, None, 24)
        for k in range(3):
            a = k * 2 * PI / 3; d = V(math.cos(a), math.sin(a), 0); loft(p, LAMIERA, [d * 3.2 + V(0, 0, -14), d * 6.8 + V(0, 0, -19), d * 6.6 + V(0, 0, -25)], [(1.5, 1.8), (1.3, 1.6), (1.0, 1.2)], d, 12, 4); tube(p, CROMO, [d * 6.6 + V(0, 0, -24.5), d * 5.6 + V(0, 0, -30), d * 1.6 + V(0, 0, -35)], 1.1, 0.12, 10, 16); pistone(p, d * 2 + V(0, 0, -13), d * 5.4 + V(0, 0, -20), 0.55)
        occhio(p, (0, 0, -15.5), 1.8, (0, 0, -1)); return p

    def arma3():
        """FASCIO: la parabola che ripara i mezzi e brucia i nemici."""
        p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, -12), 2.6, 2.2, 16); loft(p, OTTONE, [(0, 0, -11), (0, 0, -14), (0, 0, -18), (0, 0, -20)], [(2.2, 2.2), (4.2, 4.2), (6.6, 6.6), (7.2, 7.2)], seg=28); cyl(p, BRUCIO, (0, 0, -19.6), (0, 0, -20.4), 6.3, None, 28); ball(p, LENTE, (0, 0, -20.6), 2.2, seg=16, ring=10); band_ring(p, SPIA, (0, 0, -20.5), 4.6, 0.5, 0.5, None, 28)
        for k in range(3): a = k * 2 * PI / 3; cyl(p, FERRO, (math.cos(a) * 6.6, math.sin(a) * 6.6, -19), (0, 0, -28), 0.45, 0.35, 8)
        ball(p, SPIA, (0, 0, -28), 0.9, seg=10, ring=8); return p


CLASSI = {"KF": KF, "KA": KA, "KN": KN}
_fatti = {}


def uno(k, n):
    """Un pezzo, fatto una volta sola."""
    if (k, n) not in _fatti:
        p = getattr(CLASSI[k], n)(); g = n.startswith("guscio"); fitto = {"arma1": 0.5, "arma2": 0.5, "arma3": 0.5}.get(n, 1.5 if n in ("guscio_petto", "guscio_schiena") else 1.0 if g else 0.7)
        p.join(DE.robot(p, sum(map(ord, k + n)), (LAMIERA if k == "KF" else RUGGINE) if g else LAM_S, BRUCIO, CROMO if g else FERRO_S, OTTONE, fitto)); _fatti[(k, n)] = p
    return _fatti[(k, n)]


def guscio_avambraccio_s(k):
    p = Pezzo(); q = uno(k, "guscio_avambraccio"); p.join(q); return p


def tamburo(k):
    """Il mozzo che gira: i tre attacchi delle armi."""
    p = Pezzo(); r = 5.2 if k != "KN" else 3.9; cyl(p, FERRO, (0, 0, 0), (0, 0, -5), r, r * 0.92, 28); cyl(p, OTTONE, (0, 0, -1.6), (0, 0, -2.8), r * 1.08, None, 28); cyl(p, FERRO_S, (0, 0, -5), (0, 0, -8), r * 0.4, None, 14)
    for i in range(3): a = 2 * PI * i / 3; d = V(math.cos(a), math.sin(a), 0); cyl(p, LAM_S, d * r * 0.6 + V(0, 0, -2.5), d * r * 1.55 + V(0, 0, -2.5), 1.7, 1.5, 12)
    return p


def armato(k, scelta=0):
    """Il tamburo con le tre armi: quella scelta sta in cima, distesa; le altre due ripiegate all'indietro."""
    p = Pezzo(); p.join(tamburo(k)); r = 5.2 if k != "KN" else 3.9
    for i in range(3):
        a = (i - scelta) * 120; g = math.radians(a); d = V(math.cos(g), math.sin(g), 0); W = uno(k, "arma%d" % (i + 1)); Rz = np.array([[math.cos(g), -math.sin(g), 0], [math.sin(g), math.cos(g), 0], [0, 0, 1.0]])
        if i == scelta: p.join(W, Rz, d * r * 1.1 + V(0, 0, -3))
        else: p.join(W, Rz @ rot(118), d * r * 1.6 + V(0, 0, -3), 0.62)
    return p


LATI = ("Braccio", "Avambraccio", "Coscia", "Stinco")
_nomi = {"Busto": "busto", "GuscioPetto": "guscio_petto", "GuscioSchiena": "guscio_schiena", "Testa": "testa", "GuscioTesta": "guscio_testa", "Arma1": "arma1", "Arma2": "arma2", "Arma3": "arma3"}


def pezzo(k, n):
    """Il pezzo col suo nome di gioco (senza il prefisso della classe)."""
    if n == "Tamburo": return tamburo(k)
    if n.startswith("Intero"):
        r = n[6:]; p = Pezzo()
        if r == "Busto": [p.join(uno(k, q)) for q in ("busto", "guscio_petto", "guscio_schiena")]
        elif r == "Testa": [p.join(uno(k, q)) for q in ("testa", "guscio_testa")]
        else: p.join(pezzo(k, r)); s = r.endswith("S"); p.join(pezzo(k, "Guscio" + r))
        return p
    if n in _nomi: return Pezzo().join(uno(k, _nomi[n]))
    g = n.startswith("Guscio"); r = n[6:] if g else n; s = r.endswith("S"); r = r[:-1] if s else r
    if r == "Avambraccio" and s and not g: return mirror(uno(k, "avambraccio_s"))
    q = uno(k, ("guscio_" if g else "") + r.lower()); return mirror(q) if s else Pezzo().join(q)


def tutto(k, danno=0, arma=0):
    p = Pezzo(); B, C = V(0, 0, 96), V(-1.3, 0, 154.8); g = [] if danno else ["Guscio"]
    p.join(pezzo(k, "Busto"), None, B); p.join(pezzo(k, "Testa"), None, C)
    if not danno: p.join(pezzo(k, "GuscioPetto"), None, B); p.join(pezzo(k, "GuscioSchiena"), None, B); p.join(pezzo(k, "GuscioTesta"), None, C)
    for s in SY:
        L = "" if s > 0 else "S"; h = V(2.7, s * 11.1, 97.6); sh = V(-2.2, s * 20.3, 146.1); Ro = rot(0, 0, -s * 7); e = sh + Ro @ V(0, 0, -27.7); Rf = Ro @ rot(38 if s > 0 else 24)
        for pre in [""] + g:
            p.join(pezzo(k, pre + "Coscia" + L), None, h); p.join(pezzo(k, pre + "Stinco" + L), None, h - V(0, 0, 46.8)); p.join(pezzo(k, pre + "Braccio" + L), Ro, sh); p.join(pezzo(k, pre + "Avambraccio" + L), Rf, e)
        if s > 0: p.join(armato(k, arma), Rf, e + Rf @ V(0, 0, -15))
    return p


TRI = {"Busto": 34000, "GuscioPetto": 26000, "GuscioSchiena": 26000, "Testa": 18000, "GuscioTesta": 14000, "InteroBusto": 32000, "InteroTesta": 14000, "Tamburo": 2500, "Arma1": 5000, "Arma2": 5000, "Arma3": 5000}
NOMI = list(TRI)
for _n in LATI:
    for _s in ("", "S"): TRI[_n + _s] = 13000; TRI["Guscio" + _n + _s] = 13000; TRI["Intero" + _n + _s] = 15000; NOMI += [_n + _s, "Guscio" + _n + _s, "Intero" + _n + _s]


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cl = [k for k in CLASSI if k in a[2:]] or list(CLASSI); nomi = [n for n in a[2:] if n not in CLASSI and n != "foto"] or NOMI
    for k in cl:
        if "foto" in a[2:]:
            for t, d, w in (("intero", 0, 0), ("rotto", 1, 1)):
                clear(); p = tutto(k, d, w); finish(p, 5, ao_dist=20.0, salto=6); o = IB.to_obj(p, k + t); o.data.materials.append(IB.mat_foto())
                IB.photo(os.path.abspath(os.path.join(a[1], "Robot_%s_%s.png" % (k, t))), (0, 0, 98), 470, yaw=24, pitch=5, size=(620, 760), samples=24); print("FOTO", k, t, flush=True)
            continue
        fatti = []
        for n in nomi: clear(); p = pezzo(k, n); finish(p, 8, ao_dist=20.0); o = IB.to_obj(p, "SM_%s_%s" % (k, n)); n0 = IB.decima(o, TRI[n]); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0])); print("ROBOT", o.name, n0, flush=True)


if __name__ == "__main__": main()

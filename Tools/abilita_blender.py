# EYE IN THE SKY - (Claude di Simo) GLI OGGETTI DELLE ABILITA' DELLE CLASSI (Terra/EyeClassWork.cpp, animazioni "spettacolari" scelte da Simo il 27/12/2026).
#   AB_TorrettaBase / AB_TorrettaTesta (canne lungo +X), AB_Razzo (+X), AB_Bomba (punta in giu'), AB_Paracadute, AB_Spada (punta in giu', origine alla punta),
#   AB_Uovo e AB_UovoRotto (origine a terra), AB_Nido (origine a terra).
# Uso: blender -b --factory-startup --python Tools/abilita_blender.py -- <cartella fbx> <cartella foto> [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import classi_seguaci_blender as SG
import classi_fedeli_blender as FD
import classi_fnord_blender as FN
import cacciatrice_blender as CA
from incursore_blender import CROMO
from classi_seguaci_blender import lastra, tubone, RUGGINE, LAMIERA, RUGG_S, LAM_S, BRUCIO, RAME, ROVENTE
from incursore_blender import pistone, cavo, occhio, FERRO, FERRO_S, GOMMA, OTTONE, SPIA, CROMO

SY = (-1, 1)


def torretta_base():
    """Il treppiede: tre zampe coi pistoni e il perno. L'origine e' il perno (sta a 62 cm da terra)."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, -16), (0, 0, 0), 9, 8, 26); cyl(p, OTTONE, (0, 0, -5), (0, 0, -3), 10.5, None, 26); cyl(p, FERRO_S, (0, 0, -26), (0, 0, -14), 13, 11, 28); cyl(p, RUGGINE, (0, 0, -24), (0, 0, -18), 15, 14, 8)
    for i in range(3):
        a = i * 2 * PI / 3 + PI; d = V(math.cos(a), math.sin(a), 0); g = d * 34 + V(0, 0, -14); f = d * 50 + V(0, 0, -59); R = FD.Rz(math.degrees(a))
        loft(p, RUGGINE, [d * 11 + V(0, 0, -20), g], [(5.5, 6.5), (4.2, 5.2)], (0, 0, 1), 14, 4); loft(p, LAMIERA, [g, f], [(4.6, 5.4), (3.0, 3.6)], d, 14, 4); cyl(p, FERRO, g - R @ V(0, 7, 0), g + R @ V(0, 7, 0), 5.2, None, 18)
        pistone(p, d * 13 + V(0, 0, -25), g + (f - g) * 0.45, 2.0); lastra(p, FERRO_S, f + V(0, 0, -1), (17, 13, 4), R, n=(0, 0, 1)); cavo(p, [d * 10 + V(0, 0, -16), d * 22 + V(0, 0, -8), g], 0.9, GOMMA, 16)
    return p


def torretta_testa():
    """La testa: due canne, i tamburi dei colpi, l'occhio che cerca. Guarda verso +X, l'origine e' il perno."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, 7), 9, 8, 26); lastra(p, RUGGINE, (-4, 0, 19), (44, 26, 23), viti=True, n=(0, 1, 0)); lastra(p, LAMIERA, (-3, 0, 32), (36, 22, 5), rot(-4), n=(0, 0, 1)); lastra(p, RUGG_S, (17, 0, 18), (6, 30, 26), rot(10))
    for s in SY:
        tubone(p, FERRO, (10, s * 17, 17), (74, s * 17, 17), 4.4, 5); cyl(p, FERRO_S, (-12, s * 17, 17), (12, s * 17, 17), 7.6, None, 24); cyl(p, OTTONE, (-10, s * 27, 14), (6, s * 27, 14), 9.5, None, 28); cyl(p, BRUCIO, (-11, s * 27, 14), (7, s * 27, 14), 5, None, 20)
        for k in range(10): a = k * PI / 5; o = V(-2, s * 27 + math.cos(a) * 8.6, 14 + math.sin(a) * 8.6); cyl(p, OTTONE, o - V(6, 0, 0), o + V(8.5, 0, 0), 1.3, 0.9, 8)
        lastra(p, LAM_S, (-26, s * 9, 20), (4, 8, 18), n=(-1, 0, 0)); cavo(p, [(-24, s * 8, 10), (-20, s * 20, 4), (-8, s * 24, 8)], 1.2, GOMMA, 18)
    occhio(p, (20, 0, 27), 6.0); cyl(p, ROVENTE, (-28, -5, 14), (-28, 5, 14), 2.2, None, 12); return p


def razzo():
    p = Pezzo(); loft(p, RUGGINE, [(-26, 0, 0), (-20, 0, 0), (18, 0, 0), (30, 0, 0), (40, 0, 0), (45, 0, 0)], [5.5, 7.5, 7.5, 6.8, 3.4, 0.3], (0, 0, 1), 26); cyl(p, FERRO, (-32, 0, 0), (-25, 0, 0), 5.0, 6.0, 24); cyl(p, ROVENTE, (-32.6, 0, 0), (-31, 0, 0), 4.0, None, 20)
    for x in (-14, 4, 17): cyl(p, OTTONE, (x, 0, 0), (x + 1.8, 0, 0), 7.9, None, 26)
    for i in range(4):
        a = i * PI / 2 + PI / 4; d = V(0, math.cos(a), math.sin(a)); loft(p, LAMIERA, [V(-14, 0, 0) + d * 6, V(-25, 0, 0) + d * 17], [(9, 0.7), (5, 0.4)], (1, 0, 0), 10, 4)
        loft(p, FERRO_S, [V(14, 0, 0) + d * 6, V(11, 0, 0) + d * 12], [(4, 0.5), (2, 0.3)], (1, 0, 0), 10, 4)
    occhio(p, (30, 0, 6.2), 2.4, (0.6, 0, 0.8)); return p


def bomba():
    p = Pezzo(); loft(p, FERRO, [(0, 0, -44), (0, 0, -36), (0, 0, -20), (0, 0, 10), (0, 0, 26), (0, 0, 34)], [0.4, 7, 12.5, 12.5, 8, 5.5], (1, 0, 0), 28); cyl(p, OTTONE, (0, 0, -8), (0, 0, -4), 13.2, None, 28); cyl(p, RUGGINE, (0, 0, 2), (0, 0, 9), 13.1, None, 28)
    for i in range(4): a = i * PI / 2; d = V(math.cos(a), math.sin(a), 0); loft(p, LAMIERA, [V(0, 0, 22) + d * 6, V(0, 0, 38) + d * 17], [(9, 0.7), (7, 0.5)], (0, 0, 1), 10, 4)
    cyl(p, ROVENTE, (0, 0, 33), (0, 0, 35.5), 4.6, None, 18); return p


def paracadute():
    """La calotta rappezzata coi tiranti: l'origine e' dove si aggancia il mezzo. Larga sette metri."""
    p = Pezzo(); tela = Mat((0.23, 0.05, 0.03), 0.9, 0.0, edge=(0.40, 0.16, 0.10), var=0.4, groove=0.6)
    def f(x, y): a = y * 2 * PI; r = 360 * math.sin(x * 1.45) ** 0.85 + 0.01; k = 1 + 0.045 * abs(math.sin(a * 6)) * x; return V(r * k * math.cos(a), r * k * math.sin(a), 640 + 190 * math.cos(x * 1.45) - 14 * abs(math.sin(a * 6)) * x)
    CA.foglio(p, tela, f, 18, 97, 3.0)
    for i in range(12): a = i * PI / 6; e = f(1.0, i / 12); tube(p, GOMMA, [e, e * V(0.45, 0.45, 0.62), V(0, 0, 60)], 1.6, 1.6, 6, 14); tube(p, FERRO_S, [f(x, i / 12) + V(0, 0, 2) for x in np.linspace(0.05, 1, 12)], 2.0, 2.0, 6, 24)
    ring_tube(p, FERRO, [V(22 * math.cos(a), 22 * math.sin(a), 60) for a in np.linspace(0, 2 * PI, 24, endpoint=False)], 4.0, 8)
    for s in SY:
        for q in SY: tube(p, GOMMA, [V(s * 16, q * 16, 60), V(s * 70, q * 70, 0)], 2.0, 2.0, 6, 8)
    return p


def spada():
    """La spada che piove: due metri e mezzo, marmo, oro e una vena di luce. L'origine e' la punta."""
    p = Pezzo(); lama_ = [V(0, 0, 0), V(0, 0, 26), V(0, 0, 120), V(0, 0, 178)]; loft(p, FD.MARMO, lama_, [(0.2, 0.2), (8.5, 1.8), (11.5, 2.6), (12.5, 3.0)], (1, 0, 0), 4);
    for s in SY: loft(p, FD.ANIMA, [V(0, s * 1.6, 20), V(0, s * 2.7, 120), V(0, s * 3.2, 176)], [(0.4, 0.3), (1.6, 0.6), (1.9, 0.7)], (1, 0, 0), 8)
    loft(p, FD.ORO, [V(-34, 0, 190), V(-16, 0, 183), V(0, 0, 180), V(16, 0, 183), V(34, 0, 190)], [(2.0, 1.6), (4.0, 3.2), (6.5, 5.0), (4.0, 3.2), (2.0, 1.6)], (0, 0, 1), 14, 3)
    for s in SY: ball(p, FD.ORO, (s * 36, 0, 191), 3.6, seg=16, ring=10); FD.piuma(p, V(s * 8, 0, 186), V(s * 30, 0, 214), 7, (0, 1, 0), 40 + s, 0.8)
    cyl(p, FD.BENDA, (0, 0, 184), (0, 0, 220), 3.2, 2.8, 16); [ring_tube(p, FD.ORO, [V(3.3 * math.cos(a), 3.3 * math.sin(a), z) for a in np.linspace(0, 2 * PI, 16, endpoint=False)], 0.5) for z in range(188, 220, 5)]; ball(p, FD.ORO, (0, 0, 225), 5.6, seg=20, ring=12); ball(p, FD.ANIMA, (0, 0, 231), 2.0, seg=12, ring=8); return p


def uovo_grande(rotto=False):
    """L'uovo dei soldati: alto un metro e mezzo, vene, la larva che si vede dentro; rotto restano i petali di guscio."""
    p = Pezzo(); rg = np.random.RandomState(8); R = lambda z: 46 * math.sin(PI * min(1, max(0, (z + 6) / 162)) ** 0.82)
    for i in range(9): a = i * 2 * PI / 9; d = V(math.cos(a), math.sin(a), 0); tube(p, CA.TEND, [d * 30 + V(0, 0, 30), d * 48 + V(0, 0, 8), d * rg.uniform(62, 84) + V(0, 0, -3)], 5.0, 0.9, 9, 20)
    if not rotto:
        P = [V(2 * math.sin(z * 0.05), 0, z) for z in np.linspace(-4, 154, 30)]; loft(p, CA.PELLE, P, [max(0.6, R(q[2])) * (1 + 0.025 * math.sin(i * 1.9)) for i, q in enumerate(P)], (1, 0, 0), 40)
        for a, z in ((0.0, 78), (2.2, 60), (4.2, 88)): d = V(math.cos(a), math.sin(a), 0); ball(p, CA.ACIDO, d * R(z) * 0.90 + V(0, 0, z), (9, 14, 21), FD.Rz(math.degrees(a)), 20, 14); ball(p, CA.BUIO, d * (R(z) * 0.90 + 6) + V(0, 0, z - 2), (4, 6, 13), FD.Rz(math.degrees(a)), 14, 10)
    else:
        for i in range(7):
            a = i * 2 * PI / 7;
            def f(x, y, a=a): z = -4 + 84 * x; b = a + (y - 0.5) * 0.92 * (1 - 0.75 * max(0, x - 0.55) / 0.45); r = max(1, R(min(z, 74))) + 26 * max(0, x - 0.35) ** 1.4; return V(r * math.cos(b), r * math.sin(b), z - 20 * max(0, x - 0.6))
            CA.foglio(p, CA.PELLE, f, 16, 9, 3.0); tube(p, CA.LACCA_C, [f(x, 0.5) * V(1.03, 1.03, 1) for x in np.linspace(0, 1, 10)], 2.0, 0.6, 8, 22)
        ball(p, CA.ACIDO, (0, 0, 6), (34, 34, 7), seg=26, ring=8)
    for i in range(12):
        a = i * PI / 6; h = rg.uniform(80, 145) if not rotto else 52; tube(p, CA.TEND, [V(math.cos(a + 0.25 * math.sin(z * 0.04 + i)) * (R(z) + 0.6), math.sin(a + 0.25 * math.sin(z * 0.04 + i)) * (R(z) + 0.6), z) for z in np.linspace(4, h, 12)], 1.7, 0.4, 7, 34)
    return p


def nido():
    """Il nido della Regina: una cupola di carne e chitina aperta davanti, le uova dentro, le spine, i fili di seta."""
    p = Pezzo(); rg = np.random.RandomState(12)
    def f(x, y): a = 0.55 + y * (2 * PI - 1.1); r = 118 * math.cos(x * 1.35) ** 0.6 * (1 + 0.05 * math.sin(a * 5 + x * 6)); return V(r * math.cos(a) - 22 * x, r * math.sin(a), 150 * math.sin(x * 1.35) + 4 * math.sin(a * 7))
    CA.foglio(p, CA.CARNE, f, 26, 70, 9.0)
    for j in range(9): y = (j + 0.5) / 9; tube(p, CA.LACCA, [f(x, y) * V(1.04, 1.04, 1.02) for x in np.linspace(0, 0.96, 14)], 7.0, 2.6, 10, 40)
    for j in range(16): y = rg.uniform(0.03, 0.97); x = rg.uniform(0.1, 0.8); o = f(x, y); n = unit(o * V(1, 1, 0.8)); FN.corno(p, o, n, rg.uniform(26, 58), 5.0, (0, 0, 0.6))
    for j, (x, y, r) in enumerate(((10, 0, 27), (-28, 34, 23), (-34, -32, 25), (40, 30, 18), (44, -34, 19), (-62, 2, 21))): FN.uovo(p, V(x, y, 2), V(0.1, 0.02 * y, 1), r, 30 + j)
    for y in (0.0, 1.0): tube(p, CA.LACCA_C, [f(x, y) for x in np.linspace(0, 0.97, 16)], 8.5, 4.0, 12, 44)
    for i in range(18): a = i * PI / 9 + rg.uniform(-0.1, 0.1); L = rg.uniform(150, 215); d = V(math.cos(a), math.sin(a), 0); tube(p, CA.SETA, [d * 104 + V(0, 0, 24), d * (L * 0.8) + V(0, 0, 6), d * L + V(0, 0, 0)], 1.9, 0.6, 6, 16)
    return p


def piastra(alta=False):
    """Un metro di muro d'acciaio: copre tutto il suo blocco (origine al centro). Quella alta ha il bordo coi denti e i ganci."""
    p = Pezzo(); lastra(p, FERRO_S, (0, 0, 0), (101, 102, 102), n=(1, 0, 0))
    for s in SY:
        n = (s, 0, 0); lastra(p, RUGGINE, (s * 50, 0, 1), (7, 94, 92), viti=True, n=n); lastra(p, LAMIERA, (s * 54, -14, 14), (4, 50, 46), rot(4 * s), viti=True, n=n); lastra(p, RUGG_S, (s * 54, 24, -24), (5, 38, 34), rot(-3), n=n)
        for q in SY: tubone(p, FERRO, (s * 53, q * 46, -50), (s * 53, q * 46, 50), 4.2, 3); cyl(p, OTTONE, (s * 53, q * 46, -4), (s * 53, q * 46, 4), 5.4, None, 20)
        cavo(p, [(s * 55, -40, -44), (s * 59, -10, -30), (s * 56, 6, -46)], 1.6, GOMMA, 18); cyl(p, ROVENTE, (s * 54, 6, -8), (s * 58, 6, -8), 3.0, None, 16)
        if s > 0: pistone(p, (s * 55, 36, 8), (s * 55, 36, 44), 3.4)
    if alta:
        for y in (-36, -12, 12, 36): loft(p, LAMIERA, [(0, y, 50), (0, y, 66), (0, y, 78)], [(40, 9), (24, 7), (3, 1.2)], (1, 0, 0), 10, 4)
        lastra(p, RUGG_S, (0, 0, 51), (104, 104, 6), viti=True, n=(0, 0, 1))
    return p


def artiglio(p=None, z=1.0, aperto=1.0):
    """L'artiglio a razzo del Falconiere: tre dita a falce, il razzetto dietro. Punta verso +X."""
    p = p or Pezzo(); cyl(p, FERRO, (-16, 0, 0), (4, 0, 0), 6.2, 7.4, 26); cyl(p, RUGGINE, (-10, 0, 0), (-2, 0, 0), 8.2, None, 26); cyl(p, OTTONE, (-3, 0, 0), (0, 0, 0), 8.8, None, 26); cyl(p, FERRO_S, (-24, 0, 0), (-15, 0, 0), 5.6, 4.4, 24); cyl(p, ROVENTE, (-25, 0, 0), (-23, 0, 0), 4.2, None, 20)
    for i in range(3):
        a = i * 2 * PI / 3 + PI / 2; d = V(0, math.cos(a), math.sin(a)); k = 0.55 + 0.45 * aperto
        cyl(p, CROMO, d * 6 + V(2, 0, 0) - np.cross(d, V(1, 0, 0)) * 3.4, d * 6 + V(2, 0, 0) + np.cross(d, V(1, 0, 0)) * 3.4, 2.6, None, 16)
        loft(p, LAMIERA, [d * 6 + V(2, 0, 0), d * 17 * k + V(12, 0, 0), d * 18 * k + V(24, 0, 0)], [(3.0, 3.4), (2.6, 3.0), (2.0, 2.3)], d, 14, 4); loft(p, CROMO, [d * 18 * k + V(23, 0, 0), d * 15 * k + V(33, 0, 0), d * 5 * k + V(43, 0, 0)], [(2.0, 2.2), (1.5, 1.6), (0.2, 0.2)], d, 12)
        pistone(p, d * 3 + V(3, 0, 0), d * 13 * k + V(15, 0, 0), 1.0); cavo(p, [d * 7 + V(-8, 0, 0), d * 11 + V(0, 0, 0), d * 13 * k + V(11, 0, 0)], 0.6, GOMMA, 14)
    occhio(p, (5, 0, 0), 3.4); return p


def campana():
    """La campana del Cantore: oro inciso, il battaglio, il giogo di marmo. L'origine e' al centro."""
    p = Pezzo(); prof = [(0, 0, 24), (0, 0, 20), (0, 0, 10), (0, 0, -6), (0, 0, -18), (0, 0, -24)]; loft(p, FD.ORO, prof, [4, 12, 15, 17, 22, 27], (1, 0, 0), 40)
    for z, r in ((12, 15.4), (-3, 17.6), (-20, 24.6)): ring_tube(p, FD.MARMO, [V(r * math.cos(a), r * math.sin(a), z) for a in np.linspace(0, 2 * PI, 40, endpoint=False)], 0.9, 8)
    for i in range(8): a = i * PI / 4; d = V(math.cos(a), math.sin(a), 0); loft(p, FD.ANIMA, [d * 15.6 + V(0, 0, 8), d * 17.3 + V(0, 0, 0)], [(1.4, 0.7), (0.5, 0.4)], d, 8)
    cyl(p, FD.ANIMA, (0, 0, -23.5), (0, 0, -24.5), 23, None, 36); cyl(p, FD.MARMO, (0, 0, -22), (0, 0, -34), 1.6, 1.8, 14); ball(p, FD.ORO, (0, 0, -36), 5.2, seg=22, ring=14)
    ring_tube(p, FD.ORO, [V(7 * math.cos(a), 0, 29 + 7 * math.sin(a)) for a in np.linspace(0, 2 * PI, 24, endpoint=False)], 1.9, 10); return p


def nota():
    """Una nota d'organo: la testa e il gambo di luce, le ali d'oro. Va verso +X."""
    p = Pezzo(); ball(p, FD.ANIMA, (0, 0, 0), (9, 5, 6.6), rot(24), 22, 14); ring_tube(p, FD.ORO, [V(10.5 * math.cos(a), 0, 7.6 * math.sin(a)) for a in np.linspace(0, 2 * PI, 30, endpoint=False)], 0.9, 8); cyl(p, FD.ORO, (7.5, 0, 0), (7.5, 0, 32), 1.1, 0.9, 12)
    loft(p, FD.ORO, [V(7.5, 0, 32), V(-2, 0, 27), V(-9, 0, 17)], [(3.4, 1.0), (2.4, 0.8), (0.3, 0.2)], (0, 0, 1), 10)
    for s in SY: FD.piuma(p, V(-3, s * 3, 1), V(-19, s * 15, 7), 4.4, (0, 0, 1), 70 + s, 0.8)
    return p


def maglia():
    """Un anello di catena d'oro: lungo 26 cm verso X."""
    p = Pezzo(); P = [V(9 * (1 if math.cos(a) >= 0 else -1) + 5 * math.cos(a), 5.4 * math.sin(a), 0) for a in np.linspace(0, 2 * PI, 28, endpoint=False)]; ring_tube(p, FD.ORO, P, 1.7, 10); [ball(p, FD.ANIMA, (x, 0, 0), 1.0, seg=10, ring=8) for x in (-13.6, 13.6)]; return p


def penna():
    """Una piuma lama dell'Arcangelo: mezzo metro, il filo di luce. Va verso +X."""
    p = Pezzo(); FD.piuma(p, V(-28, 0, 0), V(34, 0, 0), 8.5, (0, 0, 1), 91, 0.9); FD.lama(p, V(-24, 0, 0.6), V(40, 0, 0.6), 2.6, (0, 1, 0), FD.ORO, 0.7); tube(p, FD.ANIMA, [V(-22, 0, 1.6), V(8, 0, 1.6), V(34, 0, 1.0)], 0.7, 0.2, 8, 16); return p


def stella():
    """La stella cadente: otto punte di marmo e oro intorno a un cuore di luce. Un metro e mezzo."""
    p = Pezzo(); ball(p, FD.ANIMA, (0, 0, 0), 24, seg=34, ring=24); rg = np.random.RandomState(4)
    for i in range(3): R = rot(60 * i, 0, 0) @ rot(0, 55 * i, 0) if i else np.eye(3); band_ring(p, FD.ORO, (0, 0, 0), 31, 3.2, 1.8, R, 44)
    D = [V(x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)] + [V(1, 0, 0), V(-1, 0, 0), V(0, 1, 0), V(0, -1, 0), V(0, 0, 1), V(0, 0, -1)]
    for i, d in enumerate(D): u = unit(d); L = 76 if i >= 8 else 54; loft(p, FD.MARMO if i < 8 else FD.ORO, [u * 17, u * 30, u * L], [(9, 9), (6.5, 6.5), (0.3, 0.3)], (0.3, 0.5, 0.8), 5)
    for i in range(16): u = unit(rg.normal(size=3)); ball(p, FD.MARMO, u * rg.uniform(26, 36), rg.uniform(1.6, 3.6), seg=7, ring=5)
    return p


def larvona():
    """La larva della Regina che corre: 60 cm, mandibole, occhi verdi, sei zampette. Guarda +X, origine a terra."""
    p = Pezzo(); X = np.linspace(-30, 20, 9)
    for i, x in enumerate(X): r = 5.0 + 6.0 * math.sin(PI * (i + 1.2) / 10.5); ball(p, CA.CARNE if i % 2 else CA.PELLE, (x, 0, 9 + 1.2 * math.sin(i)), (5.4, r, r * 0.92), seg=22, ring=14); loft(p, CA.LACCA, [V(x - 3, 0, 9 + r * 0.7), V(x, 0, 11 + r * 0.95), V(x + 3.6, 0, 9 + r * 0.72)], [(r * 0.6, 1.0), (r * 0.8, 1.6), (r * 0.6, 0.8)], (0, 1, 0), 16)
    ball(p, CA.LACCA, (25, 0, 11), (8, 7.4, 6.6), seg=24, ring=16)
    for s in SY:
        ball(p, CA.ACIDO, (29.5, s * 4.4, 13.6), 2.0, seg=14, ring=10); FN.corno(p, V(30, s * 3.4, 8), V(1, s * 0.25, -0.15), 12, 1.7, (0, -s * 0.7, 0))
        for k in range(3): x = -12 + 13 * k; tube(p, CA.LACCA, [V(x, s * 7, 8), V(x + 3, s * 15, 12), V(x + 1, s * 19, 0)], 1.7, 0.4, 9, 18)
    for i in range(5): FN.corno(p, V(X[i + 1], 0, 17), V(-0.5, 0, 1), 7, 1.1, (-0.4, 0, 0))
    return p


def zecca():
    """La zecca del Parassita: 28 cm, la pancia gonfia di verde, otto zampe a uncino, il rostro. Guarda +X."""
    p = Pezzo(); ball(p, CA.PELLE, (-5, 0, 0), (11, 9, 7), seg=28, ring=18); ball(p, CA.ACIDO, (-8, 0, 3.4), (6.4, 5.4, 4.6), seg=20, ring=12); ball(p, CA.LACCA, (6, 0, 0), (5.4, 5, 4), seg=20, ring=12); FN.corno(p, V(10, 0, -1), V(1, 0, -0.25), 9, 1.2, (0, 0, -0.3), CA.LACCA_C)
    for s in SY:
        ball(p, CA.ACIDO, (9, s * 2.6, 2.4), 1.0, seg=10, ring=8)
        for k in range(4): x = -6 + 4.6 * k; d = V(0.5 * (k - 1.4), s, 0); tube(p, CA.LACCA, [V(x, s * 5, -1), V(x, 0, 0) + d * 12 + V(0, 0, 5), V(x, 0, 0) + d * 16 + V(1, 0, -5)], 1.2, 0.2, 8, 18)
    return p


PEZZI = {"AB_Artiglio": (artiglio, 5000), "AB_Campana": (campana, 6000), "AB_Nota": (nota, 1800), "AB_Maglia": (maglia, 500), "AB_Penna": (penna, 1500), "AB_Stella": (stella, 5000), "AB_Larva": (larvona, 4000), "AB_Zecca": (zecca, 2200), "AB_Piastra": (piastra, 3500), "AB_PiastraAlta": (lambda: piastra(True), 4500), "AB_TorrettaBase": (torretta_base, 7000), "AB_TorrettaTesta": (torretta_testa, 12000), "AB_Razzo": (razzo, 5000), "AB_Bomba": (bomba, 3500), "AB_Paracadute": (paracadute, 9000), "AB_Spada": (spada, 3500),
         "AB_Uovo": (uovo_grande, 12000), "AB_UovoRotto": (lambda: uovo_grande(True), 9000), "AB_Nido": (nido, 20000)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; foto = "foto" in a[2:]; nomi = [x for x in a[2:] if x != "foto"]
    for n, (f, tri) in PEZZI.items():
        if nomi and n not in nomi: continue
        clear(); p = f(); grande = n in ("AB_Paracadute", "AB_Nido"); finish(p, 4 if foto else 8, ao_dist=60.0 if grande else 20.0, salto=6 if foto else 1); o = IB.to_obj(p, "SM_" + n); o.data.materials.append(IB.mat_foto())
        if foto:
            P = np.vstack(p.v); lo, hi = P.min(0), P.max(0); IB.photo(os.path.abspath(os.path.join(a[1], n + ".png")), tuple((lo + hi) / 2), float(np.linalg.norm(hi - lo)) * 1.9, yaw=32, pitch=14, size=(560, 560), samples=12); print("FOTO", n, flush=True)
        else: n0 = IB.decima(o, tri); IB.esporta([o], os.path.abspath(a[0])); print("ABIL", o.name, n0, flush=True)


if __name__ == "__main__": main()

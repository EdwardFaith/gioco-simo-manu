# EYE IN THE SKY - (Claude di Simo) LE TRE CLASSI DEI FEDELI (disegni approvati da Simo il 27/12/2026).
#   FG_ IL GIUDICE: alto, bendato, la toga di lastre di marmo con la legge incisa, l'alone di lame, la bilancia, la lancia di luce.
#   FA_ L'ARCANGELO: quasi solo ali, i piedi sono lame, un anello tagliente per mano.
#   FC_ IL CANTORE: un organo vivo: canne d'oro sulla schiena, il petto aperto che canta, la gonna e' una campana, maschere che fluttuano.
# Sotto i gusci c'e' la statua ROVINATA (Tools/statua_blender.py: costole, spina, filamenti d'anima) piu' le rotture di ogni classe.
# Origini come il Serafino (Net/EyeAvatar::BuildRings): Corpo e gusci al nucleo (118 cm da terra), Testa al collo, Braccio alla spalla.
# Uso: blender -b --factory-startup --python Tools/classi_fedeli_blender.py -- <cartella fbx> <cartella foto> [FG FA FC] [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import statua_blender as ST
from modelli_lib import *
import modelli_lib as ML
import dettagli_lib as DE
from statua_blender import MARMO, MARMO_D, LUCE, FERRO

ORO = Mat((0.72, 0.47, 0.15), 0.30, 0.75, edge=(0.95, 0.76, 0.40), var=0.18, groove=0.6)
INCISO = Mat((0.16, 0.15, 0.13), 0.7, 0.0, var=0.2)
BENDA = Mat((0.44, 0.34, 0.20), 0.85, 0.0, edge=(0.62, 0.50, 0.32), var=0.35, groove=0.8)
ANIMA = Mat((1.0, 0.84, 0.52), 0.25, 0.0, glow=0.85, var=0.15)
SY = (-1, 1)


def piuma(p, *a):
    """La penna della statua, bianco avorio."""
    w = Pezzo(); ST.piuma(w, *a); ST.schiarisci(w, 1.15, 0.05); p.join(w)


def Rz(g): a = math.radians(g); c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.0]])


def scheggiata(p, c, size, R, seme, mat=MARMO, rotta=0.0):
    """Una lastra di marmo spessa, col bordo d'oro e, se rotta, l'angolo che manca (fatta di spicchi)."""
    rg = np.random.RandomState(seme); c = V(*c); sx, sy, sz = size
    if rotta <= 0: cuscino(p, mat, c, V(sx, sy, sz), R, 1.0, 10.0, 7); return
    n = 5
    for i in range(n):
        y = (i + 0.5) / n - 0.5; giu = sz * rotta * rg.uniform(0.2, 1.0); cuscino(p, mat, c + R @ V(0, y * sy, giu / 2), V(sx, sy / n * 1.02, sz - giu), R, 1.0, 9.0, 4)


def legge(p, c, w, h, R, righe, seme):
    """Le righe della legge incise sulla lastra."""
    rg = np.random.RandomState(seme); c = V(*c)
    for i in range(righe):
        z = h * (0.5 - (i + 0.5) / righe); x = -w / 2
        while x < w / 2 - 1.0:
            l = min(rg.uniform(1.2, 4.2), w / 2 - x); box(p, INCISO, c + R @ V(0, x + l / 2, z), (0.5, l * 0.86, h / righe * 0.34), R); x += l + 0.7


def lama(p, a, b, w, nrm, mat=ORO, t=0.35):
    """Una lama di spada dal codolo a alla punta b."""
    a, b = V(*a), V(*b); d = unit(b - a); L = np.linalg.norm(b - a); n = unit(V(*nrm)); s = unit(np.cross(n, d))
    loft(p, mat, [a, a + d * L * 0.06, a + d * L * 0.80, b], [(w * 0.5, t), (w, t * 1.6), (w * 0.72, t * 1.2), (0.1, 0.1)], s, 8)


def radici(p, o, d, n, L, seme):
    """I filamenti d'anima che escono dalle rotture."""
    rg = np.random.RandomState(abs(int(seme))); o = V(*o); d = V(*d)
    for _ in range(n): q = o + rg.normal(size=3) * 2.4; m = q + d * L * 0.5 + rg.normal(size=3) * L * 0.16; tube(p, ANIMA, [q, m, q + d * L * rg.uniform(0.7, 1.2) + rg.normal(size=3) * L * 0.2], 0.42, 0.05, 5, 12)


def colonna(p, z0, z1, r, seme):
    """Sotto la gonna non ci sono gambe: rocchi di marmo spezzati infilati su un'asta d'oro, e fra uno e l'altro l'anima."""
    rg = np.random.RandomState(seme); cyl(p, ORO, (0, 0, z0), (0, 0, z1), r * 0.22, r * 0.12, 14); n = 6; h = (z1 - z0) / n
    for i in range(n):
        k = 1 - i / n * 0.62; c = V(rg.uniform(-1.4, 1.4), rg.uniform(-1.4, 1.4), z0 + h * (i + 0.5)); R = rot(rg.uniform(-9, 9), rg.uniform(0, 90), rg.uniform(-9, 9))
        cyl(p, MARMO if i % 2 else MARMO_D, c - R @ V(0, 0, h * 0.30), c + R @ V(0, 0, h * 0.30), r * k, r * k * rg.uniform(0.8, 0.95), 14); radici(p, c + V(0, 0, h * 0.4), (rg.uniform(-1, 1), rg.uniform(-1, 1), -0.4), 3, 11 * k, seme + i)


def corpo_rotto(k=1.0): p = Pezzo(); p.join(ST.corpo(), None, None, k); return p


class FG:
    def corpo(): p = corpo_rotto(); colonna(p, -6, -112, 13, 3); return p

    def guscio_petto():
        p = Pezzo(); R = rot(-7); scheggiata(p, (12.5, 0, 24), (4.4, 31, 46), R, 1); band_ring(p, ORO, (0, 0, 47), 15.5, 3.4, 1.4, None, 40); legge(p, (14.9, 0, 23), 24, 36, R, 9, 2)
        for s in SY: scheggiata(p, (8.5, s * 17.5, 22), (4.0, 13, 40), rot(-4, s * 52), 3); box(p, ORO, (13.8, s * 14.4, 24), (1.2, 1.0, 44), rot(-7, s * 25))
        box(p, ORO, (15.4, 0, 44.5), (1.4, 25, 1.4), R); return p

    def guscio_schiena():
        p = Pezzo(); R = rot(6); scheggiata(p, (-15, 0, 24), (4.2, 32, 50), R, 5); legge(p, (-17.4, 0, 24), 25, 40, R, 10, 6)
        for s in SY: scheggiata(p, (-9.5, s * 18, 22), (4.0, 13, 42), rot(4, -s * 52), 7); scheggiata(p, (-8, s * 13, 60), (3.0, 12, 26), rot(-6, -s * 28, s * 8), 8); box(p, ORO, (-7.4, s * 13, 73), (3.6, 12.4, 1.3), rot(-6, -s * 28, s * 8))
        return p

    def guscio_gonna():
        """Otto lastre che scendono fino a terra: la toga."""
        p = Pezzo(); band_ring(p, ORO, (0, 0, -4), 18.5, 5.0, 1.8, None, 48)
        for i in range(8):
            g = i * 45 + 22.5; R = Rz(g) @ rot(7); L = 100 if i % 2 else 92; r = 27 if i % 2 else 24; o = Rz(g) @ V(r, 0, -10 - L / 2); scheggiata(p, o, (3.8, 21, L), R, 20 + i)
            q = o + R @ V(2.1, 0, 0); legge(p, q + R @ V(0, 0, L * 0.12), 14, L * 0.6, R, 12, 40 + i); box(p, ORO, o - R @ V(0, 0, L * 0.5), (4.6, 21.6, 2.4), R)
        return p

    def testa(): return ST.testa()

    def guscio_testa():
        """La benda sugli occhi, la maschera di marmo muta e la mitra di tre lame."""
        p = Pezzo(); shell(p, MARMO, (0.6, 0, 13), (11.4, 9.6, 15), (-178, 178), (-46, 80), 1.0, ORO, 0.4, 40, 18, exp=2.2); band_ring(p, BENDA, (0.6, 0, 15.5), 11.6, 5.4, 1.0, rot(3), 44)
        for k in range(3): tube(p, BENDA, [V(-10.5, 2 - k, 15), V(-16, 5 - k * 3, 8), V(-15, 6 - k * 5, -6 - k * 5)], 1.5, 0.5, 6, 16)
        lama(p, (3, 0, 25), (1, 0, 58), 4.6, (1, 0, 0), ORO, 0.7)
        for s in SY: lama(p, (1, s * 5.5, 23), (-2, s * 13, 48), 3.4, (1, 0, 0), ORO, 0.6)
        box(p, ORO, (12.0, 0, 4.6), (0.9, 5.4, 0.7)); return p

    def aureola():
        """L'alone di lame, una spada ogni 30 gradi."""
        p = Pezzo(); R = rot(90); band_ring(p, ORO, (0, 0, 0), 23, 3.0, 1.6, R, 60)
        for i in range(12): a = i * PI / 6; d = V(0, math.cos(a), math.sin(a)); lama(p, d * 24, d * (58 if i % 3 == 0 else 46), 3.0, (1, 0, 0), ORO if i % 2 else MARMO, 0.6); box(p, ORO, d * 25, (2.6, 2.6, 2.6))
        band_ring(p, LUCE, (0, 0, 0), 20.6, 0.8, 0.6, R, 60); return p

    def bilancia():
        p = Pezzo(); cyl(p, ORO, (0, 0, 2), (0, 0, -20), 0.7, 0.5, 12); ball(p, ORO, (0, 0, -20), 1.6, seg=14, ring=10); tube(p, ORO, [V(0, -20, -17), V(0, -9, -20.6), V(0, 9, -20.6), V(0, 20, -23)], 0.7, 0.7, 8, 20)
        for s, z in ((-1, -17), (1, -23)):
            for k in range(3): a = k * 2 * PI / 3; e = V(math.cos(a) * 7, s * 20 + math.sin(a) * 7, z - 20); tube(p, ORO, [V(0, s * 20, z), e], 0.16, 0.16, 5, 6)
            loft(p, ORO, [(0, s * 20, z - 19.6), (0, s * 20, z - 21), (0, s * 20, z - 23.6)], [(7.6, 7.6), (7.2, 7.2), (2.0, 2.0)], seg=24)
        ball(p, ANIMA, (0, -20, -36.0), 3.2, seg=14, ring=10); ball(p, MARMO_D, (0, 20, -41.5), 3.8, seg=8, ring=5); return p

    def lancia():
        """Lungo X: l'asta d'oro e la punta di luce."""
        p = Pezzo(); cyl(p, ORO, (-85, 0, 0), (70, 0, 0), 1.1, 1.1, 14)
        for x in (-60, -20, 20, 62): ball(p, MARMO, (x, 0, 0), (2.6, 1.9, 1.9), seg=14, ring=10)
        lama(p, (68, 0, 0), (128, 0, 0), 4.8, (0, 1, 0), ANIMA, 0.8); lama(p, (68, 0, 1), (92, 0, 13), 2.4, (0, 1, 0), ORO, 0.6); lama(p, (68, 0, -1), (92, 0, -13), 2.4, (0, 1, 0), ORO, 0.6); lama(p, (-84, 0, 0), (-104, 0, 0), 2.0, (0, 1, 0), ORO, 0.6); return p

    def guscio_spalla(): p = Pezzo(); scheggiata(p, (0, 5, 5), (22, 17, 5), rot(0, 0, -24), 60); scheggiata(p, (0, 9, -5), (19, 4.4, 19), rot(0, 0, -10), 61); box(p, ORO, (0, 10.6, -14.6), (19.4, 5, 1.6), rot(0, 0, -10)); return p


class FA:
    def corpo():
        p = corpo_rotto(0.92); loft(p, ORO, [(0, 0, -2), (0, 0, -12), (-2, 0, -22), (-4, 0, -30)], [(9, 11), (6, 7), (4.4, 6.4), (2.0, 3.0)], seg=20); radici(p, (-8, 0, 28), (-1, 0, -0.4), 7, 18, 12); return p

    def guscio_petto():
        p = Pezzo(); shell(p, MARMO, (-1, 0, 28), (14.0, 18.0, 24), (-84, 84), (-30, 44), 1.3, ORO, 0.7, 30, 16, exp=2.8, lo=lambda s: -34 * (1 - abs(s)) ** 1.2)
        for s in SY:
            for k in range(6): a = V(14.6 - k * 1.5, s * (2.4 + k * 2.7), 44 - k * 1.6); piuma(p, a, a + V(1.0, s * 3.4, -17 + k), 3.0, (1, s * 0.3, 0.1), k, 0.9, 10, 5)
        ball(p, ANIMA, (15.6, 0, 33), (1.8, 2.6, 4.2), seg=16, ring=10); return p

    def guscio_schiena():
        p = Pezzo(); shell(p, MARMO, (-1, 0, 28), (15.0, 18.5, 22), (96, 264), (-40, 48), 1.3, ORO, 0.7, 26, 14, exp=2.4)
        for k in range(7): a = V(-15.5, 0, 42 - k * 6); ball(p, ORO, a, (2.4, 3.2, 2.2), seg=12, ring=8)
        return p

    def ala_(p, L, n, seme, rotta):
        """Un'ala enorme: l'osso d'oro e tre file di penne. Rotta: restano l'osso crepato, poche penne e l'anima che esce."""
        rg = np.random.RandomState(seme); gomito, polso, punta = V(-8, L * 0.26, L * 0.22), V(-12, L * 0.62, L * 0.30), V(-20, L * 0.92, L * 0.06); osso = [V(0, 0, 0), gomito, polso, punta]
        tube(p, MARMO_D if rotta else ORO, osso, 2.8, 0.6, 12, 40); B = catmull(osso, 60)
        for fila, (lun, w, off) in enumerate(((0.62, 5.4, 0.0), (0.38, 4.8, 1.2), (0.20, 4.2, 2.2))):
            m = n - fila * 3
            for i in range(m):
                u = (i + 0.5) / m
                if rotta and rg.uniform() < 0.62: continue
                q = B[int(u * 59)]; g = -86 + u * 74; d = V(-0.16, math.cos(math.radians(g)), math.sin(math.radians(g))); l = L * lun * (0.62 + 0.55 * u) * rg.uniform(0.94, 1.05) * (rg.uniform(0.35, 0.8) if rotta else 1); a = q + V(off, 0, 0); piuma(p, a, a + d * l, w * L / 130, (1, 0.05, 0.1), seme * 50 + fila * 30 + i, 0.55 + 0.2 * fila, 14, 5)
        if rotta: radici(p, B[20], (-0.2, 0.2, -1), 6, L * 0.2, seme); radici(p, B[40], (-0.2, 0.4, -1), 6, L * 0.2, seme + 1)

    def ala(): p = Pezzo(); FA.ala_(p, 165, 17, 1, False); return p

    def ala_ossa(): p = Pezzo(); FA.ala_(p, 165, 17, 2, True); return p

    def ala_bassa(): p = Pezzo(); FA.ala_(p, 105, 13, 3, False); return p

    def gamba():
        """La gamba sottile che finisce in una spada: sotto e' osso d'oro crepato."""
        p = Pezzo(); tube(p, MARMO_D, [V(0, 0, 0), V(3, 0, -22), V(-3, 0, -46)], 3.0, 2.0, 12, 24); tube(p, ORO, [V(2, 2, -3), V(5, 1.6, -22), V(-1, 1, -44)], 0.7, 0.6, 6, 18); ball(p, ORO, (-3, 0, -47), (3.0, 2.6, 3.2), seg=16, ring=10); lama(p, (-3, 0, -47), (5, 0, -110), 4.4, (0, 1, 0), FERRO, 0.8); radici(p, (0, 0, -30), (0.4, 0.4, -0.8), 4, 9, 31); return p

    def guscio_gamba():
        p = Pezzo(); loft(p, MARMO, [(0, 0, 1), (1, 0, -5), (3, 0, -20), (0, 0, -36), (-2, 0, -43)], [(5.4, 5.4), (6.6, 6.4), (5.6, 5.4), (4.6, 4.4), (3.8, 3.6)], seg=20)
        for k in range(5): a = V(5.6, 0, -8 - k * 6); piuma(p, a, a + V(-1.6, 0, -13), 4.6, (1, 0, 0.1), 60 + k, 0.9, 10, 5)
        lama(p, (-3.4, 0, -44), (4, 0, -106), 5.6, (0, 1, 0), MARMO, 0.5); return p

    def testa(): return ST.testa()

    def guscio_testa():
        """L'elmo liscio senza occhi, con due ali corte e la cresta."""
        p = Pezzo(); shell(p, MARMO, (0.4, 0, 13), (11.2, 9.4, 14.6), (-178, 178), (-36, 86), 1.0, ORO, 0.45, 40, 18, exp=2.1); box(p, LUCE, (11.4, 0, 14), (0.7, 1.0, 11), rot(4)); box(p, LUCE, (11.0, 0, 16.5), (0.7, 10, 0.9))
        for s in SY:
            for k in range(6): a = V(1 - k * 1.6, s * 9.2, 14 + k * 1.5); piuma(p, a, a + V(-14 - k * 1.4, s * (4 + k * 0.6), 3 + k * 4.4), 3.0, (0, s, 0.1), 80 + k, 0.9, 10, 5)
        return p

    def anello():
        """L'anello tagliente, nel piano XZ, l'impugnatura al centro."""
        p = Pezzo(); R = rot(0, 0, 90); band_ring(p, ORO, (0, 0, 0), 21, 3.4, 1.4, R, 64)
        for i in range(16): a = i * PI / 8; d = V(math.cos(a), 0, math.sin(a)); t = V(-math.sin(a), 0, math.cos(a)); lama(p, d * 21, d * 28 + t * 7, 2.8, (0, 1, 0), FERRO, 0.4)
        cyl(p, BENDA, (0, 0, -9), (0, 0, 9), 1.5, None, 14); cyl(p, ORO, (0, 0, -21), (0, 0, 21), 0.9, None, 12); band_ring(p, ANIMA, (0, 0, 0), 18.6, 0.8, 0.5, R, 60); return p

    def guscio_spalla():
        p = Pezzo(); shell(p, MARMO, (0, 2, 0), (9, 8.6, 9.6), (-60, 240), (-30, 84), 1.0, ORO, 0.5, 24, 12)
        for k in range(5): a = V(-6 + k * 3, 9.6, 2); piuma(p, a, a + V(-1.5, 3.5, -16), 3.6, (0, 1, 0.1), 90 + k, 0.85, 10, 5)
        return p


class FC:
    def corpo():
        p = corpo_rotto(); colonna(p, -30, -104, 8, 5); ball(p, ORO, (0, 0, -92), (8, 8, 11), seg=20, ring=14)              # il batacchio della campana
        loft(p, ORO, [(3, 0, 26), (9, 0, 26), (13, 0, 26)], [(6, 7), (8, 9.5), (9.4, 12)], (0, 1, 0), 26); ball(p, ANIMA, (10, 0, 26), (4.4, 7.6, 9.6), seg=20, ring=14)   # la gola che canta
        for k in range(9): a = k / 9 * 2 * PI; o = V(13.4, math.cos(a) * 9.4, 26 + math.sin(a) * 11.6); loft(p, MARMO, [o, o + V(3.4, -math.cos(a) * 4.0, -math.sin(a) * 5.0)], [1.3, 0.2], (0, 0, 1), 6)
        return p

    def guscio_petto():
        """Le due ante del petto, spalancate come un trittico."""
        p = Pezzo()
        for s in SY:
            R = rot(0, s * 58); c = V(16.5, s * 19.5, 26); scheggiata(p, c, (2.6, 17, 42), R, 1)
            for z in (-20.6, 20.6): box(p, ORO, c + V(0, 0, z), (3.6, 17.6, 1.6), R)
            for y in (-8.4, 8.4): box(p, ORO, c + R @ V(0, y, 0), (3.6, 1.4, 42), R)
            for k in range(4): cyl(p, ORO, c + R @ V(1.8, -5.1 + k * 3.4, -16), c + R @ V(1.8, -5.1 + k * 3.4, -2 + k * 4.6), 1.35, None, 12)
        shell(p, MARMO, (0, 0, 40), (14, 18, 14), (-80, 80), (-4, 40), 1.4, ORO, 0.6, 26, 8); return p

    def canna(p, a, b, r, rotta=0):
        """Una canna d'organo: il piede, la bocca e l'orlo."""
        a, b = V(*a), V(*b); d = unit(b - a); L = np.linalg.norm(b - a); e = a + d * L * (1 - rotta); cyl(p, ORO, a, a + d * r * 2.6, r * 0.45, r, 18); cyl(p, ORO, a + d * r * 2.5, e, r, None, 20); cyl(p, INCISO, e - d * 0.4, e + d * 0.15, r * 0.82, None, 18); q = a + d * r * 4.4; box(p, INCISO, q + V(-r * 0.86, 0, 0), (r * 0.5, r * 1.1, r * 0.9))
        if rotta: radici(p, e, d * 0.6 + V(-0.4, 0, 0), 3, 10, int(L) + int(a[1] * 3))
        else: cyl(p, ORO, e - d * 1.4, e, r * 1.12, None, 20)

    def organo_(p, rotto):
        rg = np.random.RandomState(4); box(p, MARMO, (-19, 0, 8), (12, 44, 9)); box(p, ORO, (-19, 0, 13), (13, 46, 1.8))
        for i in range(11): y = (i - 5) * 4.3; h = 98 - abs(i - 5) * 11.5; a = V(-19.5 - (i % 2) * 4.2, y, 12); b = a + V(-h * 0.12, y * h * 0.0052, h); FC.canna(p, a, b, 2.5 if i % 2 else 2.9, rg.uniform(0.25, 0.75) if rotto and i not in (2, 7) else 0)

    def organo(): p = Pezzo(); FC.organo_(p, False); return p

    def organo_rotto(): p = Pezzo(); FC.organo_(p, True); return p

    def guscio_schiena(): p = Pezzo(); shell(p, MARMO, (-1, 0, 28), (14.5, 19, 22), (92, 268), (-44, 46), 1.3, ORO, 0.6, 26, 14, exp=2.6); return p

    def guscio_gonna():
        """La campana."""
        p = Pezzo(); Z = [-4, -9, -22, -48, -72, -88, -96, -99]; r = [13, 19, 21.5, 24.5, 30, 38, 43, 43.5]
        shell_z = lambda k: [(0, 0, z) for z in Z]; loft(p, MARMO, shell_z(0), [(x, x) for x in r], seg=48)
        for z, x in ((-9, 19.4), (-24, 22.2), (-66, 28.6), (-84, 36.2), (-98, 43.6)): band_ring(p, ORO, (0, 0, z), x, 2.6, 1.6, None, 64)
        for i in range(12): a = i * PI / 6; d = V(math.cos(a), math.sin(a), 0); box(p, ORO, d * 24.6 + V(0, 0, -46), (1.0, 1.6, 36), Rz(math.degrees(a)) @ rot(6)); ball(p, ANIMA if i % 3 == 0 else ORO, d * 32.4 + V(0, 0, -76), 1.9, seg=12, ring=8)
        return p

    def testa(): return ST.testa()

    def guscio_testa():
        """La maschera che canta: bocca spalancata, occhi chiusi, una corona di cannette."""
        p = Pezzo(); shell(p, MARMO, (0.4, 0, 13), (11.3, 9.5, 15), (28, 332), (-44, 86), 1.0, ORO, 0.4, 36, 18); FC.volto(p, V(0.6, 0, 12.5), 1.0)
        for i in range(9): g = -80 + i * 20; d = Rz(g) @ V(1, 0, 0); a = V(0, 0, 21) + d * 9.4; cyl(p, ORO, a, a + d * 3 + V(0, 0, 13 - abs(i - 4) * 1.5), 1.05, None, 12)
        return p

    def volto(p, c, k):
        """Un volto liscio d'angelo che canta."""
        shell(p, MARMO, c, V(11.8, 9.0, 13.6) * k, (-62, 62), (-58, 66), 0.9 * k, ORO, 0.35 * k, 24, 20)
        b = c + V(11.2, 0, -5.4) * k; ball(p, INCISO, b, V(1.6, 2.7, 3.6) * k, seg=18, ring=12); ring_tube(p, ORO, [b + V(1.0, 2.9 * math.cos(a), 3.9 * math.sin(a)) * k for a in np.linspace(0, 2 * PI, 25)[:-1]], 0.42 * k)
        loft(p, MARMO, [c + V(11.4, 0, 5) * k, c + V(13.4, 0, 0.2) * k, c + V(11.9, 0, -0.8) * k], [0.9 * k, 1.5 * k, 0.8 * k], (0, 1, 0), 10)
        for s in SY: tube(p, INCISO, [c + V(10.9, s * 2.1, 3.0) * k, c + V(10.8, s * 4.0, 2.2) * k, c + V(9.4, s * 6.0, 3.2) * k], 0.36 * k, 0.2 * k, 6, 12); tube(p, ANIMA, [c + V(11.0, s * 3.6, 1.6) * k, c + V(11.0, s * 3.5, -3) * k, c + V(8.9, s * 3.3, -8.6) * k], 0.24 * k, 0.1 * k, 5, 10)

    def maschera():
        p = Pezzo(); FC.volto(p, V(-8, 0, 0), 0.9)
        for i in range(9): a = i / 9 * 2 * PI; d = V(0, math.cos(a), math.sin(a)); piuma(p, V(-3, 0, 0) + d * 7, V(-6, 0, 0) + d * 18, 3.6, (1, 0, 0), i, 0.8, 8, 5)
        return p

    def guscio_spalla(): p = Pezzo(); shell(p, MARMO, (0, 1.5, 0), (9.4, 9, 9.6), (-60, 240), (-30, 84), 1.2, ORO, 0.6, 24, 12); [cyl(p, ORO, (-4.5 + k * 3, 7, 5), (-5.0 + k * 3.4, 12, 16 + (k % 2) * 4), 1.2, None, 12) for k in range(4)]; return p


def catmull(P, n):
    P = [2 * P[0] - P[1]] + P + [2 * P[-1] - P[-2]]; m = len(P) - 3; out = []
    for i in range(n):
        u = i / (n - 1) * m; k = min(int(u), m - 1); t = u - k; a, b, c, d = P[k:k + 4]; out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out


SENZA = {"corpo", "testa", "ala", "ala_ossa", "ala_bassa", "lancia", "bilancia", "anello", "organo", "organo_rotto", "aureola", "maschera"}      # gia' fitti di loro
VENA = Mat((0.30, 0.29, 0.28), 0.5, 0.0, var=0.2)
ML.FINEZZA[0] = 1.35
CLASSI = {"FG": FG, "FA": FA, "FC": FC}
_fatti = {}


def uno(k, n):
    if (k, n) not in _fatti:
        p = getattr(CLASSI[k], n)()
        if n not in SENZA: p.join(DE.marmo(p, sum(map(ord, k + n)), ORO, VENA, 1.5 if n == "guscio_gonna" else 1.0, n != "guscio_testa" and k != "FG"))
        _fatti[(k, n)] = p
    return _fatti[(k, n)]


COMUNI = {"Corpo": ("corpo", 17000), "GuscioPetto": ("guscio_petto", 24000), "GuscioSchiena": ("guscio_schiena", 24000), "GuscioTesta": ("guscio_testa", 18000), "GuscioSpalla": ("guscio_spalla", 14000)}
PROPRI = {"FG": {"GuscioGonna": ("guscio_gonna", 34000), "Aureola": ("aureola", 6000), "Bilancia": ("bilancia", 4000), "Lancia": ("lancia", 3000)},
          "FA": {"Ala": ("ala", 26000), "AlaOssa": ("ala_ossa", 9000), "AlaBassa": ("ala_bassa", 9000), "Gamba": ("gamba", 4000), "GuscioGamba": ("guscio_gamba", 4000), "Anello": ("anello", 5000)},
          "FC": {"GuscioGonna": ("guscio_gonna", 34000), "Organo": ("organo", 16000), "OrganoRotto": ("organo_rotto", 9000), "Maschera": ("maschera", 5000)}}
SPECCHI = {"GuscioSpalla", "Ala", "AlaOssa", "AlaBassa", "Gamba", "GuscioGamba"}


def tutto(k, danno=0):
    p = Pezzo(); N = V(0, 0, 118 + (14 if k == "FG" else 0)); C = N + V(-1.43, 0, 52.28); D = lambda n, t=None, R=None, s=1.0: p.join(uno(k, n), R, N if t is None else t, s)
    D("corpo"); D("testa", C)
    if not danno: [D(n) for n in ("guscio_petto", "guscio_schiena")]; D("guscio_testa", C)
    for s in SY:
        w = (lambda q: q) if s > 0 else mirror; sh = N + V(-2.42, s * 22.33, 42.7); p.join(w(ST.braccio() if not danno else ST.braccio_rotto()), None, sh)
        if not danno: p.join(w(uno(k, "guscio_spalla")), None, sh)
        if k == "FA":
            p.join(w(uno(k, "ala" if not danno else "ala_ossa")), Rz(s * 16), N + V(-13, s * 7, 38)); p.join(w(uno(k, "ala_bassa")), Rz(s * 24), N + V(-15, s * 7, 14)); h = N + V(-2, s * 7, -16); p.join(w(uno(k, "gamba")), None, h)
            if not danno: p.join(w(uno(k, "guscio_gamba")), None, h)
            p.join(uno(k, "anello"), None, sh + V(26, s * 51, -4))
    if k == "FG":
        D("aureola", N + V(-24, 0, 66)); D("lancia", N + V(-2.42, 22.33, 42.7) + V(26, 51, -4), rot(62)); D("bilancia", N + V(-2.42, -22.33, 42.7) + V(26, -51, -4))
        if not danno: D("guscio_gonna")
    if k == "FC":
        D("organo" if not danno else "organo_rotto")
        if not danno: D("guscio_gonna")
        for i, (y, z) in enumerate(((-58, 44), (60, 58), (52, -8))): D("maschera", N + V(14, y, z), Rz(-y * 0.5))
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cl = [k for k in CLASSI if k in a[2:]] or list(CLASSI); nomi = [n for n in a[2:] if n not in CLASSI and n != "foto"]
    for k in cl:
        if "foto" in a[2:]:
            for t, d in (("intero", 0), ("rotto", 1)):
                clear(); p = tutto(k, d); finish(p, 4, ao_dist=20.0, salto=8); o = IB.to_obj(p, k + t); o.data.materials.append(IB.mat_foto())
                IB.photo(os.path.abspath(os.path.join(a[1], "Classe_%s_%s.png" % (k, t))), (0, 0, 122), 620 if k == "FA" else 500, yaw=24, pitch=5, size=(720, 760), samples=20); print("FOTO", k, t, flush=True)
            continue
        T = dict(COMUNI); T.update(PROPRI[k])
        for n, (f, tri) in T.items():
            for s in ("", "S") if n in SPECCHI else ("",):
                if nomi and n + s not in nomi: continue
                clear(); q = uno(k, f); p = mirror(q) if s else Pezzo().join(q); finish(p, 8, ao_dist=20.0); o = IB.to_obj(p, "SM_%s_%s%s" % (k, n, s)); n0 = IB.decima(o, tri); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0])); print("FEDELE", o.name, n0, flush=True)


if __name__ == "__main__": main()

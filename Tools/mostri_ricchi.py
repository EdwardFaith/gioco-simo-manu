# EYE IN THE SKY - (Claude di Simo) I DIECI MOSTRI RIFATTI (disegni approvati da Simo il 2026-12-27): qui i pezzi nuovi che si aggiungono, o che
# prendono il posto, di quelli di Tools/mostri_blender.py. applica(G) si chiama in fondo a quel file, prima di main(): cosi' cubetti (.col), gusci
# lisci (Tools/gusci_blender.py) e foto vedono gli stessi modelli. Le misure delle ossa e i punti deboli NON cambiano. Quello che brilla e' il debole.
import colossi_blender as C
from modelli_lib import *

TAU = 2 * PI
def SN(a): return math.sin(a)
def CS(a): return math.cos(a)


def ciocca(p, m, a, b, giu, w):
    """Una ciocca piatta che curva verso il basso."""
    a, b = V(*a), V(*b); L = np.linalg.norm(b - a); d = unit(b - a)
    o = np.cross(d, V(0, 0, 1)); o = unit(o) if np.linalg.norm(o) > 0.05 else V(0, 1, 0)
    pts = [a - d * w * 0.5, a + (b - a) * 0.35 + V(0, 0, L * 0.06), a + (b - a) * 0.7, b - V(0, 0, L * giu)]
    loft(p, m, pts, [(w, w * 0.4), (w * 1.05, w * 0.42), (w * 0.62, w * 0.28), (w * 0.05, w * 0.05)], ref=o, seg=6)


def fa_ciuffi(G):
    def ciuffi(p, c, r, n, L, w, giu=0.9, seme=1, mats=None, dove=None):
        """Il pelo dello yeti: tante ciocche piatte a strati, chiare in punta e piu' scure sotto."""
        mats = mats or (G["PELO"], G["PELO"], G["PELO2"], G["PELO"], G["PELO3"])
        rng = np.random.RandomState(seme); c = V(*c); r = V(*np.broadcast_to(r, 3)); n = int(n * 2.1); w = w * 0.72
        for i in range(n):
            z = 1 - 2 * (i + 0.5) / n; a = i * 2.39996; d = V(math.sqrt(1 - z * z) * CS(a), math.sqrt(1 - z * z) * SN(a), z)
            if dove is not None and not dove(d): continue
            q = c + d * r * 0.95; t = unit(d * 0.55 + V(0, 0, -giu) + rng.uniform(-0.22, 0.22, 3)); l = L * rng.uniform(0.75, 1.25)
            ciocca(p, mats[i % len(mats)], q, q + t * l, 0.10, w * rng.uniform(0.75, 1.15))
    return ciuffi


def foglie(p, mats, c, r, n, seme, s=60):
    """Una chioma: foglie a punta sparse su un ellissoide, girate a caso."""
    rng = np.random.RandomState(seme); c, r = V(*c), V(*r)
    for i in range(n):
        d = unit(rng.normal(size=3)); d[2] = d[2] * 0.7 + 0.15; q = c + d * r * rng.uniform(0.55, 1.05); t = unit(d + rng.uniform(-0.6, 0.6, 3)); l = s * rng.uniform(0.8, 1.5)
        o = unit(np.cross(t, unit(rng.normal(size=3))))
        loft(p, mats[i % len(mats)], [q - t * l * 0.1, q + t * l * 0.45 + V(0, 0, l * 0.08), q + t * l * 1.15 - V(0, 0, l * 0.12)], [(l * 0.08, 3), (l * 0.36, 5), (l * 0.04, 2)], ref=o, seg=6)


def cristallo(p, m, a, b, r, seg=6):
    """Un cristallo a facce: fusto e punta."""
    a, b = V(*a), V(*b); o = V(0, 1, 0) if abs(unit(b - a)[1]) < 0.9 else V(1, 0, 0)
    loft(p, m, [a, a + (b - a) * 0.12, a + (b - a) * 0.72, b], [(r * 0.8, r * 0.8), (r, r * 0.9), (r * 0.8, r * 0.72), (r * 0.04, r * 0.04)], ref=o, seg=seg)


def bulloni(p, m, pts, r=16):
    for q in pts: ball(p, m, q, V(r, r, r), seg=8, ring=5)


def applica(G):
    g = type("G", (), G); spike = G["spike"]
    PZ = C.PEZZI
    def piu(f, n, fn, togli=False):
        """Aggiunge fn(p) al pezzo n del mostro f (togli: lo sostituisce)."""
        old, occhi = PZ[f][n]
        def nuovo():
            p = Pezzo() if togli else old()
            fn(p); return p
        PZ[f][n] = (nuovo, occhi)
    G["PELO3"] = Mat((0.3, 0.4, 0.53), 0.9, 0.0, var=0.2)
    G["ciuffi"] = fa_ciuffi(G)

    # ------------------------------------------------------------ M0 il mastino: la fornace si vede fra le costole, tubi, borchie, collare
    def m0_torace(p):
        for x in (-85, 128):   # fra le fasce la caldaia accesa, dietro una grata di costole
            cyl(p, g.FORNACE, V(x - 34, 0, 12), V(x + 34, 0, 12), 244, 244, 34, 0.05)
            for k in range(13):
                a = -0.55 + (PI + 1.1) * k / 12; q = V(0, CS(a) * 256, 12 + SN(a) * 256); tube(p, g.ACCIAIO, [q + V(x - 62, 0, 0), q * V(1, 1.035, 1.035) + V(x, 0, 0), q + V(x + 62, 0, 0)], 13, 13, 7, 7)
        for sy in (-1, 1):
            tube(p, g.RUGG, [V(-280, sy * 150, 90), V(-150, sy * 300, 150), V(60, sy * 312, 120), V(230, sy * 250, 170)], 26, 26, 10, 26, ridges=9, depth=0.2)
            tube(p, g.FERRO2, [V(-250, sy * 170, -90), V(-60, sy * 285, -130), V(180, sy * 270, -120), V(330, sy * 150, -150)], 20, 20, 8, 22, ridges=8, depth=0.2)
            for k in range(3): cyl(p, g.FERRO, V(-60 - k * 62, sy * (128 + k * 14), 300 + k * 88), V(-74 - k * 62, sy * (130 + k * 14), 322 + k * 88), 72, 72, 16, 0.2)
            cyl(p, g.ACCIAIO, V(230, sy * 280, -20), V(230, sy * 304, -20), 70, 62, 16, 0.2); bulloni(p, g.ACCIAIO, [V(230 + CS(a) * 94, sy * 288, -20 + SN(a) * 94) for a in np.linspace(0, TAU, 9)[:8]], 12)
        for k in range(9):   # il collare di punte
            a = -0.5 + (PI + 1.0) * k / 8; d = V(0, CS(a), SN(a)); spike(p, g.ACCIAIO, V(370, 0, 0) + d * 165, V(345, 0, 0) + d * 285, 24)
        tube(p, g.RUGG, [V(370, CS(a) * 170, SN(a) * 165) for a in np.linspace(0, TAU, 25)], 30, 30, 10, 40)
    piu("M0", "Torace", m0_torace)
    def m0_ventre(p):
        cyl(p, g.FORNACE, V(-20, 0, 0), V(-330, 0, 0), 118, 118, 26, 0.05)
        for k in range(8):
            a = TAU * k / 8 + 0.2; tube(p, g.ACCIAIO if k % 2 else g.RUGG, [V(70, CS(a) * 150, SN(a) * 150), V(-160, CS(a) * 158, SN(a) * 158), V(-440, CS(a) * 170, SN(a) * 170)], 11, 11, 7, 14)
        bulloni(p, g.ACCIAIO, [V(-640 + dx, sy * 232, 90) for sy in (-1, 1) for dx in (-120, -40, 40, 120)])
        for k in range(4): box(p, g.ROSSOE if k % 2 else g.FERRO, (-500 - k * 78, 0, 248 - k * 8), (64, 240 - k * 26, 26), R=rot(-10, 0, 0), bev=0.25)
        for sy in (-1, 1): cyl(p, g.RUGG, V(-820, sy * 70, 40), V(-900, sy * 90, 70), 46, 52, 14, 0.2); cyl(p, g.FORNACE, V(-880, sy * 86, 64), V(-904, sy * 91, 71), 38, 38, 12, 0.1)
    piu("M0", "Ventre", m0_ventre)
    def m0_testa(p):
        for sy in (-1, 1):
            cyl(p, g.FERRO2, V(725, sy * 34, 40), V(760, sy * 38, 34), 22, 18, 12, 0.2)
            for k in range(3): box(p, g.FERRO2, (600 - k * 92, sy * 112, 34 + k * 14), (70, 14, 30), R=rot(6, 0, sy * -18), bev=0.3)
            bulloni(p, g.ACCIAIO, [V(690 - k * 84, sy * (70 + k * 8), 96 + k * 9) for k in range(5)], 13)
            tube(p, g.RUGG, [V(120, sy * 160, -70), V(280, sy * 185, -80), V(410, sy * 130, -50)], 22, 22, 8, 16, ridges=6, depth=0.2)
            loft(p, g.ROSSOE, [V(180, sy * 178, 200), V(100, sy * 214, 325), V(20, sy * 224, 420)], [(18, 52), (15, 38), (6, 10)], ref=V(1, 0, 0.3), seg=10, exp=3.0)
        for k in range(4): a = -0.6 + 0.4 * k; tube(p, g.FERRO2, [V(462, SN(a) * 96, 134 + CS(a) * 96), V(488, SN(a) * 60, 134 + CS(a) * 40), V(470, SN(a) * 96, 134 - CS(a) * 88)], 9, 9, 6, 8)
        cyl(p, g.ACCIAIO, V(396, 0, 140), V(428, 0, 137), 118, 112, 26, 0.2)
        for k in range(5): box(p, g.FERRO, (60 - k * 46, 0, 170 + 8 * k), (40, 200 - k * 22, 30), R=rot(16, 0, 0), bev=0.25)
    piu("M0", "Testa", m0_testa)
    def m0_coscia(p):
        for z in (-70, 70): tube(p, g.ACCIAIO, [V(20, 96, z), V(150, 104, z * 0.9), V(300, 76, z * 0.6)], 14, 10, 8, 10)
        bulloni(p, g.ACCIAIO, [V(x, 100, z) for x in (20, 160) for z in (-52, 52)], 12); cyl(p, g.ACCIAIO, V(320, -92, 0), V(320, 92, 0), 36, 36, 12, 0.2)
        cyl(p, g.RUGG, V(0, -92, 0), V(0, 100, 0), 76, 70, 18, 0.2)
    piu("M0", "Coscia", m0_coscia)
    def m0_zampa(p):
        for k in range(4): box(p, g.FERRO if k % 2 else g.ROSSOE, (60 + k * 64, 0, 78 - k * 7), (54, 110 - k * 10, 22), R=rot(-7, 0, 0), bev=0.25)
        tube(p, g.RUGG, [V(10, 52, 0), V(170, 64, 0), V(330, 62, 0)], 13, 13, 8, 14, ridges=8, depth=0.2)
        for k in range(4): cyl(p, g.FERRO2, V(352, (k - 1.5) * 50, 110), V(372, (k - 1.5) * 52, 150), 26, 22, 10, 0.2)
    piu("M0", "Zampa", m0_zampa)

    # ------------------------------------------------------------ M1 il verme: pelle a pieghe, setole, spine lunghe ai lati, gengive
    PELLEV = Mat((0.3, 0.12, 0.06), 0.8, 0.0, var=0.35)
    def setole(p, m, pts, n, seme, l, giu=0.0):
        rng = np.random.RandomState(seme)
        for i in range(n): q, d = pts(rng); spike(p, m, q, q + unit(V(*d) + rng.uniform(-0.3, 0.3, 3)) * l * rng.uniform(0.6, 1.3) - V(0, 0, giu), 9)
    def m1_anello(p):
        for x, r in ((-250, 432), (-150, 478), (-50, 488), (60, 488), (170, 488), (262, 440)): tube(p, PELLEV, [V(x, CS(a) * r, SN(a) * r) for a in np.linspace(0, TAU, 37)], 26, 26, 7, 60)
        for sy in (-1, 1):   # le spine lunghe dei fianchi, con cui si arrampica
            for k in range(2): x = 110 - k * 190; loft(p, g.DENTE, [V(x, sy * 470, -30), V(x - 60, sy * 700, 40), V(x - 210, sy * 850, -40)], [(58, 58), (38, 34), (4, 4)], ref=(0, 0, 1), seg=10); tube(p, PELLEV, [V(x + 10, sy * 470, -30), V(x - 20, sy * 560, -10)], 86, 60, 12, 5)
        for k in range(6):   # la polvere e i graffi: placchette rotte fra una piastra e l'altra
            R = rot(0, 0, 30 + 60 * k); loft(p, g.PIASTRA, [R @ V(150, 0, 470), R @ V(20, 0, 520), R @ V(-140, 0, 500)], [(20, 50), (34, 78), (14, 46)], ref=R @ V(0, 0, 1), seg=10, exp=3.0)
            for j in (-1, 1): spike(p, g.DENTE, R @ V(-250, j * 150, 540), R @ V(-370, j * 170, 610), 30)
        setole(p, g.DENTE, lambda r: (lambda a: (V(r.uniform(-280, 280), CS(a) * 480, SN(a) * 480), (-0.7, CS(a), SN(a))))(r.uniform(0, TAU)), 70, 3, 120)
    piu("M1", "Anello", m1_anello)
    def m1_testa(p):
        for x, r in ((20, 505), (330, 505), (400, 470)): tube(p, PELLEV, [V(x, CS(a) * r, SN(a) * r) for a in np.linspace(0, TAU, 37)], 30, 30, 8, 60)
        for r, n, l in ((410, 26, 120), (215, 9, 120)):
            for k in range(n): a = TAU * k / n + 0.1; d = V(0, CS(a), SN(a)); spike(p, g.DENTE, V(450, 0, 0) + d * r, V(450 + l, 0, 0) + d * (r - 70), 28)
        for k in range(12): a = TAU * k / 12; d = V(0, CS(a), SN(a)); tube(p, g.CARNE, [V(500, 0, 0) + d * 380, V(555, 0, 0) + d * 300, V(560, 0, 0) + d * 215], 34, 20, 8, 8)
        for k in range(8): a = TAU * (k + 0.5) / 8; d = V(0, CS(a), SN(a)); spike(p, g.DENTE, V(180, 0, 0) + d * 545, V(-60, 0, 0) + d * 800, 60)
        setole(p, g.DENTE, lambda r: (lambda a: (V(r.uniform(0, 340), CS(a) * 520, SN(a) * 520), (-0.5, CS(a), SN(a))))(r.uniform(0, TAU)), 60, 5, 140)
    piu("M1", "Testa", m1_testa)
    def m1_petalo(p):
        for k in range(6):   # le nervature della gengiva e i denti sul bordo
            x = 70 + k * 88; z = -62 - k * k * 6.4; w = np.interp(k, (0, 2, 5), (230, 275, 90)); tube(p, g.CARNE, [V(x, -w, z + 26), V(x + 20, 0, z - 6), V(x, w, z + 26)], 24, 24, 8, 14)
            for sy in (-1, 1): spike(p, g.DENTE, V(x, sy * (w + 16), z + 26), V(x + 60, sy * (w + 95), z - 90), 26)
        spike(p, g.DENTE, V(680, 0, -370), V(740, 0, -560), 46)
        for sy in (-1, 1): tube(p, g.PIASTRA, [V(0, sy * 170, 50), V(250, sy * 190, 55), V(520, sy * 110, -110)], 34, 16, 8, 14)
    piu("M1", "Petalo", m1_petalo)
    def m1_coda(p):
        for k in range(9): x = 260 - k * 135; r = np.interp(x, (-1050, -650, -200, 200, 330), (35, 195, 366, 456, 376)); tube(p, PELLEV, [V(x, CS(a) * r, SN(a) * r) for a in np.linspace(0, TAU, 31)], 24, 24, 7, 50)
        for sy in (-1, 1): loft(p, g.DENTE, [V(-930, sy * 40, 0), V(-1180, sy * 190, 30), V(-1460, sy * 120, 120)], [(70, 60), (44, 40), (4, 4)], ref=(0, 0, 1), seg=10)
    piu("M1", "Coda", m1_coda)

    # ------------------------------------------------------------ M2 la manta: ali a costole, corna, la sacca con le vene che pende sotto
    def m2_corpo(p):
        for k in range(9): a = TAU * k / 9; tube(p, g.PELLEM2, [V(40 + CS(a) * 255, SN(a) * 165, -165), V(40 + CS(a) * 190, SN(a) * 122, -248), V(40 + CS(a) * 60, SN(a) * 40, -292)], 17, 8, 7, 10)   # la rete che tiene la sacca
        for k in range(7): a = TAU * k / 7 + 0.3; ball(p, g.LUCEV, (40 + CS(a) * 285, SN(a) * 190, -178), V(44, 40, 50), seg=12, ring=8)
        for k in range(5): tube(p, g.PELLEM2, [V(40 + (k - 2) * 70, (k % 2 - 0.5) * 80, -285), V(20 + (k - 2) * 80, (k % 2 - 0.5) * 110, -400), V(-40 + (k - 2) * 90, (k % 2 - 0.5) * 60, -520 - k * 22)], 13, 5, 7, 12); ball(p, g.LUCEV, (-40 + (k - 2) * 90, (k % 2 - 0.5) * 60, -530 - k * 22), V(20, 20, 26), seg=10, ring=7)
        for sy in (-1, 1):
            for k in range(6): x = 330 - k * 120; tube(p, g.PELLEM, [V(x, sy * 60, 215), V(x - 20, sy * 215, 130), V(x - 30, sy * 285, -20), V(x - 10, sy * 200, -130)], 20, 12, 8, 16)   # le costole
            for k in range(5): spike(p, g.OSSOM, V(320 - k * 160, sy * 170, 165), V(210 - k * 160, sy * 290, 290 - k * 12), 26)
            for k in range(4): loft(p, g.PELLEM2, [V(520 - k * 34, sy * (120 + k * 26), 10 - k * 10), V(450 - k * 34, sy * (180 + k * 26), -10), V(420 - k * 34, sy * (165 + k * 26), -70)], [(24, 60), (18, 70), (8, 20)], ref=V(1, 0, 0), seg=10, exp=3.0)   # le branchie
    piu("M2", "Corpo", m2_corpo)
    def m2_ala(l, w0, w1, bordo, punta):
        def fn(p):
            for k in range(9):   # le costole dell'ala: fitte, dal braccio al bordo, e fuori la frangia strappata
                t = (k + 0.5) / 9; y = l * t; w = np.interp(t, (0, 1), (w0, w1)); x0 = 60 + (bordo - 60) * t
                tube(p, g.PELLEM, [V(x0, y, 20), V(x0 - w * 0.45, y + 18, 28), V(x0 - w * 1.0, y + 30, 6)], 17, 7, 7, 12); tube(p, g.PELLEM2, [V(x0, y, -26), V(x0 - w * 0.5, y + 18, -30), V(x0 - w, y + 30, -8)], 14, 6, 7, 10)
                loft(p, g.MEMBR, [V(x0 - w * 0.9, y, 0), V(x0 - w * 1.08, y + 16, -8), V(x0 - w * 1.26 - 40, y + 34, -22)], [(l * 0.055, 8), (l * 0.04, 6), (4, 2)], ref=V(0, 1, 0), seg=8, exp=3.0)
                ball(p, g.LUCEA, V(x0 - w * (0.3 + 0.12 * (k % 3)), y + 12, 24), V(18, 14, 10), seg=8, ring=6)
            for k in range(5): q = V(np.interp(k / 4, (0, 1), (80, bordo)), l * (0.1 + 0.2 * k), 40); spike(p, g.OSSOM, q, q + V(70, 30, 95), 20)
        return fn
    piu("M2", "Ala1", m2_ala(780, 760, 640, 40, False)); piu("M2", "Ala2", m2_ala(860, 640, 120, -330, True))
    def m2_testa(p):
        for k in range(4): spike(p, g.OSSOM, V(330 - k * 100, 0, 108 + k * 10), V(230 - k * 110, 0, 215 + k * 26), 26)
        for sy in (-1, 1):
            tube(p, g.PELLEM2, [V(330, sy * 100, 92), V(250, sy * 180, 128), V(130, sy * 196, 132)], 30, 24, 8, 12)   # l'arcata sull'occhio
            tube(p, g.OSSOM, [V(20, sy * 150, 60), V(-150, sy * 320, 120), V(-330, sy * 390, 90)], 34, 8, 10, 14, ridges=6, depth=0.2)
            for k in range(5): ball(p, g.LUCEA, (400 - k * 48, sy * (108 + k * 11), 34 + k * 6), V(13, 9, 9), seg=8, ring=6)
            ball(p, g.PELLEM2, (505, sy * 44, 8), V(20, 14, 12), seg=8, ring=6)
    piu("M2", "Testa", m2_testa)

    # ------------------------------------------------------------ M3 lo scorpione: marmo crepato con l'oro nelle crepe, filigrane, giunti
    CREPA = Mat((1.0, 0.62, 0.16), 0.25, 0.6, glow=0.32)
    def kintsugi(p, c, r, n, seme, su=(-0.1, 1.2), w=8.0):
        rng = np.random.RandomState(seme); c, r = V(*c), V(*r)
        for i in range(n):
            a, e = rng.uniform(0, TAU), rng.uniform(*su); pts = []
            for k in range(6): pts.append(c + r * V(CS(e) * CS(a), CS(e) * SN(a), SN(e))); a += rng.uniform(-0.25, 0.25); e += rng.uniform(-0.2, 0.2)
            tube(p, CREPA, pts, w, w * 0.5, 6, 16)
            q, h = pts[2], pts[2] + (pts[4] - pts[2]) * 0.4 + rng.uniform(-60, 60, 3); h = c + (h - c) / max(1e-3, np.linalg.norm((h - c) / r)); tube(p, CREPA, [q, (q + h) / 2 + unit(q - c) * 4, h], w * 0.7, w * 0.3, 6, 8)
    def m3_torace(p):
        kintsugi(p, (60, 0, 0), (388, 353, 219), 9, 1)
        for sy in (-1, 1):
            for k in range(4): x = 230 - k * 135; cyl(p, g.ORO, V(x, sy * 265, -25), V(x, sy * 330, -35), 74, 62, 18, 0.25); cyl(p, g.ORO2, V(x, sy * 322, -34), V(x, sy * 345, -38), 44, 38, 14, 0.2)
            tube(p, g.ORO, [V(390 - 40 * t, sy * (60 + 60 * SN(t * 1.3)), 178 + 10 * CS(t)) - V(0, 0, 0.12 * (390 - 40 * t - 60) ** 2 / 100) for t in np.linspace(0, 12, 30)], 8, 8, 6, 60)
        for k in range(5): spike(p, g.ORO, V(330 - k * 130, 0, 205 - abs(k - 2) * 12), V(260 - k * 130, 0, 330 - abs(k - 2) * 20), 28)
    piu("M3", "Torace", m3_torace)
    def m3_ventre(p):
        kintsugi(p, (-190, 0, 8), (320, 335, 226), 9, 2, (0.0, 0.9))
        for k in range(24): a = TAU * k / 24; bulloni(p, g.ORO, [V(-190 + CS(a) * 172, SN(a) * 172, 222)], 13)
        for k in range(8): a = TAU * (k + 0.5) / 8; d = V(CS(a), SN(a), 0); tube(p, g.ORO, [V(-190, 0, 262) + d * 132, V(-190, 0, 345) + d * 100, V(-190, 0, 372) + d * 38], 12, 7, 7, 10)   # la gabbia della gemma
        for sy in (-1, 1):
            for k in range(4): spike(p, g.ORO, V(-20 - k * 135, sy * (300 - k * 14), 60), V(-110 - k * 135, sy * (420 - k * 26), 90), 24)
    piu("M3", "Ventre", m3_ventre)
    def m3_testa(p):
        kintsugi(p, (90, 0, 6), (172, 176, 106), 6, 3, (-0.2, 1.0), 6)
        for sy in (-1, 1):
            for k in range(4): spike(p, g.ORO, V(40 - k * 26, sy * (150 - k * 32), 95 + k * 6), V(-90 - k * 40, sy * (240 - k * 52), 270 + k * 34), 24)
            tube(p, g.ORO, [V(215, sy * 60, 40), V(120, sy * 160, 88), V(-20, sy * 150, 90)], 14, 12, 8, 14)
            for k in range(4): spike(p, g.MARMO, V(240 + k * 40, sy * (82 + k * 8 - k * k * 5), -56), V(262 + k * 40, sy * (60 + k * 4 - k * k * 5), -112), 14)
    piu("M3", "Testa", m3_testa)
    for n, c, r, k in (("Braccio", (210, 0, 0), (218, 125, 125), 6), ("Pinza", (190, 0, 0), (215, 200, 143), 7)): piu("M3", n, lambda p, c=c, r=r, k=k: kintsugi(p, c, r, k, k, (-0.9, 0.9), 7))
    def m3_zampa(p):
        for k in range(5): box(p, g.ORO if k % 2 else g.MARMO, (90 + k * 78, 0, 62 - k * 6), (64, 62 - k * 6, 18), R=rot(-5, 0, 0), bev=0.25); spike(p, g.ORO, V(120 + k * 90, 0, -44 + k * 4), V(170 + k * 90, 0, -98 + k * 9), 13)
    piu("M3", "Zampa", m3_zampa)
    def m3_femore(p):
        for sy in (-1, 1): tube(p, g.ORO, [V(60, sy * 66, 0), V(200, sy * 68, 26), V(420, sy * 50, 0)], 9, 9, 6, 14)
        kintsugi(p, (210, 0, 0), (270, 68, 82), 4, 6, (-0.8, 0.9), 5)
    piu("M3", "Femore", m3_femore)
    for i in range(5):
        def m3_coda(p, i=i):
            r = 128 - i * 11; kintsugi(p, (-160, 0, 0), (152, r * 1.14, r * 1.14), 5, 20 + i, (-1.2, 1.2), 6)
            for a in np.linspace(0, TAU, 9)[:8]: tube(p, g.ORO, [V(-20, CS(a) * r * 0.75, SN(a) * r * 0.75), V(30, CS(a) * r * 0.55, SN(a) * r * 0.55)], 12, 8, 6, 4)
        piu("M3", "Coda%d" % (i + 1), m3_coda)

    # ------------------------------------------------------------ M4 lo yeti: pugni di ghiaccio a schegge, corna enormi, barba gelata
    def m4_pugno(p):
        rng = np.random.RandomState(11)
        for i in range(34):   # il guanto di cristalli attorno al pugno
            d = unit(rng.normal(size=3)); d[2] = d[2] * 0.8 - 0.1
            if d[2] > 0.55: continue
            q = V(20, 0, -500) + d * V(120, 110, 100); cristallo(p, g.GHIACCIO, q, q + unit(d + V(0.25, 0, -0.25)) * rng.uniform(120, 260), rng.uniform(34, 62))
        for k in range(5): a = TAU * k / 5; cristallo(p, g.GHIACCIO, V(CS(a) * 150, SN(a) * 140, -400), V(CS(a) * 250, SN(a) * 235, -260), 36)
    piu("M4", "Avambraccio", m4_pugno)
    def m4_busto(p):
        for k in range(9): a = TAU * k / 9; d = V(0.55, CS(a), SN(a)); cristallo(p, g.GHIACCIO, V(420, 0, 420) + d * 125, V(430, 0, 420) + d * V(150, 1, 1) * (210 + 60 * (k % 2)) * V(0.006, 1, 1), 34)
        for sy in (-1, 1):
            for k in range(6): q = V(20 - k * 70, sy * (360 - k * 38), 700 - k * 22); cristallo(p, g.GHIACCIO, q, q + V(-110, sy * (190 - k * 18), 430 - k * 42), 58 - k * 4)
            for k in range(3): tube(p, g.CUOIO, [V(395 - k * 14, sy * 60, 330 - k * 84), V(370 - k * 14, sy * 170, 320 - k * 84), V(290, sy * 260, 330 - k * 84)], 24, 14, 8, 12)
    piu("M4", "Busto", m4_busto)
    def m4_testa(p):
        for sy in (-1, 1):
            tube(p, g.CORNO, [V(20, sy * 180, 240), V(-130, sy * 400, 400), V(-140, sy * 610, 250), V(80, sy * 640, 90), V(330, sy * 520, 130), V(450, sy * 420, 280)], 104, 12, 16, 46, ridges=22, depth=0.16)
            for k in range(3): cristallo(p, g.GHIACCIO, V(-120 + k * 70, sy * (600 + k * 15), 230 - k * 60), V(-180 + k * 70, sy * (720 + k * 20), 60 - k * 90), 24)
            for k in range(3): tube(p, g.CUOIO, [V(300 - k * 12, sy * 30, 62 - k * 24), V(290 - k * 12, sy * 88, 70 - k * 22), V(235, sy * 140, 60 - k * 20)], 13, 8, 7, 10)
            for k in range(4): spike(p, g.DENTE, V(300, sy * (26 + k * 24), 2), V(318, sy * (28 + k * 25), -62), 17)
        for k in range(9): y = -120 + k * 30; cristallo(p, g.GHIACCIO, V(255 - abs(y) * 0.5, y, -140), V(280 - abs(y) * 0.5, y * 1.05, -300 - (120 - abs(y)) * 1.1), 19)
    piu("M4", "Testa", m4_testa)

    # ------------------------------------------------------------ M5 la regina: corona di lame, uova vive con l'embrione, alette con le vene
    EMBR = Mat((0.25, 0.32, 0.03), 0.4, 0.0, glow=0.12)
    def m5_addome(p):
        rng = np.random.RandomState(9)
        for sy in (-1, 1):
            for k in range(11):   # uova grosse, trasparenti: dentro si vede la larva
                x = -230 - (k % 6) * 128 - (k // 6) * 60; z = -40 - (k // 6) * 140 + rng.uniform(-20, 20); y = sy * (330 - abs(x + 500) * 0.2 - (k // 6) * 80); r = rng.uniform(70, 96)
                ball(p, g.UOVA, (x, y, z), V(r, r * 0.8, r * 1.15), seg=18, ring=12); tube(p, EMBR, [V(x + r * 0.4, y + sy * r * 0.62, z + r * 0.5), V(x - r * 0.3, y + sy * r * 0.84, z + r * 0.1), V(x + r * 0.15, y + sy * r * 0.7, z - r * 0.5)], r * 0.2, r * 0.08, 8, 10)
                tube(p, g.MOLLE, [V(x + CS(a) * r * 1.02, y - sy * r * 0.1, z + SN(a) * r * 1.16) for a in np.linspace(0, TAU, 15)], 17, 17, 7, 22)
            for k in range(7): x = -120 - k * 145; tube(p, g.MOLLE, [V(x, sy * 120, 330 - abs(x + 500) * 0.3), V(x - 10, sy * 300, 150 - abs(x + 500) * 0.12), V(x - 10, sy * 330, -80), V(x, sy * 190, -260 + abs(x + 500) * 0.2)], 24, 18, 8, 20)
        for k in range(5): x = -150 - k * 200; z = (40, 85, 95, 50, -30)[k]; r = (235, 345, 372, 315, 210)[k]; [spike(p, g.CHIT, V(x, sy * r * 0.62, z + r * 0.8), V(x - 100, sy * r * 0.85, z + r * 1.08), 34) for sy in (-1, 1)]
    piu("M5", "Addome", m5_addome)
    def m5_testa(p):
        for k in range(9):   # la corona
            a = math.radians(-72 + 18 * k); h = 1.0 + 0.35 * CS(a * 1.4); d = V(-0.4, SN(a), CS(a)); q = V(0, SN(a) * 160, 70 + CS(a) * 110)
            loft(p, g.LAMA if k % 2 == 0 else g.CHIT, [q, q + d * 190 * h, q + d * 330 * h + V(-90, 0, 0), q + d * 470 * h + V(-60, 0, 40)], [(40, 24), (46, 18), (28, 12), (3, 3)], ref=V(0, CS(a), -SN(a)), seg=10)
        tube(p, g.LAMA, [V(20, SN(a) * 172, 60 + CS(a) * 126) for a in np.linspace(-1.45, 1.45, 15)], 26, 26, 8, 30)
        for sy in (-1, 1):
            for k in range(5): ball(p, g.UOVA, (170 - k * 34, sy * (172 - k * 4), 20 + k * 22), V(16, 12, 14), seg=8, ring=6)
            for k in range(3): tube(p, g.CHIT2, [V(320 - k * 18, sy * (30 + k * 20), -60), V(400 - k * 10, sy * (50 + k * 30), -120), V(380, sy * (30 + k * 22), -200)], 15, 6, 7, 10)
    piu("M5", "Testa", m5_testa)
    VENA5 = Mat((0.35, 0.22, 0.05), 0.4, 0.0)
    def m5_torace(p):
        for sy in (-1, 1):   # le alette tese, con le vene
            for k in range(2):
                a = V(60 - k * 120, sy * 130, 225); b = V(-420 - k * 210, sy * (760 - k * 170), 620 - k * 260); o = unit(np.cross(b - a, V(0, 0, 1)) * sy)
                loft(p, g.ALA, [a + (b - a) * t for t in (0, 0.25, 0.6, 0.9, 1)], [(20, 9), (110, 9), (165, 8), (110, 7), (30, 5)], ref=o, seg=16, exp=2.6)
                for j in range(5): s = (j - 2) / 2.0; tube(p, VENA5, [a, a + (b - a) * 0.35 + o * s * 95, a + (b - a) * 0.7 + o * s * 145, a + (b - a) * 0.95 + o * s * 70], 11, 4, 6, 14)
            for k in range(4): spike(p, g.CHIT, V(230 - k * 130, sy * 215, 90), V(170 - k * 130, sy * 330, 190), 28)
        for k in range(5): tube(p, g.CHIT2, [V(290 - k * 130, SN(a) * 262, CS(a) * 256) for a in np.linspace(-1.5, 1.5, 15)], 15, 15, 7, 24)
    piu("M5", "Torace", m5_torace)
    def m5_zampa(p):
        for k in range(9): spike(p, g.CHIT, V(120 + k * 66, 22 * (1 if k % 2 else -1), 44 - k * 3), V(170 + k * 66, 60 * (1 if k % 2 else -1), 92 - k * 5), 11)
        for x in (60, 420): tube(p, g.CHIT, [V(x, CS(a) * (68 - x * 0.04), SN(a) * (72 - x * 0.04)) for a in np.linspace(0, TAU, 13)], 13, 13, 7, 18)
        for sy in (-1, 1): spike(p, g.LAMA, V(790, 0, 0), V(870, sy * 60, 50), 14)
    piu("M5", "Zampa", m5_zampa)

    # ------------------------------------------------------------ M6 la salamandra: lastre di crosta che si staccano, branchie di fiamma
    CROSTA3 = Mat((0.028, 0.022, 0.024), 0.85, 0.0, edge=(0.45, 0.13, 0.03), var=0.3, crack=(1.0, 0.24, 0.03))
    def lastre(p, c, r, n, seme, s, dove):
        rng = np.random.RandomState(seme); c, r = V(*c), V(*r)
        for i in range(n):
            z = 1 - 2 * (i + 0.5) / n; a = i * 2.39996 + 0.7; d = V(math.sqrt(1 - z * z) * CS(a), math.sqrt(1 - z * z) * SN(a), z)
            if not dove(d): continue
            nn = unit(d / r); q = c + d * r * 1.05; R = rot(-90 + math.degrees(math.asin(np.clip(nn[2], -1, 1))), math.degrees(math.atan2(nn[1], nn[0])), 0) @ rot(rng.uniform(-9, 9), rng.uniform(0, 90), rng.uniform(-9, 9))
            box(p, CROSTA3, q, V(s * rng.uniform(1.3, 2.0), s * rng.uniform(1.0, 1.5), s * 0.42), R=R, bev=0.35, taper=0.78)
    def m6_torace(p):
        lastre(p, (30, 0, 0), (480, 274, 234), 60, 3, 74, lambda d: d[2] > -0.1 and not (d[2] > 0.7 and abs(d[0]) < 0.55))
        for k in range(10): a = TAU * k / 10; d = V(CS(a), SN(a), 0); spike(p, CROSTA3, V(0, 0, 250) + d * 165, V(0, 0, 380 + 40 * (k % 2)) + d * 205, 46)
        for k in range(5): a = TAU * k / 5 + 0.4; d = V(CS(a), SN(a), 0); tube(p, g.LAVA, [V(0, 0, 300) + d * 110, V(0, 0, 262) + d * 190, V(0, 0, 180) + d * 268], 22, 10, 7, 10)
    piu("M6", "Torace", m6_torace)
    piu("M6", "Ventre", lambda p: lastre(p, (-370, 0, 0), (490, 260, 224), 60, 4, 70, lambda d: d[2] > -0.1))
    def m6_testa(p):
        lastre(p, (300, 0, 25), (372, 268, 158), 34, 5, 56, lambda d: d[2] > 0.35)
        rng = np.random.RandomState(6)
        for sy in (-1, 1):
            for k in range(3):   # le branchie: piume di fuoco
                a = V(-10 - k * 20, sy * 200, 40 + k * 55); b = V(-260 - k * 50, sy * (560 - k * 70), 90 + k * 230)
                for j in range(11):
                    q = a + (b - a) * (0.22 + 0.078 * j); l = 190 * SN(0.5 + j * 0.23)
                    for s in (-1, 1): e = q + V(-l * 0.8, sy * l * 0.15, s * l * 0.75); loft(p, g.BRACE if (j + k) % 3 == 0 else g.LAVA, [q, (q + e) / 2 + V(0, 0, s * 14), e + V(-20, 0, 26)], [(17, 8), (15, 7), (2, 2)], ref=V(0, 1, 0), seg=6)
                tube(p, g.CROSTA2, [a, (a + b) / 2 + V(20, sy * 30, 20), b], 32, 8, 8, 14)
            spike(p, CROSTA3, V(300, sy * 180, 200), V(170, sy * 250, 370), 44); spike(p, CROSTA3, V(180, sy * 190, 170), V(20, sy * 280, 310), 38)
            ball(p, CROSTA3, (610, sy * 48, 40), V(30, 20, 18), seg=10, ring=7)
    piu("M6", "Testa", m6_testa)

    # ------------------------------------------------------------ M7 il guardiano: blocchi di pietra con le fughe, foglie vere, liane, rune
    FOG = (Mat((0.07, 0.26, 0.035), 0.75, 0.0, var=0.3), Mat((0.14, 0.38, 0.05), 0.7, 0.0, var=0.3), Mat((0.04, 0.16, 0.03), 0.8, 0.0, var=0.3)); g.MUSCHIO = G["MUSCHIO"]
    def blocchi(p, c, size, nx, seme, faccia=1):
        """La faccia davanti (+X) a corsi di pietre sfalsate, qualcuna sporge, qualcuna manca."""
        rng = np.random.RandomState(seme); cx, cy, cz = c; sx, sy, sz = size; hz = sz / nx
        for r in range(nx):
            n = max(2, int(round(sy / hz / 1.7))); w = sy / n; off = w * 0.5 * (r % 2)
            for k in range(n + (r % 2)):
                y0 = max(-sy / 2, -sy / 2 + k * w - off); y1 = min(sy / 2, -sy / 2 + (k + 1) * w - off)
                if y1 - y0 < 24 or rng.rand() < 0.08: continue
                for f in ((1, -1) if faccia == 2 else (1,)): box(p, G["PIETRA"] if rng.rand() > 0.25 else G["PIETRA2"], (cx + f * (sx / 2 + rng.uniform(2, 14)), cy + (y0 + y1) / 2, cz - sz / 2 + (r + 0.5) * hz), (34, y1 - y0 - 9, hz - 9), R=rot(rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), 0), bev=0.18)
    def liane(p, pts, l, seme):
        rng = np.random.RandomState(seme)
        for q in pts:
            q = V(*q); h = l * rng.uniform(0.6, 1.3); e = q + V(rng.uniform(-30, 40), rng.uniform(-40, 40), -h); tube(p, G["RADICE"], [q, (q + e) / 2 + V(26, 0, 0), e], 11, 6, 6, 12)
            for k in range(int(h / 42)): foglie(p, FOG, q + (e - q) * ((k + 0.5) * 42 / h), (16, 16, 12), 3, seme * 31 + k, 34)
    def m7_busto(p):
        blocchi(p, (60, 0, 470), (600, 800, 400), 5, 1, 2); blocchi(p, (20, 0, 120), (420, 440, 300), 4, 2, 2)
        cyl(p, G["OROV"], V(388, 0, 420), V(412, 0, 420), 168, 158, 30, 0.2); ball(p, G["RUNA"], (400, 0, 420), V(64, 104, 104), seg=22, ring=14)
        for k in range(8): a = TAU * k / 8; d = V(0, CS(a), SN(a)); tube(p, G["RADICE"], [V(420, 0, 420) + d * 92, V(436, 0, 420) + d * 165, V(405, 0, 420) + d * 270], 20, 9, 7, 12)
        for sy in (-1, 1):
            foglie(p, FOG, (-260, sy * 560, 1160), (210, 210, 140), 150, 5 + sy, 78); foglie(p, FOG, (-60, sy * 440, 860), (180, 170, 60), 60, 8 + sy, 58)
            liane(p, [(230 - k * 90, sy * 640, 700) for k in range(4)], 300, 12 + sy)
            for k in range(7): box(p, G["OROV"], (388, sy * (70 + k * 48), 655), (22, 26, 44), bev=0.25)
        liane(p, [(395, y, 300) for y in (-280, -190, 200, 290)], 230, 21)
    piu("M7", "Busto", m7_busto)
    def m7_testa(p):
        for k in range(20): a = TAU * k / 20; box(p, G["OROV"], (272, CS(a) * 186, 110 + SN(a) * 186), (30, 26, 26), R=rot(0, 0, math.degrees(a)), bev=0.3)
        for k in range(12): a = TAU * k / 12; tube(p, G["RUNA"], [V(312, CS(a) * 40, 110 + SN(a) * 66), V(316, CS(a) * 82, 110 + SN(a) * 82)], 6, 4, 6, 4)
        for sy in (-1, 1): blocchi(p, (20, sy * 190, 130), (400, 80, 380), 4, 7 + sy); box(p, G["RUNA"], (150, sy * 232, 160), (90, 18, 150), bev=0.2)
        for k in range(9):
            a = math.radians(-80 + 20 * k); foglie(p, FOG, V(-20, SN(a) * 60, 230) + V(-0.25, SN(a), CS(a)) * (540 - abs(k - 4) * 25), (95, 95, 75), 34 if k % 2 == 0 else 16, 40 + k, 58)
        foglie(p, FOG, (40, 0, 350), (200, 240, 40), 60, 60, 52)
    piu("M7", "Testa", m7_testa)
    def m7_avambraccio(p):
        blocchi(p, (0, 0, -170), (330, 300, 230), 3, 9, 2); radici = G["radici"]; radici(p, (0, 0, 10), (0, 0, -330), 195, 5, 14, 20)
        for k in range(4): box(p, G["OROV"], (240, -114 + k * 76, -520), (18, 50, 60), bev=0.3); box(p, G["PIETRA2"], (182, -114 + k * 76, -612), (90, 60, 50), bev=0.25)
        liane(p, [(120, sy * 165, -330) for sy in (-1, 1)], 170, 15)
    piu("M7", "Avambraccio", m7_avambraccio)
    def m7_braccio(p):
        blocchi(p, (0, 0, 10), (330, 280, 220), 3, 17, 2); foglie(p, FOG, (0, 0, 140), (170, 160, 40), 50, 18, 54); liane(p, [(90, 150, -100), (-80, 150, -100)], 200, 19)
    piu("M7", "Braccio", m7_braccio)
    def m7_gamba(z, w, h, s):
        def fn(p): blocchi(p, (0, 0, z), (w, w * 0.86, h), 3, s, 2); foglie(p, FOG, (0, 0, z + h * 0.55), (w * 0.5, w * 0.45, 24), 24, s + 3, 44)
        return fn
    piu("M7", "Coscia", m7_gamba(-90, 320, 280, 23)); piu("M7", "Stinco", m7_gamba(-140, 300, 260, 27))

    # ------------------------------------------------------------ M8 il millepiedi d'ossa: tendini e muscoli vivi fra le vertebre, ossa scheggiate
    TEND = Mat((0.72, 0.42, 0.34), 0.35, 0.0, var=0.2)
    def m8_anello(p):
        for k in range(14):   # i fasci di muscolo
            a = TAU * k / 14; d = V(0, CS(a), SN(a)); tube(p, g.VIVA if k % 3 else TEND, [V(-330, 0, 0) + d * 236, V(-60, 0, 0) + d * 318, V(170, 0, 0) + d * 314, V(325, 0, 0) + d * 232], 38 if k % 3 else 20, 30 if k % 3 else 16, 8, 16)
        for sy in (-1, 1):
            for x in (190, -10, -210):
                tube(p, TEND, [V(x + 60, sy * 180, 250), V(x + 10, sy * 420, 170), V(x - 30, sy * 470, -40)], 13, 9, 6, 14)
                ball(p, g.OSSO, (x - 30, sy * 500, -90), V(74, 62, 74), seg=12, ring=8); spike(p, g.OSSO, V(x - 20, sy * 520, -60), V(x - 60, sy * 680, 20), 26)
            for k in range(3): spike(p, g.OSSO2, V(200 - k * 170, sy * 170, 400), V(110 - k * 170, sy * 260, 540), 34)
        for k in range(3): ball(p, g.SACCA, (150 - k * 150, (k - 1) * 70, -318), V(74, 62, 48), seg=14, ring=9)
    piu("M8", "Anello", m8_anello)
    def m8_testa(p):
        rng = np.random.RandomState(4)
        for i in range(9):   # le fessure del cranio
            a = V(rng.uniform(60, 640), rng.uniform(-150, 150), 0); f = lambda q: V(q[0], q[1], np.interp(q[0], (0, 120, 420, 680), (330, 455, 372, 205)) - q[1] ** 2 * 0.0011)
            pts = [f(a + V(k * 34, rng.uniform(-24, 24), 0)) for k in range(5)]; tube(p, g.OSSO2, pts, 9, 4, 6, 12)
        for sy in (-1, 1):
            tube(p, g.OSSO, [V(620, sy * 150, 195), V(500, sy * 262, 306), V(340, sy * 330, 290)], 46, 34, 10, 14)
            for k in range(4): tube(p, TEND, [V(120 - k * 40, sy * 330, 60 - k * 40), V(240 - k * 20, sy * 330, -120), V(300 - k * 10, sy * 270, -230)], 16, 12, 7, 10)
            for k in range(4): spike(p, g.DENTE, V(360 + k * 120, sy * (300 - k * 38), -40), V(400 + k * 120, sy * (330 - k * 36), -300 + k * 26), 40)
            loft(p, g.OSSO, [V(560, sy * 190, -20), V(800, sy * 330, -220), V(1080, sy * 330, -260), V(1240, sy * 250, -60)], [(74, 74), (58, 56), (38, 36), (4, 4)], ref=(0, 0, 1), seg=12)   # le zanne
    piu("M8", "Testa", m8_testa)

    # ------------------------------------------------------------ M9 il leviatano: la cresta rossa, le luci vive sul fianco, scaglie fitte
    CRESTA = Mat((0.62, 0.04, 0.05), 0.35, 0.0, glow=0.10, var=0.25); RAGGIO = Mat((0.28, 0.02, 0.04), 0.4, 0.0, var=0.2)
    G["PINNA"] = CRESTA
    def vela(p, pts, h, n):
        """Una cresta: membrana fra i raggi, coi raggi che sporgono."""
        P = [V(*q) for q in pts]; T = np.linspace(0, 1, n); B = [V(*[np.interp(t, np.linspace(0, 1, len(P)), [q[i] for q in P]) for i in range(3)]) for t in T]
        for k in range(n):
            e = B[k] + V(-0.45, 0, 1) * h(T[k]); tube(p, RAGGIO, [B[k], (B[k] + e) / 2 + V(20, 0, 0), e + V(-0.45, 0, 1) * 46], 19, 5, 7, 10)
            if k: a = (B[k] + B[k - 1]) / 2; hh = (h(T[k]) + h(T[k - 1])) * 0.5; w = np.linalg.norm(B[k] - B[k - 1]) * 0.62; loft(p, CRESTA, [a - V(0, 0, 20), a + V(-0.2, 0, 0.5) * hh, a + V(-0.42, 0, 0.9) * hh], [(w, 9), (w, 7), (w * 0.8, 4)], ref=V(1, 0, 0), seg=8, exp=3.0)
    def scagliette(p, x0, x1, r, seme, s=62):
        rng = np.random.RandomState(seme)
        for j in range(6):
            for k in range(17): a = math.radians(-118 + 14.7 * k + (7 if j % 2 else 0)); d = V(0, SN(a), CS(a)); x = x0 + (x1 - x0) * (j + 0.5) / 6; ball(p, g.SCAGLIA if (j + k) % 4 else g.SCAGLIA2, V(x, 0, 0) + d * r(x), V(s * 1.25, s * 0.86, 24) * rng.uniform(0.85, 1.12), R=rot(0, 0, -math.degrees(a)) @ rot(12, 0, 0), seg=8, ring=5)
    def luci(p, x0, x1, r, n):
        for sy in (-1, 1):
            for k in range(n): x = x0 + (x1 - x0) * (k + 0.5) / n; ball(p, g.LUCEM, (x, sy * (r(x) + 8), 10 - 26 * (k % 2)), V(26, 18, 26), seg=10, ring=7); tube(p, g.SCAGLIA2, [V(x + CS(a) * 34, sy * (r(x) + 6), 10 - 26 * (k % 2) + SN(a) * 34) for a in np.linspace(0, TAU, 11)], 9, 9, 6, 14)
    def m9_anello(p):
        r = lambda x: 432 - max(0, abs(x) - 200) * 0.25; scagliette(p, 300, -330, r, 3); luci(p, 290, -310, r, 6); vela(p, [(290, 0, 400), (0, 0, 430), (-300, 0, 400)], lambda t: 330, 5)
        for sy in (-1, 1): loft(p, CRESTA, [V(120, sy * 400, -170), V(-20, sy * 560, -260), V(-220, sy * 700, -380)], [(90, 12), (100, 9), (20, 4)], ref=V(1, 0, 0), seg=10, exp=3.0); [tube(p, RAGGIO, [V(120 + j * 60, sy * 400, -170), V(-20 + j * 64, sy * 560, -255), V(-230 + j * 30, sy * 720, -390)], 13, 5, 6, 10) for j in (-1, 0, 1)]
    piu("M9", "Anello", m9_anello)
    def m9_coda(p):
        r = lambda x: np.interp(x, (-900, -400, 100, 330), (66, 226, 382, 386)); scagliette(p, 280, -820, r, 5, 70); luci(p, 260, -700, r, 7); vela(p, [(280, 0, 380), (-200, 0, 300), (-780, 0, 110)], lambda t: 330 - 190 * t, 9)
        for s in (-1, 1): [tube(p, RAGGIO, [V(-800, 0, s * 20), V(-1050 + j * 70, 0, s * 330), V(-1450 + j * 26, 0, s * 740)], 20, 6, 7, 14) for j in (-2, -1, 0, 1, 2)]
    piu("M9", "Coda", m9_coda)
    def m9_testa(p):
        vela(p, [(620, 0, 335), (380, 0, 440), (120, 0, 430), (-110, 0, 395)], lambda t: 190 + 260 * SN(PI * min(1, t * 0.8 + 0.15)), 9)
        rng = np.random.RandomState(8)
        for i in range(90):
            x = rng.uniform(-60, 620); a = rng.uniform(-1.25, 1.25); w, h, z = [np.interp(x, (-120, 150, 420, 680, 900), q) for q in ((420, 470, 345, 225, 130), (410, 400, 252, 160, 90), (0, 40, 110, 100, 60))]
            ball(p, g.SCAGLIA2 if i % 3 else g.SCAGLIA, (x, SN(a) * w * 0.98, z + CS(a) * h * 0.98), V(64, 42, 18), R=rot(0, 0, -math.degrees(a)) @ rot(8, 0, 0), seg=8, ring=5)
        for sy in (-1, 1):
            for k in range(3):   # i raggi della gorgiera
                a, b = V(0, sy * 380, 120 - k * 150), V(-480, sy * (900 - k * 90), 420 - k * 330)
                for j in (-1, 1): tube(p, RAGGIO, [a + V(0, 0, j * 70), (a + b) / 2 + V(0, 0, j * 105), b + V(-60, sy * 40, j * 40)], 17, 5, 7, 12)
            tube(p, g.SCAGLIA2, [V(560, sy * 215, 285), V(440, sy * 300, 345), V(300, sy * 335, 330)], 48, 34, 9, 12)
            for k in range(6): ball(p, g.LUCEM, (700 - k * 92, sy * (222 + k * 34), 40 + k * 4), V(17, 13, 17), seg=8, ring=6)
            for k in range(2): tube(p, g.SCAGLIA, [V(800, sy * (70 + k * 30), 40), V(980, sy * (240 + k * 130), -40 - k * 60), V(860, sy * (460 + k * 160), -260 - k * 90)], 20, 5, 7, 18); ball(p, g.LUCEM, V(860, sy * (460 + k * 160), -265 - k * 90), V(26, 26, 26), seg=10, ring=7)
            for k in range(5): spike(p, g.DENTE, V(380 + k * 100, sy * (292 - k * 30), -46), V(395 + k * 100, sy * (300 - k * 30), -140), 22)
    piu("M9", "Testa", m9_testa)

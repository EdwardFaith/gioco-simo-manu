# EYE IN THE SKY - (Claude delle costruzioni) LA VESTE DEL TEMPIO DEI FEDELI: l'architettura scolpita che copre i blocchi (Terra/EyeHallDress.cpp la monta).
# Misure della caserma di quartiere (EyeHalls::FTempleDim, 1 blocco = 50 cm); per le altre grandezze il gioco scala i pezzi.
#   blender -b --factory-startup --python Tools/veste_tempio_blender.py -- <foto|fbx> <cartella> [pezzi]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
B = 50.0; R0 = 13 * B; ALTO = 9 * B; ARCO = 2 * PI / 12


def Colonna():
    """Origine a terra nel centro. Zoccolo +-206, fusto scanalato, capitello con due giri d'acanto, volute e volti; abaco piatto a 802."""
    p = Pezzo(); cuscino(p, MARMO, (0, 0, 27), (412, 412, 56), exp=26, n=14); cuscino(p, ORO, (0, 0, 57), (398, 398, 6), exp=26, n=10)
    tornio(p, MARMO, [(1, 58), (198, 58), (204, 70), (198, 84), (186, 88), (178, 98), (186, 108), (190, 114), (184, 122), (172, 126), (1, 126)], seg=96, smusso=3)
    tornio(p, ORO, [(178, 88), (183, 90), (183, 95), (177, 98)], seg=96); [ball(p, ORO, (199 * math.cos(a), 199 * math.sin(a), 71), (6, 6, 6), seg=10, ring=7) for a in np.arange(40) * PI / 20]
    n, m = 192, 40; t = np.linspace(0, 1, m); th = np.arange(n + 1) / n * 2 * PI   # il fusto: 24 scanalature con la testa tonda
    r = 167 - 22 * t ** 1.4; fl = np.abs(np.cos(th * 12)) ** .6; giu = np.minimum(sm(.01, .05, t), 1 - sm(.93, .98, t)); fascia = 1 - np.clip(gob(t, .60, .035) * 1.6, 0, 1); k = 10.5 * fl[None] * (giu * fascia)[:, None]
    P = np.stack([(r[:, None] - k) * np.cos(th), (r[:, None] - k) * np.sin(th), np.repeat((124 + 476 * t)[:, None], n + 1, 1)], -1); N = np.stack([np.cos(th), np.sin(th), th * 0], -1)[None]
    pelle(p, MARMO, P, N, 1.08 - k * .045)
    z = 124 + 476 * .60; tornio(p, ORO, [(150, z - 17), (164, z - 17), (166, z - 12), (162, z - 9), (162, z + 9), (166, z + 12), (164, z + 17), (150, z + 17)], seg=96)
    for i in range(24): a = i * PI / 12; ball(p, MARMO, (163 * math.cos(a), 163 * math.sin(a), z), (5, 9, 9), R=Rz(math.degrees(a)), seg=12, ring=8)
    tornio(p, ORO, [(130, 594), (152, 594), (157, 602), (152, 610), (130, 612)], seg=96)
    c = [(143, 606), (143, 650), (150, 690), (166, 722), (190, 748)]; tornio(p, MARMO, [(1, 606)] + c + [(1, 748)], seg=72, smusso=4)
    for i in range(12): foglia(p, MARMO, Rz(i * 30) @ V(143, 0, 610), 84, 37, Rz(i * 30), .75)
    for i in range(12): foglia(p, MARMO, Rz(i * 30 + 15) @ V(142, 0, 612), 128, 34, Rz(i * 30 + 15), .72)
    for i in range(24): a = Rz(i * 15 + 7.5); tube(p, ORO, [a @ V(146, 0, 616), a @ V(150, 0, 668), a @ V(166, 0, 706)], 2.6, 1.6, seg=8)
    for i in range(4):
        R = Rz(45 + 90 * i); d = R @ V(1, 0, 0); o = R @ V(214, 0, 716)
        for s in SY: voluta(p, MARMO, o + R @ V(0, s * 9, 0), 32, -d, V(0, 0, 1), 7); tube(p, MARMO, [R @ V(152, s * 24, 668), R @ V(178, s * 18, 712), R @ V(204, s * 10, 746)], 6, 7, seg=10)
        R = Rz(90 * i); o = R @ V(190, 0, 722); ball(p, MARMO, o, (15, 17, 21), R=R, seg=28, ring=20, disp=lambda u: 1 + .16 * math.exp(-((u[1] / .16) ** 2 + ((u[2] + .05) / .30) ** 2)) * (u[0] > 0) - .07 * math.exp(-(((abs(u[1]) - .36) / .16) ** 2 + ((u[2] - .16) / .13) ** 2)) * (u[0] > 0))
        [ball(p, LUCE, o + R @ V(13, s * 6, 4), (2.2, 3.4, 1.6), R=R, seg=10, ring=6) for s in SY]; ring_tube(p, ORO, np.array([o + R @ V(-7, 27 * math.cos(q), 27 * math.sin(q) + 4) for q in np.arange(40) * PI / 20]), 2.2, 8)
        for s in SY: [penna(p, o + R @ V(-3, s * 12, -4 + 6 * k), o + R @ V(-8, s * (62 - 9 * k), 6 + 15 * k), 8, curva=(0, 0, 4), asse=(0, 0, 1), bordo=False) for k in range(3)]
    q = 206.0; g = np.linspace(-1, 1, 25); lati = [(x, 1) for x in g[:-1]] + [(1, -x) for x in g[:-1]] + [(-x, -1) for x in g[:-1]] + [(-1, x) for x in g[:-1]]   # l'abaco coi lati incavati
    def abaco(mat, z0, z1, e): v = [V(x * (q + e) * (1 if abs(y) == 1 and abs(x) != 1 or abs(x) == 1 and abs(y) == 1 else 1), y * (q + e), 0) for x, y in lati]; N_ = len(v); inc = [1 - .045 * (1 - min(abs(x), abs(y)) ** 2 if max(abs(x), abs(y)) == 1 else 0) for x, y in lati]; v = [a * V(k if abs(y) < abs(x) or abs(x) == 1 and abs(y) != 1 else 1, k if abs(y) == 1 and abs(x) != 1 else 1, 1) for a, k, (x, y) in zip(v, inc, lati)]; p.add(np.array([a + V(0, 0, z0) for a in v] + [a * V(1.012, 1.012, 1) + V(0, 0, (z0 + z1) / 2) for a in v] + [a + V(0, 0, z1) for a in v]), [(i + r_ * N_, (i + 1) % N_ + r_ * N_, (i + 1) % N_ + (r_ + 1) * N_, i + (r_ + 1) * N_) for r_ in (0, 1) for i in range(N_)] + [tuple(range(N_))[::-1], tuple(range(2 * N_, 3 * N_))], mat)
    abaco(MARMO, 747, 768, -6); abaco(ORO, 768, 776, -2); abaco(MARMO, 776, 802, 2)
    for v in p.v: v[:, :2] *= np.interp(v[:, 2], [0, 112, 128, 620, 735, 802], [1, 1, 1.18, 1.18, 1.0, 1])[:, None]   # piu' grosso dei blocchi che copre
    return p


def pilastro(p, y, m, x0, x1, z0, z1):
    """Una lesena scanalata larga m (o mezza, al bordo della campata) con base e capitello."""
    f = lambda Y, Z: 9 - 5.0 * (np.abs(np.cos((Y - y) / m * PI * 2.5)) ** .7) * sm(z0 + 36, z0 + 44, Z) * (1 - sm(z1 - 74, z1 - 66, Z)); a, b = max(y - m / 2, -170.1), min(y + m / 2, 170.1)
    rilievo(p, MARMO, a, b, z0 + 20, z1 - 40, f, 3.0, base=x1 - 11, spess=x1 - x0 - 10); cornice(p, MARMO, [(x0, z0), (x1 + 6, z0), (x1 + 6, z0 + 16), (x1 + 1, z0 + 22), (x1 + 2, z0 + 30), (x0, z0 + 32)], a - (5 if a > -170 else 0), b + (5 if b < 170 else 0), 8)
    cornice(p, ORO, [(x0, z1 - 66), (x1, z1 - 66), (x1 + 3, z1 - 62), (x1, z1 - 58), (x0, z1 - 58)], a, b, 8); cornice(p, MARMO, [(x0, z1 - 18), (x1 + 3, z1 - 18), (x1 + 8, z1 - 8), (x1 + 8, z1), (x0, z1)], a - (5 if a > -170 else 0), b + (5 if b < 170 else 0), 8)
    for k in (-1, 0, 1):
        yy = y + k * m * .33
        if a <= yy <= b: foglia(p, MARMO, (x1 - 8, yy, z1 - 60), 44, m * .17, None, .5, 14)


def trabeazione(p, z, x):
    """Architrave, fregio col fiore e i dentelli, cornicione coi modiglioni. Alta 150."""
    Y = (-170.1, 170.1); cornice(p, MARMO, [(x - 40, z), (x + 2, z), (x + 2, z + 14), (x + 6, z + 16), (x + 6, z + 30), (x - 40, z + 30)], *Y, 18); cornice(p, ORO, [(x - 40, z + 30), (x + 9, z + 31), (x + 11, z + 34), (x + 9, z + 37), (x - 40, z + 38)], *Y, 18)
    f = lambda y, zz: 3.0 * orlo(np.abs(((y + 170.1) % 56.7) - 28.35) - 10 - 9 * np.sin((zz - z - 40) / 48 * PI), 3.5) + 4.5 * np.exp(-((((y + 170.1) % 56.7) - 28.35) ** 2 + (zz - z - 64) ** 2) / 45.0) + 2.4 * orlo(zz - z - 64 - 12 * np.sin(y / 56.7 * 2 * PI), 3)
    rilievo(p, MARMO, *Y, z + 37, z + 90, f, 3.0, base=x + 1); cornice(p, ORO, [(x - 40, z + 88), (x + 6, z + 89), (x + 8, z + 92), (x - 40, z + 94)], *Y, 18)
    [cuscino(p, MARMO, (x + 8, y, z + 101), (16, 8.6, 14), exp=9, n=3) for y in np.arange(-163, 170, 14.18)]; cornice(p, MARMO, [(x - 40, z + 93), (x + 2, z + 93), (x + 2, z + 109), (x + 18, z + 112), (x + 22, z + 118), (x + 22, z + 121), (x - 40, z + 121)], *Y, 18); ovoli(p, MARMO, z + 114, *Y, 11, 4.6, x + 20)
    cornice(p, MARMO, [(x - 40, z + 120), (x + 30, z + 122), (x + 34, z + 130), (x + 32, z + 138), (x - 40, z + 140)], *Y, 18); cornice(p, ORO, [(x - 40, z + 138), (x + 34, z + 139), (x + 36, z + 145), (x + 31, z + 151), (x - 60, z + 154)], *Y, 18)


def arco_dentro(Y, Z, m, z0, imp):
    """Dentro un'apertura larga 2m, con l'arco tondo dall'imposta in su."""
    return (np.abs(Y) < m) & (Z > z0) & ((Z < imp) | (Y ** 2 + (Z - imp) ** 2 < m * m))


def archivolto(p, mat, x, m, z0, imp, r, ref=6):
    q = [(x, -m, z) for z in np.linspace(z0, imp, 12)] + [(x, -m * math.cos(a), imp + m * math.sin(a)) for a in np.linspace(0, PI, 30)[1:-1]] + [(x, m, z) for z in np.linspace(imp, z0, 12)]; loft(p, mat, q, [(r, r * .8)] * len(q), (1, 0, 0), ref + 4)


def vetrata(p, x, m, z0, imp, dentro=False):
    """La vetrata: tasselli piombati attorno a un occhio, le colonnine, il rosone."""
    r = np.random.RandomState(5); nx, nz = 10, 22; H = imp + m - z0
    for i in range(nx):
        for j in range(nz):
            y = -m + (i + .5) * 2 * m / nx; z = z0 + (j + .5) * H / nz
            if not arco_dentro(y, z, m * .985, z0, imp + 2): continue
            d = math.hypot(y, z - imp); e = abs(((z - z0) % 62) - 31) + abs(y) * 1.0
            M = VETROB if (e < 14 or 24 < d < 33) else VETRO; M = Mat(tuple(M.col * r.uniform(.45, 1.15)), .2, 0, glow=M.glow * r.uniform(.8, 1.1), var=0)
            cuscino(p, M, (x, y, z), (3, 2 * m / nx - 1.6, H / nz - 1.6), exp=7, n=2)
    rilievo(p, FERRO, -m, m, z0, imp + m, lambda Y, Z: Y * 0, 8, buco=lambda Y, Z: ~arco_dentro(Y, Z, m + 5, z0 - 5, imp), base=x - 1.4)
    for y in (-m / 3, m / 3): tornio(p, MARMO, [(1, 0), (5.5, 0), (5.5, 5), (3.6, 9), (3.4, imp - z0 - 22), (5.5, imp - z0 - 16), (6, imp - z0 - 8), (1, imp - z0 - 8)], (x + 4, y, z0), 14)
    archivolto(p, MARMO, x + 4, m / 3 - 1, imp - 10, imp - 8, 2.6); [archivolto(q_, MARMO, x + 4, m / 3 - 1, imp - 10, imp - 8, 2.6) or p.join(q_, t=V(0, s * 2 * m / 3, 0)) for s in SY for q_ in [Pezzo()]]
    c = V(x + 4, 0, imp + m * .46); ring_tube(p, MARMO, np.array([c + V(0, m * .30 * math.cos(a), m * .30 * math.sin(a)) for a in np.arange(36) * PI / 18]), 3, 8); ball(p, ORO, c, (4, m * .13, m * .13), seg=18, ring=10); ball(p, LUCE, c + V(3.4, 0, 0), (2, m * .06, m * .06), seg=12, ring=8)
    for k in range(6): a = k * PI / 3 + PI / 6; tube(p, MARMO, [c + V(0, m * .12 * math.cos(a), m * .12 * math.sin(a)), c + V(0, m * .3 * math.cos(a), m * .3 * math.sin(a))], 1.9, seg=6, n=5)


def conci(m, z0, imp, forte=2.6):
    """Il bugnato: corsi di pietra con le fughe scavate; attorno all'arco i conci girano a raggiera."""
    def f(Y, Z):
        r = np.hypot(Y, Z - imp); ra = (r > m) & (r < m + 34) & (Z > imp); A = np.degrees(np.arctan2(Z - imp, Y))
        h = 45.0; k = np.floor(Z / h); g = np.minimum(np.abs(Z / h - np.round(Z / h)) * h, np.abs(((Y + (k % 2) * 28) / 56) - np.round((Y + (k % 2) * 28) / 56)) * 56); gr = np.minimum(np.abs(A / 18 - np.round(A / 18)) * 18 * np.maximum(r, 1) / 57.3, np.minimum(np.abs(r - m - 34), 60))
        return np.where(ra, 4.0 - forte * (1 - sm(0, 3.4, gr)), -forte * (1 - sm(0, 3.0, g))) + .5 * np.sin(Y * .13 + Z * .07) * np.sin(Z * .11)
    return f


def Baia(porta=False):
    """Una campata di fuori: 30 gradi, piegata sul raggio della sala. z 0 = il pavimento del ballatoio. Il muro a +32, le lesene a +62."""
    p = Pezzo(); m, z0, imp = (84, -1, 172) if porta else (76, 104, 262); lim = 85 if porta else 76
    rilievo(p, MARMO, -122, 122, 0, 356, conci(m + 12, z0, imp), 3.4, buco=lambda Y, Z: arco_dentro(Y, Z, m + 9, z0 - 2, imp), base=32, spess=34)
    for r_, x, M in ((5.5, 34, MARMO), (3.0, 40, ORO)): archivolto(p, M, x, m + (6 if M is MARMO else 13), z0, imp, r_)
    if porta:
        cuscino(p, MARMO, (40, 0, imp + m + 22), (24, 34, 44), exp=8, n=6); M = np.stack([V(0, 1, 0), V(0, 0, 1)]); mandorla(p, V(53, 0, imp + m + 22), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 13)
        for s in SY: [penna(p, V(42, s * (18 + 3 * k), imp + m + 12 + 8 * k), V(38, s * (92 - 12 * k), imp + m + 14 + 19 * k), 9, curva=(3, 0, 5), asse=(0, 0, 1)) for k in range(3)]; tornio(p, ORO, [(1, 0), (9, 0), (10, 8), (6, 12), (1, 13)], (44, s * (m + 13), imp - 4), 20)
    else:
        vetrata(p, 30, m, z0, imp); cornice(p, MARMO, [(20, 78), (44, 78), (48, 86), (52, 90), (52, 98), (46, 104), (20, 106)], -100, 100, 12); [voluta(p, MARMO, (40, s * 82, 66), 12, V(1, 0, 0), V(0, 0, 1), 7) for s in SY]
        rilievo(p, MARMO, -88, 88, 14, 72, lambda Y, Z: 4 * (np.maximum(np.abs(Y) - 78, np.abs(Z - 43) - 21) > 0) + 5 * np.exp(-((np.abs(Y) - 34) / 20) ** 2 - ((Z - 43 - 6 * np.sin(np.abs(Y) * .1)) / 9) ** 2) * (1 + .4 * np.sin(np.abs(Y) * .55)), 3, base=35); mandorla(p, V(38, 0, 43), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 11)
        cuscino(p, ORO, (42, 0, imp + m + 10), (16, 20, 28), exp=6, n=5)
    cornice(p, PIETRA, [(-10, 0), (46, 0), (46, 9), (40, 13), (-10, 14)], (-122 if not porta else -122), (122 if not porta else -m - 14), 10)
    if porta: cornice(p, PIETRA, [(-10, 0), (46, 0), (46, 9), (40, 13), (-10, 14)], m + 14, 122, 6)
    for s in SY: pilastro(p, s * 170.1, 104, 0, 60, 0, 358)
    trabeazione(p, 352, 32); return piega(p, R0)


def BaiaPorta(): return Baia(True)


def Dentro(porta=False):
    """La stessa campata vista da dentro (raggio 548, guarda il centro): zoccolo scuro, nicchia, cornice."""
    p = Pezzo(); r = 552.0; w = r * ARCO / 2; k = w / 170.1; m, z0, imp = (84, -1, 172) if porta else (72, 104, 262); H = 450
    f = conci(m + 8, z0, imp, 1.6); rilievo(p, MARMO, -w, w, 0, 330, f, 4, buco=lambda Y, Z: arco_dentro(Y, Z, m + 7, z0 - 2, imp), base=0, spess=26); archivolto(p, ORO, 3, m + 5, z0, imp, 4.5)
    if not porta: vetrata(p, -8, m, z0, imp); cornice(p, MARMO, [(-20, 82), (12, 84), (15, 92), (10, 102), (-20, 104)], -m - 12, m + 12, 10)
    for a, b in (((-w, -m - 12), (m + 12, w)) if porta else ((-w, w),)):
        rilievo(p, PIETRA, a, b, 0, 76, lambda Y, Z: 3.5 * (np.minimum(np.minimum(Y - a, b - Y), np.minimum(Z, 76 - Z)) < 12) + 2 * np.exp(-((Z - 38) / 9) ** 2), 4, base=3); cornice(p, ORO, [(-10, 76), (9, 77), (11, 80), (9, 84), (-10, 85)], a, b, 12)
    for s in SY:
        y0, y1 = (s * w - 16, s * w) if s > 0 else (s * w, s * w + 16); rilievo(p, MARMO, min(y0, y1), max(y0, y1), 0, 330, lambda Y, Z: 0 * Y + 2 * np.cos((np.abs(Y) - w) / 16 * PI), 4, base=9, spess=14); cornice(p, ORO, [(0, 318), (14, 319), (14, 330), (0, 331)], min(y0, y1), max(y0, y1), 4)
    cornice(p, MARMO, [(-20, 330), (10, 330), (12, 342), (22, 348), (24, 356), (-20, 358)], -w, w, 14); ovoli(p, MARMO, 345, -w, w, 11, 4, 17)
    rilievo(p, MARMO, -w, w, 356, 418, lambda Y, Z: 4 * np.exp(-((np.abs((Y + w) % (w / 2) - w / 4) - 16) / 6) ** 2) * np.exp(-((Z - 387) / 18) ** 4) + 5 * np.exp(-(((Y + w) % (w / 2) - w / 4) ** 2 + (Z - 387) ** 2) / 50), 3.4, base=2); cornice(p, ORO, [(-20, 416), (14, 418), (26, 430), (28, 438), (20, 446), (-20, 450)], -w, w, 14)
    for v in p.v: v[:, 0] *= -1   # guarda in dentro
    p.f = [q[::-1] for q in p.f]; return piega(p, r)


def DentroPorta(): return Dentro(True)


def guscio_cupola(R, dentro):
    """30 gradi di cupola schiacciata (0.56), a squame di marmo fuori, a lacunari dentro. z 0 = l'imposta."""
    p = Pezzo(); K = .56; na, ne = (56, 84) if dentro else (132, 230); A, E = np.meshgrid(np.linspace(-ARCO / 2, ARCO / 2, na), np.linspace(0, PI / 2 * .93, ne), indexing='ij'); arc = E / (PI / 2 * .93); s = A / (ARCO / 2)
    if dentro:
        righe = np.array([0, .19, .36, .51, .64, .75, .84]); k = np.clip(np.searchsorted(righe, arc, side='right') - 1, 0, 6); a0 = righe[k]; a1 = np.append(righe[1:], 1.0)[k]; q = (arc - a0) / (a1 - a0) * 2 - 1; col = 2 * ((s + 1) % 1.0) - 1
        d = np.maximum(np.abs(q), np.abs(col)); H = np.where(k < 6, -(13 * (1 - sm(.70, .78, d)) + 8 * (1 - sm(.45, .52, d))), 0) * np.cos(E) ** .3; H = -H * -1
    else:
        n = 15; v = arc * n; r1 = np.floor(v); t = v - r1; c = (s * 2.5 * np.maximum(.5, 1) + (r1 % 2) * .5) % 1.0 * 2 - 1; bordo = t - .50 * c * c   # le squame: tonde in basso, una sopra l'altra
        su = sm(-.07, .07, bordo); H = 2 + su * (9 * (1 - np.clip(bordo, 0, 1)) + 1.5 * np.exp(-(c * 4) ** 2)) - 2.5 * np.exp(-((np.abs(c) - 1) * 9) ** 2) * su; H = H * (1 - sm(.86, .92, np.abs(s))) * (1 - sm(.93, .97, arc))
    N = np.stack([np.cos(E) * np.cos(A), np.cos(E) * np.sin(A), np.sin(E) / K], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); sg = -1 if dentro else 1
    P = np.stack([R * np.cos(E) * np.cos(A), R * np.cos(E) * np.sin(A), R * K * np.sin(E)], -1); pelle(p, MARMO, P + N * (H * sg if not dentro else -H * sg * -1)[..., None], N * sg, np.clip(1 + (H - H.mean()) * .03, .6, 1.2), spess=14)
    f = lambda a, e, o: V(R * math.cos(e) * math.cos(a), R * math.cos(e) * math.sin(a), R * K * math.sin(e)) + unit(V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e) / K)) * o * sg
    for b in SY:   # le costole d'oro: meta' per ogni campata
        es = np.linspace(0, PI / 2 * .93, 40); loft(p, ORO, [f(b * (ARCO / 2 - .010), e, 5) for e in es], [(9, max(2.5, 11 * math.cos(e) ** .5))] * 40 if False else [(8, max(2.5, 10 * math.cos(e) ** .5)) for e in es], tuple(f(b * ARCO / 2, .6, 1) - f(b * ARCO / 2, .6, 0)), 14, 4.0)
        if not dentro: [ball(p, MARMO, f(b * (ARCO / 2 - .010), e, 13), (6, 6, 6), seg=12, ring=8) for e in np.linspace(.05, 1.35, 13)]
    if dentro:
        for i, u in enumerate((.095, .275, .435, .575, .695)):
            for c in (-.5, .5): e = u * PI / 2 * .93; ball(p, ORO, f(c * ARCO / 2, e, -14), (9 - i, 9 - i, 9 - i), seg=16, ring=10); [ball(p, ORO, f(c * ARCO / 2 + .032 * math.cos(q) * (1 - i * .08), e + .026 * math.sin(q), -15), (4.5, 4.5, 4.5), seg=8, ring=6) for q in np.arange(6) * PI / 3]
    else:   # l'abbaino tondo con l'occhio
        e = .52; o = f(0, e, 2); n = unit(V(math.cos(e), 0, math.sin(e) * .9)); u = V(0, 1, 0); v = np.cross(n, u); M = np.stack([v, u, n], 1); M = M if np.linalg.det(M) > 0 else np.stack([-v, u, n], 1)
        tornio(p, MARMO, [(24, -26), (46, -26), (46, 8), (40, 14), (30, 14), (26, 4), (24, 4)], o, 48, M, 2); tornio(p, ORO, [(33, 13), (38, 13), (38, 18), (33, 18)], o, 48, M); mandorla(p, o + n * 1, u, v, n, 25)
    return p


def Cupola(): return guscio_cupola(13.28 * B, False)
def CupolaDentro(): return guscio_cupola(9.95 * B, True)


def Lanterna():
    """Il tempietto in cima. z 0 = l'imposta della cupola + 0.56 R (il colmo)."""
    p = Pezzo(); tornio(p, MARMO, [(1, -52), (176, -52), (172, -34), (150, -24), (146, -8), (1, -8)], seg=72, smusso=3); tornio(p, ORO, [(140, -12), (152, -10), (152, -2), (140, 0)], seg=72); tornio(p, MARMO, [(1, -4), (138, -4), (138, 14), (1, 14)], seg=72)
    for i in range(10): a = i * PI / 5; o = V(118 * math.cos(a), 118 * math.sin(a), 12); tornio(p, MARMO, [(1, 0), (14, 0), (14, 6), (9, 11), (8, 104), (12, 110), (15, 118), (1, 118)], o, 20); tornio(p, ORO, [(7, 56), (11, 57), (11, 62), (7, 63)], o, 20)
    tornio(p, LUCE, [(1, 16), (40, 16), (52, 44), (46, 84), (20, 112), (1, 116)], seg=40, smusso=8); [ring_tube(p, ORO, np.array([(56 * math.cos(a) * math.cos(b), 56 * math.cos(a) * math.sin(b), 66 + 52 * math.sin(a)) for a in np.arange(40) * PI / 20]), 2.6, 8) for b in np.arange(4) * PI / 4]
    tornio(p, MARMO, [(1, 128), (134, 128), (138, 136), (146, 142), (146, 150), (1, 150)], seg=72); tornio(p, ORO, [(1, 149), (138, 149), (120, 176), (84, 202), (40, 220), (14, 230), (10, 246), (16, 254), (10, 262), (1, 264)], seg=60, smusso=3, onda=lambda t: 1 + .02 * math.cos(20 * t)); ball(p, ORO, (0, 0, 278), 17, seg=28, ring=18); ring_tube(p, ORO, np.array([(0, 34 * math.cos(a), 300 + 34 * math.sin(a)) for a in np.arange(48) * PI / 24]), 3.4, 10); return p


def Balaustra():
    """Un tratto di parapetto: 5 gradi a raggio 740 (64.6 cm). Origine nel centro della sala, z 0 il pavimento."""
    p = Pezzo(); l = 32.4; cornice(p, MARMO, [(-26, 0), (26, 0), (26, 12), (20, 17), (-20, 17), (-26, 12)], -l, l, 4); cornice(p, MARMO, [(-20, 82), (20, 82), (28, 90), (28, 100), (20, 105), (-20, 105), (-28, 100), (-28, 90)], -l, l, 4); [cornice(p, ORO, [(x - 2, 88), (x + 2, 88), (x + 2, 93), (x - 2, 93)], -l, l, 4) for x in (-28, 28)]
    for y in (-l / 2, l / 2): tornio(p, MARMO, [(1, 15), (13, 15), (13, 22), (7, 27), (9, 34), (15, 46), (13, 58), (6, 68), (9, 74), (13, 78), (13, 84), (1, 84)], (0, y, 0), 22, smusso=2); tornio(p, ORO, [(5, 66), (9, 67), (9, 71), (5, 72)], (0, y, 0), 18)
    rilievo(p, PIETRA, -l, l, 14, 86, lambda Y, Z: Y * 0, 30, base=-6); rilievo(p, PIETRA, -l, l, 14, 86, lambda Y, Z: Y * 0, 30, base=6); return piega(p, 740.0)


def Fascia():
    """L'orlo sotto il ballatoio: 30 gradi, dal bordo (767) in giu' di due blocchi, con le mensole. z 0 = il pavimento."""
    p = Pezzo(); r = 767.0; w = r * ARCO / 2; cornice(p, MARMO, [(-60, -50), (4, -50), (4, -26), (12, -20), (16, -12), (16, -2), (8, 2), (-60, 2)], -w, w, 22); cornice(p, ORO, [(0, -30), (8, -29), (10, -25), (8, -21), (0, -20)], -w, w, 22); ovoli(p, MARMO, -38, -w, w, 13, 5, 5)
    for i in range(6):
        y = -w + (i + .5) * w / 3; q = spline([(-108, 0, -136), (-96, 0, -108), (-62, 0, -92), (-30, 0, -70), (-10, 0, -52)], 20); loft(p, MARMO, [a + V(0, y, 0) for a in q], [(15, 13)] * 20, (1, 0, 1), 16, 5.0); voluta(p, ORO, (-22, y, -66), 15, V(1, 0, 0), V(0, 0, 1), 15); foglia(p, MARMO, (-96, y, -128), 52, 12, Ry(38), .4, 14)
    rilievo(p, MARMO, -w, w, -104, -48, lambda Y, Z: 1.5 * np.sin(Y * .2) * 0 + 2 * np.exp(-((Z + 76) / 8) ** 2), 7, base=-44, spess=50); return piega(p, r)


def Gradini():
    """Due gradini larghi 600. Origine a terra sotto il primo (x 0 = il bordo davanti), salgono verso -X."""
    p = Pezzo()
    for i in range(2):
        x, z = -50 * i, 50 * (i + 1); cornice(p, MARMO, [(x - 52, z - 6), (x + 1, z - 6), (x + 6, z - 4), (x + 8, z - 1), (x + 6, z + 2), (x + 1, z + 3), (x - 52, z + 3)], -300, 300, 5, 1.2); cornice(p, ORO, [(x + .5, z - 13), (x + 3.5, z - 12), (x + 3.5, z - 9), (x + .5, z - 8)], -300, 300, 3)
        rilievo(p, MARMO if i == 0 else PIETRA, -300, 300, z - 50, z - 7, lambda Y, Z: 3.2 * (np.maximum(np.abs((Y + 300) % 100 - 50) - 42, np.abs(Z - (z - 29)) - 12) > 0) + 2.6 * np.exp(-(((Y + 300) % 100 - 50) ** 2 + (Z - (z - 29)) ** 2) / 40), 5, base=x + 1.5)
    return p


def Spalla():
    """Il fianco della scala: una lastra inclinata larga 62 che copre i gradoni, col corrimano, le formelle e il pilastrino col globo."""
    p = Pezzo(); L = 800.0; O = 178.0; n = 60; X = np.linspace(0, L, n)
    def barra(mat, y0, y1, a, b): vs = np.array([V(-x, y, min(x + z, 797 - (b - z if z != b else 0))) for x in X for y, z in ((y0, a), (y1, a), (y1, b), (y0, b))]); p.add(vs, [(i * 4 + j, i * 4 + (j + 1) % 4, (i + 1) * 4 + (j + 1) % 4, (i + 1) * 4 + j) for i in range(n - 1) for j in range(4)] + [(0, 1, 2, 3)[::-1], tuple((n - 1) * 4 + k for k in range(4))], mat)
    barra(MARMO, -36, 36, O - 8, O + 14); barra(ORO, -39, 39, O - 14, O - 8); barra(MARMO, -31, 31, 20, O - 12); barra(MARMO, -35, 35, 8, 24); barra(MARMO, -30, 30, -210, 10); barra(ORO, -33, 33, -216, -208)
    for s in SY:
        for k in range(9):   # le formelle fra le lesene
            x = 36 + 68 * k; c = V(-x, s * 33, x + 88)
            for d in (-24, 24): cuscino(p, MARMO, c + V(-d, 0, d), (7, 6, 112), exp=8, n=4)
            ring_tube(p, ORO, np.array([c + V(-15 * math.cos(a), 0, 24 * math.sin(a) + 15 * math.cos(a)) for a in np.arange(28) * PI / 14]), 2.2, 6); ball(p, MARMO, c, (9, 5, 14), seg=14, ring=10)
    cuscino(p, MARMO, (-28, 0, 112), (76, 84, 230), exp=16, n=10); [cuscino(p, M, (-28, 0, z), (a, a + 6, h), exp=16, n=8) for M, z, a, h in ((MARMO, 12, 90, 26), (ORO, 28, 84, 6), (MARMO, 226, 92, 14), (ORO, 235, 84, 5), (MARMO, 243, 90, 12))]
    [mandorla(p, V(11, 0, 150), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 20)]; tornio(p, MARMO, [(1, 248), (34, 248), (30, 256), (16, 262), (14, 272), (22, 278), (1, 280)], (-28, 0, 0), 32, smusso=2); ball(p, MARMO, (-28, 0, 306), 32, seg=36, ring=24); [ring_tube(p, ORO, np.array([V(-28, 0, 306) + Rz(b) @ V(33 * math.cos(a), 0, 33 * math.sin(a)) for a in np.arange(40) * PI / 20]), 2, 6) for b in (0, 60, 120)]; return p


def cella(porta):
    p = Pezzo(); r = 7 * B; g = PI / 2 if porta else PI / 4; w = r * g / 2; H = 690; f = lambda Y, Z: conci(1, 0, -999, 2.4)(Y, Z)
    fin = [0] if not porta else [-r * PI / 8, r * PI / 8]; m = 44
    apre = lambda Y, Z: np.any([arco_dentro(Y - y, Z, m + 7, 148, 246) for y in fin], axis=0) | (arco_dentro(Y, Z, 104, -2, 212) if porta else False)
    rilievo(p, MARMO, -w, w, 0, H, f, 4.4, buco=apre, base=30, spess=34); cornice(p, PIETRA, [(0, 0), (44, 0), (44, 20), (36, 26), (0, 28)], -w, -112 if porta else w, 10)
    if porta: cornice(p, PIETRA, [(0, 0), (44, 0), (44, 20), (36, 26), (0, 28)], 112, w, 6); archivolto(p, ORO, 40, 111, 0, 212, 5); archivolto(p, MARMO, 34, 104, 0, 212, 8); cuscino(p, MARMO, (42, 0, 330), (22, 32, 40), exp=8, n=5); mandorla(p, V(54, 0, 330), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 12)
    for y in fin: q = Pezzo(); vetrata(q, 28, m, 150, 246); archivolto(q, MARMO, 32, m + 5, 150, 246, 4.5); archivolto(q, ORO, 36, m + 10, 150, 246, 2.2); cornice(q, MARMO, [(10, 130), (42, 132), (46, 140), (42, 149), (10, 150)], -m - 14, m + 14, 6); p.join(q, t=V(0, y, 0))
    for z, k in ((376, 1.0), (646, 1.25)): cornice(p, MARMO, [(0, z), (38 * k, z), (42 * k, z + 12), (42 * k, z + 26), (34 * k, z + 32), (0, z + 34)], -w, w, 16); cornice(p, ORO, [(0, z - 8), (36 * k, z - 7), (38 * k, z - 3), (36 * k, z + 1), (0, z + 1)], -w, w, 16)
    return piega(p, r)


def dentro_cella(porta):
    """La cella vista da dentro (raggio 250, soffitto a 350): zoccolo scuro, bugnato, finestra a vetri, fregio di foglie."""
    p = Pezzo(); r = 250.0; w = r * (PI / 4 if porta else PI / 8); m, z0, imp = (104, -2, 204) if porta else (33, 150, 244); f = conci(m, z0, imp, 1.5)
    rilievo(p, MARMO, -w, w, 0, 316, f, 2.6 if not porta else 3.4, buco=lambda Y, Z: arco_dentro(Y, Z, m + 5, z0 - 2, imp), base=0, spess=26); archivolto(p, ORO, 3, m + 3, z0, imp, 3.4); archivolto(p, MARMO, 2, m + 12, z0, imp, 4.2)
    if not porta:
        vetrata(p, -8, m, z0, imp); cornice(p, MARMO, [(-20, 130), (10, 132), (13, 139), (8, 148), (-20, 150)], -m - 14, m + 14, 10); ball(p, ORO, (7, 0, imp + m + 11), (6, 9, 11), seg=22, ring=16); [foglia(p, ORO, (3, s * 6, imp + m + 8), 20, 6, R=np.array([[1.0, 0, 0], [0, .35, s * .93], [0, -s * .93, .35]]), piega_=.3) for s in SY]
        q = np.array([(3.2, 21 * math.cos(t), 106 + 11 * math.sin(t)) for t in np.arange(60) * PI / 30]); ring_tube(p, ORO, q, 1.6, 8); ball(p, ORO, (2.5, 0, 106), (2.6, 9, 6), seg=20, ring=12); ball(p, LUCE, (4.6, 0, 106), (1.3, 3, 3), seg=12, ring=8)
        for s in SY: tube(p, ORO, [(3, s * 22, 106), (5, s * 40, 112), (4, s * 58, 104), (3, s * 74, 110)], 1.5, .6, seg=8, n=30); [foglia(p, MARMO, (2.5, s * (34 + 14 * k), 105 + 4 * (k % 2)), 11, 4, R=np.array([[1.0, 0, 0], [0, .5, s * .86], [0, -s * .86, .5]]), piega_=.25, n=10) for k in range(3)]
    for a, b in (((-w, -m - 10), (m + 10, w)) if porta else ((-w, w),)):
        rilievo(p, PIETRA, a, b, 0, 74, lambda Y, Z: 2.6 * (np.minimum(np.minimum(Y - a, b - Y), np.minimum(Z, 74 - Z)) < 9) + 1.4 * np.exp(-((Z - 37) / 9) ** 2), 3.2, base=2); cornice(p, ORO, [(-10, 74), (7, 75), (9, 78), (7, 82), (-10, 83)], a, b, 12)
    rilievo(p, MARMO, -w, w, 284, 316, lambda Y, Z: 4.2 * np.abs(np.sin((Y + w) / 14 * PI)) ** .5 * np.exp(-((Z - 298) / 12) ** 4) * (1 - .35 * np.abs(np.sin((Z - np.abs(((Y + w) % 14) - 7) * 1.6) * .35))), 1.7, base=1.5, spess=5); cornice(p, ORO, [(-10, 279), (5, 280), (6, 283), (5, 285), (-10, 286)], -w, w, 14)
    cornice(p, MARMO, [(-20, 316), (6, 316), (8, 324), (17, 329), (20, 338), (20, 346), (-20, 347)], -w, w, 16); ovoli(p, ORO, 325, -w, w, 8.2, 2.6, 12)
    for v in p.v: v[:, 0] *= -1   # guarda in dentro
    p.f = [q[::-1] for q in p.f]; return piega(p, r)


def dentro_cella_volta():
    """Il soffitto della cella: sedici spicchi scavati attorno a un occhio di luce. Largo 2 x 262."""
    p = Pezzo(); CHIARO = Mat((.66, .65, .625), .42, 0.0, edge=(.76, .75, .72), var=.08); a, r = np.meshgrid(np.linspace(0, 2 * PI, 385), np.linspace(24, 262, 92), indexing='ij'); q = ((a / (2 * PI) * 16) % 1.0) * 2 - 1; t = (r - 24) / 238; d = np.maximum(np.abs(q) * (.92 + .08 * t), np.abs(t * 2 - 1) * 1.0)
    H = 13 * (1 - 0 * t) - 11 * (1 - sm(.70, .79, d)) - 4 * (1 - sm(.44, .50, d)) + 3.4 * np.exp(-(((np.abs(q) - .30) / .10) ** 2)) * (d < .44) * np.abs(np.sin(t * 40)) ** .5 - 7 * t ** 2 * 0; H = H - 3 * np.exp(-((np.abs(q) - 1) / .05) ** 2)
    P = np.stack([r * np.cos(a), r * np.sin(a), 349 - H], -1); pelle(p, CHIARO, P, V(0, 0, -1), np.clip(.98 + .010 * H, .93, 1.12), spess=34)
    for k in range(16):
        b = 2 * PI * k / 16; e = V(math.cos(b), math.sin(b), 0); u = V(-e[1], e[0], 0); loft(p, ORO, [e * 34 + V(0, 0, 335.5), e * 140 + V(0, 0, 334.5), e * 236 + V(0, 0, 336)], [(2.2, 1.6), (3.0, 1.8), (3.6, 1.8)], tuple(u), 10); ball(p, ORO, e * 238 + V(0, 0, 335), (7, 7, 4), seg=16, ring=10)
        b += PI / 16; e = V(math.cos(b), math.sin(b), 0); ball(p, ORO, e * 150 + V(0, 0, 346), (5.5, 5.5, 4), seg=16, ring=10); [ball(p, ORO, e * (150 + 13 * math.cos(g)) + V(-e[1], e[0], 0) * 13 * math.sin(g) + V(0, 0, 347.5), (3.6, 5.2, 2.6), seg=12, ring=8) for g in np.arange(6) * PI / 3]
    for rr, z, th, M in ((30, 334, 6, ORO), (20, 332, 4, MARMO), (250, 336, 5, ORO)): ring_tube(p, M, np.array([(rr * math.cos(b), rr * math.sin(b), z) for b in np.arange(96) * PI / 48]), th, 10)
    ball(p, ORO, (0, 0, 342), (26, 26, 12), seg=40, ring=16); ball(p, MARMO, (0, 0, 333), (15, 15, 10), seg=30, ring=18); ball(p, LUCE, (0, 0, 326), (7, 7, 5), seg=20, ring=12); return p


CATALOGO = {"Colonna": Colonna, "Baia": Baia, "BaiaPorta": BaiaPorta, "Dentro": Dentro, "DentroPorta": DentroPorta, "Cupola": Cupola, "CupolaDentro": CupolaDentro, "Lanterna": Lanterna, "Balaustra": Balaustra, "Fascia": Fascia, "Gradini": Gradini, "Spalla": Spalla, "Cella": lambda: cella(False), "CellaPorta": lambda: cella(True), "DentroCella": lambda: dentro_cella(False), "DentroCellaPorta": lambda: dentro_cella(True), "DentroCellaVolta": dentro_cella_volta}


def montato(c, out):
    F, E = 16 * B, np.eye(3); L = []; M = lambda n, R=E, t=(0, 0, 0), s=1: L.append((c[n], R, V(*t), s)) if n in c else None
    for sx in SY:
        for sy in SY: M("Colonna", E, (sx * 15 * B, sy * 15 * B, 0))
    for k in range(12):
        R = Rz(15 + 30 * k); po = k in (1, 10); M("BaiaPorta" if po else "Baia", R, (0, 0, F)); M("DentroPorta" if po else "Dentro", R, (0, 0, F)); M("Cupola", R, (0, 0, F + ALTO + B)); M("CupolaDentro", R, (0, 0, F + ALTO + B)); M("Fascia", R, (0, 0, F))
    M("Lanterna", E, (0, 0, F + ALTO + B + 13.28 * B * .56)); [M("Gradini", E, ((19 - 2 * i) * B, 0, 2 * i * B)) for i in range(8)]; [M("Spalla", E, (19 * B, s * 6.5 * B, 0)) for s in SY]
    for k in range(72):
        a = 5 * k + 2.5; x, y = abs(math.cos(math.radians(a))) * 14.8, abs(math.sin(math.radians(a))) * 14.8
        if abs(x - y) > 4: M("Balaustra", Rz(a), (0, 0, F))
    M("CellaPorta", E, (-9 * B, 0, 0)); [M("Cella", Rz(67.5 + 45 * k), (-9 * B, 0, 0)) for k in range(6)]
    if set(c) == {"DentroCella", "DentroCellaPorta", "DentroCellaVolta"}:
        L = [(c["DentroCellaPorta"], E, V(0, 0, 0), 1), (c["DentroCellaVolta"], E, V(0, 0, 0), 1)] + [(c["DentroCella"], Rz(67.5 + 45 * k), V(0, 0, 0), 1) for k in range(6)]; foto_di(L, os.path.join(out, "cella.png"), (0, 0, 190), 232, yaw=0, pitch=2); return
    foto_di(L, os.path.join(out, "tempio.png"), (0, 0, 640), 4300, yaw=24, pitch=8)


if __name__ == "__main__": esegui(CATALOGO, "VT", montato)

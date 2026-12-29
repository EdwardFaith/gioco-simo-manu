# SEGUACI: IL CONVOGLIO. In volo un treno corazzato di 750 metri: in testa la torre con l'Occhio, dietro sette tronconi con la citta' sopra.
# A terra la torre si alza in piedi, i tronconi le si chiudono attorno, le fiancate interne si aprono: officine, caserme, case.
# Il troncone e' fatto di MODULI lunghi 20 blocchi, che si ripetono (nel gioco: copie dello stesso modello).
BRONZO = Mat((.125, .078, .040), .42, .8, edge=(.36, .25, .14), var=.35); BRUC = Mat((.030, .026, .025), .72, .5, edge=(.13, .10, .085), var=.5); LAMPO = Mat((1.0, .50, .20), .4, 0, glow=.75, var=.1); BUIO = Mat((.012, .011, .011), .8, .1, edge=None, var=.3); GIALLO = Mat((.20, .125, .035), .6, .3, edge=(.30, .22, .12), var=.5)
ZH, LT = 60, 160      # altezza e lunghezza del troncone
FIAN = [(24, 0), (34, 7), (42, 16), (42, 29), (37, 33), (37, 50), (34, 59)]      # il fianco, dal basso (x, z)
LASTRE = (GHISA, FER2, LAMAR, FER2, RUGG, BRUC)


def lato_(j): a, b = V(*FIAN[j]) * 50, V(*FIAN[j + 1]) * 50; t = unit(b - a); return a, b, np.linalg.norm(b - a), V(t[0], 0, t[1]), V(t[1], 0, -t[0])
def bulla(p, c, M, r=7): cyl(p, FERRO, c - M[:, 2] * 3, c + M[:, 2] * r * .8, r, seg=6)


def fianco(tipo):
    """Un modulo del fianco: 20 blocchi di lunghezza (y), guarda +x."""
    def f(p):
        q = random.Random(31 + tipo)
        for j in range(6):
            a, b, L, T, N = lato_(j); M = np.stack([V(0, 1, 0), T, N], 1); O = V(a[0], 0, a[1]); sotto = j < 2
            if j == 2 and tipo == 1 or j == 4 and tipo == 2: continue
            box(p, BUIO, O + T * L / 2 - N * 30, (1000, L, 60), R=M, bev=0); z = 0
            while z < L - 40:
                h = min(q.uniform(130, 250), L - z); h = L - z if L - z - h < 90 else h; y = -500
                while y < 499:
                    w = min(q.uniform(110, 380), 500 - y); w = 500 - y if 500 - y - w < 80 else w; d = q.uniform(6, 30) + (18 if j == 2 else 0); C_ = O + T * (z + h / 2) + V(0, y + w / 2, 0); u = q.random(); m = LASTRE[q.randrange(6)]; cop = C_ + N * d
                    cuscino(p, m, C_, (w * .975, h * .97, d * 2), R=M, exp=10, n=4)
                    if w > 150 and h > 110: [bulla(p, cop + M @ V(sx * (w * .5 - 16), sy * (h * .5 - 16), 0), M, 6) for sx in SY for sy in SY]
                    if u < .12 and w > 160: [cuscino(p, BUIO, cop + M @ V((k + .5) * w * .8 / 7 - w * .4, 0, 0), (w * .06, h * .66, 9), R=M, exp=6, n=3) for k in range(7)]
                    elif u < .20 and w > 140 and h > 120: tornio(p, FERRO, [(.1, 0), (44, 0), (52, 8), (44, 18), (.1, 14)], cop, 16, R=M); [box(p, FERRO, cop + M @ V(0, 0, 16), (84, 9, 8), R=M @ Rz(45 * k), bev=1) for k in (0, 2)]
                    elif u < .28 and h > 120: x0 = q.uniform(-.3, .3) * w; [cyl(p, BRONZO if k else RUGG, cop + M @ V(x0 + k * 20, -h * .48, 10), cop + M @ V(x0 + k * 20, h * .48, 10), 7, seg=7) for k in (0, 1)]
                    elif u < .34 and w > 200: cuscino(p, BRUC, cop + N * 10, (w * .5, h * .42, 26), R=M, exp=7, n=4); [cyl(p, FERRO, cop + M @ V((k - 1) * w * .12, 0, 20), cop + M @ V((k - 1) * w * .12, -h * .48, 6), 5, seg=6) for k in range(3)]
                    y += w
                z += h
        # le finestre: piccole come una persona, a file. Sono loro che dicono quanto e' grande
        for j, quote, acc in ((2, (175, 495), .62), (4, (190, 590), .74)):
            a, b, L, T, N = lato_(j); M = np.stack([V(0, 1, 0), T, N], 1)
            if tipo == 1 and j == 2 or tipo == 2 and j == 4: continue
            for zq in quote:
                if zq > L - 60: continue
                c = V(a[0], 0, a[1]) + T * zq + N * 40; cuscino(p, BRUC, c - N * 14, (960, 118, 50), R=M, exp=12, n=4); box(p, BUIO, c + N * 9, (930, 84, 8), R=M, bev=1); cuscino(p, FERRO, c + T * 62 + N * 12, (980, 14, 42), R=M, exp=8, n=3)
                for k in range(13): x = (k - 6) * 72; q.random() < acc and box(p, ROSSO if q.random() < .8 else LAMPO, c + M @ V(x, 0, 13), (40, 62, 8), R=M, bev=1); box(p, FERRO, c + M @ V(x + 36, 0, 14), (9, 92, 14), R=M, bev=1)
        # il camminamento sulla cintura, con la ringhiera e la scala
        z = 29.6; box(p, FER2, V(40.6, 0, z) * 50, (230, 1000, 16), bev=1); [cyl(p, FERRO, V(42.6, -9.4 + k * 2.09, z) * 50, V(42.6, -9.4 + k * 2.09, z + 2.2) * 50, 4, seg=5) for k in range(10)]; [cyl(p, FERRO, V(42.6, -10, z + h) * 50, V(42.6, 10, z + h) * 50, 3.6, seg=5) for h in (1.15, 2.2)]; [loft(p, FERRO, [V(41.8, y, z - .2) * 50, V(41.9, y, z - 4) * 50], [(6, 60), (5, 8)], (0, 1, 0), 6, exp=6) for y in (-7.5, -2.5, 2.5, 7.5)]
        # i tubi grossi che corrono lungo tutto lo scafo
        for x, zz, r, m in ((38.6, 31.3, 34, RUGG), (38.4, 32.6, 20, BRONZO), (43.2, 14.2, 26, BRUC)): cyl(p, m, V(x, -10, zz) * 50, V(x, 10, zz) * 50, r, seg=14); [tornio(p, FERRO, [(r, -14), (r + 13, -14), (r + 13, 14), (r, 14)], V(x, y, zz) * 50, 16, R=AYY) for y in (-8, 0, 8)]
        # le costole, col profilo del fianco e i bulloni
        for y in (-500,):
            for j in range(6):
                a, b, L, T, N = lato_(j); M = np.stack([V(0, 1, 0), T, N], 1); c = V(a[0], y, a[1]) + T * L / 2 + N * 34; cuscino(p, FERRO if j % 2 else BRUC, c, (120, L + 44, 110), R=M, exp=8, n=5); [bulla(p, c + M @ V(e * 38, (k + .5) / 3 * L - L / 2, 54), M, 11) for e in SY for k in range(3)]
            j = 2; a, b, L, T, N = lato_(j); M = np.stack([V(0, 1, 0), T, N], 1); c = V(a[0], y, a[1]) + T * L * .8 + N * 92; tornio(p, BRONZO, [(.1, 0), (34, 0), (40, 10), (28, 26), (.1, 26)], c, 16, R=M); ball(p, LAMPO, c + N * 28, 20, seg=10, ring=6)
        if tipo == 1:      # la turbina, larga quanto la cintura
            a, b, L, T, N = lato_(2); c = V(42, 0, 22.4) * 50; box(p, BUIO, c - V(200, 0, 0), (60, 1000, L), bev=0); [box(p, FER2, c + V(-40, e * 420, 0), (180, 180, L), bev=6) for e in SY]; tornio(p, FER2, [(300, -160), (430, -160), (450, 0), (430, 60), (330, 70), (300, 30)], c, 56, R=AX, smusso=6); tornio(p, LAVA, [(.1, -150), (300, -150), (300, -140), (.1, -130)], c, 32, R=AX); tornio(p, GHISA, [(.1, -60), (90, -60), (90, 40), (60, 80), (.1, 90)], c, 28, R=AX, smusso=5)
            for i in range(11): R = Rx(i * 360 / 11); loft(p, BRUC, [c + R @ V(-20, 0, 70), c + R @ V(-20, 34, 190), c + R @ V(-20, 40, 308)], [(44, 7), (56, 7), (60, 7)], tuple(R @ V(.75, .66, 0)), 8, exp=4)
            bulloni(p, c + V(66, 0, 0), 385, 22, AX, 12, 14); [box(p, FERRO, c + V(80, 0, 0), (26, 30, 700), R=Rx(k * 60), bev=3) for k in range(3)]
        if tipo == 2:      # la caldaia sdraiata nel fianco
            c = V(33.5, 0, 41.5) * 50; tornio(p, LAMAR, [(.1, -470), (150, -470), (300, -430), (355, -350), (355, 350), (300, 430), (150, 470), (.1, 470)], c, 48, R=AYY, smusso=10); [tornio(p, FERRO, [(352, y - 22), (378, y - 22), (378, y + 22), (352, y + 22)], c, 48, R=AYY) for y in (-330, -110, 110, 330)]; [bulloni(p, c + V(0, y, 0), 366, 40, AYY, 6, 9) for y in (-300, -140, 140, 300)]
            [cyl(p, FER2, c + V(-60, y, 330), c + V(-60, y, 470), 60, seg=18) for y in (-220, 0, 220)]; tube(p, BRONZO, [c + V(330, -220, -120), c + V(470, -220, -160), c + V(470, 0, -330), c + V(470, 220, -330), c + V(380, 220, -420)], 26, seg=12); [box(p, ROSSO, c + V(356, y, 60), (10, 60, 26), bev=2) for y in (-220, 0, 220)]; tornio(p, BRONZO, [(.1, 0), (70, 0), (70, 24), (54, 34), (.1, 34)], c + V(350, 0, 60), 24, R=AX); box(p, BUIO, V(26, 0, 41) * 50, (100, 1000, 850), bev=0)
        if tipo == 3:      # il portello di carico e la gru a bandiera
            c = V(37.6, 0, 40.5) * 50; cuscino(p, BRUC, c, (120, 520, 620), exp=10, n=5); cuscino(p, LAMAR, c + V(60, 0, 0), (40, 420, 520), exp=12, n=5); [box(p, GIALLO if k % 2 else NERO, c + V(82, 0, -200 + k * 57), (8, 420, 30), R=Rx(24), bev=1) for k in range(8)]; cyl(p, FER2, V(37.5, 6.6, 34) * 50, V(37.5, 6.6, 54) * 50, 34, seg=12); loft(p, GIALLO, [V(37.5, 6.6, 51) * 50, V(50, 2, 53) * 50, V(60, -2, 53) * 50], [(40, 26), (32, 22), (16, 12)], (0, 0, 1), 8, exp=6); cyl(p, FERRO, V(37.5, 6.6, 54) * 50, V(56, 0, 53.4) * 50, 6, seg=6); cyl(p, NERO, V(57, -1, 53) * 50, V(57, -1, 40) * 50, 4, seg=5); cuscino(p, LAMAR, V(57, -1, 38.5) * 50, (170, 120, 90), exp=6, n=4)
        if tipo == 0: [(box(p, FERRO, V(37.4, 8.3, 34 + k * .8) * 50, (18, 60, 7), bev=1)) for k in range(20)]; [cyl(p, FERRO, V(37.5, 8.3 + e * .62, 33.5) * 50, V(37.5, 8.3 + e * .62, 50) * 50, 5, seg=6) for e in SY]
        # il bordo del ponte: parapetto e lampioni
        cuscino(p, FER2, V(34, 0, 59.6) * 50, (170, 1000, 110), exp=10, n=4); [cyl(p, FERRO, V(33.6, -9 + k * 2, 60.5) * 50, V(33.6, -9 + k * 2, 62.8) * 50, 4, seg=5) for k in range(10)]; [cyl(p, FERRO, V(33.6, -10, z) * 50, V(33.6, 10, z) * 50, 3.6, seg=5) for z in (61.7, 62.8)]
    return lambda: P3(f)


def ponte(p):
    """Il corso: 20 blocchi di strada di ferro fra due file di case, coi binari in mezzo."""
    q = random.Random(12); box(p, BUIO, V(0, 0, 59) * 50, (3300, 1000, 80), bev=0)
    for i in range(14):
        for j in range(5): x = -32 + (i + .5) * 64 / 14; cuscino(p, (BRUC, FER2, LAMAR, GHISA)[q.randrange(4)], V(x, -8 + 4 * j, 59.95) * 50, (222, 194, q.uniform(10, 26)), exp=12, n=3)
    [box(p, RUGG, V(e * 1.7, 0, 60.4) * 50, (12, 1000, 22), bev=1) for e in SY]; [box(p, BRUC, V(0, -9 + 2 * k, 60.25) * 50, (260, 30, 12), bev=1) for k in range(10)]
    for e in SY: [(cyl(p, FERRO, V(e * 8.5, y, 60) * 50, V(e * 8.5, y, 66) * 50, 7, seg=7), cyl(p, FERRO, V(e * 8.5, y, 66) * 50, V(e * 7.2, y, 66.6) * 50, 5, seg=6), cuscino(p, FERRO, V(e * 7.1, y, 66.4) * 50, (50, 36, 26), exp=4, n=4), ball(p, LAMPO, V(e * 7.1, y, 66.0) * 50, (16, 13, 13), seg=8, ring=5)) for y in (-5,)]; [cuscino(p, BUIO, V(e * 7, y, 60.35) * 50, (60, 200, 8), exp=9, n=3) for y in (-7, 1, 6)]


def ventre(tipo):
    """La pancia: travi, tubi, e un forno che spinge ogni due moduli."""
    def f(p):
        q = random.Random(5 + tipo); box(p, BUIO, (0, 0, 90), (2400, 1000, 60), bev=0); [cuscino(p, FER2, V(x, 0, .8) * 50, (110, 1000, 130), exp=9, n=4) for x in (-15, 15)]; [cuscino(p, LASTRE[q.randrange(6)], V(-20 + i * 8, -6.7 + j * 6.7, 1.4) * 50, (380, 320, 50), exp=10, n=3) for i in range(6) for j in range(3)]; [cyl(p, m, V(x, -10, .6) * 50, V(x, 10, .6) * 50, r, seg=10) for x, r, m in ((-19, 30, RUGG), (-21, 18, BRONZO), (20, 34, RUGG))]
        if tipo: tornio(p, GHISA, [(330, 60), (440, 60), (470, 0), (450, -150), (380, -210), (330, -190), (300, -40)], (0, 0, 0), 48, smusso=8); tornio(p, LAVA, [(.1, -30), (320, -30), (320, -20), (.1, 0)], (0, 0, 0), 40); [cuscino(p, FERRO, Rz(a) @ V(455, 0, -70), (70, 90, 240), R=Rz(a), exp=6, n=4) for a in range(0, 360, 30)]
        else: [cuscino(p, BRUC, V(-9 + 6 * i, 0, 0) * 50, (240, 760, 90), exp=8, n=4) for i in range(4)]; [box(p, ROSSO, V(-9 + 6 * i, y, -.95) * 50, (60, 20, 6), bev=1) for i in range(4) for y in (-5, 0, 5)]
    return lambda: P3(f)


def testata(p):
    """La testa del troncone: la parete col portone di passaggio, i respingenti, i fari."""
    P = [V(x, 0, z) for x, z in FIAN] + [V(-x, 0, z) for x, z in FIAN[::-1]]; q = random.Random(3)
    for k, (s, y, m) in enumerate(((1.0, 0, BRUC), (.90, 2.0, GHISA))): vs = [V(v[0] * s, y0, 30 + (v[2] - 30) * s) * 50 for y0 in (y - 1.4, y) for v in P]; n = len(P); p.add(vs, [tuple(range(n))[::-1], tuple(range(n, 2 * n))] + [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], m)
    for i in range(9):
        for j in range(6):
            x, z = -28 + i * 7, 8 + j * 8.6
            if abs(x) < 11 and z < 34 or abs(x) > 31 and z < 16: continue
            cuscino(p, LASTRE[q.randrange(6)], V(x, 2.2, z) * 50, (330, q.uniform(30, 90), 405), exp=10, n=4); q.random() < .35 and [box(p, ROSSO, V(x + k * 1.3, 3.2, z) * 50, (36, 14, 60), bev=1) for k in (-1, 0, 1)]
    cuscino(p, FER2, V(0, 2.6, 18.5) * 50, (1150, 150, 1450), exp=9, n=8); box(p, BUIO, V(0, 4.1, 17.5) * 50, (860, 12, 1150), bev=0); [box(p, LAMAR, V(e * 4.2, 4.3, 17.5) * 50, (400, 24, 1130), bev=3) for e in SY]; [box(p, GIALLO if k % 2 else NERO, V(e * 4.2, 4.7, 8.5 + k * 1.2) * 50, (400, 8, 34), R=Ry(18 * e), bev=1) for e in SY for k in range(4)]; box(p, LAMPO, V(0, 4.3, 17.5) * 50, (10, 30, 1120), bev=1)
    for e in SY: [(tornio(p, BRONZO, [(.1, 0), (95, 0), (95, 260), (120, 270), (120, 330), (.1, 330)], V(e * 22, 2, z) * 50, 28, R=Rx(-90), smusso=5), tornio(p, RUGG, [(150, 0), (190, 0), (190, 90), (150, 90)], V(e * 22, 2, z) * 50, 28, R=Rx(-90))) for z in (16, 44)]; ball(p, LAMPO, V(e * 14, 3.8, 40) * 50, (70, 40, 70), seg=16, ring=9); tornio(p, FERRO, [(66, 0), (92, 0), (92, 70), (66, 70)], V(e * 14, 3, 40) * 50, 22, R=Rx(-90))


def collare(p):
    """Il collare ai due capi del troncone: largo, sporge dallo scafo, con le strisce di pericolo e i ganci."""
    P = [V(x, 0, z) for x, z in FIAN] + [V(-x, 0, z) for x, z in FIAN[::-1]]; n = len(P); q = random.Random(6)
    for i in range(n):
        a, b = P[i] * 50, P[(i + 1) % n] * 50; d = unit(b - a); nn = V(d[2], 0, -d[0]); L = np.linalg.norm(b - a); M = np.stack([V(0, 1, 0), d, nn], 1)
        if abs(d[2]) < .2 and a[2] > 2500: continue      # sopra c'e' la strada
        cuscino(p, FER2, (a + b) / 2 + nn * 80, (330, L + 130, 260), R=M, exp=8, n=6); cuscino(p, BRUC, (a + b) / 2 + nn * 190, (150, L + 60, 90), R=M, exp=7, n=4); m = max(1, int(L / 150)); [box(p, GIALLO if k % 2 else NERO, a + d * (k + .5) * L / m + nn * 208 + V(0, e * 105, 0), (70, L / m, 14), R=M, bev=1) for k in range(m) for e in SY]
        if L > 300: tornio(p, BRONZO, [(.1, 0), (70, 0), (84, 20), (60, 70), (.1, 70)], (a + b) / 2 + nn * 225, 20, R=np.stack([V(0, 1, 0), d, nn], 1)); ball(p, LAMPO, (a + b) / 2 + nn * 300, 34, seg=12, ring=7)


def soffietto(p):
    """Una costola del soffietto fra due tronconi."""
    P = [V(x * .74, 0, 28 + (z - 30) * .74) for x, z in FIAN]; Q = P + [V(-v[0], 0, v[2]) for v in P[::-1]]; n = len(Q)
    for i in range(n): a, b = Q[i] * 50, Q[(i + 1) % n] * 50; d = unit(b - a); up = V(-d[2], 0, d[0]); cuscino(p, GOMMA_ if i % 2 else BRUC, (a + b) / 2, (np.linalg.norm(b - a) + 90, 150, 110), R=np.stack([d, V(0, 1, 0), up], 1), exp=5, n=5)
GOMMA_ = Mat((.020, .019, .019), .7, 0, edge=(.07, .065, .06), var=.4)


def porta(p):
    """La fiancata interna che si apre: 116 x 46 blocchi, incernierata in alto. In quel punto sta l'origine; pende verso il basso, il fuori e' -x."""
    q = random.Random(8); LY, H = 116, 46; box(p, BUIO, V(1.2, 0, -H / 2) * 50, (60, LY * 50, H * 50), bev=2)
    for i in range(13):
        for j in range(6): m = LASTRE[q.randrange(6)]; d = q.uniform(20, 60); c = V(.5, -LY / 2 + (i + .5) * LY / 13, -(j + .5) * H / 6) * 50; cuscino(p, m, c, (d * 2, LY / 13 * 48.5, H / 6 * 48.5), exp=10, n=4); [cyl(p, FERRO, c + V(-d - 4, sy * 195, sz * 165), c + V(-d + 3, sy * 195, sz * 165), 9, seg=6) for sy in SY for sz in SY]
    for i in range(5): y = (-LY / 2 + 4 + i * (LY - 8) / 4) * 50; cuscino(p, FERRO, V(-70, y, -H * 25), (110, 190, H * 50 + 40), exp=8, n=6); [cyl(p, BRONZO, V(-140, y, -200 - k * 520), V(-120, y, -200 - k * 520), 44, seg=12) for k in range(4)]
    for k in range(34): box(p, GIALLO if k % 2 else NERO, V(-1.4, -LY / 2 + (k + .5) * LY / 34, -H + 1.6) * 50, (60, LY / 34 * 50, 120), bev=1)
    for j in (1, 3): [box(p, ROSSO, V(-1.5, y, -(j + .5) * H / 6) * 50, (22, 44, 70), bev=1) for y in np.arange(-50, 51, 3.4) if q.random() < .6]


def baia(tipo):
    """L'interno della fiancata aperta: 0 l'officina (la fornace e la catena di montaggio), 1 il deposito con la caserma."""
    def f(p):
        LY, X0, X1 = 118, -34, 14; q = random.Random(tipo + 2); box(p, BRUC, V((X0 + X1) / 2, 0, 6.4) * 50, ((X1 - X0) * 50, LY * 50, 60), bev=1); box(p, BUIO, V(X1, 0, 30) * 50, (60, LY * 50, 2400), bev=0); box(p, BUIO, V((X0 + X1) / 2, 0, 54) * 50, ((X1 - X0) * 50, LY * 50, 60), bev=0); [box(p, BUIO, V((X0 + X1) / 2, e * LY / 2, 30) * 50, ((X1 - X0) * 50, 60, 2400), bev=0) for e in SY]
        for i in range(9): y = -LY / 2 + 3 + i * (LY - 6) / 8; cuscino(p, FER2, V(X1 - 1.4, y, 30) * 50, (150, 120, 2350), exp=7, n=5); cuscino(p, FER2, V((X0 + X1) / 2, y, 52) * 50, ((X1 - X0) * 50, 110, 150), exp=7, n=5); [box(p, LAMPO, V(X0 + 8 + k * 14, y, 50.3) * 50, (130, 26, 14), bev=1) for k in range(3)]
        for k in range(30): x, y = q.uniform(X0 + 2, X1 - 3), q.uniform(-LY / 2 + 4, LY / 2 - 4); (x > 4) and cuscino(p, LASTRE[q.randrange(6)], V(x, y, 9.5) * 50, (q.uniform(120, 300), q.uniform(120, 300), q.uniform(120, 340)), exp=8, n=3)
        if tipo == 0:
            box(p, LAVA, V(X1 - 2.6, 0, 26) * 50, (20, 3000, 1500), bev=1); [cuscino(p, FERRO, V(X1 - 3.4, (k - 7) * 4.2, 26) * 50, (70, 46, 1560), exp=5, n=4) for k in range(15)]; [cyl(p, GIALLO, V(X0 + 3, y, 47) * 50, V(X1 - 3, y, 47) * 50, 40, seg=8) for y in (-34, 0, 34)]; [(cyl(p, NERO, V(-16, y, 47) * 50, V(-16, y, 30) * 50, 7, seg=5), cuscino(p, LAMAR, V(-16, y, 28) * 50, (420, 260, 160), exp=6, n=5)) for y in (-34, 0, 34)]
            for e in SY: [loft(p, FERRO, [V(-4, e * (12 + 22 * k), 7) * 50, V(-6, e * (12 + 22 * k), 20) * 50, V(-16, e * (10 + 22 * k), 25) * 50, V(-20, e * (9 + 22 * k), 17) * 50], [70, 50, 36, 14], (0, 1, 0), 10) for k in range(3)]
        else: [box(p, RUGG, V(-10, y, 7.3) * 50, ((X1 - X0) * 50, 30, 24), bev=1) for y in (-44, -20, 20, 44, -8, 8)]
    return lambda: P3(f)


def zampa_t(p):
    """Il piede del troncone: esce da sotto e regge."""
    tornio(p, BRONZO, [(.1, 0), (120, 0), (120, 900), (.1, 900)], seg=28); tornio(p, FER2, [(.1, 860), (190, 860), (190, 1300), (.1, 1300)], seg=28, smusso=6); tornio(p, GHISA, [(.1, -90), (420, -90), (440, -40), (330, 30), (190, 90), (.1, 100)], seg=8, smusso=8); [loft(p, FERRO, [Rz(a) @ V(330, 0, -20), Rz(a) @ V(190, 0, 260), Rz(a) @ V(120, 0, 330)], [(40, 60), (34, 50), (26, 40)], (0, 0, 1), 8, exp=5) for a in (45, 135, 225, 315)]


def rampa_t(p):
    l, la = 30, 46; cuscino(p, FER2, V(-l * 25, 0, -30), (l * 50, la * 50, 70), exp=10, n=4); [cuscino(p, LAMAR if i % 4 else FERRO, V(-(i + .5) * 1.5, 0, .2) * 50, (52, la * 48, 22), exp=8, n=3) for i in range(20)]; [box(p, LAMPO, V(-(i + .5) * 5, e * la * .49, .6) * 50, (40, 20, 20), bev=1) for i in range(6) for e in SY]


def torretta_g(p):
    """Il cannone doppio sul ponte."""
    tornio(p, FERRO, [(.1, 0), (420, 0), (420, 90), (340, 150), (.1, 150)], seg=36, smusso=6); bulloni(p, (0, 0, 100), 385, 20, E3, 10, 10); loft(p, FER2, [V(-300, 0, 290), V(-120, 0, 330), V(210, 0, 300), V(330, 0, 270)], [(130, 250), (180, 300), (150, 260), (80, 170)], (0, 0, 1), 20, exp=6); [cuscino(p, LAMAR, V(-20, e * 290, 300), (420, 60, 250), R=Ry(-4), exp=8, n=4) for e in SY]
    for e in SY: tornio(p, GHISA, [(.1, 0), (70, 0), (70, 330), (50, 350), (46, 980), (64, 990), (64, 1120), (30, 1120), (30, 1000), (.1, 1000)], V(280, e * 110, 290), 24, R=AX @ Rx(0) @ Ry(-6), smusso=4)
    box(p, OCCHIO, (322, 0, 380), (12, 110, 26), bev=2); cuscino(p, BRUC, V(-60, 0, 500), (200, 170, 100), exp=6, n=5)


# ------------------------------------------------------------------ la torre dell'Occhio (in testa in volo, in piedi a terra)
HT = 214      # quota del centro dell'Occhio
def torre(p):
    q = random.Random(21); pr = [(0, 42), (18, 42), (24, 33), (60, 29), (120, 26), (165, 27), (178, 34)]; zz, rr = zip(*pr); rag = lambda z: float(np.interp(z, zz, rr))
    na, nz = 121, 61; aa = np.linspace(0, 2 * PI, na); zzz = np.linspace(0, 178, nz)      # la parete, con uno spessore vero; la porta e' un buco nelle prime file
    for z0, z1, fuori in ((0, 13, True), (13, 178, False)):
        zz_ = np.linspace(z0, z1, 6 if fuori else 56); ap = 9.0 / 42; a_ = np.linspace(ap, 2 * PI - ap, na) if fuori else aa; P = np.array([[(math.cos(a) * (rag(z) * 50 - 40), math.sin(a) * (rag(z) * 50 - 40), z * 50) for z in zz_] for a in a_]); N = np.array([[(math.cos(a), math.sin(a), 0) for z in zz_] for a in a_]); griglia(p, BUIO, P, N, 60)
    tornio(p, BUIO, [(.1, 177 * 50), (33 * 50, 177 * 50), (33 * 50, 178 * 50), (.1, 178 * 50)], seg=48, smusso=0)
    for z0 in np.arange(2, 176, 5.8):
        r = rag(z0 + 2.9); n = 18; off = 10 * (int(z0 / 5.8) % 2); inc = math.degrees(math.atan2(rag(z0 + 5) - rag(z0), 5))
        for i in range(n):
            a = i * 360 / n + off
            if z0 < 13 and abs((a + 180) % 360 - 180) < 21: continue
            M = Rz(a) @ Ry(inc); c = Rz(a) @ V(r, 0, z0 + 2.9) * 50; d = q.uniform(8, 40); w = 2 * r * 50 * math.tan(PI / n); cuscino(p, LASTRE[q.randrange(6)], c, (d * 2, w * .97, 282), R=M, exp=10, n=4); u = q.random()
            if u < .34: [box(p, ROSSO if q.random() < .8 else LAMPO, c + M @ V(d + 3, (k - 1) * 74, 20), (10, 40, 64), R=M, bev=1) for k in range(3)]; cuscino(p, FERRO, c + M @ V(d + 6, 0, 66), (40, 250, 14), R=M, exp=7, n=3)
            elif u < .44: [cuscino(p, BUIO, c + M @ V(d, 0, (k - 2) * 44), (14, w * .7, 20), R=M, exp=6, n=3) for k in range(5)]
    for k, z in enumerate((26, 62, 98, 134, 168)):      # le balconate, con la ringhiera e le luci
        r = rag(z) + (10 if z == 26 else 6.5); tornio(p, FER2, [((r - 8) * 50, z * 50 - 70), ((r - 1) * 50, z * 50 - 10), (r * 50, z * 50), (r * 50, z * 50 + 40), ((r - 8) * 50, z * 50 + 40)], seg=60, smusso=4); m = int(r * 1.6); [(cyl(p, FERRO, Rz(i * 360 / m) @ V(r - .4, 0, z + .8) * 50, Rz(i * 360 / m) @ V(r - .4, 0, z + 3) * 50, 4, seg=5)) for i in range(m)]; [tornio(p, FERRO, [((r - .46) * 50, (z + h) * 50), ((r - .34) * 50, (z + h) * 50), ((r - .34) * 50, (z + h) * 50 + 7), ((r - .46) * 50, (z + h) * 50 + 7)], seg=60, smusso=1) for h in (1.9, 2.95)]
        [loft(p, FERRO, [Rz(i * 22.5) @ V(r - 1, 0, z - .6) * 50, Rz(i * 22.5) @ V(rag(z - 6) + .4, 0, z - 8) * 50], [(30, 40), (24, 24)], (0, 0, 1), 8, exp=5) for i in range(16)]; [ball(p, LAMPO, Rz(i * 22.5 + 11) @ V(r - .1, 0, z + .1) * 50, 16, seg=8, ring=5) for i in range(16)]
    for i in range(8):      # le nervature, e i tubi che portano il fuoco all'Occhio
        a = i * 45 + 22.5; pts = [Rz(a) @ V(rag(z) + 2.2, 0, z) * 50 for z in np.linspace(27, 176, 16)]; loft(p, BRUC if i % 2 else FERRO, pts, [(75, 95)] * 16, tuple(Rz(a) @ V(0, 1, 0)), 10, exp=6); i % 2 and tube(p, BRONZO, [x + Rz(a) @ V(60, 130, 0) for x in pts], 34, seg=12)
    [loft(p, LAVA, [Rz(a) @ V(rag(z) + .9, 0, z) * 50 for z in np.linspace(64, 166, 8)], [(9, 26)] * 8, tuple(Rz(a) @ V(0, 1, 0)), 6) for a in (0, 90, 180, 270)]
    # la fornace alla base: a terra scalda la piazza, in volo spinge
    fp = [(41.6, .5), (45, -.4), (47, 1.2), (47, 10), (44, 15.2), (41.6, 15.2)]; a_ = np.linspace(.27, 2 * PI - .27, 73); griglia(p, GHISA, np.array([[(math.cos(a) * r * 50, math.sin(a) * r * 50, z * 50) for r, z in fp] for a in a_]), np.array([[(math.cos(a), math.sin(a), 0) for r, z in fp] for a in a_]), 30)
    portale_t(p); [cuscino(p, FERRO, Rz(i * 15) @ V(47.2, 0, 7) * 50, (120, 130, 780), R=Rz(i * 15), exp=6, n=5) for i in range(2, 23)]; [box(p, LAVA, Rz(i * 15 + 7.5) @ V(47, 0, 6.5) * 50, (16, 300, 380), R=Rz(i * 15 + 7.5), bev=3) for i in range(1, 23)]; [box(p, BRUC, Rz(i * 15 + 7.5) @ V(47.5, 0, 6.5) * 50, (26, 24, 400), R=Rz(i * 15 + 7.5) , bev=2) for i in range(1, 23)]
    # la corona che regge l'Occhio: sei artigli
    tornio(p, FER2, [(25 * 50, 170 * 50), (37 * 50, 170 * 50), (42 * 50, 176 * 50), (42 * 50, 182 * 50), (36 * 50, 186 * 50), (28 * 50, 184 * 50)], seg=64, smusso=10); bulloni(p, (0, 0, 9100), 1900, 36, E3, 16, 20)
    for i in range(6): a = i * 60 + 30; loft(p, LAMAR if i % 2 else FER2, [Rz(a) @ V(38, 0, 176) * 50, Rz(a) @ V(56, 0, 194) * 50, Rz(a) @ V(60, 0, 220) * 50, Rz(a) @ V(47, 0, 246) * 50, Rz(a) @ V(37, 0, 257) * 50], [(230, 260), (210, 250), (170, 210), (110, 150), (20, 30)], tuple(Rz(a) @ V(0, 1, 0)), 20, exp=5); [cuscino(p, BRUC, Rz(a) @ V(x, 0, z) * 50, (110, 560 - k * 40, 260), R=Rz(a) @ Ry(g), exp=7, n=5) for k, (x, z, g) in enumerate(((58, 196, 36), (62.5, 210, 14), (62.5, 224, -8), (57, 238, -30)))]; [box(p, LAMPO, Rz(a) @ V(x + 2.6, 0, z) * 50, (14, 40, 120), R=Rz(a) @ Ry(g), bev=2) for x, z, g in ((62.4, 210, 14), (62.4, 224, -8))]


def portale_t(p):
    """La porta alla base della torre: due spalle, l'architrave con la fessura di fuoco, la rampa. Larga 16 blocchi, alta 11."""
    for e in SY:
        cuscino(p, FERRO, V(44.5, e * 11.2, 6.6) * 50, (560, 320, 760), exp=9, n=6); cuscino(p, BRUC, V(50.2, e * 11.2, 6.4) * 50, (70, 250, 640), exp=7, n=5); [box(p, ROSSO, V(51.0, e * (9.6 + 1.6 * k), 6.4) * 50, (10, 26, 420), bev=2) for k in range(3)]; bulloni(p, V(50.8, e * 11.2, 11.6) * 50, 60, 6, AX, 8, 10); cyl(p, BRONZO, V(49.6, e * 8.6, 0) * 50, V(49.6, e * 8.6, 12) * 50, 24, seg=14)
    cuscino(p, FER2, V(44.5, 0, 14.6) * 50, (620, 1460, 260), exp=9, n=8); box(p, LAVA, V(50.9, 0, 14.6) * 50, (14, 900, 60), bev=3); [cuscino(p, BRUC, V(51.0, (k - 4) * 2.2, 14.6) * 50, (40, 26, 130), exp=6, n=3) for k in range(9)]; [box(p, GIALLO if k % 2 else NERO, V(50.7, (k - 7.5) * .98, 12.4) * 50, (12, 46, 36), R=Rx(20), bev=1) for k in range(16)]
    loft(p, FER2, [V(40, 0, .7) * 50, V(48, 0, .7) * 50, V(54, 0, -.2) * 50], [(30, 420)] * 3, (0, 0, 1), 8, exp=10); [cuscino(p, FERRO, V(41 + k * 1.6, 0, 1.36 if k < 5 else 1.36 - (k - 4) * .22) * 50, (16, 780, 10), exp=8, n=3) for k in range(8)]


HL = 150.0      # il pavimento della plancia: ci porta l'ascensore, nel pozzo in mezzo
def dentro_torre(p):
    """DENTRO: la sala del reattore, il pozzo dell'ascensore, la plancia sotto l'Occhio."""
    q = random.Random(8); PZ = [(0, 40.6), (18, 40.6), (24, 31.6), (60, 27.6), (120, 24.6), (165, 25.6), (176, 32)]; zz, rr = zip(*PZ); rag = lambda z: float(np.interp(z, zz, rr)) - .6; giro = lambda a, r, z: V(math.cos(a) * r, math.sin(a) * r, z) * 50
    tornio(p, FER2, [(.1, 0), (40.4 * 50, 0), (40.4 * 50, 46), (.1, 46)], seg=72, smusso=0); [tornio(p, m, [(a * 50, 44), (b * 50, 44), (b * 50, h), (a * 50, h)], seg=72, smusso=2) for a, b, m, h in ((37, 39.6, BRUC, 56), (27, 28, FERRO, 60), (18, 18.8, GIALLO, 56), (30, 36, GHISA, 54))]
    for i in range(36): a = (i + .5) * PI / 18; cuscino(p, (BRUC, GHISA, FER2)[i % 3], giro(a, 23, 1.05), (400, 3.6 * 50, 14), R=Rz(math.degrees(a)), exp=12, n=3)
    # le costole della sala e le caldaie appoggiate al muro
    for i in range(16):
        a = i * PI / 8; M = Rz(math.degrees(a))
        if i: loft(p, FERRO if i % 2 else BRUC, [giro(a, rag(z) - .7, z) for z in (1, 10, 18, 24, 40)], [(60, 80)] * 5, tuple(M @ V(1, 0, 0)), 8, exp=6)
        if i in (0, 1, 15): continue
        b = a + PI / 16 if i < 15 else a; c = giro(b, 35.6, 1); Mb = Rz(math.degrees(b))
        if i % 4 == 2: tornio(p, LAMAR, [(.1, 0), (180, 0), (190, 60), (190, 560), (150, 640), (60, 690), (.1, 690)], c, 32, smusso=8); [tornio(p, FERRO, [(188, z), (204, z), (204, z + 26), (188, z + 26)], c, 32) for z in (120, 320, 520)]; cuscino(p, BRUC, c + Mb @ V(-190, 0, 190), (50, 170, 190), R=Mb, exp=6, n=5); box(p, LAVA, c + Mb @ V(-214, 0, 190), (10, 110, 120), R=Mb, bev=4); tube(p, BRONZO, [c + V(0, 0, 680), c + V(0, 0, 860), c + Mb @ V(-160, 0, 1010), giro(b, 13, 25)], 38, seg=12)
        elif i % 2 == 0: [cuscino(p, FER2, c + Mb @ V(20, (k - 1) * 128, 210), (150, 118, 420), R=Mb, exp=9, n=5) for k in range(3)]; [box(p, (ROSSO, LAMPO)[q.random() < .3], c + Mb @ V(-58, (k - 1) * 128 + x * 26, 250 + z * 52), (8, 16, 24), R=Mb, bev=1) for k in range(3) for x in (-1, 0, 1) for z in range(4) if q.random() < .7]
        else: [cyl(p, m, giro(b + (k - 2) * .035, 38.4, 1), giro(b + (k - 2) * .035, 38.4, 18), 20 + 6 * (k % 2), seg=10) for k, m in enumerate((RUGG, BRONZO, BRUC, RUGG, BRONZO))]
    # IL REATTORE: il crogiolo appeso attorno al pozzo, a sei catene. E' il cuore: rotto lui, la base si spegne
    tornio(p, GHISA, [(11 * 50, 13 * 50), (16 * 50, 10 * 50), (18.6 * 50, 13 * 50), (19.4 * 50, 18 * 50), (18.4 * 50, 18.6 * 50), (17 * 50, 14.2 * 50), (12.4 * 50, 14.4 * 50), (12 * 50, 18 * 50), (11 * 50, 18 * 50)], seg=60, smusso=8); tornio(p, LAVA, [(12.2 * 50, 16.2 * 50), (18.2 * 50, 16.2 * 50), (18.2 * 50, 16.6 * 50), (12.2 * 50, 16.6 * 50)], seg=60)
    [cuscino(p, FERRO, giro(i * PI / 9, 18.9, 14.6), (70, 110, 430), R=Rz(i * 20), exp=6, n=5) for i in range(18)]; [box(p, LAVA, giro(i * PI / 9 + PI / 18, 18.5, 12.6), (16, 150, 90), R=Rz(i * 20 + 10) @ Ry(-24), bev=3) for i in range(18)]; [loft(p, LAVA, [giro(i * PI / 3 + .3, 17, 10.6), giro(i * PI / 3 + .3, 17, 6), giro(i * PI / 3 + .3, 17, 1.6)], [(14, 14), (9, 9), (16, 16)], (1, 0, 0), 10) for i in range(6)]; [tornio(p, GHISA, [(20, 0), (70, 0), (96, 60), (80, 60), (60, 20), (20, 16)], giro(i * PI / 3 + .3, 17, .9), 20) for i in range(6)]
    for i in range(6): a = i * PI / 3; [tornio(p, FERRO, [(22, -9), (36, -9), (36, 9), (22, 9)], giro(a, 19 + k * .52, 18.4 + k * 1.05), 14, R=Rz(math.degrees(a)) @ (AX if k % 2 else AYY)) for k in range(13)]
    # il pozzo: quattro montanti, i traversi, le guide coi denti; sale fino alla plancia
    for e in SY:
        for f in SY: cuscino(p, FERRO, V(e * 6.2, f * 6.2, HL / 2) * 50, (60, 60, HL * 50 - 60), exp=6, n=3)
    for k in range(int(HL / 9)):
        z = 14 + k * 9
        if z > HL - 5: break
        for g in range(4): M = Rz(g * 90); cuscino(p, BRUC, M @ V(6.2, 0, z) * 50, (34, 600, 40), R=M, exp=6, n=3); cyl(p, RUGG, M @ V(6.2, -6, z) * 50, M @ V(6.2, 6, z + 8.6) * 50, 9, seg=6); k % 2 == 0 and box(p, ROSSO, M @ V(6.6, 0, z) * 50, (10, 300, 12), R=M, bev=1)
        if k % 2: b_ = [giro(j * PI / 4 + .4, rag(z) - .3, z) for j in range(8)]; [cyl(p, BRUC, V(6.2 * math.copysign(1, x[0]), 6.2 * math.copysign(1, x[1]), z) * 50, x, 16, seg=8) for x in b_]
    [(cyl(p, BRONZO, V(e * 5.4, 0, 1) * 50, V(e * 5.4, 0, HL) * 50, 15, seg=10), [box(p, FERRO, V(e * 5.05, 0, z) * 50, (18, 40, 26), bev=2) for z in np.arange(2, HL, 1.6)]) for e in SY]
    for i in range(10): a = i * PI / 5 + .2; tube(p, (RUGG, BRONZO, LAMAR)[i % 3], [giro(a, rag(z) - 1.1, z) for z in (26, 60, 100, 140, HL - 2)], 20 + 9 * (i % 3), seg=10, n=14); [box(p, LAMPO if i % 5 == 0 else ROSSO, giro(a + .12, rag(z) - .5, z), (12, 60, 34), R=Rz(math.degrees(a + .12)), bev=2) for z in range(32, int(HL) - 4, 14)]
    # LA PLANCIA: il pavimento con la botola dell'ascensore, le postazioni ad anello, il trono sotto l'Occhio, i cavi che salgono nell'iride
    R1 = rag(HL) + .2; tornio(p, FER2, [(8.6 * 50, HL * 50 - 60), (R1 * 50, HL * 50 - 60), (R1 * 50, HL * 50), (8.6 * 50, HL * 50)], seg=60, smusso=4); [cuscino(p, FER2, V(x, y, HL - .6) * 50, (a_, b_, 60), exp=14, n=4) for x, y, a_, b_ in ((7.4, 0, 150, 700), (-7.4, 0, 150, 700), (0, 7.4, 600, 150), (0, -7.4, 600, 150))]; tornio(p, GIALLO, [(9 * 50, HL * 50 - 4), (9.6 * 50, HL * 50 - 4), (9.6 * 50, HL * 50 + 8), (9 * 50, HL * 50 + 8)], seg=60)
    for i in range(12):
        a = i * PI / 6; M = Rz(math.degrees(a)); c = giro(a, R1 - 2.4, HL)
        if i == 6: continue
        cuscino(p, FERRO, c + V(0, 0, 60), (130, 420, 120), R=M, exp=8, n=5); cuscino(p, BRUC, c + M @ V(-40, 0, 128), (120, 400, 24), R=M @ Ry(-24), exp=8, n=5); [box(p, (ROSSO, LAMPO, ROSSO)[k % 3], c + M @ V(-52 + 22 * (k % 2), (k - 5) * 32, 136 + 9 * (k % 2)), (16, 20, 8), R=M @ Ry(-24), bev=1) for k in range(11)]; [box(p, BUIO, c + M @ V(52, 0, 330), (14, 430, 210), R=M, bev=2), [box(p, ROSSO, c + M @ V(42, (k - 6) * 32, 330), (8, 20, 170 if k % 3 else 120), R=M, bev=1) for k in range(13)]]; cuscino(p, FERRO, c + M @ V(50, 0, 446), (60, 470, 40), R=M, exp=7, n=4)
    for i in range(12):      # le costole del muro che si chiudono verso l'iride, le piastre fra una e l'altra, i tubi, il pavimento a settori
        a = (i + .5) * PI / 6; M = Rz(math.degrees(a)); loft(p, FERRO, [giro(a, r_, HL + z) for r_, z in ((R1 - .5, 0), (R1 - .9, 6), (R1 - 1.2, 14), (R1 - 2.6, 19.6), (R1 * .66, 22.6), (R1 * .40, 23.4))], [(60, 84), (54, 74), (54, 74), (60, 80), (50, 70), (40, 56)], tuple(M @ V(1, 0, 0)), 10, exp=6); bulloni(p, giro(a, R1 - 2.4, HL + 11), 46, 6, M @ Ry(-90), 7, 9)
        b = i * PI / 6; Mb = Rz(math.degrees(b)); [cuscino(p, (BRUC, FER2, LAMAR, GHISA)[(i + k * 3) % 4], giro(b, R1 - .5, HL + z), (40, 480 if k else 500, h * 50), R=Mb, exp=10, n=5) for k, (z, h) in enumerate(((2.2, 4.0), (11.6, 4.2), (16.0, 3.8)))]; [cuscino(p, (FER2, BRUC, GHISA)[(i + k) % 3], giro(b, r_, HL + z), (l_ * 50, r_ * 50 * .46, 40), R=Mb @ Ry(g_), exp=10, n=5) for k, (r_, z, l_, g_) in enumerate(((R1 * .80, 21.4, 6.0, 22), (R1 * .55, 23.4, 5.2, 9)))]; box(p, ROSSO if i % 3 else LAMPO, giro(b, R1 - 1.2, HL + 13.7), (14, 380, 16), R=Mb, bev=2)
        [cuscino(p, (BRUC, FER2, GHISA)[(i + k) % 3], giro(b, r_, HL + .06), (l_ * 50 - 12, r_ * 50 * .515, 14), R=Mb, exp=12, n=4) for k, (r_, l_) in enumerate(((R1 * .52, 6.2), (R1 * .78, 6.4)))]; tube(p, (RUGG, BRONZO)[i % 2], [giro(a + .13, R1 - .9, HL), giro(a + .13, R1 - .9, HL + 9), giro(a + .13, R1 - 1.6, HL + 17), giro(a + .10, R1 * .7, HL + 21.8)], 15, seg=10, n=16)
    t = V(-17.5, 0, HL) * 50; cuscino(p, BRUC, t + V(0, 0, 26), (420, 520, 52), exp=8, n=5); cuscino(p, FERRO, t + V(10, 0, 100), (150, 190, 100), exp=7, n=5); cuscino(p, LAMAR, t + V(-70, 0, 250), (60, 220, 330), R=Ry(-8), exp=6, n=6); [cuscino(p, FER2, t + V(20, e * 110, 150), (170, 44, 40), exp=6, n=4) for e in SY]; [loft(p, FERRO, [t + V(-90, e * 60, 380), t + V(-60, e * 170, 560), t + V(60, e * 220, 760)], [26, 18, 6], (1, 0, 0), 10) for e in SY]; ball(p, LAVA, t + V(-34, 0, 360), (12, 34, 34), seg=20, ring=12)
    [tube(p, (BRUC, RUGG, BRONZO)[i % 3], [giro(i * PI / 7, 13 + 3 * math.sin(i * 3), HL + 26), giro(i * PI / 7, 10, HL + 21 + q.uniform(-3, 2)), giro(i * PI / 7 + .5, 4, HL + 23), V(0, 0, HL + 26) * 50], 15 + 6 * (i % 3), seg=8, n=12) for i in range(14)]; tornio(p, GHISA, [(.1, (HL + 25.6) * 50), (9 * 50, (HL + 25.6) * 50), (7 * 50, (HL + 22) * 50), (4 * 50, (HL + 20.4) * 50), (.1, (HL + 20.4) * 50)], seg=48, smusso=8); tornio(p, LAVA, [(.1, (HL + 20.1) * 50), (3.4 * 50, (HL + 20.1) * 50), (3.4 * 50, (HL + 20.5) * 50), (.1, (HL + 20.5) * 50)], seg=36)


def scala_d(p):
    """DENTRO: dal cassetto del deposito alla porta della fiancata, dodici blocchi piu' su: scende verso -x."""
    for k in range(15): cuscino(p, GHISA, V(-.6 - k * 1.05, 0, -.5 - k) * 50, (62, 520, 46), exp=10, n=3); box(p, GIALLO, V(-1.1 - k * 1.05, 0, -.1 - k) * 50, (8, 520, 10), bev=1)
    for e in SY: loft(p, FER2, [V(0, e * 5.4, -.6) * 50, V(-16, e * 5.4, -15.6) * 50], [(54, 22)] * 2, (0, 0, 1), 8, exp=8); [cyl(p, FERRO, V(-.6 - k * 2.1, e * 5.4, -.6 - k * 2) * 50, V(-.6 - k * 2.1, e * 5.4, 1.8 - k * 2) * 50, 4, seg=6) for k in range(8)]; cyl(p, FERRO, V(-.4, e * 5.4, 1.9) * 50, V(-15.6, e * 5.4, -12.6) * 50, 5, seg=6)


def zampone(p):
    """La gamba della torre: in volo e' chiusa lungo il corpo. Il perno sta all'origine, la gamba scende verso +x e -z."""
    P = spline([V(0, 0, 0), V(26, 0, 6) * 50, V(56, 0, -14) * 50, V(74, 0, -46) * 50], 30); T = np.gradient(P, axis=0); q = random.Random(2); loft(p, BUIO, list(P[::3]) + [P[-1]], [(330, 270)] * len(P[::3]) + [(230, 200)], (0, 1, 0), 16, exp=5)
    for i in range(1, 30):
        t = unit(T[i]); n = np.cross(t, V(0, 1, 0)); M = np.stack([t, V(0, 1, 0), n], 1); w = 1 - .35 * i / 30; [cuscino(p, LASTRE[q.randrange(6)], P[i] + n * f * 330 * w, (150, q.uniform(400, 620) * w, 130), R=M, exp=9, n=4) for f in SY]; [cuscino(p, LASTRE[q.randrange(6)], P[i] + V(0, e * 290 * w, 0), (150, 90, 520 * w), R=M, exp=9, n=4) for e in SY]; i % 4 == 2 and [box(p, ROSSO, P[i] + V(0, e * 340 * w, 0) + n * k * 90, (44, 12, 40), R=M, bev=1) for e in SY for k in (-1, 0, 1)]
    for e in SY: tube(p, BRONZO, [P[i] + V(0, e * 330 * (1 - .35 * i / 30), 0) + np.cross(unit(T[i]), V(0, 1, 0)) * 60 for i in range(3, 27, 3)], 44, 26, seg=12); [(lambda t, n, w: (cuscino(p, FERRO, P[i] + V(0, e * 335 * w, 0), (90, 60, 640 * w), R=np.stack([t, V(0, 1, 0), n], 1), exp=7, n=5), tornio(p, BRUC, [(.1, 0), (60, 0), (60, 40), (40, 56), (.1, 56)], P[i] + V(0, e * 360 * w, 0) - n * 150 * w, 16, R=Rx(-90 * e))))(unit(T[i]), np.cross(unit(T[i]), V(0, 1, 0)), 1 - .35 * i / 30) for i in (4, 9, 14, 19, 24)]
    tornio(p, BRONZO, [(.1, -420), (260, -420), (300, -380), (300, 380), (260, 420), (.1, 420)], (0, 0, 0), 32, R=AYY, smusso=10); [cyl(p, BRONZO, V(6, y, -9) * 50, V(50, y, -20) * 50, 66, seg=16) for y in (-3, 3)]; b = V(76, 0, -50) * 50; tornio(p, GHISA, [(.1, 0), (620, 0), (640, 50), (460, 170), (260, 260), (.1, 270)], b, 10, smusso=10); [loft(p, FERRO, [b + Rz(a) @ V(480, 0, 90), b + Rz(a) @ V(760, 0, 90), b + Rz(a) @ V(900, 0, -20)], [110, 90, 20], (0, 0, 1), 10, exp=3) for a in (-70, -35, 0, 35, 70)]


def fiamma(p):
    loft(p, LAVA, [V(0, 0, -z) for z in (0, 200, 700, 1300)], [330, 300, 150, 10], (1, 0, 0), 20)


def montacarichi(p):
    """La torre che porta sul tetto di un vagone: traliccio, cabina in fondo, contrappeso, ruota in cima, passerella verso +x. z = 0 il suolo."""
    L, T = 4.5, 74.0; q = random.Random(8)
    for x in SY:
        for y in SY:
            c = V(x * L, y * L, 0); loft(p, FERRO, [c * 50 + V(0, 0, z) for z in (0, 60, 90, 4260)], [(62, 62), (62, 62), (33, 33), (30, 30)], (1, 0, 0), 8, exp=8); [cuscino(p, FER2, c * 50 + V(0, 0, z * 50), (92, 92, 60), exp=8, n=4) for z in range(11, 85, 9)]; bulloni(p, tuple(c * 50 + V(0, 0, 66)), 48, 8, E3, 6, 7)
    for n, z in enumerate(range(11, 84, 9)):
        for y in SY: cuscino(p, GHISA, V(0, y * L, z) * 50, (400, 34, 34), exp=8, n=3); [cyl(p, FER2, V(-L * e, y * L, z) * 50, V(L * e, y * L, min(z + 9, 84)) * 50, 8, seg=6) for e in SY]
        cuscino(p, GHISA, V(L, 0, z) * 50, (34, 400, 34), exp=8, n=3); cuscino(p, GHISA, V(-L, 0, z) * 50, (34, 400, 34), exp=8, n=3); z < 72 and [cyl(p, FER2, V(-L, -L * e, z) * 50, V(-L, L * e, z + 9) * 50, 8, seg=6) for e in SY]
        [box(p, ROSSO if (n + k) % 3 else LAMPO, V(-L - .75, k * L, z) * 50, (10, 26, 26), bev=2) for k in SY]; q.random() < .7 and cuscino(p, LAMAR if n % 2 else BRUC, V(L * .2, (1 if n % 2 else -1) * (L + .30), z + 4.4) * 50, (250, 12, 300), exp=12, n=3)
    [loft(p, FER2, [V(0, y * 3.9, .5) * 50, V(0, y * 3.9, 73) * 50], [(16, 22)] * 2, (1, 0, 0), 8, exp=6) for y in SY]
    # la cabina, aperta verso la piazza (-x)
    cuscino(p, GHISA, V(0, 0, .22) * 50, (440, 400, 24), exp=14, n=4); [cuscino(p, (BRUC, FER2)[k % 2], V(-3.3 + k * 1.1, 0, .46) * 50, (50, 360, 8), exp=12, n=3) for k in range(7)]; [box(p, GIALLO if k % 2 else NERO, V(-4.5, -3.5 + k, .30) * 50, (26, 50, 26), bev=1) for k in range(8)]
    for y in SY: cuscino(p, BRUC, V(.2, y * 3.55, 1.6) * 50, (380, 16, 110), exp=12, n=4); [cyl(p, FERRO, V(-3.4 + k * .9, y * 3.55, 2.6) * 50, V(-3.4 + k * .9, y * 3.55, 7.7) * 50, 4, seg=6) for k in range(9)]; cuscino(p, FERRO, V(0, y * 3.55, 7.8) * 50, (400, 26, 26), exp=8, n=3)
    cuscino(p, BRUC, V(3.9, 0, 4.0) * 50, (16, 350, 360), exp=12, n=4); [cuscino(p, FER2, V(3.7, k * 1.5, 4.0) * 50, (22, 14, 350), exp=8, n=3) for k in (-2, -1, 0, 1, 2)]; cuscino(p, FERRO, V(0, 0, 8.25) * 50, (430, 400, 36), exp=12, n=5); box(p, LAMPO, V(0, 0, 7.8) * 50, (110, 36, 10), bev=2); tornio(p, BRONZO, [(.1, 0), (44, 0), (52, 20), (30, 50), (.1, 54)], V(0, 0, 8.6) * 50, 24, smusso=4); cuscino(p, FERRO, V(-3.6, -3.2, 3.2) * 50, (24, 22, 60), exp=8, n=3); ball(p, ROSSO, V(-3.95, -3.2, 3.5) * 50, (9, 9, 9), seg=10, ring=6)
    [cyl(p, FERRO, V(x, y, 9.4) * 50, V(x, y, 84.5) * 50, 3.2, seg=5) for x in (-.4, .4) for y in (-.4, .4)]
    c = V(L + 1.25, 0, 36); cuscino(p, GHISA, c * 50, (64, 260, 460), exp=9, n=5); [cuscino(p, BRUC, (c + V(0, 0, z)) * 50, (74, 270, 40), exp=9, n=4) for z in (-3.2, 0, 3.2)]; [cyl(p, FERRO, (c + V(0, y, 4.6)) * 50, V(L + 1.25, y, 84) * 50, 3.2, seg=5) for y in (-1.6, 1.6)]
    # la stazione in cima e la passerella
    cuscino(p, GHISA, V(0, 0, T - .30) * 50, (400, 400, 30), exp=14, n=4); [cuscino(p, FER2, V(-3.6 + k * .9, 0, T - .05) * 50, (32, 390, 8), exp=10, n=3) for k in range(9)]
    for y in SY: [cyl(p, FERRO, V(-4.4 + k * 2.2, y * 4.2, T) * 50, V(-4.4 + k * 2.2, y * 4.2, T + 2.4) * 50, 5, seg=6) for k in range(4)]; cyl(p, GIALLO, V(-4.6, y * 4.2, T + 2.4) * 50, V(3.0, y * 4.2, T + 2.4) * 50, 6, seg=6)
    cyl(p, GIALLO, V(-4.6, -4.2, T + 2.4) * 50, V(-4.6, 4.2, T + 2.4) * 50, 6, seg=6); cyl(p, FERRO, V(-4.6, -4.2, T + 1.2) * 50, V(-4.6, 4.2, T + 1.2) * 50, 4, seg=6)
    for y in SY:
        loft(p, FERRO, [V(3.8, y * 3.1, T - .5) * 50, V(18.6, y * 3.1, T - .5) * 50], [(30, 18)] * 2, (0, 1, 0), 8, exp=8); [cyl(p, FERRO, V(x, y * 3.1, T - .3) * 50, V(x, y * 3.1, T + 2.4) * 50, 5, seg=6) for x in np.arange(5.4, 19, 2.6)]; cyl(p, GIALLO, V(4.8, y * 3.1, T + 2.4) * 50, V(18.5, y * 3.1, T + 2.4) * 50, 6, seg=6); cyl(p, FERRO, V(4.8, y * 3.1, T + 1.2) * 50, V(18.5, y * 3.1, T + 1.2) * 50, 4, seg=6); cyl(p, GIALLO, V(18.5, y * 3.1, T + 2.4) * 50, V(22.6, y * 3.1, T - .8) * 50, 6, seg=6); cyl(p, FERRO, V(22.6, y * 3.1, T - 3.9) * 50, V(22.6, y * 3.1, T - .8) * 50, 5, seg=6)
        cyl(p, FERRO, V(4.6, y * 3.1, T - 8) * 50, V(13.0, y * 3.1, T - .8) * 50, 10, seg=8)
    [cuscino(p, (GHISA, FER2)[k % 2], V(4.6 + k * 1.0, 0, T - .22) * 50, (46, 300, 22), exp=12, n=3) for k in range(15)]; [cuscino(p, GHISA, V(19.4 + k * 1.3, 0, T - 1.25 - k) * 50, (68, 300, 26), exp=12, n=3) for k in range(3)]; [box(p, GIALLO, V(18.78 + k * 1.3, 0, T - 1.0 - k) * 50, (6, 290, 10), bev=1) for k in range(3)]
    # il tetto col motore e la grande ruota
    cuscino(p, FERRO, V(0, 0, 84.6) * 50, (540, 540, 50), exp=12, n=5); w = V(0, -1.4, 89.6) * 50; tornio(p, BRONZO, [(170, -26), (214, -26), (220, -14), (204, -4), (204, 4), (220, 14), (214, 26), (170, 26)], w, 40, R=Rx(90), smusso=4); [cuscino(p, FER2, w + Ry(k * 60) @ V(0, 0, 88), (26, 24, 180), R=Ry(k * 60), exp=8, n=4) for k in range(6)]; cyl(p, GHISA, w - V(0, 90, 0), w + V(0, 190, 0), 34, seg=16); [loft(p, FERRO, [V(x, y, 85.0) * 50, V(0, y, 89.6) * 50], [(40, 30), (34, 26)], (0, 1, 0), 8, exp=6) for x in (-3.6, 3.6) for y in (-3.0, .3)]
    cuscino(p, LAMAR, V(.6, 2.9, 87.0) * 50, (330, 190, 200), exp=7, n=6); [cuscino(p, FERRO, V(-2.0 + k * 1.0, 2.9, 87.0) * 50, (14, 204, 214), exp=7, n=5) for k in range(6)]; box(p, OCCHIO, V(-3.0, 2.9, 87.4) * 50, (12, 90, 40), bev=2); tube(p, RUGG, [V(2.6, 3.6, 88) * 50, V(3.4, 3.8, 92) * 50, V(3.4, 3.8, 95) * 50], 26, 22, seg=12); ball(p, ROSSO, V(-4.6, -4.6, 86.6) * 50, (18, 18, 22), seg=14, ring=8)


# ------------------------------------------------------------------ il montaggio
NT = 7; R0 = 246.0; ZT = 10.0      # quanti tronconi, raggio del cerchio, quanto stanno alti sui piedi
KC = .84      # le case: poco piu' piccole di quelle delle citta', ci si cammina dentro
CASS = (0, 2, 4, 6)      # i tronconi col deposito (caserma e case che escono); gli altri sono officine


def costruisci():
    global POLV, FUMI
    for i in range(NT):
        dep = i in CASS; T = "tr%d" % i
        with corpo(T):
            for k in range(8):
                y = -70 + 20 * k; posa("fianco%d" % ((k * 3 + i) % 4), fianco((k * 3 + i) % 4), (0, y, 0)); posa("ventre%d" % (k % 2), ventre(k % 2), (0, y, 0)); posa("ponte", lambda: P3(ponte), (0, y, 0))
                if k in (0, 7): posa("fianco0", fianco(0), (0, y, 0), Rz(180))
            posa("sopraporta", lambda: P3(lambda p: (cuscino(p, FER2, V(-34, 0, 57) * 50, (420, 6000, 330), exp=12, n=6), [cuscino(p, BRUC, V(-38.5, y, 57) * 50, (90, 220, 330), exp=7, n=4) for y in range(-56, 57, 8)], [cyl(p, FERRO, V(-33.6, y, 60) * 50, V(-33.6, y, 62.8) * 50, 4, seg=5) for y in range(-60, 61, 2)], [cyl(p, FERRO, V(-33.6, -60, z) * 50, V(-33.6, 60, z) * 50, 3.6, seg=5) for z in (61.7, 62.8)], cuscino(p, FER2, V(-31, 0, 3) * 50, (500, 6000, 260), exp=12, n=5))))
            for e in SY: posa("testata", lambda: P3(testata), (0, e * 80, 0), E3 if e > 0 else Rz(180)); posa("collare", lambda: P3(collare), (0, e * 75.5, 0))
            posa("baia%d" % dep, baia(int(dep))); lampada((-14, 0, 30), (1, .36, .12), 8000 if dep else 17000, 6); lampada((-26, 40, 34), (1, .46, .20), 4000, 6); lampada((-26, -40, 34), (1, .46, .20), 4000, 6)
            for u in SY:
                # le case larghe (1 e 3) stanno in tre, le strette (0 e 2) in quattro o cinque: prima si incastravano. Verso la piazza resta il posto per la passerella
                if (i % 2 == 0) == (u > 0): [casa("0_%d" % k, (21.5 if u > 0 else (-21.5 if k == 1 else -19.2), y, 60.4), 180 if u > 0 else 0, KC) for k, y in ((1, -42.5), (3, 0), (1, 42.5))]
                elif u < 0: [casa("0_%d" % ((j * 2 + i) % 4 // 2 * 2), (-19.2, -42 + 28 * j, 60.4), 0, KC) for j in range(4)]
                else: [casa("0_%d" % (j % 2 * 2), (21.5, -53 + 26.5 * j, 60.4), 180, .80) for j in range(5)]
            for u in SY: posa("torretta_g", lambda: P3(torretta_g), (25, u * 74.6, 60.4), Rz(u * 18), .9); fumaiolo((-24, u * 73, 60.4), 40 + 8 * ((i + (u > 0)) % 3), 1.5)
            if not dep: [posa("carro", lambda: P3(carro), (-22, y, 7.2), Rz(180), 1.05) for y in (-40, -14, 14, 40)]
        with corpo(T + "porta", T): posa("porta", lambda: P3(porta))
        with corpo(T + "piedi", T): [posa("zampa_t", lambda: P3(zampa_t), (x, y, -8)) for x in (-24, 24) for y in (-62, 62)]
        with corpo(T + "rampa", T): posa("rampa_t", lambda: P3(rampa_t))
        if dep:
            with corpo(T + "cassetto", T):
                posa("cassetto", lambda: P3(lambda p: (cuscino(p, FER2, V(0, 0, -.6) * 50, (2300, 5300, 90), exp=16, n=5), [cuscino(p, (BRUC, LAMAR, GHISA)[(a * 3 + b) % 3], V(-20 + a * 8, -48 + b * 8, .3) * 50, (390, 390, 20), exp=12, n=3) for a in range(6) for b in range(13)], [box(p, GIALLO if k % 2 else NERO, V(-23, -52 + k * 2, -.4) * 50, (22, 100, 70), bev=1) for k in range(53)])))
                fonderia((0, 0, .5), 180, 1.36); casa("0_0", (0, 40, .5), 180, .74); casa("0_2", (0, -40, .5), 180, .70)
        if dep:
            with corpo(T + "scaletta", T): [posa("scala_d", lambda: P3(scala_d), (0, e * 57.4, 0), E3, (1, .74, 1)) for e in SY]
        if i < NT - 1:
            for k in range(7):
                with corpo("%ssof%d" % (T, k)): posa("soffietto", lambda: P3(soffietto))
    with corpo("torre"):
        posa("torre", lambda: P3(torre)); posa("dentro_torre", lambda: P3(dentro_torre)); [lampada(t_, (1, .34, .10), e_, 5) for t_, e_ in (((0, 24, 22), 9000), ((0, -24, 22), 9000), ((10, 0, HL + 12), 5000), ((-12, 0, HL + 14), 5000))]; lampada((0, 0, -8), (1, .30, .08), 14000, 10)
    with corpo("occhio", "torre"): kit("X_Occhio", (0, 0, 0), E3, 2.45); lampada((62, 0, 0), (1, .14, .05), 26000, 8)
    for e, n in ((1, "palS"), (-1, "palG")):
        with corpo(n, "torre"): kit("X_Palpebra", (0, 0, 0), E3, (2.52, 2.52, 2.52 * e))
    for k in range(4):
        with corpo("zam%d" % k, "torre"): posa("zampone", lambda: P3(zampone))
    with corpo("fiammaT", "torre"): [posa("fiamma", lambda: P3(fiamma), tuple(Rz(a) @ V(28, 0, 0)), E3, 1.5) for a in range(0, 360, 60)]
    with corpo("coda"):
        for x in (-22, 0, 22):
            for z in (16, 40): posa("mot", lambda: P3(motore), (x, 0, z), Rx(90), 1.7)
    with corpo("fiammeC", "coda"): [posa("fiamma", lambda: P3(fiamma), (x, -21, z), Rx(-90), 1.6) for x in (-22, 0, 22) for z in (16, 40)]
    with corpo("piazza"):
        posa("piazza", lambda: P3(lambda p: (tornio(p, STR, [(.1, -30), (212 * 50, -30), (212 * 50, 16), (.1, 16)], seg=96), [tornio(p, FERRO, [(r * 50 - 14, 14), (r * 50 + 14, 14), (r * 50 + 14, 24), (r * 50 - 14, 24)], seg=96) for r in (96, 99, 150)], [cuscino(p, BRUC, Rz(a) @ V(150, 0, .35) * 50, (5200, 130, 20), R=Rz(a), exp=12, n=3) for a in range(0, 360, 15)])))
    with corpo("mont_p"): [posa("montacarichi", lambda: P3(montacarichi), *mont(i)) for i in range(NT)]
    with corpo("gru_p"): [posa("gru", lambda: P3(gru), t, Rz(g), 1.5) for t, g in (((102, -70, .4), 240), ((-102, 70, .4), 60), ((-20, 128, .4), 20), ((20, -140, .4), 200))]
    with corpo("carri"): [posa("carro", lambda: P3(carro), (120 + (i // 2) * 22 + r_.uniform(-3, 3), (-11 if i % 2 else 11), .5), Rz(r_.uniform(-6, 6)), 1.05) for i in range(16)]
    with corpo("folla"): [gente_v(x, y, .5, 22, 22) for x, y in ((120, 44), (70, 110), (210, -34), (-40, -120), (40, -92))]


def gente_v(cx, cy, z, n, rag):
    for i in range(n): a = r_.uniform(0, 6.28); d = rag * math.sqrt(r_.random()); posa("omino", lambda: P3(omino), (cx + math.cos(a) * d, cy + math.sin(a) * d, z), Rz(r_.uniform(0, 360)), 1.0)


# ------------------------------------------------------------------ le due forme
ANG = [315 - 45 * i for i in range(NT)]      # la testa si ferma accanto al varco, la coda dall'altra parte: cosi' gira sempre nello stesso verso

def mont(i): a, M = a_terra(i); return tuple(a + M @ V(-50, 63.6, .4 - ZT)), M      # il montacarichi del troncone i
def a_terra(i): M = Rz(ANG[i]); return M @ V(R0, 0, 0) + V(0, 0, ZT), M
QUOTA = 150.0; TESTA = 640.0      # in volo: quanto alto il fondo del treno, dove sta la base della torre
AMP = 64.0
def in_volo(i, onda=0.0): x = TESTA - 26 - 90 - i * 174; return V(x, AMP * math.sin(i * .62 + onda), QUOTA + 9 * math.sin(i * .8 + 1 + onda)), Rz(-90 - math.degrees(math.atan(AMP * .62 / 176 * math.cos(i * .62 + onda)))) @ Rx(-2.3 * math.cos(i * .8 + 1 + onda))
T_IN = np.stack([V(0, 0, -1.0), V(-1.0, 0, 0), V(0, 1.0, 0)], 1)      # la torre sdraiata in testa al treno, nel telaio del primo troncone: il suo alto va avanti (y), il davanti dell'Occhio in basso


def soffietti(P):
    for i in range(NT - 1):
        (a, Ma), (b, Mb) = P[i], P[i + 1]; pa, pb = a + Ma @ V(0, 84, 0), b + Mb @ V(0, -84, 0)
        if np.dot(b - a, Ma @ V(0, 1, 0)) < 0: pa, pb = a + Ma @ V(0, -84, 0), b + Mb @ V(0, 84, 0)
        lon = np.linalg.norm(pb - pa)
        for k in range(7): u = (k + .5) / 7; muovi("tr%dsof%d" % (i, k), pa * (1 - u) + pb * u, giraR(Ma, Mb, u), 1.0 if lon < 170 else .001)


def dettagli(i, apre, piedi, fuori):
    """Le parti del troncone: la fiancata che si alza, i piedi, la rampa, il deposito che esce. Da 0 a 1."""
    T = "tr%d" % i; muovi(T + "porta", (-38.5, 0, 54), Ry(96 * apre)); muovi(T + "piedi", (0, 0, 11 - 13 * piedi)); g = -100 + 118.5 * apre if False else None
    muovi(T + "rampa", (-35 - 0 * apre, 0, 6.0), Ry(-15.5 * apre) if apre > .02 else Ry(0), max(.001, min(1, (apre - .25) / .5)) if i not in CASS else .001)
    if i in CASS: muovi(T + "scaletta", (-34.4, 0, 6.4), E3, max(.001, (fuori - .96) / .04) if fuori > .96 else .001); muovi(T + "cassetto", mix((-10, 0, 8), (-64, 0, -8.6), fuori))


def occhio_guarda(yaw, pitch, chiuso=-.50):
    """yaw, pitch nello spazio della torre: a terra guarda la piazza e l'orizzonte (0, 0), in volo avanti, che e' l'alto della torre (0, -90)."""
    R = Rz(yaw) @ Ry(pitch); muovi("occhio", (0, 0, HT), R); [muovi(n, (0, 0, HT), R @ Ry(e * (9 + 50 * chiuso)) if e > 0 else R @ Ry(-(9 + 50 * chiuso))) for n, e in (("palS", 1), ("palG", -1))]


def mira(T, R, punto):
    """yaw e pitch che servono all'Occhio per guardare un punto del mondo, con la torre in (T, R)."""
    d = unit(np.asarray(R).T @ (V(*punto) - V(*T)) - V(0, 0, HT)); return math.degrees(math.atan2(d[1], d[0])), -math.degrees(math.asin(d[2]))


def posizioni_volo(onda=0.0, fuoco=1.0, guarda=None):
    P = [in_volo(i, onda) for i in range(NT)]; [muovi("tr%d" % i, *P[i]) for i in range(NT)]; [dettagli(i, 0, 0, 0) for i in range(NT)]; soffietti(P)
    a, M = P[0]; T, R = a + M @ V(0, 98, 34), M @ T_IN; muovi("torre", T, R); sguardo = mira(T, R, guarda) if guarda is not None else (0, -84); zampe_torre(0); a, M = P[-1]; muovi("coda", a + M @ V(0, -90, 0), M); muovi("fiammeC", (0, 0, 0), E3, fuoco); muovi("fiammaT", (0, 0, 0), E3, .001); [muovi(q, (0, 0, -60), E3, .001) for q in ("piazza", "carri", "gru_p", "mont_p", "folla")]; occhio_guarda(sguardo[0], sguardo[1])


def zampe_torre(u):
    for k in range(4): a = 45 + 90 * k; muovi("zam%d" % k, Rz(a) @ V(38, 0, 30), Rz(a) @ Ry(-118 * (1 - u) + 5 * u))


def posizioni_terra():
    P = [a_terra(i) for i in range(NT)]; [muovi("tr%d" % i, *P[i]) for i in range(NT)]; [dettagli(i, 1, 1, 1) for i in range(NT)]; soffietti(P); muovi("torre", (0, 0, 1)); zampe_torre(1); a, M = P[-1]; muovi("coda", a + M @ V(0, -90, 0), M); muovi("fiammeC", (0, 0, 0), E3, .001); muovi("fiammaT", (0, 0, 0), E3, .001); [muovi(q) for q in ("piazza", "carri", "gru_p", "mont_p", "folla")]; occhio_guarda(0, 0)


def fumata(n=6, onda=0.0):
    """Il fumo dei camini e dei motori, tirato indietro dalla corsa."""
    q = random.Random(4)
    for i in range(NT):
        a, M = in_volo(i, onda)
        for u in SY:
            for k in range(n): f = (k + q.random()) / n; d = 26 + 150 * f; sbuffo("fumo", a + M @ V(-24, u * 73, 106) + V(-d, q.uniform(-6, 6), 7 + 26 * f + q.uniform(-4, 4)), 9 + 25 * f, .62 * (1 - f) ** .8)
    a, M = in_volo(NT - 1, onda)
    for k in range(16): f = (k + q.random()) / 16; sbuffo("fuoco" if f < .16 else "fumo", a + M @ V(0, -110 - 330 * f, 28) + V(0, q.uniform(-12, 12), q.uniform(-10, 14)), 20 + 52 * f, .5 * (1 - f) if f > .16 else .35)
FRED = ((.80, .84, .92), 2.7, 30)
def foto_volo():
    global QUOTA; QUOTA = 175; posizioni_volo(2.6, guarda=(1050, -330, 132)); mondo(300, 3200, 330, 300, libero=lambda x, y: not (x > 200 and y < -60) and abs(y) > 200); fumata(onda=2.6); [lampada((x, 0, 60), (1, .34, .10), 9000, 20) for x in range(-600, 700, 170)]; ripresa((1050, -330, 132), (500, 30, 208), 26, 78, (800, 4600), .75, sole=FRED)
def foto_terra():
    c, g = (800, 200, 430), (0, 6, 62); posizioni_terra(); mondo(420, 3000, 300, 560, libero=sgombra(c, g, 480)); ripresa(c, g, 31, 62, (800, 3900), .75, sole=FRED)
def foto_vicino():
    c, g = (214, 40, 7), (0, -30, 92); posizioni_terra(); mondo(420, 2400, 200, 560); ripresa(c, g, 19, 70, (500, 2600), sole=FRED)
def foto_fianco():
    posizioni_volo(2.6); mondo(300, 2600, 200, 300, libero=lambda x, y: y > 300); fumata(onda=2.6); ripresa((330, -230, 210), (120, 0, 196), 24, 70, (700, 4200), sole=FRED)
FOTO = {"volo": foto_volo, "terra": foto_terra, "vicino": foto_vicino, "fianco": foto_fianco}


# ------------------------------------------------------------------ le foto degli interni
def costruisci_dentro():
    with corpo("torre"): posa("torre", lambda: P3(torre)); posa("dentro_torre", lambda: P3(dentro_torre)); [lampada(t_, (1, .40, .14), e_, 5) for t_, e_ in (((0, 24, 22), 16000), ((0, -24, 22), 16000), ((24, 0, 9), 9000), ((10, 0, HL + 12), 9000), ((-12, 0, HL + 14), 7000))]
def d_reattore(): ripresa((34, 14, 6), (-4, -2, 13), 17, 60, (200, 3000), .9, ((1, .7, .5), .3, 40))
def d_plancia(): ripresa((20, 7, HL + 5.5), (-14, -1, HL + 7), 16, 60, (200, 3000), .9, ((1, .7, .5), .3, 40))
def foto_tetto():
    a, M = a_terra(1); posizioni_terra(); f = lambda x, y, z: tuple(a + M @ V(x, y, z)); c, g = f(-66, 92, 86), f(-14, 30, 66); mondo(300, 1500, 60, 620, libero=sgombra(c, g, 560)); ripresa(c, g, 24, 60, (700, 3000), .9)
def foto_mont():
    a, M = a_terra(1); posizioni_terra(); f = lambda x, y, z: tuple(a + M @ V(x, y, z)); c, g = f(-104, 92, -4), f(-50, 60, 32); mondo(300, 1500, 60, 620, libero=sgombra(c, g, 560)); ripresa(c, g, 22, 60, (700, 3000), .9)
FOTO.update(tetto=foto_tetto, mont=foto_mont)
FOTO.update(reattore=d_reattore, plancia=d_plancia)


# ------------------------------------------------------------------ i posti (a terra, in blocchi, gradi): 0 la poltrona in plancia, 1 l'ascensore giu', 2 su, 3 dove escono i soldati, 4 dove escono i mezzi, 5 il cuore, 6 dove si rinasce, 7 una porta
def posti():
    P = [(0, (-12.5, 0, HL + 2), 0), (1, (0, 0, 2), 0), (2, (12.5, 0, HL + 2), 180), (5, (15, 0, 16), 0), (6, (30, 8, 2), 0), (7, (66, 0, 0), 0)]
    for i in range(NT): a, M = a_terra(i); q = a + M @ V(-94 if i in CASS else -104, 0, -ZT); P.append((3 if i in CASS else 4, tuple(q), (ANG[i] + 180) % 360))
    for i in range(NT): q, M = mont(i); P += [(1, tuple(V(*q) + M @ V(-.6, 0, 1.1)), (ANG[i] + 180) % 360), (2, tuple(V(*q) + M @ V(9.0, 0, 74.7)), ANG[i] % 360)]      # i montacarichi, a coppie: giu' e su
    return P

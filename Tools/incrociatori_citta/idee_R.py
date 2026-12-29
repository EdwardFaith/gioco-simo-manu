# SEGUACI: ferro, ruggine, caldaie, luci rosse
ROSSO = Mat((.85, .10, .03), .35, 0, glow=.55, var=.15); LAVA = Mat((1.0, .32, .06), .5, 0, glow=.85, var=.1); FER2 = Mat((.062, .058, .060), .55, .6, edge=(.22, .20, .19), var=.45)


def lastroni(p, prof, y0, y1, nx, seme=1, mats=(GHISA, FER2, LAMAR), sp=34, finestre=.16, alto=3):
    """Riveste un fianco (y = prof(x, z)) di lastre diverse, con finestre rosse, tubi e portelli. Lavora su +Y e -Y."""


def scafo(L=340.0, La=78.0, H=54.0, muso=True, coda=True):
    """Lo scafo dell'incrociatore posato: a gradini, lastre, finestre rosse. x: la prua, z = 0 a terra. In cm."""
    p = Pezzo(); NX = int(L / 5.2); q = random.Random(4); X = lambda f: (f - .5) * L * 50
    def lar(f): return La * 25 * (np.interp(f, [0, .10, .22, .72, .90, 1], [.55, .78, 1, 1, .86, .62]))
    def alt(f): return H * 50 * (np.interp(f, [0, .08, .25, .80, 1], [.62, .85, 1, 1, .86]))
    f = np.linspace(0, 1, 60); path = [V(X(x), 0, alt(x) * .5) for x in f]; loft(p, GHISA, path, [(alt(x) * .5, lar(x)) for x in f], (0, 0, 1), 40, exp=5.5)
    ex = 2 / 5.5; righe = 11; TH = np.linspace(-.80, 1.52, 400); cy, cz = np.abs(np.cos(TH)) ** ex, np.sign(np.sin(TH)) * np.abs(np.sin(TH)) ** ex; w0, h0 = La * 25, H * 25; arco_ = np.concatenate([[0], np.cumsum(np.hypot(np.diff(cy) * w0, np.diff(cz) * h0))]); al_ = arco_[-1] / righe
    for e in SY:
        for i in range(NX):
            x = (i + .5) / NX; l = L * 50 / NX; hh = alt(x); ww = lar(x)
            for j in range(righe):
                t = np.interp((j + .5) * al_, arco_, TH); c, s_ = math.cos(t), math.sin(t); y, z = ww * abs(c) ** ex, hh * .5 * (1 + math.copysign(abs(s_) ** ex, s_)); t2 = t + .01; dy, dz = ww * abs(math.cos(t2)) ** ex - y, hh * .5 * (1 + math.copysign(abs(math.sin(t2)) ** ex, math.sin(t2))) - z; T_ = unit(V(0, e * dy, dz)); N_ = V(0, e * T_[2], -e * T_[1] * 1.0) if e > 0 else V(0, -T_[2], T_[1]); M = np.stack([V(1, 0, 0), T_, N_], 1); u = q.random(); d = q.uniform(14, 62) + (70 if j in (3, 4) else 0); C_ = V(X(x), e * y, z); mu = z < hh * .80
                cuscino(p, (GHISA, FER2, LAMAR, FER2, RUGG)[q.randrange(5)], C_, (l * q.uniform(.82, .97), al_ * .95 * (ww / w0 * .5 + .5), d * 2), R=M, exp=9, n=4)
                if u < (.40 if mu else .14): [box(p, ROSSO, C_ + M @ V((k - 2.5) * l * .15, w * 48, d + 3), (l * .06, 24, 10), R=M, bev=2) for k in range(6) for w in (-1, 1) if q.random() < .62]
                elif u < .56: [cyl(p, OTTONE if k == 1 else RUGG, C_ + M @ V((k - 1) * l * .25, -al_ * .46, d + 8), C_ + M @ V((k - 1) * l * .25, al_ * .46, d + 8), 11, seg=8) for k in range(3)]
                elif u < .64: cyl(p, FERRO, C_ + N_ * (d - 10), C_ + N_ * (d + 26), l * .28, seg=20); cyl(p, NERO, C_ + N_ * (d + 20), C_ + N_ * (d + 30), l * .20, seg=20)
                elif u < .70: cuscino(p, FERRO, C_ + N_ * (d + 26), (l * .5, al_ * .5, 60), R=M, exp=6, n=5)
    for i in range(12): x = .06 + i * .078; [cuscino(p, LAMAR if i % 3 else FERRO, V(X(x), 0, alt(x) * .5), (70, lar(x) * 2 + 130, alt(x) * 1.03), exp=9, n=6)]
    return p


def motore(p):
    tornio(p, FER2, [(120, 0), (330, 0), (400, 60), (400, 380), (330, 520), (260, 640), (120, 640)], seg=40); tornio(p, LAVA, [(.1, 610), (235, 610), (235, 618), (.1, 640)], seg=32); [box(p, RUGG, (math.cos(a) * 405, math.sin(a) * 405, 230), (40, 60, 420), R=Rz(math.degrees(a))) for a in np.linspace(0, 2 * PI, 13)[:-1]]


def cannone(p):
    tornio(p, FERRO, [(.1, 0), (300, 0), (300, 60), (230, 100), (.1, 100)], seg=32); cuscino(p, FER2, V(0, 0, 210), (430, 380, 240), exp=6, n=8)
    for e in SY: cyl(p, GHISA, V(180, e * 85, 230), V(900, e * 85, 290), 42, 34, seg=14); cyl(p, FERRO, V(820, e * 85, 283), V(930, e * 85, 293), 56, seg=14)
    box(p, OCCHIO, (222, 0, 255), (10, 60, 20))


def carro(p):
    for e in SY: cuscino(p, NERO, V(0, e * 150, 62), (600, 84, 120), exp=5, n=8); [cyl(p, RUGG, V(x, e * 190, 55), V(x, e * 200, 55), 42, seg=14) for x in (-210, -105, 0, 105, 210)]
    cuscino(p, FER2, V(0, 0, 130), (560, 250, 110), exp=7, n=6); cuscino(p, LAMAR, V(-40, 0, 225), (290, 230, 110), exp=5, n=8); cyl(p, GHISA, V(80, 0, 235), V(430, 0, 255), 22, seg=12); cyl(p, FERRO, V(400, 0, 253), V(445, 0, 256), 32, seg=12); ball(p, OCCHIO, V(108, 60, 240), (12, 26, 14), seg=10, ring=6); [cyl(p, RUGG, V(-230, e * 70, 160), V(-300, e * 70, 260), 18, seg=10) for e in SY]


def portellone(la, h, luce=True):
    """La bocca dell'officina: cornice di ghisa, serranda a denti, dentro la fornace accesa."""
    def f(p):
        a, b = la * 50, h * 50
        for e in SY: cuscino(p, FER2, V(60, e * (a / 2 + 90), b / 2), (330, 200, b + 60), exp=8, n=6); [cyl(p, OTTONE, V(230, e * (a / 2 + 60 + 50 * k), 20), V(230, e * (a / 2 + 60 + 50 * k), b), 14, seg=8) for k in (0, 1)]
        cuscino(p, FER2, V(60, 0, b + 110), (360, a + 480, 260), exp=8, n=8); box(p, LAVA if luce else NERO, (-330, 0, b / 2), (20, a, b)); box(p, Mat((.35, .06, .02), .7, glow=.25), (-150, 0, 6), (420, a, 12))
        n = max(4, int(la / 2.4)); [loft(p, FERRO, [V(150, (i + .5) / n * a - a / 2, b + 30), V(150, (i + .5) / n * a - a / 2, b - 170)], [(26, a / n * .46), (8, 5)], (1, 0, 0), 10, exp=5) for i in range(n)]
        for e in SY: [box(p, FUOCO, (232, e * (a / 2 + 190), b * k), (12, 26, 60)) for k in (.3, .5, .7)]
        for k in range(int(la / 5)): cyl(p, GHISA, V(-300, (k + .5) * 250 - a / 2, b * .82), V(140, (k + .5) * 250 - a / 2, b * .82), 16, seg=8)
        [(cyl(p, RUGG, V(-120 + 160 * j, a * .22 * e, b * .8), V(-120 + 160 * j, a * .22 * e, b * .55), 9, seg=6), cuscino(p, LAMAR, V(-120 + 160 * j, a * .22 * e, b * .48), (110, 180, 80), exp=6, n=4)) for e in SY for j in (0, 1)]
    return lambda: P3(f)


def rampa(l, la, h):
    def f(p):
        a = math.atan2(h, l); R = Ry(math.degrees(a)); n = int(l / 2)
        cuscino(p, FER2, V(l * 25, 0, h * 25 - 40), (math.hypot(l, h) * 50, la * 50, 90), R=R, exp=9, n=4); [cuscino(p, LAMAR if i % 4 else FERRO, V((i + .5) / n * l * 50, 0, h * 50 * (1 - (i + .5) / n) + 14), (40, la * 48, 22), R=R, exp=8, n=3) for i in range(n)]
        for e in SY: [box(p, FUOCO, ((i + .5) / 6 * l * 50, e * la * 25, h * 50 * (1 - (i + .5) / 6) + 40), (30, 24, 24)) for i in range(6)]
    return lambda: P3(f)


def gru(p):
    [cyl(p, FER2, V(x, e * 90, 0), V(x * .4, e * 40, 1500), 24, 18, seg=8) for e in SY for x in (-110, 110)]
    for k in range(7): z = 100 + k * 200; w = 1 - .6 * z / 1500; [cyl(p, LAMAR, V(-110 * w, e * 90 * (1 - .55 * z / 1500), z), V(110 * w, e * 90 * (1 - .55 * z / 1500), z + 190), 9, seg=6) for e in SY]
    loft(p, FER2, [V(-600, 0, 1560), V(0, 0, 1580), V(1900, 0, 1640)], [(70, 60), (90, 70), (40, 34)], (0, 0, 1), 8, exp=6); cuscino(p, GHISA, V(-520, 0, 1470), (260, 190, 220), exp=6, n=6); cyl(p, FERRO, V(0, 0, 1660), V(0, 0, 2000), 22, seg=8)
    for x in (-560, 1800): cyl(p, RUGG, V(0, 0, 1980), V(x, 0, 1640), 7, seg=6)
    cyl(p, NERO, V(1500, 0, 1620), V(1500, 0, 900), 6, seg=6); cuscino(p, LAMAR, V(1500, 0, 830), (330, 240, 110), exp=6, n=5); box(p, OCCHIO, (120, 0, 1540), (10, 60, 30))


def occhione(t, R=E3, s=1.0, culla=True):
    R = np.asarray(R); culla and kit("X_Culla", tuple(V(*t) + R @ V(0, 0, -58) * s), R, s); kit("X_Occhio", t, R, s); kit("X_Palpebra", t, R @ Ry(9), s); kit("X_Palpebra", t, R @ Ry(-9), (s, s, -s)); lampada(tuple(V(*t) + R @ V(17, 0, 0) * s), (1, .16, .05), 9000 * s * s)
def fumaiolo(t, h, r=1.0):
    kit("Camino", t, s=(r, r, h / 30)); kit("CaminoTesta", (t[0], t[1], t[2] + h), s=r)


def fonderia(t, g=0.0, s=1.0):
    """La caserma: la torre-forno col crogiolo."""
    M = Rz(g)
    def f(p):
        for i in range(8): a = i * PI / 4; cuscino(p, FER2 if i % 2 else LAMAR, V(math.cos(a) * 640, math.sin(a) * 640, 500), (160, 420, 1000), R=Rz(math.degrees(a)), exp=8, n=6); cuscino(p, FERRO, V(math.cos(a + .39) * 660, math.sin(a + .39) * 660, 560), (150, 110, 1160), R=Rz(math.degrees(a + .39)), exp=7, n=5); i and box(p, ROSSO, (math.cos(a) * 728, math.sin(a) * 728, 620), (12, 90, 200), R=Rz(math.degrees(a)))
        tornio(p, GHISA, [(300, 1000), (700, 1000), (760, 1080), (700, 1160), (560, 1240), (520, 1700), (640, 1790), (640, 1880), (450, 1880), (420, 1300), (300, 1200)], seg=48); tornio(p, LAVA, [(.1, 1800), (445, 1800), (445, 1812), (.1, 1830)], seg=40)
        for i in range(6): a = i * PI / 3 + .3; tube(p, RUGG, [V(math.cos(a) * 700, math.sin(a) * 700, 300), V(math.cos(a) * 860, math.sin(a) * 860, 800), V(math.cos(a) * 640, math.sin(a) * 640, 1450)], 42, seg=12)
        [loft(p, LAVA, [V(530 * math.cos(a), 530 * math.sin(a), 1700), V(560 * math.cos(a), 560 * math.sin(a), 1250)], [10, 5], (0, 1, 0), 6) for a in (.2, 1.9, 3.6, 5.0)]
    posa("fond", lambda: P3(f), t, M, s); posa("fondP", portellone(6, 9), tuple(V(*t) + M @ V(13.0, 0, 0) * s), M, s); lampada(tuple(V(*t) + V(0, 0, 44 * s)), (1, .35, .1), 60000)


def ringhiera(p, x0, x1, y, z, e=1):
    for j in range(int((x1 - x0) / 4)): cyl(p, FERRO, V(x0 + j * 4 + 2, y, z) * 50, V(x0 + j * 4 + 2, y, z + 1.0) * 50, 5, seg=5)
    cyl(p, FERRO, V(x0, y, z + .95) * 50, V(x1, y, z + .95) * 50, 5, seg=5)


def terrazza(l, w, z, h, dx, seme=2):
    """Un gradone della citta': muri di lastre con le finestre, il corso in cima."""
    def f(p):
        q = random.Random(seme); cuscino(p, FER2, V(dx, 0, z + h / 2) * 50, (l * 50, w * 50, h * 50), exp=14, n=10); cuscino(p, STR, V(dx, 0, z + h + .1) * 50, (l * 49, w * 48, 20), exp=16, n=4)
        for e in SY:
            n = int(l / 4.5)
            for i in range(n):
                x = dx - l / 2 + (i + .5) * l / n
                for z0, z1 in ((.04, .48), (.52, .94)):
                    d = q.uniform(20, 90); cuscino(p, (LAMAR, FER2, GHISA, RUGG)[q.randrange(4)], V(x * 50, e * w * 25, (z + h * (z0 + z1) / 2) * 50), (l / n * 48, d * 2, h * (z1 - z0) * 49), exp=9, n=4)
                    if q.random() < .5: [box(p, ROSSO, (x * 50 + k * 44, e * (w * 25 + d + 3), (z + h * (z0 + z1) / 2) * 50), (18, 8, 44), bev=2) for k in (-1, 0, 1)]
            ringhiera(p, dx - l / 2 + 1, dx + l / 2 - 1, e * (w / 2 - .6), z + h)
            for k in range(int(l / 40)): x = dx - l / 2 + 20 + k * 40; [cuscino(p, FERRO, V(x + i_ * .8, e * (w / 2 + 1.2 + i_ * .0), z + h - (i_ + .5) * h / 14) * 50, (46, 130, 14), exp=7, n=3) for i_ in range(14)]
    return lambda: P3(f)


def idea_A():
    """La fortezza a gradoni: posato di pancia, sul dorso cresce la citta', la prua e' la bocca dell'officina."""
    L, H = 340, 40; solo(lambda: scafo(L, 92, H), s=1); solo(terrazza(262, 74, H - 1, 9, -16)); solo(terrazza(186, 46, H + 8, 10, -26, 3)); solo(terrazza(96, 30, H + 18, 10, -40, 4)); Z1, Z2, Z3 = H + 8, H + 18, H + 28
    [quartiere(-140, 110, e * 30 - 6.5, e * 30 + 6.5, Z1, seme=3 + e, k=.34) for e in SY]; [quartiere(-116, 64, e * 19 - 4, e * 19 + 4, Z2, seme=7 + e, k=.33) for e in SY]; [quartiere(70, 112, e * 10 - 8, e * 10 + 8, Z1, seme=11 + e, k=.34) for e in SY]; quartiere(10, 64, -8, 8, Z2, seme=14, k=.36)
    for k in range(4): kit("X_Torre%d" % k, (-42, 0, Z3), Rz(90 * k), (.62, .62, .72))
    occhione((-42, 0, Z3 + 54), s=.92); [fumaiolo((x, y, Z3), h, .8) for x, y, h in ((-82, 7, 44), (-82, -7, 34), (-72, 0, 52), (-10, 9, 30), (-10, -9, 38), (-66, 11, 30))]
    occhione((L / 2 + 4, 0, H + 13), s=1.15, culla=False)
    def collare(p): tornio(p, FER2, [(720, -500), (900, -500), (960, -200), (900, 120), (760, 160), (700, 0)], (0, 0, 0), 56, R=Ry(90)); [cuscino(p, LAMAR, V(-120, math.cos(a) * 900, math.sin(a) * 900), (620, 150, 260), R=np.stack([V(1, 0, 0), V(0, -math.sin(a), math.cos(a)), V(0, -math.cos(a), -math.sin(a))], 1), exp=6, n=5) for a in np.linspace(0, 2 * PI, 15)[:-1]]
    solo(lambda: P3(collare), (L / 2 + 1, 0, H + 13)); posa("bA", portellone(38, 17), (L / 2 + 7, 0, 1.5), E3, (1.2, 1, 1)); solo(rampa(18, 36, 1.8), (L / 2 + 10, 0, -.2))
    for x, k in ((86, 1.0), (28, .9), (-34, 1.0)):
        for e in SY: fonderia((x, e * 66, 0), 90 * e, .72 * k); posa("fi", portellone(12, 9), (x - 28, e * 47, 1), Rz(90 * e), .9); solo(rampa(9, 12, 1.6), (x - 28, e * 50, -.2), Rz(90 * e))
    for i in range(14): x = 178 + (i // 2) * 11 + r_.uniform(-2, 2); posa("carro", lambda: P3(carro), (x, (-9 if i % 2 else 9) + r_.uniform(-2, 2), .3), Rz(r_.uniform(-7, 7)), .62)
    for x, y, g in ((60, 92, 200), (128, 74, 250), (-60, 90, 120), (0, 96, 60), (196, -44, 40)): posa("gru", lambda: P3(gru), (x, y, 0), Rz(g), .62)
    for x in (124, 60, -20, -100, -146): [posa("cann", lambda: P3(cannone), (x, e * 41, Z1 if x < 110 else H), Rz(e * 28), .62) for e in SY]
    [posa("mot", lambda: P3(motore), (-L / 2 + 8, y, z), Ry(-90), .95) for y in (-22, -7, 7, 22) for z in (13, 30)]
    for x, y in ((92, 86), (24, 88), (-34, 90), (190, 26), (230, -20)): gente(x, y, .2, 26, 11)
    lampada((L / 2 + 14, 0, 9), (1, .30, .08), 60000); rovine(330, occhio=(40, 0))
    segno(1, (86, 66, 34)); segno(2, (L / 2 + 10, -13, 22)); segno(3, (214, 26, 2)); segno(4, (-42, 0, Z3 + 70)); segno(5, (20, 32, Z1 + 16))
    scena("R_A", (30, 6, 34), 318, 40, 15, 30)


def idea_B():
    """La torre dell'Occhio: l'incrociatore atterra in piedi, la prua in alto; sotto le quattro zampe l'officina."""
    L = 270; Q = np.array([[0, 0, 1.0], [0, 1, 0], [1, 0, 0]]) @ np.diag([1, -1, 1]); solo(lambda: scafo(L, 58, 50), (-25, 0, L / 2 + 30), Q)
    occhione((10, 0, L + 12), s=1.55, culla=False)
    def corona(p):
        tornio(p, FER2, [(1010, -240), (1230, -240), (1290, 0), (1230, 260), (1040, 300), (980, 0)], (0, 0, 0), 64, R=Ry(90))
        for a in np.linspace(0, 2 * PI, 19)[:-1]: n = V(0, math.cos(a), math.sin(a)); loft(p, LAMAR, [V(-100, 0, 0) + n * 1200, V(200, 0, 0) + n * 1430, V(700, 0, 0) + n * 1500], [(150, 130), (120, 100), (16, 14)], (1, 0, 0), 12, exp=4)
    solo(lambda: P3(corona), (6, 0, L + 12))
    def zampa(p):
        loft(p, FER2, [V(8, 0, 78) * 50, V(44, 0, 96) * 50, V(66, 0, 62) * 50, V(82, 0, 2) * 50], [(500, 380), (560, 430), (430, 330), (300, 260)], (0, 0, 1), 20, exp=5); q = random.Random(2)
        P = spline([V(8, 0, 78) * 50, V(44, 0, 96) * 50, V(66, 0, 62) * 50, V(82, 0, 2) * 50], 26); T = np.gradient(P, axis=0)
        for i in range(1, 25): t = unit(T[i]); n = np.cross(V(0, 1, 0), t); M = np.stack([t, V(0, 1, 0), n], 1); w = 1 - .4 * i / 26; [cuscino(p, (LAMAR, FER2, RUGG, GHISA)[q.randrange(4)], P[i] + n * f * 470 * w, (210, q.uniform(520, 780) * w, 190), R=M, exp=8, n=4) for f in SY]; i % 2 and [box(p, ROSSO, P[i] + V(0, e * 425 * w, 0), (70, 20, 24), R=M) for e in SY]
        cuscino(p, GHISA, V(84, 0, 2) * 50, (1300, 1100, 260), exp=6, n=8); [cyl(p, OTTONE, V(20, e * 6, 62) * 50, V(62, e * 6, 36) * 50, 60, seg=14) for e in SY]; [loft(p, FERRO, [V(88, y, 3) * 50, V(100, y * 1.4, 3) * 50, V(108, y * 1.6, -1) * 50], [150, 110, 20], (0, 0, 1), 10, exp=3) for y in (-9, 0, 9)]
    for a in (45, 135, 225, 315): posa("zampa", lambda: P3(zampa), (0, 0, 0), Rz(a))
    def base(p):
        tornio(p, FER2, [(.1, 0), (3300, 0), (3300, 150), (3100, 230), (.1, 230)], seg=80); tornio(p, LAVA, [(1700, 232), (1780, 232), (1780, 240), (1700, 240)], seg=60)
        for i in range(60): a = i * PI / 30; cuscino(p, LAMAR if i % 3 else FERRO, V(math.cos(a) * 3280, math.sin(a) * 3280, 110), (110, 320, 215), R=Rz(math.degrees(a)), exp=8, n=4)
        tornio(p, GHISA, [(.1, 230), (1250, 230), (1250, 1250), (1000, 1700), (.1, 1700)], seg=8)
    solo(lambda: P3(base)); [posa("bB", portellone(20, 14), tuple(Rz(a) @ V(25, 0, 4.6)), Rz(a)) for a in (0, 90, 180, 270)]; [solo(rampa(16, 26, 4.6), tuple(Rz(a) @ V(64, 0, 0)), Rz(a)) for a in (0, 90)]; lampada((44, 0, 14), (1, .3, .08), 60000); lampada((0, 44, 14), (1, .3, .08), 40000)
    for r0 in (108, 122, 138, 154):
        n = int(r0 * 6.283 / 11.5)
        for i in range(n):
            a = i * 360 / n + r0
            if min(abs((a - g + 180) % 360 - 180) for g in (0, 90, 180, 270)) < 1300 / r0 or min(abs((a - g + 180) % 360 - 180) for g in (45, 135, 225, 315)) < (900 / r0 if r0 < 115 else 260 / r0): continue
            casa("0_%d" % r_.randrange(4), tuple(Rz(a) @ V(r0, 0, 0)), a + 180, .36 * r_.uniform(.88, 1.15))
    for i, z in enumerate((70, 104, 138, 172, 206)):
        R1 = 47 - 4 * i
        def balcone(p, r=R1): tornio(p, FER2, [((r - 17) * 50, 0), (r * 50, 0), (r * 50, 90), ((r - 17) * 50, 90)], seg=64); [cuscino(p, LAMAR, V(math.cos(a) * (r - 11), math.sin(a) * (r - 11), -4.0) * 50, (640, 90, 330), R=Rz(math.degrees(a)) @ Ry(33), exp=6, n=5) for a in np.linspace(0, 2 * PI, 25)[:-1]]; [cyl(p, FERRO, V(math.cos(a) * (r - .4), math.sin(a) * (r - .4), 1.8) * 50, V(math.cos(a) * (r - .4), math.sin(a) * (r - .4), 2.8) * 50, 5, seg=5) for a in np.linspace(0, 2 * PI, 90)[:-1]]
        solo(lambda: P3(balcone), (0, 0, z)); k = int(R1 * 6.283 / 11) - 1; [casa("0_%d" % r_.randrange(4), tuple(Rz(j * 360 / k + 9 * i) @ V(R1 - 5.6, 0, z + 1.8)), j * 360 / k + 9 * i, .33) for j in range(k)]
    [fonderia(tuple(Rz(a) @ V(92, 0, 0)), a - 45, .8) for a in (24, 66, 114, -24)]; posa("bB2", portellone(9, 8), (0, 0, -90), E3)
    for i in range(14): posa("carro", lambda: P3(carro), (74 + (i // 2) * 11 + r_.uniform(-2, 2), (-6 if i % 2 else 6), .3), Rz(r_.uniform(-6, 6)), .62)
    [posa("gru", lambda: P3(gru), t, Rz(g), .75) for t, g in (((74, -34, 0), 60), ((34, 76, 0), 300), ((80, 34, 0), 200))]; gente(96, 14, .3, 30, 14); gente(60, 60, .3, 30, 14); rovine(300, occhio=(32, 0))
    [fumaiolo(tuple(Rz(a) @ V(29, 0, 78)), 46, .8) for a in (70, 160, 250, 340)]
    segno(1, tuple(Rz(24) @ V(92, 0, 40))); segno(2, (30, 0, 21)); segno(3, (130, 8, 3)); segno(4, (10, 0, L + 46)); segno(5, tuple(Rz(-20) @ V(42, 0, 90)))
    scena("R_B", (0, 0, 138), 520, 30, 6, 27)


def idea_C():
    """Il convoglio: lo scafo si divide in sette tronconi che si chiudono a cerchio attorno alla piazza; in mezzo la torre con l'Occhio."""
    N = 7
    def tronco(p):
        l, w, h = 80, 40, 30; q = random.Random(9); loft(p, GHISA, [V(0, (f - .5) * l, h / 2) * 50 for f in np.linspace(0, 1, 9)], [(h * 25 * k, w * 25 * k) for k in (.90, 1, 1, 1, 1, 1, 1, 1, .90)], (0, 0, 1), 36, exp=6)
        for i in range(17):
            y = (-.5 + (i + .5) / 17) * l * 50
            for e in SY:
                for j in range(6):
                    z0, z1 = .03 + j * .155, .03 + j * .155 + .145; d = q.uniform(20, 80) + (60 if j in (2, 3) else 0); cuscino(p, (GHISA, FER2, LAMAR, RUGG)[q.randrange(4)], V(e * w * 25, y, h * 25 * (z0 + z1)), (d * 2, l * 2.75, h * 50 * (z1 - z0) * .97), exp=9, n=4)
                    if q.random() < .45: [box(p, ROSSO, (e * (w * 25 + d + 3), y + k * 46, h * 25 * (z0 + z1)), (8, 18, 50), bev=2) for k in (-1, 0, 1)]
        [cuscino(p, FERRO, V(0, (f - .5) * l * 50, h * 25), (w * 50 + 180, 70, h * 51), exp=9, n=8) for f in (.02, .26, .5, .74, .98)]; [cyl(p, OTTONE, V(e * 12 * 50, l * 25, z * 50), V(e * 12 * 50, l * 25 + 700, z * 50), 90, seg=16) for e in SY for z in (8, 22)]; [cuscino(p, LAMAR, V(e * 19 * 50, (f - .5) * l * 50, 50), (460, 420, 200), exp=6, n=6) for e in SY for f in (.13, .38, .62, .87)]; cuscino(p, STR, V(0, 0, h * 50 + 6), (w * 47, l * 48, 24), exp=14, n=4)
        for e in SY: [cyl(p, FERRO, V(e * 19.4, y_, h) * 50, V(e * 19.4, y_, h + 1.1) * 50, 5, seg=5) for y_ in range(-38, 39, 3)]; cyl(p, FERRO, V(e * 19.4, -39, h + 1) * 50, V(e * 19.4, 39, h + 1) * 50, 5, seg=5)
    R0 = 122
    for i in range(N):
        a = i * 360 / (N + 1) + 45; M = Rz(a); c = M @ V(R0, 0, 0); posa("tronco", lambda: P3(tronco), tuple(c), M)
        for u in (-12, 0, 12): [casa("0_%d" % r_.randrange(4), tuple(c + M @ V(u, j * 10.4, 30)), a + (180 if u < 0 else 0), .34) for j in (-3, -2, -1, 0, 1, 2, 3) if r_.random() < .92]
        posa("bC%d" % (i % 2), portellone(24, 14) if i % 2 else portellone(12, 12), tuple(c + M @ V(-22, 0, 0)), M @ Rz(180)); lampada(tuple(c + M @ V(-32, 0, 9)), (1, .3, .08), 14000)
        for u in SY: fumaiolo(tuple(c + M @ V(5, u * 37, 30)), 26, .7); posa("cann", lambda: P3(cannone), tuple(c + M @ V(16, u * 36, 30)), M, .62)
    for k in range(4): kit("X_Torre%d" % k, (0, 0, 0), Rz(90 * k), (1.15, 1.15, 1.25))
    occhione((0, 0, 102), s=1.35); [kit("Ingranaggio", (e * 18.5, 0, 52), Rz(0 if e > 0 else 180), 1.2) for e in SY]
    for r0 in (34, 48):
        n = int(r0 * 6.283 / 11.5); [casa("0_%d" % r_.randrange(4), tuple(Rz(i * 360 / n + r0) @ V(r0, 0, .5)), i * 360 / n + r0 + (0 if r0 > 40 else 180), .36) for i in range(n) if min(abs((i * 360 / n + r0 - g + 180) % 360 - 180) for g in (0, 90, 180, 270)) > 560 / r0]
    [fonderia(tuple(Rz(a) @ V(74, 0, 0)), a + 180, .74) for a in (45, 135, 225, 315)]
    for i in range(16): posa("carro", lambda: P3(carro), (62 + (i // 2) * 12 + r_.uniform(-2, 2), (-6 if i % 2 else 6), .4), Rz(r_.uniform(-6, 6)), .66)
    [posa("gru", lambda: P3(gru), t, Rz(g), .66) for t, g in (((70, -36, 0), 300), ((-72, 30, 0), 130), ((-10, 78, 0), 20))]; [gente(x, y, .5, 26, 10) for x, y in ((60, 22), (30, 60), (110, -16))]
    solo(lambda: P3(lambda p: tornio(p, STR, [(.1, -40), (102 * 50, -40), (102 * 50, 20), (.1, 20)], seg=80))); rovine(330, occhio=(8, 0))
    segno(1, tuple(Rz(45) @ V(74, 0, 34))); segno(2, tuple(Rz(3 * 45 + 45) @ V(98, 0, 18))); segno(3, (128, 10, 3)); segno(4, (0, 0, 126)); segno(5, tuple(Rz(6 * 45 + 45) @ V(R0, 0, 46)))
    scena("R_C", (0, 0, 26), 350, 8, 23, 30)

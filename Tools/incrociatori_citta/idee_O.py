# FEDELI: marmo e oro, anelli, ali, luce d'anima bianca e oro
VELO = Mat((.62, .56, .44), .35, 0, glow=.45, var=.12); ACCIAIO = Mat((.20, .195, .19), .42, .15, edge=(.36, .35, .33), var=.3)


def anellone(R, w=520, t=170, occhi=24, spina=True, raggi=0):
    """Un anello dell'incrociatore: fascia di marmo bordata d'oro, incisa, con le finestre di luce e gli occhi. R in blocchi, asse z."""
    def f(p):
        r = R * 50; n = 140; tornio(p, MARMO, [(r - t, -w / 2), (r + t * .6, -w / 2), (r + t, -w * .32), (r + t, w * .32), (r + t * .6, w / 2), (r - t, w / 2), (r - t * 1.25, 0)], seg=n)
        for z in (-w / 2, w / 2): tornio(p, ORO, [(r - t * .4, z - 26), (r + t * .8, z - 26), (r + t * .8, z + 26), (r - t * .4, z + 26)], seg=n)
        for z in (-w * .2, w * .2): tornio(p, ORO, [(r + t - 6, z - 9), (r + t + 14, z - 9), (r + t + 14, z + 9), (r + t - 6, z + 9)], seg=n)
        m = int(r * 6.283 / 210)
        for i in range(m):
            a = i * 2 * PI / m; M = Rz(math.degrees(a)); c = M @ V(r + t + 4, 0, 0); u = i % 6
            if u in (1, 2, 4, 5): [box(p, VELO, c + M @ V(0, 0, z), (14, 62, w * .16), R=M, bev=3) for z in (-w * .085, w * .085)]
            elif u == 0: cuscino(p, MARMO, c, (110, 130, w * 1.12), R=M, exp=6, n=6); cuscino(p, ORO, c + V(0, 0, w * .56), (150, 160, 46), R=M, exp=5, n=5)
            else: ball(p, ORO, c, (26, 74, 74), R=M, seg=14, ring=8); ball(p, VELO, c + M @ V(18, 0, 0), (16, 42, 42), R=M, seg=12, ring=7)
        for i in range(raggi): a = i * 2 * PI / raggi; d = V(math.cos(a), math.sin(a), 0); L = r * (.16 if i % 2 else .28); loft(p, ORO, [d * (r + t), d * (r + t + L * .5), d * (r + t + L)], [60, 36, 4], (0, 0, 1), 8, exp=3)
    return lambda: P3(f)


def ala(t, R, L, n=9, apre=95, base=-8, larga=1.0):
    """Un'ala dell'incrociatore: tre file di penne di marmo con la nervatura d'oro. Si apre nel piano yz del telaio R; L in blocchi."""
    R = np.asarray(R)
    for fila, (k, m, x) in enumerate(((1, n, 0), (.68, n - 2, .8), (.42, n - 3, 1.5))):
        for i in range(m):
            u = i / (m - 1); g = math.radians(base + apre * u); d = V(0, math.cos(g), math.sin(g)); l = L * k * (1 - .42 * u) ; b = V(x, 3 + 5 * u, 1 + 3 * u) * (L / 60); z = R @ d; xx = R @ V(1, 0, 0); M = np.stack([xx, np.cross(z, xx), z], 1); kit("A_Penna", tuple(V(*t) + R @ b), M, (L / 60, L / 34 * larga * (1.15 - .2 * fila), l / 33.2))
    p0, p1, p2 = R @ V(0, 0, 0), R @ V(0, L * .10, L * .10), R @ V(0, L * .05, L * .30); solo(lambda: P3(lambda p: (loft(p, MARMO, [p0 * 50, p1 * 50, p2 * 50], [L * 3.6, L * 3.0, L * .8], tuple(R @ V(1, 0, 0)), 18), loft(p, ORO, [p0 * 50 + R @ V(L * 3.4, 0, 0), p1 * 50 + R @ V(L * 3.0, 0, 0), p2 * 50 + R @ V(L * .8, 0, 0)], [L * .6, L * .6, L * .2], tuple(R @ V(1, 0, 0)), 8))), t)


def tempio(t, g=0.0, s=.62):
    """La caserma: il tempio dell'aureola."""
    M = Rz(g)
    def f(p):
        for k in range(9): cuscino(p, MARMO if k % 2 else ACCIAIO, V(0, 0, 25 + k * 34), ((1450 - k * 42) * 1.25, 1450 - k * 42, 38), exp=16, n=6)
        tornio(p, MARMO, [(.1, 1950), (700, 1950), (760, 2020), (760, 2110), (690, 2160), (690, 2560), (770, 2620), (770, 2700), (600, 2820), (380, 3010), (140, 3090), (.1, 3100)], seg=64); [tornio(p, ORO, [(r, z), (r + 24, z), (r + 24, z + 40), (r, z + 40)], seg=64) for r, z in ((755, 2040), (766, 2640), (690, 2190))]
        for i in range(16): a = i * PI / 8; R_ = Rz(math.degrees(a)); box(p, VELO, R_ @ V(694, 0, 2370), (12, 100, 250), R=R_, bev=4); cuscino(p, MARMO, Rz(math.degrees(a) + 11.25) @ V(700, 0, 2370), (70, 60, 400), R=Rz(math.degrees(a) + 11.25), exp=5, n=5)
        tornio(p, ORO, [(980, 2960), (1080, 2960), (1100, 3000), (1080, 3040), (980, 3040), (960, 3000)], seg=72); [loft(p, ORO, [V(math.cos(a), math.sin(a), 0) * 1090 + V(0, 0, 3000), V(math.cos(a), math.sin(a), 0) * (1330 if i % 2 else 1220) + V(0, 0, 3000)], [30, 3], (0, 0, 1), 6) for i, a in enumerate(np.linspace(0, 2 * PI, 25)[:-1])]
        for ex in SY:
            for ey in SY: x, y = ex * 480, ey * 480; [tornio(p, MARMO, [(.1, 0), (r, 0), (r, h), (.1, h)], c=(x, y, z), seg=28, onda=(lambda q: 1 + .05 * math.cos(q * 14)) if h > 500 else None) for r, z, h in ((150, 310, 90), (112, 400, 1460), (165, 1850, 110))]; tornio(p, ORO, [(100, 0), (140, 0), (140, 40), (100, 40)], c=(x, y, 440), seg=28)
        [cuscino(p, MARMO, V(900 + k * 42, 0, 315 - k * 34), (46, 1000, 60), exp=8, n=3) for k in range(9)]; ball(p, LUCE, V(0, 0, 1200), (60, 60, 140), seg=16, ring=10)
    posa("tempio", lambda: P3(f), t, M, s); lampada(tuple(V(*t) + V(0, 0, 26 * s)), (1, .88, .66), 24000)


def soglia(la):
    """L'officina: un anello in piedi pieno di luce; i mezzi prendono forma e ne escono."""
    def f(p):
        r = la * 25; c = V(0, 0, r * .92); R_ = Ry(90); q = Pezzo(); tornio(q, MARMO, [(r, -130), (r + 130, -130), (r + 190, 0), (r + 130, 130), (r, 130)], seg=80); [tornio(q, ORO, [(r - 10, z - 20), (r + 60, z - 20), (r + 60, z + 20), (r - 10, z + 20)], seg=80) for z in (-140, 140)]; tornio(q, VELO, [(.1, -6), (r - 4, -6), (r - 4, 6), (.1, 6)], seg=60)
        for i in range(24): a = i * PI / 12; ball(q, ORO, (math.cos(a) * (r + 150), math.sin(a) * (r + 150), 70), (46, 46, 90), seg=10, ring=6)
        p.join(q, R=R_, t=c); [cuscino(p, MARMO, V(0, e * (r * .92), 160), (620, 420, 330), exp=7, n=6) for e in SY]; [cuscino(p, ORO, V(0, e * (r * .92), 335), (660, 460, 40), exp=7, n=4) for e in SY]
        for k in range(6): cuscino(p, MARMO, V(260 + k * 90, 0, 60 - k * 9), (100, la * 44, 70 - k * 8), exp=12, n=4)
        for e in SY:
            for i in range(7): g = math.radians(20 + 62 * i / 6); o = c + V(-30, e * (r + 120) * math.cos(math.radians(30)), (r + 120) * .5); loft(p, MARMO, [o, o + V(-60, e * math.cos(g), 0) * V(1, r * .45, 0) + V(0, 0, math.sin(g) * r * .5), o + V(-120, e * math.cos(g) * r, math.sin(g) * r * 1.05)], [(20, 60), (18, 90), (6, 14)], (1, 0, 0), 10)
    return lambda: P3(f)


def slitta(p):
    cuscino(p, MARMO, V(0, 0, 130), (560, 230, 110), exp=3.2, n=12); cuscino(p, ORO, V(-20, 0, 95), (600, 250, 30), exp=4, n=8); ball(p, VELO, V(60, 0, 190), (120, 70, 60), seg=16, ring=8); cyl(p, ORO, V(140, 0, 190), V(400, 0, 200), 16, seg=10)
    for e in SY: [loft(p, MARMO, [V(-60 - k * 60, e * 100, 140), V(-140 - k * 70, e * 230, 210 + k * 30), V(-280 - k * 60, e * 330, 250 + k * 50)], [(8, 40), (8, 44), (3, 8)], (0, 0, 1), 8) for k in range(3)]; ball(p, LUCE, V(-260, e * 70, 110), (40, 24, 24), seg=10, ring=6)


def disco(R, h, seme=1, scale=(0,)):
    """Un gradone tondo di marmo: archi pieni di luce, cornice d'oro, balaustra."""
    def f(p):
        r = R * 50; H = h * 50; tornio(p, MARMO, [(.1, 0), (r + 90, 0), (r + 90, 60), (r, 110), (r, H - 130), (r + 90, H - 90), (r + 90, H), (.1, H)], seg=120); tornio(p, ORO, [(r + 70, H - 60), (r + 104, H - 60), (r + 104, H - 20), (r + 70, H - 20)], seg=120); tornio(p, STR, [(r * .3, H), (r + 20, H), (r + 20, H + 7), (r * .3, H + 7)], seg=120)
        n = int(r * 6.283 / 300)
        for i in range(n):
            a = 360 * i / n; M = Rz(a); cuscino(p, MARMO, Rz(a + 180 / n) @ V(r + 26, 0, H * .5), (110, 70, H - 190), R=Rz(a + 180 / n), exp=5, n=5); box(p, VELO if (i * 7 + seme) % 5 else CIELO, M @ V(r + 4, 0, H * .46), (16, 110, H * .46), R=M, bev=4); ball(p, VELO, M @ V(r, 0, H * .69), (12, 55, 55), R=M, seg=14, ring=8); cyl(p, MARMO, M @ V(r + 60, 0, H), M @ V(r + 60, 0, H + 55), 12, seg=8)
        tornio(p, MARMO, [(r + 44, H + 50), (r + 78, H + 50), (r + 78, H + 66), (r + 44, H + 66)], seg=120)
        for g in scale: M = Rz(g); [cuscino(p, MARMO, M @ V(r + 90 + (H / 34 - k) * 40, 0, (k + .5) * 34), (60, 620, 36), R=M, exp=9, n=3) for k in range(int(H / 34))]
    return lambda: P3(f)


def cuore(t, s=1.0):
    """Il cuore: l'anima di luce fra gli anelli che girano."""
    solo(lambda: P3(lambda p: (ball(p, LUCE, (0, 0, 0), 380 * s, seg=40, ring=24), ball(p, VELO, (0, 0, 0), (460 * s, 460 * s, 460 * s), seg=12, ring=7))), t); lampada(t, (1, .88, .66), 90000 * s * s)
    for r, R in ((15, Rz(20) @ Ry(66)), (19, Rz(140) @ Ry(48)), (23, Rz(80) @ Ry(20))): solo(anellone(r * s, 150 * s, 55 * s), t, R)


def case_in_giro(r0, z, g0=(), larg=12.0, k=.34, tipi=(0, 1, 2, 3), passo=15.5):
    n = int(r0 * 6.283 / passo)
    for i in range(n):
        a = i * 360 / n
        if any(abs((a - g + 180) % 360 - 180) < larg * 57.3 / r0 for g in g0): continue
        casa("1_%d" % r_.choice(tipi), tuple(Rz(a) @ V(r0, 0, z)), a, k * r_.uniform(.9, 1.12))


def idea_A():
    """La corona sospesa: il grande anello resta in aria, retto dalle ali e dalle catene; sotto, la citta' di marmo; case-campana appese al cielo."""
    solo(disco(118, 6, 1, (0, 90, 180, 270))); solo(disco(78, 9, 2, (0, 90, 180, 270)), (0, 0, 6)); solo(disco(42, 10, 3, (0, 180)), (0, 0, 15)); G = (0, 90, 180, 270)
    case_in_giro(108, 6, G); case_in_giro(92, 6, G); case_in_giro(68, 15, G); case_in_giro(54, 15, G); case_in_giro(33, 25, (0, 180), 9)
    Z = 118; R0 = 112; solo(anellone(R0, 1050, 420, raggi=0), (0, 0, Z)); solo(anellone(R0 - 24, 420, 160), (0, 0, Z + 4), Ry(9)); cuore((0, 0, Z - 8), 1.5)
    solo(lambda: P3(lambda p: (loft(p, VELO, [V(0, 0, 25) * 50, V(0, 0, Z - 34) * 50], [150, 60], (1, 0, 0), 20), [tornio(p, ORO, [(170, 0), (260, 0), (260, 50), (170, 50)], c=(0, 0, z * 50), seg=32) for z in (30, 45, 60, 75)])))
    for i in range(10):
        a = i * 36 + 18; q = Rz(a) @ V(R0 - (4 if i % 2 else -2), 0, 0); L = (26, 40, 33)[i % 3]; catena_(tuple(q + V(0, 0, Z - 10)), tuple(q + V(0, 0, Z - 10 - L))); s = .72; [kit("B_Casa%s" % ("_Porta" if k == 0 else ""), (q[0], q[1], Z - 10 - L - 22 * s), Rz(a + 60 * k), s) for k in range(6)]; kit("Cima", (q[0], q[1], Z - 10 - L - 22 * s + CAMP["Casa"][0] * s), Rz(a), s); lampada((q[0], q[1], Z - 16 - L), (1, .86, .62), 5000)
    for a in (38, 142, 218, 322): ala(tuple(Rz(a) @ V(R0 + 8, 0, Z)), Rz(a) @ np.array([[0, 1.0, 0], [-1.0, 0, 0], [0, 0, 1]]), 104, 9, 66, -4)
    for a in (0, 90, 180, 270): solo(lambda: P3(lambda p: (loft(p, MARMO, [V(0, 0, 0), V(0, 0, (Z - 10) * 25), V(0, 0, (Z - 10) * 50)], [(420, 300), (230, 170), (380, 280)], (1, 0, 0), 20, exp=4), [cuscino(p, ORO, V(0, 0, z * 50), (900 if z in (2, Z - 12) else 640, 700 if z in (2, Z - 12) else 460, 70), exp=5, n=6) for z in (2, 28, 54, 80, Z - 12)], [box(p, VELO, (228, 0, z * 50), (30, 90, 560), bev=6) for z in (15, 41, 67, 93)])), tuple(Rz(a + 45) @ V(R0, 0, 0)), Rz(a + 45))
    [tempio(tuple(Rz(a) @ V(140, 0, 0)), a, .62) for a in (-28, 28, 90)]; posa("soglia", soglia(30), (134, 0, 0), E3, 1.0); posa("soglia2", soglia(18), tuple(Rz(62) @ V(134, 0, 0)), Rz(62)); lampada((144, 0, 14), (1, .9, .7), 30000)
    for i in range(12): posa("slitta", lambda: P3(slitta), (158 + (i // 2) * 12, -6 if i % 2 else 6, 1), Rz(r_.uniform(-6, 6)), .66)
    [gente(x, y, .2, 26, 11) for x, y in ((160, 24), (150, 70), (184, -26))]; rovine(330, occhio=(24, 0))
    segno(1, tuple(Rz(28) @ V(140, 0, 46))); segno(2, (134, 0, 34)); segno(3, (190, 10, 5)); segno(4, (0, 0, Z + 26)); segno(5, tuple(Rz(18) @ V(108, 0, 34)))
    scena("O_A", (10, 4, 62), 455, 24, 11, 27)


def catena_(a, b): 
    L = np.linalg.norm(V(*b) - V(*a)); n = max(1, round(L / 3)); R = lungo(a, b); [kit("Catena", tuple(V(*a) + (V(*b) - V(*a)) * i / n), R, (.8, .8, L / n / 4)) for i in range(n)]


def idea_B():
    """L'anfiteatro: gli anelli dell'incrociatore si posano uno sull'altro a gradoni; in cima l'angelo che regge l'aureola."""
    G = (0, 120, 240); z = 0; livelli = ((158, 15), (128, 15), (98, 15), (68, 14))
    for i, (r, h) in enumerate(livelli):
        solo(disco(r - 4, h, i, G), (0, 0, z)); solo(anellone(r, h * 34, 130), (0, 0, z + h * .5)); z += h; r1 = livelli[i + 1][0] if i < 3 else 30; case_in_giro(r - 10, z, G, 13); r - r1 > 26 and case_in_giro(r - 22, z, G, 13)
    casa("1_P", (0, 0, z), 0, .62); lampada((30, 0, z + 20), (1, .88, .66), 50000)
    for a in G: posa("soglia", soglia(26), tuple(Rz(a + 30) @ V(162, 0, 0)), Rz(a + 30)); lampada(tuple(Rz(a + 30) @ V(172, 0, 12)), (1, .9, .7), 26000)
    [tempio(tuple(Rz(a) @ V(184, 0, 0)), a, .66) for a in (62, -34, 160, 260)]
    for a in (75, 105, 195, 225, 315, 345): ala(tuple(Rz(a) @ V(150, 0, 12)), Rz(a) @ np.array([[0, 1.0, 0], [-1.0, 0, 0], [0, 0, 1]]), 62, 8, 60, 14)
    for i in range(12): posa("slitta", lambda: P3(slitta), tuple(Rz(30) @ V(186 + (i // 2) * 12, -6 if i % 2 else 6, 1)), Rz(30 + r_.uniform(-6, 6)), .66)
    [gente(x, y, .2, 26, 11) for x, y in ((200, 60), (196, 0), (160, 120))]; rovine(360, occhio=(14, 0))
    segno(1, tuple(Rz(62) @ V(184, 0, 48))); segno(2, tuple(Rz(30) @ V(162, 0, 30))); segno(3, tuple(Rz(30) @ V(220, 6, 6))); segno(4, (0, 0, z + 84)); segno(5, tuple(Rz(-14) @ V(118, 0, 44)))
    scena("O_B", (14, 4, 48), 430, 14, 17, 28)


def idea_C():
    """Il fiore di ali: l'incrociatore atterra e apre sei ali a terra come petali; ogni ala e' un quartiere; in mezzo gli anelli attorno all'anima."""
    solo(disco(56, 8, 1, (30, 90, 150, 210, 270, 330))); solo(disco(34, 8, 2, (30, 210)), (0, 0, 8)); case_in_giro(46, 8, (30, 90, 150, 210, 270, 330), 6)
    for i in range(6):
        a = i * 60 + 30; M = Rz(a); Q = M @ Ry(-7)
        def petalo(p):
            n = 60; xs = np.linspace(0, 1, n); path = [V((50 + 130 * x) * 50, 0, (6 + 9 * math.sin(x * 3.0)) * 50) for x in xs]; loft(p, MARMO, path, [((3.2 * 50 * (1 - .6 * x)), 50 * 30 * math.sin(min(1, .30 + x * 1.15) * PI * .5) * (1 - .72 * max(0, x - .62) / .38)) for x in xs], (0, 0, 1), 40, exp=5)
            for e in SY: loft(p, ORO, [q + V(0, e * 50 * 30.4 * math.sin(min(1, .30 + x * 1.15) * PI * .5) * (1 - .72 * max(0, x - .62) / .38), 20) for q, x in zip(path, xs)], [70] * n, (0, 0, 1), 10)
            loft(p, ORO, [q + V(0, 0, 3.2 * 50 * (1 - .6 * x) - 10) for q, x in zip(path, xs)], [44] * n, (0, 0, 1), 8)
        posa("petalo", lambda: P3(petalo), (0, 0, 0), M)
        for u in range(5):
            for e in SY: x = 72 + u * 18; k = .36 - .02 * u; casa("1_%d" % r_.randrange(4), tuple(M @ V(x, e * (14.5 - 1.4 * u), 6 + 9 * math.sin((x - 50) / 130 * 3) + 2.4)), a + 90 * e, k)
        ala(tuple(M @ V(176, 0, 9)), M @ np.array([[0, 1.0, 0], [-1.0, 0, 0], [0, 0, 1]]) , 58, 8, 40, 6); ala(tuple(M @ V(176, 0, 9)), M @ np.array([[0, -1.0, 0], [-1.0, 0, 0], [0, 0, 1]]) @ np.diag([1, 1, 1]), 58, 8, 40, 6) if False else None
    for r, w, z, R in ((52, 520, 84, Ry(82)), (46, 420, 84, Rz(60) @ Ry(76)), (40, 340, 84, Rz(120) @ Ry(80)), (60, 560, 84, E3)): solo(anellone(r, w, w * .32), (0, 0, z), R)
    solo(lambda: P3(lambda p: (ball(p, LUCE, (0, 0, 0), 760, seg=48, ring=30),)), (0, 0, 84)); lampada((0, 0, 84), (1, .88, .66), 160000); solo(lambda: P3(lambda p: [loft(p, MARMO, [V(math.cos(a) * 1500, math.sin(a) * 1500, 0), V(math.cos(a) * 1050, math.sin(a) * 1050, 800), V(math.cos(a) * 1500, math.sin(a) * 1500, 1700)], [(170, 210), (120, 150), (150, 190)], (0, 0, 1), 16, exp=4) for a in np.linspace(0, 2 * PI, 7)[:-1]]), (0, 0, 8))
    for i in range(6):
        a = i * 60; k = i % 2
        if k: tempio(tuple(Rz(a) @ V(92, 0, 0)), a, .66)
        else: posa("soglia", soglia(26), tuple(Rz(a) @ V(78, 0, 0)), Rz(a)); lampada(tuple(Rz(a) @ V(88, 0, 12)), (1, .9, .7), 26000)
    for i in range(12): posa("slitta", lambda: P3(slitta), (104 + (i // 2) * 13, -6 if i % 2 else 6, 1), Rz(r_.uniform(-6, 6)), .66)
    [gente(x, y, .2, 26, 11) for x, y in ((110, 26), (120, -24), (70, 90))]; rovine(360, occhio=(4, 0))
    segno(1, tuple(Rz(60) @ V(92, 0, 46))); segno(2, (78, 0, 30)); segno(3, (160, 0, 6)); segno(4, (0, 0, 144)); segno(5, tuple(Rz(-30) @ V(110, 0, 36)))
    scena("O_C", (10, 0, 44), 410, 4, 22, 28)

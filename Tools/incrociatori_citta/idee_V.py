# FNORD: chitina, carne, resina, acido verde
SCURA = Mat((.030, .036, .020), .24, .22, edge=(.12, .135, .065), var=.45)


def corazza(prof, L, W, H, seme=1, anelli=11, t0=0, t1=1, fessure=True, acu=True):
    """Un corpo d'insetto lungo x: piastre che si accavallano, creste, fessure accese. prof(u) = quanto e' largo (0..1). Misure in blocchi."""
    def f(p):
        q = random.Random(seme); Lx = L * 50
        for i in range(anelli):
            u0, u1 = t0 + (t1 - t0) * i / anelli, t0 + (t1 - t0) * (i + 1.28) / anelli; us = np.linspace(u0, min(u1, 1), 14); k = np.linspace(0, 1, 14); gonfia = 1 + .065 * np.sin(k * PI * .55) + .02; r = np.array([prof(min(1, u)) for u in us]) * gonfia; r[-1] *= .985
            loft(p, (CHIT, SCURA, CHIT2)[(i * 2) % 3], [V((u - .5) * Lx, 0, 0) for u in us], [(H * 50 * a, W * 50 * a) for a in r], (0, 0, 1), 56, exp=2.3, disp=lambda t, th, i=i: 1 + .022 * np.cos(th * 14 + i) + .05 * np.exp(-((np.angle(np.exp(1j * th))) / .16) ** 2))
            a = prof(min(1, u0 + .002))
            if fessure: loft(p, ACIDO if i % 3 == 1 else MEMB, [V((u0 - .5) * Lx + x, 0, 0) for x in (-30, 30)], [(H * 50 * a * 1.012, W * 50 * a * 1.012)] * 2, (0, 0, 1), 56, exp=2.3)
            if acu:
                for j in range(9): th = (j - 4) * .30; um = (u0 + u1) / 2; a = prof(min(1, um)) * 1.06; o = V((um - .5) * Lx, math.sin(th) * W * 50 * a, math.cos(th) * H * 50 * a); n = unit(V(-.7, math.sin(th), math.cos(th))); l = q.uniform(160, 420); loft(p, OSSO if j % 2 else CHIT2, [o - n * 40, o + n * l * .5, o + n * l + V(-l * .3, 0, 0)], [60, 34, 3], (1, 0, 0), 8)
                for e in SY: [(ball(p, BRUNA, V(((u0 + (u1 - u0) * v) - .5) * Lx, e * W * 50 * prof(min(1, u0 + (u1 - u0) * v)) * 1.05, z), (70, 34, 70), seg=12, ring=7), ball(p, MEMB, V(((u0 + (u1 - u0) * v) - .5) * Lx, e * (W * 50 * prof(min(1, u0 + (u1 - u0) * v)) * 1.05 + 16), z), (44, 30, 44), seg=10, ring=6)) for v in (.3, .7) for z in (-120, 120)]
    return lambda: P3(f)


def zampa_v(P, r0=9.0, seme=1):
    """Una zampa d'insetto: tre segmenti di chitina, giunti di carne, spine e artiglio. P in blocchi: anca, ginocchio, caviglia, punta."""
    def f(p):
        q = random.Random(seme); K = [V(*x) * 50 for x in P]
        for i in range(3):
            a, b = K[i], K[i + 1]; d = unit(b - a); l = np.linalg.norm(b - a); r = r0 * 50 * (1, .78, .52)[i]; ref = V(0, 0, 1) if abs(d[2]) < .8 else V(1, 0, 0); m = (CHIT, SCURA, CHIT2)[i]
            loft(p, m, [a + d * l * t for t in (0, .06, .22, .55, .85, 1)], [(r * k, r * k * .82) for k in (.55, .92, 1.08, .86, .70, .5)], tuple(ref), 24, exp=2.6, disp=lambda t, th: 1 + .035 * np.cos(th * 7)); ball(p, CARNE, a, r * .92, seg=20, ring=12); tornio(p, MEMB, [(r * .86, -r * .10), (r * .97, 0), (r * .86, r * .10)], c=a, seg=20) if i else None
            s = np.cross(d, V(0, 0, 1)); s = unit(s) if np.linalg.norm(s) > .1 else V(0, 1, 0); up = np.cross(s, d) * (1 if np.cross(s, d)[2] > 0 else -1)
            for k in range(7): o = a + d * l * (.12 + k * .12); loft(p, OSSO, [o + up * r * .6, o + up * r * 1.25 + d * r * .2, o + up * r * (1.7 + .5 * q.random()) + d * r * .7], [r * .20, r * .12, 3], tuple(s), 8)
            for e in SY: [ball(p, MEMB, a + d * l * t + s * e * r * (.96 - .4 * t) + up * r * .05, (r * .16, r * .16, r * .16), seg=10, ring=6) for t in (.2, .32, .44, .56, .68)]
        b = K[3]; [loft(p, CHIT2, [b + V(0, 0, 60), b + V(math.cos(g) * r0 * 45, math.sin(g) * r0 * 45, 160), b + V(math.cos(g) * r0 * 90, math.sin(g) * r0 * 90, -40)], [r0 * 20, r0 * 14, 6], (0, 0, 1), 10) for g in np.linspace(0, 2 * PI, 6)[:-1]]
    return lambda: P3(f)


def nido(t, g=0.0, s=1.0):
    """La caserma: il nido con la regina madre che si vede fra le costole."""
    M = Rz(g)
    def f(p):
        ball(p, CARNE, V(0, 0, 120), (900, 900, 520), seg=60, ring=30, disp=lambda q: 1 + .06 * math.sin(math.atan2(q[1], q[0]) * 11) + .03 * math.sin(q[2] * 14)); ball(p, MEMB, V(0, 0, 430), (520, 520, 330), seg=30, ring=16)
        for i in range(12): a = i * PI / 6; d = V(math.cos(a), math.sin(a), 0); i and loft(p, OSSO, [d * 1050, d * 1130 + V(0, 0, 500), d * 760 + V(0, 0, 1050), d * 200 + V(0, 0, 1250)], [(110, 80), (120, 80), (90, 60), (30, 20)], (0, 0, 1), 12)
        tube(p, PALLIDA_, [V(-650, 0, 620), V(-200, 0, 900), V(300, 0, 780), V(560, 0, 560)], 260, 130, seg=24, ridges=9, depth=.2); ball(p, CHIT, V(640, 0, 640), (190, 150, 150), seg=22, ring=14); [ball(p, ACIDO, V(740, e * 70, 690), (50, 36, 40), seg=12, ring=7) for e in SY]; [loft(p, CHIT2, [V(780, e * 60, 580), V(960, e * 130, 540), V(1040, e * 30, 480)], [40, 30, 4], (0, 0, 1), 10) for e in SY]
        q = random.Random(4)
        for i in range(34): a = q.uniform(0, 6.28); r = q.uniform(980, 1500); h = q.uniform(90, 170); ball(p, MEMB if i % 3 else ACIDO, V(math.cos(a) * r, math.sin(a) * r, h * .7), (h * .62, h * .62, h), seg=14, ring=9); tornio(p, CARNE, [(h * .4, 0), (h * .9, 0), (h * .72, h * .35), (h * .5, h * .5)], c=(math.cos(a) * r, math.sin(a) * r, 0), seg=14)
    posa("nido", lambda: P3(f), t, M, s); lampada(tuple(V(*t) + V(0, 0, 16 * s)), (.55, 1, .25), 16000)
PALLIDA_ = Mat((.23, .15, .10), .30, 0, edge=(.36, .25, .17), var=.4)


def crisalide(p):
    """L'officina: il mezzo cresce dentro la crisalide, che poi si spacca."""
    tornio(p, CARNE, [(.1, 0), (520, 0), (420, 120), (260, 260), (.1, 280)], seg=32, onda=lambda a: 1 + .14 * math.cos(a * 7)); loft(p, MEMB, [V(0, 0, z) for z in (150, 320, 620, 950, 1180, 1300)], [(160, 160), (330, 300), (430, 390), (380, 340), (200, 180), (40, 40)], (1, 0, 0), 32, disp=lambda t, th: 1 + .05 * np.cos(th * 9 + t * 5))
    for i in range(9): a = i * 2 * PI / 9; d = V(math.cos(a), math.sin(a) * .92, 0); loft(p, SCURA if i % 2 else BRUNA, [d * 330 + V(0, 0, 60), d * 455 + V(0, 0, 600), d * 400 + V(0, 0, 960), V(0, 0, 1360)], [(46, 34), (52, 36), (40, 28), (20, 16)], (0, 0, 1), 10)
    for z in (420, 700, 960): tornio(p, BRUNA, [(395 - abs(z - 660) * .35, -22), (470 - abs(z - 660) * .35, -22), (470 - abs(z - 660) * .35, 22), (395 - abs(z - 660) * .35, 22)], c=(0, 0, z), seg=32)
    tube(p, RESINA, [V(0, 0, 1330), V(60, 0, 1650), V(-160, 0, 1900)], 60, 20, seg=10)


def granchio(p):
    ball(p, CHIT, V(0, 0, 210), (290, 220, 110), seg=30, ring=16, disp=lambda q: 1 + .05 * math.sin(q[0] * 14)); ball(p, SCURA, V(-60, 0, 260), (200, 150, 90), seg=22, ring=12); [ball(p, ACIDO, V(250, e * 60, 230), (30, 26, 24), seg=10, ring=6) for e in SY]; loft(p, CARNE, [V(-40, 0, 320), V(180, 0, 400), V(420, 0, 380)], [60, 44, 26], (0, 0, 1), 12)
    for e in SY: [loft(p, CHIT2, [V(x, e * 170, 210), V(x * 1.4, e * 380, 330), V(x * 1.7, e * 520, 0)], [40, 34, 6], (1, 0, 0), 10) for x in (-170, -50, 70)]; loft(p, CHIT, [V(200, e * 170, 200), V(420, e * 260, 230), V(600, e * 130, 180)], [(50, 40), (90, 56), (8, 8)], (0, 0, 1), 12)


def coni(cx, cy, r, z, n, seme=1, k=.34, rmin=0, quota=None):
    q = random.Random(seme); fatte = []
    for _ in range(n * 30):
        a, d = q.uniform(0, 6.283), rmin + (r - rmin) * math.sqrt(q.random()); x, y = cx + math.cos(a) * d, cy + math.sin(a) * d
        if len(fatte) >= n: break
        if any(math.hypot(x - u, y - v) < 9.5 for u, v in fatte): continue
        h = z if quota is None else quota(x, y)
        if h is None: continue
        fatte.append((x, y)); casa("2_%d" % q.randrange(4), (x, y, h), q.uniform(0, 360), k * q.uniform(.85, 1.2))


def bava(R0, n=26, seme=1):
    """Le radici di resina che prendono la terra attorno."""
    def f(p):
        q = random.Random(seme)
        for i in range(n):
            a = i * 2 * PI / n + q.uniform(-.1, .1); L = q.uniform(.25, .6) * R0; pts = [V(math.cos(a + q.uniform(-.1, .1) * k) * (R0 + L * k / 4), math.sin(a + q.uniform(-.1, .1) * k) * (R0 + L * k / 4), 1.5 - k * .5) * 50 for k in range(5)]; tube(p, RESINA if i % 3 else CARNE, pts, q.uniform(110, 220), 20, seg=10)
            i % 2 and ball(p, MEMB, pts[2] + V(0, 0, 60), (70, 70, 90), seg=12, ring=7)
    return lambda: P3(f)


def idea_A():
    """Il ragno accovacciato: si siede sulle zampe; la citta' di coni gli cresce sul dorso, la testa e' la porta, sotto la pancia il nido."""
    pa = lambda u: max(.05, math.sin(max(.03, min(.97, u)) * PI) ** .62); C1, C2, C3 = V(-78, 0, 62), V(34, 0, 50), V(92, 0, 40)
    solo(corazza(pa, 190, 70, 56, 1, 11), tuple(C1)); solo(corazza(pa, 104, 46, 34, 2, 7), tuple(C2)); solo(corazza(pa, 66, 32, 26, 3, 5, acu=False), tuple(C3), Ry(14))
    def testa(p):
        [ball(p, ACIDO, V(26 * 50 - abs(y) * .4, y, z), r, seg=20, ring=12) for y, z, r in ((-330, 420, 170), (330, 420, 170), (-700, 520, 110), (700, 520, 110), (-150, 760, 95), (150, 760, 95))]
        for e in SY: loft(p, CHIT, [V(1100, e * 700, -200), V(2000, e * 1150, -420), V(2650, e * 700, -900), V(2750, e * 260, -1250)], [(300, 260), (330, 250), (230, 170), (20, 20)], (0, 0, 1), 20, exp=2.6); [loft(p, OSSO, [V(2050 + k * 190, e * (1000 - k * 190), -560 - k * 130), V(2100 + k * 170, e * (700 - k * 160), -640 - k * 130)], [60, 6], (0, 0, 1), 8) for k in range(4)]
    solo(lambda: P3(testa), tuple(C3)); lampada((C3[0] + 34, 0, 30), (.55, 1, .25), 40000)
    solo(lambda: P3(lambda p: (ball(p, ACIDO, V(0, 0, 0), (900, 900, 700), seg=30, ring=18), [tube(p, CARNE, [V(math.cos(a) * 500, math.sin(a) * 500, 600), V(math.cos(a) * 1200, math.sin(a) * 1200, -200), V(math.cos(a) * 900, math.sin(a) * 900, -1400)], 150, 60, seg=12) for a in np.linspace(0, 6.28, 10)[:-1]])), (-60, 0, 14)); lampada((-60, 0, 10), (.5, 1, .2), 60000)
    for i, (x, g, L) in enumerate(((66, 28, 128), (44, 62, 122), (18, 104, 128), (-6, 142, 160))):
        for e in SY: d = Rz(e * g) @ V(1, 0, 0); o = V(x, e * 34, 48); solo(zampa_v([o, o + d * L * .40 + V(0, 0, 66), o + d * L * .86 + V(0, 0, 10), o + d * L * 1.05 + V(0, 0, -48)], 10.5, i))
    def dorso(x, y):
        u = (x - C1[0]) / 190 + .5
        if not .08 < u < .92: return None
        a = pa(u) * 1.04; v = abs(y) / (70 * a); return None if v > .72 else C1[2] + 56 * a * (1 - v ** 2.3) ** (1 / 2.3) - 2.5
    for r, n, k in ((64, 74, .34),): coni(C1[0], 0, 92, 0, 96, 3, .36, quota=dorso)
    q = dorso(-84, 0); casa("2_P", (-84, 0, q - 3), 0, .42)
    [nido(tuple(Rz(a) @ V(d, 0, 0)), a, .62) for a, d in ((44, 128), (-46, 130), (80, 96))]; [posa("cris", lambda: P3(crisalide), (x, y, 0), Rz(x * 7), 1.0) for x, y in ((150, 40), (160, 60), (146, 76), (150, -42), (166, -60), (128, 96))]
    for i in range(12): posa("granchio", lambda: P3(granchio), (158 + (i // 2) * 12, -7 if i % 2 else 7, .2), Rz(r_.uniform(-14, 14)), .72)
    coni(20, 0, 210, 0, 50, 8, .32, 172); [gente(x, y, .2, 24, 11) for x, y in ((170, 24), (110, 60), (180, -24))]; solo(bava(96)); rovine(340, occhio=(32, 0))
    segno(1, tuple(Rz(44) @ V(128, 0, 28))); segno(2, (160, 60, 34)); segno(3, (190, 8, 5)); segno(4, (-84, 0, q + 48)); segno(5, (-30, 38, 116))
    scena("V_A", (20, 4, 46), 372, 32, 13, 28, cielo=((.036, .044, .046), (.080, .090, .082)))


def idea_B():
    """La muta: lo scafo si spacca sul dorso come una crisalide e ne esce la citta'; i due gusci restano ai lati come mura."""
    L = 330
    def guscio(p):
        n = 90
        for i in range(13):
            u0, u1 = i / 13, min(1, (i + 1.25) / 13); us = np.linspace(u0, u1, 10); r = np.array([max(.10, math.sin(max(.02, min(.98, u)) * PI) ** .5) for u in us]) * (1 + .05 * np.sin(np.linspace(0, 1, 10) * PI * .6)); A = np.radians(np.linspace(-62, 74, 60)); X = (us - .5) * L * 50
            P = np.stack([np.broadcast_to(X[None], (60, 10)), np.cos(A)[:, None] * r[None] * 62 * 50, np.sin(A)[:, None] * r[None] * 66 * 50], -1); N = np.stack([P[..., 0] * 0, np.broadcast_to(np.cos(A)[:, None], (60, 10)), np.broadcast_to(np.sin(A)[:, None], (60, 10))], -1); m = (CHIT, SCURA, CHIT2)[(i * 2) % 3]; vs = np.concatenate([(P + N * 40).reshape(-1, 3), (P - N * 160).reshape(-1, 3)]); I = np.arange(600).reshape(60, 10); J = I + 600; F = [(I[a, b], I[a, b + 1], I[a + 1, b + 1], I[a + 1, b]) for a in range(59) for b in range(9)] + [(J[a, b], J[a + 1, b], J[a + 1, b + 1], J[a, b + 1]) for a in range(59) for b in range(9)]
            F += [(I[a, 0], I[a + 1, 0], J[a + 1, 0], J[a, 0]) for a in range(59)] + [(I[a, 9], J[a, 9], J[a + 1, 9], I[a + 1, 9]) for a in range(59)] + [(I[0, b], J[0, b], J[0, b + 1], I[0, b + 1]) for b in range(9)] + [(I[59, b], I[59, b + 1], J[59, b + 1], J[59, b]) for b in range(9)]; p.add(vs, F, m, np.clip(.85 + .3 * rum(vs, .004, i), .5, 1.3))
            rr = r[5]
            for a in np.radians((-40, -20, 0, 20, 40, 60)): o = V(X[5], math.cos(a) * rr * 63.5 * 50, math.sin(a) * rr * 67 * 50); d = unit(V(-.5, math.cos(a), math.sin(a))); loft(p, OSSO, [o - d * 60, o + d * 220, o + d * 520 + V(-160, 0, 0)], [80, 46, 4], (1, 0, 0), 8); ball(p, MEMB, o + V(260, 0, 0), (90, 60, 90), seg=12, ring=7)
            loft(p, OSSO, [V(X[4], math.cos(a) * r[4] * 57 * 50, math.sin(a) * r[4] * 61 * 50) for a in np.radians(np.linspace(-60, 78, 14))], [(90, 60)] * 14, (1, 0, 0), 10); a = math.radians(76); loft(p, ACIDO, [V(x, math.cos(a) * k * 62 * 50, math.sin(a) * k * 66 * 50) for x, k in zip(X, r)], [17] * 10, (0, 0, 1), 8)
    for e in SY: posa("guscio", lambda: P3(guscio), (0, e * 22, 40), np.array([[1.0, 0, 0], [0, math.cos(e * .0), 0], [0, 0, 1]]) @ (np.diag([1, 1, 1.0]) if e > 0 else np.diag([-1.0, -1.0, 1.0])) @ np.array([[1, 0, 0], [0, math.cos(-.34), -math.sin(-.34)], [0, math.sin(-.34), math.cos(-.34)]]))
    def colle(x, y): u = (x / (L * .5)) ** 2 + (y / 50) ** 2; return None if u > 1 else 2 + 52 * (1 - u) ** .8
    def monte(p):
        g = np.linspace(-1, 1, 90); X, Y = np.meshgrid(g * L * .5, g * 52, indexing='ij'); u = np.clip((X / (L * .5)) ** 2 + (Y / 52) ** 2, 0, 1); Q = np.stack([X, Y, X * 0], -1); Z = 52 * (1 - u) ** .8 + rum(Q, .10, 3) * 2.2 + rum(Q, .3, 5) * .8 - 1; I = np.arange(8100).reshape(90, 90); p.add(np.stack([X, Y, Z], -1).reshape(-1, 3) * 50, [(I[a, b], I[a + 1, b], I[a + 1, b + 1], I[a, b + 1]) for a in range(89) for b in range(89)], BRUNA, np.clip(.8 + rum(Q.reshape(-1, 3), .12, 9) * .7, .3, 1.6))
        [tube(p, MEMB, [V(x, y, colle(x, y) or 0) * 50 for x, y in ((x0, y0), (x0 + 20, y0 * .8 + 6), (x0 + 44, y0 * .6 - 4), (x0 + 70, y0))], 26, 12, seg=8) for x0, y0 in ((-120, 14), (-90, -20), (-20, 24), (10, -26), (50, 10), (-60, 30))]
    solo(lambda: P3(monte)); coni(0, 0, 1, 0, 0)
    q = random.Random(4); fatte = []
    for _ in range(3000):
        x, y = q.uniform(-150, 140), q.uniform(-40, 40); h = colle(x, y)
        if h is None or h < 8 or math.hypot(x + 30, y) < 25 or any(math.hypot(x - a, y - b) < 9.8 for a, b in fatte): continue
        fatte.append((x, y)); casa("2_%d" % q.randrange(4), (x, y, h - 2), q.uniform(0, 360), .36 * q.uniform(.85, 1.2))
    casa("2_P", (-30, 0, 48), 0, .56); kit("Fauci", (118, 0, 0), s=1.5); posa("gola", lambda: P3(lambda p: (ball(p, CARNE, V(-500, 0, 500), (1500, 1700, 1300), seg=40, ring=24, disp=lambda q: 1 + .05 * math.sin(q[1] * 17)), ball(p, ACIDO, V(700, 0, 420), (340, 760, 560), seg=24, ring=14))), (140, 0, 0)); lampada((166, 0, 12), (.55, 1, .25), 50000)
    for k in range(6):
        for e in SY: x = -110 + k * 44; o = V(x, e * 60, 26); solo(zampa_v([o, o + V(4, e * 40, 34), o + V(8, e * 74, -8), o + V(8, e * 84, -26)], 6.5, k))
    [nido((x, e * 122, 0), 90 * e, .62) for x, e in ((112, 1), (66, 1), (112, -1), (-20, 1))]; [posa("cris", lambda: P3(crisalide), (x, y, 0), Rz(x * 7), 1.0) for x, y in ((178, 34), (192, 48), (172, 56), (180, -36), (196, -50), (206, 34))]
    for i in range(12): posa("granchio", lambda: P3(granchio), (180 + (i // 2) * 12, -7 if i % 2 else 7, .2), Rz(r_.uniform(-14, 14)), .72)
    [gente(x, y, .2, 24, 11) for x, y in ((196, 22), (110, 100), (60, 104))]; solo(bava(120, 30)); rovine(350, occhio=(36, 0))
    segno(1, (112, 122, 26)); segno(2, (192, 48, 34)); segno(3, (214, 8, 5)); segno(4, (-30, 0, 118)); segno(5, (60, 20, 66))
    scena("V_B", (46, 8, 22), 455, 40, 29, 28, cielo=((.036, .044, .046), (.080, .090, .082)))


def idea_C():
    """L'alveare in piedi: la nave si pianta a testa in giu', la pancia sale come una torre di cellette; le zampe diventano strade."""
    H = 236; pb = lambda u: (.62 + .38 * math.sin(min(1, u * 1.5) * PI * .5)) * (1 - max(0, u - .55) ** 1.7 * 2.35); Q = np.array([[0, 0, -1.0], [0, 1, 0], [1, 0, 0]])
    solo(corazza(lambda u: max(.05, pb(u)), H, 50, 50, 3, 13, fessure=True), (0, 0, H / 2 + 4), Q)
    def celle(p):
        q = random.Random(6)
        for k in range(24):
            z = 14 + k * 8.0; u = (z - 4) / H; r = 50 * pb(u) * 1.075; n = int(r * 6.283 / 8.2)
            for i in range(n):
                a = (i + .5 * (k % 2)) * 2 * PI / n
                if q.random() < .34: continue
                M = Rz(math.degrees(a)); c = M @ V(r, 0, z) * 50; w = 150 * q.uniform(.7, 1.1); tornio(p, BRUNA, [(w * .72, -60), (w, -60), (w * 1.02, 60), (w * .80, 90), (w * .70, 40)], c=c, seg=6, R=M @ Ry(90)); tornio(p, MEMB if q.random() < .8 else ACIDO, [(.1, 0), (w * .74, 0), (w * .74, 14), (.1, 34)], c=c, seg=6, R=M @ Ry(90))
    solo(lambda: P3(celle)); z1 = H + 2
    solo(lambda: P3(lambda p: (ball(p, CARNE, V(0, 0, 0), (900, 900, 700), seg=40, ring=22, disp=lambda q: 1 + .06 * math.sin(math.atan2(q[1], q[0]) * 9)), ball(p, ACIDO, V(0, 0, 480), (430, 430, 420), seg=30, ring=18), [loft(p, CHIT, [V(math.cos(a) * 700, math.sin(a) * 700, 0), V(math.cos(a) * 1300, math.sin(a) * 1300, 900), V(math.cos(a) * 700, math.sin(a) * 700, 2100), V(math.cos(a) * 120, math.sin(a) * 120, 2700)], [(190, 150), (170, 130), (100, 80), (8, 8)], (0, 0, 1), 14) for a in np.linspace(0, 6.283, 9)[:-1]])), (0, 0, z1 - 12)); lampada((0, 0, z1), (.5, 1, .2), 60000)
    for i in range(8): a = i * 45 + 22; d = Rz(a) @ V(1, 0, 0); solo(zampa_v([d * 40 + V(0, 0, 74), d * 92 + V(0, 0, 104), d * 150 + V(0, 0, 34), d * 178], 11, i))
    def colle(x, y): r = math.hypot(x, y); return None if r > 168 or r < 58 else max(0, 26 * (1 - (r - 50) / 84)) if r < 134 else 0
    def monte(p):
        t = np.linspace(0, 2 * PI, 140); r = np.linspace(40, 170, 44); T, R = np.meshgrid(t, r, indexing='ij'); X, Y = np.cos(T) * R, np.sin(T) * R; Q_ = np.stack([X, Y, X * 0], -1); Z = np.maximum(0, 26 * (1 - (R - 50) / 84)) + (rum(Q_, .09, 3) * 1.6 + rum(Q_, .3, 5) * .6) * np.clip((165 - R) / 20, 0, 1) - .4; I = np.arange(T.size).reshape(T.shape); p.add(np.stack([X, Y, Z], -1).reshape(-1, 3) * 50, [(I[a, b], I[a, b + 1], I[a + 1, b + 1], I[a + 1, b]) for a in range(139) for b in range(43)], BRUNA, np.clip(.8 + rum(Q_.reshape(-1, 3), .12, 9) * .7, .3, 1.6))
    solo(lambda: P3(monte)); q = random.Random(4); fatte = []
    for _ in range(5000):
        a, r = q.uniform(0, 360), q.uniform(60, 160); x, y = (Rz(a) @ V(r, 0, 0))[:2]
        if min(abs((a - g + 180) % 360 - 180) for g in (0, 120, 240)) < 1100 / r or any(math.hypot(x - u, y - v) < 9.8 for u, v in fatte): continue
        fatte.append((x, y)); casa("2_%d" % q.randrange(4), (x, y, colle(x, y) - 2), q.uniform(0, 360), .36 * q.uniform(.85, 1.2))
    for a in (0, 120, 240): kit("Fauci", tuple(Rz(a) @ V(6, 0, 0)), Rz(a), 1.3); lampada(tuple(Rz(a) @ V(68, 0, 14)), (.55, 1, .25), 40000)
    [nido(tuple(Rz(a) @ V(186, 0, 0)), a, .66) for a in (32, -30, 90, 150)]; [posa("cris", lambda: P3(crisalide), (x, y, 0), Rz(x * 7), 1.0) for x, y in ((150, 22), (166, 26), (182, 24), (150, -22), (166, -26), (182, -24), (134, 20), (134, -20))]
    for i in range(14): posa("granchio", lambda: P3(granchio), (142 + (i // 2) * 12, -7 if i % 2 else 7, .2), Rz(r_.uniform(-14, 14)), .72)
    [gente(x, y, .2, 24, 11) for x, y in ((200, 14), (170, 70), (206, -20))]; solo(bava(168, 34)); rovine(360, occhio=(20, 0))
    segno(1, tuple(Rz(32) @ V(186, 0, 28))); segno(2, (166, 26, 34)); segno(3, (206, 8, 5)); segno(4, (0, 0, z1 + 46)); segno(5, tuple(Rz(-20) @ V(110, 0, 30)))
    scena("V_C", (4, 0, 104), 520, 20, 10, 27, cielo=((.036, .044, .046), (.080, .090, .082)))

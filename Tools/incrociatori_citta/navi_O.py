# FEDELI: L'ANFITEATRO DELL'ANGELO. In volo quattro anelli di citta' uno sopra l'altro, sospesi nella luce, ognuno con la sua ruota di occhi che gli
# gira attorno; sei ali; in cima l'angelo con l'aureola. A terra gli anelli si posano a gradoni e le ruote si chiudono sui bordi. Misure vere (1 = 50 cm).
RA = (300.0, 228.0, 156.0, 84.0); HA = 30.0; DENTRO_R = (214.0, 142.0, 70.0, 0.0)      # raggio, altezza e vuoto di ogni anello
MARMO = Mat((.215, .210, .200), .42, 0, edge=(.40, .385, .355), var=.42); PERLA = Mat((.150, .149, .147), .34, 0, edge=(.30, .295, .28), var=.40); LASTR = Mat((.070, .071, .076), .38, 0, edge=(.15, .15, .15), var=.45); OMBRA = Mat((.10, .098, .095), .7, 0, edge=None, var=.3); BLU = Mat((.030, .036, .055), .22, .1, edge=(.10, .11, .14), var=.3); IRI = Mat((.55, .36, .10), .2, .2, glow=.30, var=.3); PRATO = Mat((.050, .052, .046), .8, 0, edge=None, var=.5)
LARG = 12.0      # un'arcata


def statua(p, c, h, M=E3, ali=True):
    """Un angelo di marmo col velo, alto h centimetri, sul punto c; guarda la x di M."""
    k = h / 200.0; at = lambda x, y, z: V(*c) + M @ V(x, y, z) * k; t = tuple(M @ V(1, 0, 0))
    loft(p, MARMO, [at(0, 0, z) for z in (0, 30, 80, 120, 150, 168)], [(26 * k, 34 * k), (22 * k, 29 * k), (15 * k, 20 * k), (17 * k, 25 * k), (11 * k, 19 * k), (5 * k, 6 * k)], t, 26, exp=2.4, disp=lambda t_, th: 1 + .09 * (1 - t_) * np.cos(th * 11)); ball(p, MARMO, at(2, 0, 180), (11 * k, 10 * k, 13 * k), seg=14, ring=9); tornio(p, ORO, [(15 * k, -1.2 * k), (18 * k, -1.2 * k), (18 * k, 1.2 * k), (15 * k, 1.2 * k)], at(-6, 0, 194), 26, R=M @ Ry(-14))
    for e in SY:
        loft(p, MARMO, [at(3, e * 22, 146), at(16, e * 24, 122), at(26, e * 5, 128)], [7 * k, 6 * k, 4 * k], t, 10)
        if ali: [loft(p, PERLA, [at(-12, e * 12, 142 - j * 5), at(-20, e * (42 + 7 * j), 176 - j * 17), at(-24, e * (56 + 5 * j), 206 - j * 44)], [(3 * k, 9 * k), (3 * k, 12 * k), (1 * k, 3 * k)], t, 10) for j in range(5)]


def colonna(p, x, y, z0, z1, r):
    tornio(p, MARMO, [(.1, 0), (r, 0), (r * .94, z1 - z0), (.1, z1 - z0)], (x, y, z0), 32, onda=lambda a: 1 - .05 * abs(math.cos(a * 8)), smusso=1); [tornio(p, MARMO, [(.1, 0), (r * k, 0), (r * k * .92, h), (.1, h)], (x, y, z), 24, smusso=2) for z, h, k in ((z0 - 26, 14, 1.45), (z0 - 12, 14, 1.25), (z1, 16, 1.2), (z1 + 16, 18, 1.5))]; tornio(p, ORO, [(r * 1.0, 0), (r * 1.18, 0), (r * 1.18, 9), (r * 1.0, 9)], (x, y, z1 - 18), 28)


def arcata(tipo_):
    """Un modulo della facciata: 12 blocchi di larghezza (y), 30 di altezza, guarda +x; x = 0 e' il filo del muro. 4, 5, 6: come 0, ma con la balaustra aperta in cima alle scalinate (tutta, da una parte, dall'altra)."""
    tipo = 0 if tipo_ > 3 else tipo_; b0, b1 = {4: (0, 0), 5: (-50, LARG * 25), 6: (-LARG * 25, 50)}.get(tipo_, (-LARG * 25, LARG * 25))
    def f(p):
        w, h = LARG * 50, HA * 50
        if tipo != 2: box(p, PERLA, (-60, 0, h / 2), (60, w, h), bev=0)
        else: [box(p, PERLA, (-60, y, z), (60, b, c), bev=0) for y, z, b, c in ((-250, h / 2, 100, h), (250, h / 2, 100, h), (0, 1085, 400, 830), (0, 45, 400, 90))]      # il muro attorno alla porta
        for z, a, sp in ((0, 90, 110), (110, 50, 40), (690, 60, 46), (736, 86, 34), (h - 150, 50, 44), (h - 106, 84, 50), (h - 56, 118, 56)): [cuscino(p, MARMO, (a / 2 - 40, y, z + sp / 2), (a + 80, l, sp), exp=14, n=5) for y, l in (((-254, 96), (254, 96)) if tipo == 2 and z == 110 else ((0, w + 4),))]      # sulla porta la cornice si interrompe: era un gradino che chiudeva il passaggio
        for z, a in ((738, 88), (h - 108, 86), (118, 52)): [box(p, ORO, (a - 34, y, z), (16, l, 15), bev=3) for y, l in (((-254, 92), (254, 92)) if tipo == 2 and z == 118 else ((0, w),))]
        for i in range(17): y = (i - 8) * w / 17; cuscino(p, MARMO, (58, y, h - 118), (50, 17, 28), exp=5, n=3)
        for e in SY: colonna(p, 34, e * w / 2, 176, 650, 30); colonna(p, 34, e * w / 2, 800, h - 190, 24)
        for z0, z1, ww in ((150, 690, 400), (770, h - 150, 380)):      # l'arco vero, coi conci
            r = ww / 2; zc = z1 - 40 - r
            if tipo != 2 or z0 > 700: box(p, OMBRA, (-26, 0, (z0 + zc) / 2), (12, ww, zc - z0), bev=0); tornio(p, OMBRA, [(.1, -6), (r, -6), (r, 6), (.1, 6)], (-26, 0, zc), 40, R=AX)
            for i in range(11): a = math.radians(9 + i * 16.2); cuscino(p, MARMO if i != 5 else ORO, (0, math.cos(a) * (r + 24), zc + math.sin(a) * (r + 24)), (70, 58, 50), R=Rx(math.degrees(a)), exp=8, n=4)
            [cuscino(p, MARMO, (0, e * (r + 22), (z0 + zc) / 2), (56, 44, zc - z0), exp=9, n=4) for e in SY]
            if tipo in (0, 3) or tipo == 1 and z0 > 700 or tipo == 2 and z0 > 700:      # la vetrata: sottile, a trafori
                box(p, VELO, (-16, 0, (z0 + zc) / 2 + 40), (8, ww - 40, zc - z0 - 80), bev=1); tornio(p, VELO, [(.1, -4), (r - 20, -4), (r - 20, 4), (.1, 4)], (-16, 0, zc), 36, R=AX)
                [cuscino(p, PERLA, (-8, y, (z0 + zc) / 2), (22, 13, zc - z0), exp=6, n=3) for y in np.linspace(-r * .66, r * .66, 5)]; [cuscino(p, PERLA, (-8, 0, z), (20, ww, 12), exp=8, n=3) for z in np.arange(z0 + 90, zc + 10, 92)]; [tornio(p, PERLA, [(q, -8), (q + 12, -8), (q + 12, 8), (q, 8)], (-8, y, zc + z_), 24, R=AX, smusso=2) for y, z_, q in ((0, r * .45, r * .32), (-r * .55, r * .12, r * .20), (r * .55, r * .12, r * .20))]; [loft(p, PERLA, [V(-8, 0, zc), V(-8, math.cos(a) * r, zc + math.sin(a) * r)], [7, 7], (1, 0, 0), 8) for a in (.5, 1.05, PI - 1.05, PI - .5)]
        if tipo == 1: tornio(p, MARMO, [(.1, 0), (100, 0), (84, 30), (84, 60), (.1, 60)], (0, 0, 150), 24); statua(p, (6, 0, 210), 400); box(p, VELO, (-18, 0, 420), (6, 330, 500), bev=1)
        if tipo == 2:      # il portale
            [cuscino(p, ORO, (-128, e * 176, 300), (190, 26, 380), exp=10, n=5) for e in SY]; [cuscino(p, MARMO, (-128, e * 160, 190 + k * 110), (130, 14, 78), exp=7, n=4) for e in SY for k in range(3)]; loft(p, VELO, [V(-20, math.cos(k * PI / 20) * 183, 450 + math.sin(k * PI / 20) * 183) for k in range(21)], [(7, 6)] * 21, (1, 0, 0), 8); [cuscino(p, PERLA, (-60, e * 192, 280), (64, 18, 370), exp=8, n=4) for e in SY]; cuscino(p, LASTR, (-60, 0, 94), (90, 384, 16), exp=12, n=4); [cuscino(p, MARMO, (110 + k * 40, 0, 62 - k * 17), (46, 420 + k * 50, 70 - k * 4), exp=9, n=3) for k in range(4)]
        if tipo == 3:      # l'occhio d'oro sopra l'arco
            tornio(p, ORO, [(74, -10), (100, -10), (104, 14), (78, 22)], (36, 0, 716), 36, R=AX, smusso=3); ball(p, MARMO, (26, 0, 716), (40, 74, 74), seg=26, ring=14); ball(p, IRI, (56, 0, 716), (16, 36, 36), seg=20, ring=10); ball(p, NERO, (68, 0, 716), (8, 14, 20), seg=14, ring=8)
        for i in range(8):      # la balaustra
            y = (i - 3.5) * w / 8
            if b0 < y < b1: tornio(p, MARMO, [(.1, 0), (11, 0), (6, 14), (15, 40), (6, 66), (10, 76), (.1, 76)], (52, y, h), 12, smusso=1)
        if b1 > b0: cuscino(p, MARMO, (52, (b0 + b1) / 2, h + 86), (46, b1 - b0 + 4, 22), exp=9, n=4)
        for y in {4: (), 5: (b0,), 6: (-w / 2, b1)}.get(tipo_, (-w / 2,)): cuscino(p, MARMO, (52, y, h + 56), (62, 62, 112), exp=8, n=4); ball(p, ORO, (52, y, h + 140), (24, 24, 30), seg=14, ring=9); ball(p, LUCE, (52, y, h + 176), (11, 11, 15), seg=10, ring=6)
    return lambda: P3(f)


def concio(tipo):
    """Un pezzo della ruota degli occhi: 12 blocchi di arco (y), il fuori e' +x. La ruota e' larga 26 blocchi (z)."""
    def f(p):
        w = LARG * 50 * 1.022; cuscino(p, MARMO, (0, 0, 0), (560, w, 1080), exp=5, n=12); [cuscino(p, ORO, (0, 0, e * 545), (640, w, 74), exp=5, n=8) for e in SY]; [cuscino(p, PERLA, (270, 0, e * 400), (90, w, 130), exp=7, n=5) for e in SY]; [cuscino(p, ORO, (302, 0, e * 318), (24, w, 22), exp=6, n=3) for e in SY]; cuscino(p, OMBRA, (272, 0, 0), (30, w * .90, 580), exp=9, n=4); cuscino(p, PERLA, (0, w / 2, 0), (600, 44, 1130), exp=5, n=8)
        [ball(p, ORO, (296, (k - 3) * w / 7, e * 545), (26, 20, 26), seg=10, ring=6) for k in range(7) for e in SY]; [cuscino(p, VELO, (-276, 0, z), (16, w * .8, 60), exp=6, n=3) for z in (-260, 0, 260)]
        if tipo == 0:      # l'occhio, con le palpebre e le piume
            ball(p, MARMO, (268, 0, 0), (110, 215, 190), seg=40, ring=24); tornio(p, IRI, [(.1, 0), (118, 0), (126, 8), (100, 20), (.1, 26)], (366, 0, 0), 40, R=AX); [loft(p, ORO, [V(384, math.cos(a) * 44, math.sin(a) * 44), V(384, math.cos(a) * 112, math.sin(a) * 112)], [5, 4], (1, 0, 0), 6) for a in np.linspace(0, 2 * PI, 25)[:-1]]; ball(p, NERO, (384, 0, 0), (16, 30, 58), seg=20, ring=12)
            for e in SY: loft(p, ORO, [V(300 + 86 * math.sin(u * PI), (u - .5) * 520, e * (12 + 196 * math.sin(u * PI))) for u in np.linspace(0, 1, 17)], [(26 + 20 * math.sin(u * PI), 22 + 16 * math.sin(u * PI)) for u in np.linspace(0, 1, 17)], (1, 0, 0), 12); [loft(p, MARMO, [V(330, y * .8, e * (150 + 60 * math.cos(y / 260 * 1.4))), V(350, y * 1.1, e * 330), V(330, y * 1.28, e * 440)], [(12, 26), (12, 34), (5, 8)], (1, 0, 0), 10) for y in np.linspace(-200, 200, 7)]
        elif tipo == 1: [box(p, VELO, (290, (k - 2) * w * .17, z), (14, w * .085, 210), bev=6) for k in range(5) for z in (-140, 140)]; [cuscino(p, PERLA, (292, (k - 2.5) * w * .17, 0), (40, 24, 560), exp=6, n=4) for k in range(6)]; cuscino(p, PERLA, (292, 0, 0), (44, w * .9, 30), exp=8, n=4)
        else:      # il rilievo: raggi e penne incise
            tornio(p, ORO, [(110, 0), (140, 0), (140, 26), (110, 26)], (284, 0, 0), 40, R=AX, smusso=4); ball(p, VELO, (284, 0, 0), (40, 84, 84), seg=24, ring=12); [loft(p, PERLA, [V(292, math.cos(a) * 160, math.sin(a) * 160), V(298, math.cos(a) * 200, math.sin(a) * 215), V(290, math.cos(a) * (270 if i % 2 else 235), math.sin(a) * (285 if i % 2 else 240))], [(12, 14), (14, 20), (4, 4)], (1, 0, 0), 8) for i, a in enumerate(np.linspace(0, 2 * PI, 25)[:-1])]
    return lambda: P3(f)


sei = lambda x: max(6, int(round(x / 6)) * 6)
def ruota(R, dritta=E3, t=(0, 0, 0), quali=None):
    """quali: None tutta, -1 senza i varchi, 0..5 solo i conci di quel varco (a terra si alzano: sotto passano le scale e la gente)."""
    n = sei(2 * PI * R / LARG); k = 2 * PI * R / n / LARG; D = np.asarray(dritta)
    for i in range(n):
        if quali is not None and (min(i % (n // 6), n // 6 - i % (n // 6)) <= 1) != (quali >= 0) or quali is not None and quali >= 0 and int(round(i * 6 / n)) % 6 != quali: continue      # i varchi: tre conci ogni 60 gradi
        a = i * 360 / n; M = D @ Rz(a); u = i % 6; ty = 0 if u == 0 else (2 if u == 3 else 1); posa("concio%d" % ty, concio(ty), tuple(V(*t) + M @ V(R, 0, 0)), M, (1, k, 1))


def anello(i):
    """L'anello di citta' numero i: facciata, strada, case, giardini. z = 0 il piede, la strada a 30."""
    R, r = RA[i], DENTRO_R[i]; n = sei(2 * PI * R / LARG); k = 2 * PI * R / n / LARG
    for j in range(n):
        a = j * 360 / n; ty = 2 if min(abs((a - g + 180) % 360 - 180) for g in (60, 180, 300)) < 180 / n else {0: 4, 1: 5, -1: 6}.get((j + n // 6) % (n // 3) - n // 6, (0, 3, 0, 1)[j % 4]); posa("arcata%d" % ty, arcata(ty), tuple(Rz(a) @ V(R, 0, 0)), Rz(a), (1, k, 1))
    def suolo(p):
        z = HA * 50; ri = max(r, .002) * 50; tornio(p, PERLA, [(ri, z - 120), (R * 50 - 30, z - 120), (R * 50 - 30, z), (ri, z)] if r > 1 else [(.1, z - 120), (R * 50 - 30, z - 120), (R * 50 - 30, z), (.1, z)], seg=180, smusso=0); rc = R - 40
        for q0, q1, m, h in ((R - 4, R - 1.5, MARMO, 10), (rc - 6, rc + 5, BLU, 8), (rc - 7, rc - 6, ORO, 16), (rc + 5, rc + 6, ORO, 16), (rc - 9, rc - 7, MARMO, 12)):
            if q0 > 4: tornio(p, m, [(q0 * 50, z - 5), (q1 * 50, z - 5), (q1 * 50, z + h), (q0 * 50, z + h)], seg=180, smusso=2)
        m = int(R * .9)
        for j in range(m):
            a = j * 360 / m; M = Rz(a); [cuscino(p, (LASTR, PERLA, LASTR)[(j + q) % 3], M @ V(x, 0, HA + .06) * 50, (l * 50, 2 * PI * x / m * 48, 14), R=M, exp=14, n=3) for q, (x, l) in enumerate(((R - 8, 7), (R - 15.5, 7), (R - 23, 7), (R - 30, 6))) if x > 12]
            if j % 6 == 0 and rc > 12: c = M @ V(rc - 8, 0, HA) * 50; tornio(p, MARMO, [(.1, 0), (22, 0), (9, 30), (7, 250), (16, 262), (.1, 262)], c, 14); tornio(p, ORO, [(22, 0), (28, 0), (28, 8), (22, 8)], c + V(0, 0, 300), 20); ball(p, LUCE, c + V(0, 0, 300), (16, 16, 20), seg=10, ring=6)
        # la pancia: cassettoni, costole d'oro, lampade
        if r > 1: tornio(p, MARMO, [(ri, PAV), (ri, 0), (ri + 60, -60), (ri + 420, -260), (R * 50 - 700, -230), (R * 50 - 60, -20), (R * 50 - 60, PAV)], seg=120, smusso=8)
        else: tornio(p, MARMO, [(.1, -900), (260, -860), (R * 18, -560), (R * 38, -230), (R * 50 - 60, -20), (R * 50 - 60, PAV), (.1, PAV)], seg=120, smusso=10)
        m = int(R * .28); rr = np.linspace(max(r, R * .28) + 2, R - 3, 9); zz = [np.interp(x * 50, [ri, ri + 420, R * 50 - 700, R * 50 - 60], [-60, -262, -232, -22]) if r > 1 else np.interp(x, [0, R * .36, R * .76, R - 1.2], [-870, -562, -232, -22]) for x in rr]
        for j in range(m): a = j * 360 / m; loft(p, ORO if j % 2 else PERLA, [Rz(a) @ V(x * 50, 0, z_ - 16) for x, z_ in zip(rr, zz)], [(34, 26 if j % 2 else 60)] * 9, tuple(Rz(a) @ V(0, 1, 0)), 8, exp=4); j % 2 and [ball(p, VELO, Rz(a + 180 / m) @ V(rr[q] * 50, 0, zz[q] - 10), (90, 90, 60), seg=16, ring=9) for q in (2, 5)]
        q = random.Random(i)      # cipressi di foglia d'oro spento e vasche
        for j in range(int(R * .5)):
            a = q.uniform(0, 360); x = R - 5.5
            if x < 12: continue
            c = Rz(a) @ V(x, 0, HA) * 50; h = q.uniform(190, 330); tornio(p, MARMO, [(.1, 0), (46, 0), (54, 50), (46, 56), (.1, 50)], c, 12); loft(p, VERDE_, [c + V(0, 0, z_) for z_ in (50, 110, h * .6, h)], [28, 44, 32, 3], (1, 0, 0), 12, disp=lambda t_, th: 1 + .12 * np.cos(th * 5 + t_ * 20))
    posa("suolo%d" % i, lambda: P3(suolo)); dentro(i); rc = R - 19.5; m = int(2 * PI * rc / 41)
    # le case: tre archi uguali fra una scalinata e l'altra, la prima a 30 blocchi dall'asse della scala (prima due case ci sbattevano contro)
    if i < 3:
        terzo = 2 * PI * rc / 3; m = int((terzo - 60) / 41) + 1
        for j in range(3 * m): a = j // m * 120 + math.degrees((30 + j % m * (terzo - 60) / (m - 1)) / rc); casa("1_%d" % ((j * 3 + i) % 4), tuple(Rz(a) @ V(rc, 0, HA + .2)), a, .82 * (.96 + .08 * ((j * 7 + i) % 5) / 4))
VERDE_ = Mat((.085, .080, .045), .6, .1, edge=(.22, .20, .12), var=.5)


PAV = 100.0; NAVATE = (66, 48, 30, 12); CUORE_T = (0, 0, 44); CUORE_S = .60      # il pavimento dentro (cm dal piede dell'anello), le campate, il cuore posato nella corte
def campata(p):
    """DENTRO: una colonna con la sua volta a ventaglio, 21 blocchi (x, verso fuori) per 24 (y). z = 0 il pavimento, il soffitto a 25,4."""
    hx, hy, zi, zs = 525.0, 600.0, 760.0, 1262.0
    tornio(p, MARMO, [(.1, 0), (130, 0), (130, 26), (112, 40), (112, 96), (84, 118), (.1, 118)], seg=8, smusso=6); tornio(p, ORO, [(80, 118), (90, 118), (90, 134), (80, 134)], seg=32); tornio(p, PERLA, [(.1, 126), (66, 126), (60, zi - 40), (.1, zi - 40)], seg=40, onda=lambda a: 1 - .07 * abs(math.cos(a * 8)), smusso=1); tornio(p, ORO, [(58, 420), (70, 420), (70, 446), (58, 446)], seg=32, smusso=3)
    tornio(p, MARMO, [(.1, zi - 60), (62, zi - 60), (74, zi - 30), (108, zi + 14), (116, zi + 30), (.1, zi + 30)], seg=32, smusso=5); tornio(p, ORO, [(100, zi - 4), (118, zi - 4), (118, zi + 10), (100, zi + 10)], seg=32)
    na, nr = 49, 13; A_n = np.linspace(0, 2 * PI, na); P = np.zeros((na, nr, 3)); N = np.zeros((na, nr, 3))
    for i, a in enumerate(A_n):
        c, s = math.cos(a), math.sin(a); lim = min(hx / max(abs(c), 1e-6), hy / max(abs(s), 1e-6))
        for j, u in enumerate(np.linspace(0, 1, nr)): r_u = 70 + (lim - 70) * u; h = zi + 24 + (zs - zi - 24) * math.sin(min(1, r_u / 640.0) * PI / 2) ** .82; P[i, j] = (c * r_u, s * r_u, h); N[i, j] = (-c * .6, -s * .6, -.8)
    griglia(p, BLU, P, N, 14)
    for i in range(16):
        a = i * 2 * PI / 16; c, s = math.cos(a), math.sin(a); lim = min(hx / max(abs(c), 1e-6), hy / max(abs(s), 1e-6)); f = i % 4 == 0; g = i % 2 == 0
        loft(p, MARMO if g else ORO, [V(c * q, s * q, zi + 14 + (zs - zi - 24) * math.sin(min(1, q / 640.0) * PI / 2) ** .82) for q in np.linspace(66, lim, 11)], [((26, 30) if f else (15, 18) if g else (7, 8))] * 11, (-s, c, 0), 10, exp=3)
    for x, y in ((hx, 0), (-hx, 0), (0, hy), (0, -hy)): tornio(p, ORO, [(.1, -26), (34, -20), (44, 0), (.1, 0)], (x * .985, y * .985, zs - 14), 20)
    for k in range(4):      # i bracci coi lumi
        a = PI / 4 + k * PI / 2; d = V(math.cos(a), math.sin(a), 0); loft(p, ORO, [d * 62 + V(0, 0, 430), d * 118 + V(0, 0, 408), d * 146 + V(0, 0, 452)], [6, 5, 4], (0, 0, 1), 8); tornio(p, ORO, [(.1, 0), (20, 0), (24, 9), (.1, 9)], d * 146 + V(0, 0, 452), 16); ball(p, LUCE, d * 146 + V(0, 0, 484), (12, 12, 24), seg=12, ring=8)


def parete(tipo):
    """DENTRO: 12 blocchi di muro, guarda +x. 0 la feritoia di luce, 1 la nicchia con l'angelo."""
    def f(p):
        w, h = LARG * 50, 1262.0; cuscino(p, LASTR, (6, 0, 60), (40, w + 2, 120), exp=14, n=4); cuscino(p, ORO, (16, 0, 126), (34, w + 2, 14), exp=10, n=3); box(p, PERLA, (-8, 0, h / 2), (20, w + 2, h), bev=0); cuscino(p, MARMO, (14, 0, 800), (56, w + 2, 60), exp=12, n=4); cuscino(p, ORO, (22, 0, 838), (50, w + 2, 14), exp=10, n=3)
        cuscino(p, MARMO, (18, -w / 2, 460), (56, 74, 680), exp=10, n=5); cuscino(p, ORO, (20, -w / 2, 772), (66, 88, 26), exp=8, n=4); loft(p, MARMO, [V(14, -w / 2, z) for z in (850, 1000, 1180, h)], [(34, 26), (30, 24), (44, 30), (70, 40)], (1, 0, 0), 12, exp=4)
        if tipo == 0:
            for y in (-110, 0, 110): box(p, VELO, (8, y, 470 + (40 if y == 0 else 0)), (8, 46, 460 if y else 540), bev=2); [cuscino(p, MARMO, (12, y + e * 34, 470 + (40 if y == 0 else 0)), (26, 18, 480 if y else 560), exp=8, n=4) for e in SY]
            tornio(p, ORO, [(150, -8), (166, -8), (166, 8), (150, 8)], (10, 0, 1000), 40, R=AX); ball(p, PERLA, (10, 0, 1000), (22, 118, 70), seg=26, ring=14); ball(p, IRI, (26, 0, 1000), (12, 42, 42), seg=22, ring=10); ball(p, NERO, (36, 0, 1000), (6, 14, 28), seg=14, ring=8)
        else:
            box(p, OMBRA, (4, 0, 420), (8, 280, 560), bev=2); tornio(p, OMBRA, [(.1, -4), (140, -4), (140, 4), (.1, 4)], (4, 0, 700), 30, R=AX); [tornio(p, MARMO, [(.1, 0), (22, 0), (20, 560), (.1, 560)], (30, e * 156, 140), 20, onda=lambda a: 1 - .06 * abs(math.cos(a * 6))) for e in SY]; [cuscino(p, MARMO if j != 4 else ORO, (26, math.cos(b) * 164, 700 + math.sin(b) * 104), (56, 62, 44), R=Rx(math.degrees(b)), exp=8, n=4) for j, b in enumerate(np.linspace(.1, PI - .1, 9))]
            tornio(p, MARMO, [(.1, 0), (90, 0), (76, 24), (76, 60), (.1, 60)], (62, 0, 128), 24); statua(p, (60, 0, 188), 390); [ball(p, LUCE, (50, e * 112, 210), (11, 11, 20), seg=10, ring=7) for e in SY]
    return lambda: P3(f)


def guardia(p):
    """DENTRO: un soldato di marmo sul suo piedistallo, che aspetta l'anima: scudo e lancia."""
    tornio(p, LASTR, [(.1, 0), (96, 0), (96, 22), (78, 34), (78, 74), (92, 86), (92, 100), (.1, 100)], seg=8, smusso=5); tornio(p, ORO, [(74, 48), (82, 48), (82, 60), (74, 60)], seg=32); statua(p, (0, 0, 100), 330, ali=False)
    ball(p, MARMO, (44, -34, 270), (13, 46, 74), seg=26, ring=18, exp=2.6); tornio(p, ORO, [(40, -5), (47, -5), (47, 5), (40, 5)], (52, -34, 270), 28, R=AX @ np.diag([1.5, 1, 1])); ball(p, IRI, (58, -34, 270), (6, 14, 18), seg=16, ring=10); cyl(p, ORO, (34, 52, 104), (34, 52, 520), 5, seg=10); loft(p, MARMO, [V(34, 52, z) for z in (512, 546, 606)], [(5, 14), (4, 17), (1, 1)], (1, 0, 0), 8)


def coro(p):
    """DENTRO: gli scranni del coro attorno al leggio."""
    tornio(p, LASTR, [(.1, 0), (250, 0), (250, 18), (230, 26), (.1, 26)], seg=48, smusso=3)
    for k in range(7):
        a = math.radians(60 + k * 40); d, M = V(math.cos(a), math.sin(a), 0), Rz(math.degrees(a)); c = d * 196; cuscino(p, MARMO, c + V(0, 0, 60), (74, 92, 60), R=M, exp=8, n=4); cuscino(p, BLU, c + V(0, 0, 94) - d * 4, (62, 78, 16), R=M, exp=5, n=4); cuscino(p, MARMO, c + d * 32 + V(0, 0, 170), (22, 96, 210), R=M, exp=7, n=5); tornio(p, ORO, [(34, -4), (41, -4), (41, 4), (34, 4)], c + d * 26 + V(0, 0, 246), 24, R=M @ AX); [cuscino(p, PERLA, c + M @ V(-2, e * 46, 118), (70, 14, 46), exp=7, n=3) for e in SY]
    tornio(p, ORO, [(.1, 26), (44, 26), (16, 44), (12, 130), (26, 144), (.1, 144)], seg=20); cuscino(p, MARMO, (0, 0, 164), (76, 104, 16), R=Ry(18), exp=8, n=4); cuscino(p, PERLA, (2, 0, 176), (62, 90, 8), R=Ry(18), exp=5, n=5); ball(p, LUCE, (0, 0, 236), 14, seg=14, ring=9); tornio(p, ORO, [(24, -2), (29, -2), (29, 2), (24, 2)], (0, 0, 236), 24, R=Rx(30))


def plancia_o(p):
    """DENTRO, sotto l'angelo: la plancia. La sfera armillare con cui si guida la citta', la balaustra, otto troni."""
    tornio(p, LASTR, [(.1, 0), (900, 0), (900, 30), (860, 50), (560, 50), (560, 80), (520, 100), (.1, 100)], seg=96, smusso=6); tornio(p, ORO, [(880, 50), (906, 50), (906, 62), (880, 62)], seg=96); tornio(p, BLU, [(120, 96), (500, 96), (500, 106), (120, 106)], seg=96)
    for r, w_, R in ((330, 16, Rx(90)), (300, 14, Rx(62) @ Ry(20)), (268, 12, Ry(70)), (232, 12, Rx(28) @ Ry(40))): tornio(p, ORO, [(r - w_, -w_), (r + w_, -w_), (r + w_, w_), (r - w_, w_)], (0, 0, 520), 72, R=R, smusso=4)
    ball(p, LUCE, (0, 0, 520), 96, seg=36, ring=22); tornio(p, MARMO, [(.1, 100), (150, 100), (150, 124), (84, 150), (60, 172), (.1, 172)], seg=40, smusso=5); [loft(p, ORO, [V(math.cos(a) * 110, math.sin(a) * 110, 150), V(math.cos(a) * 250, math.sin(a) * 250, 240), V(math.cos(a) * 344, math.sin(a) * 344, 420), V(math.cos(a) * 346, math.sin(a) * 346, 520)], [18, 13, 11, 9], (0, 0, 1), 10) for a in np.linspace(0, 2 * PI, 5)[:-1] + PI / 4]
    for k in range(48):
        a = k * 2 * PI / 48
        if abs((math.degrees(a) + 30) % 60 - 30) > 9: tornio(p, MARMO, [(.1, 0), (13, 0), (7, 16), (17, 44), (6, 72), (12, 84), (.1, 84)], (math.cos(a) * 850, math.sin(a) * 850, 50), 12, smusso=1)
    for k in range(6): b = np.radians(np.linspace(k * 60 + 10, k * 60 + 50, 11)); loft(p, MARMO, [V(math.cos(a) * 850, math.sin(a) * 850, 142) for a in b], [(12, 24)] * 11, (0, 0, 1), 8, exp=6); a = math.radians(k * 60 + 30); M = Rz(math.degrees(a)); c = V(math.cos(a), math.sin(a), 0) * 690; cuscino(p, MARMO, c + V(0, 0, 90), (120, 150, 80), R=M, exp=8, n=5); cuscino(p, BLU, c + V(0, 0, 136), (100, 124, 18), R=M, exp=5, n=4); loft(p, MARMO, [c + M @ V(60, 0, z) for z in (60, 240, 400)], [(20, 84), (18, 70), (8, 14)], tuple(M @ V(1, 0, 0)), 16, exp=4); tornio(p, ORO, [(66, -5), (78, -5), (78, 5), (66, 5)], c + M @ V(56, 0, 300), 32, R=M @ AX); [ball(p, LUCE, c + M @ V(-30, e * 86, 170), (10, 10, 16), seg=10, ring=6) for e in SY]


def corte(p):
    """La corte coperta sotto gli anelli: il pavimento a rosone e l'altare su cui scende il cuore."""
    r = DENTRO_R[0] - 2.0; tornio(p, PERLA, [(.1, -30), (r * 50, -30), (r * 50, 4), (.1, 4)], seg=180, smusso=0)
    for a, b, m, h in ((206, 211, LASTR, 9), (204, 205.5, ORO, 11), (150, 178, LASTR, 8), (148.5, 150, ORO, 11), (178, 179.5, ORO, 11), (108, 130, BLU, 8), (106.5, 108, ORO, 11), (130, 131.5, ORO, 11), (62, 84, LASTR, 8), (60.5, 62, ORO, 11)): tornio(p, m, [(a * 50, 0), (b * 50, 0), (b * 50, h), (a * 50, h)], seg=180, smusso=1)
    for i in range(24): a = i * 2 * PI / 24; d = V(math.cos(a), math.sin(a), 0); loft(p, ORO if i % 2 else MARMO, [d * 3100 + V(0, 0, 6), d * (5300 if i % 2 else 7400) + V(0, 0, 6), d * (7300 if i % 2 else 10200) + V(0, 0, 6)], [(8, 20), (8, 70 if i % 2 else 110), (8, 4)], (0, 0, 1), 8, exp=6)
    for k in range(6): tornio(p, (MARMO, PERLA)[k % 2], [(.1, k * 42), ((56 - k * 3.2) * 50, k * 42), ((56 - k * 3.2) * 50, k * 42 + 42), (.1, k * 42 + 42)], seg=120, smusso=5)
    tornio(p, ORO, [(1940, 250), (1980, 250), (1980, 264), (1940, 264)], seg=120); tornio(p, BLU, [(600, 246), (1800, 246), (1800, 258), (600, 258)], seg=120); tornio(p, ORO, [(560, 250), (600, 250), (600, 268), (560, 268)], seg=96)
    for k in range(12): a = k * PI / 6; d = V(math.cos(a), math.sin(a), 0); tornio(p, ORO, [(.1, 0), (60, 0), (20, 26), (16, 300), (70, 330), (84, 356), (.1, 356)], d * 2080 + V(0, 0, 210), 20, smusso=3); ball(p, LUCE, d * 2080 + V(0, 0, 610), (40, 40, 64), seg=18, ring=12)


def dentro(i):
    """Quello che c'e' nell'anello i: la facciata sulla corte, le navate, i soldati o il coro, le pareti."""
    R, r, n = RA[i], DENTRO_R[i], NAVATE[i]; z = PAV / 50
    def piano(p):
        a0, a1 = max(r + 1.6, .002) * 50, (R - 1.8) * 50; m = int(R * .55)
        for q, (x, l) in enumerate(((R - 11.5, 17), (R - 32.5, 19), (R - 53.5, 19), (R - 74.5, 17))):
            if x < 14: continue
            tornio(p, LASTR if q % 2 else BLU, [((x - 3) * 50, PAV - 4), ((x + 3) * 50, PAV - 4), ((x + 3) * 50, PAV + 7), ((x - 3) * 50, PAV + 7)], seg=180, smusso=1); [tornio(p, ORO, [((x + e * 3.2 - .3) * 50, PAV - 4), ((x + e * 3.2 + .3) * 50, PAV - 4), ((x + e * 3.2 + .3) * 50, PAV + 9), ((x + e * 3.2 - .3) * 50, PAV + 9)], seg=180, smusso=1) for e in SY]
            for j in range(m): a = (j + .5 * (q % 2)) * 360 / m; M = Rz(a); [cuscino(p, (PERLA, MARMO)[(j + q + (e > 0)) % 2], M @ V(x + e * 6.4, 0, z + .04) * 50, (290, 2 * PI * (x + e * 6.4) / m * 48, 12), R=M, exp=14, n=3) for e in SY if x + e * 6.4 > 8]
    posa("dentro_piano%d" % i, lambda: P3(piano)); k_ = lambda x: 2 * PI * x / n / 24.0
    for j in range(n):
        a = (j + .5) * 360 / n; M = Rz(a)
        for x in (R - 22, R - 43, R - 64):
            if x > 30: posa("dentro_campata", lambda: P3(campata), tuple(M @ V(x, 0, z)), M, (1, k_(x), 1))
        a = j * 360 / n; M = Rz(a); porta = min(abs((a - g + 180) % 360 - 180) for g in (60, 180, 300)) < 1
        if porta: continue
        if i == 0: [posa("dentro_guardia", lambda: P3(guardia), tuple(M @ V(x, 0, z)), M @ Rz(180 if x < R - 43 else 0)) for x in (R - 32.5, R - 53.5)]
        elif i < 3 and j % 2: posa("dentro_coro", lambda: P3(coro), tuple(M @ V(R - 43, 0, z)), M, .92)
    for x, lato, porte in ((R - 1.7, 180, True), (r + 2.2, 0, i == 0)):      # le pareti dentro: verso la strada e verso la corte
        if x < 6: continue
        m = sei(2 * PI * x / LARG); s = 2 * PI * x / m / LARG
        for j in range(m):
            a = j * 360 / m; g_ = min(abs((a - g + 180) % 360 - 180) for g in (60, 180, 300)) * m / 360
            if porte and g_ < .5: continue
            posa("dentro_parete%d" % (j % 4 == 2 and not (porte and g_ < 1.5)), parete(int(j % 4 == 2 and not (porte and g_ < 1.5))), tuple(Rz(a) @ V(x, 0, z)), Rz(a + lato), (1, s, 1))
    if r > 1:      # la facciata sulla corte
        m = sei(2 * PI * r / LARG); s = 2 * PI * r / m / LARG
        for j in range(m): a = j * 360 / m; ty = 2 if i == 0 and min(abs((a - g + 180) % 360 - 180) for g in (60, 180, 300)) < 1 else (0, 1, 3, 1)[j % 4]; posa("arcata%d" % ty, arcata(ty), tuple(Rz(a) @ V(r, 0, 0)), Rz(a + 180), (1, s, 1))
    else: posa("dentro_plancia", lambda: P3(plancia_o), (0, 0, z)); lampada((0, 0, z + 14), (1, .86, .62), 9000, 5)
    [lampada(tuple(Rz(g + 7) @ V(x, 0, z + 12)), (1, .82, .56), 2200, 4) for g in range(0, 360, 60 if i < 2 else 90) for x in (R - 32, R - 54) if x > 30]


def scalone(p):
    """La scala fra un gradone e quello sopra: 30 blocchi di altezza, scende verso +x."""
    for k in range(30): cuscino(p, MARMO, V(1.3 + k * 1.15, 0, 29.4 - k) * 50, (66, 1000, 54), exp=12, n=3)
    for e in SY: loft(p, PERLA, [V(-.5, e * 10.6, 31) * 50, V(35.5, e * 10.6, .4) * 50], [(52, 34)] * 2, (0, 0, 1), 8, exp=8); [tornio(p, MARMO, [(.1, 0), (9, 0), (5, 14), (13, 36), (5, 58), (.1, 60)], V(k * 2.0, e * 10.6, 31.4 - k * 1.72) * 50, 10) for k in range(18)]; loft(p, MARMO, [V(-.5, e * 10.6, 33) * 50, V(35.5, e * 10.6, 2.4) * 50], [(12, 30)] * 2, (0, 0, 1), 8, exp=6); statua(p, V(37, e * 11, 0) * 50, 330)
    # il ballatoio: dalla cima della scala alla strada dell'anello (prima in mezzo c'erano undici blocchi di vuoto)
    cuscino(p, MARMO, V(-5.75, 0, 29.4) * 50, (640, 1090, 54), exp=14, n=4); [cuscino(p, (LASTR, PERLA)[(a + b) % 2], V(-11.0 + a * 2.6, -8 + b * 3.2, 29.93) * 50, (124, 154, 10), exp=14, n=3) for a in range(5) for b in range(6)]; [cuscino(p, ORO, V(-5.75, e * 10.95, 29.3) * 50, (640, 14, 20), exp=8, n=3) for e in SY]
    for e in SY:
        [tornio(p, MARMO, [(.1, 0), (11, 0), (6, 14), (15, 40), (6, 66), (10, 76), (.1, 76)], V(-10.6 + k * 1.45, e * 10.6, 29.95) * 50, 12, smusso=1) for k in range(8)]; cuscino(p, MARMO, V(-5.6, e * 10.6, 31.66) * 50, (590, 46, 22), exp=9, n=4)
    for y in (-8.4, -2.8, 2.8, 8.4): loft(p, PERLA, [V(-11.9, y, 17.5) * 50, V(-11.2, y, 21.5) * 50, V(-8.6, y, 25.6) * 50, V(-3.6, y, 28.0) * 50, V(.2, y, 28.6) * 50], [(30, 34), (44, 38), (46, 38), (34, 34), (18, 30)], (0, 1, 0), 12, exp=5); ball(p, ORO, V(-11.7, y, 17.0) * 50, (30, 30, 34), seg=16, ring=9)


def porta_luce(s=1.0):
    """L'officina: una ruota in piedi piena di luce, con due angeli che la reggono. 60 blocchi di diametro; i mezzi escono verso +x."""
    R = 31.0; n = 16; k = 2 * PI * R / n / LARG
    for i in range(n): a = i * 360 / n + 11.25; M = Ry(90) @ Rz(a); posa("concio%d" % (0 if i % 2 == 0 else 2), concio(0 if i % 2 == 0 else 2), tuple(V(0, 0, 36) + M @ V(R, 0, 0)), M @ np.eye(3), (.72, k * 1.0, .72))
    posa("luce_porta", lambda: P3(lambda p: (tornio(p, VELO, [(.1, -8), (1300, -8), (1300, 8), (.1, 8)], (0, 0, 1800), 64, R=AX), [tornio(p, ORO, [(r, -14), (r + 12, -14), (r + 12, 14), (r, 14)], (0, 0, 1800), 64, R=AX) for r in (420, 760, 1060)], [cuscino(p, MARMO, V(4 + 2.2 * q, 0, 5.4 - q * .62) * 50, (130, (62 + q * 2.4) * 50, 60), exp=14, n=4) for q in range(9)], [cuscino(p, MARMO, V(0, e * 34, 7) * 50, (1100, 620, 760), exp=8, n=8) for e in SY], [cuscino(p, ORO, V(0, e * 34, 14.8) * 50, (1160, 680, 60), exp=8, n=5) for e in SY], [statua(p, V(3, e * 35, 15.5) * 50, 1500, Rz(-e * 18)) for e in SY]))); lampada((20, 0, 30), (1, .86, .62), 16000, 12)


def cuore_o(p):
    """L'anima: la luce che tiene su tutto."""
    ball(p, LUCE, (0, 0, 0), 1500, seg=60, ring=36); [tornio(p, ORO, [(1640, -30), (1740, -30), (1740, 30), (1640, 30)], (0, 0, 0), 96, R=R) for R in (Rx(24), Rx(84) @ Ry(20), Ry(62))]


class Ala:
    """Un'ala vera: un braccio di marmo e oro, pieno di occhi, con le penne attaccate lungo tutto il braccio. Ogni penna e' un oggetto, cosi' si apre e si chiude."""
    def __init__(self, nome, padre, L, n=22):
        self.nome, self.L, self.P = nome, L, []
        with corpo(nome, padre):
            for fila, (k, m, x) in enumerate(((1, n, 0), (.60, n - 2, 2.2), (.36, n - 4, 4.0))):
                for i in range(m): self.P.append((kit("A_Penna"), i / (m - 1), k, x, fila))
            br = lambda p: [V(0, *self.osso(u)) * 50 for u in p]; tt = np.linspace(0, 1, 26)
            def f(p):
                P = br(tt); g = lambda u: L * 50 * (.046 * (1 - u) ** .7 + .011); loft(p, MARMO, P, [(g(u) * 1.0, g(u) * .82) for u in tt], (1, 0, 0), 30, exp=2.4, disp=lambda t_, th: 1 + .05 * np.cos(th * 7 + t_ * 9)); G = g(0); ball(p, MARMO, P[0], G * 1.12, seg=48, ring=30, disp=lambda q_: 1 + .02 * math.sin(math.atan2(q_[1], q_[2]) * 16)); q = random.Random(3)
                for e in SY:      # la spalla: un occhio grande dentro un sole d'oro e una corona di piume
                    c = P[0] + V(e * G * 1.02, 0, 0); ball(p, PERLA, c, (G * .34, G * .62, G * .50), seg=36, ring=22); ball(p, IRI, c + V(e * G * .27, 0, 0), (G * .10, G * .27, G * .27), seg=28, ring=14); ball(p, NERO, c + V(e * G * .35, 0, 0), (G * .05, G * .09, G * .19), seg=20, ring=10); tornio(p, ORO, [(G * .66, -G * .10), (G * .76, -G * .10), (G * .78, G * .08), (G * .68, G * .12)], c, 48, R=AX @ np.diag([1, 1, e]), smusso=G * .02)
                    for i in range(28): a = i * 2 * PI / 28; l = 1.18 if i % 2 else 1.02; d = V(0, math.cos(a), math.sin(a)); loft(p, ORO if i % 2 else MARMO, [P[0] + d * G * .74 + V(e * G * .92, 0, 0), P[0] + d * G * .94 * l + V(e * G * .74, 0, 0), P[0] + d * G * 1.12 * l + V(e * G * .40, 0, 0)], [(G * .05, G * .07), (G * .06, G * .10), (G * .02, G * .02)], (1, 0, 0), 10)
                for x in (-.55, .55): tornio(p, ORO, [(G * .95, -G * .05), (G * 1.0, -G * .05), (G * 1.0, G * .05), (G * .95, G * .05)], P[0] + V(x * G, 0, 0), 48, R=AX, smusso=2)
                for e in SY: loft(p, ORO, [o + V(e * g(u) * .97, 0, g(u) * .2) for o, u in zip(P, tt)], [(g(u) * .10, g(u) * .16) for u in tt], (1, 0, 0), 10)
                for u in (.10, .22, .34, .46, .58, .70, .82):
                    o, d = V(0, *self.osso(u)) * 50, unit(V(0, *self.osso(u + .01)) - V(0, *self.osso(u))); M = np.stack([V(1, 0, 0), np.cross(d, V(1, 0, 0)), d], 1); tornio(p, ORO, [(g(u) * .92, -g(u) * .16), (g(u) * 1.10, -g(u) * .16), (g(u) * 1.10, g(u) * .16), (g(u) * .92, g(u) * .16)], o, 30, R=M @ np.diag([1, .84, 1]), smusso=3)
                    for e in SY: c = V(0, *self.osso(u + .06)) * 50 + V(e * g(u) * .96, 0, 0); r = g(u) * .42; ball(p, PERLA, c, (r * .5, r * 1.3, r), seg=22, ring=14); ball(p, IRI, c + V(e * r * .42, 0, 0), (r * .2, r * .5, r * .5), seg=18, ring=10); ball(p, NERO, c + V(e * r * .58, 0, 0), (r * .1, r * .18, r * .3), seg=12, ring=8)
            posa("braccio_ala", lambda: P3(f))
    def osso(self, u): """Il braccio nel piano yz, in blocchi: dalla spalla (0) al polso (1)."""; L = self.L; return L * .44 * u, L * (.03 + .13 * math.sin(u * PI * .86))
    def apri(self, apre=95.0, base=-8.0, larga=1.0, piega=0.0):
        """apre: i gradi fra la prima penna (al polso, la piu' lunga) e l'ultima (alla spalla). 0 = chiusa. base: la direzione della prima."""
        L = self.L
        for o, u, k, x, fila in self.P:
            g = math.radians(base + apre * u ** .85); d = V(0, math.cos(g), math.sin(g)); l = L * k * (.66 - .30 * u ** .8 + (.05 if fila == 0 else 0) * math.sin(u * 9)); yb, zb = self.osso(max(0, 1 - u * .97)); xx = V(1, 0, 0); M = np.stack([xx, np.cross(d, xx), d], 1); pos = V((x + u * .8) * L / 60 - 1.2 * L / 60, yb, zb); o.matrix_basis = matr(tuple(pos - d * L * .012), M, (L / 75, L / 34 * larga * (.62 - .06 * fila) * (1.12 - .28 * u), l / 33.2))


# ------------------------------------------------------------------ il montaggio
ALI = (30, 90, 150, 210, 270, 330); PORTE = (60, 180, 300); TEMPLI = (0, 120, 240)      # gradi; la rotta e' verso +x
A_ = {}


def costruisci():
    for i in range(4):
        with corpo("an%d" % i):
            anello(i); r = RA[i]; [lampada(tuple(Rz(a) @ V(r - 40, 0, HA + 14)), (1, .84, .60), 2600, 5) for a in range(0, 360, 60 if i < 2 else 90)]
        with corpo("ru%d" % i): ruota(RA[i] + 16, quali=-1)
        for q in range(6):
            with corpo("va%d_%d" % (i, q), "ru%d" % i): ruota(RA[i] + 16, quali=q)
        if i < 3:
            for q, g in enumerate((0, 120, 240)):
                with corpo("sc%d_%d" % (i, q)): posa("scalone", lambda: P3(scalone))
    with corpo("terraS"):
        for g in (0, 120, 240): posa("scalone", lambda: P3(scalone), tuple(Rz(g) @ V(RA[0] + 14, 0, 0)), Rz(g))
    with corpo("angelo"): casa("1_P", (0, 0, 0), 0, 1.5); lampada((74, 0, 34), (1, .86, .62), 14000, 8); lampada((30, 0, 210), (1, .86, .62), 16000, 10)
    with corpo("cuore"): posa("cuore_o", lambda: P3(cuore_o)); lampada((0, 0, 0), (1, .84, .58), 90000, 16)
    for k, a in enumerate(ALI): A_[k] = Ala("ala%d" % k, None, 290, 22)
    for k, a in enumerate(PORTE):
        with corpo("po%d" % k): porta_luce()
    for k, a in enumerate(TEMPLI):
        with corpo("te%d" % k):
            tempio((0, 0, 0), 0, 1.25); posa("isola", lambda: P3(lambda p: (tornio(p, MARMO, [(.1, -1900), (120, -1840), (520, -1250), (1150, -620), (1750, -180), (2050, -60), (2050, 0), (.1, 0)], seg=72, smusso=14, onda=lambda a: 1 + .035 * math.cos(a * 9) + .02 * math.cos(a * 17 + 1)), tornio(p, ORO, [(2030, -70), (2080, -70), (2080, -30), (2030, -30)], seg=72), [ball(p, VELO, Rz(a) @ V(1300, 0, -520), (90, 90, 70), seg=12, ring=7) for a in range(0, 360, 30)])), (0, 0, -.2))
    for k in range(6):
        with corpo("raggio%d" % k): posa("raggio", lambda: P3(lambda p: loft(p, VELO, [V(0, 0, 0), V(0, 0, 5000)], [70, 70], (1, 0, 0), 16)))
    with corpo("corte"): posa("dentro_corte", lambda: P3(corte)); [posa("dentro_custode", lambda: P3(lambda p: (tornio(p, MARMO, [(.1, 0), (150, 0), (150, 40), (118, 60), (118, 190), (150, 215), (150, 250), (.1, 250)], seg=32, smusso=5), tornio(p, ORO, [(120, 84), (128, 84), (128, 104), (120, 104)], seg=32), statua(p, (0, 0, 250), 950))), tuple(Rz(k * 30 + 15) @ V(96, 0, 0)), Rz(k * 30 + 195)) for k in range(12)]; [lampada(tuple(Rz(k * 60) @ V(120, 0, 26)), (1, .86, .62), 24000, 10) for k in range(6)]
    with corpo("piazza"):
        [posa("slitta", lambda: P3(slitta), tuple(Rz(60) @ V(378 + (i // 2) * 20, -19 if i % 2 else 19, 1.4)), Rz(60 + r_.uniform(-5, 5)), 1.1) for i in range(12)]; [gente_v(*(Rz(a) @ V(d, 0, 0))[:2], .5, 20, 20) for a, d in ((44, 380), (20, 390), (76, 392), (4, 420))]


def gente_v(cx, cy, z, n, rag):
    for i in range(n): a = r_.uniform(0, 6.28); d = rag * math.sqrt(r_.random()); posa("omino", lambda: P3(omino), (cx + math.cos(a) * d, cy + math.sin(a) * d, z), Rz(r_.uniform(0, 360)), 1.0)


# ------------------------------------------------------------------ le due forme
PASSO = 72.0; ALTO = 350.0      # in volo: fra un anello e l'altro, e quota del primo
FA = lambda a: Rz(a) @ np.array([[0, 1.0, 0], [-1.0, 0, 0], [0, 0, 1]])      # il telaio dell'ala: y in fuori


def anelli(Z, ruote):
    """Z: la quota del piede di ogni anello. ruote: (quota sopra il piede, inclinazione, verso in cui pende, giro)."""
    for i in range(4): muovi("an%d" % i, (0, 0, Z[i])); q, inc, az, g = ruote[i]; muovi("ru%d" % i, (0, 0, Z[i] + q), Rz(az) @ Ry(inc) @ Rz(g - az))
    muovi("angelo", (0, 0, Z[3] + HA)); muovi("corte", (0, 0, .1), E3, 1.0 if Z[0] < 3 else .001)


def varchi(u):
    """I conci dei varchi: 0 al loro posto nella ruota, 1 sospesi sopra le scale e i portali."""
    for i in range(4): [muovi("va%d_%d" % (i, q), (0, 0, 41 * u[i])) for q in range(6)]


def raggi(Z, u):
    """Le colonne di luce fra gli anelli, in volo."""
    for k in range(6): h = Z[3] - Z[0]; muovi("raggio%d" % k, tuple(Rz(k * 60 + 30) @ V(96, 0, Z[0])), np.diag([u, u, max(.01, h / 100.0)]) @ E3 if u > .01 else E3, 1.0 if u > .01 else .001)


def templi(d, z, g):
    for k, a in enumerate(TEMPLI): muovi("te%d" % k, tuple(Rz(a + g) @ V(d, 0, z)), Rz(a + g))


PIANO = {30: (58, 20), 90: (64, 9), 150: (52, -4)}      # quanto e' sdraiata l'ala, quanto e' alzata
def telaio_ala(a, onda=0.0):
    """Il telaio dell'ala in volo: quasi sdraiata, col ventaglio tirato indietro; le tre coppie stanno a tre altezze diverse."""
    b = min(a, 360 - a); s = 1 if a < 180 else -1; g, su = PIANO[b]; colpo = 9 * math.sin(onda + (b - 30) / 60 * .7); return FA(a) @ Rx(su + colpo) @ Ry(-s * g)
def volo_ala(k, a, z, onda=0.0): A_[k].apri(88, 4 + 5 * math.sin(onda + .8), 1.0, 0); muovi("ala%d" % k, tuple(Rz(a) @ V(RA[0] + 46, 0, z + 12)), telaio_ala(a, onda))


def posizioni_volo(onda=0.0):
    Z = [ALTO + PASSO * i + 5 * math.sin(onda + i) for i in range(4)]; anelli(Z, [(HA * .5 - 2, 9 * (1 if i % 2 else -1), 40 + 70 * i + math.degrees(onda), math.degrees(onda) * (1 if i % 2 else -1)) for i in range(4)]); raggi(Z, 1); muovi("cuore", (0, 0, ALTO - 74), Rz(onda * 60)); varchi((0, 0, 0, 0)); muovi("piazza", s=.001); muovi("terraS", s=.001)
    for k, a in enumerate(ALI): volo_ala(k, a, Z[0], onda)
    for k, a in enumerate(PORTE): muovi("po%d" % k, tuple(Rz(a) @ V(RA[0] + 6, 0, Z[0] - 40)), Rz(a), .001)
    [muovi("sc%d_%d" % (i, q), s=.001) for i in range(3) for q in range(3)]; templi(196, Z[0] - 172, 30)


def posizioni_terra():
    Z = [HA * i for i in range(4)]; anelli(Z, [(14.5, 0, 0, 0)] * 4); raggi(Z, 0); varchi((1, 1, 1, 1)); muovi("cuore", CUORE_T, E3, CUORE_S); muovi("piazza"); muovi("terraS")
    for k, a in enumerate(ALI): A_[k].apri(74, 24, 1.0, 0); muovi("ala%d" % k, tuple(Rz(a) @ V(RA[0] + 46, 0, 8)), FA(a))
    for k, a in enumerate(PORTE): muovi("po%d" % k, tuple(Rz(a) @ V(RA[0] + 40, 0, 0)), Rz(a))
    for i in range(3):
        for q, g in enumerate((0, 120, 240)): muovi("sc%d_%d" % (i, q), tuple(Rz(g) @ V(RA[i + 1] + 14 - (0), 0, HA * (i + 1))), Rz(g))
    templi(424, .4, 14.5)


SOLO = ((.86, .87, .92), 2.4, 30)
def foto_volo():
    c, g = (560, -900, 330), (0, 0, 440); posizioni_volo(.6); mondo(300, 3400, 340, 260, libero=sgombra(c, g, 330)); lampada((0, 0, 60), (1, .86, .62), 60000, 30); ripresa(c, g, 25, 74, (900, 4600), .65, SOLO)
def foto_terra():
    c, g = (850, 330, 400), (0, 0, 84); posizioni_terra(); mondo(500, 3200, 300, 640, libero=sgombra(c, g, 660)); ripresa(c, g, 28, 60, (800, 3900), .65, SOLO)
def foto_vicino():
    c, g = (272, 372, 9), (20, 60, 100); posizioni_terra(); mondo(470, 2400, 160, 640, libero=sgombra(c, g, 640)); ripresa(c, g, 21, 64, (700, 3000), .65, SOLO)
def foto_fianco():
    c, g = (430, -190, 392), (90, 40, 430); posizioni_volo(.6); mondo(300, 2800, 200, 300); ripresa(c, g, 24, 74, (900, 4600), .65, SOLO)
FOTO = {"volo": foto_volo, "terra": foto_terra, "vicino": foto_vicino, "fianco": foto_fianco}


# ------------------------------------------------------------------ le foto degli interni (solo quello che si vede da dentro)
def costruisci_dentro():
    global casa; casa = lambda *a, **k: None
    with corpo("an0"): anello(0); [lampada(tuple(Rz(g) @ V(258, 0, 16)), (1, .82, .56), 9000, 4) for g in (52, 66, 74, 84, 94)]
    with corpo("an1"): anello(1)
    with corpo("an3"): anello(3)
    with corpo("cuore"): posa("cuore_o", lambda: P3(cuore_o)); lampada((0, 0, 0), (1, .84, .58), 90000, 16)
    with corpo("corte"): posa("dentro_corte", lambda: P3(corte)); [posa("dentro_custode", lambda: P3(lambda p: (tornio(p, MARMO, [(.1, 0), (150, 0), (150, 40), (118, 60), (118, 190), (150, 215), (150, 250), (.1, 250)], seg=32, smusso=5), statua(p, (0, 0, 250), 950))), tuple(Rz(k * 30 + 15) @ V(96, 0, 0)), Rz(k * 30 + 195)) for k in range(12)]; [lampada(tuple(Rz(k * 60) @ V(150, 0, 26)), (1, .86, .62), 40000, 10) for k in range(6)]
    [muovi("an%d" % i, (0, 0, HA * i)) for i in (0, 1, 3)]; muovi("cuore", CUORE_T, E3, CUORE_S)
def d_nave(): a = math.radians(60); g = math.radians(82); ripresa((math.cos(a) * 262, math.sin(a) * 262, 6.5), (math.cos(g) * 252, math.sin(g) * 252, 11), 20, 60, (200, 3000), .9, ((1, .9, .75), .4, 40))
def d_corte(): ripresa((150, 110, 7), (0, 0, 40), 19, 60, (400, 3000), .9, ((1, .9, .75), .4, 40))
def d_plancia(): ripresa((40, -16, 99), (0, 0, 99), 20, 60, (200, 3000), .9, ((1, .9, .75), .4, 40))
def foto_scala(): c, g = (352, -34, 40), (296, 2, 30); posizioni_terra(); mondo(400, 1800, 60, 620, libero=sgombra(c, g, 560)); ripresa(c, g, 22, 60, (900, 4200), 1.0)
FOTO["scala"] = foto_scala
FOTO.update(nave=d_nave, corte=d_corte, plancia=d_plancia)


# ------------------------------------------------------------------ i posti (a terra, in blocchi, gradi): 0 la poltrona in plancia, 1 l'ascensore giu', 2 su, 3 dove escono i soldati, 4 dove escono i mezzi, 5 il cuore, 6 dove si rinasce, 7 una porta
def posti():
    P = [(0, (-9.5, 0, 94), 0), (1, (75, 0, 0), 180), (2, (15.5, 0, 93), 180), (5, CUORE_T, 0), (6, (-120, 0, 0), 0)]
    for a in PORTE: P.append((4, tuple(Rz(a) @ V(RA[0] + 62, 0, 0)), a)); P.append((7, tuple(Rz(a) @ V(RA[0] + 52, 0, 0)), a))
    for a in TEMPLI: P.append((3, tuple(Rz(a + 14.5) @ V(424 - 52, 0, 0)), (a + 194.5) % 360))
    return P

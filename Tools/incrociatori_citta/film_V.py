# I due filmati dei Fnord.
def film_prepara(var):
    global NUV, PUF
    mondo(470, 2600, 200, 600, libero=sgombra((860, 380, 380), (0, 0, 80), 560, 50)); q = random.Random(5); t0 = .34 if var == "A" else .26
    NUV = [Polvere(t0, (0, 0, 0), 300 if var == "A" else 430, 44, .24 if var == "A" else .34, "polvere", .20 if var == "A" else .42, 3), Polvere(.52, (0, 0, 60), 150, 20, .22, "spore", .5, 4)]
    PUF = [(sbuffo("acido" if k % 3 else "spore", (0, 0, 0), 1, 0), q.uniform(-280, 280), q.uniform(-1, 1), q.random()) for k in range(60)]


def film(var, t):
    A = var == "A"; on = t * 9; ZT_ = ZC
    if A:
        at = fase(t, 0, .33); gi = cade(t, .22, .34); pos = V(-420 * (1 - fase(t, -.12, .30)), 60 * (1 - at), 330 * (1 - at) + (ZT_ + 78) * at); pos[2] = pos[2] * (1 - gi) + (ZT_ + 46) * gi; h = t - .34; pos[2] += -20 * math.exp(-h * 22) * math.cos(h * 60) if h > 0 else 0; pos[2] = pos[2] * (1 - fase(t, .42, .52)) + ZT_ * fase(t, .42, .52); R = Rz(8 * (1 - at)) @ Ry(-4 + 14 * math.sin(at * PI) * (1 - at) + 4 * fase(t, .2, .34))
        batti = (30 * math.sin(t * 95) + 6) * (1 - fase(t, .30, .40)); ap = 1 - fase(t, .36, .46); u = fase(t, .12, .30) * (1 - fase(t, .43, .52)); torri = [fase(t, .52 + .012 * (k // 2), .68 + .012 * (k // 2)) for k in range(12)]
        apr = [max(0, scatto(t, .50 + .014 * (NG - 1 - i), .70 + .014 * (NG - 1 - i))) for i in range(NG)]; cre = fase(t, .60, .97); trem = 1.6 * math.exp(-((t - .47) / .035) ** 2)
    else:
        gi = cade(t, 0, .26); h = t - .26; pos = mix((-620, -120, 780), (0, 0, ZT_ - 26), gi) + V(0, 0, 9 * math.exp(-h * 40) * abs(math.sin(h * 80)) if h > 0 else 0); su = fase(t, .40, .52); pos[2] += 60 * su * (1 - fase(t, .56, .66)) + 26 * fase(t, .56, .66); R = Rx(400 * (1 - fase(t, 0, .27))) @ Ry(26 * (1 - fase(t, .10, .27))); batti, ap = 0, 0
        u = [fase(t, .36 + .010 * ((k * 5) % 12), .42 + .010 * ((k * 5) % 12)) * (1 - fase(t, .56, .64)) for k in range(12)]; torri = [fase(t, .68 + .012 * (k // 2), .84 + .012 * (k // 2)) for k in range(12)]
        apr = [max(0, scatto(t, .56 + .022 * i, .70 + .022 * i)) for i in range(NG)]; cre = fase(t, .62, .98); trem = 0
    q = random.Random(int(t * 1000)); muovi("nave", pos + V(0, trem * q.uniform(-1, 1), trem * q.uniform(-1, 1)), R); spacca([max(0, a + trem * .012 * q.random()) for a in apr]); zampe(u, on, torri); ali_v(ap, batti); cresci(cre); med = float(np.mean([min(1, a) for a in apr])); muovi("pancia", (0, 0, -60 * med)); muovi("testa", (296 + 4 * med, 0, -4 - 46 * med), Ry(3)); bocca(fase(t, .78, .95) + .35 * math.exp(-((t - (.47 if A else .5)) / .04) ** 2)); muovi("coda", (-318, 0, 4 - 44 * med))
    for k, (x, e, d) in enumerate(NIDI): g = max(0, scatto(t, .80 + .02 * k, .95 + .012 * k)); muovi("nido%d" % k, (x, e * d, -4 * (1 - min(1, g))), Rz(90 * e), (g, g, g) if g > .02 else .001)
    for k, (x, y) in enumerate(CRIS): g = max(0, scatto(t, .78 + .018 * k, .92 + .013 * k)); muovi("cris%d" % k, (x, y, 0), Rz(x * 7), (g, g, g) if g > .02 else .001)
    g = fase(t, .55, .95); muovi("bava", (0, 0, -3 * (1 - g)), E3, (g, g, 1) if g > .02 else .001); g = fase(t, .90, 1); muovi("piazza", (-90 * (1 - g), 0, 0), E3, 1 if g > .01 else .001); [n.al(t) for n in NUV]
    aria = math.exp(-((t - .60) / .10) ** 2)
    for o, x, y, f in PUF: w = (t * 6 + f) % 1.0; cambia(o, V(x, y * (30 + 120 * w), pos[2] + 60 + 130 * w), 8 + 20 * w, .15 * (1 - w) ** 1.4 * min(1, w * 6) * aria)
    colpi = [(.34, 7), (.47, 2), (.56, 3)] if A else [(.26, 16), (.42, 3), (.60, 3)]
    macchina(t, [(0, (760, -560, 300), (-120, 10, 330), 23), (.32, (780, -120, 170), (0, 0, 170), 24), (.55, (800, 210, 330), (0, 0, 120), 26), (1, (860, 420, 620), (30, 6, 44), 29)] if A else [(0, (820, -260, 160), (-260, -40, 430), 20), (.24, (820, -120, 170), (0, 0, 120), 23), (.55, (800, 210, 330), (0, 0, 120), 26), (1, (860, 420, 620), (30, 6, 44), 29)], colpi, esp=.75, cielo=CIELOV)

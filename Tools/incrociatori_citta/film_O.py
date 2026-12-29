# I due filmati dei Fedeli.
def film_prepara(var):
    global NUV, PUF
    mondo(470, 2600, 200, 620, libero=sgombra((920, 380, 300), (0, 0, 100), 640, 50)); q = random.Random(5)
    NUV = [Polvere(.60, (0, 0, 0), 420, 40, .26, "polvere", .10, 3), Polvere(.605, (0, 0, 10), 330, 26, .22, "anima", .16, 4)] if var == "A" else [Polvere(tt, (0, 0, HA * i), RA[i] * 1.12, 34 - 5 * i, .18, "polvere" if i == 0 else "vapore", .16, i) for i, tt in enumerate((.30, .42, .53, .64))] + [Polvere(.84, (0, 0, 0), 430, 22, .10, "anima", .04, 9)]
    PUF = [(sbuffo("anima", (0, 0, 0), 1, 0), q.uniform(0, 360), q.random(), q.uniform(.2, 1)) for _ in range(90)]


def film(var, t):
    A = var == "A"; on = t * 7
    if A:
        giu = 1 - (1 - min(1, t / .60)) ** 1.7; z0 = ALTO * (1 - giu) * (1 - 0); pas = PASSO + (HA - PASSO) * fase(t, .20, .56); Z = [z0 + pas * i for i in range(4)]; ch = fase(t, .74, .90); incl = (1 - fase(t, .22, .56)) * 9; ruote = [(HA * .5 - 2 + 1.5 * fase(t, .5, .6), incl * (1 if i % 2 else -1), 40 + 70 * i + on * 30, on * 14 * (1 if i % 2 else -1) * (1 - fase(t, .4, .7) * .6)) for i in range(4)]
    else:
        TT = ((.16, .30), (.30, .42), (.42, .53), (.53, .64)); hov = ALTO + 6 * math.sin(on); Z = []; ruote = []
        for i, (a, b) in enumerate(TT): u = cade(t, a, b); h = t - b; Z.append((hov + PASSO * i) * (1 - u) + HA * i * u + (2.6 * math.exp(-h * 40) * abs(math.sin(h * 90)) if h > 0 else 0))
        for i in range(4): c = .64 + .045 * i; u = cade(t, c, c + .075); zr = (hov + PASSO * i + 14) * (1 - u) + (HA * i + 14.5) * u; ruote.append((zr - Z[i], (9 + 9 * fase(t, .2, .6)) * (1 - u) * (1 if i % 2 else -1), 40 + 70 * i + on * 40, on * (14 + (360 / 7 - 14) * fase(t, .15, .6)) * (1 if i % 2 else -1)))
    anelli(Z, ruote); g = 1 - fase(t, .18, .5) if A else 1 - fase(t, .52, .62); raggi([min(Z)] * 3 + [max(Z)] if False else Z, g if max(Z) - min(Z) > 5 else 0); c = 1 - fase(t, .26, .54) if A else 1.0; cu = fase(t, .16, .30); cs = c if A else 1 + (CUORE_S - 1) * cu; muovi("cuore", (0, 0, max(34, Z[0] - 74)) if A else tuple(mix((0, 0, Z[0] - 74), CUORE_T, cu) if t < .30 else CUORE_T), Rz(on * 60 * (360 / 420)), cs if cs > .01 else .001); varchi([fase(t, .80 + .02 * i, .90 + .02 * i) for i in range(4)])
    # le ali
    for k, a in enumerate(ALI):
        s = 1 if a < 180 else -1; b0, P0, R0_ = 76, V(RA[0] + 46, 0, Z[0] + 12), telaio_ala(a, on); fine = FA(a); Pf = V(RA[0] + 46, 0, 8)
        if A:
            w = fase(t, .10 + .02 * (k % 3), .36 + .02 * (k % 3)); o = fase(t, .62 + .025 * (k % 3), .84 + .025 * (k % 3)); bocc = FA(a) @ Rz(90) @ Ry(-24); ape = (88 * (1 - w) + 70 * w) * (1 - o) + 74 * o; ba = (4 * (1 - w) + 56 * w) * (1 - o) + 24 * o; R = giraR(giraR(R0_, bocc, w), fine, o); P = mix(P0, Pf + V(0, 0, Z[0]), max(w, o))
        else: o = fase(t, .60, .86); R = giraR(R0_, fine, o); hw = ALTO + 6 * math.sin(on) + 12; P = V(RA[0] + 46 + 30 * math.sin(o * PI), 0, hw * (1 - o) ** 1.2 + 8 * o); ape = 88 + 14 * math.sin(o * PI) - 14 * o; ba = 4 + 20 * o + 6 * math.sin(on + .8) * (1 - o)
        A_[k].apri(ape, ba); muovi("ala%d" % k, tuple(Rz(a) @ P), R)
    tz = fase(t, .22, .56) if A else fase(t, .62, .86)
    for k, a in enumerate(TEMPLI): z = (ALTO if not A else Z[0]) - 172; az = (a + 30) * (1 - tz) + (a + 14.5) * tz; d = 196 + (424 - 196) * fase(tz, 0, .6); muovi("te%d" % k, tuple(Rz(az) @ V(d, 0, max(.4, (max(z, 40) + 14 * math.sin(on + k)) * (1 - fase(tz, .3, 1)) + .4))), Rz(az))
    s0 = .76 if A else .80
    for i in range(3):
        for q, g_ in enumerate((0, 120, 240)): u = fase(t, s0 + .03 * (2 - i), s0 + .10 + .03 * (2 - i)); muovi("sc%d_%d" % (i, q), tuple(Rz(g_) @ V(RA[i + 1] + 14, 0, HA * (i + 1))), Rz(g_), (max(.02, u), 1, 1) if u > .01 else .001)
    u = fase(t, s0 + .08, s0 + .17); muovi("terraS", (0, 0, -31 * (1 - u)), E3, 1 if u > .01 else .001)
    for k, a in enumerate(PORTE): u = fase(t, s0 + .02 * k, s0 + .13 + .02 * k); muovi("po%d" % k, tuple(Rz(a) @ V(RA[0] + 40, 0, -78 * (1 - u))), Rz(a), 1 if u > .01 else .001)
    u = fase(t, .90, 1); muovi("piazza", tuple(Rz(60) @ V(-60 * (1 - u), 0, 0)), E3, 1 if u > .01 else .001); [n.al(t) for n in NUV]
    for o, a, f, q in PUF: w = (t * 5 + f) % 1.0; r = 60 + 260 * q; cambia(o, Rz(a + 60 * w) @ V(r, 0, Z[0] * (1 - w * .9) + 2), .7 + 1.5 * q, .85 * math.sin(w * PI) * (1 - fase(t, .5, .7)))
    colpi = [(.60, 3)] if A else [(.30, 9), (.42, 7), (.53, 6), (.64, 6)] + [(.715 + .045 * i, 2) for i in range(4)]
    macchina(t, [(0, (660, -960, 330), (0, 0, 440), 23), (.35, (1050, -330, 300), (0, 0, 280), 24), (.62, (960, 330, 300), (0, 0, 120), 26), (1, (850, 330, 400), (0, 0, 84), 28)] if A else [(0, (660, -960, 330), (0, 0, 440), 23), (.28, (1160, -300, 250), (0, 0, 360), 22), (.55, (1130, 180, 270), (0, 0, 320), 22), (.72, (1040, 330, 320), (0, 0, 210), 24), (1, (850, 330, 400), (0, 0, 84), 28)], colpi, esp=.6, sole=SOLO)

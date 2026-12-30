# I due filmati dei Seguaci. t da 0 (in volo) a 1 (citta' pronta).
CASC = [3, 0, 6, 1, 5, 2, 4]      # B: in che ordine piombano giu'
def _via():
    """A: la strada del serpente. Dritto, una spirale che scende, poi il cerchio a terra."""
    P = []; u = np.linspace(1, 0, 160)[:-1]
    for k in u: f = math.radians(-230 * k); r = R0 + 250 * k ** 1.35; P.append(V(math.cos(f) * r, math.sin(f) * r, ZT + 16 + 300 * k ** 1.45))
    d = unit(P[0] - P[1]); P = [P[0] + d * q + V(0, 0, 0) for q in np.linspace(2600, 10, 120)] + P; n0 = len(P)
    for f in np.radians(np.linspace(0, 330, 200)): P.append(V(math.cos(f) * R0, math.sin(f) * R0, ZT + 16))
    P = np.array(P); S_ = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); return P, S_, S_[n0]
def sulla_via(s):
    P, S_, _ = VIA; q = lambda x: V(*[np.interp(x, S_, P[:, k]) for k in range(3)]); a, b, c = q(s), q(s + 60), q(s - 60); y = unit(b - c); x = unit(np.cross(y, V(0, 0, 1))); z = np.cross(x, y); return a, np.stack([x, y, z], 1)


def tronco(var, i, t):
    """Dov'e' il troncone i al tempo t."""
    if var == "A":
        s1 = VIA[2] + R0 * math.radians(ANG[0]); q = 1 - min(1, t / .60); s = s1 - 1650 * q ** 1.9 - R0 * math.radians(45) * i; a, M = sulla_via(s); u = cade(t, .615 + .012 * i, .64 + .012 * i); h = t - (.64 + .012 * i); return a - V(0, 0, 16 * u - (2.2 * math.exp(-h * 60) * abs(math.sin(h * 130)) if h > 0 else 0)), M @ Ry(-7 * min(1, q * 3))
    k = CASC.index(i); a0, M0 = in_volo(i, 2.6 + t * 4); a0 = a0 + V(-330 + 330 * fase(t, -.1, .26), 0, 110); f, Mf = a_terra(i); u = fase(t, .20 + .010 * i, .43 + .008 * i); a = mix(a0, f + V(0, 0, 175), u) + Rz(ANG[i]) @ V(90, 0, 60) * math.sin(u * PI); M = giraR(M0, Mf, u) @ Ry(-16 * math.sin(u * PI))
    ti = .485 + .040 * k; g = cade(t, ti - .055, ti); h = t - ti; return a - V(0, 0, 175 * g) + V(0, 0, (5 * math.exp(-h * 42) * abs(math.sin(h * 95)) - 4 * math.exp(-h * 70)) if h > 0 else 0), M


def film_prepara(var):
    global VIA, QUOTA, NUV, PUF, SCIA
    QUOTA = 175; VIA = _via(); mondo(430, 2600, 210, 520, libero=sgombra((900, 330, 300), (0, 0, 60), 500, 50)); q = random.Random(5)
    NUV = [Polvere(.64 + .012 * i, a_terra(i)[0] * V(1, 1, 0), 120, 9, .16, alta=.25, seme=i) for i in range(NT)] + [Polvere(.70, (0, 0, 0), 150, 20, .20, seme=20)] if var == "A" else [Polvere(.485 + .040 * k, a_terra(i)[0] * V(1, 1, 0), 175, 13, .17, alta=.34, seme=i) for k, i in enumerate(CASC)] + [Polvere(.80, (0, 0, 0), 330, 34, .24, alta=.30, seme=20)]
    PUF = [(sbuffo("fumo", (0, 0, 0), 1, 0), i, u, k / 5 + q.random() * .1, q.uniform(-1, 1)) for i in range(NT) for u in SY for k in range(5)]; SCIA = [(sbuffo("fuoco" if k < 5 else "fumo", (0, 0, 0), 1, 0), k / 16) for k in range(16)]


def film(var, t):
    A = var == "A"; P = [tronco(var, i, t) for i in range(NT)]; [muovi("tr%d" % i, *P[i]) for i in range(NT)]; soffietti(P)
    colpo = lambda i: .64 + .012 * i if A else .485 + .040 * CASC.index(i)
    for i in range(NT): j = i * .012; c = .73 if A else .835; dettagli(i, max(0, scatto(t, c + j, c + .13 + j)), fase(t, colpo(i) - .10, colpo(i) - .03), fase(t, c + .07 + j, c + .15 + j if c + .15 + j < 1 else 1))
    a, M = P[0]; Ta, Ra = a + M @ V(0, 98, 34), M @ T_IN
    if A: u = fase(t, .20, .56); T = mix(Ta, (0, 0, 120), u) + V(0, 0, 90 * math.sin(u * PI)) - V(0, 0, 119 * cade(t, .58, .70)); tt = .70
    else: u = fase(t, .20, .47); T = mix(Ta, (0, 0, 250), u) + V(0, 0, 40 * math.sin(u * PI)) - V(0, 0, 249 * cade(t, .71, .80)); tt = .80
    R = giraR(Ra, E3, u); h = t - tt; T = T + V(0, 0, 4 * math.exp(-h * 45) * abs(math.sin(h * 100)) if h > 0 else 0); muovi("torre", T, R); zampe_torre(fase(t, tt - .20, tt - .06)); muovi("fiammaT", (0, 0, 0), E3, max(.001, (.75 + .25 * math.sin(t * 300)) * min(1, u * 5) * (1 - fase(t, tt - .02, tt))))
    muovi("coda", P[-1][0] + P[-1][1] @ V(0, -90, 0), P[-1][1]); vel = max(.001, (1 - fase(t, .25, .58)) * (.9 + .1 * math.sin(t * 260))) if A else max(.001, 1 - fase(t, .14, .24)); muovi("fiammeC", (0, 0, 0), E3, vel)
    ga = (0, -84) if u < .1 else (0, -84 * (1 - fase(t, tt - .15, tt + .05))); occhio_guarda(*ga, chiuso=-.5 + .75 * math.exp(-((t - tt) / .03) ** 2)); g = fase(t, tt + .005, tt + .09); muovi("piazza", (0, 0, -2 * (1 - g)), E3, (max(.001, g), max(.001, g), 1) if g > .002 else .001)
    g = scatto(t, .86, .97); muovi("gru_p", (0, 0, -66 * (1 - g)), E3, 1 if g > .01 else .001); muovi("mont_p", (0, 0, -98 * (1 - fase(t, .84, .98))), E3, 1 if t > .845 else .001); g = fase(t, .88, 1.0); muovi("carri", (64 * (1 - g), 0, 0), E3, 1 if g > .01 else .001); muovi("folla", s=1 if t > .93 else .001); [n.al(t) for n in NUV]
    for o, i, e, f, d in PUF:
        w = (t * 9 + f) % 1.0; a, M = tronco(var, i, max(0, t - w * .10)); cambia(o, a + M @ V(-24, e * 73, 104) + V(d * 6 * w - 14 * w, d * 9 * w, 4 + 46 * w), 7 + 26 * w, .42 * min(1, w * 8) * (1 - w) ** .8 * .8)
    for o, f in SCIA: w = (t * 14 + f) % 1.0 if f < .3 else (t * 11 + f) % 1.0; a, M = tronco(var, NT - 1, max(0, t - w * .03)); cambia(o, a + M @ V(0, -112 - 190 * w * vel, 28), 13 + 26 * w, .36 * (1 - w) ** 1.6 * min(1, vel * 1.5))
    colpi = [(.64 + .012 * i, 1.6) for i in range(NT)] + [(.70, 5)] if A else [(colpo(i), 5) for i in range(NT)] + [(.80, 13)]
    macchina(t, [(0, (1010, -420, 380), (120, -120, 260), 24), (.34, (960, 60, 380), (0, 0, 150), 26), (.62, (900, 330, 330), (0, 0, 84), 27), (1, (790, 330, 390), (0, 4, 66), 30)] if A else [(0, (1120, -420, 330), (40, 0, 270), 23), (.30, (1080, 120, 260), (0, 0, 290), 22), (.55, (1010, 380, 250), (0, 0, 230), 23), (.80, (900, 380, 300), (0, 0, 120), 26), (1, (790, 330, 390), (0, 4, 66), 30)], colpi, esp=.8, sole=FRED)

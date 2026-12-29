# EYE IN THE SKY - (Claude delle costruzioni) I COSTRUTTORI dei Fedeli e dei Fnord (Terra/EyeBuildSite.cpp). La gru dei Seguaci sta in gru_blender.py.
#   O  il corista: una statua che galleggia, la veste rotta in schegge, la bocca accesa che canta, dietro le spalle le canne d'organo a ventaglio
#        SM_COR_Corpo (origine al centro, z 0 = l'orlo della veste) / _Testa (nel collo) / _Braccio (nella spalla, y positiva; l'altro si specchia) / _Schegge (girano sotto la veste) / _Onda (il cerchio del canto) / _Coccio (la maceria che sale)
#   V  la larva: SM_LAR_Testa (origine alla nuca) / _Anello (origine al centro, lungo X 104) / _Coda (origine all'attacco) / _Goccia (la resina)
#   blender -b --factory-startup --python Tools/costruttori_blender.py -- <foto|fbx|prova> <O|V> <cartella>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from generatori_blender import *
from vesti_lib import *
import tempio_blender as TB
KO = 1.5; COLLO_O, SPALLA = V(0, 0, 163.0) * KO, V(0, 20.5, 151.0) * KO
RESINA = Mat((0.135, 0.150, 0.018), 0.07, 0.0, edge=(0.34, 0.42, 0.05), var=0.45)


def tela(p, mat, f, nu, nv, sp, bordo=None, rb=.8):
    grid_plate(p, mat, f, nu, nv, sp, trim=bordo, trim_r=rb)


def orlo(a): return 27 + 9 * math.sin(a * 3 + 1) + 7 * math.sin(a * 7 + 2) + 6 * (abs((a * 5.3) % 1 - .5) * 2)


def raggio(z): return float(np.interp(z, [v[1] for v in TB.VESTE[1:-1]], [v[0] for v in TB.VESTE[1:-1]]))


def O_Corpo():
    q = Pezzo(); g = np.random.default_rng(6)
    def ve(u, w): a = 2 * PI * u; z = 165 - (165 - orlo(a)) * w; r = raggio(z) + TB.pieghe(a, z); d = V(math.cos(a), .944 * math.sin(a), 0); return d * r + V(0, 0, z), unit(d)
    tela(q, MARMO, ve, 220, 90, 1.5); tornio(q, MARMO, [(.1, 160), (13, 161), (12, 164), (8, 167.5), (.1, 167.5)], seg=60, smusso=.6)
    pts = [ve(u, 1)[0] for u in np.linspace(0, 1, 140)]; loft(q, ORO, [x * V(1.01, 1.01, 1) for x in pts], [.75] * 140, (0, 0, 1), 8)   # l'orlo rotto, chiuso in oro
    loft(q, ANIMA, spline([V(0, 0, 118), V(2, 1, 70), V(-3, 2, 30), V(4, -2, -6), V(-1, 0, -34)], 40), np.interp(np.linspace(0, 1, 40), [0, .35, .62, 1], [6, 15, 13, .4]), (1, 0, 0), 24, disp=lambda t, th: 1 + .16 * np.sin(th * 3 + t * 17))   # l'anima che esce di sotto
    for k in range(9):
        a = 2 * PI * k / 9; tube(q, (ANIMA2, ANIMA3)[k % 2], [P2(a + t * 2.6, 15 * (1 - t) + 2 + 7 * math.sin(t * PI), 40 - 84 * t) for t in np.linspace(0, 1, 12)], 2.0, .2, seg=8, n=36)
    # la cintura, la stola con le note, il pettorale con l'occhio
    tornio(q, ORO, [(17, 106), (20.4, 107), (20.4, 112), (17, 113)], seg=90, smusso=.6, onda=lambda a: 1 + .012 * math.cos(24 * a)); mandorla(q, V(19.6, 0, 109.5), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 5.2, ORO, LUCE)
    for s in SY:
        ff = lambda u, w, s=s: (V(21.0 + 11.5 * max(0, w - .2) ** 1.3 * 1.25 + .9 * math.sin(u * PI * 2), s * (10.5 + (u - .5) * (8 + 3 * w)) * (1 - .25 * (1 - w) ** 2), 150 - 104 * w), unit(V(1, s * .25, .12))); tela(q, MARMO, ff, 14, 60, 1.2, ORO, .6)
        for k in range(7): c, n = ff(.5, .14 + .125 * k); mandorla(q, c + n * 1.5, V(0, 1, 0), V(0, 0, 1), n, 2.6, ORO, LUCE) if k % 2 == 0 else [loft(q, ORO, [c + n * 1.6 + V(0, e * 2.6, -2), c + n * 2.0 + V(0, 0, 2.4)], [.6, .4], tuple(n), 6) for e in SY]
        ball(q, MARMO, (0, s * 20, 151), (9.6, 9.2, 9.2), seg=40, ring=26)
        for k in range(4): shell(q, ORO if k in (0, 3) else MARMO, (0, s * 19.6, 149.6 + 1.3 * k), (13.4 - .8 * k, 14.4 - .8 * k, 12.6 - .7 * k), (0, 360), (16 + 14 * k, 40 + 14 * k), 1.0, OROS if 'OROS' in globals() else ORO, .45, nu=48, nv=7)
    for i in range(26): a = 2 * PI * i / 26; d = V(math.cos(a), .92 * math.sin(a), 0); loft(q, ORO, [d * 9.5 + V(0, 0, 163), d * 14.5 + V(0, 0, 160.4), d * 20.5 + V(0, 0, 154)], [(2.0, .8), (2.4, .9), (.4, .4)], tuple(V(-d[1], d[0], 0)), 10)
    for k in range(9):   # le crepe chiuse in oro
        a = 2 * PI * k / 9 + g.uniform(-.2, .2); z = orlo(a) + 1; P = []
        while z < g.uniform(74, 104): P.append(ve(a / (2 * PI) % 1, (165 - z) / (165 - orlo(a)))[0] + P2(a, .8, 0)); a += g.uniform(-.10, .10); z += g.uniform(4, 8)
        if len(P) > 3: tube(q, ORO, P, 1.0, .35, seg=7, n=len(P) * 4)
    # LE CANNE D'ORGANO: undici, a ventaglio dietro le spalle, con le bocche; le reggono due fasce d'oro con gli occhi
    n = 11; cima = []
    for i in range(n):
        u = (i - (n - 1) / 2) / ((n - 1) / 2); an = u * 58; R = Ry(-13) @ Rx(-an); L = 78 + 52 * math.cos(u * 1.35) + (9 if i % 2 else 0); r = 5.0 - 1.5 * abs(u); o = V(-21 - 2.5 * (1 - abs(u)), u * 12, 112 + 4 * (1 - abs(u)))
        tornio(q, ORO, [(.1, -13), (1.6, -13), (r, 9), (r, 13), (r, L), (r + .9, L + .6), (r + .9, L + 3), (r * .84, L + 3), (r * .80, L - 5), (.1, L - 6)], o, 40, R, .5); tornio(q, BUIO, [(.1, L - 5.6), (r * .80, L - 5.4), (.1, L - 5)], o, 24, R, .1)
        b = o + R @ V(r * .80, 0, 13); loft(q, LUCE, [b + R @ V(.4, -r * .55, 0), b + R @ V(.4, r * .55, 0)], [(1.0, 1.7), (1.0, 1.7)], tuple(R @ V(1, 0, 0)), 8); loft(q, ORO, [b + R @ V(.6, -r * .8, 3), b + R @ V(2.2, 0, 7.5), b + R @ V(.6, r * .8, 3)], [.8, .8, .8], (0, 0, 1), 8)
        for zz in (.34, .62, .9): ring_tube(q, MARMO if zz == .62 else ORO, np.array([o + R @ P2(t, r + .35, L * zz) for t in giro(30)]), .8, 8)
        cima.append((o, R, L, r))
    for zz, w in ((26, 2.6), (54, 2.0)): loft(q, ORO, spline([o + R @ V(r + .6, 0, zz) for o, R, L, r in cima], 70), np.stack([np.full(70, w), np.full(70, .9)], 1), (0, 0, 1), 10); [mandorla(q, cima[i][0] + cima[i][1] @ V(cima[i][3] + 2.0, 0, zz), cima[i][1] @ V(0, 1, 0), cima[i][1] @ V(0, 0, 1), cima[i][1] @ V(1, 0, 0), w * 1.35, MARMO, LUCE) for i in range(1, n, 3)]
    loft(q, MARMO, spline([V(-15, 0, 146), V(-22, 0, 134), V(-22, 0, 116), V(-14, 0, 100)], 24), np.stack([np.interp(np.linspace(0, 1, 24), [0, .5, 1], [7, 15, 6]), np.full(24, 4.5)], 1), (0, 1, 0), 22, exp=2.6)
    p = Pezzo(); p.join(q, s=KO); return scolpisci(p, MAR, 3.6, 110000, 1.0, 1.4)


def O_Testa():
    """Il capo rovesciato indietro, la bocca aperta e accesa. Origine alla base del collo."""
    te = TB.testa()
    for A in te.v:
        A = np.asarray(A) if not isinstance(A, np.ndarray) else A; x, y, z = A[:, 0].copy(), A[:, 1].copy(), A[:, 2].copy(); f = np.clip((x - 5.5) / 3, 0, 1)
        giu = f * np.exp(-(y / 5.2) ** 4) * np.clip((15.2 - z) / 1.6, 0, 1) * np.clip((z - 4) / 4, 0, 1); A[:, 2] -= giu * 2.6   # la mandibola scende
        A[:, 0] -= f * 6.5 * np.exp(-((y / 2.35) ** 2 + ((A[:, 2] - 14.0) / 2.5) ** 2) ** 2)   # la bocca
    ball(te, ANIMA, (6.4, 0, 14.0), (2.6, 2.2, 2.4), seg=24, ring=16); ring_tube(te, ORO, np.array([V(11.3 - .16 * abs(math.sin(t)) - .5 * math.cos(t) ** 2, 2.75 * math.cos(t), 14.0 + 3.1 * math.sin(t)) for t in giro(48)]), .42, 8)
    for s in SY:   # le lacrime d'oro e gli occhi chiusi
        loft(te, ORO, spline([V(10.6, s * 3.7, 21.6), V(11.2, s * 3.9, 18), V(10.3, s * 4.3, 13), V(8.6, s * 4.6, 9)], 18), np.linspace(.5, .22, 18), (1, 0, 0), 7); loft(te, ORO, spline([V(10.5, s * 1.9, 22.2), V(11.0, s * 3.6, 21.5), V(9.9, s * 5.4, 22.3)], 14), np.linspace(.35, .35, 14), (1, 0, 0), 7)
    p = Pezzo(); p.join(te, R=Ry(-16), s=KO); return p


def O_Braccio():
    """Alzato e piegato, il palmo in su; la manica larga che pende. Origine nella spalla."""
    q = Pezzo(); A = spline([V(0, 0, 0), V(8, 14, -8), V(17, 25, -5), V(24, 30, 12), V(28, 33, 27)], 40); loft(q, MARMO, A[:22], np.interp(np.linspace(0, 1, 22), [0, .5, 1], [8.6, 7.2, 6.4]), (0, 0, 1), 30, disp=lambda t, th: 1 + .06 * np.sin(th * 7 + t * 5)); loft(q, MARMO, A[18:], np.interp(np.linspace(0, 1, 22), [0, .3, 1], [5.2, 4.8, 3.0]), (1, 0, 0), 26)
    for k, t in enumerate((.62, .72, .80)): c = A[int(t * 39)]; tornio(q, ORO, [(3.6, -1), (5.9 - .5 * k, -1), (5.9 - .5 * k, 1), (3.6, 1)], c, 36, verso(A[int(t * 39) + 1] - A[int(t * 39) - 1]), .3)
    def man(u, w): i = 6 + u * 22; c = np.array([np.interp(i, range(40), A[:, k]) for k in range(3)]); return c + V(2.4 * math.sin(u * 14) * w, 1.8 * math.sin(u * 11 + 1) * w, -6 - w * (38 * math.sin(max(.02, u) * PI) ** .6 + 5 * math.sin(u * 19))), unit(V(.7, -.7, .1))
    tela(q, MARMO, man, 60, 40, 1.4, ORO, .7)
    d = unit(A[-1] - A[-4]); lato = unit(np.cross(d, V(1, 0, 0))); su = unit(np.cross(lato, d)); o = A[-1]; loft(q, MARMO, [o - d * 2, o + d * 3, o + d * 9], [(3.0, 2.4), (4.6, 2.0), (4.2, 1.5)], tuple(lato), 22)   # il palmo
    for k in range(4): b = o + d * 8.6 + lato * (k - 1.5) * 2.2; e = lato * (k - 1.5) * .16; L = (8.6, 10.2, 9.8, 7.6)[k]; f = spline([b, b + (d + e) * L * .5 - su * .4, b + (d + e) * L * .8 + su * 1.0, b + (d + e * 1.2) * L + su * 2.4], 16); loft(q, MARMO, f, np.interp(np.linspace(0, 1, 16), [0, .34, .42, .7, .76, 1], [1.12, 1.0, 1.08, .92, .96, .45]), tuple(lato), 12)
    b = o + d * 2 - lato * 4; loft(q, MARMO, spline([b, b - lato * 3.4 + d * 3, b - lato * 4.4 + d * 7.4 + su], 14), np.interp(np.linspace(0, 1, 14), [0, .5, 1], [1.5, 1.2, .5]), tuple(d), 12); mandorla(q, o + d * 5.5 + su * 1.8, lato, d, su, 1.9, ORO, LUCE)   # l'occhio nel palmo
    p = Pezzo(); p.join(q, s=KO); return scolpisci(p, MAR, 3.2, 30000, .8, 1.6)


def O_Schegge():
    """I pezzi della veste che le girano sotto, con gli orli d'oro. Origine al centro dell'orlo."""
    q = Pezzo(); g = np.random.default_rng(12)
    for k in range(22):
        a = 2 * PI * k / 22 + g.uniform(-.1, .1); z = 20 - 46 * g.random() ** .8; r = raggio(max(0, z)) + g.uniform(-3, 5) - max(0, -z) * .34; w, h = g.uniform(4, 9) * (1 + z / 60), g.uniform(6, 15); T_ = P2(a + PI / 2, 1, 0); N = P2(a, 1, 0); Q = Rz(gr(a) + g.uniform(-16, 16)) @ Ry(g.uniform(-14, 14)) @ Rx(g.uniform(-22, 22)); c = N * r + V(0, 0, z)
        m = 7; an = np.sort(g.uniform(0, 2 * PI, m)); pt = [V(0, w * math.cos(t) * g.uniform(.7, 1.1), h * math.sin(t) * g.uniform(.7, 1.1)) for t in an]
        f = lambda u, v: (lambda e: (c + Q @ (e + V(-(e[1] ** 2) * .022 + .5 * math.sin(e[1] * 1.3), 0, 0)), Q @ V(1, 0, 0)))(np.array([np.interp((u * m) % m, range(m + 1), [x[i] for x in pt + pt[:1]]) for i in range(3)]) * max(.02, v)); tela(q, MARMO, f, 42, 8, 1.5, ORO, .45)
    for k in range(26): a = g.uniform(0, 2 * PI); ball(q, ORO if k % 3 else ANIMA2, P2(a, g.uniform(4, 30), g.uniform(-34, 14)), tuple(V(1, 1, 1) * g.uniform(.5, 1.3)), seg=8, ring=6)
    p = Pezzo(); p.join(q, s=KO); return scolpisci(p, MAR, 3.6, 34000, .8, 1.6)


def O_Onda():
    """Il cerchio del canto: un filo d'oro acceso con le note. Raggio 100, si allarga nel gioco."""
    p = Pezzo(); n = 240; ring_tube(p, ANIMA2, np.array([P2(a, 100 + 1.1 * math.sin(a * 24), 1.6 * math.sin(a * 16)) for a in giro(n)]), .55, 8); ring_tube(p, ANIMA3, np.array([P2(a, 93 + .8 * math.sin(a * 30 + 1), 1.2 * math.sin(a * 20)) for a in giro(n)]), .28, 6)
    for k in range(24): a = 2 * PI * k / 24; h = 3.4 if k % 3 == 0 else 1.8; loft(p, ANIMA2, [P2(a, 100, -h), P2(a, 100, h * 1.6)], [.4, .1], P2(a, 1, 0), 6)
    return p


def O_Coccio():
    """La maceria che sale: un pezzo di marmo scheggiato con la frattura d'oro, circa 50 cm."""
    p = Pezzo(); g = np.random.default_rng(5); H = np.array([unit(V(math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z) + g.normal(size=3) * .22) for z, a in ((1 - 2 * (k + .5) / 11, 2.4 * k) for k in range(11))]); D = g.uniform(.52, 1.0, 11); D[2] = .42; D[7] = .46   # undici facce spaccate, due piu' a fondo
    def f(d):
        k = H @ np.asarray(d); r = min((D[i] / k[i] for i in range(11) if k[i] > .12), default=1.4); u = np.asarray(d); return min(1.45, r) * (1 + .012 * math.sin(u[0] * 5 + u[1] * 7 + 2 * math.sin(u[2] * 6)) + .006 * math.sin(u[2] * 13 + 3 * math.sin(u[0] * 7)))
    ball(p, MARMO, (0, 0, 0), (27, 21, 18), seg=120, ring=84, disp=f)
    b = p.bvh()
    for k in range(4):
        ax = unit(g.normal(size=3)); u = unit(np.cross(ax, V(.3, 1, .2))); v = np.cross(ax, u); P = []
        for t in np.linspace(0, PI * g.uniform(.6, 1.3), 40):
            d = unit(u * math.cos(t) + v * math.sin(t) + ax * .16 * math.sin(t * 9 + k)); h = b.ray_cast(Vector(d * 60), Vector(-d), 90)
            if h[0] is not None: P.append(V(*h[0]) + d * .25)
        if len(P) > 5: tube(p, ORO, P, .9, .5, seg=7, n=len(P) * 2)
    return scolpisci(p, MAR, 2.6, 16000, 1.0, 1.2)


# ================================================================================================ FNORD: LA LARVA
def gonfio(t, th, f=0.0): return 1 + .045 * np.sin(t * 19 + f) + .035 * np.sin(th * 3 + t * 5 + f) + .02 * np.sin(th * 9 - t * 7)


def zampotto(p, b, d, L, g):
    """Una zampa corta di carne con la corona di uncini."""
    q = spline([b, b + d * L * .5 + V(0, 0, -L * .16), b + d * L * .62 + V(0, 0, -L)], 24); loft(p, LARVA, q, np.interp(np.linspace(0, 1, 24), [0, .25, .5, .8, .9, 1], [13, 11.5, 9, 7.6, 9.4, 8.0]), (1, 0, 0), 26, disp=lambda t, th: 1 + .07 * np.sin(t * 40))
    for a in giro(9): u = P2(a, 1, 0); c = q[-1] + V(0, 0, 1.5) + u * 6.6; loft(p, CHITV, [c, c + u * 4 + V(0, 0, -2.4), c + u * 3.2 + V(0, 0, -7.4)], [1.5, 1.1, .15], tuple(P2(a + PI / 2, 1, 0)), 8)


def V_Anello():
    """Un segmento lungo 104 (da -52 a 52): le pieghe della pelle entrano in quelle del vicino."""
    p = Pezzo(); g = np.random.default_rng(8); S0 = 54; t = np.linspace(0, 1, S0); X = -66 + 132 * t; r = np.interp(t, [0, .08, .2, .5, .8, .92, 1], [50, 66, 80, 88, 80, 66, 50]); q = np.stack([X, 0 * X, 3 * np.sin(t * PI)], 1)
    loft(p, LARVA, q, np.stack([r, r * .88], 1), (0, 1, 0), 110, disp=lambda t, th: gonfio(t, th))
    pt = lambda x, a, k=1.0: (lambda rr: V(x, math.cos(a) * rr * k, 3 + math.sin(a) * rr * .88 * k))(float(np.interp(x, X, r)))
    for x0, w0 in ((-24, 25), (22, 27)):   # le piastre sul dorso, con le creste e le spine
        def pi(u, w, x0=x0, w0=w0): a = .52 + (PI - 1.04) * u; x = x0 + (w - .5) * 2 * w0 * (1 - .22 * abs(u - .5) * 2); return pt(x, a, 1.085 + .045 * math.sin(w * PI) + .02 * math.cos(u * PI * 10) * math.sin(w * PI)), unit(V((w - .5) * .5, math.cos(a), math.sin(a)))
        grid_plate(p, CHITV, pi, 72, 22, 3.6, trim=CHIT2, trim_r=1.3)
        for k in range(7): a = .72 + (PI - 1.44) * k / 6; c = pt(x0 + 6, a, 1.10); d = unit(V(-.55, math.cos(a), math.sin(a))); L = 21 if k % 2 else 34; loft(p, OSSO if k % 2 == 0 else CHIT2, spline([c - d * 3, c + d * L * .5, c + d * L + V(-L * .42, 0, 0)], 14), np.interp(np.linspace(0, 1, 14), [0, .3, 1], [5.4, 3.8, .35]), (1, 0, 0), 12)
    for s in SY:
        a = PI / 2 - s * 1.42; c = pt(0, a, 1.0); n = unit(V(0, math.cos(a), math.sin(a))); Z = verso(n)   # lo spiracolo acceso, il labbro, le vene
        ring_tube(p, GOLA, np.array([c + Z @ V(10.5 * math.cos(t), 7.0 * math.sin(t), 0) for t in giro(40)]), 3.4, 12); ball(p, ACI, c - n * 1.0, (9.6, 6.4, 3.4), Z, seg=26, ring=14); ball(p, NERO, c + n * 2.2, (1.9, 5.0, 1.2), Z, seg=12, ring=8)
        for k in range(9): a2 = a + g.uniform(-.9, .9); x2 = g.uniform(-44, 44); P = [c + n * .4 + V(4 * math.copysign(1, x2), 0, 0)] + [pt(x2 * f, a + (a2 - a) * f ** .8 + .10 * math.sin(f * 9 + k), 1.004) for f in np.linspace(.32, 1, 6)]; tube(p, (CARNE, ACID, PALLIDA)[k % 3], P, 1.9, .3, seg=7, n=30)
        for x in (-26, 24): zampotto(p, pt(x, -PI / 2 + s * .72, .92), unit(V(0, s * .8, -.1)), 34, g)
        for k in range(10): a3 = PI / 2 - s * g.uniform(1.0, 2.0); c = pt(g.uniform(-40, 40), a3, 1.0); d = unit(V(g.uniform(-.4, .1), math.cos(a3), math.sin(a3))); loft(p, CHIT2, [c, c + d * 9, c + d * g.uniform(16, 26) + V(0, 0, -4)], [.8, .5, .1], (1, 0, 0), 6)
    for k in range(13): a = g.uniform(0, 2 * PI); c = pt(g.uniform(-40, 40), a, 1.0); w = g.uniform(3, 6.5); ball(p, PALLIDA if k % 2 else ACID, c, (w, w, w * .6), verso(unit(V(0, math.cos(a), math.sin(a)))), seg=16, ring=10)
    return scolpisci(p, {**VIV, id(LARVA): 'ventre'}, 4.6, 80000, 1.0, .9)


def V_Testa():
    """La testa: una corazza nera, sei occhi, quattro mandibole attorno alla filiera che sputa resina. Origine alla nuca, guarda +X; la punta della filiera a (168, 0, -6)."""
    p = Pezzo(); q = spline([V(-26, 0, 4), V(12, 0, 8), V(62, 0, 9), V(104, 0, 2), V(124, 0, -4)], 44); r = np.interp(np.linspace(0, 1, 44), [0, .16, .42, .7, .9, 1], [52, 70, 74, 58, 38, 22])
    loft(p, CHITV, q, np.stack([r, r * .86], 1), (0, 1, 0), 110, exp=2.3, disp=lambda t, th: 1 + .05 * np.cos(th * 2 - PI) ** 6 + .025 * np.sin(t * 34) + .05 * np.exp(-(((th - PI / 2 + PI) % (2 * PI) - PI) / .10) ** 2)); b = p.bvh()
    def sup(o, d): h = b.ray_cast(Vector(V(*o) + unit(V(*d)) * 200), Vector(-unit(V(*d))), 260); return V(*h[0]), V(*h[1])
    loft(p, LARVA, spline([V(-40, 0, 2), V(-18, 0, 3), V(6, 0, 5)], 16), np.interp(np.linspace(0, 1, 16), [0, .5, 1], [54, 68, 60]), (0, 1, 0), 80, disp=lambda t, th: gonfio(t, th, 1))
    for s in SY:
        for x, z, w in ((66, .52, 11.5), (88, .30, 9.0), (44, .74, 7.5), (74, .98, 6.0)):
            c, n = sup((x, 0, 6), (0, s * math.cos(z), math.sin(z))); n = n if n @ V(0, s, .3) > 0 else -n; Z = verso(n); ring_tube(p, CHIT2, np.array([c + Z @ P2(t, w * 1.05, 0) for t in giro(36)]), w * .22, 10); ball(p, ACI, c, (w, w, w * .75), Z, seg=30, ring=20); ball(p, NERO, c + n * w * .58, (w * .22, w * .62, w * .24), Z, seg=14, ring=10)
        for k, (z0, L, w) in enumerate(((16, 74, 11), (-24, 66, 10))):   # le mandibole, coi denti
            m = spline([V(100, s * 26, z0), V(132, s * 52, z0 * 1.35), V(164, s * 46, z0 * 1.2), V(178, s * 15, z0 * .62)], 34); loft(p, OSSO, m, np.stack([np.interp(np.linspace(0, 1, 34), [0, .4, 1], [w, w * .82, .8]), np.interp(np.linspace(0, 1, 34), [0, .4, 1], [w * .7, w * .55, .5])], 1), (0, 0, 1), 20, disp=lambda t, th: 1 + .06 * np.sin(t * 46)); ball(p, GOLA, m[1], w * 1.25, seg=22, ring=14); ring_tube(p, CHIT2, np.array([m[3] + verso(m[4] - m[2]) @ P2(t, w * .98, 0) for t in giro(30)]), w * .2, 8)
            for j in range(5): c = m[12 + j * 4]; e = unit(V(150, 0, 0) - c); loft(p, OSSO, [c, c + e * (13 - j * 1.7), c + e * (17 - j * 2) + V(4, 0, 0)], [w * .32, w * .18, .2], (0, 0, 1), 9)
        for k in range(5): c, n = sup((8 + k * 20, 0, 6), (0, s * .55, 1)); d = unit(V(-.7, s * .45, .8)); L = 40 - 4 * k; loft(p, OSSO if k % 2 else CHIT2, spline([c - d * 3, c + d * L * .5, c + d * L + V(-L * .35, 0, -2)], 14), np.interp(np.linspace(0, 1, 14), [0, .3, 1], [6.5 - .5 * k, 4.4, .35]), (0, 1, 0), 12)
        loft(p, CHIT2, spline([V(96, s * 20, 30), V(124, s * 40, 56), V(166, s * 54, 60), V(196, s * 74, 42)], 40), np.interp(np.linspace(0, 1, 40), [0, .1, 1], [4, 2.6, .4]), (0, 0, 1), 10, disp=lambda t, th: 1 + .24 * np.sin(t * 90))   # le antenne
    f = spline([V(112, 0, -4), V(134, 0, -4), V(152, 0, -6), V(168, 0, -6)], 26); loft(p, CARNE, f, np.interp(np.linspace(0, 1, 26), [0, .3, .7, .86, 1], [22, 18, 12, 14, 10]), (0, 0, 1), 34, disp=lambda t, th: 1 + .08 * np.sin(t * 42) + .06 * np.sin(th * 6)); ring_tube(p, GOLA, np.array([V(169, 8.5 * math.cos(t), -6 + 8.5 * math.sin(t)) for t in giro(36)]), 3.4, 12); ball(p, RESINA, (166, 0, -6), (5, 8, 8), seg=20, ring=14)
    for k in range(7): a = 2 * PI * k / 7; o = V(166, 9 * math.cos(a), -6 + 9 * math.sin(a)); L = 14 + 10 * (k * 3 % 4); loft(p, RESINA if k % 3 else ACID, spline([o, o + V(5, 0, -L * .3), o + V(4, 0, -L)], 14), np.interp(np.linspace(0, 1, 14), [0, .5, .82, 1], [2.6, 1.0, 2.6, .3]), (1, 0, 0), 9)   # la bava
    return scolpisci(p, {**VIV, id(LARVA): 'ventre'}, 4.4, 80000, 1.0, 1.0)


def V_Coda():
    """La sacca della resina: gonfia, si vede il liquido acceso fra le vene. Origine all'attacco, va verso -X per 230."""
    p = Pezzo(); g = np.random.default_rng(21); S0 = 70; t = np.linspace(0, 1, S0); q = spline([V(14, 0, 2), V(-40, 0, 12), V(-110, 0, 30), V(-176, 0, 34), V(-232, 0, 22)], S0); r = np.interp(t, [0, .10, .22, .5, .74, .9, 1], [50, 68, 80, 104, 92, 44, 4])
    loft(p, RESINA, q, np.stack([r, r * .92], 1), (0, 1, 0), 120, disp=lambda t, th: gonfio(t, th, 2)); b = p.bvh()
    pt = lambda s, a, k=1.0: (lambda c, rr: c + V(0, math.cos(a) * rr * k, math.sin(a) * rr * .92 * k))(np.array([np.interp(s, t, q[:, i]) for i in range(3)]), float(np.interp(s, t, r)))
    def su(s, a, alto=0.0):   # sulla pelle vera (gonfia e storta), non sul cilindro ideale
        o, e = pt(s, a, 0.0), pt(s, a, 1.0); d = unit(e - o); h = b.ray_cast(Vector(o + d * 220), Vector(-d), 260); return (V(*h[0]) if h[0] is not None else e) + d * alto
    loft(p, LARVA, q[:18], np.stack([r[:18] * 1.03, r[:18] * .95], 1), (0, 1, 0), 90, disp=lambda t, th: gonfio(t, th, 1))
    for k in range(15):   # le nervature e le vene che la stringono
        a0 = 2 * PI * k / 15; P = [su(s, a0 + .16 * math.sin(s * 9 + k * 1.7), 1.6 * (1 - s)) for s in np.linspace(.20, .965, 40)]; loft(p, (CARNE, LARVA, GOLA)[k % 3], spline(P, 110), np.interp(np.linspace(0, 1, 110), [0, .5, 1], [6.4, 3.4, 1.4]) * (1 if k % 3 else 1.25), (1, 0, 0), 14)
        for j in range(3): s0 = .3 + .19 * j + g.uniform(-.05, .05); tube(p, CARNE, [su(s0 + .09 * f + .012 * math.sin(f * 11 + k), a0 + .16 * math.sin((s0 + .09 * f) * 9 + k * 1.7) + f * 2 * PI / 15, .4) for f in np.linspace(0, 1, 16)], 2.1, 1.3, seg=9, n=44)
    for k in range(34):   # le bolle accese sotto la pelle, a grappoli: grandi in basso, dove la resina si posa
        a = g.normal(-PI / 2, 1.15); s = g.uniform(.3, .9); w = g.uniform(3.2, 7.5) if k % 4 else g.uniform(9, 14); ball(p, (ACID, RESINA, ACID, ACI)[k % 4], su(s, a, -.25 * w), (w, w, w * .55), verso(unit(V(0, math.cos(a), math.sin(a)))), seg=26, ring=16)
    for x0, w0 in ((.13, .05), (.24, .05)):
        def pi(u, w, x0=x0, w0=w0): a = .50 + (PI - 1.0) * u; return pt(x0 + (w - .5) * 2 * w0, a, 1.06 + .04 * math.sin(w * PI)), unit(V(0, math.cos(a), math.sin(a)))
        grid_plate(p, CHITV, pi, 72, 16, 3.6, trim=CHIT2, trim_r=1.3)
        for k in range(5): a = .8 + (PI - 1.6) * k / 4; c = pt(x0, a, 1.08); d = unit(V(-.7, math.cos(a), math.sin(a))); loft(p, OSSO, spline([c - d * 3, c + d * 18, c + d * 36 + V(-14, 0, 0)], 14), np.interp(np.linspace(0, 1, 14), [0, .3, 1], [5.4, 3.8, .35]), (1, 0, 0), 12)
    for s in SY: loft(p, CHITV, spline([V(-196, s * 26, 34), V(-236, s * 38, 40), V(-268, s * 24, 58)], 20), np.interp(np.linspace(0, 1, 20), [0, .3, 1], [9, 6.5, .4]), (0, 0, 1), 14); zampotto(p, pt(.16, -PI / 2 + s * .72, .9), unit(V(0, s * .8, -.1)), 34, g)
    return scolpisci(p, {**VIV, id(LARVA): 'ventre'}, 5.0, 90000, 1.0, .9)


def V_Goccia():
    """Uno sputo di resina: la palla e i fili dietro. Vola verso +X, circa 40 cm."""
    p = Pezzo(); ball(p, RESINA, (0, 0, 0), (16, 10.5, 10.5), seg=48, ring=32, disp=lambda d: 1 + .05 * math.sin(d[0] * 4 + d[1] * 5) + .04 * math.sin(d[2] * 6 + d[0] * 3)); g = np.random.default_rng(2)
    for o, w in (((7, 3, 4), 5.2), ((1, -5, 3), 4.4), ((-3, 3, -5), 5.0), ((9, -2, -4), 3.6)): ball(p, ACI, V(*o) * 1.18, (w, w, w), seg=20, ring=12)   # le bolle accese
    for k in range(7): a = 2 * PI * k / 7 + .3; d = V(0, math.cos(a), math.sin(a)); L = g.uniform(20, 46); loft(p, RESINA if k % 3 else ACID, spline([d * 5.5 + V(-5, 0, 0), d * 6.5 + V(-8 - L * .3, 0, 0), d * g.uniform(3, 8) + V(-8 - L * .75, 0, -2), d * g.uniform(2, 8) + V(-8 - L, 0, -3)], 40), np.interp(np.linspace(0, 1, 40), [0, .25, .6, .84, .93, 1], [5.2, 2.6, .8, 1.5, 1.2, .1]), (0, 0, 1), 14)
    return p


PZ = {"O": {"Corpo": (O_Corpo, 60000), "Testa": (O_Testa, 40000), "Braccio": (O_Braccio, 20000), "Schegge": (O_Schegge, 20000), "Onda": (O_Onda, 20000), "Coccio": (O_Coccio, 5000)},
      "V": {"Testa": (V_Testa, 50000), "Anello": (V_Anello, 40000), "Coda": (V_Coda, 50000), "Goccia": (V_Goccia, 4000)}}
if __name__ == "__main__":
    modo, chi, out = sys.argv[sys.argv.index("--") + 1:][:3]; os.makedirs(out, exist_ok=True); clear(); P = {k: f() for k, (f, _) in PZ[chi].items()}
    for k, q in P.items(): print("PEZZO", chi, k, "triangoli", sum(len(f) - 2 for f in q.f), flush=True)
    if modo == "fbx": export_fbx([leggero(to_object(finish(q, ao_rays=20, ao_dist=30), "SM_%s_%s" % ("COR" if chi == "O" else "LAR", k)), PZ[chi][k][1]) for k, q in P.items()], out); sys.exit()
    M = lambda s: np.diag(V(1.0, s, 1.0))
    if chi == "O":
        L = [(P["Corpo"], E3, V(0, 0, 60), 1.0), (P["Schegge"], E3, V(0, 0, 60), 1.0), (P["Testa"], E3, COLLO_O + V(0, 0, 60), 1.0), (P["Onda"], E3, V(0, 0, 60 + 200), 1.7)] + [(P["Braccio"], M(s) @ Rx(6), V(0, 0, 60) + SPALLA * V(1, s, 1), 1.0) for s in SY] + [(P["Coccio"], Rx(40 * k) @ Rz(70 * k), V(110 - 30 * k, 150 - 95 * k, 60 + 34 * k), .8) for k in range(4)]
        foto_di(L, os.path.join(out, "COS_O.png"), (0, 0, 215), 640, yaw=24, pitch=4, size=(1200, 1300), ao=30); foto_di(L, os.path.join(out, "COS_O_viso.png"), (0, 0, 305), 230, yaw=20, pitch=2, size=(1100, 900), ao=14); foto_di(L, os.path.join(out, "COS_O_dietro.png"), (0, 0, 215), 620, yaw=205, pitch=8, size=(1100, 1200), ao=30)
    else:
        import itertools
        n = 6; X = 0.0; L = [(P["Testa"], Ry(-14), V(0, 0, 118), 1.0)]
        for k in range(n): u = k / n; z = 100 + 10 * math.sin(k * 1.5); L.append((P["Anello"], Rz(6 * math.sin(k * .9)) @ Ry(8 * math.cos(k * 1.5)), V(-62 - 104 * k, 26 * math.sin(k * .8), z), .92 + .12 * math.sin(u * PI)))
        L.append((P["Coda"], Rz(8), V(-62 - 104 * (n - .5) + 4, 26 * math.sin((n - .5) * .8), 104), 1.05)); L += [(P["Goccia"], Ry(-20 - 9 * k), V(210 + 85 * k, 0, 140 + 24 * k - 4 * k * k), 1.0) for k in range(3)]
        foto_di(L, os.path.join(out, "COS_V.png"), (-240, 0, 110), 980, yaw=48, pitch=14, size=(1700, 950), ao=30); foto_di(L, os.path.join(out, "COS_V_testa.png"), (70, 0, 118), 330, yaw=34, pitch=8, size=(1200, 950), ao=16); foto_di(L, os.path.join(out, "COS_V_coda.png"), (-740, 0, 120), 480, yaw=130, pitch=14, size=(1200, 900), ao=16)

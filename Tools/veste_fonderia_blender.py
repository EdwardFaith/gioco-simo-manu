# EYE IN THE SKY - (Claude delle costruzioni) LA VESTE DELLA FONDERIA DEI SEGUACI: lamiere ribattute, tubi, ingranaggi, la bocca del forno coi denti.
# Misure della caserma di quartiere (FForgeDim in Terra/EyeFactionHalls.cpp, 1 blocco = 50 cm). x = in fuori, y = lungo il muro, z = in alto.
#   blender -b --factory-startup --python Tools/veste_fonderia_blender.py -- <foto|fbx> <cartella> [pezzi]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
B = 50.0; ARCO = 2 * PI / 12
MATT = Mat((0.135, 0.060, 0.042), 0.82, 0.0, edge=(0.22, 0.12, 0.09), var=0.5)
LAMA = Mat((0.074, 0.074, 0.080), 0.50, 0.75, edge=(0.27, 0.27, 0.27), var=0.4)
VETROF = Mat((0.80, 0.13, 0.035), 0.3, 0.0, glow=0.42, var=0.2)
VETROS = Mat((0.045, 0.030, 0.030), 0.16, 0.2, var=0.3)
OTTONE = Mat((0.21, 0.135, 0.055), 0.34, 0.9, edge=(0.42, 0.30, 0.14), var=0.4)
caso = np.random.RandomState


def specchia(p, dx=0.0):
    """Il rovescio: x -> dx - x."""
    for v in p.v: v[:, 0] = dx - v[:, 0]
    p.f = [q[::-1] for q in p.f]; return p


def lamiere(la, al, seme=1, fuga=3.0, liv=3.0):
    """Lastre accostate, ognuna un po' piu' dentro o piu' fuori, con qualche botta."""
    r = caso(seme); T = r.uniform(0, liv, (64, 64)); D = r.uniform(-1, 1, (6, 3))
    def f(Y, Z):
        j = np.floor(Z / al).astype(int); yy = Y + (j % 2) * la * .5; i = np.floor(yy / la).astype(int); d = np.minimum(np.minimum(yy - i * la, (i + 1) * la - yy), np.minimum(Z - j * al, (j + 1) * al - Z)); h = T[i % 64, j % 64] - fuga * (1 - sm(.5, 3.5, d))
        for a, b, c in D: h = h - 1.6 * np.exp(-(((Y - a * 150) / 26) ** 2 + ((Z - 200 - b * 200) / 22) ** 2)) * abs(c)
        return h
    return f


def mattoni(b=25.0, h=12.5, seme=3):
    r = caso(seme); T = r.uniform(-1.4, 1.4, (97, 89))
    def f(Y, Z): j = np.floor(Z / h).astype(int); yy = Y + (j % 2) * b * .5; i = np.floor(yy / b).astype(int); d = np.minimum(np.minimum(yy - i * b, (i + 1) * b - yy), np.minimum(Z - j * h, (j + 1) * h - Z)); return T[i % 97, j % 89] - 2.8 * (1 - sm(.3, 2.0, d))
    return f


def fila(p, a, b, passo, r=2.6, mat=FERRO):
    """Una fila di ribattini."""
    a, b = V(*a), V(*b); n = max(1, int(np.linalg.norm(b - a) / passo)); [ball(p, mat, a + (b - a) * (i + .5) / n, (r, r, r), seg=7, ring=4) for i in range(n)]


def barra(p, mat, a, b, x0, x1, w):
    """Una trave a sezione squadrata fra a e b (y, z), da x0 a x1."""
    a, b = V(0, *a), V(0, *b); d = b - a; L = np.linalg.norm(d); R = np.stack([V(1, 0, 0), unit(np.cross(d / L, V(1, 0, 0))), d / L], 1); cuscino(p, mat, (a + b) / 2 + V((x0 + x1) / 2, 0, 0), (x1 - x0, w, L), R=R if np.linalg.det(R) > 0 else R @ np.diag([1, -1, 1.0]), exp=14, n=5)


def ingranaggio(p, c, r, n, sp, mat=RUGG, R=AX):
    tornio(p, mat, [(r * .70, -sp), (r, -sp), (r, sp), (r * .70, sp)], c, n * 6, R, .8, onda=lambda t: 1 + .075 * (1 if math.cos(t * n) > 0 else -1)); tornio(p, GHISA, [(1, -sp * 1.2), (r * .24, -sp * 1.2), (r * .24, sp * 1.7), (r * .15, sp * 2.1), (1, sp * 2.1)], c, 24, R)
    Rr = np.asarray(R)
    for i in range(6): a = i * PI / 3; cyl(p, mat, V(*c) + Rr @ V(r * .2 * math.cos(a), r * .2 * math.sin(a), 0), V(*c) + Rr @ V(r * .75 * math.cos(a), r * .75 * math.sin(a), 0), sp * .7, seg=8)
    bulloni(p, V(*c) + Rr @ V(0, 0, sp * 1.7), r * .19, 6, Rr, r * .03, r * .03)


def finestra(p, y0, y1, z0, z1, nx, nz, x=0.0, seme=1, acceso=.72):
    """Il telaio di ferro coi vetri: si vede da tutte e due le parti (il muro va da 0 a -50)."""
    r = caso(seme); w, h = (y1 - y0) / nx, (z1 - z0) / nz
    for i in range(nx):
        for j in range(nz): cuscino(p, VETROF if r.uniform() < acceso else VETROS, (x - 25 + r.uniform(-1, 1), y0 + (i + .5) * w, z0 + (j + .5) * h), (5, w - 3, h - 3), exp=12, n=2)
    for i in range(1, nx): barra(p, GHISA, (y0 + i * w, z0), (y0 + i * w, z1), x - 33, x - 17, 5)
    for j in range(1, nz): barra(p, GHISA, (y0, z0 + j * h), (y1, z0 + j * h), x - 31, x - 19, 4)
    for a, b in (((y0 - 6, z0 - 12), (y0 - 6, z1 + 12)), ((y1 + 6, z0 - 12), (y1 + 6, z1 + 12)), ((y0 - 12, z0 - 6), (y1 + 12, z0 - 6)), ((y0 - 12, z1 + 6), (y1 + 12, z1 + 6))): barra(p, FERRO, a, b, x - 60, x + 11, 13)
    for s in (12, -61): fila(p, (x + s, y0 - 6, z0), (x + s, y0 - 6, z1), 24); fila(p, (x + s, y1 + 6, z0), (x + s, y1 + 6, z1), 24)
    cornice(p, RUGG, [(x + 4, z1 + 12), (x + 30, z1 + 14), (x + 32, z1 + 17), (x + 4, z1 + 26)], y0 - 20, y1 + 20, 4)   # la tettoia
    barra(p, RUGG, (y0 - 16, z0 - 15), (y1 + 16, z0 - 15), x + 2, x + 20, 7)


def muro(p, L, H, buco=None, seme=1):
    """Le due facce di un muro spesso 50: lamiere fuori, dentro lamiera e zoccolo di mattoni."""
    w = L / 2; f = lamiere(75, 100, seme); rilievo(p, LAMA, -w, w, 84, H, f, 5, buco=buco, base=5, spess=26); g = mattoni(seme=seme); rilievo(p, MATT, -w, w, 0, 86, g, 2.9, buco=buco, base=8, spess=26)
    q = Pezzo(); rilievo(q, LAMA, -w, w, 70, H, lamiere(100, 75, seme + 9, 2.2, 2), 6, buco=buco, base=3, spess=26); rilievo(q, MATT, -w, w, 0, 72, mattoni(seme=seme + 1), 3.4, buco=buco, base=5, spess=26); p.join(specchia(q, -50.0)) if False else p.join(specchia(q, -50.0), t=V(0, 0, 0))
    return p


def fascia(p, L, z, x=5, h=16, mat=FERRO, buchi=()):
    """Una piattabanda coi ribattini, da un capo all'altro."""
    barra(p, mat, (-L / 2, z), (L / 2, z), x - 4, x + 8, h); fila(p, (x + 8, -L / 2, z - h * .22), (x + 8, L / 2, z - h * .22), 21, 2.3); fila(p, (x + 8, -L / 2, z + h * .22), (x + 8, L / 2, z + h * .22), 21, 2.3)


def Pannello():
    p = Pezzo(); fin = lambda Y, Z: (np.abs(Y) < 78) & (Z > 97) & (Z < 303); muro(p, 300, 400, fin, 2); finestra(p, -75, 75, 100, 300, 4, 5, 0, 7)
    for z in (88, 388): fascia(p, 300, z)
    for y in (-112, 112): barra(p, FERRO, (y, 96), (y, 380), 2, 12, 12); fila(p, (12, y, 100), (12, y, 378), 22, 2.3)
    lastra(p, RUGG, (9, 0, 352), (6, 130, 40), bulloncini=True); lastra(p, RUGG, (9, -130, 330), (5, 26, 70)); tubo(p, [(26, -150, 50), (26, -60, 50), (26, 60, 50), (26, 150, 50)], 9, OTT); tubo(p, [(22, -150, 26), (22, 0, 26), (22, 150, 26)], 6, FERRO)
    for y in (-100, 0, 100): cuscino(p, GHISA, (20, y, 38), (16, 9, 52), exp=9, n=4)
    c = V(24, 124, 200); tubo(p, [(26, 128, 50), (22, 128, 90), (20, 128, 150), (20, 128, 240), (20, 128, 388)], 5, OTT); tornio(p, OTT, [(1, 0), (13, 0), (13, 7), (11, 7), (11, 5), (1, 5)], c, 22, AX); cuscino(p, FERRO, (17, -130, 230), (18, 24, 46), exp=9); ball(p, OCCHIO, (28, -130, 236), (4, 5, 5), seg=12, ring=8)
    return p


def largo(tipo):
    p = Pezzo(); L = 450
    if tipo == "fin": fin = lambda Y, Z: (np.abs(Y) < 78) & (Z > 97) & (Z < 303)
    elif tipo == "porta": fin = lambda Y, Z: (Y > -178) & (Y < -72) & (Z < 252)
    else: fin = None
    muro(p, L, 400, fin, {"fin": 4, "porta": 6, "cieco": 8}[tipo])
    for z in (88, 388):
        if tipo == "porta" and z == 88: barra(p, FERRO, (-62, z), (225, z), 1, 13, 16); fila(p, (13, -62, z), (13, 225, z), 21, 2.3)
        else: fascia(p, L, z)
    for y in (-206, 206) if tipo != "porta" else (-206, 206, 30): barra(p, FERRO, (y, 96), (y, 380), 2, 13, 13); fila(p, (13, y, 100), (13, y, 378), 22, 2.3)
    if tipo == "fin":
        finestra(p, -75, 75, 100, 300, 4, 5, 0, 9, .8)
        for s in SY: ingranaggio(p, (16, s * 142, 238), 46, 18, 6); ingranaggio(p, (15, s * 158, 164), 30, 12, 5, OTT); lastra(p, RUGG, (9, s * 142, 330), (6, 84, 56))
    if tipo == "cieco":
        ingranaggio(p, (18, -78, 232), 92, 26, 8); ingranaggio(p, (18, 62, 296), 56, 16, 7, OTT); ingranaggio(p, (16, 58, 178), 48, 14, 6, FERRO); lastra(p, RUGG, (9, 160, 330), (6, 86, 76))
        cuscino(p, GHISA, (14, 152, 200), (26, 92, 120), exp=10, n=8); [cuscino(p, VETROF, (27, 152, 156 + 14.5 * i), (4, 70, 5), exp=8, n=2) for i in range(7)]; [cyl(p, FERRO, (30, 152 + d, 146), (30, 152 + d, 254), 2.4, seg=8) for d in (-26, 0, 26)]
    if tipo == "porta":
        for y in (-186, -64): barra(p, FERRO, (y, 0), (y, 262), -58, 16, 18); fila(p, (16, y, 8), (16, y, 258), 24, 3)
        barra(p, FERRO, (-196, 262), (-54, 262), -58, 18, 22); cornice(p, RUGG, [(6, 276), (44, 270), (46, 274), (6, 294)], -196, -54, 6); ball(p, OCCHIO, (30, -125, 262), (6, 9, 6), seg=14, ring=8); ingranaggio(p, (18, 118, 236), 74, 22, 8)
        lastra(p, RUGG, (9, -125, 338), (6, 130, 56)); tubo(p, [(20, 48, 96), (22, 48, 200), (20, 48, 384)], 8, OTT)
    for y0 in ((-225,) if tipo != "porta" else ()): tubo(p, [(26, -225, 50), (26, -75, 50), (26, 75, 50), (26, 225, 50)], 10, OTT); tubo(p, [(22, -225, 24), (22, 0, 24), (22, 225, 24)], 6, FERRO); [cuscino(p, GHISA, (20, y, 38), (16, 9, 56), exp=9, n=4) for y in (-150, 0, 150)]
    return p


def Contrafforte():
    """Largo un blocco: due gradoni. Origine sul muro, a terra; alto 13 blocchi."""
    p = Pezzo()
    for s in SY: loft(p, FERRO, [(28, s * 27, 0), (28, s * 27, 200), (27, s * 27, 420), (25, s * 27, 655)], [(33, 3.5)] * 4, (1, 0, 0), 14, 9.0)
    loft(p, GHISA, [(26, 0, 0), (26, 0, 300), (25, 0, 640)], [(24, 24)] * 3, (1, 0, 0), 14, 9.0); [loft(p, RUGG, [(58, 0, a + 6), (58, 0, a + 92)], [(3.5, 27), (3.5, 27)], (1, 0, 0), 16, 9.0) for a in range(300, 640, 100)]
    for a in range(300, 660, 100): cuscino(p, FERRO, (56, 0, a), (14, 62, 12), exp=9, n=4)
    loft(p, FERRO, [(66, 0, 0), (66, 0, 200), (62, 0, 290), (30, 0, 372)], [(41, 29), (41, 29), (38, 28), (6, 24)], (1, 0, 0), 18, 9.0); [lastra(p, RUGG, (108, 0, z), (6, 42, 80)) for z in (62, 160)]; cuscino(p, GHISA, (66, 0, 16), (96, 72, 34), exp=12, n=6); [tornio(p, FERRO, [(1, 0), (8, 0), (8, 6), (1, 7)], (104, s * 24, 33), 6) for s in SY]
    for s in SY: fila(p, (40, s * 31, 390), (38, s * 31, 640), 24); fila(p, (92, s * 30, 40), (92, s * 30, 270), 24)
    cuscino(p, FERRO, (28, 0, 655), (70, 64, 16), exp=9, n=4); return p


def Parapetto():
    """Quattro blocchi: il merlo da y 0 a 100, poi il vuoto. x 0 = la faccia di fuori; z 0 = il tetto."""
    p = Pezzo(); cuscino(p, GHISA, (-25, 100, 24), (62, 200, 50), exp=18, n=10); cuscino(p, FERRO, (-25, 100, 51), (72, 200, 8), exp=14, n=6); cuscino(p, GHISA, (-25, 50, 78), (60, 100, 50), exp=16, n=8); cuscino(p, FERRO, (-25, 50, 105), (72, 106, 9), exp=14, n=6)
    for x, k in ((7, 1), (-57, -1)): lastra(p, RUGG, (x, 50, 78), (5, 74, 34)); fila(p, (x, 0, 38), (x, 200, 38), 22); fila(p, (x, 0, 10), (x, 200, 10), 22)
    tubo(p, [(-25, 104, 78), (-25, 150, 80), (-25, 196, 78)], 5, OTT); return p


def Spigolo():
    p = Pezzo()
    for z0 in (0,): cuscino(p, FERRO, (4, -22, 200), (12, 60, 400), exp=16, n=8); cuscino(p, FERRO, (-22, 4, 200), (60, 12, 400), exp=16, n=8)
    for y in (-10, -38): fila(p, (11, y, 4), (11, y, 396), 26, 3); fila(p, (y, 11, 4), (y, 11, 396), 26, 3)
    for z in (100, 200, 300): cuscino(p, RUGG, (-6, -6, z), (38, 38, 22), exp=9, n=5)
    return p


def Dente():
    """Un dente del tetto, largo 5 blocchi e mezzo: la vetrata davanti e la falda che scende dietro. z 0 = il tetto (la riga dei vetri)."""
    p = Pezzo(); w = 137.5; rnd = caso(4)
    for i in range(5):
        for j in range(5): cuscino(p, VETROF if rnd.uniform() < .66 else VETROS, (4, -w + (i + .5) * 55, 34 + (j + .5) * 62), (5, 51, 58), exp=12, n=2)
    for i in range(6): y = -w + 55 * i; barra(p, GHISA, (y, 26), (y, 350), 0, 16 if i % 5 else 22, 7 if i % 5 else 12)
    for j in range(6): barra(p, GHISA, (-w, 34 + 62 * j), (w, 34 + 62 * j), 0, 14, 5)
    barra(p, FERRO, (-w, 14), (w, 14), -4, 22, 30); fila(p, (22, -w, 14), (22, w, 14), 22); barra(p, FERRO, (-w, 362), (w, 362), -4, 20, 28); fila(p, (20, -w, 362), (20, w, 362), 22)
    # la falda: 45 gradi, lamiera ondulata con le strisce di vetro
    c = math.sqrt(.5); f = lambda u, y, h: V(-u * c + h * c, y, 400 - u * c + h * c) + V(8, 0, 8) * 0; n = 111; m = 26; Y = np.linspace(-w, w, n); U = np.linspace(-14, 300 / c, m); YY, UU = np.meshgrid(Y, U, indexing='ij'); h = 9 + 3.4 * np.cos(YY / 13.75 * 2 * PI) + 2.6 * (sm(140, 146, UU))
    P = np.stack([(-UU + h) * c, YY, 400 + (-UU + h) * c], -1); pelle(p, LAMA, P, V(c, 0, c) * V(-1, 1, 1) * -1 if False else V(-c, 0, c), 1 + .1 * np.cos(YY / 13.75 * 2 * PI), spess=9) if False else None
    P = np.stack([-UU * c - h * c, YY, 400 - UU * c + h * c], -1); pelle(p, LAMA, P, V(-c, 0, c), 1 + .12 * np.cos(YY / 13.75 * 2 * PI), spess=10); g = lambda u, y, h: V(-u * c - h * c, y, 400 - u * c + h * c); R = np.stack([V(-c, 0, -c), V(0, 1, 0) * -1, V(-c, 0, c)], 1); R = R if np.linalg.det(R) > 0 else R @ np.diag([1, -1, 1.0])
    for u in (20, 150, 290, 400): cuscino(p, FERRO, g(u, 0, 16), (14, 275, 9), R=R, exp=10, n=5); [ball(p, GHISA, g(u, y, 21), (3, 3, 3), seg=7, ring=4) for y in np.arange(-125, 130, 25)]
    for y in (-w + 5, w - 5): cuscino(p, FERRO, g(208, y, 17), (430, 10, 12), R=R, exp=12, n=6)
    cyl(p, FERRO, (-4, -w, 412), (-4, w, 412), 13, seg=16)
    o = g(214, 0, 12); tornio(p, GHISA, [(1, -20), (34, -20), (34, 26), (28, 30), (1, 30)], o, 28); tornio(p, OTT, [(1, 30), (24, 30), (42, 38), (46, 50), (40, 64), (22, 74), (1, 77)], o, 36, onda=lambda t: 1 + .05 * (1 if math.cos(t * 12) > 0 else -1))   # il ventilatore
    tubo(p, [g(330, 90, 14), g(330, 90, 60), g(300, 90, 84), g(240, 90, 84), g(200, 90, 40), g(196, 90, 14)], 9, OTT)
    for y in (-92, 92):   # sotto: le capriate
        a, b = V(-8, y, 236), V(-252, y, -8); loft(p, FERRO, [a, b], [(9, 12), (9, 12)], (1, 0, 1), 12, 8.0); loft(p, RUGG, [V(-40, y, 12), V(-40, y, 196)], [(6, 6)] * 2, (1, 0, 0), 10, 8.0) if False else None
        for t in (.15, .4, .65, .9): cuscino(p, RUGG, a + (b - a) * t, (30, 30, 14), R=R, exp=9, n=4)
    return p


def DenteLato():
    """Il fianco triangolare del dente. x = in fuori, y = verso il fondo (300), z 0 = il tetto."""
    p = Pezzo(); lim = lambda Y, Z: Z > 398 - Y; rilievo(p, LAMA, 0, 300, 4, 398, lamiere(75, 66, 12), 4, buco=lim, base=5, spess=12); a, b = (0, 398), (300, 98); barra(p, FERRO, a, b, 0, 14, 16)
    fila(p, (14, 10, 388), (14, 290, 108), 24); barra(p, FERRO, (6, 0), (6, 392), 0, 14, 13); barra(p, FERRO, (0, 10), (300, 10), 0, 14, 16); fila(p, (14, 0, 10), (14, 300, 10), 24); ingranaggio(p, (14, 92, 130), 66, 20, 6); return p


def assottiglia(p, z0, k):
    """La torre si stringe: raggio x (1 - k z)."""
    for v in p.v: v[:, :2] *= (1 - k * np.clip(v[:, 2] - z0, 0, None))[:, None]
    return p


def costola(p, w, H, x=0.0, z0=0.0):
    """Meta' costola a ogni bordo del settore."""
    for s in SY: a, b = (w - 16, w) if s > 0 else (-w, -w + 16); barra(p, FERRO, (s * (w - 8), z0), (s * (w - 8), H), x - 6, x + 17, 16); fila(p, (x + 17, s * (w - 8), z0), (x + 17, s * (w - 8), H), 22, 2.6)


def torre_bassa(meta):
    """Il piede della torre: 30 gradi a raggio 500, alto 400. meta: con mezza porta di servizio (dal lato y > 0)."""
    p = Pezzo(); w = 500 * ARCO / 2; bu = (lambda Y, Z: (Y > w - 112) & (Z < 262)) if meta else None; rilievo(p, MATT, -w, w, 0, 400, mattoni(26, 13, 5), 3.0, buco=bu, base=5, spess=20)
    if meta: barra(p, FERRO, (w - 118, 0), (w - 118, 262), -60, 20, 18); barra(p, FERRO, (w - 127, 268), (w, 268), -60, 22, 20); fila(p, (20, w - 118, 6), (20, w - 118, 256), 26, 3); cornice(p, RUGG, [(4, 282), (42, 278), (44, 282), (4, 302)], w - 130, w, 6); barra(p, FERRO, (-w + 8, 0), (-w + 8, 400), -4, 20, 16); lastra(p, RUGG, (10, w - 60, 346), (7, 90, 52)); tubo(p, [(18, -60, 0), (22, -60, 160), (18, -60, 400)], 10, OTT)
    else:
        costola(p, w, 400); cuscino(p, GHISA, (10, 0, 150), (26, 120, 104), exp=10, n=8); [cuscino(p, VETROF, (22, 0, 116 + 17 * i), (6, 92, 6), exp=8, n=3) for i in range(5)]; [cyl(p, FERRO, (27, y, 104), (27, y, 196), 2.6, seg=8) for y in (-32, 0, 32)]; bulloni(p, (22, 0, 150), 0, 0)
        tubo(p, [(16, -78, 0), (24, -78, 120), (24, -78, 260), (16, -78, 400)], 9, OTT); tubo(p, [(16, 80, 230), (30, 60, 262), (30, -30, 262), (16, -60, 290)], 7, FERRO); lastra(p, RUGG, (10, 20, 330), (7, 130, 66))
    for z in (12, 210 if not meta else 388, 388): (barra(p, FERRO, (-w, z), (w if not (meta and z < 280) else w - 118, z), -4, 15, 24), fila(p, (15, -w, z), (15, w if not (meta and z < 280) else w - 124, z), 20, 2.6))
    return piega(p, 500.0)


def TorreMedia():
    p = Pezzo(); w = 500 * ARCO / 2; rilievo(p, LAMA, -w, w, 0, 400, lamiere(66, 100, 21), 4, base=5, spess=20); costola(p, w, 400)
    for z in (100, 290): barra(p, FERRO, (-w, z), (w, z), -4, 14, 20); fila(p, (14, -w, z), (14, w, z), 20, 2.6)
    ingranaggio(p, (17, -20, 196), 62, 18, 7); ingranaggio(p, (17, 62, 238), 34, 11, 6, OTT); lastra(p, RUGG, (9, 30, 345), (6, 140, 62)); tubo(p, [(18, -96, 0), (24, -96, 100), (24, -96, 300), (18, -96, 400)], 9, OTT); return assottiglia(piega(p, 500.0), 0, .32 / 1150)


def TorreAlta():
    """Da sopra il tetto al collare: lamiere, e a mezza altezza le bocche dell'aria, da cui si vede il fuoco. Raggio 444 alla base, alto 750."""
    p = Pezzo(); R0 = 444.0; w = R0 * ARCO / 2; y0, z0, z1 = 14, 304, 496; bu = lambda Y, Z: (np.abs(Y - y0) < 46) & (Z > z0) & (Z < z1); rilievo(p, LAMA, -w, w, 0, 750, lamiere(58, 94, 33), 4, buco=bu, base=5, spess=30); costola(p, w, 750)
    for z in (20, 280, 520, 640): barra(p, FERRO, (-w, z), (w, z), -4, 15, 22); fila(p, (15, -w, z), (15, w, z), 19, 2.6)
    cuscino(p, BRACE, (-14, y0, 400), (8, 96, 196), exp=12, n=4); [cuscino(p, GHISA, (2, y0, 318 + 27 * i), (34, 92, 6), R=Ry(24), exp=9, n=4) for i in range(7)]; [barra(p, FERRO, (y0 + s * 50, 296), (y0 + s * 50, 504), -14, 19, 12) for s in SY]; barra(p, FERRO, (y0 - 56, 504), (y0 + 56, 504), -14, 26, 14); barra(p, RUGG, (y0 - 56, 298), (y0 + 56, 298), -14, 30, 12)
    lastra(p, RUGG, (9, -30, 585), (6, 90, 84)); lastra(p, RUGG, (9, 10, 700), (6, 130, 60)); tubo(p, [(18, -78, 240), (24, -78, 330), (24, -78, 560), (18, -78, 750)], 8, OTT); return assottiglia(piega(p, R0), 0, .2351 / 750)


def TuboAria():
    """La ciambella dell'aria attorno alla torre: 30 gradi. z 0 = il centro del tubo; raggio dell'asse 468 (per torre 430)."""
    p = Pezzo(); A = np.linspace(-ARCO / 2, ARCO / 2, 14); q = [(470 * math.cos(a), 470 * math.sin(a), 0) for a in A]; loft(p, RUGG, q, [(69, 69)] * 14, (0, 0, 1), 26); [loft(p, FERRO, [(470 * math.cos(b + d), 470 * math.sin(b + d), 0) for d in (-.022, .022)], [(78, 78)] * 2, (0, 0, 1), 26) for b in (-ARCO / 2 + .025, 0, ARCO / 2 - .025)]
    for b in (0,): [ball(p, GHISA, V(470 * math.cos(b + .03), 470 * math.sin(b + .03), 0) + V(math.cos(b), math.sin(b), 0) * 73 * math.cos(t) + V(0, 0, 73 * math.sin(t)), (3.4, 3.4, 3.4), seg=7, ring=5) for t in np.linspace(-1.6, 1.6, 9)]
    a = .13; tubo(p, [(470 * math.cos(a), 470 * math.sin(a), 56), (478 * math.cos(a), 478 * math.sin(a), 96), (446 * math.cos(a), 446 * math.sin(a), 122), (410 * math.cos(a), 410 * math.sin(a), 140)], 17, OTT); return p


def Corona():
    """Il collare in cima, con la mensola e un merlo ogni 30 gradi. Raggio 400; z 0 = sotto il collare."""
    p = Pezzo(); r = 402.0; w = r * ARCO / 2; cornice(p, FERRO, [(-70, -70), (-52, -70), (-10, -14), (2, -8), (2, 8), (-70, 8)], -w, w, 10); rilievo(p, GHISA, -w, w, 6, 96, lamiere(52, 45, 9), 5, base=3, spess=20); [barra(p, FERRO, (-w, z), (w, z), -2, 11, 12) for z in (8, 92)]; fila(p, (11, -w, 92), (11, w, 92), 18); fila(p, (11, -w, 8), (11, w, 8), 18)
    cornice(p, FERRO, [(-150, 96), (4, 96), (4, 106), (-150, 106)], -w, w, 10); c = -w * .53; cuscino(p, GHISA, (-66, c, 128), (138, 92, 54), exp=14, n=8); cuscino(p, FERRO, (-66, c, 156), (150, 102, 10), exp=12, n=6); lastra(p, RUGG, (6, c, 128), (6, 70, 34)); [tornio(p, FERRO, [(6, 0), (6, 10), (2.6, 44), (.3, 50)], (-20 - 40 * i, c, 160), 10) for i in range(3)]
    for y in (-w * .5, w * .5): loft(p, RUGG, [(-46, y, -108), (-34, y, -70), (0, y, -26), (6, y, -6)], [(6, 9), (14, 10), (18, 10), (8, 10)], (0, 0, 1), 12, 5.0)
    rilievo(p, NERO, -w, w, 0, 96, lambda Y, Z: 0 * Y, 20, base=-152) if False else None; return piega(p, r)


def dentro(H, seme):
    p = Pezzo(); r = 398.0; w = r * ARCO / 2; f = mattoni(30, 15, seme); rilievo(p, MATT, -w, w, 0, H, f, 3.4, base=2, spess=10); [barra(p, FERRO, (-w, z), (w, z), -4, 9, 16) for z in ([8, H * .5, H - 8] if H < 500 else [8, 200, 400, 600, 800, H - 8])]; barra(p, GHISA, (w - 7, 0), (w - 7, H), -4, 12, 14); barra(p, GHISA, (-w + 7, 0), (-w + 7, H), -4, 12, 14)
    for z in np.arange(40, H - 30, 100): [cuscino(p, BRACE, (3, y, z + 34), (3.4, 2.6, 34), R=Rx(g), exp=6, n=2) for y, g in ((-30 + (z * .37) % 40, 18), (24 - (z * .21) % 30, -26))]   # le crepe che si vedono ancora calde
    specchia(p); return piega(p, r) if H < 500 else assottiglia(piega(p, r), 0, .40 / H)


def DentroBasso(): return dentro(400, 14)
def DentroAlto(): return dentro(1000, 15)


def Arco(r, m):
    """L'arco della torre verso la navata: conci di ferro sul cilindro di raggio 508. Mezza luce 300, imposta 300, colmo 550. Origine: il centro della torre."""
    p = Pezzo(); q = [(-m, z) for z in np.linspace(0, 296, 8)] + [(-m * math.cos(a), 300 + 256 * math.sin(a)) for a in np.linspace(0, PI, 40)] + [(m, z) for z in np.linspace(296, 0, 8)]; su = lambda y, z, e=0: V(math.sqrt((r + e) ** 2 - y * y), y, z)
    loft(p, FERRO, [su(y, z) for y, z in q], [(22, 34)] * len(q), (1, 0, 0), 14, 7.0); loft(p, RUGG, [su(y * 1.10, z * 1.0 if z < 296 else 300 + (z - 300) * 1.13, 6) for y, z in q], [(9, 30)] * len(q), (1, 0, 0), 12, 7.0); loft(p, BRACE, [su(y * .955, z if z < 296 else 300 + (z - 300) * .945, 10) for y, z in q], [(4, 5)] * len(q), (1, 0, 0), 8)
    for i in range(1, len(q) - 1, 3): y, z = q[i]; tornio(p, GHISA, [(1, 0), (9, 0), (9, 5), (6, 8), (1, 8)], su(y * 1.02, z if z < 296 else 300 + (z - 300) * 1.03, 26), 6, AX)
    for i in range(12, 46, 4):   # i denti sotto l'arco
        y, z = q[i]; n = unit(V(0, -y / m, -(max(z, 300) - 300) / 256 - .02)); a = su(y, z, 6) + n * 14; loft(p, FERRO, [a, a + n * 26, a + n * 46], [(11, 13), (8, 9), (1, 1)], (1, 0, 0), 12)
    ingranaggio(p, su(0, 602, 26), 58, 18, 9); return p


def Bocca():
    """LA BOCCA DEL FORNO: la porta. x 0 = la facciata; il telaio esce di due blocchi. Luce 400 x 350; tutto largo 700, alto 520."""
    p = Pezzo(); fu = lambda y, z: np.maximum(np.abs(y) - 200, z - 350)
    # il telaio: tre gradoni di ghisa attorno alla luce
    for e0, e1, x, M in ((0, 34, 104, GHISA), (32, 96, 112, FERRO), (94, 152, 58, GHISA)):
        for s in SY: a = s * (200 + (e0 + e1) / 2); cuscino(p, M, ((x - 60) / 2, a, (350 + e0) / 2), (x + 60, e1 - e0, 352 + e0), exp=22, n=8)
        cuscino(p, M, ((x - 60) / 2, 0, 350 + (e0 + e1) / 2), (x + 60, 400 + 2 * e1, e1 - e0), exp=22, n=8)
    for s in SY:
        for z in np.arange(24, 420, 44): tornio(p, OTT, [(1, 0), (10, 0), (10, 5), (7, 9), (1, 10)], (112, s * 264, z), 6, AX)
        for z in (70, 190, 310): lastra(p, RUGG, (60, s * 323, z), (8, 48, 92))
        for z in (60, 150, 240): cuscino(p, BRACE, (105, s * 217, z), (4, 9, 60), exp=8, n=3)
        pistone(p, (128, s * 306, 60), (128, s * 306, 400), 15); cuscino(p, GHISA, (110, s * 306, 46), (60, 44, 34), exp=9); cuscino(p, GHISA, (110, s * 306, 412), (60, 44, 34), exp=9); tubo(p, [(66, s * 344, 0), (74, s * 344, 180), (74, s * 336, 380), (60, s * 300, 470), (30, s * 250, 508)], 13, OTT)
        # gli occhi inclinati: due grate di brace
        c = V(118, s * 124, 432); R = Rx(s * 17); cuscino(p, FERRO, c, (30, 176, 72), R=R, exp=8, n=8); cuscino(p, BRACE, c + V(12, 0, 0), (14, 150, 44), R=R, exp=6, n=6); [cuscino(p, GHISA, c + V(20, 0, 0) + R @ V(0, d, 0), (8, 8, 58), R=R, exp=8, n=3) for d in (-52, -26, 0, 26, 52)]
        loft(p, RUGG, spline([c + V(6, -s * 100, -10), c + V(22, -s * 40, 32), c + V(24, s * 40, 58), c + V(4, s * 108, 72)], 20), [(8, 20)] * 20, (0, 0, 1), 14, 6.0)   # il sopracciglio
    for i in range(9):   # i denti: sopra, che pendono (mai sotto i 2 metri e 90)
        y = -178 + 44.5 * i; L = 52 if i % 2 == 0 else 38; loft(p, OSSO if False else FERRO, [(70, y, 366), (74, y, 352 - L * .4), (80, y, 350 - L)], [(20, 19), (15, 14), (1.5, 1.5)], (1, 0, 0), 14, 3.0)
    ingranaggio(p, (122, 0, 398), 40, 14, 9, OTT); ball(p, OCCHIO, (140, 0, 398), (6, 10, 10), seg=18, ring=10); cornice(p, FERRO, [(0, 500), (130, 500), (136, 508), (130, 516), (0, 522)], -354, 354, 12); fila(p, (133, -350, 508), (133, 350, 508), 30, 4); return p


def Frontone():
    """La facciata sopra la bocca: 1000 x 300. z 0 = sopra il telaio; il grande manometro in mezzo."""
    p = Pezzo(); g = lambda Y, Z: (np.abs(Y) < 0); rilievo(p, LAMA, -500, 500, 0, 300, lamiere(100, 75, 41), 6, base=5, spess=14); [fascia(p, 1000, z, 5, 20) for z in (14, 288)]; c = V(8, 0, 152)
    tornio(p, GHISA, [(1, -4), (138, -4), (138, 14), (126, 26), (112, 26), (108, 16), (1, 16)], c, 72, AX); ring_tube(p, OTT, np.array([c + V(27, 121 * math.cos(a), 121 * math.sin(a)) for a in np.arange(72) * PI / 36]), 5, 8); bulloni(p, c + V(20, 0, 0), 132, 24, AX, 5, 4); tornio(p, VETROF, [(1, 12), (107, 12), (104, 19), (1, 21)], c, 64, AX)
    for i in range(25): a = math.radians(-125 + 250 * i / 24); d = V(0, math.sin(a), math.cos(a)); L = 22 if i % 6 == 0 else 11; cuscino(p, NERO, c + V(22, 0, 0) + d * (100 - L / 2), (3, 4.5 if i % 6 == 0 else 2.4, L), R=Rx(-math.degrees(a)), exp=8, n=2)
    a = math.radians(74); d = V(0, math.sin(a), math.cos(a)); loft(p, NERO, [c + V(26, 0, 0) - d * 26, c + V(26, 0, 0), c + V(26, 0, 0) + d * 84], [(2, 7), (2, 8), (2, 1.5)], (1, 0, 0), 10); tornio(p, OTT, [(1, 20), (14, 20), (14, 30), (8, 34), (1, 34)], c, 24, AX)
    for s in SY:
        ingranaggio(p, (18, s * 232, 178), 82, 24, 8); ingranaggio(p, (16, s * 334, 120), 52, 16, 6, OTT); lastra(p, RUGG, (10, s * 420, 210), (7, 110, 96)); lastra(p, RUGG, (10, s * 424, 80), (7, 100, 84)); tubo(p, [(20, s * 150, 40), (28, s * 220, 44), (28, s * 380, 44), (20, s * 496, 44)], 10, OTT); barra(p, FERRO, (s * 488, 0), (s * 488, 300), 2, 17, 22)
    return p


def Fianco():
    """Il muro di fianco alla bocca: 150 x 450."""
    p = Pezzo(); muro(p, 150, 450, None, 17); [fascia(p, 150, z) for z in (88, 262, 440)]; barra(p, BRACE, (-14, 128), (-14, 222), 4, 9, 9); barra(p, BRACE, (14, 128), (14, 222), 4, 9, 9); [barra(p, GHISA, (-40, z), (40, z), 2, 14, 7) for z in (124, 158, 192, 226)]; lastra(p, RUGG, (9, 0, 350), (6, 90, 110)); tubo(p, [(26, -75, 50), (26, 0, 50), (26, 75, 50)], 10, OTT); return p


def canna(chi):
    """Un terzo di ciminiera: raggio 165, alto 620."""
    p = Pezzo(); H = 620.0; r = 165.0 if chi < 2 else 150.0; n = 150; A, Z = np.meshgrid(np.linspace(0, 2 * PI, n), np.linspace(0, H, 170), indexing='ij'); f = mattoni(2 * PI * r / 40, 13, 50 + chi); h = f(A * r, Z) + 6; P = np.stack([(r + h) * np.cos(A), (r + h) * np.sin(A), Z], -1); pelle(p, MATT, P, np.stack([np.cos(A), np.sin(A), A * 0], -1), 1 + (h - 6) * .05, spess=10)
    zs = {0: (190, 400, 600), 1: (120, 330, 540), 2: (90, 260, 420)}[chi]
    for z in zs: tornio(p, FERRO, [(r - 2, z - 11), (r + 13, z - 11), (r + 13, z + 11), (r - 2, z + 11)], seg=60); [ball(p, GHISA, ((r + 14) * math.cos(a), (r + 14) * math.sin(a), z), (3.4, 3.4, 3.4), seg=7, ring=4) for a in np.arange(26) * PI / 13]; cuscino(p, GHISA, (0, r + 18, z), (34, 16, 28), exp=9)
    for i in range(24): z = 14 + 25 * i; tube(p, FERRO, [((r + 6), -18, z), (r + 26, -18, z), (r + 26, 18, z), (r + 6, 18, z)], 2.4, seg=6, n=12)   # i pioli
    if chi == 0: tornio(p, GHISA, [(1, 0), (200, 0), (200, 60), (195, 74), (195, 128), (202, 136), (202, 150), (188, 164), (170, 172), (1, 172)], seg=60, smusso=4); bulloni(p, (0, 0, 148), 196, 24, g=6, h=6); [lastra(p, RUGG, Rz(a) @ V(195, 0, 100), (12, 74, 46), R=Rz(a)) for a in range(0, 360, 45)]
    if chi < 2: q = [(r + 22) * V(math.cos(a), math.sin(a), 0) for a in (1.0,)][0]; tubo(p, [q + V(0, 0, 170 if chi == 0 else 0), q + V(0, 0, 300), q + V(0, 0, 500), q + V(0, 0, 620)], 12, OTT)
    if chi == 2:
        tornio(p, FERRO, [(120, 490), (168, 490), (196, 520), (212, 526), (212, 620), (204, 630), (128, 630), (120, 610)], seg=60, smusso=4); tornio(p, NERO, [(1, 500), (122, 500), (122, 506), (1, 506)], seg=30); bulloni(p, (0, 0, 574), 0, 0); [cuscino(p, RUGG, Rz(a) @ V(213, 0, 574), (10, 66, 62), R=Rz(a), exp=9, n=5) for a in range(0, 360, 30)]; [loft(p, GHISA, [Rz(a) @ V(158, 0, 430), Rz(a) @ V(182, 0, 480), Rz(a) @ V(206, 0, 522)], [(8, 9), (14, 9), (12, 9)], tuple(Rz(a) @ V(-1, 0, 1)), 10, 5.0) for a in range(0, 360, 30)]
    return p


def Fumi():
    """Il tubo dei fumi: lungo 1000 su X, raggio 70."""
    p = Pezzo(); loft(p, RUGG, [(x, 0, 0) for x in np.linspace(0, 1000, 12)], [(74, 74)] * 12, (0, 0, 1), 36); [tornio(p, FERRO, [(1, x - 9), (88, x - 9), (88, x + 9), (70, x + 9)], R=AX, seg=40) for x in (12, 250, 500, 750, 988)]; [bulloni(p, (x + 9, 0, 0), 81, 14, AX, 4.5, 4) for x in (12, 250, 500, 750)]
    for x in (125, 375, 625, 875): [tornio(p, GHISA, [(72, x + d - 5), (80, x + d - 2), (80, x + d + 2), (72, x + d + 5)], R=AX, seg=36) for d in (-20, 0, 20)]
    tubo(p, [(30, 0, 86), (300, 0, 96), (700, 0, 96), (970, 0, 86)], 10, OTT); return p


def Pilastro():
    """Il pilastro fra l'ala e la navata, sotto la trave: 50 x 50, alto 350."""
    p = Pezzo()
    for s in SY: cuscino(p, FERRO, (0, s * 27, 175), (64, 9, 350), exp=16, n=6); fila(p, (-20, s * 32, 12), (-20, s * 32, 340), 27, 3); fila(p, (20, s * 32, 12), (20, s * 32, 340), 27, 3)
    cuscino(p, GHISA, (0, 0, 175), (54, 50, 350), exp=16, n=6); cuscino(p, GHISA, (0, 0, 12), (82, 76, 26), exp=14, n=6); [cuscino(p, RUGG, (s * 30, 0, z), (7, 40, 60), exp=10, n=4) for s in SY for z in (74, 160, 246)]
    for s in SY: loft(p, RUGG, spline([(s * 28, 0, 250), (s * 42, 0, 300), (s * 82, 0, 338), (s * 92, 0, 350)], 12), [(10, 17)] * 12, (0, 1, 0), 12, 6.0) if False else [loft(p, RUGG, spline([(s * 26, y, 232), (s * 38, y, 292), (s * 84, y, 336), (s * 96, y, 346)], 14), [(9, 6)] * 14, (0, 1, 0), 10, 6.0) for y in (-14, 14)]
    return p


def Trave():
    """La trave lungo la navata: 300, un blocco. Origine: sotto, in mezzo; +x verso la navata."""
    p = Pezzo()
    for z in (3, 47): cuscino(p, FERRO, (0, 0, z), (72, 300, 11), exp=16, n=6)
    for s in SY: cuscino(p, GHISA, (s * 24, 0, 25), (10, 300, 44), exp=14, n=5); fila(p, (s * 30, -148, 14), (s * 30, 148, 14), 20); fila(p, (s * 30, -148, 38), (s * 30, 148, 38), 20); [cuscino(p, RUGG, (s * 30, y, 26), (8, 12, 40), exp=9, n=4) for y in (-100, 0, 100)]
    return p


def Soffitto():
    """Il soffitto delle ali, 300 x 200: z 0 = la faccia di sotto dei blocchi. Lamiere coi ribattini, travetti a doppia T, tubi col rubinetto e la lampada in gabbia."""
    p = Pezzo()
    for i in range(3):
        for j in range(2): x, y = -100 + 100 * i, -50 + 100 * j; m = (GHISA, RUGG, FERRO)[(i + 2 * j) % 3]; cuscino(p, m, (x, y, -1.5), (97, 97, 7), exp=22, n=8); [cyl(p, FERRO, (x + e * 42, y + s * 42, -4), (x + e * 42, y + s * 42, -8), 3, seg=8) for e in SY for s in SY]; [ball(p, GHISA, (x + e * 42, y + q, -5.4), (2, 2, 1.6), seg=8, ring=5) for e in SY for q in (-21, 0, 21)]
    for x in (-50, 100):   # i travetti
        cuscino(p, FERRO, (x, 0, -11), (7, 200, 20), exp=16, n=6); cuscino(p, FERRO, (x, 0, -21), (26, 200, 5), exp=16, n=6); [ball(p, GHISA, (x + e * 9, y, -24), (2.3, 2.3, 1.8), seg=8, ring=5) for e in SY for y in np.arange(-90, 91, 20)]; [cuscino(p, RUGG, (x, y, -12), (15, 6, 17), exp=8, n=3) for y in (-66, 66)]
    for y, r, m in ((-74, 6.5, OTTONE), (-58, 4.5, GHISA), (74, 5, RUGG)):
        cyl(p, m, (-150, y, -30), (150, y, -30), r, seg=20); [cyl(p, GHISA, (x - 3, y, -30), (x + 3, y, -30), r * 1.5, seg=18) for x in (-120, -10, 62)]; [loft(p, FERRO, [(x, y - r - 3, -22), (x, y - r - 2.5, -33), (x, y, -31 - r - 2), (x, y + r + 2.5, -33), (x, y + r + 3, -22)], [(4, 1.4)] * 5, (1, 0, 0), 10, exp=5) for x in (-50, 100)]
    cuscino(p, GHISA, (0, 0, 16), (284, 184, 30), exp=20, n=3)   # il corpo nascosto nel solaio: aggancia il pezzo ai suoi blocchi
    ring_tube(p, RUGG, np.array([(-10 + 13 * math.cos(a), -74 + 13 * math.sin(a), -44) for a in np.arange(30) * PI / 15]), 2, 9); cyl(p, OTTONE, (-10, -74, -34), (-10, -74, -46), 2.4, seg=12); [cyl(p, RUGG, (-10, -74, -44), (-10 + 13 * math.cos(a), -74 + 13 * math.sin(a), -44), 1.3, seg=8) for a in (0, 2.1, 4.2)]
    cyl(p, GHISA, (25, 12, -4), (25, 12, -14), 19, 16, seg=30); ball(p, BRACE, (25, 12, -21), (11, 11, 13), seg=26, ring=18); [ring_tube(p, FERRO, np.array([(25 + 15 * math.cos(a) * math.cos(b), 12 + 15 * math.cos(a) * math.sin(b), -19 + 18 * math.sin(a)) for a in np.arange(30) * PI / 15]), 1.3, 7) for b in (0, PI / 3, 2 * PI / 3)]; ring_tube(p, FERRO, np.array([(25 + 15 * math.cos(a), 12 + 15 * math.sin(a), -19) for a in np.arange(30) * PI / 15]), 1.6, 8)
    return p


def Scala():
    """Una rampa di ferro: sale di 350 in 350 verso +X, larga 150. Pedate a griglia ogni 50 (dove si appoggia davvero il piede) e mezzi gradini in mezzo, due travi a C coi ribattini, i tiranti sotto."""
    p = Pezzo(); d = unit(V(1, 0, 1)); n = unit(V(-1, 0, 1))
    for s in SY:   # le travi ai lati: anima, ali, ribattini, piastre a triangolo
        a, b = V(6, s * 70, 8), V(350, s * 70, 352); m = (a + b) / 2; L = np.linalg.norm(b - a); R = np.stack([d, V(0, 1, 0), n], 1)
        cuscino(p, FERRO, m + n * -4, (L, 5, 52), R=R, exp=20, n=10)
        for e in SY: cuscino(p, RUGG, m + n * (-4 + e * 25), (L + 4, 12, 6), R=R, exp=16, n=10)
        for i in range(22): c = a + (b - a) * (i + .5) / 22; [ball(p, GHISA, c + n * (-4 + e * 17) + V(0, s * 3.2, 0), (2.4, 2.4, 2.4), seg=9, ring=6) for e in SY]
        for i in range(7): c = V(25 + 50 * i, s * 73, 34 + 50 * i); cuscino(p, GHISA, c, (30, 3, 12), exp=9, n=3); [cyl(p, OTTONE, c + V(e * 9, 0, 0), c + V(e * 9, s * 3.4, 0), 2.6, seg=6) for e in SY]
        cuscino(p, GHISA, (16, s * 70, 5), (44, 22, 10), exp=9, n=4); [cyl(p, OTTONE, (16 + e * 14, s * 74, 8), (16 + e * 14, s * 74, 14), 3, seg=6) for e in SY]
    for i in range(14):   # le pedate: quelle intere a filo dei blocchi, le mezze un passo sotto e davanti
        mezza = i % 2 == 0; k = i // 2; x0 = 50 * k - (24 if mezza else 0); z = 50 * k + (25 if mezza else 50); w = 26 if mezza else 50; x1 = x0 + w
        if mezza and k == 0: x0, x1 = -22, 2
        for x in np.arange(x0 + 5, x1 - 2, 5.2): cuscino(p, FERRO, (x, 0, z - 2.2), (1.8, 134, 4.6), exp=9, n=2)   # la griglia
        for y in np.linspace(-60, 60, 9): cuscino(p, GHISA, ((x0 + x1) / 2, y, z - 3.0), (w - 4, 2.0, 3.2), exp=8, n=2)
        cuscino(p, RUGG, (x0 + 1.5, 0, z - 3.6), (5, 138, 8), exp=12, n=4); [cuscino(p, OTTONE, (x0 - .6, y, z - 1.4), (1.8, 16, 2.0), exp=6, n=2) for y in np.linspace(-56, 56, 6)]   # il naso consumato, lucido
        cuscino(p, GHISA, (x1 - 1.5, 0, z - 4), (3.4, 138, 8), exp=12, n=3)
        if i: [loft(p, GHISA, [(x0 + 3, s * 66, z - 6), ((x0 + x1) / 2, s * 66, z - 15), (x1 - 2, s * 66, z - 22)], [(3, 2)] * 3, (0, 1, 0), 9, exp=4) for s in SY]
    for i in range(1, 7): x, z = 50 * i + 8, 50 * i - 20; tube(p, GHISA, [(x, -68, z), (x, 68, z)], 2.6, seg=9, n=6); [ball(p, OTTONE, (x, s * 66, z), (5, 3, 5), seg=6, ring=5) for s in SY]
    for i in (0, 2, 4): [tube(p, RUGG, [(50 * i + 12, -s * 64, 50 * i - 8), (50 * i + 104, s * 64, 50 * i + 84)], 2.2, seg=8, n=8) for s in SY]
    for i in (1, 3, 5): cuscino(p, BRACE, (50 * i + 25, 0, 50 * i + 8), (4, 52, 4), exp=6, n=3); cuscino(p, GHISA, (50 * i + 27, 0, 50 * i + 8), (4, 62, 11), exp=9, n=3)   # le lampade basse sotto le pedate
    return p


CATALOGO = {"Scala": Scala, "Soffitto": Soffitto, "Pannello": Pannello, "LargoFin": lambda: largo("fin"), "LargoCieco": lambda: largo("cieco"), "LargoPorta": lambda: largo("porta"), "Contrafforte": Contrafforte, "Parapetto": Parapetto, "Spigolo": Spigolo, "Dente": Dente, "DenteLato": DenteLato, "TorreBassa": lambda: torre_bassa(False), "TorrePorta": lambda: torre_bassa(True), "TorreMedia": TorreMedia, "TorreAlta": TorreAlta, "TuboAria": TuboAria, "Corona": Corona, "DentroBasso": DentroBasso, "DentroAlto": DentroAlto, "Arco0": lambda: Arco(462., 206.), "Arco1": lambda: Arco(512., 306.), "Arco2": lambda: Arco(662., 456.), "Bocca": Bocca, "Frontone": Frontone, "Fianco": Fianco, "Canna1": lambda: canna(0), "Canna2": lambda: canna(1), "Canna3": lambda: canna(2), "Fumi": Fumi, "Pilastro": Pilastro, "Trave": Trave}


def montato(c, out):
    if set(c) == {"Scala"}: foto_di([(c["Scala"], np.eye(3), V(-175, 0, 0), (1, 1, 1))], os.path.join(out, "scala.png"), (0, 0, 180), 640, yaw=205, pitch=10); return
    E = np.eye(3); L = []; M = lambda n, R=E, t=(0, 0, 0), s=(1, 1, 1): L.append((c[n], R, V(*t) * B, s)) if n in c else None; H, N, Rf, Tx = 19, 10, 15, -9.0; Yc = 14.5
    for s in SY:
        R = Rz(90 * s)
        for f in (0, 1):
            for k in range(5): M("Pannello", R, (H - 3.5 - 6 * k, s * H, f * 8))
            M("LargoFin" if f else "LargoCieco", E, (H, s * Yc, f * 8), (1, s, 1)); M("LargoFin" if f else "LargoPorta", Rz(180), (-11, s * Yc, f * 8), (1, -s, 1)); M("Spigolo", E, (H, s * H, f * 8), (1, s, 1))
        for k in range(6): M("Contrafforte", R, (H - .5 - 6 * k, s * H, 0)) if H - 1 - 6 * k >= -11 else None
        for k in range(7): M("Parapetto", R, (-8 + 4 * k if s < 0 else -4 + 4 * k, s * H, 16))
        [M("Parapetto", E, (H, s * (12 + 4 * k), 16), (1, s, 1)) for k in (0, 1)]
        for k in range(3): M("DenteLato", Rz(90 * s), (H - 6 * k, s * (N + 1), 15), (1, s, 1))
        x, y = -H + 3.3, s * (H - 3.3); [M("Canna%d" % (i + 1), Rz(90 * s), (x, y, 12.33 * i)) for i in range(3)]
        a, b = V(Tx - 2.4, s * 6.2, 26), V(x, y - s * 1.6, 22); d = b - a; yw = math.degrees(math.atan2(d[1], d[0])); pt = -math.degrees(math.atan2(d[2], math.hypot(d[0], d[1]))); M("Fumi", Rz(yw) @ Ry(pt), tuple(a), (np.linalg.norm(d) / 20, 1, 1))
    for k in range(3): [M("Dente", E, (H - 6 * k, -11 + 5.5 * (i + .5), 15)) for i in range(4)]
    for k in range(12):
        a = 15 + 30 * k; R = Rz(a); fr = k in (0, 11, 1, 10) and abs((a + 180) % 360 - 180) < 50; po = k in (5, 6)
        if not fr: M("TorrePorta" if po else "TorreBassa", R, (Tx, 0, 0), (1, 1 if k == 5 or not po else -1, 1)); M("TorreMedia", R, (Tx, 0, 8)); M("TuboAria", R, (Tx, 0, 20))
        M("TorreAlta", R, (Tx, 0, 16)); M("Corona", R, (Tx, 0, 31))
    M("Bocca", E, (H, 0, 0)); M("Frontone", E, (H, 0, 9)); [M("Fianco", E, (H, s * 8.5, 0)) for s in SY]; foto_di(L, os.path.join(out, "fonderia.png"), (0, 0, 620), 4300, yaw=32, pitch=15); 
    photo(os.path.join(out, "fonderia2.png"), (0, 0, 620), 4300, yaw=215, pitch=15, size=(1500, 1000), lens=40, sky=(.10, .11, .135), samples=24)


if __name__ == "__main__": esegui(CATALOGO, "VF", montato)

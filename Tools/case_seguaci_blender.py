# EYE IN THE SKY - (Claude delle costruzioni) LA CITTA' MACCHINA DEI SEGUACI: caldaie ribattute, camini di mattoni, ingranaggi che girano, finestre rosse
# che sembrano occhi, e la centrale con l'Occhio. Vestono i blocchi di Terra/EyeTerraGenTown.cpp (Boiler, Locomotive, Stack, Row, PowerPalace).
#   blender -b --factory-startup --python Tools/case_seguaci_blender.py -- <foto|pezzi|fbx> <cartella> [quali]     oppure  -- dati <file>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from case_lib import *
from veste_fonderia_blender import MATT, LAMA, VETROF, VETROS, OTTONE, mattoni, fila, barra, ingranaggio, specchia, AX, caso
FUORI = 36.0      # quanto la lamiera sta fuori dal raggio dei blocchi: ne copre gli scalini
LAMAR = Mat((0.088, 0.052, 0.038), 0.66, 0.55, edge=(0.27, 0.19, 0.14), var=0.5)      # la lamiera arrugginita
YA = np.array([[1.0, 0, 0], [0, 0, 1], [0, -1, 0]])      # l'asse sdraiato lungo y


def piastre(la, al, seme=1, fuga=4.0, liv=4.5):
    """Lastre accostate; torna fn(S, Z) -> (quanto sporge, e' arrugginita)."""
    r = caso(seme); T = r.uniform(0, liv, (61, 53)); K = r.uniform(0, 1, (61, 53))
    def f(S, Z):
        j = np.floor(Z / al).astype(int); yy = S + (j % 2) * la * .5; i = np.floor(yy / la).astype(int); d = np.minimum(np.minimum(yy - i * la, (i + 1) * la - yy), np.minimum(Z - j * al, (j + 1) * al - Z))
        return T[i % 61, j % 53] - fuga * (1 - sm(.5, 5, d)) + 1.3 * np.sin(np.clip(d / 50, 0, 1) * PI / 2), K[i % 61, j % 53] < .30
    return f


def lamierato(p, prof, a0, a1, seme=1, buco=None, la=165, al=195, passo=7.5, spess=22, asse=E3, colata=1.0):
    """La pelle di lamiere: ferro e ruggine, a lastre; le botte e le colature vere."""
    f = piastre(la, al, seme); q = np.asarray(prof, float); zt = q[:, 1].max()
    def fn(S, T, A, Z): X = np.stack([S, T, Z * 0], -1); return f(S, T)[0] + 3.2 * rum(X, .011, seme) - 5 * np.clip(rum(X, .019, seme + 5) - .55, 0, 1) * 2
    def col(S, T, A, Z): X = np.stack([S * 1.0, T * .10, Z * 0], -1); return 1 - colata * .42 * np.clip(rum(X, .055, seme + 2), 0, 1) * (1 - .4 * sm(0, 300, T))
    for rug in (False, True):
        def b(S, Z, A, rug=rug):
            T = np.broadcast_to(np.interp(np.arange(S.shape[1]), np.arange(S.shape[1]), Z[0]) * 0, S.shape); k = f(A * q[:, 0].max(), tl(S.shape[1]) + T)[1] == rug
            return ~k | (buco(S, Z, A) if buco is not None else False)
        L = np.sum(np.linalg.norm(np.diff(q, axis=0), axis=1)); tl = lambda n: np.linspace(0, L, n)[None, :]
        giro(p, LAMAR if rug else LAMA, prof, a0, a1, fn, passo, b, spess, .13, asse, col)
    return p


def cinta(p, r, a0, a1, z, h=44, sp=20, mat=GHISA, passo=20, asse=E3, t=(0, 0, 0), chiodi=True):
    """Una fascia di ferro coi bulloni."""
    q = Pezzo(); giro(q, mat, [(r - 24, z), (r + sp - 4, z), (r + sp, z + 5), (r + sp, z + h - 5), (r + sp - 4, z + h), (r - 24, z + h)], a0, a1, lambda S, T, A, Z: 1.2 * rum(np.stack([S, T, S * 0], -1), .05, 3), 7, None, 6); n = max(1, int(math.radians(abs(a1 - a0)) * r / passo))
    if chiodi:
        for i in range(n):
            a = math.radians(a0 + (a1 - a0) * (i + .5) / n)
            for zz in (z + 9, z + h - 9): ball(q, FERRO, ((r + sp) * math.cos(a), (r + sp) * math.sin(a), zz), (3.6, 3.6, 3.6), seg=7, ring=4)
    return p.join(q, R=asse, t=t)


def occhio_fin(rr, iride=True, seme=1):
    """La finestra tonda che guarda: cornice di ghisa imbullonata, vetro rosso a spicchi, la pupilla di ferro. x in fuori, 0 = il filo della lamiera."""
    q = Pezzo(); tornio(q, GHISA, [(rr - 6, -78), (rr + 34, -78), (rr + 34, 6), (rr + 26, 20), (rr + 8, 25), (rr - 6, 14)], (0, 0, 0), 56, AX, 2.5); tornio(q, OTTONE, [(rr - 9, 4), (rr + 3, 4), (rr + 3, 15), (rr - 9, 15)], (0, 0, 0), 56, AX, 2); bulloni(q, (23, 0, 0), rr + 18, int(rr / 11) + 6, AX, 5.0, 5.0, FERRO)
    r = caso(seme); ns = 16 if iride else 8; r0 = rr * .40 if iride else 4
    for i in range(ns):
        a0, a1 = 2 * PI * i / ns, 2 * PI * (i + 1) / ns; vs = [V(-8 - 9 * (1 - k), math.cos(a) * (r0 + (rr - r0) * k), math.sin(a) * (r0 + (rr - r0) * k)) for a in np.linspace(a0 + .02, a1 - .02, 5) for k in (0, .5, 1)]; vs += [v - V(9, 0, 0) for v in vs]; n = 15
        q.add(np.array(vs), [(j * 3 + k, (j + 1) * 3 + k, (j + 1) * 3 + k + 1, j * 3 + k + 1) for j in range(4) for k in range(2)] + [(n + j * 3 + k + 1, n + (j + 1) * 3 + k + 1, n + (j + 1) * 3 + k, n + j * 3 + k) for j in range(4) for k in range(2)], VETROF if r.uniform() < .86 else VETROS)
        a = a0; d = V(0, math.cos(a), math.sin(a)); loft(q, GHISA, [V(-6, 0, 0) + d * r0, V(-1, 0, 0) + d * rr], [(5, 5.5 if iride else 4.5)] * 2, (1, 0, 0), 8, exp=5)
    if iride:
        tornio(q, OTTONE, [(r0 - 9, -14), (r0 + 7, -14), (r0 + 7, 5), (r0 - 9, 5)], (0, 0, 0), 40, AX, 2); tornio(q, BRACE, [(.1, -17), (r0 - 6, -17), (r0 - 6, -12), (.1, -12)], (0, 0, 0), 32, AX, 1); ball(q, NERO, (-9, 0, 0), (9, r0 * .30, r0 * .86), seg=18, ring=12)
        for e in SY:      # le palpebre di lamiera
            u = np.linspace(-1, 1, 25); loft(q, RUGG, [V(12, x * rr * .97, e * rr * (.98 - .40 * abs(x) ** 2.2 + .02)) for x in u], [(15, 7 + 15 * (1 - abs(x) ** 2)) for x in u], (1, 0, 0), 12, exp=3)
    return q


def portale(p, r, mh, top, su_, prof_=118, z0=50):
    """Il telaio della porta: due stipiti e l'arco, mh mezza larghezza, su_ dove comincia la curva, top la cima."""
    h = 11.0; pts = [V(0, -mh - h, z0)] + [V(0, -mh - h, z) for z in np.linspace(z0, su_, 6)[1:]] + [V(0, -(mh + h) * math.cos(a), su_ + (top - su_ + h) * math.sin(a)) for a in np.linspace(0, PI, 15)[1:-1]] + [V(0, mh + h, z) for z in np.linspace(su_, z0, 6)]
    x0, x1 = r - prof_, r + 34; loft(p, GHISA, [q + V((x0 + x1) / 2, 0, 0) for q in pts], [((x1 - x0) / 2, h)] * len(pts), (1, 0, 0), 14, exp=9); loft(p, RUGG, [q * V(1, 1.09, 1.0) + V(x1 - 4, 0, 6 if q[2] > su_ else 0) for q in pts], [(11, 17)] * len(pts), (1, 0, 0), 12, exp=6)
    for q in pts[1:-1:1]: ball(p, OTTONE, q * V(1, 1.09, 1) + V(x1 + 8, 0, 6 if q[2] > su_ else 0), (4.5, 4.5, 4.5), seg=8, ring=5)
    for e in SY:      # i fanali
        c = V(x1 + 6, e * (mh + 62), su_ + 20); cuscino(p, GHISA, c, (22, 30, 44), exp=8, n=4); cuscino(p, BRACE, c + V(9, 0, 0), (12, 18, 30), exp=6, n=3); [barra(p, FERRO, (c[1] + y, c[2] - 20), (c[1] + y, c[2] + 20), c[0] + 14, c[0] + 18, 2.6) for y in (-7, 0, 7)]; cuscino(p, RUGG, c + V(6, 0, 27), (38, 42, 7), exp=6, n=4)


def quadrante(p, r, a, z, d=26):
    R, t = su(r, a, z); q = Pezzo(); tornio(q, OTTONE, [(.1, -14), (d, -14), (d, 5), (d - 5, 9), (d - 8, 5), (.1, 4)], (0, 0, 0), 30, AX, 1.5); tornio(q, MARMO, [(.1, 3), (d - 7, 3), (d - 7, 5), (.1, 5)], (0, 0, 0), 24, AX, .4); cyl(q, NERO, (6.5, 0, 0), (6.5, d * .42, d * .42), 1.3, .5, seg=6)
    for i in range(9): g = math.radians(-40 + 32 * i); cyl(q, NERO, (6, math.cos(g) * d * .52, math.sin(g) * d * .52), (6, math.cos(g) * d * .66, math.sin(g) * d * .66), 1.0, seg=5)
    metti(p, q, R, t)


def volante(p, r, a, z, d=34):
    R, t = su(r, a, z); q = Pezzo(); cyl(q, GHISA, (-20, 0, 0), (26, 0, 0), 6, seg=12); ring_tube(q, RUGG, np.array([V(26, math.cos(x) * d, math.sin(x) * d) for x in np.linspace(0, 2 * PI, 33)[:-1]]), 4.2, 9)
    for i in range(5): g = 2 * PI * i / 5; cyl(q, RUGG, (24, 0, 0), (26, math.cos(g) * d, math.sin(g) * d), 3.2, 2.6, seg=8)
    ball(q, OTTONE, (28, 0, 0), (6, 8, 8), seg=12, ring=8); metti(p, q, R, t)


def scala_pioli(p, r, a, z0, z1):
    R, t = su(r, a, 0); q = Pezzo()
    for e in SY: cyl(q, FERRO, (22, e * 20, z0), (22, e * 20, z1), 3.0, seg=8); [cyl(q, FERRO, (-12, e * 20, z), (22, e * 20, z), 2.2, seg=6) for z in np.arange(z0 + 30, z1, 150)]
    for z in np.arange(z0 + 12, z1, 25): cyl(q, FERRO, (22, -20, z), (22, 20, z), 2.1, seg=6)
    metti(p, q, R, t)


def nervatura(p, r, a, z0, z1, l=17, sp=15):
    """Il coprigiunto fra due settori."""
    R, t = su(r, a, 0); q = Pezzo(); cuscino(q, GHISA, (sp / 2 - 6, 0, (z0 + z1) / 2), (sp + 12, l, z1 - z0), exp=18, n=12); fila(q, (sp + .5, 0, z0 + 10), (sp + .5, 0, z1 - 10), 25, 3.6, FERRO); metti(p, q, R, t)


# ------------------------------------------------------------------------------------------------ i muri delle caldaie
def fronte(r, z1, fin, porta=(130, 425, 325), seme=1, cinte=(12,), mezzo=30, zoccolo=False, z0=0):
    """Il settore davanti: la porta e le finestre. r, z1, z0 in blocchi; fin = [(quota, raggio in blocchi, grande)]."""
    p = Pezzo(); R = r * B + FUORI; mh, top, sp = porta if porta else (0, 0, 0)
    def buco(S, Z, A):
        b = np.zeros(S.shape, bool)
        if porta: w = np.where(Z < sp, mh + 8, (mh + 8) * np.sqrt(np.clip(1 - ((Z - sp) / (top - sp + 8)) ** 2, 0, 1))); b |= (np.abs(S) < w) & (Z < top + 8)
        for z, w, g in fin: b |= tondi(A, Z, R, 0, z * B) < w * B + 14
        return b
    lamierato(p, [(R, z0 * B), (R, z1 * B)], -mezzo, mezzo, seme, buco)
    g0 = math.degrees((mh + 26) / R) if porta else 0
    for e in SY: cinta(p, R, e * g0 if porta else 0, e * mezzo, z0 * B, 70 if zoccolo else 50, 62 if zoccolo else 24, MATT if zoccolo else GHISA)
    for c in cinte: cinta(p, R, -mezzo, mezzo, c * B) if not any(abs(c * B + 22 - z * B) < w * B + 40 for z, w, g in fin) else [cinta(p, R, e * math.degrees(math.asin(min(1, math.sqrt(max(0, (w * B + 26) ** 2 - (c * B + 22 - z * B) ** 2)) / R))), e * mezzo, c * B) for e in SY for z, w, g in fin if abs(c * B + 22 - z * B) < w * B + 40]
    for z, w, g in fin: metti(p, occhio_fin(w * B, g, seme + int(z)), E3, V(R - 6, 0, z * B))
    if porta: portale(p, R, mh, top, sp)
    [nervatura(p, R, e * mezzo, z0 * B, z1 * B) for e in SY]; return p


def fianco(r, z1, seme, cosa, z0=0, oblo=None, mezzo=30, zoccolo=False, cinte=(12,)):
    p = Pezzo(); R = r * B + FUORI
    lamierato(p, [(R, z0 * B), (R, z1 * B)], -mezzo, mezzo, seme, None if not oblo else lambda S, Z, A: tondi(A, Z, R, oblo[0], oblo[1] * B) < oblo[2] * B + 14); cinta(p, R, -mezzo, mezzo, z0 * B, 70 if zoccolo else 50, 62 if zoccolo else 24, MATT if zoccolo else GHISA); [cinta(p, R, -mezzo, mezzo, c * B) for c in cinte if not oblo or abs(c * B + 22 - oblo[1] * B) > oblo[2] * B + 40]
    if oblo: Ro, t = su(R - 6, oblo[0], oblo[1] * B); metti(p, occhio_fin(oblo[2] * B, False, seme), Ro, t)
    nervatura(p, R, mezzo, z0 * B, z1 * B); H = (z1 - z0) * B; b = z0 * B
    if cosa == "tubi":
        for i, g in enumerate((-16, -9, -2)):
            k = V(math.cos(math.radians(g)), math.sin(math.radians(g)), 0); o = R + 26; tubo(p, [k * (R - 10) + V(0, 0, b + 90 + 40 * i), k * o + V(0, 0, b + 120 + 40 * i), k * o + V(0, 0, b + H * .5), k * o + V(0, 0, b + H - 150 - 30 * i), k * (R - 10) + V(0, 0, b + H - 110 - 30 * i)], 11 - 2 * (i == 1), OTTONE if i == 1 else RUGG)
        volante(p, R, 13, b + H * .30); quadrante(p, R, 13, b + H * .30 + 85); quadrante(p, R, 19, b + H * .30 + 70, 18)
    if cosa == "scala": scala_pioli(p, R, 8, b + 60, b + H - 6); quadrante(p, R, -12, b + 260, 24); [cuscino(p, GHISA, (R + 10, -R * math.sin(math.radians(12)), b + 110 + 42 * i), (30, 90, 9), R=Rz(-12) @ Ry(28), exp=8, n=5) for i in range(3)]
    if cosa == "grata":
        Ro, t = su(R, -4, b + H * .32); q = Pezzo(); lastra(q, GHISA, (4, 0, 0), (16, 170, 190), bulloncini=False); [cuscino(q, RUGG, (15, 0, -76 + 25 * i), (16, 146, 7), R=Ry(38), exp=7, n=5) for i in range(7)]; [fila(q, (13, e * 79, -85), (13, e * 79, 85), 24, 3.6, FERRO) for e in SY]; metti(p, q, Ro, t); volante(p, R, 19, b + H * .3, 26)
    return p


def Duomo(r=13.0, z0=26.0, alto=8.4, cima=34.0, giu=4.0):
    """La cupola della caldaia: spicchi ribattuti, i costoloni, lo sfiato col cappello."""
    p = Pezzo(); zz = np.linspace(z0, cima, 22); prof = [(max(giu - 1, r * math.sqrt(max(0, 1 - ((z - z0) / alto) ** 2))) * B + FUORI, z * B) for z in zz]; lamierato(p, prof, 0, 360, 7, None, 170, 130, 8.5); cinta(p, r * B + FUORI, 0, 360, z0 * B - 18, 46, 26)
    for i in range(8):
        a = math.radians(45 * i + 22.5); pts = [V(math.cos(a) * (x + 6), math.sin(a) * (x + 6), z + 5) for x, z in prof]; loft(p, GHISA, pts, [(11, 9)] * len(pts), (-math.sin(a), math.cos(a), 0), 10, exp=6); [ball(p, FERRO, q + V(math.cos(a) * 7, math.sin(a) * 7, 7), (3.4,) * 3, seg=7, ring=4) for q in pts[1::2]]
    rc = prof[-1][0]; zc = cima * B; tornio(p, GHISA, [(rc - 40, zc - 30), (rc + 16, zc - 30), (rc + 16, zc + 6), (rc + 4, zc + 14), (rc + 4, zc + 62), (rc + 14, zc + 70), (rc - 12, zc + 74), (rc - 16, zc)], (0, 0, 0), 48, None, 3); bulloni(p, (0, 0, zc + 6), rc + 10, 18, None, 4.5, 4); [cyl(p, FERRO, (math.cos(x) * (rc - 4), math.sin(x) * (rc - 4), zc + 60), (math.cos(x) * (rc - 4), math.sin(x) * (rc - 4), zc + 124), 6, seg=8) for x in np.linspace(0, 2 * PI, 7)[:-1]]
    tornio(p, RUGG, [(.1, zc + 176), (24, zc + 170), (rc + 34, zc + 122), (rc + 34, zc + 114), (rc - 10, zc + 122), (.1, zc + 150)], (0, 0, 0), 40, None, 3); tornio(p, BRACE, [(.1, zc + 20), (rc - 20, zc + 20), (rc - 20, zc + 26), (.1, zc + 30)], (0, 0, 0), 24, None, 1); return p


def Pensilina():
    p = Pezzo(); x = np.linspace(668, 868, 26); y = np.linspace(-214, 214, 90); Y, X = np.meshgrid(y, x, indexing='ij'); Z = 512 - (X - 668) * .16 + 5.5 * np.sin(Y / 214 * 13 * PI); pelle(p, RUGG, np.stack([X, Y, Z], -1), V(0, 0, 1), .8 + .3 * (np.sin(Y / 214 * 13 * PI) > 0), spess=7)
    for e in SY: loft(p, GHISA, [(660, e * 190, 360), (720, e * 190, 400), (800, e * 190, 462), (858, e * 190, 474)], [(9, 11), (8, 9), (7, 8), (6, 8)], (0, 1, 0), 10, exp=5); barra(p, GHISA, (e * 190, 340), (e * 190, 500), 652, 674, 24); fila(p, (675, e * 190, 350), (675, e * 190, 490), 30, 4)
    cuscino(p, GHISA, (862, 0, 470), (14, 436, 22), exp=9, n=8); fila(p, (870, -205, 470), (870, 205, 470), 32, 3.6); cyl(p, FERRO, (770, 0, 488), (770, 0, 452), 3, seg=8); tornio(p, GHISA, [(4, 0), (26, -14), (28, -20), (4, -12)], (770, 0, 456), 20); ball(p, BRACE, (770, 0, 438), (12, 12, 13), seg=14, ring=10); return p


def Camino():
    """Un pezzo di camino, raggio 3, alto 9: la fascia di ferro in basso, i mattoni consumati, i pioli."""
    p = Pezzo(); R = 150 + 28; f = mattoni(28, 14, 5); giro(p, MATT, [(R, 34), (R, 450)], 0, 360, lambda S, T, A, Z: f(S, Z) * 1.2 + 4 * rum(np.stack([S, Z, S * 0], -1), .013, 4) - 9 * np.clip(rum(np.stack([S, Z, S * 0], -1), .03, 9) - .5, 0, 1) * 2, 4.6, None, 14, .20, E3, lambda S, T, A, Z: 1 - .5 * np.clip(rum(np.stack([S, Z * .12, S * 0], -1), .05, 3), 0, 1))
    cinta(p, R, 0, 360, 0, 50, 17, GHISA, 34); cinta(p, R, 0, 360, 236, 20, 9, FERRO, 60, chiodi=False); [cuscino(p, FERRO, Rz(a) @ V(R + 13, 0, 246), (18, 26, 30), R=Rz(a), exp=8, n=3) for a in (40, 160, 280)]
    for z in np.arange(66, 450, 30): a = math.radians(205); loft(p, FERRO, [V(math.cos(a + e * .10) * (R + o), math.sin(a + e * .10) * (R + o), z) for e, o in ((-1, -6), (-1, 17), (1, 17), (1, -6))], [(2.2, 2.2)] * 4, (0, 0, 1), 6)
    return p


def CaminoTesta():
    p = Pezzo(); R = 150 + 28; tornio(p, GHISA, [(R - 60, 0), (R + 8, 0), (R + 14, 10), (R + 14, 24), (R + 58, 78), (R + 66, 92), (R + 66, 122), (R + 52, 134), (R + 30, 138), (R + 14, 128), (R - 40, 60)], (0, 0, 0), 56, None, 4); bulloni(p, (0, 0, 104), 0, 1, None, .1, .1); tornio(p, NERO, [(.1, 58), (R - 24, 60), (R + 18, 124), (R + 12, 130), (R - 34, 74), (.1, 70)], (0, 0, 0), 36, None, 1); tornio(p, BRACE, [(.1, 62), (R - 52, 62), (R - 52, 74), (.1, 78)], (0, 0, 0), 24, None, 1)
    for i in range(16): a = 2 * PI * i / 16; ball(p, FERRO, (math.cos(a) * (R + 66), math.sin(a) * (R + 66), 107), (5,) * 3, seg=8, ring=5); R_ = Rz(math.degrees(a)); cuscino(p, RUGG, R_ @ V(R + 58, 0, 148), (26, 34, 34), R=R_, exp=7, n=3) if i % 2 == 0 else None
    return p


def Ingranaggio(n=10):
    """Raggio 6, spesso un blocco e un po': gira attorno alla x."""
    p = Pezzo(); r, sp = 350.0, 46.0; t = np.linspace(0, 2 * PI, 241)[:-1]; k = np.cos(t * n); ro = 326 + 50 * sm(-.05, .30, k); vs = []; m = len(t)
    prof = [(190, -sp), (None, -sp), (None, sp), (190, sp)]
    for q, x in ((0, -sp + 6), (1, -sp), (1, sp), (0, sp - 6)): vs.append(np.stack([np.full(m, x), np.cos(t) * (ro if q else 192), np.sin(t) * (ro if q else 192)], 1))
    p.add(np.concatenate(vs), [(j * m + i, j * m + (i + 1) % m, ((j + 1) % 4) * m + (i + 1) % m, ((j + 1) % 4) * m + i) for j in range(4) for i in range(m)], LAMAR)
    for e in SY: tornio(p, GHISA, [(212, 0), (300, 0), (300, 9), (212, 9)], (e * (sp - 1), 0, 0), 60, AX if e > 0 else -AX @ np.diag([1, 1, 1.0]) if False else AX, 2); bulloni(p, (e * (sp + 6), 0, 0), 256, 20, AX, 7, 5)
    for i in range(5): a = 2 * PI * i / 5; d = V(0, math.cos(a), math.sin(a)); loft(p, LAMAR, [d * 60, d * 130, d * 200], [(34, 44), (24, 27), (30, 40)], (1, 0, 0), 12, exp=4); [loft(p, GHISA, [d * 74 + V(e * 26, 0, 0), d * 196 + V(e * 26, 0, 0)], [(6, 8), (6, 8)], (1, 0, 0), 8, exp=5) for e in SY]
    tornio(p, GHISA, [(1, -230), (62, -230), (62, -70), (100, -70), (100, 50), (76, 62), (44, 66), (1, 66)], (0, 0, 0), 40, AX, 4); bulloni(p, (58, 0, 0), 76, 8, AX, 8, 7); tornio(p, OTTONE, [(1, 60), (36, 60), (34, 86), (1, 92)], (0, 0, 0), 28, AX, 3); return p


def Perno():
    """Il perno dell'ingranaggio, dal mozzo (x = 0) al muro (x = -5 blocchi): l'albero, gli anelli e il cuscinetto imbullonato."""
    p = Pezzo(); tornio(p, FERRO, [(.1, -262), (70, -262), (70, -20), (.1, -20)], (0, 0, 0), 36, AX, 3); [tornio(p, GHISA, [(66, x), (88, x), (88, x + 26), (66, x + 26)], (0, 0, 0), 36, AX, 3) for x in (-215, -150)]; tornio(p, LAMAR, [(66, -262), (132, -262), (132, -238), (104, -226), (66, -226)], (0, 0, 0), 40, AX, 4); bulloni(p, (-236, 0, 0), 116, 10, AX, 8, 6); return p


def condotto(p, pts, r, mat=LAMAR, passo=150, seg=34):
    """Un tubo grosso: lamiera calandrata a tronchetti, le cinghie coi bulloni."""
    P = np.array(spline(pts, 90)); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); n = max(6, int(L[-1] / 9)); u = np.linspace(0, L[-1], n); P = np.stack([np.interp(u, L, P[:, k]) for k in range(3)], 1); k = u % (passo / 2); g = np.where((k < 7) | (k > passo / 2 - 7), -3.0, 0) + 1.5 * np.sin(u * .02)
    loft(p, mat, list(P), [(r + x, r + x) for x in g], (.13, .21, 1), seg); m = max(2, int(L[-1] / passo))
    for i in range(m + 1):
        j = min(n - 2, max(1, int(n * i / m))); d = unit(P[j + 1] - P[j - 1]); a = unit(np.cross(d, V(.13, .21, 1))); b = np.cross(d, a); R = np.stack([a, b, d], 1); R = R if np.linalg.det(R) > 0 else R @ np.diag([1, -1, 1.0]); tornio(p, GHISA, [(r - 6, -17), (r + 15, -17), (r + 15, 17), (r - 6, 17)], tuple(P[j]), seg, R, 2.5); [ball(p, FERRO, P[j] + R @ V(math.cos(x) * (r + 15), math.sin(x) * (r + 15), 0), (6, 6, 6), seg=8, ring=5) for x in np.linspace(0, 2 * PI, 13)[:-1]]
    return p


def TuboFumi(): p = Pezzo(); condotto(p, [V(-6, -5, 30.4) * B, V(-8.6, -7.2, 36.2) * B, V(-12.2, -10.4, 39.6) * B], 92); return p
def TuboFianco(): p = Pezzo(); condotto(p, [V(2, -12.6, 6) * B, V(2.7, -15.2, 9.4) * B, V(3, -16, 14.2) * B, V(2.7, -15.3, 19.4) * B, V(2, -12.6, 23) * B], 64, OTTONE); return p


def Spirale():
    """Il tubo che sale a chiocciola attorno alla caldaia doppia."""
    p = Pezzo(); pts = [V(math.cos(1.2 + .24 * i) * 14.5, math.sin(1.2 + .24 * i) * 14.5, 2 + .7 * i) * B for i in np.linspace(0, 11.2, 40)] + [V(math.cos(4.02) * r, math.sin(4.02) * r, z) * B for r, z in ((14.0, 10.6), (12.6, 11.1), (11.2, 11.2))]; condotto(p, pts, 60, OTTONE)      # finisce dentro la caldaia, prima degli ingranaggi
    for i in range(0, 40, 8): a = math.atan2(pts[i][1], pts[i][0]); k = V(math.cos(a), math.sin(a), 0); cuscino(p, FERRO, k * 640 + V(0, 0, pts[i][2] - 20), (90, 20, 34), R=Rz(math.degrees(a)), exp=7, n=3)
    return p


def tubo_schiera(k): H = (24, 31, 27)[k]; p = Pezzo(); condotto(p, [V(0, (k - 1) * 17, H + 4.2) * B, V(-5.5, (k - 1) * 14, H + 6.6) * B, V(-9.6, (k - 1) * 7, 37.0) * B, V(-10.6, (k - 1) * 2.4, 38) * B], 76); return p


# ------------------------------------------------------------------------------------------------ la caldaia sdraiata
def loco(y0, y1, buco, seme, cinte):
    """Un tratto della botte: asse lungo y, centro a quota 13."""
    p = Pezzo(); R = 11 * B + FUORI; C = V(0, 0, 13 * B); q = Pezzo(); lamierato(q, [(R, y0 * B), (R, y1 * B)], -180, 180, seme, buco, 120, 140, 8, colata=.5); p.join(q, R=YA, t=C); [cinta(p, R, -180, 180, c * B - 22, 44, 22, asse=YA, t=C) for c in cinte]; return p


def L_Mezzo():
    R = 11 * B + FUORI; q0 = lambda A: 650 - R * np.sin(A)
    p = loco(-7, 7, lambda S, Z, A: (np.cos(A) > 0) & (np.abs(Z) < 140) & (q0(A) > 285) & (q0(A) < 690), 3, (-6.6, 6.6)); m = Pezzo(); portale(m, 11 * B + 20, 130, 675, 575, 125, 300); p.join(m)
    tornio(p, GHISA, [(170, 0), (190, 0), (190, 40), (150, 60), (90, 72), (.1, 76)], (0, 0, 24 * B + 24), 40, None, 4); tornio(p, OTTONE, [(20, 0), (34, 0), (26, 40), (30, 58), (12, 66), (.1, 66)], (0, 0, 25.4 * B + 20), 24, None, 2); return p


def L_Capo():
    """L'estremita' (verso +y): la botte, i due oblo', il coperchio coll'occhio rosso."""
    R = 11 * B + FUORI; C = V(0, 0, 13 * B); ob = lambda S, Z, A: (np.hypot(Z - 12 * B, 650 - R * np.sin(A) - 14 * B) < 154) & (np.abs(np.cos(A)) > .5); p = loco(7, 20, ob, 5, (10.0, 19.4))
    for e in SY: metti(p, occhio_fin(140, False, 2 + e), np.stack([V(e, 0, 0), V(0, e, 0), V(0, 0, 1)], 1), V(e * (R - 8), 600, 700))
    q = Pezzo(); yy = 20 * B; lamierato(q, [(R + 12, yy - 6), (R - 10, yy + 26), (420, yy + 44), (262, yy + 52)], -180, 180, 8, None, 160, 130, 8, colata=0.0); cinta(q, 395, -180, 180, yy + 30, 34, 14, chiodi=False); p.join(q, R=YA, t=C)
    [ball(p, FERRO, C + V(math.cos(a) * 520, yy + 34, math.sin(a) * 520), (9, 7, 9), seg=9, ring=6) for a in np.linspace(0, 2 * PI, 25)[:-1]]; metti(p, occhio_fin(250, True, 6), Rz(90), C + V(0, yy + 44, 0)); [barra(p, GHISA, (0, 0), (0, 0.1), 0, 0.1, .1) for _ in ()]
    return p


def L_Sella():
    p = Pezzo(); u = np.radians(np.linspace(28, 152, 15)); r = 11 * B + FUORI + 14; loft(p, GHISA, [V(math.cos(a) * r, 0, 650 - math.sin(a) * r) for a in u], [(22, 90)] * 15, (1, 0, 0), 12, exp=7)
    for e in SY: loft(p, FERRO, [(e * 300, 0, 0), (e * 330, 0, 90), (e * 400, 0, 250), (e * 470, 0, 356)], [(74, 84), (40, 74), (34, 70), (40, 78)], (0, 1, 0), 14, exp=6); cuscino(p, GHISA, (e * 310, 0, 9), (230, 210, 18), exp=10, n=6); [cyl(p, OTTONE, (e * 310 + x, y, 16), (e * 310 + x, y, 30), 9, seg=6) for x in (-88, 88) for y in (-82, 82)]
    cuscino(p, FERRO, (0, 0, 52), (560, 60, 44), exp=9, n=8); return p


def L_Scala():
    p = Pezzo()
    for i in range(6): x = (10.75 + (5 - i) * 1.4) * B; z = (i + 1) * B; [cuscino(p, FERRO, (x - 32 + 9 * k, 0, z - 3), (3, 296, 7), exp=9, n=3) for k in range(8)]; cuscino(p, RUGG, (x + 38, 0, z - 7), (7, 304, 16), exp=10, n=5); cuscino(p, GHISA, (x + 30, 0, z - 30), (6, 290, 40), exp=10, n=4)
    for e in SY:
        cuscino(p, GHISA, (13.6 * B, e * 156, 3.3 * B), (446, 12, 34), R=Ry(35.5), exp=12, n=8); tube(p, OTT, [(17.7 * B, e * 158, 150), (10.6 * B, e * 158, 400)], 5.5, seg=10, n=10); [cyl(p, FERRO, ((10.75 + (5 - i) * 1.4) * B, e * 158, i * B + 20), ((10.75 + (5 - i) * 1.4) * B, e * 158, i * 35.4 + 173), 4, seg=8) for i in (0, 2, 4)]
    return p


# ------------------------------------------------------------------------------------------------ il palazzo: la centrale
def torre_r(t): return (6.2 + 4.2 * (t * 1.5 - 1) ** 2)


def X_Torre(k):
    """La torre di raffreddamento (alta 78 blocchi), a quattro tratti: 0 le zampe, 3 la bocca. Le altre si fanno con la scala."""
    p = Pezzo(); H = 78 * B; t0, t1 = ((0, 9 / 78), (9 / 78, .40), (.40, .71), (.71, 1))[k]; tt = np.linspace(t0, t1, 24); pr = [(torre_r(t) * B + 34, t * H) for t in tt]
    if k == 0:
        for i in range(10):
            a = (5.65 * (i + .5 * 2.6 / 5.65)) / 9.0; d = lambda r, z, da=0: V(math.cos(a + da) * r, math.sin(a + da) * r, z); loft(p, GHISA, [d(pr[0][0] + 6, 0, 0), d(pr[8][0], pr[8][1], 0), d(pr[-1][0], pr[-1][1] + 10, 0)], [(46, 62), (40, 50), (44, 66)], (-math.sin(a), math.cos(a), 0), 12, exp=6); cuscino(p, FERRO, d(pr[0][0] + 14, 22), (150, 160, 44), R=Rz(math.degrees(a)), exp=9, n=5); cuscino(p, BRACE, d(pr[0][0] - 10, 8 * B, .315), (20, 60, 60), R=Rz(math.degrees(a + .315)), exp=5, n=4)
        cinta(p, pr[-1][0], 0, 360, pr[-1][1] - 20, 60, 34, GHISA, 44); return p
    f = mattoni(56, 28, 5 + k); X = lambda S, Z: np.stack([S, Z, S * 0], -1)
    giro(p, MATT, pr, 0, 360, lambda S, T, A, Z: f(S, T) * 1.5 + 12 * sm(.80, .92, np.cos(A * 12)) + 7 * rum(X(S, Z), .006, k) - 14 * np.clip(rum(X(S, Z), .016, 9 + k) - .52, 0, 1) * 2, 11, None, 20, .10, E3, lambda S, T, A, Z: (1 - .55 * np.clip(rum(X(S, Z * .06), .022, 3), 0, 1)) * (1 - .35 * sm(.8, 1, Z / H)))
    z = math.ceil(t0 * 78 / 13) * 13
    while z < t1 * 78 - .5:      # le fasce: ferro e, sopra, la striscia che brilla
        R = np.interp(z * B, [q[1] for q in pr], [q[0] for q in pr]); cinta(p, R, 0, 360, z * B - 6, 62, 26, GHISA, 46); q = Pezzo(); giro(q, BRACE, [(R + 4, z * B + 56), (R + 14, z * B + 62), (R + 14, z * B + 128), (R + 4, z * B + 134)], 0, 360, None, 16, None, 8, 0); p.join(q); cinta(p, R, 0, 360, z * B + 132, 26, 22, GHISA, 90, chiodi=False); [cuscino(p, GHISA, Rz(a) @ V(R + 18, 0, z * B + 95), (18, 22, 80), R=Rz(a), exp=8, n=3) for a in range(0, 360, 15)]; z += 13
    if k == 3: R = pr[-1][0]; tornio(p, GHISA, [(R - 110, H - 130), (R - 6, H - 130), (R + 8, H - 110), (R + 52, H - 30), (R + 60, H), (R + 60, H + 34), (R + 40, H + 46), (R - 40, H + 40), (R - 70, H - 40)], (0, 0, 0), 72, None, 6); [ball(p, FERRO, Rz(15 * i) @ V(R + 60, 0, H + 17), (9,) * 3, seg=9, ring=6) for i in range(24)]; tornio(p, NERO, [(.1, H - 120), (R - 60, H - 110), (R - 64, H - 100), (.1, H - 100)], (0, 0, 0), 30, None, 1)
    return p


def X_Muro(alto, m=11.25):
    """Un settore di 22.5 gradi della fornace: basso (raggio 27, da 0 a 18) o alto (23, da 18 a 34, con l'oblo')."""
    p = Pezzo(); r, z0, z1 = (23, 18, 34) if alto else (27, 0, 18); R = r * B + FUORI
    lamierato(p, [(R, z0 * B), (R, z1 * B)], -m, m, 11 + alto, None, 130, 170, 8.5); cinta(p, R, -m, m, z0 * B, 60, 40, MATT if not alto else GHISA); cinta(p, R, -m, m, z1 * B - 50, 56, 32); [nervatura(p, R, e * m, z0 * B, z1 * B, 34, 60) for e in (1,)]
    if not alto and m > 8: quadrante(p, R, 5, 330, 34); [tubo(p, [Rz(g) @ V(R + 20, 0, 60), Rz(g) @ V(R + 20, 0, 500), Rz(g) @ V(R + 20, 0, 840)], 15, OTTONE if g > -5 else RUGG) for g in (-7.5, -4)]; volante(p, R, 5, 200, 46)
    return p


def X_Gradone():
    """Il tetto del gradino fra la parte bassa e quella alta (22.5 gradi): lastra a pavimento e ringhiera."""
    p = Pezzo(); m = 11.25; giro(p, LAMAR, [(27.6 * B + 20, 18 * B + 6), (27 * B, 18 * B + 16), (23 * B + 20, 18 * B + 20)], -m, m, lambda S, T, A, Z: piastre(90, 90, 4)(S, T)[0], 9, None, 14); q = [Rz(g) @ V(26.9 * B, 0, 0) for g in np.linspace(-m, m, 9)]
    for z in (18 * B + 60, 18 * B + 108): tube(p, OTT if z > 1000 else FERRO, [x + V(0, 0, z) for x in q], 5, seg=9, n=16)
    [cyl(p, FERRO, x + V(0, 0, 18 * B + 10), x + V(0, 0, 18 * B + 112), 5, seg=8) for x in q[::2]]; return p


def X_Oblo(): return occhio_fin(180, True, 4)


def X_Tetto():
    """Un ottavo del tetto a cono (34..46): lastroni, costole, prese d'aria."""
    p = Pezzo(); m = 22.5; pr = [((23 - (z - 34) * .9) * B + FUORI, z * B) for z in np.linspace(34, 46, 14)]; lamierato(p, pr, -m, m, 21, None, 150, 160, 9); a = math.radians(m)
    for g in (m, 0): a = math.radians(g); pts = [V(math.cos(a) * (x + 14), math.sin(a) * (x + 14), z + 14) for x, z in pr]; loft(p, GHISA, pts, [(22, 26) if g else (12, 14)] * len(pts), (-math.sin(a), math.cos(a), 0), 12, exp=6); [ball(p, FERRO, q + unit(V(math.cos(a), math.sin(a), 1)) * (26 if g else 15), (6,) * 3, seg=8, ring=5) for q in pts]
    for g in (-11, 11): R = Rz(g) @ Ry(-48); c = Rz(g) @ V(18.5 * B + 50, 0, 39.6 * B); cuscino(p, GHISA, c, (60, 150, 190), R=R, exp=9, n=6); [cuscino(p, BRACE if i % 2 else RUGG, c + R @ V(30, 0, -66 + 26 * i), (18, 118, 12), R=R, exp=7, n=4) for i in range(6)]
    return p


def X_Bocca():
    """La bocca della fornace: l'arco coi denti di ferro, il labbro rovente, le sopracciglia di lamiera."""
    p = Pezzo(); R = 27 * B; mh, su_, top = 350, 450, 800; arco = lambda k, dz=0: [V(0, -k * mh, 40)] + [V(0, -k * mh, z) for z in np.linspace(40, su_, 8)[1:]] + [V(0, -k * mh * math.cos(a), su_ + (top - su_ + (k - 1) * mh) * math.sin(a) + dz) for a in np.linspace(0, PI, 25)[1:-1]] + [V(0, k * mh, z) for z in np.linspace(su_, 40, 8)]
    A = arco(1.045); loft(p, GHISA, [q + V(R - 40, 0, 0) for q in A], [(118, 16)] * len(A), (1, 0, 0), 14, exp=9); A = arco(1.16); loft(p, BRACE, [q + V(R + 26, 0, 0) for q in A], [(34, 40)] * len(A), (1, 0, 0), 12, exp=4); A = arco(1.36); loft(p, LAMAR, [q + V(R + 30, 0, 0) for q in A], [(62, 46)] * len(A), (1, 0, 0), 14, exp=6)
    for i, q in enumerate(A[1:-1]): ball(p, OTTONE, q + V(R + 92, 0, 0), (12, 12, 12), seg=10, ring=6) if i % 2 == 0 else None
    A = arco(1.02)
    for i in range(9, 31, 2):      # i denti di sopra
        q = A[i]; c = V(0, 0, su_); d = unit(c - q); L = 86 + 26 * (i % 4 == 1); loft(p, FERRO, [q + V(R + 34, 0, 0) - d * 20, q + V(R + 40, 0, 0) + d * L * .5, q + V(R + 46, 0, 0) + d * L], [(24, 30), (17, 21), (2, 2)], (1, 0, 0), 10, exp=4)
    for e in SY: loft(p, GHISA, [V(R + 20, e * 560, 760), V(R + 84, e * 380, 900), V(R + 110, e * 150, 880), V(R + 100, 0, 846)], [(40, 30), (52, 46), (50, 44), (40, 36)], (1, 0, 0), 14, exp=4); [cyl(p, OTT, (R + 60, e * (430 + 50 * i), 0), (R + 60, e * (430 + 50 * i), 620 - 90 * i), 17, seg=14) for i in range(2)]
    q = Pezzo(); metti(p, occhio_fin(96, True, 9), Ry(0), V(R + 92, 0, 960)); return p


def X_Culla():
    """La culla dell'Occhio: l'anello coi bulloni e quattro artigli."""
    p = Pezzo(); C = V(0, 0, 58 * B); tornio(p, GHISA, [(12.7 * B, -66), (14.8 * B, -66), (15.0 * B, -50), (15.0 * B, 50), (14.8 * B, 66), (12.7 * B, 66)], tuple(C), 96, AX, 6); bulloni(p, C + V(66, 0, 0), 13.8 * B, 40, AX, 11, 9); bulloni(p, C - V(74, 0, 0), 13.8 * B, 40, AX, 11, 9)
    for k in range(4):
        a = math.radians(90 * k + 45); d = V(math.cos(a), math.sin(a), 0); P0, P1, P2 = d * 13 * B + V(0, 0, 41 * B), d * 21.6 * B + V(0, 0, 54 * B), d * 11.4 * B + V(0, 0, 66.6 * B); u = np.linspace(0, 1, 17); pts = [P0 * (1 - t) ** 2 + P1 * 2 * t * (1 - t) + P2 * t * t for t in u]; loft(p, FERRO, pts, np.stack([np.interp(u, [0, .5, .9, 1], [110, 92, 50, 8]), np.interp(u, [0, .5, .9, 1], [120, 84, 46, 8])], 1), (-math.sin(a), math.cos(a), 0), 16, exp=4)
        for i in (3, 6, 9, 12): q = pts[i]; n = unit(q - V(0, 0, 54 * B)); R_ = np.stack([n, V(-math.sin(a), math.cos(a), 0), np.cross(n, V(-math.sin(a), math.cos(a), 0))], 1); cuscino(p, RUGG, q + n * 70, (70, 150, 130), R=R_, exp=7, n=5); [ball(p, OTTONE, q + n * 106 + R_ @ V(0, y, z), (9,) * 3, seg=8, ring=5) for y in (-52, 52) for z in (-42, 42)]
        pistone(p, d * 17 * B + V(0, 0, 44 * B), d * 17.6 * B + V(0, 0, 56 * B), 34)
    tornio(p, GHISA, [(11 * B, 43.6 * B), (13.4 * B, 43.6 * B), (13.4 * B, 46 * B), (12.4 * B, 47.4 * B), (10 * B, 48.6 * B), (8 * B, 47 * B)], (0, 0, 0), 64, None, 8); return p


def X_Occhio():
    """L'Occhio: il bulbo umido con le vene, l'iride a lame, la pupilla. Guarda verso +x, gira sul posto (raggio 12 blocchi)."""
    p = Pezzo(); R = 12.3 * B; BIANCO = Mat((0.46, 0.41, 0.36), 0.10, 0.0, edge=None, var=0.18); g = np.linspace(-1, 1, 3)
    def bulbo(S, T, A, Z): return 2.5 * rum(np.stack([np.cos(A) * R, np.sin(A) * R, T], -1), .012, 2)
    a = np.linspace(math.radians(33), PI, 60); q = Pezzo(); giro(q, BIANCO, [(max(1, math.sin(x) * R), -math.cos(x) * R) for x in a[::-1]][::-1], 0, 360, bulbo, 13, None, 10, .02); p.join(q, R=np.array([[0, 0, -1.0], [0, 1, 0], [1, 0, 0]]))
    r = caso(5); VENA = Mat((0.42, 0.030, 0.022), 0.2, 0.0, var=0.3)
    for i in range(46):      # le vene: partono da dietro e vanno verso l'iride
        th, ph = math.radians(r.uniform(95, 150)), r.uniform(0, 2 * PI); pts = []
        for k in range(12): th -= math.radians(r.uniform(3, 7)); ph += r.uniform(-.10, .10); pts.append(V(math.cos(th), math.sin(th) * math.cos(ph), math.sin(th) * math.sin(ph)) * (R + 2)) if th > math.radians(40) else None
        if len(pts) > 3: loft(p, VENA, pts, [(7 * (1 - .8 * j / len(pts)), 7 * (1 - .8 * j / len(pts))) for j in range(len(pts))], (0, 0, 1), 7)
    x0 = R * math.cos(math.radians(33)); ri = R * math.sin(math.radians(33)); tornio(p, GHISA, [(ri - 14, x0 - 30), (ri + 26, x0 - 30), (ri + 20, x0 + 22), (ri - 14, x0 + 16)], (0, 0, 0), 64, AX, 5)
    for i in range(40): a = 2 * PI * i / 40; d = V(0, math.cos(a), math.sin(a)); t = V(0, -math.sin(a), math.cos(a)); loft(p, OCCHIO if i % 5 == 0 else IRIDE, [V(x0 + 4, 0, 0) + d * ri * .98, V(x0 + 30, 0, 0) + d * ri * .68 + t * 14, V(x0 + 20, 0, 0) + d * ri * .36 + t * 30], [(10, 21), (12, 17), (8, 7)], (1, 0, 0), 8, exp=3)
    ball(p, NERO, (x0 + 8, 0, 0), (34, ri * .40, ri * .40), seg=30, ring=16); tornio(p, OCCHIO, [(ri * .37, x0 + 20), (ri * .43, x0 + 20), (ri * .43, x0 + 32), (ri * .37, x0 + 32)], (0, 0, 0), 48, AX, 3); return p


def X_Palpebra():
    """La palpebra di lamiera di sopra: si abbassa quando sbatte (gira attorno alla y dell'Occhio)."""
    p = Pezzo(); R = 13.05 * B; W = np.array([[0, 0, 1.0], [1, 0, 0], [0, 1, 0]])      # il tornio attorno a y
    lamierato(p, [(math.sin(x) * R, -math.cos(x) * R) for x in np.linspace(math.radians(12), math.radians(168), 40)], 28, 118, 31, None, 150, 170, 10, 40, asse=W); pts = [W @ V(math.sin(x) * R * math.cos(math.radians(28)), math.sin(x) * R * math.sin(math.radians(28)), -math.cos(x) * R) for x in np.linspace(math.radians(14), math.radians(166), 30)]; loft(p, GHISA, pts, [(24, 20)] * 30, (0, 1, 0), 10, exp=4); [ball(p, OTTONE, q * 1.03, (9,) * 3, seg=8, ring=5) for q in pts[1:-1:2]]; return p


def X_Sala():
    """Una campata della sala delle turbine (11 blocchi lungo x, asse a y = 0): la volta di lamiera, il fianco di mattoni colla finestra."""
    p = Pezzo(); L = 11 * B; R = 12 * B + 30; f = mattoni(40, 20, 3); fin = lambda Y, Z: (np.abs(Y) < 125 + 8) & (Z > 300 - 8) & (Z < 600 + 8)
    q = Pezzo(); rilievo(q, MATT, -L / 2, L / 2, 50, 11 * B, lambda Y, Z: f(Y + 1000, Z) * 1.3, 5.5, buco=fin, base=R, spess=26); p.join(q, R=Rz(90) @ np.diag([1, 1, 1.0]))
    q = Pezzo(); lamierato(q, [(R, -L / 2), (R, L / 2)], 0, 180, 17, None, 120, 180, 9); p.join(q, R=np.array([[0, 0, 1.0], [1, 0, 0], [0, 1, 0]]), t=V(0, 0, 11 * B))
    for e in (-1,): pts = [V(e * L / 2, R + 14, 50), V(e * L / 2, R + 14, 300), V(e * L / 2, R + 14, 550)] + [V(e * L / 2, math.cos(a) * (R + 14), 550 + math.sin(a) * (R + 14)) for a in np.linspace(0, PI, 21)[1:]]; loft(p, GHISA, pts, [(26, 24)] * len(pts), (1, 0, 0), 12, exp=7); [ball(p, FERRO, x + V(0, 0, 0) + unit(V(0, x[1], max(0, x[2] - 550))) * 24, (7,) * 3, seg=8, ring=5) for x in pts]
    q = Pezzo(); [cuscino(q, VETROF if (i + j) % 5 else VETROS, (R - 34, -100 + 50 * i, 337 + 75 * j), (8, 46, 71), exp=10, n=2) for i in range(5) for j in range(4)]; [barra(q, GHISA, (y, 300), (y, 600), R - 44, R - 20, 7) for y in (-75, -25, 25, 75)]; [barra(q, GHISA, (-125, z), (125, z), R - 42, R - 22, 6) for z in (375, 450, 525)]
    for a, b in (((-133, 290), (-133, 610)), ((133, 290), (133, 610)), ((-146, 292), (146, 292)), ((-146, 610), (146, 610))): barra(q, FERRO, a, b, R - 60, R + 20, 17)
    p.join(q, R=Rz(90)); return p


def X_SalaTesta(porta=True):
    """La testata della sala (guarda verso +x): mattoni, il portone, l'orologio di pressione."""
    p = Pezzo(); R = 12 * B + 22; f = mattoni(40, 20, 6); inn = lambda Y, Z: np.hypot(Y, np.maximum(0, Z - 550)) > R; po = lambda Y, Z: (np.abs(Y) < 158) & (Z < 508) if porta else np.zeros(Y.shape, bool)
    rilievo(p, MATT, -R, R, 50, 550 + R, lambda Y, Z: f(Y + 1000, Z) * 1.3, 6, buco=lambda Y, Z: inn(Y, Z) | po(Y, Z) | (np.hypot(Y, Z - 780) < 130), base=30, spess=24); pts = [V(26, R, z) for z in np.linspace(50, 550, 6)] + [V(26, math.cos(a) * R, 550 + math.sin(a) * R) for a in np.linspace(0, PI, 25)[1:]] + [V(26, -R, z) for z in np.linspace(550, 50, 6)[1:]]; loft(p, GHISA, pts, [(34, 24)] * len(pts), (1, 0, 0), 12, exp=7); [ball(p, FERRO, q + V(32, 0, 0), (7,) * 3, seg=8, ring=5) for q in pts[::2]]
    metti(p, occhio_fin(124, True, 12), E3, V(36, 0, 780))
    if porta: [barra(p, GHISA, a, b, -90, 56, 22) for a, b in (((-162, 50), (-162, 520)), ((162, 50), (162, 520)), ((-180, 512), (180, 512)))]; cornice(p, RUGG, [(40, 530), (120, 520), (124, 528), (40, 560)], -200, 200, 6); [fila(p, (58, e * 162, 70), (58, e * 162, 500), 40, 5) for e in SY]
    return p


def X_Condotto(): p = Pezzo(); condotto(p, [V(-18, 11, 37.6) * B, V(-27, 17, 44.6) * B, V(-34, 24.4, 44.8) * B, V(-36.6, 30, 41.6) * B], 128, LAMAR, 220, 44); return p


CATALOGO = {
    "C_Fronte": lambda: fronte(13, 26, [(19, 4.4, True)], seme=1, cinte=(12, 25), zoccolo=True), "C_Oblo": lambda: fianco(13, 26, 2, "grata", oblo=(-5.4, 7, 2.4), zoccolo=True, cinte=(12, 25)), "C_Tubi": lambda: fianco(13, 26, 3, "tubi", zoccolo=True, cinte=(12, 25)), "C_Scala": lambda: fianco(13, 26, 4, "scala", zoccolo=True, cinte=(12, 25)),
    "Duomo": Duomo, "Pensilina": Pensilina, "Camino": Camino, "CaminoTesta": CaminoTesta, "Ingranaggio": Ingranaggio, "Pignone": lambda: Ingranaggio(6), "Perno": Perno, "TuboFumi": TuboFumi, "TuboFianco": TuboFianco,
    "P_Basso": lambda: fronte(12, 20, [(15, 2.8, True)], seme=6, cinte=(10,)), "P_Alto": lambda: fronte(9.5, 39, [(30, 3.6, True)], None, 7, (), z0=23), "P_Lato": lambda: fianco(12, 20, 8, "tubi", cinte=(10,)), "P_Lato2": lambda: fianco(12, 20, 9, "grata", cinte=(10,)), "P_LatoAlto": lambda: fianco(9.5, 39, 10, "scala", z0=23, cinte=(31,)), "Spirale": Spirale,
    "P_Collare": lambda: cinta(lamierato(Pezzo(), [(12 * B + 30, 20 * B), (13 * B + 34, 20.6 * B), (13 * B + 34, 22.6 * B), (9.5 * B + 30, 23.2 * B)], 0, 360, 12, None, 120, 90, 8), 13 * B + 34, 0, 360, 21 * B, 50, 18, passo=36),
    "S_Fronte": lambda: fronte(8.8, 24, [(18, 2.9, True)], (105, 425, 325), 13, (8,), 36), "S_Lato": lambda: fianco(8.8, 24, 14, "scala", mezzo=36, cinte=(8, 16)), "S_Lato2": lambda: fianco(8.8, 24, 15, "grata", mezzo=36, cinte=(8, 16)), "S_Giunta": lambda: cinta(lamierato(Pezzo(), [(8.8 * B + FUORI, 0), (8.8 * B + FUORI, 200)], 0, 360, 16, None, 120, 100, 8), 8.8 * B + FUORI, 0, 360, 0, 44, 20, passo=30), "S_Duomo": lambda: Duomo(8.8, 0.0, 5.2, 4.9, 3.6),
    "S_Tubo0": lambda: tubo_schiera(0), "S_Tubo1": lambda: tubo_schiera(1), "S_Tubo2": lambda: tubo_schiera(2),
    "L_Mezzo": L_Mezzo, "L_Capo": L_Capo, "L_Sella": L_Sella, "L_Scala": L_Scala,
    "X_Torre0": lambda: X_Torre(0), "X_Torre1": lambda: X_Torre(1), "X_Torre2": lambda: X_Torre(2), "X_Torre3": lambda: X_Torre(3), "X_Muro": lambda: X_Muro(0), "X_MuroStretto": lambda: X_Muro(0, 5.6), "X_MuroAlto": lambda: X_Muro(1), "X_Gradone": X_Gradone, "X_Oblo": X_Oblo, "X_Tetto": X_Tetto, "X_Bocca": X_Bocca, "X_Culla": X_Culla, "X_Occhio": X_Occhio, "X_Palpebra": X_Palpebra,
    "X_Sala": X_Sala, "X_SalaTesta": X_SalaTesta, "X_SalaFondo": lambda: X_SalaTesta(False), "X_Condotto": X_Condotto,
}


def camino(c, x, y, r, z0, z1):
    k = r / 3.0; z = math.floor(z0 / 9) * 9
    while z < z1 - 3.01:
        a, b = max(z, z0), min(z + 9, z1 - 3)
        if b - a > .5: c("Camino", (x, y, a), Rz(40 * z), (k, k, (b - a) / 9))
        z += 9
    c("CaminoTesta", (x, y, z1 - 3), s=(k, k, 1))


CASE = {}; FASE = 30.0      # la fase che ingrana i due denti: trovata provando
c = CASE["0_0"] = Casa(); c("C_Fronte")
for n, g in (("C_Tubi", 60), ("C_Oblo", 120), ("C_Scala", 180)): c(n, R=Rz(g))
c("C_Oblo", R=Rz(-120), s=(1, -1, 1)); c("C_Tubi", R=Rz(-60), s=(1, -1, 1)); c("Duomo"); c("Pensilina"); camino(c, -13.5, -11.5, 3.0, 0, 52); c("TuboFumi"); c("TuboFianco"); c("Ingranaggio", (0, 15.5, 14), Rz(90), modo=1, vel=16); c("Perno", (0, 15.5, 14), Rz(90))
c = CASE["0_1"] = Casa(); c("L_Mezzo"); c("L_Capo"); c("L_Capo", s=(1, -1, 1)); [c("L_Sella", (0, y, 0)) for y in (-13, 0, 13)]; c("L_Scala"); camino(c, 0, -8, 2.6, 22, 42); camino(c, 0, 8, 2.2, 22, 36); c("Ingranaggio", (-13.5, 0, 13), Rz(180), (1, 6.5 / 6, 6.5 / 6), modo=1, vel=14); c("Perno", (-13.5, 0, 13), Rz(180))
c = CASE["0_2"] = Casa(); c("P_Basso"); c("P_Alto"); [c("P_Lato" if k % 2 else "P_Lato2", R=Rz(60 * k)) for k in range(1, 6)]; [c("P_LatoAlto", R=Rz(60 * k)) for k in range(1, 6)]; c("P_Collare"); c("Duomo", (0, 0, 39 - 26 * 7.2 / 8.4), s=(9.5 / 13, 9.5 / 13, 7.2 / 8.4)); c("Spirale"); camino(c, -11, 8, 2.6, 20, 58); c("Ingranaggio", (3, -14.5, 12), Rz(-90), (1, 5.5 / 6, 5.5 / 6), 1, 18); c("Perno", (3, -14.5, 12), Rz(-90), (.8, 1, 1)); c("Perno", (10.25, -14.5, 19.25), Rz(-90), (1.6, .8, .8)); c("Pignone", (10.25, -14.5, 19.25), Rz(-90) @ Rx(FASE), (1, .5, .5), 1, -30)
c = CASE["0_3"] = Casa()
for k, h in enumerate((24, 31, 27)):
    o = (2, (k - 1) * 17, 0); c("S_Fronte", o); [c("S_Lato" if j % 2 else "S_Lato2", o, Rz(72 * j)) for j in range(1, 5)]
    if h > 24: c("S_Giunta", (2, o[1], 24), s=(1, 1, (h - 24) / 4))
    c("S_Duomo", (2, o[1], h)); c("S_Tubo%d" % k)
camino(c, -13, 0, 3.6, 0, 54); c("Ingranaggio", (13.5, -8.5, 20), s=(1, .7, .7), modo=1, vel=20); c("Ingranaggio", (12.5, 8.5, 24), s=(1, .6, .6), modo=1, vel=-25); c("Perno", (13.5, -8.5, 20), s=(2.2, 1, 1)); c("Perno", (12.5, 8.5, 24), s=(2, 1, 1))
c = CASE["0_P"] = Casa(); c("X_Bocca"); c("X_MuroStretto", R=Rz(28.1)); c("X_MuroStretto", R=Rz(-28.1))
for k in range(16):
    g = 22.5 * k; (c("X_Muro", R=Rz(g)) if 2 <= k <= 14 and k not in (4, 12) else None); c("X_MuroAlto", R=Rz(g)); c("X_Gradone", R=Rz(g))
for k in range(8): c("X_Tetto", R=Rz(45 * k)); a = math.radians(9 / 23 * 180 / PI + 18 / 23 * 180 / PI * k); R_, t = su(23 + .6, math.degrees(a), 25); c("X_Oblo", tuple(t), R_)
c("X_Culla"); c("X_Occhio", (0, 0, 58), modo=2); c("X_Palpebra", (0, 0, 58), modo=5); c("X_Palpebra", (0, 0, 58), s=(1, 1, -1), modo=6)
for sx in (-1, 1):
    for sy in (-1, 1): H = 78 if sx < 0 else 58; [c("X_Torre%d" % i, (sx * 40, sy * (38 if sx < 0 else 41), 1), Rz(90 * i), (1, 1, (H - 1) / 78)) for i in range(4)]
for e in SY: [c("X_Sala", (-24 + 5.5 + 11 * i, e * 36, 0), s=(1, e, 1)) for i in range(4)]; c("X_SalaTesta", (20, e * 36, 0)); c("X_SalaFondo", (-24, e * 36, 0), Rz(180)); c("X_Condotto", s=(1, e, 1)); c("Ingranaggio", (24.5, e * 15, 28), modo=1, vel=10 * e); c("Perno", (24.5, e * 15, 28), s=(1.8, 1.2, 1.2))
VISTE = {"0_0": ((0, -100, 1150), 4000, 32, 12), "0_1": ((0, 0, 800), 4400, 32, 14), "0_2": ((0, 0, 1350), 5600, 32, 12), "0_3": ((0, 0, 1150), 5400, 30, 14), "0_P": ((0, 0, 1500), 7600, 22, 9)}
if __name__ == "__main__": avvia(CATALOGO, "TC_R", CASE, VISTE)

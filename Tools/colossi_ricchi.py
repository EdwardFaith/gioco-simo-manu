# EYE IN THE SKY - (Claude di Simo) I TRE COLOSSI RIFATTI (disegni approvati da Simo il 2026-12-27). Prende il posto dei pezzi di
# Tools/colossi_blender.py tenendo gli stessi perni e gli stessi punti deboli.
#   R = il TITANO DELL'OCCHIO: carne scoperta e lamiere imbullonate; un braccio di carne e uno che e' un cannone; mezza faccia; catene.
#   O = l'ANGELO COLOSSALE: una statua velata, spaccata; dentro c'e' solo luce; quattro braccia; un'aureola d'occhi.
#   V = il RAGNO TITANO: zampe alte e sottili, falci lunghe al posto dei fucili, uova vive sulla pancia, bava d'acido.
# Unita' "da gundam" (in gioco K volte). Pezzi destri (+Y). FINE = i dettagli piccoli, solo sul guscio liscio e non nei cubetti.
import math
import numpy as np
from modelli_lib import *

C, S = math.cos, math.sin
TAU = 2 * PI
CARNE = Mat((0.44, 0.085, 0.065), 0.32, 0.0, edge=(0.66, 0.26, 0.20), var=0.35, groove=0.9)
CARNE2 = Mat((0.30, 0.05, 0.05), 0.30, 0.0, edge=(0.5, 0.18, 0.15), var=0.3, groove=0.9)
PELLE = Mat((0.56, 0.34, 0.27), 0.5, 0.0, var=0.3)
TENDINE = Mat((0.74, 0.62, 0.50), 0.4, 0.0, var=0.2)
LAM = Mat((0.30, 0.035, 0.03), 0.48, 0.7, edge=(0.30, 0.24, 0.22), var=0.45, crack=(0.05, 0.02, 0.02))
FER = Mat((0.075, 0.07, 0.072), 0.46, 0.85, edge=(0.34, 0.31, 0.29), var=0.35)
OSSO = Mat((0.66, 0.58, 0.44), 0.55, 0.0, var=0.3, groove=0.6)
SCL = Mat((0.70, 0.54, 0.48), 0.14, 0.0, glow=0.04, var=0.1)
VENA = Mat((0.50, 0.03, 0.03), 0.3, 0.0)
IRI = Mat((1.0, 0.13, 0.03), 0.2, 0.0, glow=0.6, var=0.3)
IRI2 = Mat((1.0, 0.42, 0.06), 0.2, 0.0, glow=0.8)
PUP = Mat((0.004, 0.004, 0.005), 0.05, 0.0, var=0.0)
BRACE = Mat((1.0, 0.30, 0.04), 0.4, 0.0, glow=0.8)
MAR = Mat((0.62, 0.59, 0.53), 0.42, 0.0, edge=(0.80, 0.77, 0.70), var=0.16, groove=0.75)
MAR2 = Mat((0.40, 0.38, 0.35), 0.6, 0.0, var=0.25, groove=0.8)
ORO = Mat((0.62, 0.38, 0.09), 0.28, 1.0, edge=(0.9, 0.66, 0.26), var=0.2)
LUCE = Mat((1.0, 0.84, 0.5), 0.3, 0.0, glow=0.95)
CREPA = Mat((1.0, 0.72, 0.28), 0.3, 0.0, glow=0.75)
IRIO = Mat((0.95, 0.50, 0.06), 0.15, 0.0, glow=0.55, var=0.3)
CHI = Mat((0.035, 0.085, 0.03), 0.26, 0.15, edge=(0.20, 0.32, 0.10), var=0.4, groove=0.6)
CHI2 = Mat((0.016, 0.022, 0.014), 0.3, 0.1, edge=(0.12, 0.16, 0.07), var=0.3)
MEMB = Mat((0.20, 0.13, 0.06), 0.45, 0.0, var=0.4, groove=0.8)
UOVO = Mat((0.50, 0.58, 0.16), 0.16, 0.0, glow=0.22, var=0.35)
LARVA = Mat((0.16, 0.20, 0.05), 0.3, 0.0)
ACIDO = Mat((0.45, 1.0, 0.10), 0.08, 0.0, glow=0.75)
OCCHIOV = Mat((0.55, 1.0, 0.20), 0.08, 0.0, glow=0.55, var=0.2)
SY = (1, -1)


def spina(p, m, a, b, r, piega=(0, 0, 0)):
    a, b = V(*a), V(*b); loft(p, m, spline([a, (a + b) / 2 + V(*piega), b], 7), np.linspace(1, 0.05, 7)[:, None] * np.array([[r, r]]), ref=(0.13, 0.31, 0.94), seg=9)


def veste(p, m, pts, raggi, pieghe=14, prof=0.11, seme=0, seg=64, n=26, ref=(1, 0, 0), taglio=None):
    """Una stoffa scolpita: un tubo con le pieghe che si allargano in basso. taglio(u, a) True = buco (la rottura)."""
    P = spline([V(*q) for q in pts], n); R = np.array([[np.interp(k / (n - 1), np.linspace(0, 1, len(raggi)), [r[j] for r in raggi]) for j in (0, 1)] for k in range(n)]); rng = np.random.RandomState(seme); f = rng.uniform(0, TAU, 3)
    T = np.gradient(P, axis=0); vs = []
    for i in range(n):
        t = unit(T[i]); A = V(*ref); A = unit(A - t * (A @ t)); B = np.cross(t, A); u = i / (n - 1)
        for j in range(seg):
            a = TAU * j / seg; w = abs(S(pieghe * 0.5 * a + f[0] + 0.7 * S(3 * a + f[1]) + 0.5 * u)); g = 1 + prof * (0.35 + 0.9 * u) * (w ** 0.7 * 2 - 1.1) + 0.02 * S(5 * a + 9 * u + f[2])
            vs.append(P[i] + (A * C(a) * R[i, 0] + B * S(a) * R[i, 1]) * g)
    N = len(vs); q = [v - (v - P[i // seg]) * 0.10 for i, v in enumerate(vs)]; fs = []; E = set()
    for i in range(n - 1):
        for j in range(seg):
            if taglio and taglio(i / (n - 1), math.degrees(TAU * j / seg)): continue
            a_, b_, c_, d_ = i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j; fs.append((a_, b_, c_, d_)); E.update(((a_, b_), (b_, c_), (c_, d_), (d_, a_)))
    p.add(np.array(vs + q), fs + [tuple(x + N for x in t[::-1]) for t in fs] + [(b_, a_, a_ + N, b_ + N) for a_, b_ in E if (b_, a_) not in E], m)


def applica(G):
    IB, GB, OCCHI_V = G["IB"], G["GB"], G["OCCHI_V"]
    fine = lambda: GB.DETTAGLI
    def dadi(p, pts, r=4.5, m=FER):
        if fine():
            for q in pts: ball(p, m, q, (r, r, r), seg=7, ring=5)
    def lamiera(p, c, size, R=None, m=LAM, taper=0.85, bev=0.16):
        """Una lamiera imbullonata col bordo di ferro."""
        c = V(*c); X = np.eye(3) if R is None else np.asarray(R); box(p, FER, c, V(*size) * V(0.86, 1.05, 1.05), X, bev=bev, taper=taper); box(p, m, c + X @ V(size[0] * 0.16, 0, 0), V(*size) * V(1.0, 0.92, 0.92), X, bev=bev, taper=taper)
        dadi(p, [c + X @ V(size[0] * 0.66, sy * size[1] * 0.38 * taper, sz * size[2] * 0.38 * taper) for sy in SY for sz in SY], max(3.0, min(size[1:]) * 0.05))
    def fili(p, a, b, m, w=26, r=5, n=4):
        """I tendini: strisce chiare che tengono insieme muscolo e ferro."""
        a, b = V(*a), V(*b)
        for k in range(n): o = V(0, (k - (n - 1) / 2) * w / n, 0); tube(p, m, [a + o * 0.4, (a + b) / 2 + o + V(6, 0, 0), b + o * 0.4], r, r * 0.7, 7, 8)
    def catene(p, a, b, cade, r=8.0):
        a, b = V(*a), V(*b); L = np.linalg.norm(b - a) * (1 + abs(cade) * 0.004); n = max(4, int(L / (r * 2.7))); P = spline([a, (a + b) / 2 + V(0, 0, -cade), b], n + 1)
        if not fine(): tube(p, FER, P[::2], r * 0.9, r * 0.9, 6, 10); return
        for i in range(n):
            t = unit(P[i + 1] - P[i]); u = unit(np.cross(t, V(0.3, 0.2, 1))); u = u if i % 2 else np.cross(t, u); c = (P[i] + P[i + 1]) / 2
            q = [c + t * C(x) * r * 1.9 + u * S(x) * r for x in np.linspace(0, TAU, 11)]; tube(p, FER, q, r * 0.36, r * 0.36, 6, 14)

    # ============================================================== il titano dell'Occhio
    def R_Bacino():
        p = Pezzo(); ball(p, CARNE2, (0, 0, -8), (54, 96, 46), seg=30, ring=18)
        for s in SY:
            ball(p, FER, (0, s * 95, -10), 45, seg=22, ring=14); muscle(p, CARNE, (30, s * 12, 34), (18, s * 92, -34), 30, 26, fib=8, depth=0.14); muscle(p, CARNE, (-34, s * 14, 22), (-30, s * 88, -44), 44, 38, fib=8, depth=0.14)
            lamiera(p, (12, s * 118, -34), (92, 20, 96), rot(0, 0, s * 10)); [spina(p, FER, (20 - k * 24, s * 128, -10), (20 - k * 24, s * 158, 6), 8) for k in range(3)]
        lamiera(p, (56, 0, -30), (24, 74, 92), rot(8, 0, 0)); box(p, FER, (6, 0, 28), (128, 178, 20), bev=0.3); ball(p, OSSO, (78, 0, 26), (12, 22, 20), seg=16, ring=10)   # la cintura col teschio
        for s in SY: ball(p, PUP, (88, s * 8, 28), (5, 5.5, 6), seg=10, ring=7)
        for k in range(5): catene(p, (62, -84 + k * 34, 22), (62, -50 + k * 34, 22), 30 + 10 * (k % 2), 6)
        for k in range(7): a = PI + (k - 3) * 0.38; veste(p, Mat((0.10, 0.03, 0.025), 0.85, 0.0, var=0.4), [(C(a) * 62, S(a) * 90, 14), (C(a) * 74, S(a) * 100, -60), (C(a) * 82, S(a) * 104, -130 - 22 * (k % 3))], [(6, 22), (6, 24), (3, 9)], 5, 0.16, k, 18, 8)
        return p
    def R_Busto():
        p = Pezzo(); c = V(70, 0, 138)
        for k in range(5): cyl(p, FER if k % 2 else CARNE2, V(-10, 0, k * 12 - 4), V(-10, 0, k * 12 + 7), 52, 54, 26, 0.3)     # la colonna
        ball(p, CARNE2, (-6, 0, 150), (72, 122, 92), seg=40, ring=24)
        for s in SY:
            for k in range(3): muscle(p, CARNE, (52 - 2 * k, s * 18, 72 - k * 23), (46, s * 52, 70 - k * 23), 18, 16, fib=5, depth=0.12)       # la pancia
            muscle(p, CARNE, (20, s * 60, 10), (34, s * 96, 118), 30, 34, fib=9, depth=0.16)
            muscle(p, CARNE, (70, s * 40, 214), (34, s * 158, 186), 34, 42, fib=10, depth=0.15); muscle(p, CARNE, (66, s * 64, 84), (30, s * 148, 168), 28, 34, fib=9, depth=0.15)     # i pettorali tirati attorno all'occhio
            muscle(p, CARNE2, (-18, s * 26, 256), (-8, s * 176, 214), 36, 30, fib=9, depth=0.15); muscle(p, CARNE, (-62, s * 24, 60), (-40, s * 132, 200), 40, 48, fib=11, depth=0.16)
            for k in range(5): z = 70 + k * 22; tube(p, OSSO, [V(-66, s * 16, z + 22), V(-40, s * (98 + 5 * k), z + 10), V(18, s * (104 + 7 * k), z - 6), V(48, s * (92 + 4 * k), z - 12)], 7, 5.5, 9, 18)     # le costole fuori dalla carne
            fili(p, (44, s * 70, 206), (14, s * 160, 200), TENDINE, 36, 4)
        # la spalla destra e' di ferro, la sinistra e' di carne (il braccio cannone e' a destra)
        for k in range(3): shell(p, LAM, (0, 178, 186 - k * 6), (84 - k * 4, 72 - k * 3, 70 - k * 4), (-180, 180), (62 - k * 24, 90 - k * 26), thick=11, trim=FER, trim_r=5, nu=26, nv=6)
        for k in range(5): a = -1.2 + 0.6 * k; spina(p, FER, (S(a) * 40, 200 + C(a) * 16, 232), (S(a) * 66, 226 + C(a) * 40, 296 - abs(a) * 18), 13)
        muscle(p, CARNE, (0, -150, 238), (4, -206, 152), 58, 52, fib=12, depth=0.16); lamiera(p, (-10, -190, 232), (76, 60, 18), rot(0, 0, 18))
        # L'OCCHIO: le palpebre di carne cucite alla ghiera, l'iride a raggi
        cyl(p, FER, c + V(-24, 0, 0), c + V(20, 0, 0), 84, 77, 40, 0.2); ball(p, SCL, c + V(6, 0, 0), (54, 62, 62), seg=44, ring=28)
        ball(p, IRI, c + V(29, 0, 0), (34, 36, 36), seg=36, ring=18); ball(p, IRI2, c + V(44, 0, 0), (21, 21, 21), seg=28, ring=14); ball(p, PUP, c + V(50, 0, 0), (17, 8, 17), seg=18, ring=12)
        for k in range(20):
            a = TAU * k / 20; d = V(0, C(a), S(a)); e = V(0, -S(a), C(a))
            if fine(): tube(p, IRI2, [c + V(55, 0, 0) + d * 13, c + V(57, 0, 0) + d * 24, c + V(50, 0, 0) + d * 33], 1.6, 0.7, 5, 6); tube(p, VENA, [c + V(30, 0, 0) + d * 54, c + V(43, 0, 0) + d * 45 + e * 4, c + V(52, 0, 0) + d * 38 - e * 3], 2.0, 0.6, 5, 8)
            if k % 2: tube(p, CARNE, [c + V(14, 0, 0) + d * 72, c + V(0, 0, 0) + d * 98 + e * 6, c + V(-26, 0, 0) + d * 122], 10, 4, 9, 12)
            else: cyl(p, FER, c + V(10, 0, 0) + d * 70, c + V(29, 0, 0) + d * 70, 5.5, 4.5, 7, 0.25)
        for s in SY: shell(p, CARNE, c + V(4, 0, 0), (64, 74, 70), (-82, 82), (34, 86), thick=8, trim=TENDINE, trim_r=2.4, nu=26, nv=8, R=np.diag([1, 1, 1]) if s > 0 else rot(0, 0, 180))
        for s in SY:       # le ciminiere e le catene sul petto
            for k in range(2): x = -84 - 26 * k; cyl(p, FER, V(x, s * (44 + 18 * k), 176), V(x - 12, s * (52 + 22 * k), 330 - 40 * k), 19, 16, 18, 0.1); cyl(p, LAM, V(x - 12, s * (52 + 22 * k), 322 - 40 * k), V(x - 13, s * (52 + 22 * k), 340 - 40 * k), 21, 23, 18, 0.2); ball(p, BRACE, (x - 13, s * (52 + 22 * k), 337 - 40 * k), (14, 14, 6), seg=12, ring=7)
        box(p, FER, (-86, 0, 140), (54, 128, 136), bev=0.18); [box(p, BRACE, (-112, 0, 108 + k * 22), (8, 88, 9), bev=0.2) for k in range(4)]
        catene(p, (56, -128, 226), (64, 96, 70), 34, 10); catene(p, (52, -150, 190), (52, 60, 44), 26, 8); catene(p, (48, 130, 226), (56, 40, 226), 26, 7)
        return p
    def R_Testa():
        p = Pezzo(); muscle(p, CARNE, (-14, 0, -8), (0, 0, 34), 34, 36, fib=9, depth=0.14); [fili(p, (8, s * 22, 2), (18, s * 18, 30), TENDINE, 14, 3, 3) for s in SY]
        ball(p, PELLE, (0, 0, 66), (48, 40, 50), seg=34, ring=22); box(p, PELLE, (24, 0, 30), (52, 52, 30), bev=0.45, taper=0.8)
        # meta' (-Y) e' ancora viso: pelle, zigomo, un occhio vivo; meta' (+Y) e' teschio di ferro con la lampada
        shell(p, LAM, (0, 2, 66), (53, 45, 55), (4, 178), (-34, 88), thick=6, trim=FER, trim_r=3, nu=20, nv=14); lamiera(p, (44, 24, 42), (12, 34, 30), rot(0, 26, 0))
        cyl(p, FER, V(34, 17, 62), V(56, 18, 62), 17, 15, 20, 0.2); ball(p, IRI, (54, 18, 62), (9, 12, 12), seg=18, ring=12); ball(p, IRI2, (60, 18, 62), (5, 6, 6), seg=12, ring=8)
        ball(p, CARNE2, (38, -16, 62), (12, 14, 10), seg=16, ring=10); ball(p, SCL, (42, -16, 61), (8, 9, 8), seg=16, ring=10); ball(p, IRI, (48, -16, 61), (3, 4.5, 4.5), seg=10, ring=7)
        muscle(p, PELLE, (40, -4, 76), (30, -34, 74), 8, 7, fib=3, depth=0.1); muscle(p, CARNE, (36, -30, 50), (30, -26, 22), 12, 10, fib=5, depth=0.2); spina(p, PELLE, (42, -1, 66), (56, -1, 42), 8)      # sopracciglio, guancia strappata, naso
        for k in range(8): y = -21 + 6 * k; box(p, OSSO if y < 2 else FER, (50 - abs(y) * 0.35, y, 27), (7, 5, 13), bev=0.3); box(p, OSSO if y < 2 else FER, (48 - abs(y) * 0.35, y, 13), (7, 5, 11), bev=0.3)
        box(p, FER, (26, 0, 5), (54, 56, 14), bev=0.3, taper=0.8); [cyl(p, FER, V(0, s * 40, 34), V(0, s * 51, 34), 15, 13, 16, 0.2) for s in SY]; [tube(p, FER, [V(6, s * 46, 32), V(30, s * 40, 16), V(44, s * 26, 6)], 4.5, 4.5, 7, 10) for s in SY]
        for k in range(5): spina(p, FER, (26 - 17 * k, 4, 112 - 2 * abs(k - 1)), (14 - 24 * k, 6, 146 - 7 * abs(k - 1)), 7)
        for k in range(4): tube(p, FER, [V(-34, -20 + 13 * k, 70), V(-62, -26 + 17 * k, 42), V(-60, -30 + 20 * k, -6)], 6, 6, 8, 12)
        return p
    def arto(p, a, b, w, carne=True):
        """Un tratto d'arto: l'osso di ferro e tre muscoli attorno."""
        a, b = V(*a), V(*b); cyl(p, FER, a, b, w * 0.45, w * 0.4, 16)
        for k, (g, s) in enumerate(((0.3, 1.0), (2.3, 0.9), (4.4, 0.95))): o = V(C(g), S(g), 0) * w * 0.42; muscle(p, CARNE if k != 1 else CARNE2, a + o * 0.7, b + o * 0.5, w * 0.62 * s, w * 0.56 * s, fib=9, depth=0.17, peak=0.38 + 0.1 * k)
    def ginocchio(p, z, r, L):
        cyl(p, FER, V(0, -L / 2, z), V(0, L / 2, z), r, r, 26, 0.15); [cyl(p, LAM, V(0, s * L / 2, z), V(0, s * (L / 2 + 8), z), r * 0.72, r * 0.6, 20, 0.2) for s in SY]; [ball(p, BRACE, (0, s * (L / 2 + 7), z), (r * 0.26, 4, r * 0.26), seg=12, ring=8) for s in SY]
    def R_Coscia():
        p = Pezzo(); ball(p, FER, (0, 0, 0), 42, seg=20, ring=12); arto(p, (0, 0, -10), (0, 0, -200), 58); lamiera(p, (46, 4, -92), (26, 72, 112), rot(-4, 0, 0)); lamiera(p, (0, 52, -84), (76, 20, 120), rot(0, 0, 4)); fili(p, (34, -10, -150), (30, -6, -206), TENDINE, 40, 5)
        ginocchio(p, -210, 40, 96); catene(p, (30, 48, -40), (-40, 44, -60), 34, 7); return p
    def R_Stinco():
        p = Pezzo(); arto(p, (0, 0, -8), (0, 0, -170), 50); spina(p, FER, (44, 0, -6), (62, 0, 44), 24); lamiera(p, (44, 0, -84), (28, 66, 134), rot(4, 0, 0)); muscle(p, CARNE, (-24, 0, -22), (-14, 0, -140), 46, 44, fib=10, depth=0.17, peak=0.32)
        for k in range(3): spina(p, FER, (54, 0, -50 - 34 * k), (90, 0, -34 - 34 * k), 10)
        for s in SY: tube(p, FER, [V(-20, s * 34, -10), V(-48, s * 38, -80), V(-22, s * 30, -160)], 7, 7, 9, 14)
        cyl(p, FER, V(0, -34, -180), V(0, 34, -180), 28, 28, 20, 0.2); return p
    def R_Piede():
        p = Pezzo(); box(p, FER, (22, 0, -28), (176, 92, 22), bev=0.2, taper=0.8); lamiera(p, (12, 0, -8), (112, 78, 36), rot(-8, 0, 0)); muscle(p, CARNE, (-46, 0, 10), (70, 0, -22), 26, 30, fib=8, depth=0.15)
        for k in range(3): y = (k - 1) * 30; loft(p, FER, [V(84, y, -16), V(118, y * 1.15, -14), V(146, y * 1.25, -38)], [(17, 15), (13, 12), (2, 2)], ref=(0, 1, 0), seg=10)
        spina(p, FER, (-62, 0, -18), (-104, 0, -38), 16); cyl(p, FER, V(0, -40, 0), V(0, 40, 0), 30, 30, 20, 0.2); return p
    def R_Braccio():
        p = Pezzo(); ball(p, CARNE2, (0, 0, 0), 46, seg=20, ring=14); arto(p, (0, 0, -14), (0, 0, -146), 52); muscle(p, CARNE, (22, 0, -18), (12, 0, -138), 44, 42, fib=11, depth=0.18, peak=0.5, bend=(10, 0, 0)); lamiera(p, (0, 48, -66), (72, 18, 82), rot(0, 0, 6)); fili(p, (28, 0, -112), (18, 0, -152), TENDINE, 34, 5)
        ginocchio(p, -150, 31, 82); return p
    def R_Avambraccio():
        """Il braccio di CARNE: scorticato, con la mano grande e le catene al polso."""
        p = Pezzo(); arto(p, (0, 0, -8), (0, 0, -132), 46); muscle(p, CARNE, (14, 14, -10), (6, 6, -124), 36, 34, fib=11, depth=0.18, peak=0.3); fili(p, (20, 0, -82), (16, 0, -146), TENDINE, 40, 4, 5)
        for k in range(2): cyl(p, FER, V(0, 0, -120 - 14 * k), V(0, 0, -130 - 14 * k), 40, 40, 24, 0.2)
        catene(p, (38, 0, -128), (-34, 10, -128), 60, 8); ball(p, CARNE2, (6, 0, -160), (24, 34, 30), seg=18, ring=12); muscle(p, CARNE, (14, -26, -146), (22, 26, -176), 14, 13, fib=5, depth=0.15)
        for k in range(4): y = -24 + k * 16; loft(p, CARNE, spline([V(14, y, -176), V(34, y * 1.15, -200), V(26, y * 1.2, -226), V(10, y * 1.1, -238)], 9), np.interp(np.linspace(0, 1, 9), (0, 0.45, 1), (11, 9.5, 5)), ref=(0, 1, 0), seg=10); ball(p, TENDINE, (35, y * 1.15, -200), 8.5, seg=10, ring=7); spina(p, OSSO, (14, y * 1.1, -234), (0, y, -252), 5)
        loft(p, CARNE, spline([V(18, -32, -150), V(42, -42, -172), V(46, -30, -198)], 7), [10, 10, 9.5, 9, 8, 7, 5], ref=(0, 1, 0), seg=10); return p
    def R_Cannone():
        """L'altro braccio: un cannone imbullonato al gomito (la bocca a z -250), la caldaia accesa dietro."""
        p = Pezzo(); cyl(p, FER, V(0, 0, 0), V(0, 0, -60), 40, 58, 28, 0.15); cyl(p, LAM, V(0, 0, -52), V(0, 0, -142), 64, 58, 32, 0.12); [cyl(p, FER, V(0, 0, z), V(0, 0, z - 11), 68, 68, 32, 0.25) for z in (-54, -92, -132)]
        cyl(p, FER, V(0, 0, -138), V(0, 0, -236), 44, 40, 30, 0.08); cyl(p, LAM, V(0, 0, -214), V(0, 0, -252), 47, 52, 30, 0.2); cyl(p, PUP, V(0, 0, -249), V(0, 0, -253.5), 35, 35, 26, 0.1); ball(p, BRACE, (0, 0, -252), (25, 25, 4), seg=18, ring=8)
        for k in range(8): a = TAU * k / 8; d = V(C(a), S(a), 0); dadi(p, [d * 68 + V(0, 0, z - 5) for z in (-54, -92, -132)], 5); k % 2 and spina(p, FER, d * 48 + V(0, 0, -232), d * 74 + V(0, 0, -262), 9)
        for k in range(3): box(p, BRACE, (-62, 0, -74 - k * 20), (12, 46, 8), bev=0.2)
        for s in SY: tube(p, FER, [V(-20, s * 40, 4), V(-58, s * 54, -50), V(-40, s * 48, -150), V(-28, s * 30, -200)], 9, 9, 9, 16)
        muscle(p, CARNE, (26, 0, 0), (54, 0, -76), 28, 24, fib=8, depth=0.18); muscle(p, CARNE, (0, 34, 2), (6, 60, -64), 24, 20, fib=7, depth=0.18); catene(p, (52, -34, -60), (44, 40, -140), 26, 8)
        cyl(p, FER, V(-40, 0, -150), V(-64, 0, -210), 15, 15, 14, 0.2); return p

    # ============================================================== l'angelo colossale
    def crepe(p, pts, r=3.0):
        tube(p, CREPA, pts, r, r * 0.35, 6, 16)
    def manoM(p, at, d, su, s=1.0, dita=0.25):
        """Una mano di marmo: dal polso verso d; su = il dorso."""
        d, su = unit(V(*d)), unit(V(*su)); l = np.cross(su, d); at = V(*at); loft(p, MAR, [at, at + d * 16 * s, at + d * 44 * s], [(8 * s, 12 * s), (10 * s, 20 * s), (8 * s, 20 * s)], ref=su, seg=14, exp=2.4)
        for k in range(4): y = (k - 1.5) * 10 * s; L = (34, 42, 39, 29)[k] * s; q = at + d * 42 * s + l * y; loft(p, MAR, spline([q, q + d * L * 0.5 - su * L * dita * 0.2, q + d * L * 0.95 - su * L * dita], 7), np.linspace(5.2, 2.6, 7) * s, ref=su, seg=9)
        q = at + d * 14 * s - l * 18 * s; loft(p, MAR, spline([q, q + d * 18 * s - l * 12 * s, q + d * 38 * s - l * 12 * s], 6), np.linspace(6, 3, 6) * s, ref=su, seg=9)
    def O_Bacino():
        p = Pezzo(); veste(p, MAR, [(0, 0, 44), (0, 0, 0), (0, 0, -64), (-4, 0, -120)], [(58, 74), (72, 118), (84, 138), (92, 146)], 22, 0.10, 3, 96, 18, taglio=lambda u, a: u > 0.45 and (abs((a - 4 + 180) % 360 - 180) < 8 + 20 * (u - 0.45)))
        for z, w in ((38, 14), (22, 8)): band_ring(p, ORO, (0, 0, z), 74 if z > 30 else 88, w, 10, seg=44) if False else tube(p, ORO, [V(C(a) * 62, S(a) * 80, z) for a in np.linspace(0, TAU, 33)], w * 0.5, w * 0.5, 9, 48)
        for k in range(3): tube(p, ORO, [V(66, 0, 30), V(82, -10 + 10 * k, -20), V(92, -18 + 18 * k, -96 - 16 * (k % 2))], 5, 4, 8, 14); ball(p, ORO, (92, -18 + 18 * k, -100 - 16 * (k % 2)), 9, seg=12, ring=8)
        [ball(p, LUCE, (0, s * 90, -10), 36, seg=16, ring=10) for s in SY]; return p
    def O_Busto():
        p = Pezzo(); c = V(70, 0, 150)
        ball(p, LUCE, (6, 0, 146), (56, 82, 84), seg=30, ring=18)          # dentro c'e' solo luce
        buco = lambda u, a: (min(abs(a), 360 - abs(a)) < 30 and 0.36 < u < 0.80) or (150 < a < 190 and 0.5 < u < 0.72)
        veste(p, MAR, [(0, 0, 236), (0, 0, 200), (0, 0, 130), (0, 0, 60), (0, 0, 0)], [(40, 78), (74, 138), (82, 128), (66, 92), (58, 76)], 20, 0.07, 5, 96, 34, taglio=buco)
        rng = np.random.RandomState(6)
        for k in range(16):    # i cocci attorno allo squarcio
            a = TAU * k / 16; d = V(0, C(a) * 62, S(a) * 60); ball(p, MAR if k % 3 else MAR2, c + V(rng.uniform(-6, 12), 0, 0) + d * rng.uniform(0.95, 1.12), V(7, rng.uniform(9, 17), rng.uniform(8, 15)), rot(*rng.uniform(-60, 60, 3)), 7, 5, exp=5.0)
        ball(p, LUCE, c + V(12, 0, 0), (26, 40, 40), seg=28, ring=18); tube(p, ORO, [c + V(20, C(a) * 52, S(a) * 52) for a in np.linspace(0, TAU, 33)], 6, 6, 9, 44); [spina(p, ORO, c + V(20, C(a) * 52, S(a) * 52), c + V(16, C(a) * (104 if k % 2 else 78), S(a) * (104 if k % 2 else 78)), 6) for k in range(16) for a in (TAU * k / 16,)]
        for s in SY:
            crepe(p, [c + V(4, s * 60, 26), V(66, s * 92, 196), V(40, s * 118, 214)]); crepe(p, [c + V(0, s * 58, -34), V(72, s * 74, 92), V(56, s * 70, 44)]); crepe(p, [c + V(4, s * 62, -4), V(56, s * 108, 140), V(24, s * 132, 152)])
            ball(p, MAR, (0, s * 172, 184), (60, 56, 60), seg=26, ring=16); veste(p, MAR, [(0, s * 100, 236), (0, s * 160, 236), (0, s * 206, 184)], [(40, 24), (66, 30), (72, 18)], 12, 0.12, 8, 48, 14, ref=(1, 0, 0))   # le spalle col manto
            tube(p, ORO, [V(60, s * 40, 232), V(76, s * 110, 214), V(58, s * 176, 226), V(0, s * 222, 206)], 5, 4, 9, 24)
            # le due braccia in piu', in preghiera sotto il cuore
            q = [V(10, s * 106, 116), V(58, s * 132, 62), V(112, s * 92, 74), V(140, s * 22, 104)]; veste(p, MAR, [q[0], (q[0] + q[1]) / 2 + V(0, s * 6, 0), q[1], (q[1] + q[2]) / 2, q[2]], [(30, 30), (30, 32), (31, 31), (27, 28), (32, 34)], 12, 0.14, 11, 40, 18, ref=(0.2, 0.1, 1)); loft(p, MAR, [q[1], q[2], q[3]], [(20, 20), (17, 17), (11, 12)], ref=(0, 0, 1), seg=16); cyl(p, ORO, q[2] + (q[3] - q[2]) * 0.55, q[2] + (q[3] - q[2]) * 0.68, 16, 15, 18, 0.2)
            manoM(p, q[3], (0.45, -s * 0.16, 1), (0.1, s, 0.1), 1.0, 0.05)
        cyl(p, MAR, V(0, 0, 222), V(6, 0, 262), 36, 28, 24); box(p, MAR2, (-70, 0, 170), (34, 110, 110), bev=0.3); return p
    def O_Testa():
        """Il volto coperto dal velo: si intuiscono orbite, naso e bocca; il velo cade sulle spalle ed e' spaccato."""
        p = Pezzo(); ball(p, LUCE, (0, 0, 58), (34, 30, 40), seg=20, ring=14); n, m = 72, 46; vs = []; rng = np.random.RandomState(3)
        for i in range(m + 1):
            u = i / m; z = 112 - 142 * u ** 0.92
            for j in range(n):
                a = TAU * j / n; r = (S(min(1, u * 2.6) * PI / 2) ** 0.8) * 46; av = max(0, C(a)); bas = max(0, u - 0.62) / 0.38
                x, y = C(a) * r * 1.06, S(a) * r * 0.86; g = 1 + bas * 0.55 + (0.05 + 0.10 * bas) * (1 - av ** 2) * abs(S(9 * a + 2 * S(2 * a))) * min(1, u * 3); x *= g; y *= g
                if av > 0.3:
                    x += 13 * math.exp(-(y / 8) ** 2) * np.interp(z, (30, 38, 62, 74), (0, 1, 0.4, 0)) - 9 * math.exp(-((abs(y) - 15) / 8) ** 2 - ((z - 62) / 8) ** 2) + 4 * math.exp(-(y / 11) ** 2 - ((z - 24) / 4) ** 2) - 4 * math.exp(-(y / 11) ** 2 - ((z - 17) / 3) ** 2) + 5 * math.exp(-(y / 10) ** 2 - ((z - 6) / 6) ** 2)
                    x += 1.6 * S(z * 0.33 + abs(y) * 0.22) * av
                vs.append(V(x, y, z - bas * 6 * abs(S(4.5 * a))))
        rotto = lambda i, j: (abs(j / n - 0.085) < 0.022 + 0.02 * S(i * 1.7) and 6 < i < 24) or (abs(j / n - 0.62) < 0.05 and 8 < i < 20)
        N = len(vs); fs = [(i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n) for i in range(m) for j in range(n) if not rotto(i, j)]; E = {(a, b) for q in fs for a, b in zip(q, q[1:] + q[:1])}; ce = V(0, 0, 40)
        p.add(np.array(vs + [ce + (v - ce) * V(0.92, 0.92, 0.97) for v in vs]), fs + [tuple(x + N for x in q[::-1]) for q in fs] + [(b, a, a + N, b + N) for a, b in E if (b, a) not in E], MAR)
        for s in SY: ball(p, CREPA, (43, s * 17, 60), (4, 9, 3), seg=12, ring=7); crepe(p, [V(48, s * 16, 56), V(50, s * 18, 34), V(48, s * 15, 8)], 1.8)       # la luce che cola dagli occhi
        tube(p, ORO, [V(C(a) * 47, S(a) * 40, 88) for a in np.linspace(0, TAU, 25)], 4, 4, 8, 36); [spina(p, ORO, (C(a) * 47, S(a) * 40, 88), (C(a) * 62, S(a) * 54, 122 + 20 * (k % 2)), 5) for k in range(11) for a in ((k - 5) * 0.42,)]
        # l'aureola d'occhi, dietro la testa
        h = V(-44, 0, 74); tube(p, ORO, [h + V(0, C(a) * 104, S(a) * 104) for a in np.linspace(0, TAU, 41)], 7, 7, 10, 64); tube(p, ORO, [h + V(0, C(a) * 82, S(a) * 82) for a in np.linspace(0, TAU, 41)], 3.5, 3.5, 8, 56); tube(p, ORO, [V(-38, 0, 40), h + V(0, 0, -40), h + V(0, 0, -84)], 7, 6, 9, 8)
        for k in range(12):
            a = TAU * (k + 0.5) / 12; d = V(0, C(a), S(a)); q = h + d * 104; ball(p, SCL, q + V(6, 0, 0), (15, 17, 17), seg=18, ring=12); ball(p, IRIO, q + V(16, 0, 0), (6, 9, 9), seg=14, ring=8); ball(p, PUP, q + V(20.5, 0, 0), (2.6, 2.6, 6), seg=9, ring=6); shell(p, ORO, q + V(5, 0, 0), (18, 20, 20), (-90, 90), (22, 88), thick=3, nu=12, nv=5); spina(p, ORO, q + d * 14, q + d * (62 if k % 3 == 0 else 38), 7)
        return p
    def gambaO(z0, z1, r0, r1, seme): return lambda: _gamba(z0, z1, r0, r1, seme)
    def _gamba(z0, z1, r0, r1, seme):
        p = Pezzo(); ball(p, LUCE, (0, 0, z0), r0[0] * 0.55, seg=16, ring=10); cyl(p, LUCE, V(0, 0, z0), V(0, 0, z1), r1[0] * 0.45, r1[0] * 0.45, 14); L = z1 - z0
        veste(p, MAR, [(0, 0, z0 + 14), (4, 0, z0 + L * 0.35), (2, 0, z0 + L * 0.7), (0, 0, z1 - 8)], [r0, (r0[0] * 1.06, r0[1] * 1.04), ((r0[0] + r1[0]) / 2, (r0[1] + r1[1]) / 2), r1], 15, 0.13, seme, 60, 26, taglio=lambda u, a: abs((a - 40 - 30 * S(u * 7) + 180) % 360 - 180) < 9 * max(0, S((u - 0.25) * 5.2)))
        crepe(p, [V(r0[0] * 0.8, 18, z0 + L * 0.2), V(r0[0], 32, z0 + L * 0.42), V(r1[0] * 0.95, 12, z0 + L * 0.72)], 2.6); tube(p, ORO, [V(C(a) * r1[0] * 1.03, S(a) * r1[1] * 1.03, z1 + 12) for a in np.linspace(0, TAU, 25)], 5, 5, 8, 36); return p
    def O_Piede():
        p = Pezzo(); loft(p, MAR, [V(-44, 0, -18), V(-14, 0, -6), V(40, 0, -18), V(92, 0, -30)], [(18, 24), (30, 30), (22, 36), (9, 36)], ref=(0, 0, 1), seg=22, exp=2.4); [loft(p, MAR, [V(80, (k - 2) * 15, -29), V(104, (k - 2) * 16, -27), V(118 - 5 * abs(k - 1), (k - 2) * 16, -33)], [(9, 8), (8, 8), (3, 3)], ref=(0, 0, 1), seg=10) for k in range(5)]
        box(p, ORO, (24, 0, -37), (160, 86, 7), bev=0.3); [tube(p, ORO, [V(x, -36, -30), V(x - 4, 0, z), V(x, 36, -30)], 4, 4, 8, 14) for x, z in ((54, 4), (24, 14), (-8, 24))]; cyl(p, LUCE, V(0, 0, -4), V(0, 0, 30), 24, 22, 16); return p
    def O_Braccio():
        p = Pezzo(); ball(p, LUCE, (0, 0, 0), 38, seg=16, ring=10); loft(p, MAR, [V(0, 0, 10), V(4, 0, -50), V(2, 0, -110), V(0, 0, -150)], [(40, 40), (40, 38), (32, 30), (28, 28)], ref=(1, 0, 0), seg=24); veste(p, MAR, [(0, 0, 30), (0, 0, -40), (0, 0, -96)], [(48, 46), (56, 54), (62, 60)], 14, 0.15, 4, 56, 18, taglio=lambda u, a: 40 < a < 75 and u > 0.4)
        for z in (-114, -128): cyl(p, ORO, V(1, 0, z), V(1, 0, z - 8), 35, 34, 26, 0.25)
        crepe(p, [V(36, 14, -96), V(34, 10, -122), V(28, 8, -148)], 3); ball(p, LUCE, (0, 0, -150), 26, seg=16, ring=10); return p
    def O_Avambraccio():
        p = Pezzo(); loft(p, MAR, [V(0, 0, 4), V(2, 0, -50), V(0, 0, -110), V(0, 0, -138)], [(29, 28), (33, 31), (22, 22), (17, 19)], ref=(1, 0, 0), seg=24); veste(p, MAR, [(0, 0, 12), (-6, 0, -44), (-22, 0, -92)], [(38, 36), (44, 42), (54, 44)], 13, 0.16, 9, 52, 16, taglio=lambda u, a: 300 < a < 335 and u > 0.35)
        for z in (-100, -112, -124): cyl(p, ORO, V(0, 0, z), V(0, 0, z - 7), 25 - (-100 - z) * 0.1, 24, 24, 0.25)
        manoM(p, (4, 0, -134), (0.15, 0, -1), (-1, 0, 0), 1.7, 0.30); crepe(p, [V(30, 12, -10), V(33, 4, -50), V(24, 8, -92)], 3); return p

    # ============================================================== il ragno titano
    def uovo(p, c, r, seme):
        ball(p, UOVO, c, r, seg=16, ring=11); c = V(*c); r = V(*np.broadcast_to(r, 3))
        if fine(): rng = np.random.RandomState(seme); [tube(p, MEMB, [c + r * unit(V(C(a), S(a), -0.8)) * 1.01, c + r * unit(V(C(a + 0.3), S(a + 0.3), 0.1)) * 1.02, c + r * unit(V(C(a + 0.2), S(a + 0.2), 1.6)) * 1.0], 2.2, 0.8, 5, 9) for a in rng.uniform(0, TAU, 4)]; ball(p, LARVA, c + r * V(0.55, 0.1, 0.45), r * 0.42, seg=8, ring=6)
    def bava(p, a, L, r=4.0):
        a = V(*a); loft(p, ACIDO, [a, a - V(0, 0, L * 0.35), a - V(2, 0, L * 0.75), a - V(2, 0, L)], [(r, r), (r * 0.35, r * 0.35), (r * 0.45, r * 0.45), (r * 0.9, r * 0.9)], ref=(1, 0, 0), seg=8); ball(p, ACIDO, a - V(2, 0, L + r * 0.4), (r, r, r * 1.4), seg=10, ring=7)
    def piastre(p, c, r, n, passo, R=None, m=CHI, spine=True):
        for k in range(n): q = V(*c) + V(-passo * k, 0, 0); f = 1 - 0.05 * k; shell(p, m, q, V(*r) * f, (-105, 105), (-8, 88), thick=9, trim=OSSO, trim_r=2.4, nu=26, nv=10, R=R); spine and [spina(p, OSSO, q + V(-20, s * r[1] * 0.5, r[2] * 0.86), q + V(-62, s * r[1] * 0.78, r[2] * 1.55), 9) for s in SY]
    def V_Corpo():
        p = Pezzo(); ball(p, CHI2, (0, 0, 0), (150, 92, 58), seg=34, ring=18); piastre(p, (74, 0, 8), (78, 104, 78), 3, 62, rot(12, 0, 0))
        for s in SY:
            for k in range(4): x = 105 - k * 68; loft(p, CHI, [V(x, s * 66, -6), V(x, s * 100, -2), V(x, s * 128, -4)], [(34, 34), (30, 30), (25, 25)], ref=(1, 0, 0), seg=16); ball(p, MEMB, (x, s * 122, -5), 28, seg=16, ring=10); spina(p, OSSO, (x, s * 104, 22), (x + 8, s * 124, 62), 9)
            tube(p, MEMB, [V(130, s * 40, -36), V(40, s * 62, -44), V(-90, s * 40, -40)], 13, 9, 9, 18, ridges=14, depth=0.2)
        for k in range(6): tube(p, CHI, [V(100 - 40 * k, -60, -34), V(98 - 40 * k, 0, -62), V(100 - 40 * k, 60, -34)], 9, 9, 9, 14)
        cyl(p, MEMB, V(116, 0, 4), V(168, 0, 8), 48, 38, 26, 0.2); loft(p, MEMB, [V(-108, 0, 4), V(-140, 0, 8), V(-172, 0, 14)], [(46, 46), (24, 24), (36, 36)], ref=(0, 0, 1), seg=20); return p
    def V_Addome():
        p = Pezzo(); c = V(-190, 0, 50); ball(p, MEMB, c, (194, 142, 122), rot(-10, 0, 0), 48, 30, disp=(lambda d: 0.03 * S(d[0] * 26)) if fine() else None); piastre(p, (-46, 0, 34), (64, 118, 116), 3, 58, None, CHI, True)
        rng = np.random.RandomState(12); n = 0
        for k in range(60):       # le uova: a grappolo sul dorso e sui fianchi, dietro le piastre
            z = rng.uniform(-0.15, 1.0); a = rng.uniform(1.35, TAU - 1.35); d = V(math.sqrt(1 - z * z) * C(a), math.sqrt(1 - z * z) * S(a), z)
            if d[0] > -0.02: continue
            r = rng.uniform(19, 34); uovo(p, c + rot(-10, 0, 0) @ (d * V(194, 142, 122) * 1.0), (r, r, r * 1.25), k); n += 1
            if n > 24: break
        for k in range(5): z = 40 - 12 * k; tube(p, OCCHIOV, [V(-120 - 46 * k, 96, -10), V(-124 - 46 * k, 120, 20), V(-128 - 46 * k, 118, 60)], 5, 3, 7, 10); tube(p, OCCHIOV, [V(-120 - 46 * k, -96, -10), V(-124 - 46 * k, -120, 20), V(-128 - 46 * k, -118, 60)], 5, 3, 7, 10)
        loft(p, CHI, [V(-360, 0, 60), V(-410, 0, 40), V(-452, 0, -6)], [(40, 44), (24, 26), (4, 4)], ref=(0, 0, 1), seg=18); [spina(p, OSSO, (-392, s * 18, 40), (-436, s * 44, 0), 9) for s in SY]; [bava(p, (-446 + 30 * k, 6 * k, -4 + 14 * k), 60 + 26 * k, 5) for k in range(2)]; return p
    def V_Testa():
        p = Pezzo(); ball(p, CHI2, (62, 0, 0), (82, 68, 54), seg=34, ring=20); shell(p, CHI, (58, 0, 4), (92, 80, 68), (-128, 128), (20, 90), thick=9, trim=OSSO, trim_r=2.4, nu=34, nv=12)
        for k in range(5): spina(p, OSSO, (96 - 26 * k, 0, 62 + 8 * S(k)), (74 - 34 * k, 0, 112 - 8 * abs(k - 2)), 9); [spina(p, CHI, (70 - 22 * k, s * 54, 44), (40 - 30 * k, s * 92, 86 - 6 * k), 9) for s in SY]
        for y, z, r, x in OCCHI_V:
            for s in SY: ball(p, CHI2, (x - 8, s * y, z), (r * 0.9, r * 1.35, r * 1.35), seg=22, ring=14); ball(p, OCCHIOV, (x, s * y, z), (r * 0.8, r, r), seg=22, ring=14); ball(p, PUP, (x + r * 0.62, s * y, z), (r * 0.25, r * 0.14, r * 0.5), seg=10, ring=7); shell(p, CHI, (x - 2, s * y, z), (r * 1.1, r * 1.32, r * 1.3), (-80, 80), (40, 88), thick=3, nu=12, nv=4)
        ball(p, CARNE2, (112, 0, -34), (26, 26, 18), seg=18, ring=12)       # la bocca viva
        for s in SY:
            loft(p, CHI, spline([V(100, s * 26, -26), V(148, s * 40, -52), V(152, s * 34, -92)], 11), np.interp(np.linspace(0, 1, 11), (0, 0.5, 1), (25, 24, 14)), ref=(0, 1, 0), seg=16); loft(p, OSSO, spline([V(152, s * 34, -84), V(158, s * 26, -132), V(134, s * 4, -178)], 9), np.linspace(15, 1.4, 9), ref=(0, 1, 0), seg=12); bava(p, (139, s * 8, -170), 62 + 16 * s, 5)
            for k in range(3): loft(p, MEMB, spline([V(112, s * (10 + 7 * k), -44), V(136 - 6 * k, s * (12 + 10 * k), -74), V(128 - 6 * k, s * (6 + 8 * k), -104)], 7), np.linspace(7, 2, 7), ref=(0, 1, 0), seg=8)
            tube(p, CHI, [V(74, s * 58, -28), V(130, s * 92, -48), V(166, s * 84, -110)], 11, 5, 10, 14); spina(p, OSSO, (166, s * 84, -106), (168, s * 70, -150), 6)
        [bava(p, (124 + 8 * k, -8 + 8 * k, -50), 70 + 22 * (k % 2), 4.5) for k in range(3)]; return Pezzo().join(p, s=1.3)
    def V_Femore():
        """Alta e sottile: 300 lunga, le piastre a punta, le spine sotto."""
        p = Pezzo(); ball(p, MEMB, (0, 0, 0), 32, seg=18, ring=12); loft(p, CHI, spline([V(0, 0, 0), V(70, 0, 6), V(190, 0, 8), V(300, 0, 0)], 20), [(np.interp(u, (0, 0.2, 0.55, 0.9, 1), (22, 32, 25, 17, 20)), np.interp(u, (0, 0.2, 0.55, 0.9, 1), (22, 28, 22, 16, 19))) for u in np.linspace(0, 1, 20)], ref=(0, 0, 1), seg=20)
        for k in range(4): x = 48 + 60 * k; shell(p, CHI2, (x, 0, 6), (50, 33 - 2 * k, 36 - 2 * k), (-100, 100), (0, 88), thick=5, trim=OSSO, trim_r=1.8, nu=16, nv=7); spina(p, OSSO, (x + 6, 0, 36), (x - 26, 0, 72 - 5 * k), 8)
        for k in range(6): spina(p, OSSO, (50 + 40 * k, 0, -20), (64 + 40 * k, 0, -48), 5)
        for s in SY: tube(p, OCCHIOV, [V(40, s * 25, -4), V(150, s * 23, -2), V(270, s * 16, 0)], 2.6, 2.0, 6, 16)
        spina(p, CHI, (276, 0, 14), (330, 0, 92), 24); cyl(p, CHI2, V(300, -28, 0), V(300, 28, 0), 27, 27, 22, 0.25); [ball(p, OCCHIOV, (300, s * 28, 0), (10, 5, 10), seg=12, ring=8) for s in SY]; return p
    def V_Tibia():
        p = Pezzo(); ball(p, MEMB, (0, 0, 0), 25, seg=16, ring=10); loft(p, CHI, spline([V(0, 0, 0), V(90, 0, 8), V(270, 0, 6), V(390, 0, 0)], 22), [np.interp(u, (0, 0.2, 0.6, 1), (17, 24, 15, 10)) for u in np.linspace(0, 1, 22)], ref=(0, 0, 1), seg=18)
        for k in range(3): x = 70 + 96 * k; shell(p, CHI2, (x, 0, 6), (70, 26 - 4 * k, 29 - 4 * k), (-100, 100), (0, 88), thick=4, trim=OSSO, trim_r=1.6, nu=16, nv=6)
        for k in range(9): spina(p, OSSO, (44 + 36 * k, 0, -14), (62 + 36 * k, 0, -42 + 2 * k), 4.5)
        if fine(): rng = np.random.RandomState(4); [spina(p, CHI2, (x, C(a) * 14, S(a) * 14), (x + 12, C(a) * 34, S(a) * 34), 1.2) for x, a in zip(rng.uniform(30, 370, 60), rng.uniform(0, TAU, 60))]
        loft(p, OSSO, spline([V(372, 0, 0), V(424, 0, 4), V(476, 0, 0)], 9), [(15, 13), (15, 12), (14, 10), (12, 9), (10, 7), (8, 5), (6, 4), (3, 2.4), (1, 1)], ref=(0, 0, 1), seg=12); return p
    def V_Braccio():
        """LA FALCE: spalla (0), gomito alto, una lama d'osso lunga che scende in avanti."""
        p = Pezzo(); G, H = V(-20, 56, 150), V(120, 48, 232); ball(p, MEMB, (0, 0, 0), 31, seg=16, ring=10); loft(p, CHI, spline([V(0, 0, 0), G * 0.5 + V(-14, 8, 0), G], 12), np.interp(np.linspace(0, 1, 12), (0, 0.4, 1), (23, 28, 18)), ref=(1, 0, 0), seg=16); ball(p, CHI2, G, 25, seg=16, ring=10); loft(p, CHI, spline([G, (G + H) / 2 + V(-6, 0, 12), H], 12), np.interp(np.linspace(0, 1, 12), (0, 0.5, 1), (18, 24, 17)), ref=(0, 1, 0), seg=16); spina(p, OSSO, G + V(-10, 4, 8), G + V(-72, 18, 58), 13); [spina(p, OSSO, G * (0.3 + 0.25 * k) + V(-22, 0, 0), G * (0.3 + 0.25 * k) + V(-54, 0, 18), 7) for k in range(3)]
        ball(p, CHI2, H, 21, seg=16, ring=10); B = spline([H, V(214, 46, 262), V(318, 42, 214), V(392, 36, 96), V(404, 32, 10)], 26); loft(p, OSSO, B, [(np.interp(u, (0, 0.2, 0.7, 1), (16, 27, 19, 1.5)), np.interp(u, (0, 0.2, 0.7, 1), (13, 8, 5, 1))) for u in np.linspace(0, 1, 26)], ref=(0, 0, 1), seg=14, exp=1.5); loft(p, CHI, B[:15] + V(0, 0, 8), [(np.interp(u, (0, 0.4, 1), (17, 17, 3)), np.interp(u, (0, 0.4, 1), (15, 11, 3))) for u in np.linspace(0, 1, 15)], ref=(0, 0, 1), seg=12)
        for k in range(7): q = B[6 + 2 * k]; t = unit(B[7 + 2 * k] - B[5 + 2 * k]); o = V(-t[2], 0, t[0]) * -1; spina(p, OSSO, q + o * 14, q + o * 36 + t * 10, 5)
        bava(p, B[-1], 50, 3.5); return p
    def V_Palpo():
        """La zampa davanti con la ghiandola: sputa acido dalla bocca a x 262."""
        p = Pezzo(); ball(p, MEMB, (0, 0, 0), 27, seg=16, ring=10); loft(p, CHI, spline([V(0, 0, 0), V(46, 30, 12), V(92, 22, -30)], 12), np.interp(np.linspace(0, 1, 12), (0, 0.5, 1), (22, 27, 20)), ref=(0, 0, 1), seg=16); spina(p, OSSO, (46, 34, 34), (24, 50, 82), 9)
        ball(p, UOVO, (128, 20, -52), (48, 34, 36), seg=24, ring=16); [tube(p, MEMB, [V(88, 20 + C(a) * 16, -50 + S(a) * 16), V(128, 20 + C(a) * 36, -52 + S(a) * 38), V(176, 20 + C(a) * 20, -46 + S(a) * 20)], 4, 4, 7, 12) for a in np.linspace(0, TAU, 8)[:-1]]
        shell(p, CHI, (128, 20, -48), (58, 42, 44), (-110, 110), (8, 88), thick=6, trim=OSSO, trim_r=2, nu=20, nv=8); loft(p, CHI, [V(166, 20, -46), V(210, 20, -44), V(250, 20, -44)], [(24, 24), (17, 17), (23, 23)], ref=(0, 0, 1), seg=18); ball(p, ACIDO, (252, 20, -44), (8, 17, 17), seg=16, ring=10); [spina(p, OSSO, (244, 20 + C(a) * 21, -44 + S(a) * 21), (284, 20 + C(a) * 15, -44 + S(a) * 15), 6) for a in np.linspace(0, TAU, 7)[:-1]]; bava(p, (256, 20, -60), 54, 4); return p

    P = G["PEZZI"]; occ = {f: {n: q[1] for n, q in P[f].items()} for f in "ROV"}
    nuovi = {"R": {"Bacino": R_Bacino, "Busto": R_Busto, "Testa": R_Testa, "Coscia": R_Coscia, "Stinco": R_Stinco, "Piede": R_Piede, "Braccio": R_Braccio, "Avambraccio": R_Avambraccio, "Cannone": R_Cannone},
             "O": {"Bacino": O_Bacino, "Busto": O_Busto, "Testa": O_Testa, "Coscia": gambaO(0, -210, (50, 50), (44, 44), 21), "Stinco": gambaO(0, -180, (46, 46), (62, 60), 22), "Piede": O_Piede, "Braccio": O_Braccio, "Avambraccio": O_Avambraccio},
             "V": {"Corpo": V_Corpo, "Addome": V_Addome, "Testa": V_Testa, "Femore": V_Femore, "Tibia": V_Tibia, "Braccio": V_Braccio, "Palpo": V_Palpo}}
    for f in "ROV": P[f] = {n: (fn, occ[f].get(n, ())) for n, fn in nuovi[f].items()}

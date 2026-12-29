# EYE IN THE SKY - (Claude delle costruzioni) LA CITTA' TERMITAIO DEI FNORD: coni di terra impastata e resina, piastre di chitina, sacche d'acido che respirano,
# porte che sono bocche. Il palazzo: un termitaio di cinquanta metri con le fauci e sei occhi che ti seguono. Vestono Terra/EyeTerraGenTown.cpp.
#   blender -b --factory-startup --python Tools/case_fnord_blender.py -- <foto|pezzi|fbx|controllo> <cartella> [quali]     oppure  -- dati <file>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from case_lib import *
CARNE = Mat((0.110, 0.030, 0.026), 0.36, 0.0, edge=(0.20, 0.075, 0.058), var=0.55)
BRUNA = Mat((0.050, 0.036, 0.022), 0.26, 0.18, edge=(0.17, 0.12, 0.07), var=0.45)
CAMINO = Mat((0.060, 0.040, 0.026), 0.38, 0.05, edge=(0.17, 0.11, 0.065), var=0.55)
RESINA = Mat((0.082, 0.038, 0.012), 0.12, 0.05, edge=(0.24, 0.13, 0.045), var=0.4)
MEMB = Mat((0.17, 0.36, 0.05), 0.20, 0.0, glow=0.30, var=0.2)
BRACE = Mat((0.30, 0.52, 0.09), 0.14, 0.0, glow=0.30, var=0.2)
C_TERRA, C_RESINA, C_CHIT, C_CARNE, C_OSSO = V(.088, .062, .042), V(.070, .034, .012), V(.040, .046, .024), V(.098, .026, .022), V(.30, .25, .17)
caso = np.random.RandomState
SG = np.radians(60)


def cresta(P, f, seme=0): return 1 - np.abs(rum(P, f, seme)) * 2
def mix(a, b, t): t = np.clip(t, 0, 1)[..., None]; return a * (1 - t) + b * t
def cono_r(R, H, Z, A):
    """Lo stesso conto di ConeR in EyeTerraGenTown.cpp (blocchi)."""
    T = np.clip(np.asarray(Z, float) / H, 0, 1); return R * ((1 - .80 * T ** .86) * (1 + .075 * np.sin(6 * A + 1.8 * np.sin(4.5 * T))) + .041 * np.sin(31 * T) * (1 - T))


def pelle3(p, P, N, H, col, rough, buco=None, spess=20.0, metal=.05):
    """Una pelle coi colori e la lucentezza punto per punto."""
    Q = P + N * H[..., None]; q = Pezzo(); pelle(q, Mat((1, 1, 1), .4, metal, edge=None, var=.35), Q, N, None, buco, spess); K = {tuple(x): i for i, x in enumerate(np.round(Q.reshape(-1, 3), 2).tolist())}; cc = col.reshape(-1, 3); rr = rough.reshape(-1); out, d = q.c[0], q.d[0]
    for i, x in enumerate(np.round(q.v[0], 2).tolist()):
        j = K.get(tuple(x))
        if j is None: out[i] = (.026, .012, .009); d[i, 1] = .5
        else: out[i] = cc[j]; d[i, 1] = rr[j]
    return p.join(q)


def scorza(p, R, H, a0, a1, t0, t1, F=42.0, passo=8.0, buco=None, seme=1, det=1.0):
    """La pelle del cono fra due angoli (gradi) e due quote (0..1): costoloni che si avvitano, pallottole di terra, piastre di chitina, resina che cola."""
    na, nt = max(8, int(math.radians(a1 - a0) * R * B * .8 / passo)), max(8, int((t1 - t0) * H * B / passo)); A, T = np.meshgrid(np.radians(np.linspace(a0, a1, na)), np.linspace(t0, t1, nt), indexing='ij'); m = math.radians(a1 - a0) / 2; c = math.radians(a0 + a1) / 2
    def f(A, T): r = cono_r(R, H, T * H, A) * B; return np.stack([r * np.cos(A), r * np.sin(A), T * H * B], -1)
    P = f(A, T); e = 1e-3; N = np.cross(f(A + e, T) - f(A - e, T), f(A, np.minimum(T + e, 1)) - f(A, T - e)); N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
    # il rumore deve combaciare fra uno spicchio e l'altro: al bordo sfuma, e i costoloni sono gli stessi ogni 60 gradi
    giro_ = a1 - a0 >= 359; w = np.ones(A.shape) if giro_ else sm(0, .10, m - np.abs(A - c)); X = np.stack([P[..., 0], P[..., 1], P[..., 2] * .55], -1); fase = 6 * A + 1.8 * np.sin(4.5 * T); d = det
    sec = np.abs(np.sin(fase * 2 + .5 * np.sin(T * 23))) ** .7; g1, g2 = rum(X, .010 / d, seme), rum(X, .032 / d, seme + 1); pal = np.abs(rum(P, .085 / d, seme + 2)); ven = np.clip(cresta(X, .016 / d, seme + 3), 0, 1) ** 5
    zc = T * H * B; al = 105 * d; q = zc / al + .35 * np.sin(fase) + .25 * g1 * w; t = q - np.floor(q); cr = np.sin(fase); piastra = sm(.18, .42, cr + .30 * g1 * w) * sm(.02, .12, t) * (1 - sm(.90, .97, t)); piastra = piastra * sm(-.25, .05, rum(np.stack([np.cos(A) * 7 + np.floor(q) * 3.1, np.sin(A) * 7, np.floor(q)], -1), .9, 6) * w + .10)
    cola = sm(.30, .62, rum(np.stack([X[..., 0], X[..., 1], P[..., 2] * .10], -1), .021 / d, seme + 5)) * w * (1 - piastra)
    h = F + d * (16 * sec - 8 + w * (9 * g1 + 5 * g2 + 7 * ven) + 3.4 * pal * (1 - piastra) + 7 * cola); hp = d * (15 * (1 - t) ** .8 + 5 + 1.6 * np.sin(A * R * 9 / d)); h = h * (1 - piastra) + (F + d * 6 + hp) * piastra
    h = h + 24 * np.exp(-(zc / 40) ** 2)      # il piede si allarga nella terra
    col = mix(mix(C_TERRA * .62, C_TERRA * 1.35, .5 + .5 * g2 + .4 * (sec - .5)), C_RESINA, .85 * cola + .5 * (1 - sm(0, .35, sec))); col = mix(col, C_CARNE * 1.3, .55 * ven * w); col = mix(col, mix(C_CHIT * .8, V(.105, .075, .035), .5 + .5 * g2), piastra); col = mix(col, C_OSSO * .55, piastra * np.exp(-(t / .10) ** 2) * .8); col = col * (.72 + .5 * pal)[..., None] ** .5
    ro = .74 - .54 * cola - .40 * piastra - .30 * (1 - sm(0, .3, sec)); pelle3(p, P, N, h, col, np.clip(ro, .14, .8), None if buco is None else buco(A * cono_r(R, H, T * H, A) * B, T * H * B, A), 26 * d)
    def su_(a, t_, off=0.0): x = f(np.array([[a]]), np.array([[t_]]))[0, 0]; n = np.cross(f(np.array([[a + e]]), np.array([[t_]]))[0, 0] - f(np.array([[a - e]]), np.array([[t_]]))[0, 0], f(np.array([[a]]), np.array([[min(1, t_ + e)]]))[0, 0] - f(np.array([[a]]), np.array([[t_ - e]]))[0, 0]); n = unit(n); return x + n * (F + off), n
    return su_


def aculei(p, su_, r, n, a0, a1, t0, t1, L0, L1, vieta=None):
    for i in range(n):
        a, t = r.uniform(a0, a1), r.uniform(t0, t1)
        if vieta and vieta(a, t): continue
        x, no = su_(a, t); L = r.uniform(L0, L1); up = unit(no + V(0, 0, .55)); loft(p, OSSO if i % 3 else CHIT, spline([x - no * 16, x + no * L * .35, x + up * L], 9), np.interp(np.linspace(0, 1, 9), [0, .3, 1], [L * .20, L * .15, .8]), (0, 0, 1), 10); ball(p, CARNE, x - no * 3, (L * .30,) * 3, seg=12, ring=8)


def nervi(p, su_, r, n, a0, a1, t0, t1, g=9.0, mat=RESINA, vieta=None):
    """Cordoni di resina e di carne che scendono sulla scorza."""
    for i in range(n):
        a, t = r.uniform(a0, a1), r.uniform(t0 + .6 * (t1 - t0), t1); q = []
        while t > t0 + .01:
            if vieta and vieta(a, t): break
            q.append(su_(a, t, g * .25)[0]); t -= r.uniform(.018, .034); a += r.uniform(-.045, .045); a = min(max(a, a0), a1)
        if len(q) > 4: k = len(q); tube(p, mat if i % 3 else CARNE, q, g * .55, g, seg=8, n=k * 3, ridges=4, depth=.15); ball(p, mat, q[-1], (g * 1.7, g * 1.7, g * 1.9), seg=10, ring=8)


def spicchio(R, H, F, porta_=None, alta=None, seme=1, det=1.0, t1=.5, passo=8.0):
    """Sessanta gradi, dal piede a meta'. porta_ = (mezza larghezza, cima) in blocchi; alta = (quota, raggio) del passaggio in aria."""
    p = Pezzo(); r = caso(seme * 7)
    def buco(S, Z, A):
        b = np.zeros(S.shape, bool)
        if porta_: b |= (np.abs(S) < porta_[0] * B * np.sqrt(np.clip(1 - np.clip((Z - porta_[1] * B * .45) / (porta_[1] * B * .55), 0, 1) ** 2, 0, 1))) & (Z < porta_[1] * B)
        if alta: b |= np.hypot(S, Z - alta[0] * B) < alta[1] * B
        return b
    su_ = scorza(p, R, H, -30, 30, 0, t1, F, passo, buco if porta_ or alta else None, seme, det); viet = lambda a, t: bool(porta_ and abs(a) * R * .9 < porta_[0] + 1.6 and t * H < porta_[1] + 1.8) or bool(alta and math.hypot(a * R * .75, t * H - alta[0]) < alta[1] + 1.2)
    aculei(p, su_, r, int(16 / det), -.44, .44, .04, t1 - .03, 44 * det, 96 * det, viet); nervi(p, su_, r, 7, -.46, .46, .02, t1 - .02, 9 * det, RESINA, viet); return p


def cima(R, H, F, seme=3, det=1.0, t0=.5, passo=8.0):
    """Da meta' in su, tutto attorno: la punta coi tre camini storti che fumano verde."""
    p = Pezzo(); r = caso(seme); su_ = scorza(p, R, H, -180, 180, t0, .985, F, passo, None, seme, det); aculei(p, su_, r, int(34 / det), -PI, PI, t0 + .02, .90, 40 * det, 84 * det); nervi(p, su_, r, 16, -PI, PI, t0, .95, 8 * det)
    ball(p, CARNE, (0, 0, .985 * H * B), (.205 * R * B + F * .9,) * 2 + (.018 * H * B + 60,), seg=48, ring=30, disp=lambda q: 1 + .05 * math.sin(math.atan2(q[1], q[0]) * 9) * (1 - q[2] ** 2) + .03 * math.sin(q[2] * 22))
    for k in range(3):
        a = 2.09 * k; b0, b1 = V(0, 0, .90 * H) * B, V(math.cos(a) * R * .24, math.sin(a) * R * .24, H * (1.10 + .04 * k)) * B; d = unit(b1 - b0); P = spline([b0, (b0 + b1) / 2 + V(-math.sin(a), math.cos(a), 0) * R * 2.2, b1 + d * 30], 40); rg = np.linspace(.10 * R * B + 44, .047 * R * B + 38, 40) * (1 + .07 * np.sin(np.arange(40) * 1.1)) * (1 + .75 * np.exp(-((np.arange(40) - 9) / 7.0) ** 2) * (np.arange(40) > 8) + .75 * (np.arange(40) <= 8)); rg[-5:] *= np.array([1.02, 1.10, 1.20, 1.24, 1.16])
        loft(p, CAMINO, P, rg, (1, 0, 0), 40, disp=lambda u, th: 1 + .075 * np.abs(np.sin(th * 3.5 + u * 5)) + .035 * np.sin(u * 60 + 2 * np.sin(th * 2))); [tube(p, CARNE if i % 2 else RESINA, [P[j] + V(math.cos(i * 1.57 + j * .07), math.sin(i * 1.57 + j * .07), 0) * rg[j] * 1.02 for j in range(8, 34, 3)], 7, 11, seg=8, n=40, ridges=5) for i in range(4)]; T = unit(P[-1] - P[-3]); x = unit(np.cross(T, V(0, 1, .1))); M = np.stack([x, np.cross(T, x), T], 1); tornio(p, CHIT, [(rg[-1] * .62, -14), (rg[-1] * 1.18, -14), (rg[-1] * 1.30, 4), (rg[-1] * 1.10, 18), (rg[-1] * .66, 8)], tuple(P[-1]), 30, M, 3); tornio(p, ACIDO, [(.1, 0), (rg[-1] * .64, 0), (rg[-1] * .60, 8), (.1, 12)], tuple(P[-1]), 24, M, 2); [loft(p, OSSO, [P[-1] + M @ (Rz(60 * i) @ V(rg[-1] * 1.1, 0, 6)), P[-1] + M @ (Rz(60 * i) @ V(rg[-1] * 1.36, 0, 34)), P[-1] + M @ (Rz(60 * i) @ V(rg[-1] * 1.12, 0, 78))], [(9, 11), (7, 8), (1, 1)], tuple(M @ (Rz(60 * i) @ V(0, 1, 0))), 10) for i in range(6)]
    return p


# ------------------------------------------------------------------------------------------------ le cose vive
def Sacca():
    """Una sacca d'acido (raggio 2.1 blocchi; x in fuori, 0 = il filo dei blocchi): la membrana tesa con dentro una larva, le vene a rami, il labbro di chitina."""
    p = Pezzo(); r = caso(3); R = 2.1 * B; ball(p, MEMB, (22, 0, 0), (74, R * 1.04, R * 1.16), seg=96, ring=66, disp=lambda d: 1 + .035 * math.sin(d[1] * 8 + 1) * math.sin(d[2] * 7) + .015 * math.sin(d[1] * 23) * math.sin(d[2] * 21)); b = p.bvh()
    P = p.v[-1]; Y, Z = P[:, 1] / R, P[:, 2] / R; rr = np.hypot(Y, Z); a = np.arctan2(Z + .08, Y - .10); u = np.clip((a + 2.3) / 4.2, 0, 1); a0 = -2.3 + 4.2 * u; larva = np.hypot(Y - (.10 + .40 * np.cos(a0)), Z - (-.08 + .44 * np.sin(a0))) / (.10 + .15 * np.sin(u * PI) ** .6 + .02 * np.sin(u * 40)); ombra = np.exp(-np.clip(larva - .6, 0, 9) ** 2 / .25)      # la larva raggomitolata: un'ombra nella luce
    m = rum(P, .022, 3); col = mix(V(.36, .60, .10), V(.050, .115, .022), np.clip(rr * 1.05 - .12 + .35 * m, 0, 1) ** 1.3); col = col * (1 - .80 * ombra)[..., None]; p.c[-1][:] = col
    lab = lambda k, x, q: V(x + 5 * math.sin(3 * q), R * k * 1.08 * math.cos(q) * (1 + .05 * math.sin(5 * q)), R * k * 1.20 * math.sin(q)); ring_tube(p, BRUNA, np.array([lab(1.12, 42, q) for q in np.linspace(0, 2 * PI, 49)[:-1]]), 24, 14); ring_tube(p, CARNE, np.array([lab(.98, 58, q) for q in np.linspace(0, 2 * PI, 49)[:-1]]), 11, 10)
    for i in range(14): q = 2 * PI * i / 14 + r.uniform(-.1, .1); a = lab(1.18, 48, q); d = unit(V(0, math.cos(q), math.sin(q))); L = r.uniform(26, 58); loft(p, CHIT, [a - d * 10, a + d * L * .5 + V(20, 0, 0), a + d * L * .7 + V(44, 0, 0)], [(15, 17), (10, 11), (1, 1)], (1, 0, 0), 10)
    def su_m(y, z): h = b.ray_cast((400, y, z), (-1, 0, 0), 900); return V(*h[0]) + V(1.5, 0, 0) if h[0] else None
    def vena(y, z, dir_, L, g, liv):
        q = []
        while L > 0:
            x = su_m(y, z)
            if x is None: break
            q.append(x); y += 13 * math.cos(dir_); z += 13 * math.sin(dir_); L -= 13; dir_ += r.uniform(-.42, .42)
            if liv and r.rand() < .30: vena(y, z, dir_ + r.choice([-1, 1]) * r.uniform(.6, 1.1), L * .7, g * .6, liv - 1)
        if len(q) > 2: tube(p, GOLA, q, g, g * .25, seg=7, n=len(q) * 3)
    for i in range(7): q = 2 * PI * i / 7 + r.uniform(-.25, .25); vena(R * .98 * math.cos(q), R * 1.08 * math.sin(q), q + PI + r.uniform(-.5, .5), r.uniform(70, 125), r.uniform(4.0, 6.5), 2)
    return p


def Varco():
    """L'orlo di un buco in aria (x in fuori): due giri di carne e le spine."""
    p = Pezzo(); r = caso(21); ry, rz = 3.2 * B, 4.3 * B; f = lambda q, k, x: V(x + 7 * math.sin(3 * q), (ry + k) * math.cos(q), (rz + k) * math.sin(q)); Q = np.linspace(0, 2 * PI, 73)[:-1]
    ring_tube(p, CARNE, np.array([f(q, 6 + 5 * math.sin(9 * q), 20) for q in Q]), 38, 18); ring_tube(p, BRUNA, np.array([f(q, 52, 6) for q in Q]), 27, 14); ring_tube(p, RESINA, np.array([f(q, 26, 46) for q in Q]), 13, 10)
    for i in range(16): q = 2 * PI * i / 16; a = f(q, 60, 18); d = unit(f(q, 100, 0) - f(q, 0, 0)); L = r.uniform(40, 90) * (1 if math.sin(q) > -.4 else .3); loft(p, OSSO if i % 2 else CHIT, spline([a - d * 14, a + d * L * .5 + V(16, 0, 0), a + d * L + V(50, 0, 0)], 9), np.linspace(18, 1, 9), (1, 0, 0), 11)
    return p


def bocca(w, top, denti=9, seme=1, L0=62):
    """Una porta che e' una bocca (x in fuori, 0 = il filo del muro, z 0 = terra): labbra di carne a pieghe, l'orlo di chitina, i denti in alto."""
    p = Pezzo(); r = caso(seme); w *= B; top *= B; na, nq = 150, 34; A, Q = np.meshgrid(np.linspace(-.18, PI + .18, na), np.linspace(0, 2 * PI, nq), indexing='ij'); prof = 74
    def giro_(k, x0, rx, ry, C0, C1, pie):
        cy, cz = (w + ry * k) * np.cos(A), top * .42 + (top * .58 + ry * k) * np.sin(A); cz = np.where(np.sin(A) < .02, np.maximum(-20, top * .42 + (np.sin(A) - .02) * 900), cz); d = np.stack([0 * A, np.cos(A), np.sin(A) * .9 + .001], -1); d /= np.linalg.norm(d, axis=-1, keepdims=True); f = np.abs(np.sin(A * pie + 1.4 * rum(np.stack([0 * A, cy, cz], -1), .012, seme))); P = np.stack([0 * A + x0, cy, cz], -1); N = d * np.cos(Q)[..., None] + V(1, 0, 0) * np.sin(Q)[..., None]
        P2 = P + d * np.cos(Q)[..., None] * ry + V(1, 0, 0) * np.sin(Q)[..., None] * rx; H = 11 * f ** .7 - 5 + 4 * rum(P2, .04, seme + 1); v = np.clip(cresta(P2, .03, 2), 0, 1); col = mix(C0, C1, v ** 2 * .8 + .3 * f) * (1 - .55 * np.exp(-(f / .22) ** 2))[..., None]; pelle3(p, P2, N, H, col, np.clip(.42 - .2 * v, .15, .5), None, 6)
    giro_(.95, -30, prof, 46, C_CARNE * .9, V(.170, .078, .056), 19); giro_(2.55, 6, 44, 40, C_CHIT, V(.12, .085, .04), 9)
    for i in range(denti):      # i denti: solo in alto, sopra le teste
        a = math.radians(38) + (PI - math.radians(76)) * i / (denti - 1); o = V(16 + 8 * (i % 2), (w + 26) * math.cos(a), top * .42 + (top * .58 + 26) * math.sin(a)); d = unit(V(.10, -math.cos(a) * .8, -1)); L = L0 * (1.0 if i % 2 else .68); loft(p, OSSO, spline([o - d * 30, o + d * L * .5 + V(8, 0, 0), o + d * L], 12), np.stack([np.linspace(16, 1, 12), np.linspace(15, 1, 12)], 1), (1, 0, 0), 12); ball(p, CARNE, o - d * 8, (22, 21, 19), seg=14, ring=9)
    for e in SY:
        for i in range(5): a = math.radians(6 + 15 * i); c = V(30, e * (w + 122) * math.cos(a), top * .42 + (top * .58 + 122) * math.sin(a)); d = V(.7, e * math.cos(a), math.sin(a)); loft(p, OSSO if i % 2 else CHIT, [c - unit(d) * 20, c + unit(d) * 34, c + unit(d + V(0, 0, .5)) * 86], [(20, 18), (13, 12), (1, 1)], (0, 0, 1), 12)
        for i, (y, z, rr) in enumerate(((40, 158, 21), (92, 128, 16), (134, 82, 12))): c = V(46, e * y, top + z); ball(p, BRUNA, c - V(6, 0, 0), (18, rr * 1.35, rr * 1.3), seg=20, ring=14); ball(p, ACIDO, c + V(4, 0, 0), (15, rr, rr * .9), seg=22, ring=16); ball(p, NERO, c + V(16, 0, 0), (5, rr * .22, rr * .62), seg=12, ring=8)
        for i in range(4): a = V(30, e * (w + 40 + 26 * i), top * .30 + 40 * i); tube(p, CARNE, [a + V(0, 0, 60), a + V(26, e * 10, 0), V(24, e * (w + 90 + 18 * i), 6)], 9, 12, seg=8, n=18, ridges=6)
    return p


def Radice():
    """Una radice del cono (verso +x): la stessa curva dei blocchi, da 13 a 21."""
    p = Pezzo(); t = np.linspace(0, 1, 40)[:, None]; P = ((1 - t) ** 2 * V(13, 0, 9) + 2 * t * (1 - t) * V(20, 0, 7) + t * t * V(21, 0, -1)) * B; loft(p, BRUNA, list(P), [(1.7 - .5 * x) * B + 34 + 6 * math.sin(x * 22) for x in t[:, 0]], (0, 1, 0), 34, disp=lambda u, th: 1 + .07 * np.sin(th * 5 + u * 8) + .04 * np.sin(u * 44)); r = caso(2)
    for i in range(6): a = r.uniform(-.8, .8); q = [P[k] + V(math.sin(a) * 40, math.sin(a + k * .05) * 104, math.cos(a) * 104 + (0 if k < 24 else -20)) for k in range(3, 36, 4)]; tube(p, RESINA if i % 2 else CARNE, q, 9, 12, seg=8, n=34, ridges=5)
    for k in (6, 12, 18, 24): q = P[k] + V(40, 0, 96); loft(p, OSSO, [q - V(10, 0, 20), q + V(18, 0, 24), q + V(20, 0, 66)], [(17, 16), (11, 10), (1, 1)], (0, 1, 0), 12)
    return p


def tunnel(L, R, base, costole, sacche, seme=1):
    """Una galleria di carne lungo y, lunga 2L e raggio R (blocchi), centro a quota 0; base = dove si taglia sotto."""
    p = Pezzo(); r = R * B + 38; na, nl = 170, max(20, int(2 * L * B / 7)); Y, A = np.meshgrid(np.linspace(-L * B, L * B, nl), np.linspace(math.radians(base), PI - math.radians(base), na), indexing='ij'); P0 = np.stack([r * np.cos(A), Y, r * 1.04 * np.sin(A)], -1); N = np.stack([np.cos(A), 0 * A, np.sin(A)], -1); per = 2 * L * B / costole; q = (Y / per + .5) % 1 - .5; cs = np.exp(-(np.abs(q) / .20) ** 3)
    v = np.clip(cresta(P0, .018, seme), 0, 1); H = 26 * cs + 8 * v ** 3 + 5 * rum(P0, .05, seme + 1) + 7 * np.abs(np.sin(A * 9 + .8 * rum(P0, .01, 4))) * (1 - cs) + 18 * sm(.90, 1.0, np.abs(Y) / (L * B)); col = mix(mix(C_CARNE * .8, C_CARNE * 1.6, v ** 2), mix(C_CHIT, V(.105, .075, .035), .5 + .5 * rum(P0, .03, 7)), sm(.3, .7, cs)); pelle3(p, P0, N, H, col, .40 - .22 * v, None, 20)
    for i in range(costole + 1):
        for e in SY: y = (i - costole / 2) * per; loft(p, OSSO, [V(e * r * math.cos(a), y, r * 1.04 * math.sin(a)) + V(e * math.cos(a), 0, math.sin(a)) * o for a, o in ((.55, 22), (.62, 58), (.80, 96))], [(18, 22), (12, 15), (1, 1)], (0, 1, 0), 12)
    if sacche:
        q_ = Sacca()
        for i in range(costole):
            for e in SY: metti(p, q_, Rz(0 if e > 0 else 180) @ Ry(-12), V(e * (r - 40), (i - costole / 2 + .5) * per, 36), .50)
    return p


def Fungo():
    """Una mensola di resina (x in fuori dal muro, z 0 = dove si cammina): lamelle sotto, l'orlo di carne arrotolato, pustole."""
    p = Pezzo(); r = caso(6); W = 5.35 * B + 14; hy = 122.0; nx, ny = 60, 44; X, Y = np.meshgrid(np.linspace(-70, W, nx), np.linspace(-1, 1, ny), indexing='ij'); f = np.interp(X, [-70, 0, W * .8, W], [.90, .95, 1.06, .80]); y = Y * hy * f; orl = W - 26 * np.abs(Y) ** 2.5; k = np.clip(X / W, 0, 1); X2 = np.where(X > 0, k * orl, X); Pt = np.stack([X2, y, 5 + 4 * np.sin(k * 9) * k + 0 * X], -1); N = np.broadcast_to(V(0, 0, 1), Pt.shape); an = np.sin(k * 26 + .6 * rum(Pt, .02, 1)); H = 1.6 * an + 2.5 * rum(Pt, .05, 2) + 10 * sm(.93, 1, k); H = H - 6 * sm(.90, 1, np.abs(Y))
    pelle3(p, Pt, N, H, mix(mix(C_RESINA * 1.2, V(.17, .10, .04), .5 + .5 * an), C_CARNE * 1.5, sm(.86, .95, k)), .30 + .1 * an, None, 6); Pb = np.stack([X2, y, -112 + 70 * k ** 1.6 + 0 * X], -1); lam = np.abs(np.sin(Y * 15 + .3 * np.sin(k * 5))) ** .5; pelle3(p, Pb, -N, 18 * lam - 4, mix(C_CARNE * .6, V(.20, .12, .07), lam), .5 + 0 * lam, None, 4)
    for e in SY: nz = 12; Z = np.linspace(0, 1, nz)[None, :]; Ps = np.stack([np.repeat(X2[:, :1], nz, 1), np.repeat(e * hy * f[:, :1], nz, 1), (Pb[:, :1, 2] - 6) * (1 - Z) + 4 * Z], -1); pelle3(p, Ps, np.broadcast_to(V(0, e, 0), Ps.shape), 5 * rum(Ps, .04, 5), np.broadcast_to(C_TERRA, Ps.shape) * (.8 + .4 * rum(Ps, .05, 3))[..., None], .5 + 0 * Ps[..., 0], None, 3)
    q = [V(W * (1 - .055 * abs(s) ** 2.5) - 8, s * hy * .92, -24 + 6 * math.sin(s * 7)) for s in np.linspace(-1, 1, 26)]; loft(p, CARNE, q, [(26, 34 + 5 * math.sin(i * 1.7)) for i in range(26)], (1, 0, 0), 20); loft(p, BRUNA, [x + V(16, 0, 16) for x in q], [(12, 10)] * 26, (1, 0, 0), 10)
    [ball(p, ACIDO if i % 3 == 0 else PALLIDA, (W + 12, r.uniform(-100, 100), r.uniform(-44, -10)), (r.uniform(8, 17),) * 3, seg=12, ring=8) for i in range(6)]; [loft(p, RESINA, spline([V(W * r.uniform(.5, .95), yy, -40), V(W * .8, yy, -120), V(W * .8, yy, -120 - r.uniform(40, 120))], 10), np.linspace(9, 1.5, 10), (1, 0, 0), 8) for yy in r.uniform(-100, 100, 4)]; return p


# ------------------------------------------------------------------------------------------------ il palazzo
def Fauci():
    """La bocca del termitaio (x 0 = il centro del cono, z 0 = un blocco sopra terra): labbra enormi, tre file di denti, la lingua di carne per terra, le mandibole."""
    p = Pezzo(); r = caso(11); na, nq = 260, 90; A, Q = np.meshgrid(np.linspace(-.05, PI + .05, na), np.linspace(0, 1, nq), indexing='ij')      # Q: dal dentro (0) in avanti e poi in fuori (1)
    xk = np.interp(Q, [0, .30, .52, .70, 1], [23.0, 31.5, 34.6, 32.6, 22.0]) * B; ky, kz = (np.interp(Q, [0, .30, .46, .60, .80, 1], [8.1, 8.0, 8.7, 10.6, 13.0, 13.6]) * B, np.interp(Q, [0, .30, .46, .60, .80, 1], [15.1, 15.0, 15.9, 18.2, 21.0, 21.6]) * B); P = np.stack([xk + 60 * np.sin(A) ** 2 * sm(.2, .6, Q), ky * np.cos(A), kz * np.sin(A)], -1); ga, gq = np.gradient(P, axis=0), np.gradient(P, axis=1); N = np.cross(ga, gq); N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9); N = N * np.sign(np.sum(N[na // 2, int(nq * .52)] * V(1, 0, 0)))
    pg = np.abs(np.sin(A * 23 + 1.8 * rum(P, .004, 6) + .8 * np.sin(Q * 5))); v = np.clip(cresta(P, .010, 2), 0, 1); H = 30 * pg ** .7 * np.exp(-((Q - .5) / .28) ** 2) + 12 * v ** 3 + 9 * rum(P, .02, 1) + 14 * np.abs(np.sin(Q * 34 + rum(P, .01, 3))) * sm(.66, .75, Q); est = sm(.62, .74, Q); col = mix(mix(C_CARNE * .9, V(.190, .080, .058), v ** 2 + .35 * pg), mix(C_CHIT, V(.115, .082, .038), .5 + .5 * rum(P, .015, 5)), est) * (1 - .5 * np.exp(-(pg / .2) ** 2) * (1 - est))[..., None]; pelle3(p, P, N, H, col, np.clip(.38 - .2 * v + .1 * est, .14, .6), None, 60)
    for fl, (m, x, L0, k0) in enumerate(((13, 32.6, 5.0, 1.02), (12, 29.2, 3.9, 1.0), (11, 26.0, 3.0, 1.0))):      # i denti: sopra lunghi; di lato corti; in mezzo si passa
        for i in range(m):
            a = math.radians(9) + (PI - math.radians(18)) * (i + (.5 if fl == 1 else 0)) / (m - 1 + (1 if fl == 1 else 0)); o = V(x, 8.4 * k0 * math.cos(a), 15.4 * k0 * math.sin(a)) * B; d = unit(V(.16, -math.cos(a) * 1.0, -.25 - 1.1 * math.sin(a))); L = L0 * B * (1.0 if (i + fl) % 2 else .70); lim = (o[2] - 5.4 * B) / max(.2, -d[2]) if abs(o[1]) < 330 else 2.0 * B; L = min(L, max(40, lim)); g = 46 - 7 * fl
            loft(p, OSSO, spline([o - d * 70, o + d * L * .4 + V(20, 0, 0), o + d * L * .8 + V(10, 0, 0), o + d * L], 20), np.stack([np.interp(np.linspace(0, 1, 20), [0, .3, 1], [g, g * .9, 1.5])] * 2, 1), (1, 0, 0), 18, disp=lambda u, th: 1 + .05 * np.sin(u * 40) * np.abs(np.cos(th * 4))); ball(p, CARNE, o - d * 22, (g * 1.5, g * 1.45, g * 1.3), seg=22, ring=14, disp=lambda q: 1 + .08 * math.sin(q[1] * 9) * math.sin(q[2] * 8))
    for e in SY:
        P1 = spline([V(25, e * 15.4, -1) * B, V(33, e * 17.0, 5) * B, V(39, e * 15.6, 12) * B, V(41, e * 10.6, 17.5) * B, V(39.5, e * 5.2, 19.2) * B], 60); t = np.linspace(0, 1, 60); g = np.interp(t, [0, .15, .55, 1], [120, 135, 98, 4]); loft(p, CHIT, P1, np.stack([g * .8 * (1 + .04 * np.sin(t * 80)), g], 1), (1, 0, 0), 30, 2.4); tube(p, BRUNA, [P1[k] + V(g[k] * .7, 0, 0) for k in range(4, 52, 4)], 20, 7, seg=12, n=80, ridges=26)
        for i in range(18, 56, 5): b = P1[i]; loft(p, OSSO, [b + V(0, -e * g[i] * .6, -6), b + V(8, -e * (g[i] + 26), -14), b + V(14, -e * (g[i] + 74), -10)], [(24, 26), (17, 18), (1.5, 1.5)], (1, 0, 0), 12)
        for i in range(7): a = V(27 + .4 * i, e * (13.4 + .3 * i), 2 + 1.5 * i) * B; tube(p, CARNE, [a + V(-60, -e * 60, 80), a + V(60, e * 10, 20), P1[6 + 4 * i] + V(-30, -e * 60, 0)], 26, 17, seg=12, n=30, ridges=8)
        for i in range(8): a = math.radians(10 + 11 * i); c = V(26.5, e * 13.9 * math.cos(a), 21.6 * math.sin(a)) * B; d = unit(V(.55, e * math.cos(a), math.sin(a))); loft(p, OSSO if i % 2 else CHIT, spline([c - d * 60, c + d * 130, c + unit(d + V(-.2, 0, .5)) * 300], 14), np.interp(np.linspace(0, 1, 14), [0, .4, 1], [62, 42, 2]), (0, 0, 1), 16)
    X, Y = np.meshgrid(np.linspace(20.5, 37, 90), np.linspace(-1, 1, 70), indexing='ij'); k = (X - 20.5) / 16.5; l = np.interp(k, [0, .5, .8, 1], [7.4, 6.8, 5.6, 2.8]); P = np.stack([X * B, Y * l * B, 5 + 0 * X], -1); ln = 10 * np.exp(-(Y / .06) ** 2); H = 4 + 5 * np.abs(rum(P, .03, 1)) - ln * .6 - 8 * sm(.88, 1, np.maximum(np.abs(Y), k)); pelle3(p, P, np.broadcast_to(V(0, 0, 1), P.shape), H, mix(C_CARNE * 1.1, V(.20, .085, .062), .5 + .5 * rum(P, .02, 3)), .24 + 0 * X, None, 14); return p


def Orbita():
    """L'orbita di un occhio grande (x in fuori): la carne, le palpebre di chitina, le ciglia. L'occhio e' un altro pezzo: si muove."""
    p = Pezzo(); r = caso(5); R = 2.6 * B; loft(p, CARNE, [V(-560, 0, -30), V(-300, 0, -20), V(-90, 0, 0), V(-14, 0, 0)], [(R * .9, R * .9), (R * 1.18, R * 1.12), (R * 1.30, R * 1.24), (R * 1.10, R * 1.06)], (0, 1, 0), 48, disp=lambda u, th: 1 + .04 * np.sin(th * 9 + u * 6) + .03 * np.sin(u * 30))
    for k, (rr, x, g, m) in enumerate(((1.14, 6, 25, BRUNA), (1.02, 26, 14, CARNE))): ring_tube(p, m, np.array([V(x, R * rr * math.cos(q) * (1 + .03 * math.sin(5 * q)), R * rr * math.sin(q)) for q in np.linspace(0, 2 * PI, 61)[:-1]]), g, 14)
    for e, a0 in ((1, .30), (-1, .55)): q = [V(R * .42 * math.sin(b) + 56, R * 1.10 * math.cos(b), e * R * (.36 + .62 * math.sin(b) * (1 - a0))) for b in np.linspace(.08, PI - .08, 26)]; loft(p, CHIT, q, [(16, 34 * math.sin(b) + 7) for b in np.linspace(.08, PI - .08, 26)], (1, 0, 0), 16); [loft(p, OSSO, [q[i], q[i] + V(34, 0, e * 26), q[i] + V(40, 0, e * 74)], [(11, 11), (8, 8), (1, 1)], (0, 1, 0), 10) for i in range(3, 24, 4)]
    return p


def Bulbo():
    """L'occhio (raggio 2.45 blocchi, guarda verso +x): verde, a faccette attorno alla fessura."""
    p = Pezzo(); R = 2.45 * B; ball(p, Mat((0.075, 0.13, 0.022), .08, 0, glow=.10, var=.3), (0, 0, 0), (R, R, R), seg=80, ring=54, disp=lambda d: 1 + .010 * math.sin(d[1] * 26) * math.sin(d[2] * 26)); b = p.bvh()
    for i in range(44): a = 2 * PI * i / 44; f = lambda k: V(math.sqrt(max(0, 1 - k * k)), k * math.cos(a), k * math.sin(a)) * (R + 1); loft(p, ACIDO if i % 2 else MEMB, [f(.62), f(.42), f(.20)], [(4, 6), (5, 5), (4, 2.4)], (1, 0, 0), 7)
    ring_tube(p, BRUNA, np.array([V(math.sqrt(1 - .66 ** 2), .66 * math.cos(q), .66 * math.sin(q)) * (R + 1) for q in np.linspace(0, 2 * PI, 49)[:-1]]), 7, 10); ball(p, NERO, (R - 12, 0, 0), (17, 17, 62), seg=26, ring=18); return p


GR, GH, PR, PH, MR, MH = 17.0, 50.0, 10.0, 38.0, 26.0, 98.0
CATALOGO = {"G_Porta": lambda: spicchio(GR, GH, 46, (4.1, 9.4), seme=1), "G_Pelle": lambda: spicchio(GR, GH, 46, seme=2), "G_Pelle2": lambda: spicchio(GR, GH, 46, seme=3), "G_Cima": lambda: cima(GR, GH, 46, 4),
    "P_Porta": lambda: spicchio(PR, PH, 42, (3.5, 8.6), seme=5, passo=7), "P_Pelle": lambda: spicchio(PR, PH, 42, seme=6, passo=7), "P_Alta": lambda: spicchio(PR, PH, 42, None, (16.2, 5.0), seme=7, passo=7), "P_Cima": lambda: cima(PR, PH, 42, 8, passo=7),
    "G_Alta": lambda: spicchio(GR, GH, 46, None, (15.9, 4.0), seme=15), "Sacca": Sacca, "Varco": Varco, "Bocca": lambda: bocca(2.8, 7.0), "Radice": Radice, "Galleria": lambda: tunnel(7.2, 5.0, -90, 4, True), "Manicotto": lambda: tunnel(3.6, 4.6, 0, 2, False, 3), "Fungo": Fungo,
    "M_Porta": lambda: spicchio(MR, MH, 50, (9.6, 17.6), seme=9, det=1.7, t1=.33, passo=11), "M_Pelle": lambda: spicchio(MR, MH, 50, seme=10, det=1.7, t1=.33, passo=11), "M_Pelle2": lambda: spicchio(MR, MH, 50, seme=12, det=1.7, t1=.33, passo=11), "M_Mezzo": lambda: mezzo(), "M_Cima": lambda: cima(MR, MH, 50, 14, 1.7, .66, 11), "Fauci": Fauci, "Orbita": Orbita, "Bulbo": Bulbo}


def mezzo():
    """Un terzo del tratto di mezzo del termitaio grande (120 gradi)."""
    p = Pezzo(); r = caso(77); su_ = scorza(p, MR, MH, -60, 60, .33, .66, 50, 11, None, 13, 1.7); aculei(p, su_, r, 16, -1, 1, .35, .64, 80, 160); nervi(p, su_, r, 9, -1, 1, .34, .65, 15); return p


def cono(c, x, y, R, H, porte=(0,), g=0.0, alte=(), spirale=False, bocche=None):
    """Un cono intero. g = dove guarda la porta (gradi); porte e alte = gli spicchi (0..5) aperti."""
    c.n = getattr(c, "n", 0) + 1; c.g = c.n; n, R0, H0 = ("G", GR, GH) if R > 12 else ("P", PR, PH); s = (R / R0, R / R0, H / H0)
    for i in range(6): c("%s_%s" % (n, "Porta" if i in porte else ("Alta" if i in alte else ("Pelle2" if i % 2 and n == "G" else "Pelle"))), (x, y, 0), Rz(g + 60 * i), s)
    c("%s_Cima" % n, (x, y, 0), Rz(g), s); sacche(c, x, y, R, H, g, porte, alte, spirale=spirale)
    for i in porte if bocche is None else bocche: a = g + 60 * i; q = Rz(a) @ V(float(cono_r(R, H, 3.0, 0.0)), 0, 0); c("Bocca", (x + q[0], y + q[1], 0), Rz(a))
    c.g = 0


def sacche(c, x, y, R, H, g, porte=(), alte=(), n=9, spirale=False):
    """Dove stanno le sacche: lo stesso conto di SacAt in EyeTerraGenTown.cpp."""
    for k in range(n):
        if spirale:
            if k > 7: break
            ha = 1.7 + k * 1.35; hz = 3 * (ha - .8) + 9.8
        else:
            hz = 11 + k * (H - 17) / 9; ha = .6 + k * 2.4
            if hz > H - 5: break
            ang = lambda i: abs((ha - math.radians(60 * i) + PI) % (2 * PI) - PI)
            if any(ang(i) < 1.05 for i in alte) and hz < 26 or any(ang(i) * R < 5.0 for i in porte) and hz < 14: continue
        T = hz / H; rr = (2.1 + (1.2 - 2.1) * T) * min(1.5, max(.75, R / 14)); a = g + math.degrees(ha); rad = float(cono_r(R, H, hz, ha)); inc = math.degrees(math.atan((float(cono_r(R, H, hz - 2, ha)) - float(cono_r(R, H, hz + 2, ha))) / 4)); q = Rz(a) @ V(rad, 0, 0); c("Sacca", (x + q[0], y + q[1], hz), Rz(a) @ Ry(-inc), (1.0 + .25 * (rr / 2.1 - 1), rr / 2.1, rr / 2.1), modo=4, vel=.5 + .13 * (k % 4))


CASE = {}
c = CASE["2_0"] = Casa(); cono(c, 0, 0, 17, 50)
for a in (1.3, 2.35, 3.65, 4.5, 5.3): c("Radice", R=Rz(math.degrees(a)))
c = CASE["2_1"] = Casa(); D_ = 23.5; A_ = V(-8.3, -8.3, 0); cono(c, A_[0], A_[1], 12.2, 44, (0, 1, 5), 45, bocche=(0,))      # in diagonale: cosi' ci sta nel lotto; le porte guardano l'incrocio
for e, h, pt in ((1, 30, (0, 4)), (-1, 36, (0, 2))): q = A_ + Rz(45 + 60 * e) @ V(D_, 0, 0); cono(c, q[0], q[1], 8.4, h, pt, 45, bocche=(0,)); q = A_ + Rz(45 + 60 * e) @ V(13.5, 0, 0); c("Manicotto", (q[0], q[1], 1), Rz(45 + 60 * e - 90))      # verso i cunicoli niente bocche: c'e' il manicotto
c = CASE["2_2"] = Casa(); cono(c, -2, 0, 13.5, 54, alte=(5,), spirale=True); q = Rz(300) @ V(float(cono_r(13.5, 54, 17.2, math.radians(300))), 0, 0); c("Varco", (-2 + q[0], q[1], 17.2), Rz(300) @ Ry(-9))
for k in range(32): a = .8 + (k + .5) * 3.4 * PI / 32; ri = float(cono_r(13.5, 54, k + .3, a)); q = Rz(math.degrees(a)) @ V(ri, 0, 0); c("Fungo", (-2 + q[0], q[1], k + 1), Rz(math.degrees(a)), (1, (ri + 3.6) * .334 * B / 2 / 122 * .985, 1))
c = CASE["2_3"] = Casa(); cono(c, -6.1, -10.6, 10.3, 40, (0,), alte=(1,)); cono(c, 6.1, 10.6, 10.3, 40, (0,), alte=(4,)); c("Galleria", (0, 0, 16.2), Rz(60 - 90))
c = CASE["2_P"] = Casa(); c.g = 99
for i in range(6): c("M_Porta" if i in (0, 3) else ("M_Pelle2" if i % 2 else "M_Pelle"), R=Rz(60 * i))
for i in range(3): c("M_Mezzo", R=Rz(60 + 120 * i))
c("M_Cima"); sacche(c, 0, 0, MR, MH, 0, (0,), n=9); c("Fauci", (0, 0, 1)); c("Fauci", (0, 0, 1), Rz(180))
for i in range(6): Y = (i - 2.5) * 4.2; e = V(24.4 - abs(Y) * .25, Y, 26.2 - abs(Y) * .35); c("Orbita", tuple(e), Rz(Y * 2.2) @ Ry(8)); c("Bulbo", tuple(e + V(.5, 0, 0)), modo=2)
c.g = 0
for k in range(6): a = .84 + (k % 3) * (PI - 1.68) / 2 + (PI if k > 2 else 0); cono(c, math.cos(a) * 41.4, math.sin(a) * 41.4, 8.8 + (k % 3) * .2, 30.0 + 6 * ((k * 5) % 4), (0,), math.degrees(a))
VISTE = {"2_0": ((0, 0, 1300), 5400, 32, 12), "2_1": ((0, 0, 1050), 5400, 32, 14), "2_2": ((0, 0, 1450), 5400, 32, 10), "2_3": ((0, 0, 1050), 5000, 32, 12), "2_P": ((0, 0, 2300), 11500, 22, 7)}
if __name__ == "__main__": avvia(CATALOGO, "TC_V", CASE, VISTE)

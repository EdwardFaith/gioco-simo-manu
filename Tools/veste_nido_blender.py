# EYE IN THE SKY - (Claude delle costruzioni) LA VESTE DEL NIDO DEI FNORD: la pelle a piastre della bestia, dentro la carne con le costole.
# La forma e' quella di EyeHalls::FNestDim (Terra/EyeFactionNest.cpp), caserma di quartiere; 1 blocco = 50 cm. +X = la bocca.
#   blender -b --factory-startup --python Tools/veste_nido_blender.py -- <foto|fbx> <cartella> [pezzi]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
B = 50.0; XB, XF, WM, HI = -18.0, 17.0, 13.68, 23.0; ESP = 2.9; ANELLI = 7
CARNE = Mat((0.100, 0.026, 0.023), 0.42, 0.0, edge=(0.18, 0.065, 0.050), var=0.55)
OCCH = Mat((0.24, 0.46, 0.05), 0.12, 0.0, glow=0.36, var=0.1)
BRUNA = Mat((0.050, 0.036, 0.022), 0.30, 0.18, edge=(0.17, 0.12, 0.07), var=0.45)
MEMB = Mat((0.20, 0.50, 0.07), 0.25, 0.0, glow=0.40, var=0.2)
C_CHIT, C_CARNE, C_PELLE, C_OSSO = V(.040, .046, .024), V(.088, .024, .021), V(.066, .034, .027), V(.30, .25, .17)


def rum(P, f, seme=0):
    """Rumore liscio 3D, -1..1, su un mucchio di punti."""
    q = np.asarray(P, float) * f + seme * 17.31; i = np.floor(q).astype(np.int64); u = q - i; u = u * u * (3 - 2 * u); out = 0
    def h(a): n = (a[..., 0] * 73856093) ^ (a[..., 1] * 19349663) ^ (a[..., 2] * 83492791); n = (n ^ (n >> 13)) * 1274126177; return ((n ^ (n >> 16)) & 0xffff) / 32767.5 - 1
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1): out = out + h(i + np.array([dx, dy, dz])) * (u[..., 0] if dx else 1 - u[..., 0]) * (u[..., 1] if dy else 1 - u[..., 1]) * (u[..., 2] if dz else 1 - u[..., 2])
    return out


def cresta(P, f, seme=0): return 1 - np.abs(rum(P, f, seme)) * 2      # vene e pieghe
def largo(X): s = np.clip((X - XB) / (XF - XB), 0, 1); return np.where(s < .35, np.sqrt(np.maximum(0, 1 - ((.35 - s) / .35) ** 2)), 1 - .42 * np.maximum(0, (s - .35) / .65) ** 1.6)
def mix(a, b, t): t = np.clip(t, 0, 1)[..., None]; return a * (1 - t) + b * t


def anima_di(X, FI, giu=0.0):
    """Il punto sulla bestia (cm) e la sua normale. X in blocchi, FI 0..pi; giu: quanto piu' piccola (blocchi)."""
    def f(X, FI): F = largo(X); c, s = np.cos(FI), np.sin(FI); return np.stack([X, (WM * F - giu * np.minimum(1, F * 2)) * np.sign(c) * np.abs(c) ** (2 / ESP), (HI * F - giu * np.minimum(1, F * 2)) * np.maximum(s, 1e-9) ** (2 / ESP)], -1) * B
    P = f(X, FI); e = 1e-3; a = f(np.clip(X + e, XB + 1e-4, XF + 1), FI) - f(np.clip(X - e, XB + 1e-5, XF + 1), FI); b = f(X, np.clip(FI + e, 1e-3, PI - 1e-3)) - f(X, np.clip(FI - e, 1e-3, PI - 1e-3)); N = np.cross(a, b); N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9); c = P - V(0, 0, 1) * 200; s = np.sign(np.sum(N * (P * V(0, 1, 1) - V(0, 0, 150)), -1, keepdims=True)); return P, N * np.where(s == 0, 1, s)


def dipingi(p, col, rough=None, metal=None):
    """Colori punto per punto sull'ultima pelle messa (i punti dell'orlo restano)."""
    n = col.reshape(-1, 3).shape[0]; c = p.c[-1]; m = min(len(c), n); return c, m


def pelle2(p, P, N, H, col, buco=None, spess=14.0, rough=.35, metal=.1):
    """Una pelle con i colori suoi: H cm fuori, col [i, j, 3]."""
    a, b = P.shape[:2]; m = Mat((1, 1, 1), rough, metal, edge=None, var=.35); q = Pezzo(); pelle(q, m, P + N * H[..., None], N, None, buco, spess)
    # quali punti sono rimasti: si ritrovano dalla posizione
    Q = (P + N * H[..., None]).reshape(-1, 3); K = {tuple(np.round(v, 3)): i for i, v in enumerate(Q)}; Qi = (P + N * (H[..., None] - spess)).reshape(-1, 3); cc = col.reshape(-1, 3); out = q.c[0]
    for i, v in enumerate(q.v[0]): j = K.get(tuple(np.round(v, 3))); out[i] = cc[j] if j is not None else V(.03, .012, .010)
    return p.join(q)


def fuori(k, dorso):
    """La pelle di fuori: l'anello k (0 = coda), il fianco (fi 4..52 gradi, si specchia) o il dorso (52..128)."""
    p = Pezzo(); x0, x1 = XB + (XF - XB) * k / ANELLI, XB + (XF - XB) * (k + 1) / ANELLI; f0, f1 = (math.radians(50), math.radians(130)) if dorso else (0.0, math.radians(50))
    nx = 62; nf = 150 if dorso else 170; u = np.linspace(0, 1, nx); X = x0 + (x1 - x0) * (u ** 2 if k == 0 else u); X[0] += 1e-3 if k == 0 else 0; g = np.linspace(0, 1, nf); FI = f0 + (f1 - f0) * (g if dorso else g ** 1.6)
    XX, FF = np.meshgrid(X, FI, indexing='ij'); UU = np.repeat(u[:, None], nf, 1); P, N = anima_di(XX, FF, -.5)
    # le piastre: una fila per anello, embricate verso la coda; fra una e l'altra la carne
    gradi = np.degrees(FF); tagli = [21, 52, 74, 90, 106, 128, 159]; dist = np.min([np.abs(gradi - t) for t in tagli], 0) * np.radians(1) * WM * B * largo(XX); onda = .05 * np.sin(gradi * .21 + k) + .03 * rum(P, .012, k)
    q = UU + onda; piastra = sm(.02, .10, q) * (1 - sm(.80, .86, q)); lati = sm(3, 11, dist + 4 * rum(P, .03, 4)); basso = sm(5, 13, gradi); t = piastra * lati * basso
    if k == 0: t = sm(.25, .35, q) * (1 - sm(.88, .94, q)) * lati * basso
    bomba = np.sin(np.clip((.86 - q) / .84, 0, 1) * PI) ** .55; labbro = np.exp(-((q - .13) / .035) ** 2)
    Hp = 26 + 17 * bomba + 9 * labbro + 2.2 * cresta(P, .055, 2) * (1 - labbro) + 1.6 * np.sin(gradi * 1.9 + 2 * rum(P, .02, 5)) * sm(.3, .6, q) - 5 * np.exp(-((rum(P, .045, 8) - .62) / .10) ** 2); Hc = 12 + 7 * cresta(P, .028, 1) ** 3 + 3.5 * rum(P, .07, 3) + 5 * np.exp(-((((gradi * 1.0) % 9) - 4.5) / 1.5) ** 2) * (1 - basso * .4)
    H = Hc * (1 - t) + Hp * t; vena = np.clip(cresta(P, .028, 1), 0, 1) ** 4
    cc = mix(mix(C_CARNE * .8, C_CARNE * 1.5, vena), C_PELLE, .35 * (1 + rum(P, .03, 9))); cp = mix(mix(C_CHIT * .8, V(.105, .075, .035), .5 + .5 * rum(P, .018, 6)), C_OSSO * .55, labbro * .8 + .25 * sm(.7, .9, cresta(P, .055, 2))); col = mix(cc, cp, t); col = col * (1 - .55 * np.exp(-((t - .5) / .25) ** 2))[..., None]
    pelle2(p, P, N, H, col, None, 26); sp = lambda x, fi, h=0: (lambda a, b: (a[0, 0] + b[0, 0] * h, b[0, 0]))(*anima_di(np.array([[x]]), np.array([[fi]])))
    r = np.random.RandomState(k * 2 + dorso); xm = lambda t: float(np.interp(t, u, X))
    if not dorso and k:   # gli sfiatatoi: sacche di acido dietro la pelle, con l'orlo di chitina e le nervature
        for gr, rr in ((12.5, 34), (36, 27 if k < 6 else 20)):
            c, n = sp(xm(.50), math.radians(gr), 40); a = unit(np.cross(n, V(0, 0, 1))); b = np.cross(n, a); R = np.stack([a, b if np.linalg.det(np.stack([a, b, n], 1)) > 0 else -b, n], 1); ball(p, MEMB, c - n * 6, (rr, rr * 1.35, 15), R=R, seg=30, ring=16, disp=lambda d: 1 + .03 * math.sin(d[0] * 9) * math.sin(d[1] * 7))
            ring_tube(p, BRUNA, np.array([c + R @ V(rr * 1.02 * math.cos(q) * (1 + .05 * math.sin(5 * q)), rr * 1.38 * math.sin(q), 2 + 3 * math.sin(3 * q)) for q in np.arange(36) * PI / 18]), 7.5, 8)
            for d in (-.45, 0, .45): tube(p, CARNE, [c + R @ V(rr * d * 1.1, -rr * 1.3 * math.sqrt(1 - d * d), 2), c + R @ V(rr * d * .8, 0, 11), c + R @ V(rr * d * 1.1, rr * 1.3 * math.sqrt(1 - d * d), 2)], 3.4, 3.0, seg=7, n=14)
        for gr in (24, 48): 
            for w in (.30, .62): c, n = sp(xm(w), math.radians(gr + r.uniform(-1.5, 1.5)), 40); loft(p, OSSO, [c - n * 10, c + n * 20 + V(-7, 0, 0), c + n * 44 + V(-30, 0, 6)], [(13, 12), (9, 8), (1, 1)], (0, 0, 1), 12)
        for i in range(3): a, b_ = r.uniform(.05, .3), r.uniform(.6, .95); q = [sp(xm(a + (b_ - a) * w), math.radians(3 + 9 * i + 5 * w + r.uniform(-1, 1)), 28)[0] for w in np.linspace(0, 1, 6)]; tube(p, CARNE, q, 7, 3.5, seg=8, n=26)
    if dorso:
        for gr in (66, 114, 80, 100):
            for w in (.25, .66): c, n = sp(xm(w + r.uniform(-.05, .05)), math.radians(gr + r.uniform(-2, 2)), 40); L = r.uniform(26, 44); loft(p, OSSO, [c - n * 10, c + n * L * .5 + V(-8, 0, 0), c + n * L + V(-L * .8, 0, 0)], [(11, 10), (7, 7), (1, 1)], (1, 0, 0), 12)
    return p


def dentro(k, dorso):
    """La carne di dentro, con la costola che fa il giro."""
    p = Pezzo(); x0, x1 = XB + (XF - XB) * k / ANELLI, XB + (XF - XB) * (k + 1) / ANELLI; f0, f1 = (math.radians(50), math.radians(130)) if dorso else (0.0, math.radians(50)); nx = 50; nf = 110 if dorso else 124; u = np.linspace(0, 1, nx); X = np.maximum(x0 + (x1 - x0) * u, XB + 2.75 + .1 * u); g = np.linspace(0, 1, nf); FI = f0 + (f1 - f0) * (g if dorso else g ** 1.6)
    XX, FF = np.meshgrid(X, FI, indexing='ij'); UU = np.repeat(u[:, None], nf, 1); P, N = anima_di(XX, FF, 2.88); gradi = np.degrees(FF); q = UU + .03 * rum(P, .012, k); cos = np.exp(-(np.abs(q - .5) / .11) ** 3.0); v = cresta(P, .022, 3)
    H = 7 * np.clip(v, 0, 1) ** 3 + 3.0 * rum(P, .06, 2) + 5 * np.abs(np.sin((q * 5 + .25 * rum(P, .02, 7)) * PI)) ** .6 * (1 - cos) + cos * (25 + 2.5 * cresta(P, .06, 4)); col = mix(mix(C_CARNE * .75, C_CARNE * 1.7, np.clip(v, 0, 1) ** 3), V(.075, .014, .018), .5 + .5 * rum(P, .02, 11)); osso = sm(.35, .75, cos + .10 * rum(P, .05, 5)); col = mix(col, C_OSSO * (.75 + .35 * cresta(P, .06, 4))[..., None], osso)
    pelle2(p, P, -N, H, col, None, 12, .30, 0.0); sp = lambda x, fi, h=0: (lambda a, b: (a[0, 0] - b[0, 0] * h, -b[0, 0]))(*anima_di(np.array([[x]]), np.array([[fi]]), 2.75)); r = np.random.RandomState(50 + k * 2 + dorso); xm = lambda t: float(np.interp(t, u, X))
    for i in range(3 if dorso else 4):
        gr = r.uniform(56, 124) if dorso else 4 + i * 11; q = [sp(xm(w), math.radians(gr + 5 * math.sin(w * 5 + i)), (8 + 18 * math.exp(-((w - .5) / .15) ** 2)) if .05 < w < .95 else -16)[0] for w in np.linspace(.02, .98, 8)]; tube(p, GOLA, q, 8, 6, seg=9, n=30, ridges=6, depth=.12)
    if not dorso and 0 < k < 6:
        for w, gr, rr in ((.22, 15, 22), (.80, 30, 17), (.78, 11, 13)):
            c, n = sp(xm(w), math.radians(gr), 6); a = unit(np.cross(n, V(0, 0, 1))); b = np.cross(a, n) * -1; R = np.stack([a, b, n], 1); R = R if np.linalg.det(R) > 0 else np.stack([-a, b, n], 1); ball(p, MEMB, c, (rr, rr * 1.3, 11), R=R, seg=26, ring=14); ring_tube(p, CARNE, np.array([c + R @ V(rr * 1.05 * math.cos(q), rr * 1.35 * math.sin(q), 1) for q in np.arange(28) * PI / 14]), 6, 8)
            for d in (-.4, .3): tube(p, CARNE, [c + R @ V(rr * d, -rr * 1.2, 2), c + R @ V(rr * d * .7, 0, 9), c + R @ V(rr * d, rr * 1.2, 2)], 2.6, 2.4, seg=6, n=12)
    if dorso and 0 < k < 6:   # la bava che pende (in alto: lontano dalle teste)
        for i in range(5): c, n = sp(xm(r.uniform(.1, .9)), math.radians(r.uniform(60, 120)), 10); L = r.uniform(40, 110); loft(p, PALLIDA, spline([c + V(0, 0, 105), c + V(0, 0, 4), c - V(0, 0, L * .3), c - V(0, 0, L * .82), c - V(0, 0, L * .94), c - V(0, 0, L)], 22), np.stack([np.interp(np.linspace(0, 1, 22), [0, .25, .5, .82, .92, 1], [17, 11, 2.6, 1.4, 3.6, .5])] * 2, 1), (1, 0, 0), 12)
    return p


def Faccia():
    """La fronte piatta attorno alla bocca (x 0 = la faccia dei blocchi, 17): carne tesa, piastre a corona, gli occhi."""
    p = Pezzo(); F = float(largo(np.array(XF))); W, T = (WM * F + .75) * B, (HI * F + .75) * B; n = 190; Y, Z = np.meshgrid(np.linspace(-W, W, n), np.linspace(0, T, int(n * T / W / 2)), indexing='ij'); P = np.stack([0 * Y, Y, Z], -1); N = np.broadcast_to(V(1, 0, 0), P.shape)
    e = np.sqrt((Y / 225) ** 2 + (Z / 375) ** 2); s = (np.abs(Y / W) ** ESP + np.abs(Z / T) ** ESP) ** (1 / ESP); a = np.degrees(np.arctan2(Z, np.abs(Y))); v = cresta(P, .026, 1); rag = np.abs(np.sin(a / 11.25 * PI + .4 * rum(P, .015, 2))); t = sm(1.42, 1.50, e + .05 * rum(P, .02, 3)) * (1 - sm(.90, .96, s)) * sm(.18, .42, rag)
    H = (1 - t) * (9 + 7 * np.clip(v, 0, 1) ** 3 + 7 * (1 - rag) ** 2) + t * (24 + 16 * np.sin(np.clip((e - 1.42) / 1.1, 0, 1) * PI) ** .6 + 2.2 * cresta(P, .055, 4)); H = H - 34 * sm(.93, 1.0, s); col = mix(mix(C_CARNE * .8, C_CARNE * 1.6, np.clip(v, 0, 1) ** 3), mix(C_CHIT, V(.105, .075, .035), .5 + .5 * rum(P, .02, 6)), t); pelle2(p, P, N, H + 8, col, (s > 1.0) | (e < 1.17), 24)
    for sg in SY:   # gli occhi: due file di tre, grandi in mezzo
        for i, (y, z, r) in enumerate(((52, 585, 34), (132, 566, 27), (202, 520, 20), (88, 652, 17), (158, 630, 13))):
            c = V(34, sg * y, z); ball(p, BRUNA, c, (22, r * 1.28, r * 1.22), seg=26, ring=16); ball(p, OCCH, c + V(9, 0, 0), (20, r * .92, r * .80), seg=44, ring=30, disp=lambda d: 1 + .045 * abs(math.sin(d[1] * 11 + d[2] * 6)) * abs(math.sin(d[2] * 12)))
            q = [c + V(16, r * 1.25 * math.cos(b), r * 1.15 * math.sin(b)) for b in np.linspace(.35, PI - .35, 12)]; loft(p, BRUNA, q, [(15, 11)] * 12, (1, 0, 0), 12); loft(p, CARNE, [c + V(14, r * 1.2 * math.cos(b), r * .95 * math.sin(b)) for b in np.linspace(PI + .3, 2 * PI - .3, 12)], [(11, 9)] * 12, (1, 0, 0), 10)
        for i in range(4): a = math.radians(38 + 13 * i); c = V(26, sg * 335 * math.cos(a) * 1.05, 540 * math.sin(a) * 1.02); loft(p, OSSO, [c, c + V(44, sg * 10, 14), c + V(66, sg * 26, 44)], [(17, 16), (11, 10), (1, 1)], (0, 0, 1), 14)
    return p


def Bocca():
    """La bocca: labbra di carne a pieghe, due giri di denti, le mandibole. Mezza luce 225, alta 375; x 0 = la faccia dei blocchi."""
    p = Pezzo(); A = np.linspace(0, PI, 150); n = 34; Q = np.linspace(0, 2 * PI, n); AA, QQ = np.meshgrid(A, Q, indexing='ij'); k = 1.17 + .0 * AA; cy, cz = 225 * k * np.cos(AA), 375 * k * np.sin(AA); d = np.stack([0 * AA, np.cos(AA) * 375, np.sin(AA) * 225], -1); d /= np.linalg.norm(d, axis=-1, keepdims=True)
    P = np.stack([0 * AA, cy, cz], -1); pg = np.abs(np.sin(AA * 17 + 1.6 * rum(P, .012, 6) + .35 * np.sin(QQ))); rr = 44 * (1 + .09 * pg ** .7 + .22 * rum(P, .010, 1) + .06 * np.sin(AA * 5 + 1)); N = d * np.cos(QQ)[..., None] + V(1, 0, 0) * np.sin(QQ)[..., None]; P2 = P + V(18, 0, 0) + N * V(1.35, 1, 1) * rr[..., None]; v = cresta(P2, .03, 2); col = mix(C_CARNE * .8, V(.150, .070, .052), np.clip(v, 0, 1) ** 2) * (1 - .6 * np.exp(-(pg / .22) ** 2))[..., None]; pelle2(p, P2, N, 5 * np.clip(v, 0, 1) ** 2 + 2.5 * rum(P2, .09, 4), col, None, .5, .36, 0)
    for giro, (m, x, L0, c0) in enumerate(((15, 34, 78, 1.045), (12, -30, 58, 1.05))):
        for i in range(m):
            a = PI * (i + .5 + .5 * giro) / (m + giro); L = L0 * (1.0 if i % 2 == giro else .66); o = V(x, 225 * c0 * math.cos(a), 375 * c0 * math.sin(a)); w = unit(V(0, -math.cos(a), -math.sin(a) * 1.0)); w = unit(w + V(.18, 0, -.25)); L = min(L, max(10, (o[2] - 262) / max(.2, -w[2])) if o[2] > 262 and abs(o[1]) < 190 else 46)
            loft(p, OSSO, spline([o - w * 22, o + w * L * .45 + V(6, 0, 0), o + w * L + V(-6, 0, 0)], 12), np.stack([np.linspace(17, 1, 12) ** 1.0, np.linspace(15, 1, 12)], 1), (1, 0, 0), 12); ball(p, CARNE, o - w * 12, (22, 21, 20), seg=16, ring=10)
    for s in SY:   # le mandibole: dai lati della bocca, avanti e in dentro
        q = spline([(6, s * 385, 20), (74, s * 415, 130), (110, s * 392, 260), (118, s * 320, 378), (108, s * 262, 452)], 40); t = np.linspace(0, 1, 40); w = np.interp(t, [0, .12, .5, 1], [44, 52, 40, 2]); loft(p, CHIT, q, np.stack([w * .72 * (1 + .04 * np.sin(t * 60)), w], 1), (1, 0, 0), 22, 2.4); tube(p, BRUNA, q[2:34] + V(28, 0, 0), 9, 3, seg=10, n=50, ridges=18)
        for i in (14, 19, 24, 29, 33): b = q[i]; loft(p, OSSO, [b + V(0, -s * w[i] * .6, 0), b + V(4, -s * (w[i] * .9 + 22), 12)], [(10, 12), (1, 1)], (1, 0, 0), 10)
        for i in range(5): a = V(20, s * (345 + 14 * i), 40 + 24 * i); tube(p, CARNE, [a + V(-10, -s * 30, 40), a + V(20, 0, 10), q[4 + 2 * i] + V(0, -s * 20, 0)], 9, 6, seg=8, n=16)
    return p


def Gambo():
    """Il gambo della torretta: 750, il cappello piatto in cima (raggio 285) con le lamelle sotto."""
    p = Pezzo(); H = 700.0; n = 130; A, Z = np.meshgrid(np.linspace(0, 2 * PI, n), np.linspace(0, H, 120), indexing='ij'); D = np.stack([np.cos(A), np.sin(A), 0 * A], -1); P0 = D * 150 + V(0, 0, 1) * Z[..., None]; u = Z / H; r = 146 + 22 * np.sin(Z / 50 * 1.05) * (1 - u) + 70 * np.exp(-u * 13) + 60 * sm(.74, 1.0, u); f = np.abs(np.sin(A * 4.5 + .9 * np.sin(Z * .006) + .5 * rum(P0, .01, 1))); v = cresta(P0, .025, 2); H_ = 10 * f ** .6 + 5 * np.clip(v, 0, 1) ** 3; col = mix(C_CARNE * .75, C_CARNE * 1.6, np.clip(v, 0, 1) ** 2 + .3 * f); col = mix(col, C_PELLE, .4 + .4 * rum(P0, .02, 5)); pelle2(p, D * r[..., None] + V(0, 0, 1) * Z[..., None], D, H_, col, None, 8)
    for k, z in enumerate((150, 330, 500)):
        for i in range(6): a = i * 60 + k * 30; R = Rz(a); shell(p, CHIT, (0, 0, z - 30), (176 - 3 * k, 176 - 3 * k, 150), (a - 25, a + 25), (4, 40), 9, BRUNA, 3, nu=18, nv=12); loft(p, OSSO, [R @ V(166, 0, z + 34), R @ V(194, 0, z + 52), R @ V(206, 0, z + 86)], [(12, 12), (8, 8), (1, 1)], (0, 0, 1), 12)
    for i in range(7): a = i * 2 * PI / 7 + .3; d = V(math.cos(a), math.sin(a), 0); tube(p, CARNE, [d * 176 + V(0, 0, 130), d * 200 + V(0, 0, 50), d * 232 + V(0, 0, 14), d * 268 + V(0, 0, 3)], 22, 6, seg=12, n=20, ridges=5)
    m = 90; tornio(p, BRUNA, [(1, 700), (276, 708), (292, 722), (290, 738), (276, 750), (1, 753)], seg=m, smusso=5, onda=lambda t: 1 + .022 * math.sin(7 * t) + .012 * math.sin(13 * t + 1)); [loft(p, PALLIDA, [(170 * math.cos(a), 170 * math.sin(a), 640), (230 * math.cos(a), 230 * math.sin(a), 688), (282 * math.cos(a), 282 * math.sin(a), 712)], [(3, 14), (3, 16), (2, 6)], (-math.sin(a), math.cos(a), 0), 8) for a in np.arange(44) * PI / 22]
    for i in range(5): a = i * 2 * PI / 5; d = V(math.cos(a), math.sin(a), 0); ball(p, MEMB, d * 168 + V(0, 0, 612), (22, 22, 30), seg=22, ring=14); ring_tube(p, CARNE, np.array([d * 182 + V(0, 0, 612) + V(-math.sin(a), math.cos(a), 0) * 24 * math.cos(q) + V(0, 0, 32) * math.sin(q) for q in np.arange(24) * PI / 12]), 6, 7)
    return p


def Arto(tibia):
    """Un pezzo di zampa lungo 100 sull'asse X (si allunga nel gioco): femore grosso, tibia che si assottiglia."""
    p = Pezzo(); n = 90; m = 44; X, A = np.meshgrid(np.linspace(0, 100, n), np.linspace(0, 2 * PI, m), indexing='ij'); u = X / 100; r = (88 * (1 - .46 * u)) if tibia else (80 + 14 * np.sin(u * PI)); D = np.stack([0 * A, np.cos(A), np.sin(A)], -1); Q = D * 80 + V(1, 0, 0) * X[..., None] * 6; sol = np.abs(np.sin(A * 3 + .2 * rum(Q, .01, 1))) ** .5; seg_ = (u * (4 if tibia else 3)) % 1.0; H = 9 * sol + 13 * np.sin(np.clip((1 - seg_) , 0, 1) ** 1.6 * PI) ** .8 + 8 * np.exp(-((seg_ - .06) / .05) ** 2) + 2.4 * cresta(Q, .05, 2) - 12 * np.exp(-((seg_ - .97) / .03) ** 2)
    col = mix(mix(C_CHIT * .9, V(.105, .075, .035), .5 + .5 * rum(Q, .02, 3)), C_OSSO * .5, .8 * np.exp(-((seg_ - .06) / .05) ** 2)); col = mix(col, C_CARNE, np.exp(-((seg_ - .97) / .03) ** 2)); pelle2(p, D * r[..., None] + V(1, 0, 0) * X[..., None], D, H, col, None, 6)
    if not tibia: ball(p, CARNE, (0, 0, 0), (12, 104, 100), seg=30, ring=18)
    for i in range(4 if tibia else 3): x = 14 + (24 if tibia else 31) * i; rr = 92 * (1 - (.42 * x / 100 if tibia else 0)); [loft(p, OSSO, [V(x, 0, s * rr * .9) @ Rx(g).T, V(x + 3, 0, s * (rr + 26)) @ Rx(g).T, V(x + 8, 0, s * (rr + 50)) @ Rx(g).T], [(3.4, 14), (2.2, 9), (.3, 1)], (1, 0, 0), 12) for s, g in ((1, 0), (1, 38), (1, -38))]
    return p


def Ginocchio():
    p = Pezzo(); ball(p, CHIT, (0, 0, 0), (106, 106, 100), seg=44, ring=28, disp=lambda d: 1 + .045 * math.sin(d[2] * 16) + .03 * math.sin(math.atan2(d[1], d[0]) * 9)); ring_tube(p, CARNE, np.array([(104 * math.cos(a), 104 * math.sin(a), -14) for a in np.arange(40) * PI / 20]), 13, 10)
    for i in range(6): R = Rz(i * 60 + 20); shell(p, BRUNA, (0, 0, 0), (114, 114, 108), (i * 60 - 9, i * 60 + 49), (18, 62), 8, CHIT, 3, nu=16, nv=12)
    loft(p, OSSO, [(0, 0, 80), (-6, 0, 140), (-24, 0, 196), (-56, 0, 240)], [(44, 40), (32, 29), (18, 16), (1, 1)], (1, 0, 0), 22); [ring_tube(p, BRUNA, np.array([((42 - 7 * k) * math.cos(a) - 4 * k, (39 - 7 * k) * math.sin(a), 108 + 22 * k) for a in np.arange(26) * PI / 13]), 4, 7) for k in range(3)]; return p


def Piede():
    p = Pezzo(); [loft(p, CHIT, spline([Rz(a) @ V(0, 0, 60), Rz(a) @ V(52, 0, 52), Rz(a) @ V(96, 0, 20), Rz(a) @ V(118, 0, 0)], 14), np.stack([np.linspace(30, 3, 14), np.linspace(24, 2, 14)], 1), (0, 0, 1), 14, 2.4) for a in (0, 120, 240)]; ball(p, BRUNA, (0, 0, 52), (62, 62, 50), seg=26, ring=16); return p


def Aculeo():
    """Un corno del dorso: alto 260, piegato verso la coda."""
    p = Pezzo(); n = 40; t = np.linspace(0, 1, n); q = spline([(0, 0, -30), (-22, 0, 90), (-70, 0, 190), (-150, 0, 262)], n); r = 84 * (1 - t) ** .75 + 1.5; loft(p, OSSO, q, np.stack([r * (1 + .05 * np.sin(t * 46)), r * .78], 1), (1, 0, 0), 28, 2.3, disp=None); [ring_tube(p, CARNE, np.array([((96 + 9 * k) * math.cos(a), (78 + 9 * k) * math.sin(a), 6 - 12 * k) for a in np.arange(36) * PI / 18]), 13, 9) for k in range(2)]
    for i in range(7): a = i * 2 * PI / 7; tube(p, BRUNA, [q[2] + V(74 * math.cos(a), 58 * math.sin(a), 20), q[14] + V(48 * math.cos(a), 37 * math.sin(a), 0), q[24] + V(26 * math.cos(a), 20 * math.sin(a), 0)], 7, 1.5, seg=8, n=20)
    return p


def Gola():
    """La gola: il passaggio dalla bocca alla sala (x 0 = la faccia dei blocchi, va indietro fino a -190). Anelli di carne che si stringono, vene, saliva; in fondo un labbro."""
    p = Pezzo(); u = np.linspace(0, 1, 90); a = np.linspace(-.02, PI + .02, 190); XX, AA = np.meshgrid(-190 + 205 * u, a, indexing='ij'); ry, rz = 226.0, 352.0
    P = np.stack([XX, ry * np.cos(AA), rz * np.sin(AA)], -1); N = np.stack([0 * AA, -np.cos(AA) * rz, -np.sin(AA) * ry], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); q = XX / 47.0 + .22 * rum(P, .012, 4) + .10 * np.sin(AA * 5); an = np.abs(np.sin(q * PI)); v = np.clip(cresta(P, .022, 3), 0, 1) ** 3
    H = 2 + 13 * an ** .55 + 4.5 * v + 2.4 * rum(P, .06, 2) + 2.0 * np.abs(np.sin(AA * 23 + 2 * rum(P, .02, 5))) * an; col = mix(mix(C_CARNE * .55, C_CARNE * 1.6, an), V(.075, .014, .018), .45 + .5 * rum(P, .02, 11)); col = mix(col, V(.30, .11, .10), v * .6); pelle2(p, P, N, H, col, None, 14, .26, 0.0); r = np.random.RandomState(8)
    for x, rr, k in ((-186, 27, 1.05), (-150, 13, 1.01)):   # il labbro verso la sala: copre il taglio del muro
        b = np.linspace(0, PI, 64); tube(p, CARNE, [(x + 5 * math.sin(9 * t), ry * k * math.cos(t), rz * k * math.sin(t) + 2) for t in b], rr, rr, seg=18, n=190, ridges=46, depth=.13)
    for i in range(6): t = .25 + i * .5; tube(p, GOLA, [(x, ((ry - 16 if -170 < x < 0 else ry + 12) + 5 * math.sin(x * .05 + i)) * math.cos(t + .10 * math.sin(x * .03 + i)), (rz - 16 if -170 < x < 0 else rz + 12) * math.sin(t + .10 * math.sin(x * .03 + i))) for x in np.linspace(-182, 8, 9)], 5.5, 4.5, seg=9, n=34, ridges=6, depth=.12)
    for i in range(9): t = r.uniform(.9, PI - .9); x = r.uniform(-175, -15); L = r.uniform(12, 30); c = V(x, (ry - 6) * math.cos(t), (rz - 6) * math.sin(t)); loft(p, PALLIDA, spline([c + V(0, 0, 12), c - V(0, 0, 10 + L * .2), c - V(0, 0, 10 + L * .8), c - V(0, 0, 10 + L * .94), c - V(0, 0, 10 + L)], 18), np.stack([np.interp(np.linspace(0, 1, 18), [0, .35, .6, .85, .93, 1], [9, 4, 1.6, 1.1, 2.4, .4])] * 2, 1), (1, 0, 0), 10)
    return p


def Fondo(H_, HI_):
    """La parete dietro la regina, calcolata sui blocchi veri (EyeFactionNest.cpp, Inside): una pelle liscia tesa davanti ai gradini. Pieghe che girano verso il centro, vene, corona d'osso, sacche accese."""
    p = Pezzo(); xb, xf, wm = -H_ + 1., H_ - 2., H_ * .72; La = lambda X: (lambda s: np.where(s < .35, np.sqrt(np.maximum(0, 1 - ((.35 - s) / .35) ** 2)), 1 - .42 * np.maximum(0, (s - .35) / .65) ** 1.6))(np.clip((X - xb) / (xf - xb), 0, 1))
    ny, nz = int(wm) + 3, int(HI_) + 3; yc, zc = np.arange(-ny, ny) + .5, np.arange(-2, nz) + .5; CY, CZ = np.meshgrid(yc, zc, indexing='ij'); aperto = np.full(CY.shape, xb + 14.)
    for x in np.arange(int(xb) + 14, int(xb) - 2, -1):
        X = x + .5
        if X < xb + 2: continue
        F = float(La(np.array(max(xb, X - 1)))); W, T = wm * F - 2, HI_ * F - 2
        if W > .5 and T > .5: aperto[(np.abs(CY) / W) ** 2.9 + (np.maximum(0, CZ) / T) ** 2.9 < 1] = x
    f = 5; Y, Z = np.meshgrid(np.arange(-ny * f, ny * f + 1) / f, np.arange(0, (nz - 1) * f + 1) / f, indexing='ij'); X = np.full(Y.shape, -1e3)
    for a in np.linspace(-.55, .55, 7):
        for b in np.linspace(-.55, .55, 7): X = np.maximum(X, aperto[np.clip((Y + a + ny).astype(int), 0, 2 * ny - 1), np.clip(np.floor(Z + b + 2).astype(int), 0, aperto.shape[1] - 1)])
    k = np.exp(-(np.arange(-7, 8) / 3.6) ** 2); k /= k.sum(); g = lambda A, ax: np.apply_along_axis(lambda v: np.convolve(np.pad(v, 7, 'edge'), k, 'valid'), ax, A); X = np.maximum(g(g(X, 0), 1), X - .12) + .06
    P = np.stack([X, Y, Z], -1) * B; gx, gz = np.gradient(X, 1 / f); N = np.stack([1 + 0 * X, -gx, -gz], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); W, T = 13.68 * (wm / 13.68) * .62, HI_ * .60; r = np.sqrt((Y / W) ** 2 + ((Z - T * .42) / T) ** 2); a = np.arctan2(Z - T * .42, Y); buco = X > xb + 6.6
    pi_ = np.abs(np.sin(a * 9 + 3.0 * r + 1.4 * rum(P, .010, 3))); v = np.clip(cresta(P, .020, 5), 0, 1) ** 3; cor = np.exp(-(np.abs(r + .03 * rum(P, .02, 8) - .60) / .045) ** 3)
    H = 4 + 12 * pi_ ** .55 * sm(.06, .30, r) + 6 * v + 3 * rum(P, .06, 2) + cor * (15 + 3 * cresta(P, .06, 4)); col = mix(mix(C_CARNE * .55, C_CARNE * 1.65, pi_), V(.075, .014, .018), .45 + .5 * rum(P, .02, 11)); col = mix(col, V(.30, .11, .10), v * .6); col = mix(col, C_OSSO * .8, sm(.35, .75, cor + .10 * rum(P, .05, 5))); pelle2(p, P, N, H, col, buco, 14, .28, 0.0)
    def su(rr, t, h=0):
        y, z = W * rr * math.cos(t), max(.1, T * .42 + T * rr * math.sin(t)); i, j = min(X.shape[0] - 1, max(0, int(round((y + ny) * f)))), min(X.shape[1] - 1, int(round(z * f))); return P[i, j] + N[i, j] * h, N[i, j]
    for k_ in range(12):
        t = -.45 + (PI + .9) * (k_ + .5) / 12; tube(p, GOLA, [su(rr, t + d, h)[0] for rr, h, d in ((.16, 5, 0), (.32, 22, .06), (.46, 24, -.05), (.60, 36, .03), (.76, 24, -.03), (.92, 8, 0))], 11, 5, seg=11, n=44, ridges=10, depth=.13)
        c, n = su(.60, t + .13, 14); u = unit(V(0, math.cos(t), math.sin(t))); loft(p, OSSO, [c, c + n * 22 - u * 6, c + n * 38 - u * 27], [(15, 15), (9, 9), (1.4, 1.4)], (0, 0, 1) if abs(u[2]) < .8 else (0, 1, 0), 14)
        if k_ % 3 == 1:
            o, n = su(.80, t + .12, 8); q = unit(np.cross(V(0, 0, 1), n)); w = np.cross(n, q); M = np.stack([n, q, w], 1); ball(p, MEMB, o, (13, 25, 33), R=M, seg=30, ring=20); ring_tube(p, CARNE, np.array([o + M @ V(2, 27 * math.cos(e), 35 * math.sin(e)) for e in np.arange(32) * PI / 16]), 7.5, 10); [tube(p, CARNE, [o + M @ V(2, -25, h), o + M @ V(14, 0, h * .8), o + M @ V(2, 25, h)], 3, 2.6, seg=7, n=14) for h in (-14, 12)]
    return p


def Volta():
    """Il soffitto di carne sotto il soppalco, 300 x 200: x 0 al centro, z 0 = la faccia di sotto dei blocchi."""
    p = Pezzo(); Y, X = np.meshgrid(np.linspace(-100, 100, 60), np.linspace(-150, 150, 84), indexing='xy'); X, Y = X, Y; P = np.stack([X, Y, 0 * X], -1); N = np.broadcast_to(V(0, 0, -1), P.shape); T = np.stack([140 * np.sin(X / 150 * PI), 140 * np.cos(X / 150 * PI), 100 * np.sin(Y / 100 * PI) + 60 * np.cos(Y / 100 * PI)], -1)
    v = np.clip(cresta(T, .022, 3), 0, 1) ** 3; cos = np.exp(-(np.abs(X) / 24) ** 3); H = 5 + 7 * v + 3 * rum(T, .06, 2) + cos * (17 + 2.5 * cresta(T, .06, 4)); col = mix(mix(C_CARNE * .75, C_CARNE * 1.7, v), V(.075, .014, .018), .5 + .5 * rum(T, .02, 11)); col = mix(col, C_OSSO * .62, sm(.35, .75, cos + .1 * rum(T, .08, 5)))
    pelle2(p, P, N, H, col, None, 36, .30, 0.0); r = np.random.RandomState(9)
    for i in range(3): y = -66 + 60 * i; tube(p, GOLA, [(x, y + 15 * math.sin(x * .03 + i), -9 - 16 * math.exp(-(x / 40) ** 2)) for x in np.linspace(-146, 146, 9)], 7, 5.5, seg=9, n=28, ridges=6, depth=.12)
    for i in range(3): x, y, L = r.uniform(-120, 120), r.uniform(-80, 80), r.uniform(16, 34); loft(p, PALLIDA, spline([(x, y, 6), (x, y, -8 - L * .3), (x, y, -8 - L * .82), (x, y, -8 - L * .94), (x, y, -8 - L)], 20), np.stack([np.interp(np.linspace(0, 1, 20), [0, .3, .5, .82, .92, 1], [15, 8, 2.4, 1.3, 3.0, .5])] * 2, 1), (1, 0, 0), 12)
    return p


def Zanna():
    """La ringhiera del soppalco: una zanna ogni due blocchi (y -100..100 = il cordone di carne), +x = verso il vuoto."""
    p = Pezzo(); n = 26; t = np.linspace(0, 1, n); q = spline([(0, 0, 0), (12, 0, 40), (14, 0, 84), (-6, 0, 128)], n); r = 31 * (1 - t) ** .7 + 1.5; loft(p, OSSO, q, np.stack([r * (1 + .05 * np.sin(t * 40)), r * .85], 1), (1, 0, 0), 24, 2.3)
    y = np.linspace(-99, 99, 40); P = np.stack([4 * np.sin(y * .126), y, 24 + 4 * np.cos(y * .063)], 1); loft(p, CARNE, P, np.stack([34 + 3 * np.sin(y * .377), 27 + 2.5 * np.cos(y * .377)], 1), (1, 0, 0), 26, 2.6)
    ring_tube(p, GOLA, np.array([(13 + 34 * math.cos(a), 31 * math.sin(a), 52 + 4 * math.sin(3 * a)) for a in np.arange(28) * PI / 14]), 8, 9)
    for s in SY: tube(p, CARNE, [(10, s * 24, 50), (17, s * 14, 78), (10, s * 6, 104)], 5, 1.4, seg=8, n=16); loft(p, OSSO, [(4, s * 36, 40), (12, s * 40, 66), (6, s * 38, 88)], [(11, 10), (7, 6), (1, 1)], (1, 0, 0), 12)
    return p


def Labbro():
    """Il secondo labbro, solo per il nido grande: sta fra la bocca (che non cresce) e la fronte (che cresce). Carne scura a pieghe fitte, ghiandole accese, bava."""
    p = Pezzo(); A = np.linspace(-.02, PI + .02, 170); n = 30; Q = np.linspace(0, 2 * PI, n); AA, QQ = np.meshgrid(A, Q, indexing='ij'); k = 1.345; d = np.stack([0 * AA, np.cos(AA) * 375, np.sin(AA) * 225], -1); d /= np.linalg.norm(d, axis=-1, keepdims=True)
    P = np.stack([0 * AA, 225 * k * np.cos(AA), 375 * k * np.sin(AA)], -1); pg = np.abs(np.sin(AA * 29 + 1.3 * rum(P, .014, 4))); rr = 57 * (1 + .13 * pg ** .6 + .14 * rum(P, .012, 7)); N = d * np.cos(QQ)[..., None] + V(1, 0, 0) * np.sin(QQ)[..., None]; P2 = P + V(-8, 0, 0) + N * V(1.0, 1, 1) * rr[..., None]
    v = cresta(P2, .04, 5); col = mix(C_CARNE * .55, V(.115, .040, .034), np.clip(v, 0, 1) ** 2) * (1 - .65 * np.exp(-(pg / .20) ** 2))[..., None]; pelle2(p, P2, N, 4 * np.clip(v, 0, 1) ** 2 + 2.2 * rum(P2, .09, 3), col, None, .5, .30, 0)
    for i in range(9):   # le ghiandole, affondate nelle pieghe
        a = PI * (i + .5) / 9 + .05 * math.sin(i * 5); c = V(40, 225 * k * math.cos(a), 375 * k * math.sin(a)); r = 15 + 5 * (i % 3 == 1); ball(p, BRUNA, c, (16, r * 1.4, r * 1.35), seg=20, ring=12); ball(p, MEMB, c + V(7, 0, 0), (14, r * .92, r * .92), seg=22, ring=14)
    r = np.random.RandomState(4)
    for i in range(8):
        a = r.uniform(.8, PI - .8); L = r.uniform(16, 40); c = V(r.uniform(6, 40), 225 * (k - .11) * math.cos(a), 375 * (k - .13) * math.sin(a)); loft(p, PALLIDA, spline([c + V(0, 0, 12), c - V(0, 0, 8 + L * .25), c - V(0, 0, 8 + L * .82), c - V(0, 0, 8 + L)], 16), np.stack([np.interp(np.linspace(0, 1, 16), [0, .3, .5, .85, .94, 1], [13, 7, 2.2, 1.3, 3.0, .5])] * 2, 1), (1, 0, 0), 10)
    return p


def Rampa():
    """La salita al soppalco: otto gradini da 50, larga 150. x 0 y 0 z 0 = il piede; i blocchi veri (invisibili) hanno la faccia di sopra a z = 50, 100 ... 400."""
    p = Pezzo(); n = 90; t = np.linspace(0, 1, n); X = -26 + 440 * t; Zs = X - 12
    loft(p, CARNE, np.stack([X, 0 * t, np.maximum(-14, Zs - 26 + 6 * np.sin(t * 9))], 1), np.stack([64 + 5 * np.sin(t * 31) + 10 * np.exp(-t * 9), 34 + 5 * np.sin(t * 24 + 1)], 1), (0, 1, 0), 30, 2.5)   # la lingua che regge tutto
    for s in SY:
        q = spline([(-60, s * 82, 4), (-10, s * 72, 14), (90, s * 68, 82), (210, s * 71, 196), (320, s * 68, 316), (402, s * 74, 402)], n); tube(p, CARNE, q, 17, 14, seg=16, n=130, ridges=40, depth=.12)
        for i in range(3): a = .5 + .5 * i; tube(p, CARNE, [(-8, s * 66, 14), (-40 - 14 * i, s * (84 + 9 * i), 10), (-74 - 10 * math.cos(a) * 3, s * (104 + 20 * i), 3)], 11, 2.5, seg=10, n=18, ridges=6)   # radici sul pavimento
        for i in range(4): x = 70 + 92 * i; tube(p, GOLA, [(x, s * 60, x - 26), (x + 20, s * 86, x - 30 + 8 * i), (x + 58, s * 80, x + 16), (x + 92, s * 58, x + 58)], 5.5, 3.5, seg=8, n=20, ridges=4)
    for i in range(8):   # i gradini: cartilagini piatte, consumate in mezzo, coi bordi d'osso
        y = np.linspace(-78, 78, 40); b = 1 - (y / 78) ** 2; zt = (i + 1) * 50; P = np.stack([(i + .5) * 50 + 2.5 * np.sin(y * .05 + i * 1.7) - 5 * (1 - b), y, zt - 9 - 1.6 * b + .8 * np.sin(y * .21 + i)], 1); loft(p, BRUNA, P, np.stack([25 + 1.4 * np.sin(y * .33 + i), 9 + 0 * y], 1), (1, 0, 0), 22, 3.4)
        tube(p, PALLIDA, [(i * 50 - 1 - 3 * math.cos(yy * .02), yy, zt - 9 - 1.5 * math.cos(yy * .02)) for yy in (-76, -40, 0, 40, 76)], 8.5, 8.5, seg=9, n=30, ridges=12, depth=.10)   # l'orlo davanti, dove si mette il piede
        for s in SY: loft(p, OSSO, [((i + .5) * 50 + 4, s * 74, zt - 8), ((i + .5) * 50 + 12, s * 94, zt + 6), ((i + .5) * 50 + 24, s * (100 if i % 2 else 96), zt + (40 if i % 2 else 26))], [(12, 13), (8, 9), (1, 1)], (1, 0, 0), 12)
        if i < 7: ball(p, MEMB, ((i + 1) * 50 - 6, 26 * math.sin(i * 2.3), zt + 16), (7, 12, 9), seg=16, ring=10)   # uova minute nell'alzata
    return p


CATALOGO = {}
for k_ in range(ANELLI):
    for d_ in (0, 1): CATALOGO["Pelle%d%s" % (k_, "D" if d_ else "F")] = (lambda k=k_, d=d_: fuori(k, d)); CATALOGO["Carne%d%s" % (k_, "D" if d_ else "F")] = (lambda k=k_, d=d_: dentro(k, d))
CATALOGO.update({"Faccia": Faccia, "Bocca": Bocca, "Gambo": Gambo, "Femore": lambda: Arto(False), "Tibia": lambda: Arto(True), "Ginocchio": Ginocchio, "Piede": Piede, "Aculeo": Aculeo, "Volta": Volta, **{"Fondo%d" % i: (lambda a: lambda: Fondo(*a))(a) for i, a in enumerate(((15, 17.), (19, 23.), (26, 29.), (19, 24.)))}, "Gola": Gola, "Zanna": Zanna, "Labbro": Labbro, "Rampa": Rampa})


def verso(a, b):
    d = unit(V(*b) - V(*a)); y = unit(np.cross(V(0, 0, 1), d)) if abs(d[2]) < .99 else V(0, 1, 0); return np.stack([d, y, np.cross(d, y)], 1)


def montato(c, out):
    if set(c) == {"Labbro", "Rampa"}:
        foto_di([(c["Rampa"], np.eye(3), V(0, 0, 0), (1, 1, 1))], os.path.join(out, "rampa.png"), (190, 0, 190), 900, yaw=205, pitch=16); foto_di([(c["Labbro"], np.eye(3), V(0, 0, 0), (1, 1, 1))], os.path.join(out, "labbro.png"), (0, 0, 280), 1200, yaw=14, pitch=2); return
    if set(c) == {"Gola"}: foto_di([(c["Gola"], np.eye(3), V(90, 0, 0), (1, 1, 1))], os.path.join(out, "gola.png"), (0, 0, 190), 620, yaw=158, pitch=4); return
    E = np.eye(3); L = []; M = lambda n, R=E, t=(0, 0, 0), s=(1, 1, 1): L.append((c[n], R, V(*t) * B, s)) if n in c else None; H = 19
    for k in range(ANELLI): M("Pelle%dD" % k); [(M("Pelle%dF" % k, E, (0, 0, 0), (1, s, 1)), M("Carne%dF" % k, E, (0, 0, 0), (1, s, 1))) for s in SY]; M("Carne%dD" % k)
    M("Faccia", E, (XF, 0, 0)); M("Bocca", E, (XF, 0, 0)); [M("Gambo", Rz(37 * (a + 2 * b)), (a * 15, b * 15, 0)) for a in SY for b in SY]
    for s in SY:
        for i in (-1, 0, 1):
            X = i * H * .34 - 1; F = float(largo(np.array(X))); A, K, P = V(X, s * WM * F * .86, HI * F * .5), V(X + i * 1.5, s * (H - 2.6), HI * .8), V(X + i * 2.5, s * (H - 1.6), 0); M("Femore", verso(A, K), A, (np.linalg.norm(K - A) * .5, 1, 1)); M("Tibia", verso(K, P), K, (np.linalg.norm(P - K) * .5, 1, 1)); M("Ginocchio", Rz(0 if s > 0 else 180) @ Rz(-90), K); M("Piede", E, P)
    for x in range(-13, 13, 6): M("Aculeo", E, (x + 1, 0, HI * float(largo(np.array(x + 1.0))) + .3))
    foto_di(L, os.path.join(out, "nido.png"), (0, 0, 520), 3900, yaw=36, pitch=16, ao=6); photo(os.path.join(out, "nido2.png"), (700, 0, 330), 1900, yaw=12, pitch=3, size=(1500, 1000), lens=40, sky=(.10, .11, .135), samples=24)


if __name__ == "__main__": esegui(CATALOGO, "VN", montato)

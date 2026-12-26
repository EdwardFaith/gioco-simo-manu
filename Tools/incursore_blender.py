# EYE IN THE SKY - (Claude di Simo) L'INCURSORE: il corpo nuovo dei Seguaci, scelto da Simo (proposta B, poi "cyborg, non robot: devono avere anche pelle ed essere in parte umani").
# Meta' viso, ventre, petto e braccio sinistri sono carne, con cicatrici e innesti; il resto e' telaio di ferro coi pistoni a vista, lamiere rosso ruggine, cappuccio e cappotto stracciati, l'occhio nel petto e nell'elmo,
# lo zaino con due grandi reattori, l'antenna, il piccone ripiegato sulla schiena, il drone agganciato. Pezzi rigidi: si staccano ai giunti.
# Stesse origini dei pezzi R_*:
#   I_Busto (bacino, 96 cm)  I_Testa (154,8)  I_AlaD/S (il reattore: -19, 9, 146)  I_Braccio/S (spalla -2,2 20,3 146)  I_Avambraccio/S (27,7 sotto)
#   I_Coscia/S (anca 2,7 11,1 97,6)  I_Stinco/S (46,8 sotto)  I_Braccia (tutte e due sull'arma)
# Uso: blender -b --factory-startup --python Tools/incursore_blender.py -- <cartella fbx> [cartella foto] [nomi... | foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

FERRO = Mat((0.135, 0.14, 0.148), 0.40, 0.85, edge=(0.38, 0.40, 0.42), var=0.3)
FERRO_S = Mat((0.060, 0.062, 0.067), 0.50, 0.80, edge=(0.20, 0.21, 0.22), var=0.3)
CROMO = Mat((0.36, 0.37, 0.385), 0.20, 0.95, edge=(0.62, 0.63, 0.65), var=0.12)
ROSSO = Mat((0.235, 0.050, 0.034), 0.50, 0.45, edge=(0.34, 0.28, 0.25), var=0.4, groove=0.6)
ROSSO_S = Mat((0.110, 0.026, 0.020), 0.58, 0.40, edge=(0.27, 0.21, 0.19), var=0.4, groove=0.6)
CUOIO = Mat((0.082, 0.062, 0.050), 0.82, 0.0, edge=(0.125, 0.098, 0.082), var=0.4, groove=0.7)
CUOIO_S = Mat((0.052, 0.041, 0.035), 0.85, 0.0, edge=(0.085, 0.068, 0.058), var=0.4, groove=0.7)
GOMMA = Mat((0.016, 0.016, 0.018), 0.75, 0.0, var=0.2)
OTTONE = Mat((0.20, 0.145, 0.075), 0.42, 0.85, edge=(0.42, 0.33, 0.19), var=0.35)
LENTE = Mat((1.0, 0.24, 0.07), 0.08, 0.0, glow=0.70, var=0.05)
SPIA = Mat((1.0, 0.36, 0.10), 0.3, 0.0, glow=0.55, var=0.0)
BRACE = Mat((1.0, 0.42, 0.12), 0.4, 0.0, glow=0.35, var=0.3)
LEGNO = Mat((0.085, 0.052, 0.030), 0.8, 0.0, edge=(0.16, 0.10, 0.06), var=0.4)
PELLE = Mat((0.40, 0.265, 0.205), 0.55, 0.0, var=0.22)
LIVIDO = Mat((0.215, 0.105, 0.100), 0.55, 0.0)
CICA = Mat((0.36, 0.150, 0.125), 0.42, 0.0, var=0.2)
SCLERA = Mat((0.62, 0.58, 0.54), 0.15, 0.0)
IRIDE = Mat((0.10, 0.085, 0.065), 0.12, 0.0)
PUPILLA = Mat((0.008, 0.008, 0.010), 0.05, 0.0)
SY = (-1, 1)
_carne = {}


def carne():
    """Il corpo umano sotto il ferro: pelle pallida coi muscoli, le vene e i lividi. -> (corpo, strato di pelle, corazza che ne segue la forma)"""
    if not _carne:
        import umani_blender as UM
        from mathutils import noise
        c = UM.corpo(); mp = np.full(len(c.V), -1)
        for m in (4, 5, 1, 0): mp[np.unique(c.F[c.M == m])] = m
        c.M_punto = mp;
        k = (c.M == 0) | (c.M == 1); F, P, G = c.F[k], c.V, c.G
        F, P, G = UM.prendi(F, np.ones(len(P), bool), P, G); N = UM.normali(P, F); ril, sol, fib = UM.fibre(P, UM.normali(UM.liscia(P, F, 0.5, 2), F), c)
        via = np.clip((143 - P[:, 2]) / 6, 0, 1) * np.clip((P[:, 2] - 90) / 6, 0, 1)
        q = UM.Strato(P + N * ((0.55 * ril - 0.75 * UM.liscia(sol, F, 0.5, 3)) * via)[:, None], F, G, PELLE); q.tingi(np.clip(sol * 0.5, 0, 0.4) * via, LIVIDO)
        q.C *= np.array([1 + 0.20 * noise.noise(Vector(v * 0.16)) + 0.12 * noise.noise(Vector(v * 0.7)) for v in P])[:, None]
        oc = np.isin(c.M, [4, 5]); eo = c.V[np.unique(c.F[oc])]; eo = eo[eo[:, 1] < 0].mean(0)
        d = np.linalg.norm((P - eo - V(1.2, 0, -0.6)) / V(3, 2.3, 1.5), axis=1); q.tingi(np.clip(1.25 - d, 0, 0.55), LIVIDO)      # l'occhiaia
        vene = np.array([abs(noise.noise(Vector(v * V(0.13, 0.13, 0.07) + V(5, 1, 9)))) for v in P]); q.C *= (1 - np.clip(1 - vene / 0.035, 0, 1) * 0.28)[:, None] ** V(0.8, 0.9, 0.5)
        L = UM.liscia(P, F, 0.5, 14); f = UM.Strato(L + UM.normali(L, F) * 0.55, F, G, FERRO)
        o = UM.Strato(c.V, c.F[oc], c.G, SCLERA); xm = c.V[np.unique(c.F[oc])][:, 0].max(); o.tingi(np.clip((c.V[:, 0] - xm + 0.62) * 5, 0, 1), IRIDE); o.tingi(np.clip((c.V[:, 0] - xm + 0.16) * 9, 0, 1), PUPILLA)
        _carne.update(UM=UM, c=c, pelle=q, ferro=f, occhi=o, eo=eo)
    return _carne


def fetta(p, st, pezzo, tieni):
    """La parte di uno strato (pelle o lamiera) in quel pezzo, solo dove tieni(punti nel mondo)."""
    K = carne(); q = K["UM"].Strato(st.V, st.F[tieni(st.V)[st.F].all(1)], st.G, st.mat); q.C, q.D = st.C, st.D
    a = p.n; K["UM"].taglia(p, q, pezzo, orlo=0.7)
    b = Pezzo(); b.add(np.vstack(p.v)[a:], [tuple(i - a for i in f) for f in p.f if min(f) >= a], st.mat); return b.bvh()


def innesto(p, pts, mat=None, r=0.55):
    """Il bordo dove il ferro entra nella carne: una cicatrice gonfia coi punti metallici."""
    tube(p, CICA, pts, r, r, 7, len(pts) * 2)
    for k in range(1, len(pts) - 1): d = unit(np.array(pts[k + 1]) - np.array(pts[k - 1])); o = np.array(pts[k]); n = unit(np.cross(d, V(0.3, 1, 0.2))); cyl(p, CROMO, o - n * 1.0, o + n * 1.0, 0.2, None, 5)


def pistone(p, a, b, r=1.5, q=0.55):
    a, b = V(*a), V(*b); m = a + (b - a) * q; d = unit(b - a)
    cyl(p, FERRO, a, m, r, r, 14); cyl(p, FERRO_S, m - d * 1.0, m + d * 0.8, r * 1.22, None, 14); cyl(p, CROMO, m, b, r * 0.55, None, 12)
    for c in (a, b): ball(p, FERRO_S, c, r * 1.05, seg=10, ring=7)


def giunto(p, c, r, w, asse=(0, 1, 0)):
    """Un perno: disco, bordo e bullone da tutte e due le parti."""
    c, d = V(*c), unit(V(*asse)); cyl(p, FERRO_S, c - d * w / 2, c + d * w / 2, r, None, 26)
    for s in SY:
        o = c + d * s * w / 2; cyl(p, FERRO, o, o + d * s * 1.1, r * 0.82, r * 0.74, 26); cyl(p, OTTONE, o + d * s * 0.9, o + d * s * 1.9, r * 0.34, None, 6)


def cavo(p, pts, r=0.7, mat=GOMMA, righe=0): tube(p, mat, [V(*q) for q in pts], r, r, 8, 22 if not righe else 34, righe, 0.22)


def bulloni(p, pts, n=(1, 0, 0), r=0.55):
    for q in pts: cyl(p, FERRO, V(*q), V(*q) + unit(V(*n)) * 0.6, r, r * 0.8, 6)


def occhio(p, c, r, d=(1, 0, 0)):
    c, d = V(*c), unit(V(*d)); cyl(p, FERRO_S, c - d * r * 0.6, c + d * r * 0.35, r * 1.32, r * 1.18, 28); cyl(p, OTTONE, c + d * r * 0.25, c + d * r * 0.5, r * 1.06, r * 0.98, 28)
    ball(p, LENTE, c + d * r * 0.30, r * 0.80, seg=20, ring=14); R = np.stack([d, unit(np.cross(V(0, 0, 1), d)), np.cross(d, unit(np.cross(V(0, 0, 1), d)))], 1)
    ball(p, FERRO_S, c + d * r * 0.84, (r * 0.32, r * 0.17, r * 0.50), R, 12, 8)


def lembo(p, alto, basso, largo, mat, seme, n0, curva=0.0, nu=7, nv=16):
    """Un lembo di cappotto: da 'alto' a 'basso', piegato e strappato in fondo."""
    rng = np.random.RandomState(seme); a, b = V(*alto), V(*basso); d = unit(b - a); n = V(*n0); n = unit(n - np.dot(n, d) * d); s = np.cross(d, n); L = np.linalg.norm(b - a); fz = rng.uniform(0, 6); vs = []
    for j in range(nv):
        v = j / (nv - 1)
        for i in range(nu):
            q = i / (nu - 1) - 0.5; w = largo * (1 + 0.22 * v) * (1 - 0.30 * max(0, v - 0.75) / 0.25)
            str_ = (rng.normal() * 3.2 + 3.5 * math.sin(i * 2.6 + fz)) if j == nv - 1 else 0
            vs.append(a + d * (L * v - str_) + s * q * w + n * (curva * v * v * L + 1.5 * math.sin(i * 1.9 + fz) * v + 1.2 * math.sin(v * 7 + fz) * v - 2.2 * (2 * q) ** 2))
    vs = np.array(vs); k = nu * nv; F = []
    for j in range(nv - 1):
        for i in range(nu - 1): c = j * nu + i; F += [(c, c + 1, c + nu + 1, c + nu), (k + c, k + c + nu, k + c + nu + 1, k + c + 1)]
    bordo = [j * nu for j in range(nv)] + [(nv - 1) * nu + i for i in range(1, nu)] + [j * nu + nu - 1 for j in range(nv - 2, -1, -1)] + [i for i in range(nu - 2, 0, -1)]
    for x in range(len(bordo)): e, f = bordo[x], bordo[(x + 1) % len(bordo)]; F.append((e, f, k + f, k + e))
    p.add(np.vstack([vs, vs - n * 0.7]), F, mat)


def lamiera(p, mat, c, r, az, el, thick=1.0, trim=None, trim_r=0.5, nu=14, nv=10, R=None, lo=None, exp=2.6):
    """Corazza a lastre piane saldate: facce dritte, bordi smussati, fughe fra una e l'altra, qualche lastra ammaccata o alzata."""
    c = V(*c); r = V(*np.broadcast_to(r, 3)); R = np.eye(3) if R is None else np.asarray(R); exp = max(exp, 2.6)
    n, m = max(2, round(nu / 6.5)), max(2, round(nv / 5.0)); rng = np.random.RandomState(int(abs(c.sum() * 13 + r.sum() * 7 + az[0] * 3)) % 9973); g = -1 if az[1] < az[0] else 1
    def q(u, w):
        a = math.radians(az[0] + (az[1] - az[0]) * u); e0 = el[0] + (lo(2 * u - 1) if lo else 0); e = math.radians(e0 + (el[1] - e0) * w)
        d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)); d = d / np.sum(np.abs(d) ** exp) ** (1 / exp); return R @ (d * r) + c, R @ unit(np.sign(d) * np.abs(d) ** (exp - 1) / r)
    W = [0.0] + [min(0.95, (j + rng.uniform(-0.16, 0.16)) / m) for j in range(1, m)] + [1.0]
    def fondo(u, w): P, N = q(u, w); return P - N * (thick * 0.75 + 0.06 * r.min()), N
    grid_plate(p, FERRO_S, fondo, max(6, nu // 2), max(5, nv // 2), 0.4)
    for j in range(m):
        k = max(1, n + (rng.randint(-1, 2) if n > 2 else (j % 2)))
        for i in range(k):
            A = [q(i / k, W[j]), q((i + 1) / k, W[j]), q((i + 1) / k, W[j + 1]), q(i / k, W[j + 1])]; P = np.array([x[0] for x in A]); N = unit(sum(x[1] for x in A)); o = P.mean(0)
            P = P - np.outer((P - o) @ N, N) * 0.55; P = P + N * max(0, (q((i + 0.5) / k, (W[j] + W[j + 1]) / 2)[0] - o) @ N) * 0.8; o = P.mean(0); h = thick * rng.uniform(0.30, 0.75); gioco = 0.16; b = min(0.55, 0.12 * min(np.linalg.norm(P[1] - P[0]), np.linalg.norm(P[3] - P[0])))
            def dentro(x): return np.array([v + (o - v) / max(np.linalg.norm(o - v), 1e-6) * min(x * 1.5, 0.6 * np.linalg.norm(o - v)) for v in P])
            sotto, bordo, su = dentro(gioco) - N * thick * 0.7, dentro(gioco) + N * (h - b), dentro(gioco + b) + N * h
            t = 5; G = np.array([(su[0] * (1 - x) + su[1] * x) * (1 - y) + (su[3] * (1 - x) + su[2] * x) * y for y in np.linspace(0, 1, t) for x in np.linspace(0, 1, t)])
            F = [(y * t + x, y * t + x + 1, (y + 1) * t + x + 1, (y + 1) * t + x) for y in range(t - 1) for x in range(t - 1)]; z = t * t; cor = [0, t - 1, t * t - 1, t * t - t]
            for x in range(4): y = (x + 1) % 4; F += [(z + 4 + x, z + 4 + y, z + y, z + x)]
            for l in range(4):      # lo smusso lungo i quattro lati
                y = (l + 1) % 4; lati = [[x for x in range(t)], [x * t + t - 1 for x in range(t)], [t * t - 1 - x for x in range(t)], [(t - 1 - x) * t for x in range(t)]][l]; F.append(tuple([z + l, z + y] + lati[::-1]))
            p.add(np.vstack([G, bordo, sotto]), [f if g > 0 else f[::-1] for f in F], mat)
            if min(np.linalg.norm(P[1] - P[0]), np.linalg.norm(P[3] - P[0])) > 4.5:
                for x in (0, 2) if rng.rand() < 0.6 else (1, 3): v = su[x] + (o - su[x]) * 0.2; cyl(p, FERRO, v - N * 0.1, v + N * 0.35, 0.42, 0.34, 6)


def busto():
    p = Pezzo()
    # il bacino: una culla di ferro coi perni delle anche
    box(p, FERRO_S, (0, 0, 2), (15, 17, 11), bev=0.25); box(p, FERRO, (6.4, 0, 2.5), (5, 13, 9), bev=0.3, taper=0.8); box(p, ROSSO_S, (8.6, 0, -1.5), (3.0, 9.5, 12), rot(-8), 0.3, 0.8)
    for s in SY: giunto(p, (2.7, s * 11.1, 1.6), 5.4, 5.5); box(p, ROSSO, (1.6, s * 14.0, 6.6), (13, 3.2, 9), rot(0, 0, s * -10), 0.35)
    # la carne: ventre, fianco e petto sinistri; a destra e sulla schiena il ferro ne prende il posto
    K = carne(); taglio = lambda z: 1.0 + 1.3 * np.sin(z * 0.45) + np.clip(116 - z, 0, 9) * 1.0
    bp = fetta(p, K["pelle"], "busto", lambda v: (v[:, 2] > 98) & (v[:, 1] < taglio(v[:, 2]) + 1.2) & ~((v[:, 0] < -6) & (np.abs(v[:, 1]) < 6)))
    fetta(p, K["ferro"], "busto", lambda v: (v[:, 2] > 98) & ((v[:, 1] > taglio(v[:, 2])) | ((v[:, 0] < -5) & (np.abs(v[:, 1]) < 7))))
    innesto(p, on_surface(bp, [V(50, taglio(z) + 0.2, z - 96) for z in np.linspace(104, 147, 15)], V(-1, 0, 0), 0.25))
    for k in range(12): box(p, FERRO if k % 2 else CROMO, (-13.2 + 0.03 * (k - 6) ** 2, 0, 9 + k * 3.7), (3.2, 5.2 - 0.1 * k, 2.6), bev=0.3)     # le vertebre di ferro
    pistone(p, (5.5, 7.5, 5.5), (7.0, 11.0, 24), 1.5); pistone(p, (-7.5, 8, 6), (-8, 11, 25), 1.4)
    for y, z, w in ((-3.4, 15, 0), (-6.8, 11.5, 1), (-9.6, 19, 2)):                 # le prese nel ventre, coi tubi che entrano nella pelle
        o = np.array(on_surface(bp, [V(50, y, z)], V(-1, 0, 0), 0.0)[0]); cyl(p, FERRO, o - V(0.8, 0, 0), o + V(0.9, 0, 0), 1.7, 1.45, 14); ring_tube(p, CICA, np.array([o + V(0.05, 2.0 * math.cos(a), 2.0 * math.sin(a)) for a in np.linspace(0, 2 * PI, 14, endpoint=False)]), 0.4, 6)
        cavo(p, [o + V(0.6, 0, 0), o + V(3.6, -0.6, -2), V(9.5 - w, -9 - 1.6 * w, 9)], 0.75, GOMMA, 13)
    vein(p, CICA, bp, [V(50, -4, 47), V(50, -8, 44), V(50, -13.5, 46)], V(-1, 0, 0), 0.4, 14, 0.3, 91); vein(p, CICA, bp, [V(50, -9, 27), V(50, -7.5, 23), V(50, -8.5, 19.5)], V(-1, 0, 0), 0.35, 10, 0.3, 92)
    for s in (1,):
        lamiera(p, ROSSO, (-1, 0.8, 38), (14.4, 18.8, 16), (8, 76), (-34, 46), 1.7, FERRO, 0.5, nu=20, nv=14); lamiera(p, FERRO, (-1, 0, 36), (13.0, 18.6, 15), (80, 124), (-30, 30), 1.3, None, nu=10, nv=9)
        for k in range(3): tube(p, FERRO, [V(10.4 - k * 0.4, 3.5 + k * 2, 26.0 - k * 2.4), V(8.6, 11.5 - k, 25.0 - k * 2.4), V(1, 15.6 - k * 0.8, 26.0 - k * 2.2)], 0.85, 0.85, 8, 14)
        giunto(p, (-2.2, 17.4, 50), 5.2, 5.0); pistone(p, (5.5, 9, 46.5), (0.5, 16.5, 53), 1.15); cavo(p, [(8, 7, 46), (9.5, 8.5, 53), (4, 6.5, 58)], 0.9, GOMMA, 11)
    # una sola lastra a proteggere il fianco di carne, legata con le cinghie
    lamiera(p, ROSSO_S, (-1, 0, 33), (14.0, 18.6, 12), (-112, -58), (-34, 34), 1.4, FERRO, nu=14, nv=10)
    # l'occhio nel petto, a sinistra di chi lo porta; le prese d'aria a destra
    o = np.array(on_surface(bp, [V(50, -7.4, 40)], V(-1, 0, 0), 0.0)[0]); occhio(p, o + V(0.2, 0, 0), 3.1, (1, -0.28, 0.05))
    ring_tube(p, CICA, np.array([np.array(on_surface(bp, [V(50, -7.4 + 5.0 * math.cos(a), 40 + 5.0 * math.sin(a))], V(-1, 0, 0), 0.1)[0]) for a in np.linspace(0, 2 * PI, 22, endpoint=False)]), 0.6, 7)
    for a in np.linspace(0.4, 0.4 + 2 * PI, 6, endpoint=False): q = np.array(on_surface(bp, [V(50, -7.4 + 5.9 * math.cos(a), 40 + 5.9 * math.sin(a))], V(-1, 0, 0), 0)[0]); cyl(p, CROMO, q, q + V(0.7, -0.15, 0), 0.6, 0.45, 6)
    for k in range(4): box(p, FERRO_S, (14.2, 8.6, 35.4 + k * 2.6), (1.6, 6.4, 1.3), rot(0, 20), 0.3)
    # le cinghie del cappotto e il bavero alto
    tube(p, CUOIO_S, [V(10, -9.5, 51), V(14.6, -1.5, 40), V(12.4, 8, 28), V(5.5, 13, 21)], 1.5, 1.5, 8, 24)
    for s in SY: lembo(p, (6.5, s * 9, 47), (0, s * 11.5, 62), 10, CUOIO, 20 + s, (0.4, s, 0.2), 0.05, 6, 8)
    lembo(p, (-9, 0, 50), (-10, 0, 63), 24, CUOIO, 23, (-1, 0, 0.2), 0.05, 9, 8)
    # cintura con caricatori e il coltello
    loft(p, CUOIO_S, [V(0.3, 0, 6.5), V(0.3, 0, 10.5)], [(11.2, 14.2), (11.0, 13.6)], (1, 0, 0), 36, 2.8); box(p, OTTONE, (11.8, 0, 8.5), (1.8, 5.4, 4.6), bev=0.25)
    for y in (-10.4, -5.8, 5.8, 10.4): box(p, CUOIO, (10.6 - abs(y) * 0.16, y, 5.4), (4, 4.2, 7.6), rot(0, y * 2.2), 0.3); cyl(p, OTTONE, (12.6 - abs(y) * 0.18, y, 6.4), (13.2 - abs(y) * 0.18, y, 6.4), 0.7, None, 8)
    # le code del cappotto: lasciano libere le gambe davanti
    for s in SY:
        lembo(p, (4.5, s * 13.4, 9), (5.5, s * 19.5, -44), 11, CUOIO, 30 + s, (0.35, s, 0), 0.03); lembo(p, (-5, s * 12, 9), (-12, s * 15.5, -58), 13, CUOIO_S, 40 + s, (-0.6, s, 0), 0.05); lembo(p, (-9.5, s * 4.5, 9), (-19, s * 6.5, -52), 12, CUOIO, 50 + s, (-1, 0.1 * s, 0), 0.06)
    # LO ZAINO: il corpo, i due serbatoi, la turbina, i rocchetti dei bracci
    box(p, FERRO, (-17, 0, 38), (11, 21, 26), rot(180), 0.2, 0.85); box(p, ROSSO_S, (-23.4, 0, 40), (3, 13, 16), rot(180), 0.3, 0.85)
    for s in SY:
        cyl(p, ROSSO, (-18, s * 12.2, 24), (-18, s * 12.2, 46), 4.6, None, 22); ball(p, FERRO, (-18, s * 12.2, 46), (4.4, 4.4, 3.4), seg=18, ring=10); ball(p, FERRO, (-18, s * 12.2, 24), (4.4, 4.4, 3.4), seg=18, ring=10)
        for z in (28, 41): loft(p, FERRO_S, [V(-18, s * 12.2, z), V(-18, s * 12.2, z + 1.6)], [5.0, 5.0], (1, 0, 0), 22)
        giunto(p, (-19, s * 8, 50), 4.0, 4.6); cavo(p, [(-18, s * 12, 49), (-21, s * 15, 52), (-20, s * 11, 54)], 0.8)
    cyl(p, FERRO_S, (-23, 0, 31), (-26.4, 0, 31), 5.6, 5.0, 26); cyl(p, BRACE, (-25.9, 0, 31), (-26.6, 0, 31), 3.6, None, 20)
    for k in range(8): a = k * PI / 4; box(p, FERRO, (-26.7, 3.0 * math.cos(a), 31 + 3.0 * math.sin(a)), (0.8, 4.4, 0.9), rot(0, 0, -math.degrees(a)), 0.2)
    # l'antenna e il drone agganciato sopra lo zaino
    cyl(p, FERRO, (-17, -6.5, 50), (-17, -6.5, 56), 1.7, 1.3, 12); tube(p, FERRO, [V(-17, -6.5, 55), V(-18.5, -7, 78), V(-22, -7.6, 98)], 0.62, 0.2, 7, 14); ball(p, SPIA, (-22, -7.6, 98.6), 0.95, seg=8, ring=6)
    for z, w in ((70, 5), (77, 4), (84, 3)): cyl(p, FERRO, (-18.6, -7 - w, z), (-18.6, -7 + w, z), 0.3, None, 6)
    ball(p, FERRO, (-19, 5, 58.5), (6.6, 5.2, 3.4), seg=22, ring=12); occhio(p, (-13.0, 5, 58.6), 1.7)
    for a in (40, 140, 220, 320): d = V(math.cos(math.radians(a)), math.sin(math.radians(a)), 0); o = V(-19, 5, 59) + d * 9; cyl(p, FERRO_S, V(-19, 5, 59) + d * 4, o, 0.7, None, 7); ring_tube(p, FERRO_S, np.array([o + V(3.2 * math.cos(q), 3.2 * math.sin(q), 0.4) for q in np.linspace(0, 2 * PI, 16, endpoint=False)]), 0.5, 5); cyl(p, FERRO, o - V(0, 0, 0.6), o + V(0, 0, 1), 0.9, None, 8)
    # il piccone ripiegato di traverso sulla schiena
    a, b = V(-28.5, 13, 2), V(-28.5, -11, 52); d = unit(b - a); e = np.cross(d, V(1, 0, 0)); cyl(p, LEGNO, a, b, 1.35, None, 12)
    for q in (0.05, 0.12, 0.19): c = a + (b - a) * q; cyl(p, GOMMA, c, c + d * 1.8, 1.7, None, 12)
    box(p, FERRO, b, (4.4, 5.4, 5.2), np.stack([V(1, 0, 0), e, d], 1), 0.25)
    loft(p, CROMO, spline([b, b + e * 10 + d * 1.0, b + e * 19 - d * 4.5], 14), np.linspace(2.0, 0.12, 14), (1, 0, 0), 8, 2.6); loft(p, FERRO, spline([b, b - e * 8 + d * 0.6, b - e * 13 - d * 1.6], 10), [(np.interp(q, [0, 1], [1.9, 3.2]), np.interp(q, [0, 1], [2.0, 0.3])) for q in np.linspace(0, 1, 10)], (1, 0, 0), 8, 3)
    return p


def testa():
    """Mezzo viso d'uomo e mezzo di ferro, sotto il cappuccio di cuoio stracciato."""
    p = Pezzo()
    K = carne(); eo = K["eo"] - V(0, 0, 96) - K["UM"].COLLO; Y0 = lambda v: 0.7 + 0.9 * np.sin(v[:, 2] * 0.9) - np.clip(166 - v[:, 2], 0, 9) * 0.10      # la riga che divide il viso
    bt = fetta(p, K["pelle"], "testa", lambda v: v[:, 1] < Y0(v) + 0.5)
    fetta(p, K["occhi"], "testa", lambda v: v[:, 1] < 0); bf = fetta(p, K["ferro"], "testa", lambda v: v[:, 1] > Y0(v) - 0.4)
    zz = np.linspace(149, 183, 17); riga = [V(50, 0.7 + 0.9 * math.sin(z * 0.9) - max(0, min(9, 166 - z)) * 0.10, z - 154.8) for z in zz]; innesto(p, on_surface(bt, riga, V(-1, 0, 0), 0.35), r=0.34)
    # il lato di ferro: l'occhio grande, la fronte corazzata, la mascella col pistone e la griglia
    e = V(eo[0], -eo[1], eo[2]); occhio(p, e + V(0.9, 0.3, 0.2), 2.7, (1, 0.14, 0)); occhio(p, e + V(-0.6, 3.6, 2.8), 0.95, (1, 0.6, 0.1))
    lamiera(p, ROSSO, (e[0] - 10.6, 0.6, e[2] + 1.5), (12.0, 8.6, 10.8), (6, 74), (20, 72), 0.8, nu=13, nv=10); lamiera(p, ROSSO_S, (e[0] - 10.6, 0.4, e[2] - 4.5), (11.4, 8.2, 9.0), (30, 84), (-44, 12), 0.7, nu=12, nv=10)
    for k in range(4): o = np.array(on_surface(bf, [V(50, 2.4, e[2] - 6.6 - k * 1.05)], V(-1, 0, 0), 0.0)[0]); box(p, FERRO_S, o + V(0.1, 0, 0), (1.0, 2.6, 0.55), rot(0, 14), 0.25)
    giunto(p, (e[0] - 11.0, 7.6, e[2] - 4.0), 2.3, 1.8); pistone(p, (e[0] - 9.5, 7.6, e[2] - 5.0), (e[0] - 3.0, 4.6, e[2] - 9.2), 0.7)
    cavo(p, [(e[0] - 9, 8.0, e[2] - 1), (e[0] - 12, 9.6, -2), (-6, 7.0, -11)], 1.0, GOMMA, 14); cavo(p, [(e[0] - 3, 5.2, e[2] - 8.5), (3.5, 6.6, -6), (-1, 6.4, -12)], 0.8, GOMMA, 12)
    # il lato di carne: cicatrici, punti sul sopracciglio, una presa sulla tempia
    vein(p, CICA, bt, [V(50, eo[1] - 0.8, eo[2] + 4.2), V(50, eo[1] - 0.2, eo[2] + 1.8)], V(-1, 0, 0), 0.22, 6, 0.1, 93); vein(p, CICA, bt, [V(50, eo[1] - 0.4, eo[2] - 2.2), V(50, eo[1] - 1.2, eo[2] - 5.4), V(50, eo[1] - 0.6, eo[2] - 7.4)], V(-1, 0, 0), 0.24, 9, 0.2, 94)
    o = np.array(on_surface(bt, [V(eo[0] - 5.5, -50, eo[2] + 1.6)], V(0, 1, 0), 0.0)[0]); cyl(p, FERRO, o + V(0, 0.4, 0), o - V(0, 0.8, 0), 1.15, 0.95, 12); ball(p, SPIA, o - V(0, 0.8, 0), 0.42, seg=8, ring=6)
    cavo(p, [o - V(0, 0.6, 0), o + V(-2.5, -2.6, -5), V(-5, -7.0, -8), V(-6.5, -5, -13)], 0.55, GOMMA)
    # il cappuccio: due strati, aperto sul viso
    for r, m, l in ((0, CUOIO, 9), (1.1, CUOIO_S, -4)):
        shell(p, m, (-1.6, 0, 5.6), (13.6 + r, 11.6 + r, 14.8 + r), (56 - l, 304 + l), (-62, 88), 0.8, CUOIO_S, 0.55, nu=36, nv=20, lo=lambda s: 7 * math.sin(s * 23) + 5 * math.sin(s * 11 + 1), shade=lambda u, w: 1 + 0.16 * math.sin(u * 15 + w * 8))
    return p


def ala():
    """Il reattore destro: il braccio snodato, la gondola con la presa d'aria, l'ugello rovente, due alette. Origine al perno sullo zaino."""
    p = Pezzo(); giunto(p, (0, 0, 4), 3.6, 5.5)
    box(p, FERRO, (-3, 8.0, 5.5), (5.4, 17, 4.6), rot(0, 0, 12), 0.3); pistone(p, (-1, 3, -1), (-3, 16, 2), 1.3)
    c = V(-6, 24, 3); d = unit(V(-0.20, 0.16, -1))                       # l'asse della gondola, verso il getto
    K = [c - d * 21, c - d * 18, c - d * 9, c + d * 4, c + d * 12]
    loft(p, FERRO, K, [8.4, 9.6, 10.4, 9.4, 7.6], (1, 0, 0), 34); R = np.stack([unit(np.cross(V(0, 1, 0), d)), unit(np.cross(d, unit(np.cross(V(0, 1, 0), d)))), d], 1)
    ring_tube(p, ROSSO, np.array([c - d * 21.2 + R @ V(8.0 * math.cos(a), 8.0 * math.sin(a), 0) for a in np.linspace(0, 2 * PI, 34, endpoint=False)]), 1.5, 8)
    cyl(p, GOMMA, c - d * 20.6, c - d * 21.4, 7.4, None, 28); ball(p, FERRO_S, c - d * 21, (2.4, 2.4, 4.4), R, 16, 10)
    for k in range(10): a = k * PI / 5; box(p, FERRO, c - d * 21.6 + R @ V(4.6 * math.cos(a), 4.6 * math.sin(a), 0), (5.6, 0.5, 1.8), R @ rot(0, math.degrees(a)) @ rot(0, 0, 32), 0.2)
    for z0, z1, e in ((-14, -11.5, 0.9), (0, 2.6, 0.9), (9.4, 11, 1.2)): loft(p, FERRO_S, [c + d * z0, c + d * z1], [np.interp(z, [-21, -18, -9, 4, 12], [8.4, 9.6, 10.4, 9.4, 7.6]) + e for z in (z0, z1)], (1, 0, 0), 34)
    # il cofano rosso davanti, sbeccato
    for a0, a1, m in ((-70, 18, ROSSO), (26, 96, ROSSO_S), (128, 238, ROSSO)): lamiera(p, m, c - d * 5, (11.5, 11.5, 17), (a0, a1), (-38, 40), 0.9, FERRO, 0.35, nu=14, nv=10, R=R)
    # l'ugello a petali e il fuoco dentro
    loft(p, FERRO_S, [c + d * 11, c + d * 15, c + d * 21], [6.6, 6.2, 8.2], (1, 0, 0), 28); cyl(p, BRACE, c + d * 20.6, c + d * 21.3, 6.6, None, 26)
    for k in range(12): a = k * PI / 6; o = R @ V(math.cos(a), math.sin(a), 0); box(p, FERRO, c + d * 18 + o * 7.9, (0.9, 3.5, 8.6), np.stack([o, np.cross(d, o), d], 1), 0.25)
    for s, L in ((1, 17), (-1, 11)):                                     # le alette
        vs = []
        for x, y, z in ((-1, 0, -9), (-1, 0, 9), (-0.4, 1, 15), (-0.4, 1, 2)): vs += [c + R @ V(x * 0 + 0.7 * h * (1 - 0.6 * y), s * (9 + L * y), z) for h in (-1, 1)]
        p.add(np.array(vs), [(0, 2, 4, 6), (1, 7, 5, 3), (0, 1, 3, 2), (2, 3, 5, 4), (4, 5, 7, 6), (6, 7, 1, 0)], ROSSO_S if s > 0 else FERRO)
    cavo(p, [(-3, 4, 1), (-9, 10, -4), (-10, 17, -6)], 1.0, GOMMA, 12); ball(p, SPIA, c + V(9.8, 5, 8), 0.8, seg=8, ring=6)
    return p


def braccio():
    """Dalla spalla al gomito (27,7 cm in giu'): omero a vista, due pistoni, lo spallaccio rosso."""
    p = Pezzo(); ball(p, FERRO_S, (0, 0, 0), 6.0, seg=22, ring=14)
    cyl(p, FERRO, (0, 0.4, -3), (0, 0.4, -23), 3.1, 2.7, 18); box(p, FERRO_S, (0, 0.6, -13), (5.0, 5.4, 12), bev=0.3)
    pistone(p, (3.8, 0.6, -4), (3.5, 0.6, -24), 1.45); pistone(p, (-3.8, 0.6, -5), (-3.6, 0.6, -23), 1.25); cavo(p, [(0, 4.5, -4), (0.5, 6.0, -13), (0, 4.6, -24)], 0.9, GOMMA, 13)
    lamiera(p, ROSSO, (-0.4, 0.6, -1.0), (9.8, 8.8, 9.6), (-20, 200), (-30, 84), 1.2, FERRO, 0.5, nu=26, nv=14, lo=lambda s: 8 * s * s); lamiera(p, ROSSO_S, (-0.4, 1.0, -5.0), (9.0, 8.6, 10.6), (10, 170), (-44, 8), 1.0, FERRO, 0.4, nu=18, nv=9)
    bulloni(p, [(-5.5, 7.8, -1.5), (4.8, 7.8, -1.5)], (0, 1, 0)); giunto(p, (0, 0, -27.7), 4.3, 7.0)
    return p


def braccio_uomo():
    """Il braccio di carne (disegnato a destra, si specchia): deltoide e bicipite veri, due fasce di ferro avvitate, un tubo che entra nella vena."""
    p = Pezzo(); K = carne(); b = fetta(p, K["pelle"], "braccio", lambda v: v[:, 2] > 100)
    ball(p, PELLE, (0, 0.8, -0.5), (6.6, 6.4, 7.0), seg=22, ring=14)
    for z, w in ((-10.5, 2.4), (-22, 1.8)):
        Q = np.array([np.array(on_surface(b, [V(30 * math.cos(a), 30 * math.sin(a), z)], V(-math.cos(a), -math.sin(a), 0), 0.35)[0]) for a in np.linspace(0, 2 * PI, 24, endpoint=False)]); n = 24; o = Q.mean(0)
        vs = np.vstack([Q + (Q - o) * 0.05 * h + V(0, 0, dz) for dz, h in ((-w / 2, -1.5), (-w / 2, 1), (w / 2, 1), (w / 2, -1.5))]); p.add(vs, [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(3) for i in range(n)], FERRO)
        for i in range(0, n, 6): d = unit((Q[i] - o) * V(1, 1, 0)); cyl(p, CROMO, Q[i] + d * 0.1, Q[i] + d * 0.8, 0.55, 0.42, 6)
    box(p, CUOIO_S, (0, 7.2, -10.5), (4.5, 2.4, 6), bev=0.3); cavo(p, [(1.5, 7.6, -12.5), (5.5, 8.0, -17), (5.6, 3.5, -21)], 0.5, BRACE); vein(p, CICA, b, [V(50, 2, -3), V(50, 4.5, -6.5)], V(-1, 0, 0), 0.35, 8, 0.2, 95)
    lembo(p, (-1.0, -4.5, 8.6), (-0.6, 9.8, -7.5), 16, CUOIO, 61, (0, 1, 0.25), 0.02, 8, 10)
    return p


def avambraccio_uomo():
    """L'avambraccio e la mano di carne, col bracciale di ferro e le fasce sporche."""
    p = Pezzo(); K = carne(); b = fetta(p, K["pelle"], "avambraccio", lambda v: v[:, 2] < 125)
    lamiera(p, ROSSO_S, (-0.5, 0.4, -10), (5.6, 5.8, 9), (20, 160), (-46, 46), 1.0, FERRO, nu=14, nv=10)
    for k in range(6):
        Q = np.array([np.array(on_surface(b, [V(30 * math.cos(a), 30 * math.sin(a), -16.5 - k * 1.15 + 0.5 * math.sin(a + k))], V(-math.cos(a), -math.sin(a), 0), 0.12)[0]) for a in np.linspace(0, 2 * PI, 20, endpoint=False)]); ring_tube(p, CUOIO if k % 3 else CUOIO_S, Q, 0.68, 6)
    for z in (-6, -13.5): Q = np.array([np.array(on_surface(b, [V(30 * math.cos(a), 30 * math.sin(a), z)], V(-math.cos(a), -math.sin(a), 0), 0.25)[0]) for a in np.linspace(0, 2 * PI, 20, endpoint=False)]); ring_tube(p, CUOIO_S, Q, 0.6, 6)
    return p


def coscia_uomo():
    """La coscia di carne sotto i pantaloni di cuoio, con la lastra e le cinghie; finisce nel ginocchio di ferro."""
    p = Pezzo(); K = carne(); UM, c = K["UM"], K["c"]; g = c.G; k = (g[:, 4] + g[:, 5] > 0.35) & (c.V[:, 2] > 50) & (c.V[:, 2] < 104)
    UM.taglia(p, UM.veste(c, k, 0.9, CUOIO, piega=0.9, busto=False), "coscia", orlo=0.8); b = p.bvh()
    lamiera(p, ROSSO, (0.8, 0.8, -17), (10.2, 9.8, 15), (-40, 92), (-46, 46), 1.2, FERRO, nu=18, nv=12)
    for z in (-9, -25): Q = np.array([np.array(on_surface(b, [V(40 * math.cos(a), 40 * math.sin(a), z)], V(-math.cos(a), -math.sin(a), 0), 0.5)[0]) for a in np.linspace(0, 2 * PI, 24, endpoint=False)]); ring_tube(p, CUOIO_S, Q, 0.95, 6)
    box(p, CUOIO, (-1, 11.2, -18), (8, 3.6, 10), bev=0.3); box(p, CUOIO_S, (-1, 12.8, -14.8), (8.4, 1.4, 4), bev=0.3); loft(p, FERRO, [V(0, 0, -38), V(0, 0, -42)], [8.2, 6.4], (1, 0, 0), 24); giunto(p, (0, 0, -46.8), 5.2, 8.0)
    return p


def mano(p, z0, chiusa):
    """Una mano di ferro a quattro dita, nocche e falangi. z0 = polso."""
    box(p, FERRO_S, (0.6, 0, z0 - 4.6), (3.6, 7.4, 7.8), rot(90, 0, 90) if False else None, 0.25); lamiera(p, ROSSO_S, (0.6, 0.6, z0 - 4.2), (3.6, 4.6, 5.0), (20, 160), (-50, 50), 0.7, nu=8, nv=6)
    for i in range(4):
        x = 3.1 - i * 2.0; o = V(x, 0.8, z0 - 8.4); pts = [o, o + V(0, 0.6, -3.6), o + V(0, -2.8, -5.8), o + V(0, -5.2, -4.0)] if chiusa else [o, o + V(0.1 * x, 0.4, -4.2), o + V(0.18 * x, -0.4, -7.8), o + V(0.22 * x, -1.8, -10.6)]
        for a, b in zip(pts[:-1], pts[1:]): ball(p, FERRO, a, 1.05, seg=9, ring=6); cyl(p, FERRO_S, a, b, 0.88, 0.78, 9)
        ball(p, CROMO, pts[-1], 0.82, seg=8, ring=6)
    q = [V(3.2, -1.5, z0 - 3), V(5.2, -3.4, z0 - 5.6), V(4.4, -5.4, z0 - 8.4)]
    for a, b in zip(q[:-1], q[1:]): ball(p, FERRO, a, 1.15, seg=9, ring=6); cyl(p, FERRO_S, a, b, 1.0, 0.85, 9)


def avambraccio():
    p = Pezzo(); cyl(p, FERRO, (-1.5, 0, -2), (-1.0, 0, -22), 1.7, 1.5, 14); cyl(p, FERRO, (1.8, 0, -2), (1.3, 0, -22), 1.7, 1.5, 14); pistone(p, (0, -3.4, -5), (0, -2.6, -21), 1.2)
    lamiera(p, ROSSO, (0, 0.6, -11.5), (6.0, 6.2, 13.5), (10, 170), (-54, 56), 1.1, FERRO, 0.45, nu=18, nv=14); lamiera(p, FERRO, (0, 0.2, -13), (5.4, 5.4, 11.5), (190, 350), (-44, 40), 0.8, nu=16, nv=10)
    for k in range(3): box(p, FERRO_S, (0, 6.4, -7.5 - k * 3.2), (5.4, 1.2, 1.4), bev=0.3)
    loft(p, CUOIO_S, [V(0, 0, -19.4), V(0, 0, -23)], [(4.8, 4.4), (4.3, 3.9)], (1, 0, 0), 20); ball(p, FERRO_S, (0, 0, -23.6), 2.8, seg=14, ring=9); mano(p, -23.4, True)
    return p


def coscia():
    p = Pezzo(); cyl(p, FERRO, (0, 0, -4), (0, 0, -42), 3.4, 3.0, 18); box(p, FERRO_S, (0, 0, -22), (6.2, 6.6, 20), bev=0.3)
    pistone(p, (5.0, -1.5, -7), (4.6, -1.0, -41), 1.7); pistone(p, (-5.2, 0, -6), (-4.8, 0, -40), 1.9); cavo(p, [(1, 5.0, -6), (2, 6.8, -20), (0.5, 5.2, -38)], 0.95, GOMMA, 17)
    lamiera(p, ROSSO, (0.8, 0.8, -18), (8.8, 8.2, 19), (-46, 118), (-50, 52), 1.2, FERRO, 0.5, nu=20, nv=14); lamiera(p, FERRO, (0, 0.5, -17), (8.0, 7.6, 15), (150, 262), (-34, 40), 0.9, nu=14, nv=10)
    box(p, CUOIO, (0.5, 9.4, -20), (8, 3.6, 11), bev=0.3); box(p, CUOIO_S, (0.5, 10.9, -16.6), (8.4, 1.6, 4), bev=0.3); giunto(p, (0, 0, -46.8), 5.2, 8.0)
    return p


def stinco():
    """Dal ginocchio al suolo (50,8 cm): polpaccio a balestra, ammortizzatore, piede a tre punte."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, -4), (-1.5, 0, -41), 2.9, 2.5, 18); pistone(p, (-5.4, 0, -6), (-6.2, 0, -40), 2.1, 0.5)
    for k in range(9): ring_tube(p, FERRO_S, np.array([V(-6.0 + 2.1 * math.cos(a), 2.1 * math.sin(a), -25.5 - k * 1.6 + 0.8 * a / PI) for a in np.linspace(0, 2 * PI, 12, endpoint=False)]), 0.42, 5)
    lamiera(p, ROSSO, (0.6, 0, -19), (7.6, 7.0, 21), (-72, 72), (-54, 62), 1.2, FERRO, 0.5, nu=18, nv=15); lamiera(p, ROSSO_S, (1.4, 0, -1.5), (7.8, 7.0, 7.8), (-64, 64), (-46, 60), 1.1, FERRO, 0.45, nu=14, nv=10)
    for k in range(3): box(p, FERRO_S, (8.0 - k * 0.3, 0, -16 - k * 5), (1.4, 5.6, 1.6), bev=0.3)
    giunto(p, (-1.5, 0, -42), 4.2, 7.6); box(p, FERRO, (1.5, 0, -46.4), (19, 8.8, 5.6), rot(6), 0.3, 0.8)
    for y in (-3.4, 3.4): box(p, FERRO_S, (12.5, y * 1.1, -48.2), (9.5, 4.2, 4.6), rot(8, y * 1.6), 0.3, 0.7); loft(p, CROMO, [V(16, y * 1.25, -48.6), V(20.5, y * 1.4, -50.4)], [1.5, 0.3], (0, 1, 0), 7)
    box(p, FERRO_S, (-9.6, 0, -47.6), (6.4, 5.6, 5.6), rot(-10), 0.3); box(p, GOMMA, (1, 0, -49.9), (24, 8.6, 1.7), bev=0.3); box(p, ROSSO_S, (5.0, 0, -43.4), (8.5, 7.4, 3.0), rot(-16), 0.3)
    return p


SPALLA = V(-2.2, 20.3, 50.0); L1, L2 = 27.7, 33.2


def due_ossa(sh, h, polo):
    """Il gomito fra spalla e mano: rotazioni dei due pezzi (che pendono lungo -Z, davanti +X)."""
    d = h - sh; L = min(np.linalg.norm(d), L1 + L2 - 0.5); d = unit(d); a = (L1 * L1 + L * L - L2 * L2) / (2 * L); k = math.sqrt(max(0, L1 * L1 - a * a)); polo = V(*polo); n = unit(polo - np.dot(polo, d) * d); g = sh + d * a + n * k
    def R(v):
        z = -unit(v); x = V(1, 0, 0.35); x = unit(x - np.dot(x, z) * z); return np.stack([x, np.cross(z, x), z], 1)
    return R(g - sh), g, R(h - g)


def braccia():
    from soldati_blender import ARMA_U, FORE_U
    p = Pezzo(); o = V(0, 0, SPALLA[2]); br, av = braccio(), avambraccio()
    for s, h in ((1, ARMA_U + V(0, 0, 1)), (-1, ARMA_U + FORE_U)):
        sh = SPALLA * V(1, s, 1); R1, g, R2 = due_ossa(sh, h, (-0.35, s * 0.75, -1.0)); p.join(br if s > 0 else mirror(braccio_uomo()), R1, sh - o); p.join(av if s > 0 else mirror(avambraccio_uomo()), R2, g - o)
    return p


def tutto():
    p = Pezzo(); p.join(busto(), None, V(0, 0, 96)); p.join(testa(), None, V(-1.3, 0, 154.8)); a, st = ala(), stinco(); T = {1: (braccio(), avambraccio(), coscia()), -1: (braccio_uomo(), avambraccio_uomo(), coscia_uomo())}
    for s in SY:
        S = V(1, s, 1); br, av, co = T[s]; f = (lambda q: q) if s > 0 else mirror; p.join(f(a), None, V(-19, 9, 146) * S); g = rot(0, 0, 0); sh = V(-2.2, 20.3, 146) * S
        R1, e, R2 = due_ossa(sh, sh + V(10, s * 9, -49), (-0.5, s * 0.6, -0.2)); p.join(f(br), R1, sh); p.join(f(av), R2, e); h = V(2.7, 11.1, 97.6) * S; p.join(f(co), None, h); p.join(f(st), None, h - V(0, 0, 46.8))
    return p


M = lambda f: (lambda: mirror(f()))
PEZZI = {"I_Busto": (busto, 34000), "I_Testa": (testa, 20000), "I_AlaD": (ala, 9000), "I_AlaS": (M(ala), 9000), "I_Braccio": (braccio, 5500), "I_BraccioS": (M(braccio_uomo), 7000), "I_Avambraccio": (avambraccio, 7500), "I_AvambraccioS": (M(avambraccio_uomo), 9000),
         "I_Coscia": (coscia, 5500), "I_CosciaS": (M(coscia_uomo), 6500), "I_Stinco": (stinco, 6500), "I_StincoS": (M(stinco), 6500), "I_Braccia": (braccia, 16000)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    if "foto" in nomi:
        clear(); p = tutto(); finish(p, 8, ao_dist=30.0); o = IB.to_obj(p, "foto"); o.data.materials.append(IB.mat_foto())
        for n, look, dist, yaw, pitch in (("davanti", (0, 0, 100), 400, 24, 4), ("busto", (0, 0, 140), 200, -20, 5), ("viso", (4, 0, 160), 95, 8, 3), ("dietro", (0, 0, 100), 400, 150, 8)):
            IB.photo(os.path.abspath(os.path.join(a[1], "Incursore_" + n + ".png")), look, dist, yaw=yaw, pitch=pitch, size=(700, 800), lens=50, sky=(0.12, 0.13, 0.15), samples=12)
        nomi.remove("foto")
    for n in nomi:
        clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 10, ao_dist=20.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri)
        print("INCURSORE", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

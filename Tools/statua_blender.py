# EYE IN THE SKY - (Claude di Simo) IL SERAFINO, seconda versione, scelta da Simo: "A, la statua viva, ma quando viene colpita perde pezzi diventando B"
# Una statua d'anatomia vera, il velo di pietra sul viso, sei ali, la veste lunga. Il busto e la testa sono fatti di GUSCI: ognuno copre un buco
# della rovina che sta sotto (costole di luce, mezzo viso acceso) e si stacca da solo. Origine: il centro del corpo, 118 cm da terra. Davanti +X.
#   S_Corpo  la rovina, sempre presente          S_Guscio1..5  petto destro, ventre, spalla sinistra, schiena, fianco (stessa origine)
#   S_Testa / S_GuscioTesta  (origine COLLO)     S_Braccio[S] S_BraccioAperto[S]  S_BraccioRotto[S]
#   S_AlaD/S S_AlaBassaD/S S_AlaGiuD/S  S_AlaOssaD/S (l'ala alta spolpata)   S_Veste  S_Aureola
# Uso: blender -b --factory-startup --python Tools/statua_blender.py -- <cartella fbx> [cartella foto] [nomi... | foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import umani_blender as UM
import serafino_blender as SE
from modelli_lib import *
from modelli_lib import _fuori
from mathutils import noise
from mathutils.bvhtree import BVHTree

MARMO = Mat((0.60, 0.605, 0.60), 0.34, 0.0, edge=(0.80, 0.80, 0.79), var=0.10, groove=0.6)
MARMO_D = Mat((0.36, 0.37, 0.38), 0.62, 0.0, edge=(0.56, 0.57, 0.58), var=0.25, groove=0.5)
# (Simo) "l'anima e i finimenti in oro, l'anima sia un alone bianco e oro senza una forma definita": oro antico nei dettagli, luce bianco-oro
ORO = Mat((0.60, 0.40, 0.135), 0.27, 1.0, edge=(0.90, 0.70, 0.36), var=0.18, groove=0.6)
LUCE = Mat((1.0, 0.90, 0.66), 0.3, 0.0, glow=0.75, var=0.1)
SE.FERRO, SE.LUCE, SE.IRIDE = ORO, LUCE, Mat((0.86, 0.56, 0.16), 0.08, 0.0, glow=0.35, var=0.1); FERRO = ORO
_piuma = SE.piuma


def piuma(p, a, b, w, nrm, seme, chiaro=0.5, n=14, m=5, curva=-0.10):
    """La piuma di prima piu' fitta: le barbe incise in diagonale, il rachide d'oro sottile."""
    n, m = max(16, int(n * 1.9)), 9; _piuma(p, a, b, w, nrm, seme, chiaro, n, m, curva); L = np.linalg.norm(V(*b) - V(*a)); c = p.c[-2]; k = np.ones(len(c))
    u = (np.arange(n) / (n - 1)) ** 0.8; q = np.abs(2 * np.arange(m) / (m - 1) - 1); g = 1 - 0.07 * (0.5 + 0.5 * np.sin((u[:, None] * L / 3.6 - q[None] * 1.5) * 2 * PI)) * (q[None] > 0.05) - 0.22 * (q[None] < 0.2)
    k[:n * m] = g.reshape(-1); tono = np.tile((0.80 + 0.20 * (1 - q[None]) - 0.10 * u[:, None] * q[None]).repeat(n, 0).reshape(n, m) if False else (0.84 + 0.16 * (1 - q[None]) - 0.12 * q[None] * u[:, None]), (1, 1)).reshape(-1); l = np.full(len(c), 0.27 + 0.13 * chiaro); l[:n * m] *= tono; l[n * m:] *= 0.62; p.c[-2] = l[:, None] * k[:, None] * V(1.0, 0.99, 0.965); p.c[-1] = p.c[-1] * 0 + ORO.col * 0.85; p.d[-1][:, 1] = 0.3; p.d[-1][:, 2] = 1.0


SE.piuma = piuma
SY = (-1, 1); K = 1.10; GIU = V(0, 0, 118.0)
COLLO = V(-1.3, 0, 154.8) * K - GIU
SPALLE = ((UM.SPALLA + V(0, 0, 96)) * K - GIU, V(-1.5, 17.5, 25.0))      # attacchi del braccio alto e di quello basso (destri)
ALI = ((V(-10, 7, 36), 1.0), (V(-15, 7, 24), 1.0), (V(-20, 6, 12), 1.0))      # una dietro l'altra: le piume non si incrociano
AUREOLA = V(-27, 0, 74)
L1, L2 = UM.L1 * K, UM.L2 * K
_c = {}


def vene(P, C):
    """Le venature del marmo: linee grigie sottili che si inseguono."""
    for i, q in enumerate(P):
        a = Vector(q * V(0.055, 0.055, 0.04)); w = noise.noise(a * 2.3) * 0.9
        n = abs(noise.noise(a + Vector((w, w * 0.7, 4.0)))); m = abs(noise.noise(a * 2.6 + Vector((9, w, 1))))
        C[i] *= 1 - 0.42 * max(0, 1 - n / 0.030) - 0.20 * max(0, 1 - m / 0.022) + 0.09 * noise.noise(a * 0.7)


def pelle(presa=0.3):
    """Il corpo umano scolpito, gia' in marmo (coordinate del corpo in piedi, da terra)."""
    if presa not in _c:
        c = UM.corpo(presa=presa); k = (c.M == 0) | (c.M == 1); F, P, G = UM.prendi(c.F[k], np.ones(len(c.V), bool), c.V, c.G); N = UM.normali(P, F)
        ril, sol, fib = UM.fibre(P, UM.normali(UM.liscia(P, F, 0.5, 2), F), c); via = np.clip((144 - P[:, 2]) / 6, 0, 1) * np.clip((P[:, 2] - 91) / 5, 0, 1)
        P = P + N * ((0.20 * ril - 0.80 * UM.liscia(sol, F, 0.5, 3)) * via)[:, None]; s = UM.Strato(P, F, G, MARMO)
        s.C *= (1 - 0.45 * np.clip(sol * 1.2 - 0.25, 0, 1) * via)[:, None]; _c[presa] = (c, s)
    return _c[presa]


def crosta(p, V_, F, C, D, thick, mat=MARMO, spinta=0.0):
    """Un guscio di marmo spesso: fuori scolpito, dentro ruvido, il bordo della rottura chiaro. V_ nelle coordinate del pezzo."""
    if not len(F): return
    u, inv = np.unique(F, return_inverse=True); F = inv.reshape(F.shape); V_, C, D = V_[u], C[u].copy(), D[u]; N = UM.normali(V_, F); B = UM.bordo(F); b = np.unique(B); n = len(V_)
    rng = np.random.RandomState(n % 997); V_ = V_ + N * spinta; q = V_ - N * thick; q[b] += rng.normal(size=(len(b), 3)) * 0.28
    D = D.copy(); C[b] = ORO.edge if ORO.edge is not None else ORO.col; D[b, 1] = 0.28; D[b, 2] = 1.0      # l'orlo della rottura saldato d'oro
    UM.aggiungi(p, V_, F, C, D, mat); UM.aggiungi(p, q, F[:, ::-1], np.tile(MARMO_D.col, (n, 1)), D, MARMO_D)
    m = p.n - 2 * n; p.f += [(int(m + a), int(m + n + a), int(m + n + c), int(m + c)) for a, c in B]


SEMI = [  # (punto, guscio 0 = resta)
    (V(11, 11, 34), 1), (V(8, 17, 26), 1), (V(10, 4, 9), 2), (V(8, 10, 1), 2), (V(10, -1, 20), 2), (V(4, -19, 42), 3), (V(9, -11, 38), 3), (V(-10, 6, 26), 4), (V(-11, -3, 12), 4), (V(4, -14, 2), 5), (V(7, -9, -5), 5),
    (V(11, -6, 27), 0), (V(-9, -14, 30), 0), (V(-10, 3, -4), 0), (V(0, -16, 16), 0), (V(0, 16, 10), 0), (V(2, 0, -16), 0), (V(0, 4, 52), 0), (V(-7, 15, 42), 0), (V(8, 3, 46), 0), (V(-9, 0, 46), 0), (V(3, 14, -10), 0)]


def torso():
    """Triangoli del busto divisi per guscio: {numero: (V, F, C, D)}."""
    if "torso" not in _c:
        c, s = pelle(); G = s.G; Q = s.V * K - GIU; ok = (G[:, 1] < 0.55) & (Q[:, 2] > -17) & (1 - G[:, 0] - G[:, 1] < 0.93)
        F, Q, C, D = UM.prendi(s.F, ok, Q, s.C, s.D); F, Q, C, D = UM.dividi(*UM.dividi(F, Q, C, D)); C = C.copy(); vene(Q + V(0, 0, 118), C); m = Q[F].mean(1)
        m = m + np.array([[2.4 * noise.noise(Vector(v * 0.19 + V(0, 0, j * 9))) + 1.0 * noise.noise(Vector(v * 0.55 + V(j * 7, 0, 0))) for j in range(3)] for v in m])
        d = np.stack([np.linalg.norm(m - q, axis=1) for q, _ in SEMI], 1).argmin(1); g = np.array([x for _, x in SEMI])[d]; _c["torso"] = {i: (Q, F[g == i], C, D) for i in range(6)}; _c["bvh"] = BVHTree.FromPolygons([Vector(v) for v in Q], [tuple(int(i) for i in f) for f in F])
    return _c["torso"]


def guscio(n):
    p = Pezzo(); crosta(p, *torso()[n], 1.7, spinta=0.10); return p


def corpo():
    """La rovina: quel che resta del busto, dentro la gabbia di luce. Coi gusci addosso si vedono solo le fessure accese."""
    p = Pezzo(); crosta(p, *torso()[0], 1.7); k0 = len(p.v)
    # l'anima NON e' un oggetto: nel gioco e' un alone (particelle e luce). Qui solo qualche filamento che si perde
    rng = np.random.RandomState(5)
    for k in range(9): o = V(rng.uniform(-2, 4), rng.uniform(-8, 8), rng.uniform(-6, 38)); tube(p, LUCE, [o, o + rng.normal(size=3) * 5, o + rng.normal(size=3) * 7 + V(2, 0, 6), o + V(4, 0, 15) + rng.normal(size=3) * 5], 0.34, 0.04, 5, 14)
    for k in range(11): z = -12 + k * 5.6; ball(p, MARMO, (-5.6, 0, z), (3.0, 3.4, 2.1), None, 12, 8); loft(p, MARMO, [V(-7, 0, z), V(-9.6, 0, z - 1.6)], [1.3, 0.5], (0, 1, 0), 7)
    for s in SY:
        for k in range(7):
            z = 41 - k * 4.6; a = 1 - 0.05 * k; P = spline([V(-5.5, s * 2, z + 2), V(-6.5, s * 10.5 * a, z + 1), V(1, s * 14.4 * a, z - 2.5), V(7.4 * a, s * 8.8 * a, z - 6), V(8.6 * a, s * 2.4, z - 6.5)], 26); rotta = s > 0 and k in (2, 4)
            loft(p, MARMO_D, P[:16 if rotta else 26], np.linspace(1.25, 0.85, 16 if rotta else 26), (0, 0, 1), 9)
            tube(p, ORO, [q * V(1.09, 1.05, 1) + V(0.1, 0, 0) for q in P[2:15 if rotta else 24:3]], 0.40, 0.30, 6, 18)
        loft(p, MARMO_D, spline([V(7.6, s * 1.5, 45), V(5.5, s * 10, 47.5), V(-1.5, s * 19, 46)], 16), np.linspace(1.5, 1.2, 16), (0, 0, 1), 9)
    loft(p, MARMO_D, [V(8.6, 0, 44), V(9.6, 0, 34), V(9.0, 0, 22), V(8.0, 0, 16)], [(1.0, 2.6), (1.0, 2.2), (1.0, 2.5), (0.8, 0.6)], (1, 0, 0), 12)
    # le costole stanno sotto la pelle di marmo: quello che la bucava rientra
    bv = _c["bvh"]
    for i in range(k0, len(p.v)):
        q = p.v[i]; n = _fuori(q, [V(-2, 0, -14), V(-2, 0, 46)])
        for j in range(len(q)):
            h = bv.ray_cast(Vector(q[j] + n[j] * 9), Vector(-n[j]), 9 + 2.3)
            if h[0] is not None: q[j] -= n[j] * (9 + 2.3 - h[3])
    # la cintura di ferro
    B = _c["bvh"]
    for z, w, r in ((-9.0, 3.4, 0.9), (-12.6, 1.4, 0.5)):
        A = np.linspace(0, 2 * PI, 48, endpoint=False); Q = np.array([(np.array(on_surface(B, [V(40 * math.cos(a), 40 * math.sin(a), z)], V(-math.cos(a), -math.sin(a), 0), r) or [V(11 * math.cos(a), 16 * math.sin(a), z)])[0]) for a in A]); n = 48
        vs = np.vstack([Q - V(0, 0, w / 2) - Q * V(0.12, 0.12, 0), Q - V(0, 0, w / 2), Q + V(0, 0, w / 2), Q + V(0, 0, w / 2) - Q * V(0.12, 0.12, 0)]); p.add(vs, [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(3) for i in range(n)], FERRO)
        if w > 2:
            for i in range(0, n, 3): ball(p, FERRO, Q[i], 0.85, seg=8, ring=5)
    return p


def _pelle_busto():
    Q = np.array(torso()[0][0]) - COLLO; return BVHTree.FromPolygons([Vector(v) for v in Q], [tuple(int(i) for i in f) for g in range(6) for f in torso()[g][1]])


def velo():
    """Il velo di pietra: stoffa bagnata sul viso, pieghe che cadono sulle spalle. -> (V, F, C, D) dall'attacco della testa."""
    c, s = pelle(); H = s.V * K - GIU - COLLO; f = s.F[(s.G[s.F][:, :, 1] > 0.3).all(1)]; bh = BVHTree.FromPolygons([Vector(v) for v in H], [tuple(int(i) for i in t) for t in f]); cima = H[np.unique(f)][:, 2].max(); C0 = V(0.6, 0, cima - 11)
    nu, nv = 224, 100; q_ = 57 / (nv - 1); R = np.zeros((nv, nu)); D = []
    for j in range(nv):
        jj = j * q_; e = math.radians(90 - 118 * min(1, jj / 36)); z = 0 if jj <= 36 else -(jj - 36) * 0.98
        for i in range(nu):
            a = 2 * PI * i / nu; ee = max(e, math.radians(-28)); d = V(math.cos(ee) * math.cos(a), math.cos(ee) * math.sin(a), math.sin(ee)); h = bh.ray_cast(Vector(C0 + d * 60), Vector(-d), 60) if jj <= 36 else (None,)
            R[j, i] = np.linalg.norm(np.array(h[0]) - C0) if h[0] is not None else (R[j - 1, i] if j else 11)
            D.append((d, z))
    R = R + 0.55
    for _ in range(7): R[1:-1] = R[1:-1] * 0.5 + 0.25 * (R[2:] + R[:-2]); R = R * 0.6 + 0.2 * (np.roll(R, 1, 1) + np.roll(R, -1, 1))
    P = []
    for j in range(nv):
        for i in range(nu):
            d, z = D[j * nu + i]; jj = j * q_; a = 2 * PI * i / nu; cade = max(0, (jj - 22) / 36); viso = math.exp(-(((a + PI) % (2 * PI) - PI) / 0.75) ** 2)
            pg = (0.9 * abs(math.sin(a * 9 + 1.3 * math.sin(a * 2 + jj * 0.05))) ** 0.7 + 0.35 * math.sin(a * 23 + jj * 0.12)) * (0.10 + 1.9 * cade) * (1 - 0.75 * viso * (1 - cade)); r = R[j, i] + pg + (1.8 * cade ** 1.6 + (0.06 * max(0, jj - 36)) ** 1.3 * (1.9 if math.cos(a) < 0.3 else 0.9))
            P.append(C0 + d * r + V(0, 0, z * (1 + 0.10 * math.sin(a * 5)) + (1.6 * math.sin(a * 11) if j == nv - 1 else 0)))
    P = rialza_punti(rialza_punti(np.array(P), bh, C0, 0.45, 4.0), _pelle_busto(), [V(0, 0, -20), V(0, 0, 14)], 1.0, 9.0, 5.0); F = np.array([t for j in range(nv - 1) for i in range(nu) for t in ((j * nu + i, (j + 1) * nu + i, (j + 1) * nu + (i + 1) % nu), (j * nu + i, (j + 1) * nu + (i + 1) % nu, j * nu + (i + 1) % nu))]); F = F[np.array([len(set(t)) == 3 for t in F])]
    if np.dot(UM.normali(P, F)[35 * nu], D[35 * nu][0]) < 0: F = F[:, ::-1]
    C = np.tile(V(0.66, 0.665, 0.66), (len(P), 1)); vene(P * 1.0 + V(3, 0, 80), C); return P, F, C, np.tile([0, 0.36, 0, 0.0], (len(P), 1)).astype(float), H, f, s, cima


def _testa():
    if "testa" not in _c:
        P, F, C, D, H, f, s, cima = velo(); taglio = lambda m: np.array([v[1] + 1.8 * noise.noise(Vector(v * 0.22)) + 0.9 * noise.noise(Vector(v * 0.7)) > 0.6 and v[0] + 2.0 * noise.noise(Vector(v * 0.3 + V(5, 5, 5))) > -1.5 and v[2] > cima - 27 for v in m])
        _c["testa"] = (P, F, C, D, taglio(P[F].mean(1)), H, f, s, taglio(H[f].mean(1)), cima)
    return _c["testa"]


def testa():
    P, F, C, D, k, H, f, s, kh, cima = _testa(); p = Pezzo(); crosta(p, P, F[~k], C, D, 0.7); crosta(p, H, f[~kh], s.C, s.D, 1.2)
    rng = np.random.RandomState(6)
    for k in range(5): o = V(rng.uniform(-3, 3), rng.uniform(1, 5), cima - rng.uniform(8, 18)); tube(p, LUCE, [o, o + rng.normal(size=3) * 3, o + rng.normal(size=3) * 3 + V(1, 1, 5), o + V(2, 2, 11)], 0.28, 0.04, 5, 12)
    # la corona di chiodi sopra il velo
    B = BVHTree.FromPolygons([Vector(v) for v in P], [tuple(int(i) for i in t) for t in F]); A = np.linspace(0, 2 * PI, 40, endpoint=False); Q = np.array([on_surface(B, [V(40 * math.cos(a), 40 * math.sin(a), cima - 5.2 + 0.9 * math.cos(a))], V(-math.cos(a), -math.sin(a), 0), 0.2)[0] for a in A]); ring_tube(p, FERRO, Q, 0.62, 7)
    for i in range(0, 40, 4):
        d = unit(Q[i] * V(1, 1, 0)); L = 7.5 if i % 8 == 0 else 4.0; loft(p, FERRO, [Q[i] - V(0, 0, 0.8), Q[i] + d * 1.2 + V(0, 0, L)], [0.72, 0.08], (0, 1, 0) if abs(d[0]) > 0.5 else (1, 0, 0), 6)
    return p


def guscio_testa():
    P, F, C, D, k, H, f, s, kh, cima = _testa(); p = Pezzo(); crosta(p, P, F[k], C, D, 0.8, spinta=0.05); crosta(p, H, f[kh], s.C, s.D, 1.0); return p


def assi(v, polso=(1, 0, 0.35)):
    z = -unit(v); x = V(*polso); x = unit(x - np.dot(x, z) * z); return np.stack([x, np.cross(z, x), z], 1)


def strati_braccio(aperta):
    """Omero e avambraccio di marmo gia' in posa: [(V, F, C, D, lungo)] con lungo = cm dalla spalla."""
    c, s = pelle(0.18 if aperta else 0.45); d1 = unit(V(-0.16, 0.93, -0.30)); g = d1 * L1; d2 = unit(V(0.80, 0.56, 0.14 if aperta else 0.24)); out = []
    for nome, R, o, l0 in (("braccio", assi(d1), V(0, 0, 0), 0.0), ("avambraccio", assi(d2, (0, -1, 0.3) if aperta else (0, -1, -0.1)), g, L1)):
        R0, o0 = UM.telaio(nome, c); Q = (s.V - o0) @ R0; dx = s.V[:, 1] > 0; t = dx & ((s.G[:, 2] + s.G[:, 3] > 0.3) & (Q[:, 2] > -UM.L1 - 1.0) & (Q[:, 2] < 9) if nome == "braccio" else (s.G[:, 3] + s.G[:, 2] > 0.5) & (Q[:, 2] < 1.5))
        F, Q, C, D = UM.prendi(s.F, t, Q, s.C, s.D); F, Q, C, D = UM.dividi(F, Q, C, D); C = C.copy(); vene(Q + V(0, 9, 40), C); out.append(((Q * K) @ R.T + o, F, C, D, l0 - Q[:, 2] * K))
    return out, g, d1, d2


def ferro_gomito(p, g, d1, d2):
    ball(p, MARMO, g, (4.7, 4.7, 4.7), None, 16, 10)
    for o, d, r in ((g + d2 * 26.5, d2, 3.9), (g + d2 * 23.6, d2, 4.4)): loft(p, FERRO, [o - d * 1.1, o + d * 1.1], [r, r * 0.95], (0, 0, 1), 22)


def braccio(aperta=False):
    p = Pezzo(); S, g, d1, d2 = strati_braccio(aperta)
    for V_, F, C, D, l in S: UM.aggiungi(p, V_, F, C, D, MARMO)
    B = p.bvh(); ball(p, MARMO, (0, 0, 0), (6.6, 6.0, 6.6), None, 18, 12); ferro_gomito(p, g, d1, d2)
    vein(p, LUCE, B, [d1 * q + V(0, 0, 50) for q in (6, 13, 21, 28)], V(0, 0, -1), 0.24, 16, 0.8, 5); vein(p, LUCE, B, [g + d2 * q + V(0, 0, 50) for q in (6, 12, 20)], V(0, 0, -1), 0.22, 12, 0.7, 6); return p


def braccio_rotto():
    """Il braccio alto spezzato: un moncone, poi schegge che galleggiano attorno a un filo di luce, la mano intera."""
    p = Pezzo(); S, g, d1, d2 = strati_braccio(False); rng = np.random.RandomState(8); ball(p, MARMO, (0, 0, 0), (6.6, 6.0, 6.6), None, 18, 12)
    for V_, F, C, D, l in S:
        lf = l[F].mean(1) + np.array([2.2 * noise.noise(Vector(v * 0.35)) for v in V_[F].mean(1)])
        for a, b in ((-20, 11), (13, 21), (23, 32), (33, 41), (43, 52), (53, 99)):
            k = (lf > a) & (lf < b)
            if k.sum() < 6: continue
            q = V_.copy(); o = q[np.unique(F[k])].mean(0)
            if a > 0: q = (q - o) @ rot(*(rng.normal(size=3) * (13 if b < 60 else 5))).T * (0.88 if b < 60 else 0.98) + o + rng.normal(size=3) * (1.9 if b < 60 else 0.8)
            crosta(p, q, F[k], C, D, 1.6)
    tube(p, LUCE, [V(0, 0, 0), d1 * 16 + V(0.6, 0, 0.8), g + V(-0.5, 0, 0), g + d2 * 14 + V(0, 0, 0.7), g + d2 * 27], 0.75, 0.55, 7, 26)
    for k in range(14): o = (d1 * rng.uniform(10, L1) if k % 2 else g + d2 * rng.uniform(0, 22)) + rng.normal(size=3) * 5.5; box(p, MARMO, o, rng.uniform(0.9, 2.6, 3), rot(*rng.uniform(0, 180, 3)), 0.3)
    return p


def schiarisci(p, k, base):
    """Le piume diventano bianco avorio: il ferro resta scuro."""
    for i, (a, b, m) in enumerate(p.mats):
        if m is not FERRO: l = p.c[i].mean(1, keepdims=True); p.c[i] = np.clip(l * V(1.62, 1.60, 1.55) * k + base, 0, 0.86)
    return p


def ala(quale):
    q = schiarisci(SE.ala(quale == 0), (1.0, 0.92, 0.80)[quale], 0.015); a = math.radians((13, 2, -46)[quale]); c, s = math.cos(a), math.sin(a); p = Pezzo(); p.join(q, np.array([[1, 0, 0], [0, c, -s], [0, s, c]]) * (0.80, 0.70, 0.62)[quale]); return p


def ala_ossa():
    """L'ala alta spolpata: le ossa di marmo, le stecche, poche piume rotte e un filo di luce."""
    p = Pezzo(); P = spline([V(0, 0, 0), V(-6, 20, 22), V(-10, 42, 48), V(-13, 72, 66), V(-15, 100, 70)], 60) * 0.80; a = math.radians(13); c, s = math.cos(a), math.sin(a); P = P @ np.array([[1, 0, 0], [0, c, -s], [0, s, c]]).T; rng = np.random.RandomState(4)
    loft(p, MARMO, P[::2], [3.4 - 0.06 * i + 0.9 * math.exp(-((i % 10) / 1.6) ** 2) for i in range(30)], (1, 0, 0), 12); tube(p, LUCE, [q + V(2.6, 0, -1.2) for q in P[::6]], 0.45, 0.3, 6, 26)
    for k in range(11):
        u = 0.10 + 0.088 * k; o = P[int(u * 59)]; g = math.radians(-46 + 80 * u); L = 84 * (0.42 + 0.58 * math.sin(min(1, u * 1.1) * PI * 0.5)) * (1 if k % 3 else rng.uniform(0.35, 0.6)); d = unit(V(-0.10, math.cos(g), math.sin(g))); e = V(0, -d[2], d[1])
        loft(p, MARMO, spline([o, o + d * L * 0.5 - e * 3, o + d * L], 14), np.linspace(1.3, 0.25, 14), (1, 0, 0), 7)
        if k % 4 == 1: w = Pezzo(); SE.piuma(w, o + d * L * 0.35, o + d * L * rng.uniform(0.9, 1.1), 9, V(1, 0.1, 0.1), 60 + k, 0.7, 14); schiarisci(w, 1.0, 0.015); p.join(w)
    return p


def veste():
    """La veste lunga di stoffa chiara che in fondo si perde in piume."""
    p = Pezzo(); rng = np.random.RandomState(21); B = (torso(), _c["bvh"])[1]
    for giro, (num, L, off, m, fz0) in enumerate(((12, 104, 0.6, (0.30, 0.305, 0.31), 0), (13, 92, 1.8, (0.42, 0.42, 0.415), 1.3), (10, 60, 3.0, (0.52, 0.515, 0.50), 2.1))):
        for k in range(num):
            a = 2 * PI * (k + 0.35 * giro + rng.normal() * 0.10) / num; l = L * rng.uniform(0.80, 1.06); w = 2 * PI / num * rng.uniform(0.95, 1.30); fz = rng.uniform(0, 6); nu, nv = 13, 26; vs = []; cs = []; nu, nv = 21, 40
            for j in range(nv):
                v = j / (nv - 1); fine = 1 - 0.90 * max(0, (v - 0.60) / 0.40) ** 1.5
                for i in range(nu):
                    q = i / (nu - 1) - 0.5; b = a + q * w * fine * (1.05 - 0.30 * v) + 0.16 * math.sin(v * 3.4 + fz) * v; pg = math.sin(i * 0.93 + fz) * (0.5 + 2.6 * v) + math.sin(i * 2.0 + v * 5) * 0.5
                    ax, ay = 11.2 + off + 9.0 * v ** 0.9, 15.6 + off + 7.0 * v ** 0.9; vs.append(V((ax + pg) * math.cos(b) - 13 * v ** 2.2, (ay + pg) * math.sin(b), -9 - l * v)); cs.append(V(*m) * (0.72 + 0.30 * (0.5 + 0.5 * math.sin(i * 0.93 + fz))) * (1 - 0.25 * v))
            vs = np.array(vs); F = np.array([t for j in range(nv - 1) for i in range(nu - 1) for t in ((j * nu + i, (j + 1) * nu + i, (j + 1) * nu + i + 1), (j * nu + i, (j + 1) * nu + i + 1, j * nu + i + 1))])
            if np.dot(UM.normali(vs, F)[nu * 8 + 10], V(math.cos(a), math.sin(a), 0)) < 0: F = F[:, ::-1]
            St = Mat(m, 0.86, 0.0, edge=tuple(min(0.8, x * 1.5) for x in m), var=0.2); crosta(p, vs, F, np.array(cs), np.tile([0, 0.86, 0, 0.0], (len(vs), 1)).astype(float), 0.5, St)
            if giro < 2:
                for j in range(3): o = vs[(nv - 6 - j * 5) * nu + 10]; d = unit(vs[(nv - 1) * nu + 10] - vs[(nv - 8) * nu + 10]) + V(-0.10, rng.normal() * 0.22, 0); f = Pezzo(); SE.piuma(f, o, o + unit(d) * rng.uniform(13, 24), 5.0, V(math.cos(a), math.sin(a), 0.1), 300 * giro + 10 * k + j, 0.8 - 0.1 * j, 11); schiarisci(f, 0.95, 0.01); p.join(f)
    return rialza(p, [corpo()], [V(0, 0, -110), V(0, 0, 0)], 0.3, 7.0, 6.0)


def aureola(): q = SE.aureola(36.0, 9.0, 3.2); return schiarisci_marmo(q)


def schiarisci_marmo(p):
    for i, (a, b, m) in enumerate(p.mats):
        if m in (SE.MARMO, SE.MARMO_S): p.c[i] = p.c[i] * 1.18
    return p


def giro(g, yaw=0): a = math.radians(g); c, s = math.cos(a), math.sin(a); return rot(0, yaw) @ np.array([[1, 0, 0], [0, c, -s], [0, s, c]])


POSA = ((38, -14), (-20, -6))      # quanto sono alzate e portate avanti le braccia (alte, basse)


def tutto(danno=0):
    p = Pezzo(); p.join(corpo()); p.join(veste()); p.join(aureola(), None, AUREOLA); p.join(testa(), None, COLLO)
    if not danno:
        for n in range(1, 6): p.join(guscio(n))
        p.join(guscio_testa(), None, COLLO)
    W = [ala(i) for i in range(3)]; b = (braccio(), braccio(True))
    for s in SY:
        S = V(1, s, 1); f = (lambda q: q) if s > 0 else mirror
        for i in range(3): p.join(f(ala_ossa() if danno and i == 0 and s > 0 else W[i]), None, ALI[i][0] * S)
        for i in range(2): q = Pezzo(); q.join(braccio_rotto() if danno and i == 0 and s > 0 else b[i], giro(*POSA[i]), SPALLE[i]); p.join(f(q))
    return p


M = lambda f: (lambda: mirror(f()))
PEZZI = {"S_Corpo": (corpo, 17000), "S_Testa": (testa, 12000), "S_GuscioTesta": (guscio_testa, 5000), "S_Veste": (veste, 20000), "S_Aureola": (aureola, 14000), "S_Braccio": (braccio, 7000), "S_BraccioS": (M(braccio), 7000), "S_BraccioAperto": (lambda: braccio(True), 7000),
         "S_BraccioApertoS": (M(lambda: braccio(True)), 7000), "S_BraccioRotto": (braccio_rotto, 6000), "S_BraccioRottoS": (M(braccio_rotto), 6000), "S_AlaD": (lambda: ala(0), 12000), "S_AlaS": (M(lambda: ala(0)), 12000), "S_AlaBassaD": (lambda: ala(1), 9000), "S_AlaBassaS": (M(lambda: ala(1)), 9000),
         "S_AlaGiuD": (lambda: ala(2), 8000), "S_AlaGiuS": (M(lambda: ala(2)), 8000), "S_AlaOssaD": (ala_ossa, 5000), "S_AlaOssaS": (M(ala_ossa), 5000)}
for _n in range(1, 6): PEZZI["S_Guscio%d" % _n] = ((lambda n: (lambda: guscio(n)))(_n), 4500)


def _corpo_folla(danno):
    p = Pezzo(); p.join(corpo()); p.join(testa(), None, COLLO)
    if not danno:
        for n in range(1, 6): p.join(guscio(n))
        p.join(guscio_testa(), None, COLLO)
    return p


ALI_F, BRA_F = V(-12, 7, 26), V(-2, 20, 34)      # i perni delle ali e delle braccia della folla


def _ali_folla(danno):
    p = Pezzo()
    for i in range(3): p.join(ala_ossa() if danno and i == 0 else ala(i), None, ALI[i][0] - ALI_F)
    return p


def _braccia_folla(danno):
    p = Pezzo()
    for i in range(2): p.join(braccio_rotto() if danno and i == 0 else braccio(bool(i)), giro(*POSA[i]), SPALLE[i] - BRA_F)
    return p


# per la folla: SF_ intero, SR_ rotto
for _d, _s in ((0, "SF_"), (1, "SR_")):
    PEZZI[_s + "Corpo"] = ((lambda d: (lambda: _corpo_folla(d)))(_d), 20000 if _d == 0 else 17000); PEZZI[_s + "AliD"] = ((lambda d: (lambda: _ali_folla(d)))(_d), 13000); PEZZI[_s + "BracciaD"] = ((lambda d: (lambda: _braccia_folla(d)))(_d), 8000)
PEZZI["SF_AliS"] = (M(lambda: _ali_folla(0)), 13000); PEZZI["SF_BracciaS"] = (M(lambda: _braccia_folla(0)), 8000)


def alone(danno):
    """Solo per le foto: l'anima, un alone bianco e oro senza bordi. Tante velature morbide rivolte alla camera, come le particelle additive del gioco."""
    def mat(nome, col, forza):
        m = bpy.data.materials.new(nome); m.use_nodes = True; m.blend_method = "BLEND"; m.shadow_method = "NONE"; nt = m.node_tree; nt.nodes.clear(); N = nt.nodes.new; Lk = nt.links.new
        out = N("ShaderNodeOutputMaterial"); tc = N("ShaderNodeTexCoord"); g = N("ShaderNodeTexGradient"); g.gradient_type = "SPHERICAL"; Lk(tc.outputs["Object"], g.inputs[0]); pw = N("ShaderNodeMath"); pw.operation = "POWER"; pw.inputs[1].default_value = 1.8; Lk(g.outputs["Fac"], pw.inputs[0])
        st = N("ShaderNodeMath"); st.operation = "MULTIPLY"; st.inputs[1].default_value = forza; Lk(pw.outputs[0], st.inputs[0]); em = N("ShaderNodeEmission"); em.inputs[0].default_value = (*col, 1); Lk(st.outputs[0], em.inputs[1]); tr = N("ShaderNodeBsdfTransparent"); ad = N("ShaderNodeAddShader"); Lk(em.outputs[0], ad.inputs[0]); Lk(tr.outputs[0], ad.inputs[1]); Lk(ad.outputs[0], out.inputs[0]); return m
    oro, bianco = mat("AloneOro", (1.0, 0.52, 0.13), 0.20 if danno else 0.12), mat("AloneBianco", (1.0, 0.93, 0.80), 0.15 if danno else 0.09); rng = np.random.RandomState(12); u = 0.01; T_ = COLLO + V(0, 0, 15); ya = math.radians(18); d = V(math.cos(ya), math.sin(ya), 0)
    # (centro, quanto e' sparso, grandezza, quante)
    B = [(V(-16, 0, 62), 16, 46, 10), (V(4, 0, 22), 9, 24, 10)]
    if danno: B += [(V(8, 2, 28), 9, 26, 22), (V(8, 0, 8), 8, 18, 10), (T_ + V(8, 3, 2), 6, 17, 14), (T_ + V(4, 8, 16), 9, 20, 9), (V(6, 34, 44), 12, 16, 9), (V(8, 14, 46), 12, 24, 10)]
    for c, sp, r, n in B:
        for k in range(n):
            q = c + rng.normal(size=3) * sp * V(0.35, 0.8, 1.0) + d * rng.uniform(0, 8); rr = r * rng.uniform(0.45, 1.25); bpy.ops.mesh.primitive_plane_add(size=2, location=tuple(q * u * V(1, -1, 1)), rotation=(0, math.radians(90), ya)); o = bpy.context.object
            o.scale = (rr * u * rng.uniform(0.7, 1.3), rr * u, 1); o.data.materials.append(bianco if k % 2 else oro)


# per i soldati vicini: pezzo e guscio in un modello solo finche' nessuno lo colpisce (meta' dei pezzi da muovere)
def _intero():
    p = Pezzo(); p.join(corpo()); p.join(veste())
    for n in (1, 2, 4, 5): p.join(guscio(n))
    return p


def _testa_intera():
    p = Pezzo(); p.join(testa()); p.join(guscio_testa())
    return p


PEZZI["S_InteroCorpo"] = (_intero, 48000); PEZZI["S_InteroTesta"] = (_testa_intera, 16000); PEZZI["S_CorpoVeste"] = (lambda: (lambda p: (p.join(corpo()), p.join(veste()), p)[2])(Pezzo()), 34000)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    for t, danno in (("foto", 0), ("rotto", 1)):
        if t not in nomi: continue
        clear(); p = tutto(danno); finish(p, 5, ao_dist=25.0, salto=5); o = IB.to_obj(p, t); o.data.materials.append(IB.mat_foto()); alone(danno)
        for n, look, dist, yaw, pitch in (("intero", (0, 0, 4), 500, 14, 2), ("busto", (0, 0, 44), 210, 22, 4)):
            IB.photo(os.path.abspath(os.path.join(a[1], "Statua_%s_%s.png" % (t, n))), look, dist, yaw=yaw, pitch=pitch, size=(800, 760), lens=50, sky=(0.12, 0.13, 0.15), samples=12)
        nomi = [n for n in nomi if n != t]
        if not nomi: return
    for n in nomi:
        clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 8, ao_dist=20.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri); print("STATUA", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

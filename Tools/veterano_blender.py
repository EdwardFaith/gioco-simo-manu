# EYE IN THE SKY - (Claude di Simo) IL CYBORG DEI SEGUACI, seconda versione, scelta da Simo: intero e' A (il veterano: lastre curve, cappuccio, cappotto),
# colpito diventa B (l'esperimento: muscoli artificiali, pistoni, spina di ferro, tubi nella pelle); un altro colpo sul pezzo scoperto e l'arto si perde.
# Il corpo e' quello umano di umani_blender (stesse origini di R_* e I_*). Destra di metallo, sinistra di carne.
#   I_Busto  I_GuscioPetto  I_GuscioSchiena  I_Cappotto       I_Testa  I_GuscioTesta
#   I_Braccio[S] I_Avambraccio[S] I_Coscia[S] I_Stinco[S], ognuno col suo I_Guscio...     I_AlaD/S (i reattori sottili)   I_Braccia (per la folla)
# Uso: blender -b --factory-startup --python Tools/veterano_blender.py -- <cartella fbx> [cartella foto] [nomi... | foto | rotto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import incursore_blender as IN
import umani_blender as UM
from modelli_lib import *
from mathutils import noise
from incursore_blender import carne, fetta, innesto, pistone, giunto, cavo, occhio, FERRO, FERRO_S, CROMO, CUOIO, CUOIO_S, GOMMA, OTTONE, LENTE, SPIA, BRACE, CICA

ROSSO = Mat((0.270, 0.058, 0.040), 0.42, 0.40, var=0.35, groove=0.6)
ROSSO_S = Mat((0.135, 0.034, 0.026), 0.50, 0.40, var=0.35, groove=0.6)
ACCIAIO = Mat((0.20, 0.21, 0.222), 0.36, 0.85, var=0.3, groove=0.6)
NUDO = V(0.42, 0.43, 0.45)
FIBRA = Mat((0.115, 0.050, 0.048), 0.40, 0.05, edge=(0.25, 0.12, 0.11), var=0.35, groove=0.9)
FIBRA_S = Mat((0.055, 0.042, 0.046), 0.45, 0.10, edge=(0.15, 0.12, 0.13), var=0.3, groove=0.9)
PELLE_G = Mat((0.118, 0.070, 0.044), 0.36, 0.0, var=0.30, groove=0.7)          # il giaccone: cuoio lucido, color tabacco scuro
PELLE_B = Mat((0.082, 0.050, 0.034), 0.44, 0.0, var=0.30, groove=0.7)          # bavero, polsini, tasche
LOGORO = V(0.33, 0.215, 0.140)                                                  # dove la pelle e' consumata
SUOLA = Mat((0.030, 0.029, 0.030), 0.85, 0.0, var=0.2)
SY = (-1, 1)


def senza_denti(F, giri=6):
    """Toglie i triangoli che sporgono dal contorno (due lati liberi) e i pezzetti attaccati per una punta sola."""
    for _ in range(giri):
        E = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1); _x, inv, c = np.unique(E, axis=0, return_inverse=True, return_counts=True); lib = (c[inv.reshape(-1)] == 1).reshape(3, -1).sum(0); B = UM.bordo(F); g = np.bincount(B.ravel(), minlength=F.max() + 1); via = (lib >= 2) | ((g[F] > 2).any(1) & (lib >= 1))
        if not via.any(): break
        F = F[~via]
        if not len(F): break
    return F


def lisciabordo(P, F, giri=9):
    """Il contorno della lastra: tagliato netto invece che a denti di sega."""
    E = UM.bordo(F); n = len(P); P = P.copy(); g = np.zeros(n); np.add.at(g, E.ravel(), 1); b = np.where(g == 2)[0]
    for _ in range(giri):
        S = np.zeros((n, 3)); np.add.at(S, E[:, 0], P[E[:, 1]]); np.add.at(S, E[:, 1], P[E[:, 0]]); P[b] = P[b] * 0.4 + S[b] / 2 * 0.6
    return P, np.unique(E)


_BASI = {}


def _base(pezzo):
    """La pelle liscia di quel pezzo, gia' fitta e nelle sue coordinate (si calcola una volta sola)."""
    if pezzo not in _BASI:
        st = carne()["ferro"]
        if "P" not in _BASI: P = UM.liscia(st.V, st.F, 0.5, 5); _BASI["P"] = (P, UM.normali(P, st.F))
        P, N = _BASI["P"]
        if pezzo == "stinco": P = UM.liscia(P, st.F, 0.6, 45); N = UM.normali(P, st.F)      # stivali, non piedi nudi: le dita spariscono
        R, o = UM.telaio(pezzo); G = st.G; dx = st.V[:, 1] > 0
        peso = {"busto": (1 - G[:, 0] - G[:, 1] < 0.93) & (G[:, 1] < 0.6), "testa": G[:, 1] > 0.02, "braccio": dx & (G[:, 2] + G[:, 3] > 0.22), "avambraccio": dx & (G[:, 3] + G[:, 2] > 0.5), "coscia": dx & (G[:, 4] + G[:, 5] > 0.30), "stinco": dx & (st.V[:, 2] < 56) & (np.abs(st.V[:, 1]) < 24) & (G[:, 2] + G[:, 3] < 0.3)}[pezzo]
        F, Q, N = UM.prendi(st.F[peso[st.F].all(1)], np.ones(len(P), bool), (P - o) @ R, N @ R); _BASI[pezzo] = UM.dividi(*((F, Q, N) if pezzo in ("testa", "stinco") else UM.dividi(F, Q, N)))      # testa e piedi sono gia' fitti
    return _BASI[pezzo]


def lastra(p, pezzo, tieni, piu=1.6, mat=ROSSO, spess=1.1, bulloni=0.0, seme=1, usura=1.0, pieghe=0.0, rigo=None, pelle=False):
    """Una lastra curva che segue il corpo: liscia, spessa, l'orlo consumato fino al metallo, graffi, bulloni."""
    F, Q, N = _base(pezzo); Q = Q + N * piu; F = senza_denti(F[tieni(Q[F].mean(1), N[F].mean(1))])
    if not len(F): print("VUOTA", pezzo); return None
    F, Q = UM.prendi(F, np.ones(len(Q), bool), Q); Q, b = lisciabordo(Q, F); N = UM.normali(Q, F); n = len(Q); m = np.zeros(n); m[b] = 1; vic = m.copy()[:, None]
    for _ in range(5): vic = np.maximum(vic, UM.liscia(vic, F, 0.9, 1) * 0.97)
    vic = np.clip(vic[:, 0], 0, 1)
    if pieghe: Q = Q + N * np.array([pieghe * (noise.noise(Vector(v * V(0.20, 0.20, 0.42) + V(seme, 0, 0))) + 0.6 * abs(noise.noise(Vector(v * V(0.4, 0.4, 0.9) + V(0, seme, 0))))) for v in Q])[:, None]
    Q = Q - N * (0.55 * m)[:, None]; C = np.tile(mat.col, (n, 1)); D = np.tile([0, mat.rough, mat.metal, 0.0], (n, 1)).astype(float)
    if usura:
        g = np.array([max(0, 1 - abs(noise.noise(Vector((v[0] * 0.30 + v[2] * 0.22 + seme * 3, v[1] * 0.30 - v[2] * 0.10, v[2] * 0.05)))) / 0.018) * (noise.noise(Vector(v * 0.10 + V(seme, 7, 0))) > 0.05) for v in Q]); s = np.array([noise.noise(Vector(v * 0.75 + V(0, seme, 0))) for v in Q])
        w = np.clip(np.clip((vic - 0.35 + 0.55 * s) * 2.6, 0, 1) + 0.8 * g, 0, 1) * usura; C = C * (1 - w[:, None]) + (LOGORO if pelle else NUDO) * w[:, None]
        if not pelle: D[:, 1] = D[:, 1] * (1 - w) + 0.30 * w; D[:, 2] = D[:, 2] * (1 - w) + 0.9 * w
    if pelle and pieghe: h = np.array([noise.noise(Vector(v * V(0.20, 0.20, 0.42) + V(seme, 0, 0))) for v in Q]); C = C * (1 + 0.55 * h)[:, None]
    if rigo is not None: k = np.exp(-(rigo(Q) / 0.16) ** 2); Q = Q - N * (0.30 * k)[:, None]; C = C * (1 - 0.75 * k)[:, None]
    UM.aggiungi(p, Q, F, C, D, mat); q = Q - N * spess; UM.aggiungi(p, q, F[:, ::-1], np.tile(FERRO_S.col, (n, 1)), D, FERRO_S); a = p.n - 2 * n; p.f += [(int(a + x), int(a + n + x), int(a + n + y), int(a + y)) for x, y in UM.bordo(F)]
    if bulloni:
        k = np.where((vic > 0.30) & (vic < 0.62))[0]; np.random.RandomState(seme).shuffle(k); presi = []
        for i in k:
            if all(np.linalg.norm(Q[i] - Q[j]) > bulloni for j in presi): presi.append(i); cyl(p, FERRO, Q[i] - N[i] * 0.1, Q[i] + N[i] * 0.42, 0.52, 0.40, 6)
    return Q


def muscolo(p, a, b, r, num=9, giro=0.5, mat=FIBRA, pancia=0.42, seme=0):
    """Un fascio di fibre artificiali: tendini di metallo alle punte, la pancia gonfia, i fili che si attorcigliano appena."""
    a, b = V(*a), V(*b); d = unit(b - a); e = unit(np.cross(d, V(0.3, 1, 0.1))); f = np.cross(d, e); u = np.linspace(0, 1, 16); R = r * (0.30 + 0.70 * np.sin(PI * u ** (math.log(0.5) / math.log(pancia))) ** 0.8)
    loft(p, FIBRA_S, [a + (b - a) * q for q in u], R * 0.80, e, 12)
    for k in range(num):
        t = 2 * PI * k / num + seme; loft(p, mat if (k + seme) % 3 else FIBRA_S, [a + (b - a) * q + (e * math.cos(t + giro * q) + f * math.sin(t + giro * q)) * h * 0.78 for q, h in zip(u, R)], R * (2.35 / num) * 1.12, d + e * 0.01, 7)
    for c, s in ((a, 1), (b, -1)): cyl(p, CROMO, c, c + d * s * 2.4, r * 0.36, r * 0.42, 12)


def busto():
    """L'esperimento: torso di carne pallida, lo sterno aperto con le stecche, l'occhio, le prese coi tubi, la spina."""
    p = Pezzo(); K = carne(); b = fetta(p, K["pelle"], "busto", lambda v: (v[:, 2] > 97) & ~((np.abs(v[:, 1]) < 3.4 + 0.8 * np.sin(v[:, 2] * 0.5)) & (v[:, 0] > 0) & (v[:, 2] > 119) & (v[:, 2] < 145)) & ~((np.abs(v[:, 1]) < 3.6) & (v[:, 0] < -4) & (v[:, 2] < 147)))
    S = lambda y, z, piu=0.0, dietro=False: np.array(on_surface(b, [V(-50 if dietro else 50, y, z)], V(1 if dietro else -1, 0, 0), piu)[0])
    loft(p, FERRO_S, [V(-2, 0, 21), V(-1, 0, 34), V(-1, 0, 50)], [(9.2, 6.0), (10.0, 6.4), (7.0, 5.4)], (1, 0, 0), 18)
    for k in range(6):
        z = 25 + k * 4.2; tube(p, CROMO, [V(6.5, -5.6, z + 1), V(10.2 - 0.25 * abs(k - 3), 0, z - 0.6), V(6.5, 5.6, z + 1)], 0.95, 0.95, 8, 14)
    for s in SY:
        z = np.linspace(24.2, 48.3, 13); q = [np.array((on_surface(b, [V(50, s * (4.1 + 0.8 * math.sin((x + 96) * 0.5)), x)], V(-1, 0, 0), 0.15) or [V(9, s * 4.5, x)])[0]) for x in z]; innesto(p, q, r=0.42)
    occhio(p, (8.8, 0, 37.5), 3.7)
    for k in range(13): z = 6 + k * 3.75; o = V(-11.6 + 0.045 * (k - 6) ** 2, 0, z); box(p, ACCIAIO if k % 2 else FERRO, o, (4.0, 5.4 - 0.1 * k, 2.7), bev=0.3); loft(p, CROMO, [o, o + V(-4.2, 0, -1.4)], [1.3, 0.35], (0, 1, 0), 8)
    for s in SY:
        tube(p, GOMMA, [V(-9.5, s * 3.6, 8), V(-11, s * 4.0, 26), V(-9, s * 3.6, 50)], 0.8, 0.8, 8, 34, 26, 0.22)
        for y, z in ((8.6, 40.5), (6.2, 17.5)):
            o = S(s * y, z); n = unit(V(1, s * 0.35, 0)); cyl(p, FERRO, o - n * 0.8, o + n * 1.0, 1.9, 1.6, 16); cyl(p, SPIA, o + n * 0.95, o + n * 1.1, 0.7, None, 10); ring_tube(p, CICA, np.array([S(s * y + 2.4 * math.cos(a), z + 2.4 * math.sin(a), 0.05) for a in np.linspace(0, 2 * PI, 18, endpoint=False)]), 0.45, 6)
        cavo(p, [S(s * 8.6, 40.5) + V(0.6, 0, 0), S(s * 12.0, 35, 0.7), S(s * 11.5, 25, 0.7), S(s * 6.2, 17.5) + V(0.6, 0, 0)], 0.75, GOMMA, 18)
        vein(p, CICA, b, [V(50, s * 11, 47), V(50, s * 7, 44.5), V(50, s * 5.5, 46.5)], V(-1, 0, 0), 0.32, 12, 0.3, 91 + s); giunto(p, (-2.2, s * 17.4, 50), 4.4, 4.0); giunto(p, (2.7, s * 11.1, 1.6), 4.8, 4.6)
    vein(p, CICA, b, [V(50, -9, 29), V(50, -7, 25), V(50, -9.5, 21)], V(-1, 0, 0), 0.32, 12, 0.3, 95)
    strap = lambda q: np.array([2.2 * noise.noise(Vector(v * 0.23)) + 1.1 * noise.noise(Vector(v * 0.7)) for v in q])
    lastra(p, "busto", lambda q, n: (lambda k: (q[:, 2] > 9) & (((q[:, 2] < 22 + 3 * k) & ~((np.abs(np.abs(q[:, 1]) - 6.2) < 3.0) & (np.abs(q[:, 2] - 17.5) < 3.4) & (n[:, 0] > 0))) | ((n[:, 0] < 0.1) & (np.abs(q[:, 1]) > 4.2) & (q[:, 2] < 49 + k)) | ((np.abs(q[:, 1]) > 11.5 + 0.9 * k) & (q[:, 2] < 44 + 2 * k)) | ((np.abs(q[:, 1] + 9.5) < 2.4 + 0.5 * k) & (q[:, 2] > 43.5))))(strap(q)), 0.45, CUOIO, 0.35, 0, 101, usura=0.0, pieghe=0.45)
    box(p, FERRO_S, (0, 0, 1.5), (13, 16, 9), bev=0.3); fetta(p, IN_veste(), "busto", lambda v: v[:, 2] < 105)
    lastra(p, "busto", lambda q, n: (q[:, 2] > 5.6) & (q[:, 2] < 10.2), 1.0, CUOIO_S, 0.8, usura=0); box(p, OTTONE, (11.6, 0, 7.9), (1.6, 5.2, 4.4), bev=0.25); box(p, FERRO_S, (12.3, 0, 7.9), (1.2, 2.6, 2.0), bev=0.3)
    for y in (-10.5, -6.3, 6.3, 10.5): box(p, CUOIO, (11.0 - abs(y) * 0.22, y, 5.2), (3.4, 3.8, 6.4), rot(0, y * 2.6), 0.3)
    return p


_v = {}


def IN_veste():
    """I pantaloni di cuoio (tutte e due le gambe e il bacino)."""
    if "v" not in _v: K = carne(); c = K["c"]; g = c.G; k = (g[:, 2] + g[:, 3] < 0.3) & (c.V[:, 2] > 30) & (c.V[:, 2] < 107); _v["v"] = UM.veste(c, k, 0.8, CUOIO, piega=0.9, busto=False)
    return _v["v"]


def numero(p, Q, testo="07"):
    """Il numero di matricola dipinto sul petto."""
    B = p.bvh(); SEG = {"0": [(0, 0), (1, 0), (1, 2), (0, 2), (0, 0)], "7": [(0, 2), (1, 2), (0.35, 0)]}
    for i, c in enumerate(testo):
        L = SEG[c]; K = [V(50, 9.6 + 3.0 * (1 - i) + 1.9 * (1 - x), 39.6 + 1.9 * y) for x, y in L]; P = []
        for a, b in zip(K[:-1], K[1:]): P += [a + (b - a) * t for t in np.linspace(0, 1, 6)]
        S = on_surface(B, P, V(-1, 0, 0), 0.03); tube(p, Mat((0.62, 0.55, 0.48), 0.7, 0.0, var=0.3), [q for q in S if q is not None], 0.26, 0.26, 5, 30)


def _apertura(z):
    """Quanto e' aperto davanti il giaccone (mezza larghezza) a quell'altezza: chiuso in vita, a V fino al collo; l'occhio resta fuori."""
    return np.interp(z, [8, 22, 30, 37.5, 45, 53], [0.4, 0.8, 3.2, 5.6, 6.2, 7.5])


def guscio_petto():
    """Il giaccone di pelle: davanti e dietro, bavero, cerniera, cuciture, tasche, la cinghia con la fibbia e una sola piastra rossa."""
    p = Pezzo(); dav = lambda n: n[:, 0] > 0.0; cuci = lambda Q: np.minimum(np.abs(np.abs(Q[:, 1]) - 11.0 - 0.05 * (Q[:, 2] - 30)), np.abs(Q[:, 2] - 43.0 + 0.12 * np.abs(Q[:, 1])))
    lastra(p, "busto", lambda q, n: (q[:, 2] > 7.5) & (q[:, 2] < 54) & ((np.abs(q[:, 1]) > _apertura(q[:, 2])) | (n[:, 0] < 0)), 1.7, PELLE_G, 0.9, 0, 3, usura=0.8, pieghe=0.55, rigo=cuci, pelle=True); B = p.bvh()
    S = lambda y, z, piu: (on_surface(B, [V(50, y, z)], V(-1, 0, 0), piu) or [None])[0]
    lastra(p, "busto", lambda q, n: dav(n) & (q[:, 2] > 27) & (q[:, 2] < 53.5) & (np.abs(q[:, 1]) > _apertura(q[:, 2]) + 0.2) & (np.abs(q[:, 1]) < _apertura(q[:, 2]) + 0.2 + np.interp(q[:, 2], [27, 40, 47, 49, 53.5], [0.6, 4.2, 6.4, 3.6, 4.6])), 2.7, PELLE_B, 0.8, 0, 4, usura=0.9, pieghe=0.15, pelle=True)      # il bavero
    for s in SY:
        K = [S(s * (_apertura(z) + 0.7), z, 0.12) for z in np.linspace(9, 34, 34)]; K = [q for q in K if q is not None]; tube(p, FERRO, K, 0.24, 0.24, 6, 60)      # la cerniera coi dentini
        for q in K[::1]: box(p, CROMO, q + V(0.15, -s * 0.28, 0), (0.42, 0.5, 0.34), bev=0.3)
        for z, n_ in ((13.8, 0), (36.0, 1)):                              # le tasche con la patta e il bottone
            if n_ and s > 0: continue
            lastra(p, "busto", lambda q, n, z=z: dav(n) & (np.abs(q[:, 2] - z) < 3.4) & (np.abs(q[:, 1] - s * 9.0) < 3.6), 2.2, PELLE_B, 0.6, 0, 11 + n_, usura=0.7, pelle=True); lastra(p, "busto", lambda q, n, z=z: dav(n) & (np.abs(q[:, 2] - z - 2.6) < 1.5) & (np.abs(q[:, 1] - s * 9.0) < 3.9), 2.8, PELLE_G, 0.6, 0, 13 + n_, usura=0.9, pelle=True)
            o = S(s * 9.0, z + 1.8, 1.0)
            if o is not None: cyl(p, OTTONE, o, o + V(0.5, 0, 0), 0.55, 0.45, 10)
    lastra(p, "busto", lambda q, n: (q[:, 2] > 7.2) & (q[:, 2] < 10.6), 2.5, PELLE_B, 0.7, 0, 15, usura=0.8, pelle=True); box(p, OTTONE, S(0, 9, 1.2) if S(0, 9, 1.2) is not None else (14, 0, 9), (1.2, 5.0, 4.2), bev=0.25)
    lastra(p, "busto", lambda q, n: dav(n) & (q[:, 1] > 8.0) & (q[:, 1] < 17) & (q[:, 2] > 34.5) & (q[:, 2] < 46.5) & (q[:, 1] < 18.5 - 0.15 * (q[:, 2] - 34)), 2.6, ROSSO, 1.1, 5.0, 5); numero(p, None)      # la piastra col numero
    for z in (36.0, 45.0): K = [S(y, z + 0.12 * (y - 8), 0.35) for y in np.linspace(7.2, 17.0, 8)]; K = [q for q in K if q is not None]; tube(p, PELLE_B, K, 0.75, 0.75, 7, 16)
    return p


def guscio_schiena():
    """Le lastre della schiena e lo zaino basso, col piccone ripiegato e il falco drone agganciato."""
    p = Pezzo()
    box(p, FERRO, (-17.0, 0, 38), (6.5, 15, 24), rot(180), 0.3, 0.82); box(p, ROSSO, (-20.8, 0, 40), (1.8, 9.5, 15), rot(180), 0.35, 0.8); occhio(p, (-21.4, 0, 43), 2.0, (-1, 0, 0))
    for k in range(4): box(p, FERRO_S, (-21.6, 0, 31.5 + 1.8 * k), (1.2, 7.4, 0.9), bev=0.3)
    for s in SY: cyl(p, FERRO, (-17, s * 9.2, 28), (-17, s * 9.2, 46), 2.3, None, 18); giunto(p, (-19, s * 8, 50), 3.2, 3.6)
    tube(p, FERRO, [V(-17, -6.0, 49), V(-18.5, -6.5, 74), V(-21, -7.0, 94)], 0.5, 0.16, 7, 14); ball(p, SPIA, (-21, -7.0, 94.4), 0.8, seg=8, ring=6)
    a, b = V(-24.0, 12, 4), V(-24.0, -10, 50); d = unit(b - a); e = np.cross(d, V(1, 0, 0)); cyl(p, IN.LEGNO, a, b, 1.15, None, 12); box(p, FERRO, b, (3.4, 4.4, 4.2), np.stack([V(1, 0, 0), e, d], 1), 0.25)
    loft(p, CROMO, spline([b, b + e * 10 + d * 1.0, b + e * 18 - d * 5], 14), np.linspace(1.7, 0.1, 14), (1, 0, 0), 8, 2.6); loft(p, FERRO, spline([b, b - e * 7 + d * 0.6, b - e * 11 - d * 1.6], 10), [(1.6 + 1.0 * q, 1.7 - 1.4 * q) for q in np.linspace(0, 1, 10)], (1, 0, 0), 8, 3); return p


def telo(p, mat, f, nu, nv, spess=0.6, macchia=0.25):
    """Stoffa pesante: superficie f(u, v), due facce e l'orlo. L'ombra sta nelle pieghe."""
    P = np.array([f(i / (nu - 1), j / (nv - 1)) for i in range(nu) for j in range(nv)]); F = np.array([t for i in range(nu - 1) for j in range(nv - 1) for t in ((i * nv + j, (i + 1) * nv + j, (i + 1) * nv + j + 1), (i * nv + j, (i + 1) * nv + j + 1, i * nv + j + 1))])
    N = UM.normali(P, F); c = P * V(1, 1, 0) - V(-1, 0, 0)
    if (N * unit(c.mean(0) + 1e-6)).sum() < 0 if abs(c.mean(0)[0]) + abs(c.mean(0)[1]) > 2 else (N * c).sum() < 0: F = F[:, ::-1]; N = -N
    L = UM.liscia(P, F, 0.5, 6); k = np.clip(((P - L) * N).sum(1) * 1.4, -0.5, 0.6); n = len(P); C = mat.col * (1 + k)[:, None] * np.array([1 + macchia * noise.noise(Vector(v * 0.08)) + 0.10 * noise.noise(Vector(v * 0.6)) for v in P])[:, None]; D = np.tile([0, mat.rough, 0, 0.0], (n, 1)).astype(float); b = np.unique(UM.bordo(F)); C[b] *= 1.5
    UM.aggiungi(p, P, F, C, D, mat); UM.aggiungi(p, P - N * spess, F[:, ::-1], C * 0.6, D, mat); a = p.n - 2 * n; p.f += [(int(a + x), int(a + n + x), int(a + n + y), int(a + y)) for x, y in UM.bordo(F)]


def cappotto(lati=SY):
    """Il cappotto lungo dalla cintura ai polpacci, aperto davanti e spaccato dietro, l'orlo stracciato."""
    p = Pezzo(); C2 = PELLE_G
    for s in lati:
        def f(u, v):
            a = math.radians(20 + 157 * u) * s; fz = 2.0 * s; pg = math.sin(u * 21 + fz + 0.8 * v) * (0.4 + 2.5 * v) + math.sin(u * 47 + v * 5) * (0.2 + 0.7 * v); r = 1 + 0.0 * v; lung = 74 + 8 * u + 3.5 * math.sin(u * 17 + s) + 2.6 * math.sin(u * 41)
            strappo = 9 * max(0, math.sin(u * 13 + s * 2)) ** 14; return V((12.6 + 7.5 * v ** 1.2 + pg) * math.cos(a) - 7 * v * v, (15.6 + 8.0 * v ** 1.1 + pg) * math.sin(a), 9.5 - (lung - strappo) * v)
        telo(p, C2, f, 60, 34, 0.7)
        telo(p, C2, lambda u, v: (lambda a, pg: V((14.4 + 3.5 * v + pg) * math.cos(a), (17.6 + 3.5 * v + pg) * math.sin(a), 9.8 - 15 * v - 1.5 * math.sin(u * 19)))(math.radians(34 + 140 * u) * s, 0.6 * math.sin(u * 17 + s)), 44, 9, 0.6)
    return p


def testa():
    """Il viso: meta' d'uomo, meta' cranio di ferro, la mandibola di metallo, tubi nel collo."""
    p = Pezzo(); K = carne(); eo = K["eo"] - V(0, 0, 96) - UM.COLLO; Y0 = lambda v: 0.7 + 0.9 * np.sin(v[:, 2] * 0.9) - np.clip(166 - v[:, 2], 0, 9) * 0.10
    bt = fetta(p, K["pelle"], "testa", lambda v: v[:, 1] < Y0(v) + 0.5); fetta(p, K["occhi"], "testa", lambda v: v[:, 1] < 0); fetta(p, K["ferro"], "testa", lambda v: v[:, 1] > Y0(v) - 0.4)
    riga = [V(50, 0.7 + 0.9 * math.sin(z * 0.9) - max(0, min(9, 166 - z)) * 0.10, z - 154.8) for z in np.linspace(149, 183, 19)]; innesto(p, on_surface(bt, riga, V(-1, 0, 0), 0.35), r=0.32)
    e = V(eo[0], -eo[1], eo[2]); occhio(p, e + V(0.9, 0.3, 0.2), 2.5, (1, 0.14, 0)); occhio(p, e + V(-0.6, 3.5, 2.7), 0.9, (1, 0.6, 0.1))
    mz = e[2] - 6.0; L = lastra(p, "testa", lambda q, n: (q[:, 2] < mz - 0.10 * np.abs(q[:, 1])) & (q[:, 2] > mz - 7.5) & (q[:, 0] > -1.5) & (n[:, 2] > -0.85), 0.75, ACCIAIO, 0.7, 0, 13)
    for k in range(-3, 4): cyl(p, FERRO_S, (e[0] + 1.6 - 0.16 * k * k, k * 1.05, mz - 0.4), (e[0] + 1.4 - 0.16 * k * k, k * 1.0, mz - 3.6), 0.34, None, 7)
    for s in SY: giunto(p, (e[0] - 10.2, s * 7.0, mz + 0.8), 1.8, 1.5); cavo(p, [(e[0] - 8.5, s * 7.2, mz - 2), (-1.5, s * 7.6, -4), (-3.5, s * 6.0, -11)], 0.85, GOMMA, 13); cavo(p, [(3.4, s * 2.6, -1), (4.6, s * 3.4, -6), (3.0, s * 3.4, -12)], 0.7, GOMMA, 11)
    vein(p, CICA, bt, [V(50, eo[1] - 0.6, eo[2] + 4.4), V(50, eo[1], eo[2] + 1.9)], V(-1, 0, 0), 0.2, 6, 0.1, 93); vein(p, CICA, bt, [V(50, eo[1] - 0.4, eo[2] - 2.2), V(50, eo[1] - 1.2, eo[2] - 4.6)], V(-1, 0, 0), 0.22, 9, 0.2, 94)
    o = np.array(on_surface(bt, [V(eo[0] - 5.5, -50, eo[2] + 1.6)], V(0, 1, 0), 0.0)[0]); cyl(p, FERRO, o + V(0, 0.4, 0), o - V(0, 0.8, 0), 1.05, 0.9, 12); ball(p, SPIA, o - V(0, 0.8, 0), 0.4, seg=8, ring=6); return p


def guscio_testa():
    """Il cappuccio pesante con la punta, che cade sulle spalle, e la mezza maschera rossa."""
    p = Pezzo(); eo = carne()["eo"] - V(0, 0, 96) - UM.COLLO; C2 = PELLE_B
    lastra(p, "testa", lambda q, n: (q[:, 1] > 0.9) & (q[:, 2] > eo[2] + 2.6) & (n[:, 0] > 0.0), 1.1, ROSSO, 0.8, 4, 21); lastra(p, "testa", lambda q, n: (q[:, 1] > 2.6) & (q[:, 2] < eo[2] - 2.8) & (q[:, 2] > eo[2] - 11) & (n[:, 0] > -0.35) & (n[:, 2] > -0.8), 1.2, ROSSO_S, 0.8, 4, 22)
    c = V(-0.6, 0, eo[2] + 0.5)
    def f(u, v):                                                          # u gira attorno al viso, v dall'orlo del viso alla nuca e giu'
        a = (u - 0.5) * 2 * math.radians(128); alto = math.cos(a); lato = math.sin(a); orlo = V(9.8 - 3.0 * (1 - alto) ** 1.2, 9.4 * lato, 13.6 * alto if alto > 0 else 15.0 * alto)      # l'arco del viso
        dietro = V(-13.0 - 1.5 * max(0, alto), 9.6 * lato, 11.0 * alto - 4 * (alto > 0) * alto if alto > 0 else 17.5 * alto); q = v ** 0.9; pancia = math.sin(q * PI); P = orlo * (1 - q) + dietro * q; P = P + V(0, 2.6 * lato * pancia, 2.8 * max(0, alto) * pancia)
        pg = 0.55 * math.sin(v * 17 + 4 * abs(lato)) * (0.3 + v) + 0.35 * math.sin(v * 31 + a * 5); return c + P * (1 + 0.035 * pg) + V(-3.0 * q * max(0, alto) ** 6, 0, 1.2 * max(0, alto) ** 8 * (1 - q))
    telo(p, C2, f, 72, 34, 0.8); telo(p, C2, lambda u, v: c + (f(u, 1.0) - c) * V(1 - 0.10 * v, 1 - 0.95 * v, 1 - 0.95 * v) + V(-1.6 * math.sin(v * PI / 2), 0, 0), 72, 12, 0.8)
    def m(u, v): a = 2 * PI * u; pg = 0.8 * math.sin(a * 6 + 2 * v) + 0.5 * math.sin(a * 13); return V(-1 + (9.0 + 7.5 * v ** 0.8 + pg * (0.3 + v)) * math.cos(a), (10.0 + 10.5 * v ** 0.8 + pg * (0.3 + v)) * math.sin(a), 0.5 - 8.5 * v ** 1.5 - (2.0 * v * math.cos(a) if math.cos(a) > 0 else 0) + 1.0 * math.sin(v * 9 + a * 2))
    telo(p, C2, m, 84, 16, 0.8); return p


def ala():
    """Il reattore sottile destro: due canne affiancate con l'alettone ripiegato. Origine al perno sullo zaino."""
    p = Pezzo(); giunto(p, (0, 0, 4), 2.8, 4.2); box(p, FERRO, (-2.5, 4.5, 4.5), (3.6, 9, 3.4), rot(0, 0, 10), 0.3); d = unit(V(-0.16, 0.13, -1)); c = V(-4.5, 10.5, 1); e = unit(np.cross(d, V(1, 0, 0)))
    for h, L, r in ((0.0, 19, 3.3), (5.6, 15, 2.6)):
        o = c + e * h * (1 if e[1] > 0 else -1); loft(p, ACCIAIO, [o - d * L, o - d * (L - 2.5), o, o + d * (L - 6), o + d * (L - 3)], [r * 0.74, r, r * 1.05, r * 0.86, r * 0.72], (1, 0, 0), 26); loft(p, FERRO_S, [o + d * (L - 3.4), o + d * (L + 1.5)], [r * 0.62, r * 0.95], (1, 0, 0), 22); cyl(p, BRACE, o + d * (L + 1.0), o + d * (L + 1.6), r * 0.72, None, 18); cyl(p, GOMMA, o - d * (L - 0.2), o - d * (L + 0.3), r * 0.62, None, 18)
        for z in (-8, 3): loft(p, FERRO_S, [o + d * z, o + d * (z + 1.4)], [r * 1.14, r * 1.14], (1, 0, 0), 24)
        for k in range(8): a = k * PI / 4; q = V(math.cos(a), math.sin(a), 0); q = unit(q - np.dot(q, d) * d); box(p, FERRO, o + d * (L - 0.4) + q * r * 0.92, (0.6, r * 0.62, 4.4), np.stack([q, np.cross(d, q), d], 1), 0.25)
    for k, (z, L) in enumerate(((-13, 17), (-9, 13), (-5, 9))):
        o = c + V(-2.6 - 0.8 * k, 2 + 1.5 * k, 0) + d * z; w = unit(V(-0.75, 0.55, 0.30 - 0.22 * k)); vs = [o + d * a + w * b + np.cross(d, w) * h for a, b in ((0, 0), (7, 0), (10, L), (6.5, L + 2)) for h in (-0.35, 0.35)]; p.add(np.array(vs), [(0, 2, 4, 6), (1, 7, 5, 3), (0, 1, 3, 2), (2, 3, 5, 4), (4, 5, 7, 6), (6, 7, 1, 0)], ROSSO_S if k % 2 else ROSSO)
    return p


def braccio():
    p = Pezzo(); ball(p, ACCIAIO, (0, 0, 0), 5.0, seg=24, ring=16); cyl(p, FERRO, (0, 0, -3), (0, 0, -25), 1.7, 1.5, 14)
    for k, (a, b, r, n) in enumerate((((3.2, 1.6, 1.5), (2.2, 0.4, -25), 3.0, 9), ((-3.4, 1.4, 1), (-2.4, 0.2, -25), 2.9, 9), ((0.2, 4.8, 2.5), (0.6, 2.6, -15), 3.1, 9), ((-0.5, -2.6, -3), (0.2, -2.0, -23), 1.8, 7))): muscolo(p, a, b, r, n, 0.6, FIBRA, 0.5, k)
    cavo(p, [(1, 5.2, -9), (1.4, 5.6, -17), (0, 3.8, -25)], 0.6, GOMMA, 13); giunto(p, (0, 0, -27.7), 3.3, 5.4); return p


def guscio_braccio():
    p = Pezzo(); lastra(p, "braccio", lambda q, n: q[:, 2] > -27.0, 1.5, PELLE_G, 0.8, 0, 30, usura=0.7, pieghe=0.6, pelle=True); lastra(p, "braccio", lambda q, n: (q[:, 2] > -9.5 + 0.9 * np.maximum(0, -q[:, 1])) & (n[:, 1] > -0.35), 3.0, ROSSO, 1.4, 5, 31); return p


def braccio_uomo():
    p = Pezzo(); K = carne(); b = fetta(p, K["pelle"], "braccio", lambda v: v[:, 2] > 100); ball(p, IN.PELLE, (0, 0.6, -0.5), (6.2, 6.0, 6.6), seg=22, ring=14); vein(p, CICA, b, [V(50, 2, -5), V(50, 4.5, -9)], V(-1, 0, 0), 0.32, 8, 0.2, 95)
    lastra(p, "braccio", lambda q, n: (q[:, 2] > -20.5) & (q[:, 2] < -17.5), 0.5, ACCIAIO, 0.8, 0, 41); o = np.array(on_surface(b, [V(3, 50, -11)], V(0, -1, 0), 0)[0]); cyl(p, FERRO, o - V(0, 0.6, 0), o + V(0, 1, 0), 1.5, 1.3, 12); cavo(p, [o + V(0, 0.8, 0), o + V(1.5, 2.5, -4), V(3.5, 5.0, -19)], 0.55, GOMMA); return p


def guscio_braccio_uomo():
    p = Pezzo(); lastra(p, "braccio", lambda q, n: q[:, 2] > -27.0, 1.4, PELLE_G, 0.8, 0, 43, usura=0.7, pieghe=0.65, pelle=True); lastra(p, "braccio", lambda q, n: (q[:, 2] > -8.5) & (n[:, 1] > -0.2), 2.7, ROSSO_S, 1.1, 5, 42)
    for z in (-12.5, -15.0): lastra(p, "braccio", lambda q, n, z=z: np.abs(q[:, 2] - z) < 0.9, 1.9, PELLE_B, 0.5, 0, 44, usura=0.6, pelle=True)
    return p


def avambraccio():
    """Due ossa di ferro, le fibre, la mano di metallo con la forma di una mano vera."""
    p = Pezzo(); cyl(p, FERRO, (-1.3, 0, -2), (-0.7, 0, -23), 1.05, 0.95, 12); cyl(p, FERRO, (1.5, 0, -2), (0.8, 0, -23), 1.05, 0.95, 12)
    for k, (a, b, r) in enumerate((((2.8, 1.0, -1.5), (1.4, 0.4, -20), 2.3), ((-2.6, 1.0, -1.5), (-1.2, 0.3, -20), 2.3), ((0, -2.6, -2.5), (0, -1.0, -20), 2.1), ((0, 3.0, -2.5), (0, 1.2, -19), 2.0))): muscolo(p, a, b, r, 8, 0.7, FIBRA, 0.36, k)
    b = mano_ferro(p); giunto(p, (0, 0, -23.4), 2.5, 4.4); return p


def mano_ferro(p):
    K = carne(); f = K["ferro"]; st = UM.Strato(K["pelle"].V, f.F, f.G, FERRO); R, o = UM.telaio("avambraccio"); q = (st.V - o) @ R; k = q[:, 2] < -22.5; A = p.n; st.F = st.F[(k & (st.V[:, 1] > 0))[st.F].all(1)]; UM.taglia(p, st, "avambraccio", orlo=0.5)
    b = Pezzo(); b.add(np.vstack(p.v)[A:], [tuple(i - A for i in t) for t in p.f if min(t) >= A], FERRO); b = b.bvh()
    lastra(p, "avambraccio", lambda q, n: (q[:, 2] < -24.5) & (q[:, 2] > -32.5) & (n[:, 1] > 0.35), 0.45, ROSSO_S, 0.6, 0, 52); return b


def guscio_avambraccio():
    p = Pezzo(); lastra(p, "avambraccio", lambda q, n: q[:, 2] > -7.5, 1.4, PELLE_G, 0.8, 0, 54, usura=0.9, pieghe=0.6, pelle=True); lastra(p, "avambraccio", lambda q, n: (q[:, 2] < -6.0) & (q[:, 2] > -20.5 - 0.35 * q[:, 1]) & (n[:, 1] > -0.30), 1.9, ROSSO, 1.2, 5, 51); lastra(p, "avambraccio", lambda q, n: (q[:, 2] < -4) & (q[:, 2] > -18) & (n[:, 1] < -0.42), 1.2, ACCIAIO, 1.0, 5, 53)
    for k in range(3): box(p, FERRO_S, (0, 6.4 - 0.25 * k, -7.5 - k * 2.8), (4.4, 1.0, 1.1), bev=0.3)
    return p


def avambraccio_uomo():
    p = Pezzo(); K = carne(); b = fetta(p, K["pelle"], "avambraccio", lambda v: v[:, 2] < 125); vein(p, IN.LIVIDO, b, [V(50, 0.5, -4), V(50, 1.5, -11), V(50, 0.4, -19)], V(-1, 0, 0), 0.22, 14, 0.3, 61); vein(p, CICA, b, [V(2, 50, -5), V(-1, 50, -9), V(1.5, 50, -13)], V(0, -1, 0), 0.3, 12, 0.3, 62)
    o = np.array(on_surface(b, [V(50, 0, -14)], V(-1, 0, 0), 0)[0]); cyl(p, FERRO, o - V(0.6, 0, 0), o + V(0.8, 0, 0), 1.3, 1.1, 12); cyl(p, SPIA, o + V(0.75, 0, 0), o + V(0.9, 0, 0), 0.5, None, 8); return p


def guscio_avambraccio_uomo():
    p = Pezzo(); lastra(p, "avambraccio", lambda q, n: q[:, 2] > -21.5, 1.3, PELLE_G, 0.8, 0, 66, usura=0.7, pieghe=0.6, pelle=True); lastra(p, "avambraccio", lambda q, n: (q[:, 2] > -22.3) & (q[:, 2] < -18.2), 1.9, PELLE_B, 0.7, 0, 67, usura=0.9, pelle=True); lastra(p, "avambraccio", lambda q, n: (q[:, 2] < -2.5) & (q[:, 2] > -19.5) & (q[:, 2] > -16.8) & (n[:, 1] > 0.1), 2.3, ROSSO_S, 1.1, 5, 63); lastra(p, "avambraccio", lambda q, n: (q[:, 2] < -16.2) & (q[:, 2] > -23.2), 0.42, CUOIO, 0.5, 0, 64, usura=0.0, pieghe=0.3)
    lastra(p, "avambraccio", lambda q, n: (q[:, 2] < -23.0) & (q[:, 2] > -31.0) & (n[:, 2] < 0.9), 0.30, CUOIO_S, 0.4, 0, 65, usura=0.0, pieghe=0.12); return p


def coscia():
    p = Pezzo(); cyl(p, FERRO, (0, 0, -3), (0, 0, -43), 2.1, 1.9, 16)
    for k, (a, b, r, n) in enumerate((((4.0, -1.5, -2), (2.6, -0.6, -40), 4.2, 11), ((3.0, 3.6, -3), (1.8, 2.0, -40), 3.8, 11), ((-4.0, 1.8, -3), (-2.8, 1.0, -41), 4.2, 11), ((-1.0, -4.0, -4), (-0.6, -2.0, -38), 3.4, 9))): muscolo(p, a, b, r, n, 0.6, FIBRA, 0.42, k)
    pistone(p, (0.5, 6.6, -4), (0.4, 4.6, -43), 1.25); giunto(p, (0, 0, -46.8), 4.4, 7.4); return p


def guscio_coscia():
    p = Pezzo(); lastra(p, "coscia", lambda q, n: (q[:, 2] < -5 + 0.25 * q[:, 0]) & (q[:, 2] > -27) & (n[:, 0] + 0.8 * n[:, 1] > -0.15), 1.9, ROSSO, 1.3, 6, 71); lastra(p, "coscia", lambda q, n: (q[:, 2] < -28.4) & (q[:, 2] > -39.5) & (n[:, 0] + 0.6 * n[:, 1] > 0.0), 1.6, ACCIAIO, 1.1, 6, 72); lastra(p, "coscia", lambda q, n: (q[:, 2] < -10) & (q[:, 2] > -34) & (n[:, 0] + 0.8 * n[:, 1] < -0.40), 1.2, ROSSO_S, 1.0, 6, 73); return p


def coscia_uomo():
    p = Pezzo(); UM.taglia(p, IN_veste(), "coscia", orlo=0.8)
    for z in (-14, -29): lastra(p, "coscia", lambda q, n, z=z: (q[:, 2] < z + 1.4) & (q[:, 2] > z - 1.4), 1.5, CUOIO_S, 0.7, 0, 74, usura=0.0)
    ball(p, CUOIO, (0, 0, -46.0), (6.2, 6.0, 6.6), seg=22, ring=14); return p


def guscio_coscia_uomo():
    p = Pezzo(); lastra(p, "coscia", lambda q, n: (q[:, 2] < -5) & (q[:, 2] > -26) & (n[:, 1] + 0.8 * n[:, 0] > -0.1), 2.0, ROSSO_S, 1.2, 6, 75); lastra(p, "coscia", lambda q, n: (q[:, 2] < -27.4) & (q[:, 2] > -39.0) & (n[:, 0] + 0.5 * n[:, 1] > 0.05), 1.7, ACCIAIO, 1.1, 6, 76); box(p, CUOIO, (0, 11.4, -31), (7, 3.0, 9), bev=0.3); box(p, CUOIO_S, (0, 12.7, -28.2), (7.4, 1.2, 3.6), bev=0.3); return p


def scarpa(p, mat, suola, da=0, piu=0.0, a=9):
    """Lo stivale: una forma liscia dal tacco alla punta (niente dita), con la suola spessa e il tacco. 'da' e 'a' = quali tratti, per la punta d'acciaio."""
    T = -50.7; X = [-8.2, -7.0, -4.0, 0.0, 4.0, 8.5, 12.5, 15.6, 17.4][da:a]; H = [3.6, 7.6, 10.4, 11.0, 9.4, 7.2, 6.2, 4.9, 2.4][da:a]; W = [1.8, 3.4, 4.2, 4.2, 4.3, 4.8, 4.7, 3.6, 1.6][da:a]
    loft(p, mat, [V(x, 0, T + 1.4 + h / 2) for x, h in zip(X, H)], [(h / 2 + piu, w + piu) for h, w in zip(H, W)], (0, 0, 1), 26, 2.5)
    if suola: loft(p, suola, [V(x * 1.02, 0, T + 1.0) for x in X], [(1.0, w * 1.09 + 0.2) for w in W], (0, 0, 1), 26, 5.0); box(p, suola, (-4.6, 0, T + 0.7), (6.4, 8.2, 1.4), bev=0.2)


def stinco():
    p = Pezzo(); cyl(p, FERRO, (0, 0, -3), (-1.4, 0, -40), 1.8, 1.5, 16); muscolo(p, (-3.4, 1.8, -2), (-4.6, 0.4, -38), 3.6, 10, 0.6, FIBRA, 0.30, 1); muscolo(p, (-3.2, -2.0, -2), (-4.6, -0.4, -38), 3.4, 10, 0.6, FIBRA, 0.30, 2); muscolo(p, (2.8, 1.0, -4), (0.8, 0.6, -38), 2.2, 8, 0.6, FIBRA, 0.34, 3)
    loft(p, FERRO_S, [V(-1.4, 0, -36), V(-1.0, 0, -45)], [3.4, 4.6], (1, 0, 0), 18); pistone(p, (3.2, -2.4, -6), (2.0, -1.6, -39), 0.95); giunto(p, (-1.5, 0, -41), 3.2, 6.4); scarpa(p, FERRO, SUOLA); return p


def guscio_stinco():
    p = Pezzo(); lastra(p, "stinco", lambda q, n: (q[:, 2] < -7.5) & (q[:, 2] > -37.5) & (n[:, 0] > -0.10), 2.0, ROSSO, 1.3, 6, 83); lastra(p, "stinco", lambda q, n: (q[:, 2] < 5.5) & (q[:, 2] > -6.2) & (n[:, 0] > 0.0), 2.5, ACCIAIO, 1.3, 5, 84); lastra(p, "stinco", lambda q, n: (q[:, 2] < -9) & (q[:, 2] > -30) & (n[:, 0] < -0.30), 1.6, ROSSO_S, 1.1, 6, 85); scarpa(p, ROSSO_S, None, 5, 0.7); return p


def stinco_uomo():
    """Lo stivale di cuoio vero, coi lacci, la suola e il risvolto."""
    p = Pezzo(); C2 = Mat(tuple(CUOIO.col * 0.95), 0.62, 0.0, var=0.35); loft(p, CUOIO_S, [V(-2.0, 0, -26), V(-2.2, 0, -36), V(-1.0, 0, -45)], [5.0, 4.6, 5.4], (1, 0, 0), 20); lastra(p, "stinco", lambda q, n: (q[:, 2] < 1.5) & (q[:, 2] > -41), 0.75, CUOIO, 0.6, 0, 87, usura=0.0, pieghe=0.5); scarpa(p, C2, SUOLA); lastra(p, "stinco", lambda q, n: (q[:, 2] < -15) & (q[:, 2] > -43.5), 1.5, C2, 0.8, 0, 88, usura=0.12, pieghe=0.30)
    for z in (-18, -27, -36): lastra(p, "stinco", lambda q, n, z=z: (q[:, 2] < z + 1.0) & (q[:, 2] > z - 1.0), 2.0, CUOIO_S, 0.7, 0, 90, usura=0.0)
    return p


def guscio_stinco_uomo():
    p = Pezzo(); lastra(p, "stinco", lambda q, n: (q[:, 2] < -8) & (q[:, 2] > -36) & (n[:, 0] > -0.1), 2.7, ROSSO_S, 1.2, 6, 92); lastra(p, "stinco", lambda q, n: (q[:, 2] < 5.5) & (q[:, 2] > -6.5) & (n[:, 0] > 0.1), 2.3, ACCIAIO, 1.2, 5, 93); scarpa(p, ACCIAIO, None, 5, 0.6); return p


from cacciatrice_blender import uno, sopra, _spostato
_Z = lambda a, b, x=0.0: [V(x, 0, a), V(x, 0, b)]
_TESTA = V(-1.3, 0, 154.8) - V(0, 0, 96)
guscio_petto = sopra(guscio_petto, lambda: [uno(busto)], _Z(0, 60, -1)); guscio_schiena = sopra(guscio_schiena, lambda: [uno(busto)], _Z(0, 60, -1))
_petto, _schiena = guscio_petto, guscio_schiena


def _gambe():
    """Le cosce con le loro lastre, dove stanno in piedi: il cappotto ci passa sopra."""
    p = Pezzo()
    for s in (-1, 1): p.join(arto("Coscia", s, 0), None, V(2.7, s * 11.1, 1.6)); p.join(arto("Stinco", s, 0), None, V(2.7, s * 11.1, -45.2))
    return p


_coda = cappotto


def cappotto_d(): return _coda((1,))
def cappotto_s(): return _coda((-1,))


_SOTTO = lambda: [uno(busto), uno(_petto), uno(_gambe)]
cappotto_d = sopra(cappotto_d, _SOTTO, _Z(-75, 10), lim=9.0, raggio=9.0); cappotto_s = sopra(cappotto_s, _SOTTO, _Z(-75, 10), lim=9.0, raggio=9.0)      # due falde: ognuna segue la sua gamba
guscio_testa = sopra(guscio_testa, lambda: [uno(testa), _spostato(uno(busto), -_TESTA), _spostato(uno(_petto), -_TESTA), _spostato(uno(_schiena), -_TESTA)], [V(-1, 0, -14), V(-0.5, 0, 9)], lim=7.0, raggio=5.0)
guscio_braccio = sopra(guscio_braccio, lambda: [uno(braccio)], _Z(0, -30)); guscio_braccio_uomo = sopra(guscio_braccio_uomo, lambda: [uno(braccio_uomo)], _Z(0, -30)); guscio_avambraccio = sopra(guscio_avambraccio, lambda: [uno(avambraccio)], _Z(0, -24)); guscio_avambraccio_uomo = sopra(guscio_avambraccio_uomo, lambda: [uno(avambraccio_uomo)], _Z(0, -30), margine=0.12)
guscio_coscia = sopra(guscio_coscia, lambda: [uno(coscia)], _Z(0, -46)); guscio_coscia_uomo = sopra(guscio_coscia_uomo, lambda: [uno(coscia_uomo)], _Z(0, -46)); guscio_stinco = sopra(guscio_stinco, lambda: [uno(stinco)], _Z(6, -47, -1)); guscio_stinco_uomo = sopra(guscio_stinco_uomo, lambda: [uno(stinco_uomo)], _Z(6, -47, -1))


ARTI = {"Braccio": (braccio, guscio_braccio, braccio_uomo, guscio_braccio_uomo), "Avambraccio": (avambraccio, guscio_avambraccio, avambraccio_uomo, guscio_avambraccio_uomo), "Coscia": (coscia, guscio_coscia, coscia_uomo, guscio_coscia_uomo), "Stinco": (stinco, guscio_stinco, stinco_uomo, guscio_stinco_uomo)}


def arto(n, s, danno):
    a, g, b, h = ARTI[n]; p = Pezzo(); p.join(uno(a if s > 0 else b))
    if not danno: p.join(uno(g if s > 0 else h))
    return p if s > 0 else mirror(p)


def braccia(danno=0):
    from soldati_blender import ARMA_U, FORE_U
    p = Pezzo(); o = V(0, 0, IN.SPALLA[2])
    for s, h in ((1, ARMA_U + V(0, 0, 1)), (-1, ARMA_U + FORE_U)): sh = IN.SPALLA * V(1, s, 1); R1, g, R2 = IN.due_ossa(sh, h, (-0.35, s * 0.75, -1.0)); p.join(arto("Braccio", s, danno), R1, sh - o); p.join(arto("Avambraccio", s, danno), R2, g - o)
    return p


def tutto(danno=0):
    p = Pezzo(); B = V(0, 0, 96); C = V(-1.3, 0, 154.8); p.join(uno(busto), None, B); p.join(uno(testa), None, C)
    if not danno: p.join(uno(guscio_petto), None, B); p.join(uno(guscio_schiena), None, B); p.join(uno(cappotto_d), None, B); p.join(uno(cappotto_s), None, B); p.join(uno(guscio_testa), None, C)
    a = ala()
    for s in SY:
        S = V(1, s, 1); p.join(a if s > 0 else mirror(a), None, V(-19, 9, 146) * S); sh = V(-2.2, 20.3, 146) * S; R1, e, R2 = IN.due_ossa(sh, sh + V(10, s * 9, -49), (-0.5, s * 0.6, -0.2)); h = V(2.7, 11.1, 97.6) * S
        p.join(arto("Braccio", s, danno), R1, sh); p.join(arto("Avambraccio", s, danno), R2, e); p.join(arto("Coscia", s, danno), None, h); p.join(arto("Stinco", s, danno), None, h - V(0, 0, 46.8))
    return p


M = lambda f: (lambda: mirror(f()))
PEZZI = {"I_Busto": (busto, 26000), "I_GuscioPetto": (guscio_petto, 10000), "I_GuscioSchiena": (guscio_schiena, 11000), "I_CappottoD": (cappotto_d, 5000), "I_CappottoS": (cappotto_s, 5000), "I_Testa": (testa, 18000), "I_GuscioTesta": (guscio_testa, 11000), "I_AlaD": (ala, 6000), "I_AlaS": (M(ala), 6000), "I_Braccia": (braccia, 18000)}
for _n, (_a, _g, _b, _h) in ARTI.items(): PEZZI["I_" + _n] = (_a, 8000); PEZZI["I_Guscio" + _n] = (_g, 5000); PEZZI["I_" + _n + "S"] = (M(_b), 7000); PEZZI["I_Guscio" + _n + "S"] = (M(_h), 5000)



def _insieme(*L):
    p = Pezzo()
    for f in L: p.join(uno(f))
    return p


# per la folla: il pezzo col suo guscio in un modello solo (IF_ intero, IR_ rotto); quelli rotti sono i pezzi nudi di sopra
PEZZI["IF_Busto"] = (lambda: _insieme(busto, guscio_petto, guscio_schiena), 17000); PEZZI["IF_Testa"] = (lambda: _insieme(testa, guscio_testa), 12000); PEZZI["IR_Braccia"] = (lambda: braccia(1), 13000)
for _n in ARTI:
    PEZZI["IF_" + _n] = ((lambda n: (lambda: arto(n, 1, 0)))(_n), 7000); PEZZI["IF_" + _n + "S"] = ((lambda n: (lambda: arto(n, -1, 0)))(_n), 7000)


# per i soldati vicini: pezzo e guscio in un modello solo finche' nessuno lo colpisce (meta' dei pezzi da muovere)
PEZZI["I_InteroBusto"] = (lambda: _insieme(busto, guscio_petto, guscio_schiena), 40000); PEZZI["I_InteroTesta"] = (lambda: _insieme(testa, guscio_testa), 24000)
for _n in ARTI:
    PEZZI["I_Intero" + _n] = ((lambda n: (lambda: arto(n, 1, 0)))(_n), 11000); PEZZI["I_Intero" + _n + "S"] = ((lambda n: (lambda: arto(n, -1, 0)))(_n), 11000)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    for t, danno in (("foto", 0), ("rotto", 1)):
        if t not in nomi: continue
        clear(); p = tutto(danno); print("PRONTO", sum(len(v) for v in p.v), flush=True); finish(p, 5, ao_dist=20.0, salto=6); o = IB.to_obj(p, t); o.data.materials.append(IB.mat_foto())
        for n, look, dist, yaw, pitch in (("intero", (0, 0, 94), 420, 20, 4), ("busto", (0, 0, 138), 190, -14, 4)): IB.photo(os.path.abspath(os.path.join(a[1], "Veterano_%s_%s.png" % (t, n))), look, dist, yaw=yaw, pitch=pitch, size=(620, 760), lens=50, sky=(0.12, 0.13, 0.15), samples=8)
        nomi = [n for n in nomi if n != t]
        if not nomi: return
    for n in nomi: clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 8, ao_dist=20.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri); print("VETERANO", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

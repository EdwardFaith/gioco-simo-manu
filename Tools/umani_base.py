# EYE IN THE SKY - (Claude di Manu) IL CORPO UMANO DI BASE, per tutti gli umani (Seguaci, predoni, civili, costruttori).
#
# I punti sono quelli del corpo anatomico che sta dentro Unreal 5.8 (plugin MetaHumanCharacter, del motore: nessun pacchetto
# scaricato). Tools/corpo_base_da_unreal.py li legge e li mette in Saved/Modelli/corpo_base.npz (non sta nel repo).
# Qui: il corpo si mette in misura (184 cm), in posa (braccia lungo i fianchi, mani chiuse) e si taglia nei pezzi dello scheletro.
#
# Coordinate di Unreal in cm: X avanti, Y destra, Z su.
import os
import numpy as np

QUI = os.path.dirname(os.path.abspath(__file__))
FILE = os.path.join(QUI, "..", "Saved", "Modelli", "corpo_base.npz")
K = 1.075                       # dalla testa vera (172 cm) ai nostri 184
KB = 1.0823 * K                 # il corpo e' un poco piu' piccolo della testa


def asse(a, ang):
    """Rotazione di ang gradi attorno all'asse a."""
    a = np.asarray(a, float); a = a / np.linalg.norm(a); t = np.radians(ang); c, s = np.cos(t), np.sin(t)
    x, y, z = a
    return np.array([[c + x * x * (1 - c), x * y * (1 - c) - z * s, x * z * (1 - c) + y * s], [y * x * (1 - c) + z * s, c + y * y * (1 - c), y * z * (1 - c) - x * s], [z * x * (1 - c) - y * s, z * y * (1 - c) + x * s, c + z * z * (1 - c)]])


def allinea(a, b):
    """La rotazione piu' corta che porta a su b."""
    a = a / np.linalg.norm(a); b = b / np.linalg.norm(b); ax = np.cross(a, b); n = np.linalg.norm(ax)
    return np.eye(3) if n < 1e-7 else asse(ax, np.degrees(np.arctan2(n, np.dot(a, b))))


class Corpo:
    """Il corpo in posa: V punti, F triangoli, G gruppi (pesi per pezzo: busto, testa, braccio, avambraccio, coscia, stinco), lato."""
    GRUPPI = ("busto", "testa", "braccio", "avambraccio", "coscia", "stinco")

    def __init__(s, spalle=1.0, presa=1.0, apri=6.0, uomo=1.0):
        z = np.load(FILE)
        def carica(k, scala):
            X = lambda p: np.stack([p[:, 1], -p[:, 0], p[:, 2]], 1) * scala      # la base guarda verso Y
            return X(z[k + "v"].astype(float)), z[k + "t"].astype(int), z[k + "m"], z[k + "wi"].astype(int), z[k + "ww"].astype(float), [str(q) for q in z[k + "bn"]], z[k + "bp"].astype(int), X(z[k + "bx"].astype(float))
        V, T, M, WI, WW, BN, BP, BX = carica("b", KB)
        fV, fT, fM, fWI, fWW, fBN, fBP, fBX = carica("f", K)
        s.giunti = {}
        idx = {n: i for i, n in enumerate(BN)}; fidx = {n: i for i, n in enumerate(fBN)}
        figli = [[] for _ in BN]
        for i, p in enumerate(BP):
            if p >= 0: figli[p].append(i)
        def ramo(i):
            out = [i]
            for c in figli[i]: out += ramo(c)
            return out
        def peso(ids):
            m = np.zeros(len(BN), bool); m[ids] = True
            return (WW * m[WI]).sum(1)
        # 1. il torso si allarga fino alle spalle della testa; le braccia si spostano con la spalla
        wa = {l: peso(ramo(idx["upperarm_" + l])) for l in "lr"}
        def largo(p):
            k = np.clip((p[:, 2] - 100 * K) / (28 * K), 0, 1); k = k * k * (3 - 2 * k)
            q = p.copy(); q[:, 1] *= 1 + (0.15 * spalle + (spalle - 1) * 1.0) * k
            return q
        Vt = largo(V); BXt = largo(BX); BX2 = BXt.copy()
        for l in "lr":
            j = idx["upperarm_" + l]; tgt = fBX[fidx["upperarm_" + l]] * np.array([1, 1 + (spalle - 1) * 1.1, 1])
            d = tgt - BX[j]
            r = ramo(j); BX2[r] = BX[r] + d
            Vt = Vt * (1 - wa[l])[:, None] + (V + d) * wa[l][:, None]
        V = Vt; BX = BX2
        if uomo > 0:
            # la corporatura maschile: petto piatto (si liscia e si schiaccia), vita piu' larga, fianchi piu' stretti
            x, zz = Vt[:, 0], Vt[:, 2] / KB
            sopra = np.clip((zz - 101) / 5, 0, 1) * np.clip((127 - zz) / 5, 0, 1) * np.clip((x - 2) / 4, 0, 1) * (1 - np.clip(wa["l"] + wa["r"], 0, 1)) * uomo
            lim = np.interp(zz, [98, 104, 110, 116, 122, 128], [10.4, 11.2, 12.2, 12.8, 12.2, 10.6]) * KB / 1.163 - 0.016 * Vt[:, 1] ** 2
            Vt[:, 0] = x + sopra * (np.minimum(x, lim) - x) * 0.92
            wb = 1 - np.clip(wa["l"] + wa["r"], 0, 1)
            Vt[:, 1] *= 1 + uomo * wb * np.interp(zz, [40, 70, 84, 92, 99, 106, 114], [0, -0.03, -0.09, -0.05, 0.10, 0.10, 0.02])
            E = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]); E = np.concatenate([E, E[:, ::-1]]); gr = np.maximum(np.bincount(E[:, 0], minlength=len(Vt)), 1)
            for _ in range(30):
                m = np.stack([np.bincount(E[:, 0], Vt[E[:, 1], k], len(Vt)) for k in range(3)], 1) / gr[:, None]
                Vt += (m - Vt) * (0.6 * np.clip(sopra * 1.3, 0, 1))[:, None]
        # 2. la posa: una matrice per osso
        R = np.stack([np.eye(3)] * len(BN)); O = np.zeros((len(BN), 3))      # p -> R p + O
        def dove(i): return R[i] @ BX[i] + O[i]
        def gira(i, Q, ids=None):
            c = dove(i)
            for j in ids or ramo(i):
                R[j] = Q @ R[j]; O[j] = Q @ O[j] + c - Q @ c
        for l, lato in (("l", -1), ("r", 1)):
            U, A, H = idx["upperarm_" + l], idx["lowerarm_" + l], idx["hand_" + l]
            giu = np.array([0.0, lato * np.sin(np.radians(apri)), -np.cos(np.radians(apri))])
            gira(U, allinea(dove(A) - dove(U), giu)); gira(A, allinea(dove(H) - dove(A), giu))
            # la mano: dritta con l'avambraccio, il pollice in avanti
            med = idx["middle_01_" + l]; gira(H, allinea(dove(med) - dove(H), giu))
            lat = dove(idx["index_01_" + l]) - dove(idx["pinky_01_" + l]); lat -= giu * np.dot(lat, giu); av = np.array([1.0, 0, 0])
            gira(A, np.eye(3)); ang = np.degrees(np.arctan2(np.dot(np.cross(lat, av), giu), np.dot(lat, av)))
            # la torsione si divide fra avambraccio e polso
            gira(H, asse(giu, ang))
            if presa > 0:
                for f, (a1, a2, a3) in {"index": (62, 86, 50), "middle": (68, 88, 55), "ring": (72, 88, 55), "pinky": (76, 86, 50)}.items():
                    for k, a in ((1, a1), (2, a2), (3, a3)):
                        j = idx.get("%s_%02d_%s" % (f, k, l))
                        if j is not None: gira(j, asse((1, 0, 0), -lato * a * presa))     # verso il palmo (che guarda il fianco)
                for k, (q, a) in ((1, ((0, 0, 1), 18)), (2, ((1, 0, 0), 30)), (3, ((1, 0, 0), 35))):
                    j = idx.get("thumb_%02d_%s" % (k, l))
                    if j is not None: gira(j, asse(q, -lato * a * presa))
            # le gambe dritte sotto l'anca
            TH, C, FO = idx["thigh_" + l], idx["calf_" + l], idx["foot_" + l]
            g = np.array([0, lato * 0.012, -1.0])
            gira(TH, allinea(dove(C) - dove(TH), g)); gira(C, allinea(dove(FO) - dove(C), g)); gira(FO, R[FO].T)
            for n, b in (("spalla", U), ("gomito", A), ("polso", H), ("anca", TH), ("ginocchio", C), ("caviglia", FO), ("nocca", med)): s.giunti[n + ("S" if lato < 0 else "D")] = dove(b)
        P = np.zeros_like(V)
        for j in range(WI.shape[1]):
            b = WI[:, j]; P += WW[:, j:j + 1] * (np.einsum("nij,nj->ni", R[b], V) + O[b])
        # 3. i gruppi
        G = np.zeros((len(P) + len(fV), 6)); L = np.zeros(len(P) + len(fV), int)
        nb = len(P)
        for l, lato in (("l", -1), ("r", 1)):
            a, b, c, d = (peso(ramo(idx[n + "_" + l])) for n in ("upperarm", "lowerarm", "thigh", "calf"))
            G[:nb, 2] += a - b; G[:nb, 3] += b; G[:nb, 4] += c - d; G[:nb, 5] += d
            L[:nb][(a + c) > 0.5] = lato
        G[:nb, 0] = 1 - G[:nb, 1:].sum(1)
        # 4. la testa vera
        fn = {i: n for i, n in enumerate(fBN)}
        fb = np.array([n.startswith(("FACIAL", "head", "neck")) for n in fBN])
        G[nb:, 1] = (fWW * fb[fWI]).sum(1); G[nb:, 0] = 1 - G[nb:, 1]
        fV = fV.copy(); kk = (spalle - 1) * 1.1 * (1 - G[nb:, 1]); fV[:, 1] *= 1 + kk
        s.V = np.concatenate([P, fV]); s.F = np.concatenate([T, fT + nb]); s.M = np.concatenate([np.zeros(len(T), int), fM + 1]); s.G = G; s.L = L; s.nb = nb
        s.mat = ["corpo"] + [str(q) for q in z["fmat"]]
        s.giunti["collo"] = fBX[fidx["neck_01"]]; s.giunti["testa"] = fBX[fidx["head"]]
        z0 = s.V[:, 2].min(); s.V[:, 2] -= z0
        for q in s.giunti.values(): q[2] -= z0

        # il verso dei triangoli: fuori (coordinate di Blender, con la Y opposta), e le normali
        W = s.V * [1, -1, 1]; a, b, c = (W[s.F[:, k]] for k in range(3))
        k = np.arange(len(s.F)) < len(T)
        for m in (k, ~k):
            if np.einsum("ij,ij->i", a[m] - W.mean(0), np.cross(b[m] - a[m], c[m] - a[m])).sum() < 0: s.F[m] = s.F[m][:, ::-1]


def normali(V, F):
    W = V * [1, -1, 1]; n = np.cross(W[F[:, 1]] - W[F[:, 0]], W[F[:, 2]] - W[F[:, 0]])
    N = np.stack([sum(np.bincount(F[:, k], n[:, j], len(V)) for k in range(3)) for j in range(3)], 1) * [1, -1, 1]
    return N / np.maximum(np.linalg.norm(N, axis=1), 1e-9)[:, None]


def vicini(F, n):
    E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); E = np.unique(np.concatenate([E, E[:, ::-1]]), axis=0)
    return E, np.maximum(np.bincount(E[:, 0], minlength=n), 1)


def liscia(V, F, k=0.5, volte=5, peso=None):
    """Liscia i punti (o un dato per punto). peso: quanto, punto per punto."""
    X = V[:, None].astype(float) if V.ndim == 1 else V.astype(float).copy(); E, g = vicini(F, len(X)); w = k if peso is None else (k * peso)[:, None]
    for _ in range(volte):
        m = np.stack([np.bincount(E[:, 0], X[E[:, 1], j], len(X)) for j in range(X.shape[1])], 1) / g[:, None]
        X += (m - X) * w
    return X[:, 0] if V.ndim == 1 else X


def prendi(F, tieni, *dati):
    """Solo i triangoli coi tre punti in 'tieni' -> (F nuovi, dati ridotti...)."""
    f = F[tieni[F].all(1)]; u, inv = np.unique(f, return_inverse=True)
    return (inv.reshape(f.shape),) + tuple(d[u] for d in dati)


def dividi(F, *dati):
    """Ogni triangolo in quattro; i dati nei punti nuovi sono le medie."""
    E = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1); u, inv = np.unique(E, axis=0, return_inverse=True)
    n = len(dati[0]); m = len(F); a, b, c = (n + inv.reshape(-1)[k * m:(k + 1) * m] for k in range(3))
    G = np.concatenate([np.stack(q, 1) for q in ((F[:, 0], a, c), (a, F[:, 1], b), (c, b, F[:, 2]), (a, b, c))])
    return (G,) + tuple(np.concatenate([d, (d[u[:, 0]] + d[u[:, 1]]) * 0.5]) for d in dati)


def bordo(F):
    """I lati aperti, nel verso del triangolo."""
    E = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]); S = np.sort(E, 1); u, inv, c = np.unique(S, axis=0, return_inverse=True, return_counts=True)
    return E[c[inv.reshape(-1)] == 1]

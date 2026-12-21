# EYE IN THE SKY - (Claude di Manu) GLI UMANI, rifatti sul corpo vero (Tools/umani_base.py).
#
# Seguaci (rossi: soldato, civile, costruttore) e gente senza bandiera (predone, civili, costruttore).
# Tutto nasce dal corpo: la tuta di muscoli e' la pelle con le fibre scavate, le piastre si appoggiano al corpo, le stoffe
# sono stoffa simulata (pieghe vere). Poi ogni strato si taglia nei pezzi dello scheletro.
#
# LO SCHELETRO (cm, dal bacino a 96 da terra): SPALLA, GOMITO (braccio 27.7), PUGNO (avambraccio 33.2), ANCA, coscia 46.8,
# stinco 50.8 fino a terra, COLLO.
import math
import numpy as np
import bpy
from mathutils import Vector, noise
from mathutils.bvhtree import BVHTree
from modelli_lib import *
import umani_base as UB
from umani_base import normali, liscia, prendi, dividi, bordo

BACINO = 96.0
SPALLA = V(-2.2, 20.3, 146.1 - BACINO)
ANCA = V(2.7, 11.1, 97.6 - BACINO)
COLLO = V(-1.3, 0, 154.8 - BACINO)
L1, L2, LC, LS = 27.7, 33.2, 46.8, 50.8
S = (-1, 1)
_corpi = {}


def corpo(spalle=1.07, uomo=1.0, presa=1.0):
    k = (spalle, uomo, presa)
    if k not in _corpi:
        c = UB.Corpo(spalle=spalle, uomo=uomo, presa=presa)
        tieni = np.ones(len(c.F), bool)
        for i, n in enumerate(c.mat):
            if i and n.startswith(("teeth", "saliva", "eyeshell", "eyelash", "eyeEdge", "cartilage")): tieni[c.M == i] = False
        c.F = c.F[tieni]; c.M = c.M[tieni]; c.N = normali(c.V, c.F)
        c.L = np.where(c.V[:, 1] >= 0, 1, -1)
        c.bvh = BVHTree.FromPolygons([Vector(p) for p in c.V], [tuple(int(i) for i in f) for f in c.F[c.M == 0]])
        _corpi[k] = c
    return _corpi[k]


class Strato:
    """Una pelle: punti nel mondo (in piedi, braccia giu'), triangoli, colore, dati (luce, ruvido, metallo, tinta), pesi dei pezzi."""
    def __init__(s, V_, F, G, mat):
        s.V = V_.copy(); s.F = F; s.G = G; s.mat = mat
        s.C = np.tile(mat.col, (len(V_), 1)); s.D = np.tile([mat.glow, mat.rough, mat.metal, mat.tint], (len(V_), 1)).astype(float)

    def tingi(s, w, mat, quanto=1.0):
        """Dipinge un altro materiale dove w (0..1)."""
        w = np.clip(w * quanto, 0, 1)[:, None]
        s.C = s.C * (1 - w) + mat.col * w; s.D = s.D * (1 - w) + np.array([mat.glow, mat.rough, mat.metal, mat.tint]) * w


def aggiungi(p, V_, F, C, D, mat):
    """Nel Pezzo com'e' (gia' girato giusto)."""
    n = len(V_); p.v.append(V_); p.f += [tuple(int(i) + p.n for i in f) for f in F]; p.c.append(C.copy()); p.d.append(D.copy()); p.mats.append((p.n, p.n + n, mat)); p.n += n


def telaio(pezzo, c=None):
    """(R, origine nel mondo) del pezzo destro: locale = (P - o) @ R."""
    c = c or corpo(); g = c.giunti
    if pezzo == "busto": return np.eye(3), V(0, 0, BACINO)
    if pezzo == "testa": return np.eye(3), V(0, 0, BACINO) + COLLO
    a, b = {"braccio": ("spallaD", "gomitoD"), "avambraccio": ("gomitoD", "polsoD"), "coscia": ("ancaD", "ginocchioD"), "stinco": ("ginocchioD", "cavigliaD")}[pezzo]
    d = unit(g[b] - g[a]); z = -d; x = unit(V(1, 0, 0) - z * z[0]) if pezzo in ("braccio", "avambraccio", "coscia") else V(1, 0, 0)
    if pezzo == "stinco": z = V(0, 0, 1)
    return np.stack([x, np.cross(z, x), z], 1), g[a].copy()


def taglia(p, st, pezzo, orlo=1.2, sopra=4.0, c=None):
    """Dello strato prende la parte di quel pezzo (a destra per gli arti), con un po' di sormonto nelle giunture."""
    R, o = telaio(pezzo, c); Q = (st.V - o) @ R; G = st.G; destra = st.V[:, 1] > 0
    if pezzo == "busto": t = (1 - G[:, 0] - G[:, 1] < 0.93) & (G[:, 1] < 0.6)
    elif pezzo == "testa": t = G[:, 1] > 0.02
    elif pezzo == "braccio": t = destra & (G[:, 2] + G[:, 3] > 0.22) & (Q[:, 2] > -L1 - sopra)
    elif pezzo == "avambraccio": t = destra & (G[:, 3] + G[:, 2] > 0.5) & (Q[:, 2] < sopra * 0.8)
    elif pezzo == "coscia": t = destra & (G[:, 4] + G[:, 5] > 0.30) & (Q[:, 2] > -LC - sopra)
    else: t = destra & (G[:, 5] + G[:, 4] > 0.5) & (Q[:, 2] < sopra)
    F, Q, C, D = prendi(st.F, t, Q, st.C, st.D)
    if not len(F): return p
    aggiungi(p, Q, F, C, D, st.mat)
    if orlo:
        # l'orlo girato verso dentro: si vede lo spessore, non il vuoto
        N = normali(Q, F); B = bordo(F); u, inv = np.unique(B, return_inverse=True); inv = inv.reshape(B.shape); n = len(u)
        giu = Q[u] - N[u] * orlo; q = np.concatenate([Q[u], giu]); f = np.concatenate([np.stack([inv[:, 1], inv[:, 0], n + inv[:, 0]], 1), np.stack([inv[:, 1], n + inv[:, 0], n + inv[:, 1]], 1)])
        aggiungi(p, q, f, np.concatenate([C[u] * 0.85, C[u] * 0.7]), np.concatenate([D[u], D[u]]), st.mat)
    return p


# ----------------------------------------------------------------------
# I MUSCOLI (lato destro; si specchiano): punti sulla pelle, larghezza
# ----------------------------------------------------------------------
MUSCOLI = [
    ((9, 2, 141), (8, 11, 144), (1, 19, 142), 4.6), ((11, 2, 134.5), (10, 11, 137), (2, 18.5, 138), 5.2), ((11, 2.5, 128.5), (10, 11, 130), (4, 17.5, 133.5), 4.4),
    ((11, 1.8, 121), (11, 4.5, 121.4), (10, 7.8, 122), 3.4), ((11, 1.8, 114.4), (11, 4.5, 114.8), (10, 7.8, 115.4), 3.4), ((11, 1.8, 107.6), (11, 4.5, 108), (10, 7.8, 108.8), 3.4), ((10, 1.8, 100.4), (10, 4.5, 101), (9, 7.8, 102.4), 3.4),
    ((8, 10, 121), (4, 14, 124), (0, 16, 128), 3.2), ((8, 10.5, 114), (4, 14, 117), (0, 15.5, 121), 3.2), ((8, 10.5, 107), (4, 14, 110), (0, 15.5, 114), 3.2), ((8, 11, 100), (4, 15, 103), (0, 16, 107), 3.2),
    ((-3, 17, 136), (-8, 13, 121), (-9, 6, 106), 6.4), ((-6, 3, 156), (-5, 9, 152), (-2, 16, 149.5), 4.6), ((-10, 3.5, 147), (-11, 8, 142), (-9, 15, 141), 5.0), ((-10, 3.5, 133), (-10, 4, 118), (-10, 4, 104), 4.0),
    ((2, 20, 148), (4, 24, 138), (1, 26, 127), 4.0), ((-2, 23, 149), (-2, 28, 139), (-2, 27, 127), 4.0), ((-7, 20, 148), (-7, 25, 138), (-4, 27, 127), 4.0),
    ((3, 22, 136), (4, 23.5, 127), (2, 24, 118), 3.8), ((-7, 22, 136), (-7, 24.5, 127), (-6, 25, 118), 4.0), ((-2, 28, 128), (-2, 28, 123), (-2, 27, 118), 2.6), ((-2, 18, 136), (-2, 20, 127), (-2, 21, 118), 3.4),
    ((2, 24, 118), (3, 26, 108), (1, 26.5, 95), 3.0), ((-6, 25, 118), (-6, 27, 107), (-4, 27, 95), 3.0), ((-2, 28, 118), (-2, 30, 108), (-2, 29, 95), 2.8), ((-2, 21, 117), (-2, 22, 107), (-2, 23, 95), 3.0),
    ((10, 11, 96), (12, 12, 78), (9, 12, 58), 4.6), ((5, 18, 94), (7, 19, 78), (6, 16, 58), 4.6), ((9, 5, 84), (10, 6.5, 70), (8, 7.5, 57), 4.2), ((2, 3, 88), (3, 3.5, 74), (2, 6, 57), 4.4), ((1, 19, 100), (0, 20, 84), (-1, 18, 60), 3.8),
    ((-8, 14, 86), (-7, 15.5, 72), (-5, 15, 54), 4.6), ((-8, 7, 86), (-7, 7.5, 72), (-5, 8, 54), 4.6), ((-9, 4, 98), (-10, 10, 94), (-7, 15, 88), 6.5),
    ((-5, 15.5, 50), (-8, 16, 39), (-4, 13, 18), 4.0), ((-5, 8.5, 50), (-8, 8.5, 38), (-4, 10.5, 18), 4.0), ((7, 13.5, 46), (6.5, 14, 32), (5, 12.5, 12), 3.2), ((1, 18, 47), (0, 17.5, 32), (0, 15.5, 12), 3.0), ((4, 8, 46), (3.5, 8, 30), (2, 9.5, 12), 3.2)]


def fibre(P, N, c, n_fib=5.5):
    """Per ogni punto: rilievo (cm), solco (0..1), fibra (0..1) dei muscoli."""
    A = P * [1, 0, 1]; A[:, 1] = np.abs(P[:, 1]); NN = N.copy(); NN[:, 1] *= np.where(P[:, 1] < 0, -1, 1)
    best = np.full((len(P), 2), 1e9); lat = np.zeros(len(P)); tt = np.zeros(len(P))
    for m in MUSCOLI:
        q = spline([V(*a) for a in m[:3]], 11); Rm = m[3]
        q = np.array([np.array(c.bvh.find_nearest(Vector(a))[0]) for a in q])
        d = np.linalg.norm(A[:, None, :] - q[None], axis=2); i = d.argmin(1); t = i / 10.0
        prof = 0.62 + 0.38 * np.sin(np.clip(t, 0.02, 0.98) * PI) ** 0.6
        dd = d[np.arange(len(P)), i] / (Rm * prof)
        T = np.gradient(q, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]
        l = np.einsum("ij,ij->i", A - q[i], np.cross(T[i], NN)) / Rm
        primo = dd < best[:, 0]
        best[:, 1] = np.where(primo, best[:, 0], np.minimum(best[:, 1], dd)); lat = np.where(primo, l, lat); tt = np.where(primo, t, tt); best[:, 0] = np.where(primo, dd, best[:, 0])
    k = np.clip((best[:, 1] - best[:, 0]) / 0.34, 0, 1); k = k * k * (3 - 2 * k); fuori = np.clip((best[:, 0] - 1.15) / 0.35, 0, 1)
    f = 0.5 + 0.5 * np.cos(lat * n_fib * 2.2 + np.sin(tt * 6) * 0.6); f = np.abs(f) ** 0.6
    return (1 - np.clip(best[:, 0], 0, 1) ** 2) * k, 1 - k * (1 - fuori), f


def tuta_muscoli(c, mat, scuro, gonfia=1.0):
    """La pelle diventa una tuta di muscoli: la forma e' quella del corpo (un poco gonfiata), con i solchi scuri fra i fasci
    e le fibre sottili per il lungo, come nel riferimento 17."""
    m = (c.M == 0); k = np.zeros(len(c.V), bool); k[np.unique(c.F[m])] = True
    F, P, G = prendi(c.F, k, c.V, c.G); F, P, G = dividi(F, P, G); N = normali(liscia(P, F, 0.5, 2), F)
    ril, sol, fib = fibre(P, N, c)
    sol = liscia(sol, F, 0.5, 2)
    mano = np.clip((95 - P[:, 2]) / 3, 0, 1) * (G[:, 3] > 0.5); piede = np.clip((14 - P[:, 2]) / 4, 0, 1); via = np.clip(1 - mano - piede, 0, 1)
    # piu' massa su spalle, petto e braccia
    massa = gonfia * (0.5 + 0.6 * np.clip((P[:, 2] - 118) / 20, 0, 1) + 0.5 * (G[:, 2] + G[:, 3] * 0.6))
    h = (massa + 0.25 * ril - 0.55 * sol + 0.10 * (fib - 0.5) * (1 - sol)) * via + 0.25
    s = Strato(P + N * h[:, None], F, G, mat)
    s.C *= (0.78 + 0.32 * fib * (1 - sol))[:, None]; s.tingi(np.clip(sol * 1.4 - 0.25, 0, 1) * via, scuro); s.tingi(mano + piede, scuro)
    return s, N


# ----------------------------------------------------------------------
# PIASTRE appoggiate al corpo
# ----------------------------------------------------------------------
def piastra(p, mat, b, c, az, zz, off=0.5, thick=1.1, trim=None, trim_r=0.45, nu=14, nv=10, lo=None, hi=None, stringi=None, puff=0.0, raggio=9.0, shade=None, morbida=0.65):
    """Una piastra appoggiata alla superficie b (BVH), attorno all'asse verticale per c=(x,y): az gradi (0 = davanti, 90 = destra), zz altezze.
    lo(s)/hi(s): quanto salgono i bordi (cm), s da -1 a 1; stringi(w): quanto si stringe salendo (w 0..1)."""
    def fn(u, w):
        s = 2 * u - 1; k = 1.0 if stringi is None else stringi(w)
        a = math.radians((az[0] + az[1]) / 2 + (az[1] - az[0]) / 2 * s * k)
        z0 = zz[0] + (lo(s) if lo else 0); z1 = zz[1] + (hi(s) if hi else 0); z = z0 + (z1 - z0) * w
        d = V(math.cos(a), math.sin(a), 0); o = V(c[0], c[1], z)
        h = b.ray_cast(Vector(o + d * 60), Vector(-d), 59.0)
        if h[0] is None: P, N = o + d * raggio, d
        else:
            P = np.array(h[0]); N = np.array(h[1]); N = N if np.dot(N, d) > 0 else -N; N = unit(N * (1 - morbida) + d * morbida)
        return P + N * off, N
    # si liscia la griglia: la piastra e' rigida, non segue ogni fibra
    G = np.array([[np.concatenate(fn(i / (nu - 1), j / (nv - 1))) for j in range(nv)] for i in range(nu)])
    for _ in range(3):
        H = G.copy(); H[1:-1] += (G[2:] + G[:-2] - 2 * G[1:-1]) * 0.22; H[:, 1:-1] += (G[:, 2:] + G[:, :-2] - 2 * G[:, 1:-1]) * 0.22; G = H
    def g(u, w):
        q = G[min(nu - 1, int(round(u * (nu - 1)))), min(nv - 1, int(round(w * (nv - 1))))]; return q[:3], unit(q[3:])
    return grid_plate(p, mat, g, nu, nv, thick, trim, trim_r, puff, shade)


def cupola(p, mat, b, c, az, el, off=0.6, thick=1.2, trim=None, trim_r=0.45, nu=14, nv=10, lo=None, hi=None, R=None, puff=0.0, raggio=8.0, morbida=0.7):
    """Una piastra su raggi che escono da c: az (0 avanti, 90 destra) ed el (gradi su) dell'asse girato da R."""
    R = np.eye(3) if R is None else R; c = V(*c)
    def fn(u, w):
        s = 2 * u - 1; e0 = el[0] + (lo(s) if lo else 0); e1 = el[1] + (hi(s) if hi else 0)
        a = math.radians(az[0] + (az[1] - az[0]) * u); e = math.radians(e0 + (e1 - e0) * w)
        d = R @ V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e))
        h = b.ray_cast(Vector(c + d * 60), Vector(-d), 59.0)
        if h[0] is None: P, N = c + d * raggio, d
        else:
            P = np.array(h[0]); N = np.array(h[1]); N = N if np.dot(N, d) > 0 else -N; N = unit(N * (1 - morbida) + d * morbida)
        return P + N * off, N
    G = np.array([[np.concatenate(fn(i / (nu - 1), j / (nv - 1))) for j in range(nv)] for i in range(nu)])
    for _ in range(3):
        H = G.copy(); H[1:-1] += (G[2:] + G[:-2] - 2 * G[1:-1]) * 0.22; H[:, 1:-1] += (G[:, 2:] + G[:, :-2] - 2 * G[:, 1:-1]) * 0.22; G = H
    def g(u, w):
        q = G[min(nu - 1, int(round(u * (nu - 1)))), min(nv - 1, int(round(w * (nv - 1))))]; return q[:3], unit(q[3:])
    return grid_plate(p, mat, g, nu, nv, thick, trim, trim_r, puff)


def sulla(b, pts, off=1.0, n=None):
    """I punti (curva morbida) appoggiati alla superficie piu' vicina, un poco fuori."""
    pts = spline(pts, n or max(2, 4 * len(pts))) if len(pts) > 1 else pts
    out = []
    for q in pts:
        h = b.find_nearest(Vector(q)); P = np.array(h[0]); d = unit(np.array(q) - P) if np.linalg.norm(np.array(q) - P) > 1e-3 else np.array(h[1])
        out.append(P + unit(np.array(h[1]) if np.dot(h[1], d) > 0 else -np.array(h[1])) * off)
    return np.array(out)


def locale(p, pezzo, fn):
    """Accessori costruiti nel mondo (in piedi) e poi portati nel pezzo."""
    q = Pezzo(); fn(q); R, o = telaio(pezzo); return p.join(q, R.T, -(R.T @ o))


def bvh_di(*strati):
    P, F, n = [], [], 0
    for s in strati: P += [Vector(q) for q in s.V]; F += [tuple(int(i) + n for i in f) for f in s.F]; n += len(s.V)
    return BVHTree.FromPolygons(P, F)


def bvh_parte(st, i, destra=True, soglia=0.4):
    """La superficie di una parte sola (pesi G: 0 busto, 1 testa, 2 braccio, 3 avambraccio, 4 coscia, 5 stinco):
    cosi' i raggi delle piastre non sbattono sul braccio o sull'altra gamba."""
    ii = i if isinstance(i, (list, tuple)) else [i]
    k = st.G[:, ii].sum(1) > soglia
    if destra and min(ii) >= 2: k &= st.V[:, 1] > 0
    f = k[st.F].all(1); P = [Vector(q) for q in st.V]
    return BVHTree.FromPolygons(P, [tuple(int(j) for j in x) for x in st.F[f]])


def stivali(c, mat, suola, alto=26.0, off=1.3):
    """Lo stivale (piede destro): l'involucro convesso del piede vero, poi riavvicinato al piede dove resta lontano
    (arco, caviglia). Le dita spariscono sotto una punta piena."""
    import bmesh
    k = (c.V[:, 2] < alto) & (c.G[:, 5] > 0.3) & (c.V[:, 1] > 0)
    P0 = c.V[k]; bm = bmesh.new()
    for q in P0: bm.verts.new(Vector(q))
    r = bmesh.ops.convex_hull(bm, input=list(bm.verts))
    bmesh.ops.delete(bm, geom=list(set(r["geom_interior"]) | set(r["geom_unused"])), context='VERTS')
    bmesh.ops.triangulate(bm, faces=list(bm.faces))
    for _ in range(3):
        lunghi = [e for e in bm.edges if e.calc_length() > 1.6]
        if not lunghi: break
        bmesh.ops.subdivide_edges(bm, edges=lunghi, cuts=1, use_grid_fill=True); bmesh.ops.triangulate(bm, faces=list(bm.faces))
    bm.verts.index_update()
    P = np.array([v.co[:] for v in bm.verts]); F = np.array([[v.index for v in f.verts] for f in bm.faces]); bm.free()
    if np.mean(np.sum((P - P.mean(0)) * normali(P, F), 1) > 0) < 0.5: F = F[:, ::-1].copy()   # le facce verso fuori (come la pelle)
    kf = np.zeros(len(c.V), bool); kf[k] = True; ff = c.F[kf[c.F].all(1)]
    bp = BVHTree.FromPolygons([Vector(q) for q in c.V], [tuple(int(j) for j in x) for x in ff])
    Q = P.copy()
    for i, q in enumerate(P):
        h = bp.find_nearest(Vector(q))
        if h[0] is None: continue
        d = np.linalg.norm(q - np.array(h[0])); punta = np.clip((q[0] - 8) / 5, 0, 1)
        # sulle dita resta l'involucro; altrove si torna vicino al piede
        t = np.clip((d - 1.2) / 2.5, 0, 1) * (1 - punta)
        Q[i] = q * (1 - t) + (np.array(h[0]) + np.array(h[1]) * off) * t
    Q = liscia(Q, F, 0.5, 6); N = normali(Q, F)
    Q = Q + N * (0.6 + 0.4 * np.clip((Q[:, 0] - 6) / 6, 0, 1))[:, None]; Q[:, 2] = np.maximum(Q[:, 2], 1.6)
    Q += N * (0.35 * np.sin(Q[:, 2] * 1.5 + np.sin(np.arctan2(Q[:, 1] - 12, Q[:, 0]) * 2) * 1.4) * np.clip(1 - np.abs(Q[:, 2] - 13) / 8, 0, 1))[:, None]
    # il bordo in alto: si tolgono i triangoli del tappo
    alto_ = Q[F][:, :, 2].min(1) > alto - 1.5; F = F[~alto_]
    G = np.zeros((len(Q), 6)); G[:, 5] = 1
    return Strato(Q, F, G, mat)


def suola(p, c, mat, st):
    """La suola: il contorno dello stivale, spesso 2.6 cm, coi tasselli."""
    P = st.V[(st.V[:, 1] > 0) & (st.V[:, 2] < 5)][:, :2]; cx = P.mean(0); n = 44; pts = []
    for k in range(n):
        a = 2 * PI * k / n; d = np.array([math.cos(a), math.sin(a)]); pts.append(cx + d * (((P - cx) @ d).max() * 0.985 + 0.25))
    # inviluppo convesso -> un filo stretto a meta' piede
    pts = np.array(pts); m = np.clip(1 - np.abs(pts[:, 0] - 3) / 7, 0, 1); pts[:, 1] = cx[1] + (pts[:, 1] - cx[1]) * (1 - 0.10 * m)
    vs = []; F = []
    for z, q in ((0.0, 0.97), (0.5, 1.0), (2.2, 1.0), (2.8, 0.96)): vs += [V(*(cx + (r - cx) * q), z) for r in pts]
    for i in range(3):
        for j in range(n): F.append((i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j))
    F.append(tuple(range(n - 1, -1, -1))); F.append(tuple(3 * n + j for j in range(n))); p.add(np.array(vs), F, mat)


# ----------------------------------------------------------------------
# STOFFA SIMULATA
# ----------------------------------------------------------------------
def stoffa(c, F, P, fermo, cresce=0.05, passi=45, rigida=12.0, peso=0.25):
    """Simula la stoffa P,F sul corpo: fermo (0..1) = cucita; cresce = quanta stoffa in piu' (fa le pieghe)."""
    sc = bpy.context.scene; K = 0.01
    def ogg(nome, V_, F_):
        me = bpy.data.meshes.new(nome); me.from_pydata((V_ * [K, -K, K]).tolist(), [], F_.tolist()); o = bpy.data.objects.new(nome, me); sc.collection.objects.link(o); return o
    k = np.zeros(len(c.V), bool); k[np.unique(c.F[c.M <= 1])] = True; cf, cv = prendi(c.F, k, c.V)
    co = ogg("corpo_c", cv, cf); m = co.modifiers.new("c", 'COLLISION'); co.collision.thickness_outer = 0.004; co.collision.cloth_friction = 12
    o = ogg("stoffa", P, F); vg = o.vertex_groups.new(name="fermo")
    for i, w in enumerate(fermo):
        if w > 0.001: vg.add([i], float(w), 'REPLACE')
    cl = o.modifiers.new("s", 'CLOTH'); st = cl.settings
    st.quality = 6; st.mass = peso; st.tension_stiffness = rigida; st.compression_stiffness = rigida; st.shear_stiffness = rigida * 0.5; st.bending_stiffness = 0.35; st.air_damping = 4
    st.vertex_group_mass = "fermo"; st.pin_stiffness = 3; st.shrink_min = -cresce; st.shrink_max = -cresce
    cs = cl.collision_settings; cs.use_collision = True; cs.distance_min = 0.004; cs.collision_quality = 3; cs.use_self_collision = False
    cl.point_cache.frame_start = 1; cl.point_cache.frame_end = passi + 2
    for f in range(1, passi + 1): sc.frame_set(f)
    dg = bpy.context.evaluated_depsgraph_get(); e = o.evaluated_get(dg).to_mesh(); Q = np.zeros(len(P) * 3); e.vertices.foreach_get("co", Q); Q = Q.reshape(-1, 3) / [K, -K, K]
    sc.frame_set(1); bpy.data.objects.remove(o); bpy.data.objects.remove(co)
    assert np.isfinite(Q).all(), "la stoffa e' esplosa"
    return Q


# ----------------------------------------------------------------------
# I SEGUACI: il soldato (riferimenti 17 e 03)
# ----------------------------------------------------------------------
def rosso_soldato(M):
    """M: i materiali (dal file delle famiglie). -> {pezzo: Pezzo} (lato destro per gli arti)."""
    c = corpo()
    pelle, N = tuta_muscoli(c, M["CARNE"], M["GOMMA"], 1.6)
    st = stivali(c, M["ROSSO"], M["GOMMA"])
    B = [bvh_parte(pelle, i) for i in range(6)]; b = B[0]; bv = bvh_parte(pelle, [0, 4], destra=False)   # bv: busto e cosce, per la cintura
    out = {k: Pezzo() for k in ("busto", "testa", "braccio", "avambraccio", "coscia", "stinco")}
    for k in out:
        if k != "testa": taglia(out[k], pelle, k, orlo=0)
    import copy
    gamba = copy.copy(pelle); gamba.F = pelle.F[pelle.V[pelle.F][:, :, 2].min(1) > 21.0]   # i piedi nudi via: c'e' lo stivale
    out["stinco"] = Pezzo(); taglia(out["stinco"], gamba, "stinco", orlo=0)
    taglia(out["stinco"], st, "stinco", orlo=0.8)
    # --- la testa: casco rosso, la visiera accesa, la maschera col respiratore (riferimento 17)
    k = np.zeros(len(c.V), bool); k[np.unique(c.F[c.M == 1])] = True; k &= c.V[:, 2] > 150
    ff = c.F[(c.M == 1) & k[c.F].all(1)]; bh = BVHTree.FromPolygons([Vector(q) for q in c.V], [tuple(int(j) for j in x) for x in ff])
    def testa(q0):
        # il casco e' piu' grosso della testa vera (sta sopra spalle gonfie): si fa e poi si ingrandisce dal collo
        q = Pezzo(); hc = V(2.5, 0, 170)
        cupola(q, M["ROSSO"], bh, hc, (-180, 180), (14, 89), 1.9, 1.5, M["FERRO"], 0.5, 32, 12, lo=lambda u: -50 * u * u, puff=0.6)
        cupola(q, M["FERRO"], bh, V(2.5, 0, 172.5), (-84, 84), (-9, 12), 1.6, 1.2, None, 0.4, 18, 5)
        cupola(q, M["VENA_R"], bh, V(2.5, 0, 172.5), (-62, 62), (-5, 8), 2.7, 0.6, None, 0.3, 14, 4, lo=lambda u: 3 * u * u, hi=lambda u: -2 * u * u)
        cupola(q, M["FERRO"], bh, hc, (-80, 80), (-62, -11), 1.9, 1.4, M["NERO"], 0.45, 16, 8, hi=lambda u: -5 * u * u, puff=0.5)
        cyl(q, M["NERO"], (14.6, 0, 160.5), (18.8, 0, 159.6), 2.9, 2.5, 16); cyl(q, M["FERRO"], (18.6, 0, 159.6), (19.4, 0, 159.4), 2.3, 2.1, 16)
        for s_ in S:
            cyl(q, M["NERO"], (11.5, s_ * 6.4, 161.5), (14.5, s_ * 9.4, 160), 2.2, 1.9, 14); cyl(q, M["ACCIAIO"], (14.3, s_ * 9.2, 160.1), (14.9, s_ * 9.8, 159.8), 2.0, 1.8, 14)
            cyl(q, M["FERRO"], (0, s_ * 9.6, 170), (0, s_ * 11.6, 170), 3.4, 3.0, 18)
            for j in range(3):
                cupola(q, M["ROSSO"] if j!=1 else M["FERRO"], bh, hc,
                       (s_*(40+30*j),s_*(66+30*j)), (20,56-5*j),3.1,0.7,M["ACCIAIO"],0.18,7,5)
            tube(q, M["GOMMA"], [V(0,s_*10,170),V(-7,s_*10,163),V(-6,s_*6,155)],1.2,0.85,8,15,ridges=7)
        cyl(q,M["FERRO"],(0,11,171),(7,11,171),2.3,2,14)
        cyl(q,M["ACCIAIO"],(7,11,171),(8,11,171),2.1,2.1,14)
        ball(q,M["VENA_R"],(8,11,171),(0.5,1.52,1.52),seg=12,ring=6)
        n = V(-1.3, 0, 152.0); K = 1.13
        q0.join(q, None, n * (1 - K) + V(0, 0, -3.0), K)
        for z in (146, 149, 152): cyl(q0, M["GOMMA"], (-1.6, 0, z - 1.6), (-1.0, 0, z + 1.6), 8.6, 8.6, 22)
    locale(out["testa"], "testa", testa)
    # --- busto: le clavicole d'acciaio a V, lo sterno, il bacino, la cintura, lo zaino delle ali
    def busto(q):
        for s_ in S:
            # Lamelle aderenti ai pettorali, separate dall'occhio centrale.
            for j in range(3):
                piastra(q, M["ROSSO"] if j else M["FERRO"], b, (0,0),
                        (s_*18, s_*(65-j*4)),(122+j*5,127.6+j*5),1.25+j*0.22,0.95,
                        M["ACCIAIO"],0.22,9,4,lo=lambda u: 1.8*u*u)
            tube(q, M["ACCIAIO"], sulla(b, [V(-1, s_ * 19, 148.5), V(5, s_ * 12, 149), V(9.5, s_ * 5, 144), V(11, s_ * 1.5, 138)], 1.0), 1.5, 1.2, 8, 18)
            ball(q, M["FERRO"], sulla(b, [V(-1, s_ * 19, 148.5)], 1.0)[0], 2.6, seg=12, ring=8)
            piastra(q, M["ACCIAIO"], bv, (0, 0), (s_ * 66, s_ * 94), (100, 112), 0.6, 1.0, M["FERRO"], 0.35, 6, 8)
        piastra(q, M["FERRO"], b, (0, 0), (-11, 11), (124, 139), 1.0, 1.2, M["ACCIAIO"], 0.4, 7, 9, lo=lambda u: -abs(u) * 5, stringi=lambda w: 1 - 0.4 * w)
        piastra(q, M["FERRO"], bv, (0, 0), (-58, 58), (84, 97), 0.9, 1.3, M["ACCIAIO"], 0.5, 16, 8, lo=lambda u: 12 * u * u - 2, stringi=lambda w: 0.85 + 0.15 * w)
        piastra(q, M["NERO"], bv, (0, 0), (-178, 178), (96.5, 101), 1.0, 1.0, None, 0.4, 40, 3)
        for s_ in S:
            box(q, M["NERO"], (3, s_ * 15.5, 97), (8, 4.6, 9), bev=0.25); box(q, M["NERO"], (-8, s_ * 13.5, 96), (7, 5, 8), bev=0.25)
        box(q, M["ACCIAIO"], (11.5, 0, 98.5), (2.4, 7, 5.6), bev=0.3); ball(q, M["LUCE_R"], (12.7, 0, 98.5), (0.6, 1.4, 1.4), seg=10, ring=6)
        for k in range(6): box(q, M["ACCIAIO"], (-11.6 - abs(k - 3) * 0.25, 0, 108 + k * 6.2), (3.6, 4.6, 4.0), bev=0.3)
        box(q, M["ROSSO"], (-17.5, 0, 133), (9, 20, 24), bev=0.2); box(q, M["FERRO"], (-22.2, 0, 128), (2.2, 14, 11), bev=0.3)
        for s_ in S:
            cyl(q, M["ACCIAIO"], (-17, s_ * 7, 141), (-19, s_ * 8.5, 156), 2.3, 2.0, 12); cyl(q, M["FERRO"], (-19, s_ * 8.5, 155), (-19.4, s_ * 8.7, 159), 2.6, 2.4, 12)
            cyl(q, M["FERRO"], (-13, s_ * 8.5, 146), (-21, s_ * 9.5, 147), 4.0, 3.4, 16)
        cyl(q, M["GOMMA"], (-2.4, 0, 138), (-1.6, 0, 153), 9.6, 8.4, 24)
        for z in (146.5, 150.0): cyl(q, M["FERRO"], (-2.2, 0, z), (-2.0, 0, z + 2.0), 10.6 - (z - 146.5) * 0.2, 10.4 - (z - 146.5) * 0.2, 26)
        cyl(q, M["FERRO"], (9.5, 0, 133), (13.6, 0, 133), 4.6, 4.2, 24); M["occhio"](q, (13.0, 0, 133), (1, 0, 0), (0, 0, 1), 3.4, M["LUCE_R"], M["CARNE"])
    locale(out["busto"], "busto", busto)
    # --- braccio: la spalla rossa con l'oblo' acceso
    def braccio(q):
        sp = c.giunti["spallaD"]
        for j in range(3):
            cupola(q, M["FERRO"] if j == 0 else M["ROSSO"], bvh_di(pelle), sp,
                   (-68+j*5,68-j*5),(-36+j*15,-18+j*15),1.6+j*0.25,1.1,M["ACCIAIO"],0.2,12,4,R=rot(0,90))
        cupola(q, M["ROSSO"], bvh_di(pelle), sp, (-100, 100), (8, 82), 1.0, 1.4, M["FERRO"], 0.45, 14, 8, R=rot(0, 90), lo=lambda u: 10 * u * u)
        cyl(q, M["ACCIAIO"], sp + V(0, 6.4, -10), sp + V(0, 9.0, -10), 2.4, 2.1, 16); cyl(q, M["LUCE_R"], sp + V(0, 8.9, -10), sp + V(0, 9.4, -10), 1.2, 1.1, 12)
    locale(out["braccio"], "braccio", braccio)
    def avambraccio(q):
        g = c.giunti["polsoD"]; b = B[3]
        piastra(q, M["ROSSO"], b, (g[0], g[1] - 0.5), (60, 200), (98, 112), 0.8, 1.0, M["FERRO"], 0.35, 9, 7, raggio=4.5)
        piastra(q, M["ACCIAIO"], b, (g[0], g[1]), (-178, 178), (93.5, 97), 0.7, 0.9, None, 0.35, 24, 3, raggio=4)
        cyl(q, M["ACCIAIO"], (g[0], g[1] + 3.2, 116), (g[0], g[1] + 5.6, 116), 2.0, 1.8, 14); cyl(q, M["LUCE_R"], (g[0], g[1] + 5.5, 116), (g[0], g[1] + 5.9, 116), 1.0, 0.9, 10)
        for j in range(3):
            piastra(q,M["FERRO"], b,(g[0],g[1]),(66,145),(100+j*3,101.5+j*3),2.1,0.5,None,0.24,8,2,raggio=4.5)
        # le nocche d'acciaio sul guanto
        n = c.giunti["noccaD"]; box(q, M["ACCIAIO"], (n[0] + 1.2, n[1] + 0.8, n[2] - 2.5), (5.5, 3.0, 4.0), bev=0.3)
    locale(out["avambraccio"], "avambraccio", avambraccio)
    def coscia(q):
        a = c.giunti["ancaD"]; b = B[4]
        piastra(q, M["FERRO"], b, (a[0], a[1] + 1), (50, 130), (66, 84), 0.8, 1.0, M["ACCIAIO"], 0.35, 8, 9, raggio=8)
        box(q, M["NERO"], (a[0] - 1, a[1] + 9.2, 78), (10, 3.4, 13), bev=0.3); box(q, M["ACCIAIO"], (a[0] - 1, a[1] + 11, 80), (7, 0.8, 5), bev=0.3)
        piastra(q, M["NERO"], b, (a[0], a[1]), (-178, 178), (78, 81.5), 0.8, 0.9, None, 0.35, 30, 3, raggio=8)
    locale(out["coscia"], "coscia", coscia)
    def stinco(q):
        k = c.giunti["ginocchioD"]; b = bvh_parte(pelle, 5, soglia=0.15)
        cupola(q, M["ACCIAIO"], b, k + V(-2, 0, 0), (-80, 80), (-50, 48), 1.2, 1.7, M["FERRO"], 0.55, 14, 12, lo=lambda u: 18 * u * u, hi=lambda u: -18 * u * u, puff=0.8)
        cupola(q, M["ROSSO"], b, k + V(-2, 0, 0), (-35, 35), (-20, 25), 3.1, 0.8, None, 0.35, 8, 6)
        piastra(q, M["ACCIAIO"], b, (k[0] - 1, k[1]), (-60, 60), (20, 39), 0.9, 1.2, M["FERRO"], 0.45, 12, 12, hi=lambda u: -5 * u * u, stringi=lambda w: 0.8 + 0.2 * w)
        for j in range(3):
            piastra(q,M["FERRO"] if j==0 else M["ROSSO"],b,(k[0]-1,k[1]),(-38,38),
                    (22+j*4.6,26+j*4.6),2.3,0.8,M["NERO"],0.18,7,3,raggio=6)
        suola(q, c, M["GOMMA"], st)
    locale(out["stinco"], "stinco", stinco)
    return out


# ----------------------------------------------------------------------
# LA GENTE: civili, costruttori, predoni (corpo vero, vestiti sopra)
# ----------------------------------------------------------------------
def saldato(c):
    """Le facce del corpo (M 0) e della testa (M 1) in una superficie sola: i punti della testa sul bordo del collo
    prendono il punto del corpo piu' vicino."""
    if hasattr(c, "Fu"): return c.Fu
    from mathutils.kdtree import KDTree
    fb = c.F[c.M == 0]; fh = c.F[c.M == 1]
    bb = np.unique(bordo(fb)); kd = KDTree(len(bb))
    for i, j in enumerate(bb): kd.insert(Vector(c.V[j]), i)
    kd.balance(); mappa = np.arange(len(c.V))
    for j in np.unique(bordo(fh)):
        co, i, d = kd.find(Vector(c.V[j]))
        if d < 1.5: mappa[j] = bb[i]
    fh = mappa[fh]; fh = fh[(fh[:, 0] != fh[:, 1]) & (fh[:, 1] != fh[:, 2]) & (fh[:, 0] != fh[:, 2])]
    c.Fu = np.concatenate([fb, fh]); return c.Fu


def veste(c, sel, off, mat, liscio=10, piega=0.5, gonfia=None, busto=True):
    """Una stoffa sul corpo: sel = per punto del corpo (pelle M 0) dove c'e'; off = quanto sta staccata (cm, o per punto).
    Si liscia (via i dettagli del corpo) e si aggiungono pieghe."""
    k = sel & (c.M_punto <= 1) & (c.M_punto >= 0)
    F, P, G = prendi(saldato(c), k, c.V, c.G)
    if busto:   # il tronco della stoffa va tutto col busto (niente buchi dove il corpo e' gia' coscia)
        t = P[:, 2] > 94; G = G.copy(); G[t, 0] += G[t, 4] + G[t, 5]; G[t, 4:] = 0
    w = np.ones(len(P)); E = bordo(F); w[np.unique(E)] = 0.0
    Q = liscia(P, F, 0.5, liscio, w)
    # il bordo si raddrizza lungo se stesso (niente zig-zag dei triangoli)
    for _ in range(8):
        S_ = np.zeros_like(Q); n_ = np.zeros(len(Q))
        np.add.at(S_, E[:, 0], Q[E[:, 1]]); np.add.at(S_, E[:, 1], Q[E[:, 0]]); np.add.at(n_, E[:, 0], 1); np.add.at(n_, E[:, 1], 1)
        b = n_ > 0; Q[b] += (S_[b] / n_[b, None] - Q[b]) * 0.5
    N = normali(Q, F)
    n = np.array([noise.noise(Vector(q * 0.07)) for q in Q])
    # pieghe: per traverso sulle giunture, per il lungo altrove
    gom = np.exp(-((Q[:, 2] - 118) / 7) ** 2) * (G[:, 2] + G[:, 3]) + np.exp(-((Q[:, 2] - 51) / 8) ** 2) * (G[:, 4] + G[:, 5]) + np.exp(-((Q[:, 2] - 100) / 5) ** 2) * G[:, 0]
    f = piega * (0.35 * np.sin(Q[:, 2] * 1.1 + n * 5) * (0.3 + gom) + 0.25 * n)
    h = off + f + (0 if gonfia is None else gonfia(Q))
    return Strato(Q + N * h[:, None], F, G, mat)


def tonaca(c, mat, z0=101.0, z1=30.0, off=2.2, apri=0.16, n=88, pieghe=9, gonna=True):
    """Una gonna/tonaca dalla vita in giu': per ogni altezza il contorno convesso del corpo (gambe insieme), piu' larga in basso."""
    k = (c.M_punto == 0) & (c.G[:, 2] + c.G[:, 3] < 0.2)
    P = c.V[k]; zs = np.linspace(z0, z1, 26); A = np.linspace(0, 2 * PI, n, endpoint=False); D = np.stack([np.cos(A), np.sin(A)], 1)
    rings = []
    for i, z in enumerate(zs):
        q = P[np.abs(P[:, 2] - z) < 2.0][:, :2]
        if len(q) < 10: q = P[np.abs(P[:, 2] - z) < 5.0][:, :2]
        cx = np.array([0.0, 0.0]); r = ((q - cx) @ D.T).max(0)
        r = (r + np.roll(r, 1) + np.roll(r, -1) + np.roll(r, 2) + np.roll(r, -2)) / 5
        t = (z0 - z) / (z0 - z1)
        r = np.maximum(r, rings[-1][1] * 0.985) if rings else r   # non si stringe scendendo
        rings.append((z, r))
    V_ = []; 
    for i, (z, r) in enumerate(rings):
        t = (z0 - z) / (z0 - z1); rr = r + off + apri * (z0 - z) * t
        rr = rr + (0.25 + 1.6 * t) * np.sin(A * pieghe + np.sin(A * 3) * 0.8 + t * 0.6) * (0.4 + 0.6 * np.abs(np.sin(A * pieghe * 0.5)))
        V_ += [V(d[0] * q, d[1] * q, z) for d, q in zip(D, rr)]
    V_ = np.array(V_); F = []
    for i in range(len(rings) - 1):
        for j in range(n):
            a, b, c2, d = i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j
            F += [(a, d, c2), (a, c2, b)]
    F = np.array(F); N = normali(V_, F)
    if np.mean(np.sum(V_[:, :2] * N[:, :2], 1) > 0) < 0.5: F = F[:, ::-1].copy()
    G = np.zeros((len(V_), 6)); G[:, 0] = 1
    return Strato(V_, F, G, mat)


def testa_bvh(c):
    k = np.zeros(len(c.V), bool); k[np.unique(c.F[c.M == 1])] = True; k &= c.V[:, 2] > 150
    ff = c.F[(c.M == 1) & k[c.F].all(1)]
    return BVHTree.FromPolygons([Vector(q) for q in c.V], [tuple(int(j) for j in x) for x in ff])


def capelli(c, mat, corti=True, fronte=178.0):
    """I capelli: la cute (sopra le orecchie e dietro) staccata e mossa."""
    V_ = c.V; m = (c.M_punto == 1)
    dietro = V_[:, 0] < 4.0
    k = m & (V_[:, 2] > 167.5) & ((V_[:, 2] > fronte) | dietro | ((V_[:, 0] < 9) & (V_[:, 2] > 174))) & ~((np.abs(V_[:, 1]) > 7.2) & (V_[:, 2] < 174) & (V_[:, 0] > -4))
    F, P, G = prendi(c.F[c.M == 1], k, V_, c.G); F, P, G = dividi(F, P, G)
    Q = liscia(P, F, 0.5, 6); N = normali(Q, F)
    n = np.array([noise.noise(Vector(q * 0.35)) for q in Q]); n2 = np.array([noise.noise(Vector(q * 0.09 + 7)) for q in Q])
    b = np.zeros(len(Q)); b[np.unique(bordo(F))] = 1.0; b = liscia(b, F, 0.5, 8)
    h = ((0.9 if corti else 1.6) + 0.35 * n + 0.5 * n2 + 0.6 * np.clip((Q[:, 2] - 176) / 8, 0, 1)) * np.clip(1 - b * 2.5, 0.1, 1)
    s = Strato(Q + N * h[:, None], F, G, mat); s.C *= (0.75 + 0.5 * np.clip(n * 0.5 + 0.5, 0, 1))[:, None]
    return s


def occhi(c, M):
    k = np.isin(c.M, [4, 5]); s = Strato(c.V, c.F[k], c.G, M["SCLERA"])
    s.tingi(np.clip((c.V[:, 0] - 10.9) * 2.5, 0, 1), M["CAPELLI"]); s.tingi(np.clip((c.V[:, 0] - 11.45) * 4, 0, 1), M["PUPILLA"])
    return s


def gente(M):
    """Civili, costruttori e predoni. -> {nome della famiglia: Pezzo}."""
    c = corpo()
    if not hasattr(c, "M_punto"):
        mp = np.full(len(c.V), -1)
        for m in (4, 5, 1, 0): mp[np.unique(c.F[c.M == m])] = m
        c.M_punto = mp
    z, G = c.V[:, 2], c.G
    rc = np.hypot((c.V[:, 0] + 1.3) * 0.9, c.V[:, 1])            # distanza dall'asse del collo
    corpo_ = (c.M_punto == 0) | ((c.M_punto == 1) & ((rc > 8.2) | (c.V[:, 2] < 146.5)) & (c.V[:, 2] < 156))
    braccia_ = G[:, 2] + G[:, 3] > 0.5; gambe = G[:, 4] + G[:, 5] > 0.5; tronco = ~braccia_ & ~gambe
    polso = c.giunti["polsoD"][2]
    # la pelle che si vede: testa e mani
    VF = c.V[c.F]; rf = np.hypot((VF[:, :, 0] + 1.3) * 0.9, VF[:, :, 1]); collo_ok = ((rf < 9.6) & (VF[:, :, 2] > 145)).all(1) | (VF[:, :, 2].min(1) > 156)
    pelle = Strato(c.V, c.F[((c.M == 1) & collo_ok) | ((c.M == 0) & (c.V[c.F][:, :, 2].max(1) < polso + 3.5) & (G[c.F][:, :, 3].min(1) > 0.4))], G, M["PELLE"])
    oc = occhi(c, M); bh = testa_bvh(c)
    out = {}
    def pezzo(nome, strati, extra=None, orlo=0.9):
        k = nome.split("_")[1].lower().rstrip("2").replace("testaa", "testa").replace("testab", "testa").replace("testac", "testa")
        p = Pezzo()
        for st in strati: taglia(p, st, k, orlo=orlo)
        if extra: locale(p, k, extra)
        out[nome] = p
    # ---- le gambe di tutti: pantaloni e scarponi
    panta = veste(c, corpo_ & ~braccia_ & (z > 12) & (z < 104), 0.9, M["PANTA"], piega=0.8, busto=False, gonfia=lambda Q: 1.3 * np.clip((62 - Q[:, 2]) / 45, 0, 1))
    scarpe = stivali(c, M["CUOIO_S"], M["GOMMA"], alto=15.0, off=1.0)
    def stinco_x(q): suola(q, c, M["GOMMA"], scarpe)
    pezzo("P_Coscia", [panta]); pezzo("P_Stinco", [panta, scarpe], stinco_x)
    # ---- maniche: giacca (P) e tonaca (RC)
    giacca = veste(c, corpo_ & ((~braccia_ & (z > 95.5)) | (braccia_ & (z > polso + 2.5))), 1.3, M["STOFFA"], piega=0.7)
    def larga(Q):
        return np.clip((124 - Q[:, 2]) / 30, 0, 1) ** 1.4 * 3.4
    manica_r = veste(c, corpo_ & braccia_ & (z > polso + 1.0), 1.6, M["TONACA_R"], piega=0.9, gonfia=larga)
    pezzo("PC_Braccio", [giacca]); pezzo("PC_Avambraccio", [giacca, pelle])
    pezzo("RC_Braccio", [manica_r]); pezzo("RC_Avambraccio", [manica_r, pelle])
    # ---- i busti
    def colletto(q, mat, alto=5.5, r=7.6):
        return   # lo scollo lo fa gia' la stoffa
    def cintura(q, mat, fib=None, z0=97.5, h=4.0, off=1.4):
        piastra(q, mat, bvh_parte(panta, [0, 4], destra=False), (0, 0), (-178, 178), (z0, z0 + h), off, 0.9, None, 0.3, 40, 3)
        if fib: box(q, fib, (13.6, 0, z0 + h / 2), (1.4, 5.5, h + 0.8), bev=0.3)
    # civile A: giacca con colletto e cerniera
    def busto_pc(q, zaino=False):
        cintura(q, M["CUOIO_S"], M["ACCIAIO"])
        bt = bvh_parte(giacca, 0)
        colletto(q, M["STOFFA"])
        if zaino:
            box(q, M["CUOIO"], (-21, 0, 128), (11, 30, 36), bev=2.0); box(q, M["CUOIO_S"], (-27, 0, 122), (3, 24, 18), bev=1.0)
            for s_ in S: tube(q, M["CUOIO_S"], sulla(bt, [V(-8, s_ * 11, 147), V(4, s_ * 14, 146), V(11, s_ * 12, 132), V(9, s_ * 14, 115), V(-6, s_ * 15, 110)], 2.2), 0.9, 0.9, 6)
    pezzo("PC_Busto", [giacca], busto_pc); pezzo("PC_Busto2", [giacca], lambda q: busto_pc(q, True))
    # costruttore: camicia, gilet arancione a strisce, cintura degli attrezzi
    gilet = veste(c, corpo_ & tronco & (z > 101) & (z < 147) & ~((np.abs(c.V[:, 1]) < 4.5) & (c.V[:, 0] > 5)), 2.4, M["GILET"], piega=0.4)
    gilet.tingi(((np.abs(gilet.V[:, 2] - 116) < 1.6) | (np.abs(gilet.V[:, 2] - 125) < 1.6)).astype(float), M["STRISCIA"])
    def busto_po(q):
        colletto(q, M["STOFFA"], 3.5)
        cintura(q, M["CUOIO"], M["ACCIAIO"], off=1.8)
        for s_, y in ((1, 13), (-1, 12)):
            box(q, M["CUOIO"], (2, s_ * y, 95), (8, 4.5, 10), bev=0.4); box(q, M["CUOIO_S"], (-6, s_ * (y - 1), 95), (6, 4, 8), bev=0.4)
        cyl(q, M["GIALLO"], (4, 15.6, 98), (4, 15.6, 86), 1.0, 0.8, 10); box(q, M["ACCIAIO"], (-1, -14.5, 88), (2.5, 1.2, 10), bev=0.2)
    pezzo("PO_Busto", [giacca, gilet], busto_po)
    # predone: giacca di cuoio, cinghia di cartucce, spallaccio
    cuoio = veste(c, corpo_ & ((~braccia_ & (z > 95.5)) | (braccia_ & (z > polso + 2.5))), 1.6, M["CUOIO"], piega=1.0)
    cuoio.C *= np.clip(0.75 + 0.5 * np.array([noise.noise(Vector(q * 0.2)) for q in cuoio.V]), 0.4, 1.3)[:, None]
    def busto_p(q):
        colletto(q, M["CUOIO"], 4.5)
        cintura(q, M["CUOIO_S"], M["FERRO"], off=1.9)
        bt = bvh_parte(cuoio, 0)
        pts = sulla(bt, [V(-6, -16, 148), V(8, -9, 140), V(13, 2, 124), V(10, 13, 108), V(2, 16, 100)], 1.3)
        tube(q, M["CUOIO_S"], pts, 1.3, 1.3, 8)
        for i in range(1, len(pts) - 1, 2): box(q, M["ACCIAIO"], pts[i] + unit(pts[i] - V(0, 0, pts[i][2])) * 1.4, (1.6, 1.6, 3.0), bev=0.3)
        for s_ in S: box(q, M["CUOIO_S"], (3, s_ * 14, 95), (7, 5, 8), bev=0.4)
    pezzo("P_Busto", [cuoio], busto_p)
    pezzo("P_Braccio", [cuoio]); pezzo("P_Avambraccio", [cuoio, pelle])   # il predone ha le maniche di cuoio
    # civile rosso: la tonaca col cappuccio e l'occhio sul petto
    tunica = veste(c, corpo_ & ~braccia_ & (z > 99), 1.7, M["TONACA_R"], piega=0.9)
    gonna_r = tonaca(c, M["TONACA_R"], 101.5, 30.0)
    def busto_rc(q):
        colletto(q, M["TONACA_R"], 4.0, 8.2)
        bt = bvh_parte(tunica, 0)
        tube(q, M["CUOIO"], spline([V(13 * math.cos(a), 15.5 * math.sin(a), 101.5) for a in np.linspace(0, 2 * PI, 25)], 48), 0.8, 0.8, 6)
        cyl(q, M["ORO_S"] if "ORO_S" in M else M["FERRO"], (11.4, 0, 133), (13.4, 0, 133), 3.2, 2.9, 22); M["occhio"](q, (13.0, 0, 133), (1, 0, 0), (0, 0, 1), 2.4, M["LUCE_R"], M["CARNE"])
        for s_ in S: tube(q, M["TONACA_R"], sulla(bt, [V(-4, s_ * 9, 151), V(6, s_ * 9.5, 147), V(11.5, s_ * 6, 138)], 1.1), 1.5, 0.9, 8)
    pezzo("RC_Busto", [tunica, gonna_r], busto_rc)
    # costruttore rosso: tuta rossa, grembiule di cuoio, attrezzi
    tuta_r = veste(c, corpo_ & ((~braccia_ & (z > 95.5)) | (braccia_ & (z > polso + 2.5))), 1.3, M["TONACA_R"], piega=0.7)
    grembiule = veste(c, corpo_ & tronco & (z > 84) & (z < 140) & (c.V[:, 0] > 1.5), 2.6, M["CUOIO"], piega=0.4)
    def busto_ro(q):
        colletto(q, M["TONACA_R"], 4.0)
        cintura(q, M["CUOIO_S"], M["FERRO"], off=2.2)
        for s_ in S: box(q, M["CUOIO_S"], (1, s_ * 15, 95), (8, 4.5, 10), bev=0.4)
        cyl(q, M["FERRO"], (12.5, 0, 133), (14.6, 0, 133), 2.6, 2.4, 20); M["occhio"](q, (14.2, 0, 133), (1, 0, 0), (0, 0, 1), 2.0, M["LUCE_R"], M["CARNE"])
    pezzo("RO_Busto", [tuta_r, grembiule], busto_ro)
    pezzo("RO_Braccio", [tuta_r]); pezzo("RO_Avambraccio", [tuta_r, pelle])
    # ---- le teste
    cap_c = capelli(c, M["CAPELLI"]); cap_l = capelli(c, M["CAPELLI"], corti=False, fronte=176.0)
    pezzo("PC_TestaA", [pelle, oc, cap_c])
    def cuffia(q):
        cupola(q, M["STOFFA_S"], bh, V(1.5, 0, 171), (-180, 180), (24, 89), 1.6, 1.4, None, 0.5, 30, 10, lo=lambda u: -8 * u * u, puff=0.9)
        cupola(q, M["STOFFA_S"], bh, V(1.5, 0, 171), (-180, 180), (18, 30), 2.5, 1.0, None, 0.4, 30, 3, lo=lambda u: -8 * u * u)
    pezzo("PC_TestaB", [pelle, oc], cuffia)
    pezzo("PC_TestaC", [pelle, oc, cap_l])
    def elmetto(q, mat=None, luce=False):
        mat = mat or M["GIALLO"]
        cupola(q, mat, bh, V(1.5, 0, 171), (-180, 180), (22, 89), 3.0, 1.2, None, 0.5, 30, 10, lo=lambda u: -6 * u * u, puff=1.2)
        cupola(q, mat, bh, V(1.5, 0, 171), (-180, 180), (16, 23), 4.6, 0.8, None, 0.35, 30, 3, lo=lambda u: -6 * u * u)
        if luce:
            cupola(q, M["FERRO"], bh, V(2.5, 0, 172.5), (-80, 80), (-10, 12), 2.2, 1.0, None, 0.4, 18, 5)
            cupola(q, M["VENA_R"], bh, V(2.5, 0, 172.5), (-58, 58), (-5, 6), 3.1, 0.5, None, 0.3, 14, 4)
    pezzo("PO_Testa", [pelle, oc, cap_c], elmetto)
    pezzo("RO_Testa", [pelle, oc], lambda q: elmetto(q, M["ROSSO"], True))
    def cappuccio(q):
        cupola(q, M["TONACA_R"], bh, V(1.0, 0, 169), (48, 312), (-48, 89), 3.0, 1.4, None, 0.5, 30, 12, puff=1.3, morbida=0.85)
        cupola(q, M["TONACA_R"], bh, V(1.0, 0, 169), (-52, 52), (30, 89), 3.0, 1.4, None, 0.5, 14, 8, lo=lambda u: 14 * u * u, puff=1.3, morbida=0.85)
    pezzo("RC_Testa", [pelle, oc], cappuccio)
    def predone(q):
        cupola(q, M["STOFFA"], bh, V(3, 0, 168), (-95, 95), (-62, -12), 1.4, 1.0, None, 0.35, 20, 8, hi=lambda u: -4 * u * u, puff=1.0)
        for s_ in S:
            cyl(q, M["FERRO"], (9.5, s_ * 3.3, 180), (11.6, s_ * 3.3, 181), 2.0, 2.0, 16); cyl(q, M["VETRO"], (11.5, s_ * 3.3, 181), (11.9, s_ * 3.3, 181.1), 1.6, 1.6, 16)
        cupola(q, M["CUOIO_S"], bh, V(1.5, 0, 171), (-180, 180), (31, 36), 1.6, 0.7, None, 0.3, 30, 3)
    pezzo("P_Testa", [pelle, oc, cap_l], predone)
    return out

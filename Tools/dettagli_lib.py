# EYE IN THE SKY - (Claude di Simo) I DETTAGLI FINI DELLE CLASSI ("falli tutti piu' definiti", Simo 27/12/2026).
# Prende un pezzo gia' fatto e ci posa sopra, seguendo la superficie vera, i particolari:
#   robot():  linee fra le lastre, file di rivetti, piastrine imbullonate, sfiati, cordoni di saldatura, cavetti;
#   marmo():  volute e greche d'oro, file di perle, vene sottili, scanalature;
#   chitina(): creste, pori, spine, peli, gocce d'acido.
# Il pezzo si guarda come attorno a un asse verticale: un punto e' (angolo in gradi, quota). I dettagli non si semplificano (vedi alleggerisci).
import math
import numpy as np
from mathutils import Vector
from modelli_lib import *


class Pelle:
    """La superficie di un pezzo: da (angolo, quota) al punto vero e alla sua normale."""
    def __init__(self, p):
        P = p.pos(); self.B = p.bvh(); self.lo, self.hi = P.min(0), P.max(0); self.c = (self.lo + self.hi) / 2; self.h = self.hi - self.lo; self.r = float(np.linalg.norm(self.h[:2])) / 2 + 5

    def __call__(self, g, z):
        a = math.radians(g); d = V(math.cos(a), math.sin(a), 0); o = V(self.c[0], self.c[1], z) + d * self.r
        hit, n, _, far = self.B.ray_cast(Vector(o), Vector(-d), self.r)
        if hit is None: return None
        n = np.array(n); q = np.array(hit)
        if np.dot(n, d) < 0: n = -n
        if np.dot(n, d) < 0.25: return None          # troppo di taglio: il dettaglio si allungherebbe
        return q, n

    def linea(self, G, Z, n, stacco):
        """La polilinea sulla superficie, spezzata dove manca o fa uno scalino."""
        out, cur = [], []
        for u in np.linspace(0, 1, n):
            h = self(np.interp(u, np.linspace(0, 1, len(G)), G), np.interp(u, np.linspace(0, 1, len(Z)), Z))
            if h is None or (cur and np.linalg.norm(h[0] - cur[-1][0]) > stacco):
                if len(cur) > 2: out.append(cur)
                cur = []
            if h is not None: cur.append(h)
        if len(cur) > 2: out.append(cur)
        return out


def filo(p, mat, tratti, r, su, seg=5):
    for t in tratti:
        Q = np.array([q + n * su for q, n in t]); loft(p, mat, Q, [r] * len(Q), t[0][1], seg)


def perle(p, mat, tratti, passo, r, su=0.0, seg=6):
    for t in tratti:
        manca = 0.0
        for k in range(1, len(t)):
            L = np.linalg.norm(t[k][0] - t[k - 1][0]); manca -= L
            if manca <= 0: q, n = t[k]; ball(p, mat, q + n * su, r, seg=seg, ring=4); manca = passo


def toppa(p, S, mat, g, z, dg, dz, alta, n=5):
    """Una piastrina rialzata che segue la curva. Niente se la superficie li' sotto cambia troppo."""
    H = [[S(g + dg * (i / (n - 1) - 0.5), z + dz * (j / (n - 1) - 0.5)) for j in range(n)] for i in range(n)]
    if any(h is None for r in H for h in r): return None
    P = np.array([[h[0] for h in r] for r in H]); N = np.array([[h[1] for h in r] for r in H]); m = unit(N.reshape(-1, 3).mean(0))
    if (N.reshape(-1, 3) @ m).min() < 0.86: return None
    lato = max(np.linalg.norm(P[0, 0] - P[-1, 0]), np.linalg.norm(P[0, 0] - P[0, -1])); passi = np.linalg.norm(np.diff(P, axis=0), axis=2)
    if passi.max() > lato * 0.6: return None
    def fn(u, w): i, j = int(round(u * (n - 1))), int(round(w * (n - 1))); return P[i, j], m
    grid_plate(p, mat, fn, n, n, alta); return P, m


def robot(p, seme, vernice, scuro, ferro, ottone, k=1.0):
    """k: quanto fitto."""
    S = Pelle(p); rg = np.random.RandomState(seme); d = Pezzo(); lo, hi = S.lo[2], S.hi[2]; H = hi - lo; st = max(1.6, S.r * 0.16)
    if H < 5: return d
    Q = np.linspace(lo + H * 0.16, hi - H * 0.14, max(2, int(H / 13 * k)))
    for z in Q:
        g0 = 0.0; g1 = 360.0; T = S.linea([g0, g1], [z, z], 70, st); filo(d, scuro, T, 0.26, 0.02)
        filo(d, ferro, S.linea([g0, g1], [z + 0.42, z + 0.42], 70, st), 0.10, 0.06, 4); perle(d, ferro, S.linea([g0, g1], [z - 1.3, z - 1.3], 90, st), 2.5, 0.40, 0.08)
    for _ in range(int(6 * k)):                          # le giunte dritte, da una fila di rivetti all'altra
        g = rg.randint(24) * 15.0; i = rg.randint(len(Q)); a = Q[i]; b = Q[i + 1] if i + 1 < len(Q) else hi - H * 0.03; e = 0.0; T = S.linea([g, g, g + e], [a, (a + b) / 2, b], 22, st); filo(d, scuro, T, 0.24, 0.02)
        if rg.uniform() < 0.5: perle(d, ferro, S.linea([g + 5, g + 5, g + 5 + e], [a, (a + b) / 2, b], 26, st), 2.2, 0.36, 0.08)
    fatte = 0
    for _ in range(int(46 * k)):
        if fatte >= int(9 * k): break
        g, z = rg.uniform(0, 360), rg.uniform(lo + H * 0.12, hi - H * 0.12); w, h = rg.uniform(2.6, 6.0), rg.uniform(2.4, 6.4); dg = math.degrees(w / max(4.0, S.r * 0.62)); tipo = rg.randint(4)
        t = toppa(d, S, (vernice, ferro, scuro, vernice)[tipo], g, z, dg, h, 0.42)
        if t is None: continue
        P, m = t; fatte += 1
        for i, j in ((0, 0), (0, -1), (-1, 0), (-1, -1)): q = P[i, j] * 0.8 + P.reshape(-1, 3).mean(0) * 0.2; cyl(d, ottone if tipo == 3 else ferro, q + m * 0.2, q + m * 0.75, 0.36, 0.28, 6)
        if tipo in (1, 2):                             # lo sfiato: le lamelle
            for u in np.linspace(0.2, 0.8, 5): j = u * 4; a, b = int(j), min(4, int(j) + 1); f = j - a; A = P[0, a] * (1 - f) + P[0, b] * f; C = P[-1, a] * (1 - f) + P[-1, b] * f; cyl(d, ferro if tipo == 2 else scuro, A * 0.84 + C * 0.16 + m * 0.5, A * 0.16 + C * 0.84 + m * 0.5, 0.26, None, 5)
    for _ in range(1):                                  # il cavetto che corre da una fascetta all'altra, e la saldatura
        g, z = rg.uniform(0, 360), rg.uniform(lo + H * 0.2, hi - H * 0.3); G = [g, g + 6, g + 6]; Z = [z, z + H * 0.16, z + H * 0.30]; T = S.linea(G, Z, 24, st); filo(d, scuro, T, 0.75, 0.6, 8); perle(d, ottone, T, 5.0, 1.0, 0.6)
        g, z = rg.uniform(0, 360), rg.uniform(lo + H * 0.15, hi - H * 0.15); perle(d, ferro, S.linea([g, g + 26], [z, z + rg.uniform(-3, 3)], 40, st), 0.5, 0.30, 0.0, 5)
    return d


def marmo(p, seme, oro, vena, k=1.0, volute=True):
    S = Pelle(p); rg = np.random.RandomState(seme); d = Pezzo(); lo, hi = S.lo[2], S.hi[2]; H = hi - lo; st = max(1.4, S.r * 0.14)
    if H < 5: return d
    for u in (0.10, 0.90):                               # la cornice: due fili d'oro e le perle in mezzo
        z = lo + H * u
        for o in (-0.8, 0.8): filo(d, oro, S.linea([0, 360], [z + o, z + o], 120, st), 0.20, 0.08)
        perle(d, oro, S.linea([0, 360], [z, z], 150, st), 1.7, 0.42, 0.05)
    if volute:
        n = max(3, int(5 * k))
        for i in range(n):
            for s in (-1, 1):                            # le volute, a coppie specchiate
                g0 = 360 * i / n; z0 = lo + H * (0.32 + 0.30 * (i % 2)); w = math.degrees(H * 0.13 / max(4.0, S.r * 0.6)); t = np.linspace(0, 1, 34); a = t * 2.6 * PI; R = 1 - 0.86 * t
                G = g0 + s * (w * 1.1 - w * np.cos(a) * R); Z = z0 + H * 0.13 * np.sin(a) * R; filo(d, oro, S.linea(G, Z, 60, st), 0.24, 0.06); e = S(G[-1], Z[-1])
                if e: ball(d, oro, e[0], 0.6, seg=8, ring=6)
                filo(d, oro, S.linea([g0, g0 + s * w * 0.6, g0 + s * w * 0.3], [z0 - H * 0.04, z0 + H * 0.14, z0 + H * 0.24], 26, st), 0.17, 0.05)
    for _ in range(int(9 * k)):                          # le vene del marmo
        g, z = rg.uniform(0, 360), rg.uniform(lo, hi); G, Z = [g], [z]
        for _ in range(6): G.append(G[-1] + rg.uniform(-9, 13)); Z.append(Z[-1] + rg.uniform(-0.09, 0.05) * H)
        filo(d, vena, S.linea(G, Z, 30, st), 0.13, 0.0, 4)
    return d


def chitina(p, seme, cresta, osso, umido, k=1.0):
    S = Pelle(p); rg = np.random.RandomState(seme); d = Pezzo(); lo, hi = S.lo[2], S.hi[2]; H = hi - lo; st = max(1.4, S.r * 0.15)
    if H < 4: return d
    for _ in range(int(13 * k)):                         # le creste che si ramificano
        g, z = rg.uniform(0, 360), rg.uniform(lo + H * 0.1, hi - H * 0.35); e = rg.uniform(-16, 16); T = S.linea([g, g + e * 0.4, g + e], [z, z + H * 0.14, z + H * 0.3], 20, st); filo(d, cresta, T, 0.34, 0.02)
        if T and rg.uniform() < 0.6: q = z + H * 0.14; filo(d, cresta, S.linea([g + e * 0.4, g + e * 0.4 + 12], [q, q + H * 0.12], 12, st), 0.22, 0.02)
    for _ in range(int(70 * k)):                         # pori, spine corte, peli
        h = S(rg.uniform(0, 360), rg.uniform(lo, hi))
        if h is None: continue
        q, n = h; t = rg.uniform()
        if t < 0.45: ball(d, cresta, q, rg.uniform(0.25, 0.6), seg=6, ring=4)
        elif t < 0.72: L = rg.uniform(1.2, 3.0); loft(d, osso, [q - n * 0.2, q + n * L * 0.6 + V(0, 0, -0.2), q + n * L + V(0, 0, 0.5)], [0.42, 0.26, 0.04], (0.3, 0.8, 0.5), 5)
        elif t < 0.985: e = q + n * rg.uniform(1.5, 3.4) + rg.normal(size=3) * 0.7; loft(d, osso, [q, (q + e) / 2 + V(0, 0, 0.3), e], [0.10, 0.07, 0.02], (0.3, 0.8, 0.5), 3)
        else: ball(d, umido, q, rg.uniform(0.35, 0.6), seg=8, ring=6)
    return d

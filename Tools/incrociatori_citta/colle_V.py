# LA CITTA' SULLA COLLINA DEI FNORD: dove sta ogni casa e dove passano le strade.
#   python colle_V.py [seme]      (solo numpy; legge case_V.npz, scrive colle_V.npz, che navi_V.py usa)
# Regole: ogni casa ha il suo ripiano piano; nessuna tocca un'altra; sotto resta la volta della caverna; e una casa si tiene
# solo se dalla porta parte una strada (mezzo blocco di salita ogni blocco) che arriva a terra o a una strada gia' fatta.
import sys, os, math, heapq, random, time, numpy as np
W_ = os.path.dirname(os.path.abspath(__file__)); PI = math.pi
CA, CB, CH = 288.0, 80.0, 84.0; BOX = [(x, e) for x in (-86, 74) for e in (1, -1)]
X0, Y0, NX, NY = -340, -130, 680, 260
CX, CY = np.meshgrid(np.arange(NX) + X0 + .5, np.arange(NY) + Y0 + .5, indexing='ij')
def volta(x, y): u = (x / CA) ** 2 + (y / CB) ** 2; return np.where(u > 1, 0, CH * np.maximum(0, 1 - u) ** .62)
def ell(x, y): return (x / 312.0) ** 2 + (y / 106.0) ** 2
def bocca(x, y): m = np.zeros(np.shape(x), bool); [m.__ior__((np.abs(x - xm) < 13) & (y * e > 58)) for xm, e in BOX]; return m
HILL = 104 * np.maximum(0, 1 - ell(CX, CY)) ** .8; HILL = np.where(HILL > 86, 86 + 8 * np.tanh((HILL - 86) / 8), HILL); VOL = volta(CX, CY); MOUTH = bocca(CX, CY)
_v = np.maximum(np.maximum(VOL[::2, ::2], VOL[1::2, ::2]), np.maximum(VOL[::2, 1::2], VOL[1::2, 1::2])); VL = np.where(_v > 0, _v + 3.2, 0).ravel().tolist(); UL = ell(CX, CY)[1::2, 1::2].ravel().tolist(); ML = MOUTH[1::2, 1::2].ravel().tolist()
D = np.load(os.path.join(W_, "case_V.npz")); POL = {k: D["R" + k] for k in "0123P"}      # il contorno di ogni casa, 72 spicchi
PORTE = {"0": [((17.0, 0), 0)], "2": [((11.5, 0), 0)], "3": [((4.0, -10.6), 0), ((16.2, 10.6), 0)], "1": [((.2, .2), 45)], "P": [((30, 0), 0), ((-30, 0), 180)]}
_n = np.load(os.path.join(W_, "ingombro_V.npz"))["basso"]      # dove passano zampe e gusci dell'insetto (ingombro_V.py): li' niente case e niente strade
NAVE = _n.copy()
for ax in (0, 1):
    for d in (3, 1, 1): NAVE = np.minimum(NAVE, np.minimum(np.roll(NAVE, d, ax), np.roll(NAVE, -d, ax)))
NL = np.minimum(np.minimum(NAVE[::2, ::2], NAVE[1::2, ::2]), np.minimum(NAVE[::2, 1::2], NAVE[1::2, 1::2])).ravel().tolist()
ALTE = {"0": 34, "1": 30, "2": 38, "3": 34, "P": 60}      # quanto e' alta ogni casa, piu' o meno
TETTO = int(os.environ.get("TETTO", 40000)); LARGO = 2.6      # mezza larghezza delle strade

def vicino(fisso, lev):
    """Per ogni cella la piu' vicina gia' decisa: (distanza, quota). A salti sempre piu' corti."""
    I, J = np.meshgrid(np.arange(NX), np.arange(NY), indexing='ij'); bi = np.where(fisso, I, -9999); bj = np.where(fisso, J, -9999); bd = np.where(fisso, 0, 1e9)
    for s in (128, 64, 32, 16, 8, 4, 2, 1, 1):
        for a in (-s, 0, s):
            for b in (-s, 0, s):
                if not a and not b: continue
                si = slice(max(0, a), NX + min(0, a)); ti = slice(max(0, -a), NX + min(0, -a)); sj = slice(max(0, b), NY + min(0, b)); tj = slice(max(0, -b), NY + min(0, -b))
                ci, cj = bi[ti, tj], bj[ti, tj]; d = (I[si, sj] - ci) ** 2.0 + (J[si, sj] - cj) ** 2; m = d < bd[si, sj]
                bi[si, sj] = np.where(m, ci, bi[si, sj]); bj[si, sj] = np.where(m, cj, bj[si, sj]); bd[si, sj] = np.where(m, d, bd[si, sj])
    ok = bi >= 0; return np.sqrt(bd), np.where(ok, lev[np.clip(bi, 0, NX - 1), np.clip(bj, 0, NY - 1)], 0)

class Citta:
    def __init__(s, seme):
        s.no = {}; s.q = random.Random(seme); s.fisso = np.zeros((NX, NY), bool); s.lev = np.zeros((NX, NY)); s.muro = np.zeros((NX, NY), bool); s.dm = np.full((NX, NY), 99.0); s.case = []; s.vie = []; s.H = HILL.copy(); s.rete = np.zeros((NX, NY), bool)
    def terreno(s):
        d, l = vicino(s.fisso, s.lev); d = np.maximum(0, d - .8); s.H = np.maximum(np.clip(HILL, l - 5 * d, l + 5 * d), np.where(VOL > 0, VOL + 3, 0)); s.H = np.where(s.fisso, s.lev, s.H)
    def sagoma(s, k, x, y, sc, g, m):
        """Le celle dentro il contorno della casa allargato di m; con cortile: anche il vuoto fra i coni."""
        dx, dy = CX - x, CY - y; r = np.hypot(dx, dy); a = (np.degrees(np.arctan2(dy, dx)) - g) % 360; R = POL[k]; return r < np.interp(a, np.arange(73) * 5, np.r_[R, R[0]]) * sc + m
    def prova(s, k, x, y, sc, g, L=None):
        piatto = s.sagoma(k, x, y, sc, g, 2.0)
        if k == "1": piatto |= np.hypot(CX - x, CY - y) < 21 * sc
        muro = s.sagoma(k, x, y, sc, g, .6)
        if (ell(CX[muro] / 1.03, CY[muro] / 1.03) > 1).any() or (muro & s.fisso).any() or (piatto & s.muro).any(): s.no['spazio'] = s.no.get('spazio', 0) + 1; return None
        if L is None:
            L = math.ceil(max(float((VOL[piatto]).max()) + 3.5, float(np.median(HILL[muro])) - 3, 1))
            if (piatto & MOUTH).any() and L < 27: s.no['bocca'] = s.no.get('bocca', 0) + 1; return None
        elif L < VOL[piatto].max() + 3.5 or (piatto & MOUTH).any() and L < 27 or not -16 < L - float(np.median(HILL[muro])) < 9: s.no['quota'] = s.no.get('quota', 0) + 1; return None
        if HILL[muro].min() < L - 46: return None
        if (_n[piatto] < L + ALTE[k] * sc + 1).any(): s.no['zampe'] = s.no.get('zampe', 0) + 1; return None
        prima = (s.fisso.copy(), s.lev.copy(), s.muro.copy(), s.dm.copy(), s.rete.copy(), len(s.vie), s.H)
        nuovo = piatto & ~s.fisso; s.fisso |= nuovo; s.lev[nuovo] = L; s.muro |= muro
        i, j = np.nonzero(muro); bx = slice(max(0, i.min() - 12), i.max() + 12); by = slice(max(0, j.min() - 12), j.max() + 12)      # quanto dista ogni cella dalle pareti (serve solo fino a 6)
        e = np.stack([i, j], 1); bordo = muro & ~(np.roll(muro, 1, 0) & np.roll(muro, -1, 0) & np.roll(muro, 1, 1) & np.roll(muro, -1, 1)); e = np.argwhere(bordo); A = np.stack([CX[bx, by] - X0 - .5, CY[bx, by] - Y0 - .5], -1)
        s.dm[bx, by] = np.minimum(s.dm[bx, by], np.sqrt(((A[:, :, None] - e[None, None]) ** 2).sum(-1).min(-1))); s.dm[muro] = 0; fatte = 0
        for (px, py), gp in PORTE[k]:
            a = math.radians(g); c = np.array([x + (px * math.cos(a) - py * math.sin(a)) * sc, y + (px * math.sin(a) + py * math.cos(a)) * sc]); b = math.radians(g + gp); v = np.array([math.cos(b), math.sin(b)])
            al = (CX - c[0]) * v[0] + (CY - c[1]) * v[1]; la = np.abs(-(CX - c[0]) * v[1] + (CY - c[1]) * v[0]); R = float(np.interp((g + gp - g) % 360, np.arange(73) * 5, np.r_[POL[k], POL[k][0]])) * sc; fine = max(R - math.hypot(px, py) * sc, 0) + 7
            if k in "13": fine = max(fine, 26 * sc if k == "1" else 13)
            soglia = (al > -1) & (al < fine) & (la < 3.2)
            if (soglia & s.muro & ~muro).any() or (soglia & s.rete & (np.abs(s.lev - L) > 1)).any() or (soglia & MOUTH).any() and L < 27: s.torna(prima); s.no['soglia'] = s.no.get('soglia', 0) + 1; return None
            s.fisso |= soglia; s.lev[soglia] = L; p = c + v * (fine - 2.5); via = s.viale(p, L, v) if k == 'P' else s.cerca(p, L, v)
            if via is None: s.torna(prima); s.no['strada'] = s.no.get('strada', 0) + 1; return None
            s.incidi(via); s.rete |= soglia; s.vie.append(via); fatte += 1
            if not s.sale(via, p): s.torna(prima); s.no['non si sale'] = s.no.get('non si sale', 0) + 1; return None
        s.case.append((k, x, y, L, sc, g)); s.terreno(); return L
    def torna(s, p): s.fisso, s.lev, s.muro, s.dm, s.rete = p[:5]; del s.vie[p[5]:]; s.H = p[6]
    def viale(s, p, L, v):
        """Le due strade maestre: dal palazzo alle due punte della collina, a serpentina, sempre in discesa."""
        e = 1 if v[0] > 0 else -1; T = np.arange(0, 336 - e * p[0], .5); x = p[0] + e * T; amp = np.clip(T / 40, 0, 1) * np.clip((270 - np.abs(x)) / 80, 0, 1) * (34 if e > 0 else 20); k = np.clip((np.abs(x) - (150 if e > 0 else 120)) / (110 if e > 0 else 80), 0, 1); y = p[1] + e * 48 * k * k * (3 - 2 * k) + amp * np.sin(T / (330 - e * p[0]) * 2 * PI * 2.0 + (0 if e > 0 else PI)); le = np.r_[0, np.hypot(np.diff(x), np.diff(y))]; n = int(np.argmax(ell(x, y) > 1.10)); x, y, le = x[:n + 1], y[:n + 1], le[:n + 1]
        I, J = (x - X0).astype(int), (y - Y0).astype(int); m = np.max([VOL[I + a, J + b] for a in range(-3, 4) for b in range(-3, 4)], 0); sotto = np.where(m > 0, m + 3.6, 0); z = np.maximum(np.where(ell(x, y) < .97, HILL[I, J] - 1, 0), sotto); z[0] = L; z[-1] = 0; z = np.minimum(z, L)
        for i in range(n - 1, 0, -1): z[i] = min(z[i], z[i + 1] + (.60 if e > 0 else .78) * le[i + 1])
        for i in range(1, n + 1): z[i] = max(min(z[i], z[i - 1]), z[i - 1] - (.60 if e > 0 else .78) * le[i])
        print("viale", e, "lungo", round(float(le.sum())), "finisce a quota", round(float(z[-1]), 1), "sotto la volta di", round(float((sotto - z).max()), 1)); return np.c_[x, y, z][::4] if z[-1] < .6 and (sotto - z).max() < 1 else None
    def cerca(s, p, L, v):
        """La strada senza tornanti sopra se' stessa: se ripassa vicino a un suo punto a un'altra quota, la' si vieta e si ricerca."""
        s.vieta = {}
        for _ in range(7):
            P = s.cerca_(p, L, v)
            if P is None: return None
            d = np.hypot(P[:, None, 0] - P[None, :, 0], P[:, None, 1] - P[None, :, 1]); dz = np.abs(P[:, None, 2] - P[None, :, 2]); m = np.argwhere(np.triu((d < 7.5) & (dz > 2.6) & (dz > d * .75 + 1)))
            if not len(m): return P
            for i, j in m[:: max(1, len(m) // 12)]:      # vince chi e' passato per primo
                a0, a1 = int((P[i, 0] - X0) / 2), int((P[i, 1] - Y0) / 2)
                for a in range(-3, 4):
                    for b in range(-3, 4):
                        if a * a + b * b < 13: k = (a0 + a) * (NY // 2) + a1 + b; lo, hi = s.vieta.get(k, (-9, 999)); s.vieta[k] = (max(lo, P[i, 2] - 2.5), min(hi, P[i, 2] + 2.5))
        s.no['tornanti'] = s.no.get('tornanti', 0) + 1; return None
    def cerca_(s, p, L, v, tetto=TETTO):
        """La strada piu' comoda da qui a terra o a un'altra strada. Celle da 2 blocchi, un blocco di dislivello per passo."""
        MX, MY = NX // 2, NY // 2; pi = lambda A: A[1::2, 1::2].ravel().tolist(); H, dm, net, lev, U, mo = pi(s.H), pi(s.dm), pi(s.rete), pi(s.lev), UL, ML; DI, _ = vicino(s.rete | (ell(CX, CY) > 1.05), s.lev); DI = pi(DI); BA = pi(np.minimum(HILL - 13, s.H - 7)); AL = pi(np.maximum(HILL + 13, s.H + 7))      # quanto manca alla meta piu' vicina, e la fascia di quote dove si scava o si riempie
        lo = np.where(s.rete, s.lev, 1e9); hi = np.where(s.rete, s.lev, -1e9)      # quote delle strade fino a 4 blocchi: non si passa rasente a una strada di un'altra quota
        for ax in (0, 1):
            for d in (2, 1, 1): lo = np.minimum(lo, np.minimum(np.roll(lo, d, ax), np.roll(lo, -d, ax))); hi = np.maximum(hi, np.maximum(np.roll(hi, d, ax), np.roll(hi, -d, ax)))
        lo, hi = pi(lo), pi(hi); a0, a1 = int((p[0] - X0) / 2), int((p[1] - Y0) / 2); a = ((a0 * MY + a1) * 256 + int(L) * 2); coda = [(0.0, 0.0, a)]; costo = {a: 0.0}; da = {}; n = 0; push, pop = heapq.heappush, heapq.heappop
        PASSI = [(di * MY + dj, math.hypot(di, dj) * 2) for di in (-1, 0, 1) for dj in (-1, 0, 1) if di or dj]
        while coda:
            _, c, q = pop(coda)
            if c > costo[q] + 1e-9: continue
            n += 1; o, z = q >> 8, (q & 255) * .5
            if n > tetto or c > 700: s.no['finita la pazienza' if n > tetto else 'troppo lunga'] = s.no.get('finita la pazienza' if n > tetto else 'troppo lunga', 0) + 1; return None
            if n > 1 and (z < .6 and U[o] > 1.06 or net[o] and abs(lev[o] - z) <= 1):
                L_ = [q]
                while q in da: q = da[q]; L_.append(q)
                return np.array([(X0 + (k >> 8) // MY * 2 + 1.0, Y0 + (k >> 8) % MY * 2 + 1.0, (k & 255) * .5) for k in L_[::-1]], float)
            for d, le in PASSI:
                e = o + d; f = e % MY
                if not (MY * 2 < e < MY * (MX - 2) and 1 < f < MY - 2): continue
                if dm[e] < 3.0 and abs(e // MY - a0) + abs(f - a1) > 4: continue
                h, vo, ne, ba, al = H[e], VL[e], net[e], BA[e], AL[e]; vi = s.vieta.get(e)
                for zz, rip in ((z - 1.5, 1.2), (z - 1, 0), (z, 0), (z + 1, 0), (z + 1.5, 1.2)):
                    if zz < 0 or not ba <= zz <= al: continue
                    if zz < vo or zz < 26 and mo[e] or zz + 9 > NL[e] or vi and not vi[0] <= zz <= vi[1]: continue
                    if ne:
                        if abs(lev[e] - zz) > 1: continue
                    elif hi[e] - zz > 4 or zz - lo[e] > 4: continue
                    cc = c + le * (1 + .035 * abs(zz - h) + (.9 if zz > 0 and U[e] > 1.0 else 0)) + (.4 if zz != z else 0) + rip; t = e * 256 + int(zz * 2)
                    if cc < costo.get(t, 1e18): costo[t] = cc; da[t] = q; push(coda, (cc + DI[e], cc, t))
        return None
    def sale(s, via, p):
        """Una persona (due blocchi per due, un gradino per volta) dal fondo della strada arriva davvero alla porta?"""
        z = np.where(s.rete, np.round(s.lev), 999.0); f = np.maximum(np.maximum(z[:-1, :-1], z[1:, :-1]), np.maximum(z[:-1, 1:], z[1:, 1:])); W_ = f.shape[1]; h = f.ravel().tolist(); c = via[-1]; i0, j0 = int(c[0] - X0), int(c[1] - Y0)
        q = [i * W_ + j for i in range(max(0, i0 - 4), i0 + 4) for j in range(max(0, j0 - 4), j0 + 4) if i < f.shape[0] and j < W_ and h[i * W_ + j] < 900 and abs(h[i * W_ + j] - c[2]) < 2.6]; visti = set(q); k = 0; g = (int(p[0] - X0), int(p[1] - Y0))
        while k < len(q):
            o = q[k]; k += 1
            if abs(o // W_ - g[0]) < 3 and abs(o % W_ - g[1]) < 3: return True
            for d in (1, -1, W_, -W_):
                e = o + d
                if 0 <= e < len(h) and e not in visti and -4 < h[e] - h[o] < 1.5 and h[e] < 900: visti.add(e); q.append(e)
        return False
    def incidi(s, via):
        P = via.copy()
        if len(P) > 4:      # gli spigoli si ammorbidiscono, i capi restano
            for _ in range(3): Q = P.copy(); Q[1:-1, :2] = (P[:-2, :2] + 2 * P[1:-1, :2] + P[2:, :2]) / 4; P = Q
        best = np.full((NX, NY), 1e9); lv = np.zeros((NX, NY))
        for a, b in zip(P[:-1], P[1:]):
            i0, i1 = int(min(a[0], b[0]) - X0 - 5), int(max(a[0], b[0]) - X0 + 6); j0, j1 = int(min(a[1], b[1]) - Y0 - 5), int(max(a[1], b[1]) - Y0 + 6); sx, sy = slice(max(0, i0), i1), slice(max(0, j0), j1)
            w = b[:2] - a[:2]; t = np.clip(((CX[sx, sy] - a[0]) * w[0] + (CY[sx, sy] - a[1]) * w[1]) / max(1e-9, w @ w), 0, 1); d = np.hypot(CX[sx, sy] - a[0] - t * w[0], CY[sx, sy] - a[1] - t * w[1]); m = d < best[sx, sy]; best[sx, sy] = np.where(m, d, best[sx, sy]); lv[sx, sy] = np.where(m, a[2] + (b[2] - a[2]) * t, lv[sx, sy])
        via_ = (best < LARGO) & ~s.muro & ~s.rete; s.fisso |= via_; s.lev[via_] = lv[via_]; s.rete |= via_; via[:] = P

def fai(seme, quanto=75, prima=None):
    c = Citta(seme); t0 = time.time(); q = c.q
    if c.prova("P", -50, 0, 1.0, 0, 90) is None: print(seme, "il palazzo non si collega"); sys.exit()
    prove = 0
    if prima is not None:      # si riparte da una pianta gia' buona: le case che stanno ancora bene restano dov'erano
        for h in prima[1:]: c.prova("0123P"[int(h[0])], h[1], h[2], h[4], h[5])
        print("seme", seme, "tenute", len(c.case), "case su", len(prima), c.no, round(time.time() - t0), "s", flush=True)
    while time.time() - t0 < quanto:
        prove += 1; k = q.choices("0231", (.36, .22, .27, .15))[0]; sc = q.uniform(.80, .92)
        if q.random() < .8:      # lungo una strada gia' fatta, con la porta verso la via
            v = c.vie[min(q.randrange(len(c.vie)), q.randrange(len(c.vie)))]; i = q.randrange(len(v)); a, b = v[max(0, i - 2), :2], v[min(len(v) - 1, i + 2), :2]; d = b - a; e = q.choice((1, -1)); l = np.hypot(*d)
            if l < .5 or v[i, 2] < 1: continue
            fuori = math.atan2(d[0] * e, -d[1] * e); por, gp = q.choice(PORTE[k]); g = math.degrees(fuori) + 180 - gp + q.gauss(0, 7); a = math.radians(g); R = float(np.interp(gp % 360, np.arange(73) * 5, np.r_[POL[k], POL[k][0]])) * sc; fine = max(R - math.hypot(*por) * sc, 0) + 7
            if k in "13": fine = max(fine, 26 * sc if k == "1" else 13)
            w = a + math.radians(gp); lon = fine + LARGO + q.uniform(-.5, 2.5); x = v[i, 0] - math.cos(w) * lon - (por[0] * math.cos(a) - por[1] * math.sin(a)) * sc; y = v[i, 1] - math.sin(w) * lon - (por[0] * math.sin(a) + por[1] * math.cos(a)) * sc
            if not (X0 + 30 < x < X0 + NX - 30 and Y0 + 25 < y < Y0 + NY - 25) or c.dm[int(x - X0), int(y - Y0)] < POL[k].min() * sc: continue
            c.prova(k, x, y, sc, g, float(round(v[i, 2]))); continue
        a = q.uniform(0, 2 * PI); r = math.sqrt(q.uniform(.03, .93)); x, y = 312 * r * math.cos(a), 106 * r * math.sin(a)
        if c.dm[int(x - X0), int(y - Y0)] < POL[k].min() * sc: continue
        giu = math.degrees(math.atan2(y / 106 ** 2, x / 312 ** 2)); g = giu + q.gauss(0, 38) - PORTE[k][0][1]; c.prova(k, x, y, sc, g)
    print("seme", seme, "case", len(c.case), dict((k, sum(h[0] == k for h in c.case)) for k in "P0231"), "strade", round(sum(np.hypot(*np.diff(v[:, :2], axis=0).T).sum() for v in c.vie)), "blocchi, prove", prove, c.no, "in", round(time.time() - t0), "s", flush=True); return c

def rotte(c):
    """Le strade dove il terreno finito fa un salto di piu' di un blocco e mezzo rispetto alla strada disegnata."""
    k = []
    for n, v in enumerate(c.vie):
        z = c.H[np.clip((v[:, 0] - X0).astype(int), 0, NX - 1), np.clip((v[:, 1] - Y0).astype(int), 0, NY - 1)]
        if (np.abs(z - v[:, 2]) > 1.7).any(): k.append((n, round(float(np.abs(z - v[:, 2]).max()), 1)))
    return k

if __name__ == "__main__":
    c = fai(int(sys.argv[1]), float(sys.argv[2]), np.load(sys.argv[3])['case'] if len(sys.argv) > 3 else None); np.savez_compressed(os.path.join(W_, "colle_V_%s.npz" % sys.argv[1]), H=c.H.astype(np.float32), rete=c.rete, muro=c.muro, case=np.array([("0123P".index(h[0]), *h[1:]) for h in c.case], float), vie=np.concatenate([np.c_[v, np.full(len(v), i)] for i, v in enumerate(c.vie)]))
    print("seme", sys.argv[1], "strade rotte:", rotte(c))

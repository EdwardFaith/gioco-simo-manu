# EYE IN THE SKY - (Claude delle costruzioni) gli attrezzi delle CASE E DEI PALAZZI: superfici di rotazione scolpite, e il montaggio.
# Il montaggio di ogni casa si scrive una volta sola qui in Python (serve alle foto) e finisce anche nel gioco: Terra/EyeTownDressData.inl.
# Misure in blocchi (1 = 50 cm) nello spazio della casa di Terra/EyeTerraGenTown.cpp: la strada e' verso +X.
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
B = 50.0
E3 = np.eye(3)


def rum(P, f, seme=0):
    """Rumore liscio 3D, -1..1."""
    q = np.asarray(P, float) * f + seme * 17.31; i = np.floor(q).astype(np.int64); u = q - i; u = u * u * (3 - 2 * u); out = 0
    def h(a): n = (a[..., 0] * 73856093) ^ (a[..., 1] * 19349663) ^ (a[..., 2] * 83492791); n = (n ^ (n >> 13)) * 1274126177; return ((n ^ (n >> 16)) & 0xffff) / 32767.5 - 1
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1): out = out + h(i + np.array([dx, dy, dz])) * (u[..., 0] if dx else 1 - u[..., 0]) * (u[..., 1] if dy else 1 - u[..., 1]) * (u[..., 2] if dz else 1 - u[..., 2])
    return out


def giro(p, mat, prof, a0, a1, fn=None, passo=7.0, buco=None, spess=20.0, ombra=.18, asse=E3, col=None, ripiego=0.0):
    """Una pelle tornita: prof = [(r, z)...] in cm dal basso, fra gli angoli a0 e a1 (gradi). fn(S, T, A, Z) = quanto sporge: S arco in cm, T lungo il
    profilo, A radianti, Z quota. buco(S, Z, A) vero dove non c'e'. Torna P, N (nello spazio della casa)."""
    q = np.asarray(prof, float); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]); nt = max(3, int(L[-1] / passo) + 1); rm = q[:, 0].max(); na = max(4, int(math.radians(abs(a1 - a0)) * rm / passo) + 1)
    t = np.linspace(0, L[-1], nt) if len(q) > 13 else np.concatenate([np.linspace(L[i], L[i + 1], max(2, int((L[i + 1] - L[i]) / passo) + 1))[:-1] for i in range(len(L) - 1) if L[i + 1] > L[i]] + [[L[-1]]]); nt = len(t); r, z = np.interp(t, L, q[:, 0]), np.interp(t, L, q[:, 1]); dr, dz = np.gradient(r, t), np.gradient(z, t); k = max(1, int(ripiego / passo))
    if ripiego: w = np.ones(2 * k + 1) / (2 * k + 1); dr, dz = (np.convolve(np.pad(x, k, mode='edge'), w, 'valid') for x in (dr, dz))
    m = np.maximum(np.hypot(dr, dz), 1e-9); nr, nz = dz / m, -dr / m; a = np.radians(np.linspace(a0, a1, na)); A, T = np.meshgrid(a, t, indexing='ij'); R, Z = np.broadcast_to(r, A.shape), np.broadcast_to(z, A.shape); c, s = np.cos(A), np.sin(A)
    N = np.stack([c * nr, s * nr, np.broadcast_to(nz, A.shape)], -1); H = np.zeros(A.shape) if fn is None else np.broadcast_to(fn(A * rm, T, A, Z), A.shape); P = np.stack([c * R, s * R, Z], -1) + N * H[..., None]
    h = np.array([np.roll(H, (i, j), (0, 1)) for i in (-2, 0, 2) for j in (-2, 0, 2)]).mean(0); sh = np.clip(1 + (H - h) * ombra, .45, 1.3)
    if col is not None: sh = sh * col(A * rm, T, A, Z)
    pelle(p, mat, P @ np.asarray(asse).T, N @ np.asarray(asse).T, sh, None if buco is None else buco(A * R, Z, A), spess); return P, N


_tornio = tornio


def tornio(p, mat, prof, c=(0, 0, 0), seg=48, R=None, smusso=1.2, onda=None):
    """Come quello delle torrette, ma un profilo che non parte dall'asse e' un anello vero, col buco (quello tappava le due facce)."""
    if min(prof[0][0], prof[-1][0]) < 8: return _tornio(p, mat, prof, c, seg, R, smusso, onda)
    q = [np.array(x, float) for x in prof]; n = len(q); f = []
    for i in range(n): a, b, d = q[i - 1], q[i], q[(i + 1) % n]; la, ld = np.linalg.norm(a - b), np.linalg.norm(d - b); k = min(smusso, la * .35, ld * .35); f += [b + (a - b) / max(la, 1e-6) * k, b + (d - b) / max(ld, 1e-6) * k]
    area = sum(f[i][0] * f[(i + 1) % len(f)][1] - f[(i + 1) % len(f)][0] * f[i][1] for i in range(len(f))); f = f if area > 0 else f[::-1]; m = len(f); t = np.linspace(0, 2 * PI, seg + 1)[:-1]; w = np.ones(seg) if onda is None else np.array([onda(x) for x in t]); M = E3 if R is None else np.asarray(R)
    vs = np.array([M @ V(r * w[i] * math.cos(a), r * w[i] * math.sin(a), z) for i, a in enumerate(t) for r, z in f]) + V(*c); F = [(i * m + j, ((i + 1) % seg) * m + j, ((i + 1) % seg) * m + (j + 1) % m, i * m + (j + 1) % m) for i in range(seg) for j in range(m)]
    # il verso delle facce: si prova sulla prima (fuori = lontano dal centro della sezione)
    cs = M @ V(np.mean([r for r, z in f]), 0, np.mean([z for r, z in f])) + V(*c); W = V(1, -1, 1); a, b, d = (vs[k] * W for k in F[0][:3]); g = (vs[F[0][0]] + vs[F[0][2]]) / 2 * W
    if np.dot(np.cross(b - a, d - a), g - cs * W) < 0: F = [x[::-1] for x in F]
    return p.add(vs, F, mat)


def tondi(A, Z, r, a, z): return np.hypot((np.angle(np.exp(1j * (A - math.radians(a))))) * r, Z - z)      # distanza (cm) dal centro di una finestra tonda


def su(r, a, z, fuori=0.0):
    """La terna di un punto su un muro tondo: x in fuori, y lungo il muro, z in alto; e il punto."""
    R = Rz(a); return R, R @ V(r + fuori, 0, z)


def metti(p, q, R, t, s=(1, 1, 1)): return p.join(q, R=np.asarray(R) @ np.diag(V(*np.broadcast_to(s, 3))), t=t)


def quat(R):
    m = np.asarray(R, float); t = np.trace(m)
    if t > 0: s = math.sqrt(t + 1) * 2; q = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, s / 4]
    else:
        i = int(np.argmax(np.diag(m))); j, k = (i + 1) % 3, (i + 2) % 3; s = math.sqrt(max(1e-9, m[i, i] - m[j, j] - m[k, k] + 1)) * 2; q = [0, 0, 0, 0]; q[i] = s / 4; q[j] = (m[j, i] + m[i, j]) / s; q[k] = (m[k, i] + m[i, k]) / s; q[3] = (m[k, j] - m[j, k]) / s
    return q


class Casa:
    """L'elenco dei pezzi di una casa. t in blocchi, s la scala. modo: 0 fermo, 1 gira (attorno alla sua x), 2 l'Occhio (guarda chi passa), 3 dondola (appeso), 4 respira."""
    def __init__(self): self.L = []; self.G = {}; self.g = 0      # g: a quale corpo appartiene il pezzo (0 = a nessuno in particolare)
    def __call__(self, nome, t=(0, 0, 0), R=E3, s=(1, 1, 1), modo=0, vel=0.0): q = (nome, np.asarray(R, float), V(*t), tuple(np.broadcast_to(s, 3).astype(float)), modo, vel); self.L.append(q); self.G[id(q)] = self.g; return self


def blocchi(cartella, k):
    """Il lotto fatto dal banco di prova: (solidi, dove si cammina, N, quota della strada, colori). Indici [z, y, x]."""
    n = ("R", "O", "V")[int(k[0])] + ("_palazzo" if k[2] == "P" else "_casa" + k[2]); v = np.fromfile(os.path.join(cartella, n + ".vox"), np.uint8) & 0x7F; w = np.fromfile(os.path.join(cartella, n + ".walk"), np.uint8); N = 128 if len(v) % (128 * 128) == 0 else 64
    try: N = int(open(os.path.join(cartella, "lato.txt")).read())
    except OSError: pass
    return v.reshape(-1, N, N), w.reshape(-1, N, N), N, 24


DIR = [(1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)]


def scoperti(v, G0):
    """Le facce dei blocchi che danno sull'aria: per ogni direzione gli indici (z, y, x)."""
    pieno = v > 0
    for d in DIR:
        q = np.zeros_like(pieno); sz, sy, sx = d[2], d[1], d[0]; a = [slice(None)] * 3; b = [slice(None)] * 3
        for ax, s in ((0, sz), (1, sy), (2, sx)):
            if s > 0: a[ax] = slice(0, -1); b[ax] = slice(1, None)
            if s < 0: a[ax] = slice(1, None); b[ax] = slice(0, -1)
        q[tuple(a)] = pieno[tuple(a)] & ~pieno[tuple(b)]; q[:G0 + 1] &= False if d[2] == 0 else q[:G0 + 1]; q[:G0] = False; yield d, np.argwhere(q)


def controllo(CATALOGO, CASE, cartella, solo):
    """La misura: quanta parte dei blocchi visti da fuori buca la veste, e quanta veste sta dove si cammina."""
    fatti = {}; g = 12.5
    for k, casa in CASE.items():
        if solo and k not in solo: continue
        v, walk, N, G0 = blocchi(cartella, k); H = v.shape[0]; n = int(N * B / g); nz = int((H - G0 + 4) * B / g); occ = np.zeros((n, n, nz), bool); dentro = {}
        vicino = v > 0      # i blocchi, allargati di uno: la veste puo' sporgere di mezzo metro
        for ax in range(3): vicino = vicino | np.roll(vicino, 1, ax) | np.roll(vicino, -1, ax)
        for nome, R, t, s, m, vel in casa.L:
            if nome not in fatti:
                q = CATALOGO[nome](); P = q.pos(); f4 = np.array([(f + (f[-1],))[:4] if len(f) < 4 else f[:4] for f in q.f if len(f) <= 4] or [(0, 0, 0, 0)]); A, B_, C, D = (P[f4[:, i]] for i in range(4)); L = [P]; lung = np.maximum(np.linalg.norm(B_ - A, axis=1), np.linalg.norm(D - A, axis=1))
                for lim, m_ in ((12, 3), (40, 9), (120, 25)):      # le facce grandi si riempiono di punti
                    i = lung > lim
                    if i.any(): [L.append((A[i] * (1 - a) + B_[i] * a) * (1 - b) + (D[i] * (1 - a) + C[i] * a) * b) for a in np.linspace(0, 1, m_) for b in np.linspace(0, 1, m_)]
                fatti[nome] = np.concatenate(L)
            W = (fatti[nome] * V(*s)) @ R.T + t * B; I = np.floor((W + V(N * B / 2, N * B / 2, 2 * B)) / g).astype(int); ok = ((I >= 0) & (I < V(n, n, nz))).all(1); I = I[ok]; occ[I[:, 0], I[:, 1], I[:, 2]] = True
            c = np.floor(W / B).astype(int) + np.array([N // 2, N // 2, G0]); ok = ((c >= 0) & (c < np.array([N, N, H]))).all(1); c = c[ok]; w = (walk[c[:, 2], c[:, 1], c[:, 0]] > 0) & ~vicino[c[:, 2], c[:, 1], c[:, 0]]; a = dentro.setdefault(nome, [0, 0, None]); a[0] += int(w.sum()); a[1] += len(c)
            if w.any() and a[2] is None: a[2] = (c[w][0] - np.array([N // 2, N // 2, G0])).tolist()
        nasc = int(open(os.path.join(cartella, 'nascosto.txt')).read()); tot = buca = 0; dove = {}; pieno = v > 0
        for d, F in scoperti(v, G0):
            if d[2] < 0 or not len(F): continue
            F = F[F[:, 0] > G0]; X = F[:, ::-1].astype(int); libero = np.ones(len(F), bool)      # da li' si vede il cielo o la strada?
            for u in range(1, N):
                Y = X + np.array(d) * u; dn = ((Y >= 0) & (Y < np.array([N, N, H]))).all(1)
                if not dn.any(): break
                Yc = np.clip(Y, 0, np.array([N, N, H]) - 1); libero &= ~(dn & pieno[Yc[:, 2], Yc[:, 1], Yc[:, 0]])
            libero &= v[X[:, 2], X[:, 1], X[:, 0]] != nasc; X = X[libero]; P0 = (X + .5 + np.array(d) * .5 - np.array([0, 0, G0])) * B; cop = np.zeros(len(X), bool)
            for u in np.arange(0, 150, g):
                I = np.floor((P0 + np.array(d) * u + V(0, 0, 2 * B)) / g).astype(int)
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1): J = np.clip(I + (np.array([0, dx, dy]) if d[0] else (np.array([dx, 0, dy]) if d[1] else np.array([dx, dy, 0]))), 0, np.array([n, n, nz]) - 1); cop |= occ[J[:, 0], J[:, 1], J[:, 2]]
            tot += len(X); buca += int((~cop).sum()); S_ = X[~cop] - np.array([N // 2, N // 2, G0])
            if os.environ.get('SPIA'): print('SPIA', d, S_[:400].tolist(), flush=True)
            for q in S_: c = tuple((q // 6 * 6 + 3).tolist()); dove[c] = dove.get(c, 0) + 1
        print("CONTROLLO %s: facce viste da fuori %d, scoperte %d (%.1f%%): %s" % (k, tot, buca, 100.0 * buca / max(1, tot), "  ".join("%s x%d" % (c, x) for c, x in sorted(dove.items(), key=lambda q: -q[1])[:9])), flush=True)
        for nome, (a, b, c) in dentro.items():
            if a > .02 * b: print("   DOVE SI CAMMINA %s %s: %d punti su %d (%.0f%%), per esempio %s" % (k, nome, a, b, 100 * a / b, c), flush=True)


def incastri(CATALOGO, CASE, solo):
    """L'altra misura: quali modelli si tagliano fra loro. Per ogni coppia di pezzi montati vicini, quanti triangoli si attraversano (sommati per tipo).
    I pezzi piantati apposta (una finestra nel suo muro) si vedono qui e si guardano a mano; due corpi diversi non devono mai comparire."""
    from mathutils.bvhtree import BVHTree
    base = {}
    for k, casa in CASE.items():
        if solo and k not in solo: continue
        L = []
        for q0 in casa.L:
            nome, R, t, s, m, vel = q0; gr = casa.G[id(q0)]
            if nome not in base: q = CATALOGO[nome](); base[nome] = (q.pos(), np.array([(f[0], f[i], f[i + 1]) for f in q.f for i in range(1, len(f) - 1)]))
            P, F = base[nome]; W = (P * V(*s)) @ R.T + t * B; T = W[F]; L.append((nome, W, F, T.min(1), T.max(1), W.min(0), W.max(0), gr))
        som = {}
        for i in range(len(L)):
            for j in range(i + 1, len(L)):
                a, b = L[i], L[j]; lo, hi = np.maximum(a[5], b[5]), np.minimum(a[6], b[6])
                if (lo >= hi).any() or a[7] and a[7] == b[7]: continue      # lo stesso corpo: i suoi pezzi sono cuciti insieme
                fa = a[2][((a[3] < hi) & (a[4] > lo)).all(1)]; fb = b[2][((b[3] < hi) & (b[4] > lo)).all(1)]
                if not len(fa) or not len(fb): continue
                n = len(BVHTree.FromPolygons(a[1].tolist(), fa.tolist()).overlap(BVHTree.FromPolygons(b[1].tolist(), fb.tolist())))
                if n: c = tuple(sorted((a[0] + ("#%d" % a[7] if a[7] else ""), b[0] + ("#%d" % b[7] if b[7] else "")))); x = som.setdefault(c, [0, 0, ((lo + hi) / 2 / B).round(0).astype(int).tolist()]); x[0] += 1; x[1] += n
        print("INCASTRI %s: %s" % (k, "  ".join("%s+%s x%d (%d) a %s;" % (c[0], c[1], x[0], x[1], x[2]) for c, x in sorted(som.items(), key=lambda q: -q[1][1]))), flush=True)


def pezzo_blocchi(cartella, k):
    """I blocchi come modello (arancioni), per vederli insieme alla veste."""
    v, walk, N, G0 = blocchi(cartella, k); v = np.where(v == int(open(os.path.join(cartella, 'nascosto.txt')).read()), 0, v); p = Pezzo(); M = Mat((0.95, 0.30, 0.02), .8, 0, var=0)
    for d, F in scoperti(v, G0):
        if not len(F): continue
        c = (F[:, ::-1] + .5 + np.array(d) * .5 - V(N / 2, N / 2, G0)) * B; u = V(*(d[1], d[2], d[0])) * 25; w = np.cross(V(*d), u); vs = np.stack([c - u - w, c + u - w, c + u + w, c - u + w], 1).reshape(-1, 3); vs2 = vs; i = np.arange(len(c)) * 4; f = np.stack([i, i + 1, i + 2, i + 3], 1); p.add(vs2, [tuple(x) for x in f.tolist()], M)
    return p


def snello(o):
    """Toglie i triangoli che non si vedono: fino a 40 mila restano tutti, poi se ne tiene uno su quattro. Il peso sul disco e su GitHub dipende da questo."""
    n = sum(len(f.vertices) - 2 for f in o.data.polygons); m = int(min(n, 40000 + max(0, n - 40000) * .26))
    if m < n: d = o.modifiers.new("dec", 'DECIMATE'); d.ratio = m / n; bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.modifier_apply(modifier="dec")
    return n, m


def avvia(CATALOGO, prefisso, CASE, viste):
    """-- foto <cartella> [case] | pezzi <cartella> [pezzi] | fbx <cartella> [pezzi] | dati <file>"""
    a = sys.argv[sys.argv.index("--") + 1:]; modo, out = a[0], a[1]; solo = a[2].split(",") if len(a) > 2 else None
    if modo == "dati":
        with open(out, "w") as f:
            for k, casa in CASE.items(): f.write(json.dumps([k, [[prefisso + "_" + n, t.tolist(), quat(R), list(s), m, v] for n, R, t, s, m, v in casa.L]]) + "\n")
        return
    if modo == "punti":      # la pelle di ogni pezzo in pochi punti (uno ogni settanta centimetri): il gioco ci trova i blocchi che il pezzo copre
        usati = {q[0] for c in CASE.values() for q in c.L}
        with open(out, "w") as f:
            for n in CATALOGO:
                if n not in usati: continue
                q = CATALOGO[n](); P = q.pos(); T = np.array([(x[0], x[i], x[i + 1]) for x in q.f for i in range(1, len(x) - 1)]); a_, b_, c_ = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]; L = [P]; g = np.maximum(np.linalg.norm(b_ - a_, axis=1), np.linalg.norm(c_ - a_, axis=1)) > 40
                for u in np.linspace(.05, .9, 9):
                    for v in np.linspace(.05, .9, 9):
                        if u + v < 1: L.append(a_[g] * u + b_[g] * v + c_[g] * (1 - u - v))
                P = np.concatenate(L); k = np.floor(P / 70.0).astype(int); _, i = np.unique(k, axis=0, return_index=True); Q = np.unique(np.clip(np.round(P[i] / 25), -127, 127).astype(int), axis=0); f.write(json.dumps([prefisso + "_" + n, Q.tolist(), P.min(0).round(0).tolist(), P.max(0).round(0).tolist()]) + "\n"); print("PUNTI", n, len(Q), flush=True)
        return
    if modo == "controllo": controllo(CATALOGO, CASE, out, solo); return
    if modo == "incastri": incastri(CATALOGO, CASE, out.split(",") if out != "tutte" else None); return
    os.makedirs(out, exist_ok=True); clear()
    if modo == "fbx":
        obs = []
        for n, f in CATALOGO.items():
            if solo and n not in solo: continue
            q = f(); finish(q, ao_rays=16, ao_dist=60); o = to_object(q, "SM_%s_%s" % (prefisso, n)); print("PEZZO", n, *snello(o), flush=True); export_fbx([o], out); bpy.data.objects.remove(o)
        return
    if modo == "pezzi":
        for n in solo or CATALOGO:
            clear(); q = CATALOGO[n](); P = q.pos(); c = (P.min(0) + P.max(0)) / 2; d = np.linalg.norm(P.max(0) - P.min(0)); foto_di([(q, E3, V(0, 0, 0), 1)], os.path.join(out, prefisso + "_" + n + ".png"), tuple(c), d * 1.35, yaw=28, pitch=14, size=(1000, 800))
        return
    fatti = {}
    for k, casa in CASE.items():
        if solo and k not in solo: continue
        clear(); L = []
        for n, R, t, s, m, v in casa.L:
            if n not in fatti: fatti[n] = CATALOGO[n]()
            L.append((fatti[n], R, t * B, s))
        if len(a) > 3: L.append((pezzo_blocchi(a[3], k), E3, V(0, 0, 0), (1, 1, 1)))
        look, dist, yaw, pitch = viste[k]; foto_di(L, os.path.join(out, prefisso + "_" + k + ".png"), look, dist, yaw=yaw, pitch=pitch, size=(1300, 1300), ao=5); print("FOTO", k, flush=True)

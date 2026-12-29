# EYE IN THE SKY - (Claude delle costruzioni) gli attrezzi per VESTIRE le caserme: rilievi scolpiti, cornici, tutto piegabile in tondo.
# Le facciate si disegnano piatte (x = in fuori, y = lungo il muro, z = in alto) e poi si piegano attorno all'asse con piega().
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from torrette_blender import *

VETRO = Mat((0.42, 0.40, 0.36), 0.18, 0.0, glow=0.42, var=0.35)
VETROB = Mat((0.10, 0.16, 0.26), 0.18, 0.0, glow=0.36, var=0.35)
PIETRA = Mat((0.17, 0.165, 0.165), 0.42, 0.0, edge=(0.34, 0.33, 0.32), var=0.25)
sm = lambda a, b, x: np.clip((x - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((x - a) / (b - a), 0, 1))
gob = lambda x, c, w: np.exp(-((x - c) / w) ** 2)          # una gobba
orlo = lambda d, w: np.clip(1 - np.abs(d) / w, 0, 1) ** .5    # un cordone tondo largo w


def pelle(p, mat, P, N, shade=None, buco=None, spess=6.0):
    """Una superficie a griglia P[i, j] con le normali N: il davanti, e un orlo girato in dentro tutto attorno (anche ai buchi)."""
    a, b = P.shape[:2]; I = np.arange(a * b).reshape(a, b); f = np.stack([I[:-1, :-1], I[1:, :-1], I[1:, 1:], I[:-1, 1:]], -1).reshape(-1, 4)
    if buco is not None: B = np.asarray(buco).reshape(-1); f = f[~(B[f].sum(1) >= 3)]
    V0 = P.reshape(-1, 3); Nn = np.broadcast_to(N, P.shape).reshape(-1, 3); M = V(1, -1, 1); w = V0 * M
    s = np.sum(np.cross(w[f[:, 1]] - w[f[:, 0]], w[f[:, 2]] - w[f[:, 0]]) * (Nn[f[:, 0]] * M), 1).sum()
    if s < 0: f = f[:, ::-1]
    # gli spigoli liberi: una fascia verso l'interno
    e = np.concatenate([np.stack([f[:, k], f[:, (k + 1) % 4]], 1) for k in range(4)]); key = {(x, y) for x, y in e.tolist()}; bordo = [(x, y) for x, y in e.tolist() if (y, x) not in key]
    us = sorted({x for q in bordo for x in q}); nuovo = {x: a * b + i for i, x in enumerate(us)}; V1 = np.vstack([V0, V0[us] - Nn[us] * spess]) if us else V0
    F = f.tolist() + [[y, x, nuovo[x], nuovo[y]] for x, y in bordo]
    usati = np.zeros(len(V1), bool); usati[np.unique(np.concatenate([np.ravel(q) for q in F]))] = True; mappa = np.cumsum(usati) - 1; V1 = V1[usati]; F = [tuple(int(mappa[k]) for k in q) for q in F]
    sh = np.ones(a * b) if shade is None else np.asarray(shade, float).reshape(-1); sh = np.concatenate([sh, sh[us] * .55])[usati] if us else sh[usati]
    n = len(V1); p.v.append(V1); p.f += [tuple(k + p.n for k in q) for q in F]; p.c.append(mat.col[None] * np.clip(sh, 0, 3)[:, None]); p.d.append(np.tile([mat.glow, mat.rough, mat.metal, mat.tint], (n, 1)).astype(float)); p.mats.append((p.n, p.n + n, mat)); p.n += n; return p


def rilievo(p, mat, y0, y1, z0, z1, fn, passo=5.0, buco=None, base=0.0, ombra=.030, spess=8.0):
    """Un muro scolpito: fn(Y, Z) dice quanto sporge (cm). buco(Y, Z) vero dove non c'e'. I solchi vengono piu' scuri."""
    ny, nz = max(2, int(round((y1 - y0) / passo)) + 1), max(2, int(round((z1 - z0) / passo)) + 1); Y, Z = np.meshgrid(np.linspace(y0, y1, ny), np.linspace(z0, z1, nz), indexing='ij')
    H = np.broadcast_to(fn(Y, Z), Y.shape); m = np.array([np.roll(H, (i, j), (0, 1)) for i in (-2, 0, 2) for j in (-2, 0, 2)]).mean(0); sh = np.clip(1 + (H - m) * ombra * 6, .45, 1.25)
    return pelle(p, mat, np.stack([base + H, Y, Z], -1), V(1, 0, 0), sh, None if buco is None else buco(Y, Z), spess)


def cornice(p, mat, prof, y0, y1, n=14, smusso=.8):
    """Una modanatura: il profilo (sporge, z) dal basso in alto, tirato lungo y; chiuso ai lati."""
    q = [np.array(x, float) for x in prof]; f = [q[0]]
    for i in range(1, len(q) - 1):
        a, b, d = q[i - 1], q[i], q[i + 1]; la, ld = np.linalg.norm(a - b), np.linalg.norm(d - b); k = min(smusso, la * .35, ld * .35); f += [b + (a - b) / max(la, 1e-6) * k, b + (d - b) / max(ld, 1e-6) * k]
    f.append(q[-1]); m = len(f); Y = np.linspace(y0, y1, n); vs = np.array([V(x, y, z) for y in Y for x, z in f])
    F = [(i * m + j, (i + 1) * m + j, (i + 1) * m + (j + 1) % m, i * m + (j + 1) % m) for i in range(n - 1) for j in range(m)] + [tuple(range(m))[::-1], tuple(range((n - 1) * m, n * m))]
    return p.add(vs, F, mat)


def piega(p, r):
    """Piega attorno all'asse Z: x = quanto sta fuori dal raggio r, y = arco."""
    out = []
    for v in p.v: a = v[:, 1] / r; q = r + v[:, 0]; out.append(np.stack([q * np.cos(a), q * np.sin(a), v[:, 2]], 1))
    p.v = out; return p


def foglia(p, mat, c, L, w, R=None, piega_=1.0, n=22):
    """Una foglia d'acanto: sale lungo z di R, la punta cade in fuori (x). I lobi e le nervature sono veri."""
    R = np.eye(3) if R is None else np.asarray(R); u = np.linspace(0, 1, n); m = 15; s = np.linspace(-1, 1, m); U, Q = np.meshgrid(u, s, indexing='ij')
    larg = w * np.interp(U, [0, .25, .6, .85, 1], [.55, .95, 1.0, .72, .22]) * (1 + .20 * np.abs(np.sin(U * 13.5)) * np.abs(Q))
    cz = L * np.interp(U, [0, .7, .88, 1], [0, .86, .99, .93]); cx = L * piega_ * np.interp(U, [0, .4, .7, .88, 1], [.03, .03, .10, .24, .36])
    cx = cx + w * (.10 * np.abs(np.cos(Q * 7.0)) * (1 - U * .5) + .28 * np.exp(-(Q * 6) ** 2) * (1 - U * .6) - .30 * Q ** 2)
    P = np.stack([cx, Q * larg, cz], -1) @ R.T + V(*c); return pelle(p, mat, P, R @ unit(V(1, 0, .15)), .72 + .4 * np.abs(np.cos(Q * 7.0)), spess=w * .12)


def voluta(p, mat, c, r, u, v, sp=4.0, giri=1.6):
    """Un ricciolo nel piano u, v."""
    t = np.linspace(0, 1, 46); q = [V(*c) + (V(*u) * math.cos(x * giri * 2 * PI) + V(*v) * math.sin(x * giri * 2 * PI)) * r * (1 - .82 * x) for x in t]; loft(p, mat, q, np.stack([np.interp(t, [0, 1], [r * .16, r * .09]), np.full(46, sp)], 1), tuple(unit(np.cross(u, v)))[::1] if False else tuple(V(*u) * 0 + unit(V(*u) + V(*v) * .01)), 10); ball(p, mat, c, (r * .2,) * 3, seg=12, ring=8)


def ovoli(p, mat, z, y0, y1, passo, r, x=0.0, a=1.35):
    """La fila di ovoli sotto le cornici."""
    n = int((y1 - y0) / passo)
    for i in range(n): ball(p, mat, (x, y0 + (i + .5) * (y1 - y0) / n, z), (r * .75, r * .85, r * a), seg=10, ring=7)


def foto_di(pezzi, path, look, dist, yaw=30, pitch=10, size=(1500, 1000), ao=8):
    """pezzi: [(Pezzo, R, t, scala)]"""
    fatti = {}
    for q, R, t, s in pezzi:
        if id(q) not in fatti: fatti[id(q)] = finish(q, ao_rays=ao, ao_dist=40)
        x = Pezzo().join(q, R=np.asarray(R) @ np.diag(V(*np.broadcast_to(s, 3))), t=t); o = to_object(x, "x"); o.data.materials.append(preview_material())
    bpy.context.scene.eevee.use_gtao = True; photo(path, look, dist, yaw=yaw, pitch=pitch, size=size, lens=40, sky=(.10, .11, .135), samples=24)


def esegui(CATALOGO, prefisso, monta_foto):
    """modo foto|fbx [solo,questi] cartella"""
    a = sys.argv[sys.argv.index("--") + 1:]; modo, out = a[0], a[1]; solo = a[2].split(",") if len(a) > 2 else None; os.makedirs(out, exist_ok=True); clear()
    if modo == "fbx":
        obs = []
        for n, f in CATALOGO.items():
            if solo and n not in solo: continue
            q = f(); print("PEZZO", n, q.n, flush=True); finish(q, ao_rays=22, ao_dist=45); obs.append(to_object(q, "SM_%s_%s" % (prefisso, n)))
        export_fbx(obs, out); return
    monta_foto({n: f() for n, f in CATALOGO.items() if not solo or n in solo}, out)

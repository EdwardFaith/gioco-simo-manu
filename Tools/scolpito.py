# EYE IN THE SKY - (Claude delle costruzioni) Lo scalpello: infittisce un modello e ci incide sopra vene, pori, fibre e graffi veri.
import numpy as np
from modelli_lib import *


def rum(P, f, seme=0):
    """Rumore liscio 3D, -1..1, su un mucchio di punti."""
    q = np.asarray(P, float) * f + seme * 17.31; i = np.floor(q).astype(np.int64); u = q - i; u = u * u * (3 - 2 * u); out = 0
    def h(a): n = (a[..., 0] * 73856093) ^ (a[..., 1] * 19349663) ^ (a[..., 2] * 83492791); n = (n ^ (n >> 13)) * 1274126177; return ((n ^ (n >> 16)) & 0xffff) / 32767.5 - 1
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1): out = out + h(i + np.array([dx, dy, dz])) * (u[..., 0] if dx else 1 - u[..., 0]) * (u[..., 1] if dy else 1 - u[..., 1]) * (u[..., 2] if dz else 1 - u[..., 2])
    return out


def cresta(P, f, seme=0): return 1 - np.abs(rum(P, f, seme)) * 2


def normali(p):
    P = p.pos(); N = np.zeros_like(P); M = V(1, -1, 1); W = P * M; T = np.array([(q[0], q[k], q[k + 1]) for q in p.f for k in range(1, len(q) - 1)]); n = np.cross(W[T[:, 1]] - W[T[:, 0]], W[T[:, 2]] - W[T[:, 0]])
    for k in range(3): np.add.at(N, T[:, k], n)
    N *= M; return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)


def scolpisci(p, tipi, lato=8.0, massimo=36000, forza=1.0, k=1.0):
    """tipi: {Mat: 'carne' | 'chitina' | 'osso' | 'ventre'}; k: scala dei disegni (piu' grande = piu' fini)."""
    infittisci(p, lato, massimo); P = p.pos(); N = normali(p); C = np.vstack(p.c).copy(); H = np.zeros(len(P)); D = np.vstack(p.d).copy()
    for a, b, m in p.mats:
        t = tipi.get(id(m)); q = P[a:b]
        if t is None or b <= a: continue
        if t == 'carne': v = np.clip(cresta(q, .040 * k, 1), 0, 1); f = np.abs(np.sin((q[:, 2] * .10 + 1.3 * rum(q, .025 * k, 3)) * k)); H[a:b] = 3.2 * v ** 4 + 1.6 * f ** .5 + .8 * rum(q, .16 * k, 2); c = (.62 + .75 * v ** 3) * (.72 + .28 * f)
        elif t == 'ventre': v = np.clip(cresta(q, .022 * k, 5), 0, 1); s = np.abs(np.sin(q[:, 0] * .11 * k + 1.2 * rum(q, .02, 7))); H[a:b] = 3.6 * v ** 5 + 2.4 * s ** .5 + .7 * rum(q, .12, 2); c = (1.05 - .62 * v ** 5) * (.70 + .30 * s ** .5); C[a:b] = C[a:b] * (1 - .55 * v ** 5)[:, None] + np.outer(.55 * v ** 5, V(.10, .012, .014))
        elif t == 'chitina': g = np.abs(np.sin((q @ V(.05, .16, .11) + 1.5 * rum(q, .03 * k, 4)) * k)); po = np.exp(-((rum(q, .11 * k, 8) - .55) / .10) ** 2); H[a:b] = 1.3 * g ** .5 - 1.7 * po + 1.5 * rum(q, .03 * k, 6); u = .5 + .5 * rum(q, .025 * k, 9); c = (.65 + .5 * g) * (1 - .45 * po); C[a:b] = C[a:b] * (1 - .55 * u)[:, None] + np.outer(.55 * u, V(.060, .034, .018))
        elif t == 'ferro': po = np.exp(-((rum(q, .16 * k, 8) - .60) / .10) ** 2); H[a:b] = .9 * rum(q, .045 * k, 6) + .35 * rum(q, .2 * k, 2) - 1.0 * po; col = np.clip(cresta(q * V(1, 1, .25), .06 * k, 3), 0, 1) ** 3; C[a:b] = C[a:b] * (1 - .45 * col)[:, None] + np.outer(.45 * col, V(.17, .062, .026)); c = (1 - .5 * po) * (.85 + .25 * rum(q, .02 * k, 5))
        elif t == 'marmo': g = np.clip(cresta(q, .035 * k, 3), 0, 1) ** 8; po = np.exp(-((rum(q, .13 * k, 8) - .66) / .08) ** 2); H[a:b] = .22 * rum(q, .10 * k, 6) - .45 * po - .20 * g; c = (1 - .32 * g) * (1 - .25 * po) * (.95 + .10 * rum(q, .03 * k, 5))
        else: g = np.abs(np.sin((q @ V(.13, .13, .02) + rum(q, .03 * k, 4)) * k)); H[a:b] = .8 * g + .7 * rum(q, .08 * k, 2); c = .62 + .45 * g
        C[a:b] *= np.asarray(c)[:, None]; D[a:b, 1] = np.clip(D[a:b, 1] + .10 * rum(q, .06, 12) + (.06 if t != 'ventre' else 0), .12, 1)
    p.v = [P + N * (H * forza)[:, None]]; p.c = [np.clip(C, 0, 3)]; p.d = [D]; return p

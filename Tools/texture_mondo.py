# EYE IN THE SKY - (Claude di Manu) LE SUPERFICI VERE DEL MONDO: una per ogni disegno dei blocchi (EyeTerra::BlockPattern), fatte da noi
# coi numeri (niente pacchetti scaricati), senza giunte. Per ognuna due immagini:
#   TMA_nn.png  RGB = quanto tinge il colore del blocco (128 = uguale), A = ruvidezza
#   TMB_nn.png  RG = la normale, B = l'altezza (per la profondita'), A = metallo
#   python Tools/texture_mondo.py <cartella> [numeri...]     poi Tools/build_mondo_vero.py
import sys, os
import numpy as np
from PIL import Image

N = 1024
fx = np.fft.fftfreq(N)[:, None] * N; fy = np.fft.fftfreq(N)[None, :] * N
FR = np.sqrt(fx * fx + fy * fy)
Y, X = np.mgrid[0:N, 0:N] / N
rng = np.random.default_rng(1)


def banda(lo, hi, esp=1.0, ax=1.0, ay=1.0):
    """rumore che si ripete, frequenze fra lo e hi; ax grande = allungato in orizzontale (per colonne: ay)"""
    f = np.sqrt((fx * ay) ** 2 + (fy * ax) ** 2)
    m = np.where((f >= lo) & (f <= hi), 1.0 / np.maximum(f, 1.0) ** esp, 0.0)
    a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * m).real
    return a / (a.std() + 1e-9)
def sfoca(a, s): return np.fft.ifft2(np.fft.fft2(a) * np.exp(-2 * (np.pi * s * FR / N) ** 2)).real
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t
def caso(i, j, s=0): return np.modf(np.abs(np.sin(i * 127.1 + j * 311.7 + s * 74.7) * 43758.5453))[0]
def rgb(*c): return np.array(c, float)[None, None, :]
def grig(a): return np.repeat(a[:, :, None], 3, 2)


def voro(C, stir=1.0, seme=0):
    """celle: distanza dal centro, dal bordo, numero della cella"""
    r = np.random.default_rng(seme + 7); jx = r.random((C, C)); jy = r.random((C, C)); idn = r.random((C, C))
    x = X * C; y = Y * C; cx = np.floor(x).astype(int); cy = np.floor(y).astype(int)
    d1 = np.full((N, N), 9.0); d2 = np.full((N, N), 9.0); idc = np.zeros((N, N))
    for oy in (-2, -1, 0, 1, 2):
        for ox in (-2, -1, 0, 1, 2):
            a = (cx + ox) % C; b = (cy + oy) % C
            d = np.hypot(cx + ox + jx[b, a] - x, (cy + oy + jy[b, a] - y) * stir)
            m = d < d1; d2 = np.where(m, d1, np.minimum(d2, d)); idc = np.where(m, idn[b, a], idc); d1 = np.where(m, d, d1)
    return d1, d2 - d1, idc


def graffi(n, lmin, lmax, larg, sfo=0.7):
    g = np.zeros((N, N))
    for _ in range(n):
        x, y = rng.random(2) * N; a = rng.random() * np.pi; L = rng.uniform(lmin, lmax); c = rng.normal(0, 0.0015); f = rng.uniform(0.3, 1.0)
        t = np.arange(0, L, 0.5); an = a + c * t
        px = x + np.cumsum(np.cos(an)) * 0.5; py = y + np.cumsum(np.sin(an)) * 0.5
        fo = f * np.sin(np.pi * np.clip(t / L, 0, 1)) ** 0.5
        for d in range(larg): np.maximum.at(g, (py.astype(int) % N, (px + d).astype(int) % N), fo)
    return np.clip(sfoca(g, sfo), 0, 1)


def griglia(nx, ny, largo, sfalsa=0.0, storto=0.0):
    """mattoni o piastre: maschera piena (1 dentro, 0 nella fuga), numero, posto dentro (0..1). largo = mezza fuga in pixel"""
    x = X * nx; y = Y * ny
    if storto: x = x + storto * banda(3, 20) ; y = y + storto * banda(3, 20)
    r = np.floor(y); x = x + sfalsa * (r % 2); c = np.floor(x); u = x - c; v = y - r
    d = np.minimum(np.minimum(u, 1 - u) * N / nx, np.minimum(v, 1 - v) * N / ny)
    return d, caso(c % nx, r % ny), caso(c % nx, r % ny, 3), u, v


def colature(quante, larg, lung, su=0.0):
    a = np.zeros((N, N))
    for _ in range(quante):
        x = rng.integers(N); y0 = int(su * N) if su >= 0 else rng.integers(N); L = int(rng.uniform(0.3, 1.0) * lung * N); w = rng.uniform(0.4, 1.0) * larg
        t = np.arange(L); fo = (1 - t / L) ** 1.4 * rng.uniform(0.3, 1.0)
        for d in range(-int(w * 2), int(w * 2) + 1): np.maximum.at(a, ((y0 + t) % N, (x + d + (np.sin(t * 0.02 + x) * 2).astype(int)) % N), fo * np.exp(-(d / w) ** 2))
    return np.clip(sfoca(a, 1.5), 0, 1)


def bulloni(posti, rag, h, col):
    for (cx, cy) in posti:
        dx = (X * N - cx + N / 2) % N - N / 2; dy = (Y * N - cy + N / 2) % N - N / 2; d = np.hypot(dx, dy)
        h = np.where(d < rag, np.maximum(h, 0.62 + 0.30 * np.sqrt(np.clip(1 - (d / rag) ** 2, 0, 1))), h)
        h = h - 0.16 * np.exp(-((d - rag * 1.25) / (rag * 0.22)) ** 2)
        col = col * (1 - 0.35 * np.exp(-((d - rag * 1.3) / (rag * 0.35)) ** 2)) * (1 + 0.22 * (d < rag * 0.8))
    return h, col


def pannelli(rett, h0=0.62, fuga=2.6):
    """lamiere rettangolari di misure diverse: (x0, y0, x1, y1) in frazioni"""
    d = np.zeros((N, N)); idd = np.zeros((N, N))
    for k, (a, b, c, e) in enumerate(rett):
        m = (X >= a) & (X < c) & (Y >= b) & (Y < e)
        q = np.minimum(np.minimum(X - a, c - X), np.minimum(Y - b, e - Y)) * N
        d = np.where(m, q, d); idd = np.where(m, caso(k, k * 3 + 1), idd)
    return d, idd


# ogni funzione torna: colore (N,N,3), ruvidezza, altezza, metallo, quanto e' forte il rilievo
def intonaco():
    gr = banda(80, 420, 0.4); la = banda(3, 18, 1.2); sp = ss(1.5, 2.6, banda(30, 160, 0.7))
    cr = np.exp(-(np.abs(banda(3, 60, 1.35)) / 0.016) ** 2) * ss(0.4, 1.3, banda(2, 6))
    h = 0.66 + 0.035 * gr + 0.045 * la - 0.16 * sp - 0.25 * cr
    c = 1.0 + 0.03 * la + 0.02 * gr - 0.14 * sp - 0.35 * cr - 0.08 * ss(0.2, 2.0, banda(2, 9, 1.3))
    return grig(c), 0.80 + 0.03 * gr - 0.03 * la, h, 0 * h, 3.0
def mattoni():
    d, i, j, u, v = griglia(8, 24, 0, 0.5, 0.012)
    bordo = d + 1.6 * banda(20, 160, 0.8); m = ss(3.0, 7.5, bordo)
    gr = banda(60, 420, 0.5); po = ss(1.7, 2.6, banda(40, 200, 0.6)); la = banda(2, 8, 1.2)
    h = mix(0.30 + 0.03 * gr, 0.72 + 0.16 * (i - 0.5) + 0.05 * banda(12, 60) + 0.03 * gr - 0.22 * po, m)
    cm = (0.74 + 0.44 * i) * (1 + 0.06 * gr + 0.05 * la) * (1 - 0.3 * po)
    c = cm[:, :, None] * (rgb(1, 1, 1) + (j[:, :, None] - 0.5) * rgb(0.18, -0.1, -0.16)); c = np.where((i > 0.93)[:, :, None], c * rgb(0.5, 0.48, 0.55), c)
    malta = (0.62 + 0.07 * gr)[:, :, None] * rgb(1.0, 1.35, 1.6)
    sal = ss(0.9, 2.2, banda(2, 20, 1.1))[:, :, None] * 0.22
    return mix(mix(malta, c, m[:, :, None]), rgb(1.4, 1.5, 1.6), sal), mix(0.93, 0.78 + 0.1 * (j - 0.5), m), h, 0 * h, 6.5
def assi():
    ny = 12; r = np.floor(Y * ny); v = Y * ny - r; off = caso(r, 5.0); xx = (X * 1 + off) % 1.0; e = np.floor(xx * 2); i = caso(r, e + off * 0)
    d = np.minimum(np.minimum(v, 1 - v) * N / ny, np.minimum((xx * 2) % 1, 1 - (xx * 2) % 1) * N / 2)
    ond = banda(2, 9, 1.2, 0.25, 1.0); ven = np.sin((v * 5.0 + i * 9.0 + 0.55 * ond + 0.25 * banda(2, 30, 1.2, 0.2, 1)) * 2 * np.pi)
    fib = banda(40, 500, 0.35, 0.045, 1.0) if False else banda(40, 500, 0.3, 14.0, 1.0)
    d1, d2, idc = voro(5, 1.0, 3); nod = (idc > 0.62) * np.exp(-(d1 / 0.10) ** 2); an = np.sin(d1 * 90) * np.exp(-(d1 / 0.16) ** 2) * (idc > 0.62)
    m = ss(1.5, 5.0, d); sp = np.exp(-(np.abs(banda(3, 60, 1.1, 10.0, 1.0)) / 0.02) ** 2) * 0.5
    h = mix(0.18, 0.68 + 0.10 * (i - 0.5) + 0.045 * ven + 0.035 * fib + 0.05 * an - 0.16 * sp, m)
    c = (0.78 + 0.42 * i) * (1 + 0.13 * ven + 0.09 * fib) * (1 - 0.55 * nod) * (1 - 0.45 * sp) * mix(0.35, 1, m)
    c = c[:, :, None] * (rgb(1, 1, 1) + (ven * 0.03)[:, :, None] * rgb(1, 0, -1))
    ch = [(((k * 0.5 + 0.02 - caso(np.float64(q), 5.0)) % 1) * N, (q + yy) / ny * N) for q in range(ny) for k in (0, 1) for yy in (0.28, 0.72)]
    for (cx, cy) in ch:
        dd = np.hypot((X * N - cx + N / 2) % N - N / 2, (Y * N - cy + N / 2) % N - N / 2); c = c * (1 - 0.7 * np.exp(-(dd / 4.0) ** 2))[:, :, None]; h = h - 0.1 * np.exp(-(dd / 4.0) ** 2)
    return c, 0.62 + 0.08 * fib - 0.05 * ven + 0.2 * (1 - m), h, 0 * h, 5.5
RETT = [(0, 0, .5, .34), (.5, 0, 1, .20), (.5, .20, .74, .62), (.74, .20, 1, .62), (0, .34, .28, .62), (.28, .34, .5, .62), (0, .62, .62, 1), (.62, .62, 1, .82), (.62, .82, 1, 1)]
def usura(h, d, c, met):
    gr = graffi(260, 15, 170, 1); gr2 = graffi(14, 150, 420, 2, 0.9); bo = np.exp(-(np.maximum(d - 3, 0) / 9.0)) * ss(0.2, 1.6, banda(8, 90, 0.8)); sc = ss(2.0, 2.7, banda(12, 120, 0.9))
    nudo = np.clip(0.75 * gr + gr2 + 0.9 * bo + sc, 0, 1)
    h = h - 0.035 * np.clip(gr + gr2, 0, 1) - 0.05 * np.clip(bo + sc, 0, 1)
    return h, c, nudo
def lamiera():
    d, i = pannelli(RETT); fine = banda(120, 450, 0.3); amm = banda(2, 10, 1.3)
    m = ss(2.0, 5.5, d); h = mix(0.16, 0.60 + 0.12 * (i - 0.5) + 0.018 * amm + 0.006 * fine, m)
    c = (0.93 + 0.16 * (i - 0.5)) * (1 + 0.02 * amm + 0.012 * fine)
    pos = []
    for (a, b, e, f) in RETT:
        o = 15; pos += [(a * N + o, b * N + o), (e * N - o, b * N + o), (a * N + o, f * N - o), (e * N - o, f * N - o)]
        if e - a > 0.4: pos += [((a + e) / 2 * N, b * N + o), ((a + e) / 2 * N, f * N - o)]
    h, c = bulloni(pos, 5.5, h, c)
    # una griglia d'aria e una fila di nervature stampate
    gx = (X > .55) & (X < .69) & (Y > .27) & (Y < .55); s = np.abs(np.modf(Y * 40)[0] - .5) * 2; h = np.where(gx, 0.22 + 0.42 * ss(.35, .75, s), h); c = np.where(gx, c * mix(0.25, 1.0, ss(.3, .7, s)), c)
    nx = (X > .06) & (X < .56) & (Y > .70) & (Y < .92); s = np.abs(np.modf(X * 24)[0] - .5) * 2; h = np.where(nx, h + 0.10 * ss(.2, .8, s) * ss(.70, .72, Y) * (1 - ss(.90, .92, Y)), h)
    h, c, nudo = usura(h, d, c, 0); sporco = ss(0, 26, d); col = colature(26, 5, 0.35, -1)
    c = c * mix(0.70, 1.0, sporco) * mix(0.35, 1, m) * (1 - 0.30 * col); c3 = mix(grig(c), rgb(1.55, 1.55, 1.6), (nudo * 0.42)[:, :, None])
    return c3, np.clip(0.44 + 0.05 * amm + 0.03 * fine - 0.12 * nudo + 0.22 * col + 0.14 * (1 - sporco), 0.15, 1), h, np.clip(0.55 + 0.45 * nudo - 0.3 * col, 0, 1) * m, 4.2
def marmo(n=4):
    d, i, j, u, v = griglia(n, n, 0); m = ss(1.2, 3.4, d); ox = (i * 3.1); w = banda(2, 14, 1.25)
    a = banda(2, 40, 1.35); b = banda(3, 60, 1.25); k = np.where(i > 0.5, 1.0, -1.0)
    ven = np.exp(-(np.abs(a * k + 0.35 * w + (i - 0.5) * 1.2) / 0.055) ** 2); ven2 = np.exp(-(np.abs(b + (j - 0.5) * 1.6) / 0.022) ** 2)
    neb = ss(-0.6, 1.8, a * k + 0.6 * w)
    c = (1.05 + 0.06 * (i - 0.5) - 0.12 * neb) [:, :, None] * rgb(1, 1, 1); c = mix(c, rgb(0.52, 0.54, 0.60), (0.55 * ven + 0.30 * ven2)[:, :, None]); c = mix(rgb(0.55, 0.53, 0.50), c, m[:, :, None])
    h = mix(0.40, 0.66 + 0.02 * (j - 0.5), m) - 0.012 * ven2; gr = graffi(60, 20, 160, 1)
    return c, np.clip(mix(0.8, 0.20 + 0.05 * (j - 0.5) + 0.08 * ss(0, 2, banda(2, 12)), m) + 0.10 * gr, 0, 1), h, 0 * h, 3.0
def storci(a, dx, dy):
    """la stessa immagine letta un po' piu' in la' (dx, dy in pixel): i bordi dritti diventano veri"""
    iy = (Y * N + dy); ix = (X * N + dx); y0 = np.floor(iy).astype(int); x0 = np.floor(ix).astype(int); fy_ = iy - y0; fx_ = ix - x0
    g = lambda q, w: a[q % N, w % N]
    return (g(y0, x0) * (1 - fx_) + g(y0, x0 + 1) * fx_) * (1 - fy_) + (g(y0 + 1, x0) * (1 - fx_) + g(y0 + 1, x0 + 1) * fx_) * fy_
def cresta(lo, hi, esp=1.0, ax=1.0, ay=1.0): return 1 - np.clip(np.abs(banda(lo, hi, esp, ax, ay)) / 1.8, 0, 1)
def roccia():
    """pietra spaccata: facce inclinate a gradoni, vene, fratture storte di tutte le misure, grana. (prima erano poligoni dritti: sembrava un pavimento)"""
    wx = 46 * banda(2, 9, 1.4) + 11 * banda(9, 50, 1.1); wy = 46 * banda(2, 9, 1.4) + 11 * banda(9, 50, 1.1)
    d1, b1, i1 = voro(6, 1.5, 5); r = np.random.default_rng(9); pend = r.random((64, 2)) - 0.5; q = np.clip((i1 * 63).astype(int), 0, 63)
    facce = storci(0.5 * (i1 - 0.5) + 1.2 * d1 * pend[q, 0] , wx, wy); bordo = storci(b1, wx, wy)
    d2, b2, i2 = voro(17, 1.3, 6); f2 = storci(i2 - 0.5 + d2 * 0.5, wx * 0.6, wy * 0.6); bordo2 = storci(b2, wx * 0.6, wy * 0.6)
    strati = storci(np.modf(Y * 7 + 10)[0], 0 * wx, wy * 1.8); fi = banda(60, 450, 0.45); me = banda(4, 60, 1.05); ri = cresta(3, 70, 1.15)
    frat = np.exp(-(bordo / 0.05) ** 2) * ss(-0.5, 0.9, banda(2, 8, 1.0)); vena = np.exp(-(np.abs(storci(banda(2, 26, 1.3), wx, wy)) / 0.03) ** 2) * ss(0.2, 1.3, banda(2, 6))
    h = 0.50 + 0.24 * facce + 0.10 * f2 + 0.09 * (strati - 0.5) + 0.05 * me + 0.10 * (ri - 0.6) + 0.030 * fi - 0.22 * frat - 0.03 * np.exp(-(bordo2 / 0.04) ** 2)
    c = 0.70 + 0.20 * facce + 0.09 * f2 + 0.07 * (strati - 0.5) + 0.06 * me + 0.10 * (ri - 0.6) + 0.055 * fi
    c = c * (1 - 0.45 * frat) + 0.22 * vena; li = ss(1.2, 2.2, banda(4, 60, 1.0))[:, :, None] * 0.30
    c = mix(grig(np.clip(c, 0.08, 2)) * (rgb(1, 1, 1) + (0.035 * banda(2, 8, 1.2))[:, :, None] * rgb(1, 0.3, -0.8)), rgb(0.72, 0.84, 0.55) * 0.8, li)
    return c, 0.88 + 0.04 * fi - 0.1 * vena, h, 0 * h, 9.0
def fili(quanti, lmin, lmax, larg):
    """erba e foglie strette: ogni filo ha la sua altezza e la sua tinta; quello sopra copre"""
    h = np.zeros((N, N)); t = np.zeros((N, N)); 
    for k in range(quanti):
        x, y = rng.random(2) * N; a = rng.random() * 2 * np.pi; L = rng.uniform(lmin, lmax); c = rng.normal(0, 0.012); z = 0.25 + 0.75 * k / quanti; ti = rng.random()
        s = np.arange(0, L, 0.7); an = a + c * s; px = x + np.cumsum(np.cos(an)) * 0.7; py = y + np.cumsum(np.sin(an)) * 0.7; w = larg * np.sin(np.pi * np.clip(s / L * 0.85 + 0.12, 0, 1)); nx = -np.sin(an); ny = np.cos(an)
        for o in np.arange(-larg, larg + 0.1, 0.6):
            q = np.abs(o) <= w
            iy = (py[q] + ny[q] * o).astype(int) % N; ix = (px[q] + nx[q] * o).astype(int) % N
            zz = z * (0.55 + 0.45 * s[q] / L) * (1 - 0.25 * (o / larg) ** 2); g = zz > h[iy, ix]
            h[iy[g], ix[g]] = zz[g]; t[iy[g], ix[g]] = ti
    return h, t
def erba():
    h, t = fili(15000, 22, 60, 1.7); la = banda(2, 9, 1.2)
    c = (0.42 + 0.85 * h) * (0.84 + 0.32 * t); c = grig(c) * (rgb(1, 1, 1) + ((t - 0.5) * 0.35 + 0.10 * la)[:, :, None] * rgb(1.0, 0.45, -0.7)); sec = (t > 0.93)[:, :, None]
    c = np.where(sec, c * rgb(1.75, 1.35, 0.8), c); terra = (h < 0.12)[:, :, None]; c = np.where(terra, rgb(0.85, 0.5, 0.35) * 0.45, c)
    return c, 0.80 + 0.1 * (1 - h), 0.15 + 0.75 * h, 0 * h, 4.5
def terra():
    d1, b1, i1 = voro(16, 1.0, 8); fi = banda(30, 400, 0.55); la = banda(2, 12, 1.2); sas = (i1 > 0.80) * ss(0.42, 0.24, d1)
    h = 0.42 + 0.08 * la + 0.09 * fi + 0.34 * sas; c = (0.85 + 0.10 * la + 0.12 * fi); c = mix(grig(c), rgb(1.5, 1.6, 1.75) * (0.8 + 0.4 * i1)[:, :, None], (0.8 * sas)[:, :, None])
    return c, 0.93 - 0.12 * sas, h, 0 * h, 6.0
def sabbia():
    p = (Y * 14 + 0.55 * banda(1, 5, 1.0) + 0.10 * banda(5, 20)) % 1.0; on = np.where(p < 0.7, p / 0.7, (1 - p) / 0.3); on = sfoca(on, 3); gr = banda(150, 512, 0.0); la = banda(1, 6, 1.0)
    h = 0.35 + 0.35 * on + 0.03 * gr; c = 0.93 + 0.12 * on + 0.05 * gr + 0.03 * la; scu = ss(2.4, 3.0, gr); c = c * (1 - 0.45 * scu)
    return grig(c) * (rgb(1, 1, 1) + (la * 0.02)[:, :, None] * rgb(1, 0, -1)), 0.90 + 0.03 * gr, h, 0 * h, 3.4
def cemento():
    d, i, j, u, v = griglia(1, 2, 0); fi = banda(60, 450, 0.35); la = banda(2, 16, 1.25); bu = ss(1.9, 2.5, banda(35, 170, 0.5)); m = ss(1.0, 4.0, d)
    ass = np.sin(Y * N / 6.0) * 0; cas = np.modf(Y * 8)[0]; gi = np.exp(-(np.minimum(cas, 1 - cas) * N / 8 / 1.6) ** 2) * 0.35
    cr = np.exp(-(np.abs(banda(2, 60, 1.4)) / 0.012) ** 2) * ss(0.5, 1.4, banda(2, 5)); col = colature(16, 9, 0.5, 0.0) + 0.8 * colature(10, 7, 0.4, 0.5); col = np.clip(col, 0, 1)
    h = mix(0.30, 0.66 + 0.022 * fi + 0.03 * la, m) - 0.20 * bu - 0.05 * gi - 0.24 * cr; c = (0.97 + 0.07 * la + 0.035 * fi + 0.05 * (i - 0.5)) * (1 - 0.35 * bu) * (1 - 0.10 * gi) * (1 - 0.5 * cr) * mix(0.55, 1, m) * (1 - 0.38 * col)
    for cy in (0.13, 0.37, 0.63, 0.87):
        for cx in (0.25, 0.75):
            dd = np.hypot((X - cx) * N, (Y - cy) * N); h = np.where(dd < 11, 0.22, h) - 0.05 * np.exp(-((dd - 13) / 3) ** 2); c = np.where(dd < 11, c * 0.45, c)
    return grig(c) * (rgb(1, 1, 1) + (0.10 * col + 0.02 * la)[:, :, None] * rgb(0.6, 0.1, -0.5)), np.clip(0.80 + 0.04 * fi - 0.06 * la + 0.08 * col, 0, 1), h, 0 * h, 4.2
def vetro():
    d, i, j, u, v = griglia(2, 2, 0); te = ss(9, 12, d); sp = ss(0, 60, d); la = banda(2, 9, 1.2); po = banda(60, 450, 0.3); gr = graffi(40, 30, 200, 1); col = colature(24, 3, 0.35, -1)
    h = mix(0.85, 0.35, te) + 0.004 * la * te; c = mix(0.55, 1.0 + 0.25 * ss(-0.5, 1.5, np.sin((X + Y) * 2 * np.pi * 2 + i * 6)) * 0.6, te)
    sporco = (1 - sp) * 0.5 + 0.12 * ss(0.5, 2, la) + 0.25 * col; c3 = mix(grig(c), rgb(0.9, 0.85, 0.75), (np.clip(sporco, 0, 1) * 0.4 * te)[:, :, None])
    return c3, np.clip(mix(0.45, 0.07 + 0.35 * sporco + 0.15 * gr, te), 0.04, 1), h, 0.9 * (1 - te), 3.5
def cassa():
    d, i, j, u, v = griglia(4, 4, 0); w = N / 4; co = ss(27, 25, d); ax = u * w; ay = v * w; dia = np.abs(ax - ay) / 1.4142; dg = ss(17, 15, dia) * (1 - co)
    vt = np.maximum(v * w < 26, v * w > w - 26); fh = banda(40, 500, 0.3, 14, 1); fv = banda(40, 500, 0.3, 1, 14); ta = np.modf(v * 6)[0]; fu = np.exp(-(np.minimum(ta, 1 - ta) * w / 6 / 1.6) ** 2)
    base = 0.38 + 0.03 * fh - 0.16 * fu; h = np.where(co > 0.5, 0.80 + 0.03 * np.where(vt, fh, fv), np.where(dg > 0.5, 0.72 + 0.03 * fv, base)); h = h * ss(0, 3, d) + 0.1; h = sfoca(h, 0.8)
    c = np.where(co > 0.5, 0.92 + 0.10 * np.where(vt, fh, fv), np.where(dg > 0.5, 0.86 + 0.1 * fv, (0.72 + 0.10 * fh) * (1 - 0.6 * fu))) * (0.9 + 0.2 * i)
    omb = np.exp(-np.maximum(d - 26, 0) / 7) * (co < 0.5) + np.exp(-np.maximum(dia - 16, 0) / 6) * (co < 0.5) * (dg < 0.5); c = c * (1 - 0.35 * np.clip(omb, 0, 1)) * mix(0.3, 1, ss(0, 4, d))
    for ox in (13, w - 13):
        for oy in (13, w - 13): dd = np.hypot(ax - ox, ay - oy); c = np.where(dd < 4.5, 0.5, c); h = np.where(dd < 4.5, 0.92, h)
    return grig(c), 0.72 + 0.06 * fh, h, 0 * h, 6.0
def pericolo():
    s = np.modf((X + Y) * 4)[0]; b = (s < 0.5); d = np.minimum(np.abs(s - 0.5), np.minimum(s, 1 - s)); con = ss(1.15, 1.9, banda(8, 120, 0.8)) ; gr = graffi(200, 20, 180, 1); nudo = np.clip(con + 0.7 * gr, 0, 1); la = banda(2, 12, 1.2); fi = banda(100, 450, 0.3)
    c = np.where(b[:, :, None], rgb(1, 1, 1), rgb(0.05, 0.055, 0.08)) * (1 + 0.05 * la + 0.02 * fi)[:, :, None]; c = mix(c, rgb(0.42, 0.40, 0.8), nudo[:, :, None] * 0.85)
    h = 0.62 - 0.05 * nudo + 0.012 * la + 0.006 * fi
    return c, np.clip(0.42 + 0.05 * la + 0.2 * con, 0, 1), h, 0.8 * nudo, 3.0
def carne():
    w = 0.03 * banda(2, 14, 1.1); v1 = np.exp(-(np.abs(banda(2, 22, 1.2)) / 0.10) ** 2); v2 = np.exp(-(np.abs(banda(6, 60, 1.1)) / 0.08) ** 2); d1, b1, i1 = voro(26, 1.0, 12); la = banda(2, 9, 1.2); fib = banda(20, 260, 0.6, 5, 1)
    h = 0.45 + 0.24 * v1 + 0.09 * v2 + 0.10 * ss(0, 0.35, b1) + 0.06 * la + 0.03 * fib; c = grig(0.92 + 0.10 * la + 0.06 * fib) * rgb(1, 1, 1)
    c = mix(c, rgb(0.55, 0.30, 0.55), (0.65 * v1)[:, :, None]); c = mix(c, rgb(1.35, 1.6, 1.5), (0.28 * v2 * (1 - v1))[:, :, None]); c = c * mix(0.72, 1.05, ss(0, 0.3, b1))[:, :, None]
    return c, np.clip(0.30 + 0.06 * la + 0.18 * (1 - ss(0, 0.3, b1)), 0.1, 1), h, 0 * h, 6.5
def ruggine():
    d, i = pannelli(RETT); m = ss(2.0, 5.5, d); la = banda(2, 40, 1.15); fi = banda(60, 450, 0.4); ru = ss(-0.35, 0.9, la + 0.8 * np.exp(-d / 18)); sc = ss(1.4, 2.2, banda(12, 130, 0.9)) * ru; col = colature(40, 6, 0.45, -1)
    h = mix(0.14, 0.60 + 0.10 * (i - 0.5) + 0.05 * ru * fi + 0.06 * ru - 0.12 * sc, m); c = grig(0.98 + 0.14 * (i - 0.5) + 0.02 * fi); r = grig(0.9 + 0.22 * fi * 0.5 + 0.2 * banda(10, 80)) * rgb(1.35, 0.62, 0.32)
    c = mix(c, r, np.clip(ru * 0.9 + col * 0.6, 0, 1)[:, :, None]); c = mix(c, rgb(0.45, 0.22, 0.14), (0.7 * sc)[:, :, None]) * mix(0.35, 1, m)[:, :, None]
    pos = [(a * N + 15, b * N + 15) for (a, b, e, f) in RETT] + [(e * N - 15, f * N - 15) for (a, b, e, f) in RETT]; h, k = bulloni(pos, 5.5, h, np.ones((N, N)))
    return np.clip(c * k[:, :, None], 0, 2), np.clip(mix(0.48, 0.92, ru) + 0.03 * fi, 0, 1), h, 0.65 * (1 - ru) * m, 5.5
def neve():
    la = banda(1, 8, 1.1); fi = banda(120, 512, 0.0); gr = banda(10, 60, 0.9); h = 0.5 + 0.10 * la + 0.03 * gr + 0.02 * fi; bri = ss(2.6, 3.2, fi)
    return grig(1.0 + 0.02 * la + 0.02 * fi) * (rgb(1, 1, 1) - (0.05 * ss(0.5, -1.5, la))[:, :, None] * rgb(1, 0.4, -0.3)), np.clip(0.62 + 0.05 * gr - 0.4 * bri, 0.1, 1), h, 0 * h, 3.2
def asfalto():
    d1, b1, i1 = voro(110, 1.0, 14); sa = ss(0.55, 0.25, d1); la = banda(2, 14, 1.2); cr = np.exp(-(np.abs(banda(2, 60, 1.3)) / 0.016) ** 2) * ss(-0.2, 1.0, banda(2, 6)); top = ss(1.1, 1.2, banda(1, 4, 1.0))
    h = 0.45 + 0.20 * sa * (0.5 + i1) + 0.03 * la - 0.38 * cr + 0.05 * top; c = (0.62 + 0.34 * sa * (i1 - 0.25) + 0.05 * la) * (1 - 0.6 * cr) * (1 - 0.22 * top)
    return grig(c), np.clip(0.86 - 0.10 * sa * i1 + 0.05 * cr - 0.10 * top, 0, 1), h, 0 * h, 4.0
def foglie():
    h, t = fili(5200, 26, 48, 6.0); ner = 0.5 + 0.5 * np.sin((X + Y) * N * 0.6); c = (0.36 + 0.95 * h) * (0.78 + 0.44 * t)
    c = grig(c) * (rgb(1, 1, 1) + ((t - 0.5) * 0.4)[:, :, None] * rgb(0.9, 0.3, -0.5)); c = np.where((h < 0.1)[:, :, None], rgb(0.2, 0.2, 0.18), c)
    return c, 0.52 + 0.2 * (1 - h), 0.05 + 0.9 * h, 0 * h, 6.0
def circuiti():
    G = 32; h = np.full((N, N), 0.45) + 0.012 * banda(60, 400, 0.4); c = np.ones((N, N, 3)) * 0.62; met = np.zeros((N, N)); r = np.random.default_rng(4); p = N // G
    def riga(x0, y0, x1, y1, w):
        nonlocal h, c, met
        yy = np.arange(min(y0, y1) - w, max(y0, y1) + w + 1) % N; xx = np.arange(min(x0, x1) - w, max(x0, x1) + w + 1) % N; q = np.ix_(yy, xx); h[q] = 0.58; c[q] = (1.75, 1.35, 0.7); met[q] = 0.9
    for _ in range(95):
        x, y = r.integers(G, size=2) * p; 
        for _ in range(r.integers(2, 6)):
            L = r.integers(1, 7) * p; s = r.choice((-1, 1))
            if r.random() < 0.5: riga(x, y, x + s * L, y, 2); x += s * L
            else: riga(x, y, x, y + s * L, 2); y += s * L
        dd = np.hypot((X * N - x + N / 2) % N - N / 2, (Y * N - y + N / 2) % N - N / 2); h = np.where(dd < 7, 0.64, h); c = np.where((dd < 7)[:, :, None], rgb(1.9, 1.5, 0.8), c); met = np.where(dd < 7, 1, met); h = np.where(dd < 3, 0.2, h); c = np.where((dd < 3)[:, :, None], 0.1, c)
    for _ in range(20):
        x, y = r.integers(G, size=2) * p; w, k = r.integers(2, 6, size=2) * p; ax = (X * N - x) % N; ay = (Y * N - y) % N; m = (ax < w) & (ay < k); bo = np.minimum(np.minimum(ax, w - ax), np.minimum(ay, k - ay)); h = np.where(m, 0.72 + 0.14 * ss(0, 5, bo), h); c = np.where(m[:, :, None], 0.16, c); met = np.where(m, 0, met)
        pi = (ax < w) & (((ay > k) & (ay < k + 8)) | (ay > N - 8)) & (np.modf(ax / 12)[0] < 0.5); h = np.where(pi, 0.60, h); c = np.where(pi[:, :, None], 1.9, c); met = np.where(pi, 1, met)
    return c, np.where(met > 0.5, 0.30, 0.52), sfoca(h, 0.7), met, 4.0
def tessuto():
    P = 96; x = X * P + 0.05 * banda(3, 30); y = Y * P + 0.05 * banda(3, 30); cx = np.abs(np.sin(np.pi * x)); cy = np.abs(np.sin(np.pi * y)); so = (np.floor(x) + np.floor(y)) % 2; fl = np.where(so > 0.5, cx ** 0.6 * (0.55 + 0.45 * cy), cy ** 0.6 * (0.55 + 0.45 * cx)); la = banda(1, 7, 1.1); fi = banda(120, 500, 0.2)
    return grig((0.70 + 0.36 * fl) * (1 + 0.05 * la + 0.05 * fi)), 0.92 - 0.06 * fl, 0.25 + 0.45 * fl + 0.07 * la + 0.02 * fi, 0 * fl, 3.2
def parati():
    s = ss(0.02, -0.02, np.abs(np.modf(X * 4)[0] - 0.5) - 0.25); u = (X * 4) % 1 - 0.5; v = (Y * 4 + 0.5 * (np.floor(X * 4) % 2)) % 1 - 0.5; r = np.hypot(u, v * 0.8); a = np.arctan2(v, u); fio = ss(0.02, -0.02, r - (0.20 + 0.10 * np.cos(6 * a)) ) - ss(0.02, -0.02, r - (0.08 + 0.03 * np.cos(6 * a))); ge = ss(0.012, 0.0, np.abs(u - 0.06 * np.sin(v * 12.566)) - 0.012) * (1 - ss(0.02, -0.02, r - 0.33)); fi = banda(120, 500, 0.2); la = banda(1, 9, 1.2)
    o = np.clip(fio + ge, 0, 1); c = grig((0.88 + 0.10 * s) * (1 + 0.03 * la + 0.02 * fi)); c = mix(c, rgb(1.45, 1.22, 0.85), (0.75 * o)[:, :, None]); st = ss(1.2, 2.2, la) * 0.2
    return c * (1 - st)[:, :, None], 0.82 - 0.34 * o, 0.5 + 0.06 * o + 0.012 * fi, 0.35 * o, 2.6
RE2 = [(0, 0, .25, .5), (.25, 0, .75, .25), (.75, 0, 1, .375), (.25, .25, .5, .5), (.5, .25, .75, .5), (.75, .375, 1, .75), (0, .5, .5, .75), (.5, .5, .75, 1), (0, .75, .25, 1), (.25, .75, .5, 1), (.75, .75, 1, 1)]
def scafo():
    """le corazze delle navi: piastre grandi verniciate, con la seconda pelle, i portelli e le viti"""
    d, i = pannelli(RE2); fi = banda(120, 450, 0.3); amm = banda(2, 10, 1.3); m = ss(1.6, 4.5, d); h = mix(0.12, 0.56 + 0.14 * (i - 0.5) + 0.014 * amm + 0.004 * fi, m); c = 1.0 + 0.12 * (i - 0.5) + 0.02 * amm + 0.01 * fi
    for k, (a, b, e, f) in enumerate(RE2):   # la seconda pelle: un rialzo smussato dentro qualche piastra
        if k % 3 == 1: continue
        q = np.minimum(np.minimum(X - a, e - X), np.minimum(Y - b, f - Y)) * N; q = np.where((X >= a) & (X < e) & (Y >= b) & (Y < f), q, 0); h = h + 0.12 * ss(22, 28, q); c = c * (1 - 0.18 * np.exp(-((q - 21) / 3.0) ** 2))
    h, c = bulloni([(x * N + sx * 11, y * N + sy * 11) for (a, b, e, f) in RE2 for (x, y, sx, sy) in ((a, b, 1, 1), (e, b, -1, 1), (a, f, 1, -1), (e, f, -1, -1))], 3.6, h, c)
    gx = (X > .555) & (X < .695) & (Y > .60) & (Y < .90); s = np.abs(np.modf(Y * 50)[0] - .5) * 2; h = np.where(gx, 0.20 + 0.45 * ss(.35, .75, s), h); c = np.where(gx, mix(0.22, 0.85, ss(.3, .7, s)), c)
    h, c, nudo = usura(h, d, c, 0); col = colature(34, 4, 0.30, -1); c = c * mix(0.35, 1, m) * mix(0.80, 1, ss(0, 20, d)) * (1 - 0.26 * col)
    return mix(grig(c), rgb(1.25, 1.25, 1.3), (nudo * 0.36)[:, :, None]), np.clip(0.40 + 0.04 * amm + 0.02 * fi - 0.05 * nudo + 0.24 * col, 0.15, 1), h, np.clip(0.30 + 0.6 * nudo, 0, 1) * m, 4.0


def corteccia():
    """la scorza: creste lunghe e storte che si aprono e si richiudono, spaccature profonde, lichene"""
    a = banda(6, 60, 0.8, 1.0, 5.0)
    cr = 1 - np.abs(np.clip(a, -2.2, 2.2)) / 2.2; cr = ss(0.25, 0.95, cr); fi = banda(60, 450, 0.4); pi = ss(0.4, 1.6, banda(10, 90, 0.9)); la = banda(2, 9, 1.2)
    h = 0.80 - 0.52 * cr ** 2 + 0.05 * fi + 0.07 * pi
    c = (0.98 - 0.62 * cr ** 1.5) * (1 + 0.09 * fi + 0.10 * la) + 0.10 * pi
    li = (ss(1.1, 2.1, banda(3, 40, 1.0)) * (1 - cr))[:, :, None] * 0.45
    c = mix(grig(c) * (rgb(1, 1, 1) + (0.03 * la)[:, :, None] * rgb(1, 0.3, -0.7)), rgb(0.80, 0.95, 0.66), li)
    return c, 0.88 + 0.05 * fi, h, 0 * h, 9.0
def scolpito():
    """pietra scolpita senza fughe: vene, colature, sporco nelle conche, qualche scheggiatura"""
    a = banda(2, 40, 1.35); b = banda(3, 60, 1.25); fi = banda(60, 450, 0.4); la = banda(2, 9, 1.2); me = banda(8, 60, 0.9)
    ven = np.exp(-(np.abs(a) / 0.05) ** 2) * ss(-0.3, 1.0, la); ven2 = np.exp(-(np.abs(b) / 0.02) ** 2) * 0.6
    sch = ss(1.7, 2.3, banda(18, 90, 0.7)); col = ss(0.9, 2.2, banda(2, 14, 1.2)) * 0.6
    c = (1.0 + 0.05 * la + 0.05 * me + 0.03 * fi) * (1 - 0.30 * ven) * (1 - 0.22 * ven2) * (1 - 0.18 * sch) * (1 - 0.32 * col)
    h = 0.62 + 0.035 * me + 0.012 * fi - 0.10 * sch - 0.02 * ven2
    return grig(c) * (rgb(1, 1, 1) + (0.10 * col + 0.02 * la)[:, :, None] * rgb(0.6, 0.15, -0.5)), np.clip(0.50 + 0.10 * me + 0.22 * col + 0.2 * sch, 0.2, 1), h, 0 * h, 3.6
def battuto():
    """metallo battuto a martello: conche larghe, graffi, patina scura dove l'acqua si ferma"""
    d1, b1, i1 = voro(13, 1.0, 12); con = ss(0.0, 0.55, d1); fi = banda(120, 450, 0.3); pa = ss(0.3, 1.8, banda(3, 40, 1.15)); gr = graffi(70, 20, 160, 1); col = 0.0 * pa
    h = 0.45 + 0.22 * con + 0.05 * (i1 - 0.5) + 0.01 * fi - 0.02 * gr; sp = np.clip(0.75 * pa * (1 - con * 0.6) + 0.55 * col, 0, 1)
    c = (0.92 + 0.10 * con + 0.06 * (i1 - 0.5) + 0.02 * fi + 0.10 * gr) * (1 - 0.55 * sp)
    return grig(c) * (rgb(1, 1, 1) + (0.10 * sp)[:, :, None] * rgb(0.2, 0.0, -0.6)), np.clip(0.30 + 0.05 * fi + 0.10 * gr + 0.40 * sp, 0.12, 1), h, np.clip(0.95 - 0.55 * sp, 0, 1), 3.2
TUTTE = [intonaco, mattoni, assi, lamiera, marmo, roccia, erba, sabbia, cemento, vetro, cassa, pericolo, carne, ruggine, neve, asfalto, foglie, circuiti, tessuto, parati, terra, scafo, corteccia, scolpito, battuto]
if __name__ == "__main__":
    fuori = sys.argv[1]; os.makedirs(fuori, exist_ok=True)
    for k in ([int(a) for a in sys.argv[2:]] or range(len(TUTTE))):
        rng = np.random.default_rng(100 + k); c, r, h, me, f = TUTTE[k](); h = np.clip(h, 0, 1)
        gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * f; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * f; q = 1 / np.sqrt(gx * gx + gy * gy + 1)
        A = np.concatenate([np.clip(c, 0, 2) * 0.5, np.clip(r, 0, 1)[:, :, None]], 2); B = np.stack([-gx * q * .5 + .5, -gy * q * .5 + .5, h, np.clip(me, 0, 1)], 2)
        for s, im in (("A", A), ("B", B)): Image.fromarray((np.clip(im, 0, 1) * 255 + .5).astype(np.uint8), "RGBA").save(os.path.join(fuori, "TM%s_%02d.png" % (s, k)), compress_level=1)
        print(k, TUTTE[k].__name__, "media %.2f" % c.mean(), flush=True)

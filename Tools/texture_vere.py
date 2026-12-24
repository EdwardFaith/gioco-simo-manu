# EYE IN THE SKY - (Claude di Manu) LE TEXTURE DEI MODELLI: tre superfici che si ripetono senza giunte, fatte da noi coi numeri
# (niente pacchetti scaricati). R,G = la normale, B = l'altezza (solchi bui, creste chiare), A = la ruvidezza.
#   python Tools/texture_vere.py <cartella>      -> T_Metallo.png, T_Stoffa.png, T_Pelle.png  (poi Tools/materiale_vero.py)
import sys, os
import numpy as np
from PIL import Image

N = 1024
rng = np.random.default_rng(23)
fx = np.fft.fftfreq(N)[:, None] * N; fy = np.fft.fftfreq(N)[None, :] * N
FR = np.sqrt(fx * fx + fy * fy)


def norm(a): return (a - a.min()) / (a.max() - a.min() + 1e-9)
def banda(lo, hi, esp=1.0, ax=1.0, ay=1.0):
    """rumore che si ripete, con le frequenze fra lo e hi (ax, ay: allungato)"""
    f = np.sqrt((fx * ax) ** 2 + (fy * ay) ** 2)
    m = np.where((f >= lo) & (f <= hi), 1.0 / np.maximum(f, 1.0) ** esp, 0.0)
    a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * m).real
    return a / (a.std() + 1e-9)
def sfoca(a, s): return np.fft.ifft2(np.fft.fft2(a) * np.exp(-2 * (np.pi * s * FR / N) ** 2)).real


def graffi(n, lmin, lmax, larg):
    g = np.zeros((N, N))
    for _ in range(n):
        x, y = rng.random(2) * N; a = rng.normal(0.6, 0.5) if rng.random() < 0.7 else rng.random() * np.pi
        L = rng.uniform(lmin, lmax); c = rng.normal(0, 0.0012); f = rng.uniform(0.35, 1.0)
        t = np.arange(0, L, 0.5); an = a + c * t
        px = x + np.cumsum(np.cos(an)) * 0.5; py = y + np.cumsum(np.sin(an)) * 0.5
        forza = f * np.sin(np.pi * np.clip(t / L, 0, 1)) ** 0.5
        for d in range(larg): np.maximum.at(g, (py.astype(int) % N, (px + d).astype(int) % N), forza)
    return g


def salva(nome, h, ruv, forza):
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * forza; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * forza
    k = 1.0 / np.sqrt(gx * gx + gy * gy + 1)
    im = np.stack([-gx * k * 0.5 + 0.5, -gy * k * 0.5 + 0.5, np.clip(h, 0, 1), np.clip(ruv, 0, 1)], 2)
    Image.fromarray((im * 255 + 0.5).astype(np.uint8), "RGBA").save(os.path.join(sys.argv[1], nome)); print(nome)


os.makedirs(sys.argv[1], exist_ok=True)
# METALLO VERNICIATO: ammaccature larghe, buccia fine, graffi, scheggiature
amm = banda(2, 9, 1.4); fine = banda(120, 420, 0.4); gr = sfoca(graffi(420, 20, 260, 1), 0.7); gr2 = sfoca(graffi(26, 150, 520, 3), 0.9)
scheg = np.clip((banda(10, 90, 1.1) - 2.05) * 2.2, 0, 1)
h = 0.62 + 0.05 * amm + 0.012 * fine - 0.55 * np.clip(gr, 0, 1) * 0.5 - 0.45 * np.clip(gr2, 0, 1) - 0.30 * scheg
r = 0.50 + 0.10 * banda(3, 40, 1.0) + 0.03 * fine - 0.22 * np.clip(gr + gr2, 0, 1) + 0.12 * scheg
salva("T_Metallo.png", h, r, 5.0)
# STOFFA: trama e ordito che si incrociano, fili irregolari, pieghe larghe
P = 64; y, x = np.mgrid[0:N, 0:N] / N * P
x = x + 0.05 * banda(3, 30, 1.0); y = y + 0.05 * banda(3, 30, 1.0)
cx = np.abs(np.sin(np.pi * x)); cy = np.abs(np.sin(np.pi * y)); sopra = (np.floor(x) + np.floor(y)) % 2
filo = np.where(sopra > 0.5, cx ** 0.6 * (0.55 + 0.45 * cy), cy ** 0.6 * (0.55 + 0.45 * cx))
fibra = np.where(sopra > 0.5, banda(90, 500, 0.3, 1.0, 0.15), banda(90, 500, 0.3, 0.15, 1.0))
h = 0.16 + 0.62 * filo + 0.05 * fibra + 0.05 * banda(2, 8, 1.2)
r = 0.86 + 0.05 * fibra - 0.10 * filo
salva("T_Stoffa.png", h, r, 3.2)
# PELLE E CUOIO: celle irregolari (Voronoi che si ripete), rughe, pori
C = 48; jit = rng.random((C, C, 2))   # celle a griglia storta: le due piu' vicine
yy, xx = np.mgrid[0:N, 0:N] / N * C; xx = xx + 0.2 * banda(6, 40, 0.8); yy = yy + 0.2 * banda(6, 40, 0.8)
ix, iy = np.floor(xx).astype(int), np.floor(yy).astype(int); d1 = np.full((N, N), 9.0); d2 = d1.copy()
for i in range(-1, 2):
    for j in range(-1, 2):
        c = jit[(iy + j) % C, (ix + i) % C]; d = np.hypot(ix + i + c[..., 0] - xx, iy + j + c[..., 1] - yy)
        d2 = np.where(d < d1, d1, np.minimum(d2, d)); d1 = np.minimum(d1, d)
bordo = np.clip((d2 - d1) / 0.35, 0, 1)
h = 0.22 + 0.50 * sfoca(bordo ** 0.6, 0.8) + 0.05 * banda(3, 14, 1.2) + 0.03 * banda(100, 400, 0.4)
r = 0.66 - 0.16 * bordo + 0.07 * banda(3, 30, 1.0)
salva("T_Pelle.png", h, r, 4.0)

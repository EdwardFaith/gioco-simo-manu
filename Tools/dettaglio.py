# EYE IN THE SKY - (Claude di Simo) IL DETTAGLIO FINE dei soldati (lo usa Tools/soldati_blender.py, non si lancia da solo).
#   arricchisci(p, nome)  aggiunge forme al pezzo grezzo: placche che si accavallano, bulloni, cinghie, setole, incisioni
#   dettaglia(p, lato)    infittisce la superficie e la scava punto per punto secondo il materiale (Mat.grana):
#                         chitina, lamiera, oro, carne, stoffa. Colore e ruvidezza seguono il rilievo.
# Tutto con numpy, senza cicli sui punti: sessantamila punti in un secondo.
import math
import numpy as np
from mathutils import Vector
from modelli_lib import *

S = (-1, 1)


# ------------------------------------------------------------ i rumori
def _caso(i, s=0):
    """Un numero 0..1 per ogni cella intera."""
    i = i.astype(np.int64); h = (i[..., 0] * 374761393 + i[..., 1] * 668265263 + i[..., 2] * 2147483647 + s * 1274126177) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFFFF) / float(0xFFFFFF)


def rumore(P, f, ottave=3, s=0):
    """Rumore morbido -1..1."""
    out = np.zeros(len(P)); a, tot = 1.0, 0.0
    for o in range(ottave):
        Q = P * f * 2 ** o + 17.3 * o + 100; i = np.floor(Q); t = Q - i; t = t * t * (3 - 2 * t); v = np.zeros(len(P))
        for k in range(8):
            d = np.array([k & 1, k >> 1 & 1, k >> 2 & 1]); v += np.prod(np.where(d, t, 1 - t), 1) * _caso(i + d, s + o)
        out += a * (2 * v - 1); tot += a; a *= 0.5
    return out / tot


def celle(P, f, s=0):
    """Le cellette irregolari: distanza dal centro, dal secondo centro, numero della cella."""
    Q = P * f + 100; i = np.floor(Q); f1 = np.full(len(P), 9.0); f2 = f1.copy(); n = np.zeros(len(P))
    for x in (-1, 0, 1):
        for y in (-1, 0, 1):
            for z in (-1, 0, 1):
                c = i + np.array([x, y, z]); o = c + np.stack([_caso(c, s + 1), _caso(c, s + 2), _caso(c, s + 3)], 1)
                d = np.linalg.norm(Q - o, axis=1); pr = d < f1
                f2 = np.where(pr, f1, np.minimum(f2, d)); n = np.where(pr, _caso(c, s + 4), n); f1 = np.where(pr, d, f1)
    return f1, f2, n


def sfuma(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)


# ------------------------------------------------------------ le grane: -> (rilievo cm, moltiplica colore, aggiunge colore, ruvidezza in piu')
def g_chitina(P, C):
    m = rumore(P, 0.055, 3); f1, f2, n = celle(P + rumore(P, 0.25, 2, 5)[:, None] * 0.8, 0.27); cr = 1 - sfuma(0.0, 0.085, f2 - f1)
    cr *= sfuma(-0.25, 0.2, rumore(P, 0.09, 2, 9)); b1, _, bn = celle(P, 0.72, 20); bozzo = np.clip(1 - b1 / 0.42, 0, 1) * (bn < 0.22)
    fine = rumore(P, 0.9, 2, 3); h = -0.17 * cr + 0.24 * bozzo ** 0.7 + 0.05 * fine + 0.10 * m
    k = (0.86 + 0.42 * m + 0.14 * fine + 0.35 * (n - 0.5)) * (1 - 0.62 * cr) + 0.30 * bozzo
    giallo = sfuma(0.10, 0.55, rumore(P, 0.08, 3, 40)); add = np.stack([0.85 * giallo, 0.62 * giallo, 0.0 * giallo], 1) * C[:, 1:2] * 0.75
    add += np.stack([bozzo * 0.05, bozzo * 0.05, bozzo * 0.01], 1)
    return h, k, add, 0.16 * cr - 0.06 * m + 0.05 * fine


def g_lamiera(P, C):
    m = rumore(P, 0.12, 2, 60); fine = rumore(P, 1.3, 2, 61); Q = P @ rot(31, 24, 12); gr = np.abs(rumore(Q * [0.16, 2.6, 2.6], 1.0, 1, 62)); graf = (1 - sfuma(0.0, 0.035, gr)) * sfuma(0.0, 0.3, rumore(P, 0.2, 1, 63))
    h = 0.07 * m + 0.015 * fine - 0.05 * graf
    return h, 0.96 + 0.22 * m + 0.08 * fine, graf[:, None] * np.array([0.13, 0.12, 0.115]), 0.10 * fine + 0.06 * m


def g_oro(P, C):
    a = rumore(P, 0.21, 2, 80); r = np.abs((a * 3.2) % 1.0 - 0.5) * 2; inc = 1 - sfuma(0.0, 0.20, r); fine = rumore(P, 1.1, 2, 81); m = rumore(P, 0.07, 2, 82)
    return -0.10 * inc + 0.02 * fine, (1 - 0.55 * inc) * (0.98 + 0.16 * m), np.zeros((len(P), 3)), 0.22 * inc + 0.06 * fine


def g_carne(P, C):
    a = 1 - np.abs(rumore(P + rumore(P, 0.2, 1, 90)[:, None] * 1.5, 0.16, 2, 91)); vena = sfuma(0.90, 0.985, a); fine = rumore(P, 1.0, 2, 92); m = rumore(P, 0.07, 2, 93)
    return 0.13 * vena + 0.025 * fine, 0.95 + 0.25 * m + 0.12 * fine - 0.25 * vena, vena[:, None] * np.array([0.055, 0.004, 0.012]), -0.08 * vena + 0.05 * fine


def g_stoffa(P, C):
    m = rumore(P * [1, 1, 0.45], 0.20, 3, 70); fine = rumore(P, 1.5, 1, 71)
    return 0.16 * m, 0.93 + 0.30 * m + 0.10 * fine, np.zeros((len(P), 3)), 0.0 * m


GRANE = {"chitina": g_chitina, "lamiera": g_lamiera, "oro": g_oro, "carne": g_carne, "stoffa": g_stoffa}


def dettaglia(p, lato=1.3, massimo=70000, forza=1.0):
    infittisci(p, lato, massimo)
    P = p.pos(); C = np.vstack(p.c).copy(); D = np.vstack(p.d).copy(); N = np.zeros_like(P); W = P * V(1, -1, 1)
    T = np.array([(q[0], q[k], q[k + 1]) for q in p.f for k in range(1, len(q) - 1)]); fn = np.cross(W[T[:, 1]] - W[T[:, 0]], W[T[:, 2]] - W[T[:, 0]])
    for k in range(3):
        for j in range(3): N[:, j] += np.bincount(T[:, k], fn[:, j], len(P))
    N *= V(1, -1, 1); N /= np.maximum(np.linalg.norm(N, axis=1), 1e-9)[:, None]
    H = np.zeros(len(P))
    for a, b, m in p.mats:
        g = GRANE.get(getattr(m, "grana", None))
        if g is None or b - a < 24: continue
        h, k, add, r = g(P[a:b], C[a:b]); sp = P[a:b].max(0) - P[a:b].min(0); f = forza * min(1.0, np.sort(sp)[1] / 7.0)   # sulle cose sottili si scava meno
        spento = D[a:b, 0] < 0.3
        H[a:b] = h * f * spento; C[a:b] = np.where(spento[:, None], C[a:b] * np.clip(k, 0.2, 1.9)[:, None] + add, C[a:b]); D[a:b, 1] = np.clip(D[a:b, 1] + r * spento, 0.06, 1)
    p.v = [P + N * H[:, None]]; p.c = [np.clip(C, 0, 1)]; p.d = [D]
    return p


# ------------------------------------------------------------ forme in piu'
def setole(p, mat, c, n, quante, seme, lun=(2.0, 4.5), r=0.13, piega=0.35):
    """Peli rigidi: punti c con normale n; ogni pelo sono otto triangoli."""
    rng = np.random.RandomState(seme); vs, F = [], []
    for k in rng.choice(len(c), min(quante, len(c)), replace=False):
        d = unit(n[k] + rng.normal(size=3) * piega); a = unit(np.cross(d, V(0.3, 0.8, 0.5))); b = np.cross(d, a); L = rng.uniform(*lun); o = c[k] - d * 0.3; i = len(vs)
        for z, q in ((0, r), (0.55, r * 0.6)):
            for t in range(3): vs.append(o + d * L * z + (a * math.cos(t * 2.094) + b * math.sin(t * 2.094)) * q)
        vs.append(o + d * L + V(0, 0, -0.12 * L))
        for t in range(3): u = (t + 1) % 3; F += [(i + t, i + u, i + 3 + u, i + 3 + t), (i + 3 + t, i + 3 + u, i + 6)]
    if vs: p.add(np.array(vs), F, mat)


def sulla_pelle(p, filtro=None):
    """Centri e normali delle facce del pezzo (per seminare peli e bulloni)."""
    P = p.pos(); T = np.array([q[:3] for q in p.f]); W = P * V(1, -1, 1); n = np.cross(W[T[:, 1]] - W[T[:, 0]], W[T[:, 2]] - W[T[:, 0]]) * V(1, -1, 1)
    L = np.linalg.norm(n, axis=1); k = L > 1e-6; c = P[T].mean(1)[k]; n = n[k] / L[k][:, None]
    if filtro is not None: q = filtro(c, n); c, n = c[q], n[q]
    return c, n


def fascia(p, mat, c, r, x, phi, alza=(0.4, 1.7), R=None, spes=1.0, orlo=None, nu=40, nv=9, dente=0.0, costa=0.0):
    """Una placca che abbraccia un ellissoide lungo X: x = (da, a) in frazioni del raggio, phi = gradi da una parte e dall'altra
    della schiena (0 = in alto). Il bordo dietro si alza: messe in fila si accavallano come le tegole."""
    c = V(*c); r = V(*r); R = np.eye(3) if R is None else R
    def fn(u, w):
        s = 2 * u - 1; a = math.radians(phi * s); q = x[0] + (x[1] - x[0]) * w + dente * abs(math.sin(s * 9)) * w - 0.05 * s * s * np.sign(x[1] - x[0])
        q = max(-0.985, min(0.985, q)); k = math.sqrt(1 - q * q); P = V(q * r[0], math.sin(a) * r[1] * k, math.cos(a) * r[2] * k)
        N = unit(P / (r * r)); al = alza[0] + (alza[1] - alza[0]) * w ** 1.6 + costa * math.exp(-(s * 7) ** 2)
        return R @ (P + N * al) + c, R @ N
    return grid_plate(p, mat, fn, nu, nv, spes, orlo, 0.28)


def anello(p, mat, a, b, ra, rb, seg=22, svasa=1.18):
    """Un colletto: abbraccia un arto fra a e b e si allarga in fondo."""
    a, b = V(*a), V(*b); t = np.array([0, 0.12, 0.55, 0.9, 1.0]); r = ra + (rb - ra) * t; r = r * np.array([0.94, 1.03, 1.05, svasa, svasa * 0.96])
    return loft(p, mat, a[None] + (b - a)[None] * t[:, None], r, (1, 0, 0) if abs(unit(b - a)[0]) < 0.8 else (0, 0, 1), seg)


def bulloni(p, mat, c, n, r=0.42):
    for q, d in zip(c, n):
        q, d = V(*q), unit(V(*d)); cyl(p, mat, q - d * 0.2, q + d * r * 0.7, r, r * 0.8, 6, 0.2)


def arricchisci(p, k, M):
    """M: i materiali del file dei soldati."""
    f = globals().get("a_" + k)
    if f: f(p, M)
    return p


# ---- FNORD (rif. 16): corazza a tegole, giunture di carne, setole, bozzi sulle zampe
def a_V_Addome(p, M):
    R = rot(16); c = (-27, 0, 11); r = (33, 28, 27)
    for j, (a, b) in enumerate(((0.86, 0.56), (0.62, 0.26), (0.32, -0.06), (0.0, -0.40), (-0.34, -0.70), (-0.64, -0.92))):
        fascia(p, M["CHITINA"] if j % 2 == 0 else M["CHIT_S"], c, r, (a, b), 66 - 3 * abs(j - 2), (0.2, 2.3), R, 1.2, M["ARTIGLIO"], 52, 11, costa=0.9)
        for s in S:      # le costole della pancia
            x = (a + b) / 2; q = math.sqrt(max(0.05, 1 - x * x)); P = [V(*c) + R @ V(x * 33, s * 28.3 * q * math.sin(math.radians(t)), 27.3 * q * math.cos(math.radians(t))) for t in (100, 122, 146, 168)]
            tube(p, M["GIUNTO"], P, 1.9, 0.9, 9, 12, ridges=4, depth=0.18)
    c1, n1 = sulla_pelle(p, lambda c, n: (n[:, 2] > -0.2)); setole(p, M["SPINA"], c1, n1, 150, 4, (2.5, 6.0), 0.15)


def a_V_Corpo(p, M):
    for j, (a, b) in enumerate(((0.80, 0.42), (0.50, 0.08), (0.16, -0.30), (-0.22, -0.66), (-0.58, -0.92))):
        fascia(p, M["CHIT_S"] if j % 2 else M["CHITINA"], (1, 0, 1.5), (28, 21.5, 14.5), (a, b), 58, (0.5, 2.2), None, 1.0, M["ARTIGLIO"], 44, 9, costa=1.2)
    for s in S:
        for j in range(3):      # i tendini che vanno alle zampe
            a = math.radians(58 + j * 34); d = V(math.cos(a), s * math.sin(a), 0)
            for q in (-1, 1): tube(p, M["GIUNTO"], [d * V(14, 11, 0) + V(1, q * 2, 6), d * V(20, 17, 0) + V(1, q * 2.6, 2), d * V(25, 21, 0) + V(1, q * 2, -4)], 1.0, 0.7, 8, 10, ridges=5)
        tube(p, M["OCCHIO_V"], [V(24, s * 9, 3), V(12, s * 18.6, 3.4), V(-6, s * 20.6, 3.2), V(-20, s * 14.6, 3)], 0.38, 0.28, 6, 24)
    c1, n1 = sulla_pelle(p, lambda c, n: n[:, 2] > 0.1); setole(p, M["SPINA"], c1, n1, 110, 7, (2.0, 4.6), 0.13)


def a_V_Testa(p, M):
    for s in S:
        # le arcate sopra gli occhi, le guance a lamelle, i dentini sulle zanne
        tube(p, M["CHIT_S"], [V(22, s * 1.5, 9.4), V(20.5, s * 7, 10), V(14, s * 13, 9.0), V(5, s * 15, 8)], 1.7, 0.8, 10, 18, ridges=6, depth=0.12)
        for j in range(4): shell(p, M["CHIT_S"] if j % 2 else M["CHITINA"], (9 - j * 1.5, 0, 1), (15.6, 15.2, 12), (s * (52 + j * 17), s * (76 + j * 17)), (-46, -8), 0.9 + j * 0.15, M["ARTIGLIO"], 0.22, 12, 9)
        for j in range(4): tube(p, M["ARTIGLIO"], [V(24.6 + 0.2 * j, s * (3.6 - 0.25 * j), -14.5 - j * 2.2), V(23.0, s * (1.6 - 0.2 * j), -15.3 - j * 2.2)], 0.55, 0.08, 6, 4)
        for x, y, z, r in ((13.5, 12.4, 6.5, 0.9), (10.0, 14.0, 5.0, 0.75), (20.4, 9.6, 1.2, 0.8)): ball(p, M["OCCHIO_V"], (x, s * y, z), r, seg=12, ring=8)
        tube(p, M["GIUNTO"], [V(0, s * 6, -5), V(9, s * 9, -9), V(18, s * 6, -6)], 1.3, 0.8, 8, 14, ridges=7)
    fascia(p, M["CHITINA"], (9, 0, 2), (15.5, 14.5, 12), (0.45, -0.75), 46, (0.4, 2.0), None, 1.0, M["ARTIGLIO"], 36, 13, costa=1.4)
    c1, n1 = sulla_pelle(p, lambda c, n: (c[:, 0] < 26) & (n[:, 2] > -0.3)); setole(p, M["SPINA"], c1, n1, 90, 11, (1.4, 3.6), 0.11)


def _arto(p, M, P, r, seme, lisci=3, bozzi=9):
    """Collettini, bozzi e peli lungo un arto (P: la linea, r: il raggio in ogni punto)."""
    P = spline(P, 24); r = np.interp(np.linspace(0, 1, 24), np.linspace(0, 1, len(r)), r); rng = np.random.RandomState(seme)
    for j in range(lisci):
        i = int(3 + j * 18 / max(1, lisci)); anello(p, M["CHIT_S"], P[i], P[i + 4], r[i] * 1.04, r[i + 4] * 1.03, 24, 1.13)
    for j in range(bozzi):
        i = rng.randint(2, 22); t = unit(P[i + 1] - P[i - 1]); d = unit(np.cross(t, rng.normal(size=3))); ball(p, M["CHITINA"], P[i] + d * r[i] * 0.98, rng.uniform(0.6, 1.25), seg=10, ring=7)
    c1, n1 = sulla_pelle(p); setole(p, M["SPINA"], c1, n1, 46, seme, (1.6, 4.2), 0.11)


def a_V_Femore(p, M):
    _arto(p, M, [V(4, 0, 1.5), V(16, 0, 14), V(32, 0, 26), V(44, 0, 33)], [4.7, 5.9, 5.7, 4.6], 21, 3)
    for y in S: tube(p, M["GIUNTO"], [V(36, y * 3.6, 27), V(43, y * 4.8, 33.5), V(47, y * 4.2, 28)], 0.9, 0.6, 7, 10, ridges=4)


def a_V_Tibia(p, M):
    _arto(p, M, [V(1, 0, -3), V(10, 0, -22), V(17, 0, -40)], [4.6, 5.0, 3.9], 22, 3)
    _arto(p, M, [V(17.6, 0, -45), V(23, 0, -64), V(27, 0, -83)], [3.5, 3.1, 2.6], 23, 3, 6)
    for y in S: tube(p, M["ARTIGLIO"], [V(28, y * 1.2, -88), V(29, y * 3.4, -96), V(33, y * 3.0, -103)], 0.95, 0.12, 8, 9)


def a_V_Braccio(p, M):
    _arto(p, M, [V(0, 0, 0), V(0.6, 0, -14), V(0, 0, -27)], [4.6, 5.9, 4.7], 24, 3)


def a_V_Avambraccio(p, M):
    _arto(p, M, [V(0, 0, -1), V(-0.8, 0, -12), V(0, 0, -23)], [4.7, 6.1, 3.8], 25, 3)
    for j in range(4): tube(p, M["ARTIGLIO"], [V(-4.6, 0, -5 - j * 4), V(-8.2, 0, -3.2 - j * 4)], 0.9, 0.08, 7, 5)


# ---- FEDELI (rif. 15): seconda rotaia, gemme e rune fra gli occhi
def a_O_Cerchio(p, M):
    n = 96
    for z, rr, sp in ((-8.4, 60.0, 0.62), (8.4, 60.0, 0.62), (-5.2, 57.2, 0.4), (5.2, 57.2, 0.4)):
        ring_tube(p, M["F_ORO"], np.array([V(rr * math.cos(2 * PI * i / n), rr * math.sin(2 * PI * i / n), z) for i in range(n)]), sp, 8)
    rng = np.random.RandomState(3)
    for i in range(16):
        a = 2 * PI * (i + 0.5) / 16; d = V(math.cos(a), math.sin(a), 0); t = V(-math.sin(a), math.cos(a), 0); R = np.stack([d, t, V(0, 0, 1)], 1)
        for z in S:
            ball(p, M["F_ORO"], d * 60.6 + V(0, 0, z * 4.6), (1.0, 1.25, 1.25), R, 12, 8)
            ball(p, M["F_LUCE_B"], d * 61.3 + V(0, 0, z * 4.6), (0.6, 0.65, 0.65), R, 10, 6)
            for j in range(2):      # le rune: due trattini per ogni posto, in riga
                q = d * 61.2 + t * (j - 0.5) * 1.5 + V(0, 0, z * 2.5); box(p, M["F_LUCE"], q, (0.3, 0.32, 1.5), R @ rot(0, 0, rng.choice([0, 35, -35, 90])), 0.2)
        for s in S: tube(p, M["F_ORO"], [d * 60 + t * s * 4.2 + V(0, 0, 8), d * 63.6 + t * s * 5.4 + V(0, 0, 9.6), d * 66 + t * s * 5.6 + V(0, 0, 13)], 0.75, 0.06, 7, 7)


def a_O_Nucleo(p, M):
    # l'astrolabio di luce: tre cerchi sottili graduati attorno al sole, e i raggi che escono
    for j, (R, r) in enumerate(((rot(20, 0, 30), 27), (rot(80, 40, 0), 30), (rot(-50, 70, 20), 33))):
        n = 72; ring_tube(p, M["F_ORO"], np.array([R @ V(r * math.cos(2 * PI * i / n), r * math.sin(2 * PI * i / n), 0) for i in range(n)]), 0.42, 7)
        for i in range(24): d = R @ V(math.cos(PI * i / 12), math.sin(PI * i / 12), 0); cyl(p, M["F_LUCE"], d * (r - 0.6), d * (r + (2.6 if i % 6 == 0 else 1.3)), 0.24, 0.1, 6)
    rng = np.random.RandomState(12)
    for k in range(16):
        d = unit(rng.normal(size=3)); e = unit(np.cross(d, rng.normal(size=3))); tube(p, M["F_LUCE"], [d * 12, d * 20 + e * 4, d * 25 + e * 11, d * 24 + e * 18], 0.55, 0.05, 6, 14)


# ---- SEGUACI (rif. 17 e 03): placche separate da fessure accese, bulloni, cavi, casco a pannelli
def _punto(b, c, az, z, off):
    a = math.radians(az); d = V(math.cos(a), math.sin(a), 0); o = V(c[0], c[1], z); h = b.ray_cast(Vector(o + d * 60), Vector(-d), 59.0)
    if h[0] is None: return None
    n = np.array(h[1]); n = n if np.dot(n, d) > 0 else -n; n = unit(n * 0.4 + d * 0.6); return np.array(h[0]) + n * off, n


def placca(p, M, mat, b, c, az, zz, off=0.5, thick=1.1, trim="FERRO", viti=True, **k):
    """Una piastra di umani_blender, fitta, col bordo e quattro viti negli angoli."""
    import umani_blender as UM
    k.setdefault("nu", max(10, int(abs(az[1] - az[0]) / 3))); k.setdefault("nv", max(8, int(abs(zz[1] - zz[0]) * 1.1))); k["puff"] = 0.4 * k.get("puff", 0.35)
    UM.piastra(p, M[mat], b, c, az, zz, off, thick, M[trim] if trim else None, 0.28, **k)
    if viti:
        for u in (0.13, 0.87):
            for w in (0.17, 0.83):
                q = _punto(b, c, az[0] + (az[1] - az[0]) * (0.5 + (u - 0.5) * (k["stringi"](w) if "stringi" in k else 1)), zz[0] + (zz[1] - zz[0]) * w, off + thick + k["puff"] * 0.6)
                if q: bulloni(p, M["ACCIAIO"], [q[0]], [q[1]], 0.36)


def _luci(p, M, b, linee, r=0.34, off=0.35):
    import umani_blender as UM
    for l in linee: tube(p, M["VENA_R"], UM.sulla(b, [V(*q) for q in l], off), r, r * 0.6, 6, 16)


def a_R_Busto(p, M):
    import umani_blender as UM
    b = p.bvh(); c = (0, 0)
    for s in S:
        A = lambda x, y: (s * x, s * y) if s > 0 else (s * y, s * x)
        placca(p, M, "ROSSO", b, c, A(9, 60), (31, 45.5), 0.7, 1.7, hi=lambda u: 1.5 - 2.0 * u * u, lo=lambda u: 2.5 * u * u, puff=1.0)
        placca(p, M, "ROSSO", b, c, A(14, 52), (35, 43), 2.6, 0.7, "ACCIAIO", False, puff=0.6)
        for j in range(4):      # gli addominali, a coppie
            z = 4.5 + j * 6.1; placca(p, M, "ROSSO", b, c, A(3.5, 31), (z, z + 5.3), 0.45, 1.05, "NERO", j % 2 == 0, stringi=lambda w: 0.95, puff=0.7)
        for j in range(5):      # i fianchi, a lamelle inclinate
            z = 3.5 + j * 5.2; placca(p, M, "FERRO" if j % 2 else "ROSSO", b, c, A(37, 74), (z, z + 4.4), 0.4, 0.8, None, False, lo=lambda u: 2.2 * u * s, hi=lambda u: 2.2 * u * s)
        for j in range(4):      # la schiena
            z = 6 + j * 9.5; placca(p, M, "ROSSO" if j % 2 == 0 else "FERRO", b, c, A(118, 164), (z, z + 8.3), 0.6, 1.1, "ACCIAIO", j == 3, puff=0.6)
        placca(p, M, "FERRO", b, c, A(16, 74), (47.5, 51.5), 0.8, 1.0, "ACCIAIO", True)
        _luci(p, M, b, [[(14, s * 1.2, 29), (13, s * 9, 28.6), (8, s * 15, 30), (3, s * 18, 33)], [(13, s * 9.6, 27), (12, s * 10.4, 16), (11, s * 9.6, 5)], [(-10, s * 5.5, 44), (-11, s * 5, 26), (-10, s * 5, 8)]])
        # i cavi dal petto allo zaino, passando sotto il braccio
        for j in range(2): tube(p, M["GOMMA"], UM.sulla(b, [V(12, s * 7, 27 - j * 3), V(6, s * 17, 23 - j * 3), V(-6, s * 17, 24 - j * 3), V(-13, s * 8, 30 - j * 3)], 1.9), 0.95, 0.95, 9, 34, ridges=22, depth=0.16)
        for j in range(3): box(p, M["NERO"], (9.5 - j * 5.4, s * (13.2 + j * 1.6), 1.0), (4.6, 3.6, 6.4), rot(0, s * (28 + j * 26)), 0.3); box(p, M["ACCIAIO"], (10.6 - j * 5.0, s * (15.0 + j * 1.6), 2.6), (3.2, 0.5, 1.2), rot(0, s * (28 + j * 26)), 0.2)
    # l'occhio sul petto, nella sua ghiera a petali
    o = V(15.4, 0, 38.5); cyl(p, M["FERRO"], o - V(5, 0, 0), o + V(1.2, 0, 0), 6.0, 5.2, 32); cyl(p, M["ACCIAIO"], o + V(0.9, 0, 0), o + V(1.8, 0, 0), 5.0, 4.6, 32)
    for j in range(10): a = 2 * PI * j / 10; box(p, M["FERRO"] if j % 2 else M["ROSSO"], o + V(0.6, 5.7 * math.cos(a), 5.7 * math.sin(a)), (2.4, 1.3, 2.6), rot(0, 0, 90 - math.degrees(a)), 0.3)
    M["occhio"](p, o + V(1.0, 0, 0), (1, 0, 0), (0, 0, 1), 4.1, M["LUCE_R"], M["CARNE"])
    # la spina dorsale
    for j in range(8):
        z = 3 + j * 5.6; q = _punto(b, (0, 0), 180, z, 1.0)
        if q: box(p, M["FERRO"], q[0], (4.4, 6.6 - 0.25 * j, 4.2), rot(-6), 0.32); box(p, M["VENA_R"], q[0] + V(-2.2, 0, 0), (0.6, 2.6, 0.7), None, 0.2); tube(p, M["ACCIAIO"], [q[0] + V(-1.5, 0, 1.6), q[0] + V(-4.6, 0, 0.6), q[0] + V(-6.0, 0, -2.4)], 0.9, 0.08, 7, 6)


def a_R_Testa(p, M):
    import umani_blender as UM
    b = p.bvh(); c = V(2.0, 0, 18.5)
    for s in S:
        A = lambda x, y: (s * x, s * y) if s > 0 else (s * y, s * x)
        for az, el, m in ((A(7, 34), (26, 74), "ROSSO"), (A(38, 74), (24, 70), "ROSSO"), (A(79, 116), (18, 66), "ROSSO"), (A(121, 170), (2, 62), "ROSSO"), (A(84, 112), (-10, 14), "FERRO"), (A(118, 168), (-22, -2), "FERRO")):
            UM.cupola(p, M[m], b, c, az, el, 0.25, 0.85, M["FERRO"] if m == "ROSSO" else M["ACCIAIO"], 0.2, nu=14, nv=14, puff=0.35)
        # l'arcata sopra la visiera e la guancia
        UM.cupola(p, M["FERRO"], b, c, A(4, 74), (15, 21), 0.6, 1.2, M["ACCIAIO"], 0.22, nu=26, nv=6, lo=lambda u: 2 * u * s)
        UM.cupola(p, M["ROSSO"], b, c, A(44, 82), (-40, -14), 0.5, 1.1, M["ACCIAIO"], 0.22, nu=16, nv=12, puff=0.5)
        for j in range(4): UM.cupola(p, M["NERO"], b, c, A(20, 38), (-26 - j * 6, -23 - j * 6), 0.5, 0.7, None, nu=8, nv=5)
        tube(p, M["VENA_R"], UM.sulla(b, [V(9, s * 9, 27), V(2, s * 11, 28), V(-6, s * 9, 26), V(-10, s * 4, 22)], 0.45), 0.3, 0.2, 6, 18)
    # la cresta dal davanti alla nuca
    pts = []
    for e in range(28, 186, 12):
        a = math.radians(e); d = V(math.cos(a), 0, math.sin(a)); h = b.ray_cast(Vector(c + d * 40), Vector(-d), 39)
        if h[0] is not None: pts.append(np.array(h[0]) + d * 0.7)
    tube(p, M["FERRO"], pts, 1.35, 0.9, 10, 60, ridges=16, depth=0.22)
    for q in pts[2:10]: d = unit(q - c); tube(p, M["ROSSO"], [q, q + d * 2.2 + V(-1.2, 0, 0), q + d * 3.0 + V(-3.4, 0, 0)], 0.85, 0.08, 8, 7)


def a_R_Braccio(p, M):
    import umani_blender as UM
    b = p.bvh(); c = V(0, 0, -1)
    for j, (e0, e1, w) in enumerate(((46, 80, 170), (14, 42, 96), (-14, 10, 90), (-38, -18, 78))):
        UM.cupola(p, M["ROSSO"], b, c, (-w, w), (e0, e1), 0.5 + 0.12 * j, 1.1, M["ACCIAIO"], 0.24, nu=34, nv=11, R=rot(0, 90), puff=0.2)
    tube(p, M["ACCIAIO"], [V(0, 6, 6), V(0, 9.5, 10), V(-1, 11, 15)], 1.3, 0.1, 9, 9)
    placca(p, M, "ROSSO", b, (0, 0), (40, 140), (-24, -15), 0.4, 0.9, "FERRO")
    for y in (-2.5, 2.5): tube(p, M["GOMMA"], UM.sulla(b, [V(-6, y, -8), V(-7, y, -16), V(-6, y, -25)], 0.8), 0.7, 0.6, 8, 22, ridges=12)
    UM.cupola(p, M["FERRO"], b, V(0, 0, -26.5), (120, 240), (-40, 34), 0.8, 1.3, M["ACCIAIO"], 0.25, nu=14, nv=12, puff=0.8)
    _luci(p, M, b, [[(5, 2, -12), (5, 4, -18), (4, 3, -25)]])


def a_R_Avambraccio(p, M):
    import umani_blender as UM
    b = p.bvh()
    for j in range(4): placca(p, M, "ROSSO" if j % 2 == 0 else "FERRO", b, (0, 0), (-28, 44), (-24.5 + j * 5.4, -20 + j * 5.4), 0.6, 0.9, "ACCIAIO", j == 0)
    placca(p, M, "NERO", b, (0, 0), (74, 116), (-20, -9), 2.2, 0.8, "ACCIAIO"); placca(p, M, "VENA_R", b, (0, 0), (84, 106), (-18, -11), 3.1, 0.3, None, False)
    for y in (-1.6, 1.6): tube(p, M["GOMMA"], UM.sulla(b, [V(-5, y, -2), V(-5.5, y, -12), V(-4, y, -24)], 0.7), 0.6, 0.55, 8, 26, ridges=16)
    for j in range(3): tube(p, M["ACCIAIO"], [V(-3, 5.4, -4 - j * 5), V(-5.5, 8.2, -2 - j * 5), V(-8.5, 9.0, 1 - j * 5)], 0.8, 0.07, 7, 7)
    anello(p, M["ACCIAIO"], (0, 0, -23.8), (0, 0, -26.2), 4.4, 4.3, 26, 1.06)


def a_R_Coscia(p, M):
    import umani_blender as UM
    b = p.bvh(); c = (0, 0)
    placca(p, M, "ROSSO", b, c, (-38, 42), (-30, -9), 0.6, 1.3, "FERRO", True, stringi=lambda w: 0.78 + 0.22 * w, puff=0.9)
    placca(p, M, "ROSSO", b, c, (-22, 26), (-27, -13), 2.2, 0.7, "ACCIAIO", False, puff=0.5)
    for j in range(3): placca(p, M, "FERRO" if j % 2 else "ROSSO", b, c, (52, 124), (-38 + j * 5.6, -33.6 + j * 5.6), 0.5, 0.9, "NERO", False)
    for j in range(4): placca(p, M, "NERO", b, c, (145, 215), (-38 + j * 7, -33 + j * 7), 0.35, 0.7, None, False)
    _luci(p, M, b, [[(6, -5, -10), (7, -6, -20), (5, -4, -32)], [(4, 7, -12), (5, 7.5, -22), (4, 6, -32)]])


def a_R_Stinco(p, M):
    import umani_blender as UM
    b = p.bvh(); c = (-1, 0)
    for j in range(3): placca(p, M, "ROSSO", b, c, (62, 118), (-36 + j * 8.6, -29 + j * 8.6), 0.5, 1.0, "FERRO", j == 1); placca(p, M, "FERRO", b, c, (242, 298), (-36 + j * 8.6, -29 + j * 8.6), 0.5, 0.9, None, False)
    for j in range(4): placca(p, M, "NERO", b, c, (140, 220), (-30 + j * 6.4, -25 + j * 6.4), 0.5, 0.8, None, False)
    # lo stivale: la punta di ferro, il tallone, le cinghie con la fibbia
    UM.cupola(p, M["FERRO"], b, V(12, 0, -48), (-62, 62), (4, 62), 0.35, 0.9, M["ACCIAIO"], 0.25, nu=26, nv=12)
    UM.cupola(p, M["FERRO"], b, V(-3, 0, -46), (118, 242), (0, 44), 0.35, 1.0, M["ACCIAIO"], 0.25, nu=22, nv=12)
    for j, z in enumerate((-40, -35.5, -31)):
        placca(p, M, "NERO", b, (1 if j else 3, 0), (-178, 178), (z, z + 2.2), 0.35, 0.6, None, False, nu=60, nv=5, raggio=6); q = _punto(b, (1, 0), 40, z + 1.1, 1.3)
        if q: box(p, M["ACCIAIO"], q[0], (0.9, 3.0, 2.8), rot(0, 40), 0.25)
    q = _punto(b, (0, 0), 0, 2, 2.0)
    if q: tube(p, M["ACCIAIO"], [q[0], q[0] + V(3.0, 0, 1.5), q[0] + V(5.0, 0, 5)], 1.5, 0.1, 9, 9)


def a_R_AlaD(p, M):
    c, n = sulla_pelle(p, lambda c, n: (n[:, 0] > 0.5) & (c[:, 1] < 45)); rng = np.random.RandomState(2)
    if len(c): i = rng.choice(len(c), min(26, len(c)), replace=False); bulloni(p, M["ACCIAIO"], c[i], n[i], 0.6)

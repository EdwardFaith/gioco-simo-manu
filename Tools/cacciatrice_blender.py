# EYE IN THE SKY - (Claude di Simo) LA VEDOVA, seconda versione, scelta da Simo: "il modello base e' A (la cacciatrice) ma quando viene colpito
# si distrugge diventando piu' simile a B (la madre di ossa)". Sotto c'e' la madre: teschio, costole, tendini, il ventre di membrana con le larve.
# Sopra i GUSCI di corazza, che si staccano uno alla volta. Solo le due falci davanti hanno l'artiglio lungo; le sei zampe servono a camminare.
#   W_Corpo (78 cm da terra, sempre presente)  W_GuscioPetto  W_GuscioDorso  W_GuscioAnche (stessa origine)
#   W_Testa / W_GuscioTesta (origine COLLO)    W_Addome / W_GuscioVentre / W_GuscioCoda (origine VITA)
#   W_Zampa / W_ZampaOssa (anca)   W_FalceSu / W_FalceSuOssa (origine SPALLA)   W_FalceGiu (gomito GOMITO)   W_Falci (per la folla)
# Uso: blender -b --factory-startup --python Tools/cacciatrice_blender.py -- <cartella fbx> [cartella foto] [nomi... | foto | rotto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import vedova_blender as VE
from modelli_lib import *
from vedova_blender import CARNE, SETA, segmento, peli, gira

LACCA = Mat((0.125, 0.165, 0.088), 0.30, 0.0, edge=(0.42, 0.50, 0.28), var=0.30, groove=0.7)
LACCA_C = Mat((0.235, 0.275, 0.150), 0.36, 0.0, edge=(0.54, 0.60, 0.38), var=0.30, groove=0.7)
OSSO = Mat((0.56, 0.51, 0.39), 0.42, 0.0, edge=(0.70, 0.65, 0.52), var=0.30, groove=0.8)
TEND = Mat((0.34, 0.12, 0.09), 0.34, 0.0, edge=(0.42, 0.20, 0.15), var=0.35, groove=0.8)
ACIDO = Mat((0.50, 0.86, 0.14), 0.12, 0.0, glow=0.42, var=0.2)
PELLE = Mat((0.36, 0.50, 0.15), 0.16, 0.0, glow=0.07, var=0.3)
LARVA = Mat((0.56, 0.64, 0.38), 0.22, 0.0, edge=(0.72, 0.78, 0.54), glow=0.05, var=0.2, groove=0.8)
VE.CHIT_C = LACCA_C; VE.CHIT = LACCA      # le spine e la falce prendono i colori nuovi
BUIO = Mat((0.012, 0.014, 0.010), 0.5, 0.0, var=0.1)
SY = (-1, 1)
COLLO = V(44, 0, 62); SPALLA = V(32, 14, 31); GOMITO = V(15, 0, 29); VITA = V(-26, 0, 2)
SPINA = spline([V(-24, 0, 6), V(-8, 0, 9), V(10, 0, 15), V(26, 0, 34), V(37, 0, 59)], 60)
LARGO = np.interp(np.linspace(0, 1, 60), [0, 0.18, 0.42, 0.62, 0.82, 1.0], [8.5, 14.0, 12.5, 11.5, 12.5, 5.5])
_c = {}


def telaio(i):
    d = unit(SPINA[min(i + 1, 59)] - SPINA[max(i - 1, 0)]); s = V(0, 1, 0); return d, s, np.cross(d, s)      # avanti, destra, su (dorso)


def giro(i, a, r=1.0, piu=0.0):
    """Punto sulla superficie del torace: a = 0 dorso, PI = petto."""
    d, s, u = telaio(i); R = LARGO[i] * r + piu; return SPINA[i] - u * LARGO[i] * 0.55 + s * math.sin(a) * R + u * math.cos(a) * R * 0.86


def placca(p, i0, i1, a0, a1, piu, mat, orlo=1.6, spine=0, punta=0.0, num=26, nv=9):
    """Una lastra di chitina: gobba al centro, l'orlo dietro che si alza, spessa, con le spine."""
    A = np.linspace(a0, a1, num); vs = []
    for sp in (0.0, -1.0):
        for j in range(nv):
            v = j / (nv - 1)
            for k, a in enumerate(A):
                w = 2 * k / (num - 1) - 1; i = i0 + (i1 - i0) * v - punta * (1 - abs(w)) ** 1.5 * (1 - v); i = min(58.99, max(0, i)); f = i - int(i); g = 1 + 0.018 * math.sin(a * 17 + v * 3)
                h = piu + sp + orlo * (1 - v) ** 3 + 0.9 * math.sin(v * PI) - 0.9 * abs(w) ** 4 + 0.7 * math.exp(-(w / 0.07) ** 2); vs.append((giro(int(i), a, g, h) * (1 - f) + giro(int(i) + 1, a, g, h) * f))
    n = nv * num; F = []
    for j in range(nv - 1):
        for k in range(num - 1): c = j * num + k; F += [(c, c + 1, c + num + 1, c + num), (n + c, n + c + num, n + c + num + 1, n + c + 1)]
    b = list(range(num)) + [j * num + num - 1 for j in range(1, nv)] + [(nv - 1) * num + k for k in range(num - 2, -1, -1)] + [j * num for j in range(nv - 2, 0, -1)]
    F += [(b[x], n + b[x], n + b[(x + 1) % len(b)], b[(x + 1) % len(b)]) for x in range(len(b))]; vs = np.array(vs); p.add(vs, F, mat)
    for x in range(spine):
        k = int((x + 0.5) * num / spine); o = vs[num + k]; q = unit(o - SPINA[min(59, max(0, int(i0)))]); d = telaio(int(i0))[0]; loft(p, OSSO if x == spine // 2 else LACCA_C, [o - q, o + q * 4.2 - d * 4.5], [1.25, 0.08], (0, 1, 0.1), 7)


def corpo():
    """La madre: spina, costole, tendini, e la vela ripiegata. Coperta dai gusci si vede solo nelle giunture."""
    p = Pezzo()
    loft(p, CARNE, [giro(i, 0, 0.0) - telaio(i)[2] * 0 for i in range(0, 60, 2)], [LARGO[i] * 0.60 for i in range(0, 60, 2)], (0, 1, 0), 22)
    ball(p, CARNE, (-1, 0, -4), (19, 14, 8.5), None, 28, 16)
    for k in range(15):                                                   # vertebre con la spina
        i = 2 + k * 4; d, s, u = telaio(i); o = SPINA[i] + u * LARGO[i] * 0.10; ball(p, OSSO, o, (2.5, 3.3, 2.6), None, 12, 8); loft(p, OSSO, [o, o + u * (6.5 if k % 2 else 4.5) - d * 2.5], [1.5, 0.15], (0, 1, 0), 7)
        for q in SY: loft(p, OSSO, [o, o + s * q * 5.0 - d], [1.2, 0.3], u, 6)
    for k in range(9):                                                    # costole aperte sul petto, fra una e l'altra i tendini
        i = 12 + k * 5; A = np.linspace(0.12, 0.93 - 0.02 * k, 18) * PI
        for q in SY:
            c = np.array([giro(min(59, i + int(2 * math.sin(a))), a * q, 0.93) for a in A]); loft(p, OSSO, c, np.linspace(1.75, 0.95, 18), (1, 0, 0), 8)
            if k < 8:
                for a in (0.35, 0.5, 0.65, 0.8): tube(p, TEND, [giro(i, a * PI * q, 0.80), giro(i + 5, a * PI * q, 0.80)], 1.1, 0.8, 5, 6)
    for a in (50, 92, 138):                                              # le anche: ossa a coppa coi tendini
        for q in SY:
            g = math.radians(a); o = V(21 * math.cos(g) + 1, q * 17.5 * math.sin(g), -5); d = V(math.cos(g), q * math.sin(g), 0); loft(p, OSSO, [o - d * 11, o - d * 4, o + d * 1.0], [4.2, 3.4, 5.6], (0, 0, 1), 16)
            for z in (-1, 0, 1): tube(p, TEND, [o - d * 12 + V(0, 0, 5 + z), o - d * 5 + V(-d[1], d[0], 0) * z * 4 + V(0, 0, 3), o + V(-d[1], d[0], 0) * z * 3 + V(0, 0, 4)], 1.1, 0.8, 5, 8)
    for q in SY:                                                          # spalle delle falci
        o = SPALLA * V(1, q, 1); loft(p, OSSO, [V(27, 0, 34), o * V(1, 0.6, 1) + V(-2, 0, 2), o], [3.6, 3.2, 6.0], (0, 0, 1), 16)
        for z in range(4): tube(p, TEND, [V(20 + 3 * z, q * 5, 22 + 5 * z), o * V(1, 0.75, 1) + V(-3, 0, 4 - 3 * z), o + V(0, 0, 4 - 2.6 * z)], 1.3, 0.9, 5, 9)
    w = Pezzo(); w.join(_vela(), None, V(0, 0, 0)); p.join(w); return p


def _vela():
    p = Pezzo()
    for s in SY:
        R0 = V(8, s * 4, 18); dita = [V(-42, s * 8, 40), V(-52, s * 15, 32), V(-55, s * 21, 22), V(-48, s * 25, 12)]; Q = [spline([R0, (R0 + d) / 2 + V(0, s * 3, 9), d], 22) for d in dita]
        for c in Q: loft(p, OSSO, c, np.linspace(1.4, 0.22, 22) * (1 + 0.35 * np.exp(-((np.arange(22) - 11) / 1.2) ** 2)), (0, 0, 1), 7)
        for a, b in zip(Q[:-1], Q[1:]):
            vs = []; m = 9
            for i in range(22):
                for w in np.linspace(0, 1, m): vs.append(a[i] * (1 - w) + b[i] * w - V(0, 0, 2.2 * math.sin(w * PI) * i / 21) + V((4.5 * math.sin(w * PI) + 1.2 * math.sin(w * 19)) * (i / 21) ** 4, 0, 0))
            vs = np.array(vs); F = [(i * m + j, i * m + j + 1, i * m + j + m + 1, i * m + j + m) for i in range(21) for j in range(m - 1)]; k = len(vs); p.add(np.vstack([vs, vs - V(0, 0, 0.4)]), F + [tuple(k + x for x in f[::-1]) for f in F], VE.MEMB)
            q = np.tile(np.abs(np.sin(np.linspace(0, 1, m) * 9)), 22); p.c[-1] = p.c[-1] * np.tile(0.65 + 0.6 * q, 2)[:, None]
    return p


def guscio_petto():
    p = Pezzo()
    for k, i in enumerate((52, 45, 38, 31, 24)): placca(p, i - 5, i + 4.5, PI * 0.56, PI * 1.44, 1.2 + 0.25 * k, LACCA_C if k % 2 else LACCA, 1.8, 0, 2.5)
    return p


def guscio_dorso():
    """Il pronoto da mantide: uno scudo lungo con la cresta, poi tre lastre fino alla vita."""
    p = Pezzo(); placca(p, 33, 58, -PI * 0.60, PI * 0.60, 1.9, LACCA, 3.2, 7, 6.0, 40, 16)
    for k, i in enumerate((29, 20, 11)): placca(p, i - 7, i + 6, -PI * 0.62, PI * 0.62, 1.3 + 0.5 * k, LACCA_C if k % 2 == 0 else LACCA, 2.4, 5, 3.0, 34, 11)
    for q in SY: shell(p, LACCA, SPALLA * V(1, q, 1) + V(-1, 0, 0), (9.5, 8.5, 10), (q * 90 - 100, q * 90 + 100), (-10, 84), 1.2, OSSO, 0.45, nu=22, nv=12)
    return p


def guscio_anche():
    p = Pezzo()
    for a in (50, 92, 138):
        for q in SY: g = math.radians(a); o = V(21 * math.cos(g) + 1, q * 17.5 * math.sin(g), -5); d = V(math.cos(g), q * math.sin(g), 0); shell(p, LACCA, o - d * 1.5, (9.0, 9.0, 9.4), (a * q - 88, a * q + 88), (-12, 86), 1.1, OSSO, 0.4, nu=20, nv=11)
    shell(p, LACCA_C, (-1, 0, -3), (22, 17, 11.5), (-180, 180), (-88, -14), 1.2, nu=40, nv=10); return p


def gocciola(u, a, piu=0.0):
    """Il ventre: a goccia, la punta dietro un poco alzata. u 0..1 da davanti a dietro, a = 0 sopra."""
    R = np.interp(u, [0, 0.05, 0.16, 0.36, 0.58, 0.78, 0.92, 1.0], [4.5, 9.0, 18.5, 26.5, 25.0, 15.5, 7.0, 2.5]) + piu; return V(5 - 84 * u, R * math.sin(a), 5 + 15 * math.sin(u * 2.2) + R * 0.93 * math.cos(a) - (2.0 * math.sin(u * PI) if math.cos(a) < 0 else 0))


def foglio(p, mat, fun, nu, nv, thick=None, chiuso=False):
    vs = [fun(i / (nu - 1), j / (nv - (0 if chiuso else 1))) for i in range(nu) for j in range(nv)]; J = nv if chiuso else nv - 1
    F = [(i * nv + j, i * nv + (j + 1) % nv, (i + 1) * nv + (j + 1) % nv, (i + 1) * nv + j) for i in range(nu - 1) for j in range(J)]; vs = np.array(vs)
    if thick:
        C = vs.reshape(nu, nv, 3).mean(1, keepdims=True); q = (vs.reshape(nu, nv, 3) - C); q = (C + q * (1 - thick / np.maximum(4, np.linalg.norm(q, axis=2, keepdims=True)))).reshape(-1, 3); n = len(vs); F += [tuple(n + x for x in f[::-1]) for f in F]
        b = [j for j in range(nv)] + [i * nv + nv - 1 for i in range(1, nu)] + [(nu - 1) * nv + j for j in range(nv - 2, -1, -1)] + [i * nv for i in range(nu - 2, 0, -1)]; F += [(b[x], n + b[x], n + b[(x + 1) % len(b)], b[(x + 1) % len(b)]) for x in range(len(b))]; vs = np.vstack([vs, q])
    p.add(vs, F, mat); return vs


def larva(p, o, n, t, L, seme):
    """Una larva arricciata mezza fuori dalla membrana: anelli, testa scura, zampette."""
    n, t = unit(n), unit(t - np.dot(t, n) * n); b = np.cross(n, t); A = np.linspace(-2.1, 1.5, 28); P = np.array([o + t * math.cos(a) * L * 0.62 + b * math.sin(a) * L * 0.62 + n * (0.10 * L + 0.12 * L * math.sin(a * 2)) for a in A]); u = np.linspace(0, 1, 28)
    loft(p, LARVA, P, L * 0.27 * np.sin(np.clip(u * 0.86 + 0.13, 0, 1) * PI) ** 0.55 * (1 - 0.16 * np.abs(np.sin(u * PI * 8)) ** 6), n, 14); ball(p, VE.CHIT, P[-1], L * 0.17, None, 12, 8)
    for q in SY: ball(p, BUIO, P[-1] + n * L * 0.12 + t * q * L * 0.07, L * 0.045, None, 6, 5)
    for i in range(6, 22, 3): loft(p, LARVA, [P[i], P[i] - unit(P[i] - o) * L * 0.42 + n * L * 0.12], [L * 0.05, L * 0.015], n, 5)


def addome():
    """La madre: la membrana tesa e bagnata, le larve che spingono, le vene, le costole d'osso, la filiera."""
    p = Pezzo(); rng = np.random.RandomState(9); loft(p, CARNE, [V(12, 0, 2), V(4, 0, 4), V(-3, 0, 6)], [6.5, 5.0, 9], (0, 0, 1), 20)
    vs = foglio(p, PELLE, lambda u, v: gocciola(u, v * 2 * PI, 0.5 * math.sin(u * 30 + 3 * math.sin(v * 12)) * math.sin(v * 25)), 64, 72, None, True); c = vs
    k = 0.5 + 0.5 * np.sin(c[:, 0] * 0.33 + 2 * np.sin(c[:, 1] * 0.21)) * np.sin(c[:, 2] * 0.28 + 1.3 * np.sin(c[:, 0] * 0.12)); giu = np.clip((26 - c[:, 2]) / 42, 0, 1); k = (k * (0.35 + 0.65 * giu))[:, None]
    p.c[-1] = V(0.13, 0.17, 0.055) * (1 - k) + V(0.52, 0.72, 0.20) * k; p.d[-1][:, 0] = (0.02 + 0.20 * k)[:, 0]; B = p.bvh()
    for i in range(15):
        u, a = 0.18 + 0.62 * rng.uniform(), rng.uniform(0.28, 0.95) * PI * (1 if i % 2 else -1); o = gocciola(u, a, -1.0); n = o - gocciola(u, a, -9); larva(p, o, n, rng.normal(size=3), rng.uniform(7.5, 11.5), i)
    for i in range(16): u, a = rng.uniform(0.1, 0.6), rng.uniform(0.2, 0.95) * PI * (1 if i % 2 else -1); tube(p, TEND, [gocciola(min(0.98, u + 0.07 * j), a + 0.16 * math.sin(j * 1.4 + i), 0.25) for j in range(6)], 0.75, 0.15, 5, 18)
    for i in range(17): u = i / 16; o = gocciola(u, 0, 1.0); ball(p, OSSO, o, (2.7, 3.0 - 1.2 * u, 2.4 - u), None, 12, 8); loft(p, OSSO, [o, o + V(-2.5, 0, 5.5 * (1 - 0.4 * u))], [1.5, 0.12], (0, 1, 0), 7)
    for i, u in enumerate((0.14, 0.28, 0.43, 0.58, 0.72)):
        for q in SY: A = np.linspace(0.02, 0.74, 24) * PI * q; loft(p, OSSO, [gocciola(min(1, u + 0.05 * math.sin(abs(a))), a, 0.9) for a in A], np.linspace(1.9, 0.5, 24), (1, 0, 0), 9)
    F = gocciola(1.0, 0) * V(1, 0, 1) - V(0, 0, 3); ball(p, CARNE, F + V(3, 0, 0), (6, 5.5, 5), None, 18, 12)
    for y, z in ((-2.4, 1.6), (2.4, 1.6), (-1.7, -2.2), (1.7, -2.2)): loft(p, OSSO, [F + V(1, y, z), F + V(-7, y * 1.2, z)], [1.9, 0.6], (0, 0, 1), 10)
    for y in (-1.5, 1.8): loft(p, SETA, spline([F + V(-7, y, 0), F + V(-11, y * 0.6, -16), F + V(-8, y * 0.2, -36)], 14), np.linspace(0.36, 0.08, 14), (1, 0, 0), 5)
    return p


def _tergite(p, u0, u1, a0, a1, piu, mat, spine):
    vs = foglio(p, mat, lambda x, y: gocciola(u0 + (u1 - u0) * x, a0 + (a1 - a0) * y, piu + 2.0 * x ** 2.5 + 0.9 * math.sin(x * PI) - 0.8 * abs(2 * y - 1) ** 5 + 0.4 * math.sin(y * 60) * x * 0.5), 14, 46, 1.1)
    for k in range(spine): j = int((k + 0.5) * 46 / spine); o = vs[12 * 46 + j]; n = unit(o - gocciola((u0 + u1) / 2, 0, -99) * V(1, 0, 1)); n = unit((o - V(o[0], 0, 16)) * V(0, 1, 1)); loft(p, OSSO, [o - n, o + n * 3.8 + V(-5, 0, 0)], [1.3, 0.08], (0, 1, 0.2), 7)


def guscio_ventre():
    """Le lastre lucide davanti e sopra; sotto resta la clessidra d'acido."""
    p = Pezzo()
    for k, (a, b) in enumerate(((0.02, 0.19), (0.15, 0.36), (0.32, 0.54))): _tergite(p, a, b, -PI * 0.80, PI * 0.80, 1.6 + 0.35 * k, LACCA if k % 2 == 0 else LACCA_C, 5)
    for q in SY:                                                        # la clessidra: due triangoli che si toccano
        foglio(p, ACIDO, lambda x, y: gocciola(0.30 + 0.13 * q * x, PI + (y - 0.5) * 0.95 * x, 1.6), 10, 14, 0.8)
    return p


def guscio_coda():
    p = Pezzo()
    for k, (a, b) in enumerate(((0.50, 0.71), (0.67, 0.86), (0.82, 0.985))): _tergite(p, a, b, -PI * 0.84, PI * 0.84, 1.8, LACCA_C if k % 2 == 0 else LACCA, 5)
    return p


ORB = [(unit(V(1, 0.50, 0.10)), 0.34, 0.42), (unit(V(1, 0.98, 0.42)), 0.17, 0.24), (unit(V(1, 0.34, 0.66)), 0.15, 0.22), (unit(V(0.6, 1.0, 0.02)), 0.15, 0.20)]


def testa():
    """Il teschio: orbite fonde con dentro la brace verde, naso cavo, zigomi, denti, le quattro mandibole che si aprono."""
    p = Pezzo(); C = V(4, 0, 9); r = V(15, 11.5, 12.5)
    def cr(d):
        d = unit(V(*d)); f = 1 + 0.05 * math.exp(-((d[2] - 0.36) / 0.10) ** 2) * max(0, d[0]) - 0.16 * max(0, -d[2]) * max(0, d[0])
        for o, w, h in ORB: f -= h * sum(math.exp(-(math.acos(max(-1, min(1, np.dot(d, o * V(1, s, 1))))) / w) ** 4) for s in SY)
        f -= 0.26 * math.exp(-((d[1] / (0.10 + 0.25 * max(0, -d[2] - 0.12))) ** 2) - ((d[2] + 0.24) / 0.15) ** 4) * (d[0] > 0); return f - 0.03 * math.exp(-(d[1] / 0.025) ** 2) * max(0, d[2])
    ball(p, OSSO, C, r, None, 110, 70, cr); q = (p.v[-1] - C) / r; fondo = np.clip((0.90 - np.linalg.norm(q, axis=1)) / 0.22, 0, 1)[:, None]; p.c[-1] = p.c[-1] * (1 - 0.93 * fondo)
    for o, w, h in ORB:
        for s in SY: ball(p, ACIDO, C + o * V(1, s, 1) * r * (1.0 - h * 0.62), 2.6 * w / 0.34 + 0.4, None, 16, 10)
    for s in SY:
        loft(p, OSSO, spline([C + V(9.5, s * 8.5, -2.5), C + V(3, s * 12.4, -3.5), C + V(-5, s * 11.5, -1)], 14), np.linspace(1.9, 1.1, 14), (0, 0, 1), 9)      # zigomo
        for k in range(6): y = s * (1.0 + 1.55 * k); loft(p, OSSO, [C + V(13.0 - 0.17 * k * k, y, -7.0), C + V(13.4 - 0.18 * k * k, y, -11.8 - (1.8 if k == 2 else 0))], [(0.95, 0.80), (0.18, 0.12)], (1, 0, 0), 7)
        for z0, y0, L, g in ((-6.5, 8.5, 15, 1.0), (-9.0, 5.5, 11.5, 0.4)):                                                   # mandibole
            K = spline([C + V(4, s * y0, z0), C + V(12, s * (y0 + 3.0 * g), z0 - 3), C + V(9 + L * 0.55, s * (y0 + 0.5), z0 - 6 - 2 * g), C + V(6 + L * 0.62, s * 1.8, z0 - 9 - 3 * g)], 24); loft(p, LACCA, K[:13], np.linspace(3.2, 2.4, 13), (0, 0, 1), 12); loft(p, OSSO, K[11:], np.linspace(2.5, 0.12, 13), (0, 0, 1), 10)
            for i in (14, 17, 20): loft(p, OSSO, [K[i], K[i] + V(0.6, -s * 2.8, -0.4)], [0.7, 0.05], (0, 0, 1), 5)
        ball(p, PELLE, C + V(0, s * 6.5, -11), (6.2, 4.0, 5.2), None, 20, 14, lambda d: 1 + 0.06 * math.sin(d[0] * 12) * math.sin(d[2] * 11))
        for k in range(3): ring_tube(p, TEND, np.array([C + V(-3 + 3 * k, s * 6.5 + 4.4 * math.cos(a), -11 + 5.6 * math.sin(a)) for a in np.linspace(0, 2 * PI, 18, endpoint=False)]), 0.45, 5)
        for k in range(3): tube(p, TEND, [C + V(-9, s * (2 + 2 * k), -2), C + V(-10, s * (2 + 2 * k), -10), V(-6, s * 3, -6)], 1.1, 0.8, 5, 8)
    loft(p, CARNE, [V(-7, 0, -5), V(0, 0, 2), V(8, 0, 1), V(15, 0, -1.5)], [4.5, 5.0, 3.4, 2.4], (0, 1, 0), 14); ball(p, ACIDO, (15.2, 0, -1.6), (0.9, 1.9, 1.9), None, 10, 8); return p


def guscio_testa():
    """La maschera da mantide: triangolare, liscia, la cresta di corna, otto occhi lucidi."""
    p = Pezzo(); C = V(4, 0, 9)
    def f(u, v):                                                         # u dalla punta del muso alla nuca, v da sinistra a destra
        a = (v - 0.5) * 2; X = 17.5 - 31 * u ** 0.92; W = np.interp(u, [0, 0.12, 0.4, 0.62, 0.85, 1], [3.8, 8.5, 14.5, 17.0, 14.0, 9.0]); H = np.interp(u, [0, 0.15, 0.4, 0.65, 0.85, 1], [-3.5, 4.0, 11.5, 15.8, 14.5, 10.0]); g = a * 1.72
        return C + V(X - 3.0 * abs(a) ** 2, W * math.sin(g), -4 + (H + 4) * math.cos(g) ** (1 if math.cos(g) >= 0 else 1) + 0.9 * math.exp(-(a / 0.05) ** 2) - 0.8 * math.exp(-((abs(a) - 0.34) / 0.05) ** 2))
    foglio(p, LACCA, f, 44, 61, 1.2)
    for s in SY:
        for u, v, r in ((0.30, 0.235, 4.1), (0.20, 0.17, 2.4), (0.44, 0.175, 2.7), (0.33, 0.085, 1.7)):
            o = f(u, 0.5 + s * v); n = unit(np.cross(f(u + 0.02, 0.5 + s * v) - o, f(u, 0.5 + s * v + 0.02) - o)); n = n if np.dot(n, o - C) > 0 else -n; t = unit(np.cross(n, V(0, 0, 1))); b = np.cross(n, t)
            ring_tube(p, LACCA_C, np.array([o + n * 0.3 + t * r * 1.12 * math.cos(a) + b * r * 0.80 * math.sin(a) for a in np.linspace(0, 2 * PI, 22, endpoint=False)]), 0.62, 7); ball(p, ACIDO, o - n * 0.2, (r * 0.62, r, r * 0.70), np.stack([n, t, b], 1), 20, 12); ball(p, BUIO, o + n * r * 0.42, (r * 0.24, r * 0.12, r * 0.42), np.stack([n, t, b], 1), 10, 8)
        for u, v, L in ((0.72, 0.10, 15), (0.76, 0.22, 19), (0.80, 0.34, 13)): o = f(u, 0.5 + s * v); loft(p, OSSO, spline([o - V(0, 0, 1), o + V(-L * 0.5, s * L * 0.22, L * 0.42), o + V(-L * 1.05, s * L * 0.30, L * 0.40)], 14), np.linspace(2.3, 0.1, 14), (0, 1, 0), 9)
        foglio(p, LACCA_C, lambda x, y: C + V(9 - 17 * x, s * (12.8 + 2.6 * math.sin(x * PI) - 2.2 * y), 0 - 11 * y * (1 - 0.35 * x) + 1.5), 14, 9, 1.0)
    return p


GINOCCHIO = V(48, 0, 52)      # (Claude di Manu) il cardine fra femore e tibia: le stesse misure stanno in Terra/EyeSpiderGait.h


def zampa(ossa=False, parte=0):
    """Ginocchio alto e affilato, piede corto. Anca nell'origine, piede a (82,0,-73). Con ossa=True e' spolpata.
    (Claude di Manu) parte: 0 tutta intera, 1 il femore fino al ginocchio, 2 la tibia col piede (origine il ginocchio): si piegano come un ragno vero."""
    p = Pezzo(); N = [V(2, 0, 0), V(38, 0, 56), V(48, 0, 52), V(74, 0, -20), V(81.5, 0, -64)]
    su, giu = parte != 2, parte != 1
    if ossa:
        for a, b, r, m in ((0, 1, 2.6, 5), (1, 2, 2.4, 0), (2, 3, 2.1, 5), (3, 4, 1.6, 3)):
            if not (su if b <= 2 else giu): continue
            A, B = N[a], N[b]; d = unit(B - A); s = unit(np.cross(d, V(0, 1, 0))); u = np.linspace(0, 1, 18); loft(p, OSSO, [A + (B - A) * q + s * 1.2 * math.sin(q * PI) for q in u], r * (0.72 + 0.75 * np.abs(2 * u - 1) ** 5), (0, 1, 0), 10); ball(p, OSSO, A, r * 1.5, None, 12, 8)
            for k in range(m): h = V(0, math.cos(k * 1.25), 0) * r * 1.3 + s * math.sin(k * 1.25) * r * 1.5; tube(p, TEND, [A + d * 2, A + (B - A) * 0.35 + h * 1.25, A + (B - A) * (0.62 + 0.07 * k) + h * 0.8, B - d * 3], 0.95, 0.30, 5, 14)
    else:
        if su: ball(p, LACCA, (2, 0, 0), (7.2, 6.2, 6.6), seg=22, ring=14); segmento(p, N[0] + V(2, 0, 3), N[1], 5.4, 3.6, LACCA, (-0.8, 0, 0.6), 6, 1, 0.38); segmento(p, N[1], N[2], 3.9, 3.4, LACCA_C, (0, 0, 1), 2, 2, 0.1)
        if giu: segmento(p, N[2], N[3], 3.8, 2.3, LACCA, (0.9, 0, 0.4), 7, 3, 0.35); segmento(p, N[3], N[4], 2.3, 1.7, LACCA_C, (1, 0, 0.1), 4, 4, 0.12)
        if su: shell(p, LACCA_C, N[1] + V(1, 0, -2), (7.2, 5.4, 9.5), (-180, 180), (18, 86), 1.0, OSSO, 0.45, nu=22, nv=10, R=rot(-20))
        for k in range(4 if su else 0): q = N[0] + (N[1] - N[0]) * (0.25 + 0.18 * k); tube(p, VE.VENA, [q + V(2, 4.6 - 0.4 * k, 0), q + V(8, 4.4 - 0.4 * k, 6)], 0.4, 0.2, 5, 6)
    for s in (SY if giu else ()): loft(p, OSSO, spline([V(81, 0, -62), V(84.5, s * 1.8, -68), V(85, s * 3.0, -73)], 9), np.linspace(1.7, 0.2, 9), (1, 0, 0), 9)
    if giu: ball(p, CARNE, (81.6, 0, -66), (1.9, 1.9, 2.6), seg=10, ring=7)
    if parte: ball(p, CARNE, GINOCCHIO, (3.7, 3.5, 3.7), seg=14, ring=10)
    return Pezzo().join(p, None, -GINOCCHIO) if parte == 2 else p


def falce_su(ossa=False):
    p = Pezzo(); d = unit(GOMITO); s = V(-d[2], 0, d[0])
    if ossa:
        for y in (-2.2, 2.2): loft(p, OSSO, spline([V(0, y * 0.6, 0), GOMITO * 0.5 + V(-3, y * 1.3, 0), GOMITO + V(0, y * 0.6, 0)], 18), 1.9 + 0.9 * np.abs(np.linspace(-1, 1, 18)) ** 4, (0, 1, 0), 10)
        for k in range(8): a = k * 0.8; h = V(0, math.cos(a) * 4.6, 0) + s * math.sin(a) * 4.6; tube(p, TEND, [V(0, 0, 0) + h * 0.7, GOMITO * 0.4 + h * 1.15, GOMITO * 0.75 + h * 0.8, GOMITO], 1.35, 0.6, 6, 14)
        ball(p, OSSO, (0, 0, 0), 5.4, None, 16, 10)
    else:
        ball(p, LACCA, (0, 0, 0), (7.8, 7.0, 7.6), seg=22, ring=14); segmento(p, V(0, 0, 2), GOMITO, 6.4, 5.0, LACCA, (-0.95, 0, 0.3), 7, 11, 0.42); shell(p, LACCA_C, GOMITO * 0.45 + V(-1.5, 0, 0), (8.6, 8.6, 16), (95, 265), (-56, 60), 1.2, OSSO, 0.45, nu=20, nv=16, R=rot(-24))
    ball(p, CARNE, GOMITO, (4.6, 4.4, 4.6), seg=14, ring=10); return p


def falce_giu():
    """La falce della proposta: la lama d'osso larga e lunga, il filo sotto a denti."""
    q = VE.falce_giu(); p = Pezzo()
    for i, (a, b, m) in enumerate(q.mats):
        if m is VE.OSSO: q.c[i] = np.clip(q.c[i] * 1.28, 0, 0.8)
    p.join(q, np.diag([1.0, 1.05, 1.0]))
    return p


_fatti = {}


def uno(f, *a):
    k = (f.__name__,) + a
    if k not in _fatti: _fatti[k] = f(*a)
    return _fatti[k]


def sopra(f, sotto, asse, **k):
    """Il guscio f, sollevato finche' non buca piu' quello che copre."""
    def g():
        p = rialza(f(), sotto(), asse, **k); print("STRATI", f.__name__, p.buchi, flush=True); return p
    g.__name__ = f.__name__ + "_su"; return g


def _spostato(p, o): q = Pezzo(); q.join(p, None, o); return q


ASSE_T = [SPINA[i] - telaio(i)[2] * LARGO[i] * 0.55 for i in range(0, 60, 5)]; ASSE_V = [gocciola(u, PI / 2) * V(1, 0, 1) for u in np.linspace(0.05, 0.97, 9)]
guscio_petto = sopra(guscio_petto, lambda: [uno(corpo)], ASSE_T); _petto = guscio_petto
guscio_dorso = sopra(guscio_dorso, lambda: [uno(corpo), uno(_petto)], ASSE_T, lim=8.0)
guscio_anche = sopra(guscio_anche, lambda: [uno(corpo)], [V(-18, 0, -4), V(18, 0, -4)])
guscio_ventre = sopra(guscio_ventre, lambda: [uno(addome)], ASSE_V, lim=9.0); _ventre = guscio_ventre
guscio_coda = sopra(guscio_coda, lambda: [uno(addome), uno(_ventre)], ASSE_V, lim=9.0)
guscio_testa = sopra(guscio_testa, lambda: [uno(testa)], [V(-6, 0, 9), V(9, 0, 8)], lim=6.0)


POSA = ((14, 30), (-22, 26))      # quanto sono alzate e girate in fuori le due lame (destra, sinistra): una pronta, l'altra che cala


def falci(ossa=False):
    p = Pezzo()
    for s, (g, y) in zip((1, -1), POSA): q = Pezzo(); q.join(falce_su(ossa)); q.join(falce_giu(), gira(g), GOMITO); p.join(q, rot(0, s * y), SPALLA * V(1, s, 1))
    return p


def tutto(danno=0):
    p = Pezzo(); p.join(corpo()); p.join(addome(), None, VITA); p.join(testa(), None, COLLO); p.join(falci(bool(danno)))
    if not danno: p.join(guscio_petto()); p.join(guscio_dorso()); p.join(guscio_anche()); p.join(guscio_testa(), None, COLLO); p.join(guscio_ventre(), None, VITA); p.join(guscio_coda(), None, VITA)
    z = (zampa(), zampa(True))
    for i, a in enumerate((50, 92, 138)):
        for s in SY: q = math.radians(a); p.join(z[1 if danno and (i + s) % 2 else 0], rot(0, s * (a + (8 if i % 2 else -10))), V(21 * math.cos(q) + 1, s * 17.5 * math.sin(q), -5))
    return p


PEZZI = {"W_Corpo": (corpo, 16000), "W_GuscioPetto": (guscio_petto, 5000), "W_GuscioDorso": (guscio_dorso, 9000), "W_GuscioAnche": (guscio_anche, 5000), "W_Testa": (testa, 14000), "W_GuscioTesta": (guscio_testa, 8000), "W_Addome": (addome, 18000), "W_GuscioVentre": (guscio_ventre, 8000), "W_GuscioCoda": (guscio_coda, 6000),
         "W_Zampa": (zampa, 5000), "W_ZampaOssa": (lambda: zampa(True), 4000), "W_Femore": (lambda: zampa(False, 1), 3000), "W_Tibia": (lambda: zampa(False, 2), 3000), "W_FemoreOssa": (lambda: zampa(True, 1), 2400), "W_TibiaOssa": (lambda: zampa(True, 2), 2400), "W_FalceSu": (falce_su, 4000), "W_FalceSuOssa": (lambda: falce_su(True), 4000), "W_FalceGiu": (falce_giu, 5000), "W_Falci": (falci, 12000)}



def _insieme(*L):
    p = Pezzo()
    for f in L: p.join(uno(f))
    return p


# per la folla: WF_ intera; quella rotta e' coi pezzi nudi e WR_Falci
PEZZI["WF_Corpo"] = (lambda: _insieme(corpo, guscio_petto, guscio_dorso, guscio_anche), 17000); PEZZI["WF_Testa"] = (lambda: _insieme(testa, guscio_testa), 11000); PEZZI["WF_Addome"] = (lambda: _insieme(addome, guscio_ventre, guscio_coda), 14000); PEZZI["WR_Falci"] = (lambda: falci(True), 9000)


# per i soldati vicini: pezzo e guscio in un modello solo finche' nessuno lo colpisce (meta' dei pezzi da muovere)
PEZZI["W_InteroCorpo"] = (lambda: _insieme(corpo, guscio_petto, guscio_dorso, guscio_anche), 30000); PEZZI["W_InteroTesta"] = (lambda: _insieme(testa, guscio_testa), 20000)
PEZZI["W_InteroAddome"] = (lambda: _insieme(addome, guscio_ventre, guscio_coda), 28000)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    for t, danno in (("foto", 0), ("rotto", 1)):
        if t not in nomi: continue
        clear(); p = tutto(danno); finish(p, 5, ao_dist=25.0, salto=4); o = IB.to_obj(p, t); o.data.materials.append(IB.mat_foto())
        for n, look, dist, yaw, pitch in (("intero", (0, 0, 8), 430, 32, 9), ("muso", (36, 0, 46), 230, 6, 3)): IB.photo(os.path.abspath(os.path.join(a[1], "Cacciatrice_%s_%s.png" % (t, n))), look, dist, yaw=yaw, pitch=pitch, size=(800, 660), lens=50, sky=(0.12, 0.13, 0.15), samples=8)
        nomi = [n for n in nomi if n != t]
        if not nomi: return
    for n in nomi: clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 8, ao_dist=20.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri); print("CACCIATRICE", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

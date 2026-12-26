# EYE IN THE SKY - (Claude di Simo) IL SERAFINO SPEZZATO: il corpo nuovo dei Fedeli, scelto da Simo dagli esempi (proposta 3).
# Marmo crepato con la luce fredda dentro, ferro scuro, piume grigie. Niente oro. Un corpo solo, a pezzi staccabili:
#   S_Corpo   busto, testa senza volto con le alette sugli occhi, luce nel petto       (origine: 118 cm da terra, davanti +X)
#   S_Veste   la veste strappata e le due ali piegate che la coprono                    (stessa origine)
#   S_Aureola l'aureola rotta piena d'occhi, asse X                                     (origine nel suo centro)
#   S_AlaD/S  S_AlaBassaD/S  le ali che battono                                         (origine all'attacco)
#   S_Braccio S_BraccioAperto   il braccio di marmo                                     (origine alla spalla, va verso +Y)
# Uso: blender -b --factory-startup --python Tools/serafino_blender.py -- <cartella fbx> [cartella foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import fedeli_blender as FE
from modelli_lib import *

MARMO = Mat((0.50, 0.52, 0.54), 0.42, 0.0, edge=(0.74, 0.76, 0.78), var=0.16, groove=0.55, crack=(0.10, 0.11, 0.12))
MARMO_S = Mat((0.27, 0.285, 0.30), 0.55, 0.0, edge=(0.46, 0.48, 0.50), var=0.25, groove=0.6, crack=(0.05, 0.055, 0.06))
FERRO = Mat((0.075, 0.08, 0.088), 0.42, 0.88, edge=(0.34, 0.36, 0.39), var=0.3)
TELA = Mat((0.085, 0.09, 0.10), 0.92, 0.0, edge=(0.19, 0.20, 0.22), var=0.35, groove=0.7)
TELA_C = Mat((0.20, 0.21, 0.225), 0.9, 0.0, edge=(0.33, 0.345, 0.36), var=0.35, groove=0.7)
LUCE = Mat((0.55, 0.86, 1.0), 0.3, 0.0, glow=0.75, var=0.0)
OSSO = Mat((0.62, 0.63, 0.62), 0.2, 0.0, var=0.06)
IRIDE = Mat((0.10, 0.34, 0.46), 0.12, 0.0, glow=0.22, var=0.3)
PUPILLA = Mat((0.004, 0.004, 0.005), 0.05, 0.0, var=0.0)
SY = (-1, 1)


def piuma(p, a, b, w, nrm, seme, chiaro=0.5, n=14, m=5, curva=-0.10):
    FE.piuma(p, a, b, w, nrm, seme, 0.0, n, m, curva, 0.0)
    rng = np.random.RandomState(seme + 7)
    c = p.c[-2]; l = c.mean(1, keepdims=True) / 0.75          # il chiaroscuro delle barbe, senza madreperla
    k = chiaro + rng.normal() * 0.05
    p.c[-2] = np.clip(l * (V(0.44, 0.455, 0.475) * k + V(0.10, 0.108, 0.12) * (1 - k)), 0, 1); p.d[-2][:, 0] = 0
    p.c[-1] = p.c[-1] * 0 + V(0.16, 0.17, 0.18); p.d[-1][:, 0] = 0


def fila(p, P, num, u0, u1, lun, w, seme, a0, a1, xoff, chiaro, n0, rotte=0.0, n=14, m=5):
    rng = np.random.RandomState(seme)
    for k in range(num):
        u = k / (num - 1); o = P[int((u0 + (u1 - u0) * u) * (len(P) - 1))] + V(xoff, 0, 0)
        L = lun(u) * (1 + rng.normal() * 0.05)
        if rng.uniform() < rotte: L *= rng.uniform(0.35, 0.7)     # piume spezzate
        a = math.radians(a0 + (a1 - a0) * u ** 0.85 + rng.normal() * 2.2)
        piuma(p, o, o + unit(V(-0.10, math.cos(a), math.sin(a))) * L, w * (0.9 + 0.2 * u), n0, seme + 31 * k, chiaro + 0.10 * u, n, m)


def ala(su=True):
    """L'ala destra (Y+): il braccio di ferro con le placche, tre strati di piume grigie, qualcuna spezzata."""
    p = Pezzo(); n0 = V(1, 0.12, 0.10)
    if su: osso = [V(0, 0, 0), V(-6, 20, 22), V(-10, 42, 48), V(-13, 72, 66), V(-15, 100, 70)]; an = (-60, 36); L0 = 122.0
    else: osso = [V(0, 0, 0), V(-6, 20, 2), V(-9, 42, 4), V(-11, 66, 0), V(-12, 84, -8)]; an = (-86, -14); L0 = 104.0
    P = spline(osso, 60); s = 900 if su else 1900
    loft(p, MARMO_S, P[::3], np.linspace(5.2, 1.8, 20), n0, 12)
    fila(p, P, 17, 0.06, 1.0, lambda u: L0 * (0.46 + 0.54 * math.sin(min(1, u * 1.12) * PI * 0.52)), 14.0, s, an[0], an[1], -2.0, 0.42, n0, 0.12, 20, 7)
    fila(p, P, 14, 0.04, 0.98, lambda u: L0 * (0.34 + 0.26 * u), 12.5, s + 1000, an[0] + 4, an[1] + 3, 0.4, 0.62, n0, 0.10)
    fila(p, P, 15, 0.02, 0.97, lambda u: L0 * (0.20 + 0.10 * u), 11.0, s + 2000, an[0] + 8, an[1] + 8, 2.0, 0.80, n0, 0.0, 11)
    fila(p, P, 15, 0.02, 0.97, lambda u: L0 * (0.11 + 0.05 * u), 9.5, s + 3000, an[0] + 14, an[1] + 14, 3.4, 0.66, n0, 0.0, 9)
    # le placche di ferro lungo l'osso, coi chiodi
    for j in range(5 if su else 4):
        i = 4 + j * 11; o, d = P[i], unit(P[min(i + 4, 59)] - P[max(i - 4, 0)]); r = 6.6 - j * 0.75
        R = np.stack([V(1, 0, 0), d, unit(np.cross(V(1, 0, 0), d))], 1)
        shell(p, FERRO, o, (r, 8.0, r), (-78, 78), (-46, 46), 1.0, FERRO, 0.5, nu=10, nv=8, R=R)
        ball(p, FERRO, o + V(r + 0.9, 0, 0), 1.0, seg=8, ring=6)
    return p


def occhio(p, c, n, t, w):
    n, t = unit(n), unit(t); b = np.cross(n, t); R = np.stack([n, t, b], 1)
    m = np.array([c + n * 0.5 + t * w * 1.2 * math.cos(a) + b * w * 0.68 * math.sin(a) * abs(math.sin(a)) ** 0.25 for a in np.linspace(0, 2 * PI, 20, endpoint=False)])
    ring_tube(p, FERRO, m, w * 0.13, 5)
    ball(p, OSSO, c - n * 0.1, (w * 0.36, w * 1.08, w * 0.58), R, 14, 8)
    ball(p, IRIDE, c + n * w * 0.14, (w * 0.32, w * 0.46, w * 0.46), R, 20, 8)
    q = (p.v[-1] - (c + n * w * 0.14)) @ R; a = np.arctan2(q[:, 2], q[:, 1]); FE.tingi(p, IRIDE.col[None] * (0.5 + 1.0 * np.abs(np.sin(a * 9 + np.sin(a * 4))))[:, None])
    ball(p, PUPILLA, c + n * w * 0.27, (w * 0.24, w * 0.13, w * 0.30), R, 10, 6)


def aureola(rad=39.0, w=11.0, t=4.0):
    """L'anello di marmo rotto: quattro archi e tre schegge staccate, un occhio per tratto, davanti e dietro. Asse X."""
    p = Pezzo(); rng = np.random.RandomState(3)
    archi = [(-64, 46), (56, 78), (92, 170), (181, 196), (208, 268), (276, 287)]       # gradi, 90 = in alto
    for k, (a, b) in enumerate(archi):
        corto = b - a < 30; A = np.linspace(math.radians(a), math.radians(b), max(6, int((b - a) / 2.5)))
        off = V(rng.normal() * 1.6, 0, 0) + (V(0, math.cos(A.mean()), math.sin(A.mean())) * rng.uniform(1.5, 4.0) if corto else 0)
        vs, fs = [], []; n = len(A); prof = [(-t, -w * 0.42), (-t * 0.8, -w * 0.5), (t * 0.8, -w * 0.5), (t, -w * 0.42), (t, -w * 0.30), (t * 0.62, -w * 0.25), (t * 0.62, w * 0.25), (t, w * 0.30), (t, w * 0.42), (t * 0.8, w * 0.5), (-t * 0.8, w * 0.5), (-t, w * 0.42), (-t, w * 0.30), (-t * 0.62, w * 0.25), (-t * 0.62, -w * 0.25), (-t, -w * 0.30)]; m = len(prof)
        for i, q in enumerate(A):
            for x, r in prof:
                fine = 0.0
                if i in (0, n - 1): fine = rng.uniform(-0.055, 0.035) * (1 if i else -1)          # i bordi della rottura
                g = -0.7 if (i // 3) % 2 and abs(x) == t and abs(r) < w * 0.4 else 0.0
                vs.append(V(x + math.copysign(g, x) * 1.0, (rad + r) * math.cos(q + fine), (rad + r) * math.sin(q + fine)) + off)
        for i in range(n - 1):
            for j in range(m): fs.append((i * m + j, (i + 1) * m + j, (i + 1) * m + (j + 1) % m, i * m + (j + 1) % m))
        vs += [np.mean(vs[:m], 0), np.mean(vs[(n - 1) * m:n * m], 0)]; c0 = n * m
        for j in range(m): fs.append((c0, j, (j + 1) % m)); fs.append((c0 + 1, (n - 1) * m + (j + 1) % m, (n - 1) * m + j))
        p.add(np.array(vs), fs, MARMO if k % 2 == 0 else MARMO_S)
        num = max(1, int((b - a) / 27)) if b - a > 20 else 0
        for i in range(num):
            q = math.radians(a + (b - a) * (i + 0.5) / num); c = V(0, rad * math.cos(q), rad * math.sin(q)) + off
            for s in SY: occhio(p, c + V(s * t * 0.7, 0, 0), V(s, 0, 0), V(0, -math.sin(q), math.cos(q)), w * 0.36)
        for i in range(int((b - a) / 9)):          # i chiodi di ferro verso fuori
            q = math.radians(a + 5 + i * 9); d = V(0, math.cos(q), math.sin(q)); L = 9.0 if i % 3 == 1 else 4.5
            loft(p, FERRO, [d * (rad + w * 0.46) + off, d * (rad + w * 0.5 + L) + off], [0.95, 0.12], (1, 0, 0), 6)
        for e in (0, -1):                           # la luce che esce dalle rotture
            q = A[e]; o = V(0, rad * math.cos(q), rad * math.sin(q)) + off; d = V(0, -math.sin(q), math.cos(q)) * (1 if e else -1)
            for j in range(4): h = V(rng.normal() * t * 0.3, 0, 0) + V(0, math.cos(q), math.sin(q)) * (j - 1.5) * w * 0.2; loft(p, LUCE, [o + h, o + h + d * rng.uniform(1.5, 4.5)], [0.8, 0.1], (1, 0, 0), 5)
    return p


def corpo():
    p = Pezzo()
    z = [-16, -6, 4, 14, 24, 33, 40, 45, 49, 55]
    rx = [10.5, 9.2, 8.8, 10.4, 12.6, 13.0, 11.0, 7.6, 5.2, 4.8]; ry = [15.5, 13.2, 12.6, 15.0, 18.0, 19.6, 19.4, 12.5, 6.4, 5.4]
    P = spline([V(1.2 * math.sin((q + 16) / 60 * PI), 0, q) for q in z], 96); t = np.linspace(0, 1, len(z)); u = np.linspace(0, 1, 96)
    R = np.stack([np.interp(u, t, rx), np.interp(u, t, ry)], 1)
    def carne(q, th):
        h = -16 + 71 * q; f = np.maximum(0, np.cos(th)); y = np.sin(th); o = np.ones_like(th)
        o += 0.21 * f * np.exp(-((h - 31) / 7.5) ** 2) * np.exp(-((np.abs(y) - 0.42) / 0.30) ** 2)       # i pettorali
        o -= 0.17 * f * np.exp(-((h - 21.5) / 1.8) ** 2) * (np.abs(y) < 0.85)                             # il solco sotto
        o -= 0.16 * np.exp(-(y / 0.075) ** 2) * f * (h < 40)                                              # la linea in mezzo
        for a in (-7, 1.5, 9.5, 17): o -= 0.10 * f * np.exp(-((h - a) / 1.0) ** 2) * (np.abs(y) < 0.55)    # gli addominali
        for a in (14, 19, 24): o -= 0.10 * np.exp(-((h - a - 5 * (1 - np.abs(y))) / 1.1) ** 2) * (np.abs(y) > 0.62)   # le costole
        o -= 0.08 * np.maximum(0, -np.cos(th)) * np.exp(-(y / 0.10) ** 2)                                  # la schiena
        return o
    loft(p, MARMO, P, R, (1, 0, 0), 64, disp=carne)
    B = p.bvh()
    # le crepe piene di luce
    for k, (pts, ax) in enumerate((([(0, 3, 43), (0, 7, 34), (0, 2, 26), (0, 9, 17), (0, 5, 8), (0, 11, -2)], (-1, 0, 0)), ([(0, 7, 34), (0, 14, 37), (0, 18, 32)], (-1, 0, 0)), ([(0, 9, 17), (0, 2, 13), (0, -6, 15), (0, -10, 9)], (-1, 0, 0)),
                                 ([(0, -3, 41), (0, -10, 35), (0, -14, 27)], (-1, 0, 0)), ([(0, 4, 40), (0, -5, 30), (0, 3, 18), (0, -4, 4)], (1, 0, 0)))):
        vein(p, LUCE, B, [V(*q) - V(*ax) * 40 for q in pts], V(*ax), 0.42, 22, 1.6, 40 + k)
    # la ferita nel petto: il marmo spaccato a mandorla, i bordi rialzati, la luce in fondo
    n = 22; bordo = []
    for i in range(n):
        a = 2 * PI * i / n; bordo.append(V(50, (2.5 + 0.9 * math.sin(i * 2.7)) * math.cos(a) * (1 - 0.5 * abs(math.sin(a)) ** 3) + 0.8, 28 + 10.5 * math.sin(a) + 0.7 * math.sin(i * 4.1)))
    Q = np.array(on_surface(B, bordo, V(-1, 0, 0), 0.0)); C0 = Q.mean(0)
    p.add(np.vstack([Q + V(0.35, 0, 0), [C0 + V(0.5, 0, 0)]]), [(n, i, (i + 1) % n) for i in range(n)], LUCE)
    for i in range(n):
        a, b = Q[i], Q[(i + 1) % n]; fuori = unit((a - C0) * V(0, 1, 1)); e = unit(b - a)
        box(p, MARMO, (a + b) / 2 + fuori * 0.7 + V(0.2, 0, 0), (2.2, np.linalg.norm(b - a) * 1.2, 1.9 + 0.8 * (i % 3 == 0)), np.stack([V(1, 0, 0), e, np.cross(V(1, 0, 0), e)], 1) @ rot(8 * math.sin(i * 5), 0, 10 * math.sin(i * 3)), 0.3)
    # il collare e la cintura di ferro, i chiodi
    loft(p, FERRO, [V(0.6, 0, 44.6), V(0.6, 0, 47.4)], [(8.8, 13.0), (7.0, 9.4)], (1, 0, 0), 32)
    loft(p, FERRO, [V(0.4, 0, -13.5), V(0.6, 0, -8.5)], [(11.2, 15.6), (10.6, 14.6)], (1, 0, 0), 40)
    for k in range(18):
        a = 2 * PI * k / 18; ball(p, FERRO, (0.5 + 11.5 * math.cos(a), 15.8 * math.sin(a), -11), 0.85, seg=8, ring=5)
    # le spalle: due calotte di marmo rotte, bordo di ferro (gli attacchi delle braccia alte)
    for s in SY:
        shell(p, MARMO, (0, s * 19, 36), (10.5, 9.0, 10.0), (s * 90 - 118, s * 90 + 118), (-12, 88), 1.6, FERRO, 0.55, nu=22, nv=14, lo=lambda q: 10 * abs(math.sin(q * 6.0)))
        for k in range(4): piuma(p, V(-6 + k * 4, s * 22, 43 - k * 0.6), V(-16 + k * 5, s * (33 + k), 47 - k * 3), 5.0, V(0.3, 0, 1), 300 + k + 10 * s, 0.7, 9)
    return p


COLLO = V(0, 0, 50)      # l'attacco della testa (si stacca)


def testa():
    """La testa senza volto, spaccata in mezzo. Origine: la base del collo."""
    p = Pezzo()
    C = V(2.6, 0, 69)
    def testa(d):
        f = max(0, d[0]); r = 1.0
        r *= 1 - 0.17 * max(0, -d[2]) * (1 - 0.7 * f)                     # il mento piu' stretto
        r *= 1 - 0.10 * math.exp(-((d[2] - 0.10) / 0.15) ** 2) * f * min(1, max(0, (abs(d[1]) - 0.10) / 0.15))      # le orbite, vuote
        r *= 1 + 0.10 * f * math.exp(-(d[1] / 0.10) ** 2) * min(1, max(0, (0.22 - d[2]) / 0.3)) * (d[2] > -0.34)            # il naso
        r *= 1 - 0.035 * f * math.exp(-((d[2] + 0.46) / 0.035) ** 2) * (abs(d[1]) < 0.34)              # la bocca chiusa
        r *= 1 + 0.03 * math.exp(-((abs(d[1]) - 0.55) / 0.12) ** 2) * math.exp(-((d[2] + 0.12) / 0.12) ** 2) * f          # gli zigomi
        return r
    T = Pezzo(); ball(T, MARMO, C, (12.4, 10.2, 15.4), None, 64, 46, testa); Bt = T.bvh(); p.join(T)
    vein(p, LUCE, Bt, [V(50, 2.2, 82), V(50, -1.0, 76), V(50, 2.4, 70), V(50, 0.6, 64), V(50, 2.0, 59), V(50, 0.4, 55)], V(-1, 0, 0), 0.5, 24, 0.8, 77)
    vein(p, LUCE, Bt, [V(50, 2.4, 66), V(50, 5.4, 63), V(50, 7.0, 58)], V(-1, 0, 0), 0.32, 12, 0.6, 78)
    # il cerchio di ferro coi chiodi sulla fronte
    ring_tube(p, FERRO, np.array([V(2.6 + 12.3 * math.cos(a), 10.3 * math.sin(a), 77.6 + 1.0 * math.cos(a)) for a in np.linspace(0, 2 * PI, 40, endpoint=False)]), 0.85, 7)
    for k in range(11):
        a = math.radians(-100 + 20 * k); d = V(math.cos(a), 0.84 * math.sin(a), 0); o = V(2.6, 0, 78.4) + V(12.3 * math.cos(a), 10.3 * math.sin(a), 0)
        loft(p, FERRO, [o, o + d * 2.0 + V(0, 0, 9.5 if k % 2 else 5.5)], [0.9, 0.1], (0, 0, 1), 6)
    # le alette che coprono gli occhi (il serafino non guarda): dalla tempia si incrociano sul naso, piume lisce una sull'altra
    for s in SY:
        for r in range(2):
            for k in range(5 - r):
                a = math.radians(4 - 9.5 * k); L = (17.5 - 6.0 * r) * (1 - 0.07 * k); o = V(7.6 - 0.9 * k, s * (10.6 - 0.1 * k), 74.6 - 1.5 * k)
                m = V(16.6 - 0.35 * k + 0.7 * r + (0.5 if s > 0 else 0), s * (10.4 - 0.62 * L), 74.2 - 1.5 * k + math.sin(a) * L * 0.6)
                piuma(p, o + V(0.8 * r + 1.2, 0, 0), m, 4.4, V(1, s * 0.55, 0.05), 500 + 20 * r + k + 100 * (s > 0), 0.92 - 0.16 * r, 12)
        ball(p, FERRO, V(8.4, s * 10.6, 73.4), 2.1, seg=12, ring=8)
    q = Pezzo(); q.join(p, None, -COLLO); return q


def veste():
    """Dalla cintura in giu': strisce strappate che si perdono, la luce dentro, due ali piegate sui fianchi, le catene."""
    p = Pezzo(); rng = np.random.RandomState(11)
    for giro, (num, r0, r1, L, m) in enumerate(((13, (8.6, 12.4), (13, 17), 92, TELA), (15, (10.2, 14.6), (19, 24), 78, TELA_C), (9, (11.4, 15.8), (22, 27), 46, TELA))):
        for k in range(num):
            a = 2 * PI * (k + 0.3 * giro + rng.normal() * 0.12) / num; l = L * rng.uniform(0.72, 1.08); w = 2 * PI / num * rng.uniform(0.66, 0.92); fz = rng.uniform(0, 6)
            nu, nv = 9, 18; vs = []
            for j in range(nv):
                v = j / (nv - 1); g = v ** 0.8; stretta = 1 - 0.86 * max(0, (v - 0.62) / 0.38) ** 1.4
                for i in range(nu):
                    q = i / (nu - 1) - 0.5; b = a + q * w * stretta * (1.12 - 0.35 * v) + 0.10 * math.sin(v * 5 + fz) * v
                    piega = 1 + 0.10 * math.sin(i * 1.7 + fz) * v + 0.04 * math.sin(v * 9 + fz)
                    rr = V((r0[0] + (r1[0] - r0[0]) * g) * piega, (r0[1] + (r1[1] - r0[1]) * g) * piega, 0)
                    strappo = (3.5 * math.sin(i * 3.1 + fz) + rng.normal() * 1.4) * (1 if j == nv - 1 else 0)
                    vs.append(V(rr[0] * math.cos(b) - 5 * v * v, rr[1] * math.sin(b), -12 - l * v + strappo))
            vs = np.array(vs); n = nu * nv; dentro = vs * V(0.955, 0.955, 1)
            F = []
            for j in range(nv - 1):
                for i in range(nu - 1): c = j * nu + i; F += [(c, c + nu, c + nu + 1, c + 1), (n + c, n + c + 1, n + c + nu + 1, n + c + nu)]
            bordo = [j * nu for j in range(nv)] + [(nv - 1) * nu + i for i in range(1, nu)] + [j * nu + nu - 1 for j in range(nv - 2, -1, -1)] + [i for i in range(nu - 2, 0, -1)]
            for x in range(len(bordo)): e, f = bordo[x], bordo[(x + 1) % len(bordo)]; F.append((e, n + e, n + f, f))
            p.add(np.vstack([vs, dentro]), F, m)
    ball(p, LUCE, (-1, 0, -34), (4.0, 5.0, 17), None, 14, 10)
    loft(p, LUCE, [V(-2, 0, -48), V(-4, 1, -70), V(-6, 0, -92)], [1.6, 1.0, 0.2], (1, 0, 0), 8)
    # le ali piegate sui fianchi, come un mantello
    for s in SY:
        Pp = spline([V(-9, s * 12, 2), V(-8, s * 19, -12), V(-5, s * 23, -28), V(-4, s * 25, -46)], 40)
        for f, (num, L, w, ch, x) in enumerate(((9, 66, 10, 0.34, -1.4), (9, 42, 9, 0.52, 0.4), (8, 24, 8, 0.70, 2.0))):
            for k in range(num):
                q = k / (num - 1); o = Pp[int(q * 39)] + V(x * 0.2, s * x, 0); d = unit(V(-0.18 + 0.30 * q, s * (0.20 - 0.18 * q), -1))
                piuma(p, o, o + d * L * (0.75 + 0.3 * math.sin(q * PI)) * rng.uniform(0.85, 1.05), w, V(0.25, s, 0.05), 700 + 50 * f + k + 400 * (s > 0), ch, 12)
        loft(p, MARMO_S, Pp[::4], np.linspace(3.6, 1.4, 10), (1, 0, 0), 9)
    # la catena col frammento di luce
    K = spline([V(11, -9, -13), V(14.5, -4, -24), V(14.5, 4, -25), V(11, 10, -13)], 23)
    for i in range(22):
        d = unit(K[i + 1] - K[i]); e = unit(np.cross(d, V(1, 0, 0) if i % 2 else V(0, 0.6, 1))); f = np.cross(d, e)
        ring_tube(p, FERRO, np.array([K[i] + d * 1.5 * math.cos(a) + e * 0.85 * math.sin(a) for a in np.linspace(0, 2 * PI, 10, endpoint=False)]), 0.32, 5)
    loft(p, LUCE, [V(15.4, 0, -25.5), V(15.6, 0, -31), V(15.4, 0, -40)], [0.3, 1.9, 0.1], (1, 0, 0), 5)
    return p


MANO = V(38, 62, -2)     # il palmo, dalla spalla


def braccio(aperta=False):
    """Il braccio di marmo dalla spalla alla mano: gomito in fuori, avambraccio in avanti, bracciale di ferro, crepe di luce."""
    p = Pezzo()
    K = [V(0, -3, 0), V(-3, 14, 0), V(-4, 34, -3), V(6, 46, -4), V(22, 54, -3), V(33, 60, -2)]
    P = spline(K, 60); t = np.linspace(0, 1, 60)
    rr = np.interp(t, [0, 0.10, 0.26, 0.42, 0.52, 0.62, 0.74, 0.90, 1.0], [6.4, 7.2, 6.4, 5.2, 4.9, 5.7, 4.9, 3.3, 3.0])
    def carne(u, th): return 1.0 - 0.09 * (1 - np.abs(np.sin(th * 1.5 + 2.6 * u))) ** 3 * math.sin(max(u, 0.02) * PI) - 0.10 * math.exp(-((u - 0.50) / 0.018) ** 2)
    loft(p, MARMO, P, np.stack([rr, rr * 0.92], 1), (0, 0, 1), 32, disp=carne)
    B = p.bvh()
    vein(p, LUCE, B, [V(-40, 8, 2), V(-40, 16, -1), V(-40, 25, 2), V(-40, 34, -3)], V(1, 0, 0), 0.38, 20, 0.9, 5)
    vein(p, LUCE, B, [V(4, 45, 40), V(13, 50, 40), V(20, 53, 40), V(27, 57, 40)], V(0, 0, -1), 0.36, 18, 0.8, 6)
    vein(p, LUCE, B, [V(-2, 10, 40), V(-4, 20, 40), V(-3, 30, 40)], V(0, 0, -1), 0.30, 16, 0.9, 8)
    # il bracciale di ferro e le bende
    for a, b, e in ((41, 45, 1.3), (46, 47, 0.7), (50, 52, 0.9)): loft(p, FERRO, P[a:b + 1], [rr[i] + e for i in range(a, b + 1)], (0, 0, 1), 24)
    for k in range(6):
        i = 43; a = 2 * PI * k / 6; d = unit(P[44] - P[42]); e = unit(np.cross(d, V(0, 0, 1))); f = np.cross(d, e); q = e * math.cos(a) + f * math.sin(a)
        loft(p, FERRO, [P[i] + q * (rr[i] + 1.0), P[i] + q * (rr[i] + 4.2)], [0.8, 0.1], d, 6)
    # le piume che crescono dal gomito
    for k in range(5): piuma(p, P[24 + k * 2] + V(-4, 1, 0), P[24 + k * 2] + V(-17 + k, 6 + k * 3, 5 - 3 * k), 4.6, V(0.2, 0.3, 1), 800 + k, 0.7, 9)
    # la mano: palmo, pollice, quattro dita lunghe con le punte di luce
    G = MANO; R = rot(0, 24)
    ball(p, MARMO, G + V(-3.0, -0.6, 0.4), (5.0, 2.4, 4.8), R, 18, 12, None, 2.6)
    for i in range(4):
        z = 3.7 - i * 2.35; l = (1.0, 1.1, 1.02, 0.82)[i]
        D = [V(0.6, 0, z), V(5.2 * l, 1.8, z * 1.16), V(9.4 * l, 1.6, z * 1.32), V(12.8 * l, -0.4, z * 1.42)] if aperta else [V(0.2, 1.2, z), V(4.2 * l, 2.2, z * 1.05), V(6.8 * l, -0.6, z * 1.08), V(6.4 * l, -4.0, z * 1.05)]
        S = spline([G + R @ q for q in D], 13); r = np.linspace(1.22, 0.66, 13) * (1 if i < 3 else 0.86); r[[4, 8]] *= 1.12
        loft(p, MARMO, S, r, (0, 0, 1), 9); ball(p, LUCE, S[-1], 0.62, seg=8, ring=5)
    D = [V(-3.0, -1.4, 4.2), V(0.6, -3.4, 6.6), V(4.4, -4.6, 7.8)] if aperta else [V(-3.0, -1.4, 4.2), V(0.8, -3.6, 5.2), V(4.2, -4.6, 4.2)]
    S = spline([G + R @ q for q in D], 10); loft(p, MARMO, S, np.linspace(1.5, 0.75, 10), (0, 0, 1), 9)
    return p


ATTACCHI = ((V(0, 20, 35), 30), (V(1, 17, 18), -34))         # le spalle delle braccia alte e basse (Y specchiata), e quanto sono alzate
ALI = ((V(-11, 9, 30), 0), (V(-11, 9, 10), 0))
AUREOLA = V(-12, 0, 72)


def braccia(lavoro=False):
    """Le quattro braccia in un pezzo solo, per la folla: le alte tese in avanti a lanciare la luce, le basse aperte."""
    p = Pezzo()
    for k, (o, g) in enumerate(ATTACCHI):
        b = braccio(k == 1); a = math.radians(g if k else 12); c, s = math.cos(a), math.sin(a); R = rot(0, (-12 if k else -52) - (18 if lavoro else 0)) @ np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
        q = Pezzo(); q.join(b, R, o); p.join(q); p.join(mirror(q))
    return p


def tutto():
    """Il corpo montato, solo per la foto."""
    p = Pezzo(); p.join(corpo()); p.join(testa(), None, COLLO); p.join(veste()); p.join(aureola(), None, AUREOLA)
    for su in (True, False):
        a = ala(su); q = mirror(a); o = ALI[0 if su else 1][0]
        p.join(a, None, o); p.join(q, None, o * V(1, -1, 1))
    for k, (o, g) in enumerate(ATTACCHI):
        b = braccio(k == 1); c, s = math.cos(math.radians(g)), math.sin(math.radians(g)); R = np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
        q = Pezzo(); q.join(b, R, o); p.join(q); p.join(mirror(q))
    return p


PEZZI = {"S_Corpo": (corpo, 16000), "S_Testa": (testa, 11000), "S_Braccia": (braccia, 15000), "S_Veste": (veste, 20000), "S_Aureola": (aureola, 14000), "S_AlaD": (lambda: ala(True), 12000), "S_AlaS": (lambda: mirror(ala(True)), 12000), "S_AlaBassaD": (lambda: ala(False), 9000), "S_AlaBassaS": (lambda: mirror(ala(False)), 9000),
         "S_Braccio": (braccio, 6000), "S_BraccioAperto": (lambda: braccio(True), 6000), "S_BraccioS": (lambda: mirror(braccio()), 6000), "S_BraccioApertoS": (lambda: mirror(braccio(True)), 6000)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    if "foto" in nomi:
        clear(); p = tutto(); finish(p, 8, ao_dist=30.0); o = IB.to_obj(p, "foto"); o.data.materials.append(IB.mat_foto())
        for n, look, dist, yaw, pitch, lens in (("intero", (0, 0, -8), 640, 16, 3, 50), ("busto", (0, 0, 42), 250, 24, 6, 50), ("dietro", (0, 0, -8), 640, 165, 6, 50)):
            IB.photo(os.path.abspath(os.path.join(a[1], "Serafino_" + n + ".png")), look, dist, yaw=yaw, pitch=pitch, size=(800, 760), lens=lens, sky=(0.12, 0.13, 0.15), samples=12)
        nomi.remove("foto")
    for n in nomi:
        clear(); fn, tri = PEZZI[n]; p = fn(); finish(p, 10, ao_dist=20.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri)
        print("SERAFINO", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

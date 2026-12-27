# EYE IN THE SKY - (Claude di Simo) GLI ANGELI SELVATICI rifatti (disegni approvati da Simo il 2026-12-27) e il RAGNO ROBOT piu' ricco.
# Prima erano scatole e sfere. In gioco (Terra/EyeTerraCelestial.cpp) i modelli stanno sopra le vecchie forme, che restano per prendere i colpi.
#   AN_C_*  la CAMPANA CELESTE: medusa di vetro e marmo; dai tentacoli pendono mani di marmo; l'occhio e' il punto debole
#   AN_S_*  il SERAFINO: sei ali con le punte che bruciano, una maschera crepata e il fuoco dentro (AN_S_MascheraR = rotta)
#   AN_R_*  la RUOTA: tre anelli, gli occhi sono pezzi a parte e si accecano uno a uno; quattro alette; il cuore nella gabbia
#   RAG_*   il ragno robot: un grande occhio blu, giunti d'ambra (stessi perni di Tools/ragni_blender.py)
# Cm veri, +X avanti, +Y destra. Uso: blender -b --factory-startup --python Tools/angeli_blender.py -- foto|fbx <cartella> [campana serafino ruota ragno]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mezzi_blender as MZ
from mezzi_blender import MARMO, MARMO_D, ORO, FERRO_S, SY, gira, fregio, catena
from serafino_blender import piuma
import ragni_blender as RG
from modelli_lib import *
import bpy
import numpy as np

TAU = 2 * PI
C, SN = math.cos, math.sin
GELO = Mat((0.24, 0.42, 0.62), 0.08, 0.0, glow=0.16, var=0.25)       # il vetro della campana
GELO2 = Mat((0.55, 0.78, 1.0), 0.1, 0.0, glow=0.55)
OROL = Mat((1.0, 0.72, 0.24), 0.2, 0.0, glow=0.55)
FUOCO = Mat((1.0, 0.36, 0.05), 0.3, 0.0, glow=0.75)
FUOCO2 = Mat((1.0, 0.78, 0.38), 0.3, 0.0, glow=1.0)
CARB = Mat((0.05, 0.03, 0.028), 0.8, 0.0, var=0.3)
SCLERA = Mat((0.80, 0.76, 0.68), 0.12, 0.0, glow=0.05, var=0.08)
VENA = Mat((0.55, 0.05, 0.04), 0.3, 0.0)
IRIDE = Mat((0.95, 0.46, 0.05), 0.12, 0.0, glow=0.55, var=0.3)
BLU = Mat((0.05, 0.42, 1.0), 0.1, 0.0, glow=0.6)
PUP = Mat((0.004, 0.004, 0.005), 0.05, 0.0, var=0.0)
AMBRA = Mat((1.0, 0.45, 0.04), 0.15, 0.0, glow=0.5)


def anello(p, m, r, w, t, asse="z", c=(0, 0, 0), n=72, a0=0.0, a1=TAU, prof=None):
    """Un anello a sezione d'arco (w lungo il raggio, t lungo l'asse)."""
    f = {"z": lambda a, h: V(C(a) * h, SN(a) * h, 0), "y": lambda a, h: V(C(a) * h, 0, SN(a) * h), "x": lambda a, h: V(0, C(a) * h, SN(a) * h)}[asse]
    chiuso = abs(a1 - a0 - TAU) < 1e-6; A = np.linspace(a0, a1, n + (0 if chiuso else 1), endpoint=not chiuso); ax = {"x": V(1, 0, 0), "y": V(0, 1, 0), "z": V(0, 0, 1)}[asse]
    pr = prof or [(-0.5, -0.36), (-0.36, -0.5), (0.36, -0.5), (0.5, -0.36), (0.42, 0.0), (0.5, 0.36), (0.36, 0.5), (-0.36, 0.5), (-0.5, 0.36), (-0.42, 0.0)]; k = len(pr)
    vs = [V(*c) + f(a, r + u * w) + ax * v * t for a in A for u, v in pr]; N = len(A); fs = []
    for i in range(N if chiuso else N - 1):
        for j in range(k): fs.append((i * k + j, i * k + (j + 1) % k, ((i + 1) % N) * k + (j + 1) % k, ((i + 1) % N) * k + j))
    p.add(np.array(vs), fs if asse != "y" else [q[::-1] for q in fs], m)


def occhio(p, c, n, r, iride=IRIDE, su=(0, 0, 1), palpebre=ORO):
    n = unit(V(*n)); c = V(*c); t = np.cross(V(*su), n); t = unit(t) if np.linalg.norm(t) > 0.1 else V(0, 1, 0); b = np.cross(n, t); R = np.stack([n, t, b], 1)
    ball(p, SCLERA, c, V(r, r, r) * 0.95, R, 26, 16); ball(p, iride, c + n * r * 0.56, V(r * 0.5, r * 0.56, r * 0.56), R, 24, 12); ball(p, PUP, c + n * r * 0.80, V(r * 0.30, r * 0.17, r * 0.34), R, 14, 9)
    for k in range(9):   # i capillari
        a = TAU * k / 9 + 0.2; q = lambda e, a: c + (n * C(e) + (t * C(a) + b * SN(a)) * SN(e)) * r * 0.965
        tube(p, VENA, [q(1.5, a), q(1.15, a + 0.14), q(0.85, a - 0.05)], r * 0.022, r * 0.007, 5, 8)
    for s in (1, -1): shell(p, palpebre, c, (r * 1.12,) * 3, (-88, 88), (16, 88) if s > 0 else (24, 88), thick=r * 0.09, nu=24, nv=9, R=R @ np.diag([1, 1, s]) if s > 0 else R @ gira(PI, "x"))


def mano(p, m, s=1.0):
    """Una mano che pende (dal polso verso -Z), le dita un po' aperte."""
    loft(p, m, [V(0, 0, 4), V(0, 0, -8), V(2, 0, -24), V(3, 0, -38)], [(6, 7.5), (6, 9), (6.5, 15), (5, 14)], ref=(1, 0, 0), seg=16, exp=2.5)
    for k in range(4):
        y = (k - 1.5) * 7.6; L = (26, 32, 30, 22)[k]; q = V(3, y, -36); d1 = unit(V(0.18, (k - 1.5) * 0.10, -1)); d2 = unit(V(0.55, (k - 1.5) * 0.06, -1)); d3 = unit(V(0.95, 0, -0.8))
        P = [q, q + d1 * L * 0.45, q + d1 * L * 0.45 + d2 * L * 0.35, q + d1 * L * 0.45 + d2 * L * 0.35 + d3 * L * 0.28]
        loft(p, m, spline(P, 9), np.interp(np.linspace(0, 1, 9), (0, 0.4, 0.5, 0.8, 1), (4.0, 3.4, 3.7, 3.0, 1.4)), ref=(1, 0, 0), seg=10); ball(p, ORO, P[1], (4.1, 4.1, 2.0), seg=10, ring=6)
    loft(p, m, spline([V(4, 12, -12), V(12, 22, -24), V(17, 22, -40)], 7), np.interp(np.linspace(0, 1, 7), (0, 0.6, 1), (5.5, 4.2, 1.6)), ref=(1, 0, 0), seg=10)


# ------------------------------------------------------------------ la campana (la cupola: centro z 60, raggio 260, alta 165)
def cup(a, t): r = 262 * (SN(t * PI / 2) ** 0.8); return V(C(a) * r, SN(a) * r, 232 - 250 * (1 - C(t * PI / 2)) ** 1.05)
def campana():
    p = Pezzo(); n = 48; m = 18
    vs = [cup(TAU * i / n, max(0.02, j / m)) * V(*(1 - 0.045 * abs(SN(4 * TAU * i / n)) ** 0.5,) * 2, 1) for j in range(m + 1) for i in range(n)]; fs = [(j * n + i, (j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n) for j in range(m) for i in range(n)]
    vi = [v * V(0.93, 0.93, 0.95) - V(0, 0, 6) for v in vs]; N = len(vs)
    p.add(np.array(vs + vi), fs + [tuple(x + N for x in q[::-1]) for q in fs] + [(m * n + i, N + m * n + i, N + m * n + (i + 1) % n, m * n + (i + 1) % n) for i in range(n)] + [tuple(range(n))], GELO)
    for k in range(8):   # le costole di marmo e il filo d'oro, sbrecciate
        a = TAU * k / 8; T = np.linspace(0.06, 1.0, 16); P = [cup(a, t) * 1.0 for t in T]
        loft(p, MARMO, P, [(9 + 9 * t, 13 + 6 * t) for t in T], ref=V(C(a), SN(a), 0.4), seg=10, exp=3.0); fregio(p, [q * V(1.05, 1.05, 1.03) + V(0, 0, 3) for q in P], 3.0)
        for s in (-1, 1): tube(p, GELO2, [cup(a + s * (0.12 + 0.09 * SN(t * 5)), t) * 1.004 for t in np.linspace(0.25, 0.95, 12)], 2.2, 1.2, 6, 20)
        ball(p, ORO, P[-1] + V(0, 0, -6), (24, 24, 24), seg=14, ring=10); loft(p, MARMO_D, [P[-1] + V(0, 0, -16), P[-1] * V(1.08, 1.08, 1) + V(0, 0, -60), P[-1] * V(1.16, 1.16, 1) + V(0, 0, -120)], [(14, 16), (9, 10), (1, 1)], ref=V(C(a), SN(a), 0), seg=8)
    anello(p, MARMO, 262, 40, 34, c=(0, 0, -20)); anello(p, ORO, 268, 44, 8, c=(0, 0, -2)); anello(p, ORO, 262, 46, 8, c=(0, 0, -39)); anello(p, MARMO_D, 200, 26, 24, c=(0, 0, -34))
    for k in range(40): a = TAU * k / 40; ball(p, OROL if k % 5 == 0 else ORO, (C(a) * 285, SN(a) * 285, -20), (6, 6, 6), seg=8, ring=6)
    for k in range(24):   # il pizzo che pende dal bordo, vetro sottile
        a = TAU * (k + 0.5) / 24; d = V(C(a), SN(a), 0); t = V(-SN(a), C(a), 0); L = 70 + 40 * (k % 3); loft(p, GELO, [d * 246 + V(0, 0, -34), d * 238 + V(0, 0, -34 - L * 0.5), d * 214 + V(0, 0, -34 - L)], [(30, 3), (24, 2.5), (3, 1)], ref=t, seg=10)
    ball(p, GELO2, (0, 0, 60), (92, 92, 74), seg=26, ring=16)   # il lume dentro, e il cuore che pende
    for k in range(6): a = TAU * k / 6; tube(p, GELO2, [V(0, 0, 10), V(C(a) * 60, SN(a) * 60, -60), V(C(a + 0.7) * 96, SN(a + 0.7) * 96, -190), V(C(a + 1.2) * 60, SN(a + 1.2) * 60, -330)], 11, 2, 8, 26)
    cyl(p, MARMO, V(0, 0, 214), V(0, 0, 250), 40, 26, 24, 0.2); anello(p, ORO, 38, 12, 9, c=(0, 0, 228), n=30); loft(p, ORO, [V(0, 0, 250), V(0, 0, 282), V(0, 0, 350)], [(11, 11), (7, 7), (0.8, 0.8)], ref=(1, 0, 0), seg=10)
    return p
def c_occhio(): p = Pezzo(); occhio(p, (0, 0, 0), (1, 0, 0), 86); anello(p, ORO, 92, 14, 14, "x", (-6, 0, 0), 48); [loft(p, ORO, [V(0, C(a) * 94, SN(a) * 94), V(-14, C(a) * (126 + 16 * (k % 2)), SN(a) * (126 + 16 * (k % 2)))], [(7, 7), (0.8, 0.8)], ref=(1, 0, 0), seg=8) for k in range(16) for a in (TAU * k / 16,)]; return p
def c_aureola():
    p = Pezzo(); anello(p, OROL, 300, 10, 10); anello(p, ORO, 314, 12, 16); anello(p, ORO, 286, 8, 12)
    for k in range(30):
        a = TAU * k / 30; d = V(C(a), SN(a), 0); L = 92 if k % 5 == 0 else 34; loft(p, ORO, [d * 318, d * (318 + L * 0.4) + V(0, 0, L * 0.15), d * (318 + L) + V(0, 0, L * 0.5)], [(7, 5), (5, 4), (0.6, 0.6)], ref=(0, 0, 1), seg=8)
        if k % 5 == 0: tube(p, ORO, [d * 288, d * 180 + V(0, 0, -12), d * 60 + V(0, 0, -36)], 3, 3, 6, 10); ball(p, OROL, d * 300, (15, 15, 15), seg=14, ring=10)
    return p
def ala(L, H, fuoco, seme, m=MARMO, chiaro=0.75, piano=V(1, 0.1, 0.05), num=22):
    """Un'ala nel piano YZ, dalla spalla (0) verso +Y; tre file di piume. fuoco: le punte bruciano."""
    p = Pezzo(); O = [V(0, 0, 0), V(-4, L * 0.22, H * 0.18), V(-8, L * 0.5, H * 0.26), V(-10, L * 0.78, H * 0.16), V(-10, L, -H * 0.02)]; P = spline(O, 50); r0 = L * 0.045
    loft(p, m, P[::3], np.linspace(r0, r0 * 0.3, len(P[::3])), piano, 12); rng = np.random.RandomState(seme)
    for j in range(5): i = 3 + j * 10; d = unit(P[min(i + 3, 49)] - P[max(0, i - 3)]); rr = np.interp(i, (0, 49), (r0, r0 * 0.3)) * 1.25; cyl(p, ORO, P[i] - d * rr * 0.5, P[i] + d * rr * 0.5, rr, rr, 14, 0.25)
    for fila, (n, lun, w, x, u0) in enumerate(((num, 1.0, 0.062, -2.0, 0.10), (int(num * 0.85), 0.62, 0.058, 2.0, 0.06), (int(num * 0.85), 0.32, 0.052, 5.0, 0.03))):
        for k in range(n):
            u = k / (n - 1); q = P[int((u0 + (1 - u0) * u) * 49)] + V(x, 0, 0); a = math.radians(-100 + 92 * u ** 1.25 + rng.normal() * 2.5); l = H * lun * (0.62 + 0.50 * SN(min(1, u * 1.1) * PI * 0.55)) * (1 + rng.normal() * 0.05)
            d = unit(V(-0.08 - 0.05 * fila, C(a), SN(a))); piuma(p, q, q + d * l, L * w, piano, seme * 100 + fila * 40 + k, chiaro + 0.12 * u, 9 if fila == 0 else 7, 3); p.c[-2] = np.clip(p.c[-2] * 1.75, 0, 0.72)   # piu' chiare: nel gioco venivano nere
            if fuoco and fila < 2:   # la punta e' brace, poi fiamma
                e = q + d * l; loft(p, CARB, [e - d * l * 0.16, e - d * l * 0.02], [(L * w * 0.42, 2.4), (L * w * 0.30, 2.0)], ref=np.cross(piano, d), seg=8)
                loft(p, FUOCO, [e - d * l * 0.05, e + d * l * 0.10 + V(-3, 0, 5), e + d * l * 0.30 + V(-8, rng.normal() * 6, 14)], [(L * w * 0.34, 3.2), (L * w * 0.26, 3.0), (0.6, 0.6)], ref=np.cross(piano, d), seg=8)
                if k % 2 == 0: loft(p, FUOCO2, [e, e + d * l * 0.14 + V(2, 0, 4)], [(L * w * 0.16, 2.6), (0.5, 0.5)], ref=np.cross(piano, d), seg=6)
    return p
def c_ala(): return ala(560, 260, False, 5)
def c_tent():
    """Un tratto di tentacolo lungo 95: una falange di marmo coi giunti d'oro e dentro il vetro acceso."""
    p = Pezzo(); ball(p, ORO, (0, 0, 0), (11, 11, 9), seg=16, ring=10); tube(p, GELO2, [V(0, 0, 0), V(0, 0, -95)], 4, 4, 8, 4)
    loft(p, MARMO, [V(0, 0, -7), V(1, 0, -26), V(1, 0, -62), V(0, 0, -88)], [(7, 7), (11, 11), (9.5, 9.5), (6.5, 6.5)], ref=(1, 0, 0), seg=16)
    for z in (-20, -74): cyl(p, ORO, V(0, 0, z - 2), V(0, 0, z + 2), 11.6, 11.6, 18, 0.2)
    for k in range(3): a = TAU * k / 3; loft(p, MARMO_D, [V(C(a) * 9, SN(a) * 9, -34), V(C(a) * 24, SN(a) * 24, -58)], [(3.2, 3.2), (0.5, 0.5)], ref=(0, 0, 1), seg=8)
    return p
def c_mano(): p = Pezzo(); ball(p, ORO, (0, 0, 0), (12, 12, 9), seg=16, ring=10); q = Pezzo(); mano(q, MARMO); loft(p, MARMO, [V(0, 0, -5), V(0, 0, -34), V(0, 0, -56)], [(9, 9), (12, 12), (8, 9)], ref=(1, 0, 0), seg=16); cyl(p, ORO, V(0, 0, -50), V(0, 0, -58), 10.5, 11.5, 18, 0.2); p.join(q, None, V(0, 0, -58), 1.55); return p


# ------------------------------------------------------------------ il serafino (il nocciolo raggio 75, la maschera a x 95)
def s_nucleo():
    p = Pezzo(); ball(p, FUOCO2, (0, 0, 0), (58, 58, 66), seg=30, ring=20); rng = np.random.RandomState(2)
    for k in range(26):   # le lingue di fuoco
        z = 1 - 2 * (k + 0.5) / 26; a = k * 2.39996; d = V(math.sqrt(1 - z * z) * C(a), math.sqrt(1 - z * z) * SN(a), z)
        if d[0] > 0.75: continue
        L = rng.uniform(40, 90); loft(p, FUOCO, [d * 44, d * (60 + L * 0.35) + V(-6, 0, 8), d * (60 + L * 0.7) + V(-16, 0, 26), d * (60 + L) + V(-22, 0, 58)], [(22, 20), (17, 14), (9, 7), (0.8, 0.8)], ref=V(0.3, 1, 0.2), seg=10)
    for R in (None, gira(1.05, "z"), gira(-1.05, "z")):   # la gabbia di marmo e oro che lo tiene
        q = Pezzo(); anello(q, MARMO, 88, 12, 15, "x", n=60, a0=0.25, a1=TAU - 0.35); anello(q, ORO, 95, 4, 6, "x", n=60, a0=0.25, a1=TAU - 0.35); p.join(q, R)
        for k in range(10): a = 0.4 + 0.58 * k; v = V(0, C(a), SN(a)); v = v if R is None else R @ v; loft(p, ORO, [v * 94, v * (124 if k % 2 else 112)], [(4, 4), (0.5, 0.5)], ref=V(0.2, 0.3, 1), seg=7)
    return p
def volto(rotta):
    p = Pezzo(); rng = np.random.RandomState(4)
    def f(u, v):   # u -1..1 (y), v -1..1 (z): una maschera ovale
        y = u * 46 * math.sqrt(max(0.0, 1 - (v * 0.92) ** 2)) * (1.0 if v > -0.2 else 1 - 0.22 * (-v - 0.2)); z = v * 66
        x = 34 * math.sqrt(max(0.0, 1 - 0.80 * u * u - 0.55 * v * v)) - 12
        x += 15 * math.exp(-(y / 6.5) ** 2) * np.interp(z, (-14, -8, 14, 26), (0, 1, 0.45, 0)); x -= 9 * math.exp(-((abs(y) - 19) / 10) ** 2 - ((z - 15) / 8) ** 2)     # naso, orbite
        x += 4 * math.exp(-((abs(y) - 19) / 13) ** 2 - ((z - 28) / 5) ** 2) + 4.5 * math.exp(-(y / 11) ** 2 - ((z + 27) / 5) ** 2) - 6 * math.exp(-(y / 11) ** 2 - ((z + 33) / 3.5) ** 2) + 5 * math.exp(-(y / 9) ** 2 - ((z + 48) / 7) ** 2)
        return V(x, y, z)
    G = [V(0.10, 0.9, 0), V(-0.35, 0.35, 0), V(0.45, 0.30, 0), V(-0.60, -0.25, 0), V(0.05, -0.05, 0), V(0.62, -0.30, 0), V(-0.15, -0.70, 0), V(0.35, -0.75, 0), V(-0.75, 0.75, 0), V(0.75, 0.80, 0), V(-0.1, 0.55, 0)]   # i pezzi della maschera
    n = 56; U = np.linspace(-1, 1, n + 1); own = lambda u, v: sorted((math.hypot(u - g[0], (v - g[1]) * 1.3), k) for k, g in enumerate(G))[:2]
    for k in range(len(G)):
        if rotta and k in (2, 4, 5, 9): continue
        vs, ix, fs = [], {}, []; off = V(rng.uniform(1, 4), 0, 0) + V(0, G[k][0], G[k][1]) * (5.0 if rotta else 1.4)
        for i in range(n):
            for j in range(n):
                u, v = (U[i] + U[i + 1]) / 2, (U[j] + U[j + 1]) / 2; (d1, a), (d2, _) = own(u, v)
                if a != k or d2 - d1 < (0.075 if rotta else 0.035) + 0.02 * SN(u * 31 + v * 23): continue
                q = f(u, v)
                if ((abs(q[1]) - 19) / 10) ** 2 + ((q[2] - 13) / (5.0)) ** 2 < 1 or (q[1] / 10) ** 2 + ((q[2] + 33) / 3.0) ** 2 < 1: continue     # occhi e bocca: buchi da cui esce il fuoco
                fs.append([ix.setdefault((a_, b_), len(ix)) for a_, b_ in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1))])
        if not fs: continue
        inv = sorted(ix, key=ix.get); F = [f(U[a_], U[b_]) + off for a_, b_ in inv]; N = len(F); E = {}
        for q in fs:
            for a_, b_ in zip(q, q[1:] + q[:1]): E[(a_, b_)] = 1
        p.add(np.array(F + [v - V(5, 0, 0) for v in F]), [tuple(q) for q in fs] + [tuple(x + N for x in q[::-1]) for q in fs] + [(b_, a_, a_ + N, b_ + N) for a_, b_ in E if (b_, a_) not in E], MARMO)
    ball(p, FUOCO2, (-12, 0, 0), (20, 36, 54), seg=26, ring=18)
    for s in SY:   # le lacrime d'oro; la corona di raggi
        fregio(p, [f(s * 0.42, 0.10) + V(3, 0, 0), f(s * 0.44, -0.12) + V(3, 0, 0), f(s * 0.40, -0.42) + V(3, 0, 0)], 1.3)
        if rotta: [loft(p, FUOCO, [V(-6, s * (12 + 9 * k), 20 - 22 * k), V(20, s * (18 + 12 * k), 34 - 22 * k), V(18, s * (22 + 16 * k), 66 - 22 * k)], [(9, 8), (6, 5), (0.5, 0.5)], ref=(0, 0, 1), seg=8) for k in range(3)]
    for k in range(13):
        a = math.radians(-20 + 220 * k / 12); d = V(-0.1, C(a), SN(a)); L = 34 + 26 * (k % 2)
        if rotta and k in (3, 4, 9): continue
        loft(p, ORO, [V(-4, C(a) * 46, SN(a) * 62), V(-6, C(a) * 46, SN(a) * 62) + d * L], [(5, 3.5), (0.5, 0.5)], ref=(1, 0, 0), seg=8)
    anello(p, ORO, 57, 6, 6, "x", (-8, 0, 4), 48); return p
def s_ala(): return ala(330, 170, True, 9, chiaro=0.70, num=17)


# ------------------------------------------------------------------ la ruota
def r_anello(r, w, t, occhi):
    def fn():
        p = Pezzo(); anello(p, MZ.OTTONE, r, w, t * 0.72, "y", n=96); [anello(p, ORO, r + s * w * 0.46, w * 0.16, t, "y", n=96) for s in SY]
        for k in range(occhi * 6):   # le gemme e le tacche fra un occhio e l'altro
            a = TAU * (k + 0.5) / (occhi * 6); d = V(C(a), 0, SN(a))
            for s in SY: ball(p, OROL if k % 6 in (2, 3) else ORO, d * r + V(0, s * t * 0.33, 0), (4.5, 4.5, 4.5), seg=8, ring=6)
            if k % 2: loft(p, ORO, [d * (r + w * 0.5), d * (r + w * 0.5 + (34 if k % 6 == 3 and r > 280 else 13))], [(4.5, 4.5), (0.5, 0.5)], ref=(0, 1, 0), seg=7)
        for k in range(occhi):   # le orbite vuote: quando l'occhio salta si vede il buco che cola luce
            a = TAU * k / occhi; d = V(C(a), 0, SN(a))
            for s in SY: q = Pezzo(); anello(q, ORO, w * 0.52, 6, 9, "y", n=26); ball(q, CARB, (0, -3 * s, 0), (w * 0.44, 7, w * 0.44), seg=16, ring=8); ball(q, FUOCO, (0, 2 * s, 0), (w * 0.12, 5, w * 0.12), seg=10, ring=6); p.join(q, None, d * r + V(0, s * t * 0.44, 0))
        return p
    return fn
def r_occhio(): p = Pezzo(); occhio(p, (0, 4, 0), (0, 1, 0), 20); return p       # guarda +Y; l'altro lato e' girato dal gioco
def r_ala(): return ala(210, 120, False, 21, m=MARMO, chiaro=0.78, num=13)
def r_cuore():
    p = Pezzo(); ball(p, FUOCO2, (0, 0, 0), (40, 40, 40), seg=26, ring=18)
    for k in range(5): q = Pezzo(); anello(q, ORO, 52, 5, 7, "x", n=44); p.join(q, gira(PI * k / 5, "z"))
    for z in (-26, 0, 26): anello(p, ORO, math.sqrt(52 ** 2 - z * z), 4, 5, c=(0, 0, z), n=40)
    for k in range(18): z = 1 - 2 * (k + 0.5) / 18; a = k * 2.39996; d = V(math.sqrt(1 - z * z) * C(a), math.sqrt(1 - z * z) * SN(a), z); loft(p, ORO, [d * 54, d * (92 if k % 3 == 0 else 72)], [(4, 4), (0.5, 0.5)], ref=V(0.3, 0.2, 1), seg=7); loft(p, FUOCO, [d * 34, d * 60 + V(0, 0, 9)], [(8, 8), (0.6, 0.6)], ref=V(0.3, 0.2, 1), seg=7)
    return p


# ------------------------------------------------------------------ il ragno robot: stessi pezzi di Tools/ragni_blender.py, con sopra il resto
def g_testa():
    p = RG.Testa(); q = Pezzo(); occhio(q, (0, 0, 0), (1, 0, 0), 11.5, BLU, palpebre=RG.VERDE2); p.join(q, None, V(18, 0, 3)); anello(p, RG.M["ferro"], 12.6, 4, 6, "x", (17, 0, 3), 32)
    for k in range(8): a = TAU * k / 8; cyl(p, RG.M["ferro"], V(19, C(a) * 12.6, 3 + SN(a) * 12.6), V(21.5, C(a) * 12.6, 3 + SN(a) * 12.6), 1.2, 1.0, 6, 0.2)
    for s in SY:
        for k in range(3): tube(p, RG.NERO, [V(-10, s * (4 + 4 * k), 10), V(-16, s * (7 + 5 * k), 14), V(-22, s * (4 + 3 * k), 8)], 1.1, 1.1, 6, 10)
        tube(p, RG.M["ferro"], [V(0, s * 9, 13), V(-8, s * 13, 26), V(-20, s * 15, 34)], 1.0, 0.5, 6, 10); ball(p, AMBRA, (-20, s * 15, 34.5), 1.6, seg=8, ring=6)
    return p
def g_corpo():
    p = RG.Corpo()
    for s in SY:
        for k in range(4): x = 30 - k * 18; anello(p, AMBRA, 8.0, 1.6, 2.2, "y", (x, s * 25.5, 0), 22); cyl(p, RG.M["ferro"], V(x, s * 24, 0), V(x, s * 27.5, 0), 5, 4.2, 14, 0.2)
        for k in range(3): tube(p, RG.NERO, [V(22 - k * 10, s * 17, -6), V(0 - k * 12, s * 21, -9), V(-28 - k * 6, s * 15, -4)], 1.4, 1.4, 6, 14)   # i tubi sotto
        tube(p, RG.M["ferro"], [V(-22, s * 26, 26), V(-50, s * 33, 24), V(-82, s * 24, 20)], 1.7, 1.7, 7, 16)
        for k in range(5): cyl(p, RG.M["ferro"], V(-26 - k * 15, s * (17 + (2 if k in (1, 2) else 0)), 37 - k * 1.6), V(-26 - k * 15, s * (17 + (2 if k in (1, 2) else 0)), 40 - k * 1.6), 1.3, 1.1, 6, 0.2)
        ball(p, AMBRA, (-104, s * 7, 20), (2.4, 2.4, 2.4), seg=10, ring=7)
    q = Pezzo(); anello(q, RG.M["ferro"], 8.5, 3, 4, "z", n=28); ball(q, AMBRA, (0, 0, 0), (6.5, 6.5, 3.6), seg=16, ring=9); p.join(q, None, V(-58, 0, 42))      # la pila sul dorso
    for k in range(6): box(p, RG.VERDE2, (26 - k * 7.4, 0, 21.4 - abs(k - 2) * 0.3), (5.2, 8 + 2 * (k % 2), 3.2), bev=0.25)
    return p
def g_femore():
    p = RG.Femore(); u = unit(RG.GIN); n = V(-u[2], 0, u[0])
    for s in SY: cyl(p, RG.M["cromo"] if "cromo" in RG.M else RG.M["ferro"], u * 16 + n * 5 + V(0, s * 5.4, 0), u * 58 + n * 4 + V(0, s * 5.4, 0), 1.3, 1.3, 8, 0.2); cyl(p, RG.M["ferro"], u * 14 + n * 5 + V(0, s * 5.4, 0), u * 34 + n * 4.6 + V(0, s * 5.4, 0), 2.1, 2.1, 10, 0.2)
    for c in (V(0, 0, 0), RG.GIN): anello(p, AMBRA, 6.0, 1.5, 11.6, "y", c, 24)
    tube(p, RG.NERO, [u * 6 - n * 5, u * 34 - n * 9, u * 66 - n * 5], 1.1, 1.1, 6, 12); return p
def g_tibia():
    p = RG.Tibia(); d = unit(RG.PUN); n = V(d[2], 0, -d[0]) * -1
    for k in range(5): q = d * (24 + k * 14); loft(p, RG.NERO, [q + n * 3.4, q + n * 9.5 - d * 5], [(1.6, 1.6), (0.25, 0.25)], ref=(0, 1, 0), seg=6)
    for s in SY: tube(p, RG.M["ferro"], [d * 8 + V(0, s * 4.6, 0), d * 40 + V(0, s * 4.8, 0), d * 70 + V(0, s * 3, 0)], 0.9, 0.9, 6, 8)
    anello(p, AMBRA, 4.6, 1.2, 9, "y", d * 74, 20); return p


PEZZI = {
    "campana": {"AN_C_Campana": (campana, 30000), "AN_C_Occhio": (c_occhio, 9000), "AN_C_Aureola": (c_aureola, 9000), "AN_C_Ala": (c_ala, 16000), "AN_C_Tent": (c_tent, 1800), "AN_C_Mano": (c_mano, 3200)},
    "serafino": {"AN_S_Nucleo": (s_nucleo, 14000), "AN_S_Maschera": (lambda: volto(False), 14000), "AN_S_MascheraR": (lambda: volto(True), 12000), "AN_S_Ala": (s_ala, 15000)},
    "ruota": {"AN_R_Anello1": (r_anello(290, 48, 44, 10), 18000), "AN_R_Anello2": (r_anello(222, 44, 40, 8), 15000), "AN_R_Anello3": (r_anello(156, 40, 36, 6), 12000), "AN_R_Occhio": (r_occhio, 2200), "AN_R_Ala": (r_ala, 8000), "AN_R_Cuore": (r_cuore, 9000)},
    "ragno": {"RAG_Corpo": (g_corpo, 16000), "RAG_Testa": (g_testa, 9000), "RAG_Femore": (g_femore, 3600), "RAG_Tibia": (g_tibia, 3000)},
}
MZ.PEZZI = PEZZI


def monta(chi):
    L = []; m = lambda n, t=(0, 0, 0), R=None, s=1: L.append((n, t, R, s))
    if chi == "campana":
        m("AN_C_Campana"); m("AN_C_Occhio", (230, 0, -10)); m("AN_C_Aureola", (0, 0, 300)); [m("AN_C_Ala", (-60, s * 200, 90), None, s) for s in SY]
        for t in range(8):
            a = t * PI / 4 + 0.3; q = V(C(a) * 180, SN(a) * 180, -40); b = V(C(a) * 0.12, SN(a) * 0.12, -1) * 95
            for k in range(3): m("AN_C_Tent", q + b * k)
            m("AN_C_Mano", q + b * 3)
    if chi == "serafino":
        m("AN_S_Nucleo"); m("AN_S_Maschera", (95, 0, 0))
        for i, g in enumerate((-0.95, 0.0, 0.95)): [m("AN_S_Ala", (-20, s * 60, (i - 1) * 40), gira(g, "x"), s) for s in SY]
    if chi == "ruota":
        m("AN_R_Cuore")
        for n, r, k, R in (("AN_R_Anello1", 290, 10, gira(0.15, "z")), ("AN_R_Anello2", 222, 8, gira(1.45, "z")), ("AN_R_Anello3", 156, 6, gira(1.35, "x"))):
            m(n, (0, 0, 0), R)
            for j in range(k):
                a = TAU * j / k
                for s in SY: m("AN_R_Occhio", R @ V(C(a) * r, s * 17, SN(a) * r), R if s > 0 else R @ gira(PI, "z"))
        for k in range(4): a = PI / 4 + PI / 2 * k; m("AN_R_Ala", gira(0.15, "z") @ V(C(a) * 316, 0, SN(a) * 316), gira(0.15, "z") @ gira(PI / 2, "z") @ gira(PI - a, "x"))
    if chi == "ragno":
        m("RAG_Corpo", (0, 0, 75)); m("RAG_Testa", (44, 0, 79))
        for s in SY:
            for k in range(4): R = gira(math.radians(90 - (k - 1.5) * -22) if s > 0 else math.radians(-90 + (k - 1.5) * -22), "z"); q = V(30 - k * 18, s * 26, 75); m("RAG_Femore", q, R); m("RAG_Tibia", q + R @ RG.GIN, R)
    return L


MZ.monta = monta
MZ.VISTA = {"campana": ((0, 0, -30), 2300, 24, 4), "serafino": ((0, 0, 10), 1350, 16, 3), "ruota": ((0, 0, 0), 1500, 24, 8), "ragno": ((-10, 0, 60), 620, 34, 16)}
if __name__ == "__main__": MZ.main()

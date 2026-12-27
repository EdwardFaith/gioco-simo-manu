# EYE IN THE SKY - (Claude di Simo) LE MANI IN PRIMA PERSONA DELLE NOVE CLASSI (chieste da Simo il 27/12/2026).
# Stesse giunture di Tools/prima_blender.py (FpHand in Terra/EyeSurvivorFaction.cpp): cambiano i modelli, non le mosse.
#   KF pinza da fonderia   KA guanto corazzato con gli ammortizzatori   KN mano sottile a cavi e antenna
#   FG marmo bendato       FA guanto di piume, dita di lama             FC dita lunghe e cannette d'organo sul braccio
#   QR zampe a mannaia     QV zampe a falce, lunghissime e sottili      QP zampe storte con la corazza rubata (Fnord: niente dita, una lama)
# Con la R in fondo: il guscio e' saltato e si vede la rovina. Dorso = -Z, palmo = +Z, polso a x -3, dita verso +X.
# Uso: blender -b --factory-startup --python Tools/mani_classi_blender.py -- foto|fbx <cartella> [KF KFR ...]
import os, sys, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import prima_blender as PR
import mani_blender as MB
from modelli_lib import *
from modelli_lib import _frames
import bpy
from prima_blender import FERRO, FERRO_S, CROMO, OTTONE, SPIA, GOMMA, ACCIAIO, FIBRA, LACCA, LACCA_C, OSSO, TEND, ACIDO, MARMO, ORO, LUCE, arto, rug, SY
import incursore_blender as IN
import classi_fedeli_blender as FE
import classi_fnord_blender as FN
import dettagli_lib as DE

LAMIERA = Mat((0.42, 0.060, 0.035), 0.42, 0.45, edge=(0.62, 0.42, 0.34), var=0.35, groove=0.8)
GIALLO = Mat((0.50, 0.30, 0.050), 0.46, 0.35, edge=(0.62, 0.52, 0.36), var=0.40, groove=0.8)
OLIVA = Mat((0.20, 0.215, 0.165), 0.45, 0.40, edge=(0.46, 0.46, 0.40), var=0.30, groove=0.8)
FUSO = Mat((1.0, 0.36, 0.05), 0.4, 0.0, glow=0.8, var=0.2)
C_, S_ = math.cos, math.sin


def lastra_arco(p, mat, x0, x1, r, a0, a1, th=0.6, orlo=None, z=0.96):
    """Una lastra curva sul dorso del braccio, coi suoi bulloni."""
    f = lambda u, v: (lambda a: (V(x0 + (x1 - x0) * u, S_(a) * r, -C_(a) * r * z), V(0, S_(a), -C_(a))))(math.radians(a0 + (a1 - a0) * v)); grid_plate(p, mat, f, 12, 18, th, trim=orlo, trim_r=0.20)
    for x in (x0 + 1.1, x1 - 1.1):
        for a in (a0 + 12, (a0 + a1) / 2, a1 - 12): q = math.radians(a); ball(p, CROMO, (x, S_(q) * (r + th), -C_(q) * (r + th) * z), 0.32, seg=8, ring=5)


def robot():
    """La mano di metallo di prima senza niente che sembri carne: ora i Seguaci sono macchine."""
    v = PR.FIBRA; PR.FIBRA = GOMMA
    try: return PR.seguace(True, True)
    finally: PR.FIBRA = v


def largo(o, ky, kz, kx=1.0):
    """Lo stesso arto piu' grosso o piu' sottile (le giunture non si spostano)."""
    for k, p in o.items():
        for i in range(len(p.v)): p.v[i] = p.v[i] * V(kx if k == "Punta" else 1.0, ky, kz)
    return o


def KF(n):
    o = largo(robot(), 1.16, 1.18); b, m, p = o["Braccio"], o["Omero"], o["Palmo"]
    for k in range(5): x = -24 + k * 3.0; cyl(b, FUSO, (x, 0, 0), (x + 0.7, 0, 0), 2.7, None, 24)                       # la colata dentro il braccio
    if not n:
        lastra_arco(b, LAMIERA, -27, -16.5, 6.6, -120, 120, 0.8, OTTONE); lastra_arco(b, LAMIERA, -15.2, -6.0, 5.9, -105, 105, 0.8, OTTONE); lastra_arco(m, LAMIERA, -29, -7, 7.2, -130, 130, 0.9, OTTONE)
        for s in SY: cyl(b, OTTONE, (-25, s * 6.9, 1.4), (-12, s * 6.2, 1.2), 0.95, None, 16); cyl(b, CROMO, (-12, s * 6.2, 1.2), (-4, s * 4.0, 0.8), 0.5, None, 12)
        box(p, LAMIERA, (0.8, 0, -2.45), (6.6, 7.4, 0.9), bev=0.4)
        for x in (-1.4, 3.0): [ball(p, CROMO, (x, s * 2.8, -3.0), 0.42, seg=10, ring=6) for s in SY]
    for d, L in (("Dito", 4.4), ("Punta", 3.6), ("Pollice", 5.4)): box(o[d], LAMIERA if not n else FERRO_S, (L * 0.5, 0, -1.35), (L * 0.72, 1.7, 0.55), bev=0.35)
    box(o["Punta"], FERRO, (3.6, 0, 0.35), (1.8, 1.5, 0.8), rot(-24), bev=0.2); return o


def KA(n):
    o = largo(robot(), 1.22, 1.10); b, m, p = o["Braccio"], o["Omero"], o["Palmo"]
    for s in SY:                                                                     # i due ammortizzatori con la molla
        cyl(b, FERRO, (-26, s * 5.2, -1.0), (-17, s * 5.0, -1.0), 1.5, None, 18); cyl(b, CROMO, (-17, s * 5.0, -1.0), (-4.5, s * 3.4, -0.6), 0.7, None, 14)
        ring = [V(-17 + 11 * t, s * (5.0 - 1.2 * t) + 1.25 * C_(t * 44), -1.0 + 1.25 * S_(t * 44)) for t in np.linspace(0, 1, 90)]; tube(b, OTTONE, ring, 0.26, 0.26, 6, 180)
    if not n:
        for i in range(4): lastra_arco(b, OLIVA if i % 2 == 0 else GIALLO, -27 + i * 5.4, -22.2 + i * 5.4, 6.2 - i * 0.45, -78, 78, 0.8, FERRO_S)
        lastra_arco(m, OLIVA, -29, -8, 7.2, -120, 120, 0.9, FERRO_S); box(p, OLIVA, (0.8, 0, -2.3), (6.4, 7.4, 0.8), bev=0.35); box(p, GIALLO, (0.8, 0, -2.85), (1.2, 7.2, 0.3), bev=0.2)
    for d, L in (("Dito", 4.4), ("Punta", 3.6), ("Pollice", 5.4)): box(o[d], OLIVA if not n else FERRO_S, (L * 0.5, 0, -1.25), (L * 0.66, 1.9, 0.5), bev=0.3); cyl(o[d], GIALLO, (L * 0.5, -1.25, 0), (L * 0.5, 1.25, 0), 0.5, None, 12)
    return o


def KN(n):
    o = largo(robot(), 0.80, 0.80, 1.25); b, m, p = o["Braccio"], o["Omero"], o["Palmo"]
    for k in range(5): a = -1.1 + k * 0.55; tube(b, (OTTONE, GOMMA, SPIA)[k % 3], [V(-26, S_(a) * 3.4, -C_(a) * 3.2), V(-16, S_(a + 0.3) * 3.9, -C_(a + 0.3) * 3.6), V(-5, S_(a) * 2.3, -C_(a) * 2.2)], 0.34, 0.30, 7, 24)
    if not n:
        lastra_arco(b, OLIVA, -26, -14, 4.8, -58, 58, 0.5, OTTONE); lastra_arco(b, FERRO_S, -13, -6, 4.1, -50, 50, 0.45, OTTONE); lastra_arco(m, OLIVA, -28, -8, 5.8, -110, 110, 0.6, OTTONE)
        cyl(b, FERRO, (-20, 2.0, -5.0), (-20, 2.4, -6.4), 0.8, None, 14); cyl(b, CROMO, (-20, 2.4, -6.4), (-27, 4.4, -15), 0.20, 0.10, 8); ball(b, SPIA, (-27, 4.4, -15), 0.45, seg=10, ring=7)
        cyl(b, FERRO, (-15, 0, -5.0), (-15, 0, -5.9), 1.9, 1.7, 24); ball(b, SPIA, (-15, 0, -5.9), (1.1, 1.1, 0.5), seg=18, ring=10)      # il piccolo Occhio sul polso
    for d in ("Dito", "Punta"): tube(o[d], OTTONE, [V(0, 0, -0.95), V(2, 0, -1.15), V(4, 0, -0.85)], 0.16, 0.16, 6, 14)
    return o


def benda(p, x0, x1, ry, rz, giri, seme):
    """La striscia di tela avvolta, coi lembi che si sovrappongono."""
    rg = np.random.RandomState(seme); L = x1 - x0
    for i in range(giri):
        x = x0 + L * (i + 0.5) / giri; g = rg.uniform(-0.6, 0.6); w = L / giri * 0.72; pts = np.linspace(0, 2 * PI, 34)
        vs = lambda u, v: (lambda a: (V(x + (u - 0.5) * 2 * w + g * S_(a), C_(a) * (ry(x) + 0.10 * (i % 2) + 0.18 * u), S_(a) * (rz(x) + 0.10 * (i % 2) + 0.18 * u)), V(0, C_(a), S_(a))))(v * 2 * PI * 0.999); grid_plate(p, FE.BENDA, vs, 6, 36, 0.16)


def FG(n):
    o = PR.fedele(n); b, p = o["Braccio"], o["Palmo"]
    if not n:
        benda(b, -26, -6, lambda x: 4.35 - 1.5 * ((x + 27) / 24) ** 1.2 + 0.35, lambda x: 3.95 - 1.3 * ((x + 27) / 24) ** 1.1 + 0.3, 9, 1); benda(p, -2.6, 3.4, lambda x: 3.95, lambda x: 1.85, 4, 2)
        benda(o["Dito"], 0.6, 3.9, lambda x: 1.0, lambda x: 0.95, 3, 3); benda(o["Omero"], -28, -5, lambda x: 5.9, lambda x: 5.5, 8, 4)
    for k, (y, l) in enumerate(((3.6, 11), (4.2, 8))): tube(b, FE.BENDA, [V(-7 - k * 3, y, 0.4), V(-10 - k * 3, y + 0.9, 2.6), V(-14 - k * 2, y + 0.5, 1.5 + l * 0.6)], 0.42, 0.30, 6, 20)
    for i in range(7): box(b, FE.INCISO, (-24 + i * 2.6, 0, -4.7 + i * 0.22), (0.35, 2.8 - 0.2 * i, 0.3)); return o


def FA(n):
    o = PR.fedele(n); b = o["Braccio"]; rg = np.random.RandomState(4)
    for fila in range(3):
        for k in range(8):
            if n and rg.uniform() < 0.6: continue
            s = (k - 3.5) / 3.5; a = s * (1.25 - 0.15 * fila); x = -8 - fila * 5.4; r = 3.6 + fila * 0.7; q = V(x, S_(a) * r, -C_(a) * r); FE.piuma(b, q, q + V(-13 - fila, S_(a) * 3.0, -C_(a) * 2.6), 2.5, (0, S_(a), -C_(a)), fila * 10 + k, 0.7, 10, 5)
    FE.lama(o["Punta"], (1.2, 0, -0.2), (8.6, 0, 0.5), 1.25, (0, 0, 1), ORO, 0.22); FE.lama(o["Pollice"], (3.4, 0, -0.2), (9.0, 0, 0.6), 1.3, (0, 0, 1), ORO, 0.22)
    if not n: ring_tube(b, ORO, [V(-6.4, C_(a) * 3.5, S_(a) * 3.3) for a in np.linspace(0, 2 * PI, 30, endpoint=False)], 0.5, 8)
    return o


def FC(n):
    o = PR.fedele(n); b = o["Braccio"]
    for i in range(6): a = (i - 2.5) * 0.36; L = 17 - abs(i - 2.5) * 2.6; q = V(-25, S_(a) * 5.1, -C_(a) * 5.0); FE.FC.canna(b, q, q + V(L, -S_(a) * 1.0, C_(a) * 0.9), 0.82, (0.55 if n and i % 2 else 0))
    o["Punta"].v[:] = [v * V(1.7, 0.86, 0.86) for v in o["Punta"].v]                                           # dita lunghissime
    for d, x in (("Dito", 2.35), ("Punta", 3.0)): ring_tube(o[d], ORO, [V(x, C_(a) * 1.02, S_(a) * 0.98) for a in np.linspace(0, 2 * PI, 20, endpoint=False)], 0.16, 6)
    FE.FC.canna(o["Dito"], V(0.4, 0, -1.25), V(4.2, 0, -1.15), 0.34); return o


def tinto(k, o):
    for p in o.values():
        for i, (a, e, m) in enumerate(p.mats):
            if m is LACCA or m is LACCA_C: p.c[i] = np.clip(p.c[i] * FN.TINTA[k], 0, 0.9)
    return o


#  LE ZAMPE LAMA DEGLI FNORD (Simo, 27/12: "niente dita", "devono sembrare di carne e chitina"): un'anima di muscoli bagnati, vene e tendini,
#  sopra le piastre di chitina accavallate che lasciano scoperta la carne sui fianchi e nelle giunture; la lama nasce dalla gengiva.
CARNE_V = Mat((0.30, 0.030, 0.026), 0.24, 0.0, edge=(0.62, 0.20, 0.15), var=0.55, groove=0.95)
FASCIO = Mat((0.40, 0.055, 0.042), 0.27, 0.0, edge=(0.70, 0.30, 0.22), var=0.50, groove=0.9)
VENA_S = Mat((0.10, 0.018, 0.060), 0.22, 0.0, edge=(0.30, 0.08, 0.16), var=0.3)
TENDINE = Mat((0.58, 0.44, 0.32), 0.34, 0.0, edge=(0.80, 0.70, 0.56), var=0.35)
CHIT = {"QR": Mat((0.125, 0.034, 0.018), 0.26, 0.0, edge=(0.46, 0.17, 0.065), var=0.50, groove=0.9), "QV": Mat((0.020, 0.036, 0.034), 0.17, 0.0, edge=(0.20, 0.29, 0.22), var=0.45, groove=0.9), "QP": Mat((0.115, 0.098, 0.024), 0.30, 0.0, edge=(0.46, 0.38, 0.13), var=0.60, groove=0.9)}
#  classe: larghezza e spessore della lama, punta della lama sulla mano, denti, raggi del braccio (gomito, polso), piastre, storto
LAMA = {"QR": (4.8, 1.55, 28, 9, (6.0, 4.3), 5, 0.0), "QV": (2.7, 0.90, 42, 0, (3.7, 2.4), 7, 0.0), "QP": (3.6, 1.20, 30, 6, (4.9, 3.3), 5, 1.0)}


def grana(q, s, seme=0.0): return noise.noise(Vector((q[0] * s + seme, q[1] * s, q[2] * s)))


def anello(p, mat, G, SH):
    """Una pelle chiusa: G = (stazioni, giro, 3), coi tappi in fondo."""
    n, m = G.shape[:2]; v = np.vstack([G.reshape(-1, 3), G[0].mean(0)[None], G[-1].mean(0)[None]]); a, b = n * m, n * m + 1; F = [(i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j) for i in range(n - 1) for j in range(m)]
    F += [(a, (j + 1) % m, j) for j in range(m)] + [(b, (n - 1) * m + j, (n - 1) * m + (j + 1) % m) for j in range(m)]; p.add(v, F, mat, np.concatenate([SH.reshape(-1), [SH[0].mean(), SH[-1].mean()]]))


def polpa(p, P, r, su, seme, fili=11, vene=4):
    """I muscoli: l'anima scavata dalle fibre, i fasci che ci si avvolgono, le vene, i tendini, i grumi."""
    P, T, A, B = _frames(P, su); N = len(P); r = np.asarray(r, float); rg = np.random.RandomState(seme); u = np.linspace(0, 1, N); giro = 48; th = np.arange(giro) / giro * 2 * PI
    k = np.array([[0.90 - 0.10 * abs(math.sin(a * 5.5 + 2.2 * math.sin(x * 4 + seme))) ** 0.6 + 0.10 * grana((x * 9, C_(a) * 1.6, S_(a) * 1.6), 1.0, seme) for a in th] for x in u])
    anello(p, CARNE_V, P[:, None] + (A[:, None] * np.cos(th)[None, :, None] + B[:, None] * np.sin(th)[None, :, None]) * (r[:, None] * k)[..., None], np.clip(1 + (k - 0.86) * 7, 0.3, 1.6))
    def giu_per(a0, a1, giri, h, s0, s1, mat, seg, onda=0.0, ridges=0):
        x = np.linspace(a0, a1, max(10, int((a1 - a0) * 34))); i = np.clip((x * (N - 1)).astype(int), 0, N - 1); g = s0 + giri * (x - a0) + onda * np.sin(x * 23 + s0 * 3); q = np.sin((x - a0) / (a1 - a0) * PI) ** 0.6
        loft(p, mat, P[i] + (A[i] * np.cos(g)[:, None] + B[i] * np.sin(g)[:, None]) * (r[i] * (h - 0.16 * (1 - q)))[:, None], np.maximum(s1 * r[i] * (0.25 + 0.75 * q) * (1 - 0.10 * ridges * np.abs(np.sin(x * 60))), 0.05), su, seg)
    for o in range(fili): a = rg.uniform(0, 0.35); giu_per(a, min(1, a + rg.uniform(0.45, 0.8)), rg.uniform(-0.9, 0.9), 0.90, o / fili * 2 * PI + rg.uniform(-0.2, 0.2), rg.uniform(0.13, 0.21), FASCIO if o % 3 else CARNE_V, 9, 0, 1)
    for o in range(5): a = rg.uniform(0, 0.3); giu_per(a, min(1, a + rg.uniform(0.5, 0.9)), rg.uniform(-0.5, 0.5), 0.99, rg.uniform(0, 2 * PI), 0.055, TENDINE, 6)
    for o in range(vene): giu_per(0.02, 0.98, rg.uniform(-1.4, 1.4), 1.02, rg.uniform(0, 2 * PI), 0.045, VENA_S, 6, 0.22)
    for o in range(12): i = rg.randint(2, N - 2); g = rg.uniform(0, 2 * PI); ball(p, FASCIO if o % 2 else TENDINE, P[i] + (A[i] * C_(g) + B[i] * S_(g)) * r[i] * 0.96, r[i] * rg.uniform(0.07, 0.15), seg=9, ring=6)


def scaglia(p, mat, P, r, su, a, b, largo_, seme, spine=2, rotta=False, alza=1.0):
    """Una piastra di chitina sul dorso, dalla frazione a alla b: stretta e scura alla radice, svasata, col bordo smangiato e chiaro, la cresta e le grinze."""
    P, T, A, B = _frames(P, su); N = len(P); r = np.asarray(r, float); rg = np.random.RandomState(seme); nu, nv = 16, 27; G = np.zeros((nu, nv, 3)); D = np.zeros((nu, nv, 3)); SH = np.ones((nu, nv)); at = lambda M, x: np.array([np.interp(x, np.linspace(0, 1, N), M[:, c]) for c in range(3)])
    taglio = rg.uniform(-0.5, 0.5)
    for i in range(nu):
        for j in range(nv):
            u, v = i / (nu - 1), 2 * j / (nv - 1) - 1; fine = 1 - 0.20 * abs(v) ** 2 + 0.05 * math.sin(v * 9 + seme) + 0.05 * rg.uniform(-1, 1) * (u > 0.93)
            if rotta: fine = min(fine, 0.62 + 0.25 * math.sin(v * 7 + taglio * 9) + 0.12 * rg.uniform(-1, 1) * (u > 0.8)) if v * np.sign(taglio) > -0.2 else fine
            x = np.clip(a + (b - a) * u * fine, 0, 1); g = v * largo_ * (0.80 + 0.20 * math.sin(min(1, u * 1.3) * PI / 2)); q, da, db = at(P, x), unit(at(A, x)), unit(at(B, x)); d = da * C_(g) + db * S_(g); R = np.interp(x, np.linspace(0, 1, N), r)
            h = 1.03 + 0.05 * alza + 0.17 * alza * u ** 2.2 + 0.12 * math.exp(-(v / 0.10) ** 2) * (1 - 0.4 * u) + 0.030 * math.sin(u * 34 + v * 2.5) * u + 0.045 * math.exp(-((abs(v) - 0.52) / 0.07) ** 2) + 0.07 * grana(q, 0.55, seme) + 0.03 * grana(q, 1.9, seme)
            G[i, j] = q + d * R * h; D[i, j] = d * R * (0.05 + 0.055 * (1 - u ** 6)); SH[i, j] = np.clip((0.45 + 0.75 * u) * (1.0 + 0.55 * grana(q, 0.8, seme + 9)) * (1.0 + 1.5 * max(0, u - 0.86) / 0.14) * (1 + 0.7 * max(0, abs(v) - 0.88) / 0.12), 0.25, 2.6)
    n = nu * nv; I = lambda i, j: i * nv + j; F = [(I(i, j), I(i, j + 1), I(i + 1, j + 1), I(i + 1, j)) for i in range(nu - 1) for j in range(nv - 1)]; F += [tuple(x + n for x in q[::-1]) for q in F]
    O = [I(0, j) for j in range(nv)] + [I(i, nv - 1) for i in range(1, nu)] + [I(nu - 1, j) for j in range(nv - 2, -1, -1)] + [I(i, 0) for i in range(nu - 2, 0, -1)]; F += [(O[c], O[c] + n, O[(c + 1) % len(O)] + n, O[(c + 1) % len(O)]) for c in range(len(O))]
    p.add(np.vstack([G.reshape(-1, 3), (G - D).reshape(-1, 3)]), F, mat, np.concatenate([SH.reshape(-1), SH.reshape(-1) * 0.35]))
    for o in range(spine): i = nu - 4 - 4 * o; j = nv // 2; q = G[i, j]; d = unit(D[i, j]); m = unit(G[i + 1, j] - G[i - 1, j]); L = np.linalg.norm(D[i, j]) * 5.5; loft(p, mat, spline([q - d * L * 0.2, q + d * L * 0.55 + m * L * 0.35, q + d * L * 0.75 + m * L * 1.1], 9), np.linspace(L * 0.26, 0.03, 9), m, 9, shade=lambda x, th: 0.7 + 1.5 * x)
    for o in range(12): j = rg.randint(1, nv - 1); q = G[nu - 2, j]; d = unit(D[nu - 2, j]); m = unit(G[nu - 1, j] - G[nu - 4, j]); L = rg.uniform(0.6, 1.5); loft(p, mat, [q, q + (m + d * 0.35) * L], [0.07, 0.015], d, 4)          # le setole sul bordo


def lama(p, k, P, larga, spessa, giu, n, denti=0, seme=0):
    """La lama: dorso grosso, guancia incavata, filo sottile e chiaro coi denti; anelli di crescita, scheggiature, la carne che ci risale dentro. n: spezzata."""
    P, T, A, B = _frames(P, giu); N = len(P); rg = np.random.RandomState(seme); u = np.linspace(0, 1, N); L = CHIT[k]; m = 17; q = np.linspace(0, 1, m); w = larga * (0.55 + 0.45 * np.sin(np.clip(0.12 + 0.8 * u, 0, 1) * PI) ** 0.8) * np.clip((1 - u) * 2.6, 0.012, 1) ** 0.85; s = spessa * (1 - 0.70 * u)
    prof = np.interp(q, [0, 0.03, 0.10, 0.24, 0.36, 0.46, 0.62, 0.80, 0.92, 1], [0.10, 0.58, 0.95, 1.0, 0.80, 0.86, 0.55, 0.26, 0.13, 0.015])
    G = np.zeros((N, 2 * m, 3)); SH = np.ones((N, 2 * m))
    for i in range(N):
        sega = (1 - ((u[i] * denti * 1.0) % 1.0)) ** 1.6 * 0.20 * (1 - 0.5 * u[i]) if denti else 0.0; sega = sega * (u[i] > 0.10) - 0.10 * max(0, grana(P[i], 0.9, seme)) - 0.03 * rg.rand(); an = 1 + 0.05 * math.sin(u[i] * N * 1.05) * (1 - u[i])
        for j in range(m):
            for l, y in ((j, 1), (2 * m - 1 - j, -1)):
                e = q[j]; h = prof[j] * s[i] * an; x = P[i] + A[i] * w[i] * (-0.62 + e * (1.62 + sega * max(0, e - 0.55) / 0.45)); b = grana(x + V(0, y * 3, 0), 0.7, seme); G[i, l] = x + B[i] * y * h * (1 + 0.16 * b); SH[i, l] = np.clip((0.60 + 0.35 * b + 0.25 * grana(x, 2.6, seme)) * (1 + 2.6 * max(0, e - 0.70) / 0.30) * (0.8 + 0.5 * u[i]), 0.2, 3)
    parti = [(0, N)] if not n else [(0, int(N * 0.44)), (int(N * 0.48), int(N * 0.86))]
    for c, (a, b) in enumerate(parti):
        z = Pezzo(); H = G[a:b].copy()
        if n: (H[-1 if not c else 0]).__iadd__(T[b - 1] * (np.array([rg.uniform(-1, 1) for _ in range(m)] + [0] * m)[:, None] * larga * 0.22))
        anello(z, L, H, SH[a:b])
        for o in range(6 if not c else 0):                                                                    # la carne che sale nella guancia, e le vene oltre
            y = 1 if o % 2 else -1; e = 0.30 + 0.13 * (o // 2); i = np.arange(a, a + int((b - a) * (0.66 - 0.12 * (o // 2)))); t_ = np.linspace(0, 1, len(i)); h = np.interp(e, q, prof)
            loft(z, FASCIO if o < 4 else CARNE_V, P[i] + A[i] * (w[i] * (-0.62 + 1.62 * e))[:, None] + B[i] * (y * h * s[i] * 0.92)[:, None], [(larga * 0.115 * (1 - x) ** 0.7 + 0.03, spessa * 0.26 * (1 - x) ** 0.7 + 0.02) for x in t_], A[a], 9, shade=lambda x, th: 0.8 + 0.3 * abs(math.sin(x * 40)))
        for o in range(4): y = 1 if o % 2 else -1; e0 = rg.uniform(0.35, 0.5); i = np.arange(a + 2, a + int((b - a) * rg.uniform(0.7, 0.92))); e = e0 + 0.10 * np.sin(np.linspace(0, 9, len(i)) + o) + 0.15 * np.linspace(0, 1, len(i)); h = np.interp(e, q, prof); loft(z, VENA_S, P[i] + A[i] * (w[i] * (-0.62 + 1.62 * e))[:, None] + B[i] * (y * h * s[i] * 1.03)[:, None], np.linspace(larga * 0.035, larga * 0.008, len(i)), A[a], 6)
        R = rot(*(V(7, 13, -9) if c else V(0, 0, 0))); q0 = P[a]; p.join(z, R, q0 - R @ q0 + (V(0, 0.6, 0) if c else 0))
    if n:
        a, b = int(N * 0.38), int(N * 0.54)
        for o in range(11): g = rg.normal(size=3); loft(p, (FASCIO, TENDINE, CARNE_V, VENA_S)[o % 4], spline([P[a] + g * s[a] * 0.4, (P[a] + P[b]) / 2 + rg.normal(size=3) * larga * 0.28, P[b] + g * s[a] * 0.4], 16), [s[a] * (0.10 + 0.16 * abs(2 * x - 1)) for x in np.linspace(0, 1, 16)], (0.3, 1, 0.2), 7)
        for o in range(7): q1 = P[rg.randint(a, b)] + rg.normal(size=3) * 0.5; d = unit(rg.normal(size=3) + T[a]); loft(p, L if o % 2 else OSSO, [q1, q1 + d * larga * rg.uniform(0.2, 0.5)], [larga * 0.09, 0.02], (0.3, 0.8, 0.5), 5)


def gengiva(p, k, c, d, su, r, seme):
    """Dove la lama nasce: le labbra di carne che la stringono, i tendini tirati, due gusci di chitina ai lati."""
    d = unit(d); rg = np.random.RandomState(seme); P = np.array([c + d * r * x for x in np.linspace(-1.1, 1.25, 26)]); polpa(p, P, r * np.interp(np.linspace(0, 1, 26), [0, 0.3, 0.55, 0.8, 1], [0.86, 0.98, 0.92, 0.80, 0.42]), su, seme, 13, 5); _, T, A, B = _frames(P, su)
    for o in range(9): g = o / 9 * 2 * PI + rg.uniform(-0.15, 0.15); x = 19 + rg.randint(0, 4); ball(p, FASCIO if o % 2 else CARNE_V, P[x] + (A[x] * C_(g) + B[x] * S_(g) * 0.8) * r * 0.58, r * rg.uniform(0.17, 0.27), seg=12, ring=8)       # la gengiva a grumi


def arto_vivo(p, k, P, r, su, piastre, n, seme, larg=1.62, a0=0.0, a1=1.0):
    polpa(p, P, r, su, seme); rg = np.random.RandomState(seme + 5); q = np.linspace(a0, a1, piastre + 1)
    for i in range(piastre)[::-1]:
        if n and i % 2 == seme % 2: continue                                                                   # saltata: resta il muscolo strappato
        scaglia(p, CHIT[k], P, np.asarray(r) * (0.90 if n else 1.0), su, q[i], min(1, q[i] + (a1 - a0) / piastre * (0.86 if i % 2 else 0.74)), larg * (0.75 if n else 1.0) + rg.uniform(-0.12, 0.12), seme * 7 + i, 2 if k != "QV" else 1, n, 1.0 + 0.3 * n)
    if n:
        P = np.asarray(P); N = len(P)
        for o in range(14): i = rg.randint(4, N - 4); g = rg.normal(size=3); g[0] *= 0.3; g = unit(g); a = P[i] + g * r[i] * 0.9; tube(p, (FASCIO, TENDINE, VENA_S)[o % 3], [a, a + g * r[i] * 0.30 + V(1.0, 0, 0), a + g * r[i] * 0.35 + V(2.0, 0, 1.5)], r[i] * 0.07, 0.03, 6, 9)      # i brandelli


def zampa_lama(k, n):
    """Pezzi: Braccio, Omero, Palmo (gengiva + lama), Lama (la zampa intera che si vede bassa ai lati, la punta in 0,0,0)."""
    W, T, X, D, (r0, r1), np_, storto = LAMA[k]; o = {}; x = np.linspace(0, 1, 44); s = storto * 0.9; su = V(0, 0, -1); se = {"QR": 2, "QV": 4, "QP": 6}[k] + (20 if n else 0)
    def via(a, b, m=44): t_ = np.linspace(0, 1, m); return np.stack([a + (b - a) * t_, s * np.sin(t_ * 7), s * 0.7 * np.sin(t_ * 5 + 1)], 1)
    b = o["Braccio"] = Pezzo(); arto_vivo(b, k, via(-28, -2.5), (r0 + (r1 - r0) * x) * (1 + 0.10 * np.sin(x * PI)), su, np_, n, se)
    m = o["Omero"] = Pezzo(); arto_vivo(m, k, via(-31, 1.5), r0 * (1.16 - 0.14 * x), su, 4, n, se + 1)
    p = o["Palmo"] = Pezzo(); gengiva(p, k, V(-1.0, 0, 0), V(1, 0, 0), su, r1 * 1.02, se + 2)
    for y in SY:                                                                                              # le due valve ai lati della giuntura
        if not (n and y > 0): scaglia(p, CHIT[k], [V(-5.5 + 1.0 * i, 0, 0) for i in range(12)], [r1 * 1.02] * 12, (0, y, 0.12), 0.05, 0.95, 0.80, se * 3 + int(y), 1, n, 0.9)
    P = {"QR": [V(0, 0, 0), V(8, 0, -3.6), V(18, 0, -2.6), V(X, 0, 4.2)], "QV": [V(0, 0, 0), V(12, 0, -5.0), V(27, 0, -4.2), V(X, 0, 5.0)], "QP": [V(0, 0, 0), V(7, 1.0, -3.4), V(15, -0.8, 0.6), V(23, 0.6, -1.6), V(X, 0, 4.0)]}[k]
    Q = spline(P, 72); lama(p, k, Q, W, T, (0, 0, 1), n, D, se)
    for i in range(4 if not n else 2)[::-1]: a = 0.05 + 0.13 * i; scaglia(p, CHIT[k], Q - V(0, 0, 1) * W * 0.18, np.array([T * 1.35] * 72) * (1 - 0.55 * np.linspace(0, 1, 72)), su, a, a + 0.125, 1.45, se * 5 + i, 1, n, 1.7)      # le piastre che risalgono il dorso della lama
    z = o["Lama"] = Pezzo(); f = 1.35 if k == "QV" else 1.0; G = V(-62 * f, 0, 17 * f); Q = [G, V(-44 * f, 0, 21 * f), V(-19 * f, 0, 13), V(0, 0, 0)]; up = V(0, 0, 1)
    if k == "QP": Q = [G, V(-46, 2.0, 19), V(-31, -1.6, 14), V(-15, 1.2, 9), V(0, 0, 0)]
    F = spline([V(-104 * f, 0, -14), V(-86 * f, 0, 1), G], 44); arto_vivo(z, k, F, r0 * (0.95 + 0.25 * np.sin(x * PI) - 0.15 * x), up, 5, n, se + 3); d = unit(V(*Q[1]) - G); gengiva(z, k, G, d, up, r0 * 0.98, se + 4)
    Q = spline(Q, 96); lama(z, k, Q, W * 1.35, T * 1.35, (0, 0, -1), n, D * 2, se + 1)
    for i in range(5 if not n else 2)[::-1]: a = 0.02 + 0.11 * i; scaglia(z, CHIT[k], Q + V(0, 0, 1) * W * 0.25, np.array([T * 1.85] * 96) * (1 - 0.5 * np.linspace(0, 1, 96)), up, a, a + 0.108, 1.45, se * 9 + i, 2, n, 1.6)
    return o


def QR(n):
    o = zampa_lama("QR", n); b = o["Braccio"]
    if not n:                                                                                                  # gli ovetti nelle tasche di carne, e le zampette
        for i in range(3):
            c = V(-22 + 6.5 * i, 2.6 * (-1) ** i, -4.6 + 0.3 * i); FN.uovo(b, c, V(0, 0.3 * (-1) ** i, -1), 1.35, i)
            for e in range(9): a = e / 9 * 2 * PI; ball(b, FASCIO if e % 2 else CARNE_V, c + V(1.35 * C_(a), 1.35 * S_(a), 0.1), 0.42, seg=9, ring=6)
    for i in range(3):
        for s in SY: x = -22 + i * 5.4; loft(b, CHIT["QR"], spline([V(x, s * 4.8, 1.5), V(x + 1.4, s * 8.2, -0.6), V(x + 2.6, s * 9.4, 3.4), V(x + 3.0, s * 8.6, 6.0)], 26), [0.62 * (1 - 0.88 * q) * (1.0 + 0.35 * (abs(q - 0.36) < 0.05 or abs(q - 0.70) < 0.04)) for q in np.linspace(0, 1, 26)], (0, 0, 1), 9, shade=lambda u, th: 0.7 + 0.9 * u)
    return o


def QV(n):
    o = zampa_lama("QV", n)
    for p, c, m in ((o["Palmo"], V(0, 0, 0), 1), (o["Lama"], V(-80, 0, 19), -1)):
        for s in SY: tube(p, FN.SETA, [c + V(3, s * 1.2, 1.0 * m), c + V(0, s * 3.0, 6 * m), c + V(-4, s * 2.2, 12 * m)], 0.14, 0.04, 5, 22)
    return o


def QP(n):
    o = zampa_lama("QP", n); b = o["Braccio"]
    if not n:                                                                                                  # un pezzo di corazza rubata: la carne ci e' cresciuta sopra e la tiene
        lastra_arco(b, LAMIERA, -25, -15.5, 6.7, -80, 45, 0.7, FERRO_S); lastra_arco(b, MARMO, -12.5, -7, 5.6, -30, 70, 0.6, ORO); rg = np.random.RandomState(3)
        for i in range(9):
            x = (-24 + i * 1.35) if i < 6 else (-12 + (i - 6) * 1.9); R = 7.3 if i < 6 else 6.1; a = np.linspace(-1.75, 1.35, 22); e = rg.uniform(-0.5, 0.5); H = R - 1.9 * np.abs(np.linspace(-1, 1, 22)) ** 4
            loft(b, (FASCIO, CARNE_V, TENDINE)[i % 3], np.stack([x + e * np.sin(a * 2.2 + i) * 1.6, np.sin(a) * H, -np.cos(a) * H], 1), 0.42 * (0.45 + 0.55 * np.abs(np.linspace(-1, 1, 22)) ** 0.7), (1, 0, 0), 8)
    return o


def ritocca(s, o):
    """I dettagli fini (dettagli_lib lavora in piedi: il pezzo si gira col braccio verso l'alto, tre volte piu' grande)."""
    k, rotto = s[:2], s.endswith("R"); G = np.array([[0, 0, -1.0], [0, 1.0, 0], [1.0, 0, 0]]); Z = 3.2
    for i, n in enumerate(("Braccio", "Omero") if k[0] == "Q" else ("Braccio", "Omero", "Palmo")):
        p = o[n]; q = Pezzo(); q.join(p, G * Z); seme = sum(map(ord, k + n)); fitto = (0.55 if rotto else 1.0) * (0.6 if n == "Palmo" else 1.0)
        if k[0] == "K": d = DE.robot(q, seme, LAMIERA if k == "KF" else OLIVA, FERRO_S, CROMO, OTTONE, fitto)
        elif k == "FG" and not rotto: d = DE.marmo(q, seme, FE.INCISO, FE.INCISO, 0.7, False)
        elif k[0] == "F": d = DE.marmo(q, seme, ORO, FE.VENA, 0.8 * fitto, n != "Palmo" and k == "FC")
        else: d = DE.chitina(q, seme, CHIT[k], CHIT[k], ACIDO, 0.45 * fitto)
        p.join(d, G.T / Z)
    return o


STILI = {}
for _f in (KF, KA, KN, FG, FA, FC, QR, QV, QP): STILI[_f.__name__] = (lambda f=_f: ritocca(f.__name__, f(False))); STILI[_f.__name__ + "R"] = (lambda f=_f: ritocca(f.__name__ + "R", f(True)))
TRI = dict(Braccio=18000, Omero=9000, Palmo=11000, Dito=2600, Punta=2600, Pollice=3000, Lama=20000)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart, st = a[0], os.path.abspath(a[1]), a[2:] or list(STILI); os.makedirs(cart, exist_ok=True)
    for s in st:
        clear()
        if modo == "fbx":
            for k, p in STILI[s]().items():
                o = to_object(finish(p, 12, 3.0), "SM_FP%s_%s" % (s, k)); t = sum(len(f.vertices) - 2 for f in o.data.polygons)
                m = TRI[k] if s[0] != "Q" else {"Braccio": 26000, "Omero": 14000, "Palmo": 26000, "Lama": 34000}[k]
                if t > m: o.modifiers.new("D", 'DECIMATE').ratio = m / t
                export_fbx([o], cart); bpy.data.objects.remove(o)
            print("MANO", s, flush=True); continue
        t = Pezzo()
        for sg, g in ((-1, 24), (1, 34)):
            o = STILI[s](); h = Pezzo()
            if "Lama" in o: h.join(o["Braccio"]); h.join(o["Palmo"]); t.join(o["Lama"], rot(0, 4, 9 * sg), V(66, sg * 30, -16))
            else: h = MB.mano(o, g, 18)
            t.join(h, rot(26, -10 * sg, 0) @ (np.diag([1, 1, -1]) if sg < 0 else np.diag([1, -1, -1])), V(30, sg * 13, -14))
        to_object(finish(t, 8, 3.0), s).data.materials.append(preview_material()); photo(os.path.join(cart, "Mano_%s.png" % s), (32, 0, -11), 52, yaw=180, pitch=30, size=(820, 462), lens=34, sky=(0.20, 0.21, 0.24), samples=12); print("MANO foto", s, flush=True)


if __name__ == "__main__": main()

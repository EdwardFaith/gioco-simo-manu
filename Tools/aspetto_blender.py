# EYE IN THE SKY - (Claude di Simo) I PEZZI DELL'EDITOR DEL PERSONAGGIO: PG_<F>_<Parte><n>, F = R Seguaci, O Fedeli, V Fnord.
#   Testa1..5  Spalla1..3 (destra: nel gioco si specchia)  Dorso1..4  Segno1..3  Visore1..4  Classe0..5  Veste1..4  Grado1..8
# Le stesse idee su tre corpi diversi: ogni parte sa dove sta la testa, la spalla e la schiena di ogni fazione (POSTI).
# Li mette addosso Net/EyeLook.cpp. Uso: blender -b --factory-startup --python Tools/aspetto_blender.py -- foto|fbx <cartella> [R O V]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import soldati_blender as SB
import dettaglio as DT
import fedeli_blender as FE
from modelli_lib import *
import bpy
import numpy as np

S = (-1, 1)


def G(m, g): m.grana = g; return m


NERO, FERRO, ACCIAIO = SB.NERO, SB.FERRO, SB.ACCIAIO
OSSO = G(Mat((0.62, 0.54, 0.40), 0.55, 0.0, edge=(0.8, 0.74, 0.6), var=0.35, groove=0.6), "carne")
BUIO = Mat((0.006, 0.005, 0.006), 0.9, 0, var=0)
def tela(c, r=0.93): return G(Mat(c, r, 0.0, edge=tuple(min(1, q * 1.5 + 0.02) for q in c), var=0.3), "stoffa")
ST = {
    "R": dict(A=SB.ROSSO, B=FERRO, C=ACCIAIO, G=SB.LUCE_R, V=SB.VENA_R, K=NERO, T=tela((0.17, 0.012, 0.014)), CU=tela((0.035, 0.022, 0.018), 0.7), N=SB.CARNE),
    "O": dict(A=FE.ORO, B=SB.MARMO, C=FE.ORO_S, G=FE.LUCE, V=FE.LUCE_B, K=FE.ORO_S, T=tela((0.70, 0.63, 0.50)), CU=tela((0.20, 0.11, 0.05), 0.7), N=FE.PIUMA),
    "V": dict(A=SB.CHITINA, B=SB.CHIT_S, C=SB.SPINA, G=SB.OCCHIO_V, V=SB.OCCHIO_V, K=SB.ARTIGLIO, T=tela((0.055, 0.12, 0.045)), CU=tela((0.09, 0.055, 0.03), 0.7), N=SB.GIUNTO)}
# testa: centro e raggi; faccia: il punto davanti agli occhi e mezza larghezza; k: grandezza di spallacci e dorso
POSTI = {
    "R": dict(c=V(1.5, 0, 18.5), r=V(14.2, 13.4, 15.6), f=V(15.0, 0, 18.6), w=10.0, ks=1.0, kd=1.0),
    "O": dict(c=V(0, 0, 47), r=V(25, 25, 23), f=V(27.0, 0, 0), w=17.0, ks=1.55, kd=1.25),
    "V": dict(c=V(9, 0, 2), r=V(16.4, 15.8, 13.2), f=V(25.5, 0, 6.0), w=12.5, ks=1.2, kd=1.0)}


def luce(c, g=0.8): return Mat(c, 0.15, 0, glow=g, var=0)


def telo(p, mat, fn, nu=60, nv=30, spes=0.7, orlo=None, r=0.45):
    """Una stoffa: fn(u, w) -> punto. La normale si calcola."""
    e = 1e-3
    def g(u, w):
        P = fn(u, w); a = fn(min(1, u + e), w) - fn(max(0, u - e), w); b = fn(u, min(1, w + e)) - fn(u, max(0, w - e)); return P, unit(np.cross(a, b))
    return grid_plate(p, mat, g, nu, nv, spes, orlo, r)


def lama(p, mat, a, d, n, L, w, t, filo=None):
    """Una lama piatta da a verso d, larga w (di taglio n)."""
    d = unit(V(*d)); n = unit(V(*n) - np.dot(n, d) * d); a = V(*a)
    ts = np.linspace(0, 1, 9); P = [a + d * L * x + n * w * 0.35 * x * x for x in ts]
    loft(p, mat, P, [(max(0.06, w * 0.5 * (1 - x ** 1.7) + 0.05), max(0.05, t * 0.5 * (1 - x))) for x in ts], n, 12, 1.4)
    if filo: tube(p, filo, [q + n * w * 0.47 * (1 - x ** 1.7) for q, x in zip(P[:-1], ts)], 0.16, 0.08, 5, 9)


def teschio(p, s, c, R=None, k=1.0, occhi=True, osso=None):
    """Un teschio che guarda +X, largo circa 14 cm per k = 1."""
    R = np.eye(3) if R is None else R; c = V(*c); o = osso or OSSO; q = Pezzo()
    ball(q, o, (0, 0, 2), (8.6, 7.0, 7.4), seg=26, ring=16, disp=lambda u: 1 + 0.03 * math.sin(u[2] * 9))
    ball(q, o, (4.6, 0, -4.2), (4.6, 4.8, 4.6), seg=18, ring=12)
    for y in S:
        ball(q, BUIO, (7.2, y * 2.9, 0.4), (2.0, 1.95, 1.8), seg=14, ring=10); tube(q, o, [V(8.0, y * 0.8, 2.4), V(8.2, y * 3.2, 2.9), V(6.0, y * 5.6, 1.4), V(5.6, y * 5.2, -1.6), V(7.8, y * 2.8, -2.0)], 0.8, 0.65, 8, 18)
        tube(q, o, [V(5.8, y * 5.0, -2.0), V(1.0, y * 6.6, -2.0), V(-3, y * 6.6, -0.6)], 0.8, 0.6, 7, 10)
        if occhi: ball(q, s["G"], (8.2, y * 2.9, 0.4), 0.75, seg=10, ring=6)
    ball(q, BUIO, (9.0, 0, -2.9), (0.9, 1.0, 1.35), seg=10, ring=6)
    for j in range(8):
        a = math.radians(-52 + j * 14.8); P = V(4.4 + 4.7 * math.cos(a), 4.6 * math.sin(a), -6.4); box(q, o, P, (0.9, 0.95, 1.7), rot(0, math.degrees(a)), 0.3); box(q, o, P - V(0.3, 0, 2.0), (0.9, 0.9, 1.5), rot(0, math.degrees(a)), 0.3)
    loft(q, o, spline([V(-0.5, -5.6, -5), V(4.8, -4.6, -9.4), V(8.4, 0, -10), V(4.8, 4.6, -9.4), V(-0.5, 5.6, -5)], 20), np.full(20, 1.05), (0, 0, 1), 9)
    p.join(q, R, c, k)


def emblema(p, f, c, n, up, r):
    """Lo stemma della fazione: l'occhio (R), l'occhio nei tre cerchi (O), l'occhio con le otto zampe (V)."""
    s = ST[f]; c = V(*c); n = unit(V(*n)); up = unit(V(*up)); y = np.cross(up, n); R = np.stack([n, y, up], 1)
    ring_tube(p, s["A"] if f != "R" else s["C"], np.array([c + R @ V(0.3, r * math.cos(a), r * math.sin(a)) for a in np.linspace(0, 2 * PI, 40, endpoint=False)]), r * 0.07, 7)
    ball(p, FE.BIANCO if f != "V" else s["B"], c, (r * 0.16, r * 0.78, r * 0.40), R, 20, 10); ball(p, s["G"], c + n * r * 0.10, (r * 0.12, r * 0.32, r * 0.32), R, 18, 8); ball(p, BUIO, c + n * r * 0.17, (r * 0.09, r * 0.10, r * 0.22), R, 10, 6)
    for a in range(0, 360, 45):
        d = R @ V(0, math.cos(math.radians(a + 22)), math.sin(math.radians(a + 22))); tube(p, s["C"], [c + d * r, c + d * r * 1.25 + n * r * 0.08, c + d * r * 1.5], r * 0.07, r * 0.01, 6, 5)


# ---------------------------------------------------------------- LA TESTA
def Testa(f, i):
    p = Pezzo(); s = ST[f]; q = POSTI[f]; c, r = q["c"], q["r"]; k = r[1] / 12.0
    def su(az, el, x=1.0): a, e = math.radians(az), math.radians(el); d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)); return c + d * r * x, unit(d / r)
    if i == 1:      # corna
        for y in S:
            P0, n = su(y * 62, 42, 0.92); m = OSSO if f != "O" else s["A"]
            P = [P0, P0 + V(-1, y * 7, 5) * k, P0 + V(-6, y * 13, 12) * k, P0 + V(-6, y * 15, 22) * k, P0 + V(2, y * 12, 30) * k]
            tube(p, m, P, 3.0 * k, 0.12, 14, 44, ridges=18, depth=0.14); cyl(p, s["B"], P0 - n * 1.2 * k, P0 + n * 1.6 * k, 4.0 * k, 3.5 * k, 20); tube(p, s["G"], [P[1] + V(1.5, 0, 1) * k, P[2] + V(2.4, 0, 0) * k, P[3] + V(2.2, 0, 0) * k], 0.4 * k, 0.1, 6, 16)
            P1, _ = su(y * 38, 56, 0.95); tube(p, m, [P1, P1 + V(4, y * 3, 5) * k, P1 + V(4, y * 4, 11) * k], 1.6 * k, 0.1, 10, 14, ridges=7)
    elif i == 2:    # la cresta di lame
        for j, e in enumerate(range(22, 176, 11)):
            P0, n = su(0 if e < 90 else 180, e if e < 90 else 180 - e, 0.96); L = (7 + 11 * math.sin(math.radians(min(180, e * 1.05)))) * k
            lama(p, s["A"] if j % 2 == 0 else s["B"], P0, n + V(-0.45, 0, 0.1), (-1, 0, 0), L, 5.2 * k, 1.3 * k, s["C"])
        pts = [su(0 if e < 90 else 180, e if e < 90 else 180 - e, 1.0)[0] for e in range(16, 180, 10)]; tube(p, s["B"], pts, 1.7 * k, 1.2 * k, 12, 60, ridges=14, depth=0.2)
        for y in S: tube(p, s["G"], [q_ + V(0, y * 1.6 * k, 0) for q_ in pts[1:-1]], 0.36 * k, 0.3 * k, 6, 40)
    elif i == 3:    # il cappuccio
        def fn(u, w):
            az = 38 + 284 * u; e = -58 + 147 * w; P, n = su(az, e, 1.16 + 0.05 * math.sin(u * 40) * (1 - w) + 0.03 * math.sin(u * 23 + w * 9)); g = max(0, 1 - abs(u - 0.5) * 2) * max(0, 1 - w * 1.6); return P + V(-3.5 * g, 0, -3.5 * (1 - w) ** 3) * k
        telo(p, s["T"], fn, 90, 44, 0.8 * k, s["CU"] if f != "O" else s["A"], 0.6 * k)
        for y in S: P0, n = su(y * 44, -40, 1.25); cyl(p, s["C"], P0, P0 + n * 1.2 * k, 2.2 * k, 2.0 * k, 18); ball(p, s["G"], P0 + n * 1.3 * k, 1.1 * k, seg=12, ring=8)
    elif i == 4:    # la corona
        z = c[2] + r[2] * (0.50 if f != "O" else 0.95); rr = r * (0.92 if f != "O" else 0.95); n = 60
        for dz, t in ((0, 0.75), (3.0, 0.55)): ring_tube(p, s["A"] if f != "V" else OSSO, np.array([V(c[0] + rr[0] * math.cos(a), rr[1] * math.sin(a), z + dz * k) for a in np.linspace(0, 2 * PI, n, endpoint=False)]), t * k, 9)
        for j in range(12):
            a = 2 * PI * j / 12; d = V(math.cos(a), math.sin(a), 0); P0 = V(c[0], 0, z + 1.5 * k) + d * rr; L = (13 if j % 3 == 0 else 7) * k
            tube(p, (s["A"] if f == "O" else OSSO if f == "V" else s["C"]), [P0, P0 + d * 1.5 * k + V(0, 0, L * 0.55), P0 + d * 0.2 * k + V(0, 0, L)], 1.15 * k, 0.08, 10, 14)
            ball(p, s["G"], P0 + d * 0.7 * k, (0.95 * k, 0.95 * k, 1.3 * k), seg=12, ring=8)
    else:           # la maschera
        F = q["f"]; kk = q["w"] / 10.0 * (1.15 if f != "O" else 1.7); o = (F + V(34, 0, 0)) if f == "O" else F - V(4.0 if f == "R" else 6, 0, 1.0)
        if f == "O":        # il volto d'oro che fluttua davanti agli anelli
            shell(p, s["A"], o, (10 * kk, 8.4 * kk, 11.5 * kk), (-82, 82), (-66, 70), 0.9 * kk, s["C"], 0.5, 44, 40, puff=0.4)
            for y in S:
                ball(p, BUIO, o + V(8.7, y * 3.3, 1.8) * kk, (1.5 * kk, 2.0 * kk, 0.8 * kk), seg=18, ring=10); tube(p, s["A"], [o + V(9.9, y * 0.9, 2.8) * kk, o + V(9.7, y * 3.4, 4.0) * kk, o + V(7.6, y * 6, 2.6) * kk], 0.5 * kk, 0.3 * kk, 8, 14)
                ball(p, s["G"], o + V(9.7, y * 3.3, 1.8) * kk, (0.5 * kk, 1.0 * kk, 0.45 * kk), seg=12, ring=8); tube(p, s["V"], [o + V(9.6, y * 3.3, 0.8) * kk, o + V(9.4, y * 3.5, -2.5) * kk, o + V(8.4, y * 3.8, -6) * kk], 0.3 * kk, 0.05, 6, 12)
            tube(p, s["A"], [o + V(10.0, 0, 2.6) * kk, o + V(11.4, 0, -0.8) * kk, o + V(10.4, 0, -2.0) * kk], 0.7 * kk, 0.95 * kk, 10, 14); ball(p, s["A"], o + V(9.6, 0, -4.8) * kk, (0.9 * kk, 2.6 * kk, 0.9 * kk), seg=18, ring=10)
            for j in range(11): a = math.radians(20 + j * 14); d = V(-0.1, math.cos(a), math.sin(a)); tube(p, s["A"] if j % 2 else s["G"], [o + d * V(1, 8.2, 11) * kk, o + d * V(1, 12, 16) * kk, o + d * V(1, 14, 20 if j % 2 else 17) * kk], 0.8 * kk, 0.06, 8, 9)
        else: teschio(p, s, o, None, kk * (1.42 if f == "R" else 1.6))
    return p


# ---------------------------------------------------------------- LE SPALLE (destra: fuori = +Y)
def Spalla(f, i):
    q = Pezzo(); s = ST[f]
    if i == 1:
        for j in range(3): shell(q, s["A"] if j % 2 == 0 else s["B"], (0, 1.5 + j * 1.2, -1.5 - j * 2.4), (11.5 + j, 11.2 + j, 11.0 + j * 0.5), (-160, 160), (8 + (2 - j) * 17, 34 + (2 - j) * 20), 1.1, s["C"], 0.32, 44, 11, R=rot(0, 90), puff=0.2)
        for a, e, L in ((0, 78, 15), (-42, 48, 12), (42, 48, 12), (0, 40, 13), (-80, 32, 8), (80, 32, 8)):
            a, e = math.radians(a + 90), math.radians(e); d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)); P = V(0, 2.5, -1.5) + d * 11.4; cyl(q, s["B"], P, P + d * 1.6, 2.5, 2.1, 18); tube(q, OSSO if f == "V" else s["C"], [P + d, P + d * L * 0.6, P + d * L + V(0, 0, L * 0.25)], 1.8, 0.08, 12, 14)
    elif i == 2:
        shell(q, s["B"], (0, 1.5, -1.5), (11.6, 11.4, 11), (-150, 150), (12, 86), 1.2, s["C"], 0.4, 44, 22, R=rot(0, 90), puff=0.3)
        if f == "O":
            emblema(q, f, (0, 13.4, 4), (0, 1, 0.25), (0, -0.25, 1), 6.4)
            for a in range(0, 360, 30): d = V(math.cos(math.radians(a)), 0, math.sin(math.radians(a))); tube(q, s["G"], [V(0, 12, 4) + d * 7.4, V(0, 12.5, 4) + d * 11.5], 0.5, 0.05, 6, 5)
        else:
            teschio(q, s, (0, 10.5, 8.5), rot(-10, 90, 0), 0.95)
            for x in S: tube(q, s["C"], [V(x * 5, 6, 11), V(x * 11, 9, 14), V(x * 13, 12, 21)], 1.5, 0.08, 10, 12)
    else:
        for j in range(5):
            def fn(u, w, j=j):
                a = math.radians(-64 + 128 * u); y = 7 + j * 2.5 + w * 4.6 + 2.0 * math.cos(a); z = 9.5 - j * 5.2 - w * 7.5 - 3.0 * (1 - math.cos(a)); return V(math.sin(a) * (12.2 + j * 0.5), y - 6 * (1 - math.cos(a)), z)
            telo(q, s["A"] if j % 2 == 0 else s["B"], fn, 34, 9, 1.0, s["C"], 0.32)
            for u in (-0.55, 0, 0.55): x = math.sin(u) * 12; ball(q, s["G"] if u == 0 else s["C"], (x, 11.4 + j * 2.5 - 6 * (1 - math.cos(u)), 5.4 - j * 5.2), 0.62, seg=10, ring=7)
        tube(q, s["B"], [V(-11, 5, 9), V(0, 9, 12), V(11, 5, 9)], 1.7, 1.7, 12, 24, ridges=9)
    return Pezzo().join(q, None, None, POSTI[f]["ks"])


# ---------------------------------------------------------------- IL DORSO (origine all'attacco alto della schiena, -X fuori, Z su)
def Dorso(f, i):
    q = Pezzo(); s = ST[f]
    if i == 1:
        if f == "V":        # la gualdrappa sull'addome (origine: l'attacco dell'addome)
            c, r, R = V(-27, 0, 11), V(36.5, 31.5, 30.5), rot(16)
            def fn(u, w):
                a = math.radians(-112 + 224 * u); x = 0.80 - 1.78 * w; x = max(-0.985, x); h = math.sqrt(1 - x * x); z = 1 + 0.03 * math.sin(u * 36) * abs(2 * u - 1); return c + R @ V(x * r[0] - (6 * w ** 6), math.sin(a) * r[1] * h * z, math.cos(a) * r[2] * h * z - 9 * max(0, abs(2 * u - 1) - 0.55) ** 1.0)
            telo(q, s["T"], fn, 90, 40, 0.8, s["C"], 0.55); emblema(q, f, c + R @ V(-4, 0, 31.6), R @ V(0, 0, 1), R @ V(1, 0, 0), 9)
            return q
        def fn(u, w):
            x = 2 * u - 1; L = 118 * w; o = math.sin(u * 21) * 2.6 * (0.25 + w) + math.sin(u * 47 + 1) * 0.7 * w; strappo = 7 * max(0, math.sin(u * 33)) ** 4 * max(0, w - 0.9) * 10
            return V(-3 - 14 * math.sin(min(1, w * 1.6) * 1.57) - 7 * w * w + o + 7 * x * x * (1 - w), x * (19 + 17 * w ** 0.7), 4 - L + 6 * (1 - w) * (1 - x * x) + strappo)
        telo(q, s["T"], fn, 110, 60, 0.7, s["CU"] if f == "R" else s["A"], 0.6); emblema(q, f, (-23.5, 0, -46), (-1, 0, 0.05), (0, 0, 1), 11)
        for y in S: cyl(q, s["C"], (-1, y * 17, 3), (-3.5, y * 18, 4), 3.6, 3.2, 24); emblema(q, f, (-3.2, y * 17.8, 4), (-1, y * 0.2, 0.3), (0, 0, 1), 2.6)
        tube(q, s["C"], [V(-2, -17, 3), V(-6, -8, -1), V(-7, 0, -2), V(-6, 8, -1), V(-2, 17, 3)], 0.7, 0.7, 8, 60, ridges=26, depth=0.4)
    elif i == 2:            # lo stendardo
        tube(q, s["B"], [V(-6, 0, -22), V(-7, 0, 40), V(-7, 0, 104)], 1.5, 1.2, 14, 40, ridges=9, depth=0.15); cyl(q, s["C"], (-6, 0, -24), (-6, 0, -16), 3.2, 3.0, 18); box(q, s["B"], (-3.5, 0, -8), (6, 9, 6), bev=0.2); box(q, s["B"], (-3.5, 0, 8), (6, 9, 5), bev=0.2)
        cyl(q, s["A"], (-7, -24, 88), (-7, 24, 88), 1.2, 1.2, 14)
        for y in S: ball(q, s["C"], (-7, y * 24.5, 88), 2.2, seg=16, ring=10); tube(q, s["T"], [V(-7, y * 23, 87), V(-8, y * 24, 74), V(-7, y * 23, 62)], 0.6, 1.4, 8, 20, ridges=8)
        def fn(u, w): x = 2 * u - 1; return V(-7.5 + 1.8 * math.sin(w * 7 + u * 3) * w - 2, x * 21, 86 - 56 * w - (9 * (1 - abs(x)) if w > 0.96 else 0) + 5 * abs(x) * max(0, w - 0.8) * 5)
        telo(q, s["T"], fn, 60, 50, 0.5, s["A"], 0.5)
        for d in S: emblema(q, f, (-9.6 + d * 0.9, 0, 62), (d, 0, 0), (0, 0, 1), 11)
        if f == "R": emblema(q, f, (-7, 0, 110), (1, 0, 0), (0, 0, 1), 5); [tube(q, s["C"], [V(-7, y * 5, 110), V(-7, y * 9, 116), V(-7, y * 8, 125)], 1.2, 0.08, 9, 12) for y in S]
        elif f == "O": [ring_tube(q, s["A"], np.array([V(-7, 0, 112) + rot(0, 60 * j, 90 if j else 0) @ V(8 * math.cos(a), 8 * math.sin(a), 0) for a in np.linspace(0, 2 * PI, 36, endpoint=False)]), 0.7, 8) for j in range(3)]; ball(q, s["G"], (-7, 0, 112), 3.2)
        else: teschio(q, s, (-7, 0, 112), None, 0.95)
    elif i == 3:            # i serbatoi
        box(q, s["B"], (-5, 0, -6), (6, 26, 30), bev=0.25)
        for y in S:
            c = V(-14, y * 8.5, 0); cyl(q, luce(tuple(s["G"].col), 0.35), c - V(0, 0, 17), c + V(0, 0, 13), 5.6, 5.6, 32)
            for z in (-18, -7, 4, 13): cyl(q, s["C"], c + V(0, 0, z - 1.3), c + V(0, 0, z + 1.3), 6.5, 6.5, 32)
            for a in range(6): d = V(math.cos(a * 1.047), math.sin(a * 1.047), 0) * 6.1; cyl(q, s["A"], c + d - V(0, 0, 17), c + d + V(0, 0, 13), 0.6, 0.6, 9)
            ball(q, s["A"], c + V(0, 0, 14.5), (6.2, 6.2, 5.0), seg=28, ring=14); cyl(q, s["B"], c + V(0, 0, 18), c + V(0, 0, 22), 2.2, 1.8, 16); cyl(q, s["C"], c - V(0, 0, 23), c - V(0, 0, 18), 4.2, 5.4, 26)
            tube(q, s["CU"], [c + V(0, 0, 22), c + V(2, y * 4, 28), c + V(13, y * 10, 24), c + V(17, y * 9, 10)], 1.5, 1.4, 11, 44, ridges=26, depth=0.16)
        cyl(q, s["B"], (-9, 0, 6), (-17.5, 0, 6), 4.4, 4.0, 26); ball(q, FE.BIANCO, (-17.6, 0, 6), (0.8, 3.4, 3.4), seg=20, ring=8); tube(q, s["G"], [V(-18.6, 0, 6), V(-18.6, 1.8, 8)], 0.3, 0.1, 6, 4)
    else:                   # i trofei
        box(q, s["B"], (-5, 0, -4), (5, 12, 26), bev=0.25)
        for j, z in enumerate((6, -8)): tube(q, s["C"], [V(-7, -22 + j * 5, z + 3), V(-9, 0, z), V(-7, 22 - j * 5, z + 3)], 1.3, 1.3, 11, 30, ridges=14)
        for y, z, k in ((-14, 5, 0.95), (0, 3, 1.15), (14, 5, 0.95), (-8, -13, 0.8), (8, -13, 0.8)): teschio(q, s, (-14, y, z), rot(-6, 180), k, y == 0)
        for y in S: lama(q, s["C"], (-9, y * 6, -28), (0, y * 0.62, 1), (0, 1, 0), 78, 6.5, 1.3, s["G"]); cyl(q, s["CU"], (-9, y * 2.6, -34), (-9, y * 8, -26), 1.6, 1.4, 12); box(q, s["A"], (-9, y * 7.4, -25), (3, 10, 2.6), rot(0, 0, y * -32), 0.3)
        for j in range(9): a = math.radians(30 + j * 15); d = V(-0.15, math.cos(a), math.sin(a)); tube(q, OSSO if f != "O" else s["N"], [V(-6, 0, 10) + d * 8, V(-7, 0, 10) + d * 20, V(-9, 0, 10) + d * (31 + 4 * (j % 2))], 1.2, 0.1, 9, 14)
    return Pezzo().join(q, None, None, POSTI[f]["kd"])


# ---------------------------------------------------------------- IL SEGNO DELLA FAZIONE
def Segno(f, i):
    p = Pezzo(); s = ST[f]
    if f == "R" and i == 1:        # l'ala di pipistrello (destra)
        A, B, C = V(0, 0, 0), V(-10, 30, 34), V(-14, 58, 52); tube(p, s["A"], [A, V(-7, 14, 22), B], 4.4, 3.0, 18, 34, ridges=5, depth=0.08); tube(p, s["A"], [B, V(-13, 45, 50), C], 3.0, 2.0, 16, 26); ball(p, s["B"], B, 4.4, seg=20, ring=12); ball(p, s["G"], B + V(3.4, 0, 0), 2.0, seg=14, ring=9)
        dita = [(150, 38, 40), (142, 78, 4), (112, 100, -34), (76, 88, -62)]; punte = [V(-20, y * 0.98, z + 30) for y, _, z in ()] or [V(-22, 146, 66), V(-24, 138, 16), V(-22, 108, -28), V(-18, 66, -50), V(-8, 16, -34)]
        curve = [spline([C if j < 4 else A, (C if j < 4 else A) * 0.45 + P * 0.55 + V(-5, 4, 9 - 3 * j), P], 24) for j, P in enumerate(punte)]
        for j, q in enumerate(curve): tube(p, s["B"], list(q[::4]) + [q[-1]], 1.7 if j < 4 else 1.2, 0.25, 11, 30, ridges=8, depth=0.1)
        for j in range(4):
            a, b = curve[j], curve[j + 1]
            def fn(u, w, a=a, b=b): x = a[min(23, int(w * 23))] * (1 - (w * 23) % 1) + a[min(23, int(w * 23) + 1)] * ((w * 23) % 1); y = b[min(23, int(w * 23))] * (1 - (w * 23) % 1) + b[min(23, int(w * 23) + 1)] * ((w * 23) % 1); g = 4 * u * (1 - u); m = (x + y) / 2; Q = x * (1 - u) + y * u; return Q + (C * 0.6 - Q) * 0.16 * g * w ** 3 + V(-5 * g * w, 0, 0)
            telo(p, SB.CARNE, fn, 26, 34, 1.3, None)
            for z in range(3): u = 0.25 + 0.25 * z; tube(p, s["V"], [fn(u, w) + V(0.5, 0, 0) for w in (0.25, 0.45, 0.65, 0.82)], 0.32, 0.08, 5, 14)
        tube(p, s["C"], [C, C + V(4, 4, 9), C + V(8, 3, 14)], 1.6, 0.08, 10, 12)
    elif f == "R" and i == 2:      # le vene accese (busto)
        import umani_blender as UM
        b = SB.get("R_Busto").bvh(); rng = np.random.RandomState(8)
        for y in S:
            for j in range(11):
                a = V(14, y * 3, 38); z = 50 - j * 4.6; e = V(rng.uniform(2, 10), y * rng.uniform(13, 18), z); m = (a + e) / 2 + V(4, 0, rng.uniform(-4, 4)); Q = UM.sulla(b, [a, m, e], 0.7); tube(p, s["V"], Q, 0.75, 0.2, 8, 26); g = Q[len(Q) // 2]; tube(p, s["V"], UM.sulla(b, [g, g + V(0, y * 3, 5 * (-1) ** j), g + V(-2, y * 6, 8 * (-1) ** j)], 0.6), 0.45, 0.08, 6, 14)
            for j in range(5): P = UM.sulla(b, [V(-12, y * 6, 48 - j * 8)], 0.0)[0]; tube(p, s["C"], [P, P + V(-6, y * 2, 3), P + V(-11, y * 3, 9)], 1.9, 0.08, 11, 14); tube(p, s["G"], [P + V(-1, y, 1), P + V(-6, y * 2.6, 4)], 0.5, 0.1, 6, 8)
    elif f == "R":                 # il grande occhio sul petto
        o = V(17.0, 0, 36.5); ball(p, SB.CARNE, o - V(3.5, 0, 0), (5.5, 14.5, 10.5), seg=48, ring=26, disp=lambda u: 1 + 0.05 * math.sin(math.atan2(u[2], u[1]) * 14)); SB.occhio(p, o + V(1.0, 0, 0), (1, 0, 0), (0, 0, 1), 8.2, s["G"], SB.CARNE)
        for j in range(16): a = 2 * PI * j / 16; d = V(-0.35, math.cos(a), math.sin(a)); P = o + d * V(1, 13.5, 9.5); tube(p, s["B"] if j % 2 else SB.CARNE, [P, P + d * V(6, 6, 6) + V(1, 0, 0), P + d * V(14, 9, 10)], 1.8, 0.12, 11, 14); tube(p, s["V"], [P + V(1.4, 0, 0), P + d * V(5, 5, 5) + V(2, 0, 0)], 0.4, 0.08, 6, 8)
        for y in S: SB.occhio(p, V(13.5, y * 15.5, 45), (0.85, y * 0.5, 0.2), (0, 0, 1), 3.0, s["G"], SB.CARNE); SB.occhio(p, V(14.6, y * 9.5, 23), (1, y * 0.3, 0), (0, 0, 1), 2.4, s["G"], SB.CARNE)
    elif f == "O":                 # l'aureola: il sole d'oro dietro agli anelli (gli altri due segni usano ali e cerchio di sempre)
        for r, t in ((74, 1.5), (81, 1.0), (68, 0.7)): ring_tube(p, s["A"], np.array([V(-34, r * math.cos(a), r * math.sin(a)) for a in np.linspace(0, 2 * PI, 120, endpoint=False)]), t, 12)
        for j in range(36):
            a = 2 * PI * j / 36; d = V(0, math.cos(a), math.sin(a)); o = V(-34, 0, 0); L = 34 if j % 3 == 0 else 17; n = V(0, -math.sin(a), math.cos(a)); lama(p, s["A"] if j % 3 == 0 else s["B"], o + d * 80, d, n, L, 5.5 if j % 3 == 0 else 3.6, 1.6, s["G"] if j % 3 == 0 else None); ball(p, s["G"] if j % 2 else s["V"], o + d * 77.5 + V(0.8, 0, 0), 1.3, seg=12, ring=8)
            if j % 6 == 3: FE.occhio(p, o + d * 71 + V(1, 0, 0), V(1, 0, 0), n, 5.0)
    elif i == 1:                   # le falci da mantide (destra): origine alla spalla del cefalotorace
        K = V(14, 26, 30); L = V(46, 24, 52); tube(p, s["A"], [V(0, 0, 0), V(4, 14, 18), K], 4.6, 3.6, 20, 34, ridges=5, depth=0.08); ball(p, s["N"], K, 4.2, seg=18, ring=12); tube(p, s["B"], [K, V(30, 27, 48), L], 3.8, 2.8, 18, 26); ball(p, s["N"], L, 3.4, seg=16, ring=10)
        P = [L, L + V(16, -2, -4), L + V(28, -6, -22), L + V(30, -9, -46)]; Q = spline(P, 24); loft(p, s["K"], Q, [(max(0.1, 4.4 * (1 - t ** 2)), max(0.08, 1.3 * (1 - t))) for t in np.linspace(0, 1, 24)], (0.6, 0, -1), 16, 1.5)
        for j in range(9): q = Q[3 + j * 2]; tube(p, s["C"], [q + V(-2.5, 0, -1.5), q + V(-6, 0, -4.5)], 0.9, 0.06, 7, 5)
        for j in range(6): t = K * (0.3 + j * 0.12); tube(p, s["C"], [t, t + V(-3, 4, 4)], 0.8, 0.06, 7, 5)
    elif i == 2:                   # le mandibole (testa)
        for y in S:
            tube(p, s["B"], [V(17, y * 10, -3), V(27, y * 19, -5), V(41, y * 17, -8), V(51, y * 5, -11)], 5.2, 0.2, 20, 44, ridges=5, depth=0.07)
            for j in range(6): t = 0.32 + j * 0.105; q = spline([V(17, y * 10, -3), V(27, y * 19, -5), V(41, y * 17, -8), V(51, y * 5, -11)], 60)[int(t * 59)]; tube(p, s["C"], [q + V(-0.5, -y * 2, 0), q + V(0, -y * 6.5, -0.6)], 1.3, 0.07, 9, 7)
            tube(p, s["G"], [V(20, y * 14.6, 0.6), V(29, y * 21, -1.6), V(40, y * 18.4, -5)], 0.5, 0.15, 7, 20)
    else:                          # i bozzoli (addome)
        rng = np.random.RandomState(5); c, R = V(-27, 0, 11), rot(16)
        for j in range(15):
            a = rng.uniform(-60, 60); x = 0.55 - 0.095 * j; h = math.sqrt(1 - x * x); n = R @ V(x * 0.8, math.sin(math.radians(a)) * h, math.cos(math.radians(a)) * h); P = c + n * V(33, 28, 27) * 1.05; k = rng.uniform(4.2, 7.0); Q = np.stack([unit(np.cross(n, V(0.2, 1, 0.1))), unit(np.cross(n, np.cross(n, V(0.2, 1, 0.1)))), unit(n)], 1)
            if np.linalg.det(Q) < 0: Q[:, 0] *= -1
            ball(p, luce((0.45, 1.0, 0.18), 0.42), P + n * k * 0.6, (k * 0.86, k * 0.86, k * 1.25), Q, 22, 14)
            for t in range(6): b = t * 1.047; e = Q @ V(math.cos(b), math.sin(b), 0); tube(p, s["N"], [P + e * k * 0.95, P + e * k * 0.92 + n * k * 0.8, P + n * k * 1.8 + e * k * 0.3], 0.5, 0.16, 6, 10)
        for j in range(16): a, b = rng.uniform(-70, 70, 2); u = lambda a, x: c + R @ (V(x * 33, math.sin(math.radians(a)) * 28 * math.sqrt(1 - x * x), math.cos(math.radians(a)) * 27 * math.sqrt(1 - x * x)) * 1.12); x = rng.uniform(-0.8, 0.5); tube(p, SB.BOZZOLO, [u(a, x), u((a + b) / 2, x + 0.1) * 1.03, u(b, x + rng.uniform(-0.2, 0.2))], 0.25, 0.25, 5, 14)
    return p


# ---------------------------------------------------------------- IL VISORE DA PILOTA
VETRI = {1: (1.0, 0.50, 0.06), 2: (0.16, 0.62, 1.0), 3: (0.22, 1.0, 0.30), 4: (1.0, 0.09, 0.05)}


def Visore(f, i):
    p = Pezzo(); s = ST[f]; q = POSTI[f]; F, w = q["f"], q["w"]; k = w / 10.0; g = luce(VETRI[i], 0.55); o = F - V(w * 1.02, 0, 0); c, r = (q["c"], q["r"]) if f != "O" else (V(61, 0, 0), V(17.4, 14.8, 20))
    if f == "O": F, w, k = V(78.5, 0, 3), 13.0, 1.3; o = F - V(w * 1.02, 0, 0)   # davanti agli anelli, dove sta il volto d'oro
    def cinghia(m, z=0.0, h=1.6): shell(p, m, V(c[0], 0, F[2] + z), (r[0] * 1.07, r[1] * 1.08, r[2]), (66, 294), (-h * 4, h * 4), 0.6 * k, None, 0.3, 50, 6)
    if i == 1:
        cinghia(s["CU"]); shell(p, NERO, o, (w * 1.24, w * 1.16, w * 1.1), (-86, 86), (-19, 22), 1.0 * k, ACCIAIO, 0.4 * k, 54, 12); shell(p, g, o, (w * 1.36, w * 1.24, w * 1.12), (-76, 76), (-11, 15), 0.6 * k, FERRO, 0.3 * k, 60, 12)
    elif i == 2:
        bianco = G(Mat((0.62, 0.62, 0.60), 0.32, 0.15, edge=(0.8, 0.8, 0.8), var=0.12), "lamiera")
        shell(p, bianco, c, r * 1.13, (-180, 180), (24, 89), 1.0 * k, None, 0.4, 70, 22); shell(p, bianco, c, r * 1.13, (58, 302), (-34, 26), 1.0 * k, NERO, 0.6 * k, 54, 18); shell(p, g, c, r * V(1.24, 1.17, 1.12), (-64, 64), (-14, 32), 0.8 * k, NERO, 0.7 * k, 50, 20)
        for j, m in enumerate((SB.ROSSO, NERO)): shell(p, m, c, r * 1.17, (-5 + j * 0, 5) if j == 0 else (170, 190), (36, 86), 0.8 * k, None, 0.3, 8, 20)
        for y in S: a = V(c[0] - 1, y * r[1] * 1.10, F[2] - 1); cyl(p, NERO, a, a + V(0, y * 3.4, 0) * k, 4.8 * k, 4.2 * k, 28); cyl(p, bianco, a + V(0, y * 3.2, 0) * k, a + V(0, y * 4.2, 0) * k, 3.2 * k, 2.8 * k, 24)
        tube(p, NERO, [V(c[0], -r[1] * 1.2, F[2] - 3), V(F[0] - 2, -r[1] * 0.95, F[2] - 9 * k), V(F[0] + 1.5, -2 * k, F[2] - 10 * k)], 0.6 * k, 0.6 * k, 8, 20); ball(p, NERO, (F[0] + 1.6, -1.5 * k, F[2] - 10 * k), 1.5 * k, seg=14, ring=10)
    elif i == 3:
        cinghia(s["CU"], 0, 2.4)
        for y, z, R_ in (((-0.52, 0, 0.44), (0.52, 0, 0.44)) if f != "V" else ((-0.36, 0, 0.36), (0.36, 0, 0.36), (-0.95, -0.02, 0.27), (0.95, -0.02, 0.27))):
            d = unit(V(1, y * 0.55, 0)); a = F + V(-abs(y) * w * 0.42 - 1.0, y * w, z * w); cyl(p, s["CU"], a - d * 2.5 * k, a + d * 1.0 * k, R_ * w * 1.22, R_ * w * 1.14, 34); cyl(p, FE.ORO_S, a + d * 0.6 * k, a + d * 3.4 * k, R_ * w * 1.05, R_ * w * 0.98, 34); cyl(p, FE.ORO, a + d * 3.0 * k, a + d * 3.9 * k, R_ * w * 1.08, R_ * w * 1.02, 34); ball(p, g, a + d * 3.5 * k, V(0.9 * k, R_ * w * 0.86, R_ * w * 0.86), rot(0, math.degrees(math.atan2(d[1], d[0]))), 26, 12)
            for j in range(8): e = V(-d[1] * math.cos(j * 0.785), d[0] * math.cos(j * 0.785), math.sin(j * 0.785)); cyl(p, FERRO, a + d * 3.6 * k + e * R_ * w * 1.02, a + d * 4.3 * k + e * R_ * w * 1.02, 0.5 * k, 0.45 * k, 8)
        tube(p, FE.ORO_S, [F + V(0.8, -1.4 * k, 0), F + V(1.8, 0, 0.8 * k), F + V(0.8, 1.4 * k, 0)], 0.8 * k, 0.8 * k, 9, 10)
    else:
        cinghia(NERO, 1.5, 1.2); a = F + V(-0.5 * k, 0.46 * w, 0)
        for x, R_, m in ((0, 4.6, FERRO), (2.6, 4.0, ACCIAIO), (5.0, 3.5, FERRO), (7.0, 3.7, NERO)): cyl(p, m, a + V(x - 2, 0, 0) * k, a + V(x + 0.7, 0, 0) * k, R_ * k, R_ * k * 0.96, 34)
        ball(p, g, a + V(7.6, 0, 0) * k, (0.8 * k, 3.0 * k, 3.0 * k), seg=26, ring=12); box(p, FERRO, a + V(1, 5.4, 1) * k, (7 * k, 2.6 * k, 4.4 * k), bev=0.25); ball(p, g, a + V(4.6, 5.4, 1.2) * k, 0.7 * k, seg=10, ring=6)
        b = V(c[0] - 2, r[1] * 1.12, F[2] + 1); cyl(p, FERRO, b - V(0, 1, 0), b + V(0, 2.6 * k, 0), 3.0 * k, 2.7 * k, 22); tube(p, NERO, [b + V(0, 1.6 * k, 2), b + V(-3, 2.2 * k, 14 * k), b + V(-7, 2.4 * k, 26 * k)], 0.55 * k, 0.25 * k, 8, 24, ridges=8); ball(p, g, b + V(-7, 2.4 * k, 26.6 * k), 1.1 * k, seg=12, ring=8)
        tube(p, NERO, [a + V(0, 6, -1) * k, V(c[0] + 4, r[1] * 1.14, F[2] - 4 * k), b + V(0, 1, -2)], 0.7 * k, 0.7 * k, 8, 26, ridges=14)
    return p


# ---------------------------------------------------------------- LO ZAINO DELLA CLASSE (origine al centro della schiena, -X fuori)
def Classe(f, i):
    q = Pezzo(); s = ST[f]; bianco = G(Mat((0.66, 0.66, 0.63), 0.45, 0.1, edge=(0.8, 0.8, 0.8), var=0.12), "lamiera"); giallo = G(Mat((0.74, 0.44, 0.03), 0.45, 0.2, edge=(0.4, 0.36, 0.3), var=0.25), "lamiera"); grigio = G(Mat((0.13, 0.14, 0.155), 0.42, 0.7, edge=(0.4, 0.4, 0.42), var=0.25), "lamiera")
    rosso = Mat((0.62, 0.02, 0.02), 0.4, 0, var=0.1); az = luce((0.12, 0.42, 1.0), 0.8); ci = luce((0.10, 0.85, 1.0), 0.8); fuoco = luce((1.0, 0.42, 0.08), 0.9)
    box(q, s["B"], (-2, 0, 0), (4, 20, 26), bev=0.25)
    if i == 0:
        cuscino(q, grigio, (-7, 0, 1), (8, 19, 24), n=8)
        for j in range(3): cyl(q, NERO, (-10, -6 + j * 6, 8), (-12.4, -6 + j * 6, 8), 2.2, 2.0, 20); ball(q, ci, (-12.4, -6 + j * 6, 8), (0.6, 1.5, 1.5), seg=14, ring=8)
        for y in S: lama(q, ACCIAIO, (-8, y * 11.5, -14), (0, 0, 1), (0, y, 0), 30, 4.0, 0.9, ci); cyl(q, NERO, (-8, y * 11.5, -22), (-8, y * 11.5, -14), 1.3, 1.2, 12)
        for j in range(4): tube(q, s["CU"], [V(-11, -9, 2 - j * 4.4), V(-13, 0, 1 - j * 4.4), V(-11, 9, 2 - j * 4.4)], 0.8, 0.8, 8, 16)
    elif i == 1:
        cuscino(q, grigio, (-8, 0, 3), (10, 15, 24), n=8); ball(q, fuoco, (-13.2, 0, 5), (0.7, 2.6, 2.6), seg=18, ring=10); cyl(q, ACCIAIO, (-12, 0, 5), (-13.4, 0, 5), 3.8, 3.4, 26)
        for y in S:
            c = V(-11, y * 13, -2); ball(q, s["A"], c + V(0, 0, 13), (6.6, 6.4, 7.5), seg=28, ring=16); cyl(q, grigio, c - V(0, 0, 8), c + V(0, 0, 13), 6.4, 6.4, 32); cyl(q, NERO, c - V(0, 0, 17), c - V(0, 0, 8), 6.6, 4.6, 32); cyl(q, fuoco, c - V(0, 0, 17.6), c - V(0, 0, 15), 4.9, 4.4, 26)
            for z in (-6, 2, 10): cyl(q, ACCIAIO, c + V(0, 0, z - 0.7), c + V(0, 0, z + 0.7), 7.0, 7.0, 32)
            lama(q, s["A"], c + V(-3, y * 5, 6), (-0.3, y, 0.55), (0, 0, 1), 22, 9, 1.4, ACCIAIO); tube(q, NERO, [c + V(0, 0, 18), V(-9, y * 8, 23), V(-8, y * 4, 14)], 1.3, 1.3, 10, 30, ridges=16)
    elif i == 2:
        cuscino(q, bianco, (-9, 0, 0), (12, 25, 28), n=9)
        for a in ((2, 4.4, 14), (2, 14, 4.4)): box(q, rosso, (-15.2, 0, 2), (1.4, a[1], a[2]), bev=0.2)
        for y in S: cuscino(q, bianco, (-8, y * 15, -4), (9, 6, 17), n=6); [cyl(q, luce((0.2, 1.0, 0.55), 0.5), (-9 + j * 4 - 1.5, y * 18.6, -10), (-9 + j * 4 - 1.5, y * 18.6, 0), 1.3, 1.3, 14) or cyl(q, ACCIAIO, (-9 + j * 4 - 1.5, y * 18.6, 0), (-9 + j * 4 - 1.5, y * 18.6, 3), 0.9, 0.4, 10) for j in range(3)]
        tube(q, rosso, [V(-10, 8, 14), V(-14, 14, 20), V(-10, 18, 12), V(-9, 17, 5)], 0.9, 0.9, 9, 30); box(q, ACCIAIO, (-9, 0, 15.4), (3, 10, 2), bev=0.3)
    elif i == 3:
        cuscino(q, giallo, (-9, 0, -2), (12, 27, 24), n=9)
        for j in range(5): box(q, NERO, (-15.0, -11 + j * 5.5, -11), (1.0, 2.4, 6), rot(0, 0, 32), 0.2)
        box(q, ACCIAIO, (-15.2, 0, 4), (1.2, 7, 3.4), bev=0.3); tube(q, NERO, [V(-9, -7, 10), V(-9, -5, 15), V(-9, 5, 15), V(-9, 7, 10)], 1.3, 1.3, 10, 24)
        for y, L in ((-9.5, 34), (9.5, 26)): tube(q, ACCIAIO, [V(-7, y, 9), V(-7, y, 9 + L)], 0.7, 0.35, 9, 14, ridges=5); ball(q, fuoco, (-7, y, 10 + L), 1.1, seg=12, ring=8)
        q.join(SB.get("Chiave"), rot(90, 0, 0) @ rot(0, 0, 90), V(-10, -16.5, -14), 1.1); q.join(SB.get("Saldatore"), rot(90, 0, 0), V(-10, 16.5, -12), 0.8); cyl(q, NERO, (-9, -14, -13), (-9, 14, -13), 3.2, 3.2, 24); [ring_tube(q, giallo, np.array([V(-9 + 3.6 * math.cos(a), -9 + j * 3, -13 + 3.6 * math.sin(a)) for a in np.linspace(0, 2 * PI, 24, endpoint=False)]), 0.7, 7) for j in range(7)]
    elif i == 4:
        cyl(q, grigio, (-10, 0, -16), (-10, 0, 16), 8.4, 8.4, 40)
        for z in (-11, -2, 7): cyl(q, az, (-10, 0, z - 1.4), (-10, 0, z + 1.4), 8.9, 8.9, 40); cyl(q, ACCIAIO, (-10, 0, z + 2.2), (-10, 0, z + 3.8), 9.4, 9.4, 40)
        ball(q, s["A"], (-10, 0, 16), (8.6, 8.6, 5), seg=34, ring=14)
        for y in S:
            c = V(-8, y * 15.5, -4); cyl(q, NERO, c - V(0, 4, 0), c + V(0, 4, 0), 7.2, 7.2, 34); cyl(q, ACCIAIO, c + V(0, y * 3.6, 0), c + V(0, y * 4.8, 0), 4.0, 3.6, 26); [cyl(q, FE.ORO_S, c + V(5.2 * math.cos(j * 0.628), y * 4.4, 5.2 * math.sin(j * 0.628)), c + V(5.2 * math.cos(j * 0.628), y * 5.6, 5.2 * math.sin(j * 0.628)), 1.0, 0.8, 10) for j in range(10)]
            tube(q, FE.ORO_S, [c + V(2, 0, 7), c + V(9, y * 4, 10), c + V(15, y * 3, 0)], 1.7, 1.7, 9, 40, ridges=20, depth=0.35)
    else:
        cuscino(q, grigio, (-10, 0, 0), (15, 28, 30), n=9); ball(q, fuoco, (-17.6, 0, 0), (1.2, 6, 6), seg=30, ring=14); [box(q, NERO, (-18.4, 0, -4 + j * 4), (1.6, 13, 1.1), bev=0.2) for j in range(3)]; cyl(q, ACCIAIO, (-16, 0, 0), (-18, 0, 0), 7.6, 7.0, 36)
        for y in S:
            tube(q, grigio, [V(-9, y * 11, 12), V(-10, y * 18, 22), V(-6, y * 21, 29)], 4.0, 3.4, 16, 20, ridges=4); c = V(-2, y * 21, 32); cuscino(q, s["A"], c, (24, 11, 11), n=9)
            for a in range(4): d = V(0, math.cos(a * 1.571 + 0.785), math.sin(a * 1.571 + 0.785)) * 2.7; cyl(q, NERO, c + d + V(10, 0, 0), c + d + V(27, 0, 0), 1.9, 1.7, 18); cyl(q, fuoco, c + d + V(26.4, 0, 0), c + d + V(27.2, 0, 0), 1.2, 1.1, 12)
            cyl(q, ACCIAIO, c + V(15, 0, 0), c + V(17, 0, 0), 5.2, 5.2, 28); ball(q, rosso, c + V(12.2, 0, 6.6), 1.2, seg=12, ring=8)
            tube(q, NERO, [V(-15, y * 9, -8), V(-20, y * 14, 2), V(-14, y * 18, 18), c + V(-9, 0, -4)], 1.6, 1.6, 11, 44, ridges=24)
    return Pezzo().join(q, None, None, POSTI[f]["kd"])


# ---------------------------------------------------------------- IL VESTITO
def Veste(f, i):
    import umani_blender as UM
    p = Pezzo(); s = ST[f]; m = {1: tela((0.62, 0.17, 0.02), 0.8), 2: tela((0.52, 0.41, 0.25)), 3: tela((0.030, 0.026, 0.026), 0.62), 4: G(Mat((0.42, 0.012, 0.016), 0.42, 0.05, edge=(0.7, 0.10, 0.08), var=0.3), "stoffa")}[i]
    orl = {1: tela((0.72, 0.70, 0.62), 0.5), 2: tela((0.30, 0.20, 0.10)), 3: ACCIAIO, 4: s["V"]}[i]; lam = luce((1.0, 0.86, 0.55), 0.9)
    if f == "R":
        b = SB.get("R_Busto").bvh(); z0, z1, a0 = {1: (5, 48, 16), 2: (22, 52, -178), 3: (2, 49, 26), 4: (6, 50, 34)}[i]
        UM.piastra(p, m, b, (0, 0), (a0, 360 - a0) if a0 > 0 else (-178, 178), (z0, z1), 1.0, 0.9, orl, 0.5, nu=96, nv=34, morbida=0.8)
        def gonna(L, fl, az, z=4.0, n=9):
            def fn(u, w): a = math.radians(az + (360 - 2 * az) * u); rr = 1 + fl * w + 0.05 * math.sin(a * n) * (0.3 + w); return V(-1 + 15.5 * rr * math.cos(a), 18.2 * rr * math.sin(a), z - L * w + (2.5 * math.sin(a * 5 + 1) * w if i == 2 else 0))
            telo(p, m, fn, 110, 34, 0.8, orl, 0.5)
        if i == 1:
            for z in (14, 34): UM.piastra(p, orl, b, (0, 0), (a0 + 2, 358 - a0), (z, z + 2.6), 2.0, 0.4, None, nu=80, nv=4, morbida=0.8)
            for y in S: tube(p, SB.NERO, UM.sulla(b, [V(9, y * 13, 8), V(12, y * 11, 30), V(2, y * 13, 51), V(-10, y * 10, 40), V(-11, y * 7, 10)], 2.6), 1.1, 1.1, 9, 60); P = UM.sulla(b, [V(13, y * 11, 37)], 3.0)[0]; cyl(p, NERO, P - V(1.5, 0, 0), P + V(2.4, 0, 0), 2.7, 2.9, 24); ball(p, lam, P + V(2.4, 0, 0), (0.8, 2.3, 2.3), seg=18, ring=10); cuscino(p, m, UM.sulla(b, [V(11, y * 12, 16)], 3.0)[0], (4, 8, 9), rot(0, y * 34), n=6)
        elif i == 2:
            for j in range(5): tube(p, m, [V(9 * math.cos(a) * (1.35 + 0.1 * j), 11.5 * math.sin(a) * (1.25 + 0.06 * j), 57 - j * 2.6 - 3 * max(0, math.cos(a)) + math.sin(a * 3 + j)) for a in np.linspace(0, 2 * PI, 13)], 2.6, 2.6, 13, 80, ridges=0)
            gonna(34, 0.30, 20, 26); tube(p, m, [V(14, 6, 50), V(19, 9, 38), V(18, 10, 20), V(19, 11, 4)], 2.6, 3.6, 12, 30, ridges=6)
        elif i == 3:
            gonna(52, 0.42, 24)
            for y in S:
                def bav(u, w, y=y): return V(12.5 - 3 * w + 2.4 * math.sin(u * 3.1), y * (3.5 + 9 * u * (1 - 0.35 * w)), 28 + 24 * w)
                telo(p, m, bav, 14, 26, 0.9, orl, 0.45); [cyl(p, ACCIAIO, V(14.5, y * 6.5, 24 - j * 6), V(16.0, y * 6.5, 24 - j * 6), 1.1, 1.0, 14) for j in range(3)]
            def coll(u, w): a = math.radians(30 + 300 * u); return V(-1.5 + (10.5 + 3.5 * w) * math.cos(a), (11 + 4 * w) * math.sin(a), 50 + 11 * w - 3 * max(0, math.cos(a)) * w)
            telo(p, m, coll, 60, 14, 1.1, orl, 0.5); UM.piastra(p, SB.CUOIO, b, (0, 0), (-178, 178), (3.5, 8), 2.4, 1.0, None, nu=80, nv=6, morbida=0.8); box(p, ACCIAIO, (16.5, 0, 5.8), (1.6, 6.5, 5.5), bev=0.25)
        else:
            gonna(46, 0.55, 40, 4, 7)
            for y in S: tube(p, m, [V(10, y * 8, 50), V(15, y * 2, 34), V(13, -y * 9, 18), V(6, -y * 16, 8)], 2.8, 2.2, 14, 60, ridges=9, depth=0.1)
            for j in range(9):
                a = math.radians(44 + j * 34); P = UM.sulla(b, [V(20 * math.cos(a), 20 * math.sin(a), 48), V(19 * math.cos(a), 19 * math.sin(a), 28), V(18 * math.cos(a), 18 * math.sin(a), 7)], 2.3); tube(p, SB.BOZZOLO, P, 0.28, 0.28, 6, 40)
            for z in (12, 21, 30, 39): UM.piastra(p, SB.BOZZOLO, b, (0, 0), (40, 320), (z, z + 0.5), 2.2, 0.3, None, nu=90, nv=3, morbida=0.8, lo=lambda u: 1.6 * abs(math.sin(u * 13)), hi=lambda u: 1.6 * abs(math.sin(u * 13)))
    elif f == "V":
        # sulla groppa e sull'addome (origine: il corpo; l'addome attacca a -28, 0, 2)
        c1, r1 = V(1, 0, 1.5), V(31.2, 24.6, 17.6); c2, r2, R2 = V(-55, 0, 13), V(36.6, 31.6, 30.6), rot(16)
        def manto(mat, a, b_, phi, k=1.0, orlo=orl, onda=0.02, nu=80, nv=30, sp=0.8):
            def fn(u, w): t = math.radians(phi * (2 * u - 1)); x = a + (b_ - a) * w; h = math.sqrt(max(0.02, 1 - x * x)); z = k * (1 + onda * math.sin(u * 44) * abs(2 * u - 1)); return c2 + R2 @ V(x * r2[0] * k, math.sin(t) * r2[1] * h * z, math.cos(t) * r2[2] * h * z)
            telo(p, mat, fn, nu, nv, sp, orlo, 0.5)
        def groppa(mat, a, b_, phi, k=1.0, nu=70, nv=22):
            def fn(u, w): t = math.radians(phi * (2 * u - 1)); x = a + (b_ - a) * w; h = math.sqrt(max(0.02, 1 - x * x)); return c1 + V(x * r1[0] * k, math.sin(t) * r1[1] * h * k, math.cos(t) * r1[2] * h * k)
            telo(p, mat, fn, nu, nv, 0.8, orl, 0.45)
        if i == 1:
            groppa(m, 0.55, -0.75, 66); [manto(m, 0.55 - j * 0.5, 0.30 - j * 0.5, 104) for j in range(3)]; manto(orl, 0.8, -0.93, 7, 1.02)
            for j in range(3):
                for y in S: t = math.radians(y * 62); x = 0.42 - j * 0.5; h = math.sqrt(1 - x * x); P = c2 + R2 @ (V(x * r2[0], math.sin(t) * r2[1] * h, math.cos(t) * r2[2] * h) * 1.03); d = R2 @ unit(V(0.3, math.sin(t), math.cos(t))); cyl(p, NERO, P - d, P + d * 3, 3.0, 3.3, 24); ball(p, lam, P + d * 3, 2.6, seg=18, ring=10)
        elif i == 2:
            groppa(m, 0.70, -0.92, 98); manto(m, 0.90, -0.80, 118, 1.0, orl, 0.045); manto(tela((0.40, 0.27, 0.14)), 0.35, -0.25, 119, 1.05, orl, 0.03)
            for y in S: tube(p, m, [c2 + V(20, y * 20, 22), c2 + V(12, y * 34, 6), c2 + V(8, y * 36, -14), c2 + V(4, y * 35, -30)], 2.6, 3.4, 13, 34, ridges=7)
        elif i == 3:
            for j in range(5): manto(m, 0.88 - j * 0.35, 0.44 - j * 0.35, 84, 1.0 + 0.018 * (4 - j), orl, 0.0, 70, 12, 1.3)
            for j in range(3): groppa(m, 0.62 - j * 0.42, 0.14 - j * 0.42, 72, 1.0 + 0.03 * (2 - j), 60, 12)
            for j in range(5):
                for y in S:
                    for t in (30, 62): t = math.radians(y * t); x = 0.52 - j * 0.35; h = math.sqrt(1 - x * x); P = c2 + R2 @ (V(x * r2[0], math.sin(t) * r2[1] * h, math.cos(t) * r2[2] * h) * (1.04 + 0.018 * (4 - j))); d = R2 @ unit(V(x, math.sin(t), math.cos(t))); tube(p, ACCIAIO, [P, P + d * 4.5], 1.5, 0.08, 10, 6)
        else:
            groppa(m, 0.30, -0.60, 78); manto(m, 0.35, -0.55, 96, 1.0, orl, 0.03)
            for j in range(12): t = -100 + j * 18.2; P = [c2 + R2 @ (V(x * r2[0], math.sin(math.radians(t)) * r2[1] * math.sqrt(1 - x * x), math.cos(math.radians(t)) * r2[2] * math.sqrt(1 - x * x)) * 1.05) for x in np.linspace(0.93, -0.93, 11)]; tube(p, SB.BOZZOLO, P, 0.32, 0.32, 6, 40)
            for x in np.linspace(0.8, -0.85, 9): h = math.sqrt(1 - x * x); tube(p, SB.BOZZOLO, [c2 + R2 @ (V(x * r2[0] - 1.6 * abs(math.sin(math.radians(t * 9.9))), math.sin(math.radians(t)) * r2[1] * h, math.cos(math.radians(t)) * r2[2] * h) * 1.05) for t in np.linspace(-100, 100, 23)], 0.3, 0.3, 6, 80)
    else:
        # attorno agli anelli (origine: il centro). Aperto davanti
        def manto(mat, az, el, r, onda=0.03, strappi=0.0, nu=110, nv=40, orlo=orl):
            def fn(u, w): a = math.radians(az + (360 - 2 * az) * u); e = math.radians(el[0] + (el[1] - el[0]) * w); g = 1 + onda * math.sin(a * 13) * (1 - w) ; return V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)) * r * g + V(0, 0, -strappi * max(0, math.sin(a * 9)) * (1 - w) ** 6)
            telo(p, mat, fn, nu, nv, 0.9, orlo, 0.8)
        if i == 1:
            for j, z in enumerate((-32, 0, 32)): manto(m, 50, (z - 6, z + 6), 71, 0, 0, 110, 9)
            manto(orl, 52, (-1.4, 1.4), 72.6, 0, 0, 110, 4, None)
            for y in S:
                manto2 = [V(math.cos(math.radians(e)) * math.cos(math.radians(y * 100)), math.cos(math.radians(e)) * math.sin(math.radians(y * 100)), math.sin(math.radians(e))) * 72.5 for e in range(-60, 61, 10)]; tube(p, NERO, manto2, 1.8, 1.8, 10, 60)
                for z in (-32, 0, 32): a, e = math.radians(y * 56), math.radians(z); d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)); cyl(p, NERO, d * 70, d * 77, 5.0, 5.4, 28); ball(p, lam, d * 77, 4.4, seg=22, ring=12)
        elif i == 2:
            manto(m, 62, (-78, 8), 72, 0.05, 14); manto(tela((0.40, 0.27, 0.14)), 66, (-4, 26), 74, 0.03)
            for y in S: tube(p, m, [V(34, y * 62, 6), V(40, y * 64, -20), V(34, y * 62, -52), V(38, y * 58, -86)], 4.5, 6.5, 15, 40, ridges=8)
        elif i == 3:
            for j in range(5): manto(m, 58 + j * 4, (-62 + j * 24, -34 + j * 24), 71 + j * 1.4, 0, 0, 100, 14)
            for j in range(5):
                for a in range(70, 300, 32): e = math.radians(-46 + j * 24); q = math.radians(a); d = V(math.cos(e) * math.cos(q), math.cos(e) * math.sin(q), math.sin(e)); tube(p, ACCIAIO, [d * (72 + j * 1.4), d * (82 + j * 1.4)], 2.2, 0.1, 11, 7)
        else:
            manto(m, 96, (-80, 30), 72, 0.05, 8)
            for j in range(18): a = math.radians(48 + j * 15.5); tube(p, SB.BOZZOLO, [V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)) * 74.5 for e in np.linspace(-1.25, 1.25, 11)], 0.45, 0.45, 6, 40)
            for e in np.linspace(-1.05, 1.05, 8): tube(p, SB.BOZZOLO, [V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e) - 0.03 * abs(math.sin((a - 0.8378) * 11.6))) * 74.5 for a in np.linspace(0.8378, 2 * PI - 0.8378, 61)], 0.42, 0.42, 6, 120)
    return p


# ---------------------------------------------------------------- LE DECORAZIONI DEL GRADO (stessa origine della Veste)
# Stanno dove si vedono: davanti alle spalle (R), appese alle spalline (O), sulla fronte dell'addome (V). Il petto e' coperto dalle braccia.
def Grado(f, i):
    p = Pezzo(); s = ST[f]; ORO, ARG = FE.ORO, Mat((0.70, 0.71, 0.74), 0.28, 1.0, edge=(0.95, 0.95, 1.0), var=0.25); nastro = {"R": tela((0.42, 0.012, 0.016)), "O": tela((0.80, 0.74, 0.62)), "V": tela((0.45, 0.06, 0.03))}[f]; riga = tela((0.75, 0.50, 0.08))
    c2, r2, R2 = V(-55, 0, 13), V(36.6, 31.6, 30.6), rot(16)
    def addome(t, x):   # l'addome del ragno: t gradi di lato, x da 1 (davanti) a -1
        h = math.sqrt(1 - x * x); t = math.radians(t); q = V(x, math.sin(t) * h, math.cos(t) * h); return c2 + R2 @ (q * r2) * 1.03, unit(R2 @ (q / r2))
    if f == "R":
        k, su, spalla, testa, dorso = 1.0, V(0, 0, 1), V(-2.2, 23, 60), V(-1, 0, 108), V(-21, 0, 52)
        def posto(y, a, z): n = unit(V(1, y * 0.35, 0.12)); return V(11.5 - abs(a) * 0.12, y * (24 + a), 50 + z), n
    elif f == "O":
        k, su, spalla, testa, dorso = 2.1, V(0, 0, 1), V(-6, 70, 40), V(0, 0, 92), V(-50, 0, 34)
        def posto(y, a, z): return V(8, y * (70 + a * 2.1), 32 + z * 2.1), V(1, 0, 0)
    else:
        k, su, spalla, testa, dorso = 1.9, V(0, 0, 1), addome(74, 0.30)[0], V(28, 0, 34), addome(0, 0.25)[0]
        def posto(y, a, z): return addome(y * (31 + a * 3.0), min(0.86, 0.66 - z * 0.035))
    def base(n): u = unit(su - np.dot(su, n) * n); return np.stack([n, np.cross(u, n), u], 1)
    def stella(c, R, r, m, punte=8):
        for j in range(punte):
            a = 2 * PI * j / punte; d = R @ V(0, math.sin(a), math.cos(a)); L = r * (1.0 if j % 2 == 0 else 0.68); loft(p, m, [c, c + d * L * 0.45, c + d * L], [(r * 0.20, r * 0.09), (r * 0.15, r * 0.07), (r * 0.01, r * 0.01)], R @ V(1, 0, 0), 8, 1.2)
        ball(p, s["G"], c + R @ V(r * 0.10, 0, 0), (r * 0.14, r * 0.30, r * 0.30), R, 16, 8)
    def medaglia(y, a, m, r=2.6, punte=8, z=-2.0):
        P, n = posto(y, a, z); R = base(n); L = 5.4 * k; w = r * 1.5
        box(p, m, P + R @ V(0.4 * k, 0, 0.3 * k), (0.9 * k, (w + 0.8) * k, 1.0 * k), R, 0.2)
        for j, mt in enumerate((nastro, riga, nastro)): box(p, mt, P + R @ V(0.35 * k, (j - 1) * w / 3 * k, -L * 0.45), (0.4 * k, w / 3 * k, L * 0.9), R, 0.12)
        C = P + R @ V(0.9 * k, 0, -L - r * k * 0.7); cyl(p, m, C - n * 0.5 * k, C + n * 0.3 * k, r * k * 0.74, r * k * 0.68, 26); stella(C + n * 0.35 * k, R, r * k, m, punte)
    def gradi(n_, m):   # la targa coi galloni a V, una per parte
        for y in S:
            P, n = posto(y, 0, 3.0); R = base(n); H = 3.0 + n_ * 2.2
            box(p, s["B"], P + R @ V(0.1 * k, 0, 0), (0.9 * k, 8.4 * k, H * k), R, 0.25); box(p, m, P + R @ V(0, 0, 0), (0.7 * k, 9.3 * k, (H + 0.9) * k), R, 0.25)
            for j in range(n_):
                h = (n_ - 1) * 1.1 - j * 2.2
                for q in S: tube(p, m, [P + R @ V(0.8 * k, 0, (h - 0.9) * k), P + R @ V(0.8 * k, q * 3.4 * k, (h + 0.9) * k)], 0.62 * k, 0.55 * k, 8, 6)
    def spalline(frange):
        for y in S:
            if f == "V": c, n = addome(y * 74, 0.30); R = base(n)
            else: c = V(spalla[0], spalla[1] * y, spalla[2]); R = np.stack([V(0, 0, 1), V(0, y, 0), V(-y, 0, 0)], 1)
            w = 6.6 * k; U = R[:, 0]
            for j in range(3): cyl(p, (ORO, s["B"], ORO)[j], c + U * (0.9 * j - 0.6) * k, c + U * (0.9 * j + 0.3) * k, w * (1.15 - 0.16 * j), w * (1.08 - 0.16 * j), 30)
            stella(c + U * 2.5 * k, R, 4.4 * k, ARG)
            if frange:
                for j in range(30):
                    a = 2 * PI * j / 30; d = R @ V(0, math.cos(a), math.sin(a)); q = c - U * 0.4 * k + d * w * 1.08; g = V(0, 0, -1) if f != "V" else unit(V(0, 0, -0.6) - U * 0.5); tube(p, ORO, [q, q + d * 0.9 * k + g * 1.6 * k, q + d * 0.8 * k + g * 6.0 * k], 0.5 * k, 0.42 * k, 7, 9, ridges=5)
    def cordoni():      # due festoni da una spalla all'altra
        for j in range(3):
            if f == "V": P = [addome(t, 0.72 + 0.045 * j + 0.10 * math.cos(math.radians(t * 1.6)))[0] + addome(t, 0.8)[1] * 0.8 for t in np.linspace(-56, 56, 21)]
            else:
                w, x0, x1, z0, z1 = (22, 10, 19.5, 56, 31) if f == "R" else (68, 4, 46, 34, -66); P = [V(x0 + (x1 - x0) * (1 - u * u), u * w, z0 + (z1 - z0 - j * 4.0 * k) * (1 - u * u)) for u in np.linspace(-1, 1, 21)]
            tube(p, ORO if j != 1 else nastro, P, 0.75 * k, 0.75 * k, 9, 110, ridges=60, depth=0.35)
        C = P[10] + V(0.6, 0, -0.4) * k
        for j in S: tube(p, ORO, [C, C + V(0.4, j * 1.1, -3.4) * k], 0.5 * k, 0.5 * k, 8, 20, ridges=9); cyl(p, ORO, C + V(0.4, j * 1.1, -3.4) * k, C + V(0.4, j * 1.2, -7.0) * k, 0.95 * k, 0.2 * k, 12)
    def raggiera():
        for y in S:
            for j in range(4):
                a = math.radians(34 + j * 17); d = V(-0.28, math.cos(a) * y, math.sin(a)); c = dorso + V(-1.5 * k, y * 4 * k, 0); lama(p, ARG, c + d * 5 * k, d, (0, -y * math.sin(a), math.cos(a)), (38 + j * 6) * (1.0 if f == "R" else 0.8) * k, 6.0 * k, 1.1 * k, s["G"]); cyl(p, ORO, c + d * 2 * k, c + d * 8 * k, 1.9 * k, 1.5 * k, 14)
        emblema(p, f, dorso + V(-3.5 * k, 0, 1 * k), (-1, 0, 0), (0, 0, 1), 6.5 * k)
    def corona():
        r = {"R": 17.0, "O": 27.0, "V": 19.0}[f]; g = min(k, 1.5)
        for q, m, w, h in ((1.0, ORO, 1.1, 0), (0.92, s["G"], 0.5, 0.3), (1.0, ARG, 0.6, 3.2 * g)): ring_tube(p, m, np.array([testa + V(r * q * math.cos(a), r * q * math.sin(a), h) for a in np.linspace(0, 2 * PI, 72, endpoint=False)]), w * g, 10)
        for j in range(12):
            a = 2 * PI * j / 12; d = V(math.cos(a), math.sin(a), 0); L = (17 if j % 3 == 0 else 9.5) * g; lama(p, ORO if j % 3 == 0 else ARG, testa + d * r, unit(d * 0.4 + V(0, 0, 1)), (-math.sin(a), math.cos(a), 0), L, 4.6 * g, 1.1 * g); ball(p, s["G"], testa + d * (r + 1.1 * g) + V(0, 0, 1.6 * g), 1.3 * g, seg=12, ring=8)
    if f == "O" and i < 5:      # i ganci: le medaglie dell'angelo non galleggiano, pendono da una barra che esce dall'attacco delle ali
        for y in S: tube(p, ORO, [V(-34, y * 30, 34), V(-14, y * 52, 44), V(6, y * 60, 44), V(6, y * 82, 44)], 2.0, 1.6, 10, 30, ridges=12)
    if i == 1: gradi(1, ARG)
    elif i == 2: gradi(2, ARG); medaglia(1, 0, FE.ORO_S)
    elif i == 3: gradi(3, ORO); medaglia(1, 0, ORO); medaglia(-1, 0, ARG)
    elif i == 4: gradi(2, ORO); cordoni()
    elif i == 5: spalline(True); [medaglia(y, 0, m) for y, m in ((1, ORO), (-1, ARG))]
    elif i == 6: spalline(True); cordoni(); [medaglia(y, 0, ORO, 3.4, 12) for y in S]
    elif i == 7: spalline(True); [medaglia(y, 0, ORO, 3.4, 12) for y in S]; raggiera()
    else: spalline(True); cordoni(); [medaglia(y, 0, ORO, 3.4, 12) for y in S]; raggiera(); corona()
    return p


QUANTI = {"Testa": (1, 5), "Spalla": (1, 3), "Dorso": (1, 4), "Segno": (1, 3), "Visore": (1, 4), "Classe": (0, 5), "Veste": (1, 4), "Grado": (1, 8)}


def nomi(f): return ["PG_%s_%s%d" % (f, t, i) for t, (a, b) in QUANTI.items() for i in range(a, b + 1) if not (f == "O" and t == "Segno" and i > 1)]


def fai(n):
    _, f, t = n.split("_"); return globals()[t[:-1]](f, int(t[-1]))


_o = {}


def oggetto(n):
    if n not in _o:
        p = fai(n); big = p.pos().max(0) - p.pos().min(0); DT.dettaglia(p, max(0.8, big.max() / 60), 60000, 0.8); finish(p, 3 if os.environ.get("EYE_BOZZA") else 10)
        o = to_object(p, "SM_" + n); a = SB.decima(o, 20000); print("MODELLO %-16s %6d triangoli, misure %s" % (n, a, np.round(big)), flush=True); o.data.materials.append(preview_material()); o.hide_render = True; _o[n] = o; SB._obj[n] = o
    return _o[n]


def addosso(f, x, y, yaw, scelte):
    """Il corpo della fazione coi pezzi scelti: {parte: numero}. Le posizioni sono quelle di Net/EyeLook.cpp."""
    SB.monta({"R": "R", "O": "O", "V": "V"}[f], x, y, 0.0, ali=scelte.get("Segno") != 1 or f != "R", yaw=yaw); RY = rot(0, yaw)
    def M(n, at, R=None, s=1.0):
        oggetto(n); R = np.eye(3) if R is None else R; SB.metti(n, RY @ V(*at) + V(x, y, 0), RY @ R, s)
    sp = np.diag([1.0, -1.0, 1.0])
    for t, i in scelte.items():
        n = "PG_%s_%s%d" % (f, t, i)
        if f == "R":
            at = {"Testa": (-1.3, 0, 154.8), "Visore": (-1.3, 0, 154.8), "Dorso": (-21, 0, 143), "Classe": (-23, 0, 122), "Veste": (0, 0, 96), "Grado": (0, 0, 96), "Segno": (-19, 9, 146) if i == 1 else (0, 0, 96)}.get(t)
            if t == "Spalla": M(n, (-2.2, 20.3, 146.1)); M(n, (-2.2, -20.3, 146.1), sp)
            else:
                M(n, at)
                if t == "Segno" and i == 1: M(n, (-19, -9, 146), sp)
        elif f == "O":
            c = V(0, 0, 118); at = {"Dorso": (-44, 0, 12), "Classe": (-40, 0, -44)}.get(t, (0, 0, 0))
            if t == "Spalla": M(n, c + V(-6, 62, 30)); M(n, c + V(-6, -62, 30), sp)
            else: M(n, c + V(*at))
        else:
            at = {"Testa": (22, 0, 80), "Visore": (22, 0, 80), "Veste": (0, 0, 78), "Grado": (0, 0, 78)}.get(t)
            if t == "Spalla": M(n, (10, 17, 86)); M(n, (10, -17, 86), sp)
            elif t == "Dorso": M(n, (-28, 0, 80) if i == 1 else (-52, 0, 118))
            elif t == "Classe": M(n, (-20, 0, 98), rot(-90) if False else rot(-70))
            elif t == "Segno": M(n, {1: (8, 14, 90), 2: (22, 0, 80), 3: (-28, 0, 80)}[i]); (M(n, (8, -14, 90), sp) if i == 1 else None)
            else: M(n, at)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart, F = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V"]
    clear(); SB._cat = SB.famiglie(); os.makedirs(cart, exist_ok=True)
    if modo == "fbx": export_fbx([oggetto(n) for f in F for n in nomi(f) if os.environ.get("EYE_PEZZO", "") in n], cart); return
    for f in F:
        C = [dict(Testa=1, Spalla=1, Dorso=1, Classe=1), dict(Testa=2, Spalla=2, Dorso=2, Veste=1), dict(Testa=3, Spalla=3, Dorso=3, Veste=2), dict(Testa=4, Dorso=4, Veste=3, Segno=3 if f != "O" else 1), dict(Testa=5, Spalla=1, Veste=4, Segno=1), dict(Visore=2, Classe=5, Segno=2 if f != "O" else 1), dict(Visore=3, Classe=2, Spalla=2), dict(Visore=1, Classe=3), dict(Visore=4, Classe=4)]
        if os.environ.get("EYE_GRADI"): C = [dict(Grado=int(j)) for j in os.environ["EYE_GRADI"]]
        if f == "R": SB.SOLO_R = True
        for g, yaws in (("davanti", 14), ("dietro", 160)):
            SB.pulisci(); d = {"R": 150, "O": 300, "V": 260}[f] * (1.45 if os.environ.get("EYE_GRADI") and f == "R" else 1)
            for j, sc in enumerate(C): addosso(f, 0 if j < 5 else -d * 1.1, (j % 5 - (2 if j < 5 else 1.5)) * d, yaws, {k: v for k, v in sc.items()})
            bpy.ops.mesh.primitive_plane_add(size=60, location=(0, 0, 0)); photo(os.path.join(cart, "aspetto_%s_%s.png" % (f, g)), (-d * 0.4, 0, 120 if f != "V" else 80), d * 5.6, yaw=0, pitch=13, size=(1900, 1000), lens=42)


if __name__ == "__main__": main()

# EYE IN THE SKY - (Claude di Simo) I TRENTA PEZZI DEI FEDELI per l'editor (disegni approvati da Simo il 28/12/2026): vedi pezzi_blender.py.
from mathutils import Vector
from modelli_lib import *
import classi_fedeli_blender as FD
from classi_fedeli_blender import ORO, BENDA
from statua_blender import MARMO, MARMO_D, LUCE
from pezzi_seguaci import anello, corona

SY = (-1, 1)
VETRI = [Mat((0.07, 0.20, 0.45), 0.2, glow=0.18), Mat((0.45, 0.05, 0.05), 0.2, glow=0.18), Mat((0.08, 0.34, 0.18), 0.2, glow=0.18), Mat((0.50, 0.32, 0.06), 0.2, glow=0.18)]
CERA = Mat((0.66, 0.58, 0.42), 0.45, edge=(0.8, 0.74, 0.6), glow=0.04); FIAMMA = Mat((1.0, 0.70, 0.26), 0.3, glow=0.9, var=0.1)
STOFFA = Mat((0.62, 0.59, 0.52), 0.85, edge=(0.78, 0.75, 0.68), var=0.22, groove=0.7); PORPORA = Mat((0.24, 0.025, 0.05), 0.8, edge=(0.40, 0.08, 0.10), var=0.3, groove=0.7)
BUIO = Mat((0.012, 0.011, 0.012), 0.8, var=0)
C0 = V(0, 0, 13)


def g2(u, y, z, a, b): return math.exp(-((u[1] - y) / a) ** 2 - ((u[2] - z) / b) ** 2) if u[0] > 0 else 0.0


def viso(u, s=1.0):
    """Quanto gonfia la pietra in quella direzione: naso, orbite, sopracciglia, labbra, mento."""
    g = lambda *a: g2(u, *a)
    return 1 + s * (0.17 * g(0, -0.06, 0.085, 0.24) + 0.09 * g(0, -0.24, 0.13, 0.07) - 0.12 * (g(0.34, 0.10, 0.17, 0.10) + g(-0.34, 0.10, 0.17, 0.10)) + 0.055 * (g(0.34, 0.09, 0.11, 0.055) + g(-0.34, 0.09, 0.11, 0.055)) + 0.05 * (g(0.32, 0.27, 0.24, 0.06) + g(-0.32, 0.27, 0.24, 0.06))
                    + 0.03 * (g(0.48, -0.22, 0.2, 0.18) + g(-0.48, -0.22, 0.2, 0.18)) + 0.065 * g(0, -0.49, 0.21, 0.045) + 0.055 * g(0, -0.60, 0.17, 0.045) - 0.05 * g(0, -0.545, 0.22, 0.02) + 0.07 * g(0, -0.80, 0.20, 0.11))


def volto(p, c=C0, r=(11.6, 9.6, 13.2), R=None, mat=MARMO, s=1.0): return ball(p, mat, c, r, R, 58, 44, lambda u: viso(u, s))
def aderisci(b, pts, n=40, fuori=0.15):
    """Una linea disegnata sulla pietra: ogni punto cade sulla superficie, visto dal centro della testa."""
    out = []
    for q in spline([V(*x) for x in pts], n):
        d = unit(q - C0); h = b.ray_cast(Vector(C0 + d * 40), Vector(-d), 60); out.append(V(*h[0]) + d * fuori if h[0] is not None else q)
    return out


def collo(p, z=-6): cyl(p, MARMO, (-1, 0, z), (-0.5, 0, 5), 6.2, 5.6, 26); anello(p, ORO, (-1, 0, z + 1.2), 6.8, (0, 0, 1), 0.9)
def chioma(p, seme=1):
    rg = np.random.RandomState(seme)
    for k in range(26): a = rg.uniform(70, 290); e = rg.uniform(10, 80); d = V(math.cos(math.radians(a)) * math.cos(math.radians(e)), math.sin(math.radians(a)) * math.cos(math.radians(e)), math.sin(math.radians(e))); o = C0 + d * V(11.6, 9.8, 13.2); o2 = o + V(d[0] * 2.5, d[1] * 2.5, -6); tube(p, MARMO, [C0 + V(-1, 0, 13), o * 0.98, o2], 1.7, 0.7, 7, 14)
def candela(p, c, h, r=1.5): c = V(*c); loft(p, CERA, [c, c + V(0, 0, h * 0.9), c + V(0.2, 0, h)], [(r, r), (r * 0.92, r * 0.92), (r * 0.6, r * 0.6)], (1, 0, 0), 12); [tube(p, CERA, [c + V(math.cos(a) * r, math.sin(a) * r, h * 0.9), c + V(math.cos(a) * r * 1.15, math.sin(a) * r * 1.15, h * (0.35 + 0.1 * k))], 0.4, 0.55, 6, 6) for k, a in enumerate((0.4, 2.3, 4.4))]; ball(p, FIAMMA, c + V(0, 0, h + 1.9), (0.75, 0.75, 1.9), seg=10, ring=10)
def ala(p, o, s, L, pitch=0.0, n=9, giu=0.55, dietro=0.35, seme=0, w=3.2):
    """Un'ala di marmo: l'osso d'oro in alto e tre file di penne. s = lato."""
    o = V(*o); B = spline([o, o + V(-dietro * L * 0.35, s * L * 0.38, L * (0.26 + pitch)), o + V(-dietro * L, s * L, L * (0.12 + pitch * 1.6))], 24); tube(p, ORO, B, w * 0.42, w * 0.16, 9, 24)
    for f, (k0, m) in enumerate(((1.0, n), (0.66, n), (0.38, n - 1))):
        for i in range(m): t = (i + 0.7) / m; q = B[int(t * 23)]; d = unit(V(-0.10, s * (0.10 + 0.85 * t), -1.0 + 0.55 * t)); LL = L * giu * (0.62 + 0.55 * math.sin(t * 2.3)) * k0; e = V(-0.9 * (2 - f) + 0.6, 0, 0); FD.piuma(p, q + e, q + e + d * LL, w * (1.0 if f == 0 else 0.85), unit(V(-1, s * -0.15, 0.1)), seme + f * 20 + i)


# ---------------------------------------------------------------- teste
def t_crepato():
    p = Pezzo(); collo(p); volto(p); b = p.bvh(); chioma(p)
    for P in ([(9.4, -3.4, 24), (10.8, -1.8, 19), (11.4, -3.6, 14), (10.6, -5.4, 9), (8.6, -6.2, 3)], [(11.4, -3.6, 14), (8.4, -7.6, 15), (4, -10.0, 13)], [(10.8, -1.8, 19), (11.2, 2.6, 21), (8.8, 5.6, 23)], [(10.6, -5.4, 9), (12.4, -1.5, 7.2), (11.4, 2.6, 3.6)]): tube(p, ORO, aderisci(b, P), 0.62, 0.30, 7, 40); tube(p, LUCE, aderisci(b, P, 40, 0.62), 0.26, 0.12, 6, 40)
    return p


def t_mitra():
    p = Pezzo(); collo(p); volto(p); cyl(p, ORO, (-0.5, 0, 18.5), (-0.5, 0, 22.5), 12.2, 12.4, 36)
    for s, x in ((1, 0), (-1, 0)):
        def fn(u, w, s=s): a = math.radians(-88 + 176 * u); h = 22 + (30 - 15 * abs(2 * u - 1) ** 1.5) * w; r = 12.2 * (1 - 0.16 * w * w); return V(-0.5 + s * r * math.cos(a) * (1 - 0.30 * w), s * r * math.sin(a) * (1 - 0.1 * w), h), unit(V(s * math.cos(a), s * math.sin(a), 0.25))
        grid_plate(p, MARMO, fn, 26, 16, 1.1, ORO, 0.7)
        for w in np.linspace(0.12, 0.86, 9): q, n = fn(0.5, w); cuscino(p, ORO, q + n * 1.1, (0.8, 1.9, 2.6))
        q, n = fn(0.5, 0.52); [cuscino(p, ORO, q + n * 1.3 + V(0, y, 0), (0.8, 3.0, 1.8)) for y in (-3, 3)]; ball(p, VETRI[1], q + n * 1.8, (1.0, 1.7, 1.7), seg=14, ring=10)
    for q, d in corona((-0.5, 0, 20.5), 12.4, (0, 0, 1), 12): ball(p, VETRI[0], q + d * 0.3, 1.0, seg=10, ring=8)
    for s in SY: lo = lambda u, w, s=s: (V(-12.4 - 1.2 * math.sin(w * 3), s * 4.4 + (u - 0.5) * 4.6, 19 - 22 * w), V(-1, 0, 0)); grid_plate(p, STOFFA, lo, 6, 16, 0.6, ORO, 0.4)
    return p


def t_candele():
    p = Pezzo(); collo(p); volto(p); cyl(p, ORO, (0, 0, 21.5), (0, 0, 24.5), 11.4, 12.4, 34); cyl(p, ORO, (0, 0, 24.2), (0, 0, 25.4), 13.0, None, 34)
    for i, (q, d) in enumerate(corona((0, 0, 25), 10.2, (0, 0, 1), 11)): candela(p, q, (7, 11, 5, 13, 8)[i % 5], 1.5)
    for i, (q, d) in enumerate(corona((0, 0, 25), 5.0, (0, 0, 1), 5)): candela(p, q, (16, 11, 14, 19, 12)[i], 1.8)
    for y, h in ((-5, 8), (-2, 12), (3.6, 9), (6.4, 13), (-7.6, 15)): x = 11.6 * math.sqrt(max(0.05, 1 - (y / 10.2) ** 2)); tube(p, CERA, [(x + 0.7, y, 23), (x + 0.9, y, 23 - h * 0.5), (x + 0.5, y * 1.02, 23 - h)], 0.9, 1.0, 8, 12); ball(p, CERA, (x + 0.5, y * 1.02, 23 - h), 1.15, seg=8, ring=8)
    return p


def t_velo():
    p = Pezzo(); collo(p); volto(p, mat=MARMO, s=1.1)
    def fn(u, w):
        a = math.radians(-180 + 360 * u); e = 90 - 100 * min(1, w * 1.7); el = math.radians(max(e, -10)); d = V(math.cos(el) * math.cos(a), math.cos(el) * math.sin(a), math.sin(el)); fr = max(0.0, 1 - abs(((math.degrees(a) + 180) % 360) - 180) / 70); r = V(13.6, 11.6, 14.6) * (1 + 0.03 * math.sin(a * 9 + w * 4) * min(1, w * 2)); v = max(0.0, w * 1.7 - 1) / 0.7
        q = C0 + d * r; q[2] -= v * (13 - 8 * fr); k = 1 + 0.05 * math.sin(a * 11) * v; q[0] *= k; q[1] *= k; return q, unit(d * V(1, 1, 0.6) + V(1e-3, 0, 0))
    grid_plate(p, Mat((0.66, 0.655, 0.62), 0.5, edge=(0.84, 0.83, 0.8), var=0.12, groove=0.9), fn, 84, 40, 0.7)
    anello(p, ORO, (0, 0, 20.5), 13.2, (0.10, 0, 1), 0.8, 8, 44)
    for q, d in corona((0, 0, 20.5), 13.4, (0.10, 0, 1), 9): ball(p, ORO, q + d * 0.6, 1.0, seg=10, ring=8)
    return p


def t_alato():
    p = Pezzo(); collo(p); volto(p); shell(p, ORO, C0, (13.2, 11.4, 14.8), (62, 298), (-22, 90), 1.2, ORO, 0.6, 34, 18); shell(p, ORO, C0, (13.2, 11.4, 14.8), (-62, 62), (34, 90), 1.2, ORO, 0.6, 20, 9)
    tube(p, ORO, [(13.6, 0, 27), (14.2, 0, 20), (14.0, 0, 14)], 1.2, 0.6, 8, 14); tube(p, MARMO, [(13, 0, 25), (6, 0, 32), (-6, 0, 33), (-15, 0, 24)], 1.8, 1.2, 10, 24)
    for s in SY:
        for f in range(2):
            for i in range(6 - f): a = V(-1 - 1.4 * i, s * (12.2 + 1.0 * f), 15 + 1.6 * i - f); d = unit(V(-0.75 - 0.05 * i, s * 0.42, 0.42 + 0.17 * i)); FD.piuma(p, a, a + d * (15 + 2.4 * i) * (1 - 0.35 * f), 2.5, unit(V(0.1, s, 0.1)), 31 + i + 10 * f)
        ball(p, ORO, (0.5, s * 11.9, 15), (3.8, 1.7, 3.8), seg=18, ring=12)
    return p


def t_aquila():
    p = Pezzo(); collo(p); ball(p, MARMO, (0, 0, 14), (12.2, 9.8, 11.6), None, 34, 24, lambda u: 1 + 0.05 * (g2(u, 0.4, 0.45, 0.4, 0.09) + g2(u, -0.4, 0.45, 0.4, 0.09)) - 0.05 * (g2(u, 0.5, 0.2, 0.16, 0.14) + g2(u, -0.5, 0.2, 0.16, 0.14)))
    loft(p, ORO, spline([V(8.5, 0, 14), V(15, 0, 14.6), V(20.5, 0, 11.4), V(21.4, 0, 5.6)], 24), np.stack([np.interp(np.linspace(0, 1, 24), [0, 0.5, 1], [4.8, 3.6, 0.15]), np.interp(np.linspace(0, 1, 24), [0, 0.5, 1], [4.2, 2.5, 0.12])], 1), (0, 0, 1), 18); loft(p, ORO, [V(9, 0, 9), V(13.5, 0, 8.2), V(16.6, 0, 7.4)], [(1.8, 3.2), (1.3, 2.2), (0.2, 0.3)], (0, 0, 1), 14)
    for s in SY: ball(p, LUCE, (8.4, s * 6.2, 16.4), 1.7, seg=14, ring=10); tube(p, ORO, [(12.6, s * 3.2, 18.4), (8.6, s * 7.6, 19.6), (2, s * 9.8, 19)], 1.1, 0.5, 8, 14)
    rg = np.random.RandomState(4)
    for f in range(5):
        for i in range(12): a = math.radians(48 + 264 * (i + 0.5 * (f % 2)) / 11); e = math.radians(62 - 24 * f); d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)); o = V(0, 0, 14) + d * V(12.0, 9.6, 11.4); FD.piuma(p, o, o + unit(V(d[0] * 0.55 - 0.35, d[1] * 0.55, -0.75)) * (8 + 0.8 * f), 2.4, unit(d), 60 + f * 13 + i)
    return p


def t_spine():
    p = Pezzo(); collo(p); volto(p); chioma(p, 3); rg = np.random.RandomState(8)
    for k in range(4):
        P = [q + d * rg.uniform(-0.8, 1.0) + V(0, 0, rg.uniform(-1.7, 1.7)) for q, d in corona((0, 0, 21.5 + 0.5 * k), 12.0, (0.06, 0, 1), 14, k * 0.3)]; ring_tube(p, ORO, spline(P + [P[0]], 60)[:-1], 0.75, 7)
        for i in range(13): q = P[i]; d = unit((q - V(0, 0, 21.5)) * V(1, 1, 0) + V(0, 0, rg.uniform(-9, 14)) + rg.uniform(-5, 5, 3)); loft(p, ORO, [q, q + d * 2.2, q + d * rg.uniform(4.5, 8)], [(0.75, 0.75), (0.5, 0.5), (0.04, 0.04)], (0.3, 0.2, 1), 6)
    for y, h in ((-4.4, 10), (2.0, 13), (6.0, 8)): x = 11.5 * math.sqrt(1 - (y / 10.2) ** 2); tube(p, VETRI[1], [(x + 0.4, y, 20), (x + 0.8, y, 20 - h * 0.5), (x + 0.4, y * 1.03, 20 - h)], 0.45, 0.6, 7, 12)
    return p


def t_senzavolto():
    p = Pezzo(); collo(p); shell(p, MARMO, C0, (12.0, 10.4, 13.6), (78, 282), (-55, 84), 1.4, ORO, 0.6, 30, 20)
    for r, t in ((15.5, 1.3), (12.8, 0.6)): anello(p, ORO, (1.5, 0, 14), r, (1, 0, 0), t, 10, 60)
    for i, (q, d) in enumerate(corona((1.5, 0, 14), 16.2, (1, 0, 0), 16)): loft(p, ORO, [q, q + d * (7.5 if i % 2 else 4.5)], [(0.9, 0.9), (0.06, 0.06)], (1, 0, 0), 6)
    ball(p, LUCE, (0.5, 0, 14), (3.4, 6.6, 8.6), seg=26, ring=18); [tube(p, LUCE, [(1.5, 0, 14), V(1.5, 0, 14) + d * 5 + V(2, 0, 1), V(1.5, 0, 14) + d * 10.5], 0.5, 0.1, 6, 12) for q, d in corona((0, 0, 0), 1, (1, 0, 0), 11, 0.3)]
    return p


def t_trevolti():
    p = Pezzo(); collo(p)
    for y in (0, 118, 242): R = rot(0, y); volto(p, V(0, 0, 13) + R @ V(3.2, 0, 0), (9.8, 8.8, 12.6), R)
    cyl(p, ORO, (0, 0, 22), (0, 0, 24.6), 11.6, 12.0, 36); [loft(p, ORO, [q, q + V(d[0] * 0.6, d[1] * 0.6, 4 + 3 * (i % 2))], [(1.5, 0.9), (0.1, 0.1)], tuple(np.cross(d, V(0, 0, 1))), 6) for i, (q, d) in enumerate(corona((0, 0, 24), 11.4, (0, 0, 1), 15))]; ball(p, MARMO, (0, 0, 22.5), (10.6, 10.6, 6), seg=24, ring=12)
    return p


def t_cappuccio():
    p = Pezzo(); collo(p); volto(p, V(-1.5, 0, 12.5), (10.4, 8.8, 12.4), mat=MARMO_D)
    def fn(u, w):
        a = math.radians(38 + 284 * u); e = math.radians(-50 + 140 * w); lato = 1 - abs(2 * u - 1); d = V(math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)); k = 1 + 0.035 * math.sin(a * 7 + w * 5) + 0.10 * (1 - w) ** 2; q = V(-1, 0, 13.5) + d * V(14, 12.4, 15.6) * k
        q[0] += 5.0 * (1 - lato) ** 3 * (0.4 + math.sin(w * 2.6)); q[2] += 2.5 * max(0, d[2]) * (d[0] * 0.5 + 0.5); return q, unit(d)
    grid_plate(p, STOFFA, fn, 60, 40, 0.9, ORO, 0.7); shell(p, PORPORA, (-1, 0, 13.5), (13.2, 11.6, 14.8), (48, 312), (-46, 80), 0.4, None, 0.5, 30, 16)
    ball(p, ORO, (8.6, 0, -3.4), (1.6, 3.0, 3.0), seg=16, ring=10); [tube(p, ORO, [(8.4, s * 2.6, -3.4), (6.6, s * 7, -2), (3, s * 10, 0)], 0.6, 0.6, 7, 12) for s in SY]
    return p


# ---------------------------------------------------------------- spalle (la destra)
def coppa(p, mat=MARMO, r=10.5): shell(p, mat, (0, 2, -4), (r, r * 0.95, r * 0.85), (-80, 260), (24, 90), 1.3, ORO, 0.6, 28, 10)


def s_ala():
    p = Pezzo(); coppa(p)
    for f in range(3):
        for i in range(6): a = V(-7 + 2.8 * i, 4 + f * 0.9, 6 - f * 0.4); d = unit(V(-0.55 + 0.20 * i, 0.70, 0.92 - 0.15 * f - 0.05 * i)); FD.piuma(p, a, a + d * (25 - 7 * f - 1.2 * i), 2.8, unit(V(0.2, 0.8, -0.6)), 90 + f * 9 + i)
    tube(p, ORO, [(-9, 4, 5), (0, 5.6, 7.4), (9, 4, 5)], 1.6, 1.0, 9, 16); return p


def s_leone():
    p = Pezzo(); coppa(p, ORO); R = rot(0, 90) @ rot(14); c = V(0, 11, 8); ball(p, ORO, c, (8.6, 7.4, 7.8), R, 44, 32, lambda u: 1 + 0.32 * g2(u, 0, -0.25, 0.34, 0.26) + 0.08 * g2(u, 0, -0.1, 0.16, 0.12) + 0.10 * (g2(u, 0.36, 0.38, 0.2, 0.09) + g2(u, -0.36, 0.38, 0.2, 0.09)) - 0.10 * (g2(u, 0.36, 0.20, 0.12, 0.09) + g2(u, -0.36, 0.20, 0.12, 0.09)) - 0.16 * g2(u, 0, -0.52, 0.26, 0.07))
    [ball(p, LUCE, c + R @ V(7.0, s * 2.7, 1.8), 0.8, seg=10, ring=8) for s in SY]; [loft(p, MARMO, [c + R @ V(9.4, s * 2.0, -3.0), c + R @ V(9.8, s * 1.9, -6.2)], [(0.7, 0.7), (0.06, 0.06)], (1, 0, 0), 7) for s in SY]; anello(p, ORO, c + R @ V(9.2, 0, -6.4), 3.6, (0, 1, -0.2), 0.6)
    for f in range(2):
        for i in range(17): a = 2 * PI * i / 17 + f * 0.2; d = R @ V(-0.25 - 0.3 * f, math.cos(a), math.sin(a)); o = c + d * 6.2; tube(p, ORO, [o, o + d * 3.6 + R @ V(0.8, 0, 0), o + d * (6.6 - f) + R @ V(-1.6, math.sin(a) * 1.6, -1.0)], 1.5, 0.2, 7, 12)
    return p


def campana(p, c, r, asse=(0, 0, 1)):
    c, a = V(*c), unit(V(*asse)); loft(p, ORO, [c + a * r * t for t in (1.25, 1.1, 0.7, 0.2, -0.15, -0.28)], [(r * k, r * k) for k in (0.18, 0.46, 0.60, 0.72, 0.95, 1.02)], (1, 0, 0.01), 24); anello(p, ORO, c + a * r * 1.42, r * 0.26, (1, 0, 0), r * 0.09, 6, 14); ball(p, MARMO_D, c - a * r * 0.36, r * 0.28, seg=10, ring=8); cyl(p, BUIO, c - a * r * 0.27, c - a * r * 0.30, r * 0.86, None, 20)


def s_campanelle():
    p = Pezzo(); coppa(p); tube(p, ORO, [(-10, 6, 4), (-8, 9, 15), (8, 9, 15), (10, 6, 4)], 1.2, 1.2, 9, 24)
    for x, r, z in ((-5.6, 3.3, 7.2), (0.2, 4.2, 6.8), (6.0, 2.8, 8.0)): campana(p, (x, 9.4, z), r); tube(p, ORO, [(x, 9.4, z + r * 1.5), (x, 9.2, 16.2)], 0.35, 0.35, 6, 6)
    return p


def s_libro():
    p = Pezzo(); coppa(p, ORO); R = rot(0, 90) @ rot(48); c = V(0, 7, 10)
    for s in SY:
        def fn(u, w, s=s): x = s * 13.5 * u; return c + R @ V(2.0 + 2.4 * math.sin(u * 3.0) - 1.4 * u, x, (w - 0.5) * 17), R @ unit(V(1, -s * 0.25 * math.cos(u * 3), 0))
        grid_plate(p, CERA, fn, 16, 12, 1.6); cop = lambda u, w, s=s: (c + R @ V(0.2 + 0.9 * math.sin(u * 2.4), s * 14.4 * u, (w - 0.5) * 18.6), R @ V(1, 0, 0)); grid_plate(p, PORPORA, cop, 12, 10, 0.9, ORO, 0.5)
        for k in range(6): q0, n = fn(0.18, 0.86 - 0.14 * k); q1, _ = fn(0.84 - 0.1 * (k % 3), 0.86 - 0.14 * k); qm, _ = fn(0.5, 0.86 - 0.14 * k); tube(p, FD.INCISO, [q0 + n * 1.7, qm + n * 1.7, q1 + n * 1.7], 0.28, 0.28, 5, 10)
    tube(p, VETRI[1], [c + R @ V(3.2, 0, 9), c + R @ V(3.6, 0.4, 0), c + R @ V(3.2, 0.8, -12)], 0.6, 0.6, 6, 12); return p


def guglia(p, c, h, r, mat=MARMO): c = V(*c); loft(p, mat, [c, c + V(0, 0, h * 0.45)], [(r, r), (r * 0.94, r * 0.94)], (1, 0, 0), 8, 2.6); cyl(p, ORO, c + V(0, 0, h * 0.44), c + V(0, 0, h * 0.49), r * 1.25, None, 8); loft(p, ORO, [c + V(0, 0, h * 0.48), c + V(0, 0, h)], [(r, r), (0.08, 0.08)], (1, 0, 0), 8); [cuscino(p, VETRI[0], c + V(math.cos(a) * r * 0.92, math.sin(a) * r * 0.92, h * 0.24), (0.5, r * 0.6, h * 0.24), rot(0, math.degrees(a))) for a in (0, PI / 2, PI, -PI / 2)]


def s_guglie():
    p = Pezzo(); coppa(p); [guglia(p, q, h, r) for q, h, r in (((0, 5, 3), 30, 3.2), ((-7.5, 5, 1.5), 20, 2.3), ((7.5, 5, 1.5), 20, 2.3), ((0, 11, 0.5), 18, 2.1), ((-6, 10.5, -0.5), 12, 1.6), ((6, 10.5, -0.5), 12, 1.6))]; return p


def s_mani():
    p = Pezzo(); coppa(p, ORO)
    for s in SY:
        o = V(s * 1.9, 6, 3); cyl(p, STOFFA, (s * 3.2, 6, 1), (s * 2.6, 6, 8), 4.0, 3.4, 18); anello(p, ORO, (s * 2.6, 6, 8), 3.5, (0, 0, 1), 0.5); ball(p, MARMO, (s * 1.7, 6, 13), (1.7, 3.6, 5.2), None, 22, 16)
        for k in range(4): y = 3.2 + 1.8 * k; h = (24, 26.4, 25.8, 23)[k]; tube(p, MARMO, [(s * 1.5, y, 15), (s * 1.3, y + 0.05, 20), (s * 0.95, y * 0.9 + 0.6, h)], 1.0, 0.62, 9, 14)
        tube(p, MARMO, [(s * 1.8, 2.8, 11), (s * 1.5, 0.6, 15), (s * 1.0, 1.2, 19)], 1.1, 0.7, 9, 12)
    P = [V(3.6, 6 + 4.4 * math.cos(a), 11 + 1.2 * math.sin(a)) for a in np.linspace(0, PI, 3)]; [ball(p, ORO, (4.2 * math.cos(a), 6 + 5.0 * math.sin(a), 10.5 - 0.6 * math.sin(2 * a)), 0.62, seg=8, ring=6) for a in np.linspace(0, 2 * PI, 18, endpoint=False)]; return p


def s_stola():
    p = Pezzo()
    def fn(u, w):
        t = w; P = spline([V(-1, -2, 8), V(0, 6, 8.5), V(0, 15, 4.5), V(0, 21, -1.5), V(0, 25, -11)], 30)[int(t * 29)]; x = (u - 0.5) * (15 + 3 * t); return P + V(x, 0.6 * math.sin(x * 1.1 + 1) * (0.3 + t), -abs(x) * 0.10), unit(V(0, 0.2 + t, 1 - t * 0.9))
    grid_plate(p, STOFFA, fn, 22, 30, 1.0, ORO, 0.7)
    for w0, m in ((0.30, ORO), (0.62, ORO)): [tube(p, m, [fn(0.10, w0 + d)[0] + fn(0.10, w0)[1] * 1.2, fn(0.5, w0 + d)[0] + fn(0.5, w0)[1] * 1.2, fn(0.9, w0 + d)[0] + fn(0.9, w0)[1] * 1.2], 0.45, 0.45, 6, 12) for d in (0, 0.05)]
    q, n = fn(0.5, 0.80); cuscino(p, ORO, q + n * 1.4, (2.0, 0.9, 9)); cuscino(p, ORO, q + n * 1.4 + V(0, 0, 1.4), (7, 0.9, 2.0)); [tube(p, ORO, [fn(u, 1.0)[0], fn(u, 1.0)[0] + V(0, 0.4, -4.5)], 0.42, 0.3, 6, 6) for u in np.linspace(0.06, 0.94, 11)]
    return p


def s_sole():
    p = Pezzo(); coppa(p); a = unit(V(0, 1, 0.55)); c = V(0, 9, 7); cyl(p, MARMO, c - a * 0.8, c + a * 1.0, 12, None, 40, 0.05); anello(p, ORO, c + a * 1.0, 11.6, a, 1.0, 9, 44); ball(p, ORO, c + a * 1.2, (4.6, 4.6, 4.6), seg=24, ring=16, disp=None); ball(p, LUCE, c + a * 3.2, 3.2, seg=18, ring=12)
    for i, (q, d) in enumerate(corona(c + a * 1.3, 5.0, a, 18)): loft(p, ORO, [q, q + d * (5.8 if i % 2 else 4.2)], [(0.9, 0.5), (0.08, 0.08)], tuple(np.cross(d, a)), 6)
    return p


def s_colomba():
    p = Pezzo(); coppa(p); c = V(0, 6, 11); loft(p, MARMO, spline([c + V(-9, 0, 1.5), c + V(-4, 0, 0), c + V(3, 0, 1.2), c + V(7.4, 0, 5)], 20), np.interp(np.linspace(0, 1, 20), [0, 0.2, 0.55, 0.85, 1], [1.2, 3.0, 4.4, 2.9, 2.0]), (0, 0, 1), 20); ball(p, MARMO, c + V(8.6, 0, 6.4), (3.0, 2.5, 2.6), seg=18, ring=12); loft(p, ORO, [c + V(10.8, 0, 6.2), c + V(14, 0, 5.4)], [(0.9, 0.9), (0.06, 0.06)], (0, 0, 1), 8); [ball(p, BUIO, c + V(10.0, s * 1.7, 7.0), 0.5, seg=8, ring=6) for s in SY]
    for i in range(5): FD.piuma(p, c + V(-7, 0, 1), c + V(-19, (i - 2) * 2.4, -1), 1.8, V(0, 0, 1), 130 + i)
    for s in SY: [FD.piuma(p, c + V(3 - 1.7 * i, s * 2.6, 2.5), c + V(1 - 4.4 * i, s * (6.5 + 0.2 * i), 16 - 2.2 * i), 2.1, unit(V(0.1, s, 0.2)), 140 + i) for i in range(6)]
    [cyl(p, ORO, c + V(1, s * 1.5, -4), c + V(1.5, s * 1.7, -7.6), 0.5, None, 7) for s in SY]; return p


def s_candelabro():
    p = Pezzo(); coppa(p, ORO); cyl(p, ORO, (0, 6, 3), (0, 6, 15), 1.7, 1.2, 14); ball(p, ORO, (0, 6, 8), 2.4, seg=14, ring=10); candela(p, (0, 6, 16), 8, 1.5); cyl(p, ORO, (0, 6, 14.6), (0, 6, 16), 2.6, 3.0, 18)
    for s in SY:
        for r, h in ((6, 13.5), (11, 11)): tube(p, ORO, [(0, 6, 8), (s * r * 0.7, 6, 6.6), (s * r, 6, h)], 0.95, 0.8, 9, 18); cyl(p, ORO, (s * r, 6, h - 0.4), (s * r, 6, h + 1), 2.0, 2.4, 16); candela(p, (s * r, 6, h + 1), 6 if r < 8 else 8, 1.25)
    return p


# ---------------------------------------------------------------- schiena
def d_raggiera():
    p = Pezzo(); c = V(-9, 0, 24); cyl(p, ORO, (0, 0, 24), (-8, 0, 24), 2.6, None, 14); [anello(p, ORO, c, r, (1, 0, 0), t, 10, 64) for r, t in ((14, 1.4), (16.6, 0.7), (26, 0.8))]; cyl(p, MARMO, c + V(1, 0, 0), c - V(1, 0, 0), 13.6, None, 44, 0.03); ball(p, LUCE, c - V(1, 0, 0), (2, 6.5, 6.5), seg=22, ring=14)
    for i, (q, d) in enumerate(corona(c, 17, (1, 0, 0), 32)): L = (27, 14, 20, 14)[i % 4]; loft(p, ORO, [q, q + d * L * 0.6, q + d * L], [(1.25, 0.6), (0.9, 0.5), (0.06, 0.06)], tuple(np.cross(d, V(1, 0, 0))), 8)
    for q, d in corona(c - V(1.2, 0, 0), 10.2, (1, 0, 0), 12): ball(p, VETRI[3], q, 1.2, seg=10, ring=8)
    return p


def d_vetrata():
    p = Pezzo(); n = 22; bordo = [V(-8, -17, -26), V(-8, 17, -26)] + [V(-8, 17 * math.cos(a), 28 + 22 * math.sin(a)) for a in np.linspace(0, PI, n)]; ring_tube(p, ORO, [q for q in bordo], 1.5, 8)
    half = lambda y: 28 + 22 * math.sqrt(max(0, 1 - (y / 17) ** 2)); k = 0
    for i in range(6):
        for z0 in np.arange(-25, 50, 8.6):
            y0 = -16.4 + 5.5 * i; y1 = y0 + 5.0; z1 = min(z0 + 8.0, half((y0 + y1) / 2) - 1.0)
            if z1 - z0 > 2 and np.hypot((y0 + y1) / 2, (z0 + z1) / 2 - 20) > 9.5: cuscino(p, VETRI[(i * 3 + int(z0 + 26) // 8 * 2 + k) % 4], (-8, (y0 + y1) / 2, (z0 + z1) / 2), (1.1, y1 - y0, z1 - z0)); k += 1
    [cyl(p, ORO, (-8, y, -26), (-8, y, half(y)), 0.45, None, 8) for y in np.arange(-11.2, 12, 5.5)]; [cyl(p, ORO, (-8, -16.6, z), (-8, 16.6, z), 0.45, None, 8) for z in np.arange(-16.7, 34, 8.6)]
    anello(p, ORO, (-8, 0, 20), 9.4, (1, 0, 0), 1.0, 8, 40); [cuscino(p, VETRI[i % 4], q, (1.2, 5.6, 2.6), np.stack([V(1, 0, 0), d, np.cross(V(1, 0, 0), d)], 1)) for i, (q, d) in enumerate(corona((-8, 0, 20), 5.6, (1, 0, 0), 10))]; ball(p, LUCE, (-8, 0, 20), (1.4, 2.4, 2.4), seg=14, ring=10); [cyl(p, ORO, (0, y, 0), (-7, y, 0), 1.5, None, 10) for y in (-8, 8)]
    return p


def d_quattroali():
    p = Pezzo(); ball(p, ORO, (-5, 0, 8), (4, 7, 12), seg=22, ring=14); [ala(p, (-8, s * 5, 14), s, 46, 0.30, 10, 0.62, 0.30, 200, 3.4) for s in SY]; [ala(p, (-11, s * 5, 2), s, 34, -0.40, 8, 0.62, 0.34, 260, 3.0) for s in SY]; return p


def d_spade():
    p = Pezzo(); c = V(-9, 0, 14); cyl(p, ORO, (0, 0, 14), (-8, 0, 14), 3, None, 14); anello(p, ORO, c, 8.0, (1, 0, 0), 1.3, 9, 36); ball(p, LUCE, c, (2, 3.4, 3.4), seg=16, ring=10)
    for i, a in enumerate((90, 0, 180, 270, 45, 135, 225, 315)):
        d = V(0, math.cos(math.radians(a)), math.sin(math.radians(a))); t = np.cross(V(1, 0, 0), d); L = (40, 30, 30, 34)[i] if i < 4 else 20; o = c + d * 9 - V(1.4 * (i >= 4), 0, 0); W = 2.4 if i < 4 else 1.6
        loft(p, MARMO, [o, o + d * L * 0.85, o + d * L], [(W, 0.55), (W * 0.8, 0.45), (0.05, 0.05)], tuple(t), 4); cuscino(p, ORO, o + d * 0.4, (1.8, 9 if i < 4 else 6, 1.8), np.stack([V(1, 0, 0), t, d], 1)); [ball(p, ORO, o + t * s * (4.6 if i < 4 else 3.1), 1.2, seg=10, ring=8) for s in SY]
    return p


def d_organo():
    p = Pezzo(); cuscino(p, MARMO, (-7, 0, -16), (12, 42, 12), None, 1.0, 9); cuscino(p, ORO, (-7, 0, -9.4), (13, 43.5, 2)); cuscino(p, ORO, (-7, 0, -22.6), (13, 43.5, 2))
    for i in range(9): y = -18 + 4.5 * i; h = 24 + 32 * math.exp(-((i - 4) / 2.6) ** 2); cyl(p, ORO, (-7, y, -9), (-7, y, h), 1.9, None, 18); loft(p, ORO, [V(-7, y, h), V(-7, y, h + 2)], [(2.0, 2.0), (2.5, 2.5)], (1, 0, 0), 18); cuscino(p, BUIO, (-9.0, y, -3), (0.6, 1.8, 2.6)); cyl(p, BUIO, (-7, y, h + 1.7), (-7, y, h + 2.1), 1.9, None, 14)
    for i in range(8): y = -15.7 + 4.5 * i; h = 14 + 22 * math.exp(-((i - 3.5) / 2.4) ** 2); cyl(p, ORO, (-10.6, y, -9), (-10.6, y, h), 1.35, None, 14)
    cuscino(p, ORO, (-8.6, 0, 9), (9, 40, 1.8)); return p


def d_mantello():
    p = Pezzo()
    def fn(u, w): a = math.radians(-82 + 164 * u); y = (18 + 13 * w) * math.sin(a); r = 5 + 8 * w; f = 1.8 * math.sin(u * 27) * (0.15 + w); x = -2.5 - r * math.cos(a) - f - 7 * w * w; return V(x, y, 26 - 100 * w + 2.4 * math.sin(u * 19) * w ** 6), unit(V(-math.cos(a) - 0.05, 0.6 * math.sin(a), 0.05))
    grid_plate(p, MARMO, fn, 90, 40, 1.2, ORO, 0.9); [tube(p, ORO, [fn(u, w)[0] + fn(u, w)[1] * 1.3 for u in np.linspace(0.02, 0.98, 60)], 0.6, 0.6, 6, 80) for w in (0.88, 0.92)]
    for s in SY: u = 0.5 + s * 0.5 * 0.985; ball(p, ORO, fn(u, 0.02)[0], 3.2, seg=16, ring=10); ball(p, VETRI[0], fn(u, 0.02)[0] - V(2.4, 0, 0), 1.6, seg=10, ring=8)
    return p


def d_aureole():
    p = Pezzo(); cyl(p, ORO, (0, 0, 22), (-13, 0, 26), 2.0, 1.5, 12); R = rot(10)
    for k, (x, r, t) in enumerate(((-9, 30, 1.5), (-15, 21, 1.2))):
        c = V(x, 0, 30); anello(p, ORO, c, r, (1, 0, 0.12), t, 10, 80); anello(p, LUCE, c, r - 2.6, (1, 0, 0.12), 0.5, 6, 80); [cyl(p, ORO, c + d * (r - 2.8), c + d * (r + 0.6), 0.5, None, 6) for q, d in corona(c, r, (1, 0, 0.12), 24)]
        [loft(p, ORO, [q, q + d * (9 if i % 3 == 0 else 5)], [(1.0, 0.7), (0.06, 0.06)], (1, 0, 0), 6) for i, (q, d) in enumerate(corona(c, r + 1, (1, 0, 0.12), 24, 0.13))]
    [cyl(p, ORO, V(-12, 0, 26), V(-9, 0, 30) + d * 29, 0.7, None, 8) for q, d in corona((0, 0, 0), 1, (1, 0, 0.12), 4, 0.785)]; return p


def d_reliquiario():
    p = Pezzo(); c = V(-12, 0, 0); cuscino(p, ORO, c + V(0, 0, -20), (20, 28, 5), None, 1, 9); cuscino(p, ORO, c + V(0, 0, 18), (20, 28, 4), None, 1, 9); [cyl(p, ORO, c + V(x, y, -19), c + V(x, y, 18), 1.5, None, 12) for x in (-8, 8) for y in (-12, 12)]
    cuscino(p, Mat((0.20, 0.26, 0.28), 0.06, edge=(0.6, 0.66, 0.68), glow=0.05), c + V(0, 0, -1), (15, 23, 34), None, 1, 12); ball(p, LUCE, c + V(-7.4, 0, 0), (1.2, 5, 7.6), seg=20, ring=14); [tube(p, ORO, [c + V(-8.4, 0, 0) + d * 6, c + V(-8.6, 0, 0) + d * 11], 0.6, 0.2, 6, 6) for q, d in corona((0, 0, 0), 1, (1, 0, 0), 10)]
    loft(p, ORO, [c + V(0, 0, 20), c + V(0, 0, 36)], [(9.4, 13.4), (1.4, 1.6)], (1, 0, 0), 4, 2.0); guglia(p, c + V(0, 0, 32), 18, 1.9, ORO); [guglia(p, c + V(x, y, 18), 15, 1.4) for x in (-8.4, 8.4) for y in (-12.4, 12.4)]; [ball(p, VETRI[i % 4], c + V(-10.4, y, -20), 1.4, seg=10, ring=8) for i, y in enumerate((-10, -5, 0, 5, 10))]; return p


def d_stendardi():
    p = Pezzo(); cuscino(p, ORO, (-4, 0, 0), (7, 24, 8), None, 1, 9)
    for s in SY:
        a, b = V(-7, s * 8, -14), V(-10, s * 19, 72); cyl(p, ORO, a, b, 1.4, 1.1, 12); loft(p, ORO, [b, b + V(0, s * 0.6, 4), b + V(0, s * 1.4, 12)], [(2.6, 0.8), (2.0, 0.7), (0.06, 0.06)], (0, 1, 0), 8); cyl(p, ORO, b + V(0, -s * 11, -4), b + V(0, s * 11, -4), 0.9, None, 10)
        def fn(u, w, s=s, b=b): return V(b[0] - 1.6 - 1.7 * math.sin(u * 8 + w * 4) * (0.2 + w) - 3 * w, b[1] - s * 1.0 * w + (u - 0.5) * 19, b[2] - 4.6 - (44 + 7 * math.cos((2 * u - 1) * PI)) * w), unit(V(-1, 0.2 * math.cos(u * 8 + w * 4), 0))
        grid_plate(p, PORPORA if s > 0 else STOFFA, fn, 26, 26, 0.6, ORO, 0.6); q, n = fn(0.5, 0.42); m = ORO; anello(p, m, q + n * 1.4, 5.6, (1, 0, 0), 0.6, 7, 28); ball(p, LUCE, q + n * 1.2, (0.8, 2.2, 2.2), seg=12, ring=8); [tube(p, m, [q + n * 1.4 + V(0, 0, 0) + d * 6, q + n * 1.4 + d * 8.6], 0.5, 0.1, 6, 5) for _, d in corona((0, 0, 0), 1, (1, 0, 0), 10)]
    return p


def d_ruota():
    p = Pezzo(); c = V(-10, 0, 20); cyl(p, ORO, (0, 0, 20), (-9, 0, 20), 2.6, None, 14)
    for r, ax in ((27, V(1, 0, 0)), (20, unit(V(1, 0.25, 0.1)))):
        anello(p, ORO, c, r, ax, 2.3, 12, 72); anello(p, ORO, c, r - 3.2, ax, 0.5, 6, 60)
        for q, d in corona(c, r, ax, 12 if r > 25 else 8): ball(p, MARMO, q - V(1.7, 0, 0), (1.8, 2.7, 2.1), seg=16, ring=12); ball(p, VETRI[0], q - V(3.1, 0, 0), (0.7, 1.3, 1.3), seg=12, ring=8); ball(p, BUIO, q - V(3.6, 0, 0), (0.4, 0.55, 0.55), seg=8, ring=6)
    [cyl(p, ORO, c + d * 5, c + d * 26, 0.9, 0.7, 10) for q, d in corona((0, 0, 0), 1, (1, 0, 0), 8)]; ball(p, MARMO, c - V(0.5, 0, 0), (4, 6.6, 6.6), seg=24, ring=16); ball(p, VETRI[1], c - V(3.2, 0, 0), (1.8, 3.4, 3.4), seg=18, ring=12); ball(p, BUIO, c - V(4.7, 0, 0), (0.6, 0.8, 2.4), seg=10, ring=8)
    for s in SY: [FD.piuma(p, c + V(2, s * 24, 3 * i), c + V(1, s * (42 + 3 * i), 9 * i - 6), 3.0, V(-1, 0, 0), 300 + i) for i in range(3)]
    return p


TESTE = [t_crepato, t_mitra, t_candele, t_velo, t_alato, t_aquila, t_spine, t_senzavolto, t_trevolti, t_cappuccio]
SPALLE = [s_ala, s_leone, s_campanelle, s_libro, s_guglie, s_mani, s_stola, s_sole, s_colomba, s_candelabro]
SCHIENE = [d_raggiera, d_vetrata, d_quattroali, d_spade, d_organo, d_mantello, d_aureole, d_reliquiario, d_stendardi, d_ruota]
METALLO = ORO

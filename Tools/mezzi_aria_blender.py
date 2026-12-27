# EYE IN THE SKY - (Claude di Simo) I MEZZI VOLANTI DELLE FAZIONI scelti da Simo. Stesse regole di mezzi_blender.py.
# RUOLO 3 (assalto leggero, due posti): R Il Tritacarne, O Il Trono alato, V La Libellula
# RUOLO 4 (pesante: porta mezzi e squadre): R La Fonderia volante, O La Basilica celeste, V La Regina volante
# Cm veri, +X avanti, +Y destra; z 0 = dove poggia a terra. Uso: blender -b --factory-startup --python Tools/mezzi_aria_blender.py -- foto|fbx <cartella> [tritacarne ...]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from mezzi_blender import *
import mezzi_blender as MZ

PI2 = 2 * PI
anello = lambda c, r, n=40, asse="x": [V(*c) + {"x": V(0, C(a), SN(a)), "y": V(C(a), 0, SN(a)), "z": V(C(a), SN(a), 0)}[asse] * r for a in np.arange(n) / n * PI2]


def lama(p, a, b, w, nrm, mat, t=1.6, filo=ACCIAIO, denti=0):
    """Una pala tagliente: a radice, b punta, filo chiaro davanti, denti da sega dietro."""
    a, b = V(*a), V(*b); d = unit(b - a); n = unit(V(*nrm) - np.dot(V(*nrm), d) * d); s = np.cross(n, d); L = np.linalg.norm(b - a); vs = []; K = np.linspace(0, 1, 13)
    for k in K: c = a + d * L * k; ww = w * (0.62 + 0.38 * SN(PI * min(1, k * 1.2 + 0.1))) * (1 if k < 0.92 else 0.45); vs += [c + s * ww * 0.5, c + n * t, c - s * ww * 0.5, c - n * t]
    p.add(vs, [(i * 4 + j, i * 4 + (j + 1) % 4, i * 4 + 4 + (j + 1) % 4, i * 4 + 4 + j) for i in range(12) for j in range(4)] + [(3, 2, 1, 0), (48, 49, 50, 51)], mat)
    tube(p, filo, [a + d * L * k + s * w * 0.5 * (0.62 + 0.38 * SN(PI * min(1, k * 1.2 + 0.1))) for k in np.linspace(0.03, 0.9, 9)], t * 0.7, t * 0.5, 5)
    for i in range(denti): c = a + d * L * (0.2 + 0.7 * i / denti) - s * w * 0.46; cyl(p, filo, c, c - s * w * 0.28 + d * w * 0.10, w * 0.10, w * 0.015, 5, 0.02)


def sega(p, c, R, n=22, asse="y", sp=5.0):
    """Un disco dentato con fori e mozzo."""
    ax = {"x": V(1, 0, 0), "y": V(0, 1, 0), "z": V(0, 0, 1)}[asse]; c = V(*c); cyl(p, ACCIAIO, c - ax * sp / 2, c + ax * sp / 2, R * 0.86, R * 0.86, 44, 0.1); cyl(p, FERRO, c - ax * sp * 1.6, c + ax * sp * 1.6, R * 0.30, R * 0.30, 24, 0.15); cyl(p, CROMO, c - ax * sp * 2.4, c + ax * sp * 2.4, R * 0.11, R * 0.11, 10, 0.15)
    pts = anello((0, 0, 0), 1.0, n, asse)
    for i, q in enumerate(pts): t = np.cross(ax, q); cyl(p, ACCIAIO, c + q * R * 0.80, c + q * R * 1.02 + t * R * 0.16, R * 0.10, R * 0.012, 5, 0.02)
    for q in pts[::max(1, n // 6)]: cyl(p, BUIO, c + q * R * 0.58 - ax * sp * 0.56, c + q * R * 0.58 + ax * sp * 0.56, R * 0.09, R * 0.09, 14, 0.05)


# ================================================================ IL TRITACARNE
def trita_corpo():
    p = Pezzo(); path = [V(210, 0, 118), V(170, 0, 122), V(90, 0, 128), V(0, 0, 132), V(-80, 0, 140), V(-130, 0, 150)]; loft(p, ROSSO, path, [(20, 22), (40, 38), (54, 52), (56, 58), (46, 50), (26, 30)], ref=(0, 0, 1), seg=28, exp=3.0)
    for x, r in ((170, 41), (90, 55), (0, 58.5), (-80, 49)): loft(p, FERRO, [V(x - 3, 0, 124 + (90 - x) * 0.06), V(x + 3, 0, 124 + (90 - x) * 0.06)], [(r, r - 1)] * 2, ref=(0, 0, 1), seg=28, exp=3.0)
    for s in SY:      # le lamiere rappezzate sui fianchi
        for x, z, l, h, m in ((130, 132, 62, 44, ROSSO_S), (48, 124, 72, 56, FERRO), (-34, 134, 70, 54, ROSSO), (44, 158, 60, 20, ROSSO_S)): lamiera(p, (x, s * (51 - max(0, x - 60) * 0.10 + (3 if z < 150 else -5)), z), (l, 5, h), R=rot(0, s * (-9 if x > 100 else 0), s * (-22 if z > 150 else 0)), mat=m, bev=0.1)
    for x in (80, -20): ball(p, BUIO, (x, 0, 176), (36, 30, 16)); ring_tube(p, CUOIO_S, [V(x + 38 * C(a), 31 * SN(a), 181 + 2 * C(2 * a)) for a in np.arange(26) / 26 * PI2], 4.6, 8); box(p, CUOIO, (x - 26, 0, 196), (10, 44, 40), R=rot(-12, 0, 0), bev=0.35)      # i due pozzetti
    lamiera(p, (122, 0, 194), (4, 62, 34), R=rot(-32, 0, 0), mat=FERRO); box(p, LENTE, (124, 0, 196), (3, 46, 14), R=rot(-32, 0, 0), bev=0.2)
    cyl(p, FERRO_S, (-52, 0, 178), (-52, 0, 292), 11, 7, 16); [tube(p, FERRO, [V(-52 + dx, s * 34, 178), V(-52, s * 6, 262)], 4, 3, 8) for dx in (24, -28) for s in SY]      # l'albero
    for s in SY:
        for k in range(4): x = -30 - k * 17; cyl(p, FERRO_S, (x, s * 34, 172), (x, s * 60, 206), 8.5, 8.5, 14, 0.2); [cyl(p, FERRO, V(x, s * 34, 172) + V(0, s * 26, 34) * u, V(x, s * 34, 172) + V(0, s * 26, 34) * (u + 0.06), 11.5, 11.5, 14, 0.1) for u in (0.3, 0.45, 0.6, 0.75)]; tube(p, FERRO, [V(x, s * 58, 200), V(x - 6, s * 76, 192), V(x - 34, s * 80, 178), V(x - 60, s * 80, 184)], 4.4, 4.8, 10, 16)      # i cilindri e gli scarichi
        tube(p, FERRO, [V(120, s * 40, 90), V(110, s * 74, 46), V(100, s * 86, 12)], 5, 5, 8); tube(p, FERRO, [V(-50, s * 40, 90), V(-60, s * 74, 46), V(-66, s * 86, 12)], 5, 5, 8); tube(p, ACCIAIO, [V(176, s * 86, 34), V(158, s * 86, 10), V(110, s * 86, 6), V(-80, s * 86, 6), V(-112, s * 86, 12)], 6, 5, 10, 30)      # i pattini a lama
        lamiera(p, (58, s * 86, 122), (56, 74, 8), R=rot(0, 0, s * -6), mat=ROSSO_S); tube(p, FERRO_S, [V(58, s * 48, 96), V(58, s * 110, 116)], 3.6, 3.6, 8)      # i monconi delle armi
        for x, y, z in ((190, 24, 104), (196, 14, 92), (200, 0, 88)): cyl(p, OSSO, (x, s * y, z), (x + 26, s * y * 1.2, z - 14), 5, 0.6, 7, 0.02)      # i denti sul muso
        ball(p, OSSO, (180, s * 30, 142), (12, 10, 11)); ball(p, BRACE, (187, s * 34, 143), (6, 5, 6)); tube(p, ROSSO_S, [V(160, s * 32, 158), V(182, s * 36, 156), V(200, s * 24, 146)], 4.4, 2.0, 8, 12)
    for a, b in ((V(-120, 14, 158), V(-330, 6, 190)), (V(-120, -14, 158), V(-330, -6, 190)), (V(-120, 0, 126), V(-330, 0, 172))): tube(p, FERRO, [a, b], 6, 4, 10)
    for k in range(5): u0, u1 = k / 5, (k + 1) / 5; g = lambda y, z, u: V(-120 - 210 * u, y * (1 - 0.57 * u), 126 + 46 * u + z * (1 - 0.44 * u)); tube(p, FERRO_S, [g(14, 32, u0), g(0, 0, u1)], 2.6, 2.6, 6); tube(p, FERRO_S, [g(-14, 32, u0), g(0, 0, u1)], 2.6, 2.6, 6); tube(p, FERRO_S, [g(14, 32, u1), g(-14, 32, u1)], 2.4, 2.4, 6)
    lamiera(p, (-338, 0, 226), (64, 5, 96), R=rot(-16, 0, 0), mat=ROSSO, taper=0.7); [lamiera(p, (-318, s * 46, 186), (46, 84, 5), R=rot(0, s * 12, 0), mat=ROSSO_S) for s in SY]
    for s in SY: ferraglia(p, -70, 70, s * 57, 112, 146, 6, 70 + s, k=0.42)
    catena(p, (30, 58, 146), (-90, 48, 150), 12, 5, 12); box(p, CUOIO, (-94, 0, 186), (30, 54, 20), bev=0.35); cyl(p, FERRO, (110, 0, 74), (110, 0, 94), 22, 18, 18, 0.15); return p


def trita_rotore():
    """Il rotore che taglia: quattro mannaie sulla testa dell'albero. Origine sull'albero, gira su Z."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, -12), (0, 0, 14), 26, 20, 24, 0.15); cyl(p, OTTONE, (0, 0, 14), (0, 0, 24), 10, 6, 14, 0.2); [cyl(p, CROMO, (C(a) * 18, SN(a) * 18, 12), (C(a) * 18, SN(a) * 18, 17), 3, 2.6, 6) for a in np.arange(8) / 8 * PI2]
    for i in range(4): R = gira(i * PI / 2, "z"); q = Pezzo(); cyl(q, FERRO_S, (16, 0, 0), (70, 0, 3), 7, 6, 14); molla(q, (24, 10, 2), (64, 10, 4), 4, 6); box(q, FERRO, (66, 0, 3), (26, 30, 9), bev=0.2); lama(q, (60, 0, 3), (330, 0, 10), 38, (0, -0.16, 1), ACCIAIO, 2.2, CROMO, 9); box(q, ROSSO_S, (312, 0, 9.4), (26, 34, 5.4), bev=0.2); p.join(q, R)
    return p


def trita_sega():
    """Le lame sotto il muso: tre seghe su un braccio. Origine sul mozzo, girano su Y."""
    p = Pezzo(); [sega(p, (0, y, 0), 62 if y == 0 else 46, 20 if y == 0 else 16) for y in (-22, 0, 22)]; cyl(p, CROMO, (0, -40, 0), (0, 40, 0), 8, 8, 14, 0.15); return p


def trita_elica():
    p = Pezzo(); ball(p, FERRO, (-6, 0, 0), (14, 11, 11), seg=16, ring=10); [lama(p, (0, C(a) * 6, SN(a) * 6), (0, C(a) * 62, SN(a) * 62), 17, (1, C(a + PI / 2) * 0.5, SN(a + PI / 2) * 0.5), ACCIAIO, 1.3, CROMO) for a in np.arange(3) / 3 * PI2]; return p


def trita_cannone():
    """Il cannone rotante sotto il moncone, col nastro. Origine sull'attacco; bocca a x ~120."""
    p = Pezzo(); box(p, FERRO, (-14, 0, -14), (70, 26, 24), bev=0.15); lamiera(p, (-14, 0, 2), (56, 30, 6), mat=ROSSO)
    for i in range(6): a = i / 6 * PI2; cyl(p, ACCIAIO, (20, C(a) * 7, -14 + SN(a) * 7), (118, C(a) * 7, -14 + SN(a) * 7), 2.8, 2.6, 10)
    for x in (34, 72, 108): cyl(p, FERRO_S, (x, 0, -14), (x + 6, 0, -14), 11.6, 11.6, 20, 0.1)
    for i in range(9): u = i / 8; cyl(p, OTTONE, (-20 + 3 * SN(u * 3), 14 + 12 * SN(u * PI), -24 - 26 * u), (4 + 3 * SN(u * 3), 14 + 12 * SN(u * PI), -24 - 26 * u), 2.4, 1.2, 8)
    cyl(p, FERRO, (-34, 0, -44), (0, 0, -44), 19, 19, 20, 0.12); return p


# ================================================================ IL TRONO ALATO
def trono_corpo():
    """Un trono di marmo gotico: schienale a guglie, braccioli che sono mani, pedana dove sta in piedi il secondo."""
    p = Pezzo(); pietra(p, (6, 0, 30), (170, 118, 26), 3); pietra(p, (30, 0, 52), (112, 100, 20), 4); pietra(p, (-8, 0, 86), (92, 104, 50), 5); grid_plate(p, Mat((0.30, 0.035, 0.04), 0.8, 0.0, edge=(0.42, 0.09, 0.07), var=0.3), lambda u, v: (V(-50 + 92 * u, (v - 0.5) * 80, 113 + 5 * SN(u * PI) * SN(v * PI)), V(0, 0, 1)), 18, 16, 5, trim=ORO, trim_r=2.0, puff=2.6)
    prof = lambda y: 330 - abs(y) * 1.3 if abs(y) < 44 else 262 - (abs(y) - 44) * 1.2
    grid_plate(p, MARMO, lambda u, v: (V(-58 - 22 * v, (u - 0.5) * 124, 104 + v * (prof((u - 0.5) * 124) - 104)), V(1, 0, 0.1)), 30, 24, 15, trim=ORO, trim_r=2.4); arco(p, -57, 0, 126, 66, 150, r=5, vetro=3, asse="x")
    for s in SY:
        guglia(p, (-72, s * 62, 210), 150, 14); pietra(p, (-66, s * 62, 130), (30, 26, 170), 8 + s); pietra(p, (0, s * 56, 132), (88, 22, 20), 11 + s)
        for k in range(4): a = (k - 1.5) * 0.17; q = [V(40, s * (56 + SN(a) * 14), 140), V(60, s * (56 + SN(a) * 40), 144), V(76, s * (56 + SN(a) * 50), 136), V(82, s * (56 + SN(a) * 52), 122)]; tube(p, MARMO, q, 6.2, 3.6, 10, 16)
        tube(p, MARMO, [V(30, s * 44, 138), V(46, s * 32, 140), V(58, s * 26, 132)], 6, 3.8, 10, 12); ring_tube(p, ORO, [V(36, s * 56 + C(a) * 16, 134 + SN(a) * 12) for a in np.arange(24) / 24 * PI2], 3, 8)
        lettere(p, -60, 70, s * 59.6, 30, 11, 14, 5, giu=True); fregio(p, [V(-78, s * 59.4, 43), V(90, s * 59.4, 43)], 1.7); fregio(p, [V(-78, s * 59.4, 17), V(90, s * 59.4, 17)], 1.7)
        tube(p, ORO, [V(88, s * 40, 44), V(94, s * 44, 90), V(86, s * 40, 128), V(74, s * 34, 138)], 2.6, 2.2, 8, 20)
    guglia(p, (-82, 0, 318), 120, 13); ball(p, LUCE, (-60, 0, 292), (6, 11, 14)); ring_tube(p, ORO, anello((-58, 0, 292), 19, 30), 2.4, 8)
    for i in range(9): a = (i - 4) * 0.33; q = V(0, SN(a), -C(a)); cyl(p, LUCE, V(6, 0, 20) + V(0, SN(a) * 40, 0), V(6 - 6, SN(a) * 62, -26 - 20 * C(a)), 4, 0.4, 7, 0.02)      # la luce che lo regge
    return p


def ala(p, L, n, seme, cade=0.25, k=1.0, oro=True):
    """Un'ala grande a due strati di piume, aperta verso +Y. Origine alla spalla."""
    A, B, D = V(0, 0, 0), V(14 * k, L * 0.30, L * 0.20), V(-8 * k, L * 0.62, L * 0.16)
    P = lambda t: A + (B - A) * (t * 2) if t < 0.5 else B + (D - B) * (t * 2 - 1); tube(p, MARMO, [A, (A + B) / 2 + V(4, 0, 3) * k, B, (B + D) / 2 + V(3, 0, 4) * k, D], 11 * k, 5 * k, 12, 26)
    for i in range(n): t = i / (n - 1); o = P(t); g = math.radians(-104 + 96 * t ** 1.15); l = L * (0.40 + 0.22 * SN(t * 2.5)); d = V(-0.18, C(g), SN(g) * (1 - cade * t)); SA.piuma(p, o - V(0.8 * i, 0, 0), o + d * l - V(0.8 * i, 0, 0), L * 0.075, V(1, 0, 0.12), seme + i, chiaro=1.0)
    for i in range(n - 2): t = i / (n - 3); o = P(t * 0.96) + V(4 * k, 0, 2 * k); g = math.radians(-100 + 92 * t ** 1.1); SA.piuma(p, o, o + V(-0.1, C(g), SN(g)) * L * (0.22 + 0.07 * SN(t * 3)), L * 0.062, V(1, 0, 0.12), seme + 40 + i, chiaro=1.0)
    if oro: tube(p, ORO, [A + V(9, 2, 4) * k, (A + B) / 2 + V(13, 0, 6) * k, B + V(10, 2, 6) * k], 3 * k, 2 * k, 8, 18); ring_tube(p, ORO, [B + V(C(a), 0, SN(a)) * 13 * k for a in np.arange(20) / 20 * PI2], 2.6 * k, 7)


def trono_ala(): p = Pezzo(); ala(p, 300, 15, 200); return p
def trono_ala_bassa(): p = Pezzo(); ala(p, 190, 11, 260, k=0.8); p2 = Pezzo(); p2.join(p, gira(-0.75, "x")); return p2


def trono_aureola():
    p = Pezzo(); ring_tube(p, ORO, anello((0, 0, 0), 92, 60), 4, 10); ring_tube(p, ORO, anello((0, 0, 0), 78, 60), 1.8, 8)
    for i in range(36): a = i / 36 * PI2; q = V(0, C(a), SN(a)); cyl(p, ORO, q * 92, q * (138 if i % 3 == 0 else 114), 3.4, 0.4, 6, 0.02)
    for i in range(12): a = (i + 0.5) / 12 * PI2; ball(p, LUCE, (1.5, C(a) * 85, SN(a) * 85), (2, 4.4, 4.4), seg=12, ring=8)
    return p


def trono_lancia():
    """La lancia di luce che galleggia di fianco. Origine al centro; punta a x ~150."""
    p = Pezzo(); cyl(p, ORO, (-130, 0, 0), (70, 0, 0), 3.6, 4.2, 12); loft(p, MARMO, [V(66, 0, 0), V(84, 0, 0), V(118, 0, 0), V(152, 0, 0)], [(4, 4), (15, 4.4), (9, 3.2), (0.4, 0.4)], ref=(0, 0, 1), seg=12); tube(p, LUCE, [V(74, 0, 0), V(140, 0, 0)], 5.0, 1.0, 8)
    for x in (62, 50, -120): ring_tube(p, ORO, anello((x, 0, 0), 8, 20), 2, 7)
    for s in SY: tube(p, ORO, [V(66, 0, 0), V(56, 0, s * 20), V(76, 0, s * 32), V(96, 0, s * 26)], 3.4, 0.8, 8, 14)
    return p


# ================================================================ LA LIBELLULA
def libe_corpo():
    p = Pezzo(); ball(p, LACCA, (0, 0, 128), (74, 48, 50), exp=2.3, disp=lambda d: 1 + 0.03 * SN(d[0] * 16)); ball(p, TEND, (62, 0, 128), (30, 26, 26)); ball(p, CARNE_V, (-4, 0, 98), (56, 34, 28))
    for k in range(4): x = 40 - k * 27; tube(p, LACCA_C, [V(x, SN(a) * 49 * (1 - 0.12 * abs(k - 1.4)), 128 + C(a) * 51 * (1 - 0.10 * abs(k - 1.4))) for a in np.linspace(-1.9, 1.9, 24)], 5, 5, 8)
    path = [V(-62, 0, 130), V(-120, 0, 136), V(-200, 0, 134), V(-290, 0, 124), V(-380, 0, 116)]; loft(p, LACCA, spline(path, 40), [(30 * (1 - 0.55 * SN(min(1, u * 1.3) * PI * 0.5)) + 3.4 * abs(SN(u * PI * 9)), 26 * (1 - 0.55 * SN(min(1, u * 1.3) * PI * 0.5)) + 3.0 * abs(SN(u * PI * 9))) for u in np.linspace(0, 1, 40)], ref=(0, 0, 1), seg=20)      # l'addome ad anelli
    Q = spline(path, 40)
    for k in range(4, 38, 4): [ball(p, ACIDO, Q[k] + V(0, s * (24 - k * 0.32), 2), (5, 2.6, 3), seg=12, ring=8) for s in SY]; cyl(p, OSSO, Q[k] + V(0, 0, 18 - k * 0.22), Q[k] + V(-9, 0, 34 - k * 0.26), 3, 0.3, 7, 0.02)
    for x in (22, -36): ring_tube(p, OSSO, [V(x + 25 * C(a), 21 * SN(a), 176 + 3 * C(2 * a)) for a in np.arange(26) / 26 * PI2], 4, 8); ball(p, CARNE_V, (x, 0, 172), (24, 20, 8)); [tube(p, OSSO, [V(x + 22, s * 14, 174), V(x + 32, s * 16, 192), V(x + 24, s * 12, 206)], 3.6, 1.2, 8, 12) for s in SY]      # le due selle vive
    for s in SY:
        for k in range(4): cyl(p, OSSO, (46 - k * 24, s * 42, 148), (34 - k * 24, s * 64, 164), 5, 0.6, 7, 0.02)
        for x in (20, -28): ball(p, TEND, (x, s * 36, 160), (15, 13, 12)); [tube(p, CARNE_V, [V(x + 6 * C(a), s * (34 + 8 * SN(a)), 158 + 9 * SN(a)), V(x + 14 * C(a), s * (44 + 8 * SN(a)), 160 + 12 * SN(a))], 2.6, 1.6, 6) for a in np.arange(6) / 6 * PI2]
        grid_plate(p, LACCA, lambda u, v: (lambda a: (V(58 - 104 * u, s * SN(a) * (52 - 6 * u), 128 + C(a) * (55 - 6 * u)), V(0, s * SN(a), C(a))))(math.radians(52 + 50 * v + 8 * SN(u * PI))), 20, 10, 5, trim=OSSO, trim_r=1.5)
    setole(p, (0, 0, 128), (75, 50, 52), 260, 3, 11, -0.5); setole(p, (62, 0, 128), (31, 27, 27), 90, 4, 9, -0.6); return p


def libe_testa():
    """Due occhi enormi, mandibole a tenaglia, la gola che sputa. Origine sul collo; bocca a x ~70."""
    p = Pezzo(); ball(p, LACCA_C, (26, 0, 0), (26, 24, 24)); occ = Mat((0.035, 0.075, 0.030), 0.10, 0.25, edge=(0.14, 0.30, 0.08), glow=0.02, var=0.9)
    for s in SY:
        occhio(p, (28, s * 25, 13), (29, 26, 28), rot(0, s * 16, 0), occ); ring_tube(p, OSSO, [V(28, s * 25, 13) + rot(0, s * 16, 0) @ V(27 * C(a), -s * 9, 26 * SN(a)) for a in np.arange(30) / 30 * PI2], 1.6, 6)
        tube(p, OSSO, [V(44, s * 12, -16), V(64, s * 24, -22), V(80, s * 18, -26), V(88, s * 5, -28)], 6.4, 0.6, 10, 20); [cyl(p, OSSO, (62 + k * 9, s * (21 - k * 2), -23), (64 + k * 9, s * (11 - k * 2), -24), 2.4, 0.3, 6, 0.02) for k in range(3)]
        tube(p, LACCA_C, [V(42, s * 7, 30), V(62, s * 12, 46), V(78, s * 14, 48)], 2.0, 0.6, 7, 12)
    ball(p, CARNE_V, (46, 0, -16), (17, 12, 11)); ball(p, ACIDO, (60, 0, -17), (6, 6, 5)); [ball(p, BUIO, (50, dy, 24 - abs(dy) * 0.3), 3.6, seg=12, ring=8) for dy in (-7, 0, 7)]; setole(p, (26, 0, 0), (27, 25, 25), 90, 5, 8, -0.9); return p


def velo(p, L, w, seme, cx=0.0):
    """Un'ala di velo con le nervature, aperta verso +Y. Origine all'attacco."""
    vel = Mat((0.24, 0.285, 0.165), 0.10, 0.0, glow=0.03, edge=(0.46, 0.50, 0.28), var=0.9); f = lambda u, v: V(cx * u * L + (v - 0.42) * w * (0.25 + 0.80 * SN(min(1, u * 0.93 + 0.07) * PI) ** 0.6), 4 + L * u, 3 * SN(u * 7 + v * 4) + 6 * u * u); grid_plate(p, vel, lambda u, v: (f(u, v), V(0, 0, 1)), 40, 12, 0.8, trim=LACCA_C, trim_r=2.2); rs = np.random.RandomState(seme)
    for v in (0.14, 0.3, 0.46, 0.64, 0.82): tube(p, LACCA_C, [f(u, v) + V(0, 0, 0.6) for u in np.linspace(0.0, 0.96, 22)], 2.4 if v < 0.2 else 1.5, 0.5, 6)
    for i in range(26): u = 0.08 + 0.86 * i / 26; v = rs.uniform(0.1, 0.62); tube(p, LACCA_C, [f(u, v) + V(0, 0, 0.6), f(min(0.97, u + 0.02), v + 0.17) + V(0, 0, 0.6)], 0.8, 0.8, 5)
    ball(p, ACIDO, f(0.90, 0.22) + V(0, 0, 1), (w * 0.09, L * 0.028, 1.8), seg=14, ring=8)


def libe_ala(): p = Pezzo(); velo(p, 330, 74, 1, 0.10); return p
def libe_ala_dietro(): p = Pezzo(); velo(p, 290, 92, 2, -0.16); return p


def libe_coda():
    """Il pungiglione che lancia aghi. Origine sull'ultimo anello, punta all'indietro e in basso."""
    p = Pezzo(); ball(p, LACCA_C, (-10, 0, -2), (22, 16, 15)); tube(p, OSSO, [V(-20, 0, -4), V(-44, 0, -12), V(-58, 0, -30), V(-56, 0, -52)], 8.5, 0.5, 12, 24); ball(p, ACIDO, (-16, 0, -14), (10, 8, 7)); [tube(p, OSSO, [V(-14, s * 10, 0), V(-38, s * 24, 4), V(-54, s * 18, 2)], 4.4, 0.5, 8, 14) for s in SY]; return p


def libe_zampa():
    p = Pezzo(); q = [V(0, 0, 0), V(4, 26, 10), V(8, 42, -26), V(12, 34, -66), V(16, 26, -88)]; tube(p, LACCA, q[:2], 6, 5, 10); tube(p, LACCA_C, q[1:3], 5, 3.6, 10); tube(p, LACCA, q[2:4], 3.8, 2.6, 10); tube(p, OSSO, q[3:], 2.8, 0.6, 8); [ball(p, TEND, a, 5.4, seg=12, ring=8) for a in q[1:3]]
    for k in range(5): u = k / 5; a = q[2] + (q[3] - q[2]) * u; cyl(p, OSSO, a, a + V(3, -9, -4), 1.6, 0.2, 6, 0.02)
    return p


# ================================================================ LA FONDERIA VOLANTE (24 m)
def fond_scafo():
    """Un'acciaieria che vola: la bocca del forno davanti, il ventre aperto con le gru, le ciminiere. z 0 = la pancia."""
    p = Pezzo(); X0, X1 = -1150, 1050
    for s in SY:
        for k in range(8):      # i fianchi: grandi piastre inclinate, sfalsate
            x = X0 + 130 + k * 268; lamiera(p, (x, s * 440, 400), (256, 24, 300), R=rot(0, 0, s * -9), mat=ROSSO if (k + (s > 0)) % 3 else ROSSO_S); lamiera(p, (x + 20, s * 470, 196), (250, 20, 150), R=rot(0, 0, s * 16), mat=FERRO if k % 2 else ROSSO_S); tube(p, FERRO_S, [V(x - 132, s * 424, 560), V(x - 132, s * 470, 280), V(x - 132, s * 430, 110)], 15, 15, 8)
            if k % 2 == 0: box(p, BRACE, (x, s * 455, 330), (120, 14, 20), bev=0.1); lamiera(p, (x, s * 466, 352), (150, 12, 16), R=rot(0, 0, s * 24), mat=FERRO)
        tube(p, FERRO, [V(X0, s * 420, 560), V(X1 - 60, s * 420, 560)], 24, 24, 10); tube(p, OTTONE, [V(X0 + 60, s * 500, 300), V(-200, s * 510, 290), V(300, s * 510, 300), V(X1 - 120, s * 470, 320)], 17, 17, 12, 30); tube(p, FERRO_S, [V(X0 + 60, s * 480, 240), V(X1 - 160, s * 470, 250)], 11, 11, 10)
        lamiera(p, (0, s * 400, 96), (2100, 110, 26), mat=FERRO)      # le due rotaie della pancia: in mezzo e' vuoto
        for k in range(7): x = -900 + k * 290; tube(p, FERRO_S, [V(x, s * 350, 110), V(x, s * 230, 210), V(x, 0, 250)], 13, 13, 8)
    lamiera(p, (-60, 0, 575), (2080, 840, 30), mat=FERRO); lamiera(p, (-60, 0, 262), (2060, 800, 18), mat=FERRO_S)
    for k in range(9): x = X0 + 110 + k * 250; box(p, FERRO_S, (x, 0, 594), (22, 850, 16), bev=0.1)
    for s in SY: ferraglia(p, -1000, 760, s * 458, 330, 520, 26, 40 + s, k=1.5); ferraglia(p, -1000, 760, s * 482, 150, 250, 16, 50 + s, k=1.3)
    for s in SY: ferraglia(p, -1000, 380, 592, s * 300 - 90, s * 300 + 90, 16, 60 + s, "z", 1.5)
    for k in range(11):      # la ringhiera del ponte
        for s in SY: x = -1080 + k * 200; cyl(p, FERRO_S, (x, s * 405, 590), (x, s * 405, 668), 5, 5, 8)
    for s in SY: [tube(p, FERRO, [V(-1080, s * 405, z), V(920, s * 405, z)], 4.5, 4.5, 8) for z in (634, 668)]
    # la bocca: un forno rotondo coi denti
    cyl(p, FERRO, (900, 0, 380), (1090, 0, 370), 300, 262, 40, 0.10); cyl(p, FERRO_S, (1080, 0, 370), (1112, 0, 369), 280, 268, 40, 0.15); cyl(p, BUIO, (1085, 0, 370), (1114, 0, 370), 226, 222, 36, 0.05); cyl(p, BRACE, (1090, 0, 370), (1117, 0, 370), 196, 186, 34, 0.05)
    for i in range(16): a = i / 16 * PI2 + 0.1; q = V(0, C(a), SN(a)); cyl(p, ACCIAIO, V(1106, 0, 370) + q * 232, V(1150, 0, 370) + q * 128, 30, 3, 8, 0.03)
    for i in range(20): a = i / 20 * PI2; ball(p, CROMO, (1108, C(a) * 262, 370 + SN(a) * 262), 9, seg=8, ring=6)
    for k in range(7): y = (k - 3) * 58; h = math.sqrt(max(1, 215 ** 2 - y * y)); cyl(p, FERRO, (1120, y, 370 - h), (1120, y, 370 + h), 8, 8, 8)
    # la plancia sopra, con l'occhio
    lamiera(p, (640, 0, 664), (420, 430, 150), mat=ROSSO, bev=0.10, taper=0.86); lamiera(p, (640, 0, 752), (450, 440, 22), mat=FERRO); box(p, BUIO, (846, 0, 690), (22, 320, 44), bev=0.1); [box(p, LENTE, (850, y, 690), (20, 84, 34), bev=0.1) for y in (-104, 0, 104)]
    ball(p, CARNE_V, (640, 0, 768), (120, 96, 60), disp=lambda d: 1 + 0.10 * rum(*(d * 40), 0.08)); ball(p, OSSO, (706, 0, 786), (54, 54, 48)); ball(p, BRACE, (748, 0, 792), (18, 26, 26)); ball(p, BUIO, (763, 0, 794), (6, 8, 18)); [tube(p, CARNE_V, [V(640 + 50 * C(a), 66 * SN(a), 775), V(600 + 80 * C(a), 150 * SN(a), 762), V(560 + 90 * C(a), 230 * SN(a), 700)], 13, 4, 8, 18) for a in np.linspace(-1.9, 1.9, 7)]
    # le ciminiere e il crogiolo
    for i, (x, y, h, r) in enumerate(((-300, 190, 420, 62), (-300, -190, 360, 62), (-560, 190, 340, 52), (-560, -190, 440, 52), (-800, 0, 380, 70))):
        cyl(p, FERRO, (x, y, 580), (x, y, 600 + h * 0.5), r, r * 0.88, 26, 0.05); cyl(p, ROSSO_S, (x, y, 600 + h * 0.5), (x - 14, y, 600 + h), r * 0.84, r * 0.74, 26, 0.05); [cyl(p, FERRO_S, (x - 14 * u, y, 600 + h * u), (x - 14 * u, y, 616 + h * u), r * 0.98, r * 0.98, 26, 0.15) for u in (0.12, 0.5, 0.94)]; cyl(p, BUIO, (x - 14, y, 598 + h), (x - 14, y, 604 + h), r * 0.62, r * 0.62, 20); cyl(p, BRACE, (x - 14, y, 596 + h), (x - 14, y, 605.5 + h), r * 0.5, r * 0.4, 18)
    for s in SY: catena(p, (420, s * 250, 700), (-240, s * 250, 860), 30, 17, 60); [cyl(p, OTTONE, (-1040 + k * 110, s * 300, 600), (-1040 + k * 110, s * 300, 690), 42, 42, 20, 0.18) for k in range(3)]
    lamiera(p, (X0 - 10, 0, 420), (40, 800, 320), mat=ROSSO_S); [cyl(p, FERRO, (X0 - 20, y, 420), (X0 - 110, y, 420), 86, 104, 28, 0.08) for y in (-230, 0, 230)]; [cyl(p, BRACE, (X0 - 100, y, 420), (X0 - 112, y, 420), 84, 80, 26, 0.05) for y in (-230, 0, 230)]
    # le gru della pancia: quattro coppie di catene (il mezzo appeso lo mette il gioco)
    for x in (520, -40, -600):
        for s in SY: cyl(p, FERRO, (x - 40, s * 170, 236), (x + 40, s * 170, 236), 38, 38, 22, 0.15); catena(p, (x, s * 170, 206), (x, s * 170, 20), 9, 17, 0); tube(p, ACCIAIO, [V(x, s * 170, 24), V(x, s * 170, -14), V(x + 26, s * 170, -36), V(x + 46, s * 170, -14)], 10, 5, 8, 16)
    return p


def fond_rotore():
    """Una delle quattro turbine: anello corazzato, pale-mannaia. Origine al centro, gira su Z (l'anello e' tondo)."""
    p = Pezzo(); band_ring(p, ROSSO, (0, 0, 0), 292, 90, 26, seg=56); [cyl(p, FERRO, (C(a) * 306, SN(a) * 306, -52), (C(a) * 306, SN(a) * 306, 52), 13, 13, 8, 0.2) for a in np.arange(18) / 18 * PI2]; [ring_tube(p, FERRO_S, anello((0, 0, z), 296, 60, "z"), 13, 8) for z in (-48, 48)]
    cyl(p, FERRO, (0, 0, -54), (0, 0, 46), 66, 58, 28, 0.12); cyl(p, OTTONE, (0, 0, 46), (0, 0, 74), 32, 14, 20, 0.15); cyl(p, BRACE, (0, 0, -60), (0, 0, -53), 46, 50, 24)
    for i in range(7): a = i / 7 * PI2; lama(p, (C(a) * 50, SN(a) * 50, 0), (C(a) * 278, SN(a) * 278, 0), 92, (-SN(a) * 0.5, C(a) * 0.5, 1), ACCIAIO, 5, CROMO, 6)
    return p


def fond_braccio():
    """Il braccio che regge la turbina (destra): dalla fiancata al mozzo, 360 cm fuori."""
    p = Pezzo(); lamiera(p, (0, 60, 0), (190, 180, 60), mat=ROSSO); [tube(p, FERRO, [V(x, 0, 30), V(x * 0.5, 150, -30), V(0, 380, -66)], 26, 20, 10, 16) for x in (80, -80)]; cyl(p, CROMO, (0, 60, 50), (0, 300, -40), 14, 14, 14); cyl(p, FERRO, (0, 380, -100), (0, 380, -52), 60, 52, 24, 0.15); [tube(p, FERRO_S, [V(0, 380, -80), V(C(a) * 296, 380 + SN(a) * 296, -58)], 13, 11, 8) for a in np.arange(5) / 5 * PI2 + 0.3]; return p


def fond_torre():
    """Una torre grossa coi due cannoni lunghi. Origine sulla ralla; bocca a x ~330."""
    p = Pezzo(); cyl(p, FERRO, (0, 0, 0), (0, 0, 18), 118, 112, 36, 0.15); loft(p, ROSSO, [V(0, 0, 18), V(4, 0, 60), V(0, 0, 100)], [(108, 98), (100, 88), (70, 62)], ref=(1, 0, 0), seg=30, exp=3.2); lamiera(p, (92, 0, 60), (26, 156, 74), R=rot(-16, 0, 0), mat=ROSSO_S); cyl(p, FERRO_S, (-24, 0, 98), (-24, 0, 112), 34, 28, 20, 0.2)
    for s in SY: cyl(p, FERRO_S, (90, s * 40, 58), (190, s * 40, 62), 23, 20, 24, 0.08); cyl(p, ACCIAIO, (190, s * 40, 62), (306, s * 40, 67), 14, 13, 22); cyl(p, FERRO, (290, s * 40, 66), (334, s * 40, 68), 20, 22, 22, 0.12); cyl(p, BUIO, (333, s * 40, 68), (335, s * 40, 68), 12, 12, 16); [cyl(p, FERRO, (214 + k * 22, s * 40, 63 + k), (222 + k * 22, s * 40, 63.4 + k), 17, 17, 18, 0.15) for k in range(3)]
    catena(p, (-80, 74, 40), (60, 86, 40), 11, 9, 10); return p


def fond_rampa():
    """La rampa di poppa. Origine sul cardine, scende all'indietro."""
    p = Pezzo(); lamiera(p, (-230, 0, 0), (460, 640, 26), mat=FERRO); [box(p, FERRO_S, (-40 - k * 52, 0, 16), (14, 600, 9), bev=0.2) for k in range(8)]; [lamiera(p, (-230, s * 316, 34), (450, 22, 60), mat=ROSSO) for s in SY]; [cyl(p, ACCIAIO, (-462, (k - 4.5) * 62, 0), (-506, (k - 4.5) * 62, -8), 22, 3, 8, 0.03) for k in range(10)]; return p


# ================================================================ LA BASILICA CELESTE (24 m)
def basi_navata():
    """Una cattedrale che non tocca terra: sotto finisce in guglie rovesciate e lampadari. z 0 = la punta piu' bassa della roccia."""
    p = Pezzo(); Z = 330; pietra(p, (0, 0, Z), (1800, 620, 70), 2, fitta=26); pietra(p, (0, 0, Z + 46), (1700, 560, 30), 3, fitta=22)
    for s in SY:
        for k in range(7):
            x = -690 + k * 230; arco(p, x, s * 208, Z + 70, 128, 330, r=11, vetro=20 + k + s); pietra(p, (x + 115, s * 216, Z + 220), (46, 60, 320), 10 + k); guglia(p, (x + 115, s * 300, Z + 210), 210, 20); tube(p, MARMO, [V(x + 115, s * 292, Z + 60), V(x + 115, s * 296, Z + 220), V(x + 115, s * 256, Z + 330), V(x + 115, s * 214, Z + 372)], 17, 13, 10, 24)
        fregio(p, [V(-840, s * 285, Z + 62), V(840, s * 285, Z + 62)], 5); lettere(p, -820, 820, s * 311, Z, 52, 44, 6 + s, giu=True); fregio(p, [V(-860, s * 311, Z + 28), V(860, s * 311, Z + 28)], 4); fregio(p, [V(-860, s * 311, Z - 28), V(860, s * 311, Z - 28)], 4)
        grid_plate(p, MARMO_D, lambda u, v: (V(-800 + 1600 * u, s * (232 - 232 * v), Z + 392 + 210 * v ** 0.9), V(0, s * 0.7, 0.7)), 44, 14, 12, trim=ORO, trim_r=4)
    pietra(p, (0, 0, Z + 225), (1560, 400, 330), 5, fitta=24)
    for k in range(17): cyl(p, ORO, (-800 + k * 100, 0, Z + 598), (-800 + k * 100, 0, Z + 690 if k % 2 else Z + 652), 7, 0.8, 7, 0.02)
    # la cupola col lanternino al centro
    cyl(p, MARMO, (-120, 0, Z + 520), (-120, 0, Z + 690), 196, 190, 40, 0.06); [arco(p, -120 + C(a) * 192, SN(a) * 192, Z + 560, 44, 100, r=5, asse="x") if False else cyl(p, MARMO, (-120 + C(a) * 200, SN(a) * 200, Z + 530), (-120 + C(a) * 200, SN(a) * 200, Z + 690), 13, 12, 12) for a in np.arange(16) / 16 * PI2]
    shell(p, MARMO_D, (-120, 0, Z + 690), 200, (0, 360), (0, 88), 14, nu=48, nv=18); [tube(p, ORO, [V(-120 + C(a) * 204 * C(e), SN(a) * 204 * C(e), Z + 690 + 206 * SN(e)) for e in np.linspace(0, 1.5, 14)], 5, 3, 7) for a in np.arange(12) / 12 * PI2]; guglia(p, (-120, 0, Z + 880), 260, 34)
    # la facciata: portale, rosone (pezzo a parte), statue di angeli
    pietra(p, (800, 0, Z + 250), (70, 520, 400), 8, fitta=20); [arco(p, 838, y, Z + 64, w, h, r=10, vetro=int(y + 200), asse="x") for y, w, h in ((0, 150, 210), (-170, 90, 160), (170, 90, 160))]
    # sotto: guglie rovesciate, la roccia strappata dalla terra, la luce
    for i, (x, y, h, r) in enumerate(((0, 0, 330, 110), (330, 80, 240, 80), (-340, -70, 270, 90), (620, -60, 190, 66), (-660, 60, 200, 70), (160, -170, 170, 52), (-170, 180, 180, 54))): cyl(p, MARMO, (x, y, Z - 30), (x, y, Z - h * 0.55), r, r * 0.5, 12, 0.04); cyl(p, MARMO_D, (x, y, Z - h * 0.55), (x, y, Z - h), r * 0.5, 2, 12, 0.02); ring_tube(p, ORO, anello((x, y, Z - h * 0.52), r * 0.58, 26, "z"), 6, 8); ball(p, LUCE, (x, y, Z - h * 0.40), (r * 0.74, r * 0.74, 9), seg=22, ring=8)
    return p


def basi_campanile():
    p = Pezzo(); pietra(p, (0, 0, 190), (150, 150, 420), 4, fitta=18); [arco(p, 0, s * 77, 250, 76, 130, r=6) for s in SY]; [arco(p, s * 77, 0, 250, 76, 130, r=6, asse="x") for s in SY]; ring_tube(p, ORO, [V(x, y, 404) for x, y in ((80, 80), (0, 84), (-80, 80), (-84, 0), (-80, -80), (0, -84), (80, -80), (84, 0))], 6, 8); guglia(p, (0, 0, 400), 420, 62); [guglia(p, (x * 66, y * 66, 396), 150, 14) for x in SY for y in SY]
    loft(p, OTTONE, [V(0, 0, 330), V(0, 0, 306), V(0, 0, 268), V(0, 0, 256)], [(12, 12), (26, 26), (36, 36), (44, 44)], ref=(1, 0, 0), seg=24); cyl(p, MARMO, (0, 0, -20), (0, 0, -190), 64, 6, 12, 0.03); ring_tube(p, ORO, anello((0, 0, -30), 66, 26, "z"), 6, 8); return p


def basi_ala(): p = Pezzo(); ala(p, 1000, 17, 300, k=3.0); return p


def basi_rosone():
    """Il rosone grande: da qui parte il raggio. Origine al centro, guarda +X."""
    p = Pezzo(); q = MZ.pz("MZ_O2_Rosone"); p.join(q, None, V(0, 0, 0), 1.9); [cyl(p, ORO, V(6, C(a) * 160, SN(a) * 160), V(20, C(a) * (236 if i % 2 else 200), SN(a) * (236 if i % 2 else 200)), 10, 1, 6, 0.02) for i, a in enumerate(np.arange(24) / 24 * PI2)]; return p


def basi_anello():
    """L'aureola che circonda la cupola: due cerchi di scrittura d'oro. Origine al centro, gira su Z."""
    p = Pezzo(); [band_ring(p, ORO, (0, 0, z), r, w, 12, seg=80) for z, r, w in ((0, 640, 30), (0, 590, 12))]; [cyl(p, ORO, (C(a) * 640, SN(a) * 640, 0), (C(a) * (760 if i % 4 == 0 else 700), SN(a) * (760 if i % 4 == 0 else 700), 0), 13, 1.5, 6, 0.02) for i, a in enumerate(np.arange(48) / 48 * PI2)]; [ball(p, LUCE, (C(a) * 615, SN(a) * 615, 0), (20, 20, 9), seg=14, ring=8) for a in np.arange(16) / 16 * PI2]; return p


def basi_faro():
    """Il prisma sotto la pancia da cui scendono altari e squadre. Origine in alto."""
    p = Pezzo(); cyl(p, ORO, (0, 0, 10), (0, 0, -20), 90, 74, 30, 0.12); [tube(p, ORO, [V(C(a) * 70, SN(a) * 70, -16), V(C(a) * 92, SN(a) * 92, -70), V(C(a) * 40, SN(a) * 40, -130)], 6, 4, 8, 16) for a in np.arange(8) / 8 * PI2]; ball(p, LUCE, (0, 0, -70), (56, 56, 50), seg=26, ring=16); return p


# ================================================================ LA REGINA VOLANTE (24 m)
def reg_torace():
    p = Pezzo(); Z = 420; ball(p, LACCA, (180, 0, Z), (330, 230, 210), exp=2.3, seg=40, ring=26, disp=lambda d: 1 + 0.03 * SN(d[0] * 20) + 0.03 * rum(*(d * 30), 0.1)); ball(p, TEND, (460, 0, Z - 10), (130, 110, 110)); ball(p, CARNE_V, (150, 0, Z - 130), (260, 150, 110)); ball(p, TEND, (-140, 0, Z), (110, 90, 90))
    for k in range(6): x = 400 - k * 92; w = math.sqrt(max(0.05, 1 - ((x - 180) / 345) ** 2)); tube(p, LACCA_C, [V(x, SN(a) * 236 * w, Z + C(a) * 216 * w) for a in np.linspace(-2.0, 2.0, 30)], 22, 22, 9); [cyl(p, OSSO, (x, s * 120 * w, Z + 185 * w), (x - 50, s * 170 * w, Z + 270 * w + 30), 19, 2, 9, 0.02) for s in SY]; [ball(p, ACIDO, (x - 40, s * 224 * w, Z - 20), (22, 10, 16), seg=16, ring=10) for s in SY]
    grid_plate(p, LACCA, lambda u, v: (lambda a: (V(520 - 240 * u, SN(a) * (170 + 80 * SN(u * 2)), Z + 40 + C(a) * (170 + 50 * SN(u * 2))), V(0.2, SN(a), C(a))))(math.radians(-80 + 160 * v)), 22, 34, 16, trim=OSSO, trim_r=9)
    setole(p, (180, 0, Z), (334, 234, 214), 420, 6, 48, -0.45, r=2.6); setole(p, (460, 0, Z - 10), (133, 113, 113), 120, 7, 40, -0.6, r=2.2)
    # il nido sul dorso: dove stanno chi guida e la squadra
    ring_tube(p, OSSO, [V(120 + 150 * C(a), 96 * SN(a), Z + 214 + 14 * C(2 * a)) for a in np.arange(44) / 44 * PI2], 18, 10); ball(p, CARNE_V, (120, 0, Z + 192), (146, 92, 26)); [tube(p, TEND, [V(120 + 150 * C(a), 96 * SN(a), Z + 214), V(120 + 118 * C(a), 74 * SN(a), Z + 236), V(120 + 80 * C(a), 50 * SN(a), Z + 208)], 8, 3, 7, 12) for a in np.arange(12) / 12 * PI2]
    for s in SY:
        for x in (300, 60): ball(p, TEND, (x, s * 170, Z + 120), (66, 56, 50))
        for k in range(3): ball(p, TEND, (360 - k * 170, s * 170, Z - 120), (50, 44, 44))
    for k in range(8): x = 330 - k * 62; tube(p, LARVA, [V(x, 40 * SN(k * 2.1), Z - 220), V(x + 6, 50 * SN(k * 2.1), Z - 290), V(x, 46 * SN(k * 2.1), Z - 350 - 30 * (k % 3))], 6, 2, 6, 14)      # i fili di seta
    return p


def reg_testa():
    """La regina: corona di corna, occhi a grappolo, mandibole, la bocca che vomita acido. Origine sul collo; bocca a x ~250."""
    p = Pezzo(); ball(p, LACCA, (110, 0, 0), (130, 96, 90), exp=2.3, seg=34, ring=22); shell(p, LACCA_C, (112, 0, 4), (142, 106, 100), (-75, 75), (8, 78), 10, trim=OSSO, trim_r=5, nu=26, nv=16)
    for i in range(9): a = (i - 4) * 0.36; q = V(20, SN(a) * 92, 70 + C(a) * 26); tube(p, OSSO, [q, q + V(-26, SN(a) * 46, 80), q + V(-60, SN(a) * 60, 150 + 70 * C(a))], 17, 1.5, 10, 20)      # la corona
    for s in SY:
        for x, y, z, r in ((180, 62, 30, 26), (152, 82, 10, 21), (200, 44, 6, 17), (172, 70, -14, 15), (214, 30, 34, 13)): occhio(p, (x, s * y, z), (r, r, r), None, Mat((0.030, 0.040, 0.022), 0.08, 0.2, var=0.8), 0.24); ball(p, ACIDO, (x + r * 0.55, s * (y + r * 0.42), z + r * 0.5), r * 0.32, seg=10, ring=7)
        tube(p, OSSO, [V(180, s * 50, -46), V(250, s * 100, -64), V(320, s * 84, -80), V(352, s * 24, -90)], 26, 2, 12, 28); [cyl(p, OSSO, (262 + k * 26, s * (94 - k * 6), -68 - k * 4), (268 + k * 24, s * (58 - k * 8), -70 - k * 4), 9, 1, 7, 0.02) for k in range(3)]
        tube(p, LACCA_C, [V(190, s * 34, 74), V(300, s * 80, 170), V(430, s * 130, 180), V(520, s * 150, 130)], 9, 2, 8, 30)
    setole(p, (110, 0, 0), (133, 99, 93), 160, 8, 34, -0.7, r=2.0)
    ball(p, CARNE_V, (206, 0, -44), (56, 42, 34)); ball(p, ACIDO, (246, 0, -48), (22, 24, 16)); [tube(p, CARNE_V, [V(230, y, -66), V(262, y * 1.4, -100), V(256, y * 1.6, -136)], 9, 2, 8, 14) for y in (-26, -9, 9, 26)]; return p


def reg_addome():
    """Il ventre pieno di uova: anelli di corazza sopra, sacca tesa e trasparente sotto. Origine all'attacco, va all'indietro."""
    p = Pezzo(); sac = Mat((0.42, 0.34, 0.16), 0.20, 0.0, edge=(0.72, 0.62, 0.30), glow=0.06, var=0.6); L = 980; r = lambda u: 236 * SN(min(1, u * 0.86 + 0.10) * PI) ** 0.62; path = lambda u: V(-L * u, 0, 30 * SN(u * PI) - 90 * u * u); U = np.linspace(0, 1, 44)
    loft(p, sac, [path(u) - V(0, 0, 12) for u in U], [(max(6, r(u) * (0.94 + 0.03 * SN(u * 55))), max(6, r(u) * (0.92 + 0.03 * SN(u * 55)))) for u in U], ref=(0, 0, 1), seg=34)
    for k in range(8): grid_plate(p, LACCA, lambda u, v, k=k: (lambda w, a: (path(w) + V(0, SN(a) * (r(w) + 14 + 12 * u), C(a) * (r(w) + 14 + 12 * u)), V(-0.1, SN(a), C(a))))(0.05 + (k + u * 1.12) / 8 * 0.86, math.radians(-96 + 192 * v)), 8, 30, 9, trim=OSSO, trim_r=5)
    rs = np.random.RandomState(4)
    for i in range(46): u = 0.12 + 0.76 * (i / 46); a = math.radians(rs.uniform(112, 248)); q = path(u) + V(0, SN(a), C(a)) * (r(u) * 0.90 - 8); ball(p, LARVA if i % 3 else ACIDO, q, (34, 26, 26), seg=14, ring=10)      # le uova che spingono sulla pelle
    for k in range(7): u = 0.12 + k * 0.12; cyl(p, OSSO, path(u) + V(0, 0, r(u) + 16), path(u) + V(-50, 0, r(u) + 96), 18, 2, 9, 0.02)
    tube(p, OSSO, [path(0.97), path(1.0) + V(-90, 0, -40), path(1.0) + V(-130, 0, -130)], 34, 2, 12, 20); return p


def reg_ala(): p = Pezzo(); velo(p, 1180, 330, 5, 0.14); return p
def reg_ala_dietro(): p = Pezzo(); velo(p, 940, 330, 6, -0.22); return p


def reg_zampa():
    """Una zampa lunga che pende e afferra i mezzi. Origine all'anca (destra), piede a z ~-430."""
    p = Pezzo(); q = [V(0, 0, 0), V(16, 170, 90), V(20, 260, -120), V(30, 200, -330), V(60, 170, -430)]; [ball(p, TEND, a, 34 - 6 * i, seg=18, ring=12) for i, a in enumerate(q[1:4])]
    loft(p, LACCA, [q[0], (q[0] + q[1]) / 2 + V(0, 0, 14), q[1]], [(36, 30), (44, 36), (26, 24)], ref=(1, 0, 0), seg=18); loft(p, LACCA_C, [q[1], (q[1] + q[2]) / 2 + V(0, 16, 0), q[2]], [(28, 24), (32, 26), (18, 17)], ref=(1, 0, 0), seg=18); loft(p, LACCA, [q[2], (q[2] + q[3]) / 2, q[3]], [(20, 18), (24, 18), (12, 12)], ref=(1, 0, 0), seg=16)
    for k in range(7): u = k / 7; a = q[2] + (q[3] - q[2]) * u; cyl(p, OSSO, a, a + V(6, -44, -14), 9, 1, 7, 0.02)
    for s in SY: tube(p, OSSO, [q[3], q[3] + V(24, s * 26, -50), q[3] + V(20, s * 10, -112)], 13, 1, 9, 16)
    return p


PEZZI = {
    "tritacarne": {"MZ_R3_Corpo": (trita_corpo, 21000), "MZ_R3_Rotore": (trita_rotore, 6000), "MZ_R3_Sega": (trita_sega, 4000), "MZ_R3_Elica": (trita_elica, 1200), "MZ_R3_Cannone": (trita_cannone, 4000)},
    "trono": {"MZ_O3_Corpo": (trono_corpo, 18000), "MZ_O3_Ala": (trono_ala, 8000), "MZ_O3_AlaBassa": (trono_ala_bassa, 6000), "MZ_O3_Aureola": (trono_aureola, 4500), "MZ_O3_Lancia": (trono_lancia, 2200)},
    "libellula": {"MZ_V3_Corpo": (libe_corpo, 20000), "MZ_V3_Testa": (libe_testa, 14000), "MZ_V3_Ala": (libe_ala, 3500), "MZ_V3_AlaDietro": (libe_ala_dietro, 3500), "MZ_V3_Coda": (libe_coda, 2500), "MZ_V3_Zampa": (libe_zampa, 1500)},
    "fonderia": {"MZ_R4_Scafo": (fond_scafo, 56000), "MZ_R4_Rotore": (fond_rotore, 6000), "MZ_R4_Braccio": (fond_braccio, 3000), "MZ_R4_Torre": (fond_torre, 5000), "MZ_R4_Rampa": (fond_rampa, 2500)},
    "basilica": {"MZ_O4_Navata": (basi_navata, 48000), "MZ_O4_Campanile": (basi_campanile, 9000), "MZ_O4_Ala": (basi_ala, 9000), "MZ_O4_Rosone": (basi_rosone, 7000), "MZ_O4_Anello": (basi_anello, 5000), "MZ_O4_Faro": (basi_faro, 2500)},
    "regina": {"MZ_V4_Torace": (reg_torace, 26000), "MZ_V4_Testa": (reg_testa, 14000), "MZ_V4_Addome": (reg_addome, 22000), "MZ_V4_Ala": (reg_ala, 3500), "MZ_V4_AlaDietro": (reg_ala_dietro, 3500), "MZ_V4_Zampa": (reg_zampa, 4000)},
}
_fatti = {}


def pz(n):
    if n not in _fatti: _fatti[n] = next(d[n] for d in PEZZI.values() if n in d)[0]()
    return _fatti[n]


def monta(chi):
    L = []; m = lambda n, t=(0, 0, 0), R=None, s=1: L.append((n, t, R, s))
    if chi == "tritacarne": m("MZ_R3_Corpo"); m("MZ_R3_Rotore", (-52, 0, 296)); m("MZ_R3_Sega", (128, 0, 74)); m("MZ_R3_Elica", (-372, 0, 176)); [m("MZ_R3_Cannone", (64, s * 104, 112), None, s) for s in SY]
    if chi == "trono": m("MZ_O3_Corpo", (0, 0, 60)); m("MZ_O3_Aureola", (-104, 0, 330)); [(m("MZ_O3_Ala", (-86, s * 52, 262), None, s), m("MZ_O3_AlaBassa", (-84, s * 50, 180), None, s), m("MZ_O3_Lancia", (60, s * 150, 190), None, s)) for s in SY]
    if chi == "libellula":
        m("MZ_V3_Corpo"); m("MZ_V3_Testa", (84, 0, 130)); m("MZ_V3_Coda", (-376, 0, 116))
        for s in SY: m("MZ_V3_Ala", (20, s * 40, 166), gira(0.12, "x"), s); m("MZ_V3_AlaDietro", (-28, s * 40, 164), gira(0.06, "x"), s); [m("MZ_V3_Zampa", (40 - k * 34, s * 26, 92), gira((k - 1) * -0.4, "z"), s) for k in range(3)]
    if chi == "fonderia":
        m("MZ_R4_Scafo"); m("MZ_R4_Rampa", (-1010, 0, 112), rot(-20, 0, 0)); m("MZ_R4_Torre", (250, 0, 590)); m("MZ_R4_Torre", (-1000, 0, 600), gira(PI, "z"))
        for x in (560, -760): [(m("MZ_R4_Braccio", (x, s * 450, 420), None, s), m("MZ_R4_Rotore", (x, s * 830, 400), None, s)) for s in SY]
        [m("MZ_R4_Torre", (900, s * 380, 575), None, s) for s in SY]
    if chi == "basilica":
        m("MZ_O4_Navata"); m("MZ_O4_Rosone", (850, 0, 760)); m("MZ_O4_Anello", (-120, 0, 1130)); m("MZ_O4_Faro", (250, 0, 300)); m("MZ_O4_Faro", (-480, 0, 300))
        for x in (720, -760): [m("MZ_O4_Campanile", (x, s * 330, 330), None, s) for s in SY]
        for x, a in ((330, 0.10), (-420, -0.12)): [m("MZ_O4_Ala", (x, s * 300, 520), gira(a, "z"), s) for s in SY]
    if chi == "regina":
        m("MZ_V4_Torace"); m("MZ_V4_Testa", (520, 0, 420)); m("MZ_V4_Addome", (-200, 0, 420))
        for s in SY: m("MZ_V4_Ala", (300, s * 170, 560), gira(0.18, "x"), s); m("MZ_V4_AlaDietro", (60, s * 170, 550), gira(0.10, "x"), s); [m("MZ_V4_Zampa", (360 - k * 170, s * 180, 300), gira((k - 1) * -0.35, "z"), s) for k in range(3)]
    return L


VISTA = {"tritacarne": ((-40, 0, 170), 1150, 38, 14), "trono": ((-20, 0, 230), 1250, 32, 6), "libellula": ((-90, 0, 130), 1150, 38, 26), "fonderia": ((0, 0, 420), 5200, 36, 12), "basilica": ((0, 0, 720), 5600, 36, 4), "regina": ((-150, 0, 430), 5000, 40, 20)}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart = a[0], os.path.abspath(a[1]); clear(); os.makedirs(cart, exist_ok=True)
    for chi in a[2:] or list(PEZZI):
        gr = chi in ("fonderia", "basilica", "regina")
        if modo == "fbx":
            for n, (fn, tri) in PEZZI[chi].items():
                o = to_object(finish(pz(n), 14, 60.0 if gr else 20.0), "SM_" + n); t = sum(len(q.vertices) - 2 for q in o.data.polygons)
                if t > tri: o.modifiers.new("D", 'DECIMATE').ratio = tri / t
                export_fbx([o], cart); print("MEZZI", n, t, flush=True); bpy.data.objects.remove(o)
            continue
        clear(); p = Pezzo()
        for n, t, R, s in monta(chi): p.join(pz(n), (np.diag([1, s, 1]) if s < 0 else np.eye(3)) @ (np.eye(3) if R is None else np.asarray(R)), V(*t))
        P = p.pos(); print("MEZZI", chi, "misure", P.min(0).round(), P.max(0).round(), "facce", len(p.f), flush=True)
        to_object(finish(p, 8, 90.0 if gr else 24.0), chi).data.materials.append(preview_material()); c, d, y, z = VISTA[chi]; photo(os.path.join(cart, "mezzo_%s.png" % chi), c, d, yaw=y, pitch=z, size=(1100, 760), lens=50, sky=(0.20, 0.21, 0.24), samples=20)


if __name__ == "__main__": main()

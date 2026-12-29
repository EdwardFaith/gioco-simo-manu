# EYE IN THE SKY - (Claude delle costruzioni) ESEMPI da far scegliere a Simo: scudi e generatori diversi per fazione, due coppie per ciascuna.
#   blender -b --factory-startup --python Tools/scudi_esempi_blender.py -- <gen|scudo> <RA|RB|OA|OB|VA|VB> <cartella>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vesti_lib import *
from scolpito import scolpisci, rum
import vesti_lib as VL
_m = mandorla
def mandorla(p, c, u, v, n, r, mat=MARMO, luce=LUCE): return _m(p, c, unit(u), unit(v), unit(n), max(np.linalg.norm(v), 6), mat, luce)
rng = np.random.default_rng(7); E3 = np.eye(3)
CHIT = Mat((0.046, 0.050, 0.026), 0.30, 0.15, edge=(0.15, 0.13, 0.07), var=0.4); CARNE = Mat((0.15, 0.034, 0.028), 0.36, 0.0, edge=(0.26, 0.08, 0.06), var=0.5)
PALL = Mat((0.27, 0.165, 0.115), 0.34, 0.0, edge=(0.40, 0.27, 0.19), var=0.35); OSSO_ = Mat((0.32, 0.27, 0.19), 0.5, 0.0, edge=(0.46, 0.41, 0.31), var=0.3)
RAME = Mat((0.30, 0.115, 0.050), 0.34, 0.85, edge=(0.60, 0.28, 0.14), var=0.25); ARCO = Mat((1.0, 0.42, 0.20), 0.3, glow=1.0, var=0.0); ROV = Mat((1.0, 0.17, 0.035), 0.4, glow=0.75, var=0.25)
ACI = Mat((0.34, 0.70, 0.07), 0.2, 0.0, glow=0.80, var=0.3); ANIMA = Mat((1.0, 0.90, 0.72), 0.3, glow=0.95, var=0.0); BUIO = Mat((0.012, 0.011, 0.012), 0.6, 0.1); VENA = Mat((0.17, 0.20, 0.060), 0.25, 0.0, glow=0.12, edge=(0.3, 0.4, 0.1), var=0.3)


# ------------------------------------------------------------------------------------------------ le pelli trasparenti
def pellicola(nome, vs, fs, col, luce, copre):
    """Una pelle di energia: col = colore, luce = quanto brilla, copre = quanto nasconde (per punto)."""
    me = bpy.data.meshes.new(nome); me.from_pydata((np.asarray(vs) * .01 * V(1, -1, 1)).tolist(), [], [tuple(map(int, f)) for f in fs]); n = len(vs)
    for k, a in (("C", np.broadcast_to(col, (n, 3))), ("L", np.stack([np.broadcast_to(luce, n), np.broadcast_to(copre, n), np.zeros(n)], 1))):
        at = me.attributes.new(k, 'FLOAT_VECTOR', 'POINT'); at.data.foreach_set("vector", np.asarray(a, dtype=np.float32).ravel())
    for q in me.polygons: q.use_smooth = True
    o = bpy.data.objects.new(nome, me); bpy.context.scene.collection.objects.link(o); m = bpy.data.materials.new(nome); m.use_nodes = True; m.blend_method = 'BLEND'; m.shadow_method = 'NONE'; m.show_transparent_back = True; nt = m.node_tree; nt.nodes.clear()
    N = lambda t: nt.nodes.new("ShaderNode" + t); lk = nt.links.new
    A, B_ = N("Attribute"), N("Attribute"); A.attribute_name, B_.attribute_name = "C", "L"; S_ = N("SeparateXYZ"); lk(B_.outputs["Vector"], S_.inputs[0]); W = N("LayerWeight"); W.inputs[0].default_value = .28
    k = N("Math"); k.operation = 'MULTIPLY_ADD'; lk(W.outputs["Facing"], k.inputs[0]); k.inputs[1].default_value = 1.5; k.inputs[2].default_value = .45; f = N("Math"); f.operation = 'MULTIPLY'; lk(S_.outputs[0], f.inputs[0]); lk(k.outputs[0], f.inputs[1])
    e = N("Emission"); lk(A.outputs["Vector"], e.inputs[0]); lk(f.outputs[0], e.inputs[1]); t = N("BsdfTransparent"); inv = N("Math"); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1; lk(S_.outputs[1], inv.inputs[1]); c = N("CombineRGB"); [lk(inv.outputs[0], c.inputs[i]) for i in range(3)]; lk(c.outputs[0], t.inputs[0])
    ad = N("AddShader"); lk(e.outputs[0], ad.inputs[0]); lk(t.outputs[0], ad.inputs[1]); out = N("OutputMaterial"); lk(ad.outputs[0], out.inputs[0]); o.data.materials.append(m); return o


class Cupola:
    """La forma dello scudo del gioco: (r/R)^3 + (z/H)^3 = 1."""
    def __init__(s, R, H): s.R, s.H = R, H
    def p(s, a, v):
        a, v = np.asarray(a, float), np.asarray(v, float); z = np.sin(np.clip(v, 0, 1) * PI / 2) ** (2 / 3); r = np.maximum(0, 1 - z ** 3) ** (1 / 3); return np.stack([np.cos(a) * r * s.R, np.sin(a) * r * s.R, z * s.H], -1)
    def n(s, P):
        q = np.stack([np.sign(P[..., 0]) * 0 + P[..., 0] * np.hypot(P[..., 0], P[..., 1]) / s.R ** 3, P[..., 1] * np.hypot(P[..., 0], P[..., 1]) / s.R ** 3, P[..., 2] ** 2 / s.H ** 3], -1); return q / np.maximum(np.linalg.norm(q, axis=-1, keepdims=True), 1e-12)
    def griglia(s, nu, nv):
        a = np.arange(nu) * 2 * PI / nu; v = np.linspace(.0, 1, nv) ** 1.0; A, W = np.meshgrid(a, v, indexing='ij'); P = s.p(A, W).reshape(-1, 3); i, j = np.meshgrid(np.arange(nu), np.arange(nv - 1), indexing='ij'); i, j = i.ravel(), j.ravel(); i2 = (i + 1) % nu
        return A.ravel(), W.ravel(), P, np.stack([i * nv + j, i2 * nv + j, i2 * nv + j + 1, i * nv + j + 1], 1)


def fulmine(p, a, b, r, mat=ARCO, storto=.10, n=26, rami=2, su=None):
    a, b = V(*a), V(*b); L = np.linalg.norm(b - a); t = np.linspace(0, 1, n)[:, None]; Q = a + (b - a) * t; w = np.zeros((n, 3))
    for k in (2, 5, 11): w += np.stack([np.interp(t[:, 0], np.linspace(0, 1, k + 2), np.r_[0, rng.normal(size=k), 0]) for _ in range(3)], 1) * L * storto / k ** .7
    Q = Q + w
    if su is not None: Q = su(Q)
    loft(p, mat, Q, np.linspace(r, r * .55, n), (0, 0, 1), 6)
    for _ in range(rami):
        i = rng.integers(4, n - 5); d = unit(Q[i + 3] - Q[i]) + rng.normal(size=3) * .6; fulmine(p, Q[i], Q[i] + unit(d) * L * rng.uniform(.12, .28), r * .5, mat, storto, 12, 0, su)


def verso(z):
    z = unit(V(*z)); x = unit(np.cross(V(0, 1, 0) if abs(z[1]) < .9 else V(1, 0, 0), z)); return np.stack([x, np.cross(z, x), z], 1)


# ------------------------------------------------------------------------------------------------ SEGUACI
def base_R(p, r=190):
    tornio(p, GHISA, [(.1, 0), (r + 26, 0), (r + 26, 20), (r, 30), (r, 62), (r - 20, 70), (.1, 70)], seg=64, smusso=3); bulloni(p, (0, 0, 20), r + 14, 28); tornio(p, RUGG, [(r - 34, 68), (r - 26, 68), (r - 26, 78), (r - 34, 78)], seg=64); bulloni(p, (0, 0, 70), r - 10, 20, g=3)
    for k in range(8):
        R = Rz(45 * k + 22.5); lastra(p, FERRO if k % 2 else RUGG, R @ V(r + 1, 0, 46), (6, 74, 26), R); tubo(p, [R @ V(r + 60, 0, 8), R @ V(r + 34, 0, 14), R @ V(r + 20, 0, 34), R @ V(r - 4, 0, 44)], 7, OTT)
        for j in (-20, 0, 20): cuscino(p, ROV if k % 2 == 0 else BUIO, R @ V(r + 5, j, 46), (3, 10, 15), R)


def gen_RA():
    """IL VOLANO: una ruota di ferro da cinque metri gira fra due ganasce magnetiche; le bobine sono roventi."""
    p = Pezzo(); base_R(p); C = V(0, 0, 330); RR = Rx(-90)
    tornio(p, FERRO, [(168, -34), (205, -34), (214, -26), (214, 26), (205, 34), (168, 34), (160, 26), (160, -26)], C, 96, RR, 3); tornio(p, OTT, [(214, -12), (221, -12), (221, 12), (214, 12)], C, 96, RR)
    for k in range(48):
        R = RR @ Rz(7.5 * k); cuscino(p, GHISA, C + R @ V(222, 0, 0), (16, 13, 54), R)
        if k % 2 == 0: [cuscino(p, ROV if k % 6 == 0 else RAME, C + R @ V(187, 0, s * 35), (24, 15, 6), R) for s in SY]
    for k in range(6):
        R = RR @ Rz(60 * k); d = R @ V(1, 0, 0); loft(p, FERRO, [C + d * 40, C + d * 100, C + d * 166], [(20, 26), (12, 19), (18, 30)], R @ V(0, 0, 1), 16, exp=5); loft(p, RUGG, [C + d * 60 + R @ V(0, 0, 0), C + d * 145], [(22, 7), (22, 7)], R @ V(0, 0, 1), 12, exp=5); [tornio(p, OTT, [(.1, 0), (5, 0), (5, 4), (.1, 5)], C + d * x + R @ V(0, 0, s * 21), 6, R @ (E3 if s > 0 else Rx(180))) for x in (72, 102, 132) for s in SY]
    tornio(p, GHISA, [(.1, -78), (32, -78), (44, -60), (44, -40), (60, -34), (60, 34), (44, 40), (44, 60), (32, 78), (.1, 78)], C, 48, RR, 3); [tornio(p, ROV, [(12, 0), (25, 0), (25, 5), (12, 5)], C + V(0, s * 78, 0), 40, RR if s > 0 else Rx(90)) for s in SY]
    for s in SY:   # i cavalletti e le ganasce
        for e in SY: loft(p, FERRO, [V(e * 132, s * 96, 66), V(e * 82, s * 92, 200), V(e * 26, s * 88, 316)], [(24, 17), (20, 15), (25, 16)], (0, 1, 0), 16, exp=6); loft(p, RUGG, [V(e * 120, s * 110, 90), V(e * 60, s * 104, 250)], [(9, 4), (9, 4)], (0, 1, 0), 10, exp=6); [bulloni(p, V(e * x, s * 113, z), .1, 1, RR if s > 0 else Rx(90), g=6) for x, z in ((104, 140), (70, 226))]
        cyl(p, FERRO, (-96, s * 90, 175), (96, s * 90, 175), 9, seg=18); tornio(p, GHISA, [(.1, -20), (50, -20), (50, 20), (.1, 20)], C + V(0, s * 92, 0), 40, RR, 3); bulloni(p, C + V(0, s * 113, 0), 39, 10, RR if s > 0 else Rx(90)); 
        G = V(s * 262, 0, 330)
        T_ = np.linspace(0, 1, 34); loft(p, GHISA, spline([V(s * 176, 0, 74), V(s * 276, 0, 130), V(s * 312, 0, 250), G + V(s * 52, 0, 0), V(s * 306, 0, 416), V(s * 262, 0, 500), V(s * 196, 0, 552)], 34), np.stack([np.interp(T_, [0, .3, .8, 1], [60, 54, 46, 36]), np.interp(T_, [0, .3, .8, 1], [36, 32, 28, 15])], 1), (0, 1, 0), 40, exp=6); [loft(p, RUGG, spline([V(s * 200, e * 57, 110), V(s * 270, e * 59, 150), V(s * 300, e * 55, 240)], 14), np.full((14, 2), (4, 9.0)), (0, 1, 0), 12, exp=6) for e in SY]
        for z, x in ((190, 297), (330, 318), (450, 288)):   # le bobine di rame, strette attorno alla ganascia
            for j in range(9): q = (j - 4) * 9.5; loft(p, RAME if j != 4 else ROV, np.array([V(s * x + 46 * np.sign(math.cos(t)) * abs(math.cos(t)) ** .45, 68 * np.sign(math.sin(t)) * abs(math.sin(t)) ** .45, z + q) for t in np.linspace(0, 2 * PI, 41)]), np.full(41, 5.0), (0, 0, 1), 8)
            for e in SY: cuscino(p, FERRO, (s * x, 0, z + e * 50), (108, 150, 10))
        tubo(p, [V(s * 336, 64, 150), V(s * 372, 90, 100), V(s * 300, 130, 40), V(s * 214, 90, 40)], 9, OTT); flessibile(p, [V(s * 340, -50, 420), V(s * 392, -80, 300), V(s * 360, -110, 120), V(s * 210, -96, 44)], 8)
        [fulmine(p, V(s * 196 + s * 20, y, 545), C + RR @ Rz(-90 + s * (38 + 8 * i)) @ V(1, 0, 0) * 228, 2.4) for i, y in enumerate((-20, 18))]
    return p


def gen_RB():
    """LA TORRE DEL FULMINE: una bobina altissima con la testa a ciambella; le saette saltano sui pali attorno."""
    p = Pezzo(); base_R(p, 170); tornio(p, GHISA, [(.1, 68), (118, 68), (126, 80), (118, 118), (96, 130), (.1, 130)], seg=64, smusso=4); bulloni(p, (0, 0, 118), 106, 16)
    for k in range(15): tornio(p, RAME if k % 5 else ROV, [(118 - k * 1.6, 0), (132 - k * 1.6, 0), (132 - k * 1.6, 9), (118 - k * 1.6, 9)], (0, 0, 74 + k * 3.4), 64, None, 3) if k < 11 else None
    tornio(p, BUIO, [(.1, 128), (62, 128), (50, 470), (.1, 470)], seg=48)
    for k in range(38): r = 66 - k * .33; ring_tube(p, RAME if k % 9 else ROV, np.array([(r * math.cos(t), r * math.sin(t), 138 + k * 8.6) for t in np.arange(56) * 2 * PI / 56]), 4.5, 10)
    for k in range(4):   # le costole di ferro col traliccio
        R = Rz(90 * k + 45); loft(p, FERRO, [R @ V(150, 0, 70), R @ V(112, 0, 190), R @ V(88, 0, 340), R @ V(84, 0, 462)], [(12, 15), (9, 12), (8, 10), (10, 13)], R @ V(1, 0, 0), 16, exp=6)
        for z in (170, 262, 354, 440): cuscino(p, GHISA, R @ V(82 + (440 - z) * .09, 0, z), (34, 14, 12), R); bulloni(p, R @ V(100 + (440 - z) * .10, 0, z), .1, 1, R @ Ry(90), g=4)
        tubo(p, [R @ V(168, 30, 60), R @ V(150, 36, 120), R @ V(128, 26, 200), R @ V(104, 14, 252)], 6, OTT)
    for z, r, w, m in ((486, 96, 20, FERRO), (524, 122, 30, FERRO), (566, 88, 20, RUGG)):
        q = np.array([(r * math.cos(t), r * math.sin(t), z) for t in np.arange(72) * 2 * PI / 72]); ring_tube(p, m, q, w, 24)
        for k in range(18): a = 2 * PI * k / 18; d = V(math.cos(a), math.sin(a), 0); ring_tube(p, GHISA, np.array([d * r + V(0, 0, z) + (d * math.cos(t) + V(0, 0, math.sin(t))) * (w + 1.2) for t in np.arange(26) * 2 * PI / 26]), 2.6, 8)
    tornio(p, GHISA, [(.1, 460), (70, 460), (92, 484), (60, 506), (92, 524), (60, 548), (74, 566), (40, 588), (22, 640), (.1, 690)], seg=48, smusso=4); ball(p, ROV, (0, 0, 640), (30, 30, 30), seg=32, ring=20); [ring_tube(p, FERRO, np.array([Rz(60 * k) @ V(34 * math.cos(t), 0, 640 + 34 * math.sin(t)) for t in np.arange(40) * 2 * PI / 40]), 3.4, 10) for k in range(3)]
    for k in range(3):   # i pali che raccolgono le saette
        R = Rz(120 * k + 18); o = R @ V(300, 0, 0); tornio(p, GHISA, [(.1, 0), (46, 0), (46, 14), (30, 24), (22, 70), (.1, 70)], o, 32, None, 3); bulloni(p, o + V(0, 0, 14), 38, 8); tornio(p, FERRO, [(.1, 66), (14, 66), (10, 300), (.1, 300)], o, 20)
        for j in range(7): tornio(p, MARMOS if False else GHISA, [(10, 0), (26 - j, 6), (28 - j, 12), (10, 18)], o + V(0, 0, 100 + j * 22), 28, None, 2)
        ball(p, OTT, o + V(0, 0, 318), (22, 22, 22), seg=28, ring=18); tubo(p, [o + V(0, 0, 40), o - R @ V(50, 0, 0) + V(0, 0, 12), o - R @ V(110, 0, 0) + V(0, 0, 30)], 7, OTT)
        fulmine(p, R @ V(150, 0, 530), o + V(0, 0, 338), 4, n=34, rami=3); fulmine(p, R @ Rz(14) @ V(148, 0, 520), o + V(4, 0, 334), 2.4, n=30, rami=2, storto=.16)
    return p


# ------------------------------------------------------------------------------------------------ FEDELI
def base_O(p, r=200):
    for i, (q, h) in enumerate(((r + 44, 22), (r + 22, 22), (r, 24))): z = sum((0, 22, 44)[i:i + 1]); tornio(p, MARMO, [(.1, z), (q, z), (q + 3, z + 4), (q + 3, z + h - 6), (q - 3, z + h), (.1, z + h)], seg=96, smusso=2.5)
    ring_tube(p, ORO, np.array([(r + 1, 0, 0)] * 0 + [((r + 1) * math.cos(t), (r + 1) * math.sin(t), 56) for t in np.arange(110) * 2 * PI / 110]), 3.2, 10)


def gen_OA():
    """L'ORGANO: canne d'oro e di marmo a ventaglio attorno a un rosone acceso; la luce esce dalle bocche delle canne."""
    p = Pezzo(); base_O(p, 210)
    tornio(p, MARMO, [(.1, 66), (150, 66), (156, 74), (146, 84), (140, 150), (150, 160), (158, 172), (150, 182), (.1, 182)], seg=96, smusso=3)
    for k in range(24):   # il loggiato della cassa: colonnine e finestre accese
        R = Rz(15 * k); tornio(p, MARMO, [(.1, 84), (8, 84), (8, 88), (5, 92), (4.4, 138), (8, 143), (8, 149), (.1, 149)], R @ V(150, 0, 0), 20, None, 1); R = Rz(15 * k + 7.5)
        loft(p, ANIMA, [R @ V(142, 0, 92), R @ V(142, 0, 126), R @ V(141, 0, 138)], [(3, 9), (3, 9), (3, 2)], R @ V(1, 0, 0), 20, exp=3); th = np.linspace(-.1, PI + .1, 18); loft(p, ORO, np.array([R @ V(147, 10.5 * math.cos(x), 126 + 15 * math.sin(x)) for x in th]), np.full(18, 1.7), (1, 0, 0), 8)
    for giro_, (r, n, base_h, w) in enumerate(((124, 26, 300, 12.5), (88, 18, 395, 15.0), (46, 9, 500, 17.0))):
        for k in range(n):
            a = 2 * PI * (k + .5 * (giro_ % 2)) / n; d = V(math.cos(a), math.sin(a), 0); h = base_h + 46 * math.cos(a * 3) + (12 if k % 2 else 0); m = ORO if (k + giro_) % 3 else MARMO; o = d * r
            tornio(p, m, [(.1, 180), (w * .35, 180), (w * .95, 216), (w, 226), (w, h - 9), (w * 1.12, h - 6), (w * 1.12, h), (w * .78, h), (w * .74, h - 26), (.1, h - 26)], o, 28, None, .8); tornio(p, ANIMA, [(.1, h - 12), (w * .73, h - 12), (.1, h - 5)], o, 20); [ring_tube(p, ORO if m is MARMO else MARMO, np.array([o + V(w * 1.03 * math.cos(x), w * 1.03 * math.sin(x), zz) for x in np.arange(24) * PI / 12]), 1.5, 8) for zz in (268, 276, h - 20)]
            R = verso(d); q = o + d * w * .92 + V(0, 0, 236); cuscino(p, ANIMA, q, (5, w * 1.0, 13), Rz(math.degrees(a))); loft(p, ORO, [q + V(0, 0, 9) + Rz(math.degrees(a)) @ V(4, -w * .62, 0), q + V(0, 0, 15) + d * 5, q + V(0, 0, 9) + Rz(math.degrees(a)) @ V(4, w * .62, 0)], [2.0] * 3, (0, 0, 1), 8)
        ring_tube(p, ORO, np.array([((r + w + 4) * math.cos(t), (r + w + 4) * math.sin(t), base_h - 78) for t in np.arange(110) * 2 * PI / 110]), 4.4, 12)
    for s in range(6):   # le ali di marmo aperte a ventaglio attorno alle canne
        R = Rz(60 * s + 33); o = R @ V(184, 0, 66); tornio(p, MARMO, [(.1, 0), (24, 0), (24, 6), (15, 12), (13, 52), (22, 60), (22, 66), (.1, 66)], o, 40, None, 2); ball(p, ORO, o + V(0, 0, 80), (17, 21, 21), R, seg=28, ring=18)
        for e in SY:
            for strato, (n, L0, w) in enumerate(((11, 210, 19), (9, 130, 16), (7, 72, 13))):
                for j in range(n): an = math.radians(86 - j * (74 / n)); L_ = L0 * (1 - .035 * j); a0 = o + R @ V(4 + strato * 4, e * 5, 80 + 2 * strato); penna(p, a0, a0 + R @ V(6, e * math.cos(an) * L_, math.sin(an) * L_), w, MARMO, curva=R @ V(20, e * 8, 0), sp=2.6, asse=R @ V(1, 0, 0), bordo=strato == 0)
    for z, r in ((585, 96), (612, 62)): ring_tube(p, LUCE if r < 80 else ORO, np.array([(r * math.cos(t), r * math.sin(t), z) for t in np.arange(90) * 2 * PI / 90]), 4.6 if r > 80 else 3, 12)
    return p


def gen_OB():
    """LA CAMPANA DELL'ANIMA: una campana di marmo e oro sospesa fra due angeli chini; il battaglio e' un'anima accesa."""
    p = Pezzo(); base_O(p, 230); C = V(0, 0, 430); prof = [(34, 0), (58, -8), (74, -30), (82, -80), (92, -140), (112, -185), (140, -214), (146, -226), (138, -230), (126, -222), (100, -188), (80, -140), (70, -80), (60, -34), (30, -18)]
    tornio(p, MARMO, prof + [prof[0]], C, 112, None, 3); [tornio(p, ORO, [(r, z), (r + 5, z + 1), (r + 5, z + w), (r, z + w + 1)], C, 112, None, 1.4) for r, z, w in ((79, -72, 8), (88, -128, 6), (108, -184, 7), (141, -221, 7))]
    for k in range(16): R = Rz(22.5 * k); mandorla(p, C + R @ V(87.5, 0, -100), R @ V(0, 1, 0) * 9.5, V(6 * .3, 0, 19) if False else V(0, 0, 19), R @ V(1, 0, .15), 2.2, ORO, LUCE); mandorla(p, C + R @ Rz(11) @ V(101, 0, -157), R @ Rz(11) @ V(0, 1, 0) * 8, V(0, 0, 13), R @ Rz(11) @ V(1, 0, .5), 1.8, ORO, ORO)
    ball(p, ANIMA, C + V(0, 0, -208), (36, 36, 44), seg=36, ring=26, disp=lambda d: 1 + .10 * math.sin(d[2] * 7 + math.atan2(d[1], d[0]) * 3)); loft(p, ANIMA, [C + V(0, 0, -170), C + V(4, 3, -110), C + V(0, 0, -40)], [12, 5, 3], (1, 0, 0), 14)
    for k in range(7): a = 2 * PI * k / 7; tube(p, ANIMA, [C + V(math.cos(a) * 26, math.sin(a) * 26, -240), C + V(math.cos(a + .6) * 52, math.sin(a + .6) * 52, -290), C + V(math.cos(a + 1.3) * 34, math.sin(a + 1.3) * 34, -338)], 4.5, .8, seg=10, n=20)
    tornio(p, ORO, [(.1, -20), (36, -4), (30, 12), (16, 20), (14, 34), (.1, 40)], C, 40, None, 2); ring_tube(p, ORO, np.array([C + V(0, 26 * math.cos(t), 58 + 26 * math.sin(t)) for t in np.arange(44) * 2 * PI / 44]), 6.5, 14)
    for s in SY:   # le due ali-colonna che reggono il giogo
        P = [V(0, s * 214, 64), V(0, s * 226, 210), V(0, s * 206, 380), V(0, s * 130, 500), V(0, s * 1, 520)]; loft(p, MARMO, spline(P, 40), np.stack([np.interp(np.linspace(0, 1, 40), [0, .1, .5, 1], [40, 24, 20, 15]), np.interp(np.linspace(0, 1, 40), [0, .1, .5, 1], [44, 28, 22, 16])], 1), (1, 0, 0), 32, exp=2.6); Q = spline(P, 40)
        for i in (4, 14, 24, 33): R = verso(Q[i + 1] - Q[i - 1]); tornio(p, ORO, [(23, -6), (31 - i * .3, -4), (31 - i * .3, 4), (23, 6)], Q[i], 40, R, 1.5)
        for e in SY:
            for strato, (n_, L0, w0) in enumerate(((15, 250, 33), (13, 165, 27), (11, 95, 22))):
                for j in range(n_): i = 5 + int(j * 32 / n_); a0 = Q[i] + V(e * (13 + 2 * strato), s * 9, 0); L_ = L0 * (1 - .022 * j); an = math.radians(-58 + j * 118 / n_); penna(p, a0, a0 + V(e * (30 - 6 * strato), s * math.cos(an) * L_, math.sin(an) * L_ + 20), w0, MARMO, curva=(e * 10, 0, 14), sp=3, asse=(1, 0, 0), bordo=strato == 0)
    for r, z, R in ((190, 330, Rx(12)), (222, 372, Rx(-9) @ Ry(8))): ring_tube(p, ORO, np.array([V(0, 0, z) + R @ V(r * math.cos(t), r * math.sin(t), 0) for t in np.arange(120) * 2 * PI / 120]), 4.2, 12); [mandorla(p, V(0, 0, z) + R @ Rz(30 * k) @ V(r + 3, 0, 0), R @ Rz(30 * k) @ V(0, 14, 0), R @ V(0, 0, 8), R @ Rz(30 * k) @ V(1, 0, 0), 2, ORO, LUCE) for k in range(12)]
    return p


# ------------------------------------------------------------------------------------------------ FNORD
def radici(p, n, r0, r1, z0, spess, mat=CARNE, seme=0):
    g = np.random.default_rng(seme)
    for k in range(n):
        a = 2 * PI * k / n + g.uniform(-.12, .12); d = lambda r, z, o=0: V(math.cos(a + o) * r, math.sin(a + o) * r, z); w = g.uniform(-.25, .25); L_ = r1 * g.uniform(.8, 1.12)
        q = spline([d(r0, z0), d(r0 + (L_ - r0) * .35, z0 * .62, w * .3), d(r0 + (L_ - r0) * .7, 16, w), d(L_, -8, w * 1.8)], 26); loft(p, mat, q, np.interp(np.linspace(0, 1, 26), [0, .5, .9, 1], [spess, spess * .62, spess * .28, spess * .05]), (0, 0, 1), 16, disp=lambda t, th: 1 + .10 * np.sin(t * 34 + th * 2) + .06 * np.cos(th * 5))


def scolpito_V(p): scolpisci(p, {id(CHIT): 'chitina', id(CARNE): 'carne', id(PALL): 'carne', id(OSSO_): 'osso'}, lato=9.0, massimo=110000); return p


def gen_VA():
    """LA GHIANDOLA: un sacco vivo stretto da costole di chitina; gonfia e secerne la pelle dello scudo dai becchi in cima."""
    p = Pezzo(); radici(p, 13, 90, 300, 110, 34, CARNE, 1); radici(p, 9, 70, 220, 160, 22, PALL, 2)
    ball(p, PALL, (0, 0, 300), (142, 142, 178), seg=88, ring=64, disp=lambda d: 1 + .07 * math.sin(6 * math.atan2(d[1], d[0]) + d[2] * 2.2) * (1 - d[2] ** 2) + .03 * math.sin(d[2] * 17 + d[0] * 6))
    for k in range(6):   # le finestre d'acido fra le costole
        a = math.radians(60 * k + 30); d = V(math.cos(a), math.sin(a), 0); R = Rz(60 * k + 30); ball(p, ACI, d * 122 + V(0, 0, 305), (26, 44, 84), R, seg=40, ring=30, disp=lambda u: 1 + .05 * math.sin(u[2] * 14 + u[1] * 9))
        for j in range(5): q = [d * 150 + R @ V(0, (j - 2) * 20, -86 + 14 * abs(j - 2)) + V(0, 0, 305), d * 158 + R @ V(0, (j - 2) * 15 + 6, 0) + V(0, 0, 300), d * 142 + R @ V(0, (j - 2) * 11, 82 - 10 * abs(j - 2)) + V(0, 0, 305)]; tube(p, CARNE, q, 5.2, 3.4, seg=10, n=24)
    for k in range(6):   # le costole, a segmenti accavallati
        R = Rz(60 * k); q = spline([R @ V(x, 0, z) for x, z in ((112, 60), (172, 150), (186, 290), (156, 420), (92, 520), (34, 566))], 60)
        for j in range(11): i = 2 + j * 5; loft(p, CHIT, q[i:i + 7], [(13, 17), (18, 24), (19, 26), (18, 25), (16, 22), (12, 16), (7, 10)], R @ V(1, 0, 0), 20, exp=2.4, disp=lambda t, th: 1 + .16 * np.exp(-((th - PI * 0) / .35) ** 2) + .16 * np.exp(-((th - 2 * PI) / .35) ** 2)); 
        for j in range(4): o = q[10 + j * 11]; d = unit(o - V(0, 0, 300)); loft(p, OSSO_, [o + d * 10, o + d * 40 + V(0, 0, 12), o + d * 66 + V(0, 0, 38)], [8, 5, .8], (0, 0, 1), 14)
    for k in range(5):   # i becchi che filano la membrana
        R = Rz(72 * k + 10); q = [R @ V(26, 0, 470), R @ V(58, 0, 560), R @ V(96, 0, 632), R @ V(150, 0, 668)]; loft(p, CARNE, spline(q, 30), np.interp(np.linspace(0, 1, 30), [0, .3, .75, .92, 1], [34, 24, 17, 26, 21]), (0, 0, 1), 22, disp=lambda t, th: 1 + .12 * np.sin(t * 46)); e = V(*q[-1]); d = unit(e - V(*q[-2])); ball(p, ACI, e + d * 2, (14, 17, 17), verso(d), seg=24, ring=16)
        for j in range(7): Q = verso(d); a = 2 * PI * j / 7; u = Q @ V(math.cos(a), math.sin(a), 0); loft(p, OSSO_, [e + u * 18 - d * 4, e + u * 24 + d * 16, e + u * 12 + d * 32], [5, 3.6, .6], tuple(d), 10)
    return scolpito_V(p)


def gen_VB():
    """L'ALVEARE DEGLI SCIAMI: un favo storto e vivo appeso a zampe d'osso; da ogni bocca escono gli insetti dello scudo."""
    p = Pezzo(); radici(p, 11, 60, 230, 80, 24, CARNE, 5)
    q = spline([V(0, 0, 20), V(10, -6, 120), V(-14, 8, 250), V(12, 14, 380), V(-6, 0, 500), V(18, -8, 590)], 70); rr = np.interp(np.linspace(0, 1, 70), [0, .10, .28, .5, .72, .9, 1], [60, 46, 118, 150, 118, 60, 24]); loft(p, PALL, q, rr, (1, 0, 0), 96, disp=lambda t, th: 1 + .07 * np.sin(t * 40 + np.sin(th * 3) * 1.4) + .05 * np.sin(th * 5 + t * 9))
    g = np.random.default_rng(3); onda = lambda s, a: 1 + .07 * np.sin(s * 40 + np.sin(a * 3) * 1.4) + .05 * np.sin(a * 5 + s * 9); lungo = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]
    def sup(s, a): c = np.array([np.interp(s, np.linspace(0, 1, 70), q[:, i]) for i in range(3)]); return c + V(math.cos(a), math.sin(a), 0) * np.interp(s, np.linspace(0, 1, 70), rr) * onda(s, a)
    passo = 41.0
    for riga in range(14):   # il favo: celle a sei lati in file sfalsate, orlo di resina, dentro l'acido o il buio
        s = np.interp(96 + riga * passo * .80, lungo, np.linspace(0, 1, 70)); r = np.interp(s, np.linspace(0, 1, 70), rr); n = int(2 * PI * r / passo)
        for k in range(n):
            if s > .93 or g.random() < .07: continue
            a = 2 * PI * (k + .5 * (riga % 2)) / n; o = sup(s, a); N = unit(np.cross(sup(s, a + .04) - sup(s, a - .04), sup(s + .012, a) - sup(s - .012, a))); w = passo * .50 * g.uniform(.9, 1.06); al = g.uniform(6, 17); ZZ = verso(N) @ Rz(g.uniform(-8, 8)); m = CARNE if g.random() < .62 else (OSSO_ if g.random() < .4 else CHIT)
            tornio(p, m, [(w * .70, -10), (w * 1.06, -10), (w * 1.0, al * .7), (w * .88, al), (w * .74, al * .72), (w * .66, -2)], o, 6 if False else 24, ZZ, 2, onda=lambda t: 1 / max(math.cos(((t + PI / 6) % (PI / 3)) - PI / 6), .87) ** .9 * .95); tornio(p, ACI if g.random() < .7 else BUIO, [(.1, -1), (w * .80, -1), (w * .5, 1.5), (.1, 3)], o, 20, ZZ)
    for k in range(5):   # le zampe d'osso che lo reggono da sopra
        a = math.radians(72 * k + 8); d = lambda r, z: V(math.cos(a) * r, math.sin(a) * r, z); P = [d(40, 575), d(180, 640), d(292, 430), d(318, 180), d(286, -10)]; Q = spline(P, 50); loft(p, CHIT, Q, np.interp(np.linspace(0, 1, 50), [0, .2, .36, .5, .75, .97, 1], [22, 19, 32, 19, 25, 7, 2]), (-math.sin(a), math.cos(a), 0), 30, disp=lambda t, th: 1 + .05 * np.sin(t * 60) + .16 * np.exp(-((th - PI * 1.5) / .35) ** 2))
        for j in range(7): i = 12 + j * 5; o = Q[i]; u = unit(o - V(0, 0, 300)); loft(p, OSSO_, [o + u * 12, o + u * 34 + V(0, 0, -6), o + u * 52 + V(0, 0, -20)], [7, 4, .7], (0, 0, 1), 12)
        for j in range(5):   # i tendini che lo appendono, molli
            e = a + (j - 2) * .13; A0 = Q[5 + j * 3]; B0 = sup(.80 - .05 * j, e); M0 = (A0 + B0) / 2 + V(0, 0, -34 - 9 * j); loft(p, CARNE, spline([A0, M0, B0], 26), 4.2 + 5.5 * np.abs(np.linspace(-1, 1, 26)) ** 3, (0, 0, 1), 12)
    for k in range(90): a, z, r = g.uniform(0, 2 * PI), g.uniform(120, 660), g.uniform(180, 380); insetto(p, V(math.cos(a) * r, math.sin(a) * r, z), Rz(math.degrees(a) + 90) @ Ry(g.uniform(-30, 30)), g.uniform(.7, 1.2))
    return scolpito_V(p)


ALA_ = Mat((0.24, 0.27, 0.16), 0.2, 0.0, glow=0.05, var=0.3)
def insetto(p, c, R, s=1.0):
    f = lambda *a: c + R @ (V(*a) * s); ball(p, CHIT, f(0, 0, 0), V(9, 4, 3.6) * s, R, seg=10, ring=7); ball(p, CARNE, f(9, 0, 0), V(4, 3.2, 3) * s, R, seg=8, ring=6)
    for e in SY: p.add(np.array([f(2, e * 2, 3), f(6, e * 14, 9), f(-4, e * 20, 10), f(-8, e * 11, 7)]), [(0, 1, 2, 3), (3, 2, 1, 0)], ALA_)


# ------------------------------------------------------------------------------------------------ gli scudi
def ancora(chi, K, a):
    """I tre punti a terra che reggono lo scudo, fuori dalla caserma."""
    p = Pezzo(); o = V(math.cos(a), math.sin(a), 0) * (K.R + 10)
    if chi == "R":
        tornio(p, GHISA, [(.1, 0), (120, 0), (120, 30), (86, 46), (70, 120), (.1, 120)], o, 40, None, 4); bulloni(p, o + V(0, 0, 30), 102, 12, g=7); tornio(p, FERRO, [(.1, 110), (44, 110), (32, 420), (.1, 420)], o, 32); [tornio(p, RAME if j % 3 else ROV, [(34, 0), (58, 0), (58, 14), (34, 14)], o + V(0, 0, 150 + j * 24), 40, None, 3) for j in range(10)]; ball(p, ROV, o + V(0, 0, 450), (44, 44, 44), seg=30, ring=20); [ring_tube(p, FERRO, np.array([o + V(0, 0, 450) + Rz(60 * k) @ V(50 * math.cos(t), 0, 50 * math.sin(t)) for t in np.arange(36) * PI / 18]), 5, 10) for k in range(3)]
    elif chi == "O":
        tornio(p, MARMO, [(.1, 0), (100, 0), (100, 24), (78, 32), (78, 56), (58, 66), (.1, 66)], o, 64, None, 3); loft(p, MARMO, [o + V(0, 0, 60), o + V(0, 0, 90), o + V(0, 0, 380), o + V(0, 0, 440)], [(40, 40), (34, 34), (22, 22), (3, 3)], (1, 0, 0), 24, exp=8); [tornio(p, ORO, [(r, 0), (r + 6, 1), (r + 6, 9), (r, 10)], o + V(0, 0, z), 48) for r, z in ((36, 96), (26, 330))]; ring_tube(p, LUCE, np.array([o + V(74 * math.cos(t), 74 * math.sin(t), 400) for t in np.arange(70) * PI / 35]), 6, 12); ring_tube(p, ORO, np.array([o + V(88 * math.cos(t), 88 * math.sin(t), 400) for t in np.arange(70) * PI / 35]), 4, 12)
    else:
        for j in range(5): e = 2 * PI * j / 5; u = V(math.cos(e), math.sin(e), 0); loft(p, CHIT, spline([o + u * 120 + V(0, 0, -10), o + u * 74 + V(0, 0, 110), o + u * 62 + V(0, 0, 250), o + u * 18 + V(0, 0, 420)], 24), np.linspace(30, 4, 24), (0, 0, 1), 18, disp=lambda t, th: 1 + .14 * np.sin(t * 40))
        ball(p, ACI, o + V(0, 0, 190), (54, 54, 92), seg=36, ring=26); ball(p, CARNE, o + V(0, 0, 66), (84, 84, 70), seg=36, ring=24, disp=lambda d: 1 + .09 * math.sin(9 * math.atan2(d[1], d[0])))
    return p


def scudo_RA(K):   # le piastre magnetiche
    p = Pezzo(); vs, fs, col, lu, co = [], [], [], [], []; w = 128.0; v = np.linspace(0, 1, 4000); arc = np.r_[0, np.cumsum(np.linalg.norm(np.diff(K.p(np.zeros(4000), v), axis=0), axis=1))]; righe = int(arc[-1] / (w * 1.5))
    for i in range(righe):
        vi = np.interp((i + .55) * arc[-1] / righe, arc, v); r = np.hypot(*K.p(0, vi)[:2]); n = max(3, int(2 * PI * r / (w * 1.78)))
        for k in range(n):
            c = K.p(2 * PI * (k + .5 * (i % 2)) / n, vi); N = K.n(c); su = unit(V(0, 0, 1) - N * N[2]) if N[2] < .995 else V(1, 0, 0); la = np.cross(N, su); h = rng.random(); c = c + N * (rng.normal() * 12 + (46 if h > .93 else 0)); N2 = unit(N + rng.normal(size=3) * .045); q = np.array([c + (su * math.cos(t) + la * math.sin(t)) * w * .93 - N2 * 0 for t in np.arange(6) * PI / 3]); q = q - ((q - c) @ N2)[:, None] * N2
            b = len(vs); cal = rng.random() ** 3; vs += [c] + list(q); fs += [(b, b + 1 + j, b + 1 + (j + 1) % 6) for j in range(6)]; col += [(.42 + .5 * cal, .085 + .12 * cal, .03)] * 7; lu += [.05 + .28 * cal] + [.30 + .8 * cal] * 6; co += [.30] + [.12] * 6
            ring_tube(p, ROV if cal > .45 else RUGG, np.concatenate([q[j] + (q[(j + 1) % 6] - q[j]) * np.linspace(0, .8, 4)[:, None] for j in range(6)]), 4.2, 6)
            for j in (0, 2, 4): cuscino(p, GHISA, q[j] * .985 + c * .015, (15, 26, 26), np.stack([N2, np.cross(unit(q[j] - c), N2), unit(q[j] - c)], 1), n=3)
    pellicola("Piastre", vs, fs, np.array(col), np.array(lu), np.array(co)); return p


def scudo_RB(K):   # la gabbia di fulmini
    p = Pezzo(); su = lambda Q: np.array([K.p(math.atan2(x[1], x[0]), x[2]) for x in Q]); n = 14   # (si disegna in coordinate angolo, altezza)
    def arco(a0, v0, a1, v1, r, rami=2, m=46):
        t = np.linspace(0, 1, m); an = a0 + (a1 - a0) * t; vv = v0 + (v1 - v0) * t; e = np.sin(PI * t) ** .4
        for k in (3, 7, 15, 25): x = np.linspace(0, 1, k + 2); an += e * np.interp(t, x, rng.normal(size=k + 2)) * .085 / k ** .75; vv += e * np.interp(t, x, rng.normal(size=k + 2)) * .035 / k ** .75
        loft(p, ARCO if r > 5 else ROV, K.p(an, np.clip(vv, 0, .999)), np.full(m, r) * (.7 + .5 * rng.random(m)), (0, 0, 1), 6)
        for _ in range(rami): i = rng.integers(4, m - 6); arco(an[i], vv[i], an[i] + rng.normal() * .22, vv[i] + rng.uniform(-.04, .14), r * .45, 0, 18)
    for k in range(n): a = 2 * PI * k / n; arco(a, 0, a + rng.normal() * .1, .985, 8.0, 5, 70)
    for v in (.16, .33, .50, .66, .80, .91):
        for k in range(n): a = 2 * PI * k / n; arco(a, v + rng.normal() * .02, a + 2 * PI / n, v + rng.normal() * .02, 4.6, 1, 26)
    A, W, P, F = K.griglia(300, 110); z = rum(P, .004, 3) * .5 + rum(P, .011, 5) * .5; pellicola("Alone", P, F, (.85, .14, .035), .035 + .13 * np.clip(z - .45, 0, 1) * 3, .05); return p


def scudo_OA(K):   # la vetrata
    p = Pezzo(); n = 16; fasce = [0, .20, .40, .58, .74, .87, .955]; A, W, P, F = K.griglia(960, 330); sett = A / (2 * PI) * n; u = sett % 1; f = np.clip(np.searchsorted(fasce, W, side='right') - 1, 0, 6); lo, hi = np.array(fasce)[f], np.array(fasce + [1.0])[f + 1]; t = (W - lo) / (hi - lo)
    ogiva = lambda x: 1 - np.abs(2 * x - 1) ** 1.8 * .55; dentro = t < ogiva(u) * .97; ros = np.hypot((u - .5) * 1.0, (t - .52) * 1.15); seme = (np.floor(sett) * 7 + f * 13).astype(int); pet = np.floor((np.arctan2(t - .52, u - .5) / PI * 4 + 4.0)).astype(int)
    pal = np.array([(.80, .62, .36), (.62, .58, .50), (.36, .43, .52), (.70, .44, .22), (.48, .52, .50), (.55, .30, .20)]); id_ = np.where(ros < .12, 3, np.where(ros < .33, (pet + seme) % 6, np.where(dentro, (seme * 5 + (t * 3).astype(int) * 2 + (u > .5)) % 6, 1)))
    rug = np.clip(rum(P, .02, 2) * .35 + .5 + .25 * np.sin(id_ * 2.1 + seme), .15, 1.1); pellicola("Vetri", P, F, pal[id_], (.24 + .30 * rug) * np.where(ros < .12, 2.6, 1) * (.7 + .5 * np.sin(W * 9 + A * 2) ** 2), .20)
    def filo(a, v, r, m=ORO): Q = K.p(a, np.clip(v, 0, .999)); loft(p, m, Q, np.full(len(Q), r), (0, 0, 1), 8)
    for k in range(n):
        a = lambda x: 2 * PI * (k + np.asarray(x, float)) / n; filo(a(np.zeros(60)), np.linspace(0, .955, 60), 9)
        for i in range(6):
            lo, hi = fasce[i], fasce[i + 1]; x = np.linspace(0, 1, 26); filo(a(x), np.full(26, hi), 6.5); filo(a(x), lo + ogiva(x) * .97 * (hi - lo), 4.4); th = np.linspace(0, 2 * PI, 30); [filo(a(.5 + r * np.cos(th)), lo + (.52 + r / 1.15 * np.sin(th)) * (hi - lo), g) for r, g in ((.33, 4.2), (.12, 3.2))]
            for j in range(8): e = PI / 4 * j; q = np.linspace(.12, .33, 5); filo(a(.5 + q * math.cos(e)), lo + (.52 + q / 1.15 * math.sin(e)) * (hi - lo), 2.6)
    for g, m in ((.955, ORO), (.975, LUCE)): filo(np.linspace(0, 2 * PI, 120), np.full(120, g), 9, m)
    return p


def scudo_OB(K):   # le aureole in orbita col velo di luce
    p = Pezzo(); A, W, P, F = K.griglia(720, 160); vel = np.sin(A * 46 + 3 * np.sin(A * 7) + W * 3) * .5 + .5; vel2 = rum(P, .006, 4); pellicola("Velo", P, F, (.92, .74, .46), (.035 + .16 * vel ** 3 * (.4 + vel2)) * (1.15 - .5 * W), .07)
    for i, v in enumerate((.05, .17, .29, .41, .53, .64, .75, .85, .93)):
        r = np.hypot(*K.p(0, v)[:2]) + 22; z = K.p(0, v)[2]; R = Rz(37 * i) @ Rx((-1) ** i * (3.4 if i else 0)); th = np.arange(180) * PI / 90; c = V(0, 0, z + (30 if i == 0 else 0))
        for dz, g, m in ((-13, 4.6, ORO), (13, 4.6, ORO), (0, 3.4, LUCE)): ring_tube(p, m, np.array([c + R @ V(r * math.cos(t), r * math.sin(t), dz) for t in np.arange(260) * PI / 130]), g, 8)
        m = max(6, int(2 * PI * r / 640)); tacche = int(2 * PI * r / 34)
        for k in range(tacche): Q = R @ Rz(360 * k / tacche); cuscino(p, ORO, c + Q @ V(r, 0, 0), (3, 3 + 7 * ((k * 7 + i) % 3 == 0), 24), Q, n=2)
        for k in range(m):
            Q = R @ Rz(360 * (k + .5 * (i % 2)) / m); mandorla(p, c + Q @ V(r + 8, 0, 0), Q @ V(0, 1, 0), R @ V(0, 0, 27), Q @ V(1, 0, 0), 27, MARMO, LUCE)
            for e in SY:
                for j in range(7): an = math.radians(6 + 11 * j); L_ = 150 - 11 * j; a0 = c + Q @ V(r + 3, e * 26, 2 + j * 2.4); penna(p, a0, a0 + Q @ V(5 + 2 * j, e * math.cos(an) * L_, math.sin(an) * L_), 15 - j * .6, MARMO, curva=Q @ V(9, 0, 0), sp=2.6, asse=Q @ V(1, 0, 0), bordo=j == 0)
    return p


def scudo_VA(K):   # la membrana viva
    p = Pezzo(); A, W, P, F = K.griglia(560, 200); g = np.random.default_rng(9); C = K.p(g.uniform(0, 2 * PI, 420), g.uniform(0, 1, 420) ** .9); d = np.sort(np.linalg.norm(P[:, None, :] - C[None], axis=2), axis=1)[:, :2] if len(P) < 20000 else np.vstack([np.sort(np.linalg.norm(q[:, None, :] - C[None], axis=2), axis=1)[:, :2] for q in np.array_split(P, 60)]); bordo = np.exp(-((d[:, 1] - d[:, 0]) / 26) ** 2); n1 = rum(P, .003, 1); N = K.n(P); P2_ = P + N * ((n1 - .5) * 130 - bordo * 16 + 10)[:, None]
    pellicola("Membrana", P2_, F, np.stack([.20 + .22 * bordo, .30 + .18 * n1, .06 + .05 * bordo], 1), .10 + .34 * bordo + .10 * n1, .20 + .34 * bordo)
    def ramo(a, v, da, dv, r, liv):
        Q = [(a, v)]; m = 26 if liv else 40
        for _ in range(m): da += g.normal() * .012; dv += g.normal() * .0028; da *= .95; dv = max(dv, .004); a += da / max(.35, math.cos(v * 1.3)); v += dv; Q.append((a, min(v, .985))); 
        Q = np.array(Q); X = K.p(Q[:, 0], Q[:, 1]); X = X + K.n(X) * ((rum(X, .003, 1) - .5) * 130)[:, None]; loft(p, VENA if liv > 1 else CARNE, X, np.linspace(r, r * .32, len(X)), (0, 0, 1), 10, disp=lambda t, th: 1 + .13 * np.sin(t * 50))
        if liv < 3:
            for k in range(3 if liv < 2 else 2): i = 6 + int(g.uniform(0, len(Q) - 10)); ramo(Q[i, 0], Q[i, 1], g.choice((-1, 1)) * .035, .010, r * .52, liv + 1)
    for k in range(15): ramo(2 * PI * k / 15 + g.normal() * .05, 0, g.normal() * .012, .021, 30, 0)
    for k in range(30):   # gli artigli che tengono la membrana al suolo
        a = 2 * PI * (k + .5) / 30; o = K.p(a, 0); u = V(math.cos(a), math.sin(a), 0); h = g.uniform(110, 240); loft(p, CHIT, spline([o + u * 90 + V(0, 0, -20), o + u * 62 + V(0, 0, h * .5), o - u * 4 + V(0, 0, h)], 18), np.linspace(26, 3, 18), (0, 0, 1), 14, disp=lambda t, th: 1 + .12 * np.sin(t * 34))
    return p


def scudo_VB(K):   # lo sciame
    p = Pezzo(); g = np.random.default_rng(4)
    for i in range(5200):
        fl = g.integers(0, 9); t = g.uniform(0, 1); a = 2 * PI * fl / 9 + t * 4.4 + g.normal() * .10 * (1 + t); v = np.clip(t ** .9 + g.normal() * .035, 0, .99)
        if i % 5 == 0: a, v = g.uniform(0, 2 * PI), g.uniform(0, 1) ** 1.2
        c = K.p(a, v); N = K.n(c); q = K.p(a + .03, min(v + .012, 1)); d = unit(q - c); c = c + N * g.normal() * 42; insetto(p, c, np.stack([d, np.cross(N, d), N], 1) @ Rx(g.uniform(-50, 50)), g.uniform(1.0, 2.1))
    A, W, P, F = K.griglia(420, 150); z = sum(np.exp(-((((A - 4.4 * W ** 1.1 - 2 * PI * k / 9 + PI) % (2 * PI)) - PI) / .16) ** 2) for k in range(9)); n1 = np.clip(rum(P, .005, 2) * .5 + .5, 0, 1); pellicola("Foschia", P, F, (.30, .42, .09), .03 + .15 * z * n1, .05 + .16 * z * n1); return p


CASA = {"R": "veste_fonderia_blender", "O": "veste_tempio_blender", "V": "veste_nido_blender"}
MIS = {"R": (1650, 2150), "O": (1560, 1950), "V": (1650, 1500)}


def oggetto(p, nome, ao=8):
    finish(p, ao_rays=ao, ao_dist=40); o = to_object(p, nome); o.data.materials.append(preview_material()); return o


def bagliore(k=.05):
    e = bpy.context.scene.eevee; e.use_bloom = True; e.bloom_intensity = k; e.bloom_threshold = .85; e.bloom_radius = 5.5; e.use_gtao = True


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, chi, out = a[0], a[1], a[2]; os.makedirs(out, exist_ok=True); clear(); f = os.path.join(out, "%s_%s.png" % (modo, chi)); G = globals()
    if modo == "gen":
        p = G["gen_" + chi](); print("PEZZO", chi, p.n, flush=True); oggetto(p, "G", 14); bagliore(.035); photo(f, (0, 0, 318), 1500, yaw=33, pitch=9, size=(1300, 1150), lens=50, sky=(.075, .082, .10), samples=48); return
    import importlib; m = importlib.import_module(CASA[chi[0]]); K = Cupola(*MIS[chi[0]])
    def scena(pezzi, path, look, dist, **k):
        if bpy.data.objects.get("Casa"): return
        fatti = {}; tot = 0
        for q, R, t, s in pezzi:
            if id(q) not in fatti: fatti[id(q)] = finish(q, ao_rays=5, ao_dist=40)
            x = Pezzo().join(q, R=np.asarray(R) @ np.diag(V(*np.broadcast_to(s, 3))), t=t); o = to_object(x, "Casa"); o.data.materials.append(preview_material())
        oggetto(G["scudo_" + chi](K), "Scudo", 3); [oggetto(ancora(chi[0], K, math.radians(g)), "Ancora", 8) for g in (-34, 60, 180)]; bagliore(.05)
        me = bpy.data.meshes.new("Terra"); L = 160; me.from_pydata([(-L, -L, -.02), (L, -L, -.02), (L, L, -.02), (-L, L, -.02)], [], [(0, 1, 2, 3)]); o = bpy.data.objects.new("Terra", me); bpy.context.scene.collection.objects.link(o); mt = bpy.data.materials.new("Terra"); mt.use_nodes = True; b = mt.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value = (.028, .027, .028, 1); b.inputs["Roughness"].default_value = .42; me.materials.append(mt)
        photo(f, (0, 0, K.H * .44), 6900, yaw=27, pitch=7, size=(1500, 1000), lens=46, sky=(.060, .066, .082), samples=48)
    m.foto_di = scena; m.photo = lambda *a, **k: None; m.montato({n: g() for n, g in m.CATALOGO.items() if not n.startswith("Dentro") or n == "DentroPorta"}, out)


main()

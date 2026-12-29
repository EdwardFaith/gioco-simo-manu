# EYE IN THE SKY - (Claude di Simo) I PEZZI DEGLI INCROCIATORI, fatti in Blender con Tools/modelli_lib.py.
#
# Lo scafo resta a cubetti (Terra/EyeSkyWar.cpp: si buca, ci si entra, va in rete); sopra si montano questi pezzi, uno per
# fazione, che si rompono e si staccano (Terra/EyeCruiserParts.cpp): torrette, motori, il ponte di comando, le ali, gli anelli,
# l'occhio; e quelli del CARRO ARMATO IMMENSO in cui l'incrociatore si trasforma quando atterra (cingoli, zampe).
#   R = rossi (Seguaci dell'Occhio: ferro rosso, vene, l'occhio; rif. 05, 14)
#   O = oro (Fedeli: marmo bianco e oro, ali di luce, anelli con le rune; rif. 04, 13)
#   V = verdi (Fnord: chitina, ossa, zampe di ragno, uova che brillano; rif. 06, 08, 12)
#
# Uso:
#   blender -b --factory-startup --python Tools/incrociatori_blender.py -- foto <cartella> [R O V]   le foto di prova
#   blender -b --factory-startup --python Tools/incrociatori_blender.py -- fbx <cartella> [prefissi]  i file per Unreal
# poi (editor chiuso) EYE_FBX=<cartella> UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=Tools/import_modelli.py
# -> /Game/Modelli/SM_INC_<F>_<Pezzo>.
#
# Le misure sono "da modellino" (circa 1/10 del vero): nel gioco ogni pezzo si ingrandisce (EyeCruiserParts.cpp).
# Funziona anche con Blender 3.3 (qui sotto le differenze rispetto ai 4.x, senza cambiare modelli_lib.py).
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib
import modelli_lib
importlib.reload(modelli_lib)
from modelli_lib import *
import bpy
import numpy as np

OLD = not hasattr(bpy.types.Mesh, "shade_smooth")


# ----------------------------------------------------------------------
# Blender 3.3: niente shade_smooth / set_sharp_from_angle / color_attributes FLOAT nel FBX, "Emission" senza "Color"
# ----------------------------------------------------------------------
def to_obj(p, name, sharp=38.0):
    if not OLD:
        return to_object(p, name, sharp)
    P = p.pos() * V(0.01, -0.01, 0.01)
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(q) for q in P], [], p.f)
    me.validate()
    C = np.vstack(p.c); D = np.vstack(p.d)
    li = np.zeros(len(me.loops), dtype=np.int32)
    me.loops.foreach_get("vertex_index", li)
    vc = me.vertex_colors.new(name="Col")
    buf = np.concatenate([np.sqrt(np.clip(C, 0, 1)), D[:, 0:1]], 1)[li]
    vc.data.foreach_set("color", buf.astype(np.float32).ravel())
    for nm, a, b in (("UVMap", D[:, 1], D[:, 2]), ("UV1", D[:, 3], np.zeros(len(D)))):
        uv = me.uv_layers.new(name=nm)
        uv.data.foreach_set("uv", np.stack([a, b], 1)[li].astype(np.float32).ravel())
    me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    me.use_auto_smooth = True
    me.auto_smooth_angle = math.radians(sharp)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def esporta(objs, folder):
    os.makedirs(folder, exist_ok=True)
    for o in objs:
        bpy.ops.object.select_all(action='DESELECT')
        o.select_set(True)
        bpy.context.view_layer.objects.active = o
        kw = dict(filepath=os.path.join(folder, o.name + ".fbx"), use_selection=True, object_types={'MESH'},
                  mesh_smooth_type='FACE', use_triangles=True, add_leaf_bones=False, bake_anim=False,
                  axis_forward='-Z', axis_up='Y', global_scale=1.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE')
        try:
            bpy.ops.export_scene.fbx(colors_type='LINEAR', **kw)
        except TypeError:
            bpy.ops.export_scene.fbx(**kw)


def mat_foto():
    m = bpy.data.materials.get("AnteprimaInc")
    if m:
        return m
    m = bpy.data.materials.new("AnteprimaInc"); m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear()
    out = nt.nodes.new("ShaderNodeOutputMaterial"); bs = nt.nodes.new("ShaderNodeBsdfPrincipled")
    at = nt.nodes.new("ShaderNodeVertexColor"); at.layer_name = "Col"
    sq = nt.nodes.new("ShaderNodeVectorMath"); sq.operation = 'MULTIPLY'
    nt.links.new(at.outputs["Color"], sq.inputs[0]); nt.links.new(at.outputs["Color"], sq.inputs[1])
    uv = nt.nodes.new("ShaderNodeUVMap"); uv.uv_map = "UVMap"
    sp = nt.nodes.new("ShaderNodeSeparateXYZ"); nt.links.new(uv.outputs[0], sp.inputs[0])
    nt.links.new(sq.outputs[0], bs.inputs["Base Color"])
    nt.links.new(sp.outputs[0], bs.inputs["Roughness"]); nt.links.new(sp.outputs[1], bs.inputs["Metallic"])
    em = "Emission Color" if "Emission Color" in bs.inputs else "Emission"
    nt.links.new(sq.outputs[0], bs.inputs[em])
    k = nt.nodes.new("ShaderNodeMath"); k.operation = 'MULTIPLY'; k.inputs[1].default_value = 7.0
    nt.links.new(at.outputs["Alpha"], k.inputs[0]); nt.links.new(k.outputs[0], bs.inputs["Emission Strength"])
    nt.links.new(bs.outputs[0], out.inputs[0])
    return m


def foto(path, look, dist, yaw=25.0, pitch=12.0, size=(1200, 800), lens=40, sky=(0.07, 0.08, 0.1)):
    try:
        photo(path, look, dist, yaw, pitch, size, lens, sky, 32)
    except TypeError:
        bpy.context.scene.view_settings.view_transform = 'Filmic'
        bpy.context.scene.render.filepath = path
        bpy.ops.render.render(write_still=True)


if OLD:
    # photo() di modelli_lib usa 'AgX' (Blender 4): qui si ripiega su 'Filmic'
    _vt = bpy.types.ColorManagedViewSettings
    _orig_photo = photo

    def photo(path, look, dist, yaw=25.0, pitch=8.0, size=(900, 900), lens=55, sky=(0.10, 0.11, 0.14), samples=40):
        sc = bpy.context.scene
        try:
            return _orig_photo(path, look, dist, yaw, pitch, size, lens, sky, samples)
        except TypeError:
            sc.view_settings.view_transform = 'Filmic'
            sc.render.filepath = path
            bpy.ops.render.render(write_still=True)


# ----------------------------------------------------------------------
# I MATERIALI
# ----------------------------------------------------------------------
M = {
    # rossi
    "rosso": Mat((0.32, 0.035, 0.03), 0.42, 0.35, edge=(0.13, 0.1, 0.1), var=0.22, crack=(0.7, 0.06, 0.03)),
    "rosso2": Mat((0.2, 0.025, 0.022), 0.5, 0.3, edge=(0.12, 0.09, 0.09), var=0.2),
    "ferro": Mat((0.045, 0.04, 0.042), 0.45, 0.8, edge=(0.25, 0.24, 0.24), var=0.25),
    "vena": Mat((0.45, 0.02, 0.02), 0.35, 0.0, glow=0.22, groove=0.1),
    "rlux": Mat((1.0, 0.12, 0.05), 0.3, 0.0, glow=0.95),
    "iride": Mat((1.0, 0.25, 0.06), 0.25, 0.0, glow=1.0),
    "pupilla": Mat((0.01, 0.003, 0.003), 0.2, 0.0),
    "bianco": Mat((0.8, 0.7, 0.65), 0.3, 0.0, var=0.1),
    "fuoco": Mat((1.0, 0.5, 0.25), 0.4, 0.0, glow=1.0),
    # oro
    "marmo": Mat((0.86, 0.83, 0.77), 0.32, 0.05, edge=(0.55, 0.5, 0.42), var=0.07, crack=(0.4, 0.35, 0.3)),
    "oro": Mat((0.95, 0.6, 0.16), 0.22, 1.0, edge=(1.0, 0.88, 0.55), var=0.1),
    "luce": Mat((1.0, 0.86, 0.5), 0.4, 0.0, glow=1.0),
    "piuma": Mat((1.0, 0.92, 0.66), 0.5, 0.0, glow=0.75),
    "penna": Mat((0.80, 0.76, 0.67), 0.62, 0.0, edge=(0.92, 0.88, 0.78), var=0.14),
    "penna2": Mat((0.60, 0.54, 0.44), 0.62, 0.0, edge=(0.86, 0.80, 0.68), var=0.16),
    "penna3": Mat((0.40, 0.33, 0.23), 0.58, 0.0, edge=(0.80, 0.68, 0.44), var=0.18),
    "azzurro": Mat((0.4, 0.8, 1.0), 0.3, 0.0, glow=0.9),
    # verdi
    "chitina": Mat((0.05, 0.11, 0.05), 0.3, 0.25, edge=(0.12, 0.22, 0.08), var=0.3, groove=0.55),
    "chitina2": Mat((0.02, 0.045, 0.025), 0.35, 0.2, edge=(0.08, 0.16, 0.06), var=0.25, groove=0.5),
    "osso": Mat((0.72, 0.68, 0.56), 0.62, 0.0, edge=(0.92, 0.9, 0.8), var=0.2, crack=(0.2, 0.18, 0.12)),
    "vlux": Mat((0.35, 1.0, 0.22), 0.3, 0.0, glow=1.0),
    "uovo": Mat((0.13, 0.32, 0.035), 0.12, 0.0, glow=0.09, var=0.10, vivo=True),
    "tela": Mat((0.75, 0.8, 0.72), 0.8, 0.0, glow=0.1, var=0.05),
}


def spike(p, mat, a, b, r):
    cyl(p, mat, a, b, r, r * 0.08, seg=10, bevel=0.05)


def eye(p, c, r, look=(1, 0, 0), slit=True, iris="iride"):
    """L'occhio: il bianco, l'iride che brucia, la pupilla (a fessura)."""
    c = V(*c); d = unit(look)
    R = rot(math.degrees(math.asin(d[2])), math.degrees(math.atan2(d[1], d[0])), 0)
    ball(p, M["bianco"], c, r, seg=28, ring=16)
    ball(p, M[iris], c + d * r * 0.86, V(r * 0.22, r * 0.62, r * 0.62), R=R, seg=28, ring=12)
    ball(p, M["pupilla"], c + d * r * 1.03, V(r * 0.1, r * (0.12 if slit else 0.3), r * (0.48 if slit else 0.3)), R=R, seg=16, ring=8)


def track(p, belt, wheel, L=900.0, H=230.0, W=170.0, r=105.0):
    """Un cingolo: le piastre attorno al percorso (due rette e due mezzi cerchi), le ruote, la corona dentata."""
    half = L / 2 - r
    zc = -H + r
    per = 4 * half + 2 * PI * r
    n = 56
    for k in range(n):
        s = per * k / n
        if s < 2 * half:
            x, z, a = half - s, -H, 180.0        # sotto, verso dietro
        elif s < 2 * half + PI * r:
            t = (s - 2 * half) / r
            x, z, a = -half - math.sin(t) * r, zc - math.cos(t) * r, 180.0 + math.degrees(t)
        elif s < 4 * half + PI * r:
            x, z, a = -half + (s - 2 * half - PI * r), zc + r, 0.0
        else:
            t = (s - 4 * half - PI * r) / r
            x, z, a = half + math.sin(t) * r, zc + math.cos(t) * r, math.degrees(t)
        Rt = rot(-a if a <= 180 else -a, 0, 0)
        box(p, belt, (x, 0, z), (per / n * 0.8, W, 16), R=rot(a, 0, 0), bev=0.25)
        box(p, belt, (x, 0, z) + rot(a, 0, 0) @ V(0, 0, -9), (per / n * 0.3, W * 0.8, 10), R=rot(a, 0, 0), bev=0.3)
    for i in range(6):
        x = -half + 2 * half * i / 5
        cyl(p, wheel, (x, -W * 0.42, zc - r + 48), (x, W * 0.42, zc - r + 48), 46, seg=20)
        cyl(p, M["ferro"], (x, -W * 0.48, zc - r + 48), (x, W * 0.48, zc - r + 48), 14, seg=10)
    for s in (-1, 1):
        cyl(p, wheel, (s * half, -W * 0.45, zc), (s * half, W * 0.45, zc), r * 0.82, seg=24)
        for k in range(10):
            a = 2 * PI * k / 10
            box(p, M["ferro"], (s * half + math.cos(a) * r * 0.86, 0, zc + math.sin(a) * r * 0.86), (18, W * 0.5, 18))


# ----------------------------------------------------------------------
# I PEZZI (origine: dove si attacca allo scafo)
# ----------------------------------------------------------------------
def R_Torretta():
    """Le due canne lunghe con le prese d'aria, la corazza a scaglie con le vene, l'occhio davanti (rif. 05)."""
    p = Pezzo()
    cyl(p, M["ferro"], (0, 0, 0), (0, 0, 40), 125, 115, seg=28)
    box(p, M["rosso"], (10, 0, 90), (220, 200, 100), bev=0.3, taper=0.78)
    box(p, M["rosso2"], (-40, 0, 150), (120, 150, 40), bev=0.35)
    for s in (-1, 1):
        box(p, M["rosso"], (0, s * 108, 85), (180, 30, 80), R=rot(0, 0, s * -12), bev=0.3)
        for k in range(4):
            box(p, M["rosso2"], (-60 + k * 42, s * 125, 70), (36, 10, 50), R=rot(0, 0, s * -12), bev=0.3)
        y = s * 42
        cyl(p, M["rosso"], (80, y, 98), (190, y, 98), 30, 24, seg=18)
        cyl(p, M["ferro"], (190, y, 98), (420, y, 98), 15, 14, seg=16)
        cyl(p, M["rosso"], (380, y, 98), (450, y, 98), 22, 22, seg=18)
        for k in range(4):
            box(p, M["pupilla"], (395 + k * 14, y, 120), (7, 14, 6))
        tube(p, M["vena"], [(90, y + s * 20, 115), (150, y + s * 26, 110), (220, y + s * 10, 118)], 4, 2)
    eye(p, (118, 0, 92), 30, slit=True)
    for k in range(5):
        a = k * 1.3
        tube(p, M["vena"], [(-80, -70 + k * 35, 141), (-20, -60 + k * 30 + 12 * math.sin(a), 140), (60, -50 + k * 25, 120)], 4.5, 2)
    for s in (-1, 1):
        spike(p, M["rosso2"], (-70, s * 60, 165), (-120, s * 80, 260), 18)
    return p


def R_Motore():
    p = Pezzo()
    prof = lambda t: 70 + 45 * math.sin(min(1, t * 1.3) * PI * 0.5) - 25 * max(0, t - 0.8) * 5
    xs = np.linspace(220, -200, 14)
    loft(p, M["rosso"], np.stack([xs, xs * 0, xs * 0], 1), np.array([prof(i / 13) for i in range(14)]), (0, 0, 1), 28, exp=2.4)
    cyl(p, M["ferro"], (-190, 0, 0), (-250, 0, 0), 96, 86, seg=28)
    cyl(p, M["fuoco"], (-235, 0, 0), (-256, 0, 0), 76, 76, seg=28)
    cyl(p, M["ferro"], (230, 0, 0), (200, 0, 0), 60, 82, seg=24)
    cyl(p, M["pupilla"], (232, 0, 0), (226, 0, 0), 52, 52, seg=24)
    for k in range(6):
        a = 2 * PI * k / 6
        box(p, M["rosso2"], (-40, math.cos(a) * 112, math.sin(a) * 112), (300, 14, 30), R=rot(0, 0, math.degrees(a)), bev=0.3)
    for k in range(5):
        box(p, M["ferro"], (60 - k * 46, 0, 112), (30, 60, 20), bev=0.3)
    for s in (-1, 1):
        box(p, M["rlux"], (100, s * 108, 0), (80, 8, 12))
    return p


def R_Ponte():
    """La torre di comando: gradini di ferro rosso, la feritoia accesa, le antenne a spina."""
    p = Pezzo()
    box(p, M["rosso"], (0, 0, 60), (340, 260, 120), bev=0.25, taper=0.82)
    box(p, M["rosso2"], (-20, 0, 160), (240, 190, 90), bev=0.25, taper=0.8)
    box(p, M["rosso"], (-30, 0, 235), (150, 130, 70), bev=0.3, taper=0.75)
    box(p, M["rlux"], (68, 0, 168), (8, 160, 14))
    box(p, M["rlux"], (40, 0, 240), (6, 90, 10))
    eye(p, (70, 0, 245), 26, slit=True)
    for s in (-1, 1):
        spike(p, M["ferro"], (-60, s * 40, 265), (-110, s * 50, 430), 12)
        box(p, M["ferro"], (0, s * 140, 50), (260, 30, 70), bev=0.3)
    spike(p, M["ferro"], (-50, 0, 270), (-60, 0, 520), 9)
    for k in range(6):
        tube(p, M["vena"], [(-160, -120 + k * 48, 20), (-100, -110 + k * 44, 90), (-60, -80 + k * 30, 150)], 5, 2.5)
    return p


def R_Ala():
    """L'ala a freccia (destra, +Y), rossa con la fascia scura e la punta accesa (rif. 14)."""
    p = Pezzo()
    def fn(u, w):
        span = u * 1300
        lead = 260 - u * 640
        chord = 520 * (1 - u) + 110 * u
        x = lead - w * chord
        z = 10 * math.sin(u * PI) + u * 60
        return V(x, span, z), V(0, 0, 1)
    grid_plate(p, M["rosso"], fn, 16, 6, 70, trim=M["ferro"], trim_r=12, puff=40)
    def fn2(u, w):
        P, N = fn(u, w * 0.25)
        return P + V(0, 0, 18), N
    grid_plate(p, M["ferro"], lambda u, w: fn2(0.05 + u * 0.9, w), 14, 3, 10)
    tip, _ = fn(1, 0.5)
    ball(p, M["rlux"], tip + V(-20, 20, 0), 22)
    cyl(p, M["rosso2"], tip + V(60, 0, 0), tip + V(-140, 0, 0), 18, 10)
    for s in (0.35, 0.65):
        P, _ = fn(s, 0.4)
        spike(p, M["rosso2"], P + V(0, 0, 20), P + V(-160, 0, 190), 26)
    return p


def R_Occhio():
    """L'OCCHIO della prua: il globo nell'orbita corazzata, le palpebre di ferro, gli occhi piccoli intorno (rif. 14)."""
    p = Pezzo()
    eye(p, (0, 0, 0), 150, slit=False)
    band_ring(p, M["rosso"], (40, 0, 0), 165, 70, 40, R=rot(90, 0, 0), seg=64)
    band_ring(p, M["ferro"], (75, 0, 0), 150, 20, 16, R=rot(90, 0, 0), seg=64)
    shell(p, M["rosso"], (-20, 0, 0), (200, 230, 210), (-80, 80), (25, 70), thick=26, trim=M["ferro"], trim_r=6)
    shell(p, M["rosso2"], (-20, 0, 0), (200, 230, 210), (-80, 80), (-70, -30), thick=26, trim=M["ferro"], trim_r=6)
    for k in range(6):
        a = 2 * PI * (k + 0.5) / 6
        c = V(30, math.cos(a) * 230, math.sin(a) * 200)
        ball(p, M["rosso2"], c - V(20, 0, 0), 42)
        ball(p, M["iride"], c + V(18, 0, 0), V(10, 24, 24))
    for k in range(8):
        a = 2 * PI * k / 8 + 0.2
        tube(p, M["vena"], [(60, math.cos(a) * 175, math.sin(a) * 175), (-10, math.cos(a + 0.2) * 215, math.sin(a + 0.2) * 210), (-90, math.cos(a + 0.1) * 230, math.sin(a + 0.1) * 215)], 7, 3)
    return p


def R_Cingolo():
    p = Pezzo()
    track(p, M["ferro"], M["rosso2"])
    box(p, M["rosso"], (0, 0, 15), (980, 220, 50), bev=0.3)
    for s in (-1, 1):
        for k in range(7):
            x = -390 + k * 130
            box(p, M["rosso"], (x, s * 100, -60), (120, 24, 150), R=rot(0, 0, s * -8), bev=0.25)
            spike(p, M["ferro"], (x + 40, s * 112, -130), (x + 50, s * 118, -190), 14)
            tube(p, M["vena"], [(x - 50, s * 114, -10), (x, s * 116, -60), (x + 40, s * 114, -120)], 3.5, 2)
    return p


def O_Torretta():
    """Il cannone che fluttua: canna di marmo con le fasce d'oro, la bocca di luce (rif. 04)."""
    p = Pezzo()
    ball(p, M["oro"], (0, 0, 0), V(130, 130, 55), seg=32, ring=12)
    cyl(p, M["marmo"], (0, 0, 20), (0, 0, 70), 70, 60, seg=24)
    cyl(p, M["marmo"], (-170, 0, 120), (240, 0, 120), 62, 50, seg=28)
    cyl(p, M["marmo"], (-210, 0, 120), (-170, 0, 120), 40, 62, seg=28)
    for x in (-110, 0, 110, 200):
        band_ring(p, M["oro"], (x, 0, 120), 60 if x < 150 else 52, 22, 10, R=rot(90, 0, 0), seg=40)
    for k in range(5):
        box(p, M["luce"], (90 + k * 26, 0, 172), (12, 30, 8))
    cyl(p, M["oro"], (240, 0, 120), (275, 0, 120), 58, 50, seg=28)
    ball(p, M["luce"], (280, 0, 120), V(24, 44, 44))
    band_ring(p, M["luce"], (120, 0, 120), 105, 6, 3, R=rot(90, 0, 0), seg=48)
    band_ring(p, M["oro"], (0, 0, 0), 120, 14, 8, seg=48)
    return p


def O_Motore():
    p = Pezzo()
    xs = np.linspace(230, -200, 14)
    r = np.array([60 + 55 * math.sin(min(1, i / 13 * 1.5) * PI * 0.5) - 20 * max(0, i / 13 - 0.75) * 4 for i in range(14)])
    loft(p, M["marmo"], np.stack([xs, xs * 0, xs * 0], 1), r, (0, 0, 1), 32)
    for x in (140, 0, -140):
        band_ring(p, M["oro"], (x, 0, 0), 112 if x > -100 else 100, 26, 10, R=rot(90, 0, 0), seg=48)
    cyl(p, M["oro"], (-195, 0, 0), (-240, 0, 0), 92, 82, seg=32)
    cyl(p, M["luce"], (-232, 0, 0), (-250, 0, 0), 74, 74, seg=32)
    ball(p, M["azzurro"], (230, 0, 0), V(20, 55, 55))
    for s in (-1, 1):
        box(p, M["oro"], (20, 0, s * 118), (240, 14, 30), bev=0.4)
    return p


def O_Ponte():
    """La cupola: marmo, la fascia d'oro con l'occhio nel triangolo, le finestre azzurre."""
    p = Pezzo()
    box(p, M["marmo"], (0, 0, 40), (360, 270, 80), bev=0.35, taper=0.85)
    shell(p, M["marmo"], (0, 0, 80), (170, 130, 130), (0, 360), (0, 88), thick=8, nu=36, nv=10)
    band_ring(p, M["oro"], (0, 0, 85), 150, 26, 12, seg=64, eyes=8, eye_fn=lambda q, c, n, u: ball(q, M["azzurro"], c, 9))
    for k in range(10):
        a = 2 * PI * k / 10
        box(p, M["azzurro"], (math.cos(a) * 140, math.sin(a) * 108, 140), (22, 22, 36), R=rot(0, math.degrees(a), 0))
    # il triangolo d'oro con l'occhio, davanti
    tube(p, M["oro"], [(176, -60, 90), (176, 0, 190), (176, 60, 90), (176, -60, 90)], 7, seg=8, n=30)
    ball(p, M["luce"], (178, 0, 120), V(10, 26, 16))
    ball(p, M["pupilla"], (186, 0, 120), V(4, 8, 8))
    cyl(p, M["oro"], (0, 0, 205), (0, 0, 320), 10, 4)
    band_ring(p, M["luce"], (0, 0, 330), 40, 5, 3, R=rot(0, 0, 90), seg=32)
    return p


def penna(p, mat, a, d, L, w, up, bow=0.05, rib="oro"):
    """Una penna vera: la lama larga che si incurva e finisce a punta tonda, col rachide sopra."""
    a, d, up = V(*a), unit(V(*d)), unit(V(*up))
    t = np.array([0, 0.14, 0.32, 0.52, 0.7, 0.84, 0.94, 0.985, 1.0])
    sag = -up * L * bow
    pts = np.array([a + d * L * k + sag * k * k for k in t])
    wide = np.interp(t, (0, 0.14, 0.5, 0.8, 0.94, 0.985, 1.0), (0.24, 0.44, 0.5, 0.45, 0.30, 0.17, 0.03)) * w
    loft(p, M[mat], pts, np.array([(w * 0.03, k) for k in wide]), ref=tuple(up), seg=8)
    tube(p, M[rib], [a + up * w * 0.05, a + d * L * 0.5 + sag * 0.25 + up * w * 0.05, a + d * L * 0.9 + sag * 0.81 + up * w * 0.03], w * 0.05, w * 0.02, seg=4, n=5)


def O_Ala():
    """L'ALA DEGLI ANGELI (destra, +Y). (Claude di Manu) rifatta: erano una dozzina di stecche bianche accese, staccate fra loro. Ora le penne si
    coprono l'una con l'altra su quattro file come in un'ala vera: remiganti lunghe in punta, secondarie, copritrici sopra e sotto."""
    p = Pezzo()
    bone = [V(0, 0, 0), V(-40, 400, 140), V(-160, 900, 230), V(-340, 1350, 220)]
    B = spline(bone, 101)
    at = lambda t: B[int(round(np.clip(t, 0, 1) * 100))]
    def lungo(t):
        k = int(np.clip(t * 100, 1, 99)); return unit(B[k + 1] - B[k - 1])
    def verso(t):      # dove punta la penna: indietro vicino alla spalla, sempre piu' in fuori verso la punta
        return unit(V(-1.0, 0.02 + 1.35 * t ** 1.7, -0.20 + 0.10 * t))
    def piano(t):
        n = np.cross(verso(t), lungo(t)); return unit(n if n[2] > 0 else -n)
    rng = np.random.RandomState(4)
    # dalla fila di sotto a quella di sopra: (quante, da, a, lunghezza, larghezza, quanto sopra l'osso, stoffa)
    n = 12
    for k in range(n):                                               # le remiganti: le dita dell'ala
        s = k / (n - 1.0); t = 0.60 + 0.40 * s
        penna(p, "penna3", at(t) - piano(t) * (4 + 2 * s), verso(t), 760 - 120 * abs(s - 0.35) * 1.6 + rng.uniform(-14, 14), 128 - 20 * s, piano(t), 0.05)
    n = 17
    for k in range(n):                                               # le secondarie
        s = k / (n - 1.0); t = 0.03 + 0.59 * s
        penna(p, "penna2", at(t) - piano(t) * 2, verso(t), 470 + 210 * s + rng.uniform(-12, 12), 128, piano(t), 0.05)
    for side in (1, -1):                                             # le copritrici, sopra e sotto
        for n, L, w, h, m in ((19, 300, 92, 14, "penna"), (22, 175, 74, 24, "penna"), (24, 92, 56, 32, "penna2")):
            if side < 0 and L > 200:
                continue
            for k in range(n):
                s = k / (n - 1.0); t = 0.015 + 0.965 * s
                penna(p, m, at(t) + piano(t) * h * side, verso(t), L * (0.82 + 0.3 * math.sin(PI * s)) + rng.uniform(-6, 6), w * (1 - 0.25 * s), piano(t) * side, 0.02 if L > 200 else 0.06, rib="penna")
    for k in range(4):                                               # il ciuffo del polso
        penna(p, "penna", at(0.62) + piano(0.62) * (30 + k * 5), V(-0.55, 1, 0.12 + 0.05 * k), 250 - 40 * k, 62, piano(0.62), 0.04, rib="penna")
    # l'osso: marmo a segmenti, cerchiato d'oro, con l'occhio sul polso
    tube(p, M["marmo"], bone, 34, 13, seg=12, n=22)
    for t in (0.02, 0.16, 0.30, 0.44, 0.74, 0.88):
        d = lungo(t); r = 42 - 24 * t
        cyl(p, M["oro"], at(t) - d * 13, at(t) + d * 13, r, r, seg=16, bevel=0.2)
    c = at(0.60)
    ball(p, M["oro"], c, 48, seg=20, ring=12)
    eye(p, c + V(26, 0, 14), 34, look=(1, 0, 0.35), slit=False, iris="azzurro")
    spike(p, M["oro"], at(0.985), at(1.0) + lungo(0.99) * 90, 17)
    return p


def O_Anello():
    """L'ANELLO con le rune e gli occhi incastonati, attorno allo scafo (asse X)."""
    p = Pezzo()
    eyef = lambda q, c, n, u: (ball(q, M["oro"], c, 22), ball(q, M["luce"], c + n * 14, V(8, 12, 12)))
    band_ring(p, M["oro"], (0, 0, 0), 700, 120, 36, R=rot(90, 0, 0), seg=128, eyes=12, eye_fn=eyef)
    band_ring(p, M["marmo"], (0, 0, 0), 660, 70, 22, R=rot(90, 0, 0), seg=128)
    for k in range(48):
        a = 2 * PI * k / 48
        box(p, M["luce"], (62, math.cos(a) * 718, math.sin(a) * 718), (6, 30, 14), R=rot(0, 0, math.degrees(a)))
    band_ring(p, M["luce"], (0, 0, 0), 760, 8, 4, R=rot(90, 0, 0), seg=128)
    return p


def O_Cingolo():
    p = Pezzo()
    track(p, M["marmo"], M["oro"])
    box(p, M["marmo"], (0, 0, 15), (980, 220, 50), bev=0.3)
    for s in (-1, 1):
        box(p, M["marmo"], (0, s * 100, -70), (900, 26, 160), bev=0.2)
        for k in range(5):
            x = -340 + k * 170
            box(p, M["oro"], (x, s * 116, -70), (110, 8, 110), bev=0.3)
            ball(p, M["luce"], (x, s * 122, -70), V(10, 6, 18))
        tube(p, M["oro"], [(-450, s * 116, -150), (450, s * 116, -150)], 6, n=4)
        tube(p, M["oro"], [(-450, s * 116, 8), (450, s * 116, 8)], 6, n=4)
    return p


def V_Torretta():
    """Il bulbo di chitina con le spine d'osso e la bocca verde che sputa (rif. 12)."""
    p = Pezzo()
    gro = lambda d: 1.0 + 0.06 * math.sin(d[0] * 9) * math.sin(d[1] * 7) + 0.04 * math.sin(d[2] * 13)
    ball(p, M["chitina"], (0, 0, 70), V(150, 130, 90), seg=32, ring=16, disp=gro)
    ball(p, M["chitina2"], (0, 0, 15), V(130, 120, 30), seg=28, ring=8)
    for k in range(5):
        box(p, M["chitina2"], (-90 + k * 44, 0, 150), (40, 160, 22), R=rot(0, 0, 0), bev=0.45, taper=0.7)
    ball(p, M["osso"], (150, 0, 80), V(50, 70, 60))
    ball(p, M["vlux"], (192, 0, 80), V(18, 42, 34))
    for s in (-1, 1):
        cyl(p, M["osso"], (120, s * 50, 60), (330, s * 40, 70), 20, 12, seg=14)
        cyl(p, M["vlux"], (330, s * 40, 70), (345, s * 40, 70), 11, 11, seg=12)
        tube(p, M["osso"], [(140, s * 60, 40), (210, s * 80, 0), (250, s * 60, -30)], 12, 3, seg=8)
        for k in range(3):
            spike(p, M["osso"], (-60 + k * 50, s * 80, 140), (-110 + k * 40, s * 150, 250), 14)
    for k in range(8):
        a = 2 * PI * k / 8
        ball(p, M["vlux"], (110 + 10 * math.cos(a), math.cos(a) * 70, 120 + math.sin(a) * 16), 7)
    return p


def V_Motore():
    p = Pezzo()
    tube(p, M["chitina"], [(220, 0, 0), (60, 0, 0), (-120, 0, 0), (-220, 0, 0)], 90, 70, seg=24, n=24, ridges=7, depth=0.18)
    cyl(p, M["osso"], (-210, 0, 0), (-260, 0, 0), 80, 95, seg=24)
    cyl(p, M["vlux"], (-250, 0, 0), (-268, 0, 0), 78, 78, seg=24)
    for k in range(4):
        a = 2 * PI * k / 4 + 0.4
        tube(p, M["osso"], [(150, math.cos(a) * 90, math.sin(a) * 90), (0, math.cos(a) * 125, math.sin(a) * 125), (-200, math.cos(a) * 105, math.sin(a) * 105)], 12, 7, seg=8)
    for k in range(6):
        ball(p, M["vlux"], (120 - k * 50, 0, 92), 9)
    return p


def V_Ponte():
    """La testa del carapace: gli otto occhi accesi, le mandibole d'osso."""
    p = Pezzo()
    gro = lambda d: 1.0 + 0.05 * math.sin(d[1] * 11) + 0.04 * math.sin(d[0] * 8)
    ball(p, M["chitina"], (0, 0, 80), V(240, 190, 120), seg=36, ring=18, disp=gro)
    ball(p, M["chitina2"], (-60, 0, 170), V(140, 120, 50), seg=28, ring=10)
    for (x, y, z, r) in ((215, -45, 120, 22), (215, 45, 120, 22), (200, -95, 140, 15), (200, 95, 140, 15), (185, -25, 165, 12), (185, 25, 165, 12), (230, -20, 95, 10), (230, 20, 95, 10)):
        ball(p, M["osso"], (x - 6, y, z), r * 1.25)
        ball(p, M["vlux"], (x + r * 0.5, y, z), r)
    for s in (-1, 1):
        tube(p, M["osso"], [(200, s * 70, 40), (300, s * 90, 10), (360, s * 40, -40), (380, s * 10, -20)], 22, 6, seg=10, ridges=4)
        for k in range(4):
            spike(p, M["osso"], (-80 + k * 60, s * 120, 170), (-140 + k * 50, s * 200, 300), 16)
    return p


def V_Zampa():
    """La ZAMPA DI RAGNO (destra, +Y), dall'anca: si alza in su e scende fino al suolo. Il gioco la ripiega contro lo scafo."""
    p = Pezzo()
    J = [V(0, 0, 0), V(0, 360, 260), V(0, 760, 120), V(0, 980, -520), V(0, 1040, -900)]
    ball(p, M["chitina2"], J[0], 80)
    for i in range(4):
        r1, r2 = (70, 55, 46, 30)[i], (55, 46, 30, 10)[i]
        tube(p, M["chitina"] if i % 2 == 0 else M["chitina2"], [J[i], (J[i] + J[i + 1]) / 2 + V(0, 0, 30), J[i + 1]], r1, r2, seg=16, n=14, ridges=3, depth=0.12)
        if i < 3:
            ball(p, M["osso"], J[i + 1], r2 * 1.35)
            ball(p, M["vlux"], J[i + 1] + V(r2 * 0.9, 0, r2 * 0.6), 12)
        for k in range(3):
            q = J[i] + (J[i + 1] - J[i]) * (0.25 + 0.25 * k)
            spike(p, M["osso"], q + V(0, 0, r2 * 0.9), q + V(-20, 40, r2 * 0.9 + 90 - i * 15), 10)
    spike(p, M["osso"], J[4], J[4] + V(0, 30, -140), 24)
    return p


def V_Costola():
    """La COSTOLA: un arco d'osso sopra lo scafo (piano YZ), centro in basso."""
    p = Pezzo()
    pts = [V(0, math.cos(a) * 520, math.sin(a) * 420) for a in np.linspace(0.05, PI - 0.05, 9)]
    tube(p, M["osso"], pts, 42, 42, seg=14, n=40, ridges=10, depth=0.12)
    for k in range(1, 8):
        a = PI * k / 8
        c = V(0, math.cos(a) * 520, math.sin(a) * 420)
        spike(p, M["osso"], c, c + unit(V(-0.4, math.cos(a), math.sin(a))) * 130, 16)
    ball(p, M["vlux"], (0, 0, 438), 18)
    return p


def V_Sacco():
    """Le UOVA che pulsano, in un grappolo avvolto nella tela."""
    p = Pezzo()
    rng = np.random.RandomState(4)
    for k in range(14):
        c = V(rng.uniform(-150, 150), rng.uniform(-110, 110), rng.uniform(0, 160))
        r = rng.uniform(40, 70)
        ball(p, M["uovo"], c, V(r, r * 0.9, r * 1.25), seg=16, ring=10)
    for k in range(10):
        a = rng.uniform(0, 2 * PI)
        tube(p, M["tela"], [(math.cos(a) * 200, math.sin(a) * 150, -10), (math.cos(a + 0.6) * 120, math.sin(a + 0.6) * 90, 120), (math.cos(a + 1.1) * 40, math.sin(a + 1.1) * 30, 230)], 3, 1.5, seg=5)
    ball(p, M["chitina2"], (0, 0, -10), V(200, 150, 30), seg=24, ring=8)
    return p


CAT = {
    "INC_R_Torretta": (R_Torretta, 14000), "INC_R_Motore": (R_Motore, 9000), "INC_R_Ponte": (R_Ponte, 12000),
    "INC_R_Ala": (R_Ala, 6000), "INC_R_Occhio": (R_Occhio, 16000), "INC_R_Cingolo": (R_Cingolo, 16000),
    "INC_O_Torretta": (O_Torretta, 14000), "INC_O_Motore": (O_Motore, 10000), "INC_O_Ponte": (O_Ponte, 14000),
    "INC_O_Ala": (O_Ala, 20000), "INC_O_Anello": (O_Anello, 16000), "INC_O_Cingolo": (O_Cingolo, 16000),
    "INC_V_Torretta": (V_Torretta, 14000), "INC_V_Motore": (V_Motore, 9000), "INC_V_Ponte": (V_Ponte, 14000),
    "INC_V_Zampa": (V_Zampa, 10000), "INC_V_Costola": (V_Costola, 6000), "INC_V_Sacco": (V_Sacco, 14000),
}

_obj = {}


def decima(o, tri):
    n = sum(len(f.vertices) - 2 for f in o.data.polygons)
    if n > tri:
        m = o.modifiers.new("dec", 'DECIMATE'); m.ratio = tri / n
        bpy.context.view_layer.objects.active = o
        bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
        bpy.ops.object.modifier_apply(modifier="dec")
    return n


def oggetto(k):
    if k not in _obj:
        fn, tri = CAT[k]
        p = fn()
        finish(p, 16, ao_dist=40.0)
        o = to_obj(p, "SM_" + k)
        n = decima(o, tri)
        print("MODELLO %-18s %6d -> %6d triangoli" % (k, n, sum(len(f.vertices) - 2 for f in o.data.polygons)), flush=True)
        o.data.materials.append(mat_foto())
        _obj[k] = o
    return _obj[k]


def metti(k, at, R=None, s=1.0, mir=False):
    """Una copia del pezzo nella scena (per le foto)."""
    src = oggetto(k)
    o = bpy.data.objects.new(k + "_c", src.data)
    bpy.context.scene.collection.objects.link(o)
    at = V(*at)
    o.location = (at[0] * 0.01, -at[1] * 0.01, at[2] * 0.01)
    if R is not None:
        e = R
        o.rotation_euler = (math.radians(-e[2]), math.radians(-e[0]) * -1, math.radians(-e[1]))
    o.scale = (s, -s if mir else s, s)
    return o


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, scelte = a[0], os.path.abspath(a[1]), a[2:]
    clear()
    if modo == "fbx":
        ks = [k for k in CAT if not scelte or any(k.startswith(s) or k[4:].startswith(s) for s in scelte)]
        objs = [oggetto(k) for k in ks]
        esporta(objs, cart)
        return
    os.makedirs(cart, exist_ok=True)
    for f in scelte or ["R", "O", "V"]:
        pz = [k for k in CAT if k[4] == f]
        for o in list(bpy.data.objects):
            if o.name.endswith("_c"):
                bpy.data.objects.remove(o)
        for i, k in enumerate(pz):
            col, row = i % 3, i // 3
            metti(k, (row * -1400, (col - 1) * 1500, 0))
        for o in _obj.values():
            o.hide_render = True
        photo(os.path.join(cart, "inc_" + f + ".png"), (-700, 0, 150), 4200, yaw=35, pitch=26, size=(1600, 1000), lens=38, sky=(0.06, 0.07, 0.09), samples=24)


if __name__ == "__main__":
    main()

# Gli esempi degli incrociatori-citta': blender -b --factory-startup --python idee.py -- <R|O|V> <A,B,C> <cartella> [bozza]
import sys, os, math, random, json
W = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(W, ".."))
ar = sys.argv[sys.argv.index("--") + 1:]; FZ, QUALI, OUT = ar[0], ar[1].split(","), ar[2]; BOZZA = len(ar) > 3
sys.argv = sys.argv[:sys.argv.index("--")] + ["--", "niente", "niente"]
import importlib
mod = importlib.import_module({"R": "case_seguaci_blender", "O": "case_fedeli_blender", "V": "case_fnord_blender"}[FZ]); globals().update({k: v for k, v in vars(mod).items() if not k.startswith("__")})
import bpy, bmesh
import torrette_blender as TB
from torrette_blender import FERRO, GHISA, RUGG, ORO, MARMO, LUCE, CHIT, CHIT2, OSSO, ACIDO, CARNE, NERO, BRACE as FUOCO, OCCHIO, IRIDE
from mathutils import Matrix, Vector
from bpy_extras.object_utils import world_to_camera_view
FL = np.diag([1.0, -1.0, 1.0]); fatti = {}; SEGNI = []
STR = Mat((0.028, 0.029, 0.033), .55, .1, edge=None, var=.4); TERRA = Mat((0.050, 0.043, 0.037), .95, 0, edge=None, var=.6)
r_ = random.Random(5)


def mesh_di(chiave, f, lim=26000):
    if chiave not in fatti:
        q = f(); o = to_object(q, "m_%s" % chiave); o.data.materials.append(preview_material()); n = sum(len(x.vertices) - 2 for x in o.data.polygons); lim = (7000 if BOZZA else lim) if chiave.startswith('K_') else 900000
        if n > lim: d = o.modifiers.new("d", 'DECIMATE'); d.ratio = lim / n; bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.modifier_apply(modifier="d")
        me = o.data; me.use_fake_user = True; bpy.data.objects.remove(o); fatti[chiave] = me
    return fatti[chiave]


def posa(chiave, f, t=(0, 0, 0), R=E3, s=(1, 1, 1)):
    """Un pezzo nel mondo. t in blocchi."""
    me = mesh_di(chiave, f); o = bpy.data.objects.new("i", me); M = FL @ (np.asarray(R, float) @ np.diag(V(*np.broadcast_to(s, 3)))) @ FL; T = V(*t) * V(.5, -.5, .5)
    o.matrix_world = Matrix([list(M[i]) + [T[i]] for i in range(3)] + [[0, 0, 0, 1]]); bpy.context.scene.collection.objects.link(o); return o


def kit(n, t=(0, 0, 0), R=E3, s=(1, 1, 1)): return posa("K_" + n, CATALOGO[n], t, R, s)
def casa(k, t, g=0.0, s=1.0, R=None):
    M = Rz(g) if R is None else R
    for n, R_, q, sc, m, v in CASE[k].L: kit(n, tuple(V(*t) + M @ (q * s)), M @ R_, tuple(V(*sc) * s))
def segno(n, t): SEGNI.append((n, V(*t)))
def solo(f, t=(0, 0, 0), R=E3, s=(1, 1, 1)): solo.n += 1; return posa("S%d" % solo.n, f, t, R, s)
solo.n = 0
def P3(fn): p = Pezzo(); fn(p); return p


# ------------------------------------------------------------------ cose comuni
def omino(p):
    m = Mat((.10, .09, .085), .6, .3); [cuscino(p, m, V(0, 12 * e, 42), (16, 15, 84)) for e in SY]; cuscino(p, m, V(0, 0, 112), (28, 46, 58)); [cuscino(p, m, V(6, 30 * e, 106), (15, 14, 60)) for e in SY]; ball(p, m, V(0, 0, 158), (13, 12, 16), seg=10, ring=6); box(p, NERO, (24, 8, 112), (70, 8, 10))
U = .36      # un blocco vero in queste scene: l'incrociatore e' lungo 520 metri
def gente(cx, cy, z, n, rag):
    for i in range(n): a = r_.uniform(0, 6.28); d = rag * math.sqrt(r_.random()); posa("omino", lambda: P3(omino), (cx + math.cos(a) * d, cy + math.sin(a) * d, z), Rz(r_.uniform(0, 360)), U * 1.25)


def quartiere(x0, x1, y0, y1, z, passo=9.5, strada=4.5, k=.33, tipi=(0, 1, 2, 3), vuoto=.06, seme=1, dentro=None, g=None):
    """Isolati di case con le vie in mezzo."""
    q = random.Random(seme); nx, ny = max(1, int((x1 - x0) / passo)), max(1, int((y1 - y0 + strada) / (passo + strada * .6)))
    for i in range(nx):
        for j in range(ny):
            x, y = x0 + (i + .5) * (x1 - x0) / nx, y0 + (j + .5) * (y1 - y0) / ny
            if q.random() < vuoto or (dentro and not dentro(x, y)): continue
            casa("%s_%d" % ("ROV".index(FZ), q.choice(tipi)), (x, y, z), (g if g is not None else (90 if y > 0 else -90)) + (180 if j % 2 and ny > 2 else 0), k * q.uniform(.86, 1.14))


def rovine(rmin=230, n=230, seme=3, occhio=None):
    """La citta' morta attorno. occhio = (yaw, distanza) di chi guarda: davanti a lui niente palazzi."""
    r = random.Random(seme)
    def torre(k):
        def f(p):
            q = random.Random(k); a, b, h = q.uniform(18, 34), q.uniform(16, 30), q.uniform(50, 190); m = Mat((.045, .045, .05), .8, 0, edge=None, var=.4); box(p, m, (0, 0, h * 25), (a * 50, b * 50, h * 50), bev=2)
            for j in range(int(h / 9)):
                for u in range(int(a / 5)):
                    if q.random() < .13: box(p, Mat((.75, .45, .20) if q.random() < .6 else (.25, .45, .75), .4, 0, glow=.35, var=0), ((u - a / 10 + .5) * 250, b * 25 * (1 if j % 2 else -1), (j * 9 + 5) * 50), (120, 6, 130), bev=1)
                    if q.random() < .10: box(p, Mat((.75, .45, .20), .4, 0, glow=.3, var=0), (a * 25 * (1 if u % 2 else -1), (u - a / 10 + .5) * 210, (j * 9 + 5) * 50), (6, 120, 130), bev=1)
            for j in range(4): box(p, m, (q.uniform(-a, a) * 18, q.uniform(-b, b) * 18, h * 50), (q.uniform(200, 600), q.uniform(200, 500), q.uniform(200, 900)), bev=2)
        return lambda: P3(f)
    for i in range(n):
        a = r.uniform(0, 6.283); d = rmin + 620 * r.random() ** .8; k = i % 14
        if occhio and abs((math.degrees(a) - occhio[0] + 180) % 360 - 180) < 34 + 3000 / d: continue
        posa("tor%d" % k, torre(k), (math.cos(a) * d, math.sin(a) * d, -3), Rz(r.choice((0, 90)) + r.uniform(-4, 4)), (.62, .62, r.uniform(.30, .62)))


def terreno(raggio=1500, piatto=170):
    n = 150; g = np.linspace(-1, 1, n); g = np.sign(g) * np.abs(g) ** 1.8 * raggio; X, Y = np.meshgrid(g, g, indexing='ij'); d = np.hypot(X, Y); P = np.stack([X, Y, X * 0], -1); Z = (rum(P, .012, 2) * 5 + rum(P, .045, 3) * 1.8 + rum(P, .16, 4) * .8 + np.abs(rum(P, .09, 6)) * 2.2) * np.clip((d - piatto * .5) / piatto, .10, 1.6) - .6
    p = Pezzo(); vs = np.stack([X, Y, Z], -1).reshape(-1, 3) * 50; I = np.arange(n * n).reshape(n, n); F = [(I[i, j], I[i + 1, j], I[i + 1, j + 1], I[i, j + 1]) for i in range(n - 1) for j in range(n - 1)]; sh = np.clip(.8 + rum(P.reshape(-1, 3), .05, 9) * .7 + rum(P.reshape(-1, 3), .21, 3) * .5, .25, 1.8); p.add(vs, F, TERRA, sh); o = to_object(p, "terra"); o.data.materials.append(preview_material())


def scena(nome, guarda, dist, yaw, pitch, lens=34, sole=((.92, .82, .74), 3.0, 35, 250), cielo=((.040, .047, .062), (.085, .086, .094)), nebbia=(420, 1500), size=(1600, 900)):
    """Cielo coperto, luce bassa di lato, foschia che cresce con la distanza, bagliori morbidi."""
    sc = bpy.context.scene; L = V(*guarda) * V(.5, -.5, .5); a, e = math.radians(yaw), math.radians(pitch); pos = L + V(math.cos(a) * math.cos(e), -math.sin(a) * math.cos(e), math.sin(e)) * dist * .5
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); cam.data.lens = lens; cam.data.clip_end = 5000; cam.location = pos; cam.rotation_euler = Vector(L - pos).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(cam); sc.camera = cam
    def luce(col, en, el, az, ang=3): l = bpy.data.lights.new("Sole", 'SUN'); l.energy = en; l.color = col; l.angle = math.radians(ang); l.shadow_cascade_max_distance = 900; o = bpy.data.objects.new("Sole", l); o.rotation_euler = Vector((-math.cos(math.radians(az)) * math.cos(math.radians(el)), math.sin(math.radians(az)) * math.cos(math.radians(el)), -math.sin(math.radians(el)))).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
    luce(sole[0], sole[1], sole[2], yaw + 62); luce((.55, .68, .95), sole[1] * .6, 40, yaw + 205)
    w = bpy.data.worlds.new("W"); sc.world = w; w.use_nodes = True; nt = w.node_tree; bg = nt.nodes["Background"]; tc = nt.nodes.new("ShaderNodeTexCoord"); sp = nt.nodes.new("ShaderNodeSeparateXYZ"); rp = nt.nodes.new("ShaderNodeValToRGB"); nz = nt.nodes.new("ShaderNodeTexNoise"); mp = nt.nodes.new("ShaderNodeMapping"); mx = nt.nodes.new("ShaderNodeMixRGB"); r2 = nt.nodes.new("ShaderNodeValToRGB")
    nt.links.new(tc.outputs["Generated"], sp.inputs[0]); nt.links.new(sp.outputs[2], rp.inputs[0]); rp.color_ramp.elements[0].position = .0; rp.color_ramp.elements[0].color = (*cielo[1], 1); rp.color_ramp.elements[1].position = .55; rp.color_ramp.elements[1].color = (*cielo[0], 1)
    mp.inputs["Scale"].default_value = (1.4, 1.4, 5.5); nt.links.new(tc.outputs["Generated"], mp.inputs[0]); nt.links.new(mp.outputs[0], nz.inputs["Vector"]); nz.inputs["Scale"].default_value = 2.6; nz.inputs["Detail"].default_value = 9; nz.inputs["Roughness"].default_value = .62; nt.links.new(nz.outputs[0], r2.inputs[0]); r2.color_ramp.elements[0].position = .36; r2.color_ramp.elements[0].color = (.45, .45, .47, 1); r2.color_ramp.elements[1].position = .68; r2.color_ramp.elements[1].color = (1.45, 1.4, 1.35, 1)
    mx.blend_type = 'MULTIPLY'; mx.inputs[0].default_value = 1; nt.links.new(rp.outputs[0], mx.inputs[1]); nt.links.new(r2.outputs[0], mx.inputs[2]); nt.links.new(mx.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = 1.15
    w.mist_settings.start = nebbia[0] * .5; w.mist_settings.depth = nebbia[1] * .5; w.mist_settings.falloff = 'LINEAR'; bpy.context.view_layer.use_pass_mist = True; sc.use_nodes = True; ct = sc.node_tree; ct.nodes.clear(); rl = ct.nodes.new("CompositorNodeRLayers"); m = ct.nodes.new("CompositorNodeMixRGB"); gl = ct.nodes.new("CompositorNodeGlare"); co = ct.nodes.new("CompositorNodeComposite"); k = ct.nodes.new("CompositorNodeMath"); k.operation = 'MULTIPLY'; k.inputs[1].default_value = .86; k.use_clamp = True
    gl.glare_type = 'FOG_GLOW'; gl.quality = 'MEDIUM'; gl.size = 7; gl.threshold = .9; gl.mix = -.55; ct.links.new(rl.outputs["Mist"], k.inputs[0]); ct.links.new(k.outputs[0], m.inputs[0]); ct.links.new(rl.outputs["Image"], m.inputs[1]); m.inputs[2].default_value = (*cielo[1], 1); ct.links.new(m.outputs[0], gl.inputs[0]); ct.links.new(gl.outputs[0], co.inputs[0])
    sc.render.engine = 'BLENDER_EEVEE'; ev = sc.eevee; ev.taa_render_samples = 12 if BOZZA else 40; ev.use_gtao = True; ev.gtao_distance = 6; ev.gtao_factor = 1.4; ev.use_ssr = True; ev.shadow_cascade_size = '4096'; ev.use_soft_shadows = True; sc.render.resolution_x, sc.render.resolution_y = size; sc.render.resolution_percentage = 60 if BOZZA else 100; sc.view_settings.view_transform = 'Filmic'; sc.view_settings.look = 'Medium High Contrast'; sc.view_settings.exposure = .55
    sc.render.filepath = os.path.join(OUT, nome + ".png"); bpy.context.view_layer.update(); json.dump([[n, *list(world_to_camera_view(sc, cam, Vector(tuple(t * V(.5, -.5, .5)))))[:2]] for n, t in SEGNI], open(os.path.join(OUT, nome + ".json"), "w")); bpy.ops.render.render(write_still=True); print("FATTO", nome, len(bpy.data.objects), flush=True)


def lampada(t, col, en, rag=3.0): l = bpy.data.lights.new("L", 'POINT'); l.energy = en * .32; l.color = col; l.shadow_soft_size = rag; l.use_shadow = False; o = bpy.data.objects.new("L", l); o.location = tuple(V(*t) * V(.5, -.5, .5)); bpy.context.scene.collection.objects.link(o)


exec(open(os.path.join(W, "idee_%s.py" % FZ), encoding="utf-8").read())
os.makedirs(OUT, exist_ok=True)
for q in QUALI:
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(); SEGNI.clear(); r_.seed(5); terreno(); globals()["idea_" + q]()

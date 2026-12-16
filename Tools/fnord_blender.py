# EYE IN THE SKY - il FNORD: razza aliena simile a un insetto (Blender 3.3).
#
# Ogni pezzo del corpo e' un modello a parte, con l'origine nella sua giuntura:
# cosi' il gioco lo monta sulle giunture e lo puo' STACCARE (smembramento).
# Uscita: Content/Fnord/<pezzo>.obj, in centimetri, X avanti, Y sinistra->destra, Z su
# (le coordinate di Unreal). Avvio:
#   blender -b --python Tools/fnord_blender.py
import bpy, bmesh, math, os
from mathutils import Vector, Matrix

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Content", "Fnord")
os.makedirs(OUT, exist_ok=True)


def clear():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete()
    for m in list(bpy.data.meshes):
        bpy.data.meshes.remove(m)


def blob(name, loc, scale, rot=(0, 0, 0), seg=16, ring=10):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=ring, location=loc)
    o = bpy.context.active_object
    o.name = name
    o.scale = scale
    o.rotation_euler = [math.radians(a) for a in rot]
    return o


def tube(name, a, b, r1, r2, seg=10):
    """Un segmento affusolato da a a b (zampe, antenne)."""
    a, b = Vector(a), Vector(b)
    d = b - a
    bpy.ops.mesh.primitive_cone_add(vertices=seg, radius1=r1, radius2=r2, depth=d.length, location=(a + b) / 2)
    o = bpy.context.active_object
    o.name = name
    o.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
    return o


def ridges(o, count, axis=2, depth=0.12):
    """Segmenti di chitina: anelli lungo l'asse (sposta i vertici a onde)."""
    me = o.data
    zs = [v.co[axis] for v in me.vertices]
    lo, hi = min(zs), max(zs)
    for v in me.vertices:
        t = (v.co[axis] - lo) / max(hi - lo, 1e-5)
        k = 1.0 - depth * (0.5 + 0.5 * math.cos(t * count * 2 * math.pi))
        for i in range(3):
            if i != axis:
                v.co[i] *= k


def join(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    o = bpy.context.active_object
    o.name = name
    return o


def smooth(o, level=1):
    m = o.modifiers.new("sub", 'SUBSURF')
    m.levels = level
    m.render_levels = level
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.shade_smooth()


def export_obj(o, fname):
    """Scrive l'OBJ a mano (triangoli, normali per vertice), gia' nelle coordinate di Unreal."""
    dg = bpy.context.evaluated_depsgraph_get()
    ev = o.evaluated_get(dg)
    me = ev.to_mesh()
    bm = bmesh.new()
    bm.from_mesh(me)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(me)
    bm.free()
    me.calc_normals_split()
    mw = o.matrix_world
    nm = mw.to_3x3().inverted().transposed()
    lines = ["# Fnord - %s (Eye in the Sky, fatto in Blender)" % fname]
    verts = []
    norms = []
    idx = {}
    faces = []
    for poly in me.polygons:
        f = []
        for li in poly.loop_indices:
            loop = me.loops[li]
            p = mw @ me.vertices[loop.vertex_index].co
            n = (nm @ loop.normal).normalized()
            # Blender: X destra, Y avanti, Z su (metri, 1 unita' = 1 cm qui) -> Unreal: X avanti, Y destra
            key = (round(p.y, 3), round(p.x, 3), round(p.z, 3), round(n.y, 3), round(n.x, 3), round(n.z, 3))
            if key not in idx:
                idx[key] = len(verts)
                verts.append(key[:3])
                norms.append(key[3:])
            f.append(idx[key])
        faces.append(f)
    for v in verts:
        lines.append("v %.3f %.3f %.3f" % v)
    for n in norms:
        lines.append("vn %.3f %.3f %.3f" % n)
    for f in faces:
        # lo scambio X<->Y specchia: si inverte l'ordine dei vertici
        lines.append("f %d//%d %d//%d %d//%d" % (f[0] + 1, f[0] + 1, f[2] + 1, f[2] + 1, f[1] + 1, f[1] + 1))
    with open(os.path.join(OUT, fname + ".obj"), "w") as fh:
        fh.write("\n".join(lines) + "\n")
    ev.to_mesh_clear()
    print("FNORD:", fname, len(verts), "vertici", len(faces), "triangoli")


# Le misure sono in centimetri. In Blender: X = destra, Y = avanti, Z = su.
# Origine di ogni pezzo = la sua giuntura nel gioco (vedi EyeAvatar::BuildFnord).

def part_thorax():
    # torace corazzato (dal bacino a 100 cm fino alle spalle a 150), ricurvo in avanti
    a = blob("thorax", (0, 1, 128), (17, 13, 26))
    ridges(a, 4, 2, 0.08)
    plate = blob("plate", (0, 9, 132), (13, 5, 20))
    collar = blob("collar", (0, -2, 150), (21, 12, 7))
    spine = [blob("spine%d" % i, (0, -11, 112 + i * 11), (3, 4, 5), rot=(-30, 0, 0)) for i in range(4)]
    waist = blob("waist", (0, 0, 102), (11, 10, 6))
    o = join([a, plate, collar, waist] + spine, "Thorax")
    smooth(o)
    return o


def part_abdomen():
    # l'addome a goccia, dietro e in basso (attaccato al bacino a 100 cm)
    a = blob("abd", (0, -22, 92), (15, 26, 17), rot=(-28, 0, 0))
    ridges(a, 6, 1, 0.1)
    sting = tube("sting", (0, -44, 80), (0, -55, 70), 3.5, 0.3)
    o = join([a, sting], "Abdomen")
    smooth(o)
    o.location -= Vector((0, 0, 100))   # origine al bacino
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    return o


def part_head():
    # testa da insetto: capsula allungata, occhi composti enormi, mandibole, antenne
    cap = blob("cap", (0, 4, 16), (10, 13, 12), rot=(-15, 0, 0))
    eyes = [blob("eye%d" % s, (s * 9, 9, 18), (6.5, 7, 8)) for s in (-1, 1)]
    mand = []
    for s in (-1, 1):
        m1 = tube("mand%d" % s, (s * 4, 15, 8), (s * 1.5, 24, 5), 2.6, 1.0)
        m2 = tube("mandt%d" % s, (s * 1.5, 24, 5), (-s * 2.5, 27, 4), 1.0, 0.2)
        mand += [m1, m2]
    ant = []
    for s in (-1, 1):
        a1 = tube("ant%d" % s, (s * 4, 12, 26), (s * 9, 20, 42), 1.0, 0.6, 6)
        a2 = tube("antb%d" % s, (s * 9, 20, 42), (s * 15, 30, 46), 0.6, 0.3, 6)
        tip = blob("antt%d" % s, (s * 15, 30, 46), (1.4, 1.4, 1.4), seg=8, ring=6)
        ant += [a1, a2, tip]
    neck = tube("neck", (0, 0, -4), (0, 2, 8), 5, 4)
    o = join([cap, neck] + mand + ant, "Head")
    smooth(o)
    e = join(eyes, "Eyes")
    smooth(e)
    return o, e


def part_arm():
    # braccio (dalla spalla verso il basso, -Z), tre segmenti spinosi e una chela a due dita
    up = tube("up", (0, 0, 0), (0, 2, -30), 4.5, 3.2)
    j1 = blob("j1", (0, 2, -30), (4, 4, 4), seg=10, ring=8)
    lo = tube("lo", (0, 2, -30), (0, 6, -56), 3.2, 2.2)
    spikes = [tube("sp%d" % i, (0, 1 - i, -12 - i * 16), (0, -5 - i, -16 - i * 16), 1.4, 0.1, 6) for i in range(2)]
    c1 = tube("c1", (0, 6, -56), (1.5, 12, -66), 2.2, 0.3)
    c2 = tube("c2", (0, 6, -56), (-1.5, 0, -66), 2.0, 0.3)
    o = join([up, j1, lo, c1, c2] + spikes, "Arm")
    smooth(o)
    return o


def part_thigh():
    # coscia (dall'anca al ginocchio a -44): segmento piegato
    a = tube("th", (0, 0, 0), (0, 4, -44), 7, 4.5)
    k = blob("knee", (0, 4, -44), (5.5, 5.5, 5.5), seg=10, ring=8)
    sp = tube("tsp", (0, -2, -18), (0, -9, -24), 1.6, 0.1, 6)
    o = join([a, k, sp], "Thigh")
    smooth(o)
    return o


def part_shin():
    # tibia sottile all'indietro (zampa da cavalletta) e piede a tre artigli
    a = tube("sh", (0, 0, 0), (0, -7, -40), 4.2, 2.2)
    b = tube("ft", (0, -7, -40), (0, 2, -50), 2.4, 1.6)
    claws = [tube("cl%d" % i, (0, 2, -50), (x, 12, -51), 1.4, 0.2, 6) for i, x in enumerate((-5, 0, 5))]
    heel = tube("heel", (0, 2, -50), (0, -6, -51), 1.4, 0.2, 6)
    o = join([a, b, heel] + claws, "Shin")
    smooth(o)
    return o


def part_wing():
    # ala membranosa (dalla scapola, all'indietro e in basso); sottile, due venature
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 0, 0))
    o = bpy.context.active_object
    o.name = "Wing"
    me = o.data
    bm = bmesh.new()
    pts = [(0, 0, 0), (2, -14, -6), (5, -34, -22), (4, -46, -48), (0, -40, -62), (-2, -22, -40), (-1, -8, -14)]
    vs = [bm.verts.new(p) for p in pts]
    bm.faces.new(vs)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(me)
    bm.free()
    sol = o.modifiers.new("thick", 'SOLIDIFY')
    sol.thickness = 0.6
    vein = tube("vein", (0, 0, 0), (4, -44, -46), 0.8, 0.3, 6)
    vein2 = tube("vein2", (0, -2, -2), (0, -38, -58), 0.7, 0.2, 6)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.modifier_apply(modifier="thick")
    o = join([o, vein, vein2], "Wing")
    return o


def main():
    clear()
    jobs = [
        (part_thorax, "Thorax"),
        (part_abdomen, "Abdomen"),
        (part_arm, "Arm"),
        (part_thigh, "Thigh"),
        (part_shin, "Shin"),
        (part_wing, "Wing"),
    ]
    for fn, name in jobs:
        clear()
        o = fn()
        export_obj(o, name)
    clear()
    h, e = part_head()
    export_obj(h, "Head")
    export_obj(e, "Eyes")
    # una foto di prova di tutto il Fnord montato (per controllare la forma)
    print("FNORD: fatto ->", os.path.abspath(OUT))


main()

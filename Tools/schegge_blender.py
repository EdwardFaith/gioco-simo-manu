# EYE IN THE SKY - (Claude di Manu) I PEZZI CHE SALTANO: il cubo scheggiato (SM_FX_Scheggia).
#
# Quando si rompe un muro, una roccia o un mezzo volano i cubetti di cui e' fatto. Prima erano scatole perfette e lisce: questo e' un cubo
# spaccato davvero, con gli spigoli rotti e le facce un po' storte, largo 100 come /Engine/BasicShapes/Cube (AEyeTerraFX lo usa al suo posto).
# Uso: blender -b --factory-startup --python Tools/schegge_blender.py -- <cartella fbx>
import bpy, bmesh, sys, os, random
from mathutils import Vector as V

random.seed(11)
fuori = sys.argv[sys.argv.index("--") + 1]; os.makedirs(fuori, exist_ok=True)
bpy.ops.object.select_all(action="SELECT"); bpy.ops.object.delete()
bm = bmesh.new(); bmesh.ops.create_cube(bm, size=100.0)
# le facce appena storte: nessun lato e' parallelo all'altro
for v in bm.verts: v.co = V([c * random.uniform(0.90, 1.0) for c in v.co])


def taglia(n, dist):
    n = n.normalized(); g = bm.verts[:] + bm.edges[:] + bm.faces[:]
    r = bmesh.ops.bisect_plane(bm, geom=g, plane_co=n * dist, plane_no=n, clear_outer=True)
    b = [e for e in r["geom_cut"] if isinstance(e, bmesh.types.BMEdge)]
    if b: bmesh.ops.contextual_create(bm, geom=b)


# gli spigoli: uno spacco diverso per ognuno, qualcuno resta quasi vivo
for a in range(3):
    for s in (-1, 1):
        for t in (-1, 1):
            n = V((0, 0, 0)); n[(a + 1) % 3] = s; n[(a + 2) % 3] = t * random.uniform(0.7, 1.4); n[a] = random.uniform(-0.25, 0.25)
            taglia(n, random.uniform(57.0, 63.5))
# gli angoli, e due pezzi grossi saltati via
for x in (-1, 1):
    for y in (-1, 1):
        for z in (-1, 1): taglia(V((x, y * random.uniform(0.7, 1.3), z * random.uniform(0.7, 1.3))), random.uniform(60.0, 72.0))
taglia(V((1, 0.8, 0.65)), 50.0); taglia(V((-0.5, 1.0, -0.9)), 52.0)
bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1.2)
bmesh.ops.triangulate(bm, faces=bm.faces[:]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
for f in bm.faces: f.smooth = False
me = bpy.data.meshes.new("SM_FX_Scheggia"); bm.to_mesh(me); print("SCHEGGE triangoli", len(me.polygons), flush=True); bm.free()
uv = me.uv_layers.new(name="UVMap")
for p in me.polygons:
    a = max(range(3), key=lambda i: abs(p.normal[i]))
    for l in p.loop_indices: c = me.vertices[me.loops[l].vertex_index].co; uv.data[l].uv = (c[(a + 1) % 3] / 100 + 0.5, c[(a + 2) % 3] / 100 + 0.5)
o = bpy.data.objects.new("SM_FX_Scheggia", me); bpy.context.collection.objects.link(o); o.select_set(True); bpy.context.view_layer.objects.active = o
bpy.context.scene.unit_settings.scale_length = 0.01
bpy.ops.export_scene.fbx(filepath=os.path.join(fuori, "SM_FX_Scheggia.fbx"), use_selection=True, apply_unit_scale=True, global_scale=1.0, axis_forward="X", axis_up="Z", mesh_smooth_type="FACE")

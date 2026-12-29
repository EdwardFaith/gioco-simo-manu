# Le ali della nave Fnord: nervature (materiale ricco) e membrane (materiale trasparente). blender -b --factory-startup --python ali_V.py -- <cartella>
import sys, os
CART = sys.argv[-1]; sys.argv = [sys.argv[0], "--", "V", "niente", CART]
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "navi_dati.py"), encoding="utf-8").read()
a = "r_.seed(5); costruisci()"; assert src.count(a) == 1
# il Pezzo delle nervature si tiene da parte prima che diventi un oggetto
src = src.replace(a, "TENUTI = {}; _to = to_object\ndef to_object(p, n, *q, **k):\n    if n.startswith('alav'): TENUTI[n] = p\n    return _to(p, n, *q, **k)\nr_.seed(5); costruisci()")
exec(compile(src, "navi_dati.py", "exec"))
print("ALI", sorted(TENUTI), sorted(k for k in fatti if k.startswith("alav")), flush=True)
os.makedirs(CART, exist_ok=True)
for n in ("alav0", "alav1"):
    q = TENUTI[n]; finish(q, ao_rays=16, ao_dist=60); o = _to(q, "SM_IC_V_" + n); print("PEZZO", n, *snello(o), flush=True); export_fbx([o], CART); bpy.data.objects.remove(o)
    me = fatti[n + "m"].copy(); me.name = "SM_IC_V_%sm" % n; o = bpy.data.objects.new(me.name, me); bpy.context.scene.collection.objects.link(o)
    me.materials.clear(); uv = me.uv_layers.new(name="UVMap"); ns, nt_ = 26, 70
    for l in me.loops: uv.data[l.index].uv = ((l.vertex_index % ns) / (ns - 1), (l.vertex_index // ns) / (nt_ - 1))
    for p in me.polygons: p.use_smooth = True
    export_fbx([o], CART); print("PEZZO", n + "m", len(me.polygons), flush=True); bpy.data.objects.remove(o)

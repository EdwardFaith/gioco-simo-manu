# EYE IN THE SKY - (Claude di Manu) LE FORME DI BASE A CUBETTI: palla, cilindro e cono da 100 cm fatti di gradini, al posto di quelli
# lisci di Unreal (EyeAssets::CubeShape). Servono ai pezzi piccoli montati dal codice: luci, bulloni, canne, lame.
#   blender -b -P Tools/forme_blender.py -- <cartella>        poi, in Unreal, Tools/import_forme.py con EYE_FBX=<cartella>
import bpy, bmesh, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from modelli_lib import export_fbx


def pieno(tipo, n, nz):
    i, j, k = np.meshgrid(np.arange(n), np.arange(n), np.arange(nz), indexing="ij")
    x, y, z = (i + 0.5) / n * 2 - 1, (j + 0.5) / n * 2 - 1, (k + 0.5) / nz * 2 - 1
    r = np.sqrt(x * x + y * y)
    if tipo == "Palla": return np.sqrt(r * r + z * z) < 1.01
    if tipo == "Cono": return r < np.maximum((1 - z) * 0.5 * 1.02, 0.75 / n * 2)
    return r < 1.01


def forma(tipo, n, nz):
    S = pieno(tipo, n, nz); D = np.array(S.shape); bm = bmesh.new(); V = {}
    def v(p):
        if p not in V: V[p] = bm.verts.new((p[0] / D[0] - 0.5, p[1] / D[1] - 0.5, p[2] / D[2] - 0.5))
        return V[p]
    for c in np.argwhere(S):
        for a in range(3):
            for s in (0, 1):
                o = c.copy(); o[a] += 1 if s else -1
                if 0 <= o[a] < D[a] and S[tuple(o)]: continue
                b, d = (a + 1) % 3, (a + 2) % 3; q = []
                for db, dd in ((0, 0), (1, 0), (1, 1), (0, 1)):
                    p = c.copy(); p[a] += s; p[b] += db; p[d] += dd; q.append(v(tuple(int(t) for t in p)))
                try: bm.faces.new(q if s else q[::-1])
                except ValueError: pass
    me = bpy.data.meshes.new("SM_FORMA_" + tipo); bm.to_mesh(me); bm.free(); me.uv_layers.new(name="UVMap"); me.shade_flat()
    o = bpy.data.objects.new(me.name, me); bpy.context.scene.collection.objects.link(o)
    print("FORME: %s, %d facce" % (o.name, len(me.polygons)), flush=True)
    return o


for o in list(bpy.data.objects): bpy.data.objects.remove(o)
export_fbx([forma("Palla", 14, 14), forma("Cilindro", 12, 1), forma("Cono", 12, 10)], os.path.abspath(sys.argv[sys.argv.index("--") + 1]))

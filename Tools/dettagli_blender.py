"""Esporta i pezzi vicini con normali, colore ed entrambe le UV per Unreal."""
import sys, struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import soldati_blender as models
from math import isfinite

def export(mesh, path):
    mesh.calc_loop_triangles()
    col=mesh.color_attributes["Col"].data
    uv, mask=mesh.uv_layers[0].data,mesh.uv_layers[1].data
    with path.open("wb") as stream:
        stream.write(struct.pack("<4sI",b"EYE1",len(mesh.loop_triangles)))
        for tri in mesh.loop_triangles:
            for i in tri.loops:
                x,y,z=mesh.vertices[mesh.loops[i].vertex_index].co
                nx,ny,nz=mesh.corner_normals[i].vector
                r,g,b,a=col[i].color
                rough,metal=uv[i].uv
                values=(100*x,-100*y,100*z,nx,-ny,nz,r,g,b,a,rough,1-metal,mask[i].uv.x,1.)
                assert all(isfinite(v) for v in values)
                stream.write(struct.pack("<14f",*values))
    print(path, path.stat().st_size,flush=True)

models.clear()
models._cat=models.famiglie()
folder=Path(__file__).resolve().parents[1]/"Content"/"Detail"
folder.mkdir(exist_ok=True)
for name in ("R_Testa","R_Busto","V_Testa","O_Nucleo"):
    export(models.oggetto(name).data,folder/(name+".eye"))

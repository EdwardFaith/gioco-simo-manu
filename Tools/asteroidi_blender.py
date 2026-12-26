# EYE IN THE SKY - (Claude di Manu) GLI ASTEROIDI (Space/EyeSpaceHazards): prima erano cubi scuri.
#   AST_0..3: roccia spaccata coi crateri e gli spigoli consumati, una col ghiaccio, una col metallo. Raggio 50 cm (come il cubo di prima: 100 di lato).
# Uso: blender -b --factory-startup --python Tools/asteroidi_blender.py -- <cartella fbx> [foto.png]
import sys, os, math, bpy
from mathutils import Vector, noise
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

ROCCIA = [Mat((0.13, 0.115, 0.10), 0.92, 0.0, edge=(0.30, 0.27, 0.24), var=0.4), Mat((0.16, 0.11, 0.085), 0.9, 0.0, edge=(0.34, 0.24, 0.18), var=0.4),
          Mat((0.10, 0.11, 0.125), 0.85, 0.0, edge=(0.42, 0.5, 0.58), var=0.45), Mat((0.09, 0.085, 0.08), 0.6, 0.45, edge=(0.46, 0.38, 0.28), var=0.45)]


def Sasso(k):
    p = Pezzo(); rng = np.random.default_rng(40 + k); off = Vector((k * 13.1, k * 5.7, k * 3.3))
    tagli = [(lambda d: d / np.linalg.norm(d))(rng.normal(0, 1, 3)) for _ in range(9)]; quota = rng.uniform(0.72, 0.95, 9)
    crat = [((lambda d: d / np.linalg.norm(d))(rng.normal(0, 1, 3)), rng.uniform(0.16, 0.5)) for _ in range(15)]
    g = np.linspace(-1, 1, 47); ids, vs, F = {}, [], []
    def vert(q):
        key = tuple(np.round(q, 5))
        if key in ids: return ids[key]
        d = q / np.linalg.norm(q); r = 1.0
        for n, h in zip(tagli, quota):   # le facce spaccate
            c = float(d @ n)
            if c > 1e-3: r = min(r, h / c)
        v = Vector(d) * 1.0
        r *= 1 + 0.16 * noise.noise(v * 1.6 + off) + 0.07 * noise.noise(v * 4.1 + off) + 0.03 * noise.ridged_multi_fractal(v * 7 + off, 1.0, 2.1, 4, 1.0, 2.0) - 0.03
        for c, a in crat:   # i crateri, col bordo rialzato
            t = math.acos(max(-1, min(1, float(d @ c)))) / a
            if t < 1.5: r += a * (0.24 * (t * t - 1) if t < 1 else 0.07 * (1.5 - t) * 2 * min(1, (t - 1) * 6 + 0.2))
        ids[key] = len(vs); vs.append(d * r * 50); return ids[key]
    for a in range(3):
        for s in (-1.0, 1.0):
            for i in range(46):
                for j in range(46):
                    q = []
                    for u, w in ((g[i], g[j]), (g[i + 1], g[j]), (g[i + 1], g[j + 1]), (g[i], g[j + 1])):
                        x = np.zeros(3); x[a] = s; x[(a + 1) % 3] = math.tan(u * PI / 4); x[(a + 2) % 3] = math.tan(w * PI / 4); q.append(vert(x))
                    F.append(q if s > 0 else q[::-1])
    p.add(np.array(vs), F, ROCCIA[k]); return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear(); O = []
    for k in range(4):
        p = Sasso(k); finish(p, 10, ao_dist=25.0); o = IB.to_obj(p, "SM_AST_%d" % k); print("ASTEROIDE", k, IB.decima(o, 9000), flush=True); o.data.materials.append(IB.mat_foto()); O.append(o)
    IB.esporta(O, os.path.abspath(a[0]))
    if len(a) > 1:
        for i, o in enumerate(O): o.location = [0, (i - 1.5) * 1.25, 0]
        IB.photo(os.path.abspath(a[1]), (0, 0, 0), 560, yaw=30.0, pitch=12, size=(1500, 460), lens=42, sky=(0.1, 0.1, 0.13), samples=12)


if __name__ == "__main__": main()

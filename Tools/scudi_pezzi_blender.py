# EYE IN THE SKY - (Claude delle costruzioni) I PEZZI DEGLI SCUDI: le aureole alate dei Fedeli e lo sciame dei Fnord. Un modello solo per scudo: ogni punto porta
# scritto dove sta (attorno, in alto) e com'e' fatto rispetto a quel posto; la scheda video lo mette sulla cupola, di qualunque misura (Tools/scudi_materiali.py, POSTO).
#   SM_SCU_O / SM_SCU_O_Lontano   otto aureole d'oro coi medaglioni alati        SM_SCU_V / SM_SCU_V_Lontano   lo sciame di locuste
#   blender -b --factory-startup --python Tools/scudi_pezzi_blender.py -- <foto|fbx> <O|V> <cartella>
# In Unreal: Tools/scudi_importa.py (le UV a precisione piena: portano misure in centimetri).
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from generatori_blender import *

R0, H0 = 2000.0, 1500.0


class Stampo:
    """Un Pezzo gia' finito, letto in tabelle: triangoli, punti, normali per spigolo, colori."""
    def __init__(s, p, nome, sharp=40.0, ao=18):
        clear(); finish(p, ao_rays=ao, ao_dist=30); o = to_object(p, nome, sharp); me = o.data; me.calc_loop_triangles(); me.calc_normals_split(); n = len(me.loop_triangles); g = lambda a, k, d=np.float32: (lambda b: (me.loop_triangles.foreach_get(a, b), b)[1])(np.zeros(n * k, d))
        vi, li = g("vertices", 3, np.int32), g("loops", 3, np.int32); s.P = p.pos()[vi]; N = np.zeros(len(me.loops) * 3, np.float32); me.loops.foreach_get("normal", N); s.N = N.reshape(-1, 3)[li] * V(1, -1, 1); s.C = np.vstack(p.c)[vi]; s.D = np.vstack(p.d)[vi]; s.K = np.zeros(len(vi)); bpy.data.objects.remove(o)
    def triangoli(s): return len(s.P) // 3


def monta_tutto(pezzi, nome):
    """pezzi: (stampo, rotazione, a, v, velocita', scala) - uno dietro l'altro in un modello."""
    L = np.concatenate([q.P @ np.asarray(R).T * k for q, R, a, v, c, k in pezzi]); N = np.concatenate([q.N @ np.asarray(R).T for q, R, a, v, c, k in pezzi]); C = np.concatenate([q.C for q, *_ in pezzi]); D = np.concatenate([q.D for q, *_ in pezzi]); m = [len(q.P) for q, *_ in pezzi]
    A = np.concatenate([np.broadcast_to(a, n) for (q, R, a, v, c, k), n in zip(pezzi, m)]); W = np.concatenate([np.broadcast_to(v, n) for (q, R, a, v, c, k), n in zip(pezzi, m)]); K = np.concatenate([c + q.K for q, R, a, v, c, k in pezzi])
    an, z = A * 2 * PI, np.sin(np.clip(W, .004, .97) * PI / 2) ** (2 / 3); rk = np.maximum(0, 1 - z ** 3) ** (1 / 3); X = np.stack([-np.sin(an), np.cos(an), 0 * an], 1); Z = np.stack([np.cos(an) * rk ** 2 / R0, np.sin(an) * rk ** 2 / R0, z ** 2 / H0], 1); Z /= np.linalg.norm(Z, axis=1, keepdims=True); Y = np.cross(Z, X)
    P = np.stack([np.cos(an) * rk * R0, np.sin(an) * rk * R0, z * H0], 1) + X * L[:, :1] + Y * L[:, 1:2] + Z * L[:, 2:]; n = len(P); me = bpy.data.meshes.new(nome)
    me.vertices.add(n); me.vertices.foreach_set("co", (P * V(.01, -.01, .01)).astype(np.float32).ravel()); F = np.arange(n).reshape(-1, 3)[:, ::-1]; me.loops.add(n); me.loops.foreach_set("vertex_index", F.ravel().astype(np.int32)); me.polygons.add(n // 3); me.polygons.foreach_set("loop_start", np.arange(0, n, 3, np.int32)); me.polygons.foreach_set("loop_total", np.full(n // 3, 3, np.int32)); me.update(calc_edges=True)
    f = F.ravel(); col = me.vertex_colors.new(name="Col"); col.data.foreach_set("color", np.concatenate([np.sqrt(np.clip(C, 0, 1)), D[:, :1]], 1)[f].astype(np.float32).ravel())
    for nm, a, b in (("UVMap", D[:, 1], D[:, 2]), ("U2", A, W), ("U3", L[:, 0], L[:, 1]), ("U4", L[:, 2], K)): uv = me.uv_layers.new(name=nm); uv.data.foreach_set("uv", np.stack([a, 1 - b], 1)[f].astype(np.float32).ravel())   # (Unreal legge la seconda al contrario)
    me.polygons.foreach_set("use_smooth", np.ones(n // 3, bool)); me.use_auto_smooth = True; me.auto_smooth_angle = PI; me.normals_split_custom_set((N * V(1, -1, 1))[f].tolist()); o = bpy.data.objects.new(nome, me); bpy.context.scene.collection.objects.link(o); print("PEZZO", nome, "triangoli", n // 3, flush=True); return o


# ------------------------------------------------------------------------------------------------ le aureole alate (x lungo il giro, y in alto, z in fuori)
def piuma(p, a, b, w, su, vicino, mat=MARMO):
    a, b = V(*a), V(*b); n = 5 if vicino else 3; t = np.linspace(0, 1, n); P = spline([a, (a + b) / 2 + V(0, 0, 6) + unit(V(-(b - a)[1], (b - a)[0], 0)) * 5 * su, b], n); loft(p, mat, P, np.stack([w * np.interp(t, [0, .15, .5, .85, 1], [.35, .8, 1, .7, .05]), np.interp(t, [0, 1], [1.7, .5])], 1), tuple(unit(np.cross(b - a, V(0, 0, 1)))), 5 if vicino else 3)
    if vicino: loft(p, ORO, P[:-1] + V(0, 0, 1.5), np.linspace(1.0, .4, n - 1), (0, 0, 1), 3)


def medaglione(vicino):
    """L'occhio con la cornice d'oro e i raggi; le ali a parte: battono."""
    p = Pezzo(); c = V(0, 0, 7)
    if vicino:
        mandorla(p, c + V(0, 0, 4), V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), 17, MARMO, LUCE); ring_tube(p, ORO, np.array([c + V(30 * math.cos(t), 24 * math.sin(t), 0) for t in giro(24)]), 3.4, 6); ring_tube(p, LUCE, np.array([c + V(25.5 * math.cos(t), 19.5 * math.sin(t), 1) for t in giro(20)]), 1.4, 4)
        for i in range(16): t = 2 * PI * i / 16; d = V(math.cos(t), math.sin(t), 0); L = 50 if i % 2 == 0 else 40; loft(p, ORO, [c + d * V(31, 25, 0), c + d * V(L, L * .9, 0)], [(2.6, 1.8), (.4, .4)], (0, 0, 1), 4)
        tornio(p, ORO, [(.1, -8), (20, -8), (26, -3), (26, 3), (.1, 3)], c, 20, None, 1)
    else: ball(p, ORO, c, (30, 24, 8), seg=8, ring=4); ball(p, LUCE, c + V(0, 0, 6), (12, 12, 7), seg=6, ring=4)
    q = Pezzo()
    for s in SY:
        for fila, (n, L0, L1, w, z) in enumerate(((8, 128, 62, 9.5, 1), (6, 78, 42, 8.5, 5), (4, 44, 28, 7.5, 9)) if vicino else ((5, 128, 62, 15, 2), (3, 70, 40, 13, 6))):
            for i in range(n): u = i / (n - 1); g = math.radians(72 - 76 * u); L = L0 + (L1 - L0) * u; o = V(s * (22 + 9 * u), 14 - 16 * u, z); piuma(q, o, o + V(s * math.cos(g) * L, math.sin(g) * L, 6 + 8 * u), w * (1 - .15 * u), -s, vicino)
    a, b = Stampo(p, "m"), Stampo(q, "a"); b.K[:] = .30; return a, b


def cerchi(a, v, vicino):
    """Un'aureola intera: due nastri incisi, il filo di luce in mezzo e le perle."""
    n, m = (240, 6) if vicino else (110, 4); out = []
    def nastro(y, z, ry, rz, mat, inciso):
        t = np.arange(n * 3).reshape(n, 3)[:, 0] * 0 + np.arange(n) / n; k = 1 - (.16 * (np.arange(n) % 4 == 0) if inciso else 0); th = np.arange(m) * 2 * PI / m; c, s = np.cos(th), np.sin(th); G = np.abs(c) ** .7 * np.sign(c), np.abs(s) ** .7 * np.sign(s)
        Py, Pz = y + ry * k[:, None] * G[0][None] if inciso else y + ry * np.ones(n)[:, None] * G[0][None], z + rz * (k[:, None] if inciso else np.ones(n)[:, None]) * G[1][None]; I = np.arange(n * m).reshape(n, m); f = np.stack([I, np.roll(I, -1, 0), np.roll(np.roll(I, -1, 0), -1, 1), np.roll(I, -1, 1)], -1).reshape(-1, 4); f = np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]]).ravel()
        q = Stampo.__new__(Stampo); pos = np.stack([np.zeros(n * m), Py.ravel(), Pz.ravel()], 1); nn = np.stack([np.zeros(n * m), np.tile(c / ry, n), np.tile(s / rz, n)], 1); nn /= np.linalg.norm(nn, axis=1, keepdims=True); aa = np.repeat(t, m)[f].reshape(-1, 3); aa = np.where(aa.max(1, keepdims=True) - aa > .5, aa + 1, aa).ravel()
        sh = np.repeat(np.where(np.arange(n) % 4 == 0, .45, 1.0) if inciso else np.ones(n), m)[f]; q.P, q.N, q.C, q.D, q.K = pos[f], nn[f], mat.col[None] * sh[:, None], np.tile([mat.glow, mat.rough, mat.metal, 0.], (len(f), 1)), np.zeros(len(f)); w = np.cross(q.P[1::3] - q.P[::3], q.P[2::3] - q.P[::3]); out.append((q, E3, aa, v, 0.0, 1.0))
    nastro(13, 0, 4.6, 3.4, ORO, True); nastro(-13, 0, 4.6, 3.4, ORO, True); nastro(0, 0, 2.6, 2.6, LUCE, False); nastro(20, -1, 1.5, 1.5, MARMO, False) if vicino else None
    return out


def raggio(L, vicino):
    p = Pezzo(); loft(p, ORO, [V(0, 17, 0), V(0, 17 + L * .45, 3), V(0, 17 + L, 1)] if vicino else [V(0, 17, 0), V(0, 17 + L, 1)], ([3.4, 2.4, .3] if vicino else [3.4, .4]), (0, 0, 1), 5 if vicino else 3)
    if vicino: loft(p, ORO, [V(0, -17, 0), V(0, -17 - L * .35, 1)], [2.4, .3], (0, 0, 1), 4); ball(p, LUCE if L > 50 else MARMO, V(0, 17, 4), (4.2, 4.2, 3.4), seg=7, ring=5)
    return Stampo(p, "r", 60, 6)


def aureole(vicino):
    RG = [raggio(L, vicino) for L in (72, 34, 50, 34)]
    M_, A_ = medaglione(vicino); out = []
    for k, (v, n, vel) in enumerate(((.115, 14, 3), (.20, 14, -4), (.30, 12, 3), (.405, 12, -3), (.515, 10, 4), (.63, 8, -4), (.745, 6, 5), (.855, 4, -5))):
        out += cerchi(0, v, vicino); s = 1.0 - .035 * k; nr = max(24, int(100 * math.sqrt(max(0, 1 - math.sin(v * PI / 2) ** 2)) ** .667)) // 4 * 4; out += [(RG[i % 4], E3, i / nr, v, 0.0, s) for i in range(nr)]
        for i in range(n): a = (i + .5 * (k % 2)) / n; out += [(M_, E3, a, v, float(vel), s), (A_, E3, a, v, float(vel), s)]
    return monta_tutto(out, "SM_SCU_O" + ("" if vicino else "_Lontano"))


# ------------------------------------------------------------------------------------------------ lo sciame
def ali_insetto(k, vicino):
    """Le ali: lame a foglia con le nervature scure; k: 0 davanti, 1 dietro."""
    p = Pezzo(); x0, L, w, g = ((6, 31, 6.0, 14), (0, 25, 7.5, -16))[k]
    for s in SY:
        d = V(math.sin(math.radians(g)), s * math.cos(math.radians(g)), 0); t = V(d[1], -d[0], 0) * s; o = V(x0, s * 2.4, 5.5); u = np.linspace(0, 1, 4 if vicino else 2); la = w * np.interp(u, [0, .34, .67, 1], [.25, .9, 1, .12] if vicino else [.5, .9, .9, .6]); P = np.array([[o + d * L * a + t * b * c + V(0, 0, 1.4 * math.sin(a * 3)) for c in (-.35, 1.0)] for a, b in zip(u, la)]).reshape(-1, 3); n = len(u); p.add(P, [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(n - 1)], ALA_, np.tile([.45, 1.25], n))
    return p


def locusta(vicino):
    if vicino: b = V_Insetto()
    else: b = Pezzo(); loft(b, CHITV, [V(-26, 0, 1), V(2, 0, 1), V(16, 0, 2)], [.6, 4.6, 1.6], (0, 0, 1), 3)
    out = [Stampo(b, "c", 50, 10)]
    for k in (0, 1):
        q = ali_insetto(k, vicino); s = Stampo.__new__(Stampo); f = [(a, b_, c) for x in q.f for a, b_, c in ((x[0], x[1], x[2]), (x[0], x[2], x[3]))]; f = np.array(f).ravel(); s.P = q.pos()[f]; s.N = np.tile(V(0, 0, 1), (len(f), 1)); s.C = np.vstack(q.c)[f]; s.D = np.vstack(q.d)[f]; s.K = np.full(len(f), .30 if k == 0 else .70); out.append(s)
    print("LOCUSTA", "vicina" if vicino else "lontana", sum(x.triangoli() for x in out)); return out


def sciame(vicino):
    st = locusta(vicino); g = np.random.default_rng(11); out = []; n = 1250 if vicino else 1900
    for i in range(n):
        # piu' fitti a fasce: lo sciame scorre a correnti
        v = float(np.clip(g.beta(1.25, 1.6), .02, .96)); a = float(g.random()); banda = math.sin(v * 21 + math.sin(a * 12.6) * 1.2); vel = float((3 + g.integers(0, 4)) * (1 if banda > 0 else -1)); su = math.radians(g.uniform(10, 80) + 50 * v)
        # avanti = lungo il giro (nel verso della corrente), dorso fra "in alto" e "in fuori"
        f = V(1 if vel > 0 else -1, g.normal() * .28, g.normal() * .22); f = unit(f); d = V(0, math.cos(su), math.sin(su)); l = unit(np.cross(d, f)); d = np.cross(f, l); R = np.stack([f, l, d], 1); s = g.uniform(1.1, 2.1)
        out += [(q, R, a, v, vel, s) for q in st]
    return monta_tutto(out, "SM_SCU_V" + ("" if vicino else "_Lontano"))


def scu_main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, chi, out = a[:3]; os.makedirs(out, exist_ok=True); clear(); f = aureole if chi == "O" else sciame
    if modo == "fbx": export_fbx([f(True)], out); export_fbx([f(False)], out); return
    if chi == "O":
        o = f(True); m, b = Pezzo(), Pezzo(); o.data.materials.append(preview_material()); bpy.context.scene.eevee.use_bloom = True; an = 2 * PI * .5 / 12; c = V(math.cos(an) * R0, math.sin(an) * R0, 560); photo(os.path.join(out, "SCU_O.png"), (0, 0, 650), 6800, yaw=20, pitch=12, size=(1500, 950), lens=40); photo(os.path.join(out, "SCU_O_v.png"), (R0 * .97, 0, 590), 620, yaw=12, pitch=6, size=(1300, 850), lens=40)
    else:
        o = f(True); o.data.materials.append(preview_material()); photo(os.path.join(out, "SCU_V.png"), (0, 0, 650), 6800, yaw=20, pitch=12, size=(1500, 950), lens=40); photo(os.path.join(out, "SCU_V_v.png"), (R0 * .98, 0, 500), 330, yaw=12, pitch=6, size=(1300, 850), lens=40)


if __name__ == "__main__": scu_main()

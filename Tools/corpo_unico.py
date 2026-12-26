# EYE IN THE SKY - (Claude di Manu) IL CORPO UNICO: il soldato rosso in un modello solo con lo scheletro dentro, come nei giochi veri.
#
# Gli stessi pezzi di Tools/soldati_blender.py, ma la tuta di muscoli NON si taglia: e' una pelle intera che si piega a spalle, gomiti,
# anche e ginocchia (pesi del corpo vero, sfumati). Le corazze seguono rigide il loro osso. La testa resta a parte (elmi dell'editor).
# Lo muove Net/EyeSkinBody.cpp. I punti fermi di ogni osso (telaio) li stampa questo script: riga TELAIO, da copiare la'.
#   blender -b -P Tools/corpo_unico.py -- <cartella fbx> [foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import bpy
from mathutils import Vector, Matrix
from mathutils.kdtree import KDTree
from modelli_lib import *
import soldati_blender as SB
import umani_blender as UM
import dettaglio as DT

OSSA = ["Busto", "BraccioS", "AvambraccioS", "CosciaS", "StincoS", "BraccioD", "AvambraccioD", "CosciaD", "StincoD"]
PADRE = {"Busto": "Radice", "BraccioS": "Busto", "AvambraccioS": "BraccioS", "BraccioD": "Busto", "AvambraccioD": "BraccioD",
         "CosciaS": "Busto", "StincoS": "CosciaS", "CosciaD": "Busto", "StincoD": "CosciaD"}
Y = np.diag([1.0, -1.0, 1.0])


def telaio(osso):
    if osso == "Busto": return UM.telaio("busto")
    R, o = UM.telaio(osso[:-1].lower())
    return (R, o) if osso.endswith("D") else (Y @ R @ Y, Y @ o)


def senza_pelle(p):
    """Il pezzo senza la sua fetta di tuta (la prima cosa che UM.taglia ci mette)."""
    a, b, m = p.mats[0]; assert a == 0 and m is SB.CARNE, "la tuta non e' la prima"
    q = Pezzo(); P = p.pos(); C = np.vstack(p.c); D = np.vstack(p.d)
    q.v = [P[b:]]; q.c = [C[b:]]; q.d = [D[b:]]; q.f = [tuple(i - b for i in f) for f in p.f if min(f) >= b]; q.n = p.n - b
    q.mats = [(x - b, y - b, k) for x, y, k in p.mats[1:]]
    return q


def corpo():
    c = UM.corpo(); M = SB.materiali()
    pelle, _ = UM.tuta_muscoli(c, M["CARNE"], M["GOMMA"], 1.6)
    z = pelle.V[pelle.F][:, :, 2]; g = pelle.G[pelle.F]
    piede = (z.min(1) <= 21.0) & (g[:, :, 5].max(1) > 0.3); testa = g[:, :, 1].max(1) >= 0.6
    k = np.zeros(len(pelle.V), bool); F0 = pelle.F[~(piede | testa)]; k[np.unique(F0)] = True
    idx = np.cumsum(k) - 1; F = idx[F0]; V_ = pelle.V[k]; G = pelle.G[k]
    # i pesi: morbidi (piu' giri di media fra vicini), a destra e a sinistra con una sfumatura al centro
    W = np.zeros((len(V_), 9)); d = np.clip((V_[:, 1] + 3) / 6, 0, 1); d = d * d * (3 - 2 * d)
    W[:, 0] = G[:, 0] + G[:, 1]
    for j in range(4): W[:, 1 + j] = G[:, 2 + j] * (1 - d); W[:, 5 + j] = G[:, 2 + j] * d
    E = np.unique(np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1), axis=0); n = np.bincount(E.ravel(), minlength=len(V_))
    for _ in range(10):
        A = np.zeros_like(W); np.add.at(A, E[:, 0], W[E[:, 1]]); np.add.at(A, E[:, 1], W[E[:, 0]]); W = 0.5 * W + 0.5 * A / np.maximum(n, 1)[:, None]
    W /= W.sum(1, keepdims=True)
    p = Pezzo(); UM.aggiungi(p, V_, F, pelle.C[k], pelle.D[k], pelle.mat); chi = [-1]
    for b, o in enumerate(OSSA):
        q = senza_pelle(SB.get("R_Busto" if o == "Busto" else "R_" + o[:-1])); m0 = len(p.mats); R, at = telaio(o)
        # il pezzo destro sta nel suo telaio; il sinistro e' lo specchio di tutto
        if o.endswith("S"): Rd, od = UM.telaio(o[:-1].lower()); p.join(q, Y @ Rd, Y @ od)
        else: p.join(q, R, at)
        chi += [b] * (len(p.mats) - m0)
    kd = KDTree(len(V_))
    for i, q in enumerate(V_): kd.insert(Vector(q), i)
    kd.balance()
    print("CORPO: %d punti, %d facce" % (p.n, len(p.f)), flush=True)
    DT.dettaglia(p, 1.1, 210000)
    print("CORPO: fitto %d punti, %d facce" % (p.n, len(p.f)), flush=True)
    finish(p, 9)
    pos = p.pos(); w = np.zeros((p.n, 9))
    for (a, b, m), k_ in zip(p.mats, chi):
        if k_ >= 0: w[a:b, k_] = 1; continue
        for i in range(a, b):
            r = kd.find_n(Vector(pos[i]), 3); t = np.array([1 / (x[2] + 0.02) for x in r]); w[i] = (W[[x[1] for x in r]] * t[:, None]).sum(0) / t.sum()
    return p, w


def scheletro():
    ar = bpy.data.armatures.new("Scheletro"); o = bpy.data.objects.new("Scheletro", ar); bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; bpy.ops.object.mode_set(mode='EDIT')
    K = V(0.01, -0.01, 0.01); b = ar.edit_bones.new("Radice"); b.head = (0, 0, 0); b.tail = (0, 0, 0.2)
    for k in OSSA:
        R, at = telaio(k); b = ar.edit_bones.new(k); L = {"Bu": 40, "Br": 27.7, "Av": 30, "Co": 46.8, "St": 45}[k[:2]]
        b.head = at * K; b.tail = (at + R @ V(0, 0, L if k == "Busto" else -L)) * K; b.parent = ar.edit_bones[PADRE[k]]
    bpy.ops.object.mode_set(mode='OBJECT'); return o


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cart = os.path.abspath(a[0]); clear(); SB._cat = SB.famiglie()
    for k in OSSA:
        R, o = telaio(k); print("TELAIO %-13s %s  %s" % (k, " ".join("%.5f" % x for x in o), " ".join("%.5f" % x for x in R.T.ravel())))
    # le due mani sull'arma (soldati_blender.braccia_u): dove stanno braccio e gomito, dall'altezza delle spalle
    for s, mano in ((-1, SB.ARMA_U + SB.FORE_U), (1, SB.ARMA_U + V(0, 0, 1))):
        sh = UM.SPALLA * V(1, s, 1); R1, g, R2 = SB.due_ossa(sh, mano, (-0.35, s * 0.75, -1.0), UM.L1, UM.L2); q = V(0, 0, UM.SPALLA[2])
        for nome, R, o in (("Braccio", R1, sh - q), ("Avambraccio", R2, g - q)): print("PRESA %s%s %s  %s" % (nome, "S" if s < 0 else "D", " ".join("%.5f" % x for x in o), " ".join("%.5f" % x for x in np.asarray(R).T.ravel())))
    p, w = corpo(); o = to_object(p, "SK_R_Corpo")
    for i, k in enumerate(OSSA):
        g = o.vertex_groups.new(name=k)
        for v in np.flatnonzero(w[:, i] > 0.004): g.add([int(v)], float(w[v, i]), 'REPLACE')
    n = SB.decima(o, 95000); print("CORPO UNICO: %d -> %d triangoli" % (n, sum(len(f.vertices) - 2 for f in o.data.polygons)), flush=True)
    o.data.materials.append(preview_material())
    s = scheletro(); o.parent = s; m = o.modifiers.new("arm", 'ARMATURE'); m.object = s
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); s.select_set(True); bpy.context.view_layer.objects.active = s; os.makedirs(cart, exist_ok=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(cart, "SK_R_Corpo.fbx"), use_selection=True, object_types={'MESH', 'ARMATURE'}, mesh_smooth_type='FACE', colors_type='LINEAR', use_triangles=True,
                             add_leaf_bones=False, bake_anim=False, axis_forward='-Z', axis_up='Y', global_scale=1.0, apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE')
    if len(a) > 1:
        photo(os.path.join(a[1], "corpo_fermo.png"), (0, 0, 92), 480, yaw=24, size=(800, 1100), lens=50)
        def gira(k, gradi, asse=(0, 1, 0)):
            b = s.pose.bones[k]; q = b.matrix.copy(); t = q.translation.copy(); b.matrix = Matrix.Translation(t) @ Matrix.Rotation(math.radians(gradi), 4, asse) @ Matrix.Translation(-t) @ q; bpy.context.view_layer.update()
        gira("CosciaD", -75); gira("StincoD", 80); gira("CosciaS", 20); gira("StincoS", 35); gira("BraccioD", -80); gira("AvambraccioD", -25); gira("BraccioS", -45); gira("AvambraccioS", -60)
        photo(os.path.join(a[1], "corpo_mosso.png"), (0, 0, 92), 480, yaw=40, size=(800, 1100), lens=50)
        photo(os.path.join(a[1], "corpo_sopra.png"), (0, 0, 80), 330, yaw=15, pitch=55, size=(900, 900), lens=45)


main()

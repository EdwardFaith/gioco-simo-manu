# EYE IN THE SKY - (Claude di Simo) IL CORPO DI BASE per Tools/umani_base.py: Saved/Modelli/corpo_base.npz (non sta nel repo).
# I punti vengono dal corpo anatomico che e' dentro Unreal 5.8 (plugin del motore MetaHumanCharacter): niente da scaricare.
#
#   1) UnrealEditor-Cmd EyeInTheSky.uproject -EnablePlugins=MetaHumanCharacter -run=pythonscript -script="Tools/corpo_base_da_unreal.py" -unattended -AllowCommandletRendering -RenderOffscreen (senza -nullrhi: cade)   -> due FBX
#   2) blender -b --factory-startup --python Tools/corpo_base_da_unreal.py                                       -> il file npz
import os, sys
CART = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Saved", "Modelli")
os.makedirs(CART, exist_ok=True)
PEZZI = ("head", "teeth", "saliva", "eyeLeft", "eyeRight", "eyeshell", "eyelashes", "eyeEdge", "cartilage")   # i materiali della faccia, in ordine (l'FBX perde i nomi)
DUE = {"b": "/MetaHumanCharacter/Body/IdentityTemplate/SKM_Body", "f": "/MetaHumanCharacter/Face/SKM_Face"}


def da_unreal():
    import unreal
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(["/MetaHumanCharacter/Body/IdentityTemplate", "/MetaHumanCharacter/Face"], True)
    for k, path in DUE.items():
        a = unreal.EditorAssetLibrary.load_asset(path)
        assert a, path
        unreal.log_warning("BASE %s: materiali %s" % (path, [str(m.get_editor_property("material_slot_name")) for m in a.get_editor_property("materials")]))
        o = unreal.FbxExportOption(); o.level_of_detail = False; o.collision = False; o.export_morph_targets = False; o.vertex_color = False
        t = unreal.AssetExportTask(); t.object = a; t.filename = os.path.join(CART, "base_%s.fbx" % k); t.automated = True; t.prompt = False; t.replace_identical = True; t.options = o
        t.exporter = unreal.SkeletalMeshExporterFBX()
        unreal.log_warning("BASE %s: %s" % (t.filename, unreal.Exporter.run_asset_export_task(t)))


def da_blender():
    import bpy
    import numpy as np
    from mathutils import Matrix
    D = {}
    for k in DUE:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=os.path.join(CART, "base_%s.fbx" % k), automatic_bone_orientation=False, use_anim=False)
        arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE'); ms = [o for o in bpy.data.objects if o.type == 'MESH']
        ob = max(ms, key=lambda o: len(o.data.vertices)); me = ob.data
        print("BASE", k, [(o.name, len(o.data.vertices)) for o in ms], [m.name if m else None for m in me.materials])
        ue = np.diag([100.0, -100.0, 100.0])
        def mondo(M, P): return (np.asarray(P) @ np.asarray(M.to_3x3()).T + np.asarray(M.translation)) @ ue
        P = np.array([v.co[:] for v in me.vertices]); D[k + "v"] = mondo(ob.matrix_world, P).astype(np.float32)
        me.calc_loop_triangles()
        T = np.array([t.vertices[:] for t in me.loop_triangles]); MI = np.array([t.material_index for t in me.loop_triangles])
        D[k + "t"] = T.astype(np.int32); D[k + "m"] = MI.astype(np.int32)
        bones = list(arm.data.bones); nomi = [b.name for b in bones]; idx = {n: i for i, n in enumerate(nomi)}
        D[k + "bn"] = np.array(nomi); D[k + "bp"] = np.array([idx[b.parent.name] if b.parent else -1 for b in bones], np.int32)
        D[k + "bx"] = mondo(arm.matrix_world, [b.head_local[:] for b in bones]).astype(np.float32)
        gi = {g.index: idx.get(g.name, 0) for g in ob.vertex_groups}
        W = [sorted(((g.weight, gi[g.group]) for g in v.groups), reverse=True)[:8] for v in me.vertices]
        n = max(len(w) for w in W); wi = np.zeros((len(W), n), np.int32); ww = np.zeros((len(W), n), np.float32)
        for i, w in enumerate(W):
            s = sum(q[0] for q in w) or 1.0
            for j, (a, b) in enumerate(w): wi[i, j] = b; ww[i, j] = a / s
        D[k + "wi"] = wi; D[k + "ww"] = ww
        if k == "f": D["fmat"] = np.array(PEZZI + ("altro",) * max(0, len(me.materials) - len(PEZZI)))
        print("BASE", k, "ossa", len(nomi), "misure", D[k + "v"].min(0), D[k + "v"].max(0), "triangoli per materiale", np.bincount(MI))
    np.savez_compressed(os.path.join(CART, "corpo_base.npz"), **D)
    print("BASE pronto")


try:
    import unreal
    da_unreal()
except ImportError:
    da_blender()

# EYE IN THE SKY - (Claude di Manu) porta in Unreal i modelli a cubetti (Tools/cubetti_blender.py) e rifa' M_Corpo.
#
#   EYE_FBX=<cartella>  UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/import_cubetti.py" -unattended -nop4
#   (senza EYE_FBX rifa' solo il materiale; EYE_SOLO=R_,P_ importa solo quelli)
#
# Ogni SM_<nome>.fbx diventa /Game/Modelli/SM_<nome>; le grane piu' grosse (_L1, _L2, _L3) diventano i suoi LOD: da lontano
# il soldato e' fatto di cubetti piu' grandi, non di triangoli storti.
import unreal, os, sys
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools"))
import materiale_corpo

eal = unreal.EditorAssetLibrary
DEST, TMP = "/Game/Modelli", "/Game/_CubettiTmp"
SCHERMO = (1.0, 0.25, 0.07, 0.02)


def compito(path, dest):
    t = unreal.AssetImportTask(); t.filename = path; t.destination_path = dest; t.automated = True; t.replace_existing = True; t.save = False
    ui = unreal.FbxImportUI(); ui.import_mesh = True; ui.import_as_skeletal = False; ui.import_materials = False; ui.import_textures = False; ui.import_animations = False
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    sd = ui.static_mesh_import_data
    sd.combine_meshes = True; sd.generate_lightmap_u_vs = False; sd.auto_generate_collision = False; sd.remove_degenerates = False
    sd.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
    sd.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    t.options = ui
    return t


def importa(cart, mat):
    solo = tuple(x for x in os.environ.get("EYE_SOLO", "").split(",") if x)
    tutti = set(f for f in os.listdir(cart) if f.lower().endswith(".fbx"))
    nomi = sorted(f[:-4] for f in tutti if f[-7:-5] != "_L" and (not solo or f[3:].startswith(solo)))
    grane = {n: [n + "_L%d" % l for l in (1, 2, 3) if n + "_L%d.fbx" % l in tutti] for n in nomi}
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.StaticMeshEditorSubsystem()
    at = unreal.AssetToolsHelpers.get_asset_tools()
    B = 40
    for i in range(0, len(nomi), B):
        lotto = nomi[i:i + B]
        at.import_asset_tasks([compito(os.path.join(cart, n + ".fbx"), DEST) for n in lotto] + [compito(os.path.join(cart, g + ".fbx"), TMP) for n in lotto for g in grane[n]])
        for n in lotto:
            sm = eal.load_asset(DEST + "/" + n)
            if not sm: unreal.log_error("CUBETTI: manca " + n); continue
            sub.remove_lods(sm)
            for l, g in enumerate(grane[n]):
                src = eal.load_asset(TMP + "/" + g)
                if not src or sub.set_lod_from_static_mesh(sm, l + 1, src, 0, True) < 0: unreal.log_error("CUBETTI: LOD %s" % g)
            for l in range(sm.get_num_lods()):
                b = sub.get_lod_build_settings(sm, l)
                b.recompute_normals = False; b.recompute_tangents = False; b.remove_degenerates = False; b.generate_lightmap_u_vs = False; b.use_full_precision_u_vs = True
                sub.set_lod_build_settings(sm, l, b)
            sub.set_lod_screen_sizes(sm, SCHERMO[:sm.get_num_lods()])
            try: ns = sm.get_editor_property("nanite_settings"); ns.enabled = False; sm.set_editor_property("nanite_settings", ns)
            except Exception: pass
            sm.set_material(0, mat)
            eal.save_asset(DEST + "/" + n, False)
            unreal.log_warning("CUBETTI: %s, %d LOD, %s triangoli" % (n, sm.get_num_lods(), [sm.get_num_triangles(l) for l in range(sm.get_num_lods())]))
    eal.delete_directory(TMP)


mat = materiale_corpo.materiale()
if os.environ.get("EYE_FBX"): importa(os.environ["EYE_FBX"], mat)

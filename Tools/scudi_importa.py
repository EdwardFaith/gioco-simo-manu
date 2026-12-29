# EYE IN THE SKY - (Claude delle costruzioni) Porta in Unreal i pezzi volanti degli scudi (SM_SCU_*, Tools/scudi_pezzi_blender.py): UV a precisione piena (portano centimetri),
# nessuna riduzione (il modello lontano e' gia' a parte), niente ombre e niente Nanite: li muove la scheda video (Tools/scudi_materiali.py).
#   EYE_FBX=<cartella> UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4 -nullrhi
import os
import unreal
eal = unreal.EditorAssetLibrary; cart = os.environ["EYE_FBX"]
files = sorted(f for f in os.listdir(cart) if f.startswith("SM_SCU_") and f.lower().endswith(".fbx")); tasks = []
for f in files:
    t = unreal.AssetImportTask(); t.filename = os.path.join(cart, f); t.destination_path = "/Game/Modelli"; t.automated = True; t.replace_existing = True; t.save = False
    ui = unreal.FbxImportUI(); ui.import_mesh = True; ui.import_as_skeletal = False; ui.import_materials = False; ui.import_textures = False; ui.import_animations = False; ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    sd = ui.static_mesh_import_data; sd.combine_meshes = True; sd.generate_lightmap_u_vs = False; sd.auto_generate_collision = False; sd.remove_degenerates = False; sd.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE; sd.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    t.options = ui; tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.StaticMeshEditorSubsystem()
for f in files:
    n = os.path.splitext(f)[0]; sm = eal.load_asset("/Game/Modelli/" + n)
    if not sm: unreal.log_error("SCUDI: manca " + n); continue
    try: b = sub.get_lod_build_settings(sm, 0); b.use_full_precision_u_vs = True; b.recompute_normals = False; b.recompute_tangents = False; b.generate_lightmap_u_vs = False; sub.set_lod_build_settings(sm, 0, b)
    except Exception as e: unreal.log_warning("SCUDI: impostazioni %s: %s" % (n, e))
    try: ns = sm.get_editor_property("nanite_settings"); ns.enabled = False; sm.set_editor_property("nanite_settings", ns)
    except Exception: pass
    sm.set_material(0, eal.load_asset("/Game/Materials/" + ("M_ScudoAureole" if "_O" in n else "M_ScudoSciame"))); sm.set_editor_property("light_map_resolution", 4); eal.save_asset("/Game/Modelli/" + n, False)
    b = sm.get_bounding_box(); unreal.log_warning("SCUDI: %s, %d triangoli, %d UV, piene %s, ingombro %s" % (n, sm.get_num_triangles(0), sub.get_num_uv_channels(sm, 0), sub.get_lod_build_settings(sm, 0).use_full_precision_u_vs, (b.max - b.min)))

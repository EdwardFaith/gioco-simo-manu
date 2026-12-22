# EYE IN THE SKY - (Claude di Manu) porta in Unreal le forme di base a cubetti (Tools/forme_blender.py): /Game/Modelli/SM_FORMA_*.
#   EYE_FBX=<cartella>  UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/import_forme.py" -unattended -nop4
import unreal, os
eal, CART = unreal.EditorAssetLibrary, os.environ["EYE_FBX"]
mat = eal.load_asset("/Game/Materials/M_TerraBody")
for n in ("SM_FORMA_Palla", "SM_FORMA_Cilindro", "SM_FORMA_Cono"):
    t = unreal.AssetImportTask(); t.filename = os.path.join(CART, n + ".fbx"); t.destination_path = "/Game/Modelli"; t.automated = True; t.replace_existing = True; t.save = False
    ui = unreal.FbxImportUI(); ui.import_mesh = True; ui.import_as_skeletal = False; ui.import_materials = False; ui.import_textures = False; ui.import_animations = False
    ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    sd = ui.static_mesh_import_data
    sd.combine_meshes = True; sd.generate_lightmap_u_vs = False; sd.auto_generate_collision = False
    sd.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    t.options = ui
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    sm = eal.load_asset("/Game/Modelli/" + n)
    if not sm: unreal.log_error("FORME: manca " + n); continue
    sm.set_material(0, mat); eal.save_asset("/Game/Modelli/" + n, False)
    b = sm.get_bounding_box()
    unreal.log_warning("FORME: %s pronta, da %s a %s, %d triangoli" % (n, b.min, b.max, sm.get_num_triangles(0)))

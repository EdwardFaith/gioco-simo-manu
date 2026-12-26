# EYE IN THE SKY - (Claude di Manu) porta in Unreal il corpo unico con lo scheletro (Tools/corpo_unico.py): /Game/Modelli/SK_R_Corpo.
#   EYE_FBX=<cartella con SK_R_Corpo.fbx>   (prima EYE_VIVO=1 con Tools/materiale_vero.py per i materiali)
import unreal, os
eal = unreal.EditorAssetLibrary
for f in sorted(x for x in os.listdir(os.environ["EYE_FBX"]) if x.startswith("SK_") and x.endswith(".fbx")):
    t = unreal.AssetImportTask(); t.filename = os.path.join(os.environ["EYE_FBX"], f); t.destination_path = "/Game/Modelli"; t.automated = True; t.replace_existing = True; t.save = False
    ui = unreal.FbxImportUI(); ui.import_mesh = True; ui.import_as_skeletal = True; ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    ui.import_materials = False; ui.import_textures = False; ui.import_animations = False; ui.create_physics_asset = False
    d = ui.skeletal_mesh_import_data; d.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE; d.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    t.options = ui; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    nome = f[:-4]; sk = eal.load_asset("/Game/Modelli/" + nome); assert sk and isinstance(sk, unreal.SkeletalMesh), (nome, sk)
    m = unreal.SkeletalMaterial(); m.set_editor_property("material_interface", eal.load_asset("/Game/Materials/M_CorpoVivo")); m.set_editor_property("material_slot_name", "Corpo"); sk.set_editor_property("materials", [m])
    try:
        s = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem) or unreal.SkeletalMeshEditorSubsystem()
        unreal.log_warning("CORPO: LOD %s" % s.regenerate_lod(sk, 3, True, False)); unreal.log_warning("CORPO: %d LOD, punti %s" % (s.get_lod_count(sk), [s.get_num_verts(sk, i) for i in range(s.get_lod_count(sk))]))
    except Exception as e: unreal.log_warning("CORPO: niente LOD (%s)" % e)
    for a in unreal.AssetToolsHelpers.get_asset_tools() and eal.list_assets("/Game/Modelli", False):
        if nome in a: eal.save_asset(a.split(".")[0], False); unreal.log_warning("CORPO: salvato " + a)
    unreal.log_warning("CORPO: misure %s" % sk.get_bounds())

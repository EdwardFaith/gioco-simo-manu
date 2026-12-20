# EYE IN THE SKY - (Claude di Manu) porta in Unreal i corpi fatti in Blender (Tools/soldati_blender.py, Tools/umani_blender.py).
#
# Uso (editor chiuso; prima "blender ... -- fbx <cartella>"):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/import_modelli.py" -unattended -nop4 -- <cartella con gli FBX>
#
# Ogni FBX diventa /Game/Modelli/SM_<nome> con 4 LOD (pieno, 35%, 10%, 3%) e il materiale M_Corpo.
# M_Corpo legge quello che Blender ha messo nei punti:
#   colore dei punti = radice del colore, alfa = quanto brilla; UV0 = (ruvidezza, metallo); UV1.x = quanto prende la tinta.
# Dati per pezzo (tutti zero = com'e'): istanze (folla) PerInstanceCustomData 0..4, componenti normali CustomPrimitiveData 0..4:
#   0-2 la tinta (0,0,0 = nessuna), 3 quanto e' spento (caduti), 4 il lampo del colpo.
# Si curva col pianeta come gli altri (MPC_Planet "Curve").
import unreal, os, sys

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
DEST = "/Game/Modelli"
MAT = "/Game/Materials/M_Corpo"


def materiale():
    if eal.does_asset_exist(MAT):
        m = eal.load_asset(MAT); lib.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Corpo", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    for f in ("used_with_instanced_static_meshes", "used_with_static_lighting"):
        try: m.set_editor_property(f, True)
        except Exception: pass
    y = [0]
    def n(cls, **k):
        e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -1400, y[0]); y[0] += 120
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def cus(code, out, ins):
        c = n("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out))
        L = []
        for k in ins:
            i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        c.set_editor_property("inputs", L)
        for k, (e, o) in ins.items(): assert lib.connect_material_expressions(e, o, c, k), k
        return c
    vc = n("VertexColor"); uv0 = n("TextureCoordinate", coordinate_index=0); uv1 = n("TextureCoordinate", coordinate_index=1)
    pi = [n("PerInstanceCustomData", data_index=i, const_default_value=(-1.0 if i == 0 else 0.0)) for i in range(5)]
    cp = []
    for i in range(5):
        cp.append(n("ScalarParameter", parameter_name="D%d" % i, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=i))
    dati = """
bool ist = P0 >= -0.5;
float3 t = ist ? float3(P0, P1, P2) : float3(C0, C1, C2);
float spento = ist ? P3 : C3; float lampo = ist ? P4 : C4;
return float4(dot(t, 1) <= 0.0001 ? float3(1, 1, 1) : t, spento + 10.0 * min(lampo, 9.0));"""
    ins = {"P%d" % i: (pi[i], "") for i in range(5)}; ins.update({"C%d" % i: (cp[i], "") for i in range(5)})
    d = cus(dati, 4, ins)
    base = cus("float3 c = VC.rgb * VC.rgb; float sp = frac(D.w / 10.0) * 0 + min(D.w, 1.0); return c * lerp(float3(1, 1, 1), D.rgb, TM.x) * (1.0 - 0.75 * saturate(D.w - floor(D.w / 10.0) * 10.0));", 3,
               {"VC": (vc, ""), "D": (d, ""), "TM": (uv1, "")})
    em = cus("float3 c = VC.rgb * VC.rgb; float sp = saturate(D.w - floor(D.w / 10.0) * 10.0); float la = floor(D.w / 10.0); return c * VA * 14.0 * (1.0 - sp) + float3(1.0, 0.35, 0.1) * la * 2.0;", 3,
             {"VC": (vc, ""), "VA": (vc, "A"), "D": (d, "")})
    ro = cus("return saturate(U.x);", 1, {"U": (uv0, "")})
    me = cus("return saturate(1.0 - U.y);", 1, {"U": (uv0, "")})
    lib.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(ro, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(me, "", unreal.MaterialProperty.MP_METALLIC)
    # la curva del pianeta
    wp = n("WorldPosition"); cam = n("CameraPositionWS")
    k = n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Curve")
    w = cus("float2 d = W.xy - C.xy; return float3(0, 0, -K * dot(d, d));", 3, {"W": (wp, ""), "C": (cam, ""), "K": (k, "")})
    lib.connect_material_property(w, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m); eal.save_asset(MAT, False)
    unreal.log_warning("MODELLI: M_Corpo pronto")
    return m


def importa(cartella, mat):
    files = sorted(f for f in os.listdir(cartella) if f.lower().endswith(".fbx"))
    tasks = []
    for f in files:
        t = unreal.AssetImportTask(); t.filename = os.path.join(cartella, f); t.destination_path = DEST; t.automated = True; t.replace_existing = True; t.save = False
        ui = unreal.FbxImportUI(); ui.import_mesh = True; ui.import_as_skeletal = False; ui.import_materials = False; ui.import_textures = False; ui.import_animations = False
        ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        sd = ui.static_mesh_import_data
        sd.combine_meshes = True; sd.generate_lightmap_u_vs = False; sd.auto_generate_collision = False; sd.remove_degenerates = True
        sd.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
        sd.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        t.options = ui; tasks.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    # senza la finestra dell'editor il sottosistema puo' mancare: allora la libreria vecchia o un'istanza a mano
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if sub is None: sub = unreal.StaticMeshEditorSubsystem()   # (la vecchia EditorStaticMeshLibrary qui non fa niente)
    unreal.log_warning("MODELLI: LOD con %s" % sub)
    for f in files:
        nome = os.path.splitext(f)[0]; path = DEST + "/" + nome
        sm = eal.load_asset(path)
        if not sm:
            unreal.log_error("MODELLI: manca " + path); continue
        o = unreal.StaticMeshReductionOptions() if hasattr(unreal, "StaticMeshReductionOptions") else unreal.EditorScriptingMeshReductionOptions()
        L = []
        for pct, scr in ((1.0, 1.0), (0.35, 0.25), (0.10, 0.07), (0.03, 0.02)):
            r = unreal.StaticMeshReductionSettings() if hasattr(unreal, "StaticMeshReductionSettings") else unreal.EditorScriptingMeshReductionSettings(); r.percent_triangles = pct; r.screen_size = scr; L.append(r)
        o.reduction_settings = L; o.auto_compute_lod_screen_size = False
        sub.set_lods(sm, o)
        try:
            ns = sm.get_editor_property("nanite_settings"); ns.enabled = False; sm.set_editor_property("nanite_settings", ns)
        except Exception: pass
        sm.set_material(0, mat)
        try: sm.set_editor_property("light_map_resolution", 4)
        except Exception: pass
        eal.save_asset(path, False)
        unreal.log_warning("MODELLI: %s (%d LOD)" % (nome, sm.get_num_lods()))


arg = [a for a in sys.argv[1:] if not a.startswith("-")]
mat = materiale()
cart = os.environ.get("EYE_FBX") or (arg[-1] if arg else None)   # la cartella: variabile EYE_FBX o ultimo argomento
if cart:
    importa(cart, mat)

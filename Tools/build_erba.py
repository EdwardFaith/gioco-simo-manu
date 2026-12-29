# EYE IN THE SKY - (Claude di Manu) L'ERBA VERA: /Game/Materials/M_Erba (i fili li fa Core/EyeAssets.cpp, li pianta Terra/EyeTerraGrass.cpp).
#   UnrealEditor-Cmd.exe <progetto> -run=pythonscript -script=<...>/Tools/build_erba.py
# Scura alla base e chiara in punta, la luce ci passa attraverso, il vento la piega a onde. Dati per ciuffo: 0,1,2 = colore; 3 = quanto brilla.
import unreal
lib, eal, MP = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
PATH = "/Game/Materials/M_Erba"
if eal.does_asset_exist(PATH):
    m = eal.load_asset(PATH); lib.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Erba", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("two_sided", True)
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
m.set_editor_property("used_with_instanced_static_meshes", True)
def n(cls, **k):
    e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -600, 0)
    for a, b in k.items(): e.set_editor_property(a, b)
    return e
def cus(d, out, code, **ins):
    c = n("Custom", description=d, code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out)); L = []
    for k in ins:
        i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
    c.set_editor_property("inputs", L)
    for k, (e, o) in ins.items(): assert lib.connect_material_expressions(e, o, c, k), k
    return c
dati = {k: (n("PerInstanceCustomData", data_index=i, const_default_value=0.3), "") for i, k in enumerate(("CR", "CG", "CB", "BR"))}
vc, rnd, t, p = n("VertexColor"), n("PerInstanceRandom"), n("Time"), n("WorldPosition")
p.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
col = cus("ErbaColore", 3, "float3 c = float3(CR, CG, CB); float g = dot(c, 0.333); c = lerp(c, lerp(c, float3(g * 1.5, g * 1.15, g * 0.5), 0.55), saturate(H * 1.4 - 0.7) * RND);\nreturn min(c * lerp(0.30, 1.45, H) * (0.8 + 0.4 * RND), 0.7);",
          CR=dati["CR"], CG=dati["CG"], CB=dati["CB"], H=(vc, "R"), RND=(rnd, ""))
lib.connect_material_property(col, "", MP.MP_BASE_COLOR)
lib.connect_material_property(cus("ErbaDentro", 3, "return C * 0.75;", C=(col, "")), "", MP.MP_SUBSURFACE_COLOR)
lib.connect_material_property(cus("ErbaLuce", 3, "return C * BR * 2.2;", C=(col, ""), BR=dati["BR"]), "", MP.MP_EMISSIVE_COLOR)
lib.connect_material_property(n("Constant", r=0.62), "", MP.MP_ROUGHNESS)
lib.connect_material_property(n("Constant", r=0.25), "", MP.MP_SPECULAR)
# il vento: un'onda larga che corre sul prato piu' il tremolio di ogni ciuffo; la base sta ferma
vento = cus("ErbaVento", 3, """float2 q = frac(P.xy / 40000.0) * 40000.0;
float o = sin(q.x * 0.0063 + q.y * 0.0041 - T * 1.9) * 0.5 + 0.5, k = sin(T * (4.1 + RND * 2.0) + RND * 40.0);
float f = H * H * (3.0 + o * 9.0 + k * 1.6);
if (P.z < 1660.0) { o = sin(q.x * 0.004 + q.y * 0.003 - T * 0.75); k = sin(T * 0.9 + RND * 40.0); f = H * H * (6.0 + o * 26.0 + k * 9.0); }   // sott'acqua: la corrente, lenta e larga
return float3(f, f * 0.55 + k * H * H * 1.2, -f * f * 0.02);""", P=(p, ""), T=(t, ""), H=(vc, "R"), RND=(rnd, ""))
lib.connect_material_property(vento, "", MP.MP_WORLD_POSITION_OFFSET)
lib.recompile_material(m); eal.save_asset(PATH, False)
unreal.log_warning("ERBA: M_Erba pronta")

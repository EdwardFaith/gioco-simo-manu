# EYE IN THE SKY - L'ORIZZONTE CON LE NAVI-CITTA' (Claude delle costruzioni; il resto e' la foschia del Claude di Manu, Tools/build_horizon_material.py: se cambi quella, rifai anche questa).
# In piu': dove c'e' una nave-citta' (fino a due, NaveA e NaveB: il centro rispetto alla camera e il raggio) la foschia non e' mai piena. Da terra la nave spunta
# dalla bruma: in basso resta coperta, perche' li' il terreno non e' caricato, e salendo si legge come una sagoma.
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/foschia_navi.py" -unattended -nop4
#
# M_Horizon e' un effetto finale (post process): guarda quanto e' lontano ogni punto e, dove i blocchi non ci sono ancora,
# sfuma nel colore dell'aria. Il cielo prende la stessa foschia vicino all'orizzonte, cosi' il bordo non si vede.
# I numeri li mette Terra/EyeTerraDirector.cpp (UpdateHorizon): Near/Far (cm) dove comincia e dove e' piena, Haze il colore.
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
PATH = "/Game/Materials/M_HorizonNavi"

CODE = """
float3 dir = -normalize(CAM);
float fwd = max(dot(dir, ResolvedView.ViewForward), 0.05);
float d = min(DEPTH / fwd, 1.0e8) * length(dir.xy);
float band = smoothstep(NEAR, FAR, d);
// oltre il bordo (cielo, navi, pianeti): foschia piena sotto l'orizzonte, che si perde salendo
float sky = 1.0 - smoothstep(0.02, 0.30, dir.z);
float over = smoothstep(FAR * 1.05, FAR * 1.35, d);
float a = lerp(band, sky, over) * AMT;
// (Claude di Manu) IL COLORE DELLA FOSCHIA VIENE DAL CIELO VERO: prima era uno solo, e una montagna alta contro il cielo rosso
// diventava un ritaglio di carta beige. Quello del cielo in questa direzione lo sa gia' la luce del cielo (le sue armoniche); vicino
// all'orizzonte resta quello del pianeta, salendo diventa il cielo che c'e' dietro. E una montagna si legge sempre un poco.
float3 nd = normalize(float3(dir.xy, max(dir.z, 0.06)));
float4 n1 = float4(nd, 1.0); float4 nb = nd.xyzz * nd.yzzx; float nc = nd.x * nd.x - nd.y * nd.y;
float3 cielo = max(0.0, float3(dot(View.SkyIrradianceEnvironmentMap[0], n1), dot(View.SkyIrradianceEnvironmentMap[1], n1), dot(View.SkyIrradianceEnvironmentMap[2], n1))
 + float3(dot(View.SkyIrradianceEnvironmentMap[3], nb), dot(View.SkyIrradianceEnvironmentMap[4], nb), dot(View.SkyIrradianceEnvironmentMap[5], nb)) + View.SkyIrradianceEnvironmentMap[6].xyz * nc);
float su = smoothstep(0.0, 0.17, dir.z) * CIELO * step(1.0e-5, dot(cielo, 1.0));
// e anche in basso la tinta e' in parte quella del cielo vero (prima una fascia beige sotto un cielo rosso): la forza resta quella dell'aria
float3 L3 = float3(0.3, 0.59, 0.11); float3 bassa = lerp(HAZE.rgb, cielo * dot(HAZE.rgb, L3) / max(dot(cielo, L3), 1.0e-5), 0.6 * CIELO * step(1.0e-5, dot(cielo, 1.0)));
float3 foschia = lerp(bassa, cielo, su);
a *= 1.0 - 0.16 * su * (1.0 - over);
// le navi-citta'
float3 punto = dir * min(DEPTH / fwd, 1.0e8);
float vede = 0.0;
{ float2 q = punto.xy - NAVEA.xy; vede = max(vede, (1.0 - smoothstep(NAVEA.w * 0.97, NAVEA.w * 1.03, length(q))) * smoothstep(NAVEC.x, NAVEC.x + 4500.0, punto.z) * NAVEC.y * step(1.0, NAVEA.w)); }
{ float2 q = punto.xy - NAVEB.xy; vede = max(vede, (1.0 - smoothstep(NAVEB.w * 0.97, NAVEB.w * 1.03, length(q))) * smoothstep(NAVEC.z, NAVEC.z + 4500.0, punto.z) * NAVEC.w * step(1.0, NAVEB.w)); }
a *= 1.0 - vede;
return lerp(SCENE.rgb, foschia, saturate(a));
"""

if eal.does_asset_exist(PATH):
    m = eal.load_asset(PATH)
    lib.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_HorizonNavi", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)


def scene(which, y):
    e = lib.create_material_expression(m, unreal.MaterialExpressionSceneTexture, -700, y)
    e.set_editor_property("scene_texture_id", which)
    return e


def num(name, v, y):
    e = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -700, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", v)
    return e


haze = lib.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -700, 700)
haze.set_editor_property("parameter_name", "Haze")
haze.set_editor_property("default_value", unreal.LinearColor(0.2, 0.25, 0.3, 1.0))
def vec(name, y):
    e = lib.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -1100, y); e.set_editor_property("parameter_name", name); e.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
    r = lib.create_material_expression(m, unreal.MaterialExpressionAppendVector, -900, y); lib.connect_material_expressions(e, "", r, "A"); lib.connect_material_expressions(e, "A", r, "B"); return r


wires = [("NAVEA", vec("NaveA", 1000)), ("NAVEB", vec("NaveB", 1200)), ("NAVEC", vec("NaveC", 1400)), ("SCENE", scene(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, -100)), ("DEPTH", scene(unreal.SceneTextureId.PPI_SCENE_DEPTH, 100)),
         ("CAM", lib.create_material_expression(m, unreal.MaterialExpressionCameraVectorWS, -700, 250)),
         ("NEAR", num("Near", 11000.0, 350)), ("FAR", num("Far", 17600.0, 450)), ("AMT", num("Amount", 0.0, 550)), ("HAZE", haze), ("CIELO", num("Cielo", 1.0, 850))]
c = lib.create_material_expression(m, unreal.MaterialExpressionCustom, -200, 100)
ins = []
for n, _ in wires:
    i = unreal.CustomInput()
    i.set_editor_property("input_name", n)
    ins.append(i)
c.set_editor_property("inputs", ins)
c.set_editor_property("code", CODE.replace("DEPTH /", "DEPTH.r /"))
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
c.set_editor_property("description", "Orizzonte")
for n, e in wires:
    lib.connect_material_expressions(e, "", c, n)
lib.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m)
eal.save_asset(PATH, False)
unreal.log_warning("ORIZZONTE: M_HorizonNavi pronto")

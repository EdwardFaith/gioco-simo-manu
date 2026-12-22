# EYE IN THE SKY - (Claude di Manu) IL FILTRO su tutto il gioco: le prove da scegliere.
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_filtro_material.py" -unattended -nop4
#
# M_Filtro e' un effetto finale (post process). Il numero lo mette Terra/EyeTerraDirector.cpp (UpdateFilter), si cambia con F8 o dalle opzioni.
#   Mode 1 = FUMETTO    contorni d'inchiostro e colori a gradini
#   Mode 2 = CINEMA     colori da film: ombre fredde, luci calde, piu' stacco fra vicino e lontano
# (i cubetti e il codice non sono qui: li disegnano i materiali, Tools/build_cubetti_mondo.py)
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
PATH = "/Game/Materials/M_Filtro"

CODE = """
#define LUM(c) dot(c, float3(0.2126, 0.7152, 0.0722))
int mode = (int)(MODE + 0.5);
float3 src = SCENE.rgb;
if (mode <= 0) { return src; }
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float2 px = GetSceneTextureViewSize(14).zw;
float3 dir = -normalize(CAM);
float fwd = max(dot(dir, ResolvedView.ViewForward), 0.05);
float depth = DEPTH.r;
float dist = min(depth / fwd, 1.0e7);
bool sky = depth > 400000.0;
float3 n = normalize(NORMAL.xyz + 1.0e-5);
float3 col = src;

if (mode == 1)
{
    // i contorni: dove salta la distanza o gira la faccia
    float e = 0.0;
    float2 o[4] = { float2(1, 0), float2(0, 1), float2(-1, 0), float2(0, -1) };
    for (int k = 0; k < 4; ++k)
    {
        float2 q = uv + o[k] * px * 1.25;
        float dz = SceneTextureLookup(q, 1, false).r;
        float3 nz = SceneTextureLookup(q, 8, false).xyz;
        e = max(e, saturate((abs(dz - depth) / max(depth, 1.0) - 0.035) * 26.0));
        if (!sky) { e = max(e, saturate((1.0 - dot(normalize(nz + 1.0e-5), n)) * 1.6 - 0.35)); }
    }
    float l = LUM(src);
    float t = log2(max(l, 1.0e-4)) * 1.35;
    float s = floor(t) + smoothstep(0.35, 0.65, frac(t));
    float3 flat = src * exp2((s - t) / 1.35);
    flat = lerp(LUM(flat).xxx, flat, 1.22);
    e *= 1.0 - smoothstep(9000.0, 26000.0, dist);
    col = lerp(flat, flat * 0.06, e);
    return lerp(src, max(col, 0.0), AMT);
}
{
    float l = LUM(src);
    float3 blur = 0.0;
    float2 o[8] = { float2(1, 0), float2(0, 1), float2(-1, 0), float2(0, -1), float2(0.7, 0.7), float2(-0.7, 0.7), float2(0.7, -0.7), float2(-0.7, -0.7) };
    for (int k = 0; k < 8; ++k) { blur += min(SceneTextureLookup(uv + o[k] * px * 7.0, 14, true).rgb, 20.0); }
    float lb = LUM(blur / 8.0);
    float clar = clamp((l + 0.01) / (lb + 0.01), 0.6, 1.7);
    col = src * pow(clar, 0.32);
    float chiaro = saturate(l / (l + 0.35));   // (non "k": il compilatore vecchio lo confonde con quello del ciclo)
    col *= lerp(float3(0.84, 1.0, 1.16), float3(1.10, 1.01, 0.88), smoothstep(0.15, 0.75, chiaro));
    col = lerp(LUM(col).xxx, col, lerp(1.0, 1.24, smoothstep(0.05, 0.5, chiaro)));
    return lerp(src, max(col, 0.0), AMT);
}

"""

if eal.does_asset_exist(PATH):
    m = eal.load_asset(PATH)
    lib.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Filtro", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
m.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
m.set_editor_property("blendable_priority", -10)   # prima della foschia dell'orizzonte


def node(cls, y):
    return lib.create_material_expression(m, cls, -900, y)


def scene(which, y):
    e = node(unreal.MaterialExpressionSceneTexture, y)
    e.set_editor_property("scene_texture_id", which)
    return e


def num(name, v, y):
    e = node(unreal.MaterialExpressionScalarParameter, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", v)
    return e


wires = [("SCENE", scene(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, -100)), ("DEPTH", scene(unreal.SceneTextureId.PPI_SCENE_DEPTH, 60)),
         ("NORMAL", scene(unreal.SceneTextureId.PPI_WORLD_NORMAL, 220)), ("CAM", node(unreal.MaterialExpressionCameraVectorWS, 380)),
         ("MODE", num("Mode", 0.0, 460)), ("AMT", num("Amount", 1.0, 540))]
c = lib.create_material_expression(m, unreal.MaterialExpressionCustom, -200, 100)
ins = []
for n, _ in wires:
    i = unreal.CustomInput()
    i.set_editor_property("input_name", n)
    ins.append(i)
c.set_editor_property("inputs", ins)
c.set_editor_property("code", CODE)
c.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
c.set_editor_property("description", "Filtro")
for n, e in wires:
    if not lib.connect_material_expressions(e, "", c, n):
        unreal.log_error("FILTRO: non collegato " + n)
lib.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(m)
eal.save_asset(PATH, False)
unreal.log_warning("FILTRO: M_Filtro pronto")

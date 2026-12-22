# EYE IN THE SKY - (Claude di Manu) IL FILTRO su tutto il gioco: le prove da scegliere.
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_filtro_material.py" -unattended -nop4
#
# M_Filtro e' un effetto finale (post process). I disegni stanno attaccati al MONDO, non allo schermo: camminando restano
# sui muri. Il numero lo mette Terra/EyeTerraDirector.cpp (UpdateFilter), si cambia con F8 o dalle opzioni.
#   Mode 1 = CUBETTI    ogni superficie e' fatta di cubetti piccoli (spigolo, luce, un tono diverso ognuno)
#   Mode 2 = CODICE     i cubetti piu' il codice che scorre dentro, acceso col colore del posto
#   Mode 3 = CODICE PIENO  il codice dappertutto, il mondo quasi spento sotto
#   Mode 4 = FUMETTO    contorni d'inchiostro e colori a gradini
#   Mode 5 = CINEMA     colori da film: ombre fredde, luci calde, piu' stacco fra vicino e lontano
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
PATH = "/Game/Materials/M_Filtro"

CODE = """
struct F
{
    // numeri a caso, sempre gli stessi per la stessa casella
    float H(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return frac((p.x + p.y) * p.z); }
    float Lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
    // un segno di 4x5 puntini dentro la casella (q da 0 a 1)
    float Glyph(float2 q, float seed)
    {
        float2 g = (q - 0.14) / 0.72 * float2(4.0, 5.0);
        if (any(g < 0.0) || g.x >= 4.0 || g.y >= 5.0) { return 0.0; }
        float2 c = floor(g);
        float on = step(0.46, H(float3(c + 1.0, seed * 91.7 + 3.0)));
        float2 b = abs(frac(g) - 0.5);
        return on * (1.0 - smoothstep(0.34, 0.48, max(b.x, b.y)));
    }
} f;

int mode = (int)(MODE + 0.5);
float3 src = SCENE.rgb;
if (mode <= 0) { return src; }
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float2 px = GetSceneTextureViewSize(14).zw;
float3 dir = -normalize(CAM);
float fwd = max(dot(dir, ResolvedView.ViewForward), 0.05);
float depth = DEPTH.r;
float dist = min(depth / fwd, 1.0e7);
float3 rel = dir * dist;
bool sky = depth > 400000.0;
float3 n = normalize(NORMAL.xyz + 1.0e-5);
float3 an = abs(n);
float3 col = src;

if (mode == 4)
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
    float l = f.Lum(src);
    float t = log2(max(l, 1.0e-4)) * 1.35;
    float s = floor(t) + smoothstep(0.35, 0.65, frac(t));
    float3 flat = src * exp2((s - t) / 1.35);
    flat = lerp(f.Lum(flat).xxx, flat, 1.22);
    e *= 1.0 - smoothstep(9000.0, 26000.0, dist);
    col = lerp(flat, flat * 0.06, e);
    return lerp(src, max(col, 0.0), AMT);
}
if (mode == 5)
{
    float l = f.Lum(src);
    float3 blur = 0.0;
    float2 o[8] = { float2(1, 0), float2(0, 1), float2(-1, 0), float2(0, -1), float2(0.7, 0.7), float2(-0.7, 0.7), float2(0.7, -0.7), float2(-0.7, -0.7) };
    for (int k = 0; k < 8; ++k) { blur += min(SceneTextureLookup(uv + o[k] * px * 7.0, 14, true).rgb, 20.0); }
    float lb = f.Lum(blur / 8.0);
    float clar = clamp((l + 0.01) / (lb + 0.01), 0.6, 1.7);
    col = src * pow(clar, 0.32);
    float k = saturate(l / (l + 0.35));
    col *= lerp(float3(0.84, 1.0, 1.16), float3(1.10, 1.01, 0.88), smoothstep(0.15, 0.75, k));
    col = lerp(f.Lum(col).xxx, col, lerp(1.0, 1.24, smoothstep(0.05, 0.5, k)));
    return lerp(src, max(col, 0.0), AMT);
}

// I CUBETTI: la griglia e' del mondo; da lontano la casella raddoppia, cosi' resta sempre almeno 7 pixel
float pix = dist * PIXA;
float want = max(12.5, pix * 7.0);
float lod = ceil(log2(want / 12.5) - 0.001);
float cell = 12.5 * exp2(lod);
float near = smoothstep(70.0, 170.0, depth);             // non sull'arma in mano
float far = 1.0 - smoothstep(9000.0, 21000.0, dist);     // si perde nella foschia
float k0 = sky ? 0.0 : near * far * AMT;
if (k0 <= 0.001) { return src; }
float3 wp = CAMMOD + rel - n * 1.5;                       // appena dentro il muro, cosi' la faccia non balla fra due caselle
float3 gp = wp / cell;
float3 id = floor(gp);
float wrap = 12800.0 / cell;
id = id - floor(id / wrap) * wrap;                        // il posto della camera e' dato a giri di 128 m
float3 q3 = frac(gp);
// sulla faccia: u di lato, v in giu'
float2 q; float2 cid; float face;
if (an.z > an.x && an.z > an.y) { q = q3.xy; cid = id.xy; face = id.z; }
else if (an.x > an.y) { q = float2(q3.y, 1.0 - q3.z); cid = float2(id.y, -id.z); face = id.x + 500.0; }
else { q = float2(q3.x, 1.0 - q3.z); cid = float2(id.x, -id.z); face = id.y + 900.0; }
float flatK = smoothstep(0.75, 0.97, max(an.x, max(an.y, an.z)));   // sulle cose tonde la griglia si attenua
float tone = f.H(id + 7.0);
float w = clamp(pix / cell * 1.3, 0.05, 0.22);
float hi = max(1.0 - smoothstep(0.0, w, q.x), 1.0 - smoothstep(0.0, w, q.y));
float lo = max(smoothstep(1.0 - w, 1.0, q.x), smoothstep(1.0 - w, 1.0, q.y));
float cubeK = (mode == 3 ? 0.5 : 1.0) * k0 * lerp(0.35, 1.0, flatK);
float shade = 1.0 + ((tone - 0.5) * 0.22 + hi * 0.16 - lo * 0.34) * cubeK;
col = src * max(shade, 0.0);
col *= 1.0 + (float3(f.H(id + 31.0), f.H(id + 57.0), f.H(id + 83.0)) - 0.5) * 0.07 * cubeK;
if (mode == 1) { return max(col, 0.0); }

// IL CODICE: ogni colonna di caselle ha la sua pioggia, coi segni che cambiano
float cs = cell;
float t = TIME;
float colr = f.H(float3(cid.x, face, 11.0));
float speed = lerp(2.0, 7.0, colr);
float len = lerp(14.0, 34.0, f.H(float3(cid.x, face, 23.0)));
float ph = frac((cid.y - t * speed) / len + f.H(float3(cid.x, face, 37.0)));
float trail = pow(ph, mode == 3 ? 2.2 : 5.0);
float head = smoothstep(0.955, 1.0, ph);
float live = step(mode == 3 ? 0.12 : 0.62, f.H(float3(cid.x, face, 5.0)));
float swap = floor(t * lerp(0.4, 3.0, f.H(id + 3.0)));
float gl = f.Glyph(q, f.H(id + swap * 1.7 + 13.0));
// il colore: quello del posto, portato verso l'acceso
float ls = f.Lum(src);
float3 tint = src / max(max(src.r, max(src.g, src.b)), 1.0e-3);
tint = saturate(lerp(tint.ggg * 0.0 + dot(tint, 0.333), tint, 2.2));
tint = normalize(tint + GLOW.rgb * 0.55 + 0.02) * 1.25;
float power = max(ls, 0.05);
float ck = k0 * lerp(0.25, 1.0, flatK) * live * gl;
if (mode == 2) { col += (tint * trail * power * 1.5 + lerp(tint, 1.0, 0.5) * head * (power * 2.2 + 0.12)) * ck; }
else
{
    col = lerp(col, col * 0.34, k0);
    col += (tint * (trail * 1.9 + 0.12) * (power * 1.5 + 0.05) + lerp(tint, 1.0, 0.6) * head * (power * 3.0 + 0.3)) * ck;
}
return max(col, 0.0);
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


# la posizione della camera a giri di 128 m (il mondo e' enorme: coi numeri interi il disegno tremerebbe)
cam = node(unreal.MaterialExpressionCameraPositionWS, 700)
per = node(unreal.MaterialExpressionConstant, 800)
per.set_editor_property("r", 12800.0)
mod = lib.create_material_expression(m, unreal.MaterialExpressionFmod, -650, 720)
lib.connect_material_expressions(cam, "", mod, "A")
lib.connect_material_expressions(per, "", mod, "B")
glow = node(unreal.MaterialExpressionVectorParameter, 900)
glow.set_editor_property("parameter_name", "Glow")
glow.set_editor_property("default_value", unreal.LinearColor(0.1, 0.8, 1.0, 1.0))
wires = [("SCENE", scene(unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0, -100)), ("DEPTH", scene(unreal.SceneTextureId.PPI_SCENE_DEPTH, 60)),
         ("NORMAL", scene(unreal.SceneTextureId.PPI_WORLD_NORMAL, 220)), ("CAM", node(unreal.MaterialExpressionCameraVectorWS, 380)),
         ("MODE", num("Mode", 0.0, 460)), ("AMT", num("Amount", 1.0, 540)), ("PIXA", num("PixelAngle", 0.0011, 620)),
         ("CAMMOD", mod), ("GLOW", glow), ("TIME", node(unreal.MaterialExpressionTime, 1100))]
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

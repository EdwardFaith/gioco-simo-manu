# EYE IN THE SKY - (Claude di Manu) IL FUMO E IL FUOCO, rifatti da zero: /Game/Materials/M_TerraSmoke.
#   UnrealEditor-Cmd.exe <progetto> -run=pythonscript -script=<...>/Tools/build_smoke_material.py
# Prima ogni sbuffo era un cubo trasparente: da vicino diventava una lastra scura. Adesso ogni sbuffo e' una nuvola di cubetti pieni:
# dentro la scatola lo sguardo va di casella in casella (30 per lato da vicino) finche' trova un cubetto della nuvola. Prende la luce vera, il
# sole ci fa ombra dentro, e svanisce perdendo i cubetti uno a uno. Vicino agli occhi i cubetti si tolgono: niente schermo nero.
# Dati per sbuffo (Terra/EyeTerraFX.cpp): 0,1,2 = colore; 3 = calore (0..64, parte intera) + quanto e' fitto (0..0,98, i decimali).
# Lo sbuffo dev'essere un cubo dritto (stessa misura sui tre lati, senza giri): se ne occupa AEyeTerraFX::Spawn.
import unreal

lib, eal, MP = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
PATH = "/Game/Materials/M_TerraSmoke"

NUVOLA = """
Colore = 0; Luce = 0; Dentro = 0;
float lp = max(length(ddx(L)) + length(ddy(L)), 1e-6), S = (length(ddx(P)) + length(ddy(P))) / lp;   // quanti cm e' un cm della forma
float dist = length(P); float3 v = P / max(dist, 1e-3);
float lato = S * 100.0;
float vis = lato / max(dist, 1.0), n = vis > 0.115 ? 30.0 : (vis > 0.0576 ? 16.0 : (vis > 0.0288 ? 8.0 : 5.0));   // lontano: meno cubetti, piu' grossi
float cel = lato / n;
float fitto = frac(A), caldo = floor(A) / 64.0;
float soglia = lerp(0.86, 0.13, smoothstep(0.0, 0.46, fitto));
#define HS(c) frac(sin(dot((c), float3(127.1, 311.7, 74.7))) * 43758.5453)
#define ONDA(k) (dot(sin((k) * 1.7), cos((k).yzx * 1.3)) * 0.30 + dot(sin((k).zxy * 4.1), cos((k) * 3.3)) * 0.15)
#define POSTO(c) (((c) + 0.5) / n * 2.0 - 1.0)
#define DENSO(c) (0.94 - length(POSTO(c)) + ONDA(POSTO(c) * 1.9 + float3(RND * 57.0, RND * 91.0, RND * 23.0 - T * 0.22)) + (HS((c) + RND * 7.0) - 0.5) * 0.30)
float3 p = clamp((L / 100.0 + 0.5) * n, 0.0001, n - 0.0001);
float3 sg = float3(v.x < 0 ? -1.0 : 1.0, v.y < 0 ? -1.0 : 1.0, v.z < 0 ? -1.0 : 1.0), inv = 1.0 / max(abs(v), 1e-4);
float3 c = floor(p), tm = (sg > 0 ? c + 1.0 - p : p - c) * inv;
float3 nl = abs(N); float3 nn = nl.x > nl.y && nl.x > nl.z ? float3(sign(N.x), 0, 0) : (nl.y > nl.z ? float3(0, sign(N.y), 0) : float3(0, 0, sign(N.z)));
float t = 0, preso = 0, d = 0;
// TRASPARENZA A CASO: ogni cubetto lascia passare una parte degli sguardi (di piu' sul bordo, niente nel fuoco); fotogramma dopo
// fotogramma il motore ne fa la media e il fumo diventa velato, senza lastre e senza mettere in ordine gli sbuffi
float sorte = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
float velo = lerp(0.30, 1.0, smoothstep(0.0, 0.10, caldo));
int giri = int(n * 2.6) + 4;
[loop] for (int i = 0; i < giri; ++i)
{
    d = DENSO(c) - soglia;
    if (d > 0 && dist + t * cel > 220.0 + 520.0 * HS(c + 3.0))
    {
        sorte = frac(sorte + 0.61803399);
        if (sorte < saturate(velo * (0.35 + 3.2 * d) * 16.0 / n + velo * velo)) { preso = 1; break; }
    }
    float3 ax = tm.x < tm.y && tm.x < tm.z ? float3(1, 0, 0) : (tm.y < tm.z ? float3(0, 1, 0) : float3(0, 0, 1));
    t = dot(tm, ax); tm += ax * inv; c += ax * sg; nn = -ax * sg;
    if (any(c < 0) || any(c >= n)) { break; }
}
if (preso < 0.5) { return 0; }
// il sole dentro la nuvola: quattro passi verso di lui
float om = 0;
if (SOLE.w > 0.01) { [loop] for (int j = 1; j < 5; ++j) { om += step(soglia, DENSO(floor(c + 0.5 + nn * 0.6 + SOLE.xyz * j * n * 0.115))) * 0.27; } }
float r = HS(c), alto = POSTO(c).z;
float3 q = frac(p + v * t); float3 bd = min(q, 1.0 - q) + abs(nn);
float solco = smoothstep(0.0, 0.10, min(bd.x, min(bd.y, bd.z)));
Colore = C * (0.78 + 0.44 * r) * (0.80 + 0.32 * alto) * (1.0 - 0.45 * saturate(om) * SOLE.w) * lerp(0.72, 1.05, solco);
// il fuoco: il cuore e' bianco e giallo, fuori arancio e rosso, poi si spegne cubetto per cubetto
float k = saturate(caldo * 1.45 + d * 0.8 * caldo + (r - 0.5) * 0.42 - (1.0 - caldo) * 0.34);
k *= step(0.004, caldo);
float3 fuoco = lerp(float3(0.75, 0.035, 0.004), float3(1.0, 0.27, 0.03), smoothstep(0.12, 0.55, k)); fuoco = lerp(fuoco, float3(1.0, 0.66, 0.24), smoothstep(0.62, 1.05, k));
Luce = fuoco * k * k * 6.5 * lerp(0.55, 1.05, solco) + Colore * 0.11 * (0.22 + 0.78 * SOLE.w) * (1.0 - k); Colore *= 1.0 - 0.85 * k;   // un filo di cielo: all'ombra non diventa nero
Dentro = t * cel;
return float4(nn, 1);"""

if eal.does_asset_exist(PATH):
    m = eal.load_asset(PATH); lib.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_TerraSmoke", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
m.set_editor_property("used_with_instanced_static_meshes", True)
m.set_editor_property("tangent_space_normal", False)
y = [0]


def n(cls, **k):
    e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -900, y[0]); y[0] += 130
    for a, v in k.items(): e.set_editor_property(a, v)
    return e


def coll(a, o, b, i): assert lib.connect_material_expressions(a, o, b, i), (o, i)


def cus(code, out, fuori=(), **ins):
    F = lambda k: getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % k)
    c = n("Custom", output_type=F(out)); I = []
    for k in ins:
        i = unreal.CustomInput(); i.set_editor_property("input_name", k); I.append(i)
    c.set_editor_property("inputs", I); O = []
    for nome, g in fuori:
        o = unreal.CustomOutput(); o.set_editor_property("output_name", nome); o.set_editor_property("output_type", F(g)); O.append(o)
    if O: c.set_editor_property("additional_outputs", O)
    c.set_editor_property("code", code)
    for k, e in ins.items(): coll(e, "", c, k)
    return c


dati = [n("PerInstanceCustomData", data_index=i, const_default_value=0.0) for i in range(4)]
colore = cus("return float3(R, G, B);", 3, R=dati[0], G=dati[1], B=dati[2])
locale = n("VertexInterpolator"); coll(n("PreSkinnedPosition"), "", locale, "")
pos = n("WorldPosition"); pos.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
sole = n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Sole")
nu = cus(NUVOLA, 4, (("Colore", 3), ("Luce", 3), ("Dentro", 1)), L=locale, P=pos, N=n("VertexNormalWS"), C=colore, A=dati[3], T=n("Time"), RND=n("PerInstanceRandom"), SOLE=sole)
# da Python la profondita' del pixel si raggiunge solo passando dagli "attributi" tutti insieme
m.set_editor_property("use_material_attributes", True)
tutti = n("MakeMaterialAttributes")
esce = ((nu, "Colore", "BaseColor"), (nu, "Luce", "EmissiveColor"), (nu, "Dentro", "PixelDepthOffset"), (cus("return R.xyz;", 3, R=nu), "", "Normal"),
        (cus("return R.w;", 1, R=nu), "", "OpacityMask"), (n("Constant", r=0.95), "", "Roughness"), (n("Constant", r=0.1), "", "Specular"))
for e, o, i in esce: coll(e, o, tutti, i)
assert lib.connect_material_property(tutti, "", MP.MP_MATERIAL_ATTRIBUTES)
lib.recompile_material(m); eal.save_asset(PATH, False)
unreal.log_warning("FUMO: M_TerraSmoke pronto")

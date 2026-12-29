# EYE IN THE SKY - (Claude di Manu) IL FUMO E IL FUOCO VERI: /Game/Materials/M_TerraSmoke.
#   UnrealEditor-Cmd.exe <progetto> -run=pythonscript -script=<...>/Tools/build_smoke_material.py
# Ogni sbuffo e' una nuvola vera: lo sguardo attraversa una palla di fumo a cavolfiore (cinque ottave di rumore), si ferma a caso dove e'
# fitta (fotogramma dopo fotogramma il motore ne fa la media: bordi morbidi, niente lastre, niente ordine fra gli sbuffi), prende la luce
# vera e il sole ci fa ombra dentro. Il fuoco parte dal cuore e si spegne verso fuori. Vicino agli occhi si dirada: niente schermo nero.
# Dati per sbuffo (Terra/EyeTerraFX.cpp): 0,1,2 = colore; 3 = calore (0..64, parte intera) + quanto e' fitto (0..0,98, i decimali).
# Lo sbuffo dev'essere un cubo dritto (stessa misura sui tre lati, senza giri): se ne occupa AEyeTerraFX::Spawn.
import unreal

lib, eal, MP = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
PATH = "/Game/Materials/M_TerraSmoke"

NUVOLA = """
Colore = 0; Luce = 0; Dentro = 0;
struct Fumo
{
    float3 seme; float soglia;
    // il rumore a cavolfiore: gonfio in fuori, solchi stretti fra un bozzo e l'altro
    float onda(float3 k, int ott)
    {
        float f = 0, a = 0.5;
        k += 0.45 * sin(k.yzx * 1.7);
        for (int o = 0; o < ott; ++o)
        {
            f += a * (abs(dot(sin(k), cos(k.yzx))) * 0.95 - 0.55);
            k = float3(k.y * 0.80 + k.z * 0.60, k.z * 0.80 - k.y * 0.60, k.x) * 2.13 + 1.7; a *= 0.56;
        }
        return f;
    }
    float denso(float3 q, int ott) { // storta e sfilacciata: mai la sagoma di una palla (verso il bordo della sfera la densita' muore da sola)
        float r = length(q), storta = length((q + 0.24 * sin(q.yzx * 2.6 + seme.zxy)) * (1.0 + 0.22 * sin(seme.yzx * 3.1)));
        return 0.76 - storta - soglia + 0.95 * onda(q * 2.1 + seme, ott) - 2.2 * max(0.0, r - 0.74); }
} F;
float lp = max(length(ddx(L)) + length(ddy(L)), 1e-6), S = (length(ddx(P)) + length(ddy(P))) / lp;   // quanti cm e' un cm della forma
float dist = length(P); float3 v = P / max(dist, 1e-3);
float raggio = S * 50.0, vis = raggio / max(dist, 1.0);
float fitto = frac(A), caldo = floor(A) / 64.0;
F.soglia = lerp(0.70, 0.02, smoothstep(0.0, 0.46, fitto));
F.seme = float3(RND * 57.0, RND * 91.0, RND * 23.0 - T * 0.30);
float3 p = L / 50.0;
float b = dot(p, v), h = b * b - dot(p, p) + 1.0;
if (h <= 0) { return 0; }
h = sqrt(h);
float t0 = max(0.0, -b - h), t1 = -b + h;
if (t1 <= t0) { return 0; }
int passi = vis > 0.12 ? 20 : (vis > 0.05 ? 14 : 9), ott = vis > 0.12 ? 5 : (vis > 0.04 ? 4 : 3);
float ds = (t1 - t0) / passi;
float grana = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
// la sorte sta stretta attorno alla meta': resta un velo morbido sul bordo, ma non si vedono piu' i puntini
float sorte = lerp(0.5, grana, vis > 0.05 ? 0.62 : 0.40), primo = -1.0;
float t = t0 + ds * frac(grana * 7.31), passa = 1.0, preso = 0, d = 0;
float forza = lerp(5.0, 15.0, saturate(fitto * 1.8)) + caldo * 16.0;
[loop] for (int i = 0; i < passi; ++i)
{
    d = F.denso(p + v * t, ott);
    if (d > 0)
    {
        if (primo < 0) { primo = t - ds * frac(grana * 7.31); }
        passa *= exp(-min(d * 4.0, 1.0) * forza * ds * smoothstep(180.0, 1250.0, dist + t * raggio));
        if (1.0 - passa > sorte) { preso = 1; break; }
    }
    t += ds;
}
if (preso < 0.5) { return 0; }
float3 q = p + v * t;
// la forma: da che parte finisce il fumo
float e = 0.09; int o2 = min(ott, 4);
float d0 = F.denso(q, o2);
float3 g = float3(F.denso(q + float3(e, 0, 0), o2), F.denso(q + float3(0, e, 0), o2), F.denso(q + float3(0, 0, e), o2)) - d0;
float3 nn = normalize(normalize(-g + 1e-4) + 0.55 * normalize(q + 1e-3) - v * 0.25);
// il sole dentro la nuvola
float om = 0;
if (SOLE.w > 0.01) { [loop] for (int j = 1; j < 5; ++j) { om += saturate(F.denso(q + SOLE.xyz * j * 0.15, 3) * 3.0); } }
float solco = smoothstep(-0.05, 0.30, d0 + 0.10), ombra = exp(-om * 0.62);
float3 polv = C / (1.0 + 0.75 * max(C.r, max(C.g, C.b)));   // la polvere del marmo non e' bianca come il marmo: al sole diventava una macchia di panna
Colore = max(polv, float3(0.150, 0.141, 0.132)) * lerp(0.62, 1.10, saturate(q.z * 0.5 + 0.5)) * lerp(1.0, ombra, 0.75 * SOLE.w) * lerp(1.12, 0.80, solco);
// il fuoco: il cuore bianco e giallo, attorno arancio e rosso, le lingue si spengono verso fuori
float lingue = F.onda(q * 3.4 + F.seme * 1.7 + float3(0, 0, -T * 1.6), 4);
float kx = caldo * (1.10 - 0.55 * length(q) + 1.75 * lingue + 0.5 * saturate(d0 * 2.0)) - (1.0 - caldo) * 0.32;
float k = lerp(saturate(kx), saturate(kx * 0.62), 0.8 * smoothstep(0.35, 0.8, caldo));   // nel pieno della vampata restano le lingue: era una macchia tutta uguale
k *= step(0.004, caldo);
float3 fuoco = lerp(float3(0.62, 0.030, 0.003), float3(1.0, 0.20, 0.014), smoothstep(0.08, 0.45, k)); fuoco = lerp(fuoco, float3(1.0, 0.42, 0.060), smoothstep(0.50, 1.0, k));
// quanto e' forte: mai oltre quello che l'occhio della camera regge (View.PreExposure), senno' l'arancio diventava bianco panna
Luce = fuoco * k * k * min(lerp(1.5, 3.8, smoothstep(700.0, 3000.0, dist)), lerp(1.6, 3.2, smoothstep(700.0, 3000.0, dist)) / max(View.PreExposure, 0.05)) + Colore * 0.15 * (0.55 + 0.45 * SOLE.w) * (1.0 - k); Colore *= 1.0 - 0.94 * smoothstep(0.02, 0.42, k);   // un filo di cielo: all'ombra non diventa nero
Dentro = max(primo < 0 ? t : primo, 0.0) * raggio;   // la profondita' non balla da un fotogramma all'altro: cosi' il motore fa la media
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

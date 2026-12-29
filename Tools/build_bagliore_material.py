# EYE IN THE SKY - (Claude di Manu) I COLPI E LE SCINTILLE CHE BRILLANO: /Game/Materials/M_TerraBagliore.
#   UnrealEditor-Cmd.exe <progetto> -run=pythonscript -script=<...>/Tools/build_bagliore_material.py
# Prima un tracciante era una scatola piena e bianca. Qui la scatola e' solo il posto dove disegnare: dentro si calcola quanto passa vicino lo
# sguardo al filo di luce, e si fa un cuore rovente sottile con attorno l'alone del suo colore. Nessuno spigolo, da nessuna parte lo si guardi;
# lontano il filo non scende mai sotto un pixel (niente tremolio) e di giorno come di notte e' forte uguale per l'occhio.
# La scatola (Terra/EyeTerraFX.cpp, AEyeTerraFX::Halo) e' larga GONFIA volte il colpo. Il filo corre sull'asse piu' lungo; il davanti e' +X.
# Dati per pezzo: 0,1,2 = colore; 3 = quanto e' acceso; 4 = coda (0 raggio intero, 1 si spegne e si assottiglia dietro).
import unreal

lib, eal, MP = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
PATH = "/Game/Materials/M_TerraBagliore"

FILO = """
const float GONFIA = 6.0;
float3 X = AX * 50.0, Y = AY * 50.0, Z = AZ * 50.0;               // mezzi lati della scatola, nel mondo
float3 c = P - (X * L.x + Y * L.y + Z * L.z) / 50.0;               // il centro (rispetto agli occhi)
float lx = length(X), ly = length(Y), lz = length(Z);
float3 asse = X; float H = lx, B = 0.5 * (ly + lz);
if (ly > H * 1.02) { asse = Y; H = ly; B = 0.5 * (lx + lz); }
if (lz > H * 1.02) { asse = Z; H = lz; B = 0.5 * (lx + ly); }
if (H < 0.001) { return 0; }
float3 u = asse / H, v = normalize(P);
float W = B / GONFIA, Hs = max(H - B, 0.0);
// il punto del filo piu' vicino allo sguardo
float b = dot(u, v), d0 = dot(u, c), e = dot(v, c);
float s = clamp((b * e - d0) / max(1.0 - b * b, 1e-4), -Hs, Hs), t = max(e + s * b, 0.0);
float dist = length(v * t - c - u * s);
float q = Hs > 0.01 ? s / Hs * 0.5 + 0.5 : 1.0;                    // 0 la coda, 1 la testa
float giu = lerp(1.0, q * q, CODA), filo = W * lerp(1.0, lerp(0.35, 1.0, q), CODA);
float px = t * 2.0 * View.ViewSizeAndInvSize.z / max(View.ViewToClip[0][0], 0.01), largo = max(filo, px * 0.75);
giu *= pow(filo / largo, 0.55);                                    // piu' sottile di un pixel: si spegne invece di sparire
float r = dist / largo, a = saturate(dist / B);
float cuore = exp(-r * r * 1.1), alone = pow(1.0 - a, 2.6) / (1.0 + 0.55 * r);
// una vampata tonda non e' una palla liscia: raggi storti, diversi per ognuna
if (Hs < B * 0.35)
{
    float3 lato = v * t - c - u * s; float an = atan2(dot(lato, normalize(View.ViewUp)), dot(lato, normalize(View.ViewRight)));
    float raggi = pow(abs(sin(an * 2.0 + SEME * 41.0) * sin(an * 3.0 + SEME * 17.0)) * 0.7 + 0.3 * abs(sin(an * 7.0 + SEME * 73.0)), 0.7);
    alone *= lerp(1.0, 0.35 + 1.25 * raggi, smoothstep(0.03, 0.30, a));
}
// la luce dietro un muro o sotto terra sfuma, non si taglia
float zf = t * dot(v, normalize(View.ViewForward)); alone *= saturate((SZ - zf) / max(B, 1.0) + 1.0);
float alto = max(C.r, max(C.g, max(C.b, 0.001)));
float3 puro = C / alto, tinta = pow(puro, 1.5);
float occhio = 1.0 / max(View.PreExposure, 0.05);                  // quello che la camera regge adesso
float3 dentro = lerp(puro, float3(1.0, 1.0, 1.0), 0.45 * exp(-r * r * 3.5));   // bianco solo il filo in mezzo, subito fuori c'e' gia' il colore
return giu * (dentro * cuore * min(E * 0.5, 3.4 * occhio) + tinta * alone * min(E * 0.16, 1.35 * occhio));"""

if eal.does_asset_exist(PATH):
    m = eal.load_asset(PATH); lib.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_TerraBagliore", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
m.set_editor_property("used_with_instanced_static_meshes", True)
y = [0]


def n(cls, **k):
    e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -900, y[0]); y[0] += 130
    for a, v in k.items(): e.set_editor_property(a, v)
    return e


def coll(a, o, b, i): assert lib.connect_material_expressions(a, o, b, i), (o, i)


def cus(code, **ins):
    c = n("Custom", output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3); I = []
    for k in ins:
        i = unreal.CustomInput(); i.set_editor_property("input_name", k); I.append(i)
    c.set_editor_property("inputs", I); c.set_editor_property("code", code)
    for k, e in ins.items(): coll(e, "", c, k)
    return c


dati = [n("PerInstanceCustomData", data_index=i, const_default_value=0.0) for i in range(5)]
colore = cus("return float3(R, G, B);", R=dati[0], G=dati[1], B=dati[2])
locale = n("VertexInterpolator"); coll(n("PreSkinnedPosition"), "", locale, "")
pos = n("WorldPosition"); pos.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
assi = {}
for k, v in (("AX", (1, 0, 0)), ("AY", (0, 1, 0)), ("AZ", (0, 0, 1))):
    t = n("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    coll(n("Constant3Vector", constant=unreal.LinearColor(v[0], v[1], v[2], 0)), "", t, ""); assi[k] = t
f = cus(FILO, P=pos, L=locale, C=colore, E=dati[3], CODA=dati[4], SZ=n("SceneDepth"), SEME=n("PerInstanceRandom"), **assi)
assert lib.connect_material_property(f, "", MP.MP_EMISSIVE_COLOR)
lib.recompile_material(m); eal.save_asset(PATH, False)
unreal.log_warning("BAGLIORE: M_TerraBagliore pronto")

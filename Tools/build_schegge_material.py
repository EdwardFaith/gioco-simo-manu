# EYE IN THE SKY - (Claude di Manu) M_TerraScheggia: di che cosa sono fatti i pezzi che saltano (cubi, schegge, bossoli).
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_schegge_material.py" -unattended -nop4
#
# Il colore e l'accensione arrivano dai quattro numeri dell'istanza (AEyeTerraFX::SpawnIn: rosso, verde, blu, luce). Sopra ci sono la grana
# della pietra, le crepe scure, gli spigoli consumati piu' chiari e il rilievo. Ogni pezzo e' diverso (numero a caso dell'istanza).
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty
PATH = "/Game/Materials/M_TerraScheggia"

RUMORE = """
struct FN { float H(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return frac((p.x + p.y) * p.z); }
 float N(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3.0 - 2.0 * f);
  return lerp(lerp(lerp(H(i), H(i + float3(1,0,0)), f.x), lerp(H(i + float3(0,1,0)), H(i + float3(1,1,0)), f.x), f.y),
              lerp(lerp(H(i + float3(0,0,1)), H(i + float3(1,0,1)), f.x), lerp(H(i + float3(0,1,1)), H(i + float3(1,1,1)), f.x), f.y), f.z); } } F;
float3 p = L / 100.0 * 3.1 + R * 61.0;
float n1 = F.N(p), n2 = F.N(p * 2.7 + 5.0), n3 = F.N(p * 7.9 + 11.0), n4 = F.N(p * 21.0 + 3.0);
float crepa = 1.0 - smoothstep(0.0, 0.055, abs(F.N(p * 0.9 + n2 * 0.55 + 17.0) - 0.5));
float alto = n1 * 0.45 + n2 * 0.28 + n3 * 0.17 + n4 * 0.10 - crepa * 0.30;
"""
COLORE = RUMORE + """
float3 q = abs(L) / 50.0; float bordo = smoothstep(1.55, 1.95, q.x + q.y + q.z - min(q.x, min(q.y, q.z)));
float3 c = C * lerp(0.52, 1.30, saturate(alto * 1.35 - 0.10)) * lerp(1.0, 0.42, crepa);
c = lerp(c, c * 1.55 + 0.012, bordo * (0.35 + 0.65 * n3));
return lerp(c, dot(c, float3(0.3, 0.59, 0.11)).xxx, 0.22 * n1);"""
NORMALE = RUMORE + """
float3 dx = ddx(P), dy = ddy(P), r1 = cross(dy, VN), r2 = cross(VN, dx); float det = dot(dx, r1), sg = det < 0 ? -1.0 : 1.0;
float amp = 5.5 * saturate(1.6 - length(dx) * 0.9);
return normalize(abs(det) * VN - sg * amp * (ddx(alto) * r1 + ddy(alto) * r2) + VN * 1e-6);"""

if eal.does_asset_exist(PATH):
    m = eal.load_asset(PATH); lib.delete_all_material_expressions(m)
else:
    m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_TerraScheggia", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("used_with_instanced_static_meshes", True)
m.set_editor_property("tangent_space_normal", False)
y = [0]


def n(cls, **k):
    e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -900, y[0]); y[0] += 120
    for a, v in k.items(): e.set_editor_property(a, v)
    return e


def cus(desc, code, **ins):
    c = n("Custom", description=desc, code=code, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3); L = []
    for k in ins: i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
    c.set_editor_property("inputs", L)
    for k, e in ins.items(): assert lib.connect_material_expressions(e, "", c, k), k
    return c


dato = [n("PerInstanceCustomData", data_index=i) for i in range(4)]
rgb = cus("Dati", "return float3(A, B, D);", A=dato[0], B=dato[1], D=dato[2])
loc, caso = n("LocalPosition"), n("PerInstanceRandom")
col = cus("Scheggia", COLORE, C=rgb, L=loc, R=caso)
nor = cus("SchegliaNormale", NORMALE, L=loc, R=caso, P=n("WorldPosition"), VN=n("VertexNormalWS"))
luce = n("Multiply"); lib.connect_material_expressions(rgb, "", luce, "A"); lib.connect_material_expressions(dato[3], "", luce, "B")
ruv, spe = n("Constant", r=0.82), n("Constant", r=0.32)
for e, p in ((col, MP.MP_BASE_COLOR), (nor, MP.MP_NORMAL), (luce, MP.MP_EMISSIVE_COLOR), (ruv, MP.MP_ROUGHNESS), (spe, MP.MP_SPECULAR)):
    assert lib.connect_material_property(e, "", p), p
lib.recompile_material(m); eal.save_asset(PATH, False)
unreal.log_warning("SCHEGGE: M_TerraScheggia pronto")

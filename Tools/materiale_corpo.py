# EYE IN THE SKY - (Claude di Manu) M_Corpo: di cosa sono fatti soldati, armi, mezzi e navi (Tools/import_cubetti.py lo rifa').
#
# Dati nei punti: colore = radice del colore, alfa = quanto brilla; UV0 = (ruvidezza, metallo); UV1.x = quanto prende la tinta;
# UV2 = il posto sulla faccia contato in cubetti (Tools/cubetti_blender.py). Dalla UV2 il materiale disegna ogni cubetto:
# lo spigolo smussato che prende la luce, un tono diverso ognuno, e IL CODICE che scende lungo le colonne (quanto: MPC_Planet "Codice").
# Dati per pezzo (tutti zero = com'e'): istanze (folla) PerInstanceCustomData 0..4, componenti normali CustomPrimitiveData 0..4:
#   0-2 la tinta (0,0,0 = nessuna), 3 quanto e' spento (caduti: anche il codice si ferma), 4 il lampo del colpo.
# Si curva col pianeta come gli altri (MPC_Planet "Curve").
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MAT = "/Game/Materials/M_Corpo"

DATI = """
bool ist = P0 >= -0.5;
float3 t = ist ? float3(P0, P1, P2) : float3(C0, C1, C2);
float spento = ist ? P3 : C3; float lampo = ist ? P4 : C4;
return float4(dot(t, 1) <= 0.0001 ? float3(1, 1, 1) : t, spento + 10.0 * min(lampo, 9.0));"""

# x: distanza dallo spigolo (0..1 = piatto), y: quanto si vedono i cubetti, z: il tono del cubetto, w: il codice
CUBO = """
float2 fw = abs(ddx(G)) + abs(ddy(G)); float w = max(fw.x, fw.y);
if (w < 1e-7) { return float4(1, 0, 0.5, 0); }
float k = 1.0 - smoothstep(0.16, 0.5, w);
float2 id = floor(U), f = frac(U); float2 d = min(f, 1.0 - f);
float e = smoothstep(0.0, 0.07 + w * 0.9, min(d.x, d.y));
#define H2(p) frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453)
float tono = H2(id + 3.0);
// IL CODICE: una pioggia di cubetti accesi per colonna; da vicino dentro ogni cubetto c'e' il segno
float c = H2(float2(id.x, 17.0) + RND * 9.0), lun = lerp(9.0, 26.0, H2(float2(id.x, 41.0)));
float ph = frac((id.y - T * lerp(3.0, 9.0, c)) / lun * -1.0 + c * 7.0); ph = 1.0 - ph;
float scia = pow(ph, 6.0) + 0.9 * smoothstep(0.94, 1.0, ph);
float viva = step(0.55, H2(float2(id.x, 73.0) + RND * 5.0));
float2 g = (f - 0.16) / 0.68 * float2(3.0, 4.0); float seg = 0.0;
if (all(g > 0.0) && g.x < 3.0 && g.y < 4.0) { seg = step(0.42, H2(floor(g) * 1.7 + id * 3.1 + floor(T * lerp(0.5, 3.0, tono)) * 0.37)); }
seg = lerp(seg, 0.55, smoothstep(0.05, 0.16, w));
return float4(e, k, tono, scia * viva * seg * k);"""

NORMALE = """
float2 fw = abs(ddx(U)) + abs(ddy(U)); float w = max(fw.x, fw.y);
float3 n = normalize(N);
if (w < 1e-7) { return n; }
float3 p1 = ddx(P), p2 = ddy(P); float2 u1 = ddx(U), u2 = ddy(U);
float3 a = cross(p2, n), b = cross(n, p1);
float s = dot(p1, a) < 0 ? -1.0 : 1.0;
float3 tx = (a * u1.x + b * u2.x) * s, ty = (a * u1.y + b * u2.y) * s;
float m = rsqrt(max(max(dot(tx, tx), dot(ty, ty)), 1e-12)); tx *= m; ty *= m;
bool li = LI > 0.5 && LI < 1.5, pi = LI > 1.5;   // lo stile (MPC_Planet "Liscio"): 0 ruvido, 1 levigato, 2 piatto
float2 f = frac(U); float r = li ? 0.16 : 0.11;
float2 v = (smoothstep(1.0 - r, 1.0, f) - smoothstep(1.0 - r, 1.0, 1.0 - f));
// ogni cubetto e' un filo storto: prende la luce a modo suo
float2 id = floor(U); float2 st = float2(frac(sin(dot(id, float2(127.1, 311.7))) * 43758.5453), frac(sin(dot(id, float2(269.5, 183.3))) * 43758.5453)) - 0.5;
return normalize(n + ((tx * v.x + ty * v.y) * (pi ? 0.0 : (li ? 0.26 : 0.75)) + (tx * st.x + ty * st.y) * (pi ? 0.0 : (li ? 0.015 : 0.15))) * (1.0 - smoothstep(0.10, 0.34, w)));"""

BASE = """
float3 c = VC.rgb * VC.rgb; float sp = saturate(D.w - floor(D.w / 10.0) * 10.0);
c *= lerp(float3(1, 1, 1), D.rgb, TM.x);
// un colore scurissimo si legge nero: si alza tutto insieme (la tinta resta quella), il nero vero resta nero
c *= clamp(0.13 / max(max(c.r, max(c.g, c.b)), 0.001), 1.0, 2.6);
c *= 1.0 - 0.75 * sp;
c *= lerp(1.0, (LI > 0.5 && LI < 1.5 ? 0.97 + 0.06 * Q.z : 0.88 + 0.24 * Q.z) * lerp(LI > 1.5 ? 1.0 : (LI > 0.5 ? 0.89 : 0.42), 1.0, Q.x), Q.y);
return saturate(c);"""

LUCE = """
float3 c = VC.rgb * VC.rgb; float sp = saturate(D.w - floor(D.w / 10.0) * 10.0); float la = floor(D.w / 10.0);
c *= lerp(float3(1, 1, 1), D.rgb, TM.x);
float3 v = c / max(max(c.r, max(c.g, c.b)), 1e-3);
float g = dot(v, 0.3333); v = saturate(lerp(g.xxx, v, 1.7));
float3 cod = (v * 0.35 + c * 1.6) * Q.w * COD * (1.0 - sp);
// le parti accese: ogni cubetto la sua luce, coi solchi bui; e una luce forte non diventa una macchia bianca (sopra 1 si comprime)
float3 E = c * VA * 14.0 * (1.0 - sp);
float forte = max(E.r, max(E.g, E.b));
E *= (forte > 1.0 ? (1.0 + 1.6 * (1.0 - exp(-(forte - 1.0) * 0.45))) / forte : 1.0);
return E * lerp(1.0, LI > 0.5 ? (0.88 + 0.14 * Q.z) * lerp(LI > 1.5 ? 1.0 : 0.80, 1.0, Q.x) : (0.62 + 0.45 * Q.z) * lerp(0.18, 1.05, Q.x), Q.y) + cod + float3(1.0, 0.35, 0.1) * la * 2.0;"""


def materiale():
    if eal.does_asset_exist(MAT):
        m = eal.load_asset(MAT); lib.delete_all_material_expressions(m)
    else:
        m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Corpo", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    for f in ("used_with_instanced_static_meshes", "used_with_static_lighting"):
        try: m.set_editor_property(f, True)
        except Exception: pass
    m.set_editor_property("tangent_space_normal", False)
    y = [0]
    def n(cls, **k):
        e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -1400, y[0]); y[0] += 120
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def cus(code, out, **ins):
        c = n("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out))
        L = []
        for k in ins:
            i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        c.set_editor_property("inputs", L)
        for k, (e, o) in ins.items(): assert lib.connect_material_expressions(e, o, c, k), k
        return c
    vc = n("VertexColor"); uv = [n("TextureCoordinate", coordinate_index=i) for i in range(3)]
    ins = {}
    for i in range(5):
        ins["P%d" % i] = (n("PerInstanceCustomData", data_index=i, const_default_value=(-1.0 if i == 0 else 0.0)), "")
        ins["C%d" % i] = (n("ScalarParameter", parameter_name="D%d" % i, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=i), "")
    d = (cus(DATI, 4, **ins), "")
    pos = n("WorldPosition"); pos.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    q = (cus(CUBO, 4, U=(uv[2], ""), G=(uv[2], ""), T=(n("Time"), ""), RND=(n("PerInstanceRandom"), "")), "")
    P = unreal.MaterialProperty
    stile = (n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Liscio"), "")
    base = cus(BASE, 3, VC=(vc, ""), D=d, TM=(uv[1], ""), Q=q, LI=stile)
    luce = cus(LUCE, 3, VC=(vc, ""), VA=(vc, "A"), D=d, TM=(uv[1], ""), Q=q, COD=(n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Codice"), ""), LI=stile)
    for e, p in ((base, P.MP_BASE_COLOR), (luce, P.MP_EMISSIVE_COLOR), (cus("return saturate(LI > 0.5 ? (LI > 1.5 ? max(U.x, 0.55) : max(U.x * 0.85, 0.36)) : U.x * lerp(1.0, lerp(0.66, 1.16, frac(Q.z * 7.31)), Q.y));", 1, U=(uv[0], ""), Q=q, LI=stile), P.MP_ROUGHNESS),
                 # (negli stili lisci meno metallo: una faccia di metallo piatta che non ha niente da riflettere e' nera)
                 (cus("return saturate(1.0 - U.y) * (LI > 1.5 ? 0.12 : (LI > 0.5 ? 0.6 : 1.0));", 1, U=(uv[0], ""), LI=stile), P.MP_METALLIC),
                 (cus(NORMALE, 3, U=(uv[2], ""), P=(pos, ""), N=(n("VertexNormalWS"), ""), LI=stile), P.MP_NORMAL)):
        assert lib.connect_material_property(e, "", p)
    # la curva del pianeta
    k = n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Curve")
    w = cus("float2 d = W.xy - C.xy; return float3(0, 0, -K * dot(d, d));", 3, W=(n("WorldPosition"), ""), C=(n("CameraPositionWS"), ""), K=(k, ""))
    lib.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m); eal.save_asset(MAT, False)
    unreal.log_warning("MODELLI: M_Corpo pronto")
    return m

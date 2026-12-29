# EYE IN THE SKY - (Claude delle costruzioni) M_Membrana: la pelle trasparente delle ali della nave Fnord (SM_IC_V_alav0m, alav1m).
# Scura e unta, con le cellette fra una nervatura e l'altra; controluce passa il verde, di taglio luccica. Si piega con la curva del pianeta.
#   UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4   (dopo aver importato i modelli)
import os, unreal
_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("\nm = M(")])
m = M("M_Membrana", unreal.BlendMode.BLEND_TRANSLUCENT, True, True)
m.m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
uv, n, v = m.n("TextureCoordinate"), m.n("VertexNormalWS"), m.n("CameraVectorWS")
c = m.cus(4, """
float2 p = float2(UV.x * 14.0, UV.y * 46.0);                    // le cellette: piu' lunghe che larghe
float2 i = floor(p), f = frac(p); float d1 = 9.0, d2 = 9.0; float caso = 0.0;
for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x)
{
	float2 g = float2(x, y), h = frac(sin(float2(dot(i + g, float2(127.1, 311.7)), dot(i + g, float2(269.5, 183.3)))) * 43758.5453);
	float d = length(g + 0.15 + 0.7 * h - f);
	if (d < d1) { d2 = d1; d1 = d; caso = h.x; } else if (d < d2) { d2 = d; }
}
float vena = 1.0 - smoothstep(0.02, 0.09, d2 - d1);
float mu = abs(dot(normalize(N), normalize(V)));
float taglio = pow(1.0 - mu, 2.5);
float3 col = lerp(float3(0.030, 0.050, 0.010), float3(0.075, 0.060, 0.016), caso);
col = lerp(col, float3(0.018, 0.013, 0.007), vena);
float op = saturate(0.34 + 0.16 * caso + 0.42 * vena + 0.35 * taglio);
op *= smoothstep(0.0, 0.03, UV.x) * smoothstep(1.0, 0.965, UV.x + 0.012 * sin(UV.y * 90.0));   // l'orlo sfrangiato
return float4(col, op);""", UV=uv, N=n, V=v)
k = m.n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Curve")
w = m.cus(3, "float2 d = W.xy - C.xy; return float3(0, 0, -K * dot(d, d));", W=m.n("WorldPosition"), C=m.n("CameraPositionWS"), K=k)
for s, o in (("return X.rgb;", P.MP_BASE_COLOR), ("return X.rgb * 0.25;", P.MP_EMISSIVE_COLOR)): lib.connect_material_property(m.cus(3, s, X=c), "", o)
lib.connect_material_property(m.cus(1, "return X.a;", X=c), "", P.MP_OPACITY)
lib.connect_material_property(m.cus(1, "return 0.28;", X=c), "", P.MP_ROUGHNESS)
lib.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
lib.recompile_material(m.m); eal.save_asset(DIR + "M_Membrana", False)
for a in ("SM_IC_V_alav0m", "SM_IC_V_alav1m"):
    sm = eal.load_asset("/Game/Modelli/" + a)
    if sm: sm.set_material(0, m.m); eal.save_asset("/Game/Modelli/" + a, False); unreal.log_warning("MEMBRANA: " + a)

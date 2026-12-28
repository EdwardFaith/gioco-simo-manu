# EYE IN THE SKY - (Claude di Manu) IL CIELO DI OGNI PIANETA E L'ACQUA VERA.
#
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_cielo_acqua.py" -unattended -nop4 -nullrhi
#
#  M_CieloPianeta  una volta attorno alla telecamera (Terra/EyeTerraSky.cpp): nuvole del pianeta, anelli, lune, aurore, nebulose.
#                  I numeri di ogni pianeta stanno in Terra/EyePlanetSky.cpp.
#  M_Acqua         il mare: acqua a strato singolo di Unreal (riflette, si vede il fondale, si scurisce scendendo), onde, schiuma a riva.
import os
import unreal

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("# ---------------------------------------------------------------- i pianeti")])
mpc = eal.load_asset(DIR + "MPC_Planet")

# ================================================================ IL CIELO
m = M("M_CieloPianeta", unreal.BlendMode.BLEND_ALPHA_COMPOSITE, True)
m.m.set_editor_property("disable_depth_test", False)
NZ = NOISE.replace("EyeN e;", "").rstrip().rstrip(";").rstrip("}") + """
 // una luna: q = dove si guarda sul suo disco, tipo 0 roccia, 1 fasce di gas, 2 crosta con la lava, 3 spezzata
 float4 luna(float3 d, float4 dove, float4 col, float3 sole, float t)
 {
  if (dove.w <= 0.0) return 0;
  float3 m = normalize(dove.xyz), a = normalize(cross(float3(0, 0, 1), m)), b = cross(m, a);
  if (dot(d, m) < 0.2) return 0;
  float2 q = float2(dot(d, a), dot(d, b)) / dove.w; float r2 = dot(q, q); float tipo = floor(col.a + 0.5);
  float4 o = 0;
  float px = max(length(fwidth(q)), 0.002);
  if (tipo == 3.0 && r2 < 9.0)
  {
   // i pezzi: una scia che si allontana dalla parte rotta
   float2 u = float2(dot(q, float2(0.8, 0.6)), dot(q, float2(-0.6, 0.8)));
   if (u.x > 0.35 && u.x < 2.8)
   {
    float2 g = u * 5.0, id = floor(g), f = frac(g) - 0.5; float k = h(float3(id, 3.0)), k2 = h(float3(id, 8.0)); float w = saturate(1.0 - u.x / 2.8);
    if (k < 0.75 * w && abs(u.y) < 0.95 * w + 0.12) { float2 p = f - (float2(k2, k * 7.0 - floor(k * 7.0)) - 0.5) * 0.4; float R = 0.10 + 0.26 * k2 * w; float s = smoothstep(R, R - px * 5.0, length(p) + 0.09 * n(float3(g * 3.0, 1.0)));
     o = float4(col.rgb * (0.35 + 0.65 * saturate(dot(normalize(float3(p, 0.2)), float3(dot(sole, a), dot(sole, b), 0.6)))), 1.0) * s; }
   }
  }
  if (r2 >= 1.0) return o;
  float z = sqrt(1.0 - r2); float3 N = a * q.x + b * q.y - m * z; float3 P = float3(q, z);
  float l = saturate(dot(N, sole) * 1.15 + 0.06), orlo = smoothstep(1.0, 1.0 - px * 2.5, sqrt(r2));
  float3 c = col.rgb;
  if (tipo == 1.0) { float y = q.y * 0.94 + q.x * 0.34; float b1 = fbm(float3(y * 7.0 + 0.5 * fbm(P * 3.0, 3), 1.7, 0.3), 4); c *= 0.45 + 1.1 * b1; c = lerp(c, c.brg * 0.8 + 0.2 * c, 0.25 * n(float3(y * 11.0, 4.0, 2.0))); }
  else { float f = fbm(P * 2.3 + dove.w * 40.0, 5), k = rid(P * 5.0 + 9.0, 4); c *= 0.42 + 0.75 * f + 0.25 * k; float cr = n(P * 6.0 + 3.0); c *= 1.0 - 0.35 * smoothstep(0.62, 0.75, cr) + 0.2 * smoothstep(0.55, 0.62, cr) * (1.0 - smoothstep(0.62, 0.66, cr)); }
  float3 e = c * l;
  if (tipo == 2.0) { float k = pow(rid(P * 3.0 + 2.0, 4), 5.0); e = c * 0.35 * l + float3(1.0, 0.28, 0.05) * k * 3.0; l = max(l, saturate(k * 2.0)); }
  float vivo = 1.0;
  if (tipo == 3.0) { float taglio = dot(q, float2(0.8, 0.6)) + 0.55 * (fbm(P * 3.5 + 5.0, 4) - 0.5); vivo = smoothstep(0.32 + px * 2.0, 0.32, taglio); e *= 1.0 - 0.55 * smoothstep(0.10, 0.32, taglio); }
  return lerp(o, float4(e, saturate(l * 3.0)), orlo * vivo);
 }
};
EyeN e;
"""
c = m.cus(4, NZ + """
float3 d = normalize(D), s = normalize(SOLE.xyz); float day = SOLE.w, alto = d.z;
float bordo = smoothstep(-0.02, 0.16, alto);
if (bordo <= 0.0 || FORZA <= 0.001) return 0;
float3 add = 0;
// nebulose e stelle: di notte sempre, di giorno dove l'aria e' sottile
float buio = saturate(1.0 - day + STELLE.w);
if (buio > 0.01)
{
 float neb = pow(saturate(e.fbm(d * 2.6 + 4.0, 5) * 1.25 - 0.32), 1.6), vene = e.rid(d * 4.0 + 1.0, 4);
 add += STELLE.rgb * neb * (0.4 + 1.1 * vene) * buio;
 for (int i = 0; i < 2; ++i) { float3 g = d * (i ? 210.0 : 120.0), id = floor(g); float k = e.h(id + i * 17.0); float3 f = frac(g) - 0.5; float v = smoothstep(0.30, 0.02, length(f)) * step(i ? 0.985 : 0.975, k); add += v * (0.6 + 0.4 * sin(T * (1.0 + 3.0 * k) + k * 90.0)) * lerp(float3(1, 0.8, 0.6), float3(0.7, 0.85, 1), frac(k * 91.0)) * buio * 1.5; }
}
// gli anelli del pianeta visti dal suolo: un arco da un orizzonte all'altro
if (ANELLO.w > 0.0)
{
 float3 an = normalize(ANELLO.xyz); float u = (dot(d, an) - 0.10) / ANELLOC.w;
 if (abs(u) < 1.0)
 {
  float x = u * 0.5 + 0.5; float f = 0.35 + 0.65 * e.fbm(float3(x * 26.0, 0.5, 0.5), 4); f *= smoothstep(0.0, 0.06, x) * smoothstep(1.0, 0.9, x) * (1.0 - 0.9 * smoothstep(0.018, 0.008, abs(x - 0.62))) * (1.0 - 0.6 * smoothstep(0.03, 0.01, abs(x - 0.28)));
  float gr = 0.8 + 0.4 * e.n(d * 260.0); float om = 0.35 + 0.65 * smoothstep(-0.75, 0.1, dot(normalize(d.xy + 1e-4), normalize(s.xy + 1e-4)));
  add += ANELLOC.rgb * f * gr * om * ANELLO.w * lerp(1.0, 0.6, day);
 }
}
float4 la = e.luna(d, LUNAA, LUNAAC, s, T), lb = e.luna(d, LUNAB, LUNABC, s, T);
add = lerp(add, 0, max(la.a, lb.a)) + (la.rgb * la.a + lb.rgb * lb.a) * lerp(1.1, 0.75, day);
// le aurore: tende che ondeggiano
if (AURORA.w > 0.0)
{
 float3 au = 0; float2 b = d.xy / (alto + 0.22);
 for (int i = 0; i < 9; ++i)
 {
  float q = 1.0 + i * 0.09; float2 p = b * q * 1.5; float w = e.n(float3(p * 0.7, T * 0.025)) * 2.4;
  float r = 1.0 - abs(2.0 * e.n(float3(p.x * 0.55 + w, p.y * 1.7 - w * 0.6, T * 0.05)) - 1.0);
  float ra = 0.55 + 0.45 * e.n(float3(p * 9.0, T * 0.4));
  au += pow(r, 16.0) * ra * lerp(AURORA.rgb, AURORB.rgb, i / 8.0) * (1.0 - i / 10.0);
 }
 add += au * AURORA.w * lerp(1.0, 0.3, day) * smoothstep(0.03, 0.3, alto);
}
// le nuvole: due strati, tirate dal vento come sul loro pianeta
float a = 0; float3 col = 0;
if (NUBI.x > 0.0)
{
 float2 w = d.xy / (alto + 0.13); float2 dir = float2(0.94, 0.34); float2 p = float2(dot(w, dir) * NUBI.y, dot(w, float2(-dir.y, dir.x)) * NUBI.z); p += float2(T * 0.004 * NUBI.w, 0);
 float2 q = float2(e.fbm(float3(p * 0.8, T * 0.004), 3), e.fbm(float3(p * 0.8 + 7.0, T * 0.004), 3)) - 0.5;
 float f = e.fbm(float3(p + q * 1.7, T * 0.006), 6);
 float2 ls = normalize(s.xy + 1e-4) * 0.16; float f2 = e.fbm(float3(p + q * 1.7 + float2(dot(ls, dir) * NUBI.y, dot(ls, float2(-dir.y, dir.x)) * NUBI.z), T * 0.006), 4);
 float cov = lerp(0.68, 0.26, NUBI.x); a = smoothstep(cov, cov + 0.24, f);
 float spesso = smoothstep(cov + 0.02, cov + 0.4, f), luce = saturate(0.62 + (f - f2) * 3.6);
 float vicino = pow(saturate(dot(d, s)), 5.0);
 col = lerp(NUBEB.rgb, NUBEA.rgb, saturate(luce * (1.15 - 0.75 * spesso)));
 col += NUBEA.rgb * vicino * (1.0 - spesso) * 1.4;                                  // il bordo che brucia vicino all'Occhio
 float ci = pow(e.fbm(float3(p.x * 0.5 + 3.0, p.y * 2.6, 2.0 + T * 0.002), 5), 2.4) * NUBEA.a; col = lerp(NUBEA.rgb, col, a / max(a + ci, 1e-3)); a = saturate(a * NUBEB.a + ci * (1.0 - a));
}
a *= bordo;
return float4((add * bordo * (1.0 - a) + col * a) * FORZA, a * FORZA);
""", D=m.rel(), SOLE=m.vec("Sole", (0.3, 0.5, 0.4, 1)), STELLE=m.vec("Stelle", (0.2, 0.2, 0.4, 0)), ANELLO=m.vec("Anello", (0.5, 0.2, 0.8, 0)), ANELLOC=m.vec("AnelloColore", (1, 0.9, 0.7, 0.14)),
    LUNAA=m.vec("LunaA", (0.5, 0.5, 0.4, 0)), LUNAAC=m.vec("LunaAColore", (1, 1, 1, 0)), LUNAB=m.vec("LunaB", (0.5, 0.5, 0.4, 0)), LUNABC=m.vec("LunaBColore", (1, 1, 1, 0)),
    AURORA=m.vec("Aurora", (0.1, 1, 0.5, 0)), AURORB=m.vec("AuroraB", (0.6, 0.2, 1, 0)), NUBI=m.vec("Nubi", (0.4, 1, 1, 1)), NUBEA=m.vec("NubeChiara", (1, 1, 1, 0.3)), NUBEB=m.vec("NubeScura", (0.4, 0.45, 0.5, 1)),
    FORZA=m.num("Forza", 1.0), T=m.n("Time"))
m.out(m.mask(c, "rgb"), P.MP_EMISSIVE_COLOR); m.out(m.mask(c, "a"), P.MP_OPACITY)
m.fine()

# ================================================================ L'ACQUA
m = M("M_Acqua", lit=True)
m.m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
wp = m.n("WorldPosition"); wn = m.n("WorldPosition"); wn.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
cam = m.n("CameraPositionWS"); t = m.n("Time"); onda = m.num("Onda", 1.0)
ONDE = """
struct Mare {
 // onde lunghe che si incrociano: altezza (z) e pendenza (xy)
 float3 lunghe(float2 p, float t) { float3 o = 0; float a = 5.2, k = 0.0042, g = 0.4;
  for (int i = 0; i < 5; ++i) { float2 d = float2(cos(g), sin(g)); float f = dot(d, p) * k + t * sqrt(k * 981.0) * 0.55 + i * 1.7; float s = sin(f), e = exp(s - 1.0); o.z += a * (e * 2.0 - 0.9); o.xy += d * a * k * 2.0 * e * cos(f); a *= 0.62; k *= 1.72; g += 2.13; }
  return o; }
 float h(float2 p) { p = frac(p * float2(0.1031, 0.1130)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x * 7.13); }
 float n(float2 x) { float2 i = floor(x), f = frac(x); f = f * f * (3.0 - 2.0 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1.0), f.x), f.y); }
 // le increspature: rumore a pendenze, girato di traverso. Quello semplice lasciava sull'acqua righe diritte come una griglia
 float2 d2(float2 i) { float a = h(i + 17.0) * 6.28318; return float2(cos(a), sin(a)); }
 float gn(float2 x) { float2 i = floor(x), f = frac(x), u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
  return lerp(lerp(dot(d2(i), f), dot(d2(i + float2(1, 0)), f - float2(1, 0)), u.x), lerp(dot(d2(i + float2(0, 1)), f - float2(0, 1)), dot(d2(i + 1.0), f - 1.0), u.x), u.y); }
 float2 gr(float2 p) { const float e = 0.1; float2 q = float2(p.x * 0.8 - p.y * 0.6, p.x * 0.6 + p.y * 0.8); float a = gn(q);
  float2 g = float2(gn(q + float2(e, 0)) - a, gn(q + float2(0, e)) - a) / e; return 0.9 * float2(g.x * 0.8 + g.y * 0.6, g.y * 0.8 - g.x * 0.6); }
};
Mare w;
"""
off = m.cus(3, ONDE + """
float2 r = WP.xy - CAM.xy; float v = saturate(1.0 - length(r) / 26000.0);
return float3(0, 0, w.lunghe(fmod(WP.xy, 400000.0), T).z * ONDA * v - CURVA * dot(r, r));
""", WP=wn, CAM=cam, T=t, ONDA=onda, CURVA=m.n("CollectionParameter", collection=mpc, parameter_name="Curve"))
m.out(off, P.MP_WORLD_POSITION_OFFSET)
nor = m.cus(3, ONDE + """
float2 p = fmod(WP.xy, 400000.0); float L = length(WP - CAM), vic = saturate(1.0 - L / 9000.0), med = saturate(1.0 - L / 30000.0);
float2 g = w.lunghe(p, T).xy * ONDA * (0.35 + 0.65 * med);
g += (w.gr(p / 210.0 + float2(T * 0.42, T * 0.16)) + w.gr(p.yx / 150.0 - float2(T * 0.30, T * 0.37))) * 0.085 * (0.3 + 0.7 * med);
g += (w.gr(p / 46.0 + float2(-T * 0.9, T * 0.55)) + w.gr(p.yx / 31.0 + float2(T * 0.8, T * 1.1))) * 0.075 * vic;
return normalize(float3(-g, 1.0));
""", WP=wp, CAM=cam, T=t, ONDA=onda)
m.out(nor, P.MP_NORMAL); m.m.set_editor_property("tangent_space_normal", False)
sd = m.n("SceneDepthWithoutWater"); pd = m.n("PixelDepth")
schiuma = m.cus(1, ONDE + """
float2 p = fmod(WP.xy, 400000.0); float3 v = normalize(WP - CAM); float fondo = max(SD - PD, 0.0) * abs(v.z);       // quanta acqua c'e' sotto
float bolle = w.n(p / 26.0 + float2(T * 0.5, 0)) * 0.55 + w.n(p / 9.0 - float2(0, T * 0.9)) * 0.45, chiazze = w.n(p / 330.0 + 4.0);
float riva = saturate(1.0 - fondo / 85.0), riga = saturate(sin(fondo * 0.075 - T * 1.5 + chiazze * 5.0)); 
float s = smoothstep(0.52, 0.80, bolle + riva * 0.55 * (0.4 + 0.6 * riga)) * riva;
float cresta = smoothstep(4.6, 8.5, w.lunghe(p, T).z + (chiazze - 0.5) * 5.0) * smoothstep(0.5, 0.8, bolle) * SCH;
return saturate(max(s, cresta) * saturate(1.3 - length(WP - CAM) / 14000.0));
""", WP=wp, CAM=cam, T=t, SD=sd, PD=pd, SCH=m.num("Schiuma", 0.35))
colS = m.vec("SchiumaColore", (0.75, 0.8, 0.8, 1))
m.out(m.cus(3, "return C.rgb * F;", C=colS, F=schiuma), P.MP_BASE_COLOR)
m.out(m.cus(1, "return F * 0.85;", F=schiuma), P.MP_OPACITY)
m.out(m.cus(1, "return lerp(lerp(0.05, 0.16, saturate(length(WP - CAM) / 16000.0)), 0.75, F);", F=schiuma, WP=wp, CAM=cam), P.MP_ROUGHNESS)
m.out(m.n("Constant", r=0.0), P.MP_METALLIC); m.out(m.n("Constant", r=0.255), P.MP_SPECULAR)
# la lava di Brace e le alghe che brillano: vene di luce sotto il pelo dell'acqua
m.out(m.cus(3, ONDE + """
if (LUCE.a <= 0.0) return 0; float2 p = fmod(WP.xy, 400000.0) / 420.0; float2 q = p + 0.7 * float2(w.n(p * 1.3 + T * 0.05), w.n(p * 1.3 + 9.0 - T * 0.04));
float r = 1.0 - abs(2.0 * w.n(q * 1.6) - 1.0), r2 = 1.0 - abs(2.0 * w.n(q * 4.3 + 3.0) - 1.0); float k = pow(r, 9.0) + 0.5 * pow(r2, 11.0) * r;
return LUCE.rgb * k * LUCE.a * (1.0 - F);
""", WP=wp, T=t, LUCE=m.vec("Vene", (1, 0.3, 0.05, 0)), F=schiuma), P.MP_EMISSIVE_COLOR)
o = m.n("SingleLayerWaterMaterialOutput"); nomi = [str(x) for x in lib.get_material_expression_input_names(o)]; unreal.log_warning("ACQUA ingressi: %s" % nomi)
caust = m.cus(3, ONDE + """
float2 p = fmod((WP + normalize(WP - CAM) * max(SD - PD, 0.0)).xy, 400000.0) / 130.0; float2 q = p + 0.6 * float2(w.n(p + T * 0.35), w.n(p + 5.0 - T * 0.3));
float a = pow(1.0 - abs(2.0 * w.n(q * 1.4 + T * 0.12) - 1.0), 6.0) + pow(1.0 - abs(2.0 * w.n(q.yx * 1.7 - T * 0.15) - 1.0), 6.0);
return 0.85 + 0.9 * a * saturate(1.0 - length(WP - CAM) / 6000.0);
""", WP=wp, CAM=cam, SD=sd, PD=pd, T=t)
unocm = lambda e: m.cus(3, "return max(C.rgb, 0.0) * 0.001;", C=e)     # i colori si scrivono in 1/10 di metro
for i, src in enumerate((unocm(m.vec("Diffonde", (0.10, 0.22, 0.24, 1))), unocm(m.vec("Assorbe", (3.2, 1.1, 0.8, 1))), m.n("Constant", r=0.25), caust)):
    assert lib.connect_material_expressions(src, "", o, nomi[i]), nomi[i]
m.fine()
unreal.log_warning("CIELO E ACQUA: fatto")

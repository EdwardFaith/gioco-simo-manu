# EYE IN THE SKY - (Claude di Manu) I MATERIALI DELLO SPAZIO, RIFATTI: pianeti, aria, anelli e L'OCCHIO COME UN SOLE.
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_spazio_materiali.py" -unattended -nop4 -nullrhi
#
#  M_PlanetTex       la faccia: colore, rilievo ricavato dalla faccia stessa, mare che riflette, luci di notte, lava, l'ombra
#                    degli anelli, e da vicino la mappa vera del terreno (MapTex, come prima)
#  M_Cosmo          il fondo dello spazio: la via lattea, le nebulose, le stelle lontane che tremano
#  M_PianetaAria     il guscio d'aria attorno alla sfera (additivo): piu' acceso dal lato del giorno
#  M_Anelli          gli anelli: bande, divisioni, polvere, l'ombra del pianeta
#  M_OcchioSole      la stella-occhio: plasma che ribolle, iride di fuoco, pupilla nera col bordo incandescente, palpebre di crosta
#  M_Faro            i fasci di luce sui bersagli dell'assalto (Terra/EyeSiegeGuide.cpp)
#  M_FarCity         i palazzi lontani (Space/EyeGroundMap Houses): la facciata delle tre civilta', a cubetti
#  M_OcchioCorona    la corona attorno: raggi, veli, protuberanze (un disco rivolto alla telecamera)
# (sostituisce Tools/build_planet_material.py e le parti "la sfera" e "i palazzi" di Tools/build_far_materials.py)
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
P = unreal.MaterialProperty
DIR = "/Game/Materials/"
WHITE = eal.load_asset("/Engine/EngineResources/WhiteSquareTexture")


class M:
    def __init__(s, name, blend=None, two=False, lit=False):
        if eal.does_asset_exist(DIR + name):
            s.m = eal.load_asset(DIR + name)
            lib.delete_all_material_expressions(s.m)
            # le uscite speciali (l'acqua) restano: al secondo giro erano due, il materiale non compilava e il mare diventava una lastra marrone
            for x in list(unreal.ObjectIterator(unreal.MaterialExpression)):
                if x.get_outermost() == s.m.get_outermost(): lib.delete_material_expression(s.m, x)
        else:
            s.m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
        s.name, s.y = name, -1500
        s.m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT if lit else unreal.MaterialShadingModel.MSM_UNLIT)
        s.m.set_editor_property("blend_mode", blend or unreal.BlendMode.BLEND_OPAQUE)
        s.m.set_editor_property("two_sided", two)
        if blend: s.m.set_editor_property("use_translucency_vertex_fog", False)

    def n(s, cls, **k):
        e = lib.create_material_expression(s.m, getattr(unreal, "MaterialExpression" + cls), -1400, s.y)
        s.y += 120
        for a, v in k.items(): e.set_editor_property(a, v)
        return e

    def num(s, name, v): return s.n("ScalarParameter", parameter_name=name, default_value=v)
    def vec(s, name, v): return (s.n("VectorParameter", parameter_name=name, default_value=unreal.LinearColor(*v)), "RGBA")
    def tex(s, name): return s.n("TextureObjectParameter", parameter_name=name, texture=WHITE)

    def rel(s):
        """la posizione rispetto al centro dell'oggetto (numeri piccoli, precisi)"""
        d = s.n("Subtract"); w = s.n("WorldPosition"); c = s.n("ObjectPositionWS")
        lib.connect_material_expressions(w, "", d, "A"); lib.connect_material_expressions(c, "", d, "B")
        return d

    def local(s, src):
        t = s.n("Transform")
        t.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
        t.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
        assert lib.connect_material_expressions(src, "", t, "")
        return t

    def cus(s, out, code, **ins):
        c = s.n("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out))
        L = []
        for k in ins:
            i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        c.set_editor_property("inputs", L)
        for k, v in ins.items():
            e, o = v if isinstance(v, tuple) else (v, "")
            assert lib.connect_material_expressions(e, o, c, k), (s.name, k)
        return c

    def mask(s, src, ch):
        c = s.n("ComponentMask", r="r" in ch, g="g" in ch, b="b" in ch, a="a" in ch)
        assert lib.connect_material_expressions(src, "", c, "")
        return c

    def out(s, e, prop): assert lib.connect_material_property(e, "", prop), (s.name, prop)

    def fine(s):
        lib.recompile_material(s.m)
        eal.save_asset(DIR + s.name, False)
        unreal.log_warning("SPAZIO: %s pronto" % s.name)


NOISE = """
struct EyeN {
 // precise: ogni angolo della griglia deve dare lo stesso numero da tutti i lati, se no nel cielo si vede un taglio netto
 float h(float3 p) { precise float3 k = frac(p * 0.3183099 + float3(0.71, 0.113, 0.419)) * 17.0; precise float g = k.x * k.y; g = g * k.z; precise float s = k.x + k.y; s = s + k.z; g = g * s; return frac(g); }
 float n(float3 x) { float3 i = floor(x), f = frac(x); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
  return lerp(lerp(lerp(h(i), h(i + float3(1,0,0)), f.x), lerp(h(i + float3(0,1,0)), h(i + float3(1,1,0)), f.x), f.y),
              lerp(lerp(h(i + float3(0,0,1)), h(i + float3(1,0,1)), f.x), lerp(h(i + float3(0,1,1)), h(i + float3(1,1,1)), f.x), f.y), f.z); }
 float fbm(float3 p, int o) { float s = 0.0, a = 0.5; for (int i = 0; i < o; ++i) { s += a * n(p); p = p * 2.03 + float3(11.3, 7.1, 3.7); a *= 0.5; } return s; }
 float rid(float3 p, int o) { float s = 0.0, a = 0.5; for (int i = 0; i < o; ++i) { float q = 1.0 - abs(n(p) * 2.0 - 1.0); s += a * q * q; p = p * 2.07 + float3(3.1, 9.7, 5.3); a *= 0.5; } return s; }
};
EyeN e;
"""

# ---------------------------------------------------------------- i pianeti
m = M("M_PlanetTex", two=True)
code = NOISE + """
float3 d = normalize(N), v = normalize(V), l = normalize(L.xyz), ax = normalize(AXIS.xyz + float3(0, 0, 1e-4));
float4 face = Texture2DSample(T, TSampler, UV);
float3 east = normalize(cross(ax, d) + float3(1e-5, 0, 0)), north = cross(d, east);
// il rilievo: dalla faccia stessa (chiaro = alto), con la luce radente si vede
float2 px = float2(1.0 / 2048.0, 1.0 / 1024.0) * 1.5;
float3 W3 = float3(0.4, 0.4, 0.2);
float hx = dot(Texture2DSample(T, TSampler, UV + float2(px.x, 0)).rgb - Texture2DSample(T, TSampler, UV - float2(px.x, 0)).rgb, W3);
float hy = dot(Texture2DSample(T, TSampler, UV - float2(0, px.y)).rgb - Texture2DSample(T, TSampler, UV + float2(0, px.y)).rgb, W3);
float sea = face.a * SEA;
float3 b = normalize(d - (east * hx + north * hy) * RELIEF * (1.0 - sea));
float n0 = dot(d, l), nb = dot(b, l);
// la mappa vera del terreno, da vicino (Space/EyeGroundMap)
float3 col = face.rgb;
if (K > 0.0)
{
 float3 q = float3(dot(d, X.xyz), dot(d, Y.xyz), dot(d, Z.xyz));
 float3 w = pow(abs(q), 8); w /= w.x + w.y + w.z;
 q *= Z.w;
 float2 o = float2(X.w, Y.w);
 float3 c = Texture2DSample(G, GSampler, q.xy + o).rgb * w.z + Texture2DSample(G, GSampler, q.zy + o).rgb * w.x + Texture2DSample(G, GSampler, q.xz + o).rgb * w.y;
 float3 lontano = col * clamp(dot(c, 0.333) / max(dot(AVG.rgb, 0.333), 0.004), 0.25, 3.0);
 c = pow(max(c, 0.0) * 2.0, 1.3) * 1.15;
 col = lerp(col, lerp(lontano, c, saturate(K * 1.333 - 0.333)), saturate(K * 4.0));
}
col *= TINT.rgb;
// il dettaglio fine: dall'orbita la faccia (2048 punti) era sfocata; sparisce da lontano, dove sfarfallerebbe
float3 gd = float3(cos(UV.x * 6.28318) * cos((0.5 - UV.y) * 3.14159), sin(UV.x * 6.28318) * cos((0.5 - UV.y) * 3.14159), sin((0.5 - UV.y) * 3.14159));
float pxd = length(fwidth(gd));
float d1 = saturate(1.6 - pxd * 90.0) * (1.0 - saturate(K)) * (1.0 - sea);
if (d1 > 0.01)
{
 float g0 = e.fbm(gd * 95.0, 5), gx = e.fbm((gd + east * 0.0011) * 95.0, 5), gy = e.fbm((gd + north * 0.0011) * 95.0, 5);
 col *= lerp(1.0, 0.62 + 0.76 * g0, d1);
 b = normalize(b - (east * (gx - g0) + north * (gy - g0)) * 7.0 * d1 * saturate(RELIEF));
 nb = dot(b, l);
}
// giorno, crepuscolo, notte
float day = smoothstep(-0.06, 0.22, n0) * saturate(nb * 0.85 + 0.2);
float shade = 1.0;
if (RINGK > 0.0)
{
 float dn = dot(l, ax); float t = -dot(d, ax) / (abs(dn) < 1e-3 ? 1e-3 : dn);
 float r = length(d + l * t);
 float band = step(0.0, t) * smoothstep(1.28, 1.36, r) * (1.0 - smoothstep(2.18, 2.26, r)) * (1.0 - 0.8 * smoothstep(1.82, 1.84, r) * (1.0 - smoothstep(1.9, 1.92, r)));
 shade = 1.0 - 0.62 * RINGK * band * (0.7 + 0.3 * e.n(float3(r * 40.0, 0, 0)));
}
float3 lit = col * (day * LK * shade + AMB);
// il tramonto lungo il bordo dell'ombra
lit += col * float3(1.0, 0.38, 0.14) * exp(-n0 * n0 * 90.0) * 0.55 * saturate(AK);
// il mare riflette l'Occhio
float3 hv = normalize(l + v);
lit += sea * day * (pow(saturate(dot(d, hv)), 140.0) * 3.0 + pow(saturate(dot(d, hv)), 14.0) * 0.12) * float3(1.0, 0.86, 0.62);
// le luci delle citta' di notte (solo a terra)
if (CITY > 0.0)
{
 float3 g = float3(cos(UV.x * 6.28318) * cos((0.5 - UV.y) * 3.14159), sin(UV.x * 6.28318) * cos((0.5 - UV.y) * 3.14159), sin((0.5 - UV.y) * 3.14159));
 float zone = smoothstep(0.5, 0.72, e.fbm(g * 6.0 + CITY * 3.7, 4));
 float grain = smoothstep(0.62, 0.95, e.n(g * 190.0)) + 0.8 * smoothstep(0.75, 0.98, e.n(g * 420.0));
 float web = smoothstep(0.86, 0.97, e.rid(g * 22.0, 2) * 1.35);
 lit += (1.0 - smoothstep(-0.16, 0.03, n0)) * (1.0 - face.a * SEA) * zone * (grain + web * 0.6) * float3(1.0, 0.62, 0.26) * 1.7 * (1.0 - saturate(K));
}
// la lava si vede sempre, e pulsa
lit += col * face.a * GLOW * (0.75 + 0.35 * sin(TIME * 0.6 + e.n(d * 9.0) * 12.0));
// la notte non e' nera: la luce fredda delle stelle, e le aurore ai poli
lit += col * float3(0.035, 0.055, 0.10) * (1.0 - smoothstep(-0.1, 0.25, n0)) * saturate(AK);
{
 float la = abs(dot(d, ax)), on = 1.0 - smoothstep(-0.12, 0.12, n0);
 if (on * AK > 0.01 && la > 0.72)
 {
  float3 q = d - ax * dot(d, ax); float on2 = la + 0.05 * (e.n(d * 5.0 + TIME * 0.03) - 0.5);
  float tende = pow(e.rid(normalize(q + 1e-4) * 6.0 + TIME * 0.05, 3) * 1.15, 3.0);
  float fascia = exp(-pow((on2 - 0.88) / 0.028, 2.0));
  lit += lerp(float3(0.10, 1.0, 0.45), float3(0.55, 0.25, 1.0), saturate((0.9 - on2) * 16.0)) * fascia * tende * on * saturate(AK) * 0.55;
 }
}
// l'aria: vicino al bordo la si guarda di taglio
float rim = pow(1.0 - saturate(abs(dot(d, v))), 3.2);
float air = smoothstep(-0.25, 0.35, n0);
lit = lerp(lit, ATMO.rgb * (air * 1.15 + 0.015), saturate(rim * 0.72 * AK));
return lit;
"""
c = m.cus(3, code, UV=m.n("TextureCoordinate"), N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), T=m.tex("Tex"), G=m.tex("MapTex"),
          L=m.vec("LightDir", (0, 0, 1, 0)), AXIS=m.vec("Axis", (0, 0, 1, 0)), TINT=m.vec("Tint", (1, 1, 1, 1)), ATMO=m.vec("Atmo", (0.5, 0.7, 1, 1)), AVG=m.vec("MapAvg", (0.1, 0.1, 0.1, 1)),
          X=m.vec("MapX", (1, 0, 0, 0)), Y=m.vec("MapY", (0, 1, 0, 0)), Z=m.vec("MapN", (0, 0, 1, 1)), K=m.num("MapK", 0), LK=m.num("LightK", 1.6), AMB=m.num("Ambient", 0.03),
          GLOW=m.num("Glow", 0), AK=m.num("AtmoK", 1), SEA=m.num("Sea", 0), CITY=m.num("City", 0), RELIEF=m.num("Relief", 3), RINGK=m.num("RingK", 0), TIME=m.n("Time"))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()

# ---------------------------------------------------------------- il fondo del cosmo
m = M("M_Cosmo", two=True)
c = m.cus(3, NOISE + """
float3 d = -normalize(N);
float3 base = Texture2DSample(T, TSampler, UV).rgb;
// LA VIA LATTEA: sullo stesso piano delle stelle (Space/EyeTerraSpace.cpp), col cuore acceso e le vene di polvere
float3 ax = normalize(float3(-0.32, 0.18, 1.0)), cuore = normalize(float3(0.86, 0.42, 0.20));
cuore = normalize(cuore - ax * dot(cuore, ax));
float h = dot(d, ax), lungo = dot(d, cuore) * 0.5 + 0.5;
float onda = e.fbm(d * 3.1 + 4.0, 4);
float hh = h + (onda - 0.47) * 0.16;
float largo = lerp(0.075, 0.19, pow(lungo, 3.0));
float banda = exp(-hh * hh / (largo * largo));
float gonfio = exp(-(1.0 - dot(d, cuore)) * 9.0) * exp(-h * h * 26.0);
float polvere = smoothstep(0.42, 0.78, e.rid(d * float3(7.0, 7.0, 10.0) + onda * 2.0, 4) * 1.15) * exp(-hh * hh / (largo * largo * 0.35));
float grana = e.fbm(d * 26.0, 3);
float3 via = lerp(float3(0.10, 0.15, 0.34), float3(0.62, 0.38, 0.24), saturate(pow(lungo, 4.0) + gonfio)) * banda * (0.35 + 1.1 * grana);
via += float3(1.0, 0.62, 0.34) * gonfio * 0.55;
via *= 1.0 - 0.86 * polvere;
// le nebulose: idrogeno rosso-magenta e ossigeno turchese, a nuvole coi bordi accesi
float n1 = e.fbm(d * 2.3 + 17.0, 5), n2 = e.fbm(d * 2.9 - 9.0, 5);
float fil = e.rid(d * 6.0 + n1 * 3.0, 4);
float a = smoothstep(0.52, 0.80, n1) , o = smoothstep(0.55, 0.82, n2);
float3 neb = lerp(float3(0.30, 0.03, 0.12), float3(0.95, 0.30, 0.38), a * fil) * a * (0.35 + 1.3 * fil);
neb += lerp(float3(0.01, 0.10, 0.18), float3(0.20, 0.75, 0.85), o * fil) * o * (0.3 + 1.2 * fil);
neb *= 0.42 * (1.0 - 0.6 * polvere);
// la polvere di stelle: migliaia di puntini, piu' fitti nella via lattea; tremano appena
float3 st = 0;
for (int s = 0; s < 2; ++s)
{
 float gr = s == 0 ? 210.0 : 420.0; float3 p = d * gr, ci = floor(p), f = frac(p) - 0.5;
 float r1 = e.h(ci + 0.5 + s * 31.0), r2 = e.h(ci * 1.7 + 3.0);
 float soglia = lerp(0.988, 0.93, saturate(banda + gonfio)); float w = max(length(fwidth(p)) * 0.55, 0.10);
 float punto = step(soglia, r1) * smoothstep(w, 0.0, length(f)) * saturate(0.35 / w);
 st += punto * lerp(float3(1.0, 0.72, 0.5), float3(0.62, 0.78, 1.0), r2) * (0.5 + 2.2 * r2 * r2) * (0.8 + 0.2 * sin(TIME * (1.0 + 3.0 * r2) + r1 * 90.0)) * (1.0 - 0.7 * polvere) * (s == 0 ? 0.9 : 0.4);
}
return (base * 1.5 + via * 1.25 + neb * 1.9 + st * 1.5) * TINT.rgb * K;
""", UV=m.n("TextureCoordinate"), N=m.n("VertexNormalWS"), T=m.tex("Tex"), TINT=m.vec("Tint", (1, 1, 1, 1)), K=m.num("Ambient", 0.0), TIME=m.n("Time"))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()

# ---------------------------------------------------------------- l'aria attorno
m = M("M_PianetaAria", unreal.BlendMode.BLEND_ADDITIVE)
c = m.cus(3, """
// il guscio e' una sfera di raggio RS (il pianeta e' 1): quanto passa lontano dal centro lo sguardo, in raggi
float mu = saturate(abs(dot(normalize(N), normalize(V))));
float b = RS * sqrt(1.0 - mu * mu);
float h = saturate((b - 1.0) / (RS - 1.0));
float fuori = exp(-h * 4.6) * (1.0 - h) * step(1.0, b);
float dentro = (1.0 - step(1.0, b)) * pow(saturate((b - 0.86) / 0.14), 3.0) * 0.55;
float n0 = dot(normalize(N), normalize(L.xyz));
float lit = smoothstep(-0.32, 0.45, n0);
float3 sera = lerp(float3(1.0, 0.42, 0.18), float3(1, 1, 1), smoothstep(-0.12, 0.3, n0));
return ATMO.rgb * sera * (fuori + dentro) * lit * K;
""", N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), L=m.vec("LightDir", (0, 0, 1, 0)), ATMO=m.vec("Atmo", (0.4, 0.6, 1, 1)), RS=m.num("Shell", 1.09), K=m.num("Forza", 2.2))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()

# ---------------------------------------------------------------- gli anelli
m = M("M_Anelli", unreal.BlendMode.BLEND_TRANSLUCENT, True)
c = m.cus(4, NOISE + """
float3 p = REL / max(RAD, 1.0);         // in raggi del pianeta
float r = length(p), k = saturate((r - 1.32) / 0.9);
float3 l = normalize(L.xyz);
float fine = max(fwidth(r) * 60.0, 0.0);
float a = 0.55 + 0.45 * e.n(float3(r * 34.0, 1.7, 0)) - 0.35 * e.n(float3(r * 92.0, 5.1, 0)) * saturate(1.5 - fine);
a *= 0.72 + 0.28 * sin(r * 210.0) * saturate(1.2 - fine * 3.0);
a *= smoothstep(1.32, 1.40, r) * (1.0 - smoothstep(2.12, 2.22, r));
a *= 1.0 - 0.94 * smoothstep(1.80, 1.825, r) * (1.0 - smoothstep(1.89, 1.91, r));   // la grande divisione
a *= 1.0 - 0.8 * smoothstep(2.05, 2.055, r) * (1.0 - smoothstep(2.065, 2.07, r));
a *= lerp(0.45, 1.0, smoothstep(1.38, 1.58, r));
// i granelli: ghiaccio e sassi, solo da vicino
float ang = atan2(dot(p, Y.xyz), dot(p, X.xyz));
float grit = e.n(float3(r * 700.0, ang * 900.0, 0)) * saturate(1.3 - fine * 6.0);
float3 col = lerp(C.rgb * 0.62, C.rgb * 1.25, e.n(float3(r * 17.0, 9.0, 2.0))) * (0.85 + 0.5 * grit);
// l'ombra del pianeta sugli anelli
float al = dot(p, l);
float s = al < 0.0 ? smoothstep(0.93, 1.04, length(p - l * al)) : 1.0;
// controluce il ghiaccio si accende
float back = pow(saturate(dot(normalize(V), -l)), 5.0);
return float4(col * (0.05 + (1.05 + back * 1.6) * s) * LK, saturate(a) * 0.93);
""", REL=m.rel(), V=m.n("CameraVectorWS"), RAD=m.num("Raggio", 100), L=m.vec("LightDir", (0, 0, 1, 0)), X=m.vec("AsseX", (1, 0, 0, 0)), Y=m.vec("AsseY", (0, 1, 0, 0)),
          C=m.vec("Colore", (0.85, 0.74, 0.56, 1)), LK=m.num("LightK", 1.3))
m.out(m.mask(c, "rgb"), P.MP_EMISSIVE_COLOR)
m.out(m.mask(c, "a"), P.MP_OPACITY)
m.fine()

# ---------------------------------------------------------------- L'OCCHIO: una stella che ti guarda
# trasparente ma pieno: cosi' la nebbia non lo mangia (da terra era un disco grigio) e resta dietro a palazzi, navi e pianeti
m = M("M_OcchioSole", unreal.BlendMode.BLEND_TRANSLUCENT)
c = m.cus(3, NOISE + """
float3 d = normalize(LN);                       // +X guarda te
float t = TIME;
float ang = acos(clamp(d.x, -1.0, 1.0));
float2 u = normalize(d.yz + 1e-5);
float mu = saturate(dot(normalize(N), normalize(V)));
// --- il plasma che ribolle: granuli, filamenti, macchie scure ---
float3 q = d * 3.2 + float3(e.fbm(d * 2.1 + t * 0.021, 3), e.fbm(d * 2.1 - t * 0.017 + 7.0, 3), 0) * 1.7;
float big = e.fbm(q + t * 0.03, 4);
float gran = e.rid(d * 21.0 + float3(0, t * 0.10, big * 2.0), 3);
float fil = e.rid(q * 2.3 - t * 0.04, 4);
float heat = saturate(0.30 + big * 0.55 + gran * 0.38 + (fil - 0.45) * 0.5);
heat *= 1.0 - 0.75 * smoothstep(0.60, 0.72, e.fbm(d * 2.7 + 31.0 + t * 0.006, 4));   // le macchie
float3 sun = lerp(float3(0.50, 0.035, 0.0), float3(1.0, 0.24, 0.02), smoothstep(0.08, 0.45, heat));
sun = lerp(sun, float3(1.0, 0.62, 0.16), smoothstep(0.40, 0.72, heat));
sun = lerp(sun, float3(1.0, 0.93, 0.70), smoothstep(0.70, 1.0, heat));
sun *= 0.55 + heat * 1.9;
// le vene di luce che corrono verso l'iride
float vena = pow(e.rid(float3(u * 5.0, ang * 1.6 - t * 0.05), 4) * 1.18, 7.0) * smoothstep(0.55, 0.75, ang) * (1.0 - smoothstep(1.0, 1.5, ang));
sun += float3(1.0, 0.50, 0.12) * vena * 2.2;
sun *= lerp(0.38, 1.0, pow(mu, 0.55));              // il bordo piu' scuro e piu' rosso, come una stella vera
sun = lerp(sun * float3(1.0, 0.62, 0.42), sun, pow(mu, 0.4));
// --- l'iride: un anello di fuoco ---
float RI = 0.66, RP = lerp(0.13, 0.33, saturate(DIL));
float w = e.fbm(float3(u * 3.0, t * 0.12), 3) * 0.05;
float k = saturate((ang - RP) / (RI - RP));          // 0 alla pupilla, 1 fuori
float f1 = e.rid(float3(u * 13.0, k * 1.7 - t * 0.22), 4);
float f2 = e.n(float3(u * 46.0, k * 3.0 + t * 0.35));
float fibre = saturate(f1 * 0.9 + f2 * 0.45 - 0.18);
float3 iride = lerp(float3(0.55, 0.95, 1.0), float3(0.05, 0.62, 0.86), smoothstep(0.0, 0.34, k));       // dentro azzurro-bianco, bollente
iride = lerp(iride, float3(1.0, 0.66, 0.12), smoothstep(0.30, 0.62, k + (f1 - 0.5) * 0.35));                 // poi oro
iride = lerp(iride, float3(0.95, 0.16, 0.02), smoothstep(0.70, 0.98, k));                                    // poi brace
iride *= 0.28 + fibre * 2.6;
iride += float3(1.0, 0.80, 0.42) * pow(saturate(1.0 - abs(k - 0.44) * 5.0), 2.0) * f1 * 0.9;                 // la corona interna
float inI = 1.0 - smoothstep(RI - 0.02 + w, RI + 0.03 + w, ang);
float limbo = exp(-pow((ang - RI - w) / 0.045, 2.0));
float3 col = lerp(sun, iride, inI);
col *= 1.0 - 0.88 * limbo;                           // il cerchio scuro attorno all'iride
// --- la pupilla: un buco nero col bordo incandescente ---
float pup = smoothstep(RP - 0.012, RP + 0.018, ang + (f1 - 0.5) * 0.012);
col *= pup;
col += float3(1.0, 0.90, 0.72) * exp(-pow((ang - RP - 0.012) / 0.013, 2.0)) * (2.6 + 1.4 * e.n(float3(u * 7.0, t * 0.8)));
col += float3(0.35, 0.75, 1.0) * exp(-pow((ang - RP - 0.045) / 0.035, 2.0)) * 0.9;
// --- le palpebre: crosta nera spaccata, sotto si vede il fuoco ---
float el = abs(asin(clamp(d.z, -1.0, 1.0)));
float apre = OPEN * 1.62 * sqrt(saturate(1.0 - d.y * d.y * 0.72)) + (OPEN - 1.0) * 0.06;
float lid = smoothstep(apre - 0.012, apre + 0.02, el) * (1.0 - smoothstep(0.93, 1.0, OPEN));
float crepa = pow(e.rid(d * 7.0 + 3.0, 4) * 1.12, 9.0);
float3 crosta = float3(0.028, 0.012, 0.010) * (0.6 + big) + float3(1.0, 0.24, 0.03) * crepa * (1.4 + 0.5 * sin(t * 0.7 + big * 9.0));
crosta += float3(1.0, 0.45, 0.10) * exp(-pow((el - apre) / 0.03, 2.0)) * 2.4;      // il filo di fuoco fra le palpebre
col = lerp(col, crosta, lid);
return col * BR * FORZA * lerp(1.0, 0.55, NOTTE);
""", LN=m.local(m.n("VertexNormalWS")), N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), TIME=m.n("Time"), OPEN=m.num("Apre", 1.0), DIL=m.num("Pupilla", 0.4), BR=m.num("Luce", 1.0), NOTTE=m.num("Notte", 0.0), FORZA=m.num("Forza", 1.7))
m.out(m.n("Constant", r=1.0), P.MP_OPACITY)
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()

m = M("M_OcchioCorona", unreal.BlendMode.BLEND_ADDITIVE, True)
c = m.cus(3, NOISE + """
float2 p = (UV - 0.5) * 2.0 * EST;                 // in raggi dell'Occhio
float r = length(p), t = TIME;
float2 u = p / max(r, 1e-4);
float bordo = saturate(1.0 - r / EST);
float h = max(r - 0.985, 0.0);
// il velo: cade in fretta
float velo = exp(-h * 3.1) * 0.75 + exp(-h * 2.0) * 0.07;   // (lontano deve tornare il nero dello spazio)
// i raggi: lunghi e corti, che respirano
float g1 = e.fbm(float3(u * 2.6, r * 0.30 - t * 0.035), 4);
float g2 = e.rid(float3(u * 6.5, r * 0.16 - t * 0.022 + 5.0), 3);
float raggi = pow(saturate(g1 * 1.5 - 0.18), 2.2) * exp(-h * 1.95) * 1.35 + pow(g2, 3.0) * exp(-h * 2.1) * 1.45;
// le protuberanze: archi di plasma attaccati al bordo
float arco = e.rid(float3(u * 4.2 + 2.0, h * 5.5 - t * 0.05), 4);
float dove = smoothstep(0.52, 0.74, e.n(float3(u * 2.2, t * 0.013 + 9.0)));
float fiamma = pow(arco * 1.15, 6.0) * dove * exp(-h * 6.5) * 3.2;
float3 col = lerp(float3(1.0, 0.86, 0.62), float3(1.0, 0.42, 0.10), saturate(h * 1.5)) * (velo + raggi);
col = lerp(col, col * float3(0.85, 0.45, 1.0), saturate(h * 0.42) * 0.5);           // lontano vira al viola
col = max(col - 0.08 * saturate(h), 0.0);          // il velo larghissimo e fioco sporcava di marrone lo spazio e i pianeti vicini
col += float3(1.0, 0.26, 0.05) * fiamma;
// la lama di luce orizzontale, sottile
col += float3(0.45, 0.75, 1.0) * exp(-abs(p.y) * 26.0) * exp(-abs(p.x) * 0.75) * 0.5 * step(0.98, r);
return col * bordo * bordo * K * smoothstep(0.90, 1.0, r);
""", UV=m.n("TextureCoordinate"), TIME=m.n("Time"), EST=m.num("Estensione", 4.5), K=m.num("Luce", 1.0))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()

# ---------------------------------------------------------------- i fasci di luce dell'assalto
m = M("M_Faro", unreal.BlendMode.BLEND_ADDITIVE, True)
c = m.cus(3, """
float k = saturate(REL.z / max(H, 1.0) + 0.5);                 // 0 a terra, 1 in cima
float mu = abs(dot(normalize(N), normalize(V)));
float corda = frac(k * H / 900.0 - TIME * 0.55);               // le onde che salgono
float onda = smoothstep(0.55, 1.0, corda) * (1.0 - smoothstep(0.97, 1.0, corda));
float forma = pow(1.0 - k, 1.7) * (0.25 + 0.75 * mu * mu) * (0.85 + 1.1 * onda);
if (H < 700.0)
{   // I VELI DEL RETTANGOLO DA CONQUISTARE: non una fascia piatta, ma raggi che salgono da terra, ognuno alto a modo suo, con i granelli che ci galleggiano dentro
    float2 t = normalize(float2(-N.y, N.x) + 1.0e-4); float s = dot(REL.xy, t) * 0.01, z = k * H * 0.01;
    float largo = 0.5 + 0.5 * sin(s * 1.9 + TIME * 0.31) * sin(s * 0.73 - TIME * 0.19 + 1.7), fine = 0.5 + 0.5 * sin(s * 8.3 + TIME * 0.7) * sin(s * 5.1 - TIME * 0.43);
    float sale = pow(saturate(1.0 - k / (0.35 + 0.65 * largo)), 2.4);
    float2 g = float2(s * 3.0, (z - TIME * (0.25 + 0.2 * frac(sin(floor(s * 3.0) * 7.7) * 91.7))) * 3.0), gc = floor(g), gf = frac(g) - 0.5;
    float gr = frac(sin(dot(gc, float2(12.9898, 78.233))) * 43758.5453), px = max(fwidth(s) * 3.0, 0.02);
    float grano = (gr > 0.86 ? 1.0 : 0.0) * smoothstep(0.10 + px, 0.03, length(gf - (float2(frac(gr * 91.0), frac(gr * 37.0)) - 0.5) * 0.7)) * saturate(1.0 - px * 1.6) * (1.0 - k);
    forma = sale * (0.30 + 0.55 * fine) * (0.8 + 0.5 * onda) + exp(-z * 9.0) * 0.8 + grano * 1.5;
}
// di notte l'occhio si apre e questa luce rendeva nero tutto il resto: oltre un certo punto sale piano
float3 esce = C.rgb * forma * K; float lum = max(max(esce.r, max(esce.g, esce.b)) * max(View.PreExposure, 0.02), 1.0e-4);
return esce * (lum <= 0.20 ? lum : 0.20 + 0.45 * (1.0 - exp(-(lum - 0.20) / 0.45))) / lum;
""", REL=m.rel(), N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), TIME=m.n("Time"), H=m.num("Alto", 22000.0), C=m.vec("Colore", (0.25, 0.8, 1, 1)), K=m.num("Forza", 1.0))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()

# ---------------------------------------------------------------- i palazzi lontani
m = M("M_FarCity", lit=True)
m.m.set_editor_property("used_with_instanced_static_meshes", True)
cd = [m.n("PerInstanceCustomData", data_index=i, const_default_value=0.5) for i in range(10)]
wp = m.n("WorldPosition"); wp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
common = """
#define H2(p) frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453)
float muro = abs(N.z) < 0.5 ? 1.0 : 0.0;
float u = UV.x * W, z = WPZ.z * 0.01 - FT;                       // metri lungo la facciata e dal suolo
float seme = H2(floor(float2(SX, SY) * 0.01));
float st = floor(ST + 0.5);
// i piani e le finestre di ognuno: cemento (strisce o quadrati), marmo (archi stretti), osso (ovali)
float alto = st < 0.5 ? 3.5 : (st < 1.5 ? 4.5 : 5.5);
float passo = W / max(round(W / (st < 0.5 ? (seme < 0.4 ? 7.0 : 3.0) : (st < 1.5 ? 3.2 : 4.5))), 2.0);
float2 q = float2(u / passo, z / alto), f = frac(q), c = floor(q);
float vicino = saturate(1.6 - max(fwidth(q.x), fwidth(q.y)) * 1.8);
float2 o = (f - float2(0.5, 0.55)) * 2.0;
float fin = st < 0.5 ? step(abs(o.x), seme < 0.4 ? 0.86 : 0.55) * step(abs(o.y), 0.5) : (st < 1.5 ? step(abs(o.x), 0.36) * step(abs(o.y), 0.62) : step(o.x * o.x * 2.4 + o.y * o.y * 1.5, 1.0));
fin *= muro * step(1.0, z);
float caso = H2(c + floor(float2(SX, SY) * 0.01));
float acceso = step(caso, L);
"""
ar = m.n("CollectionParameter"); ar.set_editor_property("collection", eal.load_asset("/Game/Materials/MPC_Planet")); ar.set_editor_property("parameter_name", "Aria")
ins = dict(N=m.n("VertexNormalWS"), UV=m.n("TextureCoordinate"), W=cd[6], SX=cd[4], SY=cd[5], L=cd[3], ST=cd[8], FT=cd[9], WPZ=wp)
c = m.cus(3, common + """
float3 col = float3(CR, CG, CB);
// i cubetti: ognuno un filo diverso (spariscono da lontano, se no formicola)
float2 g = float2(muro > 0.5 ? u : UV.x * W, muro > 0.5 ? z : UV.y * W) * 2.0;
float grana = saturate(1.4 - max(fwidth(g.x), fwidth(g.y)) * 1.5);
col *= lerp(1.0, 0.86 + 0.28 * H2(floor(g)), grana);
if (st > 0.5 && st < 1.5 && muro > 0.5)
{
    float fascia = step(frac(z / 6.0), 0.1), costola = step(frac(UV.x * 8.0 + 0.04), 0.08) * step(20.0, W);
    col = lerp(col, float3(0.72, 0.46, 0.12), max(fascia, costola) * 0.85);   // i fregi d'oro
}
if (st > 1.5 && muro > 0.5) { col *= 0.72 + 0.28 * smoothstep(0.0, 0.3, f.y); }     // le vertebre
float vetro = lerp(muro * 0.32, fin, vicino);
return lerp(col * (muro > 0.5 ? 0.92 : 1.0), col * 0.12 + 0.012, vetro * 0.85);
""", CR=cd[0], CG=cd[1], CB=cd[2], **ins)
m.out(c, P.MP_BASE_COLOR)
c = m.cus(3, common + """
float3 luce = st < 0.5 ? float3(1.0, 0.66, 0.34) : (st < 1.5 ? float3(1.0, 0.78, 0.36) : float3(0.55, 1.0, 0.5));
float3 aria = float3(CR, CG, CB) * AR.rgb * (0.62 + 0.38 * N.z);    // come i blocchi veri: all'ombra non sono neri
return aria + luce * acceso * lerp(0.2 * muro * step(0.01, L), fin, vicino) * 1.5;
""", CR=cd[0], CG=cd[1], CB=cd[2], AR=ar, **ins)
m.out(c, P.MP_EMISSIVE_COLOR)
m.out(m.n("Constant", r=0.88), P.MP_ROUGHNESS)
m.out(m.n("Constant", r=0.2), P.MP_SPECULAR)
d = m.n("Subtract"); cam = m.n("CameraPositionWS")
lib.connect_material_expressions(wp, "", d, "A"); lib.connect_material_expressions(cam, "", d, "B")
k = m.n("CollectionParameter"); k.set_editor_property("collection", eal.load_asset("/Game/Materials/MPC_Planet")); k.set_editor_property("parameter_name", "Curve")
c = m.cus(3, """
float d2 = dot(R.xy, R.xy); float2 c = float2(SX, SY) - CAM.xy; float h = max(HOLE, 0.0);
return float3(0, 0, -K * d2 - (dot(c, c) < h * h ? 60000.0 : 0.0));     // si curvano col pianeta; dove ci sono i blocchi, via
""", R=d, K=k, SX=cd[4], SY=cd[5], CAM=m.vec("CamRel", (1e9, 1e9, 0, 0)), HOLE=m.num("Hole", 0.0))
m.out(c, P.MP_WORLD_POSITION_OFFSET)
m.fine()

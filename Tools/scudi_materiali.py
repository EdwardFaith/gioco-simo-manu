# EYE IN THE SKY - (Claude delle costruzioni) GLI SCUDI DI FORZA, uno per fazione (scelti da Simo il 29 dicembre 2026, "B B B").
#   M_ScudoR  la gabbia di saette: archi che scendono dalla cima, si spostano a scatti, si ramificano e scoppiettano dove toccano terra
#   M_ScudoO  il velo di piume di luce, che si apre e si chiude a onde
#   M_ScudoV  la foschia verde, a vortici
#   M_ScudoPezzi  le aureole alate e gli insetti dello sciame: un modello solo, il posto di ognuno lo calcola la scheda video (Tools/scudi_pezzi_blender.py)
# I primi tre stanno sulla pelle di MakeDome / MakeCityDome (quella di prima): stessi parametri Forza e Sale, piu' le misure. Colpo1..4: dove si e' preso
# un colpo (x, y, z della cupola) e da quanti secondi: la pelle risponde li'. Li muove Terra/EyeShieldLook.cpp.
#   UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4 -nullrhi
import os
import unreal
_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("\nm = M(")])

BASE = """
struct FS { float h(float2 p) { p = frac(p * float2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
 float n1(float x, float s) { float i = floor(x), f = x - i; f = f * f * (3.0 - 2.0 * f); return lerp(h(float2(i, s)), h(float2(i + 1.0, s)), f) * 2.0 - 1.0; }
 float n2(float2 p) { float2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + float2(1, 1)), f.x), f.y); }
 float np(float2 p, float per) { float2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); float x0 = i.x - per * floor(i.x / per), x1 = i.x + 1.0 - per * floor((i.x + 1.0) / per);   // dopo per passi ricomincia: fa il giro senza la riga
  return lerp(lerp(h(float2(x0, i.y)), h(float2(x1, i.y)), f.x), lerp(h(float2(x0, i.y + 1.0)), h(float2(x1, i.y + 1.0)), f.x), f.y); }
 float3 notte(float3 c, float urto) { float o = max(View.PreExposure, 0.02), l = max(max(c.r, max(c.g, c.b)) * o, 1.0e-4), t = 0.55 + 1.8 * urto; return c * ((l <= 0.45 ? l : 0.45 + t * (1.0 - exp(-(l - 0.45) / t))) / l); } } S;   // (come M_Scudo di Claude di Manu) di notte l'occhio si apre e lo scudo accecava: oltre una certa luce sale piano, i colpi restano forti
float a = frac(atan2(UV.y, UV.x) * 0.1591549431 + 1.0), v = VC;   // attorno 0..1, dal suolo alla cima 0..1 (la cupola di Manu conta gli esagoni dalla cima: la direzione sta nella UV, l'altezza nel colore)
float giro = MIS.x * 6.4, alto = MIS.z;                       // metri attorno al piede, metri dal piede alla cima lungo la pelle; MIS.y quanto e' tutto piu' grosso
float su = v * alto, stringe = pow(saturate(1.0 - pow(sin(v * 1.5708), 2.0)), 0.3333);   // in cima il giro si stringe
float mu = abs(dot(normalize(N), normalize(V))), orlo = pow(1.0 - mu, 3.0);
float tocca = 1.0 - saturate((SD - PD) / (70.0 * MIS.y)); tocca = tocca * tocca * step(0.0, SD - PD);
float sale = smoothstep(0.0, 0.10, SALE * 1.12 - v), T = TIME;
float colpo = 0.0, lampo = 0.0;                               // dove e' stato colpito: un anello che si allarga e il punto che brucia
float4 Cq[4] = { C1, C2, C3, C4 };
[unroll] for (int q = 0; q < 4; ++q) { float t = Cq[q].w, d = length(LP - Cq[q].xyz) * 0.01 / pow(MIS.y, 0.45);   // (sulla citta' un colpo resta un colpo: qualche metro, non mezza cupola)
  float w = saturate(1.0 - t * 1.4); colpo += w * w * exp(-pow((d - t * 9.0) * 1.6, 2.0)); lampo += w * w * w * exp(-d * d * 1.1) * 0.7; }
"""


def scudo(nome, codice, colore):
    m = M(nome, unreal.BlendMode.BLEND_ADDITIVE, True)
    c = m.cus(3, BASE + codice, UV=m.n("TextureCoordinate"), N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), TIME=m.n("Time"), SD=m.n("SceneDepth"), PD=m.n("PixelDepth"), LP=(pl(m), ""),
              VC=(m.n("VertexColor"), "R"), SALE=m.num("Sale", 1.0), K=m.num("Forza", 1.0), MIS=m.vec("Misure", (25.0, 1.0, 40.0, 0)), C=m.vec("Colore", colore),
              C1=m.vec("Colpo1", (0, 0, 0, 9)), C2=m.vec("Colpo2", (0, 0, 0, 9)), C3=m.vec("Colpo3", (0, 0, 0, 9)), C4=m.vec("Colpo4", (0, 0, 0, 9)))
    m.out(c, P.MP_EMISSIVE_COLOR); m.fine(); unreal.log_warning("SCUDI: %s fatto" % nome)


def pl(m):
    i = m.n("VertexInterpolator"); assert lib.connect_material_expressions(m.n("PreSkinnedPosition"), "", i, ""); return i


# ------------------------------------------------------------------------------------------------ Seguaci: la gabbia di saette
scudo("M_ScudoR", """
float g = MIS.y, bianco = 0.0, alone = 0.0;
float n = max(8.0, round(giro / (9.0 * g))), x = a * n, larg = giro / n * max(stringe, 0.02);    // un arco ogni nove metri; larg = metri fra un arco e l'altro qui
[unroll] for (int k = -1; k <= 1; ++k)
{
	float id = floor(x) + k, idm = fmod(id + n, n), rit = 5.0 + 4.0 * S.h(float2(idm, 3.0)), b = floor(T * rit + S.h(float2(idm, 9.0)) * 7.0);   // ognuno scatta col suo tempo
	float s = idm * 17.0 + b * 3.7, w = S.n1(su / (7.0 * g), s) * 1.5 + S.n1(su / (2.4 * g), s + 5.0) * 0.62 + S.n1(su / (0.8 * g), s + 9.0) * 0.25 + S.n1(su / (0.3 * g), s + 2.0) * 0.09;
	float d = abs(frac(x) - 0.5 - k - w * g * 0.8 / max(giro / n, 0.1) / max(stringe, 0.35)) * larg / g;   // metri dalla saetta
	float vivo = 0.45 + 0.55 * S.h(float2(idm, b)) + 1.6 * step(0.93, S.h(float2(idm + 40.0, b)));   // ogni tanto una scarica forte
	vivo *= smoothstep(0.0, 0.07, 0.50 + 0.56 * S.h(float2(idm, 21.0)) - v);   // solo pochi arrivano fin lassu': niente raggiera in cima
	bianco += vivo * exp(-pow(d / 0.045, 2.0)); alone += vivo * (0.020 / (d * d * 4.0 + 0.045) + 0.10 * exp(-d * 1.4));
}
float rh = 5.2 * g;                                              // i rami di traverso: nascono, corrono da un arco all'altro, muoiono
[unroll] for (int j = -1; j <= 1; ++j)
{
	float r = floor(su / rh) + j, cx = floor(x), b2 = floor(T * 3.1 + S.h(float2(r, cx)) * 5.0), acc = S.h(float2(r * 7.0 + cx * 13.0, b2));
	float s2 = r * 31.0 + cx * 7.0 + b2, mx = frac(x) * larg / g, w2 = S.n1(mx / 3.0, s2) * 1.7 + S.n1(mx / 1.0, s2 + 4.0) * 0.6 + S.n1(mx / 0.35, s2 + 8.0) * 0.2;
	float d2 = abs(su / g - (r + 0.5) * rh / g - w2 - (frac(x) - 0.5) * (S.h(float2(s2, 2.0)) - 0.5) * 6.0), fase = frac(T * 3.1 + S.h(float2(r, cx)) * 5.0), corre = step(frac(x), fase * 3.0) * (1.0 - smoothstep(0.55, 1.0, fase));
	float viv2 = step(0.60, acc) * corre * step(0.0, r) * smoothstep(0.0, 0.25, stringe);
	bianco += 0.7 * viv2 * exp(-pow(d2 / 0.022, 2.0)); alone += viv2 * (0.007 / (d2 * d2 * 5.0 + 0.03) + 0.03 * exp(-d2 * 1.8));
}
float corona = exp(-pow((1.0 - v) * 7.0, 2.0));                  // in cima si annodano
float piede = exp(-su / (1.1 * g)) * alone * 2.2;                // dove toccano terra scoppiettano
float pelle = 0.012 + 0.10 * orlo + 0.05 * S.np(float2(a * round(giro / g * 0.5), su / g * 0.5 - T * 1.2), round(giro / g * 0.5)) * orlo;
float3 caldo = C.rgb, c = caldo * (alone * 0.75 + piede + pelle + corona * 0.25 + tocca * (0.10 + 0.5 * alone) + colpo * 0.55) + float3(1.0, 0.80, 0.62) * (bianco * 2.6 + lampo * 0.7);
return S.notte(min(c, 14.0) * sale * K, saturate(colpo + lampo));
""", (1.0, 0.27, 0.075, 1))

# ------------------------------------------------------------------------------------------------ Fedeli: il velo di piume
scudo("M_ScudoO", """
float g = MIS.y, n = max(12.0, round(giro / (3.4 * g))), righe = max(6.0, round(alto / (3.0 * g))); float luce = 0.0, filo = 0.0;
[unroll] for (int q2 = 0; q2 < 2; ++q2)                         // due file accavallate, come le penne di un'ala: ognuna copre l'attacco di quella sotto
{
	float ry = v * righe + q2, r = floor(ry), fy = frac(ry), sf = fmod(r, 2.0) * 0.5, x = a * n + sf, id = floor(x), fx = frac(x) - 0.5;
	float h1 = S.h(float2(fmod(id, n), r)), pl = 1.0 - fy; pl = (pl + q2) * 0.5;            // 0 all'attacco (in alto) .. 1 alla punta (in basso)
	float larga = 0.56 * pow(saturate(1.0 - pow(saturate(pl), 5.0)), 0.5) * smoothstep(-0.05, 0.25, pl), d = abs(fx) - larga;
	float dentro = smoothstep(0.02, -0.02, d), fw = max(fwidth(fx) * 1.5, 0.02), bordo = exp(-pow(d / (fw + 0.012), 2.0)), rach = exp(-pow(fx / (fw * 0.7 + 0.010), 2.0)) * step(pl, 0.95);
	float barbe = (0.5 + 0.5 * sin((abs(fx) * 26.0 - pl * 34.0) * 1.6)) * saturate(1.0 - fw * 9.0);
	float onda = pow(0.5 + 0.5 * sin(v * 9.0 - T * 0.9 + sin(a * 18.85 + T * 0.23) * 1.7), 6.0), respiro = 0.55 + 0.45 * sin(T * 0.7 + h1 * 6.28);
	luce += dentro * (0.05 + 0.20 * onda) * (0.45 + 0.55 * barbe) * respiro * (1.0 - 0.6 * pl); filo += (bordo * 0.55 + rach * 0.8) * (0.10 + 0.85 * onda) * respiro * dentro;
}
luce *= smoothstep(0.12, 0.62, stringe); filo *= smoothstep(0.20, 0.75, stringe);   // in cima le file si fanno strette: sfumano, niente raggiera
float vela = pow(S.np(float2(a * round(n * 0.45) + T * 0.05, v * 1.3 + T * 0.03), round(n * 0.45)), 2.0), cima = exp(-pow((1.0 - v) * 5.0, 2.0));
float3 oro = C.rgb, bia = float3(1.0, 0.93, 0.80), c = oro * (luce * 1.1 + vela * 0.05 + 0.22 * orlo + tocca * 0.45 + colpo * 0.9) + bia * (filo * 0.85 + cima * 0.12 + lampo * 1.2 + colpo * filo * 2.0);
return S.notte(min(c, 9.0) * saturate(0.35 + stringe) * sale * K, saturate(colpo + lampo));
""", (1.0, 0.70, 0.34, 1))

# ------------------------------------------------------------------------------------------------ Fnord: la foschia dello sciame
scudo("M_ScudoV", """
float g = MIS.y; float NA = max(3.0, round(giro / (6.0 * g))); float2 nq = float2(a * NA, su / (6.0 * g)); float rot = S.np(nq * float2(1.0, 0.6) + float2(T * 0.10, 40.0), NA) * 5.0;
float f1 = S.np(nq + float2(T * 0.35 + rot * 0.30, rot * 0.25), NA), f2 = S.np(nq * float2(3.0, 2.7) + float2(T * 0.8, -T * 0.22) + rot * 0.4, NA * 3.0), f3 = S.np(nq * 7.0 + float2(T * 1.9, T * 0.3) + rot, NA * 7.0);
float nube = pow(saturate(f1 * 0.62 + f2 * 0.34 + f3 * 0.16 - 0.24), 1.7), filam = pow(1.0 - abs(f1 * 0.6 + f2 * 0.4 - 0.5) * 2.0, 9.0);
float NZ = round(giro / (0.62 * g)); float2 z = float2(a * NZ + T * 4.2 + 2.4 * f1, (su + sin(T * 0.7 + a * 62.8318) * 0.5 * g) / (0.62 * g)), zi = floor(z), zf = z - zi - 0.5; zi.x -= NZ * floor(zi.x / NZ); float hz = S.h(zi);   // i puntini lontani dello sciame, che corrono
float w = max(fwidth(z.x), fwidth(z.y)), sp = step(0.62, hz) * smoothstep(0.17, 0.05, length(zf - (float2(S.h(zi + 3.1), S.h(zi + 7.7)) - 0.5) * 0.6)) * saturate(1.4 - w * 2.4) * (0.4 + f1);
float3 ver = C.rgb, c = ver * (nube * 0.40 + filam * 0.075 + sp * 0.55 + 0.16 * orlo * (0.4 + f2) + tocca * (0.20 + 0.5 * f2) + colpo * 0.7) + float3(0.62, 0.95, 0.25) * lampo * 1.1;
return S.notte(min(c, 8.0) * saturate(1.15 - v * 0.35) * sale * K, saturate(colpo + lampo));
""", (0.20, 0.50, 0.045, 1))

# ------------------------------------------------------------------------------------------------ i pezzi: aureole alate e insetti
# Ogni punto porta: UV2 = (attorno a, altezza v), UV3 = (x lungo il giro, y verso l'alto) e UV4 = (z in fuori, codice) in cm. codice = velocita' (parte intera -9..9) + battito dell'ala (parte decimale)
POSTO = """
float cod = floor(U4.y + 0.0001), bat = U4.y - cod, a = U2.x, v = U2.y, caso = frac(sin(a * 9187.1 + v * 311.7) * 43758.5), T = TIME, G = MIS.y; float3 L = float3(U3.x, U3.y, U4.x);
float R = MIS.x * 100.0, H = MIS.z * 100.0, e = MIS.w;           // raggio, altezza, quanto e' quadrata la pianta (2 tonda, 5 caserma)
float va, vb = v; float cade = saturate((1.0 - SU) * 1.35 - caso * 0.35);
if (MODO < 0.5) { va = a + T * cod * 0.0016 / G; vb = v + (0.016 + 0.010 * sin(v * 40.0)) * sin(6.2832 * a * 2.0 + T * 0.23 + v * 30.0) - cade * v; }                       // aureole: ondeggiano piano, le ali scorrono; quando cade scendono
else { va = a + T * cod * 0.0042 / G + 0.006 * sin(T * 1.7 + caso * 40.0); vb = saturate(v + 0.030 * sin(T * (0.8 + caso) + caso * 60.0) + 0.012 * sin(T * 3.1 + caso * 90.0)); }   // sciame: corrente e tremolio
float an = va * 6.28318530718, z = pow(sin(clamp(vb, 0.004, 0.97) * 1.5707963), 0.6667), rk = pow(saturate(1.0 - z * z * z), 0.33333);
float ca = cos(an), sa = sin(an), q = pow(pow(abs(ca), e) + pow(abs(sa), e), -1.0 / e), rr = rk * q; float3 C0 = float3(ca * rr * R, sa * rr * R, z * H);
// il riferimento sulla pelle: lungo il giro, verso l'alto, in fuori
float d = 0.004, ca2 = cos(an + d), sa2 = sin(an + d), q2 = pow(pow(abs(ca2), e) + pow(abs(sa2), e), -1.0 / e); float3 X = normalize(float3(ca2 * q2 - ca * q, sa2 * q2 - sa * q, 0.0));
float f = pow(pow(abs(ca), e) + pow(abs(sa), e), 3.0 / e) ; float2 nn = float2(sign(ca) * pow(abs(ca), e - 1.0), sign(sa) * pow(abs(sa), e - 1.0)) * pow(max(q, 0.01), e - 1.0); float3 Zf = normalize(float3(nn * rk * rk / R, z * z / H + 1e-9)); float3 Y = normalize(cross(Zf, X)); if (Y.z < 0.0) Y = -Y;
float s = 1.0;
if (MODO > 0.5) { float bk = sin(T * 2.3 + caso * 50.0) * 0.7, cb = cos(bk), sb = sin(bk); L = float3(L.x, L.y * cb - L.z * sb, L.y * sb + L.z * cb); s = (0.75 + 0.5 * caso) * saturate(1.0 - cade * 1.1); C0 += Zf * (90.0 * sin(T * 0.9 + caso * 80.0) + cade * 900.0) * G; C0.z += cade * 350.0 * G; }
else s = saturate(1.0 - cade * 0.9);
"""
def pezzi(nome, modo):
    m = M(nome, None, True, True); m.m.set_editor_property("tangent_space_normal", False)
    uv = [m.n("TextureCoordinate", coordinate_index=i) for i in range(4)]; I = dict(U2=uv[1], U3=uv[2], U4=uv[3], TIME=m.n("Time"), MIS=m.vec("Misure", (25.0, 1.0, 20.0, 5.0)), SU=m.num("Su", 1.0), MODO=m.n("Constant", r=float(modo)))
    batte = "float w = (bat > 0.01 ? 1.0 : 0.0) * %s; float cw = cos(w), sw = sin(w); { float lato = %s < 0.0 ? -1.0 : 1.0; %s }\n"
    if modo: ali = "if (bat > 0.01) { float w = sin(T * 46.0 + caso * 70.0) * 0.85 * (bat > 0.5 ? -1.0 : 1.0), m0 = abs(L.y); L.z += sin(w) * m0; L.y *= cos(w); }\n"
    else: ali = "if (bat > 0.01) { float w = sin(T * 1.6 + a * 80.0) * 0.30, m0 = max(L.y, 0.0); L.z += sin(w) * m0; L.y = L.y > 0.0 ? L.y * cos(w) : L.y; }\n"
    taglio = POSTO.index("float an = va"); P0, P1 = POSTO[:taglio], POSTO[taglio:]
    pos = m.cus(3, P0 + ali + P1 + "return C0 + (X * L.x + Y * L.y + Zf * L.z) * s * G - PP;", PP=m.n("PreSkinnedPosition"), **I)
    t = m.n("Transform"); t.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL); t.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    assert lib.connect_material_expressions(pos, "", t, ""); m.out(t, P.MP_WORLD_POSITION_OFFSET)
    vn = m.n("VertexInterpolator"); lib.connect_material_expressions(m.n("PreSkinnedNormal"), "", vn, "")
    nor = m.cus(3, P0 + P1 + "float3 n0 = normalize(NL); return normalize(X * n0.x + Y * n0.y + Zf * n0.z) * FF;", NL=vn, FF=m.n("TwoSidedSign"), **I)
    t2 = m.n("Transform"); t2.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL); t2.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); assert lib.connect_material_expressions(nor, "", t2, ""); m.out(t2, P.MP_NORMAL)
    vc = m.n("VertexColor"); k = m.num("Forza", 1.0)
    col = m.cus(3, "float3 c = VC * VC; return c * (1.0 - saturate(VA * 1.2));", VC=(vc, ""), VA=(vc, "A")); m.out(col, P.MP_BASE_COLOR)
    em = m.cus(3, "float3 c = VC * VC; float o = MODO > 0.5 ? 1.0 : 0.55 + 0.75 * pow(0.5 + 0.5 * sin(U2.x * 37.7 - TIME * 1.4 + U2.y * 20.0), 4.0); return c * VA * o * (MODO > 0.5 ? 1.6 : 7.0) * (0.25 + 0.75 * K);", VC=(vc, ""), VA=(vc, "A"), K=k, U2=uv[1], TIME=I["TIME"], MODO=I["MODO"]); m.out(em, P.MP_EMISSIVE_COLOR)
    m.out(m.cus(1, "return clamp(U.x, 0.12, 1.0);", U=uv[0]), P.MP_ROUGHNESS); m.out(m.cus(1, "return saturate(U.y);", U=uv[0]), P.MP_METALLIC); m.fine(); unreal.log_warning("SCUDI: %s fatto" % nome)


pezzi("M_ScudoAureole", 0); pezzi("M_ScudoSciame", 1)

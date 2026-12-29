# EYE IN THE SKY - (Claude di Manu) M_Scafo: LA PELLE DEGLI INCROCIATORI (Terra/EyeBlocks SetSkin, Terra/EyeCruiserHull).
#
# Lo scafo e' fatto di cubetti da 4 m; la pelle liscia che li copre porta questo materiale. Niente UV: le misure sono in metri sullo scafo.
# UV0.x = lo stile (0 Seguaci: lamiere rosse imbullonate, ruggine, oblo' accesi; 1 Fedeli: conci di marmo, lesene, filetti d'oro, finestre
# ad arco; 2 Fnord: squame di chitina, creste, luce verde nelle fessure). UV0.y = quanto e' rimasta sana (il relitto brucia).
#   bash scudomat.sh Tools/materiale_scafo.py
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MAT = "/Game/Materials/M_Scafo"

LOCALE = """
float4x4 M = DFFastToTranslatedWorld(GetLocalToWorldDF(Parameters), ResolvedView.PreViewTranslation);
float3 d = R - M[3].xyz; float3 l = float3(length(M[0].xyz), length(M[1].xyz), length(M[2].xyz));
return float3(dot(d, M[0].xyz) / max(l.x, 1e-6), dot(d, M[1].xyz) / max(l.y, 1e-6), dot(d, M[2].xyz) / max(l.z, 1e-6)) * 0.01;"""

PELLE = """
struct FPelle
{
    float t;    // l'ora
    float px;   // quanti metri copre un punto dello schermo
    float Caso(float2 p) { float3 q = frac(float3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }
    float Dolce(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3.0 - 2.0 * f); return lerp(lerp(Caso(i), Caso(i + float2(1, 0)), f.x), lerp(Caso(i + float2(0, 1)), Caso(i + 1.0), f.x), f.y); }
    // quanto pesa una cosa larga w metri quando un punto dello schermo ne copre px
    float Vede(float w) { return saturate(w / max(px, 0.001) * 0.9); }

    // LE LAMIERE: x altezza (m), y fuga (0 fuga, 1 lastra), z il caso della lastra, w quanto e' accesa la finestra
    float4 Lamiera(float2 u, bool lato, out float O)
    {
        float2 S = float2(14.0, 7.0); float riga = floor(u.y / S.y); u.x += riga * 5.3;
        float2 c = floor(u / S), q = frac(u / S); float r = Caso(c + 3.7), k = 0.0;
        if (r < 0.34 || (r > 0.52 && r < 0.66)) { S.x *= 0.5; k += floor(q.x * 2.0); q.x = frac(q.x * 2.0); }
        if (r > 0.34 && r < 0.66) { S.y *= 0.5; k += 2.0 * floor(q.y * 2.0); q.y = frac(q.y * 2.0); }
        float z = Caso(c * 1.7 + k * 13.1), z2 = Caso(c * 2.3 + k * 7.9 + 41.0);
        float2 m = q * S, o = min(m, S - m); float e = min(o.x, o.y);
        O = 1.0 - smoothstep(0.12, 0.55, e);   // il bordo della lastra: li' la vernice si consuma
        float fuga = smoothstep(0.05, 0.17 + px, e); fuga = lerp(1.0, fuga, Vede(0.25));
        float h = (z - 0.5) * 0.16 * smoothstep(0.02, 0.10, e) - 0.14 * (1.0 - smoothstep(0.03, 0.14, e));
        // i bulloni lungo il bordo
        float a = o.x < o.y ? m.y : m.x; float2 b = float2((frac(a / 0.8) - 0.5) * 0.8, e - 0.42);
        h += 0.05 * (1.0 - smoothstep(0.05, 0.11, length(b))) * Vede(0.05);
        // qualche lastra ha un riquadro incassato, qualcuna le feritoie, qualcuna una costola
        if (z2 > 0.62)
        {
            float d = smoothstep(1.05, 1.2, e); h -= 0.18 * d;
            if (z2 > 0.86) { h += d * 0.10 * abs(frac(m.y / 0.55) - 0.5) * 2.0 * Vede(0.35); fuga *= lerp(1.0, 0.72, d * Vede(0.4)); }
        }
        else if (z2 < 0.10) { h += 0.30 * (smoothstep(0.75, 0.65, abs(m.x - S.x * 0.5))); }
        // gli oblo': una fila ogni quattro, solo sui fianchi
        float w = 0.0;
        if (lato && fmod(abs(riga), 4.0) < 0.5)
        {
            float2 g = float2(u.x / 2.33, frac(u.y / 7.0) * 7.0); float2 f = float2((frac(g.x) - 0.5) * 2.33, abs(g.y - 3.5) - 0.95);
            float on = Caso(float2(floor(g.x), riga * 3.0 + step(g.y, 3.5))); float s = length(max(abs(f) - float2(0.42, 0.20), 0.0)) - 0.10;
            float cop = 1.0 - smoothstep(-0.03 - px * 0.5, 0.03 + px * 0.5, s);
            h -= 0.16 * (1.0 - smoothstep(0.0, 0.12, s)); h += 0.08 * (1.0 - smoothstep(0.05, 0.10, abs(s - 0.14)));
            w = on > 0.38 ? cop * (0.45 + 0.9 * frac(on * 37.0)) : -cop;
        }
        // le lastre di ferro nudo (+2) e quelle rifatte (+1) stanno a zone, dove l'hanno riparata: a caso sembrava una scacchiera
        float dove = smoothstep(0.45, 0.72, Dolce(c * float2(0.31, 0.37) + 3.0));
        z = min(z, 0.999); z += (z > lerp(0.985, 0.62, dove) ? 2.0 : (frac(z * 7.3) > lerp(0.62, 0.90, dove) ? 1.0 : 0.0));
        return float4(h, fuga, z, w);
    }

    // IL MARMO: x altezza, y fuga, z caso, w finestra; O: quanto e' oro
    float4 Marmo(float2 u, bool lato, out float O)
    {
        float2 G = float2(18.0, 13.5), gm = frac(u / G) * G; float2 gc = floor(u / G);
        float2 S = float2(6.0, 2.7); float riga = floor(u.y / S.y); float2 v = u; v.x += fmod(abs(riga), 2.0) * 3.0;
        float2 c = floor(v / S), q = frac(v / S) * S, o = min(q, S - q); float e = min(o.x, o.y), z = Caso(c + 11.3);
        float fuga = lerp(1.0, smoothstep(0.02, 0.09 + px, e), Vede(0.14));
        float h = 0.05 * smoothstep(0.0, 0.10, e) + (z - 0.5) * 0.02;
        O = 0.0; float w = 0.0;
        // la cornice d'oro ogni cinque corsi: due fili e un tondino
        float y = min(gm.y, G.y - gm.y);
        float cor = 1.0 - smoothstep(0.55, 0.62 + px * 0.5, y); h = lerp(h, 0.34 * sqrt(saturate(1.0 - pow(y / 0.62, 2.0))), cor); O = max(O, cor * Vede(1.1)); fuga = lerp(fuga, 1.0, cor);
        float filo = (1.0 - smoothstep(0.07, 0.10 + px, abs(y - 1.05))); O = max(O, filo * Vede(0.16)); h += filo * 0.05;
        // le lesene scanalate
        float x = abs(gm.x - G.x * 0.5) , l = G.x * 0.5 - x;
        if (l < 1.5 && cor < 0.5) { float sc = abs(frac(l / 0.5) - 0.5) * 2.0; h = 0.42 - 0.14 * sc * sc * Vede(0.4); fuga = lerp(1.0, 0.8 + 0.2 * sc, Vede(0.4)); fuga *= smoothstep(1.5, 1.38, l) * 0.6 + 0.4; }
        // fra due lesene: la finestra ad arco, con la cornice
        if (lato && fmod(abs(gc.y), 2.0) < 0.5)
        {
            float2 p = float2(x, gm.y - 6.4);   // y verso il basso
            float s = p.y < 0.0 ? length(p) - 2.1 : max(p.x - 2.1, p.y - 4.2);
            float cop = 1.0 - smoothstep(-px * 0.5, 0.05 + px * 0.5, s);
            float bo = 1.0 - smoothstep(0.16, 0.22 + px * 0.5, abs(s - 0.30)); O = max(O, bo * Vede(0.4)); h = lerp(h, 0.30, bo); fuga = lerp(fuga, 1.0, bo);
            // i piombi della vetrata
            float r = length(p - float2(0, 0.0)); float pi = min(abs(frac(p.x / 1.05 + 0.5) - 0.5) * 1.05, abs(frac(p.y / 1.05) - 0.5) * 1.05); pi = min(pi, abs(r - 1.2));
            float ve = lerp(0.75, smoothstep(0.05, 0.10 + px, pi), Vede(0.12));
            h = lerp(h, -0.25, cop); w = cop * ve * (0.55 + 0.45 * Caso(gc + floor(p / 1.05) * 3.1)); fuga = lerp(fuga, 0.5, cop);
        }
        return float4(h, fuga, z, w);
    }

    // LE SQUAME: x altezza, y ombra fra una e l'altra, z caso, w luce nelle fessure; O: quanto e' sul bordo
    float4 Squama(float2 u, out float O)
    {
        float2 S = float2(6.4, 3.4), g = u / S; float riga = floor(g.y); float2 c = 0; float d = 2.0; float R = 1.34;
        for (int k = 1; k >= -1; --k)
        {
            float rr = riga - k; float sh = fmod(abs(rr), 2.0) * 0.5; float2 cc = float2(floor(g.x + sh) + 0.5 - sh, rr);
            float dd = length((g - cc) * float2(1.72, 1.0)) + 0.05 * sin(g.x * 9.0 + rr * 2.0);
            if (dd < R) { c = cc; d = dd; break; }
        }
        float z = Caso(c * 1.9 + 5.0), b = saturate(d / R);
        float2 p = (g - c) * S;
        float h = 0.75 * b * b - 0.5 * smoothstep(0.93, 1.0, b);                                    // sale verso la punta e ricade
        h += 0.22 * exp(-p.x * p.x * 2.2) * smoothstep(0.1, 0.5, b);                                // la cresta in mezzo
        h += 0.035 * sin(d * 26.0 + z * 6.0) * Vede(0.16);                                         // gli anelli della crescita
        O = smoothstep(0.80, 0.97, b);
        float om = lerp(1.0, 1.0 - 0.75 * smoothstep(0.94, 1.0, b), Vede(0.3)) * lerp(0.62, 1.0, smoothstep(0.15, 0.75, b));
        float w = smoothstep(0.955, 1.0, b) * Vede(0.25);
        return float4(h, om, z, w);
    }
};
FPelle F; F.t = T;
float4x4 MM = DFFastToTranslatedWorld(GetLocalToWorldDF(Parameters), ResolvedView.PreViewTranslation);
float3 ax = normalize(MM[0].xyz), ay = normalize(MM[1].xyz), az = normalize(MM[2].xyz);
float3 n = normalize(float3(dot(NG, ax), dot(NG, ay), dot(NG, az))), an = abs(n);
an.x *= 0.92;   // di sbieco a prua vince il fianco
int i = an.z >= max(an.x, an.y) ? 2 : (an.y >= an.x ? 1 : 0);
float3 tx = i == 0 ? float3(0, 1, 0) : float3(1, 0, 0), ty = i == 2 ? float3(0, 1, 0) : float3(0, 0, -1);
float2 u = float2(dot(P, tx), dot(P, ty)); float3 q1 = ddx(P), q2 = ddy(P);
float2 dx = float2(dot(q1, tx), dot(q1, ty)), dy = float2(dot(q2, tx), dot(q2, ty));
F.px = max(length(q1), length(q2)); float px = F.px;
bool lato = i != 2 && an.z < 0.62; int st = (int)round(UV.x);
// dove cambia lato: un longherone che copre la giunta
float so = i == 2 ? max(an.x, an.y) : an.z; float giu = (an[i] - so);
float3 c = pow(max(VC.rgb, 0.0001), 2.2); float forte = max(c.r, max(c.g, c.b)); c *= clamp(0.10 / max(forte, 0.001), 1.0, 2.2);
float e = max(0.02, px * 0.75), o0 = 0, o1 = 0; float4 A, B, C; float forza = 1.0;
if (st == 0) { A = F.Lamiera(u, lato, o0); B = F.Lamiera(u + float2(e, 0), lato, o1); C = F.Lamiera(u + float2(0, e), lato, o1); }
else if (st == 1) { A = F.Marmo(u, lato, o0); B = F.Marmo(u + float2(e, 0), lato, o1); C = F.Marmo(u + float2(0, e), lato, o1); }
else { A = F.Squama(u, o0); B = F.Squama(u + float2(e, 0), o1); C = F.Squama(u + float2(0, e), o1); }
float2 gr = clamp(float2(B.x - A.x, C.x - A.x) / e, -1.6, 1.6) * saturate(1.6 - px * 0.5);
// la grana vera: le texture del mondo, vicino a misura d'uomo e da lontano piu' larga
int la = st == 0 ? 3 : (st == 1 ? 23 : 12); float t1 = st == 1 ? 2.6 : 2.0; float lon = smoothstep(0.02, 0.10, px);
float2 g1 = 0; float3 tin = 1; float rt = 0.6, me = 0;
for (int k = 0; k < 2; ++k)
{
    float p = k == 0 ? 1.0 - lon : lon; if (p < 0.01) { continue; }
    float s = 1.0 / (t1 * (k == 0 ? 1.0 : 6.3)); float3 w = float3(u * s, la);
    float4 X = TA.SampleGrad(TASampler, w, dx * s, dy * s), Y = TB.SampleGrad(TBSampler, w, dx * s, dy * s);
    g1 += p * (Y.xy * 2.0 - 1.0) * (st == 2 ? 0.8 : 0.45); tin *= lerp(1.0, X.rgb * 2.0, p * (st == 0 ? 0.55 : 0.7)); rt = lerp(rt, X.a, p); me = lerp(me, Y.a, p);
}
// lo sporco: chiazze larghe e colature che scendono lungo i fianchi
#define MACCHIA(q, sx, sy) TB.SampleGrad(TBSampler, float3((q) / float2(sx, sy), 0), dx / float2(sx, sy), dy / float2(sx, sy)).b
float m1 = MACCHIA(u, 46.0, 46.0) - 0.66, m2 = MACCHIA(u + 7.0, 13.0, 13.0) - 0.66, co = MACCHIA(u, 3.4, 61.0);
float cola = lato ? (1.0 - smoothstep(0.60, 0.68, co)) : 0.0, zona = saturate(0.5 - m1 * 6.0);
float3 col = c, luce = 0; float ro = 0.55, mt = 0.0, sano = saturate(UV.y);
float acc = saturate((VC.a - 0.16) * 3.0);   // un cubetto che era una luce resta una luce
if (st == 0)
{
    float ferro = A.z >= 2.0 ? 1.0 : 0.0, scuro = A.z >= 1.0 && A.z < 2.0 ? 1.0 : 0.0; A.z = frac(A.z);
    col = lerp(c * float3(1.45, 0.95, 0.9), float3(0.085, 0.080, 0.080), ferro); col = lerp(col, c * 0.68, scuro);
    col *= tin * (0.90 + 0.20 * frac(A.z * 3.1)) * clamp(1.0 + m1 * 2.0 + m2 * 1.2, 0.72, 1.28);
    // vernice consumata sui bordi delle lastre, ruggine nelle fughe e sotto i bulloni
    float usura = o0 * smoothstep(0.62, 0.70, MACCHIA(u, 5.0, 5.0));
    col = lerp(col, float3(0.30, 0.28, 0.27), usura * 0.45);
    float rug = saturate(cola * (0.25 + 0.75 * zona) * 0.75 + (1.0 - A.y) * 0.5 + smoothstep(0.04, 0.12, -m2) * zona * 0.7);
    col = lerp(col, float3(0.105, 0.036, 0.013) * (0.7 + tin * 0.5), rug * 0.72);
    ro = clamp(0.42 + (rt - 0.5) * 0.4 + rug * 0.38, 0.22, 0.95); mt = lerp(0.55, 0.85, ferro) * (1.0 - rug * 0.85);
    float3 fuoco = lerp(float3(1.0, 0.34, 0.09), float3(1.0, 0.62, 0.30), frac(A.w * 9.7));
    luce = fuoco * max(A.w, 0.0) * 3.2; col = lerp(col, float3(0.012, 0.010, 0.012), saturate(abs(A.w))); ro = lerp(ro, 0.12, saturate(abs(A.w)));
}
else if (st == 1)
{
    float vena = abs(sin(u.x * 0.42 + u.y * 0.23 + 5.0 * F.Dolce(u * 0.21) + 2.2 * F.Dolce(u * 0.9) + A.z * 9.0));
    col = lerp(float3(0.60, 0.585, 0.55), c, 0.30) * lerp(1.0, tin, 0.55) * (0.90 + 0.16 * A.z);
    col = lerp(col, float3(0.30, 0.29, 0.29), (1.0 - smoothstep(0.0, 0.16, vena)) * 0.38 * F.Vede(0.5));
    col *= clamp(1.0 + m1 * 1.0 + m2 * 0.7, 0.84, 1.12); col = lerp(col, float3(0.20, 0.17, 0.125), cola * (0.12 + 0.35 * zona) * 0.6);
    ro = 0.34 + (rt - 0.5) * 0.3 + cola * 0.2;
    float oro = saturate(max(o0, smoothstep(0.25, 0.6, (c.r - c.b) / max(c.r, 0.01) - 0.25)));
    col = lerp(col, float3(0.86, 0.50, 0.15) * (0.75 + 0.25 * tin), oro); mt = oro * 0.92; ro = lerp(ro, 0.27 + 0.2 * saturate(-m2 * 5.0), oro);
    float3 vetro = lerp(float3(1.0, 0.72, 0.34), float3(0.45, 0.78, 1.0), step(0.55, frac(A.w * 5.3 + A.z)));
    luce = vetro * max(A.w, 0.0) * 2.4; col = lerp(col, float3(0.02, 0.02, 0.025), saturate(A.w * 2.0));
}
else
{
    float3 chi = lerp(float3(0.030, 0.052, 0.034), float3(0.060, 0.030, 0.050), smoothstep(-0.05, 0.06, m1)); chi = lerp(chi, c, 0.30);
    col = chi * (0.65 + 0.9 * A.z) * lerp(1.0, tin, 0.6);
    col = lerp(col, float3(0.20, 0.19, 0.12), o0 * 0.42 * F.Vede(0.8)); col *= clamp(1.0 + m2 * 2.0, 0.7, 1.25);
    ro = clamp(0.30 + (rt - 0.5) * 0.35 + o0 * 0.2, 0.16, 0.8); mt = 0.12;
    float batte = 0.65 + 0.35 * sin(T * 0.9 + u.x * 0.07); float acceso = smoothstep(0.03, 0.08, -m1 + (A.z - 0.5) * 0.05);
    luce = float3(0.22, 1.0, 0.20) * A.w * acceso * batte * 1.7;
}
// il longherone sulla giunta
if (st != 2)
{
    // largo mezzo metro davvero: quanti metri mancano alla giunta (dove lo scafo e' quasi piatto a 45 gradi diventava una chiazza)
    float lontano = giu / max(length(float2(ddx(giu), ddy(giu))) / max(px, 1e-4), 0.012);
    float lo = 1.0 - smoothstep(0.42, 0.50 + px, lontano);
    col = lerp(col, st == 0 ? float3(0.060, 0.055, 0.056) * (0.8 + 0.4 * tin) : float3(0.80, 0.47, 0.15), lo); mt = lerp(mt, 0.85, lo); ro = lerp(ro, 0.42, lo); luce *= 1.0 - lo; gr *= 1.0 - lo; A.y = lerp(A.y, 1.0, lo);
}
luce += c * acc * 5.0;
// il relitto: nero di fumo, senza luci
col = lerp(float3(0.022, 0.020, 0.019), col, smoothstep(0.35, 1.0, sano)); luce *= smoothstep(0.85, 1.0, sano); ro = lerp(0.95, ro, sano);
float oc = lerp(0.35, 1.0, A.y);
col *= lerp(0.55, 1.0, A.y);
float2 tot = gr + g1; float3 nn = normalize(n - tx * gr.x - ty * gr.y + tx * g1.x + ty * g1.y);
VN = normalize(nn.x * ax + nn.y * ay + nn.z * az);
VR = float3(clamp(ro, 0.08, 1.0), saturate(mt), oc);
// la luce dell'aria (MPC_Planet Aria): la pancia di una nave non e' mai nera pesta
VE = luce + col * AR.rgb * (0.62 + 0.38 * VN.z) * oc;
return saturate(col);"""

if eal.does_asset_exist(MAT): m = eal.load_asset(MAT); lib.delete_all_material_expressions(m)
else: m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Scafo", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("tangent_space_normal", False)
y = [0]


def n(cls, **k):
    e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -1400, y[0]); y[0] += 130
    for a, v in k.items(): e.set_editor_property(a, v)
    return e


def cus(code, out, extra=(), **ins):
    c = n("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out)); L = []
    for k in ins: i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
    c.set_editor_property("inputs", L); O = []
    for nome, t in extra:
        o = unreal.CustomOutput(); o.set_editor_property("output_name", nome); o.set_editor_property("output_type", getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % t)); O.append(o)
    if O: c.set_editor_property("additional_outputs", O)
    for k, (e, o) in ins.items(): assert lib.connect_material_expressions(e, o, c, k), k
    return c


mpc = eal.load_asset("/Game/Materials/MPC_Planet")
rp = n("WorldPosition"); rp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE_NO_OFFSETS)
loc = cus(LOCALE, 3, R=(rp, ""))
vc = n("VertexColor"); v4 = cus("return float4(C, A);", 4, C=(vc, ""), A=(vc, "A"))
ta, tb = (n("TextureObject", texture=eal.load_asset("/Game/Materials/" + t), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR) for t in ("TM_Colore", "TM_Rilievo"))
p = cus(PELLE, 3, [("VN", 3), ("VR", 3), ("VE", 3)], P=(loc, ""), NG=(n("VertexNormalWS"), ""), VC=(v4, ""), UV=(n("TextureCoordinate"), ""), T=(n("Time"), ""), TA=(ta, ""), TB=(tb, ""),
        AR=(n("CollectionParameter", collection=mpc, parameter_name="Aria"), ""))
P = unreal.MaterialProperty
ret = "return" if lib.connect_material_expressions(p, "return", cus("return X;", 3, X=(vc, "")), "X") else ""
for e, o, q in ((p, ret, P.MP_BASE_COLOR), (p, "VN", P.MP_NORMAL), (p, "VE", P.MP_EMISSIVE_COLOR)): assert lib.connect_material_property(e, o, q), q
for k, q in (("x", P.MP_ROUGHNESS), ("y", P.MP_METALLIC), ("z", P.MP_AMBIENT_OCCLUSION)): assert lib.connect_material_property(cus("return V.%s;" % k, 1, V=(p, "VR")), "", q), q
lib.recompile_material(m); eal.save_asset(MAT, False); unreal.log_warning("SCAFO: M_Scafo pronto")

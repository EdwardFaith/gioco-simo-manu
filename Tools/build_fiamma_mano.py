# EYE IN THE SKY - (Claude di Manu) LA FIAMMA NELLA MANO: /Game/Materials/M_FiammaMano (campagna, Terra/EyeSurvivor.cpp UpdatePowerHand).
# Lo sguardo attraversa una scatola e raccoglie la luce del fuoco: lingue che salgono, bianche al cuore, rosse in punta. M_TerraSmoke non va
# bene in mano: vicino agli occhi si spegne apposta. Editor chiuso:
#   UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4 -nullrhi
import os
import unreal

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("\nm = M(")])

m = M("M_FiammaMano", unreal.BlendMode.BLEND_ADDITIVE)
loc = m.n("VertexInterpolator"); lib.connect_material_expressions(m.n("PreSkinnedPosition"), "", loc, "")
c = m.cus(3, NOISE + """
float3 p = L / 50.0, d = p - O.xyz;                    // d = dall'occhio a qui, nelle misure della scatola
float3 u = float3(abs(d.x) < 1e-4 ? 1e-4 : d.x, abs(d.y) < 1e-4 ? 1e-4 : d.y, abs(d.z) < 1e-4 ? 1e-4 : d.z);
float3 fuori = (sign(u) - p) / u;                      // dove si esce
float lungo = min(min(fuori.x, fuori.y), fuori.z);
lungo = min(lungo, SD / max(PD, 1.0) - 1.0);           // le dita dietro fermano lo sguardo
if (lungo <= 0.0) { return 0; }
const int passi = 24;
float dt = lungo / passi, cm = length(d * S.xyz) * dt;
float grana = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
float3 q = p + d * dt * grana, somma = 0;
for (int i = 0; i < passi; ++i)
{
    float a = q.z * 0.5 + 0.5;                         // 0 al palmo, 1 in punta
    float2 w = q.xy;
    w += a * a * 0.34 * float2(sin(q.z * 3.6 - T * 9.0), cos(q.z * 3.1 - T * 7.7 + 1.3));     // ondeggia piu' in alto
    float n = e.fbm(float3(w * 2.3, q.z * 1.5 - T * 3.4), 3) - 0.44;                          // le lingue
    float r = length(w), largo = 0.66 * sqrt(saturate(a * 5.0)) * pow(saturate(1.0 - a), 0.85);
    float f = saturate((largo * (1.0 + 1.9 * n) - r) / max(largo * 0.75, 0.05));
    f *= smoothstep(0.0, 0.07, a) * (1.0 - smoothstep(0.80, 1.0, a));
    float caldo = saturate(f * (1.25 - 0.75 * a) + n * 0.5);
    float3 col = lerp(float3(0.80, 0.035, 0.001), float3(1.0, 0.20, 0.010), smoothstep(0.06, 0.48, caldo));
    col = lerp(col, float3(1.0, 0.56, 0.13), smoothstep(0.50, 1.0, caldo));
    somma += col * f * (0.35 + 1.9 * caldo) * cm;
    q += d * dt;
}
return somma * 0.42 * K;
""", L=loc, O=m.vec("Occhio", (4, 0, 0, 0)), S=m.vec("Scala", (6, 6, 10, 0)), SD=m.n("SceneDepth"), PD=m.n("PixelDepth"), T=m.n("Time"), K=m.num("Forza", 3.0))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()
unreal.log_warning("FIAMMA: fatto")

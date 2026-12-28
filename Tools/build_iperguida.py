# EYE IN THE SKY - (Claude di Manu) IL CUNICOLO DELL'IPERGUIDA (M_Iperguida, lo muove Space/EyeTerraPlanets.cpp UpdateTunnel).
#
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_iperguida.py" -unattended -nop4 -nullrhi
#
# Una botte attorno alla nave: fili di luce che scorrono verso poppa, piu' lunghi quanto piu' si corre, e un velo che ondeggia.
# Davanti (dove c'e' la meta) sfuma: il pianeta che arriva resta sempre pulito.
import os
import unreal

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("# ---------------------------------------------------------------- i pianeti")])

m = M("M_Iperguida", unreal.BlendMode.BLEND_ADDITIVE, True)
c = m.cus(3, NOISE + """
float forza = COL.a; if (forza <= 0.002) return 0;
float3 tinta = COL.rgb / max(max(COL.r, max(COL.g, COL.b)), 0.05);
float y = UV.y, bordi = smoothstep(0.0, 0.12, y) * smoothstep(0.80, 0.42, y);      // y 0 dietro, 1 davanti
float3 o = 0;
for (int i = 0; i < 3; ++i)
{
 float celle = i == 0 ? 96.0 : (i == 1 ? 168.0 : 260.0);
 float a = UV.x * celle, id = floor(a), f = frac(a) - 0.5;
 float r = e.h(float3(id, i * 7.0 + 1.0, 2.0)), r2 = e.h(float3(id, i * 5.0 + 3.0, 9.0));
 if (r2 < 0.55 + 0.1 * i) continue;
 float giri = 1.0 + floor(r * 3.0);
 float v = frac(y * giri * 0.8 + CORSA * (1.6 + 2.2 * r) + r2 * 13.0);              // il filo corre verso poppa
 float coda = lerp(0.10, 0.62, LUNGO) * (0.5 + r);
 float filo = smoothstep(0.0, 0.03, v) * smoothstep(coda, 0.03, v);
 float px = max(fwidth(a), 0.02), largo = max(0.06 + 0.10 * r, px * 0.7);
 float s = exp(-f * f / (largo * largo)) * filo * (largo > 0.3 ? 0.4 : 1.0);
 o += lerp(tinta, float3(1, 1, 1), 0.25 + 0.6 * filo * r) * s * (i == 0 ? 1.0 : 0.55);
}
float ang = UV.x * 6.28318; float velo = e.fbm(float3(cos(ang) * 1.6, sin(ang) * 1.6, y * 5.0 + CORSA * 1.3), 4);
o += tinta * pow(saturate(velo * 1.5 - 0.35), 2.2) * 0.22 * LUNGO;
return o * bordi * forza * 2.2;
""", UV=m.n("TextureCoordinate"), COL=m.vec("Colore", (0.6, 0.8, 1, 0)), CORSA=m.num("Corsa", 0.0), LUNGO=m.num("Lungo", 1.0))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()
unreal.log_warning("IPERGUIDA: fatto")

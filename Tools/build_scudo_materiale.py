# EYE IN THE SKY - (Claude di Manu) LO SCUDO DELLE CASERME (Terra/EyeBarracks.cpp, MakeDome): una pelle di energia, liscia, a esagoni
# sottili che si accendono a onde; brilla sul bordo e dove tocca il suolo e i muri. Il colore lo da' il gioco (Colore), la forza anche.
# Si lancia con l'editor chiuso:
#   UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4 -nullrhi
import os
import unreal

# la classe M (i mattoni dei materiali) e' quella di build_spazio_materiali.py
_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("\nm = M(")])

m = M("M_Scudo", unreal.BlendMode.BLEND_ADDITIVE, True)
c = m.cus(3, """
float2 p = UV * 0.55;                                            // esagoni da circa due metri
float2 r = float2(1.0, 1.7320508);
float2 a = p - r * floor(p / r) - r * 0.5;
float2 pb = p - r * 0.5;
float2 b = pb - r * floor(pb / r) - r * 0.5;
float2 g = dot(a, a) < dot(b, b) ? a : b;
float2 id = p - g;
float2 q = abs(g);
float d = 0.5 - max(q.x, dot(q, normalize(r)));                  // quanto manca al bordo dell'esagono
float w = max(fwidth(p.x), fwidth(p.y));
float linea = 1.0 - smoothstep(0.018, 0.018 + max(w * 1.6, 0.012), d);
linea *= saturate(1.5 - w * 5.0);                                // da lontano spariscono (se no formicola)
float caso = frac(sin(dot(floor(id * 2.0 + 0.5), float2(12.9898, 78.233))) * 43758.5453);
float cella = pow(saturate(sin(TIME * (0.6 + caso) + caso * 40.0)), 8.0);
float onda = pow(saturate(sin(UV.y * 0.55 - TIME * 1.3)), 14.0);
float mu = abs(dot(normalize(N), normalize(V)));
float orlo = pow(1.0 - mu, 3.0);
float tocca = 1.0 - saturate((SD - PD) / 90.0);                  // dove attraversa il suolo e i muri
tocca = tocca * tocca * step(0.0, SD - PD);
float alto = UV.y / 45.0;
float sale = smoothstep(0.0, 0.08, SALE * 1.1 - alto);
float forza = 0.035 + 0.30 * orlo + linea * (0.10 + 0.5 * onda) + 0.10 * cella + 0.8 * tocca;
return C.rgb * forza * sale * K * 1.6;
""", UV=m.n("TextureCoordinate"), N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), TIME=m.n("Time"), SD=m.n("SceneDepth"), PD=m.n("PixelDepth"),
    SALE=m.num("Sale", 1.0), C=m.vec("Colore", (0.2, 0.5, 1, 1)), K=m.num("Forza", 1.0))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()
unreal.log("SCUDO: fatto")

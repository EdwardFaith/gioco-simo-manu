# EYE IN THE SKY - (Claude di Manu) LO SCUDO DELLE CASERME (Terra/EyeBarracks.cpp, MakeDome): una pelle di energia, liscia, a esagoni
# sottili che si accendono a onde; brilla sul bordo e dove tocca il suolo e i muri. Il colore lo da' il gioco (Colore), la forza anche.
# ROMPE (0..1): lo scudo della citta' va in pezzi un esagono alla volta, dall'alto in giu', coi bordi che si accendono.
# URTO (posizione rispetto al centro della cupola, w = secondi dal colpo): dove un mezzo o un colpo tocca la pelle parte un'onda.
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
float alto = VC.r;                                                // 0 al bordo, 1 in cima
float onda = pow(saturate(sin(alto * 24.75 - TIME * 1.3)), 14.0);
float mu = abs(dot(normalize(N), normalize(V)));
float orlo = pow(1.0 - mu, 3.0);
float tocca = 1.0 - saturate((SD - PD) / 90.0);                  // dove attraversa il suolo e i muri
tocca = tocca * tocca * step(0.0, SD - PD);
float sale = smoothstep(0.0, 0.08, SALE * 1.1 - alto);
// --- l'onda dei colpi: tre alla volta ---
float onde = 0.0;
float4 U[3] = { U0, U1, U2 };
for (int k = 0; k < 3; ++k)
{
	float t = U[k].w;
	float dist = length(REL - U[k].xyz) * 0.01;                  // metri
	float fuori = dist - t * 55.0;                               // l'anello corre a 55 m al secondo
	float spegne = saturate(1.0 - t / 1.4);
	onde += (exp(-fuori * fuori * 0.10) + 0.5 * exp(-(fuori + 7.0) * (fuori + 7.0) * 0.16)) * spegne * spegne;
	onde += exp(-dist * dist * 0.02) * saturate(1.0 - t / 0.35) * 2.5;   // il punto colpito
}
// --- in pezzi ---
float caso2 = frac(sin(dot(floor(id * 2.0 + 0.5), float2(39.346, 11.135))) * 24634.6345);
float soglia = caso2 * 0.62 + (1.0 - alto) * 0.34 + 0.02;
float resta = ROMPE < 0.001 ? 1.0 : step(ROMPE, soglia);
float brucia = ROMPE < 0.001 ? 0.0 : saturate(1.0 - (soglia - ROMPE) / 0.10) * resta;   // sta per saltare: si accende
float crepa = ROMPE < 0.001 ? 0.0 : saturate(ROMPE * 6.0) * linea;
float forza = 0.035 + 0.30 * orlo + linea * (0.10 + 0.5 * onda) + 0.10 * cella + 0.8 * tocca;
forza += onde * (0.55 + 1.6 * linea) + brucia * (1.6 + 2.5 * linea) + crepa * 0.9;
float3 tinta = lerp(C.rgb, float3(0.85, 0.95, 1.0), saturate(onde * 0.35 + brucia * 0.6));
float3 esce = tinta * forza * sale * resta * K * 1.6;
// di notte l'occhio si apre e lo scudo accecava (tutto il resto diventava nero): oltre una certa luce sale piano. I colpi e la rottura restano forti
float occhio = max(View.PreExposure, 0.02), lum = max(max(esce.r, max(esce.g, esce.b)) * occhio, 1.0e-4), tetto = 0.22 + 1.4 * saturate(onde + brucia);
float piega = lum <= 0.16 ? lum : 0.16 + tetto * (1.0 - exp(-(lum - 0.16) / tetto));
return esce * piega / lum;
""", UV=m.n("TextureCoordinate"), VC=m.n("VertexColor"), N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), TIME=m.n("Time"), SD=m.n("SceneDepth"), PD=m.n("PixelDepth"),
    REL=m.rel(), U0=m.vec("Urto0", (0, 0, 0, 100)), U1=m.vec("Urto1", (0, 0, 0, 100)), U2=m.vec("Urto2", (0, 0, 0, 100)), ROMPE=m.num("Rompe", 0.0),
    SALE=m.num("Sale", 1.0), C=m.vec("Colore", (0.2, 0.5, 1, 1)), K=m.num("Forza", 1.0))
m.out(c, P.MP_EMISSIVE_COLOR)
m.fine()
unreal.log("SCUDO: fatto")

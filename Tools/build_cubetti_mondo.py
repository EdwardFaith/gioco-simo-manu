# EYE IN THE SKY - (Claude di Manu) TUTTO A CUBETTI: lo strato dei cubetti sopra i materiali del gioco.
#   UnrealEditor-Cmd.exe <progetto> -run=pythonscript -script=<...>/Tools/build_cubetti_mondo.py
# M_Voxel (il mondo), M_VoxelShip (navi, incrociatori, caserme) e M_TerraBody (i pezzi fatti di forme semplici: arma in mano,
# mani, compagno, torrette, mobili) tengono i loro disegni: qui si aggiunge l'ultimo strato. Si puo' rilanciare: il vecchio si toglie.
# Quanto e' grande il cubetto: 12,5 cm; una mesh puo' dirne un altro col CustomPrimitiveData 10 (gli incrociatori: 100 cm).
# LA NAVE DEL GIOCATORE (il dato "Nave" = 1): cubetti della meta' (6,25 cm), piu' codice, e un'onda di luce che la attraversa.
#   in volo lo dice la mesh (CustomPrimitiveData 11), posata e' fatta di blocchi del mondo: lo dice la scatola NaveA/NaveB (MPC_Planet).
# MPC_Planet "Liscio" = lo stile (Terra/EyeLook.cpp): 0 cubetti ruvidi, 1 LEVIGATO (facce pulite, spigoli tondi, solchi leggeri), 2 disegno piatto.
# MPC_Planet "Codice" = quanto codice si vede (0 niente, 1 leggero, 3 pieno): lo mette Terra/EyeTerraDirector.cpp col filtro.
import unreal, os, sys
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools"))
import materiale_corpo as MC

lib, eal, MP = unreal.MaterialEditingLibrary, unreal.EditorAssetLibrary, unreal.MaterialProperty
mpc = eal.load_asset("/Game/Materials/MPC_Planet")
par = list(mpc.get_editor_property("scalar_parameters")); vet = list(mpc.get_editor_property("vector_parameters")); nuovi = False
if "Codice" not in [str(p.get_editor_property("parameter_name")) for p in par]:
    p = unreal.CollectionScalarParameter(); p.set_editor_property("parameter_name", "Codice"); p.set_editor_property("default_value", 0.0)
    mpc.set_editor_property("scalar_parameters", par + [p]); nuovi = True
if "Liscio" not in [str(p.get_editor_property("parameter_name")) for p in par]:
    par = list(mpc.get_editor_property("scalar_parameters"))
    p = unreal.CollectionScalarParameter(); p.set_editor_property("parameter_name", "Liscio"); p.set_editor_property("default_value", 1.0)
    mpc.set_editor_property("scalar_parameters", par + [p]); nuovi = True
for nome in ("NaveA", "NaveB", "Sole", "Aria", "Patina"):
    if nome not in [str(p.get_editor_property("parameter_name")) for p in vet]:
        p = unreal.CollectionVectorParameter(); p.set_editor_property("parameter_name", nome); p.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
        vet.append(p); mpc.set_editor_property("vector_parameters", vet); nuovi = True
if nuovi: eal.save_asset("/Game/Materials/MPC_Planet", False)

# il posto sulla faccia, contato in cubetti (v in giu')
FACCIA = """
float s = (CP > 0.5 ? CP : 12.5) * (K > 0.5 ? 0.5 : 1.0);
float3 a = abs(cross(ddx(P), ddy(P)));
return (a.z > a.x && a.z > a.y ? P.xy : (a.x > a.y ? float2(P.y, -P.z) : float2(P.x, -P.z))) / s;"""
# (Claude di Manu) IL MONDO, PRECISO SU OGNI PIANETA. I pianeti stanno a 60 km uno dall'altro: letta come numero solo, la posizione
# ha scatti di mezzo millimetro o piu', e da vicino la direzione dei cubetti "tremava" (bordi sciolti, righe seghettate). Ora il
# punto e' "quanto dista dalla telecamera" (precisissimo) piu' "dove sta la telecamera sul suo pianeta"; la direzione della faccia
# la dice la normale e quanto e' grande un cubetto sullo schermo lo dice la distanza dalla telecamera. R = senza la curva del
# pianeta: volando i disegni non scivolano piu' sui muri.
LOC = """
float3 o = -Parameters.LWCData.PreViewTranslation.Tile * UE_LWC_RENDER_TILE_SIZE;
o.x -= PX;
return R + (o - Parameters.LWCData.PreViewTranslation.Offset);"""
FACCIA_MONDO = """
float s = (CP > 0.5 ? CP : 12.5) * (K > 0.5 ? 0.5 : 1.0);
float3 a = abs(NG);
return (a.z > a.x && a.z > a.y ? P.xy : (a.x > a.y ? float2(P.y, -P.z) : float2(P.x, -P.z))) / s;"""
DERIVATE = "float2 u1 = ddx(U), u2 = ddy(U);"
DERIVATE_MONDO = """float3 r1 = ddx(R), r2 = ddy(R), an = abs(NG); float sc = (CP > 0.5 ? CP : 12.5) * (K > 0.5 ? 0.5 : 1.0);
bool piano = an.z > an.x && an.z > an.y, dix = !piano && an.x > an.y;
float2 u1 = (piano ? r1.xy : (dix ? float2(r1.y, -r1.z) : float2(r1.x, -r1.z))) / sc, u2 = (piano ? r2.xy : (dix ? float2(r2.y, -r2.z) : float2(r2.x, -r2.z))) / sc;"""
# (Claude di Manu) LE NAVI E I PEZZI, PRECISI ANCHE LORO: la posizione dentro il pezzo si trova da "quanto dista dalla telecamera", non dalla
# posizione nel mondo (che lontano dal centro va a scatti di un millimetro: sugli incrociatori da vicino uscivano onde sugli spigoli)
LOCALE = """
float4x4 M = DFFastToTranslatedWorld(GetLocalToWorldDF(Parameters), ResolvedView.PreViewTranslation);
float3 d = R - M[3].xyz;
return float3(dot(d, M[0].xyz) / max(dot(M[0].xyz, M[0].xyz), 1e-12), dot(d, M[1].xyz) / max(dot(M[1].xyz, M[1].xyz), 1e-12), dot(d, M[2].xyz) / max(dot(M[2].xyz, M[2].xyz), 1e-12));"""
# i pezzi fatti di forme semplici: il posto e' quello sul pezzo, in centimetri veri. Il cubetto: 2,5 cm, doppio ogni volta che
# il pezzo raddoppia oltre gli 80 cm; il dato 10 ne dice un altro (sotto zero: niente cubetti)
POSTO = "return L * float3(length(X), length(Y), length(Z));"
FACCIA_PEZZO = """
if (CP < -0.5) { return float2(0, 0); }
float g = 100.0 * max(length(X), max(length(Y), length(Z)));
float s = CP > 0.05 ? CP : 2.5 * exp2(floor(max(log2(g / 80.0), 0.0)));
float3 a = abs(cross(ddx(P), ddy(P)));
return (a.z > a.x && a.z > a.y ? P.xy : (a.x > a.y ? float2(P.y, -P.z) : float2(P.x, -P.z))) / s + 0.5;"""
DENTRO = "return A.w > 0.5 && all(P > A.xyz - 5.0) && all(P < B.xyz + 5.0) ? 1.0 : 0.0;"
# il bianco puro al sole si bruciava e i cubetti sparivano: il piu' chiaro dei colori si ferma a 0,62 (resta bianco lo stesso)
COLORE = """
float forte = max(C.r, max(C.g, C.b));
if (LI > 0.5 && LI < 1.5 && VERO > 0.5)
{   // quello che fa luce e' vetro SCURO: di giorno si vede la luce che esce, non una vernice rosa o beige (le cose vive e i cristalli restano come sono)
    int pt = (int)round(PAT); float ac = saturate(max(E.r, max(E.g, E.b)) * 2.0);
    return C * min(1.0, 0.70 / max(forte, 0.001)) * R.w * lerp(1.0, pt == 12 && E.g > 3.0 * max(E.r, E.b) ? 0.16 : (pt == 12 ? 0.42 : (pt == 14 ? 1.0 : (pt == 9 ? 0.12 : 0.10))), pt == 12 ? saturate(ac * 8.0) : ac);   // le uova: gelatina scura, la luce viene da dentro
}
float tono = LI > 1.5 ? 1.0 : (LI > 0.5 ? 0.985 + 0.03 * Q.z : 0.86 + 0.28 * Q.z), fondo = LI > 1.5 ? 1.04 : (LI > 0.5 ? 0.97 : 0.50);
C *= clamp(0.12 / max(forte, 0.001), 1.0, 2.4);   // un colore scurissimo si legge nero: si alza, la tinta resta
return C * min(1.0, 0.62 / max(forte, 0.001)) * lerp(1.0, tono * lerp(fondo, 1.04, Q.x), Q.y) * R.w;"""
# l'onda: ogni sei secondi una fascia di luce corre lungo la nave e accende gli spigoli dei cubetti che tocca
ACCESO = """
@NOTTE@
if (LI > 0.5 && LI < 1.5 && VERO > 0.5)
{   // le lampade: un pannello vero, col telaio scuro attorno, il vetro rigato e la luce piu' forte in mezzo (prima erano quadrati bianchi piatti)
    int pat = (int)round(PAT);
    if (pat == 12 && E.g > 3.0 * max(E.r, E.b) && E.g > 0.02)
    {   // LE UOVA DEI FNORD (EggGlow): un grappolo. Gelatina scura, e dentro le uova accese una accanto all'altra col tuorlo piu' chiaro: era un verde smeraldo pieno, di plastica
        float3 uq = P / 10.5 + 0.9 * sin(P.yzx / 31.0 + 1.1) + 0.35 * sin(P.zxy / 13.0); float ub = abs(sin(uq.x) * sin(uq.y) * sin(uq.z)), uf = saturate(length(fwidth(uq)) * 0.55 - 0.15);
        float uovo = smoothstep(0.10, 0.62, ub), tuorlo = smoothstep(0.62, 0.95, ub), batte = 0.80 + 0.20 * sin(T * 1.3 + P.x * 0.011 + P.y * 0.013 + P.z * 0.017), bn = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070);
        float3 uc = lerp(float3(0.05, 0.20, 0.03) * 0.10 + float3(0.10, 0.62, 0.07) * uovo * 0.30 + float3(0.55, 1.0, 0.22) * tuorlo * 0.42, float3(0.09, 0.40, 0.06) * 0.24, uf);
        return uc * batte * lerp(0.80, 1.5, bn);
    }
    if (pat == 12 && K < 0.5)
    {   // LA PELLE CHE BRILLA (il suolo di Gran Banda, funghi, meduse): non tutta uguale e piatta, ma vene e pori accesi su una pelle scura, e la luce ci scorre dentro
        float3 vp = P / 92.0; vp += 0.62 * sin(vp.yzx * 1.7 + 1.3) + 0.33 * sin(vp.zxy * 3.1 + 0.7); float vr = abs(sin(vp.x) + sin(vp.y) + sin(vp.z)), vf = saturate(fwidth(vr) * 1.2), vena = lerp(1.0 - smoothstep(0.02, 0.22, vr), 0.14, vf); float3 vq = P / 21.0 + 2.0 * sin(P.zxy / 47.0); vena = max(vena, (1.0 - vf) * smoothstep(2.25, 2.75, sin(vq.x) + sin(vq.y) + sin(vq.z)) * 0.8);
        float fv = max(E.r, max(E.g, E.b)); float onda = 0.72 + 0.28 * sin(T * 0.9 + dot(P, float3(0.004, 0.0033, 0.005)));
        float bv = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070);   // di giorno le vene si vedono appena, col buio si accendono
        return pow(E / max(fv, 1e-4), 1.6) * fv * (0.012 + 0.46 * vena * onda) * lerp(0.38, 1.05, bv);
    }
    // LA LUCE FREDDA DEGLI ANGELI (Crystal: cascate, lampade, vene): non un rettangolo bianco ma luce che scorre. Sui fianchi cade a fili, sopra s'increspa
    if (pat == 14 && K < 0.5 && E.b > E.g * 1.05 && E.b > 0.2)
    {
        float3 cn = abs(Parameters.TangentToWorld[2]); bool su = cn.z > 0.6; float2 cu = su ? P.xy : float2(cn.x > cn.y ? P.y : P.x, P.z);
        float ca = cu.x * (su ? 0.040 : 0.052), cb = su ? cu.y * 0.040 + T * 0.5 : cu.y * 0.011 + T * 2.4;
        float cr = sin(ca + 1.3 * sin(cb * 0.7 + ca * 0.5)) + sin(ca * 2.3 + 1.7 + 1.1 * sin(cb * 1.3 - ca)) + 0.6 * sin(ca * 4.7 + cb * 2.0 + 0.8 * sin(cb * 0.9));
        float lon = saturate(max(fwidth(cu.x), fwidth(cu.y) * 0.4) * 0.05), filo = lerp(pow(saturate(1.0 - abs(cr) * 0.62), 3.0), 0.26, lon), massa = lerp(saturate(0.5 + cr * 0.20), 0.5, lon);
        float notte = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070); float3 ct = pow(E / max(E.b, 1e-4), 1.8);
        return (ct * (0.10 + 0.62 * massa) + lerp(ct, 1.0, 0.65) * filo * 1.15) * lerp(0.62, 1.25, notte);
    }
    if (pat == 12 || pat == 14) { float fv = max(E.r, max(E.g, E.b)); return pow(E / max(fv, 1e-4), 1.5) * fv * lerp(0.05, 0.24, saturate(max(B.r, max(B.g, B.b)) * 1.5)); }   // coralli, funghi, meduse, cristalli: la luce viene da dentro la pelle, niente pannelli
    @STANZE@
    @SCHERMI@
    // LE LUCI NON SI SBIANCANO: un rosso molto forte sullo schermo diventava rosa pallido. La tinta si fa piena e la forza si ferma; la
    // luce che arriva sui muri la fanno le lampade vere (Terra/EyeLamps)
    { float f0 = max(E.r, max(E.g, E.b)), mi = min(E.r, min(E.g, E.b));
      if (f0 > 0.2)
      {
          float tin = saturate((f0 - mi) / f0 * 1.6 - 0.35); float3 puro = pow(E / f0, 1.9);
          // I NEON SONO TUBI: due righe accese per blocco sul fondo scuro (un anello visto da sopra), non un quadrato pieno. Da lontano la media
          if (pat == 0 && K < 0.5 && tin > 0.8 && !(E.r > E.b * 3.0 && E.g > E.r * 0.12))
          {
              float2 fb = frac(G / 4.0); float pz = max(fwidth(G.x), fwidth(G.y)) / 4.0; bool giac = abs(Parameters.TangentToWorld[2].z) > 0.6;
              float di = giac ? abs(max(abs(fb.x - 0.5), abs(fb.y - 0.5)) - 0.27) : abs(abs(fb.y - 0.5) - 0.23);
              float tubo = 1.0 - smoothstep(0.055 - pz, 0.075 + pz, di), cuore = 1.0 - smoothstep(0.0, 0.05, di), alone = exp(-di * 9.0) * 0.30;
              float3 vicino = puro * (tubo * 3.2 + alone * 1.5) + (puro * 0.6 + 0.4) * cuore * 1.3;
              // da lontano e' un pannello di vetro scuro acceso da dietro, ogni due metri il suo telaio: di giorno poco (col sole un neon e' quasi spento, prima
              // sembrava vernice rossa), al buio forte. Il giorno lo dice l'aria ("Aria": 0.10 di giorno, 0.03 di notte e sotto terra)
              float buio = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070);
              float2 gb = abs(frac(G / 16.0) - 0.5) * 2.0; float mb = max(gb.x, gb.y), vl = 1.0 - smoothstep(0.10, 0.34, pz * 0.25);
              float3 lont = puro * lerp(0.40, 1.45, buio) * lerp(0.80, (1.20 - 0.55 * mb * mb) * (1.0 - 0.85 * smoothstep(0.84, 0.92, mb)), vl);
              return lerp(vicino * lerp(0.75, 1.1, buio), lont, smoothstep(0.10, 0.30, pz));
          }
          if (pat == 0 && K < 0.5 && E.r > E.b * 3.0 && E.g > E.r * 0.12 && E.g < E.r * 0.62)
          {   // LA BRACE (le bocche dei forni, i vetri delle fonderie): il fuoco ci si muove dietro, non e' una lastra arancione
              float br = sin(P.x * 0.021 + P.y * 0.017 + T * 0.7) + sin(P.z * 0.034 - T * 1.3 + (P.x + P.y) * 0.013) + 0.7 * sin((P.x - P.y) * 0.047 + P.z * 0.061 - T * 2.1);
              puro = lerp(puro * 0.42, float3(1.0, 0.42, 0.07) * 1.25, saturate(0.42 + 0.30 * br));
          }
          E = lerp(E, puro * min(f0, 1.05) * lerp(0.62, 1.15, 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070)), tin);
      } }
    float lamp = max(E.r, max(E.g, E.b)), giu = K > 0.5 ? 8.0 : 4.0, vic = 1.0 - smoothstep(0.35, 1.1, max(fwidth(G.x), fwidth(G.y)));
    float2 ce = abs(frac(G / giu) - 0.5) * 2.0; float bo = max(ce.x, ce.y);
    float vetro = lerp(1.12, 0.55, bo * bo) * (0.93 + 0.07 * cos(G.x / giu * 6.2832 * 12.0)), telaio = smoothstep(0.86, 0.90, bo);
    float pan = lerp(0.72, vetro * (1.0 - telaio * 0.97), vic);
    float bianca = saturate(1.95 - (lamp - min(E.r, min(E.g, E.b))) / max(lamp, 1e-3) * 2.2) * step(0.5, lamp);
    if (bianca > 0.0 && pat == 0)
    {   // LE LAMPADE BIANCHE: una plafoniera. Telaio di ferro, vetro smerigliato appena tinto e dietro due tubi: prima era un quadrato bianco e basta
        float buio = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070); float2 fl = frac(G / giu);
        float dt = (abs(fl.y - 0.5) - 0.20) / 0.055, tubo = exp(-dt * dt) * smoothstep(0.10, 0.17, fl.x) * (1.0 - smoothstep(0.83, 0.90, fl.x));
        float3 ti = pow(E / max(lamp, 1e-3), 1.7), plaf = (ti * lerp(0.34, 0.20, bo * bo) + lerp(ti, 1.0, 0.7) * tubo * 1.5) * (1.0 - telaio * 0.985);
        float3 lb = min(lamp, 1.0) * lerp(ti * 0.52, plaf, vic) * lerp(1.0, 2.1, buio);
        return lerp(E * pan * 0.7, lb, bianca);
    }
    return E * lerp(1.0, pan * 0.7, saturate(lamp * 3.0 - 0.3));
}
float3 v = B / max(max(B.r, max(B.g, B.b)), 1e-3);
float g = dot(v, 0.3333); v = saturate(lerp(g.xxx, v, 1.9));
float x = frac(P.x / 2600.0 - T * 0.16), fascia = smoothstep(0.86, 0.985, x) * (1.0 - smoothstep(0.985, 1.0, x));
float onda = K * saturate(COD) * fascia * fascia * Q.y * ((1.0 - Q.x) * 1.4 + step(0.86, Q.z) * 0.9);
// le lampade da vicino: tanti cubetti accesi uno per uno, coi solchi bui; da lontano (Q.y = 0) la luce piena di prima
float forte = max(E.r, max(E.g, E.b));
float3 lampada = E * (LI > 0.5 ? (0.86 + 0.16 * Q.z) * lerp(LI > 1.5 ? 1.0 : 0.84, 1.0, Q.x) : (0.5 + 0.55 * Q.z) * lerp(0.12, 1.0, Q.x)) / (1.0 + 0.4 * max(forte - 1.0, 0.0));
return lerp(E, lampada, Q.y) + (v * 0.32 + B * 1.4) * Q.w * COD * (1.0 + 0.7 * K) + (v + 0.25) * onda;"""
# LE STANZE DIETRO LE FINESTRE ACCESE (solo nel mondo): non piu' un quadrato color crema. Lo sguardo entra: una stanza larga 3 m e fonda
# 2,6, ognuna con la sua luce (calda, bianca, lo schermo blu, spenta), i quadri in fondo, le tende, il telaio. Non costa geometria.
# GLI SCHERMI E LE CONSOLLE (ConsoleLit, ScreenBlue, ScreenPink) erano quadrati di tinta unita, come stoffa. Ora ogni blocco e' un monitor: cornice nera con
# gli angoli tondi, vetro scuro, righe di scansione e dentro una cosa diversa (onda, righe di testo che scorrono, barre, radar, mappa). I quadri elettrici
# (Electronics) hanno le spie che lampeggiano. Da lontano resta la luce media, senza sfarfallio.
SCHERMI = """if (pat == 17)
    {
        #define HV(p) frac(sin(dot((p), float2(12.9898, 78.233))) * 43758.5453)
        float e0 = max(E.r, max(E.g, E.b)); float2 sb = G / (K > 0.5 ? 8.0 : 4.0), si = floor(sb), sf = sb - si; float sp = max(fwidth(sb.x), fwidth(sb.y)), sv = 1.0 - smoothstep(0.035, 0.13, sp);
        if (e0 > 0.3)
        {
            float sh = HV(si), aa = sp * 1.4 + 0.004, t5 = floor(frac(sh * 7.31) * 5.0), lin = 0.0; float2 s = (sf - 0.06) / 0.88; float3 ct = pow(E / e0, 1.6);
            float2 an = max(abs(sf - 0.5) - 0.40, 0.0); float vetro = 1.0 - smoothstep(0.040, 0.050 + sp, length(an));
            if (t5 < 1.0) { float y = 0.5 + 0.24 * sin(s.x * 11.0 + T * 2.0 + sh * 40.0) * sin(s.x * 3.3 - T * 0.7) + 0.05 * sin(s.x * 47.0 + T * 9.0), d = abs(s.y - y); lin = 1.0 - smoothstep(0.012, 0.022 + aa, d) + exp(-d * 13.0) * 0.30; }
            else if (t5 < 2.0) { float rr = s.y * 13.0, rg = floor(rr) + floor(T * 1.4 + sh * 50.0), fy = frac(rr); lin = step(s.x, 0.22 + 0.70 * HV(float2(rg, 3.7))) * step(0.05, s.x) * step(0.24, fy) * step(fy, 0.74) * step(0.32, HV(float2(floor(s.x * 26.0), rg))) * 0.95; }
            else if (t5 < 3.0) { float bc = floor(s.x * 9.0), bx = frac(s.x * 9.0), alt = 0.16 + 0.70 * (0.5 + 0.5 * sin(T * (0.7 + 1.8 * HV(float2(bc, sh))) + bc * 2.1 + sh * 20.0)); lin = step(0.14, bx) * step(bx, 0.86) * step(0.95 - alt, s.y) * step(s.y, 0.95) * (frac(s.y * 15.0) > 0.28 ? 1.0 : 0.15) * lerp(0.55, 1.0, s.y < 0.98 - alt ? 1.0 : 0.4); }
            else if (t5 < 4.0) { float2 q = s - 0.5; float r = length(q) * 2.15, a = frac(atan2(q.y, q.x) / 6.2832 - T * 0.22 + sh); lin = r < 1.0 ? (1.0 - smoothstep(0.012, 0.020 + aa * 2.0, abs(frac(r * 3.0 + 0.5) - 0.5) / 3.0)) * 0.55 + pow(a, 7.0) * 0.75 + step(0.965, HV(floor(s * 17.0) + si)) * pow(a, 2.0) * 1.4 : 0.0; }
            else { float mn = sin(s.x * 6.0 + sh * 30.0 + 1.3 * sin(s.y * 5.0 + T * 0.12)) + sin(s.y * 7.0 + sh * 11.0 + 1.1 * sin(s.x * 6.0 - T * 0.09)); lin = (1.0 - smoothstep(0.05, 0.11 + aa * 9.0, abs(frac(mn * 2.2) - 0.5))) * 0.62 + (max(abs(s.x - 0.62), abs(s.y - 0.38)) < 0.035 ? step(0.4, frac(T * 1.1)) * 1.3 : 0.0); }
            float2 gg = abs(frac(s * 8.0) - 0.5); float gr = smoothstep(0.455 - aa * 4.0, 0.5, max(gg.x, gg.y)) * 0.16, scan = lerp(1.0, 0.86 + 0.14 * cos(s.y * 250.0), 1.0 - smoothstep(0.004, 0.012, sp));
            float bu = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070), vg = 1.0 - 0.55 * dot(s - 0.5, s - 0.5) * 2.0; float3 vic5 = ct * (0.085 + gr) + lerp(ct, 1.0, 0.28) * lin * 1.15, lon5 = ct * 0.34;
            return lerp(lon5 * lerp(0.6, vetro, 0.6), vic5 * scan * vg * vetro, sv) * min(e0, 1.1) * lerp(0.95, 1.45, bu);
        }
        float2 lc = sf * 8.0, li = floor(lc) + si * 8.0, lf = abs(frac(lc) - 0.5); float l1 = HV(li), l2 = HV(li + 7.7);
        if (l1 > 0.90) { float3 cs = l2 < 0.5 ? float3(0.10, 1.0, 0.30) : (l2 < 0.82 ? float3(1.0, 0.50, 0.06) : float3(1.0, 0.07, 0.04)); return E + cs * (1.0 - smoothstep(0.17, 0.25 + sp * 4.0, max(lf.x, lf.y))) * step(0.35, frac(T * (0.25 + 1.3 * l2) + l2 * 9.0)) * sv * 1.5; }
        return E;
    }"""
STANZE = """if (pat == 9 && K < 0.5 && E.r > E.b * 2.0)
    {
        float3 fn = Parameters.TangentToWorld[2], an = abs(fn), vd = -Parameters.CameraVector;
        if (an.z < 0.6)
        {
            bool dx = an.x > an.y; float2 uv = float2(dx ? P.y : P.x, P.z), d = float2(dx ? vd.y : vd.x, vd.z); float prof = max(abs(dx ? vd.x : vd.y), 0.14);
            float3 id = float3(floor(uv / float2(300.0, 350.0)), floor((dx ? P.x : P.y) / 400.0 + (dx ? 0.3 : 0.7)));
            #define HW(a) frac(sin(dot(id, float3(12.9898, 78.233, 37.719)) + (a) * 17.13) * 43758.5453)
            float pxl = max(fwidth(uv.x), fwidth(uv.y)), da = 1.0 - smoothstep(6.0, 26.0, pxl);
            float fu = uv.x - id.x * 300.0, tb = 260.0 / prof, ts = (d.x > 0 ? 300.0 - fu : fu) / max(abs(d.x), 1e-3); bool fondo = tb <= ts; float t = min(tb, ts);
            float su = saturate(0.5 + d.y * t / 260.0), bu = saturate((fu + d.x * t) / 300.0), pr = saturate(prof * t / 260.0), h = HW(1.0);
            float3 tinta = h < 0.62 ? float3(1.0, 0.50, 0.17) : (h < 0.82 ? float3(1.0, 0.74, 0.46) : float3(0.30, 0.55, 1.0));
            float forza = HW(2.0) < 0.34 ? 0.05 : (h < 0.82 ? 0.55 + 0.75 * HW(3.0) : 0.45 + 0.12 * sin(T * 7.0 + h * 90.0) * sin(T * 2.3 + h * 40.0));
            float lum = (fondo ? 1.0 : 0.72) * lerp(0.30, 1.35, su * su) * lerp(1.0, 0.72, pr);
            if (fondo) { float ce = floor(bu * 5.0); float q = frac(sin(ce * 41.3 + h * 97.0) * 4375.5); lum *= lerp(0.93, lerp(0.42, 1.12, q), da); }
            float w = 0.10 + 0.32 * HW(5.0), lt = min(fu, 300.0 - fu) / 300.0, tenda = HW(6.0) < 0.55 ? 1.0 - smoothstep(w - 0.012, w + 0.012, lt) : 0.0;
            lum = lerp(lum, 0.46 + 0.16 * da * sin(uv.x * 0.42 + 2.0 * sin(uv.x * 0.09)), tenda);
            float2 m = abs(frac(uv / 100.0) - 0.5) * 100.0; float tel = smoothstep(46.0 - pxl, 46.6 + pxl, max(m.x, m.y));   // il telaio, un vetro ogni metro
            return tinta * forza * lum * lerp(1.0, 0.10, tel * lerp(0.35, 1.0, da)) * 1.35;
        }
    }"""
# DI NOTTE LA CITTA' SI ACCENDE: un vetro scuro su tre diventa una stanza illuminata (una alla volta, quando fa buio); di giorno torna scuro
NOTTE = """if (LI < 0.5 && K < 0.5 && (int)round(PAT) == 9)
{
    float3 wn = abs(Parameters.TangentToWorld[2]); bool wx = wn.x > wn.y; float buio = 1.0 - saturate((AR.g / 0.93 - 0.030) / 0.070);
    float3 wi = float3(floor(float2(wx ? P.y : P.x, P.z) / float2(300.0, 350.0)), floor((wx ? P.x : P.y) / 400.0 + (wx ? 0.3 : 0.7)));
    if (wn.z < 0.6 && frac(sin(dot(wi, float3(12.9898, 78.233, 37.719)) + 136.0) * 43758.5453) < 0.36 * buio) { E = float3(1.0, 0.70, 0.35); LI = 1.0; }
}"""
# IL RILIEVO: i cubetti non sono disegnati, sono scolpiti. Ognuno ha la sua altezza (quasi meta' a filo, gli altri piu' in dentro): lo sguardo ci entra (si segue il raggio di
# casella in casella, al massimo sei), si vedono i fianchi, e il SOLE (MPC_Planet "Sole": xyz verso il sole, w quanto e' forte) ci
# butta le ombre. Ogni cubetto e' un filo storto, cosi' prende la luce a modo suo. Da lontano torna liscio da solo.
# esce: xyz la normale, w quanta luce arriva; "Dove" = il posto sulla faccia dopo essere entrati, z = 1 se e' un fianco
RILIEVO = """
@DERIVATE@
float2 fw = abs(u1) + abs(u2); float w = max(fw.x, fw.y);
// la grana finissima di sotto (crepe, graffi) resta appena accennata: comanda il cubetto
// e solo nella luce: lo sguardo entra nei cubetti con la faccia vera (ng), se no i loro bordi vengono ondulati, come sciolti
bool li = LI > 0.5 && LI < 1.5, pi = LI > 1.5;   // levigato, piatto
float3 ng = normalize(NG), n = normalize(lerp(ng, normalize(N), pi ? 0.0 : (li ? 0.10 : 0.4))); Dove = float3(U, 0);
float amp = AMP * (K > 0.5 ? 0.42 : 1.0) * (pi || li ? 0.0 : 1.0);   // levigato: niente cubetti in dentro (sui soffitti sembravano pezzi mancanti): facce pulite
float so = li ? 0.76 : 0.42;   // quanti cubetti stanno a filo: levigato, tre su quattro
if (w < 1e-7) { return float4(n, 1); }
float3 p1 = ddx(P), p2 = ddy(P);
float3 a = cross(p2, ng), b = cross(ng, p1);
float gs = dot(p1, a) < 0 ? -1.0 : 1.0;
float3 tx = (a * u1.x + b * u2.x) * gs, ty = (a * u1.y + b * u2.y) * gs;
float m = rsqrt(max(max(dot(tx, tx), dot(ty, ty)), 1e-12)); tx *= m; ty *= m;
#define HH(p) frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453)
// cinque altezze: a filo, e poi 6, 18, 32, 50 centesimi di cubetto; per terra meno (ci si cammina)
#define LIV(c) (ceil(saturate((HH((c) + 11.0) - so) / (1.0 - so)) * 4.0) * 0.25)
#define ALTO(c) (-D * LIV(c) * sqrt(LIV(c)))
float vicino = 1.0 - smoothstep(0.06, 0.34, w);
float D = lerp(0.5, 0.19, smoothstep(0.6, 0.8, ng.z)) * vicino * amp;
float2 pos = U, cas = floor(U), lato = 0; float z = 0;
if (D > 0.004)
{
    float3 v = normalize(P); float3 d = float3(dot(v, tx), dot(v, ty), min(dot(v, ng), -0.16));
    float2 sg = float2(d.x < 0 ? -1.0 : 1.0, d.y < 0 ? -1.0 : 1.0), ad = max(abs(d.xy), 1e-4);
    float h = ALTO(cas);
    [loop] for (int i = 0; i < 6; ++i)
    {
        if (h >= z - 1e-4) { break; }
        float2 tb = select(sg > 0, cas + 1.0 - pos, pos - cas) / ad;
        float t = min(tb.x, tb.y), tf = (z - h) / -d.z;
        if (tf <= t) { pos += d.xy * tf; z = h; break; }
        pos += d.xy * t; z += d.z * t;
        float2 ax = tb.x < tb.y ? float2(1, 0) : float2(0, 1);
        cas += ax * sg; h = ALTO(cas);
        if (h > z) { lato = -ax * sg; break; }
    }
}
float2 f = saturate(pos - cas); bool fianco = dot(abs(lato), 1) > 0.5;
// l'ombra: dal punto verso il sole, tre caselle
float om = 0; float3 L = float3(dot(SOLE.xyz, tx), dot(SOLE.xyz, ty), dot(SOLE.xyz, ng));
if (D > 0.004 && SOLE.w > 0.01 && L.z > 0.03)
{
    float2 sl = float2(L.x < 0 ? -1.0 : 1.0, L.y < 0 ? -1.0 : 1.0), al = max(abs(L.xy), 1e-4);
    float2 c = fianco ? cas + lato : cas, q = clamp(pos, c + 0.001, c + 0.999); float zz = z;
    [loop] for (int j = 0; j < 3; ++j)
    {
        if (zz >= 0) { break; }
        float2 tb = select(sl > 0, c + 1.0 - q, q - c) / al; float t = min(tb.x, tb.y);
        q += L.xy * t; zz += L.z * t; c += (tb.x < tb.y ? float2(1, 0) : float2(0, 1)) * sl;
        om = max(om, saturate((ALTO(c) - zz) * 9.0));
    }
}
float2 bordo = min(f, 1.0 - f);
// il buio negli angoli: quanto sono piu' alti i quattro vicini, e quanto si e' vicini a loro
float buio = 0;
if (D > 0.004)
{
    float2 cb = fianco ? cas + lato : cas;
    float4 su = saturate((float4(ALTO(cb - float2(1, 0)), ALTO(cb + float2(1, 0)), ALTO(cb - float2(0, 1)), ALTO(cb + float2(0, 1))) - z) * 4.0);
    float4 a4 = su * (1.0 - smoothstep(0.0, 0.62, float4(f.x, 1.0 - f.x, f.y, 1.0 - f.y)));
    buio = 1.0 - (1.0 - a4.x) * (1.0 - a4.y) * (1.0 - a4.z) * (1.0 - a4.w);
}
// da vicino il solco nero lascia il posto allo spigolo vero (CUBO lo disegna, qui si schiarisce)
float solco = smoothstep(0.0, 0.07 + w * 0.9, min(bordo.x, bordo.y));
float forza = lerp(0.55, 1.0, saturate(amp));
float luce = (1.0 - 0.58 * forza * om * SOLE.w) * (1.0 - 0.56 * forza * buio) * (fianco ? lerp(1.0, 0.68, vicino) : 1.0);
luce *= 1.0 + 0.17 * vicino * amp;   // in media resta la stessa luce del muro liscio di lontano: niente stacco
luce *= lerp(1.0, (fianco ? 1.0 : lerp(pi ? 1.04 : (li ? 0.985 : 0.86), 1.04, solco)) / lerp(pi ? 1.04 : (li ? 0.97 : 0.50), 1.04, solco), vicino);
float vic = 1.0 - smoothstep(0.10, 0.34, w); float rr = li ? 0.26 : 0.13, tondo = pi ? 0.0 : (li ? 0.05 : 0.8), storto = pi ? 0.0 : (li ? 0.012 : 0.16);
float2 sm = smoothstep(1.0 - rr, 1.0, f) - smoothstep(1.0 - rr, 1.0, 1.0 - f);
float2 st = float2(HH(cas + 5.0), HH(cas + 23.0)) - 0.5;
if (li)
{   // levigato: lo spigolo tondo e il filo d'ombra stanno sul BLOCCO intero (quattro cubetti), i cubetti dentro sono il suo disegno.
    // i pezzi piccoli (armi, mobili) non hanno blocchi: solo un accenno su ogni cubetto
    float lb = AMP < 0.5 ? 1.0 : (K > 0.5 ? 8.0 : 4.0), wb = w / lb; float2 fb = frac(pos / lb);
    float vb = 1.0 - smoothstep(0.05, 0.22, wb), ra = AMP < 0.5 ? 0.22 : 0.09;
    float2 sb = smoothstep(1.0 - ra, 1.0, fb) - smoothstep(1.0 - ra, 1.0, 1.0 - fb);
    n = normalize(n + (tx * sb.x + ty * sb.y) * (AMP < 0.5 ? 0.20 : 0.20) * vb);   // (gli spigoli veri, che sporgono, li taglia Terra/EyeVoxelWorld.cpp: qui resta un accenno fra blocco e blocco)
    float2 db = min(fb, 1.0 - fb);
    luce *= lerp(1.0, lerp(AMP < 0.5 ? 0.93 : 0.90, 1.01, smoothstep(0.0, 0.018 + wb * 0.9, min(db.x, db.y))), vb);
}
float3 nn = fianco ? normalize(lato.x * tx + lato.y * ty + 0.22 * n) : normalize(n + (tx * sm.x + ty * sm.y) * tondo * vic + (tx * st.x + ty * st.y) * storto * vic);
// lo spigolo che guarda in su prende la luce del cielo anche all'ombra
if (!fianco && !pi) { luce *= 1.0 + 0.55 * vic * saturate(dot(tx * sm.x + ty * sm.y, float3(0, 0, 1))) + 0.10 * vic * smoothstep(0.7, 1.0, n.z) * max(abs(sm.x), abs(sm.y)); }
Dove = float3(fianco ? pos - lato * 0.3 : pos, fianco ? 1 : 0);
return float4(nn, luce);"""
# I DISEGNI DEI BLOCCHI, rifatti a cubetti: ogni cubetto ha UN colore (prima mattonelle, crepe e grana erano piu' fini dei cubetti e
# li sporcavano). D = in che cubetto siamo (dopo il rilievo), quattro cubetti per blocco; PAT = il disegno (EyeTerra::BlockPattern).
# Da lontano, quando un cubetto e' meno di un punto, il disegno si spegne piano nel suo colore medio: niente formicolio.
DISEGNO = """
float3 c = pow(max(VC.rgb, 0.0001), 2.2); int pat = (int)round(PAT);
float2 fw = abs(ddx(U)) + abs(ddy(U)); float w = max(fw.x, fw.y);
bool su = N.z > 0.5, lato = abs(N.z) < 0.5;
float2 cu = floor(D.xy), id = K > 0.5 ? floor(cu * 0.5) : cu, bl = floor(id / 4.0), ic = id - bl * 4.0;   // ic.y = 0 in alto
#define HC(p, a, b) frac(sin(dot(p, float2(a, b))) * 43758.5453)
float g = HC(cu, 127.1, 311.7), h = HC(bl, 12.9898, 78.233);
if (LI > 0.5 && LI < 1.5) { g = 0.5 + (g - 0.5) * 0.55; h = 0.5 + (h - 0.5) * 0.7; }   // levigato: niente sale e pepe, il disegno resta
float2 q = id * 0.27, qi = floor(q), qf = q - qi; qf = qf * qf * (3.0 - 2.0 * qf);
float n1 = lerp(lerp(HC(qi, 27.1, 61.7), HC(qi + float2(1, 0), 27.1, 61.7), qf.x), lerp(HC(qi + float2(0, 1), 27.1, 61.7), HC(qi + float2(1, 1), 27.1, 61.7), qf.x), qf.y);
q = id * 0.075; qi = floor(q); qf = q - qi; qf = qf * qf * (3.0 - 2.0 * qf);
float nb = lerp(lerp(HC(qi, 53.1, 97.3), HC(qi + float2(1, 0), 53.1, 97.3), qf.x), lerp(HC(qi + float2(0, 1), 53.1, 97.3), HC(qi + float2(1, 1), 53.1, 97.3), qf.x), qf.y);
float bordo = (ic.x < 0.5 || ic.x > 2.5 || ic.y < 0.5 || ic.y > 2.5) ? 1.0 : 0.0, ang = ((ic.x < 0.5 || ic.x > 2.5) && (ic.y < 0.5 || ic.y > 2.5)) ? 1.0 : 0.0;
float t = 0.94 + h * 0.10 + (g - 0.5) * 0.10, med = 1.0; float3 col = c * t;
if (pat == 1)
{   // mattoni: file sfalsate, lunghi due cubetti, ognuno il suo rosso; ogni tanto uno bruciato
    float riga = id.y, m = HC(float2(floor((id.x + (frac(riga * 0.5) > 0.25 ? 1.0 : 0.0)) * 0.5), riga), 41.3, 289.1);
    col = c * (0.72 + m * 0.42 + (g - 0.5) * 0.08) * (m > 0.93 ? 0.62 : 1.0) * lerp(0.86, 1.06, nb); med = 0.92;
}
else if (pat == 2)
{   // assi: una per fila, lunghe, con le venature e qualche nodo
    float a = HC(float2(floor((id.x + HC(float2(id.y, 3.0), 9.1, 5.7) * 9.0) / 9.0), id.y), 91.7, 13.1);
    col = c * (0.74 + a * 0.40) * (0.96 + 0.08 * sin(id.x * 0.9 + a * 20.0)) * (g > 0.97 ? 0.62 : 1.0); med = 0.94;
}
else if (pat == 3)
{   // lamiera: piastre pulite col bordo piu' scuro e i rivetti che brillano agli angoli
    col = c * (0.97 + h * 0.08 + (g - 0.5) * 0.05) * (bordo > 0.5 ? 0.86 : 1.03); col = ang > 0.5 ? c * 1.28 + 0.02 : col; med = 0.96;
}
else if (pat == 4)
{   // piastrelle: due cubetti per lato, appena a scacchi
    float2 p2 = floor(id * 0.5); float s = frac((p2.x + p2.y) * 0.5) > 0.25 ? 1.0 : 0.0, m = HC(p2, 17.3, 71.9);
    col = c * (0.94 + s * 0.07 + (m - 0.5) * 0.08 + (g - 0.5) * 0.05); med = 0.97;
}
else if (pat == 5)
{   // roccia: masse chiare e scure, strati sui fianchi, crepe fatte di cubetti
    float st = lato ? 0.08 * sin(id.y * 0.8 + n1 * 5.0) : 0.0, cr = abs(n1 - 0.5) < 0.035 ? 0.62 : 1.0;
    col = c * (0.44 + n1 * 0.26 + (g - 0.5) * 0.12 + st) * cr * (0.86 + nb * 0.3); med = 0.56;
}
else if (pat == 6)
{   // erba: fili chiari e scuri, chiazze gialle; sui fianchi la zolla con la frangia che scende
    float3 e = c * (0.70 + g * 0.46) * (0.84 + n1 * 0.3); e = lerp(e, e * float3(1.28, 1.14, 0.6), smoothstep(0.62, 0.9, nb) * 0.55 + (g > 0.95 ? 0.4 : 0.0));
    float3 te = float3(0.17, 0.11, 0.065) * (0.76 + g * 0.42) * (0.84 + n1 * 0.3);
    col = su ? e : (lato && ic.y < 0.5 + step(0.52, HC(float2(id.x, bl.y), 57.1, 3.7)) ? e : te); med = 0.92;
    if (!su) { return lerp(col, te, smoothstep(0.6, 1.4, w)); }
}
else if (pat == 7) { col = c * (0.95 + (g - 0.5) * 0.12 + (su ? 0.07 * sin(id.x * 1.1 + id.y * 0.35 + n1 * 5.0) : 0.0)); med = 0.95; }   // sabbia increspata
else if (pat == 8)
{   // cemento: gettate larghe, colature a cubetti sui fianchi, qualche macchia
    float co = HC(float2(id.x, floor(id.y / 13.0)), 12.7, 4.1), fino = HC(float2(id.x, floor(id.y / 13.0)), 3.3, 8.9) * 13.0;
    float goc = lato && co > 0.80 && (id.y - floor(id.y / 13.0) * 13.0) < fino ? 0.86 : 1.0;
    col = c * (0.93 + (g - 0.5) * 0.09 + h * 0.05) * goc * lerp(1.02, 0.80, smoothstep(0.55, 0.85, nb)); med = 0.94;
}
else if (pat == 9)
{   // vetro: riflessi in diagonale, montanti sottili
    float d = frac((id.x + id.y + h * 6.0) / 11.0); col = c * (d < 0.18 ? 1.5 : (d > 0.27 && d < 0.36 ? 1.25 : 0.95)); col *= ic.x < 0.5 ? 0.72 : 1.0; med = 1.02;
}
else if (pat == 10)
{   // cassa: cornice e traversa piu' scure
    col = c * (0.92 + HC(float2(id.y, bl.x), 7.7, 3.1) * 0.12) * (bordo > 0.5 ? 0.66 : (abs(ic.x - ic.y) < 0.5 ? 0.76 : 1.0)); med = 0.78;
}
else if (pat == 11)
{   // strisce di pericolo, un poco consumate
    float s = frac((id.x + id.y) / 4.0); col = s < 0.49 ? c * (0.94 + g * 0.1) : float3(0.022, 0.021, 0.02) * (0.8 + g * 0.5); if (g > 0.965) { col = float3(0.12, 0.11, 0.10); }
    return lerp(col, c * 0.55, smoothstep(0.6, 1.4, w));
}
else if (pat == 12)
{   // carne: vene di cubetti scuri, pori
    float v = abs(sin(id.x * 0.9 + n1 * 7.0) * cos(id.y * 0.7 + nb * 6.0)); col = c * (0.84 + n1 * 0.34) * (g > 0.93 ? 0.7 : 1.0);
    col = v < 0.10 ? lerp(col, float3(0.08, 0.005, 0.01), 0.75) : col + (n1 > 0.75 ? float3(0.05, 0.012, 0.012) : 0.0); med = 0.92;
}
else if (pat == 13)
{   // ruggine: chiazze arancio sulla lamiera
    float m = step(0.5, n1 * 0.75 + nb * 0.35 + (g - 0.5) * 0.28); float3 ru = float3(0.32, 0.105, 0.036) * (0.68 + g * 0.55);
    col = lerp(c * (0.92 + (g - 0.5) * 0.1) * (bordo > 0.5 ? 0.86 : 1.0), ru, m); return lerp(col, lerp(c * 0.92, float3(0.30, 0.1, 0.034), 0.5), smoothstep(0.6, 1.4, w));
}
else if (pat == 14) { col = c * (0.95 + (g - 0.5) * 0.07) * (g > 0.965 ? 1.22 : 1.0); col = abs(n1 - 0.5) < 0.03 ? col * float3(0.74, 0.88, 1.0) : col; med = 0.95; }   // neve e ghiaccio
else if (pat == 15)
{   // asfalto: grana fitta, qualche sasso chiaro, crepe a cubetti, toppe
    col = c * (0.55 + (g - 0.5) * 0.10) * (g > 0.94 ? 1.35 : 1.0) * (abs(n1 - 0.5) < 0.022 ? 0.66 : 1.0) * lerp(0.86, 1.1, nb); med = 0.54;
}
else if (pat == 16) { col = c * (0.62 + g * 0.62) * (0.86 + n1 * 0.28); if (g < 0.12) { col = c * 0.34; } med = 0.90; }   // foglie
else if (pat == 17)
{   // circuiti: piste di rame dritte, con le piazzole
    float r1 = HC(float2(floor(id.y * 0.5), bl.x), 91.7, 13.3), r2 = HC(float2(floor(id.x * 0.5), bl.y), 17.9, 43.1);
    float pi = (r1 > 0.62 && frac(id.y * 0.5) < 0.25) || (r2 > 0.72 && frac(id.x * 0.5) < 0.25) ? 1.0 : 0.0;
    col = c * (0.84 + (g - 0.5) * 0.1); col = lerp(col, float3(0.50, 0.29, 0.075) * (0.85 + g * 0.4), pi * 0.85); med = 0.9;
}
else if (pat == 18) { col = c * (0.93 + (frac((cu.x + cu.y) * 0.5) > 0.25 ? 0.07 : -0.03) + (g - 0.5) * 0.06); med = 0.95; }   // tessuto: trama e ordito
else if (pat == 19)
{   // carta da parati: righe larghe e fiorellini
    float s = frac(id.x * 0.25) < 0.49 ? 0.86 : 1.0; float2 fi = id - floor(id / 8.0) * 8.0; bool fio = abs(fi.x - 5.0) + abs(fi.y - (frac(floor(id.x / 8.0) * 0.5) > 0.25 ? 5.0 : 2.0)) < 1.5;
    col = c * s * (0.95 + (g - 0.5) * 0.05); if (fio) { col = c * float3(1.35, 0.7, 0.55); } med = 0.93;
}
col = lerp(col, c * med, smoothstep(0.55, 1.5, w));
return max(col * (su ? 1.05 : (N.z < -0.5 ? 0.82 : 1.0)), 0.0);"""
# (Claude di Manu) LE SUPERFICI VERE (stile "LEVIGATO", quello di sempre): ogni disegno ha la sua texture fatta da noi (Tools/texture_mondo.py:
# mattoni, assi, lamiera, marmo, roccia, erba, cemento...), che continua da un blocco all'altro. Lo sguardo entra nel rilievo, il sole
# ci butta le ombre, da vicino c'e' una grana piu' fine e da lontano grandi chiazze: la ripetizione non si legge. Sotto restano i blocchi.
# esce: rgb = il colore, w = quanta luce arriva (fughe buie); VN = la normale; VR = ruvidezza e metallo
VERO_MURO = """
VN = NG; VR = float2(0.7, 0);
if (!(LI > 0.5 && LI < 1.5)) { return float4(0, 0, 0, 1); }
const float TL[25] = { 200, 200, 150, 200, 200, 320, 160, 260, 400, 200, 200, 200, 210, 200, 300, 320, 150, 100, 50, 100, 200, 300, 160, 260, 150 };
const float DP[25] = { 0.4, 1.4, 0.7, 1.6, 0.0, 7.0, 4.0, 3.0, 0.8, 1.2, 2.6, 0.0, 3.0, 1.4, 2.0, 1.0, 5.0, 0.6, 0.0, 0.0, 3.0, 2.0, 4.0, 1.0, 1.0 };
const float NF[25] = { 0.8, 1.0, 0.8, 1.0, 0.8, 1.1, 1.0, 0.9, 0.9, 0.7, 1.0, 0.8, 1.0, 1.0, 0.8, 0.8, 1.0, 0.9, 0.8, 0.8, 1.0, 1.0, 1.1, 1.0, 0.9 };
int pat = clamp((int)round(PAT), 0, 24);
if (pat == 0 && K > 0.5) { pat = 21; }
float3 c = pow(max(VC.rgb, 0.0001), 2.2); float forte = max(c.r, max(c.g, c.b));
c *= clamp(0.10 / max(forte, 0.001), 1.0, 2.2);
@ASSI@
float3 nl = normalize(float3(dot(NG, ax), dot(NG, ay), dot(NG, az))), vv = normalize(R), vl = float3(dot(vv, ax), dot(vv, ay), dot(vv, az));
float3 sl = float3(dot(SOLE.xyz, ax), dot(SOLE.xyz, ay), dot(SOLE.xyz, az));
float3 bb = pow(abs(nl), 8.0); bb /= (bb.x + bb.y + bb.z);
if (pat == 8 && forte < 0.062)
{   // IL BRUCIATO (Scorched): era nero pece, un muro bombardato sembrava una scacchiera. Ora e' fuliggine a chiazze, cenere chiara dove il fuoco ha lavato
    float2 su = abs(nl.z) > 0.6 ? P.xy : (abs(nl.x) > abs(nl.y) ? P.yz : P.xz); float3 f1 = ddx(P), f2 = ddy(P);
    float2 sx = abs(nl.z) > 0.6 ? f1.xy : (abs(nl.x) > abs(nl.y) ? f1.yz : f1.xz), sy = abs(nl.z) > 0.6 ? f2.xy : (abs(nl.x) > abs(nl.y) ? f2.yz : f2.xz);
    float fu = TB.SampleGrad(TBSampler, float3(su / 410.0, 0), sx / 410.0, sy / 410.0).b * 0.55 + TB.SampleGrad(TBSampler, float3(su / 1370.0 + 0.3, 0), sx / 1370.0, sy / 1370.0).b * 0.45;
    c = lerp(float3(0.046, 0.041, 0.037), float3(0.270, 0.248, 0.222), smoothstep(0.585, 0.695, fu));
}
float dist = length(R), gr = clamp(CP / 25.0, 1.0, 3.0); bool piatto = max(bb.x, max(bb.y, bb.z)) > 0.97;
float3 q1 = ddx(@PRECISO@), q2 = ddy(@PRECISO@), col = 0, nn = 0; float2 rm = 0; float lu = 0;
for (int i = 0; i < 3; ++i)
{
    float w = i == 0 ? bb.x : (i == 1 ? bb.y : bb.z);
    if (w < 0.05) { continue; }
    float3 tx = i == 0 ? float3(0, 1, 0) : float3(1, 0, 0), ty = i == 2 ? float3(0, 1, 0) : float3(0, 0, -1);
    int s = pat == 6 && i != 2 ? 20 : pat;
    float t = TL[s] * gr; float2 uv = float2(dot(P, tx), dot(P, ty)) / t, dx = float2(dot(q1, tx), dot(q1, ty)) / t, dy = float2(dot(q2, tx), dot(q2, ty)) / t;
    float2 uv0 = uv; float vic = (1.0 - smoothstep(700.0, 1700.0, dist)) * (piatto ? 1.0 : 0.0), ombra = 0, h = 0.5;
    if (vic > 0.01 && DP[s] > 0.05)
    {   // lo sguardo entra nel rilievo: dodici passi e poi il punto giusto fra gli ultimi due
        float3 d = float3(dot(vl, tx), dot(vl, ty), min(dot(vl, nl), -0.22));
        float2 tot = d.xy / -d.z * DP[s] * gr * vic / t; float pr = 1.0, z = 1.0; float hh = 1.0;
        [loop] for (int j = 1; j <= 12; ++j)
        {
            z = 1.0 - j / 12.0; hh = TB.SampleGrad(TBSampler, float3(uv0 + tot * (j / 12.0), s), dx, dy).b;
            if (hh >= z) { float a = pr, b = hh - z; float f = a / max(a + b, 1e-4); uv = uv0 + tot * ((j - 1 + f) / 12.0); h = 1.0 - (j - 1 + f) / 12.0; break; }
            pr = z - hh;
        }
        float lz = dot(sl, nl);
        if (SOLE.w > 0.01 && lz > 0.04)
        {
            float2 pl = float2(dot(sl, tx), dot(sl, ty)) / max(lz, 0.15) * DP[s] * gr / t; float su = 1.0 - h;
            [loop] for (int k = 1; k <= 5; ++k) { float e = k / 5.0 * su; ombra = max(ombra, saturate((TB.SampleGrad(TBSampler, float3(uv + pl * e, s), dx, dy).b - (h + e)) * 7.0)); }
            ombra *= vic * SOLE.w;
        }
    }
    float4 A = TA.SampleGrad(TASampler, float3(uv, s), dx, dy), B = TB.SampleGrad(TBSampler, float3(uv, s), dx, dy);
    float2 nx = (B.xy * 2.0 - 1.0) * NF[s];
    // la grana da vicino, le chiazze da lontano
    float fi = 1.0 - smoothstep(150.0, 600.0, dist);
    if (fi > 0.01 && s != 9) { float4 g = TB.SampleGrad(TBSampler, float3(uv * 5.3, 0), dx * 5.3, dy * 5.3); nx += (g.xy * 2.0 - 1.0) * 0.35 * fi; A.rgb *= 1.0 + (g.b - 0.66) * 0.5 * fi; }
    float z1 = t / 2300.0, z2 = t / 690.0; float ma = TB.SampleGrad(TBSampler, float3(uv0 * z1, 0), dx * z1, dy * z1).b - 0.66, mb = TB.SampleGrad(TBSampler, float3(uv0 * z2 + 0.37, 0), dx * z2, dy * z2).b - 0.66;
    float3 cc = s == 20 && pat == 6 ? lerp(c, float3(0.115, 0.075, 0.045), 0.75) : c;
    col += w * cc * A.rgb * 2.0 * clamp(1.0 + ma * 2.4 + mb * 1.3, 0.7, 1.3);
    nn += w * (nl + tx * nx.x + ty * nx.y); rm += w * float2(A.a, B.a);
    lu += w * lerp(0.58, 1.03, smoothstep(0.12, 0.58, B.b)) * (1.0 - 0.62 * ombra);
}
if (K < 0.5 && pat == 12 && max(col.r, max(col.g, col.b)) > 0.18 && min(col.r, min(col.g, col.b)) < 0.55 * max(col.r, max(col.g, col.b)))
{   // la pelle che brilla: scura fra una vena e l'altra (le vene le accende ACCESO)
    float3 vp = P / 92.0; vp += 0.62 * sin(vp.yzx * 1.7 + 1.3) + 0.33 * sin(vp.zxy * 3.1 + 0.7); float vr = abs(sin(vp.x) + sin(vp.y) + sin(vp.z)), vf = saturate(fwidth(vr) * 1.2), vena = lerp(1.0 - smoothstep(0.02, 0.22, vr), 0.14, vf); float3 vq = P / 21.0 + 2.0 * sin(P.zxy / 47.0); vena = max(vena, (1.0 - vf) * smoothstep(2.25, 2.75, sin(vq.x) + sin(vq.y) + sin(vq.z)) * 0.8);
    col *= lerp(0.26, 0.85, vena); rm.x = lerp(0.34, 0.6, vena);
}
// I SEGNI DEL TEMPO (MPC_Planet "Patina": il colore e quanta ce n'e', Terra/EyeTerraDirector.cpp): sui muri colature larghe una spanna che scendono
// dai cornicioni, lo sporco nelle fughe, e quello che il pianeta lascia cadere sulle facce in su: muschio, brina, cenere, polvere rossa
if (K < 0.5 && pat != 9 && pat != 6 && pat != 12 && pat != 16 && pat != 14 && pat != 7 && pat != 19)
{
    float3 av = abs(NG); bool lat = av.z < 0.4; float3 tu = lat ? (av.x > av.y ? float3(0, 1, 0) : float3(1, 0, 0)) : float3(1, 0, 0), tv = lat ? float3(0, 0, -1) : float3(0, 1, 0);
    float2 g0 = float2(dot(P, tu), dot(P, tv)), gx = float2(dot(q1, tu), dot(q1, tv)), gy = float2(dot(q2, tu), dot(q2, tv)); float qz = floor((P.z + 40.0) / 400.0);
    float2 sc = lat ? float2(1.0 / 310.0, 1.0 / 5200.0) : float2(1.0 / 760.0, 1.0 / 760.0), s2 = float2(1.0 / 1500.0, 1.0 / 1500.0);
    float a1 = TB.SampleGrad(TBSampler, float3(g0 * sc + (lat ? float2(qz * 0.37, 0) : 0), 0), gx * sc, gy * sc).b, a2 = TB.SampleGrad(TBSampler, float3(g0 * s2 + 0.21, 0), gx * s2, gy * s2).b;
    float zona = 1.0 - smoothstep(0.627, 0.718, a2), cade = frac((P.z + 40.0) / 400.0);   // un piano per volta: forti sotto il cornicione, poi si perdono
    float cola = lat ? (1.0 - smoothstep(0.60, 0.665, a1)) * smoothstep(0.02, 0.9, cade) * (0.35 + 0.65 * zona) : 0.0;
    float fuga = 1.0 - smoothstep(0.30, 0.62, lu / 1.03), posa = NG.z > 0.6 ? saturate((1.0 - smoothstep(0.60, 0.718, a1)) * 0.75 + zona * 0.35 + fuga * 0.3) : 0.0;
    float met = pat == 3 || pat == 13 ? 1.0 : 0.0; float3 sporco = lerp(col * 0.52, float3(0.115, 0.045, 0.018), met * 0.55);
    col = lerp(col, sporco, saturate(cola * 0.62 + fuga * 0.22)); rm.x = lerp(rm.x, 0.86, cola * 0.55); rm.y *= 1.0 - 0.6 * cola * met;
    float pt = saturate(posa + (lat ? fuga * 0.45 + cola * 0.35 * zona : 0.0)) * PT.w * (pat == 15 ? 0.45 : 1.0);
    col = lerp(col, PT.rgb * (0.70 + 0.55 * a1), pt); rm = lerp(rm, float2(0.93, 0.0), pt); nn = normalize(lerp(nn, nl, pt * 0.35)); lu = lerp(lu, 1.0, pt * 0.4);
}
nn = normalize(nn); VN = normalize(nn.x * ax + nn.y * ay + nn.z * az + (N - NG) * 0.10);
VR = rm;
return float4(max(col, 0.0), lu);"""
ASSI_MONDO = "float3 ax = float3(1, 0, 0), ay = float3(0, 1, 0), az = float3(0, 0, 1);"
ASSI_NAVE = """float4x4 M = DFFastToTranslatedWorld(GetLocalToWorldDF(Parameters), ResolvedView.PreViewTranslation);
float3 ax = normalize(M[0].xyz), ay = normalize(M[1].xyz), az = normalize(M[2].xyz);"""
SOLO_N = "return R.xyz;"
# ogni cubetto lucido a modo suo: qualcuno specchia, qualcuno e' opaco
# levigato: tutta la faccia uguale e piu' lucida, cosi' i riflessi sono una superficie sola e non puntini
RUVIDO = "return saturate(LI > 0.5 ? (LI > 1.5 ? max(R, 0.5) : max(R * 0.66, 0.30)) : R * lerp(1.0, lerp(0.62, 1.18, frac(Q.z * 7.31)), Q.y));"
# meno metallo negli stili lisci: una faccia di metallo piatta che non ha niente da riflettere e' nera (il fucile dei Rossi)
METALLO = {"pezzo": "return M * (LI > 1.5 ? 0.12 : (LI > 0.5 ? 0.6 : 1.0));"}
VERI = ("EyeVeroBase", "EyeVeroNormale", "EyeVeroLuce", "EyeVeroRuvido", "EyeVeroMetallo", "EyeVeroTri", "EyeVeroDi", "EyeVeroNormLoc", "EyeVeroPosto")   # lo strato di Tools/materiale_vero.py
STRATO = VERI[:5] + ("EyeCuboBase", "EyeCuboNormale", "EyeCuboLuce", "EyeCuboRuvido", "EyeCuboMetallo")


def strato(nome, tipo):
    path = "/Game/Materials/" + nome
    m = eal.load_asset(path)
    pezzo = tipo == "pezzo"
    rilievo = ("" if pezzo else "if (LI > 0.5 && LI < 1.5) { Dove = float3(U, 0); return float4(VN, V.w); }\n") + RILIEVO.replace("@DERIVATE@", DERIVATE_MONDO if tipo == "mondo" else DERIVATE)
    muro = VERO_MURO.replace("@ASSI@", ASSI_MONDO if tipo == "mondo" else ASSI_NAVE).replace("@PRECISO@", "R" if tipo == "mondo" else "P")
    ruvido = "" if pezzo else "if (LI > 0.5 && LI < 1.5) { return clamp(VR.x * lerp(0.35, 1.0, saturate(R * 1.7)), 0.06, 1.0); }\n"
    metallo = "" if pezzo else "if (LI > 0.5 && LI < 1.5) { return min(M * (0.55 + 0.5 * VR.y) + 0.35 * VR.y, 0.85); }\n"
    # LA LUCE DELL'ARIA (MPC_Planet "Aria", Terra/EyeTerraDirector.cpp): dove i raggi non arrivano (palazzi lontani visti dall'alto, la pancia
    # delle navi) una parete non e' mai nera pesta: si legge sempre di che cosa e' fatta
    ACCESO_ARIA = "#define FILL (B * AR.rgb * (0.62 + 0.38 * Parameters.WorldNormal.z))\n" + ACCESO.replace("return ", "return FILL + ")
    COL, ACC = (t.replace("VERO", "0.0" if pezzo else "1.0") for t in (COLORE, ACCESO_ARIA.replace("@STANZE@", STANZE if tipo == "mondo" else "").replace("@SCHERMI@", "" if pezzo else SCHERMI).replace("@NOTTE@", NOTTE if tipo == "mondo" else "")))
    codici = {"EyeLocale": LOCALE, "EyePosto": POSTO, "EyeFaccia": {"pezzo": FACCIA_PEZZO, "mondo": FACCIA_MONDO}.get(tipo, FACCIA), "EyeCubo": MC.CUBO, "EyeCuboBase": COL, "EyeVeroMuro": muro,
              "EyeCuboLuce": ACC, "EyeCuboNormale": SOLO_N, "EyeNaveDentro": DENTRO, "EyeRilievo": rilievo, "EyeCuboRuvido": ruvido + (RUVIDO.replace("max(R * 0.66, 0.30)", "max(R * 0.85, 0.46)") if tipo == "pezzo" else RUVIDO),   # in mano: un riflesso largo, senza puntini
             
              "EyeCuboMetallo": metallo + METALLO.get(tipo, "return M * (LI > 1.5 ? 0.12 : 1.0);"),
              "EyeDove": "return D.xy;", "VoxelColor": "if (LI > 0.5 && LI < 1.5) { return V.rgb; }\n" + DISEGNO}
    desc = lambda e: str(e.get_editor_property("description")) if isinstance(e, unreal.MaterialExpressionCustom) else ""
    nomi = lambda e: [str(i.get_editor_property("input_name")) for i in e.get_editor_property("inputs")]
    fin = {p: lib.get_material_property_input_node(m, p) for p in (MP.MP_BASE_COLOR, MP.MP_NORMAL, MP.MP_EMISSIVE_COLOR, MP.MP_ROUGHNESS, MP.MP_METALLIC)}
    # lo strato di prima: sotto c'e' il materiale vero (l'ingresso C, N, E); i suoi pezzi si buttano
    vecchi = set()
    for p, k in ((MP.MP_BASE_COLOR, "C"), (MP.MP_NORMAL, "N"), (MP.MP_EMISSIVE_COLOR, "E"), (MP.MP_ROUGHNESS, "R"), (MP.MP_METALLIC, "M")):
        while fin[p] and desc(fin[p]) in STRATO:
            e = fin[p]
            todo = [e]
            while todo:
                x = todo.pop()
                if (desc(x) in codici or desc(x) in VERI) and desc(x) != "VoxelColor" and x not in vecchi: vecchi.add(x); todo += [i for i in lib.get_inputs_for_material_expression(m, x) if i]
            if desc(e) == "EyeVeroNormale": fin[p] = None; break
            # la normale di sotto entra nel rilievo
            if desc(e) == "EyeCuboNormale" and k not in nomi(e): e = list(lib.get_inputs_for_material_expression(m, e))[nomi(e).index("R")]
            fin[p] = list(lib.get_inputs_for_material_expression(m, e))[nomi(e).index(k)]
    faccia = [e for e in vecchi if desc(e) == "EyeFaccia"]
    vera = lib.get_inputs_for_material_expression(m, faccia[0])[0] if faccia and tipo != "pezzo" else None
    if isinstance(fin[MP.MP_EMISSIVE_COLOR], unreal.MaterialExpressionConstant): fin[MP.MP_EMISSIVE_COLOR] = None
    todo, seen, wp = [e for e in fin.values() if e], set(), None
    while todo:
        e = todo.pop(0)
        if e is None or e in seen: continue
        seen.add(e)
        ins = list(lib.get_inputs_for_material_expression(m, e))
        if wp is None and isinstance(e, unreal.MaterialExpressionCustom) and "WP" in nomi(e) and nomi(e).index("WP") < len(ins): wp = ins[nomi(e).index("WP")]
        todo += ins
    wp = vera or wp
    if wp is None and tipo != "pezzo": unreal.log_error("CUBETTI: %s senza posizione" % nome); return
    y = [2000]
    def n(cls, **k):
        e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -1600, y[0]); y[0] += 130
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def cus(d, out, **ins):
        c = n("Custom", description=d, code=codici[d], output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out)); L = []
        for k in ins:
            i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        c.set_editor_property("inputs", L)
        for k, e in ins.items():
            e, o = e if isinstance(e, tuple) else (e, "")
            assert lib.connect_material_expressions(e, o, c, k), k
        return c
    dato = lambda nome, i: n("ScalarParameter", parameter_name=nome, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=i)
    cp, tempo, zero = dato("Cubetto", 10), n("Time"), n("Constant", r=0.0)
    if tipo == "pezzo":
        loc = cus("EyeLocale", 3, R=dalla_telecamera(n))
        assi = {}
        for k, v in (("X", (1, 0, 0)), ("Y", (0, 1, 0)), ("Z", (0, 0, 1))):
            t = n("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
            assert lib.connect_material_expressions(n("Constant3Vector", constant=unreal.LinearColor(v[0], v[1], v[2], 0)), "", t, ""); assi[k] = t
        wp = cus("EyePosto", 3, L=loc, **assi)
        u = cus("EyeFaccia", 2, P=wp, CP=cp, **assi)
        nave = dato("Nave", 11)
    else:
        if tipo == "mondo":
            nave = cus("EyeNaveDentro", 1, P=wp, A=vettore(n, "NaveA"), B=vettore(n, "NaveB"))
        else: nave, wp = dato("Nave", 11), cus("EyeLocale", 3, R=dalla_telecamera(n))
        if tipo == "mondo":
            # la posizione (EyeLoc, da Tools/build_wet_materials.py): qui si rifa' precisa, per tutti quelli che la leggono
            assert desc(wp) == "EyeLoc", desc(wp)
            vicino = dalla_telecamera(n)
            px = list(lib.get_inputs_for_material_expression(m, wp))[nomi(wp).index("PX")]; L = []
            for k in ("PX", "R"):
                i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
            wp.set_editor_property("inputs", L); wp.set_editor_property("code", LOC)
            assert lib.connect_material_expressions(px, "", wp, "PX") and lib.connect_material_expressions(vicino, "", wp, "R")
            u = cus("EyeFaccia", 2, P=wp, CP=cp, K=nave, NG=n("VertexNormalWS"))
        else: u = cus("EyeFaccia", 2, P=wp, CP=cp, K=nave)
    pos = n("WorldPosition"); pos.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    ts = m.get_editor_property("tangent_space_normal")
    nb = fin[MP.MP_NORMAL] if fin[MP.MP_NORMAL] and not ts else n("VertexNormalWS")
    if ts and fin[MP.MP_NORMAL]: unreal.log_warning("CUBETTI: %s aveva la normale in spazio tangente, sostituita" % nome)
    m.set_editor_property("tangent_space_normal", False)
    stile = n("CollectionParameter", collection=mpc, parameter_name="Liscio")
    ver = {}
    if not pezzo:
        # le superfici vere: prima del disegno dei blocchi, cosi' l'acqua, la neve e il resto ci passano sopra come sempre
        dis = [e for e in seen if desc(e) == "VoxelColor"][0]; ing = dict(zip(nomi(dis), lib.get_inputs_for_material_expression(m, dis)))
        tx = [n("TextureObject", texture=eal.load_asset("/Game/Materials/" + t), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR) for t in ("TM_Colore", "TM_Rilievo")]
        rel = vicino if tipo == "mondo" else dalla_telecamera(n)
        vm = cus("EyeVeroMuro", 4, LI=stile, VC=ing["VC"], PAT=ing["PAT"], P=wp, R=rel, NG=n("VertexNormalWS"), N=nb, K=nave if tipo == "mondo" else n("Constant", r=1.0), CP=cp, SOLE=vettore(n, "Sole"), PT=vettore(n, "Patina"), TA=tx[0], TB=tx[1])
        O = []
        for nn, t in (("VN", 3), ("VR", 2)):
            o = unreal.CustomOutput(); o.set_editor_property("output_name", nn); o.set_editor_property("output_type", getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % t)); O.append(o)
        vm.set_editor_property("additional_outputs", O); vm.set_editor_property("code", muro)
        ver = dict(V=vm, VN=(vm, "VN"))
    vr = dict(VR=(vm, "VR")) if ver else {}
    ril = cus("EyeRilievo", 4, **ver, LI=stile, U=u, P=pos, N=nb, NG=n("VertexNormalWS"), SOLE=vettore(n, "Sole"), K=nave, AMP=n("Constant", r=0.34 if tipo == "pezzo" else 1.0), **(dict(R=vicino, CP=cp) if tipo == "mondo" else {}))
    fuori = unreal.CustomOutput(); fuori.set_editor_property("output_name", "Dove"); fuori.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    ril.set_editor_property("additional_outputs", [fuori]); ril.set_editor_property("code", rilievo)
    if tipo != "pezzo":
        # il disegno dei blocchi: lo stesso nodo di sempre ("VoxelColor"), con dentro i disegni a cubetti
        dis = [e for e in seen if desc(e) == "VoxelColor"][0]; ing = dict(zip(nomi(dis), lib.get_inputs_for_material_expression(m, dis)))
        L = []
        for k in ("VC", "N", "PAT", "D", "U", "K", "LI", "V"):
            i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        dis.set_editor_property("inputs", L); dis.set_editor_property("code", codici["VoxelColor"])
        for k, e, o in (("VC", ing["VC"], ""), ("N", ing["N"], ""), ("PAT", ing["PAT"], ""), ("D", ril, "Dove"), ("U", u, ""), ("K", nave, ""), ("LI", stile, ""), ("V", vm, "")): assert lib.connect_material_expressions(e, o, dis, k), k
    q = cus("EyeCubo", 4, U=cus("EyeDove", 2, D=(ril, "Dove")), G=u, T=tempo, RND=zero)
    cod = n("CollectionParameter", collection=mpc, parameter_name="Codice")
    base = fin[MP.MP_BASE_COLOR]; em = fin[MP.MP_EMISSIVE_COLOR] or zero
    lib.connect_material_property(cus("EyeCuboBase", 3, C=base, Q=q, R=ril, LI=stile, E=em, PAT=ing["PAT"] if tipo != "pezzo" else n("Constant", r=0.0)), "", MP.MP_BASE_COLOR)
    lib.connect_material_property(cus("EyeCuboNormale", 3, R=ril), "", MP.MP_NORMAL)
    lib.connect_material_property(cus("EyeCuboLuce", 3, E=em, B=base, Q=q, G=u, PAT=ing["PAT"] if tipo != "pezzo" else n("Constant", r=0.0), COD=cod, P=wp, K=nave, T=tempo, LI=stile, AR=vettore(n, "Aria")), "", MP.MP_EMISSIVE_COLOR)
    lib.connect_material_property(cus("EyeCuboRuvido", 1, R=fin[MP.MP_ROUGHNESS] or n("Constant", r=0.7), Q=q, LI=stile, **vr), "", MP.MP_ROUGHNESS)
    if fin[MP.MP_METALLIC]: lib.connect_material_property(cus("EyeCuboMetallo", 1, M=fin[MP.MP_METALLIC], LI=stile, **vr), "", MP.MP_METALLIC)
    for e in vecchi: lib.delete_material_expression(m, e)
    lib.recompile_material(m); eal.save_asset(path, False)
    unreal.log_warning("CUBETTI: %s pronto (tolti %d pezzi di prima), metallo %s" % (nome, len(vecchi), bool(fin[MP.MP_METALLIC])))


def dalla_telecamera(n):
    """La posizione contata dalla telecamera (precisissima), senza gli spostamenti del materiale."""
    e = n("WorldPosition"); e.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE_NO_OFFSETS)
    return e


def vettore(n, nome):
    """Un vettore di MPC_Planet con anche l'alfa (il CollectionParameter esce gia' in quattro numeri)."""
    return n("CollectionParameter", collection=mpc, parameter_name=nome)


MONDO = range(25)


def texture_del_mondo(cartella):
    """le 25 immagini di Tools/texture_mondo.py in due texture sole a strati (una lettura per disegno)"""
    at = unreal.AssetToolsHelpers.get_asset_tools(); T = "/Game/Sorgenti/Mondo"
    for lettera, nome in (("A", "TM_Colore"), ("B", "TM_Rilievo")):
        F = []
        for i in range(len(MONDO)):
            if not os.path.exists(os.path.join(cartella, "TM%s_%02d.png" % (lettera, i))): continue   # si rifanno solo quelle nuove
            t = unreal.AssetImportTask(); t.set_editor_property("filename", os.path.join(cartella, "TM%s_%02d.png" % (lettera, i))); t.set_editor_property("destination_path", T)
            t.set_editor_property("automated", True); t.set_editor_property("replace_existing", True); t.set_editor_property("save", False); F.append(t)
        at.import_asset_tasks(F); L = []
        for i in range(len(MONDO)):
            x = eal.load_asset("%s/TM%s_%02d" % (T, lettera, i)); x.set_editor_property("srgb", False); x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7); L.append(x)
        a = eal.load_asset("/Game/Materials/" + nome) if eal.does_asset_exist("/Game/Materials/" + nome) else None
        a = a or at.create_asset(nome, "/Game/Materials", unreal.Texture2DArray, unreal.Texture2DArrayFactory())
        a.set_editor_property("source_textures", L); a.set_editor_property("srgb", False); a.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        for k in ("address_x", "address_y"): a.set_editor_property(k, unreal.TextureAddress.TA_WRAP)
        eal.save_asset("/Game/Materials/" + nome, False); unreal.log_warning("MONDO: %s pronta" % nome)
    eal.save_directory(T, False)   # servono solo all'editor: nel gioco finito non entrano (Config/DefaultGame.ini)


if os.environ.get("EYE_TEX_MONDO"): texture_del_mondo(os.environ["EYE_TEX_MONDO"])
for nome, tipo in (("M_Voxel", "mondo"), ("M_VoxelShip", "nave")) + (() if "EYE_SOLO_MONDO" in os.environ else (("M_TerraBody", "pezzo"),)): strato(nome, tipo)
if "EYE_SOLO_MONDO" not in os.environ:
    MC.materiale()
    exec(compile(open(os.path.join(os.path.dirname(MC.__file__), "build_smoke_material.py"), encoding="utf-8").read(), "fumo", "exec"))
    exec(compile(open(os.path.join(os.path.dirname(MC.__file__), "build_filtro_material.py"), encoding="utf-8").read(), "filtro", "exec"))

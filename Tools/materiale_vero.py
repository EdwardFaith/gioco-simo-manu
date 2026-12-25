# EYE IN THE SKY - (Claude di Manu) M_CorpoVero: soldati, armi e mezzi LISCI con materiali veri (metallo graffiato, stoffa, pelle).
#
# Legge gli stessi dati di M_Corpo (Tools/materiale_corpo.py): colore nei punti, UV0 = ruvidezza e metallo, UV1.x = tinta, dati
# per pezzo 0..4. In piu' veste ogni faccia con una delle tre texture (Tools/texture_vere.py), proiettate dai tre lati del pezzo
# (non servono le UV): il metallo dove c'e' metallo, la stoffa dove e' molto ruvido, se no la pelle.
#   EYE_TEX=<cartella delle texture>  (importa anche quelle)      EYE_FBX=<modelli lisci>  EYE_DEST=/Game/Modelli  EYE_SOLO=R_,RC_
import unreal, os, sys
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools"))
from materiale_corpo import DATI

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MAT = "/Game/Materials/M_CorpoVero"
TEX = ("T_Metallo", "T_Stoffa", "T_Pelle")

# le tre proiezioni: normale locale del pezzo (xyz) e, a parte, altezza e ruvidezza
TRI = """
float3 n = normalize(N); float3 b = pow(abs(n), 6.0); b /= (b.x + b.y + b.z);
float m = saturate((1.0 - RM.y - 0.25) * 4.0), s = saturate((RM.x - 0.72) * 8.0) * (1.0 - m), k = 1.0 - m - s;
float3 q = P * 0.01;   // metri
float2 uv[3] = { q.yz, q.xz, q.xy };
float3 no = 0; float2 hr = 0;
for (int i = 0; i < 3; ++i)
{
    float w = i == 0 ? b.x : (i == 1 ? b.y : b.z);
    float2 dx = ddx(uv[i]), dy = ddy(uv[i]);
    if (w < 0.02) { continue; }
    float4 t = 0;
    // da lontano la grana fine sparisce: al suo posto la stessa, sette volte piu' grande (navi e carri non restano piatti)
    float gr = smoothstep(0.012, 0.05, max(length(dx), length(dy)));
    for (int o = 0; o < 2; ++o)
    {
        float p = o == 0 ? 1.0 - gr : gr, z = o == 0 ? 1.0 : 0.143;
        if (p < 0.01) { continue; }
        if (m > 0.01) { t += p * m * TM.SampleGrad(TMSampler, uv[i] * 1.6 * z, dx * 1.6 * z, dy * 1.6 * z); }
        if (s > 0.01) { t += p * s * TS.SampleGrad(TMSampler, uv[i] * 2.6 * z, dx * 2.6 * z, dy * 2.6 * z); }
        if (k > 0.01) { t += p * k * TP.SampleGrad(TMSampler, uv[i] * 2.2 * z, dx * 2.2 * z, dy * 2.2 * z); }
    }
    float2 xy = (t.xy * 2.0 - 1.0) * w;
    no += i == 0 ? float3(0, xy) : (i == 1 ? float3(xy.x, 0, xy.y) : float3(xy, 0));
    hr += t.zw * w;
}
OutHR = float4(hr, m, s);
return normalize(n + no * 0.9);"""

BASE = """
float3 c = VC.rgb * VC.rgb; float sp = saturate(D.w - floor(D.w / 10.0) * 10.0);
c *= lerp(float3(1, 1, 1), D.rgb, TMX.x);
c *= clamp(0.10 / max(max(c.r, max(c.g, c.b)), 0.001), 1.0, 2.2);
float luce = saturate(VA * 4.0);
float h = HR.x, m = HR.z;
// nei solchi si ferma lo sporco; sulla vernice i graffi scoprono il ferro chiaro
c *= lerp(lerp(0.45, 1.18, saturate(h * 1.35)), 1.0, luce);
float graf = m * saturate((0.50 - h) * 5.0) * (1.0 - luce);
c = lerp(c, float3(0.42, 0.40, 0.38), graf * 0.65);
c *= 1.0 - 0.75 * sp;
return saturate(c);"""

LUCE = """
float3 c = VC.rgb * VC.rgb; float sp = saturate(D.w - floor(D.w / 10.0) * 10.0); float la = floor(D.w / 10.0);
c *= lerp(float3(1, 1, 1), D.rgb, TMX.x);
float3 E = c * VA * 14.0 * (1.0 - sp); float f = max(E.r, max(E.g, E.b));
E *= (f > 1.0 ? (1.0 + 1.6 * (1.0 - exp(-(f - 1.0) * 0.45))) / f : 1.0);
return E + float3(1.0, 0.35, 0.1) * la * 2.0;"""


# --- I BUCHI A CUBETTI (Core/EyeCarve): M_CorpoRotto e' M_CorpoVero dove lo sguardo entra nei cubetti tolti ---------------------------
# H0..H5: x y z raggio, nello spazio del modello. Dal punto della superficie si cammina di cubetto in cubetto finche' se ne trova uno
# che c'e' ancora. Esce: xyz la faccia trovata (spazio del modello), w = 0 fuori dai buchi, 1 dentro, 2 si vede dall'altra parte.
# gli assi del pezzo nel mondo arrivano da fuori (AX AY AZ): cosi' vale anche per la folla, dove ogni istanza ha i suoi
ASSI = """
float3x3 M = float3x3(AX, AY, AZ);
"""
BUCHI = """
struct FBuchi
{
    float4 H[6]; float g;
    float Caso(float3 c) { return frac(sin(dot(c, float3(127.1, 311.7, 74.7))) * 43758.5453); }
    bool Vuoto(float3 c)
    {
        float3 p = (c + 0.5) * g; float r = 0.82 + 0.34 * Caso(c); bool b = false;
        for (int i = 0; i < 6; ++i) { if (H[i].w > 0.0 && distance(p, H[i].xyz) < H[i].w * r) { b = true; } }
        return b;
    }
};
""" + ASSI + """
FBuchi B; B.H[0] = H0; B.H[1] = H1; B.H[2] = H2; B.H[3] = H3; B.H[4] = H4; B.H[5] = H5;
float3 mid = GetPrimitiveData(Parameters).InstanceLocalBoundsCenter, me = max(GetPrimitiveData(Parameters).InstanceLocalBoundsExtent, 0.01); float mx = 2.0 * max(me.x, max(me.y, me.z)), mn = 2.0 * min(me.x, min(me.y, me.z));
B.g = max(1.5, exp2(floor(log2(mx / 32.0))));
float3 v = -Parameters.CameraVector;
float3 d = float3(dot(v, M[0].xyz) / max(dot(M[0].xyz, M[0].xyz), 1e-9), dot(v, M[1].xyz) / max(dot(M[1].xyz, M[1].xyz), 1e-9), dot(v, M[2].xyz) / max(dot(M[2].xyz, M[2].xyz), 1e-9));
d = abs(d) < 1e-5 ? 1e-5 : d;
float3 s = sign(d), c = floor((P + normalize(d) * B.g * 0.02) / B.g);
Giu = float2(0, B.Caso(c + 5.0));
if (!B.Vuoto(c))
{
    // il bordo bruciato attorno al buco (w da 0 a -1): si legge anche da lontano
    float br = 0.0; float3 pc = (c + 0.5) * B.g;
    for (int j = 0; j < 6; ++j) { if (B.H[j].w > 0.0) { br = max(br, 1.0 - smoothstep(1.0, 1.55, distance(pc, B.H[j].xyz) / B.H[j].w + 0.2 * (B.Caso(c) - 0.5))); } }
    return float4(0, 0, 0, -br);
}
float3 tm = ((c + (s > 0.0 ? 1.0 : 0.0)) * B.g - P) / d, dt = B.g / abs(d);
float t = 0.0; float3 a = 0;
for (int k = 0; k < 48; ++k)
{
    a = (tm.x <= tm.y && tm.x <= tm.z) ? float3(1, 0, 0) : (tm.y <= tm.z ? float3(0, 1, 0) : float3(0, 0, 1));
    t = dot(tm, a); c += s * a; tm += dt * a;
    float3 e = abs((P + d * (t + 0.01) - mid) / me);
    if (max(e.x, max(e.y, e.z)) > 1.002 || (length(d) * t > mn * 0.45 && dot(e * e * e, e) > 1.0)) { Giu = float2(t, 0); return float4(0, 0, 1, 2); }
    if (!B.Vuoto(c)) { break; }
}
Giu = float2(t, B.Caso(c + 5.0));
return float4(-s * a, 1);"""
# l'interno: cubetti di ferro scuro del colore del pezzo, qualcuno di rame, qualcuno acceso; in fondo piu' buio
DENTRO = """
if (Q.w < 0.5) { return C * (1.0 + 0.82 * min(Q.w, 0.0)); }
float g = dot(C, 0.3333); float3 i = lerp(C, float3(g, g, g), 0.35) * (0.22 + 0.6 * Giu.y) + 0.015;
if (Giu.y > 0.86) { i = float3(0.42, 0.17, 0.06); }
return saturate(i) * lerp(1.0, 0.45, saturate(Giu.x / 60.0));"""


# --- IL GUSCIO DEI COLOSSI E DEI MOSTRI (Terra/EyeBlocks SetShell): M_CorpoScavo. I buchi non sono sfere ma i cubetti veri che mancano:
# una texture a volume con un punto per cubetto (1 = tolto). Il guscio li' sparisce; dentro ci sono i cubetti, disegnati dal gioco.
SCAVO = """
float3 p = float3(P.x, P.y * QU.w, P.z), n = normalize(float3(N.x, N.y * QU.w, N.z));
float3 q = (p - n * AN.w * 0.6) / AN.w - AN.xyz;
int3 c = clamp(int3(floor(q)), int3(0, 0, 0), int3(QU.xyz) - 1);
float via = Vol.Load(int4(c, 0)).r;
float bordo = Vol.SampleLevel(VolSampler, q / QU.xyz, 0).r;
return float2(via, bordo);"""


def texture(cart):
    tk = []
    for n in TEX:
        t = unreal.AssetImportTask(); t.filename = os.path.join(cart, n + ".png"); t.destination_path = "/Game/Materials"; t.automated = True; t.replace_existing = True; t.save = False
        tk.append(t)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tk)
    for n in TEX:
        x = eal.load_asset("/Game/Materials/" + n)
        x.set_editor_property("srgb", False); x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_BC7)
        eal.save_asset("/Game/Materials/" + n, False)


def materiale(rotto=False, scavo=False):
    nome = "M_CorpoScavo" if scavo else ("M_CorpoRotto" if rotto else "M_CorpoVero"); MAT = "/Game/Materials/" + nome
    if eal.does_asset_exist(MAT): m = eal.load_asset(MAT); lib.delete_all_material_expressions(m)
    else: m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(nome, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    if rotto or scavo: m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("used_with_instanced_static_meshes", True); m.set_editor_property("tangent_space_normal", False)
    y = [0]
    def n(cls, **k):
        e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -1400, y[0]); y[0] += 120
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
    vc = n("VertexColor"); uv = [n("TextureCoordinate", coordinate_index=i) for i in range(2)]; ins = {}
    for i in range(5):
        ins["P%d" % i] = (n("PerInstanceCustomData", data_index=i, const_default_value=(-1.0 if i == 0 else 0.0)), "")
        ins["C%d" % i] = (n("ScalarParameter", parameter_name="D%d" % i, default_value=0.0, use_custom_primitive_data=True, primitive_data_index=i), "")
    d = (cus(DATI, 4, **ins), "")
    loc = n("LocalPosition")
    # gli assi del pezzo (della singola istanza, nella folla) nel mondo: con quelli si va avanti e indietro
    assi = {}
    for k, v in (("AX", (1, 0, 0)), ("AY", (0, 1, 0)), ("AZ", (0, 0, 1))):
        t = n("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_INSTANCE, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        assert lib.connect_material_expressions(n("Constant3Vector", constant=unreal.LinearColor(v[0], v[1], v[2], 0)), "", t, ""); assi[k] = (t, "")
    nl = cus("return float3(dot(N, normalize(AX)), dot(N, normalize(AY)), dot(N, normalize(AZ)));", 3, N=(n("VertexNormalWS"), ""), **assi)
    tx = [n("TextureObject", texture=eal.load_asset("/Game/Materials/" + t), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR) for t in TEX]
    tri = cus(TRI, 3, [("OutHR", 4)], N=(nl, ""), P=(loc, ""), RM=(uv[0], ""), TM=(tx[0], ""), TS=(tx[1], ""), TP=(tx[2], ""))
    hr = (tri, "OutHR")
    gira = "return normalize(T.x * normalize(AX) + T.y * normalize(AY) + T.z * normalize(AZ));"
    try: nw = cus(gira, 3, T=(tri, "return"), **assi)
    except AssertionError: nw = cus(gira, 3, T=(tri, ""), **assi)
    P = unreal.MaterialProperty
    if rotto:
        bu = {"H%d" % i: (n("VectorParameter", parameter_name="Buco%d" % i, default_value=unreal.LinearColor(0, 0, 0, 0), use_custom_primitive_data=True, primitive_data_index=12 + 4 * i), "") for i in range(6)}
        # la folla (istanze): quattro buchi nei dati 5..20 di ogni istanza; P0 dice se e' un'istanza
        for i in range(4):
            ist = {"I%d" % j: (n("PerInstanceCustomData", data_index=5 + 4 * i + j, const_default_value=0.0), "") for j in range(4)}
            u = cus("return P0 >= -0.5 ? float4(I0, I1, I2, I3) : float4(C, A);", 4, P0=ins["P0"], C=(bu["H%d" % i][0], ""), A=(bu["H%d" % i][0], "A"), **ist); bu["H%d" % i] = (u, "")
        for i in (4, 5): bu["H%d" % i] = (cus("return P0 >= -0.5 ? float4(0, 0, 0, 0) : float4(C, A);", 4, P0=ins["P0"], C=(bu["H%d" % i][0], ""), A=(bu["H%d" % i][0], "A")), "")
        bu.update(assi)
        q = cus(BUCHI, 4, [("Giu", 2)], P=(loc, ""), **bu)
        giu = (q, "Giu")
        qn = "return" if lib.connect_material_expressions(q, "return", cus("return X;", 4, X=(vc, "")), "X") else ""
        Q = (q, qn)
        nw = cus(ASSI + "return Q.w < 0.5 ? N : normalize(Q.x * normalize(M[0].xyz) + Q.y * normalize(M[1].xyz) + Q.z * normalize(M[2].xyz));", 3, N=(nw, ""), Q=Q, **assi)
    if scavo:
        vol = n("TextureObjectParameter", parameter_name="Tolti", texture=eal.load_asset("/Engine/EngineResources/DefaultVolumeTexture"), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        an, qu = n("VectorParameter", parameter_name="Angolo", default_value=unreal.LinearColor(0, 0, 0, 30)), n("VectorParameter", parameter_name="Quanti", default_value=unreal.LinearColor(1, 1, 1, 1))
        unisci = lambda v: (cus("return float4(C, A);", 4, C=(v, ""), A=(v, "A")), "")
        sc = (cus(SCAVO, 2, P=(loc, ""), N=(nl, ""), Vol=(vol, ""), AN=unisci(an), QU=unisci(qu)), "")
    for e, p in ((cus(BASE, 3, VC=(vc, ""), VA=(vc, "A"), D=d, TMX=(uv[1], ""), HR=hr), P.MP_BASE_COLOR),
                 (cus(LUCE, 3, VC=(vc, ""), VA=(vc, "A"), D=d, TMX=(uv[1], "")), P.MP_EMISSIVE_COLOR),
                 (cus("return clamp(U.x * lerp(0.75, 1.3, HR.y) + (HR.y - 0.6) * 0.35, 0.16, 1.0);", 1, U=(uv[0], ""), HR=hr), P.MP_ROUGHNESS),
                 (cus("return saturate(1.0 - U.y) * 0.85;", 1, U=(uv[0], "")), P.MP_METALLIC),
                 (cus("return lerp(0.45, 1.0, saturate(HR.x * 1.6));", 1, HR=hr), P.MP_AMBIENT_OCCLUSION),
                 (nw, P.MP_NORMAL)):
        if rotto:
            if p == P.MP_BASE_COLOR: e = cus(DENTRO, 3, C=(e, ""), Q=Q, Giu=giu)
            elif p == P.MP_EMISSIVE_COLOR: e = cus("return Q.w < 0.5 ? E : (Giu.y > 0.965 ? float3(1.6, 0.42, 0.08) : float3(0, 0, 0));", 3, E=(e, ""), Q=Q, Giu=giu)
            elif p in (P.MP_ROUGHNESS, P.MP_METALLIC): e = cus("return Q.w < 0.5 ? X : %s;" % ("0.55 + 0.3 * Giu.y" if p == P.MP_ROUGHNESS else "0.45"), 1, X=(e, ""), Q=Q, Giu=giu)
        if scavo and p == P.MP_BASE_COLOR: e = cus("return C * lerp(1.0, 0.12, saturate(S.y * 2.2));", 3, C=(e, ""), S=sc)
        if scavo and p == P.MP_EMISSIVE_COLOR: e = cus("return E * (1.0 - saturate(S.y * 3.0));", 3, E=(e, ""), S=sc)
        assert lib.connect_material_property(e, "", p), p
    if scavo: assert lib.connect_material_property(cus("return S.x > 0.5 ? 0.0 : 1.0;", 1, S=sc), "", P.MP_OPACITY_MASK)
    if rotto:
        assert lib.connect_material_property(cus("return Q.w > 1.5 ? 0.0 : 1.0;", 1, Q=Q), "", P.MP_OPACITY_MASK)
        # (la profondita' vera del buco, Pixel Depth Offset, da Python non si collega: non serve)
    k = n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Curve")
    w = cus("float2 d = W.xy - C.xy; return float3(0, 0, -K * dot(d, d));", 3, W=(n("WorldPosition"), ""), C=(n("CameraPositionWS"), ""), K=(k, ""))
    lib.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m); eal.save_asset(MAT, False); unreal.log_warning("VERO: %s pronto" % nome); return m


# --- I PEZZI FATTI NEL CODICE (M_TerraBody: armi dell'arsenale, attrezzi, abitacoli) E GLI SCAFI (M_VoxelShip) -------------------------
# Lo strato dei cubetti (Tools/build_cubetti_mondo.py) si toglie e al suo posto vanno le stesse tre texture. Sotto resta tutto com'era:
# colore, disegni, ruvidezza, metallo e luce di ogni pezzo. Rifare i cubetti: Tools/build_cubetti_mondo.py.
LOCALE = """
float4x4 M = DFFastToTranslatedWorld(GetLocalToWorldDF(Parameters), ResolvedView.PreViewTranslation);
float3 d = R - M[3].xyz; float3 l = float3(length(M[0].xyz), length(M[1].xyz), length(M[2].xyz));
return float3(dot(d, M[0].xyz) / max(l.x, 1e-6), dot(d, M[1].xyz) / max(l.y, 1e-6), dot(d, M[2].xyz) / max(l.z, 1e-6));"""
GIRA = """
float4x4 M = DFFastToTranslatedWorld(GetLocalToWorldDF(Parameters), ResolvedView.PreViewTranslation);
float3 x = normalize(M[0].xyz), y = normalize(M[1].xyz), z = normalize(M[2].xyz);
"""
STRATO = {"C": ("EyeCuboBase", "EyeVeroBase"), "N": ("EyeCuboNormale", "EyeVeroNormale"), "E": ("EyeCuboLuce", "EyeVeroLuce"),
          "R": ("EyeCuboRuvido", "EyeVeroRuvido"), "M": ("EyeCuboMetallo", "EyeVeroMetallo")}
MIEI = ("EyeCubo", "EyeVero", "EyeLocale", "EyePosto", "EyeFaccia", "EyeRilievo", "EyeDove")


def strato_vero(nome, stoffa, fine=2.8, fondo=0.45):
    path = "/Game/Materials/" + nome; m = eal.load_asset(path); P = unreal.MaterialProperty
    props = {"C": P.MP_BASE_COLOR, "N": P.MP_NORMAL, "E": P.MP_EMISSIVE_COLOR, "R": P.MP_ROUGHNESS, "M": P.MP_METALLIC}
    desc = lambda e: str(e.get_editor_property("description")) if isinstance(e, unreal.MaterialExpressionCustom) else ""
    nomi = lambda e: [str(i.get_editor_property("input_name")) for i in e.get_editor_property("inputs")]
    entra = lambda e: list(lib.get_inputs_for_material_expression(m, e))
    fin, vecchi = {}, set()
    for k, p in props.items():
        e = lib.get_material_property_input_node(m, p)
        if e and desc(e) in STRATO[k]:
            todo = [e]
            while todo:
                x = todo.pop()
                if desc(x).startswith(MIEI) and x not in vecchi: vecchi.add(x); todo += [i for i in entra(x) if i]
            e = entra(e)[nomi(e).index(k)] if k != "N" else None
        fin[k] = e
    y = [4000]
    def n(cls, **kk):
        e = lib.create_material_expression(m, getattr(unreal, "MaterialExpression" + cls), -2200, y[0]); y[0] += 120
        for a, v in kk.items(): e.set_editor_property(a, v)
        return e
    def cus(d, code, out, extra=(), **ins):
        c = n("Custom", description=d, code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out)); L = []
        for k in ins: i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        c.set_editor_property("inputs", L); O = []
        for nn, t in extra:
            o = unreal.CustomOutput(); o.set_editor_property("output_name", nn); o.set_editor_property("output_type", getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % t)); O.append(o)
        if O: c.set_editor_property("additional_outputs", O)
        for k, e in ins.items():
            e, o = e if isinstance(e, tuple) else (e, "")
            assert lib.connect_material_expressions(e, o, c, k), (d, k)
        return c
    rp = n("WorldPosition"); rp.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE_NO_OFFSETS)
    loc = cus("EyeVeroPosto", LOCALE.rstrip().rstrip(";") + " * %s;" % fine, 3, R=rp)   # pezzi piccoli, spesso in mano: grana piu' fine e meno profonda
    r = fin["R"] or n("Constant", r=0.7); me = fin["M"] or n("Constant", r=0.0); em = fin["E"] or n("Constant3Vector", constant=unreal.LinearColor(0, 0, 0, 0))
    rm = cus("EyeVeroDi", "return float2(R > %s ? 0.95 : min(R, 0.70), 1.0 - M);" % stoffa, 2, R=r, M=me)
    nl = cus("EyeVeroNormLoc", GIRA + "return float3(dot(N, x), dot(N, y), dot(N, z));", 3, N=n("VertexNormalWS"))
    tx = [n("TextureObject", texture=eal.load_asset("/Game/Materials/" + t), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR) for t in TEX]
    tri = cus("EyeVeroTri", TRI.replace("no * 0.9", "no * %s" % fondo), 3, [("OutHR", 4)], N=nl, P=loc, RM=rm, TM=tx[0], TS=tx[1], TP=tx[2]); hr = (tri, "OutHR")
    tr = (tri, "return")
    try: nw = cus("EyeVeroNormale", GIRA + "return normalize(T.x * x + T.y * y + T.z * z);", 3, T=tr)
    except AssertionError: nw = cus("EyeVeroNormale", GIRA + "return normalize(T.x * x + T.y * y + T.z * z);", 3, T=tri)
    base = cus("EyeVeroBase", """
float f = max(C.r, max(C.g, C.b)), luce = saturate(max(E.r, max(E.g, E.b)) * 2.0);
C *= clamp(0.10 / max(f, 0.001), 1.0, 2.2);
C *= lerp(lerp(0.55, 1.15, saturate(HR.x * 1.35)), 1.0, luce);
C = lerp(C, float3(0.42, 0.40, 0.38), HR.z * saturate((0.42 - HR.x) * 5.0) * (1.0 - luce) * 0.3);
return saturate(C);""", 3, C=fin["C"], E=em, HR=hr)
    for e, p in ((base, P.MP_BASE_COLOR), (nw, P.MP_NORMAL), (cus("EyeVeroLuce", "return E;", 3, E=em), P.MP_EMISSIVE_COLOR),
                 (cus("EyeVeroRuvido", "return clamp(R * lerp(0.75, 1.3, HR.y) + (HR.y - 0.6) * 0.35, 0.18, 1.0);", 1, R=r, HR=hr), P.MP_ROUGHNESS),
                 (cus("EyeVeroMetallo", "return saturate(M) * 0.8;", 1, M=me), P.MP_METALLIC)):
        assert lib.connect_material_property(e, "", p), p
    m.set_editor_property("tangent_space_normal", False)
    # quello che serve ancora a qualcuno (EyeDove ai colori degli scafi) resta
    vivi, todo = set(), [x for x in (lib.get_material_property_input_node(m, p) for p in list(props.values()) + [P.MP_WORLD_POSITION_OFFSET, P.MP_OPACITY_MASK]) if x]
    while todo:
        x = todo.pop()
        if x not in vivi: vivi.add(x); todo += [i for i in entra(x) if i]
    vecchi -= vivi
    for e in vecchi: lib.delete_material_expression(m, e)
    lib.recompile_material(m); eal.save_asset(path, False); unreal.log_warning("VERO: %s pronto (tolti %d pezzi di prima)" % (nome, len(vecchi)))


if __name__ == "__main__":
    if os.environ.get("EYE_TEX"): texture(os.environ["EYE_TEX"])
    mat = eal.load_asset(MAT) if os.environ.get("EYE_NOMAT") else materiale()   # EYE_NOMAT: piu' importazioni insieme, il materiale lo fa una sola
    if not os.environ.get("EYE_NOMAT") or os.environ.get("EYE_ROTTO"):
        materiale(True); materiale(scavo=True)
        if not os.environ.get("EYE_CORPI"): strato_vero("M_TerraBody", 0.9)   # EYE_CORPI: solo M_CorpoVero e M_CorpoRotto
    if os.environ.get("EYE_SCAVO"): materiale(scavo=True)   # il guscio dei colossi e dei mostri
    if os.environ.get("EYE_SCAFI"): strato_vero("M_VoxelShip", 0.9, 0.35, 0.8)   # gli scafi a cubi delle navi: lamiera grande
    if os.environ.get("EYE_FBX"):
        src = open(os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools", "import_modelli.py"), encoding="utf-8").read()
        G = {"__name__": "x"}; exec(src[:src.index("arg = [a for a")], G)
        G["DEST"] = os.environ.get("EYE_DEST", "/Game/Modelli"); solo = tuple(x for x in os.environ.get("EYE_SOLO", "").split(",") if x)
        import tempfile, shutil
        t = tempfile.mkdtemp()
        for f in os.listdir(os.environ["EYE_FBX"]):
            if f.lower().endswith(".fbx") and (not solo or f[3:].startswith(solo)): shutil.copy(os.path.join(os.environ["EYE_FBX"], f), t)
        G["importa"](t, mat)

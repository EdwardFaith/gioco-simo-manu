# EYE IN THE SKY - (Claude di Manu) M_CorpoVero: soldati, armi e mezzi LISCI con materiali veri (metallo graffiato, stoffa, pelle).
#
# Legge gli stessi dati di M_Corpo (Tools/materiale_corpo.py): colore nei punti, UV0 = ruvidezza e metallo, UV1.x = tinta, dati
# per pezzo 0..4. In piu' veste ogni faccia con una delle tre texture (Tools/texture_vere.py), proiettate dai tre lati del pezzo
# (non servono le UV): il metallo dove c'e' metallo, la stoffa dove e' molto ruvido, se no la pelle.
#   EYE_TEX=<cartella delle texture>  (importa anche quelle)      EYE_FBX=<modelli lisci>  EYE_DEST=/Game/Lisci  EYE_SOLO=R_,RC_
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
    if (m > 0.01) { t += m * TM.SampleGrad(TMSampler, uv[i] * 1.6, dx * 1.6, dy * 1.6); }
    if (s > 0.01) { t += s * TS.SampleGrad(TMSampler, uv[i] * 2.6, dx * 2.6, dy * 2.6); }
    if (k > 0.01) { t += k * TP.SampleGrad(TMSampler, uv[i] * 2.2, dx * 2.2, dy * 2.2); }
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


def materiale():
    if eal.does_asset_exist(MAT): m = eal.load_asset(MAT); lib.delete_all_material_expressions(m)
    else: m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_CorpoVero", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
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
    nl = n("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    assert lib.connect_material_expressions(n("VertexNormalWS"), "", nl, "")
    tx = [n("TextureObject", texture=eal.load_asset("/Game/Materials/" + t), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR) for t in TEX]
    tri = cus(TRI, 3, [("OutHR", 4)], N=(nl, ""), P=(loc, ""), RM=(uv[0], ""), TM=(tx[0], ""), TS=(tx[1], ""), TP=(tx[2], ""))
    hr = (tri, "OutHR")
    nw = n("Transform", transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    assert lib.connect_material_expressions(tri, "", nw, "") or lib.connect_material_expressions(tri, "return", nw, "")
    P = unreal.MaterialProperty
    for e, p in ((cus(BASE, 3, VC=(vc, ""), VA=(vc, "A"), D=d, TMX=(uv[1], ""), HR=hr), P.MP_BASE_COLOR),
                 (cus(LUCE, 3, VC=(vc, ""), VA=(vc, "A"), D=d, TMX=(uv[1], "")), P.MP_EMISSIVE_COLOR),
                 (cus("return clamp(U.x * lerp(0.75, 1.3, HR.y) + (HR.y - 0.6) * 0.35, 0.16, 1.0);", 1, U=(uv[0], ""), HR=hr), P.MP_ROUGHNESS),
                 (cus("return saturate(1.0 - U.y) * 0.85;", 1, U=(uv[0], "")), P.MP_METALLIC),
                 (cus("return lerp(0.45, 1.0, saturate(HR.x * 1.6));", 1, HR=hr), P.MP_AMBIENT_OCCLUSION),
                 (nw, P.MP_NORMAL)):
        assert lib.connect_material_property(e, "", p), p
    k = n("CollectionParameter", collection=eal.load_asset("/Game/Materials/MPC_Planet"), parameter_name="Curve")
    w = cus("float2 d = W.xy - C.xy; return float3(0, 0, -K * dot(d, d));", 3, W=(n("WorldPosition"), ""), C=(n("CameraPositionWS"), ""), K=(k, ""))
    lib.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m); eal.save_asset(MAT, False); unreal.log_warning("VERO: M_CorpoVero pronto"); return m


if __name__ == "__main__":
    if os.environ.get("EYE_TEX"): texture(os.environ["EYE_TEX"])
    mat = materiale()
    if os.environ.get("EYE_FBX"):
        src = open(os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools", "import_modelli.py"), encoding="utf-8").read()
        G = {"__name__": "x"}; exec(src[:src.index("arg = [a for a")], G)
        G["DEST"] = os.environ.get("EYE_DEST", "/Game/Lisci"); solo = tuple(x for x in os.environ.get("EYE_SOLO", "").split(",") if x)
        import tempfile, shutil
        t = tempfile.mkdtemp()
        for f in os.listdir(os.environ["EYE_FBX"]):
            if f.lower().endswith(".fbx") and (not solo or f[3:].startswith(solo)): shutil.copy(os.path.join(os.environ["EYE_FBX"], f), t)
        G["importa"](t, mat)

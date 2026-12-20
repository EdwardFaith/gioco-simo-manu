# EYE IN THE SKY - (Claude di Manu) IL PIANETA VISTO DALL'ALTO: materiali della mappa vera (Space/EyeGroundMap).
#
# Uso (editor chiuso; prima Tools/build_planet_material.py, che rifa' M_PlanetTex da zero):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_far_materials.py" -unattended -nop4
#
#  M_PlanetSurface  il suolo lontano: prende i colori dalla mappa (MapTex, MapOn) e si abbassa dove ci sono i blocchi (Hole)
#  M_PlanetTex      la sfera: la stessa mappa appoggiata sopra in grandezza vera (MapK, MapX, MapY, MapN, MapAvg)
#  M_FarCity        i palazzi lontani: colore, finestre, si curvano col pianeta e spariscono dove ci sono i blocchi
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
P = unreal.MaterialProperty
E = unreal
MPC = eal.load_asset("/Game/Materials/MPC_Planet")


class G:
    def __init__(s, m, x=-2600, y=2600): s.m, s.x, s.y = m, x, y
    def n(s, cls, **k):
        e = lib.create_material_expression(s.m, getattr(unreal, "MaterialExpression" + cls), s.x, s.y); s.y += 130
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def num(s, name, v): return s.n("ScalarParameter", parameter_name=name, default_value=v)
    def vec(s, name, v): return s.n("VectorParameter", parameter_name=name, default_value=unreal.LinearColor(*v))
    def cus(s, code, out, **ins):
        c = s.n("Custom", code=code, output_type=getattr(unreal.CustomMaterialOutputType, "CMOT_FLOAT%d" % out))
        L = []
        for k in ins:
            i = unreal.CustomInput(); i.set_editor_property("input_name", k); L.append(i)
        c.set_editor_property("inputs", L)
        for k, v in ins.items():
            e, o = v if isinstance(v, tuple) else (v, "")
            assert lib.connect_material_expressions(e, o, c, k), (s.m.get_name(), k)
        return c
    def rel(s):
        """Posizione del vertice rispetto alla camera (numeri piccoli, precisi)."""
        d = s.n("Subtract"); w = s.n("WorldPosition"); c = s.n("CameraPositionWS")
        w.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        lib.connect_material_expressions(w, "", d, "A"); lib.connect_material_expressions(c, "", d, "B")
        return d
    def curve(s):
        k = s.n("CollectionParameter"); k.set_editor_property("collection", MPC); k.set_editor_property("parameter_name", "Curve"); return k


def segnato(m): return any("MAPPA" in str(e.get_editor_property("desc")) for e in expr(m))
def expr(m):
    out = []
    for p in (P.MP_BASE_COLOR, P.MP_EMISSIVE_COLOR):
        e = lib.get_material_property_input_node(m, p)
        if e: out.append(e)
    return out


WHITE = eal.load_asset("/Engine/EngineResources/WhiteSquareTexture") 

# --- il suolo lontano
m = eal.load_asset("/Game/Materials/M_PlanetSurface")
if not segnato(m):
    g = G(m)
    old = lib.get_material_property_input_node(m, P.MP_BASE_COLOR); oo = lib.get_material_property_input_node_output_name(m, P.MP_BASE_COLOR)
    uv = g.n("TextureCoordinate")
    t = g.n("TextureSampleParameter2D", parameter_name="MapTex", texture=WHITE)
    lib.connect_material_expressions(uv, "", t, "UVs")
    c = g.cus("return lerp(OLD.rgb, MAP.rgb, ON);", 3, OLD=(old, oo), MAP=(t, "RGB"), ON=g.num("MapOn", 0.0))
    c.set_editor_property("desc", "MAPPA")
    lib.connect_material_property(c, "", P.MP_BASE_COLOR)
    w = g.cus("float d2 = dot(R.xy, R.xy); return float3(0, 0, -K * d2 - (d2 < H * H ? 4000.0 : 0.0));", 3, R=g.rel(), K=g.curve(), H=g.num("Hole", 0.0))
    lib.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m); eal.save_asset("/Game/Materials/M_PlanetSurface", False)
    unreal.log_warning("LONTANO: M_PlanetSurface pronto")

# --- la sfera
m = eal.load_asset("/Game/Materials/M_PlanetTex")
if not segnato(m):
    g = G(m)
    tex = None
    # il colore della faccia entra nella prima moltiplicazione con Tint: si cerca risalendo dall'emissione
    def risali(e, v):
        global tex
        if e is None or e in v: return
        v.append(e)
        for i in lib.get_inputs_for_material_expression(m, e):
            if i is None: continue
            if isinstance(i, unreal.MaterialExpressionTextureSampleParameter2D) and isinstance(e, unreal.MaterialExpressionMultiply): 
                a = lib.get_inputs_for_material_expression(m, e)
                if any(isinstance(q, unreal.MaterialExpressionVectorParameter) for q in a if q): tex = (i, e)
            risali(i, v)
    fine = lib.get_material_property_input_node(m, P.MP_EMISSIVE_COLOR)
    risali(fine, [])
    assert tex, "non trovo Tex * Tint"
    to = g.n("TextureObjectParameter", parameter_name="MapTex", texture=WHITE)
    code = """
float3 d = normalize(N);
float3 q = float3(dot(d, X.xyz), dot(d, Y.xyz), dot(d, Z.xyz));
float3 w = pow(abs(q), 8); w /= w.x + w.y + w.z;
q *= Z.w;
float2 o = float2(X.w, Y.w);
float3 c = Texture2DSample(T, TSampler, q.xy + o).rgb * w.z + Texture2DSample(T, TSampler, q.zy + o).rgb * w.x + Texture2DSample(T, TSampler, q.xz + o).rgb * w.y;
float3 far = FACE.rgb * clamp(dot(c, 0.333) / max(dot(AVG.rgb, 0.333), 0.004), 0.25, 3.0);
c = pow(max(c, 0.0) * 2.0, 1.3) * 1.15;   // piu' contrasto: senza luci e ombre del motore era slavato
return K <= 0.0 ? FACE.rgb : lerp(FACE.rgb, lerp(far, c, saturate(K * 1.333 - 0.333)), saturate(K * 4.0));
"""
    X, Y, Z = g.vec("MapX", (1, 0, 0, 0)), g.vec("MapY", (0, 1, 0, 0)), g.vec("MapN", (0, 0, 1, 1))
    c = g.cus(code, 3, N=g.n("VertexNormalWS"), X=(X, "RGBA"), Y=(Y, "RGBA"), Z=(Z, "RGBA"), T=to, FACE=(tex[0], "RGB"), AVG=g.vec("MapAvg", (0.1, 0.1, 0.1, 1)), K=g.num("MapK", 0.0))
    lib.connect_material_expressions(c, "", tex[1], "A")
    fine.set_editor_property("desc", "MAPPA")
    lib.recompile_material(m); eal.save_asset("/Game/Materials/M_PlanetTex", False)
    unreal.log_warning("LONTANO: M_PlanetTex pronto")

# --- i palazzi
PATH = "/Game/Materials/M_FarCity"
if eal.does_asset_exist(PATH): m = eal.load_asset(PATH); lib.delete_all_material_expressions(m)
else: m = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_FarCity", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("used_with_instanced_static_meshes", True)
g = G(m, -1800, -800)
cd = [g.n("PerInstanceCustomData", data_index=i, const_default_value=0.5) for i in range(8)]
vn = g.n("VertexNormalWS"); uv = g.n("TextureCoordinate")
common = """
float wall = abs(N.z) < 0.5 ? 1.0 : 0.0;
float2 q = float2(UV.x * max(round(W / 3.5), 2.0), UV.y * max(round(H / 3.5), 2.0));
float2 f = frac(q), c = floor(q);
float far = saturate(1.5 - max(fwidth(q.x), fwidth(q.y)) * 1.6);
float win = wall * (f.x > 0.2 && f.x < 0.8 && f.y > 0.25 && f.y < 0.8 ? 1.0 : 0.0);
float r = frac(sin(dot(c + float2(SX, SY) * 0.01, float2(12.9898, 78.233))) * 43758.5453);
"""
ins = dict(N=vn, UV=uv, W=cd[6], H=cd[7], SX=cd[4], SY=cd[5], L=cd[3])
col = g.cus(common + "return float3(CR, CG, CB) * lerp(lerp(1.0, 0.72, wall), lerp(1.0, 0.18 + 0.25 * r, win), far * wall) * (wall > 0 ? 1.0 : 0.85);", 3, CR=cd[0], CG=cd[1], CB=cd[2], **ins)
em = g.cus(common + "return float3(1.0, 0.72, 0.4) * (r < L ? 1.0 : 0.0) * lerp(0.25 * wall, win, far) * 1.6;", 3, **ins)
lib.connect_material_property(col, "", P.MP_BASE_COLOR); lib.connect_material_property(em, "", P.MP_EMISSIVE_COLOR)
ro = g.n("Constant", r=0.9); lib.connect_material_property(ro, "", P.MP_ROUGHNESS)
sp = g.n("Constant", r=0.2); lib.connect_material_property(sp, "", P.MP_SPECULAR)
w = g.cus("float d2 = dot(R.xy, R.xy); float2 c = float2(SX, SY) - CAM.xy; float h = max(HOLE, 0.0); return float3(0, 0, -K * d2 - (dot(c, c) < h * h ? 60000.0 : 0.0));", 3,
          R=g.rel(), K=g.curve(), SX=cd[4], SY=cd[5], CAM=(g.vec("CamRel", (1e9, 1e9, 0, 0)), "RGB"), HOLE=g.num("Hole", 0.0))
lib.connect_material_property(w, "", P.MP_WORLD_POSITION_OFFSET)
lib.recompile_material(m); eal.save_asset(PATH, False)
unreal.log_warning("LONTANO: M_FarCity pronto")

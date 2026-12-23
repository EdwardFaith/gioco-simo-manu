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

# --- i palazzi (M_FarCity) e la sfera (M_PlanetTex): ora in Tools/build_spazio_materiali.py

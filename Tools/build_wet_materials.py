# EYE IN THE SKY - (Claude di Manu) il mondo BAGNATO: asfalto lucido, pozzanghere, neon che sfarfallano.
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_wet_materials.py" -unattended -nop4
#
# MPC_Planet prende tre numeri nuovi, li mette il codice (Terra/EyeTerraDirector.cpp):
#   Wet = quanto e' bagnato il pianeta (0..1), Rain = quanto piove adesso (0..1), PlanetX = la X del centro del pianeta.
# M_Voxel: il secondo numero delle UV (lo scrive Terra/EyeVoxelWorld.cpp) dice che faccia e':
#   0 al coperto, 1 sotto il cielo (si bagna), 2 neon, 3 schermo, 4 uovo luminoso.
# PlanetX serve alla PRECISIONE: i pianeti lontani stanno a centinaia di km dall'origine e li' i disegni dei blocchi si
# sgranavano (i fori del cemento diventavano trattini). Si puo' rilanciare: se e' gia' fatto, riscrive solo i codici.
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty

# ---------------------------------------------------------------- i numeri del pianeta
mpc = eal.load_asset("/Game/Materials/MPC_Planet")
params = list(mpc.get_editor_property("scalar_parameters"))
have = [str(p.get_editor_property("parameter_name")) for p in params]
for n in ("Wet", "Rain", "PlanetX"):
    if n not in have:
        p = unreal.CollectionScalarParameter()
        p.set_editor_property("parameter_name", n)
        p.set_editor_property("default_value", 0.0)
        params.append(p)
mpc.set_editor_property("scalar_parameters", params)
eal.save_asset("/Game/Materials/MPC_Planet", False)

NOISE = """
#define EYE_N(P2, A, B) frac(sin(dot(P2, float2(A, B))) * 43758.5453)
float2 eq; float2 ei; float2 ef;
#define EYE_VN(OUT, UV2, A, B) eq = (UV2); ei = floor(eq); ef = frac(eq); ef = ef * ef * (3.0 - 2.0 * ef); \\
  float OUT = lerp(lerp(EYE_N(ei, A, B), EYE_N(ei + float2(1, 0), A, B), ef.x), lerp(EYE_N(ei + float2(0, 1), A, B), EYE_N(ei + float2(1, 1), A, B), ef.x), ef.y);
"""

# x = umido, y = pozzanghera
WET = NOISE + """
if (WET < 0.01 || SKY < 0.5 || SKY > 1.5) return float2(0, 0);
int pat = (int)round(PAT);
if (pat == 14) return float2(0, 0);
float3 p = WP / 50.0;
float up = saturate((N.z - 0.75) * 6.0);
EYE_VN(a, p.xy * 0.16, 127.1, 311.7)
EYE_VN(b, p.xy * 0.71, 269.5, 183.3)
float n = a * 0.72 + b * 0.28;
float soak = (pat == 6 || pat == 7 || pat == 16) ? 0.25 : ((pat == 18 || pat == 2) ? 0.5 : 1.0);
float lim = lerp(0.95, 0.56, WET);
float pud = smoothstep(lim, lim + 0.05, n) * up * step(0.9, soak);
// sui muri: colature
float drip = EYE_N(floor(float2(p.x + p.y, 0.0) * 7.0), 12.7, 4.1);
float wall = 0.35 + 0.5 * drip;
float damp = WET * soak * lerp(wall, 0.75 + 0.25 * smoothstep(lim - 0.22, lim, n), up);
return float2(saturate(damp), saturate(pud));
"""

BASE = """
float g = dot(C, float3(0.3, 0.59, 0.11));
float3 d = lerp(C, (C * 1.15 - g * 0.15) * 0.62, M.x);
return max(lerp(d, C * 0.22, M.y), 0.0);
"""

ROUGH = "return lerp(lerp(R, min(R, 0.46), M.x), 0.05, M.y);"
SPEC = "return lerp(lerp(0.3, 0.5, M.x), 0.75, M.y);"

# la pozzanghera e' piatta, con gli anelli delle gocce quando piove
NORMAL = """
float3 n = normalize(NB);
if (M.y < 0.01) return n;
float3 flat3 = float3(0, 0, 1);
float2 sum = 0;
if (RAIN > 0.01)
{
    float2 u = WP.xy / 38.0;
    for (int k = 0; k < 3; ++k)
    {
        float2 q = u * (1.0 + k * 0.37) + k * 17.3;
        float2 i = floor(q);
        float2 f = frac(q) - 0.5;
        float h = frac(sin(dot(i, float2(127.1, 311.7)) + k * 7.0) * 43758.5453);
        float t = frac(T * (0.9 + h * 0.6) + h * 9.0);
        float2 c = (float2(frac(h * 13.7), frac(h * 71.3)) - 0.5) * 0.5;
        float r = length(f - c);
        float w = sin((r - t * 0.45) * 60.0) * exp(-abs(r - t * 0.45) * 26.0) * (1.0 - t) * step(h, RAIN);
        sum += (f - c) / max(r, 0.02) * w;
    }
    sum += 0.05 * float2(sin(WP.x * 0.11 + T * 2.1), cos(WP.y * 0.13 - T * 1.7)) * RAIN;
}
return normalize(lerp(n, normalize(flat3 + float3(sum * 0.35, 0)), M.y));
"""

EMIS = """
float3 c = pow(max(VC.rgb, 0.0001), 2.2);
float k = 1.0;
int kind = (int)round(KIND);
float3 p = WP / 50.0;
if (kind == 2)
{
    // neon: un'insegna su tre e' rotta e frigge, una su otto e' quasi spenta
    float h = frac(sin(dot(floor(p / 9.0), float3(12.9898, 78.233, 37.719))) * 43758.5453);
    float b = frac(sin(floor(T * 14.0) * 12.7 + h * 91.0) * 437.5);
    float slow = frac(sin(floor(T * 0.8 + h * 5.0) * 45.1 + h * 17.0) * 437.5);
    if (h < 0.33) k = (slow > 0.45) ? (b > 0.35 ? 1.0 : 0.08) : 1.0;
    else if (h > 0.88) k = b > 0.9 ? 0.9 : 0.06;
    k *= 0.94 + 0.06 * sin(T * 38.0 + h * 40.0);
}
else if (kind == 3)
{
    // schermi rotti: immagine a blocchi che cambia, righe che scorrono, ogni tanto il buio
    float h = frac(sin(dot(floor(p / 16.0), float3(12.9898, 78.233, 37.719))) * 43758.5453);
    float img = floor(T * 0.35 + h * 7.0);
    float3 cel = floor(p * 1.0);
    float px = frac(sin(dot(cel, float3(27.1, 61.7, 13.3)) + img * 3.7) * 43758.5453);
    float scan = 0.75 + 0.25 * sin(p.z * 38.0 - T * 9.0);
    float roll = smoothstep(0.9, 1.0, frac(p.z * 0.11 - T * 0.23 + h));
    float off = frac(sin(floor(T * 6.0) * 3.1 + h * 77.0) * 437.5) > 0.93 ? 0.1 : 1.0;
    k = (0.35 + 1.3 * px) * scan * off + roll * 1.6;
    c = lerp(c, c.brg * 0.8, step(0.72, frac(px * 7.3 + img * 0.31)));
}
else if (kind == 4)
{
    float h = frac(sin(dot(floor(p / 5.0), float3(12.9898, 78.233, 37.719))) * 43758.5453);
    k = 0.72 + 0.38 * sin(T * (1.1 + h) + h * 30.0);
}
return c * VA * 14.0 * k;
"""

# la posizione del punto, misurata dal centro del suo pianeta. A mano: il nodo Subtract toglierebbe un numero enorme dalla
# parte piccola della posizione e perderebbe tutta la precisione (8 cm su Tempesta).
LOC = """
float3 t = Parameters.LWCData.AbsoluteWorldPosition.Tile * UE_LWC_RENDER_TILE_SIZE;
t.x -= PX;
return t + Parameters.LWCData.AbsoluteWorldPosition.Offset;
"""

m = eal.load_asset("/Game/Materials/M_Voxel")
X, Y = -2600, -1200


def node(cls, x, y):
    return lib.create_material_expression(m, cls, x, y)


def coll(name, x, y):
    n = node(unreal.MaterialExpressionCollectionParameter, x, y)
    n.set_editor_property("collection", mpc)
    n.set_editor_property("parameter_name", name)
    return n


def custom(desc, code, out, names, x, y):
    n = node(unreal.MaterialExpressionCustom, x, y)
    n.set_editor_property("description", desc)
    n.set_editor_property("code", code)
    n.set_editor_property("output_type", out)
    ins = []
    for a in names:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", a)
        ins.append(i)
    n.set_editor_property("inputs", ins)
    return n


CODES = {"EyeLoc": LOC, "EyeWet": WET, "EyeBase": BASE, "EyeRough": ROUGH, "EyeSpec": SPEC, "EyeNormal": NORMAL, "EyeEmis": EMIS}
base = lib.get_material_property_input_node(m, MP.MP_BASE_COLOR)
if str(base.get_editor_property("description")) == "EyeBase":
    # gia' fatto: si riscrivono solo i codici
    todo, seen = [lib.get_material_property_input_node(m, p) for p in (MP.MP_BASE_COLOR, MP.MP_ROUGHNESS, MP.MP_SPECULAR, MP.MP_NORMAL, MP.MP_EMISSIVE_COLOR)], set()
    while todo:
        e = todo.pop()
        if e is None or e in seen:
            continue
        seen.add(e)
        if isinstance(e, unreal.MaterialExpressionCustom) and str(e.get_editor_property("description")) in CODES:
            e.set_editor_property("code", CODES[str(e.get_editor_property("description"))])
        todo += list(lib.get_inputs_for_material_expression(m, e))
else:
    rough = lib.get_material_property_input_node(m, MP.MP_ROUGHNESS)
    normal = lib.get_material_property_input_node(m, MP.MP_NORMAL)
    height = lib.get_inputs_for_material_expression(m, normal)[0]
    # la posizione vicino allo zero, su ogni pianeta (la sottrazione e' in doppia precisione)
    loc = custom("EyeLoc", LOC, unreal.CustomMaterialOutputType.CMOT_FLOAT3, ["PX"], X + 400, Y + 40)
    lib.connect_material_expressions(coll("PlanetX", X, Y + 120), "", loc, "PX")
    for e in (base, height, normal):
        lib.connect_material_expressions(loc, "", e, "WP")
    nrm = node(unreal.MaterialExpressionVertexNormalWS, X, Y + 380)
    uv = node(unreal.MaterialExpressionTextureCoordinate, X, Y + 500)
    pat = node(unreal.MaterialExpressionComponentMask, X + 200, Y + 480)
    sky = node(unreal.MaterialExpressionComponentMask, X + 200, Y + 560)
    for n, r in ((pat, True), (sky, False)):
        n.set_editor_property("r", r)
        n.set_editor_property("g", not r)
        n.set_editor_property("b", False)
        n.set_editor_property("a", False)
        lib.connect_material_expressions(uv, "", n, "")
    wet, rain = coll("Wet", X, Y + 640), coll("Rain", X, Y + 760)
    tm = node(unreal.MaterialExpressionTime, X, Y + 880)
    F = unreal.CustomMaterialOutputType
    mask = custom("EyeWet", WET, F.CMOT_FLOAT2, ["WP", "N", "SKY", "WET", "PAT"], X + 700, Y + 300)
    for a, e in (("WP", loc), ("N", nrm), ("SKY", sky), ("WET", wet), ("PAT", pat)):
        lib.connect_material_expressions(e, "", mask, a)
    b2 = custom("EyeBase", BASE, F.CMOT_FLOAT3, ["C", "M"], X + 1000, Y)
    lib.connect_material_expressions(base, "", b2, "C")
    r2 = custom("EyeRough", ROUGH, F.CMOT_FLOAT1, ["R", "M"], X + 1000, Y + 150)
    lib.connect_material_expressions(rough, "", r2, "R")
    s2 = custom("EyeSpec", SPEC, F.CMOT_FLOAT1, ["M"], X + 1000, Y + 300)
    n2 = custom("EyeNormal", NORMAL, F.CMOT_FLOAT3, ["NB", "WP", "M", "RAIN", "T"], X + 1000, Y + 450)
    for a, e in (("NB", normal), ("WP", loc), ("RAIN", rain), ("T", tm)):
        lib.connect_material_expressions(e, "", n2, a)
    for e in (b2, r2, s2, n2):
        lib.connect_material_expressions(mask, "", e, "M")
    vc = node(unreal.MaterialExpressionVertexColor, X, Y + 1000)
    em = custom("EyeEmis", EMIS, F.CMOT_FLOAT3, ["VC", "VA", "WP", "KIND", "T"], X + 1000, Y + 700)
    lib.connect_material_expressions(vc, "", em, "VC")
    lib.connect_material_expressions(vc, "A", em, "VA")
    for a, e in (("WP", loc), ("KIND", sky), ("T", tm)):
        lib.connect_material_expressions(e, "", em, a)
    lib.connect_material_property(b2, "", MP.MP_BASE_COLOR)
    lib.connect_material_property(r2, "", MP.MP_ROUGHNESS)
    lib.connect_material_property(s2, "", MP.MP_SPECULAR)
    lib.connect_material_property(n2, "", MP.MP_NORMAL)
    lib.connect_material_property(em, "", MP.MP_EMISSIVE_COLOR)

# le crepe di roccia e asfalto erano al contrario: chiare su fondo scuro. Ora sono scure.
FIX = (("float crack = 1.0 - smoothstep(0.0, 0.025, abs(n1 - 0.5)) * 0.7;", "float crack = lerp(0.25, 0.62, smoothstep(0.0, 0.03, abs(n1 - 0.5)));"),
       ("float crack = 1.0 - smoothstep(0.0, 0.035, abs(n1 - 0.5)) * 0.55;", "float crack = lerp(0.28, 0.6, smoothstep(0.0, 0.035, abs(n1 - 0.5)));"))


def fix_cracks(mat):
    todo, seen = [lib.get_material_property_input_node(mat, MP.MP_BASE_COLOR)], set()
    while todo:
        e = todo.pop()
        if e is None or e in seen:
            continue
        seen.add(e)
        if isinstance(e, unreal.MaterialExpressionCustom):
            c = str(e.get_editor_property("code"))
            n = c
            for a, b in FIX:
                n = n.replace(a, b)
            if n != c:
                e.set_editor_property("code", n)
                unreal.log_warning("BAGNATO: crepe corrette in " + mat.get_name())
        todo += list(lib.get_inputs_for_material_expression(mat, e))


fix_cracks(m)
ship = eal.load_asset("/Game/Materials/M_VoxelShip")   # i pezzi di citta' che cadono: stesso disegno
if ship:
    fix_cracks(ship)
    lib.recompile_material(ship)
    eal.save_asset("/Game/Materials/M_VoxelShip", False)
lib.recompile_material(m)
eal.save_asset("/Game/Materials/M_Voxel", False)
unreal.log_warning("BAGNATO: M_Voxel e MPC_Planet aggiornati")

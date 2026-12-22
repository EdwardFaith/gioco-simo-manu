# EYE IN THE SKY - (Claude di Manu) TUTTO A CUBETTI: lo strato dei cubetti sopra i materiali del gioco.
#   UnrealEditor-Cmd.exe <progetto> -run=pythonscript -script=<...>/Tools/build_cubetti_mondo.py
# M_Voxel (il mondo), M_VoxelShip (navi, incrociatori, caserme) e M_TerraBody (i pezzi fatti di forme semplici: arma in mano,
# mani, compagno, torrette, mobili) tengono i loro disegni: qui si aggiunge l'ultimo strato. Si puo' rilanciare: il vecchio si toglie.
# Quanto e' grande il cubetto: 12,5 cm; una mesh puo' dirne un altro col CustomPrimitiveData 10 (gli incrociatori: 100 cm).
# LA NAVE DEL GIOCATORE (il dato "Nave" = 1): cubetti della meta' (6,25 cm), piu' codice, e un'onda di luce che la attraversa.
#   in volo lo dice la mesh (CustomPrimitiveData 11), posata e' fatta di blocchi del mondo: lo dice la scatola NaveA/NaveB (MPC_Planet).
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
for nome in ("NaveA", "NaveB"):
    if nome not in [str(p.get_editor_property("parameter_name")) for p in vet]:
        p = unreal.CollectionVectorParameter(); p.set_editor_property("parameter_name", nome); p.set_editor_property("default_value", unreal.LinearColor(0, 0, 0, 0))
        vet.append(p); mpc.set_editor_property("vector_parameters", vet); nuovi = True
if nuovi: eal.save_asset("/Game/Materials/MPC_Planet", False)

# il posto sulla faccia, contato in cubetti (v in giu')
FACCIA = """
float s = (CP > 0.5 ? CP : 12.5) * (K > 0.5 ? 0.5 : 1.0);
float3 a = abs(cross(ddx(P), ddy(P)));
return (a.z > a.x && a.z > a.y ? P.xy : (a.x > a.y ? float2(P.y, -P.z) : float2(P.x, -P.z))) / s;"""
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
return C * min(1.0, 0.62 / max(forte, 0.001)) * lerp(1.0, (0.86 + 0.28 * Q.z) * lerp(0.50, 1.04, Q.x), Q.y);"""
# l'onda: ogni sei secondi una fascia di luce corre lungo la nave e accende gli spigoli dei cubetti che tocca
ACCESO = """
float3 v = B / max(max(B.r, max(B.g, B.b)), 1e-3);
float g = dot(v, 0.3333); v = saturate(lerp(g.xxx, v, 1.9));
float x = frac(P.x / 2600.0 - T * 0.16), fascia = smoothstep(0.86, 0.985, x) * (1.0 - smoothstep(0.985, 1.0, x));
float onda = K * saturate(COD) * fascia * fascia * Q.y * ((1.0 - Q.x) * 1.4 + step(0.86, Q.z) * 0.9);
// le lampade da vicino: tanti cubetti accesi uno per uno, coi solchi bui; da lontano (Q.y = 0) la luce piena di prima
float forte = max(E.r, max(E.g, E.b));
float3 lampada = E * (0.5 + 0.55 * Q.z) * lerp(0.12, 1.0, Q.x) / (1.0 + 0.4 * max(forte - 1.0, 0.0));
return lerp(E, lampada, Q.y) + (v * 0.32 + B * 1.4) * Q.w * COD * (1.0 + 0.7 * K) + (v + 0.25) * onda;"""
STRATO = ("EyeCuboBase", "EyeCuboNormale", "EyeCuboLuce")


def strato(nome, tipo):
    path = "/Game/Materials/" + nome
    m = eal.load_asset(path)
    codici = {"EyePosto": POSTO, "EyeFaccia": FACCIA_PEZZO if tipo == "pezzo" else FACCIA, "EyeCubo": MC.CUBO, "EyeCuboBase": COLORE,
              "EyeCuboLuce": ACCESO, "EyeCuboNormale": MC.NORMALE, "EyeNaveDentro": DENTRO}
    desc = lambda e: str(e.get_editor_property("description")) if isinstance(e, unreal.MaterialExpressionCustom) else ""
    nomi = lambda e: [str(i.get_editor_property("input_name")) for i in e.get_editor_property("inputs")]
    fin = {p: lib.get_material_property_input_node(m, p) for p in (MP.MP_BASE_COLOR, MP.MP_NORMAL, MP.MP_EMISSIVE_COLOR)}
    # lo strato di prima: sotto c'e' il materiale vero (l'ingresso C, N, E); i suoi pezzi si buttano
    vecchi = set()
    for p, k in ((MP.MP_BASE_COLOR, "C"), (MP.MP_NORMAL, "N"), (MP.MP_EMISSIVE_COLOR, "E")):
        e = fin[p]
        if desc(e) in STRATO:
            todo = [e]
            while todo:
                x = todo.pop()
                if desc(x) in codici and x not in vecchi: vecchi.add(x); todo += [i for i in lib.get_inputs_for_material_expression(m, x) if i]
            fin[p] = list(lib.get_inputs_for_material_expression(m, e))[nomi(e).index(k)]
    if isinstance(fin[MP.MP_EMISSIVE_COLOR], unreal.MaterialExpressionConstant): fin[MP.MP_EMISSIVE_COLOR] = None
    todo, seen, wp = [e for e in fin.values() if e], set(), None
    while todo:
        e = todo.pop(0)
        if e is None or e in seen: continue
        seen.add(e)
        ins = list(lib.get_inputs_for_material_expression(m, e))
        if wp is None and isinstance(e, unreal.MaterialExpressionCustom) and "WP" in nomi(e) and nomi(e).index("WP") < len(ins): wp = ins[nomi(e).index("WP")]
        todo += ins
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
        loc = n("TransformPosition", transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
        wpos = n("WorldPosition"); wpos.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        assert lib.connect_material_expressions(wpos, "", loc, "")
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
        else: nave = dato("Nave", 11)
        u = cus("EyeFaccia", 2, P=wp, CP=cp, K=nave)
    q = cus("EyeCubo", 4, U=u, T=tempo, RND=zero)
    pos = n("WorldPosition"); pos.set_editor_property("world_position_shader_offset", unreal.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    ts = m.get_editor_property("tangent_space_normal")
    nb = fin[MP.MP_NORMAL] if fin[MP.MP_NORMAL] and not ts else n("VertexNormalWS")
    if ts and fin[MP.MP_NORMAL]: unreal.log_warning("CUBETTI: %s aveva la normale in spazio tangente, sostituita" % nome)
    m.set_editor_property("tangent_space_normal", False)
    cod = n("CollectionParameter", collection=mpc, parameter_name="Codice")
    base = fin[MP.MP_BASE_COLOR]; em = fin[MP.MP_EMISSIVE_COLOR] or zero
    lib.connect_material_property(cus("EyeCuboBase", 3, C=base, Q=q), "", MP.MP_BASE_COLOR)
    lib.connect_material_property(cus("EyeCuboNormale", 3, U=u, P=pos, N=nb), "", MP.MP_NORMAL)
    lib.connect_material_property(cus("EyeCuboLuce", 3, E=em, B=base, Q=q, COD=cod, P=wp, K=nave, T=tempo), "", MP.MP_EMISSIVE_COLOR)
    for e in vecchi: lib.delete_material_expression(m, e)
    lib.recompile_material(m); eal.save_asset(path, False)
    unreal.log_warning("CUBETTI: %s pronto (tolti %d pezzi di prima)" % (nome, len(vecchi)))


def vettore(n, nome):
    """Un vettore di MPC_Planet con anche l'alfa (il CollectionParameter esce gia' in quattro numeri)."""
    return n("CollectionParameter", collection=mpc, parameter_name=nome)


for nome, tipo in (("M_Voxel", "mondo"), ("M_VoxelShip", "nave"), ("M_TerraBody", "pezzo")): strato(nome, tipo)
if "EYE_SOLO_MONDO" not in os.environ:
    MC.materiale()
    exec(compile(open(os.path.join(os.path.dirname(MC.__file__), "build_filtro_material.py"), encoding="utf-8").read(), "filtro", "exec"))

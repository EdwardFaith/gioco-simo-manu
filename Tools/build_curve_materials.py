# EYE IN THE SKY - FASE B: il mondo a blocchi si curva come il pianeta (decollo e rientro continui).
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_curve_materials.py" -unattended -nop4
#
# Crea /Game/Materials/MPC_Planet (un numero: "Curve" = K / (2 * raggio del pianeta), lo mette il codice
# ogni fotogramma in Space/EyeTerraPlanets.cpp: 0 a terra, pieno in orbita) e aggiunge a M_Voxel,
# M_PlanetSurface, M_TerraParticle e M_TerraBody lo spostamento in giu':
#     dz = -Curve * (dx^2 + dy^2)      (dx, dy = distanza dalla camera)
# cosi' il suolo lontano scende come la superficie della sfera che sta sotto (stessa curva).
# M_TerraBody lo usa da tutti (persone, mostri, navi...): li' la curva vale solo se il componente ha il dato
# personalizzato 8 = 1 (l'acqua e le nuvole). Se un materiale ha gia' lo spostamento, non lo tocca.
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
MPC = "/Game/Materials/MPC_Planet"

if eal.does_asset_exist(MPC):
    mpc = eal.load_asset(MPC)
else:
    mpc = unreal.AssetToolsHelpers.get_asset_tools().create_asset("MPC_Planet", "/Game/Materials", unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    p = unreal.CollectionScalarParameter()
    p.set_editor_property("parameter_name", "Curve")
    p.set_editor_property("default_value", 0.0)
    mpc.set_editor_property("scalar_parameters", [p])
    eal.save_asset(MPC)


def add_curve(name, gated):
    full = "/Game/Materials/" + name
    m = eal.load_asset(full)
    if lib.get_material_property_input_node(m, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET):
        unreal.log("CURVA %s: ha gia' lo spostamento, lasciato com'e'" % name)
        return
    X, Y = -1600, 1400
    wp = lib.create_material_expression(m, unreal.MaterialExpressionWorldPosition, X, Y)
    cam = lib.create_material_expression(m, unreal.MaterialExpressionCameraPositionWS, X, Y + 120)
    d = lib.create_material_expression(m, unreal.MaterialExpressionSubtract, X + 220, Y + 40)
    lib.connect_material_expressions(wp, "", d, "A")
    lib.connect_material_expressions(cam, "", d, "B")
    xy = lib.create_material_expression(m, unreal.MaterialExpressionComponentMask, X + 400, Y + 40)
    xy.set_editor_property("r", True)
    xy.set_editor_property("g", True)
    xy.set_editor_property("b", False)
    xy.set_editor_property("a", False)
    lib.connect_material_expressions(d, "", xy, "")
    d2 = lib.create_material_expression(m, unreal.MaterialExpressionDotProduct, X + 580, Y + 40)
    lib.connect_material_expressions(xy, "", d2, "A")
    lib.connect_material_expressions(xy, "", d2, "B")
    k = lib.create_material_expression(m, unreal.MaterialExpressionCollectionParameter, X + 580, Y + 200)
    k.set_editor_property("collection", mpc)
    k.set_editor_property("parameter_name", "Curve")
    mul = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, X + 780, Y + 80)
    lib.connect_material_expressions(d2, "", mul, "A")
    lib.connect_material_expressions(k, "", mul, "B")
    last = mul
    if gated:
        g = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, X + 780, Y + 260)
        g.set_editor_property("parameter_name", "Curved")
        g.set_editor_property("default_value", 0.0)
        g.set_editor_property("use_custom_primitive_data", True)
        g.set_editor_property("primitive_data_index", 8)
        mg = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, X + 960, Y + 120)
        lib.connect_material_expressions(mul, "", mg, "A")
        lib.connect_material_expressions(g, "", mg, "B")
        last = mg
    neg = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, X + 1120, Y + 120)
    neg.set_editor_property("const_b", -1.0)
    lib.connect_material_expressions(last, "", neg, "A")
    zero = lib.create_material_expression(m, unreal.MaterialExpressionConstant2Vector, X + 1120, Y + 20)
    v = lib.create_material_expression(m, unreal.MaterialExpressionAppendVector, X + 1300, Y + 80)
    lib.connect_material_expressions(zero, "", v, "A")
    lib.connect_material_expressions(neg, "", v, "B")
    lib.connect_material_property(v, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m)
    eal.save_asset(full)
    unreal.log("CURVA %s: spostamento aggiunto (gated=%s)" % (name, gated))


add_curve("M_Voxel", False)
add_curve("M_PlanetSurface", False)
add_curve("M_TerraParticle", False)
add_curve("M_TerraScheggia", False)
add_curve("M_TerraBody", True)
unreal.log("CURVA finita")

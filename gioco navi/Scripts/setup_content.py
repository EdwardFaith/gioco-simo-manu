# Crea i pochi asset del progetto: 3 materiali luminosi e la mappa vuota "Spazio".
# Tutto il resto (navi, pianeti, asteroidi...) viene costruito dal codice C++ a runtime.
#
# Uso (lo fa gia' Scripts/build.ps1):
#   UnrealEditor-Cmd.exe CorsariStellari.uproject -run=pythonscript -script="Scripts/setup_content.py"
import unreal

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def make_material(name, blend, fresnel):
    folder = "/Game/Materials"
    path = folder + "/" + name
    if eal.does_asset_exist(path):
        eal.delete_asset(path)
    mat = asset_tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", blend)
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -700, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))

    intensity = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 250)
    intensity.set_editor_property("parameter_name", "Intensity")
    intensity.set_editor_property("default_value", 1.0)

    mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -400, 100)
    mel.connect_material_expressions(color, "", mul, "A")
    mel.connect_material_expressions(intensity, "", mul, "B")
    out = mul

    if fresnel:
        fr = mel.create_material_expression(mat, unreal.MaterialExpressionFresnel, -400, 350)
        fr.set_editor_property("exponent", 2.5)
        fr.set_editor_property("base_reflect_fraction", 0.0)
        mul2 = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 200)
        mel.connect_material_expressions(mul, "", mul2, "A")
        mel.connect_material_expressions(fr, "", mul2, "B")
        out = mul2

    mel.connect_material_property(out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    unreal.log("Creato materiale " + path)


make_material("M_GlowSolid", unreal.BlendMode.BLEND_OPAQUE, False)
make_material("M_GlowAdd", unreal.BlendMode.BLEND_ADDITIVE, False)
make_material("M_Halo", unreal.BlendMode.BLEND_ADDITIVE, True)

if not eal.does_asset_exist("/Game/Maps/Spazio"):
    world = asset_tools.create_asset("Spazio", "/Game/Maps", unreal.World, unreal.WorldFactory())
    eal.save_loaded_asset(world)
    unreal.log("Creata mappa /Game/Maps/Spazio")

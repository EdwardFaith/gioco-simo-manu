# EYE IN THE SKY - crea /Game/Materials/M_TerraSmoke (il fumo semitrasparente a cubetti).
#
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_smoke_material.py" -unattended -nop4
#
# Dati per cubetto (InstancedStaticMesh, come M_TerraParticle): 0,1,2 = colore, 3 = opacita' (0..1).
# La cambia il codice ogni fotogramma (Terra/EyeTerraFX.cpp): il fumo nasce piu' denso e sfuma.
import unreal

PATH = "/Game/Materials"
NAME = "M_TerraSmoke"
lib = unreal.MaterialEditingLibrary
full = PATH + "/" + NAME
if unreal.EditorAssetLibrary.does_asset_exist(full):
    unreal.EditorAssetLibrary.delete_asset(full)

mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, PATH, unreal.Material, unreal.MaterialFactoryNew())
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("used_with_instanced_static_meshes", True)


def cd(i, y):
    n = lib.create_material_expression(mat, unreal.MaterialExpressionPerInstanceCustomData, -800, y)
    n.set_editor_property("data_index", i)
    return n


r, g, b, a = cd(0, 0), cd(1, 120), cd(2, 240), cd(3, 400)
rg = lib.create_material_expression(mat, unreal.MaterialExpressionAppendVector, -550, 60)
lib.connect_material_expressions(r, "", rg, "A")
lib.connect_material_expressions(g, "", rg, "B")
rgb = lib.create_material_expression(mat, unreal.MaterialExpressionAppendVector, -350, 120)
lib.connect_material_expressions(rg, "", rgb, "A")
lib.connect_material_expressions(b, "", rgb, "B")
lib.connect_material_property(rgb, "", unreal.MaterialProperty.MP_BASE_COLOR)
lib.connect_material_property(a, "", unreal.MaterialProperty.MP_OPACITY)
rough = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -350, 300)
rough.set_editor_property("r", 1.0)
lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(full)
unreal.log("M_TerraSmoke creato")

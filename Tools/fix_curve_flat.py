# EYE IN THE SKY - la curva del pianeta (fase B) NON vale per le navi e i pezzi di blocchi staccati:
# in M_Voxel lo spostamento viene moltiplicato per (1 - Flat), Flat = dato personalizzato 9 del componente.
# Il codice mette 9 = 1 sulle mesh staccate (AEyeVoxelWorld::DetachToMesh / MeshFromCells / navi / giganti).
# Uso (editor chiuso):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/fix_curve_flat.py" -unattended -nop4
import unreal
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
full = "/Game/Materials/M_Voxel"
m = eal.load_asset(full)
old = lib.get_material_property_input_node(m, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
done = False
for e in lib.get_material_expressions(m) if hasattr(lib, "get_material_expressions") else []:
    pass
if old is None:
    unreal.log_error("FLAT: M_Voxel senza spostamento")
else:
    X, Y = -100, 1700
    f = lib.create_material_expression(m, unreal.MaterialExpressionScalarParameter, X, Y + 160)
    f.set_editor_property("parameter_name", "Flat")
    f.set_editor_property("default_value", 0.0)
    f.set_editor_property("use_custom_primitive_data", True)
    f.set_editor_property("primitive_data_index", 9)
    om = lib.create_material_expression(m, unreal.MaterialExpressionOneMinus, X + 200, Y + 160)
    lib.connect_material_expressions(f, "", om, "")
    mul = lib.create_material_expression(m, unreal.MaterialExpressionMultiply, X + 400, Y + 80)
    lib.connect_material_expressions(old, "", mul, "A")
    lib.connect_material_expressions(om, "", mul, "B")
    lib.connect_material_property(mul, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(m)
    eal.save_asset(full)
    unreal.log("FLAT: M_Voxel aggiornato")

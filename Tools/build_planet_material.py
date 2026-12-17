# EYE IN THE SKY - crea /Game/Materials/M_PlanetTex (il materiale delle facce dei pianeti).
#
# Uso (editor chiuso, una volta sola; il .uasset poi sta nel repo):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/build_planet_material.py" -unattended -nop4
#
# Parametri (li cambia il codice, Space/EyeTerraPlanets.cpp):
#   Tex   (texture)  la faccia: colore in RGB, in A quanto brilla da sola (la lava)
#   Tint  (colore)   moltiplica la faccia (mentre la texture si prepara: il colore medio del pianeta)
#   Glow  (numero)   quanto brilla la parte "A"
#   LightDir (colore XYZ) la direzione (mondo) dal pianeta verso l'Occhio: da li' arriva la luce
#   LightK, Ambient  quanto e' forte la luce dell'Occhio e quanto si vede il lato della notte
#   Atmo  (colore)   l'atmosfera: il bordo che si accende (Fresnel)
#   AtmoK (numero)   quanto e' forte l'atmosfera
import unreal

PATH = "/Game/Materials"
NAME = "M_PlanetTex"
lib = unreal.MaterialEditingLibrary

full = PATH + "/" + NAME
if unreal.EditorAssetLibrary.does_asset_exist(full):
    unreal.EditorAssetLibrary.delete_asset(full)

tools = unreal.AssetToolsHelpers.get_asset_tools()
mat = tools.create_asset(NAME, PATH, unreal.Material, unreal.MaterialFactoryNew())
# senza luce del motore: ogni pianeta e' illuminato dalla SUA direzione verso l'Occhio (LightDir)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)


def node(cls, x, y):
    return lib.create_material_expression(mat, cls, x, y)


def param(cls, name, x, y, value):
    n = node(cls, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", value)
    return n


def mul(a, b, x, y, ao="", bo=""):
    n = node(unreal.MaterialExpressionMultiply, x, y)
    lib.connect_material_expressions(a, ao, n, "A")
    lib.connect_material_expressions(b, bo, n, "B")
    return n


def add(a, b, x, y):
    n = node(unreal.MaterialExpressionAdd, x, y)
    lib.connect_material_expressions(a, "", n, "A")
    lib.connect_material_expressions(b, "", n, "B")
    return n


tex = node(unreal.MaterialExpressionTextureSampleParameter2D, -1400, 0)
tex.set_editor_property("parameter_name", "Tex")
white = unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture")
if white:
    tex.set_editor_property("texture", white)
tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

tint = param(unreal.MaterialExpressionVectorParameter, "Tint", -1400, 250, unreal.LinearColor(1, 1, 1, 1))
light = param(unreal.MaterialExpressionVectorParameter, "LightDir", -1400, 400, unreal.LinearColor(0, 0, 1, 0))
lightk = param(unreal.MaterialExpressionScalarParameter, "LightK", -1400, 550, 2.0)
amb = param(unreal.MaterialExpressionScalarParameter, "Ambient", -1400, 650, 0.03)
glow = param(unreal.MaterialExpressionScalarParameter, "Glow", -1400, 750, 0.0)
atmo = param(unreal.MaterialExpressionVectorParameter, "Atmo", -1400, 900, unreal.LinearColor(0.5, 0.7, 1.0, 1))
atmok = param(unreal.MaterialExpressionScalarParameter, "AtmoK", -1400, 1050, 1.0)

base = mul(tex, tint, -1100, 0, "RGB", "")

# la luce dell'Occhio: N . L (con il passaggio giorno/notte un poco morbido)
nrm = node(unreal.MaterialExpressionVertexNormalWS, -1400, 1200)
dot = node(unreal.MaterialExpressionDotProduct, -1100, 400)
lib.connect_material_expressions(nrm, "", dot, "A")
lib.connect_material_expressions(light, "RGB", dot, "B")
day = node(unreal.MaterialExpressionSaturate, -900, 400)
lib.connect_material_expressions(dot, "", day, "")
lit = add(mul(day, lightk, -750, 450), amb, -600, 450)
color = mul(base, lit, -400, 100)

# la lava: RGB * A * Glow (si vede anche di notte)
hot = mul(mul(base, tex, -900, 250, "", "A"), glow, -600, 250)

# l'atmosfera: il bordo acceso, piu' forte dal lato del giorno
fres = node(unreal.MaterialExpressionFresnel, -1100, 900)
fres.set_editor_property("exponent", 3.0)
fres.set_editor_property("base_reflect_fraction", 0.0)
dayrim = add(day, amb, -900, 1000)
rim = mul(mul(mul(fres, atmo, -900, 900), atmok, -750, 900), dayrim, -600, 900)

emis = add(add(color, hot, -250, 200), rim, -100, 400)
lib.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_asset(full)
unreal.log("M_PlanetTex creato")

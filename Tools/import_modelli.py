# EYE IN THE SKY - (Claude di Manu) porta in Unreal i corpi fatti in Blender (Tools/soldati_blender.py, Tools/umani_blender.py).
#
# Uso (editor chiuso; prima "blender ... -- fbx <cartella>"):
#   UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/import_modelli.py" -unattended -nop4 -- <cartella con gli FBX>
#
# Ogni FBX diventa /Game/Modelli/SM_<nome> con 4 LOD (pieno, 35%, 10%, 3%) e il materiale M_Corpo.
# Come legge i dati M_Corpo: Tools/materiale_corpo.py. I modelli del gioco adesso sono a cubetti: Tools/import_cubetti.py.
import unreal, os, sys
sys.path.insert(0, os.path.join(unreal.SystemLibrary.get_project_directory(), "Tools"))
from materiale_corpo import materiale   # (Claude di Manu) M_Corpo sta li' da solo

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
DEST = "/Game/Modelli"
MAT = "/Game/Materials/M_Corpo"


def triangoli(path):
    """Quanti triangoli ha oggi ogni LOD di un modello che c'e' gia' (per non far costare di piu' i corpi lontani)."""
    if not eal.does_asset_exist(path): return []
    sm = eal.load_asset(path); return [sm.get_num_triangles(l) for l in range(sm.get_num_lods())]


def importa(cartella, mat):
    files = sorted(f for f in os.listdir(cartella) if f.lower().endswith(".fbx"))
    tasks = []
    for f in files:
        t = unreal.AssetImportTask(); t.filename = os.path.join(cartella, f); t.destination_path = DEST; t.automated = True; t.replace_existing = True; t.save = False
        ui = unreal.FbxImportUI(); ui.import_mesh = True; ui.import_as_skeletal = False; ui.import_materials = False; ui.import_textures = False; ui.import_animations = False
        ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        sd = ui.static_mesh_import_data
        sd.combine_meshes = True; sd.generate_lightmap_u_vs = False; sd.auto_generate_collision = False; sd.remove_degenerates = True
        sd.vertex_color_import_option = unreal.VertexColorImportOption.REPLACE
        sd.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        t.options = ui; tasks.append(t)
    # (Claude di Simo) EYE_LODTRI: il modello nuovo e' piu' definito da vicino, ma da lontano (LOD 1..3) resta coi triangoli di prima
    prima = {f: triangoli(DEST + "/" + os.path.splitext(f)[0]) for f in files} if os.environ.get("EYE_LODTRI") else {}
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    # senza la finestra dell'editor il sottosistema puo' mancare: allora la libreria vecchia o un'istanza a mano
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if sub is None: sub = unreal.StaticMeshEditorSubsystem()   # (la vecchia EditorStaticMeshLibrary qui non fa niente)
    unreal.log_warning("MODELLI: LOD con %s" % sub)
    for f in files:
        nome = os.path.splitext(f)[0]; path = DEST + "/" + nome
        sm = eal.load_asset(path)
        if not sm:
            unreal.log_error("MODELLI: manca " + path); continue
        o = unreal.StaticMeshReductionOptions() if hasattr(unreal, "StaticMeshReductionOptions") else unreal.EditorScriptingMeshReductionOptions()
        L = []
        livelli = [(1.0, 1.0), (0.35, 0.25), (0.10, 0.07), (0.03, 0.02)]; v = prima.get(f)
        if v and len(v) == 4: t0 = max(1, sm.get_num_triangles(0)); livelli = [(1.0, 1.0)] + [(min(p, v[i + 1] / t0), s) for i, (p, s) in enumerate(livelli[1:])]
        for pct, scr in livelli:
            r = unreal.StaticMeshReductionSettings() if hasattr(unreal, "StaticMeshReductionSettings") else unreal.EditorScriptingMeshReductionSettings(); r.percent_triangles = pct; r.screen_size = scr; L.append(r)
        o.reduction_settings = L; o.auto_compute_lod_screen_size = False
        sub.set_lods(sm, o)
        try:
            ns = sm.get_editor_property("nanite_settings"); ns.enabled = False; sm.set_editor_property("nanite_settings", ns)
        except Exception: pass
        sm.set_material(0, mat)
        # (Claude di Manu) i mobili delle caserme si rompono a cubetti: il gioco li legge dal modello (Terra/EyeCubes.cpp)
        sm.set_editor_property("allow_cpu_access", sm.get_name().startswith(("SM_ARR_", "SM_MOB_", "SM_MER_", "SM_CNV_")))
        try: sm.set_editor_property("light_map_resolution", 4)
        except Exception: pass
        eal.save_asset(path, False)
        unreal.log_warning("MODELLI: %s, %d LOD, %s triangoli" % (nome, sm.get_num_lods(), [sm.get_num_triangles(l) for l in range(sm.get_num_lods())]))


arg = [a for a in sys.argv[1:] if not a.startswith("-")]
mat = unreal.EditorAssetLibrary.load_asset(MAT) if os.environ.get("EYE_NOMAT") else materiale()   # EYE_NOMAT=1: importa e basta, M_Corpo resta com'e'
cart = os.environ.get("EYE_FBX") or (arg[-1] if arg else None)   # la cartella: variabile EYE_FBX o ultimo argomento
if cart:
    importa(cart, mat)

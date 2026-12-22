# EYE IN THE SKY - (Claude di Manu) tira fuori dal gioco i modelli lisci (/Game/Modelli/SM_*) come FBX, per rifarli a cubetti
# (Tools/cubetti_blender.py). Serve perche' alcuni non si possono piu' rigenerare (il corpo base stava in Saved/).
#
#   EYE_FBX=<cartella>  UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/export_lisci.py" -unattended -nop4
import unreal, os
cart = os.environ["EYE_FBX"]; os.makedirs(cart, exist_ok=True)
eal = unreal.EditorAssetLibrary; n = 0
for p in sorted(eal.list_assets("/Game/Modelli", recursive=False)):
    sm = eal.load_asset(p)
    if not isinstance(sm, unreal.StaticMesh): continue
    t = unreal.AssetExportTask(); t.object = sm; t.filename = os.path.join(cart, sm.get_name() + ".fbx")
    t.automated = True; t.prompt = False; t.replace_identical = True
    o = unreal.FbxExportOption(); o.level_of_detail = False; o.collision = False; o.vertex_color = True; o.ascii = False
    t.options = o; t.exporter = unreal.StaticMeshExporterFBX()
    ok = unreal.Exporter.run_asset_export_task(t); n += 1 if ok else 0
    if not ok: unreal.log_error("LISCI: no " + p)
unreal.log_warning("LISCI: %d modelli in %s" % (n, cart))

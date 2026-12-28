# EYE IN THE SKY - (Claude di Simo) i tre fogli con le figure dei pezzi dell'editor: /Game/Modelli/T_Pezzi_<R|O|V>.
#   EYE_PNG=<cartella>  UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/import_icone_pezzi.py" -unattended -nop4
import unreal, os
for f in "ROV":
    t = unreal.AssetImportTask(); t.filename = os.path.join(os.environ["EYE_PNG"], "T_Pezzi_%s.png" % f); t.destination_path = "/Game/Modelli"; t.automated = True; t.replace_existing = True; t.save = False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    x = unreal.EditorAssetLibrary.load_asset("/Game/Modelli/T_Pezzi_%s" % f)
    if not x: unreal.log_error("ICONE: manca " + f); continue
    x.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI); x.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    x.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON); x.set_editor_property("srgb", True); x.set_editor_property("never_stream", True)
    unreal.EditorAssetLibrary.save_asset("/Game/Modelli/T_Pezzi_%s" % f, False); unreal.log_warning("ICONE: %s pronta" % f)

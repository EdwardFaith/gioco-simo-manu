# EYE IN THE SKY - (Claude di Simo) porta in Unreal i pezzi degli incrociatori (Tools/incrociatori_blender.py -- fbx <cartella>).
# Come Tools/import_modelli.py (stessa importazione, stessi LOD) ma NON rifa' il materiale M_Corpo: usa quello che c'e'.
#   set EYE_FBX=<cartella> ; UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript -script="Tools/import_incrociatori.py" -unattended -nop4
import unreal, os
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "import_modelli.py"), encoding="utf-8").read()
exec(src.split("\narg = [")[0])   # solo le funzioni (materiale, importa), non il programma
m = unreal.EditorAssetLibrary.load_asset(MAT)
if not m:
    m = materiale()
importa(os.environ["EYE_FBX"], m)

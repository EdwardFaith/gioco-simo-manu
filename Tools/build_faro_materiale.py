# EYE IN THE SKY - (Claude di Manu) solo M_Faro (i fasci dell'assalto e i veli del rettangolo da conquistare), senza rifare gli altri materiali.
# Il codice sta in build_spazio_materiali.py: qui si esegue solo quel pezzo.
#   UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4 -nullrhi
import os
import unreal

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("\nm = M(")])
_da = _src.index('m = M("M_Faro"')
exec(_src[_da:_src.index("\n# -----", _da)])
unreal.log_warning("FARO: M_Faro pronto")

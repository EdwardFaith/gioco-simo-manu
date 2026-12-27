# EYE IN THE SKY - (Claude di Simo) L'ANIMA DEI FEDELI: un alone bianco e oro senza bordi (Net/EyeAvatar.cpp TickSoul, soldati e folla).
# Una sfera che si accende al centro e sfuma a niente verso il bordo e dove tocca il corpo: non si vede nessuna forma.
# Fa M_Alone e SM_S_Alone (una sfera col suo materiale). Editor chiuso:
#   UnrealEditor-Cmd EyeInTheSky.uproject -run=pythonscript -script=<questo file> -unattended -nop4 -nullrhi
import os
import unreal

_src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "build_spazio_materiali.py"), encoding="utf-8").read()
exec(_src[:_src.index("\nm = M(")])

m = M("M_Alone", unreal.BlendMode.BLEND_ADDITIVE)
c = m.cus(3, """
float mu = saturate(dot(normalize(N), normalize(V)));
float morbido = mu * mu * mu;                                    // al bordo e' gia' niente
float dietro = saturate((SD - PD) / 70.0);                       // davanti al marmo resta un velo, attorno e' pieno
return C.rgb * morbido * (0.12 + 0.88 * dietro) * step(0.0, SD - PD) * K;
""", N=m.n("VertexNormalWS"), V=m.n("CameraVectorWS"), SD=m.n("SceneDepth"), PD=m.n("PixelDepth"), C=m.vec("Colore", (1, 0.72, 0.36, 1)), K=m.num("Forza", 0.3))
m.out(c, P.MP_EMISSIVE_COLOR)
try: m.m.set_editor_property("used_with_instanced_static_meshes", True)
except Exception as e: unreal.log_warning("ALONE: %s" % e)
m.fine()
D = "/Game/Modelli/SM_S_Alone"
sm = eal.load_asset(D) if eal.does_asset_exist(D) else eal.duplicate_asset("/Engine/BasicShapes/Sphere", D)
sm.set_material(0, m.m)
eal.save_asset(D, False)
unreal.log_warning("ALONE: fatto")

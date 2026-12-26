# (Claude di Manu) Il formato nuovo degli shader (SM6) non accetta piu' "vettore > x ? a : b": si scrive select(...). Corregge i nodi
# Custom di tutti i materiali. Uso: UnrealEditor-Cmd ... -run=pythonscript -script=Tools/correggi_sm6.py
import unreal
CAMBI = (
    ("float2 tb = (sg > 0 ? cas + 1.0 - pos : pos - cas) / ad;", "float2 tb = select(sg > 0, cas + 1.0 - pos, pos - cas) / ad;"),
    ("float2 tb = (sl > 0 ? c + 1.0 - q : q - c) / al;", "float2 tb = select(sl > 0, c + 1.0 - q, q - c) / al;"),
    ("d = abs(d) < 1e-5 ? 1e-5 : d;", "d = select(abs(d) < 1e-5, (float3)1e-5, d);"),
    ("((c + (s > 0.0 ? 1.0 : 0.0)) * B.g - P)", "((c + (float3)(s > 0.0)) * B.g - P)"),
)
eal, lib = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary
mats = {}
for p in eal.list_assets("/Game/Materials", True, False):
    a = eal.load_asset(p)
    if isinstance(a, unreal.Material): mats[a.get_path_name()] = a
for e in unreal.ObjectIterator(unreal.MaterialExpressionCustom):
    try: code = str(e.get_editor_property("code"))
    except Exception: continue
    new = code
    for x, y in CAMBI: new = new.replace(x, y)
    if new == code: continue
    e.set_editor_property("code", new)
    o = e.get_outer().get_path_name()
    unreal.log("SM6: corretto %s in %s" % (e.get_editor_property("description"), o))
    for k, m in mats.items():
        if o.startswith(k): m.modify(); mats[k] = m; setattr(unreal, "_da", getattr(unreal, "_da", set()) | {k})
for k in getattr(unreal, "_da", ()):
    lib.recompile_material(mats[k]); eal.save_asset(k.split(".")[0], False); unreal.log("SM6: salvato " + k)

# EYE IN THE SKY - (Claude di Manu) I GUSCI REALISTICI dei colossi e dei mostri: gli stessi pezzi di Tools/colossi_blender.py e
# Tools/mostri_blender.py (quelli da cui nascono i cubetti di Content/Colossi/*.col), ma lisci, a grandezza vera, coi materiali veri.
# In gioco si vede il guscio; i cubetti restano sotto e si vedono dove un colpo lo apre (Core/EyeShell, M_CorpoScavo).
# Escono SM_COL_<R|O|V|M1..M9>_<Pezzo>.fbx. Poi: Tools/materiale_vero.py con EYE_FBX=<cartella> EYE_SOLO=COL_ EYE_NOMAT=1
# Uso: blender -b --factory-startup --python Tools/gusci_blender.py -- <cartella> [R O V M1 ...]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mostri_blender as MB          # aggiunge i mostri a C.PEZZI
import colossi_blender as C
import incrociatori_blender as IB
from modelli_lib import *

TRI = {"Busto": 26000, "Corpo": 26000, "Torace": 24000, "Testa": 18000, "Addome": 22000}


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    cart, sc = os.path.abspath(a[0]), a[1:] or list(C.PEZZI)
    clear(); fatti = []
    for f in sc:
        k = 4.6 if f in "ROV" else 1.0
        for n, (fn, _) in C.PEZZI[f].items():
            p = infittisci(Pezzo().join(fn(), s=k), 52.0 if k > 1 else 42.0, TRI.get(n, 13000))
            finish(p, 8, ao_dist=45.0 * k if k > 1 else 160.0)
            o = IB.to_obj(p, "SM_COL_%s_%s" % (f, n)); n0 = len(p.f)
            print("GUSCIO %-20s %6d -> %6d triangoli" % (o.name, n0, sum(len(q.vertices) - 2 for q in o.data.polygons)), flush=True)
            o.data.materials.append(IB.mat_foto()); fatti.append(o)
    IB.esporta(fatti, cart)


if __name__ == "__main__":
    main()

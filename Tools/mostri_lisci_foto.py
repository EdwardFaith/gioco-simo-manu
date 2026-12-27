# EYE IN THE SKY - (Claude di Simo) Le foto dei mostri LISCI, montati come in Tools/mostri_blender.py (li' le foto sono a cubetti).
# Uso: blender -b --factory-startup --python Tools/mostri_lisci_foto.py -- foto <cartella> [M0 ...]
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mostri_blender as MB
import colossi_blender as C
import cubetti_blender as CU
import incrociatori_blender as IB
from modelli_lib import *

def fai(f):
    out = {}
    for n, (fn, _) in C.PEZZI[f].items():
        p = infittisci(Pezzo().join(fn(), s=C.K if f in 'ROV' else 1.0), 60.0 if f not in 'ROV' else 90.0, 12000); finish(p, 6, ao_dist=160.0); out[n] = (p, 0, 0, 0, 0)
    return out

C.fai = fai
CU.facce = lambda p, *a: (p,)
C.oggetto_foto = lambda nome, p: IB.to_obj(p, nome)
C.K = 4.6 if sys.argv[-1] in 'ROV' else 1.0   # R O V da soli: i colossi
(C if sys.argv[-1] in 'ROV' else MB).main()

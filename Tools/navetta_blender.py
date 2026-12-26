# EYE IN THE SKY - (Claude di Manu) LA NAVETTA dell'hangar, una per fazione: il caccia della sua fazione (Tools/velivoli_blender.py)
# raccolto nella misura di prima (600 x 400 x 300 cm: passa dal portellone), un pezzo solo, senza le fiamme (le fa il gioco).
#   SM_COL_N_<R|O|V>.fbx  il guscio liscio (origine all'angolo basso della scatola)      Content/Colossi/N.col  i cubi sotto, da 12,5 cm
# Uso: blender -b --factory-startup --python Tools/navetta_blender.py -- <cartella fbx> [foto.png]
# Poi: Tools/materiale_vero.py con EYE_FBX=<cartella> EYE_SOLO=COL_N EYE_NOMAT=1
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import colossi_blender as C
import velivoli_blender as VB
import incrociatori_blender as IB
from modelli_lib import *

VB.flame = lambda *a, **k: None
C.K = 1.0
for f in "ROV": C.GR["N" + f] = 12.5; C.DENTRO["N" + f] = C.DENTRO[f]


def navetta(f):
    fus = VB.Caccia(f); a, b = fus.pos().min(0), fus.pos().max(0)
    S = V(590.0 / (b[0] - a[0]), 270.0 / (b[1] - a[1]), 285.0 / (b[2] - a[2])); S[1] = min(S[1], S[2] * 1.2)
    o = V(5.0, 200.0, 5.0) - V(a[0], 0, a[2]) * S
    p = Pezzo().join(fus, s=S, t=o)
    if f == "O": ala, at, k0 = IB.O_Ala(), V(-60, 130, 20), 0.42
    else: ala, at, k0 = VB.Ala(f), V(-20, 118, 10 if f == "R" else 118), 1.0
    q = ala.pos() * k0; T = at * S + o   # l'attacco dell'ala sullo scafo; la punta arriva al bordo della scatola
    kx = min(S[0] * k0, 330.0 / (q[:, 0].max() - q[:, 0].min()) * k0); ky = (394.0 - T[1]) / q[:, 1].max() * k0
    hz = q[:, 2] * S[2]; kz = min(S[2], (296.0 - T[2]) / max(hz.max() / S[2], 1), (T[2] - 4.0) / max(-hz.min() / S[2], 1)) * k0
    d = Pezzo().join(ala, s=V(kx, ky, kz), t=T - V(0, 200, 0))
    if f != "O":
        mo = VB.Motore(f); m = mo.pos(); km = V(S[0], S[1], S[2]) * 0.62
        d.join(mo, s=km, t=V(-190 * S[0] + o[0], 150.0 - (m[:, 1].max() - m[:, 1].min()) * km[1] * 0.2, max(-20 * S[2] + o[2], 4 - m[:, 2].min() * km[2])))
    p.join(d, t=V(0, 200, 0)); p.join(mirror(d), t=V(0, 200, 0))
    P = p.pos(); print("NAVETTA %s da %s a %s, %d punti" % (f, P.min(0).round(), P.max(0).round(), p.n), flush=True)
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cart = os.path.abspath(a[0]); clear(); O, B = [], {}
    for f in "ROV":
        p = navetta(f); B[f] = C.cubi(p, "N" + f, ())
        g = np.argwhere(B[f][1]) + B[f][0]; print("  cubetti", B[f][1].sum(), "da", g.min(0), "a", g.max(0), flush=True)
        q = infittisci(p, 42.0, 30000); finish(q, 12, ao_dist=60.0)
        o = IB.to_obj(q, "SM_COL_N_" + f); print("  triangoli", IB.decima(o, 60000), flush=True); o.data.materials.append(IB.mat_foto()); O.append(o)
    IB.esporta(O, cart)
    C.scrivi(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Content", "Colossi", "N.col"), B, 12.5)
    if len(a) > 1:
        for i, o in enumerate(O): o.location = (0, -(i - 1) * 4.8 + 2, 0)
        IB.photo(os.path.abspath(a[1]), (300, 0, 120), 1500, yaw=35.0, pitch=22, size=(1500, 820), lens=36, sky=(0.35, 0.36, 0.4), samples=16)


import numpy as np
if __name__ == "__main__": main()

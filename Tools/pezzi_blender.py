# EYE IN THE SKY - (Claude di Simo) I NOVANTA PEZZI DELL'EDITOR DEL PERSONAGGIO, approvati da Simo il 28/12/2026: dieci teste, dieci spalle e dieci
# schiene per fazione (pezzi_seguaci.py, pezzi_fedeli.py, pezzi_fnord.py). Nel gioco: SM_PZ_<R|O|V>_<Testa|Spalla|Schiena><1..10>.
#   La TESTA prende il posto del guscio e della testa della classe (sotto resta quella rovinata: si vede quando il pezzo si rompe).
#   SPALLA e SCHIENA stanno SOPRA la corazza, su un perno (il solo che entra nel corpo).
# "Non deve compenetrare nulla": dove sta ogni pezzo su ognuna delle nove classi lo decide "misura", che lo sposta e lo rimpicciolisce finche' non
# tocca niente, nemmeno muovendosi; il risultato va in Source/EyeInTheSky/Net/EyePezzi.inl.
# Uso: blender -b -t 2 --factory-startup --python Tools/pezzi_blender.py -- foto|icone|foglio|fbx|misura <cartella> [R O V] [Testa Spalla Schiena] [numeri]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import modelli_lib as ML

MOD = {"R": "pezzi_seguaci", "O": "pezzi_fedeli", "V": "pezzi_fnord"}; PARTI = ("Testa", "Spalla", "Schiena"); TRI = {"Testa": 11000, "Spalla": 7000, "Schiena": 12000}
def modulo(f): return __import__(MOD[f])
def lista(f, q): m = modulo(f); return {"Testa": m.TESTE, "Spalla": m.SPALLE, "Schiena": m.SCHIENE}[q]


def perno(f, q):
    """Il perno che entra nel corpo: lungo, cosi' il pezzo non galleggia mai."""
    p = Pezzo(); m = modulo(f).METALLO
    if q == "Spalla": cyl(p, m, (0, 2, 3), (0, -2.5, -9), 2.2, 2.6, 14)
    if q == "Schiena" and f != "V": [cyl(p, m, (-2, s * 5, 4), (15, s * 5, 4), 2.0, None, 12) for s in (-1, 1)]
    if q == "Schiena" and f == "V": [cyl(p, m, (-4, s * 3, 5), (-4, s * 3, -13), 2.2, None, 12) for s in (-1, 1)]
    return p


def fai(f, q, n): ML.FINEZZA[0] = {"R": 1.1, "O": 1.0, "V": 1.0}[f]; return lista(f, q)[n]()


def foglio(cart, f):
    """T_Pezzi_<fazione>.png: dieci colonne, tre righe (testa, spalla, schiena)."""
    S = np.zeros((576, 1920, 4), np.float32)
    for r, q in enumerate(PARTI):
        for n in range(10):
            i = bpy.data.images.load(os.path.join(cart, "PZ_%s_%s%d.png" % (f, q, n + 1))); i.colorspace_settings.name = "Non-Color"; i.alpha_mode = "CHANNEL_PACKED"
            y = 576 - (r + 1) * 192; S[y:y + 192, n * 192:n * 192 + 192] = np.array(i.pixels[:], np.float32).reshape(192, 192, 4)
    S[..., :3] = np.clip(S[..., :3], 0, 1) ** 0.68   # le carte sono piccole e scure: le figure si schiariscono
    o = bpy.data.images.new("T", 1920, 576, alpha=True); o.colorspace_settings.name = "Non-Color"; o.alpha_mode = "CHANNEL_PACKED"
    o.pixels = S.ravel().tolist(); o.filepath_raw = os.path.join(cart, "T_Pezzi_%s.png" % f); o.file_format = "PNG"; o.save(); print("FOGLIO", f, flush=True)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, cart = a[0], os.path.abspath(a[1]); R = a[2:]; F = [x for x in R if x in MOD] or list(MOD); Q = [x for x in R if x in PARTI] or PARTI; N = [int(x) - 1 for x in R if x.isdigit()] or range(10)
    if modo == "misura": import pezzi_misura; pezzi_misura.vai(cart, F); return
    os.makedirs(cart, exist_ok=True)
    if modo == "foglio": [foglio(cart, f) for f in F]; return
    for f in F:
        for q in Q:
            for n in N:
                clear(); nome = "PZ_%s_%s%d" % (f, q, n + 1)
                try: p = fai(f, q, n)
                except Exception as e: import traceback; traceback.print_exc(); print("PEZZO GUASTO", nome, repr(e), flush=True); continue
                P = np.vstack(p.v); lo, hi = P.min(0), P.max(0); print("PEZZO", nome, lo.round(0), hi.round(0), flush=True)
                if modo == "icone":
                    # le carte dell'editor: sfondo trasparente, 192 per 192; "foglio" le mette insieme
                    finish(p, 4, ao_dist=16.0, salto=6); o = IB.to_obj(p, nome); o.data.materials.append(IB.mat_foto()); sc = bpy.context.scene; sc.render.film_transparent = True; sc.render.image_settings.color_mode = "RGBA"
                    IB.photo(os.path.join(cart, nome + ".png"), tuple((lo + hi) / 2), float(np.linalg.norm(hi - lo)) * 1.75, yaw=150.0 if q == "Schiena" else 28.0, pitch=14.0, size=(192, 192)); continue
                if modo == "foto":
                    finish(p, 4, ao_dist=16.0, salto=6); o = IB.to_obj(p, nome); o.data.materials.append(IB.mat_foto()); IB.photo(os.path.join(cart, nome + ".png"), tuple((lo + hi) / 2), float(np.linalg.norm(hi - lo)) * 1.75, yaw={"Testa": 28, "Spalla": 60, "Schiena": 205 if f != "V" else 150}[q], pitch=10 if q != "Schiena" or f != "V" else 26, size=(400, 400), samples=16); continue
                p.join(perno(f, q)); finish(p, 8, ao_dist=16.0)
                for lato in ("", "S") if q == "Spalla" else ("",):
                    clear(); o = IB.to_obj(mirror(p) if lato else p, "SM_" + nome + lato); IB.decima(o, TRI[q]); IB.esporta([o], cart)


if __name__ == "__main__": main()

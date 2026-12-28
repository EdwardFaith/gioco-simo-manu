# EYE IN THE SKY - (Claude di Simo) dai posti misurati (pezzi_blender.py -- misura: posti_R.json, posti_O.json, posti_V.json) a Net/EyePezzi.inl.
# Uso: python Tools/pezzi_scrivi.py <cartella dei json>
import json, sys, os
D = {}
for f in "ROV": D.update(json.load(open(os.path.join(sys.argv[1], "posti_%s.json" % f))))
num = lambda x: ("%.3f" % x) + "f"
L = [",\n  ".join("{ " + ", ".join("{ " + ", ".join(num(x) for x in D["%s %s %d" % (k, q, n)]) + " }" for n in range(10)) + " }" for q in ("Testa", "Spalla", "Schiena")) for k in "KF KA KN FG FA FC QR QV QP".split()]
o = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "EyeInTheSky", "Net", "EyePezzi.inl")
open(o, "w", newline="\n").write(",\n".join("{ " + x + " }" for x in L) + "\n"); print("scritto", len(D), "posti")

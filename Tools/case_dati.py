# EYE IN THE SKY - (Claude delle costruzioni) Mette insieme quello che dicono i tre file case_*_blender.py (-- punti, -- dati) e scrive
# Source/EyeInTheSky/Terra/EyeTownDressData.inl: quali pezzi, dove, e la loro pelle in pochi punti.
#   python Tools/case_dati.py <cartella con seguaci.punti seguaci.dati ...> <file .inl>
import sys, os, json
d, out = sys.argv[1:3]; nomi, punti, case = [], [], {}
for f in ("seguaci", "fedeli", "fnord"):
    for l in open(os.path.join(d, f + ".punti")): n, P, lo, hi = json.loads(l); nomi.append(n); punti.append(P)
    for l in open(os.path.join(d, f + ".dati")): k, L = json.loads(l); case[k] = L
o = open(out, "w"); w = o.write; num = lambda v: ("%.4f" % v).rstrip("0").rstrip(".") if abs(v) > 5e-5 else "0"
fl = lambda v: (lambda t: t + ("f" if "." in t else ".f"))(num(v))
w("// Fatto da Tools/case_dati.py. Non a mano.\n"); inizio = [0]
for P in punti: inizio.append(inizio[-1] + len(P))
w("static const TCHAR* const PieceName[] = {\n" + "".join('TEXT("%s"),%s' % (n, "\n" if i % 8 == 7 else " ") for i, n in enumerate(nomi)) + "\n};\n")
w("static const int32 PieceFirst[] = { " + ", ".join(map(str, inizio)) + " };\n")
w("static const int8 PiecePts[][3] = {\n"); T = [q for P in punti for q in P]
for i in range(0, len(T), 24): w("".join("{%d,%d,%d}," % tuple(q) for q in T[i:i + 24]) + "\n")
w("};\n// pezzo, posto (blocchi), rotazione, scala, come si muove, quanto in fretta\nstatic const FPart Parts[] = {\n"); ini = []; m = 0; ix = {n: i for i, n in enumerate(nomi)}
for s in range(3):
    for k in ("P", "0", "1", "2", "3"):
        ini.append(m)
        for n, t, q, sc, mo, v in case["%d_%s" % (s, k)]: w("{%d,{%s},{%s},{%s},%d,%s},\n" % (ix[n], ",".join(map(fl, t)), ",".join(map(fl, q)), ",".join(map(fl, sc)), mo, fl(v))); m += 1
ini.append(m); w("};\n// stile * 5 + 0 il palazzo, 1..4 le case\nstatic const int32 PartFirst[] = { " + ", ".join(map(str, ini)) + " };\n"); o.close(); print(len(nomi), "pezzi,", len(T), "punti,", m, "posti", ini, os.path.getsize(out) // 1024, "KB")

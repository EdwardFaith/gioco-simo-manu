import sys, os
W = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))   # la cartella coi file .npz
src = open(os.path.join(W, "navi_dati.py"), encoding="utf-8").read(); i = src.index('if COME in ("pesi", "fbx")')
exec(compile(src[:i].replace("os.path.abspath(__file__)", repr(os.path.join(W, "navi_dati.py"))), "nd", "exec"))
X, Y = np.meshgrid(np.arange(-312, 313, 4.0), np.arange(-106, 107, 2.0), indexing='ij'); Zv = np.array(volta(X, Y), float) if not np.isscalar(volta(0, 0)) or True else 0
u = np.clip((X / 312) ** 2 + (Y / 106) ** 2, 0, 1); H = 104 * (1 - u) ** .8
np.savez(os.path.join(W, "mis_V.npz"), X=X, Y=Y, volta=Zv, hill=H)
for x in (-280, -240, -200, -120, 0, 120, 200, 240, 280): print("x", x, "collina", [int(104 * max(0, 1 - (x / 312) ** 2 - (y / 106) ** 2) ** .8) for y in range(0, 106, 15)], "volta", [int(np.nan_to_num(float(volta(x, y)))) for y in range(0, 106, 15)])
_pz = {}
for k in ("0", "1", "2", "3", "P"):
    vs = []
    for n, R_, q, sc, m, v in CASE["2_" + k].L:
        if n not in _pz: _pz[n] = CATALOGO[n]().pos()
        vs.append((_pz[n] * V(*sc)) @ np.asarray(R_).T / 50 + V(*q))
    v = np.concatenate(vs); r = np.hypot(v[:, 0], v[:, 1]); a = np.degrees(np.arctan2(v[:, 1], v[:, 0])) % 360
    L_ = []
    for z in range(-4, 72, 4):
        m_ = (v[:, 2] >= z) & (v[:, 2] < z + 4)
        L_.append((z, round(float(np.percentile(r[m_], 97)), 1) if m_.any() else None))
    b = (v[:, 2] > -2) & (v[:, 2] < 9); POL_ = globals().setdefault("POL_", {}); R0 = np.array([r[b & (np.abs((a - g + 180) % 360 - 180) < 4.5)].max(initial=0) for g in range(0, 360, 5)]); POL_["R" + k] = np.where(R0 > 0, R0, 8.0)
    print("CASA", k, "alta", round(float(v[:, 2].min()), 1), round(float(v[:, 2].max()), 1), "raggi per quota", L_)
    b = (v[:, 2] > 0) & (v[:, 2] < 6); print("   raggio per angolo (0-6)", [round(float(r[b & (np.abs((a - g + 180) % 360 - 180) < 8)].max(initial=0)), 1) for g in range(0, 360, 20)])
    for n, R_, q, sc, m, w in CASE["2_" + k].L:
        if any(s in n.lower() for s in ("port", "bocca", "scal", "gradin", "ponte")): print("   pezzi", k, n, np.round(q, 1).tolist(), np.round(sc, 2).tolist(), "gira", round(math.degrees(math.atan2(np.asarray(R_)[1][0], np.asarray(R_)[0][0]))))
    print("   pezzi", k, sorted({n for n, *_ in CASE["2_" + k].L}))
np.savez(os.path.join(W, "case_V.npz"), **POL_); sys.stdout.flush(); os._exit(0)

# EYE IN THE SKY - (Claude di Simo) "NON DEVE COMPENETRARE NULLA": posa ogni pezzo dell'editor su ognuna delle nove classi (vedi pezzi_blender.py).
# Per ogni classe costruisce il corpo intero coi gusci e i pezzi che si muovono (braccia, ali, falci, testa) in varie pose, poi prova il pezzo a
# grandezza sempre piu' piccola e sempre piu' in fuori finche' nessun triangolo tocca il corpo. Alla fine controlla anche testa contro spalle,
# spalle contro schiena e testa contro schiena, in TUTTI gli abbinamenti. Scrive EyePezzi.inl: posto e grandezza (classe, pezzo).
import os, sys, math, itertools
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from modelli_lib import V, rot, unit, mirror, Pezzo
import modelli_lib as ML
import pezzi_blender as PB

CL = {"R": ("KF", "KA", "KN"), "O": ("FG", "FA", "FC"), "V": ("QR", "QV", "QP")}


def pf(p):
    """Punti e triangoli di un Pezzo."""
    P = np.vstack(p.v); T = []
    for f in p.f:
        for i in range(1, len(f) - 1): T.append((f[0], f[i], f[i + 1]))
    return P, np.array(T)


def rado(P, T, lato):
    """Lo stesso pezzo con meno triangoli (i punti vicini si fondono): i conti vanno veloci, l'errore resta sotto 'lato'."""
    K = np.round(P / lato).astype(np.int64); u, inv = np.unique(K, axis=0, return_inverse=True); inv = inv.reshape(-1); Q = np.zeros((len(u), 3)); n = np.bincount(inv); [np.add.at(Q[:, k], inv, P[:, k]) for k in range(3)]; Q /= n[:, None]
    F = inv[T]; F = F[(F[:, 0] != F[:, 1]) & (F[:, 1] != F[:, 2]) & (F[:, 0] != F[:, 2])]; F = np.unique(np.sort(F, 1), axis=0); return Q, F


def albero(P, T): return BVHTree.FromPolygons([Vector(q) for q in P], [tuple(int(i) for i in t) for t in T], epsilon=0.0)
def unisci(L):
    P, T, n = [], [], 0
    for q, t in L: P.append(q); T.append(t + n); n += len(q)
    return np.vstack(P), np.vstack(T)


def senza_luce(p):
    """Il Pezzo senza l'anima (i filamenti di luce non sono materia)."""
    buoni = np.ones(len(np.vstack(p.v)), bool)
    for s, e, m in p.mats:
        if m.glow > 0.6: buoni[s:e] = False
    P, T = pf(p); T = T[buoni[T].all(1)]; return P, T


def corpo(f, k):
    """(fissi, mobili, posti): i pezzi della classe k. fissi: punti nel mondo del busto; mobili: [(pose)]; posti: dove si attaccano testa, spalla, schiena."""
    I = np.eye(3); g = lambda M, n, R=I, t=V(0, 0, 0), sp=False: (lambda a: ((np.asarray(a[0]) * (V(1, -1, 1) if sp else 1)) @ np.asarray(R).T + t, a[1]))(rado(*senza_luce(M.uno(k, n)), 0.8))
    if f == "R":
        import classi_seguaci_blender as M; B, N, Sh = V(0, 0, 96), V(-1.3, 0, 154.8), V(-2.2, 20.3, 146.1); fissi = [g(M, n, I, B) for n in ("busto", "guscio_petto", "guscio_schiena")]; mob = []
        for p_, r_ in ((0, -7), (32, -7), (-32, -7), (62, -7), (88, -4), (12, -22)):
            R = rot(p_, 0, r_); L = [g(M, n, R, Sh) for n in ("braccio", "guscio_braccio")]; Rf = R @ rot(30); L += [g(M, n, Rf, Sh + R @ V(0, 0, -27.7)) for n in ("avambraccio", "guscio_avambraccio")]; mob.append((R, L))
        return dict(fissi=fissi, mob=mob, collo=N, spalla=Sh, dorso=B + V(0, 0, 34), gir=[(0, 0), (30, 6), (-30, 6), (0, -14), (18, 14)], tronco=I)
    if f == "O":
        import classi_fedeli_blender as M; import statua_blender as ST; z = 132 if k == "FG" else (128 if k == "FA" else 118); B = V(0, 0, z); N = B + V(-1.43, 0, 52.28); Sh = B + V(-2.42, 22.33, 42.7); fissi = [g(M, n, I, B) for n in ("corpo", "guscio_petto", "guscio_schiena")]; mob = []
        if k != "FA": fissi.append(g(M, "guscio_gonna", I, B))
        if k == "FC": fissi.append(g(M, "organo", I, B))
        if k == "FG": fissi.append(g(M, "aureola", I, B + V(-24, 0, 66)))
        if k == "FA":
            for y in (4, 16, 30):
                for s in (-1, 1): fissi.append(g(M, "ala", M.Rz(s * y), B + V(-13, s * 7, 38), s < 0)); fissi.append(g(M, "ala_bassa", M.Rz(s * (y + 8)), B + V(-15, s * 7, 14), s < 0))
        br = rado(*senza_luce(ST.braccio()), 0.8)
        for p_, y_ in ((0, 0), (24, 0), (-24, 0), (0, 16), (0, -16)): R = rot(p_, y_); mob.append((R, [(br[0] @ R.T + Sh, br[1])]))
        return dict(fissi=fissi, mob=mob, collo=N, spalla=Sh, dorso=B + V(0, 0, 22), gir=[(0, 0), (16, 0), (-16, 0), (0, -9), (0, 9)], tronco=I)
    import classi_fnord_blender as M; s = M.SCALA[k]; B = V(0, 0, 78); W, N = B + M.VITA * s, B + M.COLLO * s; fissi = [g(M, n, I, B) for n in ("corpo", "guscio_petto", "guscio_dorso", "guscio_anche")] + [g(M, n, I, W) for n in ("addome", "guscio_ventre", "guscio_coda")]
    if k == "QR": fissi += [g(M, n, I, W) for n in ("guscio_uova_d", "guscio_uova_s")]
    if k == "QV": fissi.append(g(M, "guscio_manto", I, B))
    fissi = [(q * V(1, 1, 1), t) for q, t in fissi]; mob = []; o = B + M.SPALLA * s
    for p_, y_ in ((8, 24), (-22, 26), (30, 28), (0, 45), (-45, 14)): R = rot(p_, y_); mob.append((np.eye(3), [g(M, "braccio", R, o), g(M, "arma", R @ rot(-10), o + R @ (M.GOMITO * s))]))
    return dict(fissi=fissi, mob=mob, collo=N, spalla=B + V(16, 15, 44) * s, dorso=B + V(8, 0, 44) * s, gir=[(0, 0), (26, 0), (-26, 0), (0, 12), (0, -12)], tronco=I)


def chi(f, q, P, T, s, d, base, C):
    """Quanti triangoli si toccano, pezzo del corpo per pezzo del corpo: F = fermi, M = braccia (posa.pezzo), e dove rispetto all'attacco."""
    out = {}
    pose = [(P * s) @ rot(pi, ya).T + base + d for ya, pi in C["gir"]] if q == "Testa" else ([(P * s + d) @ R.T + base for R, _ in C["mob"]] if q == "Spalla" and f != "V" else [P * s + base + d])
    for g, A in enumerate(albero(x, T) for x in pose):
        for i, (Q, F) in enumerate(C["fissi"]):
            o = albero(Q, F).overlap(A)
            if o: out.setdefault("F%d" % i, []).append((g, len(o), (Q[F[[x[0] for x in o]]].mean((0, 1)) - base).round(0).tolist()))
        for j, (_, L) in enumerate(C["mob"]):
            if q == "Spalla" and f != "V" and (g or j): continue
            for i, (Q, F) in enumerate(L):
                o = albero(Q, F).overlap(A)
                if o: out.setdefault("M%d.%d" % (j, i), []).append((g, len(o), (Q[F[[x[0] for x in o]]].mean((0, 1)) - base).round(0).tolist()))
    return out


def vai(cart, F):
    os.makedirs(cart, exist_ok=True); esito = {}
    for f in F:
        ML.FINEZZA[0] = 0.8; pz = {}
        for q in PB.PARTI:
            for n in range(10): p = PB.lista(f, q)[n](); pz[q, n] = rado(*pf(p), 0.95)
        for ki, k in enumerate(CL[f]):
            if os.environ.get("CLASSI") and k not in os.environ["CLASSI"]: continue   # rifarne solo alcune: le altre restano come nel json
            ML.FINEZZA[0] = 1.0; C = corpo(f, k); Fx = unisci(C["fissi"]); Bf = albero(*Fx); mobP = [unisci(L) for _, L in C["mob"]]; Bm = [albero(*m) for m in mobP]
            # il collo che sale dentro la testa e' l'attacco, non una compenetrazione: per la prova della testa non conta
            Nk = C["collo"]; m = Fx[0][Fx[1]].mean(1); lib = (np.hypot(m[:, 0] - Nk[0], m[:, 1] - Nk[1]) < {"R": 9.5, "O": 9.0, "V": 11.0}[f]) & (m[:, 2] > Nk[2] - 16) & (m[:, 2] < Nk[2] + 7); vic = np.linalg.norm(m - Nk, axis=1) < 75; Bt = albero(Fx[0], Fx[1][~lib & vic])
            specchio = [albero(m[0] * V(1, -1, 1), m[1]) for m in mobP]; Sp = [(m[0] * V(1, -1, 1), m[1]) for m in mobP]
            Att = (Fx[0], Fx[1][~lib & vic]); Ub = [albero(*unisci([Att] + mobP + Sp))]; Uf = [albero(*unisci([Fx] + mobP + Sp))]; pose = {}; fuori = 0
            # la grandezza della testa: quella della testa di classe
            S0 = {"KF": 1.0, "KA": 1.0, "KN": 0.94, "FG": 1.0, "FA": 1.0, "FC": 1.0, "QR": 1.12, "QV": 0.92, "QP": 0.80}[k]; Sb = {"KF": 1.05, "KA": 1.1, "KN": 0.85, "FG": 1.1, "FA": 1.0, "FC": 1.05, "QR": 1.15, "QV": 0.85, "QP": 0.75}[k]
            def testa(n):
                P, T = pz["Testa", n]; m = P[T].mean(1); return P, T[~((np.hypot(m[:, 0], m[:, 1]) < {"R": 11.0, "O": 11.5, "V": 11.0}[f]) & (m[:, 2] < 3.5))]
            Mi = V(1, -1, 1) if k == "KA" else V(1, 1, 1)   # l'Artigliere ha l'obice sulla spalla destra: porta lo spallaccio solo a sinistra
            Rm = [R for R, _ in C["mob"]]; ult = {}
            def primo(L, fn):
                """Una posa che tocca? Si comincia da quella che ha fermato la prova di prima."""
                j = ult.get(id(L), 0)
                for i in [j] + [x for x in range(len(L)) if x != j]:
                    if fn(L[i]): ult[id(L)] = i; return True
                return False
            tocca = lambda P, T, alberi: any(albero(P, T).overlap(b) for b in alberi)
            for q in PB.PARTI:
                for n in range(10):
                    P, T = testa(n) if q == "Testa" else pz[q, n]; ok = None
                    # le mosse: quanto si puo' rimpicciolire e di quanto si puo' spostare, dal meglio al peggio
                    if q == "Testa": prove = sorted([(S0 * a, V(b * (0.8 if f == "V" else 0.3) + x, 0, b)) for a in (1.0, 0.92, 0.84, 0.76, 0.68) for b in (0, 3, 6, 10) for x in (0, 4, 8)], key=lambda t: (1 - t[0] / S0) * 45 + np.linalg.norm(t[1]))
                    elif q == "Spalla": prove = [(Sb * a, V(x, b * uy, b * uz)) for a in (1.0, 0.88, 0.76, 0.66) for b in np.arange(2 if f != "V" else 0, 25, 2.0) for uy, uz in ((0.62, 0.78), (0.9, 0.42), (0.3, 0.95)) for x in (0, 5, 10, -5)]
                    elif f != "V": prove = [(Sb * a, V(-b, 0, c)) for a in (1.0, 0.88, 0.76, 0.64, 0.54) for b in np.arange(12, 41, 2.0) for c in (0, 5, -6)]
                    else: prove = [(Sb * a, V(-c, 0, b)) for a in (1.0, 0.88, 0.76, 0.64) for b in np.arange(0, 38, 2.0) for c in (0, 8)]
                    base = C[{"Testa": "collo", "Spalla": "spalla", "Schiena": "dorso"}[q]]
                    if q != "Testa": prove.sort(key=lambda t: (1 - t[0] / Sb) * 34 + np.linalg.norm(t[1]))
                    for s, d in prove:
                        if q == "Testa": male = primo(C["gir"], lambda g: tocca((P * s) @ rot(g[1], g[0]).T + base + d, T, Ub))
                        elif q == "Spalla" and f != "V":
                            # si muove col braccio: conta il corpo fermo in tutte le pose, e il braccio nella sua
                            R0, L0 = C["mob"][0]; male = tocca((P * s + d) @ R0.T + base, T, [Bm[0]]) or primo(Rm, lambda R: tocca(((P * s + d) @ R.T + base) * Mi, T, [Bf]))
                        else: male = tocca(P * s + base + d, T, Uf)
                        if not male: ok = (s, d); break
                    if ok is None:
                        # niente va bene del tutto: si dice chi tocca chi, con la misura che tocca meno
                        prova = [prove[i] for i in np.linspace(0, len(prove) - 1, 12).astype(int)]; r = [chi(f, q, P, T, s, d, base, C) for s, d in prova]; i = min(range(12), key=lambda i: sum(x[1] for v in r[i].values() for x in v)); ok = prova[i]
                        print("TOCCA", k, q, n + 1, round(ok[0], 2), ok[1].round(0).tolist(), str(r[i])[:330], flush=True); fuori += 1
                    pose[q, n] = ok; esito[k, q, n] = ok
            def urta(q, n, s, d):
                """Il pezzo cosi' posato tocca il corpo?"""
                P, T = testa(n) if q == "Testa" else pz[q, n]; base = C[{"Testa": "collo", "Spalla": "spalla", "Schiena": "dorso"}[q]]
                if q == "Testa": male = any(tocca((P * s) @ rot(pi, ya).T + base + d, T, [Bt]) for ya, pi in C["gir"])
                elif q == "Spalla" and f != "V": male = tocca((P * s + d) @ C["mob"][0][0].T + base, T, [Bm[0]]) or any(tocca(((P * s + d) @ R.T + base) * Mi, T, [Bf]) for R, _ in C["mob"])
                else: male = tocca(P * s + base + d, T, [Bf] + Bm + specchio)
                return male
            # tutti gli abbinamenti fra pezzi
            def alb(q, n, posa):
                P, T = pz[q, n]; s, d = pose[q, n]; base = C[{"Testa": "collo", "Spalla": "spalla", "Schiena": "dorso"}[q]]
                if q == "Testa": return albero((P * s) @ rot(posa[1], posa[0]).T + base + d, T)
                if q == "Spalla" and f != "V": return albero(((P * s + d) @ C["mob"][posa][0].T + base) * Mi, T)
                return albero(P * s + base + d, T)
            for giro in range(9):
                te = [[alb("Testa", n, g) for g in C["gir"]] for n in range(10)]; sp = [[alb("Spalla", n, g) for g in (range(len(C["mob"])) if f != "V" else (0,))] for n in range(10)]; sc = [alb("Schiena", n, None) for n in range(10)]; rifai = {}
                for a, b in itertools.product(range(10), range(10)):
                    if any(x.overlap(y) for x in te[a] for y in sp[b]): rifai.setdefault(("Spalla", b), []).append(("Testa", a))
                    if any(x.overlap(sc[b]) for x in te[a]): rifai.setdefault(("Schiena", b), []).append(("Testa", a))
                    if any(x.overlap(sc[b]) for x in sp[a]): rifai.setdefault(("Schiena", b), []).append(("Spalla", a))
                if not rifai: break
                # chi si tocca si scosta un poco e si rimpicciolisce un poco (mai verso il corpo)
                for (q, n), c in rifai.items():
                    s, d = pose[q, n]; s *= 0.95; u = {"Spalla": V(0, 1.6, 0.2), "Schiena": V(-2.2, 0, 0) if f != "V" else V(-2.6, 0, 1.2)}[q]; d = d + u
                    for _ in range(12):
                        if not urta(q, n, s, d): break
                        d = d + {"Spalla": V(0, 0.8, 1.0), "Schiena": V(-1.6, 0, 0) if f != "V" else V(-0.8, 0, 1.4)}[q]
                    pose[q, n] = esito[k, q, n] = (s, d)
                    for q2, n2 in c:
                        if q2 == "Testa" and len(c) <= 3: s2, d2 = pose[q2, n2]; pose[q2, n2] = esito[k, q2, n2] = (s2 * 0.97, d2)
            else:
                for c, l in rifai.items(): print("SI TOCCANO", k, c[0], c[1] + 1, [(a, b + 1) for a, b in l], flush=True)
                fuori += len(rifai)
            # la riprova: dopo gli scostamenti ogni pezzo e' ancora staccato dal corpo?
            for (q, n), (s, d) in pose.items():
                male = urta(q, n, s, d)
                if male: print("RIPROVA: TOCCA", k, q, n + 1, flush=True); fuori += 1
            print("CLASSE", k, "giri", giro, "problemi", fuori, {q: [(round(pose[q, n][0] / (S0 if q == "Testa" else Sb), 2), round(float(np.linalg.norm(pose[q, n][1])), 0)) for n in range(10)] for q in PB.PARTI}, flush=True)
    import json; o = os.path.join(cart, "posti_%s.json" % "".join(F)); D = json.load(open(o)) if os.path.exists(o) else {}; D.update({"%s %s %d" % c: [float(s)] + [float(x) for x in d] for c, (s, d) in esito.items()}); json.dump(D, open(o, "w"))

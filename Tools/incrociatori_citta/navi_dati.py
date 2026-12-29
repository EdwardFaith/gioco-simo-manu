# Dagli incrociatori dei filmati al gioco: i modelli nuovi (SM_IC_*), dove sta ogni pezzo e come si muove ogni corpo.
#   blender -b --factory-startup --python navi_dati.py -- <R|O|V> <pesi | fbx | dati> <cartella> [nome,nome]
# pesi: quanti triangoli e quante copie. fbx: i modelli. dati: <cartella>/nave_<R|O|V>.json (pezzi e strade dei corpi).
import sys, os, json, math
W = os.path.dirname(os.path.abspath(__file__)); a = sys.argv[sys.argv.index("--") + 1:]; FZ, COME, USCITA = a[:3]; QUALI_ = a[3].split(",") if len(a) > 3 else None
VAR = {"R": "A", "O": "B", "V": "A"}[FZ]      # le trasformazioni scelte: il serpente, la cascata, la schiusa
sys.argv = sys.argv[:sys.argv.index("--")] + ["--", FZ, "film", VAR, USCITA]
s = open(os.path.join(W, "navi.py"), encoding="utf-8").read(); s = s[:s.index('exec(open(os.path.join(W, "navi_%s.py"')]
exec(compile(s.replace("os.path.abspath(__file__)", repr(os.path.join(W, "navi.py"))), "navi.py", "exec"))

# ------------------------------------------------------------------ al posto delle forme, un segno: si costruisce in un attimo
FUN = {}
def segnaposto(n):
    if n not in fatti: fatti[n] = bpy.data.meshes.new(n); fatti[n].use_fake_user = True
    return fatti[n]
def mesh_di(chiave, f, lim=0): FUN[chiave] = f; return segnaposto(chiave)
def leggera(chiave, f, lim): FUN[chiave] = f; return segnaposto(chiave)
def casa(k, t, g=0.0, s=1.0, R=None):
    o = bpy.data.objects.new("i", segnaposto("H_" + k)); o.parent = DENTRO[-1]; o.matrix_basis = matr(t, Rz(g) if R is None else R, s); bpy.context.scene.collection.objects.link(o); return o
exec(open(os.path.join(W, "navi_%s.py" % FZ), encoding="utf-8").read()); r_.seed(5); costruisci()
PEZZI = [o for o in bpy.data.objects if o.type == 'MESH']; NOMI = {o.name: n for n, o in CORPI.items()}
print("CORPI %d, PEZZI %d, MODELLI %d" % (len(CORPI), len(PEZZI), len(fatti)), flush=True)
VERI = [k for k in FUN if not k.startswith(("K_", "H_"))]
SALTA = {"omino", "fiamma"}      # la gente vera c'e' gia', le fiamme le fa il gioco

_snello = snello
def snello(o, tetto=0):      # la collina si guarda da un passo: ne tiene di piu'
    if not tetto: return _snello(o)
    n = sum(len(f.vertices) - 2 for f in o.data.polygons); m = min(n, tetto); d = o.modifiers.new("dec", 'DECIMATE'); d.ratio = m / n; bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.modifier_apply(modifier="dec"); return n, m
if COME in ("pesi", "fbx"):
    os.makedirs(USCITA, exist_ok=True); tot = 0
    for k in sorted(VERI):
        if k in SALTA or QUALI_ and k not in QUALI_: continue
        q = FUN[k](); P = q.pos(); n = sum(len(f) - 2 for f in q.f); c = sum(o.data.name == k for o in PEZZI); tot += n * c
        if COME == "pesi": print("PESO %-14s %8d triangoli x%d, %s blocchi" % (k, n, c, ((P.max(0) - P.min(0)) / 50).round(1).tolist()), flush=True); continue
        finish(q, ao_rays=16, ao_dist=60); o = to_object(q, "SM_IC_%s_%s" % (FZ, k)); print("PEZZO", k, *(snello(o) if k != "monte" else snello(o, 350000)), flush=True); export_fbx([o], USCITA); bpy.data.objects.remove(o)
    from collections import Counter
    if COME == "pesi": print("TOTALE %d triangoli; case e pezzi gia' fatti: %s" % (tot, dict(Counter(o.data.name for o in PEZZI if o.data.name[:2] in ("K_", "H_")))), flush=True)

# ------------------------------------------------------------------ i dati: pezzi, corpi, strade
import struct, zlib, collections
FLD = np.diag([1.0, -1.0, 1.0])
def ue(m):
    """Da una matrice di Blender a (posto in cm, quaternione, scala) nelle misure del gioco."""
    M = FLD @ np.array([list(m[i])[:3] for i in range(3)]) @ FLD; T = np.array([m[0][3], -m[1][3], m[2][3]]) * 100.0; s = np.linalg.norm(M, axis=0); R = M / np.maximum(s, 1e-9)
    if np.linalg.det(M) < 0: s[1] = -s[1]; R[:, 1] = -R[:, 1]
    return T, np.array(quat(R)), s

def strada(L, giro=False):
    """Pochi punti che bastano: dritto fra uno e l'altro si sbaglia meno di 4 cm, un quarto di grado, un centesimo di scala. L: (tempo, T, Q, S)."""
    for i in range(1, len(L)):
        if np.dot(L[i][2], L[i - 1][2]) < 0: L[i] = (L[i][0], L[i][1], -L[i][2], L[i][3])
    T = np.array([l[0] for l in L]); V_ = np.array([np.concatenate([l[1], l[2] * 1600.0, l[3] * 400.0]) for l in L]); tieni = {0, len(L) - 1}; pila = [(0, len(L) - 1)]
    while pila:
        i, j = pila.pop()
        if j - i < 2: continue
        u = ((T[i + 1:j] - T[i]) / (T[j] - T[i]))[:, None]; e = np.abs(V_[i] * (1 - u) + V_[j] * u - V_[i + 1:j]).max(1); k = int(np.argmax(e))
        if e[k] > 4.0: tieni.add(i + 1 + k); pila += [(i, i + 1 + k), (i + 1 + k, j)]
    K = sorted(tieni)
    if len(K) == 2 and np.abs(V_[K[0]] - V_[K[1]]).max() < 1.0: K = K[:1]
    return b"".join(struct.pack("<H3f4h3f", int(round(T[k] * 65535)), *L[k][1], *np.clip(np.round(L[k][2] * 32767), -32767, 32767).astype(int), *L[k][3]) for k in K), len(K)

if COME == "dati":
    eventi = []
    class Polvere:
        def __init__(self, t0, p, r, n, d, tipo="polvere", alta=.3, seme=0): eventi.append((t0, *V(*p), r, {"polvere": 0, "vapore": 1, "anima": 2, "spore": 3}.get(tipo, 0)))
        def al(self, t): pass
    exec(open(os.path.join(W, "film_%s.py" % FZ), encoding="utf-8").read()); colpi_ = []
    def mondo(*a, **k): pass
    def sgombra(*a, **k): return None
    def sbuffo(*a, **k): return None
    def cambia(*a, **k): pass
    def macchina(t, chiavi, colpi=(), **k): colpi_[:] = colpi
    film_prepara(VAR)
    # i corpi: ogni "corpo" dei filmati, piu' le cose che si muovono da sole dentro un corpo (le case dei Fnord che crescono, le penne)
    soli = {o.name for o in PEZZI if FZ == "V" and o.data.name.startswith("H_") or o.data.name == "K_A_Penna"}
    nodi = [(o, False) for o in CORPI.values()] + [(o, True) for o in PEZZI if o.name in soli]; ind = {o.name: i for i, (o, v) in enumerate(nodi)}
    N = 300; morph = [[] for _ in nodi]; volo = [[] for _ in nodi]
    for i in range(N + 1):
        film(VAR, i / N)
        for k, (o, v) in enumerate(nodi): morph[k].append((i / N, *ue(o.matrix_basis)))
    fine = [m[-1] for m in morph]; posizioni_terra(); scarto = []
    for k, (o, v) in enumerate(nodi):
        T, Q, s_ = ue(o.matrix_basis); d = max(np.abs(T - fine[k][1]).max(), 3000 * (1 - abs(float(np.dot(Q, fine[k][2])))), 100 * np.abs(s_ - fine[k][3]).max()) if max(abs(s_).max(), abs(fine[k][3]).max()) > .02 else 0
        if d > 3: scarto.append((round(d), NOMI.get(o.name, o.name)))
    print("LA FINE DEL FILMATO E LA CITTA' A TERRA:", "uguali" if not scarto else "DIVERSE in %d corpi, %s" % (len(scarto), sorted(scarto, reverse=True)[:12]), flush=True)
    for i in range(97):
        posizioni_volo(i / 96 * 2 * PI)
        for k, (o, v) in enumerate(nodi): volo[k].append((i / 96, *ue(o.matrix_basis)))
    salto = max((float(np.abs(v[0][1] - v[-1][1]).max()), NOMI.get(nodi[k][0].name, "?")) for k, v in enumerate(volo)); print("IL GIRO DEL VOLO SI CHIUDE con uno scarto di %.0f cm (%s)" % salto, flush=True)
    # le strade uguali si scrivono una volta sola
    strade = {}; testi = []; chiavi_n = 0
    def quale(L):
        global chiavi_n
        d, n = strada(L)
        if d not in strade: strade[d] = len(testi); testi.append((n, d)); chiavi_n += n
        return strade[d]
    corpi_ = [(ind[o.parent.name] if o.parent and o.parent.name in ind else -1, v, quale(morph[k]), quale(volo[k])) for k, (o, v) in enumerate(nodi)]
    # i pezzi: i miei nuovi, quelli delle citta' (gia' nel gioco), e le case intere smontate nei loro pezzi veri
    nomi = {}; pezzi_ = []; case_ = []
    def nome(n): return nomi.setdefault(n, len(nomi))
    for o in PEZZI:
        n = o.data.name; T, Q, s_ = ue(o.matrix_basis); nodo = ind[o.name] if o.name in soli else ind[o.parent.name]
        if n in SALTA: continue
        if o.name in soli: T, Q, s_ = V(0, 0, 0), np.array([0, 0, 0, 1.0]), V(1, 1, 1)
        if n.startswith("H_"):
            case_.append((nodo, int(n[2]), -1 if n[4] == "P" else int(n[4]), *T, *Q, float(s_[0]), len(pezzi_)))
            for m, R_, q, sc, mo, ve in CASE[n[2:]].L: M = np.array(Matrix.Identity(3)); w, x, y, z = Q[3], *Q[:3]; Rq = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)], [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)], [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)]]); pezzi_.append((nome("TC_%s_%s" % ("ROV"[int(n[2])], m)), nodo, mo, ve, *(T + Rq @ (np.asarray(q) * 50.0 * s_[0])), *quat(Rq @ np.asarray(R_)), *(np.array(sc) * s_[0])))
        else: pezzi_.append((nome("TC_%s_%s" % (FZ, n[2:]) if n.startswith("K_") else "IC_%s_%s" % (FZ, n)), nodo, 0, 0.0, *T, *Q, *s_))
    b = struct.pack("<i", len(nomi)) + b"".join(struct.pack("<i", len(n)) + n.encode() for n in nomi)
    b += struct.pack("<i", len(corpi_)) + b"".join(struct.pack("<hBhh", p, v, m, f) for p, v, m, f in corpi_)
    b += struct.pack("<i", len(testi)) + b"".join(struct.pack("<i", n) + d for n, d in testi)
    b += struct.pack("<i", len(pezzi_)) + b"".join(struct.pack("<hhBf3f4f3f", *p) for p in pezzi_)
    b += struct.pack("<i", len(case_)) + b"".join(struct.pack("<hBb3f4ffi", *c) for c in case_)
    b += struct.pack("<i", len(eventi)) + b"".join(struct.pack("<f3ffB", e[0], *(V(*e[1:4]) * 50), e[4] * 50, e[5]) for e in eventi)
    b += struct.pack("<i", len(colpi_)) + b"".join(struct.pack("<ff", *c) for c in colpi_)
    luci = [o for o in bpy.data.objects if o.type == 'LIGHT' and o.data.type == 'POINT' and o.parent and o.parent.name in ind]; b += struct.pack("<i", len(luci)) + b"".join(struct.pack("<h3f3ff", ind[o.parent.name], *ue(o.matrix_basis)[0], *o.data.color, o.data.energy) for o in luci)
    P_ = posti(); b += struct.pack("<i", len(P_)) + b"".join(struct.pack("<B4f", k, *(float(v) * 50 for v in p), float(g)) for k, p, g in P_)
    os.makedirs(USCITA, exist_ok=True); z = zlib.compress(b, 9); open(os.path.join(USCITA, "Nave_%s.eye" % FZ), "wb").write(b"NAV1" + struct.pack("<i", len(b)) + z)
    json.dump({"corpi": [NOMI.get(o.name, o.name) for o, v in nodi], "nomi": list(nomi)}, open(os.path.join(USCITA, "nave_%s.json" % FZ), "w"))
    print("NAVE %s: %d corpi, %d strade (%d punti), %d pezzi, %d case, %d modelli, %d polveri; %d KB, stretti %d" % (FZ, len(corpi_), len(testi), chiavi_n, len(pezzi_), len(case_), len(nomi), len(eventi), len(b) // 1024, len(z) // 1024), flush=True)

# ------------------------------------------------------------------ i blocchi: la nave a terra, ricavata dai modelli
def nuvola(k, passo=12.0):      # 12: due punti vicini distano al massimo 24, meno di mezzo blocco. Cosi' una lastra non si buca
    """La pelle di un modello in punti fitti (cm), con la direzione verso fuori. Uno ogni 9 cm."""
    q = FUN[k](); P = q.pos(); T = np.array([(x[0], x[i], x[i + 1]) for x in q.f for i in range(1, len(x) - 1)]); a_, b_, c_ = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]; n = np.cross(c_ - a_, b_ - a_); A2 = np.linalg.norm(n, axis=1); ok = A2 > 1e-6; a_, b_, c_, n = a_[ok], b_[ok], c_[ok], n[ok] / A2[ok, None]
    g = np.maximum(np.maximum(np.linalg.norm(b_ - a_, axis=1), np.linalg.norm(c_ - a_, axis=1)), np.linalg.norm(c_ - b_, axis=1)); m = np.clip(np.ceil(g / passo), 1, 400).astype(int); L, Nn = [(a_ + b_ + c_) / 3], [n]
    for r in np.unique(np.ceil(np.log2(m)).astype(int)):      # a gruppi: 1, 2, 4, 8... divisioni per lato
        i = np.ceil(np.log2(m)).astype(int) == r; d = 2 ** int(r); uv = np.array([(u / d, v / d) for u in range(d + 1) for v in range(d + 1 - u)])
        for blocco in np.array_split(np.flatnonzero(i), max(1, int(i.sum()) * len(uv) // 3000000)):
            X = (a_[blocco][:, None] + (b_ - a_)[blocco][:, None] * uv[None, :, :1] + (c_ - a_)[blocco][:, None] * uv[None, :, 1:]).reshape(-1, 3); M_ = np.repeat(n[blocco], len(uv), 0); c = np.floor(X / passo).astype(np.int64); _, j = np.unique((c[:, 0] + 40000) * 6400000000 + (c[:, 1] + 40000) * 80000 + c[:, 2] + 40000 + (M_[:, 2] > .6) * 5 * 10 ** 17, return_index=True); L.append(X[j]); Nn.append(M_[j])
    X, M_ = np.concatenate(L), np.concatenate(Nn); c = np.floor(X / passo).astype(np.int64); _, j = np.unique((c[:, 0] + 40000) * 6400000000 + (c[:, 1] + 40000) * 80000 + c[:, 2] + 40000 + (M_[:, 2] > .6) * 5 * 10 ** 17, return_index=True); return X[j], M_[j]

def pieni(muro, sotto):
    """Quello che sta chiuso dentro. sotto: la base conta come chiusa (una collina)."""
    fuori = np.zeros_like(muro)
    for ax in range(3): f = np.moveaxis(fuori, ax, 0); f[-1] = True; f[0] = f[0] | (not (sotto and ax == 2))
    fuori &= ~muro; prima = -1
    while True:
        for ax in range(3):
            f, m = np.moveaxis(fuori, ax, 0), np.moveaxis(~muro, ax, 0)
            for i in range(1, len(f)): f[i] |= f[i - 1] & m[i]
            for i in range(len(f) - 2, -1, -1): f[i] |= f[i + 1] & m[i]
        n = int(fuori.sum())
        if n == prima: return ~fuori
        prima = n

def deposito_(f, g):
    """Riempire un guscio grande costa mezzo minuto: se la pelle e' identica a una gia' vista si rilegge dal disco."""
    import hashlib; b = np.packbits(f); h = os.path.join(W, "deposito", "pieno_%s.npy" % hashlib.md5(b.tobytes() + str(f.shape).encode()).hexdigest())
    if os.path.exists(h): return np.unpackbits(np.load(h), count=f.size).reshape(f.shape).astype(bool)
    v = g(); os.makedirs(os.path.dirname(h), exist_ok=True); np.save(h, np.packbits(v)); return v
PIATTI = {"S1", "S2", "piazza", "raggio", "luce_porta", "terra_s", "finestre"} | {"dentro_piano%d" % i for i in range(4)}      # stanno in terra o sono luce: niente blocchi loro
COLLINE = {"monte"}; SOTTILI = {"lumi"}      # tanti pezzetti sparsi: niente dentro da riempire
if COME == "misura":
    # CHI ATTRAVERSA CHI MENTRE SI MUOVE: la pelle di ogni corpo in cubetti da un metro, in volo e a undici momenti della trasformazione
    exec(open(os.path.join(W, "film_%s.py" % FZ), encoding="utf-8").read())
    def mondo(*a, **k): pass
    def sgombra(*a, **k): return None
    def sbuffo(*a, **k): return None
    def cambia(*a, **k): pass
    def macchina(*a, **k): pass
    class Polvere:
        def __init__(self, *a, **k): pass
        def al(self, t): pass
    film_prepara(VAR); import time; t0 = time.time(); N4 = lambda m: np.array(m); NU = {}; CO = {}
    for o in PEZZI:
        k = o.data.name
        if k in SALTA or k in PIATTI or k.startswith("H_") or k in FUN and False: continue
        if k not in NU:
            if k not in FUN: continue
            X = nuvola(k, 90.0)[0]; _, j = np.unique(np.floor(X / 90.0).astype(int), axis=0, return_index=True); NU[k] = np.concatenate([X[j] / 100.0 * V(1, -1, 1), np.ones((len(j), 1))], 1)
        CO.setdefault(o.parent.name if o.parent else "?", []).append((o, k))
    def mondo_c(o):
        m = N4(o.matrix_basis)
        while o.parent: o = o.parent; m = N4(o.matrix_basis) @ m
        return m
    padre = {n: (bpy.data.objects[n].parent.name if n in bpy.data.objects and bpy.data.objects[n].parent else None) for n in CO}; peggio = {}
    momenti = [("volo %.2f" % f, lambda f=f: posizioni_volo(f * 2 * PI)) for f in (0, .25, .5, .75)] + [("apre %.1f" % (i / 10), lambda i=i: film(VAR, i / 10)) for i in range(11)]
    for nome_m, metti in momenti:
        metti(); celle = {}
        for n, L in CO.items():
            C = []
            for o, k in L:
                m = mondo_c(o)
                if np.abs(np.linalg.det(m[:3, :3])) < 1e-5: continue
                C.append(np.floor((NU[k] @ m.T)[:, :3]).astype(np.int64))
            if C: c = np.concatenate(C); c = c[c[:, 2] >= 0]; u = np.unique((c[:, 0] + 5000) * 100000000 + (c[:, 1] + 5000) * 10000 + c[:, 2] + 100); celle[n] = (u, c.min(0) if len(c) else None, c.max(0) if len(c) else None)
        ns = [n for n in celle if len(celle[n][0])]
        for i, a_ in enumerate(ns):
            for b_ in ns[i + 1:]:
                if "sof" in NOMI.get(a_, a_) or "sof" in NOMI.get(b_, b_): continue      # i soffietti si ripiegano uno nell'altro apposta
                if padre.get(a_) == b_ or padre.get(b_) == a_: continue      # un pezzo e chi lo porta si toccano per forza
                A, B = celle[a_], celle[b_]
                if (A[1] > B[2]).any() or (B[1] > A[2]).any(): continue
                q = len(np.intersect1d(A[0], B[0], True)); q = q / min(len(A[0]), len(B[0]))
                if q > .03: e = peggio.setdefault((NOMI.get(a_, a_), NOMI.get(b_, b_)), []); e.append((q, nome_m))
    import re; tutti = peggio; peggio = {}
    for (a_, b_), e in tutti.items(): c_ = tuple(re.sub(r'\d+', '#', x) for x in (a_, b_)); peggio.setdefault(c_, []).extend((q, "%s [%s/%s]" % (m, a_, b_)) for q, m in e)
    print("MOVIMENTO %s: %d coppie di corpi si toccano per piu' del 3%% della pelle; %d s" % (FZ, len(peggio), time.time() - t0), flush=True)
    for (a_, b_), e in sorted(peggio.items(), key=lambda x: -max(x[1])[0])[:30]: print("MOVIMENTO %s   %s con %s: %.0f%% a %s (in %d momenti)" % (FZ, a_, b_, max(e)[0] * 100, max(e)[1], len(e)), flush=True)
    sys.stdout.flush(); os._exit(0)
if COME == "blocchi":
    exec(open(os.path.join(W, "film_%s.py" % FZ), encoding="utf-8").read())
    def mondo(*a, **k): pass
    def sgombra(*a, **k): return None
    def sbuffo(*a, **k): return None
    def cambia(*a, **k): pass
    def macchina(*a, **k): pass
    class Polvere:
        def __init__(self, *a, **k): pass
        def al(self, t): pass
    film_prepara(VAR); film(VAR, 1.0); t0 = time.time() if "time" in globals() else 0; import time; t0 = time.time()
    def mondo_di(o):
        m = np.array(o.matrix_basis)
        while o.parent: o = o.parent; m = np.array(o.matrix_basis) @ m
        F = np.diag([1.0, -1.0, 1.0, 1.0]); return F @ m @ F      # metri
    CASE_M = {}; inst = {}; DI = {}; MIS = []      # MIS: per misurare chi entra in chi
    for o in PEZZI:
        k = o.data.name; M = mondo_di(o)
        if k.startswith("H_"): CASE_M.setdefault(k, []).append((M, NOMI.get(o.parent.name, o.parent.name) if o.parent else "?")); continue
        if k in SALTA or k in PIATTI or (QUALI_ and k not in QUALI_) or np.abs(np.linalg.det(M[:3, :3])) < 1e-6: continue
        inst.setdefault(k, []).append(M); DI.setdefault(k, []).append(NOMI.get(o.parent.name, o.parent.name) if o.parent else "?")
    G = None; BX = 640 if FZ == "O" else 420; HZ = 300; Z00 = 24; G = np.zeros((2 * BX, 2 * BX, HZ), np.uint8); su_ = []; ST = {}
    for k in sorted(inst, key=lambda k: -len(inst[k])):
        X, Nn = nuvola(k); ST[k] = (len(X), len(inst[k])); X = np.asarray(X, float); print('TEMPO', k, len(inst[k]), len(X), round(time.time() - t0), 's', flush=True)
        for iM, M in enumerate(inst[k]):
            R = M[:3, :3]; p = (X @ R.T + M[:3, 3] * 100.0) / 50.0 if False else (X / 100.0 @ R.T + M[:3, 3]) * 2.0      # in blocchi
            nn = Nn @ np.linalg.inv(R); nn = nn * np.sign(np.linalg.det(R)) if False else nn; nn /= np.maximum(np.linalg.norm(nn, axis=1), 1e-9)[:, None]; q = p - nn * .22
            lo = np.floor(q.min(0)).astype(int) - 1; hi = np.ceil(q.max(0)).astype(int) + 1; dim = (hi - lo) * 2
            f = np.zeros(dim, bool); c = np.clip(np.floor((q - lo) * 2).astype(int), 0, dim - 1); f[c[:, 0], c[:, 1], c[:, 2]] = True; f = (deposito_ if f.size > 4e6 and k not in COLLINE and k not in SOTTILI else (lambda f_, g_: g_()))(f, lambda: np.flip(np.maximum.accumulate(np.flip(f, 2), 2), 2) if k in COLLINE else f if k in SOTTILI else pieni(f, False))      # una collina: tutto quello che sta sotto la pelle
            n8 = f.reshape(dim[0] // 2, 2, dim[1] // 2, 2, dim[2] // 2, 2).sum((1, 3, 5)); s = n8 >= 4
            if k in COLLINE: vuoto = cava(np.stack(np.meshgrid(*[np.arange(d) + .5 for d in s.shape], indexing='ij'), -1) + lo); s &= ~vuoto; n8 = np.where(vuoto, 0, n8)
            su = nn[:, 2] > .7
            if su.any():      # i piani: il blocco arriva alla quota piu' vicina
                z = p[su]; v = np.floor(z - lo).astype(int); alto = (z[:, 2] % 1.0) >= .5; v = np.clip(v, 0, np.array(s.shape) - 1)
                a_ = v[~alto]; meta = (n8[a_[:, 0], a_[:, 1], a_[:, 2]] <= 5) & (a_[:, 2] > 0); a_ = a_[meta]; libero = ~s[a_[:, 0], a_[:, 1], np.minimum(a_[:, 2] + 1, s.shape[2] - 1)]; a_ = a_[libero]; s[a_[:, 0], a_[:, 1], a_[:, 2]] = False; s[a_[:, 0], a_[:, 1], a_[:, 2] - 1] = True; b_ = v[alto]; s[b_[:, 0], b_[:, 1], b_[:, 2]] = True
            c = np.unique(np.floor(q - lo).astype(int), axis=0); c = np.clip(c, 0, np.array(s.shape) - 1); vic = np.zeros(len(c), bool)      # le lastre sottili non devono sparire
            for d in ((0, 0, 0), (1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1)): e = np.clip(c + np.array(d), 0, np.array(s.shape) - 1); vic |= s[e[:, 0], e[:, 1], e[:, 2]]
            c = c[~vic]; s[c[:, 0], c[:, 1], c[:, 2]] = True
            core = n8 == 8
            for ax in range(3): core = core & np.roll(s, 1, ax) & np.roll(s, -1, ax)
            x, y, z = np.nonzero(s); w = np.stack([x, y, z], 1) + lo + np.array([BX, BX, Z00]); ch = lambda w_: np.sort(w_[:, 0].astype(np.int64) * 4000000 + w_[:, 1] * 2000 + w_[:, 2]); MIS.append((k, DI[k][iM], lo, hi, ch(w), ch(w[core[x, y, z]])))
            ok = ((w >= 0) & (w < np.array(G.shape))).all(1); w = w[ok]; t_ = np.where(core[x[ok], y[ok], z[ok]], 2, 1); G[w[:, 0], w[:, 1], w[:, 2]] = np.maximum(G[w[:, 0], w[:, 1], w[:, 2]], t_)
    # le case le mette il gioco, ma nel conto di chi entra in chi ci stanno: piene (una fetta alla volta), se no dentro c'e' solo aria
    for k, L_ in CASE_M.items():
        pz = Pezzo()
        for m_, R_, q_, sc_, mo_, ve_ in CASE[k[2:]].L:
            if m_ not in _pezzi: _pezzi[m_] = CATALOGO[m_]()
            pz.join(_pezzi[m_], R=np.asarray(R_) @ np.diag(V(*sc_)), t=np.asarray(q_) * 50)
        FUN[k] = lambda: pz
        X = nuvola(k, 24.0)[0]
        for iM, (M, di) in enumerate(L_):
            p = (X / 100.0 @ M[:3, :3].T + M[:3, 3]) * 2.0; lo = np.floor(p.min(0)).astype(int) - 1; s = np.zeros(np.ceil(p.max(0)).astype(int) + 2 - lo, bool); c = np.floor(p - lo).astype(int); s[c[:, 0], c[:, 1], c[:, 2]] = True; s[:, :, :max(0, int(np.floor(M[2, 3] * 2)) + 1 - lo[2])] = False; ac = np.maximum.accumulate; pi = ac(s, 0) & np.flip(ac(np.flip(s, 0), 0), 0) & ac(s, 1) & np.flip(ac(np.flip(s, 1), 1), 1); core = pi.copy()
            for ax in range(2): core &= np.roll(pi, 1, ax) & np.roll(pi, -1, ax)
            ch = lambda A: (lambda w_: np.sort(w_[:, 0].astype(np.int64) * 4000000 + w_[:, 1] * 2000 + w_[:, 2]))(np.argwhere(A) + lo + np.array([BX, BX, Z00])); MIS.append((k, "%s casa %d" % (di, iM), lo, lo + np.array(s.shape), ch(pi), ch(core)))
    # CHI ENTRA IN CHI: i blocchi di un pezzo che stanno nel cuore pieno (almeno un blocco sotto la pelle) di un pezzo di un ALTRO corpo
    male = {}
    for i, (ka, da, la, ha, sa, ca) in enumerate(MIS):
        for kb, db, lb, hb, sb, cb in MIS[i + 1:]:
            if da == db or (la >= hb).any() or (lb >= ha).any(): continue
            n = (len(np.intersect1d(sa, cb, True)) if len(cb) else 0) + (len(np.intersect1d(sb, ca, True)) if len(ca) else 0)
            if n: e = male.setdefault((ka, kb), [0, 0, ""]); e[0] += n; e[1] += 1; e[2] = da + "/" + db if n >= e[0] - n else e[2]
    print("COMPENETRA %s: %d coppie di modelli" % (FZ, len(male)), flush=True)
    for (ka, kb), (n, c, chi) in sorted(male.items(), key=lambda x: -x[1][0])[:25]: print("COMPENETRA %s   %s in %s: %d blocchi in %d posti (%s)" % (FZ, ka, kb, n, c, chi), flush=True)
    G[:, :, :Z00 - 1] = 0      # sotto terra lo fa il terreno
    pieno = G > 0; x, y = np.nonzero(pieno.any(2)); x0, x1, y0, y1 = x.min(), x.max() + 1, y.min(), y.max() + 1; H = int(np.nonzero(pieno.any((0, 1)))[0].max()) + 1
    b = bytearray(struct.pack("<7i", x0 - BX, y0 - BX, -1, x1 - x0, y1 - y0, H - Z00 + 1, 0)); nr = 0
    for yy in range(y0, y1):
        for xx in range(x0, x1):
            c = G[xx, yy, Z00 - 1:H]
            if not c.any(): b.append(0); continue
            e = np.flatnonzero(np.diff(np.concatenate([[0], c, [0]]).astype(int))); e = np.concatenate([e, []]).astype(int); runs = [(int(i), int(j), int(c[i])) for i, j in zip(e[:-1], e[1:]) if c[i]]; runs = [(i + d, min(255, j - i - d), t) for i, j, t in runs for d in range(0, j - i, 255)][:255]; b.append(len(runs)); nr += len(runs)
            for r in runs: b += struct.pack("<HBB", *r)
    if QUALI_:
        for k in QUALI_: print("PROVA", k, [np.round(M[:3, 3] * 2, 2).tolist() for M in inst.get(k, [])][:3])
        for x_, y_ in ((0, 0), (12, 0), (30, 8), (46, 0), (52, 0)): print("PROVA", x_, y_, "".join(".#o"[v] for v in G[x_ + BX, y_ + BX, Z00 - 1:Z00 + 20]))
        sys.stdout.flush(); os._exit(0)
    # i posti: ci dev'essere spazio per chi ci sta (una persona, o un mezzo), e un pavimento sotto
    for k, p, g in posti():
        if k == 5: continue
        r = 5 if k == 4 else 1; h = 7 if k == 4 else 4; c = np.floor(np.array(p) + 1e-6).astype(int) + np.array([BX, BX, Z00]); D = G[c[0] - r:c[0] + r + 1, c[1] - r:c[1] + r + 1, c[2]:c[2] + h]; sotto = c[2] == Z00 or bool(G[c[0], c[1], c[2] - 2:c[2]].any()); n = int((D > 0).sum())
        print("POSTO %s %d (%.0f, %.0f, %.0f): %s%s" % (FZ, k, *p, "libero" if n == 0 else "OCCUPATO da %d blocchi" % n, "" if sotto else ", SENZA PAVIMENTO"), flush=True)
    # i punti dei miei modelli (uno ogni 70 cm): il gioco ci trova i blocchi che ogni pezzo copre
    b += struct.pack("<i", len(VERI))
    for k in VERI: n = "IC_%s_%s" % (FZ, k); X = nuvola(k, 60.0)[0] if k not in SALTA else np.zeros((1, 3)); Q = np.unique(np.round(X / 25.0).astype(np.int16), axis=0); b += struct.pack("<i", len(n)) + n.encode() + struct.pack("<i", len(Q)) + Q.astype("<i2").tobytes()
    b = bytes(b); z = zlib.compress(b, 9); os.makedirs(USCITA, exist_ok=True); open(os.path.join(USCITA, "NaveB_%s.eye" % FZ), "wb").write(b"NAV1" + struct.pack("<i", len(b)) + z); np.save(os.path.join(USCITA, "naveb_%s.npy" % FZ), G[x0:x1, y0:y1, Z00 - 1:H])
    print("BLOCCHI %s: %d (di cui dentro %d), %d x %d x %d, %d tratti; %d KB, stretti %d; %d s" % (FZ, int(pieno.sum()), int((G == 2).sum()), x1 - x0, y1 - y0, H - Z00 + 1, nr, len(b) // 1024, len(z) // 1024, time.time() - t0), flush=True)

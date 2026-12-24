# EYE IN THE SKY - (Claude di Manu) TUTTO A CUBETTI: prende i modelli gia' fatti e li rifa' di cubetti piccoli.
#
# Uso:
#   1) i modelli lisci, come sempre:   blender -b -P Tools/soldati_blender.py -- fbx <lisci>   (e le altre famiglie)
#   2) i cubetti:                      blender -b -P Tools/cubetti_blender.py -- fbx <lisci> <cubetti> [nomi...]
#      le foto di prova:               blender -b -P Tools/cubetti_blender.py -- foto <lisci> <foto.png> nomi...
#   3) in Unreal:                      Tools/import_cubetti.py con EYE_FBX=<cubetti>
#
# Come funziona: la superficie del modello si riempie di punti fitti, ogni punto colora il cubetto in cui cade, il vuoto
# dentro si chiude, i colori si riducono a una tavolozza (come la pixel art) e le facce uguali vicine diventano una sola:
# i cubetti si vedono lo stesso, perche' la griglia la disegna il materiale (UV2 = posto della faccia, in cubetti).
# LE COSE TONDE (24-12): ruote, aureole, anelli, canne, cannoni, cupole e palle sono tonde DAVVERO. I pezzi che girano attorno a un
# asse si riconoscono da soli (tondi()) e nelle due grane vicine restano lisci, con la luce che gira; da lontano tornano cubetti.
# Ogni modello esce in 4 grane: da vicino il cubetto piccolo, poi il doppio, il quadruplo, l'ottuplo (_L1, _L2, _L3).
import bpy, sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np

# la grana da vicino, in centimetri, per famiglia (il primo inizio di nome che combacia)
GRANA = [(("O_Cerchio",), 2.0), (("AN_", "AO_", "AV_", "FPN_", "FPO_", "FPV_", "Martello", "Saldatore"), 1.25),
         (("CAN_", "CAR_", "VOL_", "NAV_", "INT_"), 5.0), (("ARR_",), 4.0), (("GUN_", "ROB_", "CAS_"), 10.0), (("INC_",), 25.0)]
TAVOLOZZA = 30
TONDI = True
VECCHIO = not hasattr(bpy.types.Mesh, "shade_flat")   # (Claude di Simo) Blender 3.3: colori a 8 bit (gli stessi numeri), nomi diversi


def grana(nome):
    for pre, g in GRANA:
        if nome.startswith(pre): return g
    return 2.5


def leggi(path):
    """Il modello liscio: triangoli in centimetri (assi di Unreal) e, per ogni angolo, colore, luce, ruvidezza, metallo, tinta."""
    if path.endswith(".eye"):   # i vecchi pezzi da vicino (Content/Detail): 14 numeri per angolo
        b = np.frombuffer(open(path, "rb").read()[8:], "<f4").reshape(-1, 3, 14).astype(float)
        a = b[:, :, 6:13].copy(); a[:, :, 5] = 1 - a[:, :, 5]
        return b[:, :, :3].copy(), a
    prima = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path, use_custom_normals=False, **({} if VECCHIO else {"colors_type": 'LINEAR'}))
    T, A = [], []
    for o in [o for o in bpy.data.objects if o not in prima]:
        if o.type == 'MESH':
            me = o.data; me.calc_loop_triangles()
            n = len(me.loop_triangles); vi = np.zeros(n * 3, np.int32); li = np.zeros(n * 3, np.int32)
            me.loop_triangles.foreach_get("vertices", vi); me.loop_triangles.foreach_get("loops", li)
            co = np.zeros(len(me.vertices) * 3); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3)
            M = np.array(o.matrix_world); co = co @ M[:3, :3].T + M[:3, 3]
            T.append((co * (100.0, -100.0, 100.0))[vi].reshape(-1, 3, 3))
            c = np.zeros(len(me.loops) * 4); (me.vertex_colors if VECCHIO else me.color_attributes)[0].data.foreach_get("color", c); c = c.reshape(-1, 4)
            uv = []
            for k in range(2):
                b = np.zeros(len(me.loops) * 2)
                if k < len(me.uv_layers): me.uv_layers[k].data.foreach_get("uv", b)
                uv.append(b.reshape(-1, 2))
            A.append(np.concatenate([c, uv[0], uv[1][:, :1]], 1)[li].reshape(-1, 3, 7))
        bpy.data.objects.remove(o)
    return np.concatenate(T), np.concatenate(A)


def punti(T, A, passo):
    """La superficie a punti fitti: ogni triangolo diviso finche' i punti distano meno di passo."""
    lato = np.max(np.linalg.norm(T - np.roll(T, 1, axis=1), axis=2), axis=1)
    N = np.clip(np.ceil(lato / passo).astype(int), 1, 4000)
    P, Q, W = [], [], []
    area = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1) * 0.5
    for n in np.unique(N):
        i, j = np.meshgrid(np.arange(n), np.arange(n), indexing="ij"); ok = i + j < n
        a, b = (i[ok] + 1 / 3) / n, (j[ok] + 1 / 3) / n
        # anche gli spigoli, se no fra due triangoli resta un buco
        e = np.arange(n + 1) / n; z = np.zeros(n + 1)
        a = np.concatenate([a, e, z, e]); b = np.concatenate([b, z, e, 1 - e])
        B = np.stack([1 - a - b, a, b], 1)
        ks = np.nonzero(N == n)[0]
        for g in np.array_split(ks, max(1, len(ks) * len(B) // 2000000 + 1)):
            P.append(np.einsum("ps,tsk->tpk", B, T[g]).reshape(-1, 3)); Q.append(np.einsum("ps,tsk->tpk", B, A[g]).reshape(-1, 7))
            W.append(np.repeat(area[g] / len(B) + 1e-6, len(B)))
    return np.concatenate(P), np.concatenate(Q), np.concatenate(W)


def pezzi(T):
    """Ogni triangolo a che pezzo appartiene (pezzi staccati), e i punti saldati."""
    u, inv = np.unique(np.round(T.reshape(-1, 3) / 0.02).astype(np.int64), axis=0, return_inverse=True)
    F = inv.reshape(-1, 3); par = np.arange(len(u))
    while True:
        m = np.minimum(np.minimum(par[F[:, 0]], par[F[:, 1]]), par[F[:, 2]]); old = par.copy()
        for c in range(3): np.minimum.at(par, F[:, c], m)
        par = par[par]
        if (par == old).all(): break
    return par[F[:, 0]], u * 0.02, F


def gira(V, minimo):
    """Il pezzo e' una figura che gira attorno a un asse? (ruota, tubo, anello, cono, palla: i punti stanno su cerchi)"""
    C = V - V.mean(0); assi = np.linalg.eigh(C.T @ C)[1]
    for A in list(np.eye(3)) + [assi[:, i] for i in range(3)]:
        t = np.cross(A, [0, 0, 1.0] if abs(A[2]) < 0.9 else [1.0, 0, 0]); t /= np.linalg.norm(t); b = np.cross(A, t)
        x, y, h = V @ t, V @ b, V @ A
        r = np.hypot(x - (x.max() + x.min()) / 2, y - (y.max() + y.min()) / 2); R = r.max()
        if R < minimo: continue
        tol = max(R * 0.02, 0.05)
        _, inv, n = np.unique(np.stack([np.round(r / tol), np.round(h / tol)], 1), axis=0, return_inverse=True, return_counts=True)
        if ((n[inv.reshape(-1)] >= 10) | (r < tol)).mean() > 0.9: return True
    return False


def tondi(T, g):
    """Quali triangoli fanno parte di cose tonde (abbastanza grandi da vedersi), e la loro normale morbida per ogni angolo."""
    k, U, F = pezzi(T); si = np.zeros(len(T), bool)
    for p in np.unique(k):
        f = np.nonzero(k == p)[0]
        if len(f) < 24: continue
        V = U[np.unique(F[f])]
        if gira(V, 1.1 * g): si[f] = True
    N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); a = np.linalg.norm(N, axis=1); n = N / np.maximum(a, 1e-12)[:, None]
    # la luce gira dove l'angolo fra due facce e' dolce (sotto i 50 gradi); lo spigolo vero resta spigolo
    out = np.repeat(n[:, None], 3, 1); att = {}
    for i in np.nonzero(si)[0]:
        for c in range(3): att.setdefault(F[i, c], []).append(i)
    for i in np.nonzero(si)[0]:
        for c in range(3):
            j = np.array(att[F[i, c]]); j = j[n[j] @ n[i] > 0.64]; s = (N[j]).sum(0); L = np.linalg.norm(s)
            if L > 1e-9: out[i, c] = s / L
    return si, out


def riempi(P, Q, W, s):
    """I cubetti pieni e il loro colore: (origine, pieno[x,y,z], colore[x,y,z,7])."""
    G = np.floor(P / s + 1e-4).astype(int); lo = G.min(0) - 1; dim = G.max(0) - lo + 2
    k = np.ravel_multi_index((G - lo).T, dim)
    w = W * (1.0 + 5.0 * np.clip(Q[:, 3], 0, 1))   # le luci piccole (occhi, vene) non spariscono nella media
    n = int(np.prod(dim)); tot = np.bincount(k, w, n)
    col = np.stack([np.bincount(k, w * Q[:, c], n) for c in range(7)], 1) / np.maximum(tot, 1e-12)[:, None]
    su = (np.bincount(k, W, n) > 0.10 * s * s).reshape(dim)      # una scheggia che tocca appena il cubetto non lo accende
    if not su.any(): su = (tot > 0).reshape(dim)
    # il vuoto da fuori: quello che non si raggiunge e' dentro, quindi pieno
    fuori = np.zeros(dim, bool); fuori[0] = fuori[-1] = True; fuori[:, 0] = fuori[:, -1] = True; fuori[:, :, 0] = fuori[:, :, -1] = True
    vuoto = ~su
    while True:
        f = fuori.copy()
        for ax in range(3):
            f |= np.roll(fuori, 1, ax) | np.roll(fuori, -1, ax)
        f &= vuoto; f |= fuori
        if (f == fuori).all(): break
        fuori = f
    return lo, ~fuori, su, col.reshape(*dim, 7)


def tavolozza(C, n):
    """I colori ridotti a n (k-medie): superfici pulite, facce grandi."""
    X = C * (1.0, 1.1, 1.0, 1.6, 0.25, 0.35, 0.8)
    u = np.unique(np.round(X, 3), axis=0)
    if len(u) <= n: K = u
    else:
        rng = np.random.RandomState(5); K = X[[rng.randint(len(X))]]
        for _ in range(n - 1):   # semi lontani fra loro
            d = np.min(((X[:, None] - K[None]) ** 2).sum(2), 1); K = np.vstack([K, X[rng.choice(len(X), p=d / d.sum())]])
        for _ in range(12):
            q = np.argmin(((X[:, None] - K[None]) ** 2).sum(2), 1)
            K = np.array([X[q == i].mean(0) if (q == i).any() else K[i] for i in range(len(K))])
    q = np.concatenate([np.argmin(((x[:, None] - K[None]) ** 2).sum(2), 1) for x in np.array_split(X, len(X) // 20000 + 1)])
    return q, np.array([C[q == i].mean(0) if (q == i).any() else np.zeros(7) for i in range(len(K))])


def facce(lo, pieno, su, col, s, n_col=TAVOLOZZA):
    """Le facce in vista, unite a rettangoli dello stesso colore: punti (in cm), UV2, colore."""
    idx = np.nonzero(pieno & su); q, K = tavolozza(col[idx], n_col)
    pal = np.zeros(pieno.shape, int); pal[idx] = q + 1
    # un cubetto pieno senza colore suo (dentro, scoperto da un buco) prende il primo colore
    pal[pieno & (pal == 0)] = 1
    V_, U_, C_ = [], [], []
    e = 0.006
    for ax in range(3):
        b, c = (ax + 1) % 3, (ax + 2) % 3
        if ax == 0: b, c = 1, 2
        elif ax == 1: b, c = 0, 2
        else: b, c = 0, 1
        for d in (1, -1):
            vista = pieno & ~np.roll(pieno, -d, ax)
            Mk = np.where(vista, pal, 0)
            for i in np.nonzero(vista.any(axis=(b, c)))[0]:
                m = np.take(Mk, i, ax).copy()
                while True:
                    xs = np.argwhere(m)
                    if not len(xs): break
                    for x, y in xs:
                        k = m[x, y]
                        if not k: continue
                        h = 1
                        while y + h < m.shape[1] and m[x, y + h] == k: h += 1
                        w = 1
                        while x + w < m.shape[0] and (m[x + w, y:y + h] == k).all(): w += 1
                        m[x:x + w, y:y + h] = 0
                        p0 = np.zeros(3); p0[ax] = i + (d > 0); p0[b] = x - e; p0[c] = y - e
                        pb = np.zeros(3); pb[b] = w + 2 * e; pc = np.zeros(3); pc[c] = h + 2 * e
                        r = [p0, p0 + pb, p0 + pb + pc, p0 + pc]
                        n = np.cross(pb * (1, -1, 1), pc * (1, -1, 1))
                        if n[ax] * (-d if ax == 1 else d) < 0: r = r[::-1]
                        r = np.array(r) + lo
                        V_.append(r * s); U_.append(r[:, [b, c]]); C_.append(K[k - 1])
    return np.array(V_), np.array(U_), np.array(C_)


def con_tondi(o, T, A, N):
    """Aggiunge al modello a cubetti i pezzi tondi, lisci: stessi colori, niente disegno dei cubetti (UV2 ferma a mezzo)."""
    n0 = len(o.data.polygons); n = len(T); me = bpy.data.meshes.new("tondi"); P = T.reshape(-1, 3) * (0.01, -0.01, 0.01)
    me.vertices.add(n * 3); me.vertices.foreach_set("co", P.ravel()); me.loops.add(n * 3); me.loops.foreach_set("vertex_index", np.arange(n * 3))
    me.polygons.add(n); me.polygons.foreach_set("loop_start", np.arange(n) * 3)
    if VECCHIO: me.polygons.foreach_set("loop_total", np.full(n, 3))
    me.update(calc_edges=True); c = A.reshape(-1, 7)
    col = me.vertex_colors.new(name="Col") if VECCHIO else me.color_attributes.new("Col", 'FLOAT_COLOR', 'CORNER'); col.data.foreach_set("color", np.clip(c[:, :4], 0, 1).astype(np.float32).ravel())
    for nm, uv in (("UVMap", c[:, 4:6]), ("UV1", np.stack([c[:, 6], np.zeros(len(c))], 1)), ("UV2", np.full((len(c), 2), 0.5))):
        me.uv_layers.new(name=nm).data.foreach_set("uv", uv.astype(np.float32).ravel())
    me.attributes.new("Gira", 'FLOAT_VECTOR', 'CORNER').data.foreach_set("vector", (N.reshape(-1, 3) * (1, -1, 1)).astype(np.float32).ravel())   # viaggia con gli angoli
    t = bpy.data.objects.new("tondi", me); bpy.context.scene.collection.objects.link(t)
    if n0 == 0: o.data = me; me.name = o.name; bpy.data.objects.remove(t)
    else:
        for x in list(bpy.context.selected_objects): x.select_set(False)
        o.select_set(True); t.select_set(True); bpy.context.view_layer.objects.active = o; bpy.ops.object.join(); me = o.data
    import bmesh
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3]); bm.to_mesh(me); bm.free()
    # le normali: le facce dei cubetti la loro, i tondi quelle morbide (girate come la faccia)
    pn = np.zeros(len(me.polygons) * 3); me.polygons.foreach_get("normal", pn); pn = np.repeat(pn.reshape(-1, 3), 3, 0)
    L = np.zeros(len(me.loops) * 3); me.attributes["Gira"].data.foreach_get("vector", L); L = L.reshape(-1, 3)
    piatte = (np.abs(L).sum(1) < 0.1); L = np.where(piatte[:, None], pn, L * np.where((L * pn).sum(1) < 0, -1.0, 1.0)[:, None])
    me.attributes.remove(me.attributes["Gira"])
    if VECCHIO: me.use_auto_smooth = True
    me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool)); me.normals_split_custom_set(L.tolist())


def oggetto(nome, F, U, C):
    n = len(F); P = F.reshape(-1, 3) * (0.01, -0.01, 0.01)
    me = bpy.data.meshes.new(nome)
    me.vertices.add(n * 4); me.vertices.foreach_set("co", P.ravel())
    me.loops.add(n * 4); me.loops.foreach_set("vertex_index", np.arange(n * 4))
    me.polygons.add(n); me.polygons.foreach_set("loop_start", np.arange(n) * 4)
    if VECCHIO: me.polygons.foreach_set("loop_total", np.full(n, 4))
    me.update(calc_edges=True)
    c = np.repeat(C, 4, 0)
    col = me.vertex_colors.new(name="Col") if VECCHIO else me.color_attributes.new("Col", 'FLOAT_COLOR', 'CORNER'); col.data.foreach_set("color", np.clip(c[:, :4], 0, 1).astype(np.float32).ravel())
    for nm, uv in (("UVMap", c[:, 4:6]), ("UV1", np.stack([c[:, 6], np.zeros(len(c))], 1)), ("UV2", U.reshape(-1, 2))):
        me.uv_layers.new(name=nm).data.foreach_set("uv", uv.astype(np.float32).ravel())
    if not VECCHIO: me.shade_flat()
    o = bpy.data.objects.new(nome, me); bpy.context.scene.collection.objects.link(o)
    return o


def cubetti(path, livelli=4):
    nome = os.path.splitext(os.path.basename(path))[0]; nome = nome if nome.startswith("SM_") else "SM_" + nome; g = grana(nome[3:] if nome.startswith("SM_") else nome)
    T, A = leggi(path)
    P, Q, W = punti(T, A, g * 0.45)
    si, N = tondi(T, g) if TONDI else (np.zeros(len(T), bool), None)
    out = []
    for l in range(livelli):
        s = g * 2 ** l; liscio = l < 2 and si.any()
        if liscio and si.all(): F, U, C = np.zeros((0, 4, 3)), np.zeros((0, 4, 2)), np.zeros((0, 7))
        else: F, U, C = facce(*riempi(*(punti(T[~si], A[~si], g * 0.45) if liscio else (P, Q, W)), s), s, max(8, TAVOLOZZA - 7 * l))
        out.append(oggetto(nome + ("_L%d" % l if l else ""), F, U, C))
        if liscio: con_tondi(out[-1], T[si], A[si], N[si])
        print("CUBETTI %-22s grana %5.2f cm  %6d facce (%6d triangoli) + %d tondi" % (out[-1].name, s, len(F), len(F) * 2, si.sum() if liscio else 0), flush=True)
    return out


def materiale_prova():
    """Come nel gioco: il colore piu' lo spigolo di ogni cubetto."""
    import modelli_lib
    m = modelli_lib.preview_material().copy(); nt = m.node_tree
    bs = next(n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'); src = bs.inputs["Base Color"].links[0].from_socket
    uv = nt.nodes.new("ShaderNodeUVMap"); uv.uv_map = "UV2"
    fr = nt.nodes.new("ShaderNodeVectorMath"); fr.operation = 'FRACTION'; nt.links.new(uv.outputs[0], fr.inputs[0])
    sp = nt.nodes.new("ShaderNodeSeparateXYZ"); nt.links.new(fr.outputs[0], sp.inputs[0])
    d = []
    for k in range(2):
        a = nt.nodes.new("ShaderNodeMath"); a.operation = 'PINGPONG'; a.inputs[1].default_value = 0.5; nt.links.new(sp.outputs[k], a.inputs[0]); d.append(a)
    mi = nt.nodes.new("ShaderNodeMath"); mi.operation = 'MINIMUM'; nt.links.new(d[0].outputs[0], mi.inputs[0]); nt.links.new(d[1].outputs[0], mi.inputs[1])
    r = nt.nodes.new("ShaderNodeMapRange"); r.inputs[1].default_value = 0.0; r.inputs[2].default_value = 0.12; r.inputs[3].default_value = 0.55; r.inputs[4].default_value = 1.05
    nt.links.new(mi.outputs[0], r.inputs[0])
    mu = nt.nodes.new("ShaderNodeVectorMath"); mu.operation = 'SCALE'; nt.links.new(src, mu.inputs[0]); nt.links.new(r.outputs[0], mu.inputs[3])
    nt.links.new(mu.outputs[0], bs.inputs["Base Color"])
    return m


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    modo, lisci, fuori, scelti = a[0], a[1], os.path.abspath(a[2]), a[3:]
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    files = sorted(f for f in os.listdir(lisci) if f.lower().endswith((".fbx", ".eye")))
    if modo == "fbx":
        if VECCHIO: from incrociatori_blender import esporta as export_fbx
        else: from modelli_lib import export_fbx
        for f in files:
            n = f[:-4].replace("SM_", "", 1)
            if scelti and not any(n.startswith(x) for x in scelti): continue
            obs = cubetti(os.path.join(lisci, f)); export_fbx(obs, fuori)
            for o in obs: bpy.data.objects.remove(o)
        return
    # la foto: il soldato montato come nel gioco, coi pezzi a cubetti
    import soldati_blender as S, modelli_lib as ML
    mat = materiale_prova(); fatti = {}
    def ogg(k):
        if k not in fatti:
            o = cubetti(os.path.join(lisci, "SM_" + k + ".fbx"), 1)[0]; o.data.materials.append(mat); o.hide_render = True; fatti[k] = o
        return fatti[k]
    S.oggetto = ogg
    S.pulisci = lambda: None
    n = len(scelti)
    for i, t in enumerate(scelti): S.monta(t, 0, (i - (n - 1) / 2) * 170, passo=0.6 if t in ("R", "P") else 0.0, yaw=14)
    bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 0, 0))
    ML.photo(fuori, (0, 0, 100), 330 + 150 * n, yaw=16, pitch=7, size=(700 + 400 * n, 1100), lens=50)


if __name__ == "__main__":
    main()

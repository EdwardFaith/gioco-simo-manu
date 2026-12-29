# Gli incrociatori scelti (R il convoglio, O l'anfiteatro, V la muta) nelle due forme, in volo e a terra, e il passaggio dall'una all'altra.
#   blender -b --factory-startup --python navi.py -- <R|O|V> <foto nome,nome | film A|B> <cartella> [bozza]
# Misure vere: 1 = un blocco (50 cm). Ogni corpo che si muove e' un "corpo": i pezzi stanno nel suo spazio, posa_nave(t, variante) lo mette al posto.
import sys, os, math, random, json, contextlib
W = os.path.dirname(os.path.abspath(__file__))
_a = sys.argv[sys.argv.index("--") + 1:]; FZ, MODO, COSA, OUT = _a[:4]; BOZZA = len(_a) > 4
sys.argv = sys.argv[:sys.argv.index("--")] + ["--", FZ, "niente", OUT] + (["bozza"] if BOZZA or MODO == "film" else [])
_s = open(os.path.join(W, "idee.py"), encoding="utf-8").read(); exec(_s[:_s.index('exec(open(os.path.join(W, "idee_%s.py"')])
exec(open(os.path.join(W, "idee_%s.py" % FZ), encoding="utf-8").read())
FILM = MODO == "film"; bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
CORPI = {}; DENTRO = [None]; r_.seed(5)


def matr(T=(0, 0, 0), R=E3, s=(1, 1, 1)):
    M = FL @ (np.asarray(R, float) @ np.diag(V(*np.broadcast_to(s, 3)))) @ FL; T = V(*T) * V(.5, -.5, .5); return Matrix([list(M[i]) + [T[i]] for i in range(3)] + [[0, 0, 0, 1]])


@contextlib.contextmanager
def corpo(nome, padre=None):
    """I pezzi messi qui dentro si muovono insieme. padre: il corpo che lo porta."""
    if nome not in CORPI:
        o = bpy.data.objects.new("C_" + nome, None); bpy.context.scene.collection.objects.link(o); CORPI[nome] = o
        if padre: o.parent = CORPI[padre]
    DENTRO.append(CORPI[nome])
    try: yield
    finally: DENTRO.pop()


def muovi(nome, T=(0, 0, 0), R=E3, s=1.0):
    if nome in CORPI: CORPI[nome].matrix_basis = matr(T, R, s)


def posa(chiave, f, t=(0, 0, 0), R=E3, s=(1, 1, 1)):
    o = bpy.data.objects.new("i", mesh_di(chiave, f)); o.parent = DENTRO[-1]; o.matrix_basis = matr(t, R, s); bpy.context.scene.collection.objects.link(o); return o


def lampada(t, col, en, rag=3.0):
    l = bpy.data.lights.new("L", 'POINT'); l.energy = en; l.color = col; l.shadow_soft_size = rag; l.use_shadow = False; o = bpy.data.objects.new("L", l); o.parent = DENTRO[-1]; o.matrix_basis = matr(t); bpy.context.scene.collection.objects.link(o); return o


def leggera(chiave, f, lim):
    """Un modello intero in una maglia sola, alleggerita fino a lim triangoli."""
    dep = os.path.join(W, "deposito", "%s_%d.blend" % (chiave, lim))
    if chiave not in fatti and os.path.exists(dep):
        with bpy.data.libraries.load(dep) as (da, a_): a_.meshes = list(da.meshes)
        fatti[chiave] = a_.meshes[0]; fatti[chiave].use_fake_user = True
    if chiave not in fatti:
        q = f(); o = to_object(q, "m_" + chiave); o.data.materials.append(preview_material()); n = sum(len(x.vertices) - 2 for x in o.data.polygons)
        if n > lim: d = o.modifiers.new("d", 'DECIMATE'); d.ratio = lim / n; bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.object.modifier_apply(modifier="d")
        o.data.use_fake_user = True; fatti[chiave] = o.data; bpy.data.objects.remove(o); os.makedirs(os.path.dirname(dep), exist_ok=True); bpy.data.libraries.write(dep, {fatti[chiave]})
    return fatti[chiave]


_pezzi = {}
def casa(k, t, g=0.0, s=1.0, R=None):
    """Una casa intera come un oggetto solo (nel gioco sono i pezzi veri; qui sono centinaia e devono muoversi)."""
    def f():
        p = Pezzo()
        for n, R_, q, sc, m, v in CASE[k].L:
            if n not in _pezzi: _pezzi[n] = CATALOGO[n]()
            p.join(_pezzi[n], R=np.asarray(R_) @ np.diag(V(*sc)), t=q * 50)
        return p
    leggera("H_" + k, f, (260000 if k.endswith("P") else 110000) if not (BOZZA or FILM) else (70000 if k.endswith("P") else 22000)); o = bpy.data.objects.new("i", fatti["H_" + k]); o.parent = DENTRO[-1]; o.matrix_basis = matr(t, Rz(g) if R is None else R, s); bpy.context.scene.collection.objects.link(o); return o


# ------------------------------------------------------------------ il tempo
def griglia(p, m, P, N, sp, sh=None, buchi=None):
    """Una pelle con lo spessore: P e N [a, b, 3] in centimetri. buchi [a - 1, b - 1]: dove non c'e'."""
    na, nb = P.shape[:2]; vs = np.concatenate([P.reshape(-1, 3), (P - N * sp).reshape(-1, 3)]); I = np.arange(na * nb).reshape(na, nb); J = I + na * nb; f = np.stack([I[:-1, :-1], I[:-1, 1:], I[1:, 1:], I[1:, :-1]], -1); g = np.stack([J[:-1, :-1], J[1:, :-1], J[1:, 1:], J[:-1, 1:]], -1); f, g = (x.reshape(-1, 4) if buchi is None else x[~buchi] for x in (f, g)); B1 = []
    for a, b, inv in ((I[:, 0], J[:, 0], 0), (I[:, -1], J[:, -1], 1), (I[0], J[0], 1), (I[-1], J[-1], 0)): q = np.stack([a[:-1], a[1:], b[1:], b[:-1]], -1); B1.append(q[:, ::-1] if inv else q)
    p.add(vs, [tuple(x) for x in np.concatenate([f, g] + B1).tolist()], m, None if sh is None else np.concatenate([sh.reshape(-1), sh.reshape(-1) * .6]))


def fase(t, a, b): u = max(0.0, min(1.0, (t - a) / (b - a))); return u * u * (3 - 2 * u)
def cade(t, a, b): u = max(0.0, min(1.0, (t - a) / (b - a))); return u * u if u < 1 else 1.0      # accelera fino al colpo
def scatto(t, a, b): u = max(0.0, min(1.0, (t - a) / (b - a))); return 1 - (1 - u) ** 3 * math.cos(u * 5.5)      # arriva, passa oltre e torna: il peso
def mix(a, b, u): return V(*a) * (1 - u) + V(*b) * u
def giraR(A, B_, u):
    """Da un verso all'altro per la via piu' corta."""
    a, b = Matrix(np.asarray(A).tolist()).to_quaternion(), Matrix(np.asarray(B_).tolist()).to_quaternion(); return np.array(a.slerp(b, u).to_matrix())


# ------------------------------------------------------------------ fumo e polvere: batuffoli morbidi
def _fumo_mat(nome, col, luce=0.0):
    m = bpy.data.materials.new(nome); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); out = nt.nodes.new("ShaderNodeOutputMaterial"); mx = nt.nodes.new("ShaderNodeMixShader"); tr = nt.nodes.new("ShaderNodeBsdfTransparent"); d = nt.nodes.new("ShaderNodeEmission" if luce else "ShaderNodeBsdfDiffuse"); d.inputs[0].default_value = (*col, 1)
    if luce: d.inputs[1].default_value = luce
    lw = nt.nodes.new("ShaderNodeLayerWeight"); lw.inputs[0].default_value = .5; inv = nt.nodes.new("ShaderNodeMath"); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1; po = nt.nodes.new("ShaderNodeMath"); po.operation = 'POWER'; po.inputs[1].default_value = 3.0; tx = nt.nodes.new("ShaderNodeTexNoise"); tx.inputs["Scale"].default_value = 2.4; tx.inputs["Detail"].default_value = 5; tc = nt.nodes.new("ShaderNodeTexCoord"); mu = nt.nodes.new("ShaderNodeMath"); mu.operation = 'MULTIPLY'; m2 = nt.nodes.new("ShaderNodeMath"); m2.operation = 'MULTIPLY'; m2.use_clamp = True; oi = nt.nodes.new("ShaderNodeObjectInfo"); m3 = nt.nodes.new("ShaderNodeMath"); m3.operation = 'MULTIPLY'; m3.inputs[1].default_value = 1.7
    L = nt.links.new; L(lw.outputs[1], inv.inputs[1]); L(inv.outputs[0], po.inputs[0]); L(tc.outputs["Object"], tx.inputs["Vector"]); L(tx.outputs[0], m3.inputs[0]); L(po.outputs[0], mu.inputs[0]); L(m3.outputs[0], mu.inputs[1]); L(mu.outputs[0], m2.inputs[0]); L(oi.outputs["Alpha"], m2.inputs[1]); L(m2.outputs[0], mx.inputs[0]); L(tr.outputs[0], mx.inputs[1]); L(d.outputs[0], mx.inputs[2]); L(mx.outputs[0], out.inputs[0])
    m.blend_method = 'BLEND'; m.shadow_method = 'NONE'; m.show_transparent_back = False; return m


SBUFFI = []
def sbuffo(tipo, t, r, a=.6, corpo_=None):
    """Un batuffolo: tipo = nome del materiale. Torna l'oggetto, che si puo' spostare."""
    k = "sbuffo_" + tipo
    if k not in fatti:
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1); o = bpy.context.object; me = o.data; [setattr(f, "use_smooth", True) for f in me.polygons]
        for v in me.vertices: v.co *= 1 + .16 * float(rum(np.array(v.co) * 1.9, 1.0, 3)) + .07 * float(rum(np.array(v.co) * 4.5, 1.0, 5))
        me.materials.append(_fumo_mat(k, *{"polvere": ((.115, .098, .080),), "fumo": ((.030, .029, .029),), "vapore": ((.42, .40, .37),), "fuoco": ((1.0, .30, .06), 2.6), "anima": ((1.0, .84, .58), 1.6), "acido": ((.32, .85, .10), 1.4), "spore": ((.10, .15, .05),)}[tipo])); me.use_fake_user = True; bpy.data.objects.remove(o); fatti[k] = me
    o = bpy.data.objects.new("s", fatti[k]); o.parent = CORPI[corpo_] if corpo_ else None; bpy.context.scene.collection.objects.link(o); o.matrix_basis = matr(t, Rz(r_.uniform(0, 360)), r); o.color = (1, 1, 1, a * 1.7); SBUFFI.append(o); return o


def cambia(o, t, r, a): o.matrix_basis = matr(t, E3, max(r, .01)); o.color = (1, 1, 1, max(0.0, a * 1.7)); o.hide_render = a <= .004


class Polvere:
    """La nuvola che si alza quando qualcosa di enorme tocca terra: al tempo t0, larga R."""
    def __init__(self, t0, c, R, n=26, dura=.30, tipo="polvere", alta=.35, seme=1):
        q = random.Random(seme); n = int(n * 2.4); self.t0, self.c, self.R, self.dura, self.alta = t0, V(*c), R, dura, alta; self.forza = {"anima": .09, "vapore": .15}.get(tipo, .30); self.L = [(sbuffo(tipo, c, 1, 0), (i + q.uniform(-.4, .4)) * 2 * PI / n, q.uniform(.62, 1.30), q.uniform(.15, 1.2) ** 1.5, q.uniform(.6, 1.35)) for i in range(n)]
    def al(self, t):
        u = (t - self.t0) / self.dura
        for o, a, k, h, g in self.L:
            if u <= 0 or u > 1.6: cambia(o, self.c, 1, 0); continue
            e = 1 - math.exp(-3.2 * u); d = self.R * (.60 + .62 * e * k); cambia(o, self.c + V(math.cos(a) * d, math.sin(a) * d, self.R * self.alta * e * h * .34 + 2), min(74, self.R * (.05 + .17 * e)) * g, self.forza * min(1, u * 12) * max(0, 1 - u / 1.5) ** 1.1)


# ------------------------------------------------------------------ la scena
def nebbia_dentro(col, da, lungo_):
    """La foschia dentro i materiali, cosi' ce l'hanno anche le cose trasparenti (ali, fumo), e nel cielo solo per chi guarda."""
    g = bpy.data.node_groups.get("Foschia")
    if not g:
        g = bpy.data.node_groups.new("Foschia", "ShaderNodeTree"); g.inputs.new("NodeSocketShader", "S"); g.outputs.new("NodeSocketShader", "S"); N = g.nodes.new; i, o = N("NodeGroupInput"), N("NodeGroupOutput"); cd = N("ShaderNodeCameraData"); mr = N("ShaderNodeMapRange"); mr.name = "Tratto"; em = N("ShaderNodeEmission"); em.name = "Colore"; mx = N("ShaderNodeMixShader"); L = g.links.new; mr.clamp = True; mr.inputs[4].default_value = .86
        L(cd.outputs["View Distance"], mr.inputs[0]); L(mr.outputs[0], mx.inputs[0]); L(i.outputs[0], mx.inputs[1]); L(em.outputs[0], mx.inputs[2]); L(mx.outputs[0], o.inputs[0])
        ct = bpy.context.scene.node_tree; m = next(n for n in ct.nodes if n.type == 'MIX_RGB'); [ct.links.remove(l) for l in list(m.inputs[0].links)]; m.inputs[0].default_value = 0
        nt = bpy.context.scene.world.node_tree; bg = nt.nodes["Background"]; mm = nt.nodes.new("ShaderNodeMixRGB"); mm.name = "Orizzonte"; lp = nt.nodes.new("ShaderNodeLightPath"); k = nt.nodes.new("ShaderNodeMath"); k.operation = 'MULTIPLY'; k.inputs[1].default_value = .80; nt.links.new(lp.outputs["Is Camera Ray"], k.inputs[0]); nt.links.new(k.outputs[0], mm.inputs[0]); nt.links.new(bg.inputs[0].links[0].from_socket, mm.inputs[1]); nt.links.new(mm.outputs[0], bg.inputs[0])
    g.nodes["Tratto"].inputs[1].default_value = da * .5; g.nodes["Tratto"].inputs[2].default_value = (da + lungo_) * .5; g.nodes["Colore"].inputs[0].default_value = (*col, 1); bpy.context.scene.world.node_tree.nodes["Orizzonte"].inputs[2].default_value = (*[c / 1.15 for c in col], 1)
    for m in bpy.data.materials:
        if not m.use_nodes or m.get("foschia"): continue
        nt = m.node_tree; out = next((n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'), None)
        if out is None or not out.inputs[0].links: continue
        dst = out.inputs[0]; src = dst.links[0].from_node
        if src.type == 'MIX_SHADER' and src.inputs[1].links and src.inputs[1].links[0].from_node.type == 'BSDF_TRANSPARENT': dst = src.inputs[2]
        gn = nt.nodes.new("ShaderNodeGroup"); gn.node_tree = g; so = dst.links[0].from_socket; nt.links.new(so, gn.inputs[0]); nt.links.new(gn.outputs[0], dst); m["foschia"] = 1


MONDO = []
def mondo(piatto=300, rag=2600, n=260, rmin=420, seme=3, libero=None):
    """La terra e la citta' morta, a misura vera. libero(x, y): dove non ci vuole niente."""
    [bpy.data.objects.remove(o) for o in MONDO + SBUFFI]; MONDO.clear(); SBUFFI.clear(); gia = set(bpy.data.objects.keys())
    nn = 190; g = np.linspace(-1, 1, nn); g = np.sign(g) * np.abs(g) ** 1.7 * rag * 1.6; X, Y = np.meshgrid(g, g, indexing='ij'); d = np.hypot(X, Y); P = np.stack([X, Y, X * 0], -1); Z = (rum(P, .006, 2) * 11 + rum(P, .022, 3) * 4 + rum(P, .08, 4) * 1.8 + np.abs(rum(P, .045, 6)) * 4.5) * np.clip((d - piatto * .6) / piatto, .07, 1.6) - 1.0
    p = Pezzo(); I = np.arange(nn * nn).reshape(nn, nn); p.add(np.stack([X, Y, Z], -1).reshape(-1, 3) * 50, [(I[i, j], I[i + 1, j], I[i + 1, j + 1], I[i, j + 1]) for i in range(nn - 1) for j in range(nn - 1)], TERRA, np.clip(.8 + rum(P.reshape(-1, 3), .025, 9) * .7 + rum(P.reshape(-1, 3), .1, 3) * .5, .25, 1.8)); o = to_object(p, "terra"); o.data.materials.append(preview_material()); r = random.Random(seme)
    def torre(k):
        def f(p):
            q = random.Random(k); a, b, h = q.uniform(30, 58), q.uniform(28, 50), q.uniform(60, 260); m = Mat((.045, .045, .05), .8, 0, edge=None, var=.4); m2 = Mat((.034, .034, .038), .8, 0, edge=None, var=.4); lv = int(h / 8)
            for w, (sx, sy) in enumerate(((a, b), (a * .82, b * .82))[:1 + (k % 3 == 0)]): z0 = 0 if w == 0 else h * .72; h_ = h * (.72 if k % 3 == 0 else 1) if w == 0 else h * .28; box(p, m, (0, 0, (z0 + h_ / 2) * 50), (sx * 50, sy * 50, h_ * 50), bev=6)
            for j in range(lv):
                box(p, m2, (0, 0, (j * 8 + 1) * 50), (a * 50 + 40, b * 50 + 40, 50), bev=2) if j * 8 < h * (.70 if k % 3 == 0 else 1) else None
                for u in range(int(a / 5)):
                    if q.random() < .10 and j * 8 < h * .66: box(p, Mat((.75, .45, .20) if q.random() < .65 else (.25, .45, .75), .4, 0, glow=.35, var=0), ((u - int(a / 5) / 2 + .5) * 250, b * 25 * (1 if q.random() < .5 else -1), (j * 8 + 5) * 50), (110, 8, 120), bev=1)
                    if q.random() < .10 and j * 8 < h * .66 and abs(u - a / 10) * 5 < b / 2: box(p, Mat((.75, .45, .20), .4, 0, glow=.3, var=0), (a * 25 * (1 if q.random() < .5 else -1), (u - int(a / 5) / 2 + .5) * 210, (j * 8 + 5) * 50), (8, 110, 120), bev=1)
            for j in range(9): x, y = q.uniform(-a, a) * 20, q.uniform(-b, b) * 20; box(p, m, (x, y, h * (50 if k % 3 else 36)), (q.uniform(200, 900), q.uniform(200, 800), q.uniform(200, 1500)), R=Rz(q.uniform(-20, 20)) @ Ry(q.uniform(-16, 16)), bev=4)
        return lambda: P3(f)
    for i in range(n):
        for _ in range(20):
            a = r.uniform(0, 6.283); d = rmin + (rag - rmin) * r.random() ** .75; x, y = math.cos(a) * d, math.sin(a) * d
            if libero is None or libero(x, y): break
        else: continue
        posa("tor%d" % (i % 16), torre(i % 16), (x, y, -6), Rz(r.choice((0, 90)) + r.uniform(-5, 5)), (1, 1, r.uniform(.45, 1.15)))
    MONDO.extend(o for o in bpy.data.objects if o.name not in gia)


def ripresa(occhio, guarda, lens=30, sole_az=60, nebbia=(500, 3600), esp=.55, sole=((.95, .84, .74), 3.0, 32), cielo=((.040, .047, .062), (.085, .086, .094)), prima=[True]):
    """La macchina da presa: occhio e bersaglio in blocchi. sole_az: di quanto la luce sta di lato."""
    sc = bpy.context.scene; L, pos = V(*guarda) * V(.5, -.5, .5), V(*occhio) * V(.5, -.5, .5); yaw = math.degrees(math.atan2(-(pos - L)[1], (pos - L)[0]))
    if prima[0]:
        prima[0] = False; sc.render.filepath = os.path.join(OUT, "x.png"); vero = bpy.ops.render.render; g = globals(); nome = "_prova"
        # la prima volta si costruiscono cielo, nebbia, luci e compositore con la scena degli esempi, senza scattare
        s = _s[_s.index("def scena("):_s.index("def lampada(")].replace("bpy.ops.render.render(write_still=True); print(\"FATTO\", nome, len(bpy.data.objects), flush=True)", "pass"); exec(s, g); d = np.linalg.norm(pos - L) * 2; g["scena"](nome, guarda, d, yaw, 10, lens, sole=(*sole, 250), cielo=cielo, nebbia=nebbia, size=(1600, 900))
        g["CAM"] = sc.camera; g["SOLI"] = [o for o in bpy.data.objects if o.name.startswith("Sole")]; ev = sc.eevee; ev.shadow_cascade_size = '4096'; [setattr(o.data, "shadow_cascade_max_distance", 1500) for o in SOLI]; ev.gtao_distance = 5; ev.use_ssr = not FILM; ev.taa_render_samples = 10 if FILM else (14 if BOZZA else 48)
        if FILM: sc.render.resolution_x, sc.render.resolution_y, sc.render.resolution_percentage = 854, 480, 100; ev.shadow_cascade_size = '2048'
    CAM.data.lens = lens; CAM.data.clip_end = 9000; CAM.data.clip_start = .3; CAM.location = pos; CAM.rotation_euler = Vector(L - pos).to_track_quat('-Z', 'Y').to_euler(); sc.view_settings.exposure = esp; w = sc.world; w.mist_settings.start, w.mist_settings.depth = nebbia[0] * .5, nebbia[1] * .5
    nebbia_dentro(cielo[1], *nebbia)
    for o, el, az in zip(SOLI, (sole[2], 40), (yaw + sole_az, yaw + sole_az + 143)): o.rotation_euler = Vector((-math.cos(math.radians(az)) * math.cos(math.radians(el)), math.sin(math.radians(az)) * math.cos(math.radians(el)), -math.sin(math.radians(el)))).to_track_quat('-Z', 'Y').to_euler()


def sgombra(occhio, guarda, raggio, largo=44.0):
    """Per mondo(libero=): niente rovine fra la macchina da presa e la nave, ne' troppo vicine alla nave o alla macchina."""
    o, g = V(*occhio)[:2], V(*guarda)[:2]; D = np.linalg.norm(g - o); e = (g - o) / D
    def f(x, y):
        d = V(x, y, 0)[:2] - o; l = d @ e; return math.hypot(x, y) > raggio and np.linalg.norm(d) > 170 and not (0 < l < D * .95 and abs(d[0] * e[1] - d[1] * e[0]) < l * math.tan(math.radians(largo)) + 40)
    return f


def macchina(t, chiavi, colpi=(), **k):
    """La macchina da presa dei filmati: passa morbida per le chiavi (tempo, occhio, bersaglio, lente) e trema ai colpi (tempo, forza)."""
    T = np.array([c[0] for c in chiavi]); D = np.array([[*c[1], *c[2], c[3]] for c in chiavi], float); m = np.gradient(D, T, axis=0); j = max(0, min(len(T) - 2, int(np.searchsorted(T, t, side="right")) - 1)); h = T[j + 1] - T[j]; u = min(1, max(0, (t - T[j]) / h)); v = (2 * u ** 3 - 3 * u * u + 1) * D[j] + (u ** 3 - 2 * u * u + u) * h * m[j] + (3 * u * u - 2 * u ** 3) * D[j + 1] + (u ** 3 - u * u) * h * m[j + 1]
    s = V(0, 0, 0)
    for t0, f in colpi:
        if t >= t0: e = f * math.exp(-(t - t0) * 24); s = s + V(math.sin(t * 610) * e * .5, math.sin(t * 730 + 1) * e * .6, math.cos(t * 560) * e)
    ripresa(tuple(v[:3] + s), tuple(v[3:6] + s * .6), float(v[6]), k.pop("sole_az", 62), k.pop("nebbia", (800, 3900)), **k)


def scatta(nome):
    sc = bpy.context.scene; sc.render.filepath = os.path.join(OUT, nome + ".png"); bpy.context.view_layer.update(); bpy.ops.render.render(write_still=True); print("FATTO", nome, len(bpy.data.objects), flush=True)


exec(open(os.path.join(W, "navi_%s.py" % FZ), encoding="utf-8").read())
if FILM: exec(open(os.path.join(W, "film_%s.py" % FZ), encoding="utf-8").read())
os.makedirs(OUT, exist_ok=True); import time; t0 = time.time(); (costruisci_dentro if MODO == "dentro" else costruisci)(); print("COSTRUITA", len(bpy.data.objects), round(time.time() - t0), "s", flush=True)
if MODO in ("foto", "dentro"):
    for q in COSA.split(","): FOTO[q](); scatta("%s_%s" % (FZ, q))
else:
    var, *resto = COSA.split(":"); N = int(resto[0]) if resto else 84; quali = [int(x) for x in resto[1].split("+")] if len(resto) > 1 else range(N); film_prepara(var)
    for i in quali: film(var, i / (N - 1)); scatta("%s_%s_%03d" % (FZ, var, i))

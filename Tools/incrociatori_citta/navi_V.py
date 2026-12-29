# FNORD: LA MUTA. In volo uno scarabeo lungo 330 metri, col guscio chiuso, quattro ali di membrana e le zampe raccolte. A terra il guscio si spacca
# lungo la schiena, anello per anello, e ne cresce fuori la citta' di coni. Misure vere (1 = 50 cm).
LS, WS, HS = 660.0, 124.0, 132.0; NG = 13; ZC = 84.0      # lunghezza, mezza larghezza, altezza del guscio, quanti anelli, quota dell'asse a terra
def lungo(a, b):
    """La rotazione che porta l'asse z lungo a -> b."""
    z = unit(V(*b) - V(*a)); x = unit(np.cross(V(0, 1, 0) if abs(z[1]) < .9 else V(1, 0, 0), z)); return np.stack([x, np.cross(z, x), z], 1)
RG = lambda u: max(.12, math.sin(max(.02, min(.98, u)) * PI) ** .5)
CRISM = Mat((.060, .105, .024), .30, 0, edge=(.17, .27, .07), glow=.055, var=.65)
_c = open(os.path.join(W, "idee_V.py"), encoding="utf-8").read(); _c = _c[_c.index("def crisalide("):]; exec(_c[:_c.index("\n\n")].replace("MEMB", "CRISM"))
VERDEN = Mat((.020, .026, .016), .16, .35, edge=(.10, .125, .055), var=.55); TERRAF = Mat((.062, .045, .031), .88, 0, edge=(.15, .10, .065), var=.6); UNGHIA = Mat((.060, .046, .030), .22, .15, edge=(.24, .19, .12), var=.4); PELLEV = Mat((.085, .040, .030), .30, 0, edge=(.18, .10, .07), var=.5)


def guscio(i):
    """L'anello i del guscio, meta' destra (y > 0): dal fianco (-38 gradi) alla schiena (90)."""
    def f(p):
        q = random.Random(40 + i); u0, u1 = i / NG, min(1.0, (i + 1.22) / NG); nu, na = 34, 190; us = np.linspace(u0, u1, nu); A = np.radians(np.linspace(-40, 89.4, na)); k = np.linspace(0, 1, nu); r = np.array([RG(u) for u in us]); X = (us - .5) * LS
        AA, KK = np.meshgrid(A, k, indexing='ij'); RR = r[None] * np.ones((na, 1)); c, s = np.cos(AA), np.sin(AA); P0 = np.stack([np.broadcast_to(X[None], AA.shape), c * RR * WS, s * RR * HS], -1); N = np.stack([np.zeros_like(AA) - .15, c / WS * HS, s], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True)
        cre = 7.5 * np.sin(KK * PI * .62) + 2.2 * np.exp(-((KK - .06) / .05) ** 2) + 1.7 * np.abs(np.sin(AA * 15 + .8 * np.sin(KK * 5))) ** 6 * np.sin(KK * PI) ** .5 + 5.0 * np.exp(-((AA - 1.47) / .10) ** 2) * np.sin(KK * PI) + rum(P0, .055, i) * 1.7 + rum(P0, .17, i + 3) * .8 + rum(P0, .5, i + 7) * .28 + .5 * np.sin(KK * 46) * np.exp(-((KK - .86) / .14) ** 2)
        P = (P0 + N * (cre[..., None] + 1.0)) * 50; sh = np.clip(.82 + .30 * rum(P0, .05, i + 11) + .10 * cre / 6 + .18 * np.exp(-((KK - .97) / .05) ** 2), .4, 1.5); griglia(p, (CHIT, VERDEN, CHIT2)[(0, 1, 2, 1)[i % 4]], P, N, 210, sh)
        at = lambda a, kk, h=0.0: (lambda u, a: (V((u - .5) * LS, math.cos(a) * RG(u) * WS, math.sin(a) * RG(u) * HS) + unit(V(-.15, math.cos(a) / WS * HS, math.sin(a))) * (h + 7.5 * math.sin(kk * PI * .62) + 1)) * 50)(u0 + (u1 - u0) * kk, math.radians(a)); nor = lambda a: unit(V(-.15, math.cos(math.radians(a)) / WS * HS, math.sin(math.radians(a))))
        # la fessura accesa sotto il bordo, i pori accesi a grappoli: si vede che dentro ci abitano
        loft(p, MEMB, [at(a, .985, -4.2) for a in np.linspace(-39, 88, 60)], [(52, 34)] * 60, (1, 0, 0), 8)
        for g in range(7):
            a0, k0 = q.uniform(-30, 74), q.uniform(.24, .78)
            for _ in range(q.randrange(6, 14)):
                a, kk = a0 + q.gauss(0, 5.5), min(.9, max(.1, k0 + q.gauss(0, .10))); d = q.uniform(26, 78); M = lungo((0, 0, 0), tuple(nor(a))); tornio(p, UNGHIA, [(d * .82, -30), (d * 1.45, -30), (d * 1.25, 16), (d * .95, 30), (d * .78, 14)], at(a, kk, .3), 16, R=M, smusso=4); ball(p, MEMB if q.random() < .75 else ACIDO, at(a, kk, .1), (d * .85, d * .85, d * .5), R=M, seg=12, ring=7)
        for a in np.arange(-26, 84, 12.5):      # le spine, curve all'indietro
            o, n = at(a, .80, -1), nor(a); l = q.uniform(480, 980) * (1.25 if a > 60 else 1); loft(p, OSSO if q.random() < .35 else UNGHIA, [o, o + n * l * .30 + V(-l * .05, 0, 0), o + n * l * .68 + V(-l * .30, 0, 0), o + n * l * .92 + V(-l * .78, 0, 0)], [l * .15, l * .105, l * .055, 4], (1, 0, 0), 14); tornio(p, PELLEV, [(l * .12, -20), (l * .24, -20), (l * .19, 36), (l * .13, 60)], o + n * 40, 18, R=lungo((0, 0, 0), tuple(n)), smusso=4)
        # dentro: le costole e le membrane
        for kk in (.22, .62): loft(p, OSSO, [at(a, kk, -9.5) for a in np.linspace(-38, 86, 36)], [(120, 90)] * 36, (1, 0, 0), 12, disp=lambda t_, th: 1 + .10 * np.sin(t_ * 60)); [tube(p, PELLEV, [at(a, kk, -9), at(a + 5, kk + .1, -12), at(a + 2, kk + .22, -9)], 34, 20, seg=8) for a in np.arange(-30, 80, 14)]
        [ball(p, ACIDO, at(a, .42, -9.5), (70, 70, 44), seg=12, ring=7) for a in np.arange(-24, 80, 21)]
        # il labbro della schiena: dove si spacca
        loft(p, PELLEV, [at(88.6, kk, -3) for kk in np.linspace(.01, .99, 24)], [(150, 60)] * 24, (0, 1, 0), 12, disp=lambda t_, th: 1 + .10 * np.sin(t_ * 40 + th * 3)); loft(p, ACIDO, [at(89.2, kk, -1.2) for kk in np.linspace(.01, .99, 24)], [(60, 20)] * 24, (0, 1, 0), 8)
    return lambda: P3(f)


def pancia(p):
    """Il ventre: piastre morbide che si accavallano; in volo chiude sotto."""
    q = random.Random(7)
    for i in range(16):
        u0, u1 = .02 + i * .06, min(.985, .02 + (i + 1.25) * .06); us = np.linspace(u0, u1, 16); k = np.linspace(0, 1, 16); A = np.radians(np.linspace(180, 360, 120)); r = np.array([RG(u) for u in us]); AA, KK = np.meshgrid(A, k, indexing='ij'); P0 = np.stack([np.broadcast_to(((us - .5) * LS)[None], AA.shape), np.cos(AA) * r[None] * 101, -78 * r[None] ** .8 * 1.0 + np.sin(AA) * r[None] * 52], -1); N = np.stack([AA * 0, np.cos(AA) * .5, np.sin(AA)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); cre = 5 * np.sin(KK * PI * .6) + rum(P0, .06, i) * 2 + 1.2 * np.abs(np.cos(AA * 9)) ** 4
        griglia(p, (UNGHIA, PELLEV)[i % 2], (P0 + N * cre[..., None]) * 50, N, 150, np.clip(.8 + .4 * rum(P0, .05, i), .4, 1.4)); [ball(p, MEMB, V((us[8] - .5) * LS, y * r[8], -78 * r[8] ** .8 - 52 * r[8] * math.sqrt(max(0, 1 - (y / 101) ** 2)) - 3) * 50, (110, 160, 70), seg=16, ring=9) for y in (-46, -16, 16, 46)]


def segmento(l, r, tipo):
    """Un pezzo di zampa lungo l blocchi verso +x: piastra sopra, carne sotto, spine e file di pori accesi."""
    def f(p):
        q = random.Random(tipo + 3); L, R = l * 50, r * 50; pr = ((0, .52), (.05, .86), (.16, 1.08), (.45, .92), (.80, .74), (.95, .82), (1, .5)); ts = np.linspace(0, 1, 40); rr = np.interp(ts, *zip(*pr)); loft(p, (CHIT, VERDEN, UNGHIA)[tipo], [V(t * L, 0, L * .05 * math.sin(t * PI)) for t in ts], [(R * a, R * a * .80) for a in rr], (0, 0, 1), 44, exp=2.5, disp=lambda t, th: 1 + .045 * np.cos(th * 9) + .05 * np.exp(-(np.angle(np.exp(1j * th)) / .22) ** 2) + .018 * np.sin(t * 90))
        ball(p, PELLEV, (0, 0, 0), R * .95, seg=36, ring=22, disp=lambda q_: 1 + .05 * math.sin(q_[0] * 24)); tornio(p, UNGHIA, [(R * .84, -R * .16), (R * 1.06, -R * .16), (R * 1.10, R * .10), (R * .88, R * .2)], (R * .5, 0, 0), 36, R=AX, smusso=8); tornio(p, MEMB, [(R * .90, -24), (R * .99, -24), (R * .99, 24), (R * .90, 24)], (R * .30, 0, 0), 32, R=AX)
        n = int(l / 7)
        for k in range(n): t = .12 + .80 * k / n; a = float(np.interp(t, *zip(*pr))) * R; o = V(t * L, 0, L * .05 * math.sin(t * PI) + a * .95); h = q.uniform(.45, .85) * R; loft(p, OSSO if k % 3 == 0 else UNGHIA, [o - V(0, 0, 30), o + V(h * .25, 0, h * .6), o + V(h * .9, 0, h)], [R * .15, R * .09, 3], (0, 1, 0), 10); [ball(p, MEMB, V(t * L, e * a * .79, L * .05 * math.sin(t * PI) + a * .12), (R * .085, R * .05, R * .085), seg=10, ring=6) for e in SY]; [cyl(p, UNGHIA, V(t * L, e * a * .5, -a * .5), V(t * L + 60, e * a * 1.15, -a * 1.05), R * .02, 2, seg=5) for e in SY]
        if tipo == 2: [loft(p, UNGHIA, [V(L * .97, 0, 0), V(L * 1.02, math.sin(g) * R * 1.4, math.cos(g) * R * 1.1), V(L * 1.10, math.sin(g) * R * 2.5, math.cos(g) * R * 1.7), V(L * 1.26, math.sin(g) * R * 2.9, math.cos(g) * R * 1.9)], [R * .5, R * .36, R * .22, 5], (1, 0, 0), 14) for g in np.linspace(0, 2 * PI, 6)[:-1]]
    return lambda: P3(f)


def testa_v(p):
    """La testa, che a terra e' la porta grande: la corazza, gli occhi a grappolo, le antenne. Guarda +x; la gola e' aperta."""
    na, nb = 150, 60; A = np.linspace(0, 2 * PI, na); k = np.linspace(0, 1, nb); AA, KK = np.meshgrid(A, k, indexing='ij'); r = np.interp(KK, (0, .25, .6, .86, 1), (1.0, 1.10, .98, .80, .66)); P0 = np.stack([KK * 92, np.cos(AA) * r * 62, np.sin(AA) * r * 50 * np.where(np.sin(AA) < 0, .62, 1)], -1); N = np.stack([KK * .5, np.cos(AA), np.sin(AA)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True); cre = rum(P0, .05, 3) * 2.6 + rum(P0, .16, 5) * 1.0 + 3 * np.abs(np.sin(KK * PI * 3)) ** 5 + 6 * np.exp(-((np.angle(np.exp(1j * (AA - PI / 2)))) / .16) ** 2) * np.sin(KK * PI)
    griglia(p, VERDEN, (P0 + N * cre[..., None])[::-1] * 50, N[::-1], 260, np.clip(.8 + .35 * rum(P0, .06, 9), .4, 1.4)[::-1]); q = random.Random(2)
    for e in SY:
        ball(p, NERO, V(62, e * 50, 27) * 50, (900, 560, 700), seg=40, ring=24)
        for i in range(46): a, b = q.uniform(-1.3, 1.3), q.uniform(-1.0, 1.2); n = V(math.sin(a) * math.cos(b), e * math.cos(a) * math.cos(b), math.sin(b)); ball(p, ACIDO if q.random() < .7 else MEMB, V(62, e * 50, 27) * 50 + n * V(890, 552, 690), (100, 70, 90), seg=12, ring=7)
        [ball(p, ACIDO, V(x, e * y, z) * 50, d, seg=16, ring=10) for x, y, z, d in ((84, 24, 38, 150), (88, 13, 41, 110))]; tube(p, UNGHIA, [V(70, e * 26, 46) * 50, V(104, e * 44, 88) * 50, V(160, e * 78, 104) * 50, V(226, e * 120, 88) * 50], 130, 14, seg=12, ridges=26, depth=.18); [loft(p, OSSO, [V(x, e * y, z) * 50, V(x + 10, e * (y + 4), z + 20) * 50, V(x - 6, e * (y + 7), z + 44) * 50], [170, 100, 6], (1, 0, 0), 14) for x, y, z in ((30, 34, 42), (12, 44, 34))]
    tornio(p, PELLEV, [(1500, -200), (2100, -200), (2250, 60), (2050, 240), (1560, 200)], V(90, 0, 4) * 50, 80, R=AX @ np.diag([.80, 1, 1]), smusso=30, onda=lambda a: 1 + .04 * math.cos(a * 13)); [loft(p, OSSO, [V(94, math.cos(a) * 37, 4 + math.sin(a) * 30) * 50, V(103, math.cos(a) * 34, 4 + math.sin(a) * 27) * 50, V(109, math.cos(a) * 27, 4 + math.sin(a) * 20) * 50], [150, 100, 6], (1, 0, 0), 12) for a in np.linspace(0, 2 * PI, 19)[:-1]]; ball(p, CARNE, V(30, 0, 0) * 50, (900, 1700, 1400), seg=30, ring=18); ball(p, ACIDO, V(50, 0, 2) * 50, (260, 620, 480), seg=24, ring=14); [loft(p, CARNE, [V(x, math.cos(a) * 33, 4 + math.sin(a) * 26) * 50 for a in np.linspace(0, 2 * PI, 30)], [(120, 110)] * 30, (1, 0, 0), 10) for x in (48, 60, 72, 84)]


def mandibola(p):
    P = [V(0, 0, 0), V(34, 16, 0), V(72, 14, -4), V(104, -8, -8)]; loft(p, VERDEN, [x * 50 for x in spline_(P, 24)], [(600 * (1 - .9 * t ** 1.6), 480 * (1 - .9 * t ** 1.6)) for t in np.linspace(0, 1, 24)], (0, 0, 1), 30, exp=2.5, disp=lambda t, th: 1 + .04 * np.cos(th * 8)); [loft(p, OSSO, [V(x, y, z) * 50, V(x + 3, y - 14, z) * 50, V(x + 9, y - 24, z) * 50], [190 - k * 20, 100, 5], (0, 0, 1), 12) for k, (x, y, z) in enumerate(((34, 8, 0), (52, 9, -2), (70, 6, -4), (86, 0, -6)))]; ball(p, PELLEV, (0, 0, 0), 640, seg=30, ring=18); [ball(p, MEMB, V(20 + 14 * k, 23 - k, 4) * 50, (90, 50, 60), seg=12, ring=7) for k in range(4)]
def spline_(P, n): t = np.linspace(0, len(P) - 1, n); k = np.arange(len(P)); D = np.array(P, float); m = np.gradient(D, axis=0); out = []; [out.append((lambda i, u: (2 * u ** 3 - 3 * u * u + 1) * D[i] + (u ** 3 - 2 * u * u + u) * m[i] + (-2 * u ** 3 + 3 * u * u) * D[i + 1] + (u ** 3 - u * u) * m[i + 1])(min(int(x), len(P) - 2), x - min(int(x), len(P) - 2))) for x in t]; return out


def coda_v(p):
    """Gli ugelli dietro: tre stigmi che soffiano acido."""
    for y, z, r in ((0, 26, 15), (-24, -6, 12), (24, -6, 12)): c = V(-6, y, z) * 50; tornio(p, PELLEV, [(r * 38, 500), (r * 50, 500), (r * 58, 100), (r * 52, -260), (r * 40, -360), (r * 34, -100)], c, 48, R=AX, smusso=20, onda=lambda a: 1 + .05 * math.cos(a * 11)); tornio(p, ACIDO, [(.1, -60), (r * 37, -60), (r * 37, -30), (.1, 40)], c, 32, R=AX); [loft(p, UNGHIA, [c + V(260, math.cos(a) * r * 54, math.sin(a) * r * 54), c + V(-300, math.cos(a) * r * 60, math.sin(a) * r * 60), c + V(-760, math.cos(a) * r * 44, math.sin(a) * r * 44)], [120, 90, 6], (1, 0, 0), 12) for a in np.linspace(0, 2 * PI, 9)[:-1]]


def ala_membrana(L, W, seme):
    """Un'ala di mosca lunga L: la membrana (trasparente) e le nervature. Va verso +y, il davanti e' +x."""
    ch = "alav%d" % seme
    if ch not in fatti:
        prof = lambda t: (W * .30 * math.sin(min(1, t * 1.25) * PI * .5) * (1 - t ** 5 * .7), -W * (.16 + .60 * math.sin(t ** .8 * PI) ** .8) * (1 - .1 * t)); p = Pezzo(); at = lambda t, s: V((lambda a: a[0] * (1 - s) + a[1] * s)(prof(t)), t * L, 9 * math.sin(t * PI) - 7 * s * math.sin(t * PI) + 1.0 * math.sin(s * 14 + t * 5)) * 50
        loft(p, UNGHIA, [at(t, 0) for t in np.linspace(0, .995, 40)], [(300 * (1 - .82 * t), 210 * (1 - .82 * t)) for t in np.linspace(0, 1, 40)], (0, 0, 1), 14)
        for j, (s0, s1) in enumerate(((.05, .16), (.10, .34), (.16, .52), (.24, .70), (.34, .86), (.5, 1.0))): e = 1 - .07 * j; loft(p, PELLEV if j % 2 else UNGHIA, [at(t, s0 + (s1 - s0) * t) for t in np.linspace(.01, e, 34)], [(120 * (1 - .85 * t) + 8, 90 * (1 - .85 * t) + 6) for t in np.linspace(0, 1, 34)], (0, 0, 1), 8)
        [loft(p, MEMB, [at(t, s0 + (s1 - s0) * t) + V(0, 0, 14) for t in np.linspace(.03, .9, 26)], [(16 * (1 - .7 * t), 12) for t in np.linspace(0, 1, 26)], (0, 0, 1), 6) for s0, s1 in ((.10, .34), (.24, .70), (.42, .93))]; q = random.Random(seme)
        for _ in range(170): t = q.uniform(.12, .95); s = q.uniform(.03, .86); loft(p, PELLEV, [at(t, s), at(min(.99, t + q.uniform(-.02, .03)), min(1, s + q.uniform(.08, .16)))], [15, 11], (0, 0, 1), 6)
        o = to_object(p, ch); o.data.materials.append(preview_material()); fatti[ch] = o.data; o.data.use_fake_user = True; bpy.data.objects.remove(o); nt_, ns = 70, 26; me = bpy.data.meshes.new(ch + "m"); vs = [tuple(at(t, s) * V(.01, -.01, .01)) for t in np.linspace(0, .995, nt_) for s in np.linspace(0, 1, ns)]; me.from_pydata(vs, [], [(a * ns + b, a * ns + b + 1, (a + 1) * ns + b + 1, (a + 1) * ns + b) for a in range(nt_ - 1) for b in range(ns - 1)]); m = bpy.data.materials.new(ch); m.use_nodes = True; bs = m.node_tree.nodes["Principled BSDF"]; bs.inputs["Base Color"].default_value = (.045, .070, .018, 1); bs.inputs["Roughness"].default_value = .18; nz = m.node_tree.nodes.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = .16; nz.inputs["Detail"].default_value = 7; rm = m.node_tree.nodes.new("ShaderNodeValToRGB"); rm.color_ramp.elements[0].position = .38; rm.color_ramp.elements[0].color = (.006, .009, .004, 1); rm.color_ramp.elements[1].position = .66; rm.color_ramp.elements[1].color = (.030, .050, .010, 1); tcx = m.node_tree.nodes.new("ShaderNodeTexCoord"); m.node_tree.links.new(tcx.outputs["Object"], nz.inputs["Vector"]); m.node_tree.links.new(nz.outputs[0], rm.inputs[0]); m.node_tree.links.new(rm.outputs[0], bs.inputs["Emission"]); nt = m.node_tree; tr = nt.nodes.new('ShaderNodeBsdfTransparent'); mz = nt.nodes.new('ShaderNodeMixShader'); mz.inputs[0].default_value = .56; ou = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'); nt.links.new(tr.outputs[0], mz.inputs[1]); nt.links.new(bs.outputs[0], mz.inputs[2]); nt.links.new(mz.outputs[0], ou.inputs[0]); m.blend_method = 'BLEND'; m.shadow_method = 'HASHED'; me.materials.append(m); [setattr(f, "use_smooth", True) for f in me.polygons]; me.use_fake_user = True; fatti[ch + "m"] = me
    for k in (ch, ch + "m"): o = bpy.data.objects.new("i", fatti[k]); o.parent = DENTRO[-1]; o.matrix_basis = Matrix.Identity(4) if True else None; bpy.context.scene.collection.objects.link(o)


BOCCHE = [(x, e) for x in (-86, 74) for e in SY]      # le quattro entrate del colle, fra una zampa e l'altra
CA, CB, CH = 288.0, 80.0, 84.0      # la caverna: mezza lunghezza, mezza larghezza, altezza
def volta(x, y):
    u = (x / CA) ** 2 + (y / CB) ** 2; return np.where(u > 1, 0, CH * np.maximum(0, 1 - u) ** .62)
def cava(W_):
    """Per i blocchi: vero dove il colle e' vuoto (la caverna e le quattro gallerie). W_ [.., 3] in blocchi."""
    x, y, z = W_[..., 0], W_[..., 1], W_[..., 2]; v = (z >= 0) & (z < volta(x, y))
    for xm, e in BOCCHE: v |= (z >= 0) & (((x - xm) / 7.0) ** 2 + (z / 13.0) ** 2 < 1) & (y * e > 40)
    return v


def bocca_c(p):
    """Un'entrata del colle: labbra di carne, denti, e la galleria a costole che porta alla caverna. Il fuori e' +x, x = 0 il filo del colle."""
    q = random.Random(4); arco = lambda a, r, x: V(x, math.cos(a) * 7.0 * r, math.sin(a) * 13.0 * r) * 50; A = np.linspace(-.12, PI + .12, 25)
    loft(p, CARNE, [arco(a, 1.22, 1.5) for a in A], [(150, 120)] * 25, (1, 0, 0), 16, disp=lambda t_, th: 1 + .10 * np.sin(t_ * 70 + th * 2)); loft(p, PELLEV, [arco(a, 1.5, .2) for a in A], [(230, 130)] * 25, (1, 0, 0), 14, disp=lambda t_, th: 1 + .12 * np.sin(t_ * 44)); loft(p, MEMB, [arco(a, 1.10, -.6) for a in A], [(34, 26)] * 25, (1, 0, 0), 8)
    for a in np.linspace(.42, PI - .42, 11): l = q.uniform(.62, .82); loft(p, OSSO, [arco(a, 1.18, 2.6), arco(a, 1.0, 4.4), arco(a, l, 4.6)], [62, 40, 4], (1, 0, 0), 12)
    na, nb = 40, 30; aa = np.linspace(-.02, PI + .02, na); xx = np.linspace(1.0, -24, nb); AA, XX = np.meshgrid(aa, xx, indexing='ij'); r = 1.0 + .035 * np.cos(XX * 2.1); P = np.stack([XX, np.cos(AA) * 7.0 * r, np.sin(AA) * 13.0 * r], -1); N = np.stack([XX * 0, -np.cos(AA), -np.sin(AA)], -1); griglia(p, PELLEV, (P + N * rum(P, .3, 3)[..., None] * .25) * 50, N, 70, np.clip(.8 + .6 * rum(P, .2, 5), .4, 1.5))
    for k in range(6): loft(p, OSSO if k % 2 else UNGHIA, [arco(a, .985, -2.5 - k * 3.8) for a in A[1:-1]], [(46, 40)] * 23, (1, 0, 0), 10); [ball(p, MEMB, arco(a, .95, -4.4 - k * 3.8), (26, 26, 26), seg=10, ring=7) for a in (.55, PI - .55)]


COLP = [(x, e * 36.0) for x in (-210, -150, -20, 40, 130) for e in SY]      # le colonne di resina
def dentro_grotta(p):
    """DENTRO il colle: la caverna. La volta di carne e costole, le colonne di resina, le uova, il cuore appeso, il ganglio da cui si guida."""
    q = random.Random(12); na, nr = 220, 46; A = np.linspace(0, 2 * PI, na); K = np.linspace(0, 1, nr) ** .55; AA, KK = np.meshgrid(A, K, indexing='ij'); X, Y = np.cos(AA) * KK * CA, np.sin(AA) * KK * CB; Z = CH * np.maximum(0, 1 - KK ** 2) ** .62; Q = np.stack([X, Y, Z], -1); N = np.stack([-X / CA ** 2 * 900, -Y / CB ** 2 * 900, -(Z / CH + .25)], -1); N /= np.linalg.norm(N, axis=-1, keepdims=True)
    on = np.abs(np.sin(AA * 26)) ** 6 * 1.5 * np.clip(KK * 2, 0, 1) + rum(Q, .06, 3) * 2.2 + rum(Q, .2, 5) * .8; on *= np.clip((1 - KK) * 14 + .1, 0, 1); Pz = Q + N * on[..., None]; Pz[..., 2] = np.maximum(Pz[..., 2], -.6); Xc, Yc, Zq = (((a[:-1, :-1] + a[1:, 1:]) / 2) for a in (X, Y, Z)); buchi = np.zeros(Xc.shape, bool)
    for xm, e in BOCCHE: buchi |= (np.abs(Xc - xm) < 7.4) & (Zq < 14) & (Yc * e > 40)
    griglia(p, PELLEV, Pz * 50, N, 60, np.clip(.75 + .8 * rum(Q, .10, 7), .3, 1.6), buchi)
    X2, Y2 = np.meshgrid(np.linspace(-1, 1, 200), np.linspace(-1, 1, 70), indexing='ij'); k2 = np.sqrt(1 - Y2 ** 2 / 2), np.sqrt(1 - X2 ** 2 / 2); P2 = np.stack([X2 * k2[0] * (CA + 2), Y2 * k2[1] * (CB + 2), X2 * 0], -1); P2[..., 2] = .12 + .10 * rum(P2, .16, 2); griglia(p, TERRAF, P2 * 50, np.broadcast_to(V(0, 0, 1.0), P2.shape), 40, np.clip(.7 + .7 * rum(P2, .12, 8), .3, 1.5))
    for i in range(30): a = q.uniform(0, 6.28); b = a + q.uniform(-1, 1); f = lambda t: (1 - t) * V(math.cos(a) * CA * .93, math.sin(a) * CB * .93, 0) + t * V(math.cos(b) * CA * .3, math.sin(b) * CB * .2, 0); tube(p, RESINA if i % 3 else CARNE, [f(t) * 50 + V(q.uniform(-200, 200), q.uniform(-150, 150), 8) for t in (0, .3, .6, .9)], q.uniform(24, 52), 8, seg=8)
    for i in range(20):      # le costole della volta
        x = -262 + i * 27.6; w = CB * math.sqrt(max(0, 1 - (x / CA) ** 2)); hx = float(volta(x, 0)); f0 = .30 if any(abs(x - xm) < 10 for xm, e in BOCCHE) else .0; fi = np.linspace(f0, PI - f0, 41); arc = [V(x + 1.6 * math.sin(a * 7 + i), math.cos(a) * w * .975, math.sin(a) ** 1.24 * hx * .975 - .4) * 50 for a in fi]; loft(p, OSSO, arc, [(62 + 40 * abs(math.cos(a)) ** 3, 92 + 50 * abs(math.cos(a)) ** 3) for a in fi], (1, 0, 0), 14, disp=lambda t_, th: 1 + .09 * np.sin(t_ * 110) + .04 * np.cos(th * 5))
        for e in SY: loft(p, CARNE, [arc[20 + e * k] + V(e * 0, 0, 30) for k in range(2, 19, 2)], [(30 + 90 * abs(math.sin(k * 1.9 + i)), 40) for k in range(2, 19, 2)], (1, 0, 0), 10); [ball(p, MEMB, arc[20 + e * k] - V(0, e * 20, 90), (40, 40, 58), seg=14, ring=9) for k in (6, 13)]
    for j, (x, y) in enumerate(COLP):
        h = float(volta(x, y)); R = 4.6 + (j % 3) * .7; zs = np.linspace(0, 1, 22); loft(p, RESINA, [V(x + 1.4 * math.sin(t * 5 + j), y + 1.2 * math.cos(t * 4 + j), t * h) * 50 for t in zs], [(R * 50 * (.62 + 1.5 * abs(2 * t - 1) ** 3.2), R * 50 * (.58 + 1.4 * abs(2 * t - 1) ** 3.2)) for t in zs], (1, 0, 0), 40, disp=lambda t_, th, j=j: 1 + .12 * np.cos(th * 7 + t_ * 6 + j) + .05 * np.cos(th * 17 - t_ * 9)); [tube(p, PELLEV, [V(x, y, 0) * 50 + V(math.cos(a + t * 3) * R * 50 * (.74 + 1.5 * abs(2 * t - 1) ** 3.2), math.sin(a + t * 3) * R * 50 * (.74 + 1.5 * abs(2 * t - 1) ** 3.2), t * h * 50) for t in np.linspace(.03, .95, 12)], 34, 16, seg=8, n=26) for a in np.arange(3) * 2.1 + j]
        for k in range(9): a = k * .7 + j; d = R * 1.7 + q.uniform(1.5, 7); s = q.uniform(60, 125); c = V(x + math.cos(a) * d, y + math.sin(a) * d, 0) * 50; ball(p, MEMB, c + V(0, 0, s * 1.05), (s * .74, s * .74, s * 1.02), seg=22, ring=14); loft(p, CARNE, [c + V(0, 0, s * z_) for z_ in (0, .12, .5, .9, 1.2, 1.42)], [s * r_v for r_v in (1.5, 1.12, .92, .90, .82, .70)], (1, 0, 0), 28, disp=lambda t_, th: 1 + .10 * np.cos(th * 5) * (1 - t_) + .05 * np.cos(th * 11)); [loft(p, CARNE if n_ % 2 else PELLEV, [c + V(math.cos(b) * s * .76, math.sin(b) * s * .76, s * 1.2), c + V(math.cos(b) * s * .86, math.sin(b) * s * .86, s * 1.72), c + V(math.cos(b) * s * (.62 + .5 * (n_ % 3 == 0)), math.sin(b) * s * (.62 + .5 * (n_ % 3 == 0)), s * 2.22), c + V(math.cos(b) * s * (.2 + 1.1 * (n_ % 3 == 0)), math.sin(b) * s * (.2 + 1.1 * (n_ % 3 == 0)), s * 2.42)], [s * .24, s * .20, s * .11, s * .02], (0, 0, 1), 10) for n_, b in enumerate(np.linspace(0, 2 * PI, 6)[:-1])]
        [ball(p, MEMB, V(x + math.cos(a) * R * 1.05, y + math.sin(a) * R * 1.05, 11 + 9 * k) * 50, (52, 52, 74), seg=12, ring=8) for k, a in enumerate((.6, 2.9, 5.0))]
    # IL CUORE, appeso in mezzo alla volta
    c = V(-86, 0, 46); ball(p, CARNE, c * 50, (17 * 50, 14 * 50, 20 * 50), seg=110, ring=70, disp=lambda d: 1 + .07 * math.sin(d[2] * 9 + d[0] * 4) + .05 * math.sin(math.atan2(d[1], d[0]) * 5 + d[2] * 6))
    for i in range(9): a = i * 2 * PI / 9; f = lambda z, k=1.0: c + V(math.cos(a + z * .5) * 17 * k * math.sqrt(max(0, 1 - z * z)), math.sin(a + z * .5) * 14 * k * math.sqrt(max(0, 1 - z * z)), z * 20 * k); loft(p, BRACE if i % 3 == 0 else MEMB, [f(z, 1.02) * 50 for z in np.linspace(-.8, .7, 14)], [(18 + 60 * math.sin((t + .02) * 3), 20) for t in np.linspace(0, 1, 14)], (0, 0, 1), 8); tube(p, PELLEV, [f(z, 1.06) * 50 + V(60, 0, 0) for z in np.linspace(-.9, .9, 9)], 46, 24, seg=8, n=24)
    for i in range(12): a = i * PI / 6 + .2; e_ = V(c[0] + math.cos(a) * 34, math.sin(a) * 26, 0); e_[2] = float(volta(e_[0], e_[1])) + 3; o = c + V(math.cos(a) * 9, math.sin(a) * 7, 16); tube(p, CARNE if i % 2 else RESINA, [o * 50, (o * .6 + e_ * .4 - V(0, 0, 4)) * 50, e_ * 50], 95, 60, seg=10, n=16)
    for i in range(5): a = i * 2 * PI / 5; tube(p, CARNE, [(c + V(math.cos(a) * 6, math.sin(a) * 5, -17)) * 50, (c + V(math.cos(a) * 9, math.sin(a) * 9, -30)) * 50, V(c[0] + math.cos(a) * 17, math.sin(a) * 17, 0) * 50], 80, 44, seg=10, n=16)
    # IL GANGLIO: il cervello che comanda la bestia, su un dosso con la scala di resina; i nervi salgono verso la testa
    g = V(214, 0, 0); tornio(p, RESINA, [(.1, 0), (21 * 50, 0), (19 * 50, 90), (15 * 50, 210), (13 * 50, 250), (.1, 250)], g * 50, 48, smusso=10, onda=lambda a: 1 + .04 * math.cos(a * 9))
    for k in range(6): cuscino(p, PELLEV, V(g[0] - 21.6 + k * 1.3, 0, .4 + k * .82) * 50, (90, 520 - k * 20, 60), exp=5, n=5)
    b = g + V(5, 0, 16)
    for e in SY: ball(p, PALLIDA_, (b + V(0, e * 3.9, 0)) * 50, (8.2 * 50, 4.6 * 50, 6.4 * 50), seg=90, ring=60, disp=lambda d, e=e: 1 + .075 * (2 * abs(math.sin(d[0] * 6 + 2.6 * math.sin(d[2] * 5 + e) + 2.0 * math.sin(d[1] * 6 + d[0] * 3))) ** .7 - 1))
    [tube(p, CARNE, [(b + V(8.0 * math.cos(a), e * 1.2 + e * 2.2 * abs(math.sin(a * 2 + e)), 6.6 * math.sin(a))) * 50 for a in np.linspace(-.6, 3.6, 12)], 20, 9, seg=8, n=40) for e in SY]; tube(p, PALLIDA_, [(b + V(-2, 0, -4)) * 50, (b + V(-1, 0, -9)) * 50, (g + V(0, 0, 5)) * 50], 150, 210, seg=16); [ball(p, MEMB, (b + V(q.uniform(-6, 6), e * 8.1, q.uniform(-3, 3))) * 50, 26, seg=10, ring=6) for e in SY for _ in range(7)]
    for i in range(14): a = i * PI / 7; o = b + V(math.cos(a) * 5, math.sin(a) * 5, 4); f_ = V(min(270, g[0] + 24 + 8 * math.cos(a)), math.sin(a) * 15, 0); f_[2] = float(volta(f_[0], f_[1])) + 3; tube(p, (CARNE, PALLIDA_, RESINA)[i % 3], [o * 50, (o * .5 + f_ * .5 + V(0, 0, 3)) * 50, f_ * 50], 46, 30, seg=8, n=14)
    s = g + V(-6.5, 0, 5); ball(p, CHIT, s * 50 + V(0, 0, 40), (110, 120, 60), seg=26, ring=16); loft(p, CHIT2, [s * 50 + V(70, 0, z) for z in (40, 200, 340)], [(30, 100), (26, 84), (8, 20)], (1, 0, 0), 16, exp=3); [loft(p, OSSO, [s * 50 + V(60, e * 80, 120), s * 50 + V(-20, e * 130, 180), s * 50 + V(-110, e * 90, 170)], [26, 20, 5], (0, 0, 1), 10) for e in SY]; [tube(p, CARNE, [s * 50 + V(80, y, 320), (b + V(-7, y / 60, 0)) * 50], 14, 20, seg=8) for y in (-60, 0, 60)]
    for _ in range(34):      # le pozze di acido, coi bordi di resina, e i mucchi di gusci
        a, k = q.uniform(0, 6.28), q.uniform(.02, .72) ** .5; x, y = math.cos(a) * k * CA, math.sin(a) * k * CB; R = q.uniform(90, 300)
        if math.hypot(x - 214, y) < 28 or math.hypot(x + 86, y) < 24 or any(abs(x - xm) < 12 for xm, e in BOCCHE): continue
        if q.random() < .6: f7 = q.uniform(0, 6); tornio(p, RESINA, [(.1, 0), (R * 1.18, 0), (R * 1.10, 14), (R, 18), (R * .96, 10), (.1, 10)], V(x, y, .12) * 50, 40, onda=lambda a: 1 + .13 * math.cos(a * 3 + f7) + .06 * math.cos(a * 7 - f7)); tornio(p, MEMB, [(.1, 0), (R * .95, 0), (R * .95, 4), (.1, 4)], V(x, y, .36) * 50, 40, onda=lambda a: 1 + .13 * math.cos(a * 3 + f7) + .06 * math.cos(a * 7 - f7)); [ball(p, BRACE, V(x, y, .4) * 50 + V(q.uniform(-.6, .6) * R, q.uniform(-.6, .6) * R, 0), q.uniform(9, 24), seg=12, ring=7) for _ in range(6)]
        else: [loft(p, OSSO if q.random() < .7 else CHIT2, [V(x, y, .2) * 50 + V(q.uniform(-1, 1) * R, q.uniform(-1, 1) * R, q.uniform(0, 40)) for _ in range(2)] + [V(x, y, .2) * 50 + V(q.uniform(-1, 1) * R, q.uniform(-1, 1) * R, q.uniform(20, 90))], [q.uniform(10, 22), q.uniform(8, 16), q.uniform(6, 20)], (0, 0, 1), 9) for _ in range(12)]
    for _ in range(70):      # le stalattiti e i bulbi
        a, k = q.uniform(0, 6.28), q.uniform(0, .8) ** .5; x, y = math.cos(a) * k * CA, math.sin(a) * k * CB; h = float(volta(x, y))
        if math.hypot(x - c[0], y) < 30 or h < 24: continue
        l = q.uniform(2.5, 8); loft(p, RESINA, [V(x, y, h) * 50, V(x + .3, y, h - l * .5) * 50, V(x, y + .3, h - l) * 50], [q.uniform(50, 100), 30, 3], (1, 0, 0), 9); q.random() < .4 and ball(p, MEMB, V(x + 1.5, y, h - 1.6) * 50, (60, 60, 84), seg=12, ring=8)


def colle(x, y):
    u = (x / 312) ** 2 + (y / 104) ** 2; return None if u > 1 else 104 * (1 - u) ** .8
def monte(p):
    nx, ny = 260, 110; X, Y = np.meshgrid(np.linspace(-1, 1, nx) * 312, np.linspace(-1, 1, ny) * 106, indexing='ij'); u = np.clip((X / 312) ** 2 + (Y / 106) ** 2, 0, 1); Q = np.stack([X, Y, X * 0], -1); Z = 104 * (1 - u) ** .8; Z = Z + 2.6 * np.sin(Z / 9.0 * 2 * PI) / (2 * PI) * 3 + (rum(Q, .05, 3) * 4 + rum(Q, .15, 5) * 1.8 + rum(Q, .5, 6) * .5) * np.clip((1 - u) * 6, 0, 1) - 2; N = np.stack([X * 0, X * 0, X * 0 + 1.0], -1); Xc, Yc, Zc_ = (((a[:-1, :-1] + a[1:, 1:]) / 2) for a in (X, Y, Z)); buchi = np.zeros(Xc.shape, bool)
    for xm, e in BOCCHE: buchi |= (((Xc - xm) / 7.6) ** 2 + (np.maximum(Zc_, 0) / 14.0) ** 2 < 1) & (Yc * e > 60)
    griglia(p, TERRAF, np.stack([X, Y, Z], -1) * 50, N, 60, np.clip(.8 + rum(Q, .06, 9) * .7, .3, 1.6), buchi); q = random.Random(9)
    for _ in range(26): x0, y0 = q.uniform(-250, 220), q.uniform(-60, 60); tube(p, MEMB if q.random() < .5 else PELLEV, [V(x, y, (colle(x, y) or 0) + .5) * 50 for x, y in ((x0, y0), (x0 + 20, y0 * .8 + 8), (x0 + 42, y0 * .6 - 6), (x0 + 66, y0 * .9))], q.uniform(40, 90), 18, seg=10)


# ------------------------------------------------------------------ il montaggio
CONI = []; ZAMPE = [(x, e) for x in (-206, -126, -46, 34, 114, 190) for e in SY]; NIDI = ((292, 1, 236), (292, -1, 236), (-300, 1, 226), (-300, -1, 226)); CRIS = ((436, 78), (466, 104), (424, 124), (436, -78), (466, -108), (424, -128)); LZ = (92.0, 104.0, 46.0)


def costruisci():
    with corpo("nave"): pass
    for i in range(NG):
        for e in SY:
            with corpo("g%d_%d" % (i, e), "nave"): posa("guscio%d" % i, guscio(i))
    with corpo("pancia", "nave"): posa("pancia", lambda: P3(pancia)); lampada((0, 0, -150), (.5, 1, .2), 22000, 14)
    with corpo("testa", "nave"): posa("testa_v", lambda: P3(testa_v)); lampada((118, 0, 0), (.55, 1, .25), 9000, 8)
    for e in SY:
        with corpo("mand%d" % e, "testa"): posa("mandibola", lambda: P3(mandibola), (0, 0, 0), E3, (1, e, 1))
    with corpo("coda", "nave"): posa("coda_v", lambda: P3(coda_v)); lampada((-26, 0, 6), (.5, 1, .2), 60000, 10)
    for k, (x, e) in enumerate(ZAMPE):
        for j in range(3):
            with corpo("z%d_%d" % (k, j), "nave" if j == 0 else "z%d_%d" % (k, j - 1)): posa("seg%d" % j, segmento(LZ[j], (13.5, 10.5, 6.8)[j], j))
    for j, (x, L, W_) in enumerate(((120, 430, 190), (10, 330, 170))):
        for e in SY:
            with corpo("ala%d_%d" % (j, e), "nave"): ala_membrana(L, W_, j)
    with corpo("citta", "nave"):
        posa("monte", lambda: P3(monte)); q = random.Random(4); fatte = []; [lampada((x, y, (colle(x, y) or 0) + 34), (.62, 1, .32), 20000, 12) for x, y in ((-190, 0), (-110, 30), (60, -20), (130, 10), (200, 0))]
        for _ in range(9000):
            x, y = q.uniform(-286, 262), q.uniform(-84, 84); h = colle(x, y)
            if h is None or h < 20 or math.hypot(x + 50, y) < 58 or any(math.hypot(x - a, y - b) < 28 for a, b in fatte): continue
            fatte.append((x, y)); s = .86 * q.uniform(.95, 1.10); R = Rz(q.uniform(0, 360)); CONI.append((casa("2_%d" % q.randrange(4), (x, y, h - 4), 0, s, R), V(x, y, h - 4), R, s, math.hypot(x + 50, y * 1.5) / 320 + q.uniform(-.05, .05)))
        CONI.append((casa("2_P", (-50, 0, 97), 0, 1.10), V(-50, 0, 97), E3, 1.10, 0.0))
    with corpo("citta"):
        posa("dentro_grotta", lambda: P3(dentro_grotta)); [posa("bocca_c", lambda: P3(bocca_c), (xm, e * 104 * math.sqrt(1 - (xm / 312) ** 2) - e * 2.0, 0), Rz(90 * e)) for xm, e in BOCCHE]; [lampada((x, 0, 30), (.55, 1, .25), 26000, 8) for x in (-200, -86, 20, 120, 214)]
    for k in range(len(NIDI)):
        with corpo("nido%d" % k): nido((0, 0, 0), 0, 1.24)
    for k in range(len(CRIS)):
        with corpo("cris%d" % k): posa("cris", lambda: P3(crisalide), s=2.0); lampada((0, 0, 30), (.55, 1, .25), 12000, 8)
    with corpo("bava"): solo(bava(250, 40), s=(1, .62, 1)); solo(bava(210, 30, 5), (60, 0, 0), s=(1, .6, 1))
    with corpo("piazza"): [posa("granchio", lambda: P3(granchio), (440 + (i // 2) * 20, -11 if i % 2 else 11, .4), Rz(r_.uniform(-14, 14)), 1.15) for i in range(16)]; [gente_v(x, y, .4, 20, 20) for x, y in ((470, 40), (270, 190), (150, 196), (420, -40))]


def gente_v(cx, cy, z, n, rag):
    for i in range(n): a = r_.uniform(0, 6.28); d = rag * math.sqrt(r_.random()); posa("omino", lambda: P3(omino), (cx + math.cos(a) * d, cy + math.sin(a) * d, z), Rz(r_.uniform(0, 360)), 1.0)


# ------------------------------------------------------------------ le due forme
APRE = 64.0
def spacca(ap):
    """ap[i]: quanto e' aperto l'anello i (0..1). Ogni meta' gira sul suo cardine in basso e si scosta."""
    for i in range(NG):
        a = ap[i]; r = RG((i + .6) / NG)
        for e in SY: P = V(0, e * math.cos(math.radians(-40)) * WS * r, math.sin(math.radians(-40)) * HS * r); R = Rx(-e * APRE * a); T = P - R @ P + V(0, e * 40 * a, -6 * a); muovi("g%d_%d" % (i, e), tuple(T), R, (1, e, 1))


def zampe(u, passo=0.0, torri=0.0):
    """u: 0 raccolte sotto la pancia, 1 piantate a terra. torri: 1 alzate come torri attorno alla citta', con gli artigli piegati in dentro."""
    for k, (x, e) in enumerate(ZAMPE):
        v = u[k] if hasattr(u, "__len__") else u; w = torri[k] if hasattr(torri, "__len__") else torri; av = (x + 10) / 220; r = RG(x / LS + .5); m = lambda a0, a1, a2: (a0 * (1 - v) + a1 * v) * (1 - w) + a2 * w
        yaw = m(152, 90 - av * 26, 90 - av * 30) + 2 * math.sin(passo + k) * (1 - w); an = m(-24, 34, 63 + 3 * math.sin(k * 2.1)); gi = m(-146, -98, 15) + 2 * math.sin(passo + k * 2) * (1 - w); ca = m(118, 16, 46)
        muovi("z%d_0" % k, (x, e * WS * r * m(.80, .80, .86), m(-72, -44, -78)), Rz(e * yaw) @ Ry(-an)); muovi("z%d_1" % k, (LZ[0], 0, 0), Ry(-gi)); muovi("z%d_2" % k, (LZ[1], 0, 0), Ry(-ca))


def ali_v(aperte, batti):
    """aperte: 0 richiuse lungo la schiena, 1 spiegate. batti: l'angolo del colpo d'ala, in gradi."""
    for j, (x, z) in enumerate(((120, 74), (10, 82))):
        for e in SY: y = WS * RG(x / LS + .5) * math.sqrt(max(0, 1 - (z / HS / RG(x / LS + .5)) ** 2)) - 4; R = Rz(-e * (74 * (1 - aperte) + (12 + 20 * j) * aperte)) @ Rx(e * (batti * (1 if j == 0 else .8) + 8) * aperte); muovi("ala%d_%d" % (j, e), (x, e * y, z), R, (1, e, 1) if aperte > .01 else .001)


def cresci(u):
    """u: 0 la citta' e' rannicchiata sotto il guscio, 1 e' cresciuta. Dal centro verso le punte, ogni cono coi suoi tempi."""
    g = fase(u, 0, .7); muovi("citta", (0, 0, -ZC + 30 * (1 - g)), E3, (.78 + .22 * g, .78 + .22 * g, .22 + .78 * g))
    for o, T, R, s, d in CONI: g = max(.30, scatto(u, .02 + .42 * d, .34 + .5 * d)) if u < 1 else 1.0; o.matrix_basis = matr(T, R, (s * (.35 + .65 * min(1, g)), s * (.35 + .65 * min(1, g)), s * g))


def bocca(u): [muovi("mand%d" % e, (84, e * 46, -8), Rz(-e * (-4 + 40 * u))) for e in SY]


def posizioni_volo(onda=0.0, quota=330.0):
    muovi("nave", (0, 0, quota + 5 * math.sin(onda)), Ry(-4 + 1.2 * math.sin(onda + 1))); spacca([0] * NG); zampe(0, onda); ali_v(1, 26 * math.sin(onda * 6)); cresci(0); muovi("pancia"); muovi("testa", (296, 0, -4), Ry(3)); bocca(0); muovi("coda", (-318, 0, 4)); muovi("bava", s=.001); muovi("piazza", s=.001)
    for k, (x, e, d) in enumerate(NIDI): muovi("nido%d" % k, (x, 0, 0), E3, .001)
    for k in range(len(CRIS)): muovi("cris%d" % k, (0, 0, 0), E3, .001)


def posizioni_terra():
    muovi("nave", (0, 0, ZC)); spacca([1] * NG); zampe(1, 0, 1); ali_v(0, 0); cresci(1); muovi("pancia", (0, 0, -60)); muovi("testa", (300, 0, -50), Ry(4)); bocca(1); muovi("coda", (-318, 0, -40)); muovi("bava"); muovi("piazza")
    for k, (x, e, d) in enumerate(NIDI): muovi("nido%d" % k, (x, e * d, 0), Rz(90 * e))
    for k, (x, y) in enumerate(CRIS): muovi("cris%d" % k, (x, y, 0), Rz(x * 7))


CIELOV = ((.036, .044, .046), (.080, .090, .082))
def foto_volo():
    c, g = (800, -500, 300), (40, 0, 352); posizioni_volo(.35); mondo(300, 3400, 340, 260, libero=sgombra(c, g, 330)); lampada((0, 0, 150), (.6, 1, .4), 40000, 30); ripresa(c, g, 25, 70, (900, 4600), .75, cielo=CIELOV)
def foto_terra():
    c, g = (860, 420, 620), (30, 6, 44); posizioni_terra(); mondo(500, 3200, 300, 620, libero=sgombra(c, g, 560)); ripresa(c, g, 31, 60, (900, 4200), .8, cielo=CIELOV)
def foto_vicino():
    c, g = (560, -62, 11), (320, 16, 74); posizioni_terra(); mondo(450, 2400, 160, 620, libero=sgombra(c, g, 560)); ripresa(c, g, 21, 64, (700, 3000), cielo=CIELOV)
def foto_fianco():
    posizioni_volo(.35); mondo(300, 2800, 200, 300); ripresa((330, -330, 330), (90, 0, 345), 24, 74, (900, 4600), cielo=CIELOV)
FOTO = {"volo": foto_volo, "terra": foto_terra, "vicino": foto_vicino, "fianco": foto_fianco}


# ------------------------------------------------------------------ le foto degli interni
def costruisci_dentro():
    with corpo("citta"): posa("monte", lambda: P3(monte)); posa("dentro_grotta", lambda: P3(dentro_grotta)); [posa("bocca_c", lambda: P3(bocca_c), (xm, e * 104 * math.sqrt(1 - (xm / 312) ** 2) - e * 2.0, 0), Rz(90 * e)) for xm, e in BOCCHE]; [lampada((x, y, 30), (.55, 1, .25), 40000, 8) for x, y in ((-200, 0), (-130, 40), (-40, -40), (30, 0), (120, 0), (190, 30))]
def d_grotta(): ripresa((40, -14, 8), (-86, 2, 34), 18, 60, (200, 3000), .9, ((.7, 1, .5), .3, 40), CIELOV)
def d_ganglio(): ripresa((170, 22, 9), (214, 0, 14), 20, 60, (200, 3000), .9, ((.7, 1, .5), .3, 40), CIELOV)
def d_bocca(): ripresa((92, 150, 8), (74, 98, 9), 24, 60, (200, 3000), .8, SOLO if "SOLO" in globals() else ((.95, .84, .74), 3.0, 32), CIELOV)
FOTO.update(grotta=d_grotta, ganglio=d_ganglio, bocca=d_bocca)


# ------------------------------------------------------------------ i posti (a terra, in blocchi, gradi): 0 la poltrona in plancia, 1 l'ascensore giu', 2 su, 3 dove escono i soldati, 4 dove escono i mezzi, 5 il cuore, 6 dove si rinasce, 7 una porta
def posti():
    P = [(0, (203.5, 0, 5), 180), (5, (-86, 0, 46), 0), (6, (-40, 12, 0), 0)]
    for xm, e in BOCCHE: P.append((7, (xm, e * (104 * math.sqrt(1 - (xm / 312) ** 2) + 10), 0), 90 * e))
    for x, e, d in NIDI: P.append((3, (x, e * (d + 38), 0), 90 * e))
    for x, y in CRIS: P.append((4, (x + 32, y, 0), 0))
    return P

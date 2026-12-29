# EYE IN THE SKY - (Claude delle costruzioni) I GENERATORI DEGLI SCUDI ROTTI: gli stessi modelli di Tools/generatori_blender.py, spezzati. Restano cosi' finche' gli operai non li rifanno.
#   R  il traliccio strappato, la ciambella caduta di traverso, l'occhio spento contro il moncone, il rame srotolato
#   O  gli angeli spezzati alla vita, la campana crepata rovesciata sulla stella, penne e aureola a pezzi: l'anima non c'e' piu'
#   V  le zampe stroncate, il favo scoppiato e afflosciato nella sua resina
# Scrive anche i cubetti (25 cm) toccati da ogni modello, intero e rotto: sono quelli che nel gioco prendono i colpi (Source/EyeInTheSky/Terra/EyeShieldCells.inl).
#   blender -b --factory-startup --python Tools/generatori_rotti_blender.py -- <foto|fbx|celle> <R|O|V> <cartella>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from generatori_blender import *
import generatori_blender as GB

g = np.random.default_rng(21)


def taglia(p, h):
    """Via tutto quello che sta sopra h(x, y): il bordo resta frastagliato."""
    P = p.pos(); H = h(P[:, 0], P[:, 1]); su = P[:, 2] > H; alto = P[:, 2] > H + 40; p.f = [q for q in p.f if not (sum(su[i] for i in q) >= 2 or any(alto[i] for i in q))]; return p


def tieni(p, sotto):
    """Tiene solo le facce per cui sotto(punti) e' vero in ogni angolo."""
    ok = sotto(p.pos()); p.f = [q for q in p.f if all(ok[i] for i in q)]; return p


def brucia(p, k=.5, luce=.04, P0=None):
    """Annerito e spento: piu' nero verso l'alto e a chiazze."""
    P = p.pos(); m = np.clip(k * (.75 + .45 * rum(P, .012, 5) + .25 * rum(P, .05, 6)), .10, 1.1); p.c = [np.vstack(p.c) * m[:, None]]; D = np.vstack(p.d); D[:, 0] *= luce; D[:, 1] = np.clip(D[:, 1] + .18 * (1 - m), .1, 1); p.d = [D]; return p


def macerie(p, mats, n, R0, R1, z, s0, s1, exp=4.0):
    """Blocchi spezzati, girati a caso e mezzi sepolti: z(r) il suolo."""
    for i in range(n):
        a, r = g.uniform(0, 2 * PI), math.sqrt(g.uniform(R0 ** 2, R1 ** 2)); s = g.uniform(s0, s1) * g.uniform(.6, 1.3, 3); c = P2(a, r, 0); c[2] = z(r, a) + s.min() * .25; cuscino(p, mats[i % len(mats)], tuple(c), tuple(s * V(1, 1, .6)), Rz(g.uniform(0, 360)) @ Rx(g.uniform(-40, 40)) @ Ry(g.uniform(-40, 40)), exp=exp, n=3)


def mucchio(p, mat, R, z0, alto, c=(0, 0, 0), grana=.03, H=16):
    """Il cumulo che riempie il moncone: niente buchi vuoti da guardarci dentro."""
    n, m = 96, 26; A, U = np.meshgrid(np.linspace(0, 2 * PI, n + 1), np.linspace(0, 1, m), indexing='ij'); r = R * (1 - U) + .5 * U; z = z0 + alto * sm(0, 1, U); Q = np.stack([r * np.cos(A), r * np.sin(A), z], -1); h = H * rum(Q, grana, 4) + H * .5 * rum(Q, grana * 3, 2); h[-1] = h[0]; h *= np.clip((1 - U) * 0 + 1, 0, 1); h[:, -1] = h[:, -1].mean(); Q[..., 2] += h; pelle(p, mat, Q + V(*c), unit(V(0, 0, 1)), .55 + .02 * h, spess=60)


def posa(p, sotto, R, xy, z0=1100.0, dentro=1.0):
    """Lascia cadere p, girato R, su 'sotto': la quota piu' bassa senza toccarlo."""
    P = p.pos()[::1] @ np.asarray(R).T; b = sotto.bvh(); lo, hi = FOND, z0
    for _ in range(13):
        z = (lo + hi) / 2; t = BVHTree.FromPolygons([Vector(x + V(xy[0], xy[1], z)) for x in P], p.f)
        if t.overlap(b): lo = z
        else: hi = z
    print("POSA", xy, round(hi - dentro, 1)); return V(xy[0], xy[1], hi - dentro)


def R_Rotto():
    p = R_Torre(); 
    def h(x, y):
        r, a = np.hypot(x, y), np.degrees(np.arctan2(y, x)); Q = np.stack([x, y, 0 * x], -1); z = 262 + 62 * rum(Q, .011, 3) + 26 * rum(Q, .05, 5) + 40 * np.sin(np.radians(a) * 2 + .6)
        pa = np.select([np.abs((a - 62 + 180) % 360 - 180) < 16, np.abs((a - 180 + 180) % 360 - 180) < 16, np.abs((a - 298 + 180) % 360 - 180) < 16], [300, 455, 235], 0); return np.where((r > 335) & (pa > 0), pa + 20 * rum(Q, .06, 7), np.where(r > 200, z, z - 30))
    taglia(p, h); mucchio(p, BUIO, 150, 150, 70, H=22); macerie(p, (GHISA, RUGG, FERRO), 26, 0, 118, lambda r, a: 214 - r * .32, 10, 26, 6)
    for k in range(9):   # il rame della bobina srotolato, le lamiere arricciate, i cavi penzolanti
        a = 2 * PI * k / 9 + g.uniform(-.2, .2); r = g.uniform(130, 170); q = [P2(a, r, 236), P2(a + .35, r + 30, 300 + 30 * g.random()), P2(a + .8, r + 80 + 30 * g.random(), 260), P2(a + 1.05, r + 118, 200 + 40 * g.random())]; loft(p, RAME if k % 3 else FERRO, spline(q, 30), np.interp(np.linspace(0, 1, 30), [0, .9, 1], [6.5, 6, 2]) if k % 3 else np.stack([np.linspace(17, 5, 30), np.full(30, 1.6)], 1), (0, 0, 1), 12)
    macerie(p, (RUGG, GHISA, FERRO), 34, 335, 430, lambda r, a: 56, 7, 20, 7)
    t = taglia(R_Testa(), lambda x, y: 0 * x + 122 + 14 * rum(np.stack([x, y, 0 * x], -1), .05, 3)); tieni(t, lambda P: ~((np.degrees(np.arctan2(P[:, 1], P[:, 0])) % 360 > 212 + 5 * rum(P, .08, 2)) & (np.degrees(np.arctan2(P[:, 1], P[:, 0])) % 360 < 262 + 8 * rum(P, .08, 4)) & (np.hypot(P[:, 0], P[:, 1]) > 120)))   # la ciambella: un morso, la cima persa
    mucchio(t, BUIO, 96, 86, 20, H=10); R = Rz(-18) @ Ry(17) @ Rz(48); p.join(t, R=R, t=posa(t, p, R, (74, -24)))
    macerie(p, (IRIDE, BUIO, OTT), 14, 300, 430, lambda r, a: 56, 5, 13, 3)
    return brucia(p, .50, .16)


def O_Rotto():
    p = O_Base()
    def h(x, y):
        Q = np.stack([x, y, 0 * x], -1); r = np.hypot(x, y); z = np.where(y > 0, 455 + .30 * x, 330 - .25 * x) + 34 * rum(Q, .016, 3) + 14 * rum(Q, .07, 5); return np.where(np.hypot(x, np.abs(y) - ANG_Y) > 124, 196, z)
    taglia(p, h); [mucchio(p, MARMO, 62, z - 34, 26, (0, s * ANG_Y, 0), .05, 13) for s, z in ((1, 440), (-1, 322))]
    camp = O_Campana(); tieni(camp, lambda P: ~((np.abs((np.degrees(np.arctan2(P[:, 1], P[:, 0])) + 180) % 360 - 180 - 74) < 15 + 24 * np.clip((-P[:, 2] - 130) / 250, 0, 1) + 7 * rum(P, .05, 3)) & (P[:, 2] < -128 + 20 * rum(P, .04, 8)))); R = Rz(97) @ Rx(97) @ Rz(-58); c0 = V(0, 0, 210); q = Pezzo().join(camp, t=c0); p.join(q, R=R, t=posa(q, p, R, (10, 0)))
    for a0, a1, xy, r in ((10, 118, (150, 150), Rz(20)), (150, 205, (-250, -40), Rz(80))):   # i pezzi dell'aureola
        au = O_Aureola(150, 8, 32); aa = np.degrees(np.arctan2(au.pos()[:, 1], au.pos()[:, 0])) % 360; ok = (aa > a0) & (aa < a1); au.f = [f for f in au.f if all(ok[i] for i in f)]; m = math.radians((a0 + a1) / 2); q = Pezzo().join(au, t=-P2(m, 140, 0)); p.join(q, R=r @ Rx(8), t=posa(q, p, r @ Rx(8), xy))
    for a, r, g_ in ((.10, 352, 92), (2.72, 350, 84), (3.65, 350, 96)): q = Pezzo().join(TB.braccio(), s=ANG_S); q.v = [q.pos() - q.pos().mean(0)]; RR = Rz(gr(a) + g_) @ Ry(86); xy = P2(a, r, 0); p.join(q, R=RR, t=posa(q, p, RR, (xy[0], xy[1])))   # le braccia degli angeli
    for i in range(26):   # le penne cadute
        a, r = g.uniform(0, 2 * PI), g.uniform(120, 430); d = P2(g.uniform(0, 2 * PI), 1, 0); L = g.uniform(90, 230); zb = 194 if r < 200 else (136 if r < 380 else 62); c = P2(a, r, zb + 5); c = c if np.linalg.norm((c + d * L * .5)[:2]) < 440 else c * V(.8, .8, 1); penna(p, c - d * L * .45, c + d * L * .45 + V(0, 0, g.uniform(-1, 12)), g.uniform(13, 22), MARMO, curva=(0, 0, 12), sp=3, asse=(0, 0, 1), bordo=i % 3 == 0)
    macerie(p, (MARMO, MARMO, MARMO, ORO), 60, 90, 430, lambda r, a: 190 if r < 222 else (132 if r < 396 else 58), 6, 26, 5)
    return brucia(p, .74)


def V_Rotto():
    p = V_Base(); alt = {k: z for k, z in enumerate((290, 350, 640, 380, 230))}
    def giu(P):
        r, a = np.hypot(P[:, 0], P[:, 1]), np.degrees(np.arctan2(P[:, 1], P[:, 0])) % 360; k = np.round((a - 36) / 72).astype(int) % 5; H = np.array([alt[i] for i in range(5)])[k] + 26 * rum(P, .05, 3); return np.where(r > 330, P[:, 2] < H, (P[:, 2] < 330) & (P[:, 2] < 300 + 60 * rum(P, .02, 4)))
    tieni(p, giu); f = V_Favo(); P = f.pos(); th = np.arctan2(P[:, 1], P[:, 0])
    # il favo stroncato a meta': il bordo di cera strappata, dentro la gola con la resina; la cima e' rotolata giu'
    taglio = lambda a: 8 + 62 * np.sin(a * 3 + .8) + 26 * np.sin(a * 7 + 2)
    P = f.pos(); a_ = np.arctan2(P[:, 1], P[:, 0]); r_ = np.hypot(P[:, 0], P[:, 1]); cima = Pezzo().join(f); cima = tieni(cima, lambda P: P[:, 2] > 235 + 24 * rum(P, .03, 4)); T = giro(120); bordo = []
    for t in T: d = np.abs((a_ - t + PI) % (2 * PI) - PI); m = (d < .06) & (np.abs(P[:, 2] - taglio(t)) < 16); bordo.append(P2(t, np.percentile(r_[m], 60) - 4 if m.any() else 180, taglio(t) - 4))
    tieni(f, lambda P: P[:, 2] < taglio(np.arctan2(P[:, 1], P[:, 0]))); p.join(f, t=V(0, 0, 560)); B = np.array(bordo) + V(0, 0, 560); B = (np.roll(B, 1, 0) + B * 2 + np.roll(B, -1, 0)) / 4; ring_tube(p, CERAV, B, 17, 14); ring_tube(p, CARNE, B * V(.88, .88, 1) - V(0, 0, 8), 13, 12)
    for k in range(20): b0 = B[(k * 6 + 2) % 120]; d = unit(b0 * V(1, 1, 0)); L = g.uniform(26, 74); loft(p, (CERAV, CARNE, PALLIDA)[k % 3], spline([b0 - V(0, 0, 8), b0 + d * L * .3 + V(0, 0, L * .7), b0 + d * L * .8 + V(0, 0, L * .8)], 12), np.stack([np.interp(np.linspace(0, 1, 12), [0, .5, 1], [17, 10, 1]), np.interp(np.linspace(0, 1, 12), [0, .5, 1], [6, 4, .8])], 1), tuple(np.cross(d, V(0, 0, 1))), 12)
    mucchio(p, GOLA, 176, 470, 26, H=22); mucchio(p, ACID, 128, 498, 5, H=7)
    cima.v = [cima.pos() - V(0, 0, 235)]; meglio = None
    for gra in (-36,):   # fra due zampe (provate tutte: qui sta piu' bassa)
        for r in (320, 350):
            for incl in (104, 118): R = Rz(gra) @ Ry(incl); q = posa(cima, p, R, (r * math.cos(math.radians(gra)), r * math.sin(math.radians(gra))), dentro=10); meglio = (q[2], R, q) if meglio is None or q[2] < meglio[0] else meglio
    print("POSA cima", meglio[0]); p.join(cima, R=meglio[1], t=meglio[2])
    for i in (1, 2):   # pezzi di zampa a terra, fra un moncone e l'altro
        Q, a = zampa(i); s = (Q[36:54] - Q[45]) * .58; q = Pezzo(); loft(q, CHITV, s, np.interp(np.linspace(0, 1, 18), [0, .1, .5, .9, 1], [12, 31, 27, 21, 5]), (1, 0, 0), 26, exp=2.3, disp=lambda t, th: 1 + .10 * np.sin(t * 30) + .05 * np.sin(th * 3)); D_ = unit(s[-1] - s[0]); aa = math.radians(72 * i); w = V(-math.sin(aa), math.cos(aa), -.05); R = verso(w) @ verso(D_).T; p.join(q, R=R, t=posa(q, p, R, (352 * math.cos(aa), 352 * math.sin(aa)), dentro=8))
    for i in range(34): a, r = g.uniform(0, 2 * PI), g.uniform(200, 425); s = g.uniform(8, 24); z = -70 + 200 * math.sin(min(1, (446 - r) / 376 * 1.15) * PI / 2) ** 1.4 + 6; ball(p, (CERAV, CARNE, ACID, LARVA)[i % 4], P2(a, r, z), (s * 1.3, s, s * .6), Rz(g.uniform(0, 360)), seg=14, ring=9, disp=lambda d: 1 + .16 * math.sin(d[0] * 7 + d[1] * 5))
    return brucia(p, .62, .22)


ROTTI = {"R": R_Rotto, "O": O_Rotto, "V": V_Rotto}


def celle(p, t=(0, 0, 0)):
    """I cubetti da 25 cm toccati dal modello."""
    P = p.pos() + V(*t); T = np.array([(q[0], q[k], q[k + 1]) for q in p.f for k in range(1, len(q) - 1)]); A, B, C = P[T[:, 0]], P[T[:, 1]], P[T[:, 2]]; out = set(); L = np.maximum(np.linalg.norm(B - A, axis=1), np.maximum(np.linalg.norm(C - A, axis=1), np.linalg.norm(C - B, axis=1)))
    for lim0, lim1, n in ((0, 9, 1), (9, 30, 3), (30, 100, 10), (100, 1e9, 60)):
        m = (L >= lim0) & (L < lim1)
        if not m.any(): continue
        for i in range(n + 1):
            for j in range(n + 1 - i): X = np.floor((A[m] * (1 - (i + j) / n) + B[m] * i / n + C[m] * j / n) / 25.0).astype(int); out.update(map(tuple, np.unique(X, axis=0)))
    return {c for c in out if c[2] >= -8}


def scrivi(nome, S, f):
    """Colonne x, y, da z, quanti: numeri in fila."""
    r = []
    for x, y in sorted({(a, b) for a, b, _ in S}):
        zs = sorted(c for a, b, c in S if (a, b) == (x, y)) if False else COL[(x, y)]
        i = 0
        while i < len(zs):
            j = i
            while j + 1 < len(zs) and zs[j + 1] - zs[j] <= 2: j += 1
            r += [x, y, zs[i], zs[j] - zs[i] + 1]; i = j + 1
    f.write("\t// %d cubetti\n\tstatic const int8 %s[] = {\n" % (len(S), nome)); [f.write("\t\t" + ",".join(map(str, r[i:i + 64])) + ",\n") for i in range(0, len(r), 64)]; f.write("\t};\n")


COL = {}
def rot_main():
    a = sys.argv[sys.argv.index("--") + 1:]; modo, chi, out = a[:3]; os.makedirs(out, exist_ok=True); clear()
    if modo == "celle":
        GB.scolpisci = lambda p, *a, **k: p; intero = set(); print("CELLE", chi)
        for n, f in PEZZI[chi].items():
            if not n.startswith("Saette"): intero |= celle(f(), SNODI.get(n, V(0, 0, 0)))
        with open(os.path.join(out, "celle_%s.inl" % chi), "w", newline="\n") as f:
            for nome, S in (("Celle%s" % chi, intero), ("CelleRotte%s" % chi, celle(ROTTI[chi]()))):
                COL.clear(); [COL.setdefault((x, y), []).append(z) for x, y, z in sorted(S)]; scrivi(nome, S, f); print("CELLE", nome, len(S))
        return
    p = ROTTI[chi](); print("PEZZO", chi, "Rotto", "triangoli", sum(len(f) - 2 for f in p.f), flush=True)
    if modo == "fbx": o = to_object(finish(p, ao_rays=20, ao_dist=70), "SM_GEN_%s_Rotto" % chi); GB.leggero(o, 170000); export_fbx([o], out); return
    foto_di([(p, E3, V(0, 0, 0), 1.0)], os.path.join(out, "ROTTO_%s.png" % chi), (0, 0, 200), 1750, yaw=30, pitch=24, size=(1400, 1000), ao=6)


if __name__ == "__main__": rot_main()

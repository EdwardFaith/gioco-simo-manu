# EYE IN THE SKY - (Claude di Manu) QUELLO CHE I MOSTRI GIGANTI TI TIRANO ADDOSSO (AEyeBeast::AddRocks): prima erano palle di cubi in vista.
#   MAS_Calcinaccio: un pezzo di palazzo strappato (cemento, mattoni, ferri piegati)     MAS_Ghiaccio: un grappolo di cristalli
#   MAS_Lava: placche di roccia nera sul fuoco                                            MAS_Uova: la sacca del verme d'ossa, uova accese dentro la membrana
#   MAS_Acido, MAS_AcidoV: la bolla d'acido (verde: la Regina; viola: la Manta), con la coda di gocce
# Misure vere in cm, origine al centro: i massi hanno raggio ~190 (cubetti da 42), le bolle ~115 (cubetti da 26).
# Uso: blender -b --factory-startup --python Tools/massi_blender.py -- <cartella fbx> [foto.png]
import sys, os, math, bpy
from mathutils import Vector, noise
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *

CEMENTO = Mat((0.27, 0.25, 0.225), 0.92, 0.0, edge=(0.5, 0.47, 0.42), var=0.4)
MATTONE = Mat((0.34, 0.11, 0.065), 0.9, 0.0, edge=(0.5, 0.25, 0.17), var=0.35)
FERRO = Mat((0.16, 0.085, 0.05), 0.75, 0.6, edge=(0.4, 0.3, 0.22), var=0.4)
GHIACCIO = Mat((0.34, 0.56, 0.72), 0.12, 0.0, glow=0.05, edge=(0.85, 0.95, 1.0), var=0.3)
NEVE = Mat((0.72, 0.8, 0.88), 0.85, 0.0, var=0.12)
CROSTA = Mat((0.045, 0.036, 0.034), 0.85, 0.05, edge=(0.2, 0.12, 0.09), var=0.4)
FUOCO = Mat((1.0, 0.26, 0.03), 0.5, 0.0, glow=0.75, var=0.3)
GELO_UOVO = Mat((0.12, 0.27, 0.025), 0.10, 0.0, glow=0.09, var=0.12)
MEMBRANA = Mat((0.20, 0.045, 0.035), 0.28, 0.0, edge=(0.42, 0.14, 0.10), var=0.4, groove=0.7)
OSSO = Mat((0.55, 0.5, 0.40), 0.6, 0.0, edge=(0.75, 0.7, 0.58), var=0.25)


def dirs(n, seme=0):
    """n direzioni sparse bene sulla sfera."""
    g = PI * (3 - math.sqrt(5)); r = []
    for i in range(n):
        z = 1 - 2 * (i + 0.5) / n; a = i * g + seme
        r.append(V(math.cos(a) * math.sqrt(1 - z * z), math.sin(a) * math.sqrt(1 - z * z), z))
    return r


def sfera(p, mat, c, fr, fs=None, N=24, luce=False):
    """Una palla fatta di sei facce (niente poli): fr(dir) -> raggio, fs(dir) -> quanto e' chiara."""
    ids, vs, sh, F = {}, [], [], []; g = np.linspace(-1, 1, N + 1); c = V(*c)
    def vert(q):
        k = tuple(np.round(q, 5))
        if k not in ids:
            d = q / np.linalg.norm(q); ids[k] = len(vs); vs.append(c + d * fr(d)); sh.append(1.0 if fs is None else fs(d))
        return ids[k]
    for a in range(3):
        for s in (-1.0, 1.0):
            for i in range(N):
                for j in range(N):
                    q = []
                    for u, w in ((g[i], g[j]), (g[i + 1], g[j]), (g[i + 1], g[j + 1]), (g[i], g[j + 1])):
                        x = np.zeros(3); x[a] = s; x[(a + 1) % 3] = math.tan(u * PI / 4); x[(a + 2) % 3] = math.tan(w * PI / 4); q.append(vert(x))
                    F.append(q if s > 0 else q[::-1])
    p.add(np.array(vs), F, mat, np.array(sh))
    if luce: p.d[-1][:, 0] = mat.glow * np.clip(sh, 0.15, 2.2)   # la luce sta dove e' chiaro, il bordo resta scuro


def nn(d, f, o=0.0):
    return noise.noise(Vector((d[0] * f + o, d[1] * f + o * 1.7, d[2] * f - o)))


def tagliata(seme, R, n=12, quota=(0.70, 0.95), ruvido=1.0, piani=()):
    rng = np.random.default_rng(seme); T = [unit(rng.normal(0, 1, 3)) for _ in range(n)]; Q = list(rng.uniform(quota[0], quota[1], n))
    for v, h in piani: T.append(unit(V(*v))); Q.append(h)
    def f(d):
        r = 1.0
        for t, h in zip(T, Q):
            c = float(d @ t)
            if c > 1e-3: r = min(r, h / c)
        return R * r * (1 + ruvido * (0.09 * nn(d, 2.2, seme) + 0.045 * nn(d, 6.0, seme) + 0.02 * nn(d, 15.0, seme)))
    return f


def Calcinaccio():
    p = Pezzo(); rng = np.random.default_rng(3)
    # un pezzo di solaio e di muro: facce dritte di getto, spigoli spaccati
    sfera(p, CEMENTO, (0, 0, 0), tagliata(3, 236, 8, (0.80, 0.98), 0.35, [((1, 0.1, 0), 0.46), ((-1, 0, 0.1), 0.62), ((0, 1, 0.12), 0.66), ((0.1, -1, 0), 0.60), ((0, 0.1, 1), 0.56), ((0, 0, -1), 0.60)]), lambda d: 0.8 + 0.5 * nn(d, 9, 2), N=46)
    # un angolo di muro ancora attaccato: corsi di mattoni sfalsati
    B = rot(0, 5.7, 0)
    for strato in range(2):
        for k in range(8):
            for i in range(-3, 4):
                if rng.random() < 0.10 + 0.07 * abs(i) + 0.05 * abs(k - 3) + 0.25 * strato: continue
                q = B @ V(112 + strato * 26 + rng.uniform(-2, 2), i * 51 + (k % 2) * 25 - 12, -104 + k * 28)
                box(p, MATTONE, q, (30, 48, 25), R=B, bev=0.12)
    for d in dirs(11, 0.7):   # i ferri del cemento armato, piegati
        a = d * 140; e = d * rng.uniform(205, 262); u = unit(np.cross(d, V(0.3, 0.5, 0.8)))
        tube(p, FERRO, spline([a, d * 190, e + u * rng.uniform(-46, 46), e + u * rng.uniform(-70, 70) + V(0, 0, -20)], 9), 4.6, 4.0, 6)
    for d in dirs(9, 2.1): sfera(p, CEMENTO, d * 150, tagliata(int(d[0] * 50 + 90), 52, 9, (0.55, 0.9), 0.4), N=10)
    return p


def Ghiaccio():
    p = Pezzo(); rng = np.random.default_rng(8)
    sfera(p, GHIACCIO, (0, 0, 0), tagliata(12, 128, 16, (0.75, 0.95), 0.5), lambda d: 0.55 + 0.5 * abs(nn(d, 3.0, 4)), N=22)
    for i, d in enumerate(dirs(30, 0.4)):   # i cristalli: prismi a sei facce con la punta storta
        L = rng.uniform(150, 232) if i % 3 else rng.uniform(222, 262); r = rng.uniform(20, 40); d = unit(d + rng.normal(0, 0.16, 3))
        u = unit(np.cross(d, V(0.2, 0.3, 0.93))); w = np.cross(d, u); vs, F, s = [], [], []
        for t, k in ((40, 0.8), (L * 0.72, 1.0)):
            for j in range(6):
                a = j * PI / 3 + i; vs.append(d * t + (u * math.cos(a) + w * math.sin(a)) * r * k); s.append(0.35 if t == 40 else 0.95)
        vs.append(d * L + (u * rng.uniform(-0.5, 0.5) + w * rng.uniform(-0.5, 0.5)) * r); s.append(1.7)
        for j in range(6): F += [(j, (j + 1) % 6, 6 + (j + 1) % 6, 6 + j), (6 + j, 6 + (j + 1) % 6, 12)]
        F.append((5, 4, 3, 2, 1, 0)); p.add(np.array(vs), F, GHIACCIO, np.array(s))
    for d in dirs(12, 1.9):
        if d[2] > -0.2: sfera(p, NEVE, d * 118, lambda q, d=d: 40 * (1 + 0.25 * nn(q, 2.5, d[0] * 9)), N=8)
    return p


def Lava():
    p = Pezzo(); C = dirs(34, 0.2); rng = np.random.default_rng(5); C = [unit(c + rng.normal(0, 0.10, 3)) for c in C]
    sfera(p, FUOCO, (0, 0, 0), lambda d: 160 * (1 + 0.05 * nn(d, 4, 2)), lambda d: 0.45 + 0.9 * max(0.0, 0.5 + nn(d, 2.4, 6)), N=30)
    H = rng.uniform(176, 214, len(C))
    def crosta(d):   # le placche: alte in mezzo, al bordo scendono sotto il fuoco (li' si vede la spaccatura)
        k = np.array([float(d @ c) for c in C]); i = np.argsort(-k)[:2]; e = math.acos(min(1, k[i[1]])) - math.acos(min(1, k[i[0]])); e += 0.05 * nn(d, 7, 3)
        t = max(0.0, min(1.0, (e - 0.035) / 0.10)); t = t * t * (3 - 2 * t)
        return 140 + (H[i[0]] - 140) * t + t * (9 * nn(d, 5, 1) + 5 * nn(d, 13, 1))
    sfera(p, CROSTA, (0, 0, 0), crosta, N=58)
    return p


def Uova():
    p = Pezzo(); rng = np.random.default_rng(11)
    sfera(p, MEMBRANA, (0, 0, 0), lambda d: 132 * (1 + 0.13 * nn(d, 2.2, 5)), N=20)
    for i, d in enumerate(dirs(26, 0.9)):   # le uova: gelatina scura al bordo, il tuorlo acceso dentro e l'ombra della larva
        r = rng.uniform(44, 62); c = d * (190 - r * 0.72); o = i * 3.7; larva = unit(d + rng.normal(0, 0.35, 3))
        def chiaro(q, o=o, larva=larva):
            t = float(q @ larva); y = max(0.0, (t - 0.35) / 0.65)
            return 0.16 + 2.8 * y * (0.12 if 0.80 < t + 0.10 * nn(q, 5, o) < 0.93 else 1.0) + 0.35 * max(0.0, nn(q, 4, o))
        sfera(p, GELO_UOVO, c, lambda q, r=r, o=o: r * (1 + 0.06 * nn(q, 2.0, o)), chiaro, N=12, luce=True)
    D = dirs(26, 0.9)
    for i in range(26):   # la membrana tesa tra un uovo e l'altro: vene e tendini che le legano
        k = np.argsort([-float(D[i] @ q) for q in D])[1:4]
        for j in k:
            if j < i: continue
            m = unit(D[i] + D[j]); s = unit(np.cross(D[i], D[j])); tube(p, MEMBRANA, spline([m * 128 - s * 70, m * 168 - s * 26, m * 172 + s * 24, m * 128 + s * 68], 9), 9, 7, 7)
    for d in dirs(9, 2.4): IB.spike(p, OSSO, d * 120, d * rng.uniform(205, 236), 11)
    return p


def Acido(viola=False):
    m = Mat((0.30, 0.06, 0.42) if viola else (0.26, 0.42, 0.03), 0.06, 0.0, glow=0.10, var=0.08)
    p = Pezzo(); rng = np.random.default_rng(21 + viola)
    sfera(p, m, (0, 0, 0), lambda d: 98 * (1 + 0.22 * nn(d, 1.7, 8) + 0.05 * nn(d, 5, 8)) * (1 + 0.55 * max(0.0, -d[0]) ** 3), lambda d: 0.28 + 2.6 * max(0.0, nn(d, 2.3, 3)) + 0.8 * max(0.0, d[0]) ** 3, N=26, luce=True)
    for d in dirs(20, 0.3):   # le bolle in superficie
        r = rng.uniform(9, 24); sfera(p, m, d * (100 + 6 * rng.random()), lambda q, r=r: r, lambda q, d=d: 0.5 + 1.6 * max(0.0, float(q @ d)) ** 4, N=6)
    for k in range(14):       # la coda di gocce (dietro: -X)
        t = k / 13.0; r = 26 * (1 - t) + 5; c = V(-118 - 150 * t, rng.uniform(-46, 46) * (1 - 0.4 * t), rng.uniform(-46, 46) * (1 - 0.4 * t))
        sfera(p, m, c, lambda q, r=r: r * (1 + 0.6 * max(0.0, -q[0]) ** 2), lambda q: 0.6 + 0.9 * max(0.0, q[2]), N=6)
    return p


CAT = {"MAS_Calcinaccio": (Calcinaccio, 14000), "MAS_Ghiaccio": (Ghiaccio, 6000), "MAS_Lava": (Lava, 14000), "MAS_Uova": (Uova, 18000), "MAS_Acido": (Acido, 8000), "MAS_AcidoV": (lambda: Acido(True), 8000)}
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; clear()
    O = [IB.oggetto(k) for k in CAT]
    IB.esporta(O, os.path.abspath(a[0]))
    if len(a) > 1:
        for i, o in enumerate(O): o.location = [0, (i % 3 - 1) * 5.2, (0.5 - i // 3) * 5.0]
        IB.photo(os.path.abspath(a[1]), (0, 0, 0), 2300, yaw=25.0, pitch=14, size=(1500, 1000), sky=(0.1, 0.11, 0.14), samples=16)


if __name__ == "__main__": main()

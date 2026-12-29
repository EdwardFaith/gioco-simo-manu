# EYE IN THE SKY - (Claude di Manu) I BANDITI: sagome nere con la testa a margherita (chiesto da Manu il 28/12).
#
# Il corpo e' quello umano di umani_blender (stesse origini di P_*), nero e liscio come gomma, con le radici del fiore che gli
# scendono dal collo sul petto e sulle spalle. La testa e' un fiore vero: stelo, calice, disco di fiorellini, due giri di petali.
#   MG_Busto  MG_Braccio[S] MG_Avambraccio[S] MG_Coscia[S] MG_Stinco[S]  MG_Braccia (col fucile, per la folla)
#   MG_Testa (stelo e disco)   MG_Petali / MG_PetaliB (appassiti) / MG_PetaliR (rossi: saltano al primo colpo)
#   MG_Fiore / MG_FioreB / MG_FioreR (testa e petali insieme, per la folla)   MG_Lama (la mannaia)
# Uso: blender -b --factory-startup --python Tools/margherite_blender.py -- <cartella fbx> [cartella foto] [nomi... | foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import umani_blender as UM
from modelli_lib import *
from mathutils import noise

NERO = Mat((0.0125, 0.0115, 0.0135), 0.52, 0.0, edge=(0.035, 0.033, 0.038), var=0.3, groove=0.5)
RADICE = Mat((0.020, 0.019, 0.021), 0.36, 0.0, edge=(0.06, 0.06, 0.062), var=0.3)
STELO = Mat((0.018, 0.030, 0.014), 0.50, 0.0, edge=(0.05, 0.075, 0.035), var=0.4)
BIANCO = Mat((0.80, 0.785, 0.735), 0.62, 0.0, var=0.10)
SPORCO = Mat((0.52, 0.47, 0.37), 0.75, 0.0, var=0.35)
ROSSO = Mat((0.42, 0.018, 0.016), 0.55, 0.0, var=0.25)
GIALLO = Mat((0.80, 0.44, 0.030), 0.72, 0.0, var=0.30)
BRUNO = Mat((0.24, 0.095, 0.012), 0.80, 0.0, var=0.30)
FERRO = Mat((0.17, 0.165, 0.16), 0.38, 0.9, edge=(0.42, 0.41, 0.40), var=0.4)
CUOIO = Mat((0.05, 0.028, 0.016), 0.7, 0.0, var=0.3)
CENTRO = V(5.0, 0.0, 22.0)      # il mezzo del fiore, dal collo
SU = math.radians(7.0)          # guarda appena in alto
AVANTI = V(math.cos(SU), 0, math.sin(SU)); ALTO = V(-math.sin(SU), 0, math.cos(SU)); LATO = V(0, 1, 0)
_c = {}


def pelle():
    """La pelle nera: il corpo vero senza testa, lisciato (le mani no)."""
    if "pelle" not in _c:
        c = UM.corpo(); mp = np.full(len(c.V), -1)
        for m in (4, 5, 1, 0): mp[np.unique(c.F[c.M == m])] = m
        c.M_punto = mp
        r = np.hypot((c.V[:, 0] + 1.3) * 0.9, c.V[:, 1]); via = (c.M_punto == 1) & (c.V[:, 2] > 157)
        F, P, G = UM.prendi(UM.saldato(c), (c.M_punto >= 0) & (c.M_punto <= 1) & ~via, c.V, c.G)
        mano = np.clip((P[:, 2] - c.giunti["polsoD"][2]) / 6, 0, 1); mano = np.where(G[:, 3] > 0.4, mano, 1.0)
        Q = UM.liscia(P, F, 0.5, 14, np.clip(mano, 0.05, 1)); N = UM.normali(Q, F)
        n = np.array([noise.noise(Vector(q * 0.16)) for q in Q])
        magro = -0.95 * np.clip(mano, 0, 1) * np.clip((P[:, 2] - 14) / 10, 0, 1)      # piu' sottile di un uomo: una sagoma
        s = UM.Strato(Q + N * (0.10 + magro + 0.12 * n)[:, None], F, G, NERO); _c["pelle"] = s
    return _c["pelle"]


def scarpa(p):
    c = UM.corpo(); st = UM.stivali(c, NERO, NERO, alto=15.0, off=0.7); UM.taglia(p, st, "stinco", orlo=0.6)


def pezzo(k):
    if k not in _c:
        p = Pezzo(); UM.taglia(p, pelle(), k, orlo=0.8)
        # le giunture: una palla nera dentro, cosi' piegandosi non si apre mai un buco
        g = {"braccio": 5.5, "avambraccio": 3.7, "coscia": 7.1, "stinco": 4.7}.get(k)
        if g: ball(p, NERO, (0, 0, 0), g, seg=24, ring=16)
        if k == "stinco": scarpa(p)
        if k == "busto":
            for s in (1, -1): ball(p, NERO, UM.SPALLA * V(1, s, 1) + V(0.2, -1.6 * s, -0.4), 6.1, seg=26, ring=18)
            radici(p)
        _c[k] = p
    return _c[k]


def radici(p):
    """Le radici del fiore: escono dal collo, si dividono e scendono sul petto, sulla schiena e sulle spalle."""
    bt = UM.bvh_parte(pelle(), [0, 1], destra=False, soglia=0.5); o = V(0, 0, 96); q = Pezzo(); rng = np.random.RandomState(5)
    for i in range(13):
        a = 2 * PI * (i + rng.uniform(-0.25, 0.25)) / 13; giu = rng.uniform(16, 38) * (1.0 if abs(math.sin(a)) < 0.8 else 0.35)
        P = [V(-1.3 + 6 * math.cos(a), 6 * math.sin(a), 156)]
        for t in np.linspace(0.2, 1, 6):
            r = 7 + 9 * min(1, t * 1.6); b = a + rng.uniform(-0.16, 0.16)
            P.append(V(r * math.cos(b) - 1, r * 1.1 * math.sin(b), 153 - giu * t ** 1.2))
        Q = UM.sulla(bt, P, 0.12, 26); w = 0.95 * rng.uniform(0.75, 1.15); tube(q, RADICE, Q, w, 0.12, 7)
        for k in (8, 14):
            b = a + rng.choice((-1, 1)) * rng.uniform(0.25, 0.5); s = Q[k]
            e = V(13 * math.cos(b), 14 * math.sin(b), s[2] - rng.uniform(6, 13)); tube(q, RADICE, UM.sulla(bt, [s, (s + e) / 2 + rng.normal(size=3) * 0.8, e], 0.08, 14), w * 0.5, 0.1, 6)
    p.join(q, None, -o)


def fiore(p, x, r, f): return CENTRO + AVANTI * x + (LATO * math.cos(f) + ALTO * math.sin(f)) * r


def testa():
    p = Pezzo(); rng = np.random.RandomState(3)
    # lo stelo, a coste, che esce dal collo e piega in avanti
    st = spline([V(-1.0, 0, -5), V(-2.2, 0, 3), V(-3.6, 0, 11), V(-3.2, 0, 18), CENTRO - AVANTI * 4.0], 26)
    tube(p, STELO, st, 3.7, 2.5, 20)
    for i in range(7):
        a = 2 * PI * i / 7; tube(p, STELO, [q + (LATO * math.cos(a) + V(1, 0, 0) * math.sin(a)) * (3.3 - 1.0 * k / len(st)) for k, q in enumerate(st)], 0.55, 0.4, 6)
    # il calice: brattee a scaglie dietro
    for giro, (n, r0, r1, x) in enumerate(((13, 3.0, 9.6, -1.7), (11, 2.4, 7.4, -2.8))):
        for i in range(n):
            f = 2 * PI * (i + 0.5 * giro) / n
            def fn(u, v, f=f):
                r = r0 + (r1 - r0) * u; w = 2.3 * math.sin(PI * min(1, 0.25 + 0.75 * u)) ** 0.7 + 0.15; g = f + (v - 0.5) * 2 * w / max(r, 2.0) * 0.5
                P = fiore(p, x + 1.5 * u * u - 0.9 * (1 - u), r, g); N = unit(-AVANTI + (LATO * math.cos(g) + ALTO * math.sin(g)) * 0.25); return P, N
            grid_plate(p, STELO, fn, 7, 5, 0.35, puff=0.25)
    # il disco: una cupola coperta di fiorellini a spirale, scura e infossata nel mezzo
    D = 8.6; h = lambda r: 2.7 * (1 - (r / D) ** 2.6) - 1.5 * math.exp(-(r / 2.6) ** 2)
    R = np.stack([LATO, ALTO, AVANTI], 1)
    def fondo(u, v):
        r = 0.02 + D * u; g = 2 * PI * v; return fiore(p, h(r) - 0.3, r, g), AVANTI
    grid_plate(p, BRUNO, fondo, 12, 36, 0.5)
    for i in range(330):
        r = D * 0.985 * math.sqrt((i + 0.5) / 330); g = i * PI * (3 - math.sqrt(5)); s = 0.24 + 0.16 * (r / D)
        t = min(1, max(0, (r / D - 0.22) / 0.4)); m = Mat(tuple(BRUNO.col * (1 - t) + GIALLO.col * t * rng.uniform(0.8, 1.15)), 0.75, 0.0, var=0.2)
        ball(p, m, fiore(p, h(r) + 0.15 + rng.uniform(0, 0.25), r, g), (s * 1.0, s * 1.0, s * 1.9), R=R, seg=6, ring=5)
    return p


def petali(mat, seme=1, guasti=0.0):
    p = Pezzo(); rng = np.random.RandomState(seme)
    for giro, (n, x, lung, largo, alza) in enumerate(((19, -0.2, 14.0, 2.75, 1.6), (17, -1.0, 15.2, 2.9, -0.6))):
        for i in range(n):
            if rng.uniform() < guasti * 0.45: continue                      # caduto
            f = 2 * PI * (i + 0.5 * giro + rng.uniform(-0.13, 0.13)) / n; L = lung * rng.uniform(0.9, 1.07) * (1 - guasti * rng.uniform(0, 0.35)); W = largo * rng.uniform(0.92, 1.08)
            cade = rng.uniform(-0.6, 0.8) + (guasti * rng.uniform(0, 7.0)); gira = rng.uniform(-0.22, 0.22) * (1 + 2 * guasti); fr = rng.uniform(0, 6)
            r_, t_ = LATO * math.cos(f) + ALTO * math.sin(f), -LATO * math.sin(f) + ALTO * math.cos(f)
            def fn(u, v):
                s = 2 * v - 1; w = W * (0.42 + 0.58 * math.sin(PI * min(1.0, 0.12 + 0.62 * u))) * (1 - max(0, (u - 0.86) / 0.14) ** 2.2 * 0.72)
                tacca = 0.55 * math.cos(3 * PI * s) * max(0, (u - 0.8) / 0.2)                                            # la punta a tre denti
                xx = x + alza * math.sin(PI * 0.5 * u) - (0.9 + cade) * u ** 2.2 + 0.55 * s * s * (1 - 0.5 * u) + 0.13 * math.cos(s * 9.0) * (0.4 + 0.6 * u) + 0.22 * math.sin(u * 7 + fr) * s + gira * s * u * W
                P = CENTRO + AVANTI * xx + r_ * (6.6 + L * u + tacca) + t_ * (w * s)
                return P, unit(AVANTI + t_ * (-0.35 * s))
            M = mat if rng.uniform() > guasti * 0.5 else Mat(tuple(mat.col * V(0.55, 0.45, 0.33)), 0.85, 0.0, var=0.4)
            grid_plate(p, M, fn, 13, 9, 0.16, shade=lambda u, v: (0.62 + 0.38 * min(1, u * 2.6)) * (0.90 + 0.10 * math.cos((2 * v - 1) * 9.0)) * (1 - 0.35 * guasti * max(0, (u - 0.7) / 0.3)))
    return p


def fiore_intero(mat, seme, guasti): p = Pezzo(); p.join(testa()); p.join(petali(mat, seme, guasti)); return p


def braccia():
    from soldati_blender import braccia_u
    return braccia_u(pezzo("braccio"), pezzo("avambraccio"))


def lama():
    """La mannaia: impugnata in un pugno che pende, la lama in avanti e in giu'. Origine: il palmo."""
    p = Pezzo(); cyl(p, CUOIO, (-7, 0, 0), (7, 0, 0), 1.35, 1.25, 14)
    for x in (-6, -3, 0, 3, 6): cyl(p, FERRO, (x - 0.35, 0, 0), (x + 0.35, 0, 0), 1.5, 1.5, 14)
    def fn(u, v): return V(7 + 31 * u, 0, 1.8 - (10.5 + 2.0 * math.sin(PI * u)) * v + 0.5 * math.sin(u * 23) * (v > 0.95)), V(0, 1, 0)
    for s in (1, -1): grid_plate(p, FERRO, lambda u, v, s=s: (fn(u, v)[0], V(0, s, 0)), 24, 10, 0.42, shade=lambda u, v: 1.5 if v > 0.85 else 0.75 + 0.25 * math.sin(u * 40 + v * 9) ** 2)
    return p


ARTI = {"Braccio": 4500, "Avambraccio": 7000, "Coscia": 4500, "Stinco": 7000}
PEZZI = {"MG_Busto": (lambda: pezzo("busto"), 22000), "MG_Testa": (testa, 17000), "MG_Petali": (lambda: petali(BIANCO, 1), 12000), "MG_PetaliB": (lambda: petali(SPORCO, 4, 0.55), 11000), "MG_PetaliR": (lambda: petali(ROSSO, 9, 0.15), 12000),
         "MG_Fiore": (lambda: fiore_intero(BIANCO, 1, 0.0), 22000), "MG_FioreB": (lambda: fiore_intero(SPORCO, 4, 0.55), 21000), "MG_FioreR": (lambda: fiore_intero(ROSSO, 9, 0.15), 22000), "MG_Braccia": (braccia, 16000), "MG_Lama": (lama, 2500)}
for _n, _t in ARTI.items():
    PEZZI["MG_" + _n] = ((lambda n: (lambda: pezzo(n.lower())))(_n), _t); PEZZI["MG_" + _n + "S"] = ((lambda n: (lambda: mirror(pezzo(n.lower()))))(_n), _t)


def tutto(mat, seme, guasti):
    p = Pezzo(); p.join(pezzo("busto"), None, V(0, 0, 96)); p.join(fiore_intero(mat, seme, guasti), None, V(0, 0, 96) + UM.COLLO); p.join(braccia(), None, V(0, 0, 96 + UM.SPALLA[2]))
    for s in (1, -1):
        a, b = (pezzo("coscia"), pezzo("stinco")); a, b = (a, b) if s > 0 else (mirror(a), mirror(b)); p.join(a, None, V(2.7, s * 11.1, 97.6)); p.join(b, None, V(2.7, s * 11.1, 50.8))
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; nomi = a[2:] or list(PEZZI)
    if "foto" in nomi:
        nomi.remove("foto")
        for t, arg in (("bianca", (BIANCO, 1, 0.0)), ("vecchia", (SPORCO, 4, 0.55))):
            clear(); p = tutto(*arg); finish(p, 5, ao_dist=20.0, salto=4); o = IB.to_obj(p, t); o.data.materials.append(IB.mat_foto())
            for n, look, dist, yaw, pitch in (("intero", (0, 0, 100), 430, 25, 4), ("busto", (0, 0, 160), 150, 30, 4)): IB.photo(os.path.abspath(os.path.join(a[1], "MG_%s_%s.png" % (t, n))), look, dist, yaw=yaw, pitch=pitch, size=(620, 760))
    for n in nomi:
        clear(); fn, tri = PEZZI[n]; q = Pezzo(); q.join(fn()); finish(q, 8, ao_dist=20.0); o = IB.to_obj(q, "SM_" + n); n0 = IB.decima(o, tri); print("MARGHERITE", o.name, n0, "triangoli", flush=True); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0]))


if __name__ == "__main__": main()

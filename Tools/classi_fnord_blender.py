# EYE IN THE SKY - (Claude di Simo) LE TRE CLASSI DEI FNORD (disegni approvati da Simo il 27/12/2026).
#   QR_ LA REGINA: la corona di corna, l'addome enorme con le uova che si rompono, chele larghe, zampe tozze.
#   QV_ LA VEDOVA: sottile, due falci lunghissime, il manto di seta.
#   QP_ IL PARASSITA: piccolo, gobbo, tentacoli al posto delle falci, addosso i pezzi delle corazze degli altri (ferro dei Seguaci, marmo dei Fedeli).
# Sotto i gusci c'e' la madre spolpata (Tools/cacciatrice_blender.py: costole, tendini, larve). Le origini sono i suoi snodi, moltiplicati per la
# scala della classe (SCALA: la stessa che usa Net/EyeAvatar).
# Uso: blender -b --factory-startup --python Tools/classi_fnord_blender.py -- <cartella fbx> <cartella foto> [QR QV QP] [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import cacciatrice_blender as CA
import vedova_blender as VE
import statua_blender as ST
from modelli_lib import *
import modelli_lib as ML
import dettagli_lib as DE
from cacciatrice_blender import CARNE, SETA, LACCA, LACCA_C, OSSO, TEND, ACIDO, PELLE, LARVA, BUIO, SY, COLLO, SPALLA, GOMITO, VITA, gocciola

SCALA = {"QR": V(1.12, 1.18, 1.12), "QV": V(0.92, 0.74, 1.14), "QP": V(0.80, 0.86, 0.74)}
VENTRE = {"QR": 1.62, "QV": 0.72, "QP": 0.62}
TINTA = {"QR": V(1.45, 0.80, 0.72), "QV": V(0.50, 0.52, 0.62), "QP": V(1.25, 1.05, 0.62)}      # rosso cupo, nero lucido, giallo malato
VELO = Mat((0.62, 0.64, 0.60), 0.35, 0.0, edge=(0.85, 0.86, 0.82), var=0.25, groove=0.6)
FERRO_R = Mat((0.30, 0.055, 0.035), 0.5, 0.35, edge=(0.50, 0.42, 0.36), var=0.4, groove=0.8)
ML.FINEZZA[0] = 1.2


def tinto(k, q, s=1.0, R=None, t=None):
    """Un pezzo della madre con la scala e il colore della classe (l'osso, la carne e l'acido restano loro)."""
    p = Pezzo().join(q, R, t, s)
    C = p.c[0]
    for a, b, m in p.mats:
        if any(m is x for x in (LACCA, LACCA_C, VE.CHIT, VE.CHIT_C)): C[a:b] = np.clip(C[a:b] * TINTA[k], 0, 0.9)
    return p


def corno(p, o, d, L, r, su=(0, 0, 0.5), mat=OSSO):
    o, d, su = V(*o), unit(V(*d)), V(*su); P = spline([o, o + d * L * 0.4 + su * L * 0.16, o + d * L * 0.75 + su * L * 0.5, o + d * L * 0.95 + su * L], 22); u = np.linspace(0, 1, 22)
    loft(p, mat, P, r * (1 - u) ** 0.8 * (1 + 0.10 * np.abs(np.sin(u * 34))) + 0.06, (0.2, 1, 0.1), 12); return P


def uovo(p, o, n, r, seme):
    """Un uovo morbido: il guscio bagnato, le vene, e dentro la larva scura."""
    n = unit(n); rg = np.random.RandomState(seme); t = unit(np.cross(n, V(0.3, 0.2, 1))); b = np.cross(n, t); R = np.stack([t, b, n], 1); c = o + n * r * 0.75
    ball(p, PELLE, c, (r, r, r * 1.35), R, 22, 16, lambda d: 1 + 0.03 * math.sin(d[0] * 9 + seme) * math.sin(d[2] * 8)); ball(p, ACIDO, c + n * r * 1.02, (r * 0.42, r * 0.42, r * 0.36), R, 14, 8)
    for i in range(7): a = rg.uniform(0, 2 * PI); tube(p, TEND, [c + R @ (V(math.cos(a + j * 0.16) * math.sin(w), math.sin(a + j * 0.16) * math.sin(w), 1.35 * math.cos(w)) * r * 1.02) for j, w in enumerate((2.5, 2.0, 1.5, 1.0, 0.6))], 0.42, 0.08, 5, 14)
    ring_tube(p, CARNE, [o + n * r * 0.1 + (t * math.cos(a) + b * math.sin(a)) * r * 0.96 for a in np.linspace(0, 2 * PI, 22, endpoint=False)], r * 0.16)


class Base:
    """I pezzi in comune, ognuno alla scala della sua classe."""
    def __init__(self, k): self.k = k; self.s = SCALA[k]; self.v = VENTRE[k]
    def corpo(self): return tinto(self.k, CA.uno(CA.corpo), self.s)
    def guscio_petto(self): return tinto(self.k, CA.uno(CA.guscio_petto), self.s)
    def guscio_dorso(self): return tinto(self.k, CA.uno(CA.guscio_dorso), self.s)
    def guscio_anche(self): return tinto(self.k, CA.uno(CA.guscio_anche), self.s)
    def testa(self): return tinto(self.k, CA.uno(CA.testa), self.s)
    def guscio_testa(self): return tinto(self.k, CA.uno(CA.guscio_testa), self.s)
    def addome(self): return tinto(self.k, CA.uno(CA.addome), self.v)
    def guscio_ventre(self): return tinto(self.k, CA.uno(CA.guscio_ventre), self.v)
    def guscio_coda(self): return tinto(self.k, CA.uno(CA.guscio_coda), self.v)
    def zampa(self): return tinto(self.k, CA.uno(CA.zampa), self.gamba())
    def zampa_ossa(self): return tinto(self.k, CA.uno(CA.zampa, True), self.gamba())
    def femore(self): return tinto(self.k, CA.uno(CA.zampa, False, 1), self.gamba())      # (Claude di Manu) la zampa in due pezzi: Terra/EyeSpiderGait
    def tibia(self): return tinto(self.k, CA.uno(CA.zampa, False, 2), self.gamba())
    def femore_ossa(self): return tinto(self.k, CA.uno(CA.zampa, True, 1), self.gamba())
    def tibia_ossa(self): return tinto(self.k, CA.uno(CA.zampa, True, 2), self.gamba())
    def braccio(self): return tinto(self.k, CA.uno(CA.falce_su), self.s)
    def braccio_ossa(self): return tinto(self.k, CA.uno(CA.falce_su, True), self.s)
    def gamba(self): g = (78 - 5 * self.s[2]) / 73; return V(self.s[0], self.s[1], g)      # il piede arriva sempre a terra


class QR(Base):
    def __init__(self): super().__init__("QR")

    def gamba(self): g = super().gamba(); return g * V(1.05, 1.35, 1)

    def guscio_testa(self):
        """La corona: undici corna a raggiera e il velo di spine sulla nuca."""
        p = super().guscio_testa(); o = V(0, 0, 21)
        for i in range(11):
            a = (i - 5) / 5 * 1.45; d = V(-0.55 - 0.25 * math.cos(a), math.sin(a), 0.75 * math.cos(a) + 0.12); L = 44 - 3.2 * abs(i - 5) if i % 2 else 27 - 1.6 * abs(i - 5)
            P = corno(p, o + V(-3, math.sin(a) * 13, math.cos(a) * 3 - 3), d, L, 2.9 if i % 2 else 2.0, (0.35, 0, 0.35))
            if i % 2: corno(p, P[9], unit(P[10] - P[8]) + V(0, 0.7 * (1 if a >= 0 else -1), 0.3), 11, 1.2, (0, 0, 0.3)); ball(p, ACIDO, P[4], 1.5, seg=12, ring=8)
        ring_tube(p, tinta_lacca("QR"), [o + V(-3 + 11 * math.cos(a), 14.5 * math.sin(a), -2.5 + 2 * math.cos(a)) for a in np.linspace(0, 2 * PI, 36, endpoint=False)], 1.7); return p

    def uova_(self, lato):
        """Le uova stanno sui fianchi e sul dorso dell'addome: sono un guscio, si rompono."""
        p = Pezzo(); rg = np.random.RandomState(5 + lato)
        for i in range(9): u = 0.20 + 0.075 * i; a = (0.34 + 0.30 * ((i * 2) % 3) / 2 + rg.uniform(-0.04, 0.04)) * PI * lato; o = gocciola(u, a, 1.6) * self.v; n = o - gocciola(u, a, -12) * self.v; uovo(p, o, n, rg.uniform(6.2, 9.2) * (1.05 - 0.4 * u), i + 20 * (lato + 1))
        return p

    def guscio_uova_d(self): return self.uova_(1)

    def guscio_uova_s(self): return self.uova_(-1)

    def arma(self):
        """La chela larga: due lame d'osso dentate che si chiudono."""
        p = Pezzo(); L = tinta_lacca("QR"); ball(p, CARNE, (0, 0, 0), 5.4, seg=16, ring=10); loft(p, L, spline([V(0, 0, 0), V(12, 0, 3), V(26, 0, 2), V(36, 0, 0)], 24), [(a, a * 0.62) for a in np.interp(np.linspace(0, 1, 24), [0, 0.2, 0.6, 1], [5.2, 9.5, 12.5, 9.0])], (0, 0, 1), 24, disp=lambda q, th: 1 + 0.05 * np.cos(th * 6))
        for s, K in ((1, [V(32, 0, 5), V(48, 0, 15), V(68, 0, 13), V(84, 0, -2)]), (-1, [V(32, 0, -5), V(46, 0, -14), V(64, 0, -14), V(80, 0, -4)])):
            P = spline(K, 30); u = np.linspace(0, 1, 30); loft(p, L if s > 0 else OSSO, P, [(6.6 * (1 - x) ** 0.7 + 0.15, 2.8 * (1 - x) ** 0.6 + 0.1) for x in u], (0, 0, 1), 14)
            for i in range(4, 27, 3): loft(p, OSSO, [P[i] - V(0, 0, s * 2), P[i] - V(-1.5, 0, s * (6.5 - i * 0.12))], [1.3, 0.08], (0, 1, 0), 7)
        for s in SY:
            for i in range(4): corno(p, (6 + i * 8, s * 4.5, 5 + i), (0.2, s, 0.5), 7, 1.0)
        return p


class QV(Base):
    def __init__(self): super().__init__("QV")

    def gamba(self): g = super().gamba(); return g * V(1.18, 0.72, 1)

    def arma(self):
        """La falce lunghissima: la lama nera col filo d'osso, sottile come un ago."""
        q = CA.uno(CA.falce_giu); return tinto("QV", q, V(1.72, 0.70, 1.25))

    def guscio_testa(self):
        """Senza corna: la maschera liscia e il cappuccio di seta."""
        p = super().guscio_testa(); vs = []; nu, nv = 24, 44
        def f(x, y): a = (y - 0.5) * 2 * 2.0; r = 17.5 + 4.5 * x + 1.1 * math.sin(a * 11) * x; return V(11 - 30 * x + 3 * math.cos(a), r * math.sin(a) * 0.86, 12 + (r + 3) * math.cos(a) * 0.95 - 13 * x * x + 2.0 * math.sin(x * 9) * x)
        CA.foglio(p, VELO, f, nu, nv, 0.55); return p

    def guscio_manto(self):
        """Il manto di seta: cade dalle spalle fin quasi a terra, strappato in fondo, con la trama della ragnatela."""
        p = Pezzo(); nu, nv = 54, 90; rg = np.random.RandomState(3); st = rg.uniform(0.80, 1.0, nv); st = (st + np.roll(st, 1)) / 2
        def f(x, y):
            a = (y - 0.5) * 2 * 1.85; z = x * st[min(nv - 1, int(y * (nv - 1)))]; r = 15 + 30 * z ** 1.3 + (1.0 + 4.0 * z) * math.sin(a * 9 + z * 1.6); return V(12 - 34 * z - math.cos(a) * (r + 14 * z), math.sin(a) * r * 1.12, 62 - 118 * z ** 1.05 + 4 * math.cos(a))
        CA.foglio(p, VELO, f, nu, nv, 0.5)
        for j in range(4, nv, 9): tube(p, SETA, [f(x, j / (nv - 1)) * V(1.012, 1.02, 1) for x in np.linspace(0, 1, 16)], 0.42, 0.22, 5, 40)
        for x in (0.12, 0.26, 0.42, 0.60, 0.80): tube(p, SETA, [f(x + 0.025 * math.cos(y * 60), y) * V(1.012, 1.02, 1) for y in np.linspace(0.02, 0.98, 60)], 0.30, 0.30, 5, 120)
        return p


class QP(Base):
    def __init__(self): super().__init__("QP")

    def corpo(self):
        """Gobbo: la schiena e' gonfia di sacche."""
        p = super().corpo(); rg = np.random.RandomState(8)
        for i in range(8): o = V(rg.uniform(-10, 20), rg.uniform(-9, 9), 22 + rg.uniform(0, 14)) ; ball(p, PELLE, o, rg.uniform(5, 8.5), None, 18, 12, lambda d: 1 + 0.04 * math.sin(d[0] * 14) * math.sin(d[1] * 13)); ball(p, ACIDO, o + V(-1, 0, 5.5), 2.2, seg=10, ring=6)
        return p

    def guscio_testa(self):
        """L'elmo di un Seguace, spaccato, infilato di traverso sulla maschera."""
        p = super().guscio_testa(); R = rot(-14, 12, 18); c = V(1, 2, 14); shell(p, FERRO_R, c, (18.5, 16.5, 17), (-60, 205), (6, 88), 1.5, VE.CHIT_C, 0.6, 34, 16, R, lo=lambda s: 10 * math.sin(s * 9)); band_ring(p, FERRO_R, c + V(0, 0, 1), 17.6, 3.4, 1.8, R, 44)
        for i in range(14): a = i / 14 * 2 * PI; ball(p, OSSO, c + R @ V(19.0 * math.cos(a), 18.6 * math.sin(a), 1.4), 0.8, seg=8, ring=5)
        tube(p, TEND, [V(-10, 8, 14), V(-18, 12, 4), V(-10, 10, -8)], 0.9, 0.6, 6, 20); return p

    def guscio_dorso(self):
        """Le spoglie: la spallina di marmo e oro di un Fedele, la piastra di ferro di un Seguace, legate coi tendini."""
        p = super().guscio_dorso(); shell(p, ST.MARMO, (15, 20, 32), (19, 16, 18), (-20, 200), (-24, 84), 1.6, ST.ORO, 0.8, 28, 14, rot(8, 14, 12)); q = Pezzo(); q.join(p)
        cuscino(p, FERRO_R, (2, -20, 32), V(5, 36, 42), rot(-20, -52, -8), 1.0, 9.0, 8)
        for y, z in ((-14, -17), (14, -17), (-14, 17), (14, 17)): o = V(2, -20, 32) + rot(-20, -52, -8) @ V(-2.8, y, z); ball(p, OSSO, o, 1.3, seg=10, ring=6)
        for i in range(4): tube(p, ST.ORO if i == 3 else TEND, [V(18 - 8 * i, 16, 26 - 2 * i), V(10 - 6 * i, 0, 37 - 3 * i), V(6 - 4 * i, -16, 28 - 2 * i)], 0.9, 0.9, 6, 22)
        for k in range(3): a = V(-6 - 5 * k, 7 - 6 * k, 30 - 3 * k); ST.piuma(p, a, a + V(-20, 3 - 3 * k, 9 - 4 * k), 5.0, (0, 0.2, 1), 5 + k, 0.8, 12, 5)
        return p

    def tentacolo(self, p, P, r, seme):
        Q = spline(P, 46); u = np.linspace(0, 1, 46); loft(p, CARNE, Q, r * (1 - 0.90 * u) * (1 + 0.07 * np.sin(u * 80)), (0, 1, 0.1), 16)
        for i in range(3, 43, 2):
            d = unit(Q[i + 1] - Q[i - 1]); n = unit(np.cross(d, V(0, 1, 0))); w = r * (1 - 0.90 * u[i])
            for s in SY: ring_tube(p, LARVA, [Q[i] - n * w * 0.92 + V(0, s * w * 0.42, 0) + (d * math.cos(a) + V(0, 1, 0) * math.sin(a)) * w * 0.28 for a in np.linspace(0, 2 * PI, 10, endpoint=False)], w * 0.10, 5)
        corno(p, Q[-2], Q[-1] - Q[-4], 7, 0.9, (0, 0, -0.3))

    def arma(self):
        """Cinque tentacoli con le ventose e l'uncino."""
        p = Pezzo(); ball(p, CARNE, (0, 0, 0), (6.4, 6.0, 6.0), seg=18, ring=12)
        for i in range(5): a = i / 5 * 2 * PI; d = V(0, math.cos(a), math.sin(a)); self.tentacolo(p, [d * 2.5, V(16, 0, 0) + d * 9, V(34, 0, -2) + d * (13 - 2 * i), V(48 + 5 * i, 0, 0) + d * 5, V(60 + 6 * i, 0, 7) + d * 9], 3.5, i)
        return p


def tinta_lacca(k): return Mat(tuple(LACCA.col * TINTA[k]), LACCA.rough, 0.0, edge=tuple(np.clip(LACCA.edge * TINTA[k], 0, 0.9)), var=0.3, groove=0.7)


CLASSI = {"QR": QR(), "QV": QV(), "QP": QP()}
_fatti = {}
PORI = {"guscio_petto": 1.6, "guscio_dorso": 1.8, "guscio_ventre": 1.6, "guscio_coda": 1.2, "guscio_testa": 0.7, "zampa": 0.6, "femore": 0.6, "tibia": 0.6, "braccio": 0.7, "corpo": 0.6, "addome": 0.8}


def uno(k, n):
    if (k, n) not in _fatti:
        p = getattr(CLASSI[k], n)()
        if n in PORI: p.join(DE.chitina(p, sum(map(ord, k + n)), tinta_lacca(k), OSSO, ACIDO, PORI[n]))
        _fatti[(k, n)] = p
    return _fatti[(k, n)]


COMUNI = {"Corpo": ("corpo", 24000), "GuscioPetto": ("guscio_petto", 14000), "GuscioDorso": ("guscio_dorso", 22000), "GuscioAnche": ("guscio_anche", 8000), "Testa": ("testa", 18000), "GuscioTesta": ("guscio_testa", 20000),
          "Addome": ("addome", 24000), "GuscioVentre": ("guscio_ventre", 14000), "GuscioCoda": ("guscio_coda", 12000), "Zampa": ("zampa", 9000), "ZampaOssa": ("zampa_ossa", 6000), "Femore": ("femore", 5200), "Tibia": ("tibia", 5200), "FemoreOssa": ("femore_ossa", 3400), "TibiaOssa": ("tibia_ossa", 3400), "Braccio": ("braccio", 8000), "BraccioOssa": ("braccio_ossa", 6000), "Arma": ("arma", 14000)}
PROPRI = {"QR": {"GuscioUovaD": ("guscio_uova_d", 14000), "GuscioUovaS": ("guscio_uova_s", 14000)}, "QV": {"GuscioManto": ("guscio_manto", 20000)}, "QP": {}}
POSA = {"QR": ((8, 24), (-14, 30)), "QV": ((20, 22), (-30, 20)), "QP": ((-4, 34), (6, 38))}


def tutto(k, danno=0):
    p = Pezzo(); s, B = SCALA[k], V(0, 0, 78); W, N = B + VITA * s, B + COLLO * s; D = lambda n, t, R=None: p.join(uno(k, n), R, t)
    D("corpo", B); D("addome", W); D("testa", N)
    if not danno:
        for n in ("guscio_petto", "guscio_dorso", "guscio_anche"): D(n, B)
        D("guscio_ventre", W); D("guscio_coda", W); D("guscio_testa", N)
        if k == "QR": D("guscio_uova_d", W); D("guscio_uova_s", W)
        if k == "QV": D("guscio_manto", B)
    for q, (g, y) in zip((1, -1), POSA[k]): R = rot(0, q * y); o = B + SPALLA * s * V(1, q, 1); D("braccio" if not danno else "braccio_ossa", o, R); D("arma", o + R @ (GOMITO * s), R @ CA.gira(g))
    for i, a in enumerate((50, 92, 138)):
        for q in SY: g = math.radians(a); D("zampa_ossa" if danno and (i + q) % 2 else "zampa", B + V(21 * math.cos(g) + 1, q * 17.5 * math.sin(g), -5) * s, rot(0, q * (a + (8 if i % 2 else -10))))
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]; cl = [k for k in CLASSI if k in a[2:]] or list(CLASSI); nomi = [n for n in a[2:] if n not in CLASSI and n != "foto"]
    for k in cl:
        if "foto" in a[2:]:
            for t, d in (("intero", 0), ("rotto", 1)):
                clear(); p = tutto(k, d); finish(p, 4, ao_dist=20.0, salto=8); o = IB.to_obj(p, k + t); o.data.materials.append(IB.mat_foto())
                IB.photo(os.path.abspath(os.path.join(a[1], "Classe_%s_%s.png" % (k, t))), (0, 0, 92), 620, yaw=34, pitch=8, size=(720, 760), samples=14); print("FOTO", k, t, len(p.f), flush=True)
            continue
        T = dict(COMUNI); T.update(PROPRI[k])
        for n, (f, tri) in T.items():
            if nomi and n not in nomi: continue
            clear(); p = Pezzo().join(uno(k, f)); finish(p, 8, ao_dist=20.0); o = IB.to_obj(p, "SM_%s_%s" % (k, n)); n0 = IB.decima(o, tri); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0])); print("FNORD", o.name, n0, flush=True)


if __name__ == "__main__": main()

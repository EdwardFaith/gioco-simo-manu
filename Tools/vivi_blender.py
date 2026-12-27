# EYE IN THE SKY - (Claude di Simo) I PEZZI CHE SI MUOVONO DA SOLI addosso ai soldati (scelta di Simo del 27/12/2026: "tutti insieme").
#   Seguaci: cavi che pendono, antenna a frusta, iride che mette a fuoco e otturatore dell'occhio (uno per classe).
#   Fedeli:  nastri della veste, schegge dell'aureola che girano a pezzi, piume staccate.
#   Fnord:   antenne, cheliceri, cresta di spine, palpebre (una per classe).
# L'origine di ogni pezzo e' dove si attacca: Terra/EyeAlive.* lo fa dondolare da li'.
# Uso: blender -b --factory-startup --python Tools/vivi_blender.py -- <cartella fbx> <cartella foto> [foto] [nomi...]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import modelli_lib as ML
import classi_seguaci_blender as SG
import classi_fedeli_blender as FD
import classi_fnord_blender as FN
import cacciatrice_blender as CA
from incursore_blender import cavo, FERRO, FERRO_S, GOMMA, OTTONE, SPIA
from classi_seguaci_blender import RAME, BRUCIO

SY = (-1, 1)
STOFFA = Mat((0.62, 0.52, 0.34), 0.85, 0.0, edge=(0.86, 0.74, 0.46), var=0.28, groove=0.7)
# dov'e' l'occhio grande di ogni testa: centro e raggio (classi_seguaci_blender.testa)
OCCHI = {"KF": (V(7.6, 0, 6.5), 3.6), "KA": (V(7.4, -2.6, 4.6), 3.3), "KN": (V(6.4, 0, 9.0), 2.6)}


# ---------------------------------------------------------------- SEGUACI
def cavi_lunghi():
    """Un mazzo di quattro cavi strappati: la guaina, i giri di rame, la punta accesa."""
    p = Pezzo(); rg = np.random.RandomState(4); cyl(p, FERRO, (0, 0, 1.2), (0, 0, -2.6), 2.4, 2.0, 14); cyl(p, OTTONE, (0, 0, -2.4), (0, 0, -3.4), 2.2, None, 14)
    for i, (L, r) in enumerate(((44, 0.95), (36, 0.75), (29, 0.85), (22, 0.6))):
        a = i * 1.7; o = V(math.cos(a), math.sin(a), 0) * 1.0; s = V(math.cos(a), math.sin(a), 0) * rg.uniform(1.5, 4.0)
        e = o + s * 1.3 + V(0, 0, -L); cavo(p, [o + V(0, 0, -2), o + s * 0.4 + V(0, 0, -L * 0.35), o + s + V(0, 0, -L * 0.7), e], r, GOMMA if i % 3 else RAME, 26)
        cyl(p, OTTONE, e + V(0, 0, 1.2), e + V(0, 0, -0.6), r * 1.25, None, 10); ball(p, SPIA, e + V(0, 0, -1.0), r * 0.62, seg=10, ring=6)
        for k in range(4): d = rg.uniform(-1, 1, 3) * 1.4; cavo(p, [e, e + d * 0.5 + V(0, 0, -1.6), e + d + V(0, 0, -3.4)], 0.13, RAME)
    return p


def cavi_corti():
    p = Pezzo(); rg = np.random.RandomState(9); cyl(p, FERRO, (0, 0, 0.8), (0, 0, -1.8), 1.6, 1.4, 12)
    for i, L in enumerate((21, 17, 12)):
        a = i * 2.1; s = V(math.cos(a), math.sin(a), 0) * 2.2; e = s + V(0, 0, -L); cavo(p, [(0, 0, -1), s * 0.7 + V(0, 0, -L * 0.5), e], 0.55, GOMMA if i else RAME, 18); ball(p, SPIA, e, 0.45, seg=8, ring=6)
    return p


def antenna_ferro():
    """La frusta radio: molla alla base, asta, la lampadina in cima."""
    p = Pezzo(); cyl(p, FERRO_S, (0, 0, -1), (0, 0, 1.6), 1.6, 1.4, 14); tube(p, OTTONE, [V(math.cos(t * 1.1) * 0.95, math.sin(t * 1.1) * 0.95, 1.4 + t * 0.16) for t in range(0, 30)], 0.28, 0.28, 6, 90)
    tube(p, FERRO, [V(0, 0, 5.6), V(-0.8, 0, 20), V(-3.0, 0, 37)], 0.42, 0.16, 8, 20); ball(p, SPIA, (-3.0, 0, 37.4), 0.75, seg=12, ring=8); cyl(p, OTTONE, (-0.35, 0, 13), (-0.4, 0, 14.4), 0.7, None, 10); return p


def iride(k):
    """L'anello che mette a fuoco: otto lamelle attorno alla lente. L'origine e' il centro della lente."""
    p = Pezzo(); r = OCCHI[k][1]; ring_tube(p, OTTONE, [V(r * 0.72, math.cos(a) * r * 0.98, math.sin(a) * r * 0.98) for a in np.linspace(0, 2 * PI, 36, endpoint=False)], r * 0.10, 8)
    for i in range(8): a = i * PI / 4; R = rot(0, 0, 0); d = V(0, math.cos(a), math.sin(a)); t = V(0, -math.sin(a), math.cos(a)); loft(p, FERRO_S, [V(r * 0.78, 0, 0) + d * r * 0.95 - t * r * 0.30, V(r * 0.95, 0, 0) + d * r * 0.66 + t * r * 0.10], [(r * 0.05, r * 0.30), (r * 0.03, r * 0.12)], (1, 0, 0), 8)
    return p


def otturatore(k):
    """L'occhio chiuso: due lame di ferro che si toccano a meta'."""
    p = Pezzo(); r = OCCHI[k][1]
    for s, m in ((1, FERRO), (-1, FERRO_S)): shell(p, m, (r * 0.22, 0, 0), (r * 1.02, r * 1.02, r * 1.02), (-88, 88), (0, 86) if s > 0 else (-86, 0), r * 0.12, OTTONE, r * 0.05, 18, 9)
    return p


# ---------------------------------------------------------------- FEDELI
def nastro(L, w, seme):
    """Un nastro della veste, sfilacciato in fondo, col bordo d'oro."""
    p = Pezzo(); rg = np.random.RandomState(seme); nu, nv = 9, 40; tagli = rg.uniform(0.86, 1.0, nu)
    def f(x, y): z = x * (tagli[min(nu - 1, int(round(y * (nu - 1))))] if x > 0.8 else 1); q = y - 0.5; b = 1 - 0.35 * x; return V(-1.2 * math.sin(x * 7 + seme) * x - 2.5 * x * x + 0.7 * math.cos(q * 9), q * w * b + 1.0 * math.sin(x * 5 + seme) * x, -L * z)
    CA.foglio(p, STOFFA, f, nv, nu, 0.45)
    for y in (0.0, 1.0): tube(p, FD.ORO, [f(x, y) + V(0.15, 0, 0) for x in np.linspace(0, 0.95, 16)], 0.34, 0.16, 6, 36)
    for x in (0.10, 0.30, 0.50): q = f(x, 0.5); ball(p, FD.ORO, q + V(0.4, 0, 0), (0.5, 0.9, 0.9), seg=10, ring=6)
    cyl(p, FD.ORO, (0, -w * 0.52, 0), (0, w * 0.52, 0), 0.75, None, 12); return p


def scheggia(gradi, r, seme):
    """Un pezzo d'aureola spezzata: l'arco d'oro, le crepe accese e le punte rotte. Gira attorno all'origine."""
    p = Pezzo(); rg = np.random.RandomState(seme); A = np.radians(np.linspace(-gradi / 2, gradi / 2, 26)); P = [V(0, math.sin(a) * r, math.cos(a) * r) for a in A]; u = np.linspace(0, 1, 26); w = np.minimum(1, np.minimum(u, 1 - u) * 9 + 0.15)
    loft(p, FD.ORO, P, [(0.75 * k, 2.5 * k * (1 + 0.10 * math.sin(i * 2.3 + seme))) for i, k in enumerate(w)], (1, 0, 0), 14, 3.2)
    for i in range(3, 24, 5): d = unit(P[i]); tube(p, FD.ANIMA, [P[i] - d * 2.2 + V(0.8, 0, 0), P[i] + V(0.9, 0.6, 0.3), P[i] + d * 2.4 + V(0.8, 0, 0)], 0.22, 0.12, 5, 8)
    for i in (5, 13, 20): d = unit(P[i]); FD.lama(p, P[i] + d * 2.0, P[i] + d * rg.uniform(7, 12), 1.9, (1, 0, 0), FD.MARMO if i == 13 else FD.ORO, 0.35)
    return p


def piuma_sola():
    p = Pezzo(); FD.piuma(p, V(0, 0, 0), V(-3, 0, -34), 6.4, (1, 0.05, 0.1), 77, 0.8); return p


# ---------------------------------------------------------------- FNORD
def antenna_viva():
    """L'antenna: anelli di chitina sempre piu' sottili, piegata all'indietro, coi peli."""
    p = Pezzo(); P = spline([V(0, 0, 0), V(5, 1.5, 11), V(4, 4, 24), V(-8, 7, 38), V(-24, 9, 45)], 46); u = np.linspace(0, 1, 46)
    loft(p, CA.LACCA_C, P, 1.35 * (1 - u) ** 0.75 * (1 + 0.20 * np.abs(np.sin(u * 60))) + 0.10, (0, 1, 0), 10); ball(p, CA.PELLE, (0, 0, 0), 2.1, seg=14, ring=9)
    for i in range(8, 44, 3): d = unit(P[i + 1] - P[i]); n = unit(np.cross(d, V(0, 1, 0))); [tube(p, CA.OSSO, [P[i], P[i] + (n * 1.0 + V(0, s, 0)) * (2.0 - 1.2 * u[i]) + d * 1.4], 0.11, 0.03, 4, 5) for s in SY]
    return p


def chelicero():
    """La mandibola destra: la radice di carne e l'uncino d'osso. L'origine e' la cerniera."""
    p = Pezzo(); ball(p, CA.PELLE, (0.5, 0, 0), (3.6, 2.8, 3.0), seg=18, ring=12); P = spline([V(0, 0, 0), V(8, 3.6, -2), V(15, 2.4, -5), V(18, -3.0, -8)], 26)
    loft(p, CA.LACCA, P[:16], np.linspace(2.7, 2.0, 16), (0, 0, 1), 14); loft(p, CA.OSSO, P[14:], np.linspace(2.1, 0.08, 12), (0, 0, 1), 12)
    for i in (15, 18, 21): loft(p, CA.OSSO, [P[i], P[i] + V(0.4, -2.6, -0.3)], [0.65, 0.05], (0, 0, 1), 6)
    tube(p, CA.TEND, [V(-1, -1.6, 1), P[6] + V(0, -1.6, 0.8), P[12] + V(0, -1.2, 0.6)], 0.5, 0.3, 6, 14); return p


def cresta():
    """Le spine del dorso: si alzano quando ha visto qualcuno. L'origine e' davanti, in basso."""
    p = Pezzo()
    for i in range(6):
        for s in SY:
            o = V(-5.5 * i, s * (2.2 + 0.5 * i), 0.4 * i); FN.corno(p, o, (-0.75, s * 0.25, 0.35), 17 - 1.3 * abs(i - 2), 1.35, (-0.2, 0, 0.35)); ball(p, CA.PELLE, o, 1.8, seg=12, ring=8)
    tube(p, CA.TEND, [V(3, 0, -1), V(-14, 0, 1.4), V(-32, 0, 1.6)], 1.7, 1.0, 10, 26); return p


def palpebre(k):
    """Gli otto occhi chiusi: un cappuccio di pelle sopra ogni occhio della maschera (stessi punti di cacciatrice_blender.guscio_testa)."""
    p = Pezzo(); C = V(4, 0, 9)
    def f(u, v):
        a = (v - 0.5) * 2; X = 17.5 - 31 * u ** 0.92; W = np.interp(u, [0, 0.12, 0.4, 0.62, 0.85, 1], [3.8, 8.5, 14.5, 17.0, 14.0, 9.0]); H = np.interp(u, [0, 0.15, 0.4, 0.65, 0.85, 1], [-3.5, 4.0, 11.5, 15.8, 14.5, 10.0]); g = a * 1.72
        return C + V(X - 3.0 * abs(a) ** 2, W * math.sin(g), -4 + (H + 4) * math.cos(g) + 0.9 * math.exp(-(a / 0.05) ** 2) - 0.8 * math.exp(-((abs(a) - 0.34) / 0.05) ** 2))
    for s in SY:
        for u, v, r in ((0.30, 0.235, 4.1), (0.20, 0.17, 2.4), (0.44, 0.175, 2.7), (0.33, 0.085, 1.7)):
            o = f(u, 0.5 + s * v); n = unit(np.cross(f(u + 0.02, 0.5 + s * v) - o, f(u, 0.5 + s * v + 0.02) - o)); n = n if np.dot(n, o - C) > 0 else -n; t = unit(np.cross(n, V(0, 0, 1))); b = np.cross(n, t); R = np.stack([n, t, b], 1)
            ball(p, CA.LACCA_C, o - n * 0.1, (r * 0.74, r * 1.07, r * 0.77), R, 20, 12); tube(p, CA.TEND, [o + n * r * 0.60 + t * r * 0.8 * q - n * r * 0.42 * q * q for q in np.linspace(-1, 1, 9)], 0.22, 0.22, 5, 16)
    return FN.tinto(k, p, FN.SCALA[k])


PEZZI = {"AL_CaviLunghi": (cavi_lunghi, 5000), "AL_CaviCorti": (cavi_corti, 2500), "AL_AntennaFerro": (antenna_ferro, 2500),
         "AL_Nastro": (lambda: nastro(54, 9.0, 3), 3500), "AL_NastroLungo": (lambda: nastro(82, 12.0, 8), 4500), "AL_ScheggiaA": (lambda: scheggia(96, 34, 2), 3500), "AL_ScheggiaB": (lambda: scheggia(58, 34, 5), 2500), "AL_Piuma": (piuma_sola, 1500),
         "AL_Antenna": (antenna_viva, 3000), "AL_AntennaS": (lambda: mirror(antenna_viva()), 3000), "AL_Chelicero": (chelicero, 3000), "AL_CheliceroS": (lambda: mirror(chelicero()), 3000), "AL_Cresta": (cresta, 4000)}
for _k in OCCHI: PEZZI[_k + "_Iride"] = (lambda k=_k: iride(k), 2200); PEZZI[_k + "_Otturatore"] = (lambda k=_k: otturatore(k), 1200)
for _k in FN.SCALA: PEZZI[_k + "_Palpebre"] = (lambda k=_k: palpebre(k), 4000)


def addosso(k, chiusi=False):
    """La classe intera coi pezzi al loro posto: gli stessi numeri di Terra/EyeAlive.cpp."""
    p = Pezzo(); F = lambda n, t, R=None, s=1.0: p.join(PEZZI[n][0](), R, t, s)
    if k in OCCHI:
        p.join(SG.tutto(k)); B, C = V(0, 0, 96), V(-1.3, 0, 154.8); c = OCCHI[k][0]
        F("AL_CaviLunghi", B + V(-19, 9, 10), rot(-8)); F("AL_CaviCorti", B + V(-17, -11, 16), rot(-6)); F("AL_AntennaFerro", C + {"KF": V(-7, 7, 16), "KA": V(-6, 7, 12), "KN": V(-6, 0, 17)}[k]); F(k + ("_Otturatore" if chiusi else "_Iride"), C + c)
    elif k in FN.SCALA:
        p.join(FN.tutto(k)); s, B = FN.SCALA[k], V(0, 0, 78); N, W = B + FN.COLLO * s, B + FN.VITA * s; v = FN.VENTRE[k]
        for n, q in (("", 1), ("S", -1)): F("AL_Antenna" + n, N + V(9, q * 5.5, 19) * s, None, min(s)); F("AL_Chelicero" + n, N + V(12, q * 7, -1) * s, rot(0, q * 14), min(s))
        F("AL_Cresta", W + (V(5 - 84 * 0.30, 0, 0) + V(0, 0, 5 + 15 * math.sin(0.66) + 24 * 0.93)) * FN.CLASSI[k].v);
        if chiusi: F(k + "_Palpebre", N)
    else:
        p.join(FD.tutto(k)); N = V(0, 0, 118 + (14 if k == "FG" else 0)); H = N + V(-28, 0, 66)
        for i, (n, g) in enumerate((("A", 20), ("B", 140), ("B", 255))): a = math.radians(g); F("AL_Scheggia" + n, H + V(-1.5 * i, 0, 0), np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]]))
        for q in SY: F("AL_Nastro", N + V(-2.42 + 22, q * (22.33 + 43), 42.7 - 5))
        if k == "FG": [F("AL_NastroLungo", N + V(-17, q * 11, 40), rot(-17)) for q in SY]
        if k == "FA":
            for q in SY:
                F("AL_Nastro", N + V(-9, q * 10, -8), rot(-10))
                for u in (V(-14, 60, 44), V(-17, 98, 48), V(-20, 130, 34)): F("AL_Piuma", N + V(-13, q * 7, 38) + FD.Rz(q * 16) @ (u * V(1, q, 1)))
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    if "foto" in a[2:]:
        for k in [x for x in a[2:] if x != "foto"] or list(OCCHI) + ["FG", "FA", "FC"] + list(FN.SCALA):
            for t, yaw, c in (("davanti", 30, False), ("dietro", 212, True)):
                clear(); p = addosso(k, c); finish(p, 4, ao_dist=20.0, salto=8); o = IB.to_obj(p, k + t); o.data.materials.append(IB.mat_foto())
                IB.photo(os.path.abspath(os.path.join(a[1], "Vivo_%s_%s.png" % (k, t))), (0, 0, 104), 640 if k in ("FG", "FA", "FC") else 500, yaw=yaw, pitch=6, size=(620, 700), samples=12); print("FOTO", k, t, flush=True)
        return
    for n, (f, tri) in PEZZI.items():
        if a[2:] and n not in a[2:]: continue
        clear(); p = f(); finish(p, 8, ao_dist=12.0); o = IB.to_obj(p, "SM_" + n); n0 = IB.decima(o, tri); o.data.materials.append(IB.mat_foto()); IB.esporta([o], os.path.abspath(a[0])); print("VIVO", o.name, n0, flush=True)


if __name__ == "__main__": main()

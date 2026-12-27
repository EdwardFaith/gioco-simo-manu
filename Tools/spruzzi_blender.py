# EYE IN THE SKY - (Claude di Manu) LE BRACCIA DEI FNORD COI TUOI OCCHI. Manu, 27/12/2026: "i Fnord sparano acido dalle braccia e le devi vedere in
# prima persona". Prima si vedeva la lama di taglio, sottile. Qui c'e' una zampa davanti intera: il gomito alto da ragno, l'avambraccio a lastre di
# chitina con le sacche d'acido accese sul dorso, i peli, e in punta tre uncini attorno all'ugello che sputa.
#   SM_FPQR_Spruzzo (Regina: grossa, spine)  SM_FPQV_Spruzzo (Vedova: lunga, nera)  SM_FPQP_Spruzzo (Parassita: corta, gonfia di sacche)
# L'ORIGINE E' L'UGELLO, +X avanti; e' il destro (il sinistro il gioco lo specchia). Uso:
#   blender -b --factory-startup --python Tools/spruzzi_blender.py -- <cartella fbx> [cartella foto]
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classi_fnord_blender as CF
import incrociatori_blender as IB
from cacciatrice_blender import LACCA, LACCA_C, OSSO, TEND, ACIDO, PELLE
from modelli_lib import *
import numpy as np

SCALE = {"W": dict(r=1.0, l=1.0, sacche=4, spine=5), "QR": dict(r=1.18, l=1.0, sacche=4, spine=6), "QV": dict(r=0.86, l=1.12, sacche=3, spine=9), "QP": dict(r=1.05, l=0.88, sacche=6, spine=3)}


def spruzzo(k):
    s = SCALE[k]; r, l = s["r"], s["l"]; p = Pezzo(); rng = np.random.RandomState(len(k) + ord(k[-1])); T = CF.TINTA.get(k, V(1, 1, 1))
    M1 = Mat(tuple(np.clip(LACCA.col * T, 0, 1)), 0.26, 0.0, edge=tuple(np.clip(LACCA.edge * T, 0, .9)), var=0.3, groove=0.7)
    M2 = Mat(tuple(np.clip(LACCA_C.col * T, 0, 1)), 0.32, 0.0, edge=tuple(np.clip(LACCA_C.edge * T, 0, .9)), var=0.3, groove=0.7)
    asse = spline([V(-5, 0, 0), V(-16 * l, 0.6, 1.4), V(-32 * l, 3.0, 0.4), V(-50 * l, 6.5, 3.0), V(-60 * l, 8.0, 5.0)], 40)
    grosso = np.interp(np.linspace(0, 1, 40), (0, .12, .42, .72, .92, 1), (2.6, 3.4, 6.2, 5.2, 3.4, 3.0)) * r

    def giro(i, a, piu=0.0):      # a = 0 sopra
        i = min(38.99, max(0.0, i)); j = int(i); f = i - j; c = asse[j] * (1 - f) + asse[j + 1] * f; d = unit(asse[j + 1] - asse[j]); su = unit(V(0, 0, 1) - d * d[2]); dx = np.cross(d, su)
        R = grosso[j] * (1 - f) + grosso[j + 1] * f + piu; return c + su * math.cos(a) * R * 0.92 + dx * math.sin(a) * R, su * math.cos(a) + dx * math.sin(a), d
    # la carne sotto, che si vede fra le lastre
    loft(p, TEND, list(asse), [(g * 0.86, g * 0.9) for g in grosso], ref=(0, 0, 1), seg=26)
    # le lastre: anelli che si accavallano verso la punta, col bordo che si alza e i denti
    n = 7
    for q in range(n):
        i0 = 2.5 + q * 5.0; L = 6.6; nu, nv = 40, 7; vs = []
        for sp in (0.0, -0.55):
            for v in range(nv):
                t = v / (nv - 1); i = i0 + L * (1 - t)
                for u in range(nu):
                    a = 2 * PI * u / nu; dente = 0.55 * abs(math.sin(a * 5 + q)) * (1 - t) ** 2 * 0 + 0.9 * max(0, math.cos(a * 6 + q * 0.7)) * t ** 4
                    c, no, d = giro(i - dente, a, 0.35 + 0.75 * t ** 2.2 + 0.16 * math.sin(a * 11 + q * 3) * t + sp); vs.append(c)
        N = nu * nv; F = []
        for v in range(nv - 1):
            for u in range(nu): a, b = v * nu + u, v * nu + (u + 1) % nu; F += [(a, a + nu, b + nu, b), (N + a, N + b, N + b + nu, N + a + nu)]
        for u in range(nu): a, b = u, (u + 1) % nu; F += [(a, b, N + b, N + a), ((nv - 1) * nu + a, N + (nv - 1) * nu + a, N + (nv - 1) * nu + b, (nv - 1) * nu + b)]
        p.add(np.array(vs), F, M2 if q % 2 else M1)
    # le sacche d'acido sul dorso, dentro un collare di chitina
    for q in range(s["sacche"]):
        i = 7.5 + q * 22.0 / s["sacche"]; a = 0.0 if k != "QP" else (0.55 if q % 2 else -0.55); c, no, d = giro(i, a, 0.2); R = (2.7 - 0.22 * abs(q - 1.5)) * (r if k != "QP" else 0.95)
        ball(p, ACIDO, c + no * R * 0.35, V(R * 1.12, R * 0.86, R * 0.86), seg=22, ring=14)
        dx = np.cross(d, no); tube(p, OSSO if k == "QV" else M2, [c + (d * math.cos(b) * 1.18 + dx * math.sin(b) * 0.95) * R + no * 0.35 for b in np.linspace(0, 2 * PI, 17)], 0.55 * r, 0.55 * r, 8, 28)
        for b in range(3): e = b * 2.1 + q; tube(p, PELLE, [c + no * R * 1.1 + (d * math.cos(e) + dx * math.sin(e)) * 0.3, c + no * R * 0.75 + (d * math.cos(e) + dx * math.sin(e)) * R * 0.85, c + (d * math.cos(e) + dx * math.sin(e)) * R * 1.35], 0.13, 0.2, 5, 6)
    # le vene ai lati, fino all'ugello
    for sy in (-1, 1): tube(p, PELLE, [giro(i, sy * (1.15 + 0.22 * math.sin(i * 0.7)), 1.0)[0] for i in range(2, 32, 3)], 0.42 * r, 0.62 * r, 8, 30)
    # l'ugello e i tre uncini
    loft(p, TEND, [V(-6, 0, 0), V(-3.4, 0, 0), V(-1.2, 0, 0), V(0.4, 0, 0)], [(2.5 * r, 2.5 * r), (2.9 * r, 2.9 * r), (1.9 * r, 1.9 * r), (1.35 * r, 1.35 * r)], ref=(0, 0, 1), seg=22)
    tube(p, OSSO, [V(0.3, math.cos(b) * 1.3 * r, math.sin(b) * 1.3 * r) for b in np.linspace(0, 2 * PI, 17)], 0.42, 0.42, 8, 26); ball(p, ACIDO, (-0.4, 0, 0), V(0.9, 1.1, 1.1) * r, seg=14, ring=10)
    for q in range(3):
        a = 2 * PI * q / 3 + 0.0; o = V(0, math.sin(a), math.cos(a)); L = 1.0 if q else 1.35
        loft(p, OSSO if k != "QV" else M2, spline([V(-6, 0, 0) + o * 2.3 * r, V(-1, 0, 0) + o * 4.6 * r, V(6 * L, 0, 0) + o * 4.4 * r, V(11.5 * L, 0, 0) + o * 1.7 * r], 16), [(np.interp(t, (0, .3, 1), (1.05, 1.3, 0.10)) * r, np.interp(t, (0, .3, 1), (0.85, 0.95, 0.08)) * r) for t in np.linspace(0, 1, 16)], ref=tuple(o), seg=12)
        ball(p, M1, V(-5.6, 0, 0) + o * 2.7 * r, V(2.0, 1.5, 1.5) * r, seg=12, ring=8)
    # spine sotto e di lato, peli
    for q in range(s["spine"]):
        i = 6 + q * 28.0 / s["spine"]; a = (2.5, -2.5, 2.0, -2.0)[q % 4]; c, no, d = giro(i, a, 0.8); IB.spike(p, OSSO, c, c + no * (4.6 if k != "QP" else 2.8) * r - d * 2.2, 0.85 * r) if k != "QV" else IB.spike(p, M2, c, c + no * 5.6 - d * 1.2, 0.6)
    for q in range(120):
        i = rng.uniform(3, 37); a = rng.uniform(-PI, PI); c, no, d = giro(i, a, 0.7); h = rng.uniform(1.4, 3.2); tube(p, M1, [c, c + no * h * 0.6 - d * h * 0.35, c + no * h - d * h * 0.9], 0.13, 0.03, 4, 3)
    # il gomito alto e l'omero che scende dietro
    g = asse[-1]; ball(p, TEND, g, V(4.0, 4.0, 4.2) * r, seg=20, ring=14)
    for sy in (-1, 1): cyl(p, OSSO, g + V(0, sy * 2.6 * r, 0), g + V(0, sy * 4.4 * r, 0), 2.7 * r, 2.0 * r, 18, 0.25)
    om = spline([g, g + V(-10, 4, -8) * l, g + V(-17, 9, -26) * l, g + V(-20, 13, -48) * l], 22)
    loft(p, M1, list(om), [(np.interp(t, (0, .2, .7, 1), (3.0, 5.0, 5.8, 5.0)) * r, np.interp(t, (0, .2, .7, 1), (3.0, 4.6, 5.2, 4.6)) * r) for t in np.linspace(0, 1, 22)], ref=(0, 1, 0), seg=24)
    for q in range(4): IB.spike(p, OSSO, om[4 + q * 4] + V(-3.5, 0, 2) * r, om[4 + q * 4] + V(-9.5, 0, 6.5) * r, 1.1 * r)
    return p


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    for k in ("W", "QR", "QV", "QP"):
        clear(); p = spruzzo(k); finish(p, 8, ao_dist=9.0); o = IB.to_obj(p, "SM_FP%s_Spruzzo" % k); n0 = IB.decima(o, 15000); o.data.materials.append(IB.mat_foto())
        if len(a) > 1 and k == "W": IB.photo(os.path.abspath(os.path.join(a[1], "Spruzzo_%s.png" % k)), (-28, 4, -4), 150, yaw=205, pitch=30, size=(640, 480), samples=14)
        IB.esporta([o], os.path.abspath(a[0])); print("SPRUZZO", k, n0, flush=True)


if __name__ == "__main__": main()

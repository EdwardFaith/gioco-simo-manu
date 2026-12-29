# EYE IN THE SKY - (Claude delle costruzioni) LA CITTA' SOSPESA DEI FEDELI: campane di marmo appese alle catene, su isole in aria; si sale con la scala di luce.
# Il palazzo: un angelo velato alto sessanta metri che regge l'aureola (la statua vera di statua_blender.py, ingrandita). Vestono Terra/EyeTerraGenTown.cpp.
#   blender -b --factory-startup --python Tools/case_fedeli_blender.py -- <foto|pezzi|fbx|controllo> <cartella> [quali]     oppure  -- dati <file>
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from case_lib import *
from torrette_blender import penna, mandorla
from veste_tempio_blender import Balaustra
F_ = 36.0; ISOLA = 14.0; RI = 18.5; VARCO = 5.85; SCALA0 = 1.85      # quota del prato, raggio, dove si apre il parapetto, dove comincia la scala
GRIGIO = Mat((0.27, 0.265, 0.26), 0.42, 0.0, edge=(0.44, 0.43, 0.42), var=0.22)      # il marmo delle rocce, piu' scuro
CIELO = Mat((0.50, 0.46, 0.38), 0.16, 0.0, glow=0.30, var=0.12)      # il vetro d'anima: bianco e oro, morbido
caso = np.random.RandomState


def campana_r(K, rim):
    K = np.asarray(K, float); m = .892 + (.62 - .892) * np.clip((K - .12) / .58, 0, 1) ** .75
    return rim * np.where(K < .12, 1 - K * .9, np.where(K < .7, m, .62 * np.sqrt(np.clip(1 - ((K - .7) / .3) ** 2, 0, 1))))


class Muro:
    """Un muro tondo di profilo qualsiasi: pt(S, Z, fuori) = il punto della sua pelle (S arco in cm, Z quota)."""
    def __init__(self, prof): q = np.asarray(prof, float); self.q = q; self.z, self.r = q[:, 1], q[:, 0]
    def rag(self, Z): return float(np.interp(Z, self.z, self.r))
    def pt(self, S, Z, off=0.0):
        r = self.rag(Z); d = (self.rag(Z + 8) - self.rag(Z - 8)) / 16; m = math.hypot(1, d); a = S / max(r, 1); return V(math.cos(a) * (r + off / m), math.sin(a) * (r + off / m), Z - off * d / m)
    def su(self, S, Z): o = self.pt(S, Z); x = unit(self.pt(S, Z, 10) - o); y = unit(np.cross(V(0, 0, 1), x)); return np.stack([x, y, np.cross(x, y)], 1), o


def arco(w, z0, imp, top, n=17): return [(-w, z) for z in np.linspace(z0, imp, 6)] + [(-w * math.cos(a), imp + (top - imp) * math.sin(a)) for a in np.linspace(0, PI, n)[1:-1]] + [(w, z) for z in np.linspace(imp, z0, 6)]
def in_arco(S, Z, w, z0, imp, top): return (np.abs(S) < np.where(Z < imp, w, w * np.sqrt(np.clip(1 - ((Z - imp) / max(1, top - imp)) ** 2, 0, 1)))) & (Z > z0) & (Z < top)
def bordo(p, mat, M, pts, off, rad, exp=4, seg=12): loft(p, mat, [M.pt(s, z, off) for s, z in pts], [rad] * len(pts), (1, 0, 0), seg, exp=exp)


def anello_s(p, mat, M, z, prof, a0, a1, passo=9.0):
    """Una modanatura che gira col muro: prof = [(fuori, dz)...] chiuso."""
    r = M.rag(z); giro(p, mat, [(r + x, z + h) for x, h in prof] + [(r + prof[0][0], z + prof[0][1])], a0, a1, None, passo, None, 2, 0)


def perle(p, mat, M, z, off, r, a0, a1, passo):
    n = max(1, int(math.radians(a1 - a0) * M.rag(z) / passo))
    for i in range(n): a = math.radians(a0 + (a1 - a0) * (i + .5) / n); ball(p, mat, M.pt(a * M.rag(z), z, off), (r, r, r), seg=10, ring=7)


def fascia_oro(p, M, z, h, a0, a1, occhi=0):
    """La fascia d'oro fra due cordoni di marmo, con le perle o con gli occhi."""
    anello_s(p, ORO, M, z, [(-14, -h / 2), (9, -h / 2), (13, -h / 2 + 4), (13, h / 2 - 4), (9, h / 2), (-14, h / 2)], a0, a1)
    for e in SY: anello_s(p, MARMO, M, z + e * (h / 2 + 7), [(-14, -8), (12, -8), (18, -3), (18, 3), (12, 8), (-14, 8)], a0, a1)
    if occhi:
        for i in range(occhi): a = math.radians(a0 + (a1 - a0) * (i + .5) / occhi); R, o = M.su(a * M.rag(z), z); mandorla(p, o + R[:, 0] * 15, R[:, 1], R[:, 2], R[:, 0], h * .40)
        perle(p, MARMO, M, z, 14, 4.2, a0, a1, 30)
    else: perle(p, MARMO, M, z, 14, min(9, h * .24), a0, a1, h * .75 + 6)


def crepa(p, M, S0, Z0, lung, seme, su_=1, off=3.0, buio=None):
    """Una crepa richiusa in oro: serpeggia, si sdoppia, finisce in niente."""
    r = caso(seme); s, z, g = S0, Z0, 90 * su_ + r.uniform(-25, 25); P = [(s, z)]
    while lung > 0:
        L = r.uniform(18, 46); g += r.uniform(-48, 48); g = np.clip(g, 90 * su_ - 62, 90 * su_ + 62); s += L * math.cos(math.radians(g)); z += L * math.sin(math.radians(g)); lung -= L
        if not M.z.min() + 30 < z < M.z.max() - 40 or (buio is not None and buio(s, z)): break
        P.append((s, z))
        if r.uniform() < .30 and lung > 60: crepa(p, M, s, z, lung * .45, seme * 7 + len(P), su_, off, buio)
    if len(P) > 2: k = len(P); loft(p, ORO, [M.pt(a, b, off + 2) for a, b in P], [(3.0, 5.5 * (1 - i / k) + 1.6) for i in range(k)], (1, 0, 0), 8, exp=3)


def finestra(p, M, w, z0, imp, top, occhio=True):
    """La finestra ad arco: vetro d'anima, piombi d'oro, cornice a due giri, davanzale con le mensole, l'occhio in chiave."""
    a = math.degrees((w + 30) / M.rag(imp)); r0 = M.r - 20; giro(p, CIELO, [(M.rag(z) - 17, z) for z in np.linspace(z0 - 6, top + 6, 14)], -a, a, lambda S, T, A, Z: 1.6 * np.sin(S * .11) * np.sin(Z * .09), 12, lambda S, Z, A: ~in_arco(S, Z, w + 12, z0 - 12, imp, top + 12), 4, .02)
    L = lambda pts, r: loft(p, ORO, [M.pt(s, z, -11) for s, z in pts], [r] * len(pts), (1, 0, 0), 8, exp=4)
    L([(0, z0), (0, imp)], (6, 4.5)); [L([(-w, z), (0, z), (w, z)], (5, 3.6)) for z in np.linspace(z0, imp, 4)[1:]]; [L([(0, imp), (w * .96 * math.cos(g), imp + (top - imp) * .96 * math.sin(g))], (4.5, 3.2)) for g in np.radians([36, 72, 108, 144])]
    L([(w * .42 * math.cos(g), imp + (top - imp) * .42 * math.sin(g)) for g in np.linspace(0, PI, 15)], (5, 3.6))
    bordo(p, MARMO, M, arco(w + 13, z0, imp, top + 13), 2, (24, 13)); bordo(p, ORO, M, arco(w + 3, z0, imp, top + 3), 6, (12, 4)); bordo(p, MARMO, M, arco(w + 27, z0 - 6, imp, top + 28), 4, (12, 8), 3)
    R, o = M.su(0, z0 - 14); cuscino(p, MARMO, o + R[:, 0] * 12, (62, 2 * w + 84, 22), R=R, exp=9, n=8); cuscino(p, ORO, o + R @ V(14, 0, -14), (50, 2 * w + 66, 6), R=R, exp=9, n=6)
    for e in SY: loft(p, MARMO, [o + R @ V(28, e * (w + 8), -16), o + R @ V(26, e * (w + 8), -36), o + R @ V(8, e * (w + 8), -58), o + R @ V(-8, e * (w + 8), -66)], [(13, 12), (12, 11), (8, 8), (3, 4)], tuple(R[:, 1]), 12, exp=4)
    if occhio: R, o = M.su(0, top + 22); mandorla(p, o + R[:, 0] * 16, R[:, 1], R[:, 2], R[:, 0], w * .24)


def porta(p, M, w, imp, top, z0=0.0, ali=True):
    """La porta: l'arco a tre giri che copre lo spessore del muro, e sopra l'occhio alato."""
    A = arco(w + 11, z0, imp, top + 11); r = M.rag(imp); prof_ = 66
    loft(p, MARMO, [M.pt(s, z, -prof_ + 24) for s, z in A], [(prof_ + 16, 11)] * len(A), (1, 0, 0), 14, exp=9); bordo(p, ORO, M, arco(w + 26, z0, imp, top + 27), 22, (16, 7)); bordo(p, MARMO, M, arco(w + 44, z0, imp, top + 45), 12, (26, 15), 5); bordo(p, ORO, M, arco(w + 62, z0, imp, top + 63), 8, (14, 5))
    for s, z in arco(w + 44, z0 + 40, imp, top + 45, 21)[::2]: ball(p, ORO, M.pt(s, z, 40), (5, 5, 5), seg=10, ring=7)
    for e in SY:
        for h, k in ((0, 1.0), (26, .86)): R, o = M.su(e * (w + 40), z0 + h + 13); cuscino(p, MARMO, o + R[:, 0] * 14, (64 * k, 92 * k, 26), R=R, exp=10, n=6)
    if ali:
        R, o = M.su(0, top + 86); mandorla(p, o + R[:, 0] * 26, R[:, 1], R[:, 2], R[:, 0], 27)
        for e in SY:
            for i in range(6): g = math.radians(60 - 17 * i); L = 118 - 9 * abs(i - 2); q = R @ V(0, e * math.cos(g), math.sin(g)); a = o + R @ V(20 - i * 1.5, e * 20, 2); b = a + q * L; b = M.pt(math.atan2(b[1], b[0]) * M.rag(b[2]), b[2], 15 - i * 1.5); penna(p, a, b, 13, asse=tuple(unit(np.cross(R[:, 0], q))), curva=tuple(R[:, 0] * 9), sp=3)


# ------------------------------------------------------------------------------------------------ le campane
def spicchio(H, rim, seme=1, ap=None, fin=True, m=30.0, squame=36, aperta=False):
    """Sessanta gradi di campana: baccellature in basso, piume di pietra a meta', la calotta a spicchi, le fasce d'oro. ap = la porta (w, imposta, cima)."""
    p = Pezzo(); H *= B; Kz = np.concatenate([np.linspace(0, .7, 50), .7 + .3 * np.sin(np.linspace(0, PI / 2, 34))[1:]]); prof = [(max(1.0, float(campana_r(k, rim)) * B + F_), k * H + (F_ if k >= 1 else F_ * max(0, (k - .7) / .3) ** 2)) for k in Kz]; M = Muro(prof); HT = prof[-1][1]
    w, z0, imp, top = 1.7 * B, .36 * H, .49 * H, .60 * H; nf = int(squame * 60 / 360); al = .34 * H / max(4, round(.34 * H / 62))
    lung = np.concatenate([[0], np.cumsum(np.hypot(np.diff(M.r), np.diff(M.z)))])
    def fn(S, T, A, Z):
        K = Z / H; s = A / math.radians(m); h = 1.2 * rum(np.stack([S, Z, S * 0], -1), .012, seme)
        c = np.abs(np.sin(s * PI * 4)) ** .55; giu = sm(.095, .125, K) * (1 - sm(.255, .275, K)); h = h + giu * (13 * c - 5) * np.where(sm(.11, .15, K) > 0, 1, 1)
        v = (Z - .325 * H) / al; j = np.floor(v); t = v - j; q = ((s + 1) * nf / 2 + (j % 2) * .5) % 1.0 * 2 - 1; bd = t - .46 * q * q; su_ = sm(-.08, .08, bd); pi_ = su_ * (12 * (1 - np.clip(bd, 0, 1)) + 2.4 * np.exp(-(q * 5) ** 2)) - 1.2 * np.abs(np.sin((q + .7 * np.abs(t)) * 16)) * su_; zona = sm(.325, .335, K) * (1 - sm(.648, .658, K)); h = h + pi_ * zona
        c2 = np.abs(np.cos(s * PI * 2)) ** .6; h = h + sm(.715, .75, K) * (12 * c2 - 4) * (1 - sm(.93, .985, K)); return h
    def buco(S, Z, A): b = in_arco(S, Z, w + 6, z0 - 4, imp, top + 6) if fin else np.zeros(S.shape, bool); return b | in_arco(S, Z, ap[0] + 8, -9, ap[1], ap[2] + 8) if ap else b
    giro(p, MARMO, prof, -m, m, fn, 6.5, buco, 16, .030, col=lambda S, T, A, Z: 1.02 - .10 * np.clip(rum(np.stack([S * .7, Z * .16, S * 0], -1), .03, seme + 3), 0, 1))
    g0 = math.degrees((ap[0] + 70) / M.rag(40)) if ap else 0
    for a0, a1 in (((-m, -g0), (g0, m)) if ap else ((-m, m),)):
        anello_s(p, MARMO, M, 0, [(-30, 0), (22, 0), (28, 6), (28, 24), (18, 32), (-30, 32)], a0, a1); anello_s(p, ORO, M, 32, [(-20, 0), (16, 0), (20, 5), (14, 12), (-20, 14)], a0, a1); perle(p, ORO, M, 15, 29, 5.5, a0, a1, 34)
    zf = .30 * H
    if not ap or ap[2] + 40 < zf: fascia_oro(p, M, zf, .040 * H + 10, -m, m, 2)
    else: a = math.degrees((ap[0] + 72) / M.rag(zf)); [fascia_oro(p, M, zf, .040 * H + 10, *q, 0) for q in ((-m, -a), (a, m)) if q[1] - q[0] > 1]
    fascia_oro(p, M, .685 * H, .035 * H + 9, -m, m, 0); anello_s(p, ORO, M, .965 * H, [(-12, -6), (8, -6), (12, 0), (8, 6), (-12, 6)], -m, m)
    if fin: finestra(p, M, w, z0, imp, top)
    if ap: porta(p, M, *ap, ali=H > 900)
    buio = lambda s, z: (fin and in_arco(np.array(s), np.array(z), w + 60, z0 - 60, imp, top + 60)) or (ap and in_arco(np.array(s), np.array(z), ap[0] + 80, -9, ap[1], ap[2] + 150)); r = caso(seme)
    for i in range(3): crepa(p, M, r.uniform(-.8, .8) * math.radians(m) * M.rag(.4 * H), H * (.34, .72, .13)[i], H * .30, seme * 11 + i, 1, 11 if i != 1 else 8, buio)
    for e in (1,):      # la costola fra uno spicchio e l'altro
        zz = np.linspace(40, HT * .985, 44); loft(p, MARMO, [M.pt(e * math.radians(m) * M.rag(z), z, 7) for z in zz], [(17, max(3.0, 13 * min(1, M.rag(z) / 260))) for z in zz], (math.cos(math.radians(m)), e * math.sin(math.radians(m)), 0), 14, exp=4); [ball(p, ORO, M.pt(e * math.radians(m) * M.rag(z), z, 25), (6.5, 6.5, 6.5) if M.rag(z) > 200 else (4, 4, 4), seg=12, ring=8) for z in np.linspace(70, HT * .94, 15)]
    return p


def Cima():
    """In cima alla campana: il bocciolo di foglie e l'anello d'oro dove passa la catena. z 0 = il colmo dei blocchi."""
    p = Pezzo(); tornio(p, MARMO, [(1, -30), (96, -30), (104, -18), (98, 4), (70, 26), (44, 40), (40, 62), (52, 72), (52, 82), (1, 82)], seg=56, smusso=4); tornio(p, ORO, [(1, 80), (56, 80), (60, 88), (54, 96), (1, 96)], seg=48)
    for i in range(10): foglia(p, ORO, Rz(36 * i) @ V(66, 0, 18), 74, 20, Rz(36 * i), .8)
    ring_tube(p, ORO, np.array([(0, 54 * math.cos(a), 142 + 58 * math.sin(a)) for a in np.linspace(0, 2 * PI, 49)[:-1]]), 15, 14); return p


def battaglio():
    p = Pezzo(); cyl(p, ORO, (0, 0, 0), (0, 0, -760), 46, 46, seg=22); [tornio(p, MARMO, [(40, -10), (60, -10), (60, 10), (40, 10)], (0, 0, z), 30) for z in (-90, -300, -520)]; ball(p, ORO, (0, 0, -800), (134, 134, 140), seg=40, ring=26); tornio(p, MARMO, [(120, -16), (146, -16), (150, 0), (146, 16), (120, 16)], (0, 0, -800), 56); [mandorla(p, V(0, 0, -800) + Rz(90 * i) @ V(140, 0, 0), Rz(90 * i) @ V(0, 1, 0), V(0, 0, 1), Rz(90 * i) @ V(1, 0, 0), 30) for i in range(4)]; return p


# ------------------------------------------------------------------------------------------------ le isole e le scale
def roccia(R, alto, deep, a0, a1, passo, seme, onde, sf=0.0, esp=.62, amp=(.09, .06), buco=None):
    """Il ventre di un'isola: marmo spaccato a colonne, gli strati, le vene d'oro. sf = gradi in cui il rilievo sfuma ai bordi (per i settori)."""
    p = Pezzo(); kk = 1 - np.linspace(0, 1, 46) ** 1.5; prof = [(max(2.0, R * B * (1 - k ** 1.7) ** esp + F_), alto * B - k * deep * B - (F_ if k > .98 else 0)) for k in kk]; prof = sorted(prof, key=lambda q: q[1]); m = math.radians(a1 - a0) / 2; c = math.radians((a0 + a1) / 2)
    def fn(S, T, A, Z):
        K = np.clip((alto * B - Z) / (deep * B), 0, 1); Rr = R * B * np.clip(1 - K ** 1.7, 0, 1) ** esp; h = Rr * (amp[0] * np.sin(A * onde + 1) * K + (amp[1] * np.sin(A * 11 + Z / B) if amp[1] else 0)); X = np.stack([np.cos(A) * R * B, np.sin(A) * R * B, Z * .35], -1)
        g = 34 * (np.abs(rum(X, .0055, seme)) ** .6) + 16 * np.abs(rum(X, .016, seme + 1)) + 5 * rum(X, .05, seme + 2); st = 7 * np.abs(np.sin(Z * .035 + 2 * rum(X, .004, 3))) ** 3; f = 1 if not sf else sm(0, math.radians(sf), m - np.abs(A - c)); return h * sm(.12, .35, K) + (g + st) * f * sm(.13, .32, K) + 4 * (1 - f)
    P, N = giro(p, GRIGIO, prof, a0, a1, fn, passo, buco, 40 if buco else 10, .012, col=lambda S, T, A, Z: 1.12 - .35 * np.abs(np.sin(Z * .035)) ** 5)
    r = caso(seme); na, nt = P.shape[:2]      # le vene: camminano sulla griglia della roccia
    for i in range(int(16 * (a1 - a0) / 360) + 4):
        a, t = r.randint(4, na - 4), int(nt * r.uniform(.45, .96)); L = []
        for k in range(r.randint(8, 20)): L.append(P[a % na, t] + N[a % na, t] * 2); a += r.randint(-3, 4); t -= r.randint(1, 4)
        a_ok = len(L) > 4 and t > 2
        if a_ok: loft(p, CIELO if i % 3 == 0 else ORO, L, [(4.5 * (1 - j / len(L)) + 1.2, 8 * (1 - j / len(L)) + 1.6) for j in range(len(L))], (0, 0, 1), 7, exp=3)
    return p


def Isola():
    """L'isola piccola: il ventre di roccia, il labbro di marmo e oro, il pavimento a raggiera."""
    p = roccia(RI, ISOLA, 11, 0, 360, 13, 4, 5); R = RI * B + F_; z = ISOLA * B; cinta_ = [(R - 60, z - 62), (R - 8, z - 62), (R - 4, z - 40), (R + 8, z - 26), (R + 10, z - 4), (R + 2, z + 5), (R - 60, z + 5)]; tornio(p, MARMO, cinta_, (0, 0, 0), 144, None, 3); tornio(p, ORO, [(R - 20, z - 50), (R + 4, z - 46), (R + 6, z - 38), (R - 20, z - 34)], (0, 0, 0), 144)
    for i in range(72): a = 2 * PI * i / 72; ball(p, ORO, (math.cos(a) * (R + 9), math.sin(a) * (R + 9), z - 15), (5, 5, 5), seg=9, ring=6)
    pavimento(p, RI * B - 20, 420, z, 24); return p


def pavimento(p, R1, R0, z, n, a0=0, a1=360, salta=None):
    """Lastre a raggiera, fughe e filetti d'oro: tre centimetri sopra i blocchi."""
    fr = np.linspace(R0, R1, 4)
    for j in range(3):
        for i in range(n):
            g0, g1 = (math.radians(a0 + (a1 - a0) * (i + k + .5 * (j % 2)) / n) for k in (0, 1)); d = 1.6; r0, r1 = fr[j] + 2, fr[j + 1] - (10 if j < 2 else 2)
            if salta and salta(r0, r1, g0, g1): continue
            t = np.linspace(g0, g1, 5); vs = [V(math.cos(a) * r + 0, math.sin(a) * r, z + 3) for r in (r0, r1) for a in np.linspace(g0 + d / r, g1 - d / r, 5)]; vs += [v - V(0, 0, 9) for v in vs]
            p.add(np.array(vs), [(k, 5 + k, 6 + k, 1 + k)[::-1] for k in range(4)] + [(k + 1, k + 11, k + 10, k) for k in range(4)][::-1] + [(5 + k, 15 + k, 16 + k, 6 + k)[::-1] for k in range(4)] + [(0, 10, 15, 5)[::-1], (4, 9, 19, 14)[::-1]], MARMO if (i + j) % 2 else PIETRA)
        if j < 2 and a1 - a0 >= 360: tornio(p, ORO, [(fr[j + 1] - 8, z - 4), (fr[j + 1], z - 4), (fr[j + 1], z + 4), (fr[j + 1] - 8, z + 4)], (0, 0, 0), 120, None, .8)
    return p


def Parapetto(R=RI * B - 25, gr=34.0, n=7):
    """Un tratto di balaustra: 34 gradi attorno al bordo dell'isola piccola."""
    q = Balaustra(); arcc = math.radians(gr) * R / n; p = Pezzo()
    for i in range(n):
        g = Pezzo(); g.join(q)
        for v in g.v: r, a = np.hypot(v[:, 0], v[:, 1]) - 740.0, np.arctan2(v[:, 1], v[:, 0]) * 740.0; y = a * arcc / 64.8 + (i - (n - 1) / 2) * arcc; v[:, 0], v[:, 1] = np.cos(y / R) * (R + r), np.sin(y / R) * (R + r)
        p.join(g)
    return p


def Pilastrino():
    p = Pezzo(); cuscino(p, MARMO, (0, 0, 12), (86, 86, 24), exp=12, n=7); cuscino(p, MARMO, (0, 0, 62), (62, 62, 84), exp=14, n=8); cuscino(p, ORO, (0, 0, 27), (74, 74, 7), exp=12, n=6); cuscino(p, MARMO, (0, 0, 112), (84, 84, 18), exp=12, n=7); cuscino(p, ORO, (0, 0, 102), (72, 72, 5), exp=12, n=6)
    for i in range(4): R = Rz(90 * i); mandorla(p, R @ V(31, 0, 64), R @ V(0, 1, 0), V(0, 0, 1), R @ V(1, 0, 0), 15)
    tornio(p, ORO, [(1, 120), (22, 120), (16, 130), (12, 138), (24, 152), (34, 170), (1, 172)], seg=32, smusso=2); ball(p, LUCE, (0, 0, 196), (24, 24, 31), seg=28, ring=20); [loft(p, ORO, spline([Rz(60 * i) @ V(30, 0, 166), Rz(60 * i) @ V(33, 0, 192), Rz(60 * i) @ V(20, 0, 222), Rz(60 * i) @ V(3, 0, 240)], 12), np.linspace(4, 1.6, 12), tuple(Rz(60 * i) @ V(0, 1, 0)), 8) for i in range(6)]; return p


def lastra_luce(p, arco_, r0, r1, z, sp=106.0, bordi=True):
    """Un gradino di luce: il telaio di marmo e oro, i vetri d'anima sopra, davanti e sotto. A spicchio, centrato sull'angolo 0."""
    a = math.degrees(arco_) / 2 - .10; lm = math.degrees(15 / r1)
    def sett(mat, x0, x1, z0, z1, g, sm_=2.0, passo=26): giro(p, mat, [(x0, z0), (x1 - sm_, z0), (x1, z0 + sm_), (x1, z1 - sm_), (x1 - sm_, z1), (x0 + sm_, z1), (x0, z1 - sm_), (x0, z0)], -g, g, None, passo, None, .1, 0); [pelle_tappo(p, mat, x0, x1, z0, z1, e * g) for e in SY]
    sett(CIELO, r0 + 14, r1 - 14, z - sp + 14, z - 5, a - lm); sett(MARMO, r0, r0 + 20, z - sp, z + 3, a); sett(MARMO, r1 - 22, r1, z - sp, z + 3, a); sett(ORO, r1 - 5, r1 + 5, z - sp * .5 - 8, z - sp * .5 + 8, a); sett(ORO, r1 - 25, r1 - 19, z - 2, z + 5, a); sett(ORO, r0 + 17, r0 + 23, z - 2, z + 5, a)
    for e in SY:      # i due bordi del passo, e le nervature sul vetro
        R = Rz(e * (a - lm / 2)); cuscino(p, MARMO, R @ V((r0 + r1) / 2, 0, z - sp / 2 + 1), (r1 - r0 - 34, 13, sp + 4), R=R, exp=16, n=8); cuscino(p, ORO, R @ V((r0 + r1) / 2, 0, z + 2), (r1 - r0 - 40, 6, 5), R=R, exp=9, n=6)
    for k in (-1, 0, 1): R = Rz(a * .5 * k); cuscino(p, ORO, R @ V((r0 + r1) / 2, 0, z - 4), (r1 - r0 - 40, 5, 5), R=R, exp=8, n=5)
    for k in range(-2, 3): R = Rz(a * .4 * k); ball(p, ORO, R @ V(r1 + 3, 0, z - sp * .22), (6, 6, 6), seg=10, ring=7)
    return p


def pelle_tappo(p, mat, x0, x1, z0, z1, g):
    R = Rz(g); y = V(0, math.copysign(1, g), 0); vs = np.array([R @ V(x, 0, z) for x, z in ((x0, z0), (x1, z0), (x1, z1), (x0, z1))]); w = vs * V(1, -1, 1); n = (R @ y) * V(1, -1, 1); f = (0, 1, 2, 3); f = f if np.dot(np.cross(w[1] - w[0], w[2] - w[0]), n) > 0 else f[::-1]; p.add(vs, [f], mat)


def Gradino(): return lastra_luce(Pezzo(), 4.0 / 14, RI * B + F_ + 17, (RI + 5.0) * B + F_, 6)
def GradinoBasso(): return lastra_luce(Pezzo(), 4.0 / 14, RI * B + 2, (RI + 5.0) * B + F_, 6)
def GradinoB(): return lastra_luce(Pezzo(), 5.2 / 24, 527, 13.3 * B + F_, 6)


def Vessillo():
    """Il primo gradino: due lumi bassi a terra che dicono 'si sale di qui'."""
    p = Pezzo(); r = (RI + 5.0) * B + 90; q = Pilastrino(); metti(p, q, E3, V(r, 0, 0)); return p


# ------------------------------------------------------------------------------------------------ bracci, catene, corone
def curva2(a, b, c, n): t = np.linspace(0, 1, n)[:, None]; return (1 - t) ** 2 * V(*a) + 2 * t * (1 - t) * V(*b) + t * t * V(*c)


def Braccio():
    """L'ala di marmo che regge la campana (verso +y): l'osso scolpito, tre file di penne in fuori, gli anelli d'oro."""
    p = Pezzo(); P = curva2(V(0, 17.3, -1) * B, V(0, 21.0, 28.5) * B, V(0, 0, 38) * B, 44); t = np.linspace(0, 1, 44); r = (2.1 + (1.3 - 2.1) * t) * B + 34; T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]; N = np.stack([T[:, 0] * 0, T[:, 2], -T[:, 1]], 1); N *= np.sign(N[:, 1:2] + N[:, 2:3] + 1e-6)
    loft(p, MARMO, list(P), [(x, x) for x in r], (1, 0, 0), 40, disp=lambda u, th: 1 - .07 * np.abs(np.sin(th * 5)) ** 3 + .03 * np.sin(u * 30))
    for k in (2, 11, 20, 29, 38): d = T[k]; R = np.stack([V(1, 0, 0), np.cross(d, V(1, 0, 0)), d], 1); R = R if np.linalg.det(R) > 0 else R @ np.diag([1, -1, 1.0]); tornio(p, ORO, [(r[k] - 12, -26), (r[k] + 7, -26), (r[k] + 13, -18), (r[k] + 13, 18), (r[k] + 7, 26), (r[k] - 12, 26)], tuple(P[k]), 44, R, 3); [mandorla(p, P[k] + R @ (Rz(90 * i) @ V(r[k] + 12, 0, 0)), R @ Rz(90 * i) @ V(0, 1, 0), d, R @ Rz(90 * i) @ V(1, 0, 0), 17) for i in range(4)]
    e1 = np.cross(T, V(1, 0, 0))
    for k in range(3, 42, 2):      # le piume corte che coprono l'osso, una fila sull'altra
        for j in range(9):
            a = -PI / 2 + (j + .5 * (k // 2 % 2)) * PI * 1.56 / 8 - PI * .28 - PI * .5; u = V(1, 0, 0) * math.cos(a) + e1[k] * np.sign(e1[k] @ -N[k]) * -math.sin(a); o = P[k] + u * (r[k] - 5); w_ = r[k] * .40; d = unit(T[k] + u * .10); penna(p, o, o + d * r[k] * 1.25, w_, asse=tuple(unit(np.cross(d, u))), sp=5, curva=tuple(u * 5))
    for fila_, (L0, w, x, passo, k0) in enumerate(((330, 44, 0, 2, 5), (210, 36, 34, 2, 6), (210, 36, -34, 2, 6), (120, 28, 58, 2, 5), (120, 28, -58, 2, 5))):      # le penne: lunghe a meta' dell'ala
        for k in range(k0, 41, passo):
            L = L0 * (.55 + .45 * math.sin(PI * min(1, t[k] * 1.15))); a = P[k] + N[k] * r[k] * .55 + V(x, 0, 0); d = unit(N[k] * 1.0 + T[k] * .75 + V(x * .0035, 0, 0)); penna(p, a, a + d * L, w, curva=tuple(-T[k] * L * .10), asse=tuple(unit(np.cross(V(1, 0, 0), d))), sp=7)
    cuscino(p, MARMO, P[0] + V(0, 0, 58), (300, 300, 34), exp=9, n=9); cuscino(p, ORO, P[0] + V(0, 0, 80), (276, 276, 12), exp=9, n=8); return p


def corona(R, r=40.0, raggi=0, sdraiata=True, foglie=34):
    """L'aureola d'oro: un serto di foglie attorno a un anello di luce. sdraiata = nel piano xy, se no in piedi (yz)."""
    p = Pezzo(); M_ = E3 if sdraiata else AX; tornio(p, ORO, [(R + r * math.cos(a), r * math.sin(a)) for a in np.linspace(0, 2 * PI, 17)[:-1]], (0, 0, 0), max(48, int(R * .5)), M_, .5); ring_tube(p, LUCE, np.array([M_ @ V(math.cos(a) * (R - r - 1), math.sin(a) * (R - r - 1), 0) for a in np.linspace(0, 2 * PI, 97)[:-1]]), r * .22, 10)
    for e in SY: ring_tube(p, MARMO, np.array([M_ @ V(math.cos(a) * R, math.sin(a) * R, e * (r + 2)) for a in np.linspace(0, 2 * PI, 97)[:-1]]), r * .20, 9)
    for i in range(foglie):
        a = 2 * PI * i / foglie; d, t = V(math.cos(a), math.sin(a), 0), V(-math.sin(a), math.cos(a), 0)
        for e in SY: loft(p, ORO, [M_ @ q for q in spline([d * (R + r * .5) + V(0, 0, e * r * .55), d * (R + r * 1.35) + t * r * .9 + V(0, 0, e * r * .85), d * (R + r * 1.75) + t * r * 2.2 + V(0, 0, e * r * .7)], 9)], [(x, r * .10) for x in np.array([.18, .40, .52, .56, .52, .42, .28, .14, .03]) * r], tuple(M_ @ (d * .5 + V(0, 0, 1) * .2 - t * .4)), 8)
    for i in range(raggi):
        a = 2 * PI * (i + .5) / raggi; d = V(math.cos(a), math.sin(a), 0); L = r * (4.6 if i % 2 else 3.2); loft(p, ORO, [M_ @ (d * (R + r * .6)), M_ @ (d * (R + r * .6 + L * .5)), M_ @ (d * (R + r * .6 + L))], [(r * .36, r * .24), (r * .26, r * .18), (1.5, 1.5)], tuple(M_ @ V(-d[1], d[0], 0)), 10, exp=1.4)
    return p


def Aureola():
    """L'aureola in piedi in cima ai bracci: raggio 3.4 blocchi, col suo nodo."""
    p = corona(170, 58, 12, False, 22); tornio(p, MARMO, [(1, -250), (92, -250), (104, -232), (88, -212), (66, -200), (58, -178), (1, -178)], seg=48, smusso=4); tornio(p, ORO, [(1, -205), (80, -205), (84, -196), (76, -188), (1, -188)], seg=48); return p


def Catena():
    """Quattro blocchi di catena (z da 0 a 200): le maglie d'oro e, dentro, il filo d'anima."""
    p = Pezzo(); cyl(p, LUCE, (0, 0, 0), (0, 0, 200), 7, seg=10, bevel=0)
    for i in range(4):
        z = 25 + 50 * i; u = V(1, 0, 0) if i % 2 else V(0, 1, 0); q = [V(0, 0, z) + u * 23 * np.sign(math.cos(a)) * abs(math.cos(a)) ** .6 + V(0, 0, 37 * math.sin(a)) for a in np.linspace(0, 2 * PI, 33)[:-1]]; ring_tube(p, ORO, np.array(q), 10.5, 10); [ball(p, MARMO, V(0, 0, z) + u * 24 * e, (13, 13, 15), seg=12, ring=8) for e in SY]
    return p


def Pilone():
    """Il pilastro delle tre campane (z 0..36 blocchi): fusto a spirale, anelli, il capitello che si apre in tre."""
    p = Pezzo(); prof = [(2.2 * B + 40 - 10 * t, 120 + 1560 * t) for t in np.linspace(0, 1, 40)]; giro(p, MARMO, prof, 0, 360, lambda S, T, A, Z: 11 * np.abs(np.sin(A * 5 + Z * .0062)) ** .6 - 4, 7, None, 8, .03); M = Muro(prof)
    tornio(p, MARMO, [(1, 0), (206, 0), (206, 30), (190, 42), (196, 62), (186, 84), (168, 96), (160, 124), (1, 124)], seg=72, smusso=4); tornio(p, ORO, [(150, 96), (176, 98), (178, 108), (150, 112)], seg=72)
    for z in (2, 10, 18, 26, 34):
        z = z * B + 25; r = M.rag(z); tornio(p, ORO, [(r - 20, -30), (r + 30, -30), (r + 38, -20), (r + 38, 20), (r + 30, 30), (r - 20, 30)], (0, 0, z), 64, None, 3); [mandorla(p, V(0, 0, z) + Rz(60 * i) @ V(r + 37, 0, 0), Rz(60 * i) @ V(0, 1, 0), V(0, 0, 1), Rz(60 * i) @ V(1, 0, 0), 22) for i in range(6)]
    [foglia(p, MARMO, Rz(30 * i) @ V(140, 0, 1500), 190, 44, Rz(30 * i), .85) for i in range(12)]; tornio(p, MARMO, [(1, 1680), (180, 1680), (196, 1700), (196, 1730), (150, 1750), (1, 1760)], seg=72, smusso=4); tornio(p, ORO, [(1, 1752), (130, 1752), (90, 1800), (40, 1840), (30, 1880), (1, 1890)], seg=48, smusso=3); return p


def Mensola():
    """Il braccio che esce dal pilone (lungo x, 11.7 blocchi) e regge la catena: un'ala piegata. Origine nel centro del pilone."""
    p = Pezzo(); L = 11.7 * B; loft(p, MARMO, [(120, 0, 0), (L * .5, 0, 6), (L, 0, 0), (L + 46, 0, -6)], [(98, 92), (88, 84), (80, 78), (60, 58)], (0, 1, 0), 24, exp=3); [cyl(p, ORO, (x - 12, 0, 2), (x + 12, 0, 2), 100 - (x - 200) * .03, seg=32) for x in (210, 380, L + 6)]; ball(p, ORO, (L + 60, 0, -4), (30, 30, 30), seg=20, ring=14)
    for e in SY:
        for i in range(9): x = 200 + 44 * i; d = unit(V(-.55, e * .55, 1)); penna(p, V(x, e * 40, 50), V(x, e * 40, 50) + d * (190 - 12 * abs(i - 4)), 30, asse=tuple(unit(np.cross(V(0, 1, 0), d))), sp=6, curva=(-20, 0, 0))
    return p


def Serto(): return corona(350, 60, 14, True, 36)
def Raggiera(): p = Pezzo(); [loft(p, ORO, [Rz(90 * i) @ V(10, 0, -90), Rz(90 * i) @ V(180, 0, -50), Rz(90 * i) @ V(322, 0, -4)], [(88, 88), (84, 82), (78, 74)], tuple(Rz(90 * i) @ V(0, 1, 0)), 16, exp=3) for i in range(4)]; return p


# ------------------------------------------------------------------------------------------------ il calice e l'albero d'oro
def Calice():
    """La coppa sulla cupola (z 0 = dove comincia, alta 10 blocchi): petali di marmo, l'orlo d'oro, l'acqua che brilla."""
    p = Pezzo(); r = lambda k: (3 + 7.6 * k ** 1.7) * B + F_; prof = [(r(k), k * 500) for k in np.linspace(.02, 1, 44)]; giro(p, MARMO, prof, 0, 360, lambda S, T, A, Z: (15 * np.abs(np.cos(A * 8)) ** .6 - 5) * sm(60, 160, Z) * (1 - sm(400, 450, Z)), 7, None, 8, .03); M = Muro(prof)
    for z, h in ((34, 40), (462, 44)): fascia_oro(p, M, z, h, -180, 180, 12 if z > 100 else 0)
    R = r(1); tornio(p, MARMO, [(R - 148, 470), (R - 10, 470), (R + 22, 486), (R + 22, 506), (R - 6, 516), (R - 136, 514), (R - 148, 500)], (0, 0, 0), 128, None, 4); giro(p, CIELO, [(R - 120, 392), (60, 396)], 0, 360, lambda S, T, A, Z: 3 * np.sin(T * .06), 24, None, 3, .01)
    for i in range(16): a = 22.5 * i + 11.25; q, o = Rz(a), None; foglia(p, ORO, q @ V(M.rag(70) + 4, 0, 60), 150, 34, q @ Ry(24), .5)
    return p


def Albero():
    """L'albero d'oro: tronco bianco ritorto, rami, migliaia di foglie. z 0 = la radice (sei blocchi dentro la coppa)."""
    p = Pezzo(); r = caso(9); C = [V(math.cos(k * 1.05) * 3.4, math.sin(k * 1.05) * 3.4, 11 + (1.1, -.6, 1.8, .2, -1.2, 1.4)[k]) * B for k in range(6)]; t = spline([(0, 0, -40), (10, 14, 160), (-6, 6, 330), (30, 0, 520)], 40)
    loft(p, MARMO, t, [100 - 1.05 * i + 26 * math.exp(-i / 4) for i in range(40)], (1, 0, 0), 30, disp=lambda u, th: 1 + .10 * np.abs(np.sin(th * 3 + u * 9)) - .05); tubo_ = [t[i] + V(math.cos(i * .33) * (104 - i * 1.0), math.sin(i * .33) * (104 - i * 1.0), 0) for i in range(0, 40, 2)]; tube(p, ORO, tubo_, 9, 5, seg=8, n=60)
    for c in C: a = t[30]; q = spline([a, (a + c) / 2 + V(0, 0, -50), c + V(0, 0, 40)], 14); loft(p, MARMO, q, np.linspace(44, 10, 14), (0, 0, 1), 12); [loft(p, MARMO, spline([q[5 + j], q[5 + j] * .3 + c * .7 + r.normal(size=3) * 70, c + r.normal(size=3) * 100], 9), np.linspace(17, 4, 9), (0, 0, 1), 8) for j in range(4)]
    F = np.array([(0, 0, 0), (.33, .5, .10), (1, 0, 0), (.33, -.5, .10), (.45, 0, -.06)]); fac = [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (4, 1, 0), (4, 2, 1), (4, 3, 2), (4, 0, 3)]
    for mat, n in ((ORO, 520), (Mat((0.62, 0.46, 0.19), .36, .7, edge=(.8, .62, .3), var=.3), 460), (CIELO, 60)):
        vs, fs = [], []
        for c in C:
            for i in range(n):
                d = unit(r.normal(size=3)); o = c + d * V(178, 178, 140) * r.uniform(.72, 1.10); x = unit(d + r.normal(size=3) * .7 + V(0, 0, -.3)); y = unit(np.cross(x, r.normal(size=3))); z = np.cross(x, y); L = r.uniform(26, 44); k = len(vs); vs += [o + (x * a + y * b * .62 + z * e) * L for a, b, e in F]; fs += [tuple(k + j for j in f) for f in fac]
        p.add(np.array(vs), fs, mat)
    return p


# ------------------------------------------------------------------------------------------------ il campanile
def ColonnaAlta():
    """Una colonna del campanile (z 0..44 blocchi): fusto scanalato e rudentato, tre anelli, capitello d'acanto."""
    p = Pezzo(); prof = [(1.5 * B + 40 - 7 * t, 90 + 1980 * t) for t in np.linspace(0, 1, 60)]; giro(p, MARMO, prof, 0, 360, lambda S, T, A, Z: 7 * np.abs(np.cos(A * 9)) ** .6 - 3, 6, None, 8, .04); M = Muro(prof)
    cuscino(p, MARMO, (0, 0, 26), (242, 242, 54), exp=14, n=9); cuscino(p, ORO, (0, 0, 56), (232, 232, 8), exp=14, n=8); tornio(p, MARMO, [(1, 58), (120, 58), (124, 70), (122, 84), (118, 96), (112, 104), (1, 104)], seg=64, smusso=3)
    for z in (725, 1425, 2125): r = M.rag(z); tornio(p, ORO, [(r - 14, -28), (r + 26, -28), (r + 34, -18), (r + 34, 18), (r + 26, 28), (r - 14, 28)], (0, 0, z), 56, None, 3) if z < 2000 else None; [ball(p, MARMO, V(0, 0, z) + Rz(30 * i) @ V(r + 34, 0, 0), (7, 7, 7), seg=10, ring=7) for i in range(12)] if z < 2000 else None
    for h, L, w, n0 in ((2010, 130, 30, 0), (2020, 180, 26, 1)): [foglia(p, MARMO, Rz(45 * i + 22.5 * n0) @ V(106, 0, h), L, w, Rz(45 * i + 22.5 * n0), .7) for i in range(8)]
    tornio(p, ORO, [(1, 1996), (122, 1996), (128, 2006), (120, 2016), (1, 2016)], seg=56); cuscino(p, MARMO, (0, 0, 2176), (300, 300, 46), exp=12, n=9); cuscino(p, ORO, (0, 0, 2150), (276, 276, 8), exp=12, n=8); return p


def Costolone():
    """L'arco che dal capitello chiude al centro (verso il centro = -x). Origine sul capitello, quota 43 blocchi sopra l'isola."""
    p = Pezzo(); P = curva2((0, 0, 0), V(-3.32, 0, 9) * B, V(-16.6, 0, 12) * B, 40); loft(p, MARMO, list(P), [(1.4 * B + 38 - .5 * i,) * 2 for i in range(40)], (0, 1, 0), 40, exp=5, disp=lambda u, th: 1 - .10 * (np.abs(np.sin(th * 2)) > .42) * (np.abs(np.sin(th * 2)) < 2)); T = np.gradient(P, axis=0); T /= np.linalg.norm(T, axis=1)[:, None]
    for k in range(3, 38, 3): n = np.cross(T[k], V(0, 1, 0)); n = n * np.sign(n[2] + 1e-6); foglia(p, ORO, P[k] + n * (84 - .5 * k), 150 - k, 44 - .3 * k, np.stack([unit(-T[k]), np.cross(n, unit(-T[k])), n], 1), .8, 16)
    for k in (8, 20, 32): R = np.stack([V(0, 1, 0), np.cross(T[k], V(0, 1, 0)), T[k]], 1); R = R if np.linalg.det(R) > 0 else R @ np.diag([1, -1, 1.0]); tornio(p, ORO, [(80, -18), (124 - .5 * k, -18), (130 - .5 * k, 0), (124 - .5 * k, 18), (80, 18)], tuple(P[k]), 40, R, 3)
    return p


def Chiave():
    """Dove i quattro archi si incontrano: il nodo, il puntale, l'aureola sdraiata (quota 55 blocchi sopra l'isola)."""
    p = Pezzo(); tornio(p, MARMO, [(1, -96), (60, -96), (120, -60), (140, 0), (120, 50), (80, 74), (1, 80)], seg=56, smusso=5); tornio(p, ORO, [(120, -14), (150, -10), (154, 0), (150, 10), (120, 14)], seg=56); tornio(p, ORO, [(1, 70), (74, 74), (54, 110), (44, 200), (50, 232), (40, 250), (1, 256)], seg=40, smusso=3)
    c = corona(200, 58, 12, True, 24); p.join(c, t=V(0, 0, 250)); [loft(p, ORO, [Rz(90 * i) @ V(20, 0, 236), Rz(90 * i) @ V(168, 0, 250)], [(44, 40), (40, 36)], tuple(Rz(90 * i) @ V(0, 1, 0)), 12, exp=3) for i in range(4)]; return p


def Disco():
    """Il piano di luce a meta' del campanile: un rosone (raggio 9.6 blocchi). z 0 = il pavimento."""
    p = Pezzo(); R = 9.6 * B + 30; giro(p, CIELO, [(56, -62), (R - 34, -62), (R - 34, 2), (56, 2)][1:3] + [(56, 2)], 0, 360, None, 30, None, 2, 0); giro(p, CIELO, [(56, -60), (R - 34, -60)], 0, 360, None, 40, None, 2, 0); tornio(p, MARMO, [(R - 46, -70), (R, -70), (R + 8, -58), (R + 8, -4), (R, 6), (R - 46, 6)], (0, 0, 0), 120, None, 3); tornio(p, ORO, [(R - 60, -4), (R - 44, -4), (R - 44, 8), (R - 60, 8)], (0, 0, 0), 120); tornio(p, ORO, [(46, -72), (74, -72), (74, 8), (46, 8)], (0, 0, 0), 48)
    for i in range(12): a = Rz(30 * i); loft(p, MARMO, [a @ V(70, 0, 1), a @ V(R - 50, 0, 1)], [(6, 9), (6, 9)], (0, 0, 1), 8, exp=5); [loft(p, ORO, [a @ (Rz(15) @ V(R * .62 + math.cos(g) * 62, math.sin(g) * 62, 3)) for g in np.linspace(0, 2 * PI, 25)], [(3, 5)] * 25, (0, 0, 1), 6)]
    tornio(p, ORO, [(R * .40, -2), (R * .40 + 9, -2), (R * .40 + 9, 7), (R * .40, 7)], (0, 0, 0), 90); return p


def Approdo():
    """Dove arriva la scala alta: uno spicchio di luce (67.6 gradi) fuori dal rosone."""
    p = Pezzo(); lastra_luce(p, 1.18, 9.6 * B + 41, 15.4 * B + 20, 4, 72); return p


# ------------------------------------------------------------------------------------------------ il palazzo: l'angelo
KA = 22.0; VITA = V(0, 0, 70 * B)      # quanto e' ingrandita la statua, e dove sta il suo centro
VZ = 47.0      # quanto e' alta la veste (blocchi)


def veste_r(K): K = np.asarray(K, float); return np.where(K < .92, 21 + (9.0 - 21) * np.clip(K / .92, 0, 1) ** .72, 9.0 - (K - .92) / .08 * 2.0)


def A_Veste(porta_=False):
    """Un settimo della veste (da -15.2 a 36.2 gradi): pieghe profonde di marmo, la finestra alta, l'orlo ricamato. La porta sta a 0."""
    p = Pezzo(); a0, a1 = -15.2, 36.23; H = VZ * B; prof = [(float(veste_r(k)) * B + F_ + 6, k * H) for k in np.linspace(0, 1, 90)]; M = Muro(prof); fin = [(math.degrees(PI / 7), z) for z in (9 * B, 26 * B)]; w = 1.4 * B
    def fn(S, T, A, Z):
        K = Z / H; f = np.sin(A * 14 + 1.5 * np.sin(Z / B * .12)); h = B * 1.4 * (1 - K) * f + 26 * (np.abs(np.sin(A * 21 + 1.2 * np.sin(Z * .0032 + 1))) ** .7) * (1 - .5 * K) + 9 * np.sin(A * 63 + 2.0 * np.sin(Z * .004)) * (1 - K * .4); orlo_ = np.exp(-((Z - 60) / 46) ** 2); return h * (1 - .35 * orlo_) + 16 * orlo_ + 26 * sm(.90, .925, K) * (1 - sm(.955, .975, K))
    def buco(S, Z, A): b = np.zeros(S.shape, bool); q = [b := b | in_arco((A - math.radians(g)) * (S / np.where(np.abs(A) < 1e-6, 1e-6, A)), Z - z, w + 20, -200, 60, 230) for g, z in fin]; return b | (in_arco(S, Z, 5 * B + 30, -9, 9 * B, 13 * B + 30) if porta_ else False)
    P, N = giro(p, MARMO, prof, a0, a1, fn, 9, buco, 26, .010, col=lambda S, T, A, Z: 1.0 + .10 * np.sin(A * 14 + 1.5 * np.sin(Z / B * .12)))
    na, nt = P.shape[:2]
    for zz, r in ((40, 13), (96, 7), (112, 5), (H * .905, 11), (H * .955, 11)):      # i galloni d'oro seguono le pieghe
        j = int(nt * np.interp(zz, [q[1] for q in prof], np.linspace(0, 1, len(prof)))); L = [P[i, min(nt - 1, j)] + N[i, min(nt - 1, j)] * 5 for i in range(0, na, 2)]; g = [math.atan2(q[1], q[0]) * math.hypot(q[0], q[1]) for q in L]; seg_ = [q for q, x in zip(L, g) if not porta_ or zz > 600 or abs(x) > 5 * B + 70]; sp = [i for i in range(1, len(seg_)) if np.linalg.norm(seg_[i] - seg_[i - 1]) > 160]; tagli = [0] + sp + [len(seg_)]
        for u, v in zip(tagli[:-1], tagli[1:]): loft(p, ORO, seg_[u:v], [(r * .8, r)] * (v - u), (0, 0, 1), 8, exp=4) if v - u > 2 else None
    for i in range(6, na - 6, 9):
        j = int(nt * .03); q = P[i, j] + N[i, j] * 6
        if porta_ and abs(math.atan2(q[1], q[0])) * 1090 < 5 * B + 90: continue
        R = np.stack([N[i, j], np.cross(V(0, 0, 1), N[i, j]), V(0, 0, 1)], 1); mandorla(p, q, unit(R[:, 1]), V(0, 0, 1), unit(N[i, j]), 19)
    return p


def A_Finestra():
    """La finestra della veste (x in fuori, 0 = il filo dei blocchi; larga 2.8 blocchi, alta 8). z 0 = l'imposta meno 60."""
    p = Pezzo(); w = 1.4 * B; prof = [(6000, -230), (6000, 260)]; M = Muro(prof); q = Pezzo(); finestra(q, M, w, -200, 60, 200, True); [v.__setitem__((slice(None), 0), v[:, 0] - 6000 + 62) for v in q.v]; return q


def A_Porta():
    """Il portale dell'angelo: quattro archi uno dentro l'altro, l'occhio in chiave fra due ali grandi, le mani giunte... no: due lumi. x 0 = il filo della veste (raggio 21)."""
    q = Pezzo(); R0 = 9000.0; M = Muro([(R0, -10), (R0, 1200)]); w, imp, top = 5 * B, 9 * B, 13 * B; L = lambda e, off, rad, mat, ex=6: loft(q, mat, [M.pt(s, z, off) for s, z in arco(w + e, 0, imp, top + e, 27)], [rad] * 37, (1, 0, 0), 16, exp=ex)
    L(16, -20, (150, 16), MARMO, 9); L(44, 100, (34, 12), ORO); L(72, 70, (62, 24), MARMO, 4); L(104, 62, (40, 9), ORO); L(136, 34, (62, 28), MARMO, 4)
    for s, z in arco(w + 72, 60, imp, top + 72, 41)[::2]: ball(q, ORO, M.pt(s, z, 134), (9, 9, 9), seg=12, ring=8)
    for e in SY:
        for h, k in ((0, 1.0), (44, .84)): cuscino(q, MARMO, M.pt(e * (w + 92), h + 22, 40), (230 * k, 196 * k, 44), exp=10, n=8)
        cyl(q, MARMO, M.pt(e * (w + 100), 88, 122), M.pt(e * (w + 100), 420, 122), 34, 30, seg=30); tornio(q, ORO, [(26, 0), (44, 4), (52, 26), (60, 44), (1, 46)], tuple(M.pt(e * (w + 100), 420, 122)), 32); ball(q, LUCE, M.pt(e * (w + 100), 506, 122), (34, 34, 44), seg=28, ring=20)
        for i in range(9): g = math.radians(74 - 13 * i); Lg = 420 - 26 * abs(i - 3); a = M.pt(e * 60, top + 190, 60 - i * 3); d = V(-.06, e * math.cos(g), math.sin(g)); penna(q, a, a + d * Lg, 44, asse=tuple(unit(np.cross(V(1, 0, 0), d))), curva=(26, 0, -14), sp=9)
        for i in range(7): g = math.radians(66 - 15 * i); a = M.pt(e * 54, top + 184, 84 - i * 3); d = V(-.04, e * math.cos(g), math.sin(g)); penna(q, a, a + d * (230 - 14 * abs(i - 2)), 34, asse=tuple(unit(np.cross(V(1, 0, 0), d))), curva=(18, 0, -8), sp=8)
    mandorla(q, M.pt(0, top + 186, 92), V(0, 1, 0), V(0, 0, 1), V(1, 0, 0), 92); [v.__setitem__((slice(None), 0), v[:, 0] - R0) for v in q.v]; return q


_ST = []
def statua():
    if not _ST: import statua_blender as ST; _ST.append(ST)
    return _ST[0]


def scala_su(q, k=.70):
    """Dalla statua a grandezza d'uomo a quella del palazzo; il suo marmo prende il tono del nostro."""
    p = Pezzo(); p.join(q, R=E3 * KA)
    for i in range(len(p.c)): p.c[i] = p.c[i] * np.where((p.d[i][:, 2] < .5) & (p.d[i][:, 0] < .3), k, .82)[:, None]
    return p


def A_Busto(): ST = statua(); q = Pezzo(); q.join(ST.corpo()); [q.join(ST.guscio(n)) for n in range(1, 6)]; return scala_su(q)
def A_Testa(): ST = statua(); q = Pezzo(); q.join(ST._testa_intera(), t=ST.COLLO); return scala_su(q)


SPALLA, D1, D2 = V(-2, 17.5, 41.0), unit(V(.22, .82, .53)), unit(V(-.10, .06, .99))


def A_Braccio():
    """Il braccio destro (y+) alzato: la mano regge l'aureola. Origine nel centro della statua."""
    ST = statua(); UM = ST.UM; c, s = ST.pelle(0.45); g = SPALLA + D1 * ST.L1; q = Pezzo()
    for nome, R, o in (("braccio", ST.assi(D1, (.3, -.2, .8)), SPALLA), ("avambraccio", ST.assi(D2, (.25, -1, 0)), g)):
        R0, o0 = UM.telaio(nome, c); Q = (s.V - o0) @ R0; dx = s.V[:, 1] > 0; t = dx & ((s.G[:, 2] + s.G[:, 3] > 0.3) & (Q[:, 2] > -UM.L1 - 1.0) & (Q[:, 2] < 9) if nome == "braccio" else (s.G[:, 3] + s.G[:, 2] > 0.5) & (Q[:, 2] < 1.5)); F, Q, C, D = UM.prendi(s.F, t, Q, s.C, s.D); F, Q, C, D = UM.dividi(F, Q, C, D); C = C.copy(); ST.vene(Q + V(0, 9, 40), C); UM.aggiungi(q, (Q * ST.K) @ R.T + o, F, C, D, ST.MARMO)
    ball(q, ST.MARMO, SPALLA, (6.6, 6.4, 6.6), None, 24, 16); ball(q, ST.MARMO, g, (4.7, 4.7, 4.7), None, 20, 14)
    for o, d, r in ((g + D2 * 26.5, D2, 3.9), (g + D2 * 23.6, D2, 4.4), (SPALLA + D1 * 14, D1, 6.4)): loft(q, ST.ORO, [o - d * 1.1, o + d * 1.1], [r, r * 0.97], (0, 1, .2), 30)
    p = scala_su(q); r = caso(4)
    for k in range(16):      # il panno che cade dalla spalla: penne di pietra sopra l'attacco
        a = 2 * PI * k / 16; e1 = unit(np.cross(D1, V(1, 0, 0))); e2 = np.cross(D1, e1); o = (SPALLA + D1 * 3 + (e1 * math.cos(a) + e2 * math.sin(a)) * 7.4) * KA; d = unit(D1 * 1.0 + (e1 * math.cos(a) + e2 * math.sin(a)) * .32); penna(p, o, o + d * r.uniform(190, 250), 46, asse=tuple(unit(np.cross(d, e1 * math.cos(a) + e2 * math.sin(a)))), sp=8)
    return p


def A_Penna():
    """Una penna delle ali grandi: lunga 34 blocchi lungo z, larga verso y. Le barbe scolpite, gli strappi, il rachide d'oro."""
    p = Pezzo(); L = 34 * B; nu, nv = 150, 27; u, s = np.meshgrid(np.linspace(0, 1, nu), np.linspace(-1, 1, nv), indexing='ij'); r = caso(3); stra = np.zeros(nu)
    for k in range(7): c = r.uniform(.25, .92); stra += .16 * np.exp(-np.abs(u[:, 0] - c) * 70) * (1 if r.uniform() > .4 else .5)
    larg = 150 * np.interp(u, [0, .06, .25, .62, .88, .97, 1], [.62, .78, .96, 1.0, .74, .38, .06]) * (1 - stra[:, None] * (np.abs(s) > .5)); cur = 60 * np.sin(u * PI) * .5
    for e in SY:
        barbe = 3.4 * np.sin((u * L + np.abs(s) * 150) * .16) * (1 - np.exp(-(s * 8) ** 2)); sp = 80 * np.interp(u, [0, .8, 1], [1.0, .78, .15]) * (1 - np.abs(s) ** 2.6 * .86); H = sp + barbe * np.minimum(1, sp / 20); P = np.stack([e * H, s * larg + cur, u * L - 24], -1); pelle(p, MARMO, P, V(e, 0, 0), np.clip(1 + barbe * .05 - .20 * np.abs(s) ** 3, .5, 1.2), spess=1)
        loft(p, ORO, [V(e * (80 * np.interp(x, [0, .8, 1], [1.0, .78, .15]) + 2), 60 * math.sin(x * PI) * .5, x * L - 24) for x in np.linspace(0, .97, 30)], [(9 * (1 - .8 * x), 12 * (1 - .8 * x)) for x in np.linspace(0, 1, 30)], (0, 1, 0), 10)
    return p


def A_Omero():
    """L'osso dell'ala (lungo z, 15 blocchi) coperto di penne corte."""
    p = Pezzo(); L = 15 * B; loft(p, MARMO, [(0, 0, -60), (0, 0, L * .3), (0, 0, L * .8), (0, 0, L + 50)], [(150, 170), (140, 165), (120, 140), (50, 60)], (1, 0, 0), 28, exp=2.4)
    for e in SY:
        for j in range(9):
            for k in range(5): o = V(e * (118 + 6 * (k % 2)), -120 + 60 * k, L - 20 - j * 84); penna(p, o, o + V(e * 34, 20 * (k - 2), -170), 44, asse=(0, 1, 0), sp=8)
    return p


def A_Aureola():
    """L'aureola che l'angelo tiene in alto: raggio 18 blocchi, tre cerchi, gli occhi, dodici lance."""
    p = Pezzo(); R = 18 * B; tornio(p, ORO, [(R - 104, -46), (R - 60, -112), (R + 60, -112), (R + 116, -46), (R + 116, 46), (R + 60, 112), (R - 60, 112), (R - 104, 46)], (0, 0, 0), 200, None, 10); tornio(p, LUCE, [(R - 122, -30), (R - 98, -36), (R - 98, 36), (R - 122, 30)], (0, 0, 0), 200, None, 4)
    for e in SY: tornio(p, MARMO, [(R - 44, 104), (R + 44, 104), (R + 50, 114), (R + 40, 126), (R - 40, 126), (R - 50, 114)] if e > 0 else [(R - 50, -114), (R - 40, -126), (R + 40, -126), (R + 50, -114), (R + 44, -104), (R - 44, -104)], (0, 0, 0), 200, None, 3)
    for i in range(24):
        q = Rz(15 * i); mandorla(p, q @ V(R + 116, 0, 0), q @ V(0, 1, 0), V(0, 0, 1), q @ V(1, 0, 0), 50); [ball(p, MARMO, q @ (Rz(7.5) @ V(R + 118, 0, 24 * k)), (12, 12, 12), seg=12, ring=8) for k in (-1, 0, 1)]
        if i % 2 == 0: loft(p, ORO, [q @ V(R + 96, 0, 0), q @ V(R + 210, 0, 0), q @ V(R + 330, 0, 0), q @ V(R + 470, 0, 0)], [(84, 84), (74, 74), (56, 56), (3, 3)], tuple(q @ V(0, 1, 0)), 16, exp=1.5); [penna(p, q @ V(R + 120, e * 40, 0), q @ V(R + 330, e * 130, 0), 34, asse=(0, 0, 1), sp=9) for e in SY]
    return p


def A_Isola(scalone=False):
    """Un ottavo dell'isola grande: roccia, labbro, pavimento."""
    fuori = lambda S, Z, A: (np.abs(S) < 424) & (Z > 440); p = roccia(45, 18, 16, -22.5, 22.5, 24, 6, 8, 5, .5, (.05, 0), fuori if scalone else None); g_ = 10.9; archi = ((-22.5, -g_), (g_, 22.5)) if scalone else ((-22.5, 22.5),); R = 45 * B + F_ + 14; z = 18 * B
    for a0, a1 in archi: giro(p, MARMO, [(R - 100, z - 96), (R - 14, z - 96), (R - 6, z - 60), (R + 12, z - 40), (R + 14, z - 6), (R + 4, z + 5), (R - 100, z + 5), (R - 100, z - 96)], a0, a1, None, 30, None, 3, 0); giro(p, ORO, [(R - 30, z - 80), (R + 2, z - 74), (R + 4, z - 60), (R - 30, z - 54)], a0, a1, None, 30, None, 2, 0)
    for i in range(24): a = math.radians(-22.5 + 45 * (i + .5) / 24); ball(p, ORO, (math.cos(a) * (R + 13), math.sin(a) * (R + 13), z - 23), (9, 9, 9), seg=10, ring=7) if not scalone or abs(a) > math.radians(g_ + .4) else None
    for r0, r1, n in ((1170, 1560, 7), (1570, 1880, 9), (1890, 2200, 10)): pavimento(p, r1, r0, z, n, -22.5, 22.5, (lambda u0, u1, g0, g1: u1 > 1885 and min(abs(g0), abs(g1)) * u0 < 430) if scalone else None)
    for r in (1565, 1885): giro(p, ORO, [(r - 7, z - 4), (r - 7, z + 5), (r + 7, z + 5), (r + 7, z - 4)], -22.5, 22.5, None, 40, None, 1, 0)
    return p


def A_Rampa():
    """Lo scalone di luce: diciotto gradini larghi sedici blocchi, le due spalle con i lumi."""
    p = Pezzo()
    for i in range(18):
        x0, z = (56 - 1 - i) * B, (i + 1) * B; c = x0 + 25; cuscino(p, CIELO, (c, 0, z - 24), (50, 704, 44), exp=30, n=8); cuscino(p, ORO, (x0 + 50, 0, z + 1), (9, 712, 8), exp=12, n=6); cuscino(p, MARMO, (c - 2, 0, z - 78), (62, 716, 62), exp=30, n=8)
        for e in SY: cuscino(p, MARMO, (c, e * 384, z - 38), (56, 76, 122), exp=14, n=6); cuscino(p, ORO, (c, e * 384, z + 25), (52, 60, 6), exp=10, n=4)
    for e in SY: [metti(p, Pilastrino(), E3 * 1.0, V(x, e * 384, z)) for x, z in ((55.4 * B, 76), (47.5 * B, 476), (39.5 * B, 876))]
    return p


def A_Parapetto(): return Parapetto(44.5 * B, 12.0, 8)


CAMP = {"Casa": (27, 11.5, (2.4 * B, 5.5 * B, 7.5 * B)), "Tre": (17, 6.2, (2.4 * B, 5.5 * B, 7.5 * B)), "Coppa": (22, 12.5, (2.4 * B, 5.5 * B, 7.5 * B)), "Torre": (22, 9.2, (2.4 * B, 5.5 * B, 7.5 * B))}
CATALOGO = {}
for _i, (_n, (_h, _r, _a)) in enumerate(CAMP.items()):
    CATALOGO["B_%s_Porta" % _n] = (lambda h, r, a, i: (lambda: spicchio(h, r, 20 + i, a, h > 20, squame=36 if r > 8 else 24)))(_h, _r, _a, _i); CATALOGO["B_%s" % _n] = (lambda h, r, i: (lambda: spicchio(h, r, 30 + i, None, True, squame=36 if r > 8 else 24)))(_h, _r, _i)
CATALOGO.update({"B_Alta": lambda: spicchio(16, 8.6, 41, None, False), "Cima": Cima, "Battaglio": battaglio, "Isola": Isola, "Parapetto": Parapetto, "Pilastrino": Pilastrino, "Gradino": Gradino, "GradinoBasso": GradinoBasso, "GradinoB": GradinoB, "Braccio": Braccio, "Aureola": Aureola, "Catena": Catena, "Pilone": Pilone, "Mensola": Mensola, "Serto": Serto, "Raggiera": Raggiera,
    "Calice": Calice, "Albero": Albero, "ColonnaAlta": ColonnaAlta, "Costolone": Costolone, "Chiave": Chiave, "Disco": Disco, "Approdo": Approdo,
    "A_Veste": A_Veste, "A_VestePorta": lambda: A_Veste(True), "A_Finestra": A_Finestra, "A_Porta": A_Porta, "A_Busto": A_Busto, "A_Testa": A_Testa, "A_Braccio": A_Braccio, "A_Penna": A_Penna, "A_Omero": A_Omero, "A_Aureola": A_Aureola, "A_Isola": A_Isola, "A_IsolaScalone": lambda: A_Isola(True), "A_Rampa": A_Rampa, "A_Parapetto": A_Parapetto})


def cubi(out):
    """La statua fatta a cubi per il gioco: ogni cubo sta tutto dentro il marmo. { z, y, x0, quanti }"""
    from mathutils import Vector
    q = Pezzo(); [q.join(f()) for f in (A_Busto, A_Testa, A_Braccio)]; b = q.bvh(); DD = [Vector(d) for d in ((1, 0, 0), (-1, 0, 0), (0, 1, 0), (0, -1, 0), (0, 0, 1), (0, 0, -1))]; memo = {}
    def den(P):      # un punto e' dentro se il marmo lo circonda da quasi tutte le parti
        k = tuple(np.round(P, 1))
        if k not in memo: memo[k] = sum(b.ray_cast(Vector(P), d, 900)[0] is not None for d in DD) >= 5
        return memo[k]
    righe = []; n = 0
    for z in range(int(-17 * KA / B) - 1, int(90 * KA / B) + 1):
        for y in range(0, 23):
            x0 = None
            for x in range(-9, 13):
                ok = x < 12 and all(den(V(x + i, y + j, z + h) * B) for i in (.06, .94) for j in (.06, .94) for h in (.06, .94))
                if ok and x0 is None: x0 = x
                if not ok and x0 is not None:
                    for yy in (y, -y - 1): righe.append("{%d,%d,%d,%d}" % (z + 70, yy, x0, x - x0)); n += x - x0
                    x0 = None
    open(out, "w").write("// Fatto da Tools/case_fedeli_blender.py -- cubi. Non a mano.\n" + "".join(("" if i % 12 else "\n") + r + ", " for i, r in enumerate(righe)).strip() + "\n"); print("CUBI", len(righe), "righe", n, "cubi")


def lungo(a, b, su_=(1, 0, 0)):
    """La terna con z da a verso b."""
    z = unit(V(*b) - V(*a)); x = V(*su_); x = unit(x - z * np.dot(x, z)); return np.stack([x, np.cross(z, x), z], 1)


def catena(c, a, b):
    L = np.linalg.norm(V(*b) - V(*a)); n = max(1, round(L / 4)); R = lungo(a, b, (1, 0, 0) if abs(b[2] - a[2]) > .3 * L else (0, 0, 1))
    for i in range(n): c("Catena", tuple(V(*a) + (V(*b) - V(*a)) * i / n), R, (1, 1, L / n / 4))


def isola(c):
    c("Isola"); g = math.degrees(VARCO)
    for i in range(10): c("Parapetto", (0, 0, ISOLA), Rz(g + 10 + 17 + 34 * i))
    for e in SY: q = Rz(g + e * 9.0); c("Pilastrino", tuple(q @ V(RI - .5, 0, ISOLA)), q)
    for k in range(14): c("Gradino" if k > 10 else "GradinoBasso", (0, 0, k + 1), Rz(math.degrees(SCALA0 + (k + .5) * 4 / 14)))
    for r in (RI + .3, RI + 6.2): c("Pilastrino", tuple(Rz(math.degrees(SCALA0) - 3.2) @ V(r, 0, 0)), Rz(math.degrees(SCALA0) - 3.2))


def campana(c, nome, x, y, z, g=0.0, k=1.0):
    h = CAMP[nome][0]
    for i in range(6): c("B_%s%s" % (nome, "_Porta" if i == 0 else ""), (x, y, z), Rz(g + 60 * i), (k, k, 1))
    c("Cima", (x, y, z + h), Rz(g))


CASE = {}
c = CASE["1_0"] = Casa(); isola(c); campana(c, "Casa", 0, 0, ISOLA); c("Braccio", (0, 0, ISOLA)); c("Braccio", (0, 0, ISOLA), s=(1, -1, 1)); c("Aureola", (0, 0, 56)); catena(c, (0, 0, ISOLA + 30), (0, 0, 51.2))
c = CASE["1_1"] = Casa(); isola(c); c("Pilone", (0, 0, ISOLA)); c("Serto", (0, 0, 52.5)); c("Raggiera", (0, 0, 52.5))
for k in range(3):
    a = math.degrees(.5 + k * 2.094); q = Rz(a); x = q @ V(10.4, 0, 0); campana(c, "Tre", x[0], x[1], ISOLA, a + math.degrees(1.3)); c("Mensola", (0, 0, 46.3), q); catena(c, tuple(x + V(0, 0, ISOLA + 20.5)), tuple(q @ V(11.2, 0, 45)))
c = CASE["1_2"] = Casa(); isola(c); campana(c, "Coppa", 0, 0, ISOLA); c.L.pop(); c("Calice", (0, 0, ISOLA + 20)); c("Albero", (0, 0, ISOLA + 26), modo=3, vel=.35)
for k in range(4): q = Rz(math.degrees(.39 + k * PI / 2)); catena(c, tuple(q @ V(18, 0, ISOLA + 2)), tuple(q @ V(11.2, 0, ISOLA + 29)))
c = CASE["1_3"] = Casa(); isola(c); campana(c, "Torre", 0, 0, ISOLA); [c("B_Alta", (0, 0, 46), Rz(60 * i)) for i in range(6)]; c("Cima", (0, 0, 62)); c("Battaglio", (0, 0, 61), modo=3, vel=.5); c("Disco", (0, 0, ISOLA + 24)); c("Approdo", (0, 0, ISOLA + 24), Rz(math.degrees(.9 + 5.2 + .59))); c("Chiave", (0, 0, 69)); catena(c, (0, 0, 65.6), (0, 0, 67.4))
for k in range(4): q = Rz(45 + 90 * k); x = q @ V(16.6, 0, 0); c("ColonnaAlta", (x[0], x[1], ISOLA), q); c("Costolone", (x[0], x[1], 57), q)
for k in range(24): c("GradinoB", (0, 0, ISOLA + k + 1), Rz(math.degrees(.9 + (k + .5) * 5.2 / 24)))
c = CASE["1_P"] = Casa(); T0 = 18.0
for i in range(8): c("A_IsolaScalone" if i in (0, 4) else "A_Isola", R=Rz(45 * i))
c("A_Rampa"); c("A_Rampa", R=Rz(180)); [c("A_Parapetto", (0, 0, T0), Rz(12 + 6 + 12 * i)) for i in range(28) if i not in (13, 14)]
for i in range(7): g = 360 / 7 * i; c("A_VestePorta" if i in (0, 4) else "A_Veste", (0, 0, T0), Rz(g)); [c("A_Finestra", tuple(Rz(g + 180 / 7) @ V(float(veste_r((z + 1) / VZ)), 0, T0 + z)), Rz(g + 180 / 7) @ Ry(-math.degrees(math.atan(float(veste_r((z - 2) / VZ) - veste_r((z + 4) / VZ)) / 6)))) for z in (9, 26)]
c("A_Porta", (21, 0, T0)); c("A_Porta", tuple(Rz(360 / 7 * 4) @ V(21, 0, 0) + V(0, 0, T0)), Rz(360 / 7 * 4)); c("A_Busto", (0, 0, 70)); c("A_Testa", (0, 0, 70)); c("A_Braccio", (0, 0, 70)); c("A_Braccio", (0, 0, 70), s=(1, -1, 1)); c("A_Aureola", (1.5, 0, 113.4))
PENNE = []
for s in SY:
    for r in range(3):
        for i in range(9 - r):
            F = i / 8; An = 1.25 + (-.35 - 1.25) * F; Ln = (33, 24, 15)[r] * (1 - .25 * abs(F - .35)); b0 = V(-10.4 + r * 1.5 - (i % 2) * .9, s * (6 + F * 7), 86 - F * 8); e0 = b0 + V(-5, s * math.cos(An) * Ln, math.sin(An) * Ln); PENNE.append((b0, e0, r)); c("A_Penna", tuple(b0), lungo(b0, e0, (1, 0, 0)), ((1, .92, .80)[r], (1, .95, .9)[r], np.linalg.norm(e0 - b0) / 33.2))
    b0, e0 = V(-6, s * 3, 88), V(-7.4, s * 14.5, 77); c("A_Omero", tuple(b0), lungo(b0, e0, (1, 0, 0)), (1, .85, np.linalg.norm(e0 - b0) / 15))
for k in range(4): a = 45 + 90 * k; x = Rz(a) @ V(35, 0, 0); campana(c, "Tre", x[0], x[1], T0, a + 180, 1.06)
VISTE = {"1_0": ((0, 0, 1500), 5400, 32, 12), "1_1": ((0, 0, 1400), 5200, 32, 14), "1_2": ((0, 0, 1350), 5200, 32, 14), "1_3": ((0, 0, 1850), 6400, 32, 10), "1_P": ((0, 0, 3000), 12500, 24, 5)}
if __name__ == "__main__" and "cubi" in sys.argv: cubi(sys.argv[-1])
elif __name__ == "__main__": avvia(CATALOGO, "TC_O", CASE, VISTE)

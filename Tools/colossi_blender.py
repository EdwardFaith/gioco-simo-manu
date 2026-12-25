# EYE IN THE SKY - (Claude di Simo) I COLOSSI DELLE TRE FAZIONI (Terra/EyeGiant.cpp), alti come palazzi e fatti di cubetti VERI:
#   R = il titano dell'Occhio (rif. 03): cyborg rosso, un occhio enorme nel petto, ali di ferro e piume nere, il fucile.
#   O = l'angelo colossale (rif. 02): marmo e oro, il cuore di luce, tre paia d'ali, anelli incrociati, fucili che fluttuano.
#   V = il ragno titano (rif. 01): otto zampe corazzate, otto occhi, la pancia a piastre, quattro braccia armate, due mitragliatrici.
# I modelli lisci (R e O partono dai pezzi di Tools/gundam_blender.py) diventano cubetti con Tools/cubetti_blender.py, ma non
# vanno in un .uasset: sono file di cubetti (Content/Colossi/<fazione>.col) perche' in gioco si staccano uno per uno.
#   file: "COL1", float grana (cm), int32 pezzi; ogni pezzo: 16 lettere di nome, int32 cubetti; ogni cubetto: int16 x y z, uint8 r g b (radice del
#   colore), uint8 luce, uint8 segni (1 = occhio, il punto debole; 2 = dentro). Il cubetto x occupa da x*grana a (x+1)*grana cm dal perno.
# Misure qui sotto in "cm da gundam": in gioco sono K volte piu' grandi. Pezzi destri (+Y): il gioco li specchia.
# Uso: blender -b --factory-startup --python Tools/colossi_blender.py -- foto|col <cartella> [R O V]
import sys, os, math, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import gundam_blender as GB
import robot_blender as RB
import armi_blender as AB
import cubetti_blender as CU
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
A, strip, flair, veins, ST, VERDE, NERO = GB.A, GB.strip, GB.flair, GB.veins, GB.ST, GB.VERDE, GB.NERO
# da lontano i colori devono leggersi: il rosso della corazza piu' vivo
GB.ST["R"]["main"] = M["rosso"] = Mat((0.42, 0.035, 0.03), 0.42, 0.35, edge=(0.16, 0.1, 0.1), var=0.2, crack=(0.7, 0.06, 0.03))
K = 4.6
GR = {"R": 30.0, "O": 30.0, "V": 40.0}   # quanto e' grande un cubetto (cm)
SCLERA = Mat((0.62, 0.42, 0.38), 0.3, 0.0, glow=0.04, var=0.12)
ROSSOVIVO = Mat((0.95, 0.09, 0.05), 0.3, 0.0, glow=0.4)
# dentro: quello che si vede quando si rompe (colore, luce)
DENTRO = {"R": ((0.16, 0.012, 0.012), 0.03), "O": ((0.75, 0.5, 0.16), 0.22), "V": ((0.05, 0.16, 0.03), 0.05)}


# ------------------------------------------------------------------ il titano rosso
def R_Busto():
    p = GB.Busto("R")
    # L'OCCHIO nel petto: la ghiera di ferro, il bianco venato, l'iride accesa, la pupilla
    c = V(70, 0, 138)
    cyl(p, M["ferro"], c + V(-20, 0, 0), c + V(30, 0, 0), 76, 68, 32, 0.2)
    ball(p, SCLERA, c + V(18, 0, 0), V(40, 60, 60), seg=32, ring=18)
    cyl(p, M["rosso2"], c + V(40, 0, 0), c + V(56, 0, 0), 41, 38, 28, 0.2)
    cyl(p, ROSSOVIVO, c + V(50, 0, 0), c + V(63, 0, 0), 33, 31, 28, 0.2)
    cyl(p, M["pupilla"], c + V(58, 0, 0), c + V(70, 0, 0), 15, 14, 20, 0.2)
    for k in range(10):
        a = 2 * PI * (k + 0.5) / 10
        d = V(0, math.cos(a), math.sin(a))
        tube(p, M["vena"], [c + V(6, 0, 0) + d * 66, c + V(4, 0, 0) + d * 96, c + V(-8, 0, 0) + d * (128 if abs(d[1]) > 0.6 else 104)], 6, 3, 6, 8)
    # il trapezio: il collo affonda nei muscoli
    for sy in (-1, 1):
        muscle(p, M["rosso"], (-20, sy * 30, 250), (-10, sy * 170, 215), 34, 30, fib=7, depth=0.12)
    return p


def R_Testa():
    p = GB.Testa("R")
    ball(p, M["rosso2"], (-8, 0, 78), V(44, 44, 40), seg=24, ring=14)
    for sy in (-1, 1):
        ball(p, ROSSOVIVO, (42, sy * 16, 50), V(10, 10, 7), seg=12, ring=8)
        cyl(p, M["ferro"], V(0, sy * 36, 58), V(0, sy * 54, 58), 22, 18, 16)
    box(p, M["ferro"], (38, 0, 18), (30, 44, 22), bev=0.25, taper=0.7)    # la mandibola
    return p


# ------------------------------------------------------------------ l'angelo
def O_Busto():
    p = GB.Busto("O")
    c = V(70, 0, 150)
    band_ring(p, M["oro"], c + V(16, 0, 0), 52, 20, 12, R=rot(90, 0, 0), seg=48)
    ball(p, M["luce"], c + V(12, 0, 0), V(26, 44, 44), seg=24, ring=14)
    for k in range(8):   # i raggi d'oro
        a = 2 * PI * k / 8 + PI / 8
        IB.spike(p, M["oro"], c + V(8, math.cos(a) * 60, math.sin(a) * 60), c + V(0, math.cos(a) * 104, math.sin(a) * 104), 12)
    for sy in (-1, 1):   # le spalline a guscio (rif. 02)
        shell(p, M["marmo"], (0, sy * 176, 190), (88, 78, 82), (-180, 180), (5, 88), thick=14, trim=M["oro"], trim_r=8, nu=24, nv=10)
        band_ring(p, M["oro"], (0, sy * 250, 190), 24, 12, 10, R=rot(0, 0, 90), seg=24)
        ball(p, M["luce"], (0, sy * 252, 190), V(16, 10, 16), seg=12, ring=8)
    return p


def O_Testa():
    p = GB.Testa("O")
    box(p, M["luce"], (52, 0, 58), (14, 62, 14), bev=0.3)
    for sy in (-1, 1):
        IB.spike(p, M["oro"], V(-6, sy * 34, 86), V(-34, sy * 62, 150), 11)
    return p


# ------------------------------------------------------------------ il ragno titano
def scaglia(p, c, r, az, el, R=None, m=VERDE, t=13):
    shell(p, m, c, r, az, el, thick=t, trim=M["chitina2"], trim_r=6, nu=18, nv=8, R=R)


def V_Corpo():
    """Il torace: il perno e' al centro; davanti la testa (x 150), dietro la pancia (x -130)."""
    p = Pezzo()
    ball(p, NERO, (0, 0, 0), V(150, 108, 66), seg=28, ring=16)
    ball(p, M["chitina2"], (20, 0, 14), V(140, 116, 66), seg=28, ring=16)
    for k in range(3):   # le piastre della schiena, una sopra l'altra
        scaglia(p, (70 - k * 62, 0, 18), (92, 124 - k * 4, 84 - k * 4), (-100, 100), (24, 88), R=rot(12, 0, 0))
        for sy in (-1, 1):
            IB.spike(p, M["osso"], V(60 - k * 62, sy * 62, 88), V(30 - k * 62, sy * 88, 138), 13)
    for sy in (-1, 1):
        for k in range(4):   # le giunture delle zampe
            x = 105 - k * 68
            cyl(p, NERO, V(x, sy * 80, -8), V(x, sy * 128, -4), 36, 32, 20, 0.2)
            ball(p, M["vlux"], (x + 30, sy * 112, 16), 8, seg=10, ring=6)
        tube(p, M["vlux"], [V(120, sy * 70, 66), V(40, sy * 96, 60), V(-60, sy * 92, 56)], 5, 5, 6, 12)
    cyl(p, NERO, V(120, 0, 6), V(165, 0, 8), 46, 40, 22, 0.2)
    cyl(p, NERO, V(-110, 0, 6), V(-165, 0, 10), 48, 44, 22, 0.2)
    return p


def V_Addome():
    """La pancia: il perno e' dove si attacca al torace, va verso -X."""
    p = Pezzo()
    c = V(-190, 0, 50)
    ball(p, M["chitina2"], c, V(200, 150, 128), R=rot(-10, 0, 0), seg=36, ring=22)
    for k in range(5):   # gli anelli di corazza
        x = -48 - k * 66
        s = math.sqrt(max(0.05, 1 - ((x + 190) / 215.0) ** 2))
        scaglia(p, (x, 0, 50 + (k - 1.5) * 8), (62, 164 * s, 146 * s), (-180, 180), (-6, 90), m=VERDE, t=15)
        for sy in (-1, 0, 1):
            b = V(x - 12, sy * 100 * s, 50 + (k - 1.5) * 8 + (146 if sy == 0 else 108) * s)
            IB.spike(p, M["osso"], b, b + unit(V(-0.9, sy * 0.8, 1)) * (48 - k * 4), 17)
        for sy in (-1, 1):
            for j in range(3):
                ball(p, M["vlux"], (x - 34, sy * 158 * s, 34 + j * 22 + (k - 1.5) * 8), V(8, 9, 8), seg=10, ring=6)
    for sy in (-1, 1):   # le ghiandole accese in fondo
        ball(p, M["uovo"], (-372, sy * 34, 26), V(30, 26, 26), seg=14, ring=10)
    return p


# y, z, raggio, x
OCCHI_V = ((31, 8, 22, 132), (24, 48, 15, 112), (63, 26, 12, 96), (56, 58, 10, 78))


def V_Testa():
    """Il perno e' il collo; la testa va in avanti."""
    p = Pezzo()
    ball(p, M["chitina2"], (66, 0, 0), V(84, 78, 66), seg=30, ring=18)
    scaglia(p, (62, 0, 6), (92, 86, 72), (-120, 120), (22, 90), t=12)
    box(p, VERDE, (60, 0, 72), (120, 22, 26), R=rot(-8, 0, 0), bev=0.35, taper=0.6)
    # gli otto occhi (il punto debole): due grandi davanti
    for y, z, r, x in OCCHI_V:
        for sy in (-1, 1):
            cyl(p, NERO, V(x - 22, sy * y, z), V(x - 2, sy * y, z), r * 1.5, r * 1.4, 18, 0.2)
            ball(p, M["vlux"], (x, sy * y, z), V(r * 0.8, r, r), seg=18, ring=12)
    for sy in (-1, 1):   # i cheliceri con le zanne d'osso
        tube(p, VERDE, [V(110, sy * 24, -30), V(146, sy * 32, -54), V(150, sy * 28, -96)], 25, 17, 12, 12)
        IB.spike(p, M["osso"], V(150, sy * 28, -88), V(136, sy * 8, -168), 15)
        tube(p, M["chitina2"], [V(80, sy * 60, -34), V(120, sy * 78, -70), V(128, sy * 60, -110)], 13, 7, 10, 10)
    return Pezzo().join(p, s=1.3)


def V_Femore():
    """La coscia: dal torace (0) al ginocchio (x 300), piatta e corazzata; Z e' il dorso."""
    p = Pezzo()
    ball(p, NERO, (0, 0, 0), 38, seg=18, ring=12)
    loft(p, M["chitina2"], [V(0, 0, 0), V(80, 0, 0), V(180, 0, 0), V(300, 0, 0)], [(26, 28), (38, 40), (42, 38), (30, 30)], ref=(0, 0, 1), seg=18, exp=2.6)
    for k in range(3):
        box(p, VERDE, (62 + k * 84, 0, 26), (96, 86 - k * 6, 42), R=rot(-5, 0, 0), bev=0.3, taper=0.82)
        for sy in (-1, 1):
            box(p, VERDE, (62 + k * 84, sy * 40, -4), (86, 16, 48), bev=0.3, taper=0.8)
        IB.spike(p, M["osso"], V(80 + k * 84, 0, 40), V(116 + k * 84, 0, 74), 14)
    for k in range(4):
        ball(p, M["vlux"], (70 + k * 48, 0, -40), V(12, 7, 6), seg=10, ring=6)
    IB.spike(p, VERDE, V(262, 0, 26), V(338, 0, 82), 36)   # la punta del ginocchio
    cyl(p, NERO, V(300, -46, 0), V(300, 46, 0), 40, 40, 24, 0.2)
    for sy in (-1, 1):
        cyl(p, M["vlux"], V(300, sy * 44, 0), V(300, sy * 52, 0), 15, 15, 14, 0.2)
    return p


def V_Tibia():
    """Dal ginocchio (0) alla punta (x 470): si assottiglia, artiglio d'osso in fondo."""
    p = Pezzo()
    ball(p, NERO, (0, 0, 0), 36, seg=18, ring=12)
    loft(p, M["chitina2"], [V(0, 0, 0), V(110, 0, 4), V(260, 0, 6), V(400, 0, 0)], [(24, 26), (32, 30), (25, 23), (15, 15)], ref=(0, 0, 1), seg=18, exp=2.6)
    for k, (x, L, w) in enumerate(((96, 136, 66), (218, 126, 54), (330, 108, 40))):
        box(p, VERDE, (x, 0, 22 - k * 4), (L, w, 34 - k * 5), R=rot(-4, 0, 0), bev=0.3, taper=0.76)
        for sy in (-1, 1):
            box(p, VERDE, (x, sy * (w * 0.46), -4), (L * 0.9, 14, 42 - k * 7), bev=0.3, taper=0.76)
        IB.spike(p, M["osso"], V(x + 10, 0, -26 + k * 4), V(x + 50, 0, -66 + k * 8), 10)
        ball(p, M["vlux"], (x + L * 0.5, 0, 26 - k * 4), V(9, 12, 7), seg=10, ring=6)
    loft(p, M["osso"], [V(376, 0, 0), V(430, 0, -4), V(476, 0, 0)], [(22, 22), (15, 15), (3, 3)], ref=(0, 0, 1), seg=14)
    return p


def V_Braccio():
    """Le braccia sulla schiena: spalla (0), su fino al gomito, avambraccio in avanti; la mano a (130, 40, 200)."""
    p = Pezzo()
    ball(p, NERO, (0, 0, 0), 32, seg=16, ring=10)
    G, H = V(-10, 60, 120), V(110, 44, 190)
    tube(p, M["chitina2"], [V(0, 0, 0), G * 0.5 + V(-8, 8, 0), G], 27, 23, 14, 10)
    box(p, VERDE, G * 0.5 + V(-6, 14, 4), (54, 50, 108), R=rot(-4, 0, -26), bev=0.3, taper=0.85)
    ball(p, NERO, G, 28, seg=16, ring=10)
    tube(p, M["chitina2"], [G, (G + H) / 2, H], 24, 20, 14, 10)
    box(p, VERDE, (G + H) / 2 + V(0, 4, 8), (104, 50, 48), R=rot(30, -8, 0), bev=0.3, taper=0.8)
    IB.spike(p, M["osso"], G + V(-14, 6, 0), G + V(-64, 22, 34), 12)
    ball(p, M["vlux"], G + V(0, 28, 0), V(9, 6, 9), seg=10, ring=6)
    box(p, NERO, V(130, 40, 200), (44, 44, 44), bev=0.35)
    for k in range(3):
        tube(p, VERDE, [V(126 + k * 14, 62, 214), V(130 + k * 14, 70, 192), V(130 + k * 14, 48, 176)], 8, 7, 8, 8)
    return p


def V_Palpo():
    """Le due zampe davanti: finiscono con la mitragliatrice a sei canne (bocca a x 262)."""
    p = Pezzo()
    ball(p, NERO, (0, 0, 0), 28, seg=16, ring=10)
    tube(p, M["chitina2"], [V(0, 0, 0), V(44, 26, 6), V(86, 20, -30)], 24, 22, 14, 10)
    box(p, VERDE, (44, 28, 16), (78, 46, 34), R=rot(-10, 0, 0), bev=0.3, taper=0.8)
    box(p, M["ferro"], (120, 20, -44), (92, 58, 58), bev=0.25)
    cyl(p, NERO, V(110, 20, -84), V(150, 20, -84), 26, 26, 18, 0.2)        # il tamburo
    for k in range(6):
        a = 2 * PI * k / 6
        d = V(0, math.cos(a), math.sin(a)) * 17
        cyl(p, M["ferro"], V(160, 20, -44) + d, V(262, 20, -44) + d, 8, 8, 10, 0.2)
    for x in (182, 244):
        cyl(p, NERO, V(x, 20, -44), V(x + 12, 20, -44), 31, 31, 22, 0.2)
    tube(p, M["oro"], [V(120, 46, -80), V(96, 62, -110), V(70, 44, -60)], 9, 9, 8, 12)   # il nastro
    return p


# pezzo: (funzione, occhi [(centro, raggio)])
PEZZI = {
    "R": {"Bacino": (lambda: GB.Bacino("R"), ()), "Busto": (R_Busto, [((95, 0, 138), 64)]), "Testa": (R_Testa, [((44, -16, 50), 13), ((44, 16, 50), 13)]),
          "Coscia": (lambda: GB.Coscia("R"), ()), "Stinco": (lambda: GB.Stinco("R"), ()), "Piede": (lambda: GB.Piede("R"), ()),
          "Braccio": (lambda: GB.Braccio("R"), ()), "Avambraccio": (lambda: GB.Avambraccio("R"), ())},
    "O": {"Bacino": (lambda: GB.Bacino("O"), ()), "Busto": (O_Busto, [((86, 0, 150), 46)]), "Testa": (O_Testa, [((52, -18, 58), 16), ((52, 18, 58), 16)]),
          "Coscia": (lambda: GB.Coscia("O"), ()), "Stinco": (lambda: GB.Stinco("O"), ()), "Piede": (lambda: GB.Piede("O"), ()),
          "Braccio": (lambda: GB.Braccio("O"), ()), "Avambraccio": (lambda: GB.Avambraccio("O"), ())},
    "V": {"Corpo": (V_Corpo, ()), "Addome": (V_Addome, ()), "Testa": (V_Testa, [((x * 1.3, sy * y * 1.3, z * 1.3), r * 1.3 + 4) for y, z, r, x in OCCHI_V for sy in (-1, 1)]),
          "Femore": (V_Femore, ()), "Tibia": (V_Tibia, ()), "Braccio": (V_Braccio, ()), "Palpo": (V_Palpo, ())},
}


def cubi(p, f, occhi):
    """Il pezzo liscio -> i cubetti: (lo, pieno, superficie, colore[x,y,z,7], segno d'occhio)."""
    GRANA = GR[f]
    P0 = p.pos() * K; C = np.vstack(p.c); D = np.vstack(p.d)
    tri = np.array([(q[0], q[k], q[k + 1]) for q in p.f for k in range(1, len(q) - 1)])
    at = np.concatenate([np.clip(C, 0, 1), D], 1)       # rgb, luce, ruvido, metallo, tinta: come cubetti_blender
    # i fogli usano i vertici: il colore di ogni materiale resta il suo
    P, Q, W = CU.punti(P0[tri], at[tri], GRANA * 0.45)
    lo, pieno, su, col = CU.riempi(P, Q, W, GRANA)
    # un po' di grana: ogni cubetto appena diverso dal vicino, e l'ombra sotto le piastre
    rng = np.random.RandomState(7)
    idx = np.nonzero(pieno & su); q, KK = CU.tavolozza(col[idx], 26)
    col[idx] = KK[q]; col[idx + (slice(0, 3),)] *= rng.uniform(0.86, 1.1, (len(q), 1))
    sotto = np.zeros(pieno.shape, bool); sotto[:, :, :-1] = pieno[:, :, 1:] & ~pieno[:, :, :-1]
    d, l = DENTRO[f]
    den = np.nonzero(pieno & ~su); n = len(den[0])
    col[den] = 0; col[den + (slice(0, 3),)] = np.array(d) * rng.uniform(0.6, 1.3, (n, 1)); col[den + (3,)] = l
    segno = np.zeros(pieno.shape, bool)
    for c, r in occhi:
        g = np.stack(np.meshgrid(*[np.arange(k) for k in pieno.shape], indexing="ij"), -1) + lo + 0.5
        segno |= pieno & (np.linalg.norm(g * GRANA - np.array(c) * K, axis=-1) < r * K)
    return lo, pieno, su, col, segno


def fai(f):
    out = {}
    for n, (fn, occhi) in PEZZI[f].items():
        p = fn(); out[n] = cubi(p, f, occhi)
        lo, pieno, su, col, seg = out[n]
        g = np.argwhere(pieno); a, b = (g.min(0) + lo) * GR[f] * 0.01, (g.max(0) + 1 + lo) * GR[f] * 0.01
        print("COLOSSO %s %-12s %6d cubetti (%d in vista, %d occhio)  da %s a %s m" % (f, n, pieno.sum(), (pieno & su).sum(), seg.sum(), np.round(a, 1), np.round(b, 1)), flush=True)
    return out


def scrivi(path, pezzi, g):
    with open(path, "wb") as h:
        h.write(b"COL1" + struct.pack("<fi", g, len(pezzi)))
        for n, (lo, pieno, su, col, seg) in pezzi.items():
            i = np.nonzero(pieno); m = len(i[0])
            r = np.zeros(m, dtype=[("p", "<i2", 3), ("c", "u1", 3), ("l", "u1"), ("s", "u1")])
            r["p"] = np.argwhere(pieno) + lo
            r["c"] = np.round(np.sqrt(np.clip(col[i][:, :3], 0, 1)) * 255)
            r["l"] = np.round(np.clip(col[i][:, 3], 0, 1) * 255)
            r["s"] = seg[i] * 1 + (~su[i]) * 2
            h.write(n.encode().ljust(16, b"\0") + struct.pack("<i", m) + r.tobytes())
    print("SCRITTO", path, os.path.getsize(path), flush=True)


# ------------------------------------------------------------------ la foto: montati come in gioco
def oggetto_foto(nome, F, U, C):
    n = len(F); me = bpy.data.meshes.new(nome)
    me.from_pydata([tuple(q) for q in F.reshape(-1, 3) * (0.01, -0.01, 0.01)], [], [(i * 4, i * 4 + 1, i * 4 + 2, i * 4 + 3) for i in range(n)])
    c = np.repeat(C, 4, 0); b = np.concatenate([np.sqrt(np.clip(c[:, :3], 0, 1)), c[:, 3:4]], 1)
    me.vertex_colors.new(name="Col").data.foreach_set("color", b.astype(np.float32).ravel())
    me.uv_layers.new(name="UVMap").data.foreach_set("uv", c[:, 4:6].astype(np.float32).ravel())
    o = bpy.data.objects.new(nome, me); bpy.context.scene.collection.objects.link(o)
    return o


def ik(a, b, d):
    """Due ossa lunghe a, b fino a distanza d: (angolo alla prima, angolo fra le due)."""
    d = min(d, (a + b) * 0.999)
    return math.acos(np.clip((a * a + d * d - b * b) / (2 * a * d), -1, 1)), math.acos(np.clip((a * a + b * b - d * d) / (2 * a * b), -1, 1))


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart, sc = a[0], os.path.abspath(a[1]), a[2:] or ["R", "O", "V"]
    GB.DETTAGLI = False   # (Claude di Manu) i bulloni e i cavi stanno solo sul guscio liscio (Tools/gusci_blender.py)
    clear(); os.makedirs(cart, exist_ok=True)
    IB.CAT = {**{"INC_O_Ala": (IB.O_Ala, 9000), "INC_O_Anello": (IB.O_Anello, 9000)}, **RB.CAT, **AB.CAT}
    mat = IB.mat_foto() if modo == "foto" else None
    for f in sc:
        pz = fai(f)
        if modo == "col":
            scrivi(os.path.join(cart, f + ".col"), pz, GR[f]); continue
        ob = {}
        for n, (lo, pieno, su, col, seg) in pz.items():
            o = oggetto_foto("C_" + n, *CU.facce(lo, pieno, su, col, GR[f], 60)); o.data.materials.append(mat); o.hide_render = True; ob[n] = o
        def m(n, at, R=None, mir=False):
            o = bpy.data.objects.new(n + "_c", ob[n].data); bpy.context.scene.collection.objects.link(o)
            R = np.eye(3) if R is None else np.asarray(R)
            F = np.diag([1.0, -1.0, 1.0]); X = F @ R @ F @ np.diag([1, -1 if mir else 1, 1])
            Mx = np.eye(4); Mx[:3, :3] = X; Mx[:3, 3] = V(*at) * K * V(0.01, -0.01, 0.01)
            from mathutils import Matrix
            o.matrix_world = Matrix(Mx.tolist())
        def st(k, at, R=(0, 0, 0), s=1.0, mir=False):
            src = IB.oggetto(k); src.hide_render = True
            o = bpy.data.objects.new(k + "_c", src.data); bpy.context.scene.collection.objects.link(o)
            sy = -1 if mir else 1
            F = np.diag([1.0, -1.0, 1.0]); X = F @ rot(R[0], R[1] * sy, R[2] * sy) @ F @ np.diag([s, s * sy, s]) * K
            Mx = np.eye(4); Mx[:3, :3] = X; Mx[:3, 3] = V(at[0], at[1] * sy, at[2]) * K * V(0.01, -0.01, 0.01)
            from mathutils import Matrix
            o.matrix_world = Matrix(Mx.tolist())
        if f in "RO":
            m("Bacino", (0, 0, 440)); m("Busto", (0, 0, 480)); m("Testa", (10, 0, 715))
            for sy in (-1, 1):
                mir = sy < 0; r = rot(0, 0, sy * -7)
                m("Coscia", (0, sy * 95, 430), r, mir); q = V(0, sy * 95, 430) + r @ V(0, 0, -210)
                m("Stinco", q, rot(0, 0, sy * -3), mir); q = q + rot(0, 0, sy * -3) @ V(0, 0, -180); m("Piede", (0, q[1], 40), None, mir)
                r = rot(8, 0, sy * -14); m("Braccio", (0, sy * 180, 655), r, mir); q = V(0, sy * 180, 655) + r @ V(0, 0, -150)
                m("Avambraccio", q, rot(42, 0, sy * -4), mir)
            Z = 480
            if f == "R":
                for mir in (0, 1): st("ROB_R_AlaPiume", (-110, 80, Z + 220), (0, -15, 0), 0.62, mir)
                st("AN_Fucile", (150, 225, 400), (0, 0, 0), 4.2)
            else:
                for mir in (0, 1):
                    for pt, zz, s in ((38, 235, 0.52), (4, 190, 0.6), (-34, 130, 0.46)): st("INC_O_Ala", (-120, 60, Z + zz), (0, -12, -pt), s, mir)
                    for k in range(4): st("AO_Fucile", (40 - 30 * k, 330 + 50 * (k % 2), Z + 330 - 130 * k), (10 - 8 * k, 4, 0), 3.4, mir)
                    st("INC_O_Anello", (0, 235, Z + 40), (90, 0, 0), 0.1, mir)
                st("INC_O_Anello", (0, 0, Z + 140), (62, 0, 28), 0.26); st("INC_O_Anello", (0, 0, Z + 140), (62, 180, 28), 0.24)
                st("INC_O_Anello", (0, 0, Z + 395), (84, 0, 0), 0.12)
        else:
            H = 300
            m("Corpo", (0, 0, H)); m("Testa", (150, 0, H + 8), rot(-8, 0, 0)); m("Addome", (-140, 0, H + 10), rot(8, 0, 0))
            for sy in (-1, 1):
                mir = sy < 0
                for k in range(4):
                    hip = V(105 - k * 68, sy * 120, H - 6); yaw = (52, 18, -18, -52)[k]
                    foot = V(hip[0], hip[1], 0) + rot(0, sy * (90 - yaw), 0) @ V(410, 0, 0); foot[2] = 0
                    d = foot - hip; L = np.linalg.norm(d); a1, a2 = ik(300, 470, L)
                    el = math.asin(d[2] / L); az = math.degrees(math.atan2(d[1], d[0]))
                    r1 = rot(math.degrees(el + a1), az, 0); knee = hip + r1 @ V(300, 0, 0)
                    r2 = rot(math.degrees(el + a1 - (PI - a2)), az, 0)
                    m("Femore", hip, r1, mir); m("Tibia", knee, r2, mir)
                for k, (x, yw) in enumerate(((50, -8), (-40, 16))):
                    r = rot(0, sy * yw, 0); s0 = V(x, sy * 66, H + 60); m("Braccio", s0, r, mir)
                    q = s0 + r @ V(130, sy * 40, 200); st("AV_Fucile", (q[0], q[1] * sy, q[2]), (14, yw, 0), 3.6, mir)
                m("Palpo", (130, sy * 60, H - 30), rot(-10, sy * 8, 0), mir)
        for o in bpy.data.objects:
            if o.type == 'MESH' and not o.name.split(".")[0].endswith("_c"): o.hide_render = True
        hh = 470 if f in "RO" else 300
        for nome, yaw, pit in (("a", 24, 4), ("b", 150, 12)):
            IB.photo(os.path.join(cart, "col_%s_%s.png" % (f, nome)), (0, 0, hh * K), (1750 if f in "RO" else 1900) * K, yaw=yaw, pitch=pit, size=(1100, 850), lens=42, sky=(0.35, 0.36, 0.4), samples=16)
        for o in list(bpy.data.objects):
            if o.type == 'MESH' and o.name.split(".")[0].endswith("_c"): bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()

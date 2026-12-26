# EYE IN THE SKY - (Claude di Manu) LE MANI IN PRIMA PERSONA, una serie per fazione.
#   N = Seguaci dell'Occhio: guanto corazzato nero e rosso, led rossi, bracciale con l'occhio.
#   O = Fedeli: mani di luce azzurra con anelli e fasce d'oro (come le braccia di luce del corpo ad anelli).
#   V = Fnord: chitina verde, artigli, sacche che brillano.
# Pezzi (stesse misure della mano a scatole di AEyeSurvivor::BuildPowerHand, in cm prima della scala 0.6):
#   FP<S>_Braccio  l'avambraccio, dal gomito (x -27) al polso (x -3); origine = quella della mano
#   FP<S>_Palmo    il palmo dal polso alle nocche (x 5.2); +Z = il lato del palmo (le dita si piegano verso +Z)
#   FP<S>_Dito     la prima falange, origine alla nocca, lungo +X (4.4)
#   FP<S>_Punta    le ultime falangi, origine alla giuntura, lungo +X (3.9), unghia/artiglio sul dorso (-Z)
#   FP<S>_Pollice  il pollice intero, origine alla base, lungo +X (5.6)
# Uso:  blender -b --factory-startup --python Tools/mani_blender.py -- fbx <cartella>
#       blender -b --factory-startup --python Tools/mani_blender.py -- foto <cartella>
import os, sys, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import modelli_lib as L
from modelli_lib import V, Mat, Pezzo, rot, loft, ball, box, cyl, tube, spline, finish, to_object, export_fbx, clear, photo
import soldati_blender as SB

PI = math.pi
FE_ORO = SB.ORO
LUCE_M = Mat((0.30, 0.58, 1.0), 0.25, 0, glow=0.65, var=0.12)      # la carne di luce
LUCE_C = Mat((0.85, 0.95, 1.0), 0.2, 0, glow=0.9, var=0.05)        # il cuore piu' chiaro (nocche, vene)
GUANTO = Mat((0.030, 0.027, 0.028), 0.55, 0.2, edge=(0.16, 0.12, 0.11), var=0.3)
PIASTRA_R = SB.ROSSO
LED = SB.LUCE_R


def dito(p, mat, lung, r0, r1, dorso=None, seg=14):
    """Un cilindro morbido lungo +X da 0 a lung, un po' schiacciato (piu' largo che alto), punta tonda."""
    n = 9
    xs = np.linspace(-0.35, lung, n)
    path = np.stack([xs, np.zeros(n), np.zeros(n)], 1)
    t = (xs - xs[0]) / (xs[-1] - xs[0])
    r = r0 + (r1 - r0) * t
    loft(p, mat, path, np.stack([r * 0.92, r], 1), ref=(0, 0, 1), seg=seg, exp=2.2)
    ball(p, mat, (lung, 0, 0), (r1 * 0.98, r1, r1 * 0.92), seg=14, ring=8)


def pezzi(S):
    """-> {nome: Pezzo} per lo stile S."""
    out = {}
    pelle = {"N": GUANTO, "O": LUCE_M, "V": SB.CHITINA}[S]
    # ---------------- l'avambraccio
    b = Pezzo()
    xs = np.linspace(-27.0, -2.2, 12); t = (xs + 27) / 24.8
    ry = 4.7 - 1.4 * t ** 1.3; rz = 3.9 - 1.3 * t ** 1.2
    path = np.stack([xs, np.zeros(12), -0.3 * (1 - t)], 1)
    if S == "N":
        loft(b, GUANTO, path, np.stack([rz, ry], 1), ref=(0, 0, 1), seg=20, exp=2.2)
        # il bracciale corazzato rosso con l'occhio, e le piastre sopra
        box(b, PIASTRA_R, (-14.0, 0, -0.2), (15.0, 9.4, 8.2), bev=0.35, taper=0.86)
        box(b, SB.FERRO, (-14.0, 0, -0.2), (15.6, 8.0, 6.8), bev=0.3)
        for x in (-20.5, -7.5): cyl(b, SB.FERRO, (x - 0.8, 0, 0), (x + 0.8, 0, 0), 4.85, 4.85, 24)
        SB.occhio(b, (-14.0, 0, -4.4), (0, 0, -1), (1, 0, 0), 1.6, LED, None)
        for s in (-1, 1):
            tube(b, SB.VENA_R, [V(-21, s * 4.1, -1.5), V(-17, s * 4.6, -0.5), V(-11, s * 4.6, -0.8), V(-6, s * 3.9, -1.2)], 0.32, 0.25, 6)
        cyl(b, SB.FERRO, (-3.6, 0, 0), (-2.4, 0, 0), 3.7, 3.6, 22)
    elif S == "O":
        loft(b, LUCE_M, path, np.stack([rz * 0.92, ry * 0.92], 1), ref=(0, 0, 1), seg=20, exp=2.0)
        tube(b, LUCE_C, [V(-26, 0, -1.0), V(-18, 0.3, -2.9), V(-9, -0.2, -2.6), V(-3, 0, -1.6)], 0.4, 0.3, 6)
        for x, r in ((-21.0, 4.5), (-12.5, 4.0), (-4.5, 3.6)):
            cyl(b, FE_ORO, (x - 0.7, 0, -0.1), (x + 0.7, 0, -0.1), r, r, 28)
        for k in range(5):
            box(b, LUCE_O_RUNA, (-16.5 + k * 1.5, 0, -3.75 + 0.03 * k), (0.9, 0.3 + (k % 2) * 0.5, 0.25), bev=0.3)
    else:
        loft(b, SB.CHIT_S, path, np.stack([rz * 0.9, ry * 0.9], 1), ref=(0, 0, 1), seg=18, exp=2.2)
        for k in range(4):   # le placche che si sovrappongono
            x = -24 + k * 5.4
            L.shell(b, SB.CHITINA, V(x + 2.5, 0, 0.6), V(4.2, 4.9 - k * 0.3, 4.4 - k * 0.3), (-180, 180), (-89, 10), thick=0.5, nu=16, nv=6, R=rot(0, 0, 0))
        for x in (-19.0, -12.0): tube(b, SB.SPINA, [V(x, 0, -3.6), V(x - 1.5, 0, -5.6), V(x - 3.4, 0, -6.6)], 0.55, 0.12, 6)
        for s in (-1, 1): ball(b, SB.OCCHIO_V, (-8.0, s * 3.4, 0.6), (1.4, 0.9, 1.2))
    out["Braccio"] = b
    # ---------------- (Claude di Manu) il braccio dal gomito (x 0) alla spalla (x -30), col gomito tondo: l'avambraccio non finisce nel vuoto
    m = Pezzo(); n = 16; xs = np.linspace(0.5, -30.0, n); t = np.linspace(0, 1, n); g = 1 + 0.16 * np.sin(np.clip(t * 1.15, 0, 1) * PI)
    ry = (4.5 + 1.5 * t) * g; rz = (4.0 + 1.9 * t) * g; path = np.stack([xs, np.zeros(n), np.zeros(n)], 1)
    if S == "N":
        loft(m, GUANTO, path, np.stack([rz, ry], 1), ref=(0, 0, 1), seg=24, exp=2.1); ball(m, GUANTO, (0, 0, 0), (4.9, 4.8, 4.4), seg=22, ring=14)
        L.shell(m, PIASTRA_R, V(-17, 0, 0), V(12.5, 6.9, 6.5), (-180, 180), (-89, -8), thick=0.8, trim=SB.FERRO, trim_r=0.35, nu=30, nv=10)
        L.shell(m, SB.FERRO, V(0, 0, 0), V(5.4, 5.3, 5.0), (-180, 180), (-89, -30), thick=0.8, trim=SB.ACCIAIO, trim_r=0.3, nu=22, nv=7)
        for x in (-6.4, -7.9, -9.4): cyl(m, SB.GOMMA, (x - 0.6, 0, 0), (x + 0.6, 0, 0), 5.5, 5.5, 26)
        for s in (-1, 1): tube(m, SB.VENA_R, [V(-9, s * 5.5, 0), V(-16, s * 6.9, 0.6), V(-26, s * 6.9, 0)], 0.32, 0.28, 6)
    elif S == "O":
        loft(m, LUCE_M, path, np.stack([rz * 0.86, ry * 0.86], 1), ref=(0, 0, 1), seg=24, exp=2.0); ball(m, LUCE_M, (0, 0, 0), (4.4, 4.4, 4.0), seg=20, ring=12)
        for x, r in ((-3.5, 4.7), (-13.0, 5.6), (-24.0, 6.0)): cyl(m, FE_ORO, (x - 0.9, 0, 0), (x + 0.9, 0, 0), r, r, 30)
        tube(m, LUCE_C, [V(-5, 0, -4.2), V(-15, 0.5, -5.2), V(-27, 0, -5.2)], 0.45, 0.4, 6)
    else:
        loft(m, SB.CHIT_S, path, np.stack([rz * 0.86, ry * 0.86], 1), ref=(0, 0, 1), seg=20, exp=2.2); ball(m, SB.GIUNTO, (0, 0, 0), (4.7, 4.6, 4.3), seg=20, ring=12)
        for k in range(5): L.shell(m, SB.CHITINA, V(-26 + k * 5.2, 0, 0.6), V(4.6, 6.6 - k * 0.35, 6.2 - k * 0.35), (-180, 180), (-89, 5), thick=0.5, nu=20, nv=7)
        for x in (-21.0, -13.0): tube(m, SB.SPINA, [V(x, 0, -5.6), V(x - 1.5, 0, -7.8), V(x - 3.4, 0, -8.8)], 0.6, 0.12, 6)
    out["Omero"] = m
    # ---------------- il palmo
    p = Pezzo()
    if S == "O":
        ball(p, LUCE_M, (1.0, 0, 0), (5.2, 3.9, 1.55), seg=22, ring=12, exp=2.6)
        ball(p, LUCE_C, (1.3, 0, -0.2), (3.6, 2.6, 1.2), seg=16, ring=8)
        cyl(p, FE_ORO, (-3.6, 0, 0), (-2.4, 0, 0), 3.5, 3.5, 26)
        SB.occhio(p, (1.0, 0, -1.55), (0, 0, -1), (1, 0, 0), 1.1, SB.IRIDE_O, None)
    else:
        ball(p, pelle, (1.0, 0, 0), (5.2, 3.9, 1.6), seg=22, ring=12, exp=2.6)
        ball(p, pelle, (-1.2, -2.3, 0.7), (3.0, 1.7, 1.4))            # la base del pollice
        for k in range(4): ball(p, pelle, (5.0, -2.85 + k * 1.9, -0.25), (1.1, 1.0, 1.05))   # le nocche
        if S == "N":
            box(p, PIASTRA_R, (1.4, 0, -1.55), (6.4, 6.6, 0.9), bev=0.4)
            box(p, SB.FERRO, (4.8, 0, -1.3), (1.3, 7.4, 1.0), bev=0.35)
            for k in range(4): box(p, LED, (4.85, -2.85 + k * 1.9, -1.85), (0.5, 0.6, 0.2), bev=0.3)
        else:
            L.shell(p, SB.CHITINA, V(1.2, 0, 0.2), V(5.3, 4.1, 2.1), (-180, 180), (-89, -15), thick=0.45, nu=16, nv=6)
            for k in range(3): tube(p, SB.SPINA, [V(-1 + k * 2, 0, -1.9), V(-1.6 + k * 2, 0, -3.2)], 0.4, 0.1, 6)
    out["Palmo"] = p
    # ---------------- le dita
    d = Pezzo(); q = Pezzo(); th = Pezzo()
    if S == "N":
        dito(d, GUANTO, 4.4, 0.98, 0.9)
        box(d, PIASTRA_R, (2.2, 0, -0.75), (3.6, 1.6, 0.45), bev=0.4)
        dito(q, GUANTO, 3.7, 0.9, 0.78)
        box(q, PIASTRA_R, (1.7, 0, -0.66), (2.8, 1.45, 0.4), bev=0.4)
        box(q, LED, (3.55, 0, -0.62), (0.6, 0.55, 0.25), bev=0.3)
        dito(th, GUANTO, 5.5, 1.15, 0.92)
        box(th, PIASTRA_R, (3.3, 0, -0.85), (3.6, 1.7, 0.45), bev=0.4)
    elif S == "O":
        dito(d, LUCE_M, 4.4, 0.92, 0.84); cyl(d, FE_ORO, (1.6, 0, 0), (2.4, 0, 0), 1.02, 1.02, 20)
        dito(q, LUCE_M, 3.7, 0.84, 0.68); ball(q, LUCE_C, (3.7, 0, 0), (0.7, 0.7, 0.7))
        dito(th, LUCE_M, 5.5, 1.05, 0.85); cyl(th, FE_ORO, (2.6, 0, 0), (3.4, 0, 0), 1.12, 1.12, 20)
    else:
        dito(d, SB.CHIT_S, 4.4, 0.95, 0.82)
        L.shell(d, SB.CHITINA, V(2.1, 0, 0.15), V(2.5, 1.15, 1.15), (-180, 180), (-89, -5), thick=0.3, nu=12, nv=5)
        dito(q, SB.CHIT_S, 3.0, 0.82, 0.62)
        L.shell(q, SB.CHITINA, V(1.5, 0, 0.1), V(2.0, 0.95, 0.95), (-180, 180), (-89, -5), thick=0.3, nu=12, nv=5)
        tube(q, SB.ARTIGLIO, [V(2.8, 0, -0.2), V(4.2, 0, 0.0), V(5.3, 0, 0.7), V(5.9, 0, 1.6)], 0.62, 0.05, 8)   # l'artiglio ricurvo
        dito(th, SB.CHIT_S, 4.6, 1.05, 0.8)
        tube(th, SB.ARTIGLIO, [V(4.2, 0, -0.2), V(5.6, 0, 0.1), V(6.4, 0, 0.9)], 0.65, 0.05, 8)
    if S != "V":
        # l'unghia sul dorso della punta (anche sotto il guanto si vede la forma)
        box(q, SB.FERRO if S == "N" else LUCE_C, (3.25, 0, -0.55), (1.1, 1.05, 0.22), bev=0.4)
    out["Dito"] = d; out["Punta"] = q; out["Pollice"] = th
    return out


LUCE_O_RUNA = Mat((1.0, 0.78, 0.35), 0.3, 0, glow=1.0)


# ---------------------------------------------------------------------- la mano montata (solo per le foto)
def mano(P, piega=25.0, pollice=20.0):
    """Monta i pezzi come AEyeSurvivor::BuildPowerHand con le dita piegate di 'piega' gradi."""
    m = Pezzo()
    m.join(P["Braccio"]); m.join(P["Palmo"])
    for f in range(4):
        Lf = 0.85 if f in (0, 3) else 1.0
        R1 = rot(piega, 0, 0); t1 = V(5.2, -2.85 + f * 1.9, 0.3)
        m.join(P["Dito"], R1, t1, Lf)
        R2 = R1 @ rot(piega * 0.9, 0, 0); t2 = t1 + R1 @ V(4.4 * Lf, 0, 0)
        m.join(P["Punta"], R2, t2, Lf)
    Rt = rot(pollice, -45 + pollice * 0.8, -30)
    m.join(P["Pollice"], Rt, V(1.0, -3.6, 0.6))
    return m


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["foto", "."]
    modo, cart = a[0], os.path.abspath(a[1])
    clear()
    stili = a[2:] or ["N", "O", "V"]
    objs = []
    for S in stili:
        P = pezzi(S)
        if modo == "fbx":
            for k, p in P.items():
                if os.environ.get("EYE_PEZZO", k) != k: continue
                finish(p, 12, 3.0)
                o = to_object(p, "SM_FP%s_%s" % (S, k)); o.data.materials.append(L.preview_material()); objs.append(o)
            continue
        for j, (piega, nome) in enumerate(((10.0, "aperta"), (80.0, "pugno"))):
            m = mano(P, piega, 10 + piega * 0.6)
            finish(m, 12, 3.0)
            o = to_object(m, "Mano_%s_%s" % (S, nome))
            o.location.x += (j * 0.0); o.location.y -= j * 0.0
            o.data.materials.append(L.preview_material())
            for ob in [x for x in objs]: ob.hide_render = True
            objs.append(o)
            photo(os.path.join(cart, "mano_%s_%s.png" % (S, nome)), (-6, 0, 0), 55, yaw=-150, pitch=35, size=(700, 500), lens=50, samples=24)
            o.hide_render = True
    if modo == "fbx":
        export_fbx(objs, cart)
        print("MANI esportate:", len(objs))


if __name__ == "__main__":
    main()

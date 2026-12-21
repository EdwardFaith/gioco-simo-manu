# EYE IN THE SKY - (Claude di Simo) I PEZZI DEI MEGA ROBOT che non c'erano gia' (Terra/EyeRobotParts.cpp).
# Gli altri si riusano: zampe di ragno, anelli, ali di luce, l'occhio (SM_INC_*) e le armi (SM_A*).
#   ROB_R_AlaPiume (rif. 03, 17): l'ala del cyborg rosso, braccio meccanico a segmenti con l'occhio rosso alla giuntura
#   e le piume nere lunghe a ventaglio. Origine alla spalla, l'ala va verso +Y (si specchia per la sinistra), alta ~ 10 m.
# Uso: blender -b --factory-startup --python Tools/robot_blender.py -- foto|fbx <cartella>
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
from modelli_lib import *
import bpy
import numpy as np

M = IB.M
PIUMA = Mat((0.035, 0.03, 0.032), 0.55, 0.3, edge=(0.25, 0.08, 0.07), var=0.25, groove=0.5)


def R_AlaPiume():
    p = Pezzo()
    # il braccio: spalla -> gomito (occhio) -> polso, che sale
    S, G, W = V(0, 0, 0), V(-60, 360, 260), V(-40, 760, 560)
    tube(p, M["ferro"], [S, (S + G) / 2 + V(0, 0, 40), G], 34, 26, 10, 12)
    tube(p, M["rosso"], [G, (G + W) / 2 + V(0, 0, 30), W], 26, 16, 10, 12)
    for c in (S, W):
        ball(p, M["ferro"], c, (40, 40, 40), seg=14, ring=8)
    cyl(p, M["ferro"], G + V(-30, 0, 0), G + V(40, 0, 0), 62, 62, 20)
    IB.eye(p, G + V(42, 0, 0), 40)
    tube(p, M["vena"], [S + V(20, 0, 20), G + V(20, 0, -30), W + V(10, 0, -20)], 5, 4, 5, 16)
    spike = W + V(0, 70, 120)
    tube(p, M["ferro"], [W, spike], 18, 2, 8, 6)
    # le piume: lunghe, a ventaglio dal braccio verso il basso e in fuori
    for i in range(16):
        t = i / 15.0
        root = S + (G - S) * min(1, t * 2) + (W - G) * max(0, t * 2 - 1)
        ang = math.radians(-100 + 75 * t)      # dalla verticale giu' fino a in fuori
        L = 520 + 380 * math.sin(t * PI) + 120 * t
        d = V(0, math.cos(ang) * 0.35 + 0.65 * t, math.sin(ang))
        d = d / np.linalg.norm(d)
        tip = root + d * L + V(-40, 0, 0)
        def fn(u, w, root=root, tip=tip):
            c = root + (tip - root) * u
            side = unit(np.cross(tip - root, V(1, 0, 0)))
            wd = 75 * math.sin(min(1, u * 1.3) * PI * 0.5) * (1 - u * 0.7)
            return c + side * (w - 0.5) * 2 * wd + V(-6 * w + 8 * math.sin(u * PI), 0, 0), V(1, 0, 0)
        grid_plate(p, PIUMA, fn, 8, 3, 5, None, 0.6, 2)
        if i % 4 == 1:
            tube(p, M["rlux"], [root + (tip - root) * 0.15, root + (tip - root) * 0.55], 3, 2, 4, 4)
    return p


CAT = {"ROB_R_AlaPiume": (R_AlaPiume, 7000)}
IB.CAT = CAT


def main():
    a = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    modo, cart = a[0], os.path.abspath(a[1])
    clear()
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT], cart)
        return
    os.makedirs(cart, exist_ok=True)
    IB.metti("ROB_R_AlaPiume", (0, 0, 0))
    IB.metti("ROB_R_AlaPiume", (0, 0, 0), mir=True)
    for o in IB._obj.values():
        o.hide_render = True
    IB.photo(os.path.join(cart, "robot.png"), (0, 0, 300), 2600, yaw=180.0, pitch=8, size=(1400, 900), lens=40, sky=(0.5, 0.5, 0.52), samples=24)


if __name__ == "__main__":
    main()

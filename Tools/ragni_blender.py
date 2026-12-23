# EYE IN THE SKY - (Claude di Simo) I RAGNI ROBOT DEI FNORD (rif. 12): Terra/EyeTerraEnemy.cpp (nemici) e Terra/EyeSpiderBot.cpp (il compagno).
#   RAG_Corpo    torace e addome a piastre (perno: il centro del torace, a 75 cm da terra; X avanti), coi propulsori sotto e dietro
#   RAG_Testa    la testa con gli otto occhi (perno: il collo)
#   RAG_Femore   dall'anca (0) al ginocchio (66, 0, 36)
#   RAG_Tibia    dal ginocchio (0) alla punta (32, 0, -106)
#   RAG_Fiamma   la fiamma di un propulsore (dall'origine verso -Z, lunga 60)
#   RAG_Zaino    le casse che il compagno porta sulla schiena (stesso perno del corpo)
# Uso: blender -b --factory-startup --python Tools/ragni_blender.py -- foto|fbx <cartella>    poi Tools/cubetti_blender.py e Tools/import_cubetti.py
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import incrociatori_blender as IB
import gundam_blender as GB
from modelli_lib import *
import bpy

M = IB.M
NERO = GB.NERO
SY = (-1, 1)
VERDE = Mat((0.05, 0.42, 0.14), 0.38, 0.45, edge=(0.10, 0.12, 0.09), var=0.22)
VERDE2 = Mat((0.03, 0.25, 0.085), 0.45, 0.45, edge=(0.08, 0.1, 0.07), var=0.2)
OCCHIO = Mat((0.02, 0.85, 0.10), 0.2, 0.0, glow=0.16)   # piu' di cosi' in gioco diventa bianco
GETTO = Mat((0.06, 0.95, 0.22), 0.2, 0.0, glow=0.22)


def piastra(p, c, size, R=None, m=VERDE, taper=0.8, bev=0.28):
    box(p, m, c, size, R=R, bev=bev, taper=taper)


def ugello(p, a, b, r):
    """Un propulsore: la bocca nera e il fuoco verde dentro."""
    a, b = V(*a), V(*b); d = unit(b - a)
    cyl(p, M["ferro"], a, b, r * 0.85, r * 1.15, 18, 0.15)
    cyl(p, NERO, b - d * 1.5, b + d * 1.2, r * 1.25, r * 1.2, 18, 0.2)
    ball(p, GETTO, b + d * 0.8, V(r * 0.8, r * 0.8, r * 0.8), seg=14, ring=8)


def Corpo():
    p = Pezzo()
    # il telaio nero
    ball(p, NERO, (10, 0, -2), V(38, 26, 15), seg=24, ring=14)
    cyl(p, NERO, V(-26, 0, 6), V(-6, 0, 2), 15, 14, 18, 0.2)
    # il torace: piastre inclinate, la cresta e la cabina scura davanti
    piastra(p, (6, 0, 13), (54, 40, 15), R=rot(-5, 0, 0), taper=0.66)
    piastra(p, (30, 0, 12), (22, 30, 12), R=rot(-16, 0, 0), m=NERO, taper=0.7)
    for sy in SY:
        piastra(p, (8, sy * 21, 7), (50, 9, 16), R=rot(0, 0, sy * -32), m=VERDE2)
        for k in range(4):   # le giunture delle zampe
            cyl(p, NERO, V(30 - k * 18, sy * 15, -2), V(30 - k * 18, sy * 26, 0), 8.5, 8, 16, 0.2)
        ball(p, OCCHIO, (-14, sy * 20, 15), 2.6, seg=8, ring=6)
    # l'addome: un guscio a tre anelli di piastre, la presa d'aria sul dorso
    ball(p, NERO, (-56, 0, 12), V(46, 31, 22), R=rot(-8, 0, 0), seg=28, ring=16)
    for k in range(3):
        x = -30 - k * 25; w = (54, 66, 52)[k]; z = (31, 32, 27)[k]
        piastra(p, (x, 0, z), (29, w * 0.72, 15), R=rot(-12 + k * 11, 0, 0), taper=0.78)
        for sy in SY:
            piastra(p, (x, sy * w * 0.47, z - 11), (28, 11, 27), R=rot(-4 + k * 5, 0, sy * -24), m=VERDE if k != 1 else VERDE2)
            box(p, NERO, (x + 13, sy * w * 0.50, z - 10), (2.6, 9, 24), R=rot(0, 0, sy * -24), bev=0.2)
            for j in range(2):
                ball(p, M["ferro"], (x - 7 + j * 14, sy * w * 0.27, z + 8), 1.6, seg=8, ring=6)
    piastra(p, (-97, 0, 17), (16, 34, 24), R=rot(20, 0, 0), m=VERDE2, taper=0.7)
    for k in range(4):
        box(p, NERO, (-20 - k * 4.4, 0, 39.5 + k * 0.7), (2.4, 21, 5), bev=0.2)
    # i propulsori: due sotto e due dietro
    for sy in SY:
        ugello(p, (-40, sy * 17, 0), (-40, sy * 18, -19), 8)
        ugello(p, (-88, sy * 16, 10), (-108, sy * 17, 9), 8)
    return p


OCCHI = ((22, 6.5, 4, 4.6), (20.5, 13, 9, 3.4), (17, 5, 13, 2.8), (12, 17.5, 4, 2.8))


def Testa():
    p = Pezzo()
    ball(p, NERO, (3, 0, -1), V(18, 17, 12), seg=22, ring=14)
    piastra(p, (4, 0, 9), (28, 28, 10), R=rot(-14, 0, 0), taper=0.7)
    for sy in SY:
        piastra(p, (6, sy * 16, 1), (22, 7, 16), R=rot(0, sy * 12, sy * -14), m=VERDE2)
        for x, y, z, r in OCCHI:
            cyl(p, M["ferro"], V(x - 5, sy * y, z), V(x - 0.5, sy * y, z), r * 1.45, r * 1.3, 14, 0.2)
            ball(p, OCCHIO, (x, sy * y, z), V(r * 0.8, r, r), seg=14, ring=10)
        # i cheliceri: due artigli che si chiudono
        tube(p, VERDE, [V(16, sy * 8, -7), V(27, sy * 10, -13), V(28, sy * 8, -22)], 5, 4, 10, 8)
        IB.spike(p, NERO, V(28, sy * 8, -20), V(24, sy * 3, -34), 4)
        tube(p, VERDE2, [V(8, sy * 15, -7), V(24, sy * 22, -9), V(33, sy * 19, -19)], 3.8, 2.6, 8, 8)
        IB.spike(p, NERO, V(33, sy * 19, -18), V(34, sy * 16, -27), 2.6)
    box(p, M["ferro"], (18, 0, -8), (10, 11, 8), bev=0.25)
    return p


GIN, PUN = V(66, 0, 36), V(32, 0, -106)


def Femore():
    p = Pezzo()
    a = math.degrees(math.atan2(GIN[2], GIN[0])); R = rot(a, 0, 0)
    su = V(-math.sin(math.radians(a)), 0, math.cos(math.radians(a)))
    ball(p, NERO, (0, 0, 0), 8.5, seg=16, ring=10)
    cyl(p, NERO, V(2, 0, 1), GIN - V(2, 0, 1), 5.2, 5.2, 12, 0.2)
    piastra(p, GIN * 0.42 + su * 4, (46, 14, 11), R=R, taper=0.8)
    piastra(p, GIN * 0.80 + su * 3.2, (20, 12, 10), R=R, m=VERDE2, taper=0.8)
    cyl(p, M["ferro"], GIN * 0.12 - su * 6.5, GIN * 0.8 - su * 6.5, 2.4, 2.4, 10, 0.2)      # il pistone
    cyl(p, NERO, GIN + V(0, -8.5, 0), GIN + V(0, 8.5, 0), 8.2, 8.2, 18, 0.2)
    for sy in SY:
        cyl(p, M["ferro"], GIN + V(0, sy * 8, 0), GIN + V(0, sy * 9.8, 0), 4, 3.6, 12, 0.2)
    return p


def Tibia():
    p = Pezzo()
    a = math.degrees(math.atan2(PUN[2], PUN[0])); R = rot(a, 0, 0); d = unit(PUN)
    fuori = V(-d[2], 0, d[0])
    cyl(p, NERO, V(0, 0, 0), PUN * 0.74, 5, 3.8, 12, 0.2)
    piastra(p, PUN * 0.27 + fuori * 3.2, (44, 13, 12), R=R, taper=0.86)
    piastra(p, PUN * 0.60 + fuori * 2.4, (30, 11, 10), R=R, m=VERDE2, taper=0.8)
    ball(p, NERO, PUN * 0.44, 6.2, seg=12, ring=8)
    ball(p, OCCHIO, PUN * 0.44 + fuori * 7.4, 2.2, seg=8, ring=6)
    IB.spike(p, NERO, PUN * 0.70, PUN, 5.6)
    return p


def Fiamma():
    p = Pezzo()
    cyl(p, Mat((0.45, 1.0, 0.6), 0.2, 0.0, glow=0.4), V(0, 0, 0), V(0, 0, -16), 6, 5, 12, 0.1)
    cyl(p, GETTO, V(0, 0, -12), V(0, 0, -60), 6.4, 0.8, 12, 0.05)
    return p


def Zaino():
    p = Pezzo()
    legno, tela, cuoio = Mat((0.30, 0.18, 0.08), 0.8, 0.0, var=0.25), Mat((0.17, 0.2, 0.12), 0.85, 0.0, var=0.2), Mat((0.07, 0.045, 0.025), 0.7, 0.0)
    box(p, legno, (-62, 0, 50), (36, 34, 22), bev=0.1)
    box(p, tela, (-34, 0, 48), (20, 32, 16), bev=0.35)
    cyl(p, tela, V(-62, -20, 65), V(-62, 20, 65), 6, 6, 14, 0.2)
    for y in (-10, 10):
        box(p, cuoio, (-62, y, 50), (38, 4, 24), bev=0.1)
        box(p, cuoio, (-34, y, 48), (21.5, 3.5, 17.5), bev=0.1)
        ball(p, M["oro"], (-43, y, 52), 2, seg=8, ring=6)
    cyl(p, M["ferro"], V(-80, 13, 40), V(-82, 15, 92), 1.6, 1.3, 8, 0.1)
    ball(p, OCCHIO, (-82, 15, 94), 3.2, seg=10, ring=6)
    return p


IB.CAT = CAT = {"RAG_Corpo": (Corpo, 14000), "RAG_Testa": (Testa, 9000), "RAG_Femore": (Femore, 4000), "RAG_Tibia": (Tibia, 4000),
                "RAG_Fiamma": (Fiamma, 800), "RAG_Zaino": (Zaino, 5000)}


def ragno(at, yaw=0.0, volo=False, zaino=False):
    """Un ragno intero nella scena, con le stesse misure del gioco."""
    at = V(*at); W = rot(0, yaw, 0)
    radice = bpy.data.objects.new("radice_c", None); bpy.context.scene.collection.objects.link(radice)
    radice.location = (at[0] * 0.01, -at[1] * 0.01, at[2] * 0.01); radice.rotation_euler = (0, 0, -math.radians(yaw))
    def su(o, padre): o.parent = padre; return o
    su(IB.metti("RAG_Corpo", (0, 0, 0)), radice); su(IB.metti("RAG_Testa", (44, 0, 4)), radice)
    if zaino: su(IB.metti("RAG_Zaino", (0, 0, 0)), radice)
    if volo:
        for sy in SY: su(IB.metti("RAG_Fiamma", (-40, sy * 18, -20)), radice)
    for i in range(8):
        s = -1 if i < 4 else 1; k = i % 4
        f = su(IB.metti("RAG_Femore", (30 - k * 18, s * 26, 0)), radice)
        f.rotation_euler = (0, -math.radians(14 if volo else 0), -math.radians(s * (90 - (1.5 - k) * 22)))
        su(IB.metti("RAG_Tibia", (66, 0, 36)), f)


def main():
    a = sys.argv[sys.argv.index("--") + 1:]
    modo, cart = a[0], os.path.abspath(a[1])
    clear(); os.makedirs(cart, exist_ok=True)
    if modo == "fbx":
        IB.esporta([IB.oggetto(k) for k in CAT], cart); return
    ragno((0, 0, 75), 25); ragno((-260, 230, 230), 10, volo=True); ragno((-160, -260, 75), -75, zaino=True)
    for o in IB._obj.values(): o.hide_render = True
    IB.photo(os.path.join(cart, "ragni.png"), (-90, -10, 100), 760, yaw=28.0, pitch=14, size=(1500, 850), lens=38, sky=(0.35, 0.36, 0.4), samples=16)


if __name__ == "__main__":
    main()

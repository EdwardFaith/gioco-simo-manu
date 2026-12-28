# EYE IN THE SKY - (Claude di Manu) I CINQUE MOSTRI NUOVI, usciti dalla trama (TRAMA.md). Stesse ossa di quelli di Simo, corpi nuovi:
#   M10 LA CATENA INFINITA (Forgia): la linea di montaggio della Edward Industries che non si e' mai fermata. Strada del verme.
#   M11 IL FALSO PROFETA (Miraggio): un sintetico che si e' fatto passare per Dio: lo specchio al posto del volto, le mani giunte. Ossa dello scorpione.
#   M12 SERAFINO SENZA DIO (Tempesta): l'ultimo della scorta di Dio, l'aureola spezzata. Ossa della manta.
#   M13 L'OBSOLETO (Cineraria): un robot del 2026 cresciuto coi pezzi degli altri: plastica gialla, tubo catodico. Ossa dello yeti.
#   M14 LA VEDOVA DI DIO (Aurora): ghiaccio, oro e un velo nero; porta nel ventre le luci che non ha potuto far nascere. Ossa della regina.
from modelli_lib import *
import numpy as np, math


def applica(g):
    C, IB, spike, occhio, infissi = g["C"], g["IB"], g["spike"], g["occhio"], g["bulloni"]
    ORO, ORO2, MARMO = g["ORO"], g["ORO2"], g["MARMO"]
    FERRO, FERRO2, RUGG, ACC, FORN, FARO = (g[k] for k in ("FERRO", "FERRO2", "RUGG", "ACCIAIO", "FORNACE", "FARO"))
    GIALLO = Mat((0.62, 0.36, 0.03), 0.5, 0.3, edge=(0.3, 0.28, 0.25), var=0.25)
    NERO = Mat((0.018, 0.017, 0.02), 0.7, 0.1, var=0.3)
    pz = lambda f: (lambda: (lambda p: (f(p), p)[1])(Pezzo()))
    P = C.PEZZI

    # ---------------------------------------------------------------- M10 la catena infinita
    def ruota(p, c, asse, r, sp, denti, m=FERRO, foro=None):
        """Un ingranaggio."""
        c, n = V(*c), unit(V(*asse)); u = unit(np.cross(n, V(0.31, 0.2, 0.93))); v = np.cross(n, u)
        cyl(p, m, c - n * sp, c + n * sp, r, r, 32, 0.12); cyl(p, FERRO2, c - n * sp * 1.25, c + n * sp * 1.25, r * 0.72, r * 0.72, 28, 0.1)
        for k in range(denti):
            a = 2 * PI * k / denti; d = u * math.cos(a) + v * math.sin(a); loft(p, m, [c + d * r * 0.92, c + d * r * 1.1, c + d * r * 1.2], [(r * 0.13, sp * 0.92), (r * 0.11, sp * 0.9), (r * 0.07, sp * 0.8)], ref=n, seg=8, exp=4.0)
        cyl(p, foro or ACC, c - n * sp * 1.6, c + n * sp * 1.6, r * 0.22, r * 0.22, 16, 0.2)

    def K_Testa(p):
        loft(p, FERRO, [V(-170, 0, 0), V(120, 0, 60), V(480, 0, 90), V(800, 0, 40)], [(320, 320), (390, 430), (300, 340), (130, 220)], ref=(0, 0, 1), seg=30, exp=3.2)
        ball(p, FORN, (270, 0, -190), V(200, 200, 140), seg=22, ring=14)
        for sy in (-1, 1):
            ruota(p, (180, sy * 420, 60), (0, 1, 0), 230, 44, 14, GIALLO)
            cyl(p, FERRO2, V(560, sy * 210, 250), V(700, sy * 220, 235), 100, 92, 22, 0.15); ball(p, FARO, (695, sy * 220, 235), V(40, 78, 78), seg=16, ring=10)
            tube(p, FERRO2, [V(-150, sy * 200, 290), V(100, sy * 300, 480), V(360, sy * 200, 380)], 46, 46, 12, 18)      # i tubi del vapore
            loft(p, GIALLO, [V(130, sy * 380, -120), V(560, sy * 420, -130), V(900, sy * 260, -120), V(1080, sy * 90, -110)], [(90, 60), (100, 64), (74, 46), (20, 16)], ref=(0, 0, 1), seg=12, exp=3.5)   # le ganasce della pressa
            for k in range(6): spike(p, ACC, V(420 + k * 95, sy * (330 - k * 38), -80), V(430 + k * 95, sy * (230 - k * 34), -230), 40)
            cyl(p, RUGG, V(-60, sy * 150, 330), V(-240, sy * 170, 760), 74, 92, 20, 0.1); cyl(p, FORN, V(-236, sy * 170, 748), V(-246, sy * 170, 770), 70, 70, 18, 0.1)
        for k in range(4): loft(p, GIALLO if k % 2 else FERRO2, [V(620 - k * 190, -230 - k * 40, 300 + k * 26), V(620 - k * 190, 0, 345 + k * 30), V(620 - k * 190, 230 + k * 40, 300 + k * 26)], [(70, 34)] * 3, ref=(1, 0, 0), seg=10, exp=4.0)
        infissi(p, [(0 + 90 * k, sy * (400 - k * 10), 230) for k in range(6) for sy in (-1, 1)], 26)

    def K_Mandibola(p):
        loft(p, FERRO, [V(-60, 0, 0), V(260, 0, -50), V(600, 0, -30), V(780, 0, 10)], [(80, 260), (100, 260), (70, 190), (34, 110)], ref=(0, 0, 1), seg=20, exp=3.4)
        for k in range(3):      # i rulli che trascinano dentro
            cyl(p, ACC, V(140 + k * 190, -230 + k * 34, 50), V(140 + k * 190, 230 - k * 34, 50), 64, 64, 20, 0.1)
            for j in range(5): spike(p, FERRO2, V(140 + k * 190, -160 + j * 80, 100), V(140 + k * 190, -160 + j * 80, 185), 26)
        for sy in (-1, 1): tube(p, GIALLO, [V(0, sy * 270, 10), V(330, sy * 270, -20), V(700, sy * 140, 0)], 40, 30, 10, 14)

    def K_Anello(p):
        """Un pezzo di linea: due piastre, il rullo in mezzo, il nastro sopra coi pezzi che non finira' mai."""
        for sy in (-1, 1):
            loft(p, FERRO, [V(-330, sy * 300, 0), V(-190, sy * 330, 0), V(190, sy * 330, 0), V(330, sy * 300, 0)], [(150, 44), (290, 56), (290, 56), (150, 44)], ref=(0, 0, 1), seg=20, exp=4.5)
            for x in (-205, 205): ruota(p, (x, sy * 395, 0), (0, 1, 0), 150, 34, 12, GIALLO if x > 0 else RUGG)
            tube(p, FERRO2, [V(-300, sy * 210, -230), V(0, sy * 250, -290), V(300, sy * 210, -230)], 44, 44, 12, 14)
            # le braccia della catena: sono le sue zampe
            for x in (170, -170):
                a, b, c = V(x, sy * 380, -120), V(x - 40, sy * 560, -330), V(x + 20, sy * 480, -620)
                tube(p, GIALLO, [a, b], 46, 40, 12, 6); ball(p, FERRO2, b, V(62, 62, 62), seg=14, ring=10); tube(p, ACC, [b, c], 34, 26, 12, 6)
                for s2 in (-1, 1): spike(p, FERRO, c, c + V(70 * s2, 30 * sy, -130), 30)
        loft(p, NERO, [V(-330, 0, 0), V(-120, 0, 0), V(120, 0, 0), V(330, 0, 0)], [(200, 230), (260, 290), (260, 290), (200, 230)], ref=(0, 0, 1), seg=24, exp=3.0)
        loft(p, NERO, [V(-320, 0, 300), V(320, 0, 300)], [(34, 270)] * 2, ref=(0, 0, 1), seg=12, exp=6.0)      # il nastro
        for k in range(5): cyl(p, ACC, V(-260 + 130 * k, -285, 288), V(-260 + 130 * k, 285, 288), 36, 36, 14, 0.1)
        ball(p, RUGG, (-150, 40, 390), V(85, 75, 80), seg=14, ring=10); box(p, RUGG, (90, -60, 395), (170, 130, 120), bev=0.25)      # teste e busti a meta'
        cyl(p, FORN, V(-30, 0, -262), V(30, 0, -262), 150, 150, 24, 0.1)
        for x in (-300, 300): cyl(p, GIALLO, V(x - 26, 0, 0), V(x + 26, 0, 0), 262, 262, 30, 0.1)

    def K_Coda(p):
        loft(p, FERRO, [V(320, 0, 0), V(60, 0, 0), V(-400, 0, 0), V(-620, 0, 0)], [(225, 240), (260, 270), (170, 180), (110, 110)], ref=(0, 0, 1), seg=24, exp=3.2)
        for k in range(5): ruota(p, (190 - k * 180, 0, 0), (1, 0, 0), 300 - k * 38, 30, 14, GIALLO if k % 2 else RUGG)
        cyl(p, ACC, V(-600, 0, 0), V(-900, 0, 0), 120, 100, 24, 0.1)      # la trivella
        for k in range(18):
            a = k * 0.9; r = 150 - k * 6; d = V(0, math.cos(a), math.sin(a)); spike(p, ACC, V(-620 - k * 34, 0, 0) + d * r * 0.6, V(-690 - k * 34, 0, 0) + d * r * 1.35, 36)
        spike(p, ACC, V(-1000, 0, 0), V(-1420, 0, 0), 110)

    P["M10"] = {"Testa": (pz(K_Testa), [((280, 0, -210), 180)]), "Mandibola": (pz(K_Mandibola), ()), "Anello": (pz(K_Anello), ()), "Coda": (pz(K_Coda), ())}

    # ---------------------------------------------------------------- M11 il falso profeta
    TELA = Mat((0.36, 0.2, 0.1), 0.95, 0.0, edge=(0.6, 0.4, 0.22), var=0.25)
    TELA2 = Mat((0.16, 0.05, 0.05), 0.95, 0.0, var=0.25)
    PELLES = Mat((0.62, 0.45, 0.36), 0.55, 0.0, var=0.12)
    SPECCHIO = Mat((0.75, 0.82, 0.88), 0.05, 1.0, glow=0.1)
    LUCEP = Mat((1.0, 0.66, 0.25), 0.2, 0.0, glow=0.9)

    def panno(p, m, a, b, r0, r1, pieghe, seg=40, giro=0.0):
        """Una veste che cade a pieghe da a a b."""
        a, b = V(*a), V(*b)
        for k in range(pieghe):
            f = 2 * PI * k / pieghe + giro; d = V(math.cos(f), math.sin(f), 0); s = 1 + 0.12 * math.sin(k * 2.7)
            tube(p, m, [a + d * r0, a + (b - a) * 0.5 + d * (r0 + (r1 - r0) * 0.42), b + d * r1 * s], r0 * 2.4 / pieghe + 8, r1 * 3.0 / pieghe, 8, 10)

    def F_Torace(p):
        loft(p, FERRO2, [V(-300, 0, 0), V(-80, 0, 0), V(220, 0, 0), V(400, 0, -10)], [(130, 250), (165, 320), (150, 290), (85, 180)], ref=(0, 0, 1), seg=28, exp=2.6)
        shell(p, TELA2, (60, 0, 0), (385, 350, 215), (-180, 180), (10, 88), thick=40, nu=30, nv=10)
        # la statua che si e' costruito sopra: la veste, il petto, le spalle, il cappuccio con lo specchio al posto del volto
        panno(p, TELA, (110, 0, 560), (60, 0, 170), 120, 330, 20)
        loft(p, TELA, [V(110, 0, 420), V(120, 0, 620), V(130, 0, 800), V(140, 0, 880)], [(140, 170), (150, 220), (130, 240), (70, 90)], ref=(1, 0, 0), seg=26)
        for sy in (-1, 1):
            loft(p, TELA, spline([V(130, sy * 190, 790), V(230, sy * 330, 640), V(420, sy * 210, 610), V(520, sy * 60, 690)], 12), [(100 - 4 * k, 90 - 4 * k) for k in range(12)], ref=(0, 0, 1), seg=16)
            loft(p, PELLES, [V(500, sy * 50, 690), V(560, sy * 26, 780), V(590, sy * 16, 890)], [(44, 34), (50, 24), (18, 10)], ref=(1, 0, 0), seg=12)       # le mani giunte
        shell(p, TELA, (120, 0, 960), (180, 165, 210), (40, 320), (-70, 88), thick=40, nu=28, nv=14)
        ball(p, NERO, (130, 0, 950), V(140, 130, 165), seg=20, ring=14); ball(p, SPECCHIO, (200, 0, 950), V(86, 104, 138), seg=26, ring=18)
        for k in range(16):     # l'aureola finta, inchiodata
            a = 2 * PI * k / 16; d = V(0, math.cos(a), math.sin(a)); spike(p, ORO, V(20, 0, 980) + d * 260, V(0, 0, 980) + d * (430 if k % 2 else 350), 26)
        tube(p, ORO, [V(20, math.cos(a) * 260, 980 + math.sin(a) * 260) for a in np.linspace(0, 2 * PI, 30)], 26, 26, 10, 50)
        for sy in (-1, 1): tube(p, FERRO2, [V(-40, sy * 60, 700), V(-180, sy * 130, 450), V(-240, sy * 160, 160)], 24, 24, 8, 14)      # i cavi che lo tradiscono

    def F_Ventre(p):
        loft(p, FERRO2, [V(80, 0, 0), V(-120, 0, 10), V(-380, 0, 20), V(-600, 0, 30)], [(120, 250), (170, 335), (160, 300), (90, 130)], ref=(0, 0, 1), seg=28, exp=2.5)
        for k in range(6): shell(p, TELA if k % 2 else TELA2, (10 - k * 110, 0, 10), (110, (300, 345, 350, 320, 260, 180)[k], (190, 220, 225, 210, 180, 140)[k]), (-180, 180), (-30, 88), thick=30, nu=30, nv=10)
        cyl(p, ORO, V(-190, 0, 200), V(-190, 0, 290), 160, 134, 24, 0.15); ball(p, LUCEP, (-190, 0, 290), V(110, 110, 92), seg=20, ring=14)
        for k in range(8):      # le candele dei fedeli attorno al reliquiario
            a = 2 * PI * k / 8; q = V(-190 + math.cos(a) * 215, math.sin(a) * 215, 180); cyl(p, MARMO, q, q + V(0, 0, 110 + 40 * (k % 3)), 24, 20, 10, 0.2); ball(p, LUCEP, q + V(0, 0, 130 + 40 * (k % 3)), V(18, 18, 34), seg=8, ring=6)

    def F_Testa(p):
        """Davanti, in basso: la bocca vera, quella che la veste nasconde."""
        loft(p, FERRO, [V(-60, 0, 0), V(90, 0, 10), V(200, 0, 0), V(250, 0, -10)], [(85, 150), (105, 180), (75, 140), (40, 80)], ref=(0, 0, 1), seg=22, exp=2.8)
        for k in range(7): a = (k - 3) / 3; ball(p, FARO, (225 - abs(a) * 60, a * 130, 45 - abs(a) * 20), V(26, 24, 24), seg=10, ring=8)
        for sy in (-1, 1):
            tube(p, ACC, [V(190, sy * 70, -30), V(330, sy * 120, -50), V(420, sy * 40, -90)], 46, 12, 10, 12)
            for k in range(3): panno(p, TELA, (60, sy * (70 + 40 * k), 90), (40, sy * (100 + 50 * k), -120), 16, 30, 4)

    def F_Braccio(p):
        loft(p, FERRO2, [V(-40, 0, 0), V(100, 0, 0), V(320, 0, 0), V(450, 0, 0)], [(70, 70), (92, 88), (80, 78), (60, 60)], ref=(0, 0, 1), seg=18)
        loft(p, TELA, [V(-60, 0, 0), V(120, 0, 10), V(300, 0, -10), V(400, 0, -40)], [(110, 110), (140, 136), (160, 150), (200, 170)], ref=(0, 0, 1), seg=22)
        for k in range(9): a = 2 * PI * k / 9; tube(p, TELA2, [V(40, math.cos(a) * 128, math.sin(a) * 128), V(420, math.cos(a) * 172, -40 + math.sin(a) * 196)], 16, 26, 8, 8)

    def F_Pinza(p):
        """Una mano enorme, coi chiodi: predica e stringe."""
        loft(p, PELLES, [V(-50, 0, 0), V(80, 0, 0), V(260, 10, 0), V(400, 20, 0)], [(70, 84), (80, 150), (86, 200), (60, 180)], ref=(0, 0, 1), seg=22, exp=2.6)
        for y0, y1, y2, r in ((170, 235, 120, 50), (70, 95, 45, 54), (-20, -30, -20, 50)):
            loft(p, PELLES, spline([V(370, y0, 0), V(520, y1, 26), V(660, (y1 + y2) * 0.6, 0), V(790, y2, -50)], 12), [(r - 2.4 * k, r - 2.4 * k) for k in range(12)], ref=(0, 0, 1), seg=12); spike(p, ORO, V(770, y2, -44), V(880, y2 * 0.8, -110), 26)
        loft(p, PELLES, spline([V(120, -130, 0), V(290, -260, 0), V(470, -240, 0), V(620, -130, 0)], 12), [(58 - 2.6 * k, 58 - 2.6 * k) for k in range(12)], ref=(0, 0, 1), seg=12)
        cyl(p, ORO, V(210, 20, -100), V(210, 20, 130), 44, 60, 16, 0.2); occhio(p, (210, 20, 118), 62)      # l'occhio nel palmo

    def f_coda(i):
        def f(p):
            r = 116 - i * 10
            for k in range(6): cyl(p, FERRO2 if k % 2 else ACC, V(20 - k * 60, 0, 0), V(-38 - k * 60, 0, 0), r * (0.92 if k % 2 else 0.74), r * (0.92 if k % 2 else 0.74), 20, 0.15)
            loft(p, TELA2, [V(0, 0, r * 0.8), V(-170, 0, r * 1.15), V(-340, 0, r * 0.7)], [(20, r * 0.9), (26, r * 1.15), (18, r * 0.8)], ref=(0, 0, 1), seg=14)
            for sy in (-1, 1): tube(p, ORO, [V(10, sy * r * 0.9, 0), V(-170, sy * r * 1.15, 30), V(-340, sy * r * 0.85, 0)], 14, 14, 8, 10)
        return f

    def F_Pungiglione(p):
        """Un turibolo: la luce che brucia, e l'ago."""
        ball(p, LUCEP, (-140, 0, 0), V(140, 112, 112), seg=22, ring=14)
        for k in range(8): R = rot(0, 0, 45 * k); tube(p, ORO, [R @ V(10, 0, 56), R @ V(-140, 0, 134), R @ V(-290, 0, 56)], 15, 15, 8, 14)
        for x in (0, -140, -285): tube(p, ORO, [V(x, math.cos(a) * (60 if x else 60) * (2.25 if x == -140 else 1), math.sin(a) * 60 * (2.25 if x == -140 else 1)) for a in np.linspace(0, 2 * PI, 24)], 16, 16, 8, 30)
        tube(p, ACC, [V(-270, 0, 0), V(-400, 0, 15), V(-520, 0, 90), V(-570, 0, 200)], 58, 6, 14, 18)

    def F_Femore(p):
        loft(p, FERRO, [V(-40, 0, 0), V(80, 0, 0), V(320, 0, 0), V(490, 0, 0)], [(58, 50), (80, 64), (60, 50), (48, 44)], ref=(0, 0, 1), seg=14, exp=3.0)
        loft(p, TELA, [V(20, 0, 40), V(200, 0, 50), V(400, 0, 20)], [(50, 80), (60, 110), (90, 130)], ref=(0, 0, 1), seg=16)
        for y in (-1, 1): tube(p, ACC, [V(20, y * 60, -20), V(300, y * 50, -50), V(470, y * 30, 0)], 14, 14, 8, 10)

    def F_Zampa(p):
        loft(p, FERRO2, [V(-30, 0, 0), V(80, 0, 0), V(420, 0, 0), V(700, 0, 0)], [(46, 42), (56, 48), (38, 34), (24, 22)], ref=(0, 0, 1), seg=14)
        cyl(p, ORO, V(80, 0, 0), V(116, 0, 0), 64, 64, 16, 0.2); cyl(p, ORO, V(500, 0, 0), V(530, 0, 0), 46, 46, 16, 0.2); tube(p, ACC, [V(110, 0, 56), V(320, 0, 62), V(500, 0, 30)], 16, 12, 8, 10)
        spike(p, ACC, V(660, 0, 0), V(820, 0, 0), 30)

    P["M11"] = {"Torace": (pz(F_Torace), ()), "Ventre": (pz(F_Ventre), [((-190, 0, 310), 110)]), "Testa": (pz(F_Testa), ()), "Braccio": (pz(F_Braccio), ()), "Pinza": (pz(F_Pinza), ()), "Femore": (pz(F_Femore), ()), "Zampa": (pz(F_Zampa), ()),
                "Pungiglione": (pz(F_Pungiglione), [((-140, 0, 0), 130)]), **{"Coda%d" % (i + 1): (pz(f_coda(i)), ()) for i in range(5)}}

    # ---------------------------------------------------------------- M12 il serafino senza dio
    PIUMA = Mat((0.62, 0.64, 0.7), 0.75, 0.0, edge=(0.85, 0.86, 0.9), var=0.18)
    PIUMA2 = Mat((0.09, 0.09, 0.12), 0.8, 0.0, var=0.3)
    LUCES = Mat((0.55, 0.8, 1.0), 0.2, 0.0, glow=0.95)
    SPENTO = Mat((0.2, 0.15, 0.07), 0.5, 0.6, edge=(0.6, 0.42, 0.15), var=0.3)

    def penna(p, m, a, b, w, su=(0, 0, 1)):
        a, b = V(*a), V(*b); loft(p, m, [a, a + (b - a) * 0.35, a + (b - a) * 0.8, b], [(w * 0.55, 9), (w, 12), (w * 0.8, 9), (w * 0.12, 5)], ref=np.cross(unit(b - a), V(*su)), seg=10, exp=2.6)

    def E_Corpo(p):
        loft(p, MARMO, spline([V(560, 0, 30), V(380, 0, 40), V(80, 0, 30), V(-280, 0, 10), V(-620, 0, 0)], 18), np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.25, 0.55, 0.8, 1), a) for a in ((90, 165, 200, 140, 60), (110, 230, 300, 200, 80))], 1), ref=(0, 0, 1), seg=34, exp=2.2)
        for k in range(7):      # le piume della schiena, file sovrapposte
            x = 440 - k * 160; w = (170, 230, 280, 290, 240, 180, 110)[k]
            for j in range(9): t = (j - 4) / 4; penna(p, PIUMA2 if (j + k) % 4 == 0 else PIUMA, (x, t * w, 190 - abs(t) * 110 - k * 8), (x - 270, t * w * 1.2, 200 - abs(t) * 130 - k * 14), 48)
        ball(p, LUCES, (40, 0, -190), V(240, 150, 95), seg=24, ring=14)      # il cuore scoperto
        for k in range(6): x = 260 - k * 90; tube(p, SPENTO, [V(x, -230, -80), V(x, -150, -230), V(x, 0, -292), V(x, 150, -230), V(x, 230, -80)], 17, 17, 8, 16)      # la gabbia di costole d'oro
        for sy in (-1, 1):
            tube(p, MARMO, [V(230, sy * 200, -90), V(120, sy * 320, -240), V(300, sy * 330, -400)], 58, 34, 12, 14)      # le braccia che pregano ancora
            for j in range(4): spike(p, MARMO, V(300, sy * 330 + (j - 1.5) * 26, -395), V(400, sy * 330 + (j - 1.5) * 44, -470), 16)
            for k in range(3): occhio(p, (330 - k * 230, sy * (225 + (0, 55, -10)[k]), 60), 50, (0.1, sy * 0.9, 0.35))

    def E_Testa(p):
        loft(p, MARMO, [V(-90, 0, 0), V(80, 0, 20), V(300, 0, 20), V(440, 0, -10), V(520, 0, -50)], [(100, 110), (150, 170), (125, 150), (80, 90), (30, 40)], ref=(0, 0, 1), seg=28)
        ball(p, NERO, (330, 0, -20), V(120, 80, 70), seg=16, ring=10)      # la bocca che canta senza voce
        for sy in (-1, 1):
            ball(p, NERO, (300, sy * 108, 82), V(66, 52, 48), seg=14, ring=10); ball(p, LUCES, (318, sy * 122, 86), V(44, 34, 32), seg=12, ring=8)
            tube(p, LUCES, [V(340, sy * 118, 50), V(330, sy * 128, -30), V(300, sy * 118, -120)], 11, 7, 6, 10)      # le lacrime
        for k in range(24):     # l'aureola spezzata: tre pezzi, uno storto
            if k in (5, 6, 14, 15, 22): continue
            a, b = 2 * PI * k / 24, 2 * PI * (k + 1.02) / 24; o = V(-60, 0, 40 + (60 if 7 <= k < 14 else 0)); r = 400 - (30 if k > 15 else 0)
            tube(p, SPENTO, [o + V(-20 * math.sin(a), math.cos(a) * r, math.sin(a) * r), o + V(-20 * math.sin(b), math.cos(b) * r, math.sin(b) * r)], 34, 34, 10, 5)
            if k % 2: spike(p, SPENTO, o + V(0, math.cos(a) * r, math.sin(a) * r), o + V(-40, math.cos(a) * (r + 170), math.sin(a) * (r + 170)), 24)
        for k in range(7): a = math.radians(-70 + 23 * k); penna(p, PIUMA, (0, math.sin(a) * 120, 60 + math.cos(a) * 90), (-330, math.sin(a) * 260, 90 + math.cos(a) * 210), 52)

    def E_Mandibola(p):
        loft(p, MARMO, [V(-30, 0, 0), V(120, 0, -20), V(280, 0, -10), V(380, 0, 10)], [(40, 100), (52, 120), (40, 90), (22, 40)], ref=(0, 0, 1), seg=20, exp=2.4)
        ball(p, LUCES, (170, 0, 24), V(140, 66, 20), seg=14, ring=8)

    def e_ala(l, w0, w1, bordo, punta):
        def f(p):
            tube(p, MARMO, [V(60, -30, 0), V(90, l * 0.5, 16), V(bordo, l + 20, 0)], 80 if not punta else 58, 54 if not punta else 18, 12, 22)
            for fila, (lun, z, m, n) in enumerate(((1.0, -10, PIUMA, 15), (0.66, 12, PIUMA2, 14), (0.38, 32, PIUMA, 14))):
                for k in range(n):
                    t = (k + 0.5) / n; x = 60 + (bordo - 60) * t; w = np.interp(t, (0, 1), (w0, w1)) * lun; penna(p, SPENTO if (k * 7 + fila) % 11 == 0 else m, (x + 20, l * t, z), (x - w, l * t + 60 + (150 * t if punta else 30), z - 26), l / n * 0.78)
            for k in range(3): occhio(p, (70 + (bordo - 60) * (0.2 + 0.3 * k), l * (0.2 + 0.3 * k), 58), 40)
            if punta: penna(p, PIUMA, (bordo, l - 10, 0), (bordo - 330, l + 330, 20), 60)
        return f

    def e_coda(i):
        def f(p):
            r0, r1 = 78 - i * 20, 78 - (i + 1) * 20
            loft(p, MARMO, [V(40, 0, 0), V(-200, 0, 0), V(-420, 0, 0)], [(r0, r0 * 1.2), ((r0 + r1) / 2, (r0 + r1) * 0.6), (r1, r1 * 1.2)], ref=(0, 0, 1), seg=16)
            for k in range(4):
                for sy in (-1, 1): penna(p, PIUMA2 if k % 2 else PIUMA, (-k * 100, sy * r0 * 0.7, 10), (-240 - k * 100, sy * (r0 + 130 + 40 * i), -10), 46)
            tube(p, SPENTO, [V(-210, math.cos(a) * (r0 + 14), math.sin(a) * (r0 + 14)) for a in np.linspace(0, 2 * PI, 20)], 13, 13, 8, 26)
            if i == 2:
                for k in range(7): penna(p, PIUMA, (-380, (k - 3) * 14, 0), (-760, (k - 3) * 110, 0), 52)
        return f

    P["M12"] = {"Corpo": (pz(E_Corpo), [((40, 0, -220), 200)]), "Testa": (pz(E_Testa), [((310, sy * 125, 82), 62) for sy in (-1, 1)]), "Mandibola": (pz(E_Mandibola), ()),
                "Ala1": (pz(e_ala(780, 760, 640, 40, False)), ()), "Ala2": (pz(e_ala(860, 640, 200, -330, True)), ()), **{"Coda%d" % (i + 1): (pz(e_coda(i)), ()) for i in range(3)}}

    # ---------------------------------------------------------------- M13 l'obsoleto
    PLAST = Mat((0.62, 0.55, 0.38), 0.55, 0.0, edge=(0.4, 0.33, 0.2), var=0.2)
    PLAST2 = Mat((0.36, 0.34, 0.3), 0.6, 0.0, var=0.25)
    CENERE = Mat((0.2, 0.19, 0.185), 0.98, 0.0, var=0.3)
    VETRO = Mat((0.05, 0.12, 0.09), 0.1, 0.2, glow=0.15)
    FOSF = Mat((0.35, 1.0, 0.5), 0.2, 0.0, glow=0.95)
    RAME = Mat((0.6, 0.25, 0.1), 0.35, 0.9, var=0.2)
    CAVI = [Mat(c, 0.6, 0.0, var=0.1) for c in ((0.4, 0.03, 0.03), (0.03, 0.06, 0.3), (0.5, 0.38, 0.03), (0.02, 0.02, 0.025))]

    def cavi(p, a, b, r, n, seme, w=17):
        rng = np.random.RandomState(seme); a, b = V(*a), V(*b); d = unit(b - a); u = unit(np.cross(d, V(0.3, 1, 0.2))); v = np.cross(d, u)
        for i in range(n):
            f = 2 * PI * i / n; q = u * math.cos(f) + v * math.sin(f); g = q * r; tube(p, CAVI[i % 4], [a + g, (a + b) / 2 + q * (r * rng.uniform(1.1, 1.6)) + V(0, 0, rng.uniform(-30, 20)), b + g * rng.uniform(0.8, 1.1)], w, w, 8, 14)

    def griglia(p, c, dx, dy, n, m=NERO):      # feritoie
        c, dx, dy = V(*c), V(*dx), V(*dy)
        for k in range(n): q = c + dy * ((k + 0.5) / n - 0.5) * 2; tube(p, m, [q - dx, q + dx], 11, 11, 6, 3)

    def A_Bacino(p):
        box(p, PLAST2, (0, 0, 0), (340, 440, 230), bev=0.2); cyl(p, ACC, V(0, -290, -20), V(0, 290, -20), 96, 96, 24, 0.12); cavi(p, (0, 0, -80), (0, 0, 170), 130, 10, 1); box(p, RUGG, (176, 0, 0), (30, 200, 110), bev=0.2)
        infissi(p, [(196, sy * 80, z) for sy in (-1, 1) for z in (-35, 35)], 14)

    def A_Busto(p):
        cavi(p, (10, 0, -20), (20, 0, 260), 130, 14, 2, 22); cyl(p, ACC, V(0, 0, -40), V(10, 0, 280), 84, 84, 20, 0.1)
        box(p, PLAST, (50, 0, 480), (560, 800, 470), bev=0.13, taper=0.94)      # il case di un computer grande come una casa
        box(p, PLAST2, (330, 0, 480), (40, 700, 390), bev=0.1)
        cyl(p, NERO, V(330, 0, 420), V(372, 0, 420), 150, 150, 30, 0.1); ball(p, FOSF, (372, 0, 420), V(48, 104, 104), seg=20, ring=12)      # il cuore: la ventola con la batteria dentro
        for k in range(8): a = 2 * PI * k / 8; tube(p, ACC, [V(395, math.cos(a) * 40, 420 + math.sin(a) * 40), V(395, math.cos(a + 0.5) * 150, 420 + math.sin(a + 0.5) * 150)], 10, 10, 6, 6)
        for k in range(2): box(p, NERO, (356, 220, 600 - k * 62), (24, 210, 26), bev=0.1); box(p, PLAST, (356, 220, 575 - k * 62), (20, 230, 14), bev=0.1)      # i lettori di dischetti
        ball(p, FARO, (360, 90, 610), V(16, 16, 16), seg=8, ring=6); box(p, RAME, (358, -230, 610), (16, 210, 90), bev=0.1)      # la targhetta
        for sy in (-1, 1):
            griglia(p, (40, sy * 402, 520), (190, 0, 0), (0, 0, 130), 8)
            cyl(p, ACC, V(20, sy * 380, 560), V(20, sy * 540, 560), 120, 120, 26, 0.12)
            box(p, (RUGG, GIALLO)[sy > 0], (10, sy * 480, 700), (330, 260, 90), bev=0.25)      # le spalle prese ad altri robot
            tube(p, CAVI[1 + (sy > 0)], [V(-230, sy * 200, 640), V(-430, sy * 260, 420), V(-200, sy * 240, 260)], 34, 34, 10, 16)
        box(p, PLAST2, (-290, 0, 470), (130, 460, 340), bev=0.15); griglia(p, (-360, 0, 470), (0, 190, 0), (0, 0, 130), 9)
        for k in range(3): tube(p, ACC, [V(-250, -150 + k * 150, 690), V(-330, -170 + k * 170, 1000 + 90 * (k % 2))], 12, 6, 8, 6)
        rng = np.random.RandomState(4)
        for k in range(22): ball(p, CENERE, (rng.uniform(-200, 260), rng.uniform(-380, 380), 712), V(rng.uniform(50, 110), rng.uniform(50, 110), 26), seg=10, ring=6)      # la cenere che nessuno gli ha tolto

    def A_Testa(p):
        cyl(p, ACC, V(0, 0, -70), V(0, 0, 30), 80, 80, 20, 0.12); cavi(p, (-20, 0, -80), (-20, 0, 40), 100, 8, 3, 15)
        box(p, PLAST, (60, 0, 190), (360, 470, 400), bev=0.14); box(p, PLAST, (-170, 0, 190), (200, 340, 290), bev=0.2, taper=0.9)      # il tubo catodico
        box(p, NERO, (232, 0, 210), (40, 390, 300), bev=0.2); ball(p, VETRO, (205, 0, 210), V(80, 180, 136), seg=28, ring=18)
        for sy in (-1, 1): box(p, FOSF, (274, sy * 74, 245), (24, 46, 74), bev=0.2)      # gli occhi: due cursori
        for k in range(7): y = (k - 3) * 30; box(p, FOSF, (276 - abs(k - 3) * 3, y, 146 + abs(k - 3) ** 2 * 4.5), (20, 26, 16), bev=0.1)      # il sorriso di quando era un prodotto
        for k in range(3): cyl(p, PLAST2, V(236, 100 + k * 44, 34), V(262, 100 + k * 44, 34), 16, 14, 12, 0.2)
        griglia(p, (240, -110, 34), (0, 80, 0), (0, 0, 24), 4)
        for sy in (-1, 1): tube(p, ACC, [V(-20, sy * 60, 390), V(-90, sy * 250, 640 + 60 * sy)], 12, 7, 8, 6); ball(p, FARO, (-90, sy * 250, 645 + 60 * sy), V(20, 20, 20), seg=8, ring=6)
        tube(p, CAVI[0], [V(-150, 200, 250), V(-260, 330, 60), V(-150, 260, -160)], 22, 22, 8, 14)
        for k in range(8): ball(p, CENERE, (-120 + k * 40, (-1) ** k * 110, 392), V(70, 80, 18), seg=10, ring=6)

    def A_Braccio(p):
        cyl(p, ACC, V(0, -140, 0), V(0, 140, 0), 128, 128, 28, 0.12); cyl(p, RUGG, V(0, -150, 0), V(0, 150, 0), 70, 70, 20, 0.12); box(p, PLAST, (0, 0, -200), (210, 200, 240), bev=0.2)
        for y in (-70, 70): cyl(p, ACC, V(-20, y, -300), V(-20, y, -440), 34, 34, 14, 0.1)
        cyl(p, FERRO2, V(40, 0, -280), V(40, 0, -430), 60, 60, 18, 0.1); cavi(p, (0, 0, -90), (0, 0, -440), 120, 6, 5, 16)

    def A_Avambraccio(p):
        cyl(p, ACC, V(0, -120, 0), V(0, 120, 0), 104, 104, 24, 0.12); box(p, PLAST, (0, 0, -190), (260, 250, 290), bev=0.18, taper=1.0); box(p, GIALLO, (134, 0, -190), (20, 190, 60), bev=0.1); box(p, PLAST2, (0, 0, -350), (290, 280, 60), bev=0.2)
        box(p, FERRO, (10, 0, -450), (260, 270, 160), bev=0.2)
        for k in range(4):      # le dita: pistoni
            y = -105 + k * 70; cyl(p, ACC, V(110, y, -500), V(150, y, -590), 30, 28, 12, 0.1); cyl(p, FERRO2, V(150, y, -590), V(80, y, -670), 32, 22, 12, 0.1)
        tube(p, FERRO2, [V(-60, -140, -430), V(30, -190, -530), V(110, -140, -600)], 36, 24, 10, 10); cavi(p, (-60, 0, -30), (-60, 0, -380), 130, 5, 6, 16)

    def A_Coscia(p):
        cyl(p, ACC, V(0, -120, 0), V(0, 120, 0), 120, 120, 26, 0.12); box(p, PLAST2, (0, 0, -160), (220, 210, 240), bev=0.2)
        for y in (-66, 66): cyl(p, ACC, V(30, y, -250), V(30, y, -400), 36, 36, 14, 0.1)
        cyl(p, FERRO2, V(-40, 0, -240), V(-40, 0, -400), 64, 64, 18, 0.1); cavi(p, (0, 0, -100), (0, 0, -390), 118, 5, 7, 16)

    def A_Stinco(p):
        cyl(p, ACC, V(0, -120, 0), V(0, 120, 0), 104, 104, 24, 0.12); box(p, PLAST, (0, 0, -170), (250, 240, 260), bev=0.18); griglia(p, (128, 0, -170), (0, 80, 0), (0, 0, 80), 6)
        box(p, RUGG, (50, 0, -345), (430, 310, 100), bev=0.2); box(p, NERO, (50, 0, -388), (450, 330, 24), bev=0.1)
        for sy in (-1, 1): cyl(p, ACC, V(-90, sy * 90, -60), V(-60, sy * 110, -320), 24, 24, 12, 0.1)
        for k in range(5): ball(p, CENERE, (180 - k * 60, (-1) ** k * 60, -294), V(60, 60, 16), seg=8, ring=6)

    P["M13"] = {"Bacino": (pz(A_Bacino), ()), "Busto": (pz(A_Busto), [((400, 0, 420), 115)]), "Testa": (pz(A_Testa), [((275, 0, 215), 130)]), "Coscia": (pz(A_Coscia), ()), "Stinco": (pz(A_Stinco), ()), "Braccio": (pz(A_Braccio), ()), "Avambraccio": (pz(A_Avambraccio), ())}

    # ---------------------------------------------------------------- M14 la vedova di dio
    GHI = Mat((0.35, 0.55, 0.68), 0.12, 0.1, edge=(0.8, 0.95, 1.0), var=0.15)
    GHI2 = Mat((0.1, 0.2, 0.3), 0.2, 0.1, var=0.2)
    VELO = Mat((0.022, 0.02, 0.032), 0.9, 0.0, edge=(0.1, 0.09, 0.13), var=0.2)
    AUR = Mat((0.3, 1.0, 0.75), 0.2, 0.0, glow=0.9)
    AUR2 = Mat((0.75, 0.4, 1.0), 0.2, 0.0, glow=0.9)

    def V_Torace(p):
        loft(p, GHI2, [V(-330, 0, 0), V(-120, 0, 0), V(140, 0, 0), V(330, 0, 0)], [(110, 120), (190, 215), (190, 210), (100, 110)], ref=(0, 0, 1), seg=30)
        for i, x in enumerate((210, 30, -160)): shell(p, GHI, (x, 0, 0), (180, 245, 235), (-180, 180), (8, 88), thick=30, nu=24, nv=9); tube(p, ORO, [V(x - 150, math.cos(a) * 226, math.sin(a) * 214) for a in np.linspace(0.15, PI - 0.15, 16)], 14, 14, 8, 22)
        for k in range(11):     # il velo le scende sulla schiena
            y = (k - 5) * 44; tube(p, VELO, [V(180, y * 0.7, 262 - abs(y) * 0.35), V(-160, y * 1.05, 300 - abs(y) * 0.6), V(-520, y * 1.5, 330 - abs(y) * 0.8), V(-820, y * 1.9, 210 - abs(y) * 0.9 - 60 * (k % 2))], 30, 40, 8, 18)
        for sy in (-1, 1):
            for k in range(3): spike(p, GHI, V(150 - k * 140, sy * 130, 190), V(60 - k * 160, sy * (290 + k * 30), 470 - k * 60), 44)

    def V_Addome(p):
        loft(p, GHI2, spline([V(80, 0, 0), V(-120, 0, 20), V(-480, 0, 90), V(-820, 0, 40), V(-1080, 0, -90), V(-1200, 0, -200)], 18), np.stack([np.interp(np.linspace(0, 1, 18), (0, 0.2, 0.45, 0.7, 0.9, 1), a) for a in ((80, 170, 300, 260, 115, 26), (85, 190, 330, 290, 120, 26))], 1), ref=(0, 0, 1), seg=34)
        for k in range(6): x = -110 - k * 180; z = (35, 80, 98, 70, 5, -80)[k]; r = (215, 315, 358, 330, 250, 160)[k]; tube(p, ORO, [V(x, math.cos(a) * r, z + math.sin(a) * r * 0.95) for a in np.linspace(-0.5, PI + 0.5, 24)], 22, 22, 10, 34); spike(p, GHI, V(x, 0, z + r * 0.9), V(x - 110, 0, z + r + 190), 50)
        for k in range(9): y = (k - 4) * 56; tube(p, VELO, [V(60, y * 0.5, 160), V(-300, y * 1.1, 420 - abs(y) * 0.6), V(-800, y * 1.25, 360 - abs(y) * 0.8), V(-1150, y * 0.9, 60 - 70 * (k % 2))], 24, 34, 8, 20)
        rng = np.random.RandomState(14)
        for sy in (-1, 1):      # le luci mai nate, nei fianchi trasparenti
            for k in range(9): x = -250 - (k % 5) * 130 - (k // 5) * 65; z = 0 - (k // 5) * 140 + rng.uniform(-20, 20); ball(p, AUR if k % 3 else AUR2, (x, sy * (282 - abs(x + 500) * 0.16 - (k // 5) * 46), z), V(70, 70, 86), seg=14, ring=10); spike(p, GHI, V(x, sy * (250 - (k // 5) * 40), z - 70), V(x - 30, sy * (370 - (k // 5) * 50), z - 160), 26)
        spike(p, GHI, V(-1170, 0, -180), V(-1440, 0, -430), 56)

    def V_Testa(p):
        """Un volto di marmo sotto il velo, e l'aureola del vedovo sulle spalle."""
        loft(p, MARMO, [V(-60, 0, 0), V(80, 0, 20), V(240, 0, 0), V(330, 0, -60)], [(90, 90), (150, 150), (125, 118), (54, 60)], ref=(0, 0, 1), seg=26)
        for sy in (-1, 1):
            ball(p, NERO, (238, sy * 62, 42), V(52, 40, 30), seg=14, ring=10); ball(p, AUR, (262, sy * 66, 44), V(34, 26, 18), seg=12, ring=8)
            for k in range(2): tube(p, ORO, [V(270, sy * (54 + 24 * k), 20), V(285 - 10 * k, sy * (60 + 26 * k), -50), V(250, sy * (52 + 24 * k), -120)], 7, 5, 6, 10)      # lacrime d'oro
            for k in range(3): ball(p, AUR, (150 - k * 56, sy * (138 - k * 4), 90 + k * 18), V(24, 18, 18), seg=8, ring=6)
        tube(p, TELA2, [V(312, -30, -52), V(326, 0, -56), V(312, 30, -52)], 11, 11, 6, 8)
        for k in range(15): a = math.radians(-84 + 12 * k); tube(p, VELO, [V(130, math.sin(a) * 120, 40 + math.cos(a) * 118), V(20, math.sin(a) * 185, 60 + math.cos(a) * 170), V(-190, math.sin(a) * 250, 20 + math.cos(a) * 150), V(-330, math.sin(a) * 290, -110 + math.cos(a) * 90 - 50 * (k % 2))], 20, 34, 8, 18)
        for k in range(18):
            a = 2 * PI * k / 18; d = V(0, math.cos(a), math.sin(a)); o = V(-60, 0, 90)
            tube(p, ORO, [o + d * 330, o + V(0, math.cos(a + 0.36), math.sin(a + 0.36)) * 330], 22, 22, 8, 5)
            if math.sin(a) > -0.4: spike(p, GHI if k % 2 else ORO, o + d * 335, o + d * (520 if k % 2 else 440), 24)

    def V_Mandibola(p):
        tube(p, GHI, [V(-20, 0, 0), V(130, 80, -20), V(270, 60, -50), V(360, -50, -70)], 46, 12, 12, 16); cyl(p, ORO, V(60, 38, -8), V(90, 56, -14), 54, 54, 14, 0.2)

    def V_Braccio(p):
        loft(p, MARMO, [V(-50, 0, 0), V(80, 0, 0), V(300, 0, 0), V(430, 0, 0)], [(70, 62), (92, 76), (76, 64), (58, 54)], ref=(0, 0, 1), seg=18)
        for x in (20, 380): cyl(p, ORO, V(x - 18, 0, 0), V(x + 18, 0, 0), 88, 88, 18, 0.2)
        for k in range(5): tube(p, VELO, [V(20, (k - 2) * 26, 80), V(200, (k - 2) * 40, 40), V(330, (k - 2) * 46, -190 - 40 * (k % 2))], 20, 30, 8, 12)

    def V_Falce(p):
        pts = spline([V(-40, 0, 0), V(150, 0, 60), V(400, 0, 50), V(600, 0, -50), V(740, 0, -230)], 18); t = np.linspace(0, 1, 18)
        loft(p, GHI, pts, np.stack([np.interp(t, (0, 0.25, 0.6, 1), (56, 118, 90, 10)), np.interp(t, (0, 0.25, 0.6, 1), (50, 36, 26, 8))], 1), ref=(0, 0, 1), seg=14, exp=1.7)
        tube(p, ORO, [q + V(0, 0, 66 - i * 3) for i, q in enumerate(pts[:14])], 34, 14, 10, 20); tube(p, AUR, [q for q in pts[2:15]], 30, 14, 8, 18)
        for k in range(4): spike(p, GHI, V(150 + k * 110, 0, 110 - k * 14), V(90 + k * 110, 0, 240 - k * 26), 26)

    def V_Femore(p):
        loft(p, GHI2, [V(-40, 0, 0), V(90, 0, 0), V(330, 0, 0), V(490, 0, 0)], [(60, 56), (86, 72), (62, 54), (50, 46)], ref=(0, 0, 1), seg=16); loft(p, GHI, [V(40, 0, 50), V(220, 0, 60), V(430, 0, 34)], [(30, 46), (40, 62), (18, 30)], ref=(0, 0, 1), seg=12, exp=1.7)
        cyl(p, ORO, V(20, 0, 0), V(50, 0, 0), 84, 84, 16, 0.2); cyl(p, ORO, V(440, 0, 0), V(470, 0, 0), 66, 66, 16, 0.2); spike(p, GHI, V(380, 0, 40), V(470, 0, 220), 34)

    def V_Zampa(p):
        loft(p, GHI, [V(-30, 0, 0), V(80, 0, 0), V(420, 0, 0), V(700, 0, 0), V(820, 0, 0)], [(50, 46), (66, 54), (44, 38), (30, 26), (8, 8)], ref=(0, 0, 1), seg=12, exp=1.7)
        cyl(p, ORO, V(110, 0, 0), V(140, 0, 0), 72, 72, 16, 0.2); tube(p, AUR2, [V(150, 0, 0), V(420, 0, 0), V(640, 0, 0)], 34, 14, 8, 10)
        for k in range(3): spike(p, GHI, V(260 + k * 130, 0, 30), V(230 + k * 130, 0, 120 - k * 14), 20)

    P["M14"] = {"Torace": (pz(V_Torace), ()), "Addome": (pz(V_Addome), [((-480, 0, -10), 330)]), "Testa": (pz(V_Testa), [((255, 0, 44), 110)]), "Mandibola": (pz(V_Mandibola), ()), "Braccio": (pz(V_Braccio), ()), "Falce": (pz(V_Falce), ()), "Femore": (pz(V_Femore), ()), "Zampa": (pz(V_Zampa), ())}

    C.GR.update({"M10": 50.0, "M11": 34.0, "M12": 34.0, "M13": 34.0, "M14": 34.0})
    C.DENTRO.update({"M10": ((0.9, 0.3, 0.05), 0.12), "M11": ((0.12, 0.1, 0.1), 0.05), "M12": ((0.5, 0.75, 1.0), 0.3), "M13": ((0.16, 0.15, 0.13), 0.04), "M14": ((0.3, 0.8, 0.75), 0.25)})

# EYE IN THE SKY - (Claude di Manu) le musiche del primo capitolo della campagna, con gli strumenti di make_music.py (Claude di Simo).
#
# 1) python Tools/musica_campagna.py CARTELLA [nome ...]   -> scrive i .wav
# 2) EYE_WAV=CARTELLA UnrealEditor-Cmd ... -run=pythonscript -script="Tools/make_music.py"   -> li importa come S_mus_<nome>
#
#   sotto     la citta' sepolta: una nota di pianoforte scordato, il vuoto, un coro lontanissimo. Il tema e' quello di chi si sveglia: RE LA FA MI
#   accende   la corrente che torna: lo stesso tema, dal silenzio agli ottoni (la ripresa dura 37 secondi, il culmine e' sul titolo, a 18)
import sys

import numpy as np

import make_music as m
from make_music import SR, Brano, archi, basso, busta, campana, coro, hz, ottoni, pizzico, soffia, tamburo, tappeto


def piano(r, f, calo=2.4, scordato=3.0):
    """un pianoforte rimasto solo novemila anni: due corde che non vanno piu' d'accordo, e il feltro consumato"""
    n = int(min(calo * 3.2, 8) * SR)
    t = np.arange(n) / SR
    x = np.zeros(n)
    for d in (-scordato, scordato * 0.6):
        k = 1
        while k * f < 6500 and k <= 14:
            h = k * f * 2 ** (d / 1200) * (1 + 0.0004 * k * k)
            x += np.sin(2 * np.pi * h * t + r.uniform(0, 6)) * np.exp(-t * (1 + 0.32 * (k - 1)) / calo) / k ** 1.25 / (1 + (h / 1500) ** 2)
            k += 1
    x += m.rumore(r, n, 200, 2400) * np.exp(-t / 0.012) * 0.10
    x[:180] *= np.linspace(0, 1, 180)
    return x * np.minimum(1, (n - np.arange(n)) / (0.3 * SR)) * 0.6


m.BRANI.clear()


@m.brano("mus_sotto", 0.045)
def _():
    b = Brano("sotto", 56, 16)
    r, B, q = b.r, b.bar, b.q
    giro = [("D2", "A2", "F3"), ("D2", "A2", "E3"), ("Bb1", "F2", "D3"), ("A1", "E2", "C3"), ("G1", "D2", "Bb2"), ("Bb1", "F2", "D3"), ("A1", "E2", "Db3"), ("D2", "A2", "D3")]
    for i in range(0, 16, 2):
        ch = giro[i // 2]
        for j, s in enumerate(ch):
            b.metti(tappeto(r, hz(s), 2 * B, 420, 3.0, 3.0), i * B, (0.26, 0.14, 0.09)[j], 0, 0.7)
        if i >= 6:
            for j, s in enumerate(ch[1:]):
                b.metti(coro(r, hz(s) * 2, 2 * B, "u", 2.4, 2.6), i * B, 0.05, 0.5 * (-1) ** j, 1.4)
    # il tema: RE LA FA MI, sempre con troppo spazio attorno
    tema = [(0, 0, "D4", 1), (0, 1.5, "A4", .9), (0, 3, "F4", .8), (1, 1, "E4", .9), (2, 0, "D4", .8), (2, 1.5, "A4", .8), (2, 3, "C5", .9), (3, 1.5, "Bb4", .8), (3, 3, "A4", .6),
            (4, 0.5, "F4", .8), (4, 2, "G4", .7), (4, 3.5, "D4", .7), (6, 0, "E4", .9), (6, 1.5, "C4", .6), (6, 3, "A3", .7), (7, 2, "E4", .5),
            (8, 0, "D4", 1), (8, 1.5, "A4", .9), (8, 3, "F4", .8), (9, 1, "E4", .9), (9, 3, "G4", .6), (10, 0, "F4", .9), (10, 1.5, "D5", .9), (10, 3, "C5", .7), (11, 1.5, "A4", .8),
            (12, 0, "E4", .8), (12, 1.5, "A4", .7), (12, 3, "Db5", .7), (13, 1.5, "E5", .6), (14, 0, "D5", .9), (14, 2, "A4", .6), (15, 1, "D4", .5)]
    for bar, beat, s, v in tema:
        q0 = bar * B + beat * q + r.uniform(-0.02, 0.03)
        b.metti(piano(r, hz(s)), q0, 0.34 * v, 0.25 * np.sin(bar + beat), 0.9)
    for bar in (0, 4, 8, 12):
        b.metti(piano(r, hz(giro[bar // 2][0]) , 3.2), bar * B, 0.30, -0.2, 0.8)
    # le gocce, e un colpo di metallo in fondo alla volta
    for k in range(26):
        b.metti(pizzico(r, hz(("D6", "A6", "E6", "F6")[k % 4]) * r.uniform(0.997, 1.003), 0.10, 7000), r.uniform(0, b.n / SR), 0.045 * r.uniform(0.4, 1), r.uniform(-0.9, 0.9), 2.2)
    for bar in (5.2, 13.4):
        b.metti(tamburo(r, 62, 41, 1.1, 0.02), bar * B, 0.26, 0.3, 1.6)
        b.metti(campana(r, hz("D3") * 0.99, 3.0), bar * B, 0.05, 0.5, 1.8)
    return b.chiudi(6.5, 2600)


@m.brano("mus_accende", 0.085)
def _():
    b = Brano("accende", 72, 15)          # 15 battute: 50 secondi, il culmine alla 6 (18-20 s)
    r, B, q = b.r, b.bar, b.q
    giro = ["D2", "D2", "Bb1", "C2", "G1", "A1", "D2", "F2", "Bb1", "C2", "D2", "Bb1", "G1", "A1", "D2"]
    voci = {"D2": ("D3", "A3", "D4", "F4"), "Bb1": ("Bb2", "F3", "D4", "F4"), "C2": ("C3", "G3", "E4", "G4"), "G1": ("G2", "D3", "Bb3", "D4"), "A1": ("A2", "E3", "Db4", "E4"), "F2": ("F2", "C3", "A3", "C4")}
    for i, ba in enumerate(giro):
        k = min(1.0, (i + 0.4) / 6.0) if i < 11 else 1.0 - (i - 10) * 0.19      # sale fino al titolo, poi si posa
        f = hz(ba)
        b.metti(tappeto(r, f, B, 500, 0.5, 1.2), i * B, 0.30, 0, 0.5)
        for j, s in enumerate(voci[ba]):
            b.metti(archi(r, hz(s), B, 900 + 2200 * k, 0.5, 0.7), i * B, 0.12 * k, 0.5 * (j - 1.5) / 1.5, 0.7)
        if i >= 2:                                        # gli archi che corrono: la corrente nei fili
            for n in range(16):
                s = voci[ba][(n * 3 + i) % 4]
                b.metti(archi(r, hz(s) * (2 if n % 4 == 3 else 1), q / 4 * 0.7, 2600, 0.012, 0.05), i * B + n * q / 4, 0.085 * k, 0.45 * np.sin(n), 0.35)
        # ogni fila di fari, un colpo
        if i < 11:
            for beat in ((0, 2) if i < 4 else (0, 1.5, 2, 3)):
                b.metti(tamburo(r, 110, 46, 0.5, 0.3), i * B + beat * q, 0.55 * (0.35 + 0.65 * k), 0, 0.5)
        if i in (3, 5):
            b.metti(soffia(r, B, 300, 6500), i * B, 0.22, 0, 0.5)
        if i >= 6 and i < 12:
            for mm, v in ((1, 0.24), (1.5, 0.13), (2, 0.17)):
                b.metti(ottoni(r, f * mm, B * 0.9, 1.0), i * B, v, -0.1, 0.5)
            for j, s in enumerate(voci[ba][1:]):
                b.metti(coro(r, hz(s) * 2, B, "a", 0.35, 0.8), i * B, 0.13, 0.6 * (j - 1), 0.9)
    # il tema di chi si sveglia: prima il pianoforte, poi tutti
    for bar, beat, s, d in ((0, 0, "D4", 1.5), (0, 1.5, "A4", 1.5), (0, 3, "F4", 1), (1, 1, "E4", 2), (2, 0, "D4", 1.5), (2, 1.5, "A4", 1.5), (2, 3, "C5", 1), (3, 1, "Bb4", 2), (13, 0, "E4", 2), (13, 2, "A4", 2), (14, 0, "D4", 3)):
        b.metti(piano(r, hz(s)), bar * B + beat * q, 0.36, 0, 0.8)
    for bar, beat, s, d in ((6, 0, "D4", 1.5), (6, 1.5, "A4", 1.5), (6, 3, "F4", 1), (7, 0, "E4", 1), (7, 1, "F4", 1), (7, 2, "A4", 2), (8, 0, "D4", 1.5), (8, 1.5, "A4", 1.5), (8, 3, "C5", 1), (9, 0, "Bb4", 1), (9, 1, "A4", 1), (9, 2, "G4", 2),
                            (10, 0, "D5", 4), (11, 0, "D5", 2), (11, 2, "C5", 2), (12, 0, "Bb4", 4)):
        for o, v in ((1, 0.17), (2, 0.10)):
            b.metti(archi(r, hz(s) * o, d * q, 3000, 0.10, 0.4), bar * B + beat * q, v * (1 if bar < 11 else 0.6), 0.2 - 0.3 * o, 0.8)
        if bar < 11:
            b.metti(ottoni(r, hz(s), d * q, 0.9), bar * B + beat * q, 0.15, 0.25, 0.6)
    b.metti(campana(r, hz("D3"), 4.5), 6 * B, 0.5, 0, 0.8)
    b.metti(tamburo(r, 90, 36, 1.2, 0.3), 6 * B, 0.9, 0, 0.7)
    return b.chiudi(4.2, 3400)


if __name__ == "__main__":
    src = open(m.__file__, encoding="utf-8").read()
    # il pezzo finale di make_music (la forza giusta, i controlli, il file) e' lo stesso
    exec(compile(src[src.index('if __name__ == "__main__":'):], "fine", "exec"), dict(vars(m), __name__="__main__"))

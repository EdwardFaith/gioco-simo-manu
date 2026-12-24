# EYE IN THE SKY - (Claude di Simo) la musica del gioco, composta e sintetizzata da zero (nessun file scaricato).
#
# Come make_sounds.py:
# 1) python Tools/make_music.py CARTELLA [nome ...]   -> scrive i .wav (serve solo numpy; va bene il python di Blender)
# 2) (editor chiuso) EYE_WAV=CARTELLA UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript
#        -script="Tools/make_music.py" -unattended -nop4   -> li importa in /Game/Audio come S_mus_<nome>
#
# Ogni brano e' un giro che si chiude senza scatti: note, code ed eco che escono dalla fine rientrano dall'inizio.
# Tutto gira attorno al RE: i passaggi da un brano all'altro (Terra/EyeMusic) non stonano.
#   calma_0/1/2    i pianeti, per fazione: Seguaci (macchine e cenere), Fedeli (coro e organo), Fnord (legni e insetti, in 7/8)
#   lotta_0/1/2    la battaglia, per fazione
#   spazio         il volo: largo, col tema del veliero
#   luna           quasi niente: campane e vuoto
#   colosso        i pericoli enormi: colossi, lune che cadono
import os
import sys

if os.environ.get("EYE_WAV"):
    import unreal
    folder = os.environ["EYE_WAV"]
    for f in sorted(os.listdir(folder)):
        if not (f.startswith("mus_") and f.endswith(".wav")):
            continue
        nm = "S_" + f[:-4]
        t = unreal.AssetImportTask()
        for k, v in (("filename", os.path.join(folder, f)), ("destination_path", "/Game/Audio"), ("destination_name", nm),
                     ("automated", True), ("replace_existing", True), ("save", False)):
            t.set_editor_property(k, v)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        s = unreal.EditorAssetLibrary.load_asset("/Game/Audio/" + nm)
        s.set_editor_property("looping", True)
        unreal.EditorAssetLibrary.save_asset("/Game/Audio/" + nm, False)
        unreal.log_warning("MUSICA importata: " + nm)
    sys.exit(0)

import wave
import zlib

import numpy as np

SR = 44100
NOTE = {"C": 0, "Db": 1, "D": 2, "Eb": 3, "E": 4, "F": 5, "Gb": 6, "G": 7, "Ab": 8, "A": 9, "Bb": 10, "B": 11}


def hz(s):
    """D3 -> 146.8"""
    return 440.0 * 2 ** ((NOTE[s[:-1]] + 12 * (int(s[-1]) + 1) - 69) / 12)


class Brano:
    def __init__(self, nome, bpm, battute, quarti=4.0):
        self.r = np.random.default_rng(zlib.crc32(nome.encode()))
        self.q = 60.0 / bpm              # quanto dura un quarto
        self.bar = quarti * self.q
        self.n = int(round(battute * self.bar * SR))
        self.asciutto = np.zeros((2, self.n))
        self.bagnato = np.zeros((2, self.n))

    def metti(self, y, quando, vol=1.0, pan=0.0, eco=0.3):
        """mette un suono (mono o stereo) al secondo 'quando'; quello che esce dalla fine rientra dall'inizio"""
        y = np.atleast_2d(y)
        if y.shape[0] == 1:
            a = (pan + 1) * np.pi / 4
            y = np.vstack([y[0] * np.cos(a), y[0] * np.sin(a)]) * 1.2
        i = int(round(quando * SR)) % self.n
        p = 0
        while p < y.shape[1]:
            m = min(self.n - i, y.shape[1] - p)
            self.asciutto[:, i:i + m] += y[:, p:p + m] * vol
            self.bagnato[:, i:i + m] += y[:, p:p + m] * vol * eco
            p += m
            i = 0

    def chiudi(self, coda=2.6, scuro=2600.0):
        """l'eco di una sala grande, in tondo; poi la forza giusta"""
        k = min(self.n, int(coda * 1.6 * SR))
        t = np.arange(k) / SR
        f = np.fft.rfftfreq(self.n, 1 / SR)
        out = np.zeros((2, self.n))
        for c in range(2):
            ir = np.zeros(self.n)
            ir[:k] = self.r.standard_normal(k) * np.exp(-t * 6.9 / coda) * np.minimum(1, t / 0.02)
            ir /= np.sqrt((ir ** 2).sum())
            tono = np.maximum(0.3, 1 / np.sqrt(1 + (190 / np.maximum(f, 1)) ** 2)) * (1 + 1.6 * f ** 2 / (f ** 2 + 2000.0 ** 2))   # meno bassi che impastano, piu' aria
            H = np.fft.rfft(ir) / (1 + (f / scuro) ** 2) * (f > 140)
            w = np.fft.irfft(np.fft.rfft(self.bagnato[c]) * H, self.n)
            x = self.asciutto[c] + w
            out[c] = np.fft.irfft(np.fft.rfft(x) * tono * (1 / np.sqrt(1 + (38 / np.maximum(f, 0.5)) ** 6)) / (1 + (f / 13000) ** 4), self.n)
        return out


# ---------------------------------------------------------------- gli strumenti
def armoniche(f, dur, amp, voci=1, largo=0.0, r=None, vib=0.0):
    """una nota come somma di armoniche; amp(k, frequenza) -> volume; stereo se piu' voci"""
    n = int(dur * SR)
    t = np.arange(n) / SR
    out = np.zeros((2, n))
    for v in range(voci):
        d = (v - (voci - 1) / 2) / max(1, (voci - 1) / 2) if voci > 1 else 0.0
        ph0 = r.uniform(0, 2 * np.pi)
        fr = f * 2 ** (d * largo / 1200)
        ph = 2 * np.pi * fr * t + ph0
        if vib > 0:
            ph += vib * f / 100 * np.sin(2 * np.pi * r.uniform(4.6, 5.6) * t + r.uniform(0, 6)) * np.minimum(1, t / 1.0)
        x = np.zeros(n)
        k = 1
        while k * fr < 9000 and k <= 24:
            a = amp(k, k * fr)
            if a > 0.0015:
                x += a * np.sin(k * ph + k * k * 0.7)
            k += 1
        p = (d * 0.8 + 1) * np.pi / 4
        out[0] += x * np.cos(p)
        out[1] += x * np.sin(p)
    return out / voci ** 0.5


def busta(n, su, giu, fermo=1.0):
    """sale in su secondi, tiene, scende negli ultimi giu secondi"""
    a, b = max(1, int(su * SR)), max(1, int(giu * SR))
    e = np.ones(n) * fermo
    a, b = min(a, n), min(b, n)
    e[:a] *= np.sin(np.linspace(0, np.pi / 2, a)) ** 2
    e[-b:] *= np.cos(np.linspace(0, np.pi / 2, b)) ** 2
    return e


def tappeto(r, f, dur, luce=900.0, su=1.4, giu=1.8):
    x = armoniche(f, dur + giu, lambda k, h: 1 / k / (1 + (h / luce) ** 2), 3, 9, r)
    n = x.shape[1]
    t = np.arange(n) / SR
    return x * busta(n, su, giu) * (0.88 + 0.12 * np.sin(2 * np.pi * 0.21 * t + r.uniform(0, 6)))


def coro(r, f, dur, vocale="a", su=0.9, giu=1.4):
    F = {"a": ((750, 110, 1.0), (1180, 130, 0.55), (2700, 220, 0.2)), "o": ((430, 90, 1.0), (820, 110, 0.5), (2600, 220, 0.08)),
         "u": ((330, 80, 1.0), (680, 100, 0.25), (2400, 200, 0.04))}[vocale]

    def amp(k, h):
        return (0.05 + sum(v * np.exp(-0.5 * ((h - c) / (b * 1.6)) ** 2) for c, b, v in F)) / k ** 0.35
    x = armoniche(f, dur + giu, amp, 5, 17, r, 0.55)
    n = x.shape[1]
    return x * busta(n, su, giu) * 0.8


def organo(r, f, dur):
    x = armoniche(f, dur + 0.5, lambda k, h: {1: 1, 2: 0.6, 3: 0.32, 4: 0.3, 6: 0.14, 8: 0.12}.get(k, 0.0), 2, 4, r)
    return x * busta(x.shape[1], 0.12, 0.5)


def archi(r, f, dur, luce=2200.0, su=0.35, giu=0.5):
    x = armoniche(f, dur + giu, lambda k, h: 1 / k * (1 + 0.8 * np.exp(-0.5 * ((h - 1100) / 450) ** 2)) / (1 + (h / luce) ** 2), 4, 13, r, 0.5)
    return x * busta(x.shape[1], su, giu)


def ottoni(r, f, dur, forza=1.0):
    """gli ottoni: prima scuri, poi si aprono"""
    a = armoniche(f, dur + 0.25, lambda k, h: 1 / k ** 1.6, 2, 6, r)
    b = armoniche(f, dur + 0.25, lambda k, h: 1 / k ** 0.65 / (1 + (h / 2300) ** 3), 3, 8, r)
    n = a.shape[1]
    t = np.arange(n) / SR
    apre = np.minimum(1, t / 0.09) * (0.45 + 0.55 * np.exp(-t / 0.5)) * forza
    return (a * 0.7 + b * apre * 0.55) * busta(n, 0.03, 0.25)


def pizzico(r, f, calo=0.7, luce=2600.0):
    """corda pizzicata: gli acuti muoiono prima"""
    n = int(min(calo * 5, 5) * SR)
    t = np.arange(n) / SR
    x = np.zeros(n)
    k = 1
    while k * f < 8000 and k <= 18:
        h = k * f * (1 + 0.00025 * k * k)
        x += np.sin(2 * np.pi * h * t + r.uniform(0, 6)) * np.exp(-t * (1 + 0.45 * (k - 1)) / calo) / k / (1 + (h / luce) ** 2)
        k += 1
    x[:60] *= np.linspace(0, 1, 60)
    return x * np.minimum(1, (n - np.arange(n)) / (0.05 * SR))


def legno(r, f):
    """marimba: legno cavo"""
    n = int(0.9 * SR)
    t = np.arange(n) / SR
    x = np.sin(2 * np.pi * f * t) * np.exp(-t / 0.2) + 0.35 * np.sin(2 * np.pi * f * 3.93 * t) * np.exp(-t / 0.05) + 0.12 * np.sin(2 * np.pi * f * 9.2 * t) * np.exp(-t / 0.015)
    x[:40] *= np.linspace(0, 1, 40)
    return x


def campana(r, f, calo=3.0):
    n = int(calo * 2.2 * SR)
    t = np.arange(n) / SR
    x = np.zeros(n)
    for m, v, d in ((0.5, 0.35, 1.0), (1, 1, 0.8), (1.19, 0.4, 0.6), (1.5, 0.3, 0.5), (2, 0.5, 0.45), (2.74, 0.22, 0.3), (4.07, 0.14, 0.18), (5.4, 0.07, 0.1)):
        x += np.sin(2 * np.pi * f * m * t + r.uniform(0, 6)) * np.exp(-t / (calo * d)) * v
    x[:90] *= np.linspace(0, 1, 90)
    return x * np.minimum(1, (n - np.arange(n)) / (0.2 * SR)) * 0.6


def basso(r, f, dur, luce=520.0):
    n = int((dur + 0.06) * SR)
    t = np.arange(n) / SR
    x = np.zeros(n)
    for k in range(1, 16):
        x += np.sin(2 * np.pi * f * k * t + k) / k / (1 + (k * f / (luce * (1 + 2.2 * np.exp(-0.0)))) ** 2) * np.exp(-t * k * 0.9)
    return x * busta(n, 0.004, 0.05)


def rumore(r, n, lo, hi):
    f = np.fft.rfftfreq(n, 1 / SR)
    s = np.fft.rfft(r.standard_normal(n)) / np.sqrt(1 + (lo / np.maximum(f, 0.5)) ** 8) / np.sqrt(1 + (f / hi) ** 6)
    x = np.fft.irfft(s, n)
    return x / (np.abs(x).max() + 1e-9)


def tamburo(r, f0, f1, calo, pelle=0.25, dur=None):
    """cassa, timpano, taiko: una nota che cade, e la pelle"""
    n = int((dur or calo * 4.5) * SR)
    t = np.arange(n) / SR
    ph = f1 * t + (f0 - f1) * 0.035 * (1 - np.exp(-t / 0.035))
    x = np.sin(2 * np.pi * ph) * np.exp(-t / calo) + 0.3 * np.sin(2 * np.pi * ph * 1.62) * np.exp(-t / (calo * 0.4))
    x += rumore(r, n, 250, 3500) * np.exp(-t / 0.018) * pelle
    x[:30] *= np.linspace(0, 1, 30)
    return x * np.minimum(1, (n - np.arange(n)) / (0.03 * SR))


def rullante(r):
    n = int(0.32 * SR)
    t = np.arange(n) / SR
    return (rumore(r, n, 900, 7000) * np.exp(-t / 0.06) + 0.6 * np.sin(2 * np.pi * 185 * t) * np.exp(-t / 0.05)) * np.minimum(1, (n - np.arange(n)) / 900)


def piatto(r, calo=0.03, lo=6000):
    n = int(calo * 6 * SR)
    t = np.arange(n) / SR
    return rumore(r, n, lo, 12000) * np.exp(-t / calo)


def clic(r, f):
    """una zampa sul legno"""
    n = int(0.08 * SR)
    t = np.arange(n) / SR
    return np.sin(2 * np.pi * f * t) * np.exp(-t / 0.007) + rumore(r, n, 2500, 9000) * np.exp(-t / 0.004) * 0.5


def soffia(r, dur, lo, hi):
    """un respiro che sale verso il colpo"""
    n = int(dur * SR)
    t = np.linspace(0, 1, n)
    return rumore(r, n, lo, hi) * t ** 3


# ---------------------------------------------------------------- i brani
BRANI = {}


def brano(nome, forza):
    def d(f):
        BRANI[nome] = (forza, f)
        return f
    return d


@brano("mus_calma_0", 0.06)
def _():   # i Seguaci: accordi larghi di macchina, un battito lento, un arpeggio che va e viene
    b = Brano("calma0", 64, 12)
    r, B, q = b.r, b.bar, b.q
    A = [("D2", "A2", "D3", "F3", "E4"), ("D2", "A2", "D3", "F3", "C4"), ("Bb1", "F2", "D3", "F3", "A3"), ("Bb1", "F2", "D3", "G3", "A3"),
         ("G1", "D2", "Bb2", "D3", "A3"), ("G1", "D2", "Bb2", "F3", "A3"), ("F1", "C2", "A2", "C3", "G3"), ("C2", "G2", "C3", "E3", "D4"),
         ("D2", "A2", "D3", "F3", "E4"), ("Bb1", "F2", "D3", "F3", "C4"), ("G1", "D2", "Bb2", "D3", "F3"), ("A1", "E2", "A2", "D3", "E3")]
    for i, ch in enumerate(A):
        for j, s in enumerate(ch):
            b.metti(tappeto(r, hz(s), B, 700), i * B, (0.30, 0.2, 0.17, 0.16, 0.12)[j], 0, 0.5)
        b.metti(tamburo(r, 80, 46, 0.35, 0.05), i * B, 0.3, 0, 0.35)
        b.metti(tamburo(r, 80, 46, 0.3, 0.05), i * B + 2.5 * q, 0.16, 0, 0.35)
        if i % 6 >= 2:
            giro = [ch[2], ch[3], ch[4], ch[3]]
            for k in range(8):
                s = giro[k % 4]
                b.metti(pizzico(r, hz(s) * 2, 0.5, 2200), i * B + k * q / 2, 0.10 * (1.2 if k % 4 == 0 else 0.8), 0.6 * np.sin(k * 1.7 + i), 0.75)
    for bar, beat, s, d in ((2, 0, "A4", 2), (2, 2, "D5", 1), (2, 3, "C5", 1), (3, 0, "A4", 3), (4, 1, "F4", 1), (4, 2, "G4", 2), (5, 0, "D4", 3), (8, 0, "E5", 2), (8, 2, "D5", 2), (9, 0, "C5", 1), (9, 1, "A4", 3),
                            (10, 0, "Bb4", 2), (10, 2, "A4", 1), (10, 3, "G4", 1), (11, 0, "A4", 3)):
        b.metti(archi(r, hz(s), d * q, 1500, 0.5, 0.9), bar * B + beat * q, 0.075, -0.2, 0.9)
    return b.chiudi(3.4, 2200)


@brano("mus_calma_1", 0.06)
def _():   # i Fedeli: coro a bocca socchiusa, organo, campane; il MI bemolle che scende sul RE
    b = Brano("calma1", 56, 12)
    r, B, q = b.r, b.bar, b.q
    A = [("D2", "D3", "A3", "D4"), ("D2", "D3", "A3", "F4"), ("Eb2", "Eb3", "Bb3", "G4"), ("D2", "D3", "A3", "F4"),
         ("G1", "G2", "Bb3", "D4"), ("C2", "G2", "C4", "Eb4"), ("Eb2", "Bb2", "G3", "Eb4"), ("D2", "A2", "A3", "D4"),
         ("Bb1", "Bb2", "D4", "F4"), ("G1", "G2", "Bb3", "D4"), ("Eb2", "Eb3", "Bb3", "G4"), ("D2", "D3", "A3", "D4")]
    for i, ch in enumerate(A):
        for j, s in enumerate(ch):
            b.metti(coro(r, hz(s), B, "u" if j < 2 else "o"), i * B, (0.22, 0.2, 0.17, 0.15)[j], 0, 0.8)
        b.metti(organo(r, hz(ch[0]), B), i * B, 0.12, 0, 0.5)
        if i % 4 == 0:
            b.metti(campana(r, hz("D4"), 3.4), i * B, 0.14, -0.4, 0.9)
        if i % 4 == 2:
            b.metti(campana(r, hz("Bb3"), 3.0), i * B + 2 * q, 0.10, 0.5, 0.9)
    for bar, beat, s, d in ((2, 0, "Bb4", 1), (2, 1, "G4", 1), (2, 2, "Bb4", 2), (3, 0, "A4", 4), (5, 0, "G4", 1), (5, 1, "Ab4", 1), (5, 2, "G4", 2), (6, 0, "Eb4", 2), (6, 2, "F4", 2), (7, 0, "D4", 4),
                            (8, 2, "D5", 2), (9, 0, "Bb4", 3), (9, 3, "A4", 1), (10, 0, "G4", 2), (10, 2, "Eb4", 2), (11, 0, "D4", 4)):
        b.metti(coro(r, hz(s), d * q, "a", 0.4, 1.0), bar * B + beat * q, 0.10, 0.15, 1.0)
    return b.chiudi(5.0, 2400)


@brano("mus_calma_2", 0.06)
def _():   # gli Fnord: legni in sette, zampe che ticchettano, un ronzio che respira
    b = Brano("calma2", 100, 24, 3.5)
    r, B, q = b.r, b.bar, b.q
    basi = ["D2", "D2", "Eb2", "D2", "Ab1", "Bb1", "Eb2", "D2"]
    giri = [[0, 2, 3, 5], [0, 3, 4, 6]]
    scala = {"D2": ("D3", "F3", "A3", "D4", "Eb4"), "Eb2": ("Eb3", "G3", "Bb3", "D4", "A3"), "Ab1": ("Ab3", "C4", "D4", "F4", "Ab4"), "Bb1": ("Bb2", "F3", "Ab3", "D4", "F4")}
    for i in range(24):
        ba = basi[(i // 3) % 8]
        sc = scala[ba]
        if i % 3 == 0:
            for m, v in ((1, 0.26), (1.5, 0.12), (2, 0.12)):
                b.metti(tappeto(r, hz(ba) * m, 3 * B, 500, 1.6, 2.0), i * B, v, 0, 0.5)
        if (i // 6) % 4 != 0:
            for k in range(7):
                if k in giri[i % 2] or r.random() < 0.25:
                    b.metti(legno(r, hz(sc[(k * 2 + i) % 5])), i * B + k * q / 2 + r.uniform(0, 0.012), 0.16 * (1.3 if k in (0, 4) else 0.75), 0.7 * np.sin(k * 2.1), 0.5)
        for k in range(14):
            if r.random() < 0.3:
                b.metti(clic(r, r.uniform(1400, 3600)), i * B + k * q / 4, r.uniform(0.015, 0.05), r.uniform(-0.9, 0.9), 0.6)
        if i % 2 == 0:
            b.metti(tamburo(r, 95, 62, 0.22, 0.1), i * B, 0.26, 0, 0.4)
            b.metti(tamburo(r, 120, 82, 0.15, 0.1), i * B + 2 * q, 0.13, 0.2, 0.4)
    for i, s in ((4, "A4"), (7, "Ab4"), (10, "D5"), (13, "C5"), (16, "F4"), (19, "Bb4"), (22, "A4")):   # il richiamo: scivola in su come una cicala
        n = int(2.4 * SR)
        t = np.arange(n) / SR
        f = hz(s) * 2 ** ((-1.0 * np.exp(-t / 0.35)) / 12)
        x = np.sin(2 * np.pi * np.cumsum(f) / SR) * (0.75 + 0.25 * np.sin(2 * np.pi * 23 * t)) * busta(n, 0.3, 1.4)
        b.metti(x, i * B, 0.075, 0.5 * (-1) ** i, 1.0)
    return b.chiudi(2.8, 3000)


@brano("mus_spazio", 0.07)
def _():   # il volo: accordi aperti, luci che tintinnano, il tema del veliero
    b = Brano("spazio", 76, 16)
    r, B, q = b.r, b.bar, b.q
    A = [("D2", "A2", "Gb3", "A3", "E4"), ("D2", "A2", "Gb3", "A3", "D4"), ("C2", "G2", "E3", "G3", "D4"), ("G1", "D2", "D3", "G3", "B3"),
         ("Bb1", "F2", "D3", "F3", "C4"), ("C2", "G2", "E3", "G3", "C4"), ("D2", "A2", "Gb3", "A3", "D4"), ("D2", "A2", "E3", "A3", "D4"),
         ("B1", "Gb2", "D3", "Gb3", "A3"), ("G1", "D2", "D3", "G3", "B3"), ("E2", "B2", "E3", "G3", "D4"), ("A1", "E2", "Db3", "E3", "A3"),
         ("Bb1", "F2", "D3", "F3", "A3"), ("C2", "G2", "E3", "G3", "C4"), ("D2", "A2", "Gb3", "A3", "D4"), ("D2", "A2", "Gb3", "A3", "E4")]
    for i, ch in enumerate(A):
        for j, s in enumerate(ch):
            b.metti(tappeto(r, hz(s), B, 1000), i * B, (0.28, 0.19, 0.15, 0.15, 0.12)[j], 0, 0.6)
        for k in range(8):
            s = (ch[2], ch[3], ch[4], ch[3])[(k + i) % 4]
            b.metti(pizzico(r, hz(s) * (4 if k % 3 == 0 else 2), 0.6, 4000), i * B + k * q / 2, 0.055 if k % 2 else 0.085, 0.8 * np.sin(k * 2.4 + i), 0.9)
        if i % 4 == 0:
            b.metti(tamburo(r, 70, 48, 0.5, 0.06), i * B, 0.3, 0, 0.6)
    tema = [(0, 0, "A4", 1.5), (0, 1.5, "D5", 0.5), (0, 2, "E5", 2), (1, 0, "Gb5", 1), (1, 1, "E5", 1), (1, 2, "D5", 2), (2, 0, "E5", 1.5), (2, 1.5, "D5", 0.5), (2, 2, "G4", 2), (3, 0, "B4", 3), (3, 3, "A4", 1),
            (4, 0, "F4", 1.5), (4, 1.5, "Bb4", 0.5), (4, 2, "C5", 1), (4, 3, "D5", 1), (5, 0, "E5", 2), (5, 2, "G5", 2), (6, 0, "Gb5", 4),
            (8, 0, "Gb5", 1.5), (8, 1.5, "E5", 0.5), (8, 2, "D5", 2), (9, 0, "B4", 2), (9, 2, "D5", 2), (10, 0, "E5", 1.5), (10, 1.5, "D5", 0.5), (10, 2, "B4", 2), (11, 0, "Db5", 2), (11, 2, "E5", 2),
            (12, 0, "D5", 1.5), (12, 1.5, "F5", 0.5), (12, 2, "A5", 2), (13, 0, "G5", 2), (13, 2, "E5", 2), (14, 0, "Gb5", 4)]
    for bar, beat, s, d in tema:
        b.metti(archi(r, hz(s), d * q, 2200, 0.16, 0.5), bar * B + beat * q, 0.105, -0.15, 0.8)
        if bar >= 8:
            b.metti(archi(r, hz(s) / 2, d * q, 1600, 0.2, 0.5), bar * B + beat * q, 0.07, 0.3, 0.8)
    return b.chiudi(3.6, 3200)


@brano("mus_luna", 0.045)
def _():   # la luna: niente aria, quasi niente musica
    b = Brano("luna", 50, 10)
    r, B, q = b.r, b.bar, b.q
    for i in range(0, 10, 2):
        base = ("D2", "D2", "Bb1", "G1", "A1")[i // 2]
        for m, v in ((1, 0.3), (1.5, 0.16), (2.0, 0.12)):
            b.metti(tappeto(r, hz(base) * m, 2 * B, 380, 3.0, 3.0), i * B, v, 0, 0.6)
        b.metti(tappeto(r, hz(base) * 4 * 1.006, 2 * B, 900, 3.5, 3.0), i * B, 0.035, 0.6, 1.0)
    for bar, beat, s, v in ((0, 1, "D5", 1), (0, 3, "A5", 0.6), (1, 2, "E5", 0.8), (2, 2, "F5", 0.9), (3, 1, "A4", 0.7), (4, 0, "D5", 1), (4, 1.5, "F5", 0.6), (4, 3, "Bb5", 0.7), (5, 2.5, "A5", 0.5), (6, 1, "G5", 0.8),
                            (6, 3, "D5", 0.6), (7, 2, "Bb4", 0.8), (8, 0.5, "E5", 0.9), (8, 2, "A5", 0.5), (9, 1, "Db5", 0.7)):
        b.metti(campana(r, hz(s), 2.2), bar * B + beat * q, 0.10 * v, r.uniform(-0.7, 0.7), 1.3)
    return b.chiudi(6.0, 3600)


@brano("mus_lotta_0", 0.105)
def _():   # la battaglia dei Seguaci: cassa dritta, basso che corre, ottoni
    b = Brano("lotta0", 128, 24)
    r, B, q = b.r, b.bar, b.q
    prog = ["D2", "D2", "D2", "D2", "Bb1", "Bb1", "C2", "C2", "D2", "D2", "F2", "F2", "G2", "G2", "A2", "A2", "Bb1", "Bb1", "G1", "G1", "Eb2", "Eb2", "A1", "A1"]
    quinta = {"D2": ("D3", "A3", "D4"), "Bb1": ("Bb2", "F3", "D4"), "C2": ("C3", "G3", "E4"), "F2": ("F3", "C4", "A4"), "G2": ("G2", "D3", "Bb3"), "A2": ("A2", "E3", "Db4"), "G1": ("G2", "D3", "Bb3"), "Eb2": ("Eb3", "Bb3", "G4"), "A1": ("A2", "E3", "Db4")}
    for i, ba in enumerate(prog):
        f = hz(ba)
        for k in range(16):
            su = 2 if k % 8 in (3, 6) else 1
            b.metti(basso(r, f * su, q / 4 * 0.85), i * B + k * q / 4, 0.34 * (1.15 if k % 4 == 0 else 0.8), 0, 0.08)
        for k in range(4):
            if not (i % 8 == 7 and k == 3):
                b.metti(tamburo(r, 150, 50, 0.13, 0.35), i * B + k * q, 0.62, 0, 0.06)
            if k % 2:
                b.metti(rullante(r), i * B + k * q, 0.34, 0.05, 0.3)
        for k in range(8):
            b.metti(piatto(r, 0.05 if k % 4 == 3 else 0.022), i * B + (k + 0.5) * q / 2, 0.075, 0.35, 0.1)
        for s in quinta[ba]:
            b.metti(tappeto(r, hz(s), B, 1100, 0.15, 0.4), i * B, 0.075, 0, 0.4)
        if i >= 8:
            for beat, d in ((0, 0.4), (0.75, 0.4), (1.5, 0.9)) if i % 2 == 0 else ((0, 0.4), (0.75, 0.4), (1.5, 0.4), (2.5, 1.2)):
                for s in quinta[ba][:2]:
                    b.metti(ottoni(r, hz(s), d * q), i * B + beat * q, 0.13, -0.2, 0.4)
        if i % 8 == 7:
            for k in range(6):
                b.metti(tamburo(r, 210 - 18 * k, 95 - 7 * k, 0.12, 0.3), i * B + 2.5 * q + k * q / 4, 0.4, -0.6 + 0.24 * k, 0.25)
            b.metti(soffia(r, B, 1500, 8000), i * B, 0.09, 0, 0.3)
    for bar, beat, s, d in ((8, 0, "D4", 3), (8, 3, "E4", 1), (9, 0, "F4", 4), (10, 0, "A4", 3), (10, 3, "G4", 1), (11, 0, "F4", 4), (12, 0, "Bb4", 3), (12, 3, "A4", 1), (13, 0, "G4", 4), (14, 0, "A4", 2), (14, 2, "Db5", 2), (15, 0, "E5", 4),
                            (16, 0, "D5", 3), (16, 3, "C5", 1), (17, 0, "Bb4", 4), (18, 0, "D5", 2), (18, 2, "Bb4", 2), (19, 0, "G4", 4), (20, 0, "G4", 2), (20, 2, "Bb4", 2), (21, 0, "Eb5", 4), (22, 0, "Db5", 2), (22, 2, "E5", 2), (23, 0, "A4", 3)):
        b.metti(archi(r, hz(s), d * q, 3000, 0.08, 0.25), bar * B + beat * q, 0.15, 0.2, 0.5)
    return b.chiudi(1.8, 3500)


@brano("mus_lotta_1", 0.105)
def _():   # la battaglia dei Fedeli: timpani, archi che incalzano, il coro che grida
    b = Brano("lotta1", 112, 20)
    r, B, q = b.r, b.bar, b.q
    prog = ["D", "D", "Eb", "D", "D", "Cm", "Eb", "D", "Gm", "Gm", "Eb", "Eb", "Cm", "Cm", "D", "D", "Gm", "Eb", "Cm", "D"]
    AC = {"D": ("D2", "D3", "A3", "D4", "F4"), "Eb": ("Eb2", "Eb3", "Bb3", "Eb4", "G4"), "Cm": ("C2", "C3", "G3", "C4", "Eb4"), "Gm": ("G1", "G2", "Bb3", "D4", "G4")}
    for i, p in enumerate(prog):
        ch = AC[p]
        giro = (1, 2, 3, 2, 4, 2, 3, 2)
        for k in range(16):
            b.metti(archi(r, hz(ch[giro[k % 8]]), q / 4 * 0.7, 2600, 0.012, 0.07), i * B + k * q / 4, 0.12 * (1.35 if k % 4 == 0 else 0.85), -0.35, 0.35)
        for beat, v in ((0, 1.0), (1.5, 0.55), (2, 0.8), (3, 0.55), (3.5, 0.65)):
            b.metti(tamburo(r, 105, hz(ch[0]) if hz(ch[0]) > 60 else hz(ch[0]) * 2, 0.32, 0.22), i * B + beat * q, 0.52 * v, 0.1, 0.4)
        if i % 2 == 0:
            b.metti(tamburo(r, 75, 42, 0.5, 0.2), i * B, 0.55, 0, 0.5)
        b.metti(organo(r, hz(ch[0]), B), i * B, 0.17, 0, 0.4)
        if i >= 4:
            colpi = ((0, 0.5), (1, 0.5), (2, 1.6)) if i % 2 == 0 else ((0, 3.0),)
            for beat, d in colpi:
                for s in ch[2:]:
                    b.metti(coro(r, hz(s), d * q, "a", 0.05, 0.35), i * B + beat * q, 0.17, 0, 0.7)
        if i % 4 == 0:
            b.metti(campana(r, hz("D3"), 2.6), i * B, 0.24, 0.4, 0.6)
        if i % 4 == 3:
            for k in range(8):
                b.metti(tamburo(r, 120, 80, 0.14, 0.25), i * B + 2 * q + k * q / 4, 0.14 + 0.035 * k, -0.4, 0.4)
    for bar, beat, s, d in ((8, 0, "G4", 2), (8, 2, "Bb4", 2), (9, 0, "D5", 3), (9, 3, "C5", 1), (10, 0, "Bb4", 2), (10, 2, "G4", 2), (11, 0, "Eb5", 4), (12, 0, "Eb5", 2), (12, 2, "D5", 1), (12, 3, "C5", 1), (13, 0, "G4", 4), (14, 0, "F4", 2),
                            (14, 2, "Eb4", 2), (15, 0, "D4", 4), (16, 0, "D5", 4), (17, 0, "Eb5", 4), (18, 0, "G5", 2), (18, 2, "Eb5", 2), (19, 0, "D5", 3)):
        b.metti(ottoni(r, hz(s) / 2, d * q, 1.0), bar * B + beat * q, 0.17, 0.25, 0.6)
        b.metti(coro(r, hz(s), d * q, "a", 0.1, 0.5), bar * B + beat * q, 0.10, 0.0, 0.8)
    return b.chiudi(2.8, 3200)


@brano("mus_lotta_2", 0.105)
def _():   # la battaglia degli Fnord: sette ottavi, legni e tamburi di guscio, un ronzio cattivo
    b = Brano("lotta2", 138, 28, 3.5)
    r, B, q = b.r, b.bar, b.q
    e = q / 2
    prog = ["D2"] * 4 + ["Eb2"] * 2 + ["D2"] * 2 + ["Ab1"] * 2 + ["Bb1"] * 2 + ["D2"] * 4 + ["Eb2"] * 2 + ["Ab1"] * 2 + ["D2"] * 4 + ["Bb1"] * 2 + ["Eb2"] * 2
    for i, ba in enumerate(prog):
        f = hz(ba)
        for k in range(7):
            b.metti(basso(r, f * (2 if k == 5 else 1), e * 0.7, 700), i * B + k * e, 0.32 * (1.25 if k in (0, 2, 4) else 0.7), 0, 0.08)
        for k, v in ((0, 1.0), (2, 0.7), (4, 0.9)):
            b.metti(tamburo(r, 135, 58, 0.16, 0.3), i * B + k * e, 0.55 * v, 0, 0.12)
        for k in (3, 6):
            b.metti(tamburo(r, 260, 170, 0.07, 0.5), i * B + k * e, 0.3, 0.35 * (1 if k == 3 else -1), 0.25)
        for k in range(14):
            b.metti(clic(r, 2100 if k % 4 else 3000), i * B + k * e / 2, 0.085 if k % 2 == 0 else 0.045, 0.7 * np.sin(k * 1.9), 0.25)
        if i >= 4:
            sc = {"D2": ("D4", "Eb4", "A4", "Ab4"), "Eb2": ("Eb4", "G4", "Bb4", "A4"), "Ab1": ("Ab4", "C5", "D5", "Eb4"), "Bb1": ("Bb4", "D4", "F4", "Ab4")}[ba]
            for k in (0, 1, 2, 4, 5):
                b.metti(legno(r, hz(sc[(k + i) % 4])), i * B + k * e, 0.22, 0.6 * np.sin(k + i), 0.35)
        if i >= 12 and i % 2 == 0:
            for m in (1, 1.5, 2):
                b.metti(ottoni(r, f * 2 * m, 2 * B * 0.8, 1.0), i * B, 0.12, 0, 0.4)
        if i % 4 == 0:   # il ronzio
            n = int(4 * B * SR)
            t = np.arange(n) / SR
            x = sum(np.sin(2 * np.pi * f * 4 * k * (1 + 0.003 * np.sin(2 * np.pi * 0.7 * t)) * t + k) / k for k in range(1, 6)) * (0.55 + 0.45 * np.sin(2 * np.pi * t / e)) * busta(n, 0.4, 0.3)
            b.metti(x, i * B, 0.04, 0.4 * (-1) ** (i // 4), 0.4)
        if i % 8 == 7:
            for k in range(7):
                b.metti(tamburo(r, 300 - 22 * k, 180 - 14 * k, 0.09, 0.4), i * B + k * e, 0.3, -0.7 + 0.23 * k, 0.3)
    for i, s in ((12, "D5"), (14, "Eb5"), (16, "G5"), (18, "Ab4"), (20, "A5"), (22, "Ab5"), (24, "F5"), (26, "Eb5")):
        b.metti(archi(r, hz(s), 1.8 * B, 3200, 0.25, 0.3), i * B, 0.12, 0.2, 0.6)
    return b.chiudi(1.7, 3800)


@brano("mus_colosso", 0.105)
def _():   # qualcosa di enorme: passi, ottoni bassi, il coro che sale di mezzo tono
    b = Brano("colosso", 84, 16)
    r, B, q = b.r, b.bar, b.q
    prog = ["D2", "D2", "Eb2", "D2", "F2", "E2", "Eb2", "D2", "D2", "Db2", "C2", "Db2", "Bb1", "A1", "Bb1", "A1"]
    for i, ba in enumerate(prog):
        f = hz(ba)
        for beat, v in ((0, 1.0), (2, 0.8), (2.75, 0.4), (3.5, 0.55)):
            b.metti(tamburo(r, 100, 44, 0.45, 0.35), i * B + beat * q, 0.7 * v, 0, 0.45)
            b.metti(tamburo(r, 170, 88, 0.2, 0.4), i * B + beat * q, 0.28 * v, 0.3, 0.45)
        for m, v in ((1, 0.26), (1.5, 0.14), (2, 0.2), (2.997, 0.09)):
            b.metti(ottoni(r, f * m, 1.7 * q, 1.0), i * B, v, -0.15, 0.5)
            b.metti(ottoni(r, f * m * (1.0595 if i % 2 else 1), 1.5 * q, 1.0), i * B + 2 * q, v * 0.85, 0.15, 0.5)
        for k in range(12):
            b.metti(archi(r, f * 2 * (1.0595 if k % 3 == 2 else 1), q / 3 * 0.7, 1900, 0.015, 0.06), i * B + k * q / 3, 0.12, 0.4, 0.3)
        if i >= 4:
            for m, v in ((2, 0.17), (3, 0.13), (4, 0.13), (4.757, 0.09)):
                b.metti(coro(r, f * m, B * 0.95, "o" if i < 8 else "a", 0.5, 0.6), i * B, v, 0, 0.8)
        if i % 4 == 3:
            b.metti(soffia(r, B, 300, 5000), i * B, 0.16, 0, 0.5)
        if i % 4 == 0:
            b.metti(campana(r, hz("D2"), 3.6), i * B, 0.32, 0, 0.7)
    return b.chiudi(3.8, 2600)


# ---------------------------------------------------------------- la forza giusta, e il file
def orecchio(x):
    """quanto e' forte per l'orecchio (curva A), in media su tutto il giro"""
    f2 = np.fft.rfftfreq(len(x), 1 / SR) ** 2
    a = 12194 ** 2 * f2 ** 2 / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2) + 1e-9) * 1.2589
    return np.sqrt((np.fft.irfft(np.fft.rfft(x) * a, len(x)) ** 2).mean())


if __name__ == "__main__":
    dove = sys.argv[1]
    os.makedirs(dove, exist_ok=True)
    for nome, (forza, f) in BRANI.items():
        if sys.argv[2:] and nome not in sys.argv[2:]:
            continue
        x = f()
        for _k in range(5):
            x = x * (forza / orecchio(x.mean(0)))
            p = np.abs(x).max()
            if p <= 0.9:
                break
            x = np.where(np.abs(x) > 0.6, np.sign(x) * (0.6 + 0.3 * np.tanh((np.abs(x) - 0.6) / 0.3)), x)   # solo le punte
        # controlli: forza, punte, quanto stereo, e che il giro si chiuda (il salto fra fine e inizio, contro i salti normali)
        salto = np.abs(x[:, 0] - x[:, -1]).max() / np.percentile(np.abs(np.diff(x)), 99.9)
        S = np.abs(np.fft.rfft(x.mean(0))) ** 2
        fr = np.fft.rfftfreq(x.shape[1], 1 / SR)
        parti = [100 * S[(fr >= lo) & (fr < hi)].sum() / S.sum() for lo, hi in ((0, 120), (120, 500), (500, 2000), (2000, 20000))]
        sec = [np.sqrt((x[:, k:k + SR * 4] ** 2).mean()) for k in range(0, x.shape[1] - SR * 2, SR * 4)]
        print("%s %.1f s  orecchio %.3f  punta %.2f  salto %.2f  L/R %.2f  bande %s  ogni 4 s %s" % (nome, x.shape[1] / SR, orecchio(x.mean(0)), np.abs(x).max(), salto,
              np.corrcoef(x)[0, 1], " ".join("%d%%" % p for p in parti), " ".join("%.2f" % s for s in sec)), flush=True)
        with wave.open(os.path.join(dove, nome + ".wav"), "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(SR)
            w.writeframes((x.T * 32767).astype("<i2").tobytes())

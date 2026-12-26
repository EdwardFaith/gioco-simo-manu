# EYE IN THE SKY - (Claude di Simo) I SUONI DEI PIANETI, sintetizzati da zero (nessun file scaricato).
#
# 1) python Tools/make_planet_sounds.py CARTELLA [nome ...]    -> scrive i .wav (serve solo numpy)
#    python Tools/make_planet_sounds.py CARTELLA --parte 0/4   -> solo un quarto (per farne quattro insieme)
# 2) (editor chiuso) EYE_WAV=CARTELLA UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript
#        -script="Tools/make_sounds.py" -unattended -nop4      -> li importa in /Game/Audio (lo stesso di tutti gli altri)
#
# amb_p_*  = il fondo di un pianeta: un giro stereo che si chiude senza scatti (mono-tono apposta: i versi li mette il gioco)
# amv_*    = i versi e i rumori lontani: Terra/EyeSfx (Voices) ne fa partire uno ogni tanto, da una direzione a caso
# Chi suona cosa e dove: la tabella Tones in Terra/EyeSfx.cpp.
import os
import sys
import wave
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from make_sounds import SR, N, T, rumore, colpo, bande, botta, modi, metti, satura, taglia, eco, finito, lento, gira, due

SUONI = {}
G = 18   # quanto dura un giro (s)


def suono(nome, quanti, forza):
    def d(f):
        SUONI[nome] = (quanti, forza, f)
        return f
    return d


def nota(n, f, vib=0.0, vf=5.0, fase=0.0):
    """una nota la cui altezza f (numero o curva) puo' tremare"""
    f = np.broadcast_to(np.asarray(f, float), (n,))
    return np.sin(2 * np.pi * np.cumsum(f * (1 + vib * np.sin(2 * np.pi * vf * T(n)))) / SR + fase)


def curva(n, *p):
    """una curva per punti: (quando da 0 a 1, valore), addolcita"""
    x = np.interp(np.linspace(0, 1, n), [a for a, _b in p], [b for _a, b in p])
    k = max(3, n // 30)
    y = np.convolve(np.pad(x, k, "edge"), np.hanning(k) / np.hanning(k).sum(), "same")
    return y[k:k + n]


def gola(x, *form):
    """la bocca: alza certe frequenze (frequenza, larghezza, forza)"""
    f = np.fft.rfftfreq(len(x), 1 / SR)
    g = sum(v / (1 + ((f - a) / w) ** 2) for a, w, v in form)
    return np.fft.irfft(np.fft.rfft(x) * g, len(x))


def sega(n, f, r=None, sporco=0.0):
    f = np.broadcast_to(np.asarray(f, float), (n,)).copy()
    if r is not None and sporco:
        f *= 1 + sporco * rumore(r, n, 8, 60)
    return np.cumsum(f) / SR % 1 * 2 - 1


def fisso(r, n, f):
    """una nota che nel giro ci sta un numero intero di volte"""
    return np.sin(2 * np.pi * round(f * n / SR) * np.arange(n) / n + r.uniform(0, 6.28))


# ================================================================ i fondi
@suono("amb_p_cenere", 1, 0.07)
def _(r):   # TERRA, CINERARIA: cenere che cade, braci, legno e ferro stanchi
    n = N(G)
    x = due(r, n, 110, 620, -0.5) * lento(r, n, (1, 2, 3), 0.4, 0.9)
    x += due(r, n, 2600, 7000, -0.4) * 0.10 * lento(r, n, (1, 3), 0.4, 1)
    for _k in range(150):   # la brace che schiocca
        m = N(r.uniform(0.004, 0.018))
        gira(x, rumore(r, m, 1200, 6500) * colpo(m, 0.0004, r.uniform(0.001, 0.005)) * r.uniform(0.05, 0.5) ** 1.6, G * r.random(), r.random())
    for _k in range(4):
        m = N(2.2)
        f = r.uniform(140, 260)
        y = gola(sega(m, curva(m, (0, f), (0.5, f * 1.12), (1, f * 0.94)), r, 0.05), (420, 90, 1), (900, 120, 0.5)) * np.hanning(m)
        gira(x, eco(r, y, 0.7, 1.1, 1200) * 0.10, G * r.random(), r.random())
    return x


@suono("amb_p_sabbia", 1, 0.075)
def _(r):   # RUGGINE, MIRAGGIO: la sabbia che striscia, il fischio nelle lamiere
    n = N(G)
    raf = lento(r, n, (1, 2, 3, 5), 0.15, 1.0)
    x = due(r, n, 180, 900, -0.4) * (0.35 + 0.5 * raf)
    x += due(r, n, 3000, 9000, -0.2) * raf ** 2 * 0.42
    grani = np.maximum(rumore(r, n, 25, 160), 0)
    x += due(r, n, 4200, 11000) * grani * raf * 0.4
    for f in (510, 770, 1130):
        x += due(r, n, f * 0.988, f * 1.012) * lento(r, n, (2, 3, 5, 7), 0, 0.42) ** 3
    return x


@suono("amb_p_giungla", 1, 0.07)
def _(r):   # GRAN BANDA, SELVA: insetti a ondate, foglie, gocce, qualcosa che brilla
    n = N(G)
    x = due(r, n, 300, 1500, -0.5) * 0.35 * lento(r, n, (1, 2, 3), 0.4, 1)
    for f, v, tr in ((3150, 0.13, 27), (3900, 0.10, 41), (4700, 0.075, 19), (2300, 0.075, 11)):   # le cicale, ognuna col suo passo
        for ch in range(2):
            a = 0.5 + 0.5 * fisso(r, n, tr + ch)
            x[ch] += fisso(r, n, f * r.uniform(0.985, 1.015)) * a ** 3 * v * lento(r, n, (1, 2, 4), 0.0, 1) ** 1.6
            x[ch] += rumore(r, n, f * 0.93, f * 1.07) * a ** 2 * v * 0.8 * lento(r, n, (2, 3), 0.1, 1)
    for _k in range(26):   # gocce
        m = N(0.35)
        t = T(m)
        gira(x, eco(r, np.sin(2 * np.pi * r.uniform(700, 1700) * t * (1 + t * 7)) * np.exp(-t / 0.018), 0.12, 0.8, 2500) * r.uniform(0.03, 0.14), G * r.random(), r.random())
    for f in (196, 294, 392):   # la luce delle piante
        x += np.array([fisso(r, n, f + d) for d in (0.06, -0.06)]) * lento(r, n, (1, 2), 0, 0.09)
    return x


@suono("amb_p_oro", 1, 0.06)
def _(r):   # CORONA: aria calda, bronzo che vibra, un coro lontanissimo
    n = N(G)
    x = due(r, n, 160, 700, -0.4) * lento(r, n, (1, 2, 3), 0.3, 0.75) + due(r, n, 3500, 9000) * 0.07 * lento(r, n, (2, 3), 0, 1)
    for f, v in ((146.8, 0.22), (220, 0.22), (293.7, 0.16), (440, 0.09), (587.3, 0.04)):
        for ch in range(2):
            for d in (-0.7, 0, 0.5):
                x[ch] += fisso(r, n, f + d) * v * 0.4 * lento(r, n, (1, 2, 3), 0.1, 1)
    for _k in range(7):
        m = N(3.5)
        b = r.choice([587.3, 880, 1174.7, 1318.5])
        gira(x, eco(r, modi(r, m, [(b, 0.5, 0.9), (b * 2.76, 0.2, 0.4), (b * 5.4, 0.08, 0.15)], 0, 0.002), 0.8, 0.8, 3000) * r.uniform(0.02, 0.06), G * r.random(), r.random())
    return x


@suono("amb_p_ghiaccio", 1, 0.065)
def _(r):   # GELO, AURORA: vento sottile, neve che corre, la lastra che geme
    n = N(G)
    x = due(r, n, 500, 2200, -0.7) * lento(r, n, (1, 2, 3, 5), 0.15, 0.8) + due(r, n, 90, 300, -0.4) * 0.3
    x += due(r, n, 5000, 12000) * 0.12 * lento(r, n, (2, 3, 5), 0, 1) ** 2
    for f in (880, 1244, 1661):
        x += due(r, n, f * 0.992, f * 1.008) * lento(r, n, (1, 3, 4, 6), 0, 0.5) ** 3
    for _k in range(3):
        m = N(3.0)
        f = r.uniform(70, 120)
        y = gola(sega(m, curva(m, (0, f), (0.4, f * 1.5), (1, f * 0.8)), r, 0.12), (300, 80, 1), (700, 100, 0.5)) * np.hanning(m)
        gira(x, eco(r, y, 1.0, 1.2, 1000) * 0.10, G * r.random(), r.random())
    return x


@suono("amb_p_palude", 1, 0.07)
def _(r):   # VELO: fango che bolle, mosche, gas che sfiata
    n = N(G)
    x = due(r, n, 120, 520, -0.4) * 0.45 * lento(r, n, (1, 2), 0.5, 1)
    for _k in range(120):   # le bolle: il tono sale mentre scoppiano
        m = N(r.uniform(0.05, 0.16))
        t = T(m) / (m / SR)
        f = r.uniform(130, 520)
        gira(x, nota(m, f * (1 + 0.9 * t ** 2)) * np.sin(np.pi * t) ** 0.6 * r.uniform(0.1, 0.7) ** 1.7, G * r.random(), r.random())
    for _k in range(6):   # la mosca che passa
        m = N(r.uniform(1.2, 2.6))
        f = r.uniform(170, 240) * curva(m, (0, 1.05), (0.5, 1), (1, 0.92))
        gira(x, taglia(sega(m, f, r, 0.04), 300, 4000) * np.hanning(m) ** 1.5 * 0.13, G * r.random(), r.random())
    for _k in range(3):
        m = N(2.5)
        gira(x, rumore(r, m, 1500, 6000) * colpo(m, 0.3, 0.7) * 0.10, G * r.random(), r.random())
    return x


@suono("amb_p_lava", 1, 0.08)
def _(r):   # BRACE: il brontolio sotto i piedi, la lava che ribolle, il fuoco
    n = N(G)
    x = due(r, n, 45, 190, -0.2) * lento(r, n, (1, 2, 3, 5), 0.5, 1.0) + due(r, n, 200, 1100, -0.4) * 0.4 * lento(r, n, (1, 3, 4), 0.3, 1)
    for _k in range(60):   # bolle grosse e dense
        m = N(r.uniform(0.12, 0.35))
        t = T(m) / (m / SR)
        y = nota(m, r.uniform(65, 170) * (1 + 0.5 * t)) * np.sin(np.pi * t) + rumore(r, m, 300, 1400) * np.exp(-((t - 0.85) / 0.08) ** 2) * 0.5
        gira(x, y * r.uniform(0.15, 0.6), G * r.random(), r.random())
    for _k in range(130):
        m = N(r.uniform(0.003, 0.02))
        gira(x, rumore(r, m, 900, 6000) * colpo(m, 0.0004, 0.004) * r.uniform(0.08, 0.6) ** 1.4, G * r.random(), r.random())
    return x


@suono("amb_p_carne", 1, 0.075)
def _(r):   # OSSARIO: il pianeta e' vivo: respira, e sotto c'e' un cuore lento
    n = N(G)
    t = T(n)
    res = np.sin(2 * np.pi * 3 * t / G)
    x = due(r, n, 160, 700, -0.3) * np.maximum(res, 0) ** 1.4 * 0.75 + due(r, n, 90, 380, -0.3) * np.maximum(-res, 0) ** 1.4 * 0.75
    x += due(r, n, 80, 260) * 0.25
    for k in range(12):   # il cuore: due colpi, ogni secondo e mezzo
        for dt, v in ((0, 0.75), (0.27, 0.5)):
            m = N(0.4)
            gira(x, (botta(m, 95, 52, 0.05, 0.09) + rumore(r, m, 90, 300) * colpo(m, 0.01, 0.05) * 0.4) * v, k * 1.5 + dt, 0.5)
    for _k in range(34):   # umido
        m = N(r.uniform(0.05, 0.2))
        gira(x, rumore(r, m, 250, 1500) * np.hanning(m) * np.maximum(rumore(r, m, 20, 90), 0) * r.uniform(0.15, 0.8), G * r.random(), r.random())
    return x


@suono("amb_p_mare", 1, 0.085)
def _(r):   # ABISSO e tutte le rive: le onde che arrivano, si rompono, si ritirano
    n = N(G)
    x = due(r, n, 90, 420, -0.3) * 0.5 * lento(r, n, (1, 2, 3), 0.5, 1)
    for k in range(4):
        m = N(6.5)
        t = np.linspace(0, 1, m)
        su = np.exp(-((t - 0.36) / 0.13) ** 2)
        giu = np.where(t > 0.36, np.exp(-(t - 0.36) / 0.2), 0) * np.minimum(1, np.maximum(t - 0.36, 0) / 0.03)
        y = rumore(r, m, 130, 700) * su * 1.0 + rumore(r, m, 500, 3200, -0.3) * (su ** 2 * 0.7 + giu * 0.5) + rumore(r, m, 3000, 9000) * giu * 0.16
        gira(x, y * np.minimum(1, (1 - t) / 0.15) * r.uniform(0.6, 1), k * G / 4 + r.uniform(-0.5, 0.5), r.uniform(0.2, 0.8))
    return x


@suono("amb_p_fucina", 1, 0.075)
def _(r):   # FORGIA: magli lontani che non si fermano mai, vapore, catene
    n = N(G)
    x = due(r, n, 70, 400, -0.3) * 0.55 * lento(r, n, (1, 3), 0.7, 1)
    for f, v in ((50, 0.2), (100, 0.2), (150, 0.12), (300, 0.05)):
        x += np.array([fisso(r, n, f), fisso(r, n, f + 0.12)]) * v
    for k in range(12):   # il maglio grande, a tempo
        m = N(1.4)
        y = botta(m, 120, 60, 0.04, 0.12) + modi(r, m, [(210, 0.5, 0.25), (437, 0.35, 0.2), (910, 0.2, 0.12), (1530, 0.1, 0.06)], 0, 0.01)
        gira(x, taglia(eco(r, y, 0.6, 1.0, 1500), None, 1600) * (0.33 if k % 4 else 0.5), k * 1.5, 0.35)
    for k in range(24):   # quello piccolo, dall'altra parte
        m = N(0.6)
        gira(x, taglia(eco(r, modi(r, m, [(980, 0.5, 0.07), (1720, 0.4, 0.05), (2650, 0.2, 0.03)], 0, 0.02), 0.3, 1.0, 2500), None, 3000) * (0.11 if k % 3 else 0.0), k * 0.75 + 0.3, 0.8)
    for _k in range(4):
        m = N(2.0)
        gira(x, rumore(r, m, 1800, 8000) * colpo(m, 0.05, 0.5) * 0.17, G * r.random(), r.random())
    return x


@suono("amb_p_tempesta", 1, 0.09)
def _(r):   # TEMPESTA: raffiche pesanti, lamiere che sbattono, cavi che urlano
    n = N(G)
    raf = lento(r, n, (1, 2, 3, 5, 7), 0.2, 1.0)
    x = due(r, n, 90, 600, -0.4) * raf + due(r, n, 600, 3000, -0.5) * raf ** 2 * 0.6
    for f in (330, 495, 742, 990):
        x += due(r, n, f * 0.98, f * 1.02) * (raf * lento(r, n, (2, 3, 5), 0, 1)) ** 3 * 0.6
    for _k in range(16):
        m = N(0.9)
        b = r.uniform(180, 420)
        y = modi(r, m, [(b, 0.6, 0.08), (b * 2.2, 0.4, 0.06), (b * 3.7, 0.3, 0.04), (b * 6.1, 0.2, 0.02)]) + rumore(r, m, 300, 2500) * colpo(m, 0.001, 0.02)
        gira(x, eco(r, y, 0.3, 0.8, 2000) * r.uniform(0.05, 0.2), G * r.random(), r.random())
    return x


@suono("amb_p_sotto", 1, 0.075)
def _(r):   # sott'acqua: il peso del mare, bolle, lamenti lontani
    n = N(G)
    x = due(r, n, 50, 240, -0.2) * lento(r, n, (1, 2, 3), 0.6, 1) + due(r, n, 250, 650, -0.6) * 0.25 * lento(r, n, (2, 3), 0.2, 1)
    for _k in range(11):   # grappoli di bolle
        at, pan = G * r.random(), r.random()
        f = r.uniform(300, 800)
        for j in range(r.integers(4, 14)):
            m = N(r.uniform(0.03, 0.09))
            t = T(m) / (m / SR)
            gira(x, nota(m, f * r.uniform(0.7, 1.5) * (1 + 0.6 * t)) * np.sin(np.pi * t) * r.uniform(0.05, 0.28), at + j * r.uniform(0.03, 0.09), pan)
    for _k in range(3):
        m = N(4.0)
        f = r.uniform(110, 200)
        y = nota(m, curva(m, (0, f), (0.3, f * 1.5), (0.7, f * 1.1), (1, f * 0.8)), 0.01) * np.hanning(m)
        gira(x, eco(r, y, 1.3, 1.3, 600) * 0.13, G * r.random(), r.random())
    return x


@suono("amb_p_casco", 1, 0.05)
def _(r):   # LE LUNE: non c'e' aria: solo il tuo respiro nel casco e la pompa dell'ossigeno
    n = N(G)
    x = np.array([fisso(r, n, 120) * 0.12 + fisso(r, n, 240) * 0.05 + rumore(r, n, 300, 900) * 0.05] * 2)
    for k in range(4):
        d = r.uniform(0.9, 1.1)
        for dt, lungo, hi, v in ((0.0, 1.5 * d, 2600, 0.55), (1.9, 1.9 * d, 1500, 0.45)):   # dentro, fuori
            m = N(lungo)
            y = gola(rumore(r, m, 250, hi), (520, 160, 1), (1400, 260, 0.7), (2500, 400, 0.4)) * np.hanning(m) ** 0.8
            gira(x, y / (np.abs(y).max() + 1e-9) * v, k * 4.5 + dt, 0.5)
    return x


# ================================================================ i versi e i rumori lontani
def lontano(r, x, coda=0.7, quanto=0.9, hi=2200):
    return eco(r, x, coda, quanto, hi, ((0.13, 0.3), (0.31, 0.2)))


@suono("amv_corvo", 3, 0.14)
def _(r):   # il corvo della cenere: tre gracchi stanchi
    x = np.zeros(N(2.8))
    f = r.uniform(420, 520)
    for k in range(r.integers(2, 5)):
        m = N(r.uniform(0.24, 0.34))
        y = sega(m, f * curva(m, (0, 0.85), (0.25, 1.1), (1, 0.75)), r, 0.25) + rumore(r, m, 700, 3000) * 0.5
        metti(x, gola(y, (1100, 220, 1), (1750, 260, 0.8), (3000, 400, 0.3)) * colpo(m, 0.02, 0.13) * r.uniform(0.7, 1), 0.05 + k * r.uniform(0.38, 0.46))
    return lontano(r, x, 0.5, 0.7, 2600)


@suono("amv_lamiera", 3, 0.13)
def _(r):   # una lamiera enorme che si piega
    n = N(3.4)
    f = r.uniform(90, 170)
    y = sega(n, f * curva(n, (0, 1), (0.3, 1.3), (0.6, 1.1), (1, 0.8)), r, 0.35)
    y = gola(y, (f * 3, 40, 1), (f * 5.3, 60, 0.8), (f * 8.9, 80, 0.5), (f * 14, 120, 0.3)) * curva(n, (0, 0), (0.1, 1), (0.5, 0.6), (0.75, 0))
    m = modi(r, n, [(f * 2.1, 0.5, 0.5), (f * 4.7, 0.3, 0.3), (f * 9, 0.2, 0.15)], r.uniform(1.8, 2.3))
    return lontano(r, y / np.abs(y).max() + m * 0.5, 0.8, 1.0, 1800)


@suono("amv_vetro", 3, 0.09)
def _(r):   # il deserto di vetro che tintinna
    x = np.zeros(N(3.2))
    for _k in range(r.integers(5, 11)):
        m = N(1.6)
        b = r.uniform(1700, 4200)
        metti(x, modi(r, m, [(b, 0.5, 0.35), (b * 1.71, 0.3, 0.2), (b * 2.93, 0.15, 0.1)]) * r.uniform(0.2, 1), 1.3 * r.random() ** 1.4)
    return lontano(r, x, 0.9, 0.7, 5000)


@suono("amv_giungla", 4, 0.12)
def _(r):   # uccelli che nessuno ha mai visto
    x = np.zeros(N(2.6))
    f, tipo = r.uniform(700, 1300), r.integers(0, 3)
    for k in range(r.integers(3, 7)):
        m = N([0.16, 0.30, 0.09][tipo])
        c = [curva(m, (0, 1), (0.5, 1.7), (1, 1.2)), curva(m, (0, 1.6), (0.3, 1), (1, 1.35)), curva(m, (0, 1.1), (1, 1.5))][tipo]
        y = nota(m, f * c * (1 + 0.05 * k), 0.012, 28) + 0.3 * nota(m, 2 * f * c * (1 + 0.05 * k))
        metti(x, y * np.hanning(m) ** 0.7, 0.05 + k * [0.27, 0.42, 0.15][tipo])
    return lontano(r, x, 0.5, 0.8, 3500)


@suono("amv_bestione", 3, 0.17)
def _(r):   # qualcosa di grande come una nave, oltre gli alberi
    n = N(4.5)
    f = r.uniform(62, 88)
    fr = f * curva(n, (0, 0.9), (0.2, 1.35), (0.5, 1.2), (0.8, 0.8), (1, 0.7))
    y = sega(n, fr, r, 0.12) + 0.6 * sega(n, fr * 1.505, r, 0.1)
    y = gola(y, (240, 70, 1), (520, 110, 0.9), (1150, 200, 0.4)) * curva(n, (0, 0), (0.12, 1), (0.45, 0.8), (0.75, 0.1), (1, 0))
    return lontano(r, satura(y / np.abs(y).max(), 1.6), 1.2, 1.1, 1400)


@suono("amv_ghiaccio", 4, 0.15)
def _(r):   # la lastra che si spacca: il fischio che scende e corre sul lago
    n = N(2.6)
    t = T(n)
    f = r.uniform(180, 260) + r.uniform(1800, 2800) * np.exp(-t / r.uniform(0.035, 0.07))
    y = nota(n, f) * colpo(n, 0.001, 0.16) + rumore(r, n, 1500, 9000) * colpo(n, 0.0003, 0.012) * 0.8 + botta(n, 150, 70, 0.03, 0.12) * 0.7
    for _k in range(r.integers(1, 4)):
        q = r.uniform(0.15, 0.8)
        y += modi(r, n, [(r.uniform(700, 1500), 0.35, 0.05), (r.uniform(1800, 3000), 0.2, 0.03)], q)
    return lontano(r, y, 1.0, 1.0, 2600)


@suono("amv_ululato", 3, 0.13)
def _(r):   # chi caccia di notte
    n = N(4.2)
    f = r.uniform(300, 400)
    fr = f * curva(n, (0, 0.8), (0.12, 1.25), (0.55, 1.3), (0.75, 1.05), (1, 0.75))
    y = nota(n, fr, 0.009, 5.5) + 0.45 * nota(n, fr * 2, 0.009, 5.5) + 0.2 * nota(n, fr * 3, 0.009, 5.5) + rumore(r, n, 400, 1500) * 0.06
    return lontano(r, y * curva(n, (0, 0), (0.1, 0.8), (0.4, 1), (0.7, 0.5), (0.82, 0), (1, 0)), 1.1, 1.0, 1800)


@suono("amv_rana", 3, 0.13)
def _(r):   # la cosa che gracida nella palude
    x = np.zeros(N(2.6))
    f, passo = r.uniform(75, 120), r.uniform(0.45, 0.65)
    for k in range(r.integers(2, 5)):
        m = N(0.33)
        y = gola(sega(m, f * curva(m, (0, 0.9), (1, 1.15)), r, 0.1), (380, 80, 1), (820, 120, 0.7), (1500, 200, 0.3)) * np.maximum(nota(m, 31), 0) ** 0.5
        metti(x, y / np.abs(y).max() * np.hanning(m) ** 0.5, 0.05 + k * passo)
    return lontano(r, x, 0.4, 0.6, 2000)


@suono("amv_sbuffo", 3, 0.18)
def _(r):   # il vulcano che sputa
    n = N(4.0)
    y = botta(n, 85, 45, 0.08, 0.4) * 1.1 + bande(r, n, [(60, 320, 1.5, 0.02, 0.7), (300, 1500, 0.8, 0.03, 0.4), (1500, 6000, 0.25, 0.08, 0.3)])
    for _k in range(18):   # i sassi che ricadono
        m = N(0.12)
        metti(y, modi(r, m, [(r.uniform(300, 900), 0.4, 0.015)]) * r.uniform(0.1, 0.5), 0.8 + 2.4 * r.random())
    return lontano(r, y, 1.3, 1.0, 1300)


@suono("amv_sussurro", 4, 0.09)
def _(r):   # SELVA: gli alberi parlano di te, senza parole
    x = np.zeros(N(2.8))
    at = 0.05
    for _k in range(r.integers(5, 9)):
        m = N(r.uniform(0.12, 0.34))
        a, b = [(500, 1500), (350, 2200), (700, 1200), (450, 900)][r.integers(0, 4)]
        y = gola(rumore(r, m, 300, 7000), (a, 90, 1), (b, 140, 0.9), (3200, 500, 0.35)) + rumore(r, m, 4500, 9000) * 0.08 * r.random()
        metti(x, y / np.abs(y).max() * np.hanning(m) * r.uniform(0.5, 1), at)
        at += m / SR * r.uniform(0.75, 1.3)
    return lontano(r, x, 0.6, 0.9, 5000)


@suono("amv_ossa", 3, 0.13)
def _(r):   # ossa che battono: qualcuno cammina dentro lo scheletro
    x = np.zeros(N(2.4))
    b, at = r.uniform(420, 700), 0.03
    for k in range(r.integers(7, 14)):
        m = N(0.25)
        metti(x, modi(r, m, [(b, 0.6, 0.022), (b * 2.4, 0.4, 0.014), (b * 4.2, 0.25, 0.008)], 0, 0.08) * r.uniform(0.4, 1), at)
        at += r.uniform(0.06, 0.14) * (1 + 0.05 * k)
    return lontano(r, x, 0.7, 0.9, 2600)


@suono("amv_gabbiano", 3, 0.12)
def _(r):   # gli uccelli del mare
    x = np.zeros(N(2.8))
    f = r.uniform(850, 1100)
    for k in range(r.integers(3, 7)):
        m = N(r.uniform(0.22, 0.36))
        y = sega(m, f * curva(m, (0, 0.8), (0.25, 1.35), (1, 0.9)), r, 0.04)
        metti(x, gola(y, (1500, 300, 1), (2600, 400, 0.7)) * np.hanning(m) ** 0.6, 0.05 + k * 0.36)
    return lontano(r, x, 0.4, 0.6, 3500)


@suono("amv_balena", 3, 0.14)
def _(r):   # quello che dorme nella fossa
    n = N(5.0)
    f = r.uniform(95, 150)
    fr = f * curva(n, (0, 1), (0.25, 1.9), (0.5, 1.3), (0.7, 1.6), (1, 0.8))
    y = nota(n, fr, 0.006, 4) + 0.5 * nota(n, fr * 2.01, 0.006, 4) + 0.25 * nota(n, fr * 3.02)
    return lontano(r, y * curva(n, (0, 0), (0.15, 1), (0.55, 0.7), (0.8, 0), (1, 0)), 1.6, 1.3, 1100)


@suono("amv_aurora", 3, 0.08)
def _(r):   # AURORA: la luce che canta
    n = N(5.5)
    x = np.zeros(n)
    b = r.choice([523.3, 587.3, 659.3])
    for k, f in enumerate((1, 1.5, 2, 2.997, 4.01)):
        x += nota(n, b * f * curva(n, (0, 0.995), (0.5, 1.004), (1, 0.998)), 0.003, 3 + k) * curva(n, (0, 0), (0.15 + 0.12 * k, 1 / (1 + k)), (0.8, 0.1), (0.9, 0), (1, 0))
    return lontano(r, x, 1.4, 1.0, 5000)


@suono("amv_grillo", 3, 0.07)
def _(r):   # le notti tranquille
    x = np.zeros(N(2.6))
    f = r.uniform(3600, 4600)
    for k in range(r.integers(4, 7)):
        m = N(0.2)
        metti(x, nota(m, f) * np.maximum(nota(m, 32), 0) * np.hanning(m), 0.03 + k * 0.38)
    return eco(r, x, 0.15, 0.4, 5000)


if __name__ == "__main__":
    dove = sys.argv[1]
    os.makedirs(dove, exist_ok=True)
    resto = sys.argv[2:]
    parte, quante = 0, 1
    if resto[:1] == ["--parte"]:
        parte, quante = map(int, resto[1].split("/"))
        resto = []
    for i, (nome, (quanti, forza, f)) in enumerate(SUONI.items()):
        if (resto and nome not in resto) or i % quante != parte:
            continue
        for v in range(1, quanti + 1):
            r = np.random.default_rng(zlib.crc32((nome + str(v)).encode()))
            x = finito(f(r), forza, nome.startswith("amb_"))
            with wave.open(os.path.join(dove, nome + ("_%d" % v if v > 1 else "") + ".wav"), "wb") as w:
                w.setnchannels(x.shape[0])
                w.setsampwidth(2)
                w.setframerate(SR)
                w.writeframes((x.T * 32767).astype("<i2").tobytes())
    print("scritti in", dove, parte)

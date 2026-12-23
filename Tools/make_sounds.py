# EYE IN THE SKY - (Claude di Manu) i suoni del gioco, sintetizzati da zero (nessun file scaricato).
#
# 1) python Tools/make_sounds.py CARTELLA [nome ...]    -> scrive i .wav (serve solo numpy); coi nomi rifa' solo quelli
# 2) (editor chiuso) EYE_WAV=CARTELLA UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript
#        -script="Tools/make_sounds.py" -unattended -nop4    -> importa tutti i .wav della cartella in /Game/Audio come S_<nome>
#
# Le VERSIONI: shot_rifle, shot_rifle_2, shot_rifle_3... Il gioco (Terra/EyeSfx) ne pesca una diversa ogni volta.
# Regola per tutti: niente sotto i 35 Hz (le casse non lo suonano e ruba volume al resto) e la forza dove l'orecchio sente
# (100-4000 Hz). La pioggia e il tuono stanno in make_rain_sounds.py.
import os
import sys

if os.environ.get("EYE_WAV"):
    import unreal
    folder = os.environ["EYE_WAV"]
    for f in sorted(os.listdir(folder)):
        if not f.endswith(".wav"):
            continue
        nm = f[:-4]
        t = unreal.AssetImportTask()
        for k, v in (("filename", os.path.join(folder, f)), ("destination_path", "/Game/Audio"), ("destination_name", "S_" + nm),
                     ("automated", True), ("replace_existing", True), ("save", False)):
            t.set_editor_property(k, v)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        s = unreal.EditorAssetLibrary.load_asset("/Game/Audio/S_" + nm)
        s.set_editor_property("looping", nm.startswith("amb_"))
        unreal.EditorAssetLibrary.save_asset("/Game/Audio/S_" + nm, False)
        unreal.log_warning("SUONO importato: " + nm)
    sys.exit(0)

import wave
import zlib

import numpy as np

SR = 44100
SUONI = {}   # nome -> (quante versioni, forza, funzione)


def suono(nome, quanti=1, forza=0.25):
    """forza = quanto e' forte nel punto piu' forte (50 ms, pesato come l'orecchio)."""
    def d(f):
        SUONI[nome] = (quanti, forza, f)
        return f
    return d


# ---------------------------------------------------------------- i mattoni
def N(s):
    return int(s * SR)


def T(n):
    return np.arange(n) / SR


def rumore(r, n, lo, hi, tilt=0.0):
    """rumore filtrato fra lo e hi (periodico: se dura quanto il giro, si chiude senza scatti)"""
    f = np.fft.rfftfreq(n, 1 / SR)
    s = np.fft.rfft(r.standard_normal(n))
    g = 1 / np.sqrt(1 + (lo / np.maximum(f, 0.5)) ** 8) / np.sqrt(1 + (f / hi) ** 6) * np.maximum(f / 1000, 0.02) ** tilt
    x = np.fft.irfft(s * g, n)
    return x / (np.sqrt((x ** 2).mean()) * 3 + 1e-9)


def colpo(n, a, d, ritardo=0.0):
    """inviluppo: sale in a secondi, poi cala (d = tempo per scendere a un terzo)"""
    t = T(n) - ritardo
    return np.where(t < 0, 0, np.minimum(1, t / max(a, 1e-4)) * np.exp(-np.maximum(t - a, 0) / d))


def bande(r, n, L):
    """tante strisce di rumore, ognuna col suo calo: gli acuti muoiono prima dei bassi, come nella realta'"""
    x = np.zeros(n)
    for lo, hi, vol, a, d in L:
        x += rumore(r, n, lo, hi) * colpo(n, a, d) * vol
    return x


def botta(n, f0, f1, tau, d, ritardo=0.0):
    """il pugno: una nota che cade da f0 a f1"""
    t = np.maximum(T(n) - ritardo, 0)
    return np.sin(2 * np.pi * (f1 * t + (f0 - f1) * tau * (1 - np.exp(-t / tau)))) * colpo(n, 0.0012, d, ritardo)


def modi(r, n, L, ritardo=0.0, storto=0.03):
    """un oggetto che risuona (metallo, vetro, pietra): L = (frequenza, volume, calo)"""
    t = np.maximum(T(n) - ritardo, 0)
    x = np.zeros(n)
    for f, v, d in L:
        x += np.sin(2 * np.pi * f * (1 + r.uniform(-storto, storto)) * t + r.uniform(0, 1.5)) * np.exp(-t / d) * v
    x *= (T(n) >= ritardo)
    k = N(0.0006)
    i = N(ritardo)
    x[i:i + k] *= np.linspace(0, 1, k)[: max(0, min(k, n - i))]
    return x


def metti(x, y, quando):
    i = N(quando)
    m = min(len(y), len(x) - i)
    if m > 0:
        x[i:i + m] += y[:m]
    return x


def schegge(r, n, quante, da, a, lo, hi, vol, lungo=(0.002, 0.012)):
    """pezzetti che ricadono"""
    x = np.zeros(n)
    for _ in range(quante):
        at = da + (a - da) * r.random() ** 1.6
        m = N(0.06)
        fr = np.exp(r.uniform(np.log(lo), np.log(hi)))
        g = rumore(r, m, fr * 0.6, fr * 1.6) * colpo(m, 0.0004, r.uniform(*lungo)) + modi(r, m, [(fr, 0.6, r.uniform(*lungo))])
        metti(x, g * r.uniform(0.15, 1) ** 1.5 * vol * (1 - 0.6 * (at - da) / max(a - da, 0.01)), at)
    return x


def satura(x, g):
    return np.tanh(x * g) / np.tanh(g)


def taglia(x, lo=None, hi=None):
    f = np.fft.rfftfreq(len(x), 1 / SR)
    s = np.fft.rfft(x)
    if lo:
        s = s / np.sqrt(1 + (lo / np.maximum(f, 0.1)) ** 8)
    if hi:
        s = s / np.sqrt(1 + (f / hi) ** 4)
    return np.fft.irfft(s, len(x))


def eco(r, x, dura, quanto, hi=2500, rimbalzi=()):
    """la coda all'aperto: rimbalzi netti e poi un alone che si spegne (gli acuti prima)"""
    n = len(x)
    m = N(dura * 3)
    ir = bande(r, m, [(90, 500, 1.0, 0.03, dura), (500, hi, 0.7, 0.02, dura * 0.45)]) / np.sqrt(N(dura)) * 1.4
    for dt, v in rimbalzi:
        k = N(dt)
        ir[k:k + 40] += rumore(r, 40, 200, 3000) * v * 1.2
    k = n + m
    y = np.fft.irfft(np.fft.rfft(x, k) * np.fft.rfft(ir, k), k)[:n]
    return x + y * quanto


def soffio(r, n, freq, q=1.5):
    """rumore in una banda che si sposta (freq = una frequenza per campione): fischi, fruscii, motori che passano"""
    x = r.standard_normal(n)
    y = np.empty(n)
    lo = ba = 0.0
    g = 2 * np.sin(np.pi * np.clip(freq, 20, 9000) / SR)
    k = 1 / q
    for i in range(n):
        lo += g[i] * ba
        hi = x[i] - lo - k * ba
        ba += g[i] * hi
        y[i] = ba
    return y / (np.sqrt((y ** 2).mean()) * 3 + 1e-9)


def scatto(r, n, quando, vol=1.0, tono=1.0, calo=1.0):
    """un clac di metallo piccolo (armi, serrature)"""
    x = modi(r, n, [(1850 * tono, 0.7, 0.012 * calo), (2900 * tono, 0.6, 0.009 * calo), (4300 * tono, 0.45, 0.007 * calo),
                    (6900 * tono, 0.25, 0.004 * calo), (620 * tono, 0.5, 0.014 * calo)], quando, 0.06)
    return (x + rumore(r, n, 1500, 8000) * colpo(n, 0.0003, 0.0035, quando) * 1.1) * vol


def orecchio(x):
    """quanto e' forte per l'orecchio (curva A), al massimo su 50 ms"""
    f = np.fft.rfftfreq(len(x), 1 / SR)
    f2 = f ** 2
    a = 12194 ** 2 * f2 ** 2 / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2) + 1e-9) * 1.2589
    y = np.fft.irfft(np.fft.rfft(x) * a, len(x))
    k = min(N(0.05), len(x))
    c = np.cumsum(np.concatenate([[0], y ** 2]))
    return np.sqrt(((c[k:] - c[:-k]) / k).max())


def finito(x, forza, giro=False):
    x = np.atleast_2d(x)
    out = []
    n = x.shape[1]
    for c in x:
        if giro:
            f = np.fft.rfftfreq(n, 1 / SR)
            c = np.fft.irfft(np.fft.rfft(c) * (f > 30), n)
        else:
            c = taglia(np.concatenate([np.zeros(400), c, np.zeros(400)]), 35)[400:400 + n]
            c[:20] *= np.linspace(0, 1, 20)
            k = min(N(0.25), n // 4)
            c[-k:] *= np.linspace(1, 0, k) ** 1.5
        out.append(c)
    x = np.array(out)
    x = x / np.abs(x).max()
    for _ in range(6):   # si porta alla forza voluta; se le punte escono, si arrotondano (come fa un limitatore)
        x = x * (forza / max(orecchio(x.mean(0)), 1e-6))
        p = np.abs(x).max()
        if p <= 0.92:
            break
        x = np.tanh(x * 1.25) / np.tanh(1.25 * max(p, 1)) * 0.92
    return np.clip(x, -0.95, 0.95)


# ---------------------------------------------------------------- le armi
@suono("shot_rifle", 4, 0.30)
def _(r):
    n = N(1.1)
    x = bande(r, n, [(1800, 9000, 1.3, 0.0003, 0.007), (400, 2600, 1.5, 0.0006, 0.024), (120, 700, 1.4, 0.001, 0.05)])
    x += botta(n, r.uniform(190, 220), 78, 0.02, 0.05) * 1.5
    x = satura(x, 2.6)
    x += scatto(r, n, r.uniform(0.045, 0.055), 0.16) + scatto(r, n, r.uniform(0.075, 0.09), 0.1, 1.2)
    return eco(r, x, 0.22, 0.5, 2600, ((0.075, 0.5), (0.16, 0.35), (0.27, 0.2)))


@suono("shot_pistol", 4, 0.27)
def _(r):
    n = N(0.9)
    x = bande(r, n, [(2200, 9000, 1.2, 0.0003, 0.006), (500, 3000, 1.6, 0.0005, 0.017), (160, 800, 1.0, 0.001, 0.034)])
    x += botta(n, r.uniform(240, 270), 105, 0.016, 0.034) * 1.3
    x = satura(x, 2.4) + scatto(r, n, r.uniform(0.03, 0.04), 0.2, 1.15)
    return eco(r, x, 0.16, 0.42, 3000, ((0.06, 0.45), (0.13, 0.25)))


@suono("shot_shotgun", 4, 0.34)
def _(r):
    n = N(1.6)
    x = bande(r, n, [(1200, 7000, 1.2, 0.0004, 0.012), (250, 1800, 1.7, 0.0008, 0.045), (80, 500, 1.8, 0.0015, 0.095)])
    x += botta(n, r.uniform(150, 175), 58, 0.03, 0.095) * 1.9
    x += botta(n, 320, 120, 0.02, 0.04) * 0.6
    x = satura(x, 3.0)
    return eco(r, x, 0.34, 0.6, 2200, ((0.085, 0.55), (0.19, 0.4), (0.33, 0.25)))


@suono("shot_enemy", 4, 0.26)
def _(r):   # il fucile degli altri: piu' secco e di ferro, si riconosce dal proprio
    n = N(1.0)
    x = bande(r, n, [(1500, 6000, 1.0, 0.0004, 0.009), (300, 1900, 1.5, 0.0008, 0.03), (120, 500, 1.0, 0.0015, 0.05)])
    x += botta(n, r.uniform(150, 175), 90, 0.02, 0.045) * 1.2
    x += modi(r, n, [(510, 0.5, 0.035), (980, 0.4, 0.026), (1630, 0.25, 0.018)])
    return eco(r, satura(x, 2.2), 0.26, 0.6, 1900, ((0.09, 0.5), (0.21, 0.35)))


@suono("naval_gun", 3, 0.38)
def _(r):   # i cannoni delle navi: il colpo, il corpo, e il rotolare via
    n = N(5.0)
    x = bande(r, n, [(900, 6000, 1.0, 0.0006, 0.022), (180, 1300, 1.7, 0.002, 0.12), (60, 380, 2.0, 0.004, 0.42)])
    x += botta(n, r.uniform(120, 140), 46, 0.06, 0.32) * 2.2 + botta(n, 240, 92, 0.05, 0.12) * 0.9
    x = satura(x, 3.2)
    rot = rumore(r, n, 55, 420) * sum(v * np.exp(-((T(n) - c) / w) ** 2) for c, v, w in ((0.7, 0.35, 0.3), (1.5, 0.26, 0.45), (2.6, 0.16, 0.7)))
    return eco(r, x + rot, 0.8, 0.6, 1500, ((0.14, 0.45), (0.34, 0.35), (0.61, 0.25)))


@suono("flak", 3, 0.30)
def _(r):   # lo scoppio in quota
    n = N(2.4)
    x = bande(r, n, [(700, 3500, 1.1, 0.0008, 0.02), (180, 1100, 1.7, 0.002, 0.075), (80, 380, 1.4, 0.003, 0.2)])
    x += botta(n, r.uniform(170, 200), 72, 0.03, 0.12) * 1.5
    return eco(r, satura(x, 2.6), 0.5, 0.7, 1500, ((0.12, 0.4), (0.29, 0.3)))


@suono("air_guns", 2, 0.24)
def _(r):   # una raffica della contraerea
    n = N(2.8)
    x = np.zeros(n)
    t = 0.02
    while t < 1.5:
        m = N(0.3)
        c = bande(r, m, [(1100, 5000, 0.9, 0.0005, 0.008), (250, 1500, 1.6, 0.001, 0.03), (100, 450, 1.3, 0.002, 0.055)])
        c += botta(m, r.uniform(165, 185), 80, 0.02, 0.05) * 1.3
        metti(x, satura(c, 2.4) * r.uniform(0.85, 1), t)
        t += r.uniform(0.098, 0.112)
    return eco(r, x, 0.4, 0.55, 1700, ((0.13, 0.35),))


# ---------------------------------------------------------------- le esplosioni
def scoppia(r, n, grande=1.0, sassi=70):
    x = bande(r, n, [(1200, 8000, 1.2, 0.0005, 0.018), (300, 2400, 1.8, 0.002, 0.11 * grande), (110, 700, 2.0, 0.004, 0.3 * grande), (50, 260, 1.8, 0.006, 0.55 * grande)])
    x += botta(n, r.uniform(140, 165), 48, 0.05 * grande, 0.3 * grande) * 2.0 + botta(n, 290, 105, 0.04, 0.12) * 0.9
    x = satura(x, 3.2)
    # il fuoco che ribolle: ruvido, non liscio
    rib = np.maximum(rumore(r, n, 9, 40), 0) * 2.2
    x += rumore(r, n, 150, 1500) * rib * colpo(n, 0.05, 0.42 * grande) * 0.8
    if sassi:
        x += schegge(r, n, sassi, 0.18, min(2.4, n / SR - 0.1), 500, 4500, 0.30)
    return x


@suono("explosion_near", 4, 0.40)
def _(r):
    return eco(r, scoppia(r, N(4.2), r.uniform(0.9, 1.15)), 0.7, 0.45, 1800, ((0.11, 0.35), (0.27, 0.25)))


@suono("explosion_far", 4, 0.24)
def _(r):   # da lontano: niente schiocco, il corpo tondo e il rotolio fra i palazzi
    n = N(4.8)
    x = taglia(scoppia(r, n, 1.15, 0), None, 620)
    x = np.convolve(x, np.hanning(N(0.012)) / N(0.006), "same")
    t = T(n)
    for _k in range(4):
        c = r.uniform(0.35, 2.6)
        x += rumore(r, n, 70, 480) * np.exp(-((t - c) / r.uniform(0.15, 0.5)) ** 2) * 0.32 / (0.6 + c)
    return eco(r, satura(x, 1.8), 0.9, 0.8, 900, ((0.2, 0.3), (0.46, 0.25)))


@suono("collapse", 2, 0.32)
def _(r):   # viene giu' un palazzo
    n = N(5.0)
    t = T(n)
    onda = np.exp(-((t - 1.3) / 1.1) ** 2) + 0.35 * np.exp(-t / 1.8)
    x = (rumore(r, n, 60, 420) * 1.6 + rumore(r, n, 300, 1800) * 0.7) * onda * (0.6 + np.maximum(rumore(r, n, 4, 22), 0) * 1.8)
    for _k in range(26):
        m = N(0.5)
        c = botta(m, r.uniform(110, 220), r.uniform(50, 85), 0.03, r.uniform(0.05, 0.14)) + bande(r, m, [(250, 2200, 1.0, 0.001, 0.03)])
        metti(x, c * r.uniform(0.25, 0.9), 0.05 + 3.2 * r.random() ** 1.3)
    x += schegge(r, n, 170, 0.1, 4.4, 400, 4200, 0.35)
    return eco(r, satura(x, 1.6), 0.6, 0.4, 1600)


# ---------------------------------------------------------------- i colpi sulle cose
def ferro(r, base, quanti, vol=1.0, calo=0.12):
    rap = [1, 1.52, 2.17, 2.74, 3.61, 4.42, 5.38, 6.7]
    return [(base * k * r.uniform(0.96, 1.04), vol / (1 + 0.45 * i) * r.uniform(0.5, 1), calo / (1 + 0.55 * i) * r.uniform(0.7, 1.3)) for i, k in enumerate(rap[:quanti])]


@suono("impact_metal", 5, 0.20)
def _(r):
    n = N(0.55)
    x = modi(r, n, ferro(r, r.uniform(620, 1050), 7, 0.8, 0.09))
    return x + bande(r, n, [(2000, 9000, 1.5, 0.0003, 0.005), (300, 1500, 0.8, 0.0006, 0.012)]) + botta(n, 260, 140, 0.01, 0.02) * 0.6


@suono("metal_break", 5, 0.26)
def _(r):   # la lamiera che si strappa e cade a pezzi
    n = N(1.15)
    x = botta(n, r.uniform(190, 230), 85, 0.02, 0.07) * 1.2 + bande(r, n, [(1500, 8000, 1.2, 0.0004, 0.014), (300, 2200, 1.3, 0.001, 0.05)])
    for _k in range(r.integers(4, 7)):
        m = N(0.6)
        c = modi(r, m, ferro(r, r.uniform(300, 900), 6, 0.55, 0.11)) + rumore(r, m, 1200, 7000) * colpo(m, 0.0004, 0.007) * 0.7
        metti(x, c * r.uniform(0.35, 0.9), 0.42 * r.random() ** 1.5)
    strappo = rumore(r, n, 900, 4500) * np.maximum(rumore(r, n, 25, 110), 0) * 2.4 * colpo(n, 0.01, 0.11)
    return satura(x + strappo * 0.8, 1.5) + schegge(r, n, 16, 0.2, 0.95, 1800, 6500, 0.28)


@suono("block_break", 5, 0.26)
def _(r):   # muratura che si sbriciola
    n = N(1.0)
    x = botta(n, r.uniform(150, 190), 72, 0.02, 0.06) * 1.3 + bande(r, n, [(900, 5000, 1.2, 0.0005, 0.012), (200, 1500, 1.7, 0.001, 0.05)])
    crepa = rumore(r, n, 350, 3200) * np.maximum(rumore(r, n, 30, 140), 0) * 2.4 * colpo(n, 0.006, 0.12)
    return satura(x + crepa, 1.8) + schegge(r, n, 34, 0.08, 0.85, 600, 4200, 0.42)


@suono("impact_stone", 5, 0.19)
def _(r):
    n = N(0.42)
    x = bande(r, n, [(1500, 8000, 1.4, 0.0003, 0.006), (400, 2200, 1.1, 0.0006, 0.014)]) + modi(r, n, [(r.uniform(900, 1400), 0.5, 0.012), (r.uniform(2100, 2900), 0.4, 0.008)])
    return x + botta(n, 230, 120, 0.01, 0.018) * 0.6 + schegge(r, n, 10, 0.03, 0.34, 1200, 5500, 0.4)


@suono("impact_dirt", 4, 0.18)
def _(r):
    n = N(0.36)
    x = bande(r, n, [(150, 900, 1.8, 0.0012, 0.03), (900, 4000, 0.6, 0.0008, 0.014)]) + botta(n, 170, 85, 0.015, 0.035) * 0.9
    return x + schegge(r, n, 14, 0.03, 0.3, 700, 2600, 0.24)


@suono("impact_flesh", 4, 0.18)
def _(r):
    n = N(0.32)
    x = bande(r, n, [(120, 700, 1.7, 0.0015, 0.03), (700, 2600, 0.7, 0.001, 0.018)]) + botta(n, r.uniform(190, 230), 90, 0.015, 0.04) * 1.2
    um = soffio(r, n, 500 + 900 * np.exp(-T(n) / 0.05), 2.5) * colpo(n, 0.008, 0.035)
    return satura(x + um * 0.8, 1.6)


@suono("glass_hit", 4, 0.20)
def _(r):
    n = N(0.95)
    x = bande(r, n, [(3000, 11000, 1.3, 0.0002, 0.006), (900, 3000, 0.6, 0.0005, 0.012)])
    for _k in range(r.integers(9, 14)):
        m = N(0.4)
        b = r.uniform(2300, 6200)
        c = modi(r, m, [(b, 0.6, r.uniform(0.02, 0.08)), (b * 1.51, 0.4, 0.035), (b * 2.23, 0.25, 0.02)])
        metti(x, c * r.uniform(0.25, 0.8), 0.55 * r.random() ** 1.7)
    return x


@suono("kick_hit", 3, 0.24)
def _(r):
    n = N(0.36)
    x = botta(n, r.uniform(210, 250), 78, 0.02, 0.06) * 1.7 + bande(r, n, [(300, 1900, 1.2, 0.0008, 0.02), (1900, 6000, 0.5, 0.0004, 0.006)])
    return satura(x, 2.2)


@suono("grenade_bounce", 3, 0.17)
def _(r):
    n = N(0.4)
    x = modi(r, n, ferro(r, r.uniform(1050, 1400), 5, 0.8, 0.035)) + bande(r, n, [(300, 1400, 0.9, 0.0008, 0.014)])
    metti(x, x[:N(0.2)] * 0.35, r.uniform(0.1, 0.14))
    return x


# ---------------------------------------------------------------- i passi: tacco e punta
def passo(r, f, dist=(0.05, 0.085)):
    n = N(0.34)
    x = np.zeros(n)
    metti(x, f(r, N(0.24)), 0.002)
    metti(x, f(r, N(0.22)) * r.uniform(0.4, 0.62), r.uniform(*dist))
    return x


@suono("step_stone", 5, 0.10)
def _(r):
    return passo(r, lambda r, m: botta(m, r.uniform(150, 190), 88, 0.012, 0.02) * 0.9 + bande(r, m, [(350, 1700, 1.0, 0.001, 0.011), (1800, 6500, 0.7, 0.0005, 0.005)])
                 + rumore(r, m, 2500, 8000) * colpo(m, 0.012, 0.03) * 0.16)


@suono("step_metal", 5, 0.11)
def _(r):
    return passo(r, lambda r, m: modi(r, m, [(215, 0.7, 0.05), (395, 0.55, 0.045), (740, 0.4, 0.032), (1280, 0.28, 0.022), (2350, 0.16, 0.012)], 0, 0.05)
                 + bande(r, m, [(600, 4500, 0.9, 0.0006, 0.007)]))


@suono("step_soft", 5, 0.08)
def _(r):
    return passo(r, lambda r, m: bande(r, m, [(90, 520, 1.6, 0.004, 0.028), (600, 2800, 0.5, 0.005, 0.02)])
                 + rumore(r, m, 2200, 7000) * np.maximum(rumore(r, m, 40, 200), 0) * colpo(m, 0.01, 0.035) * 0.7)


@suono("step_flesh", 4, 0.10)
def _(r):
    return passo(r, lambda r, m: bande(r, m, [(110, 600, 1.5, 0.003, 0.028)]) + soffio(r, m, 380 + 1100 * (1 - np.exp(-T(m) / 0.05)), 3) * colpo(m, 0.012, 0.03) * 0.9)


@suono("step_water", 5, 0.12)
def _(r):
    def f(r, m):
        x = bande(r, m, [(250, 1500, 1.2, 0.004, 0.035), (1500, 7000, 0.8, 0.006, 0.05)])
        for _k in range(6):
            k = N(0.05)
            t = T(k)
            metti(x, np.sin(2 * np.pi * r.uniform(500, 1500) * t * (1 + t * 9)) * np.exp(-t / 0.012) * r.uniform(0.15, 0.5), 0.01 + 0.13 * r.random())
        return x
    return passo(r, f, (0.07, 0.11))


@suono("jump", 3, 0.10)
def _(r):   # la spinta e la stoffa
    n = N(0.34)
    t = T(n)
    return bande(r, n, [(110, 600, 1.0, 0.002, 0.025)]) + soffio(r, n, 700 + 1500 * np.exp(-((t - 0.09) / 0.06) ** 2), 1.2) * np.exp(-((t - 0.09) / 0.055) ** 2) * 0.8


@suono("land", 3, 0.17)
def _(r):
    n = N(0.5)
    x = botta(n, r.uniform(155, 185), 68, 0.02, 0.055) * 1.6 + bande(r, n, [(200, 1300, 1.3, 0.001, 0.025), (1500, 6000, 0.45, 0.0008, 0.01)])
    x = satura(x, 1.8)
    for _k in range(4):
        x += scatto(r, n, 0.03 + 0.14 * r.random(), 0.09, r.uniform(0.8, 1.3))   # l'equipaggiamento che sbatte
    return x


@suono("stomp", 3, 0.26)
def _(r):
    n = N(0.6)
    x = botta(n, r.uniform(165, 190), 55, 0.03, 0.1) * 2 + bande(r, n, [(150, 1100, 1.6, 0.001, 0.045), (1200, 5000, 0.6, 0.0006, 0.012)])
    return satura(x, 2.4) + schegge(r, n, 14, 0.06, 0.5, 600, 3500, 0.3)


@suono("slide", 1, 0.12)
def _(r):
    n = N(0.9)
    t = T(n)
    return (rumore(r, n, 500, 3200) + rumore(r, n, 180, 700) * 0.7) * (0.6 + 0.8 * np.maximum(rumore(r, n, 15, 60), 0)) * np.minimum(1, t / 0.05) * np.exp(-t / 0.35)


@suono("swing", 4, 0.13)
def _(r):   # il fendente
    n = N(0.36)
    t = T(n)
    g = np.exp(-((t - 0.13) / 0.05) ** 2)
    p = r.uniform(0.85, 1.15)
    return soffio(r, n, (380 + 1500 * g) * p, 2.2) * g + soffio(r, n, (900 + 3200 * g) * p, 1.5) * g * 0.4


# ---------------------------------------------------------------- mani e meccanica
@suono("pump", 2, 0.17)
def _(r):
    n = N(0.5)
    x = scatto(r, n, 0.01, 0.8, 0.75, 1.5) + scatto(r, n, 0.07, 0.5, 0.95) + scatto(r, n, r.uniform(0.21, 0.24), 1.0, 0.7, 1.6) + scatto(r, n, 0.262, 0.5, 1.1)
    x += rumore(r, n, 900, 4500) * (np.exp(-((T(n) - 0.045) / 0.025) ** 2) + np.exp(-((T(n) - 0.18) / 0.03) ** 2)) * 0.45
    return x + botta(n, 260, 140, 0.01, 0.02) * 0.5 + botta(n, 240, 130, 0.01, 0.025, 0.225) * 0.7


@suono("reload_mag", 2, 0.15)
def _(r):   # via il caricatore, dentro quello nuovo, una pacca
    n = N(0.62)
    x = scatto(r, n, 0.01, 0.6, 1.1) + rumore(r, n, 1200, 5000) * np.exp(-((T(n) - 0.07) / 0.035) ** 2) * 0.4
    x += scatto(r, n, 0.33, 1.0, 0.72, 1.5) + botta(n, 220, 120, 0.01, 0.025, 0.33) * 0.9 + scatto(r, n, 0.46, 0.55, 0.9)
    return x + rumore(r, n, 1000, 4500) * np.exp(-((T(n) - 0.28) / 0.03) ** 2) * 0.4


@suono("bolt", 2, 0.17)
def _(r):
    n = N(0.34)
    return scatto(r, n, 0.005, 0.8, 0.85, 1.3) + scatto(r, n, r.uniform(0.12, 0.14), 1.0, 0.75, 1.5) + rumore(r, n, 1500, 6000) * np.exp(-((T(n) - 0.08) / 0.03) ** 2) * 0.4


@suono("shell_in", 3, 0.13)
def _(r):
    n = N(0.2)
    return scatto(r, n, 0.004, 0.6, r.uniform(0.6, 0.75), 1.3) + scatto(r, n, r.uniform(0.045, 0.06), 0.8, r.uniform(0.85, 1)) + botta(n, 300, 180, 0.01, 0.015, 0.048) * 0.6


@suono("empty", 2, 0.11)
def _(r):
    n = N(0.11)
    return scatto(r, n, 0.003, 1.0, r.uniform(0.95, 1.1)) + scatto(r, n, 0.03, 0.35, 1.3)


@suono("pin", 1, 0.12)
def _(r):   # la spoletta
    n = N(0.5)
    return modi(r, n, [(3150, 0.6, 0.07), (4720, 0.4, 0.05), (6900, 0.25, 0.03)], 0.03) + scatto(r, n, 0.005, 0.5, 1.4) + scatto(r, n, 0.16, 0.6, 0.9)


@suono("weapon_switch", 3, 0.12)
def _(r):   # stoffa, cinghia, clac
    n = N(0.36)
    t = T(n)
    x = soffio(r, n, 900 + 900 * np.exp(-((t - 0.07) / 0.05) ** 2), 1.0) * np.exp(-((t - 0.07) / 0.05) ** 2) * 0.6
    return x + scatto(r, n, r.uniform(0.13, 0.17), 0.8, r.uniform(0.75, 0.95), 1.3) + scatto(r, n, 0.21, 0.35, 1.2)


@suono("build", 4, 0.19)
def _(r):   # un blocco che va a posto: toc, pieno
    n = N(0.4)
    b = r.uniform(0.92, 1.1)
    x = modi(r, n, [(205 * b, 1.0, 0.045), (430 * b, 0.7, 0.032), (820 * b, 0.4, 0.02), (1650 * b, 0.2, 0.01)]) + bande(r, n, [(900, 5500, 0.9, 0.0004, 0.006)])
    return x + schegge(r, n, 5, 0.04, 0.2, 1200, 3800, 0.16)


@suono("craft", 1, 0.18)
def _(r):   # tre martellate
    n = N(1.0)
    x = np.zeros(n)
    for at, v in ((0.02, 0.8), (0.27, 0.9), (0.52, 1.0)):
        m = N(0.45)
        metti(x, (modi(r, m, ferro(r, 780, 6, 0.8, 0.08)) + botta(m, 230, 120, 0.01, 0.03) + rumore(r, m, 2000, 8000) * colpo(m, 0.0003, 0.004)) * v, at)
    return x


@suono("crate_open", 1, 0.18)
def _(r):
    n = N(1.0)
    t = T(n)
    cig = np.sin(2 * np.pi * np.cumsum(260 + 120 * t + 30 * np.sin(2 * np.pi * 7 * t)) / SR)
    cig = np.sign(cig) * np.abs(cig) ** 0.4 * np.exp(-((t - 0.36) / 0.14) ** 2)
    x = scatto(r, n, 0.01, 1.0, 0.7, 1.6) + scatto(r, n, 0.09, 0.6, 0.9) + taglia(cig, 250, 2200) * 0.35
    return x + botta(n, 190, 85, 0.02, 0.06, 0.62) * 1.3 + rumore(r, n, 200, 1600) * colpo(n, 0.001, 0.03, 0.62)


@suono("coins", 3, 0.12)
def _(r):
    n = N(0.6)
    x = np.zeros(n)
    for _k in range(r.integers(4, 7)):
        m = N(0.35)
        b = r.uniform(3300, 5200)
        metti(x, modi(r, m, [(b, 0.6, 0.06), (b * 1.42, 0.45, 0.045), (b * 2.09, 0.25, 0.025)]) * r.uniform(0.4, 1), 0.22 * r.random())
    return x


# ---------------------------------------------------------------- i mezzi e i proiettili che passano
def passa(r, n, quando, svelto, f_vicino, f_lontano, q):
    """effetto di chi ti passa accanto: il tono scende, il volume e' una campana"""
    t = (T(n) - quando) / svelto
    dop = f_lontano + (f_vicino - f_lontano) * 0.5 * (1 - t / np.sqrt(1 + t * t))
    return soffio(r, n, dop, q) / (1 + t * t)


@suono("flyby", 4, 0.17)
def _(r):   # il proiettile che ti fischia accanto
    n = N(0.4)
    q = r.uniform(0.9, 1.15)
    x = passa(r, n, 0.08, 0.018, 6200 * q, 1500 * q, 6) + passa(r, n, 0.08, 0.03, 3000 * q, 800 * q, 3) * 0.6
    return x + rumore(r, n, 2500, 10000) * colpo(n, 0.0002, 0.002, 0.075) * 1.2


@suono("jet_pass", 3, 0.26)
def _(r):
    n = N(4.4)
    c = r.uniform(1.5, 1.8)
    t = (T(n) - c) / 0.42
    v = 1 / (1 + t * t)
    dop = 0.72 + 0.28 * (1 - t / np.sqrt(1 + t * t))
    x = passa(r, n, c, 0.42, 1500, 420, 0.8) + passa(r, n, c, 0.55, 420, 130, 0.9) * 1.3
    ph = 2 * np.pi * np.cumsum(dop) / SR
    x += (np.sin(ph * 1180) * 0.14 + np.sin(ph * 1771) * 0.1 + np.sin(ph * 2380) * 0.05) * v
    x += rumore(r, n, 90, 900) * (0.6 + np.maximum(rumore(r, n, 18, 80), 0)) * np.exp(-np.maximum(T(n) - c, 0) / 0.9) * (T(n) > c - 0.05) * 0.55
    return x


@suono("ship_launch", 1, 0.34)
def _(r):   # i motori salgono, la spinta, poi si allontana
    n = N(8.0)
    t = T(n)
    su = np.clip(t / 1.6, 0, 1) ** 2
    via = np.exp(-np.maximum(t - 2.6, 0) / 1.9)
    x = (rumore(r, n, 60, 380) * 1.7 + rumore(r, n, 350, 1800) * 0.9 + rumore(r, n, 1800, 6000) * 0.28) * (0.55 + 1.5 * np.maximum(rumore(r, n, 14, 90), 0))
    giri = 150 + 520 * np.clip(t / 2.6, 0, 1) ** 1.4 - 200 * np.clip((t - 2.6) / 5, 0, 1)
    ph = 2 * np.pi * np.cumsum(giri) / SR
    tur = np.sin(ph) * 0.3 + np.sin(ph * 2.01) * 0.2 + np.sin(ph * 3.02) * 0.1
    return satura((x + tur) * su * via, 1.5)


# ---------------------------------------------------------------- gli ambienti (stereo, giri che si chiudono)
def lento(r, n, giri, lo=0.0, hi=1.0):
    """una curva lenta che ricomincia uguale alla fine del giro"""
    t = np.arange(n) / n
    x = sum(np.sin(2 * np.pi * (k * t + r.random())) / np.sqrt(k) for k in giri)
    x = (x - x.min()) / (x.max() - x.min())
    return lo + (hi - lo) * x


def gira(x, y, at, pan):
    """mette y nel giro (quello che esce dalla fine rientra dall'inizio), a sinistra o a destra"""
    i = (N(at) + np.arange(len(y))) % x.shape[1]
    x[0, i] += y * np.cos(pan * np.pi / 2)
    x[1, i] += y * np.sin(pan * np.pi / 2)


def due(r, n, lo, hi, tilt=0.0, comune=0.45):
    c = rumore(r, n, lo, hi, tilt)
    return np.array([c * comune + rumore(r, n, lo, hi, tilt) * (1 - comune) for _k in range(2)])


@suono("amb_wind", 1, 0.10)
def _(r):
    n = N(22)
    x = np.zeros((2, n))
    x += due(r, n, 120, 700, -0.5) * lento(r, n, (1, 2, 3, 5), 0.35, 1.0)
    x += due(r, n, 600, 2600, -0.5) * lento(r, n, (1, 3, 4, 7), 0.05, 0.55) ** 1.5
    for f in (415, 623, 940):   # il fischio negli spigoli, solo nelle raffiche
        x += due(r, n, f * 0.985, f * 1.015) * lento(r, n, (2, 3, 5, 6), 0, 0.5) ** 3
    return x


@suono("amb_war", 1, 0.09)
def _(r):   # la guerra lontana: scoppi tondi, raffiche, un brontolio
    n = N(32)
    x = due(r, n, 60, 260) * lento(r, n, (1, 2, 5), 0.12, 0.3)
    for _k in range(19):
        m = N(3.0)
        y = taglia(scoppia(r, m, r.uniform(0.8, 1.3), 0), None, r.uniform(300, 700))
        y = np.convolve(y, np.hanning(N(0.02)) / N(0.01), "same")
        gira(x, eco(r, y, 0.8, 0.9, 800) * r.uniform(0.08, 0.5) ** 1.3 * colpo(m, 0.005, 1.1), 32 * r.random(), r.random())
    for _k in range(12):
        at, pan, ton, passo_ = 32 * r.random(), r.random(), r.uniform(0.7, 1.2), r.uniform(0.09, 0.15)
        m = N(0.7)
        c = taglia(bande(r, m, [(300 * ton, 1300 * ton, 1.2, 0.003, 0.03), (120, 500, 0.9, 0.004, 0.06)]), None, 1000)
        c = eco(r, c, 0.3, 0.9, 900)
        for j in range(r.integers(4, 13)):
            gira(x, c * 0.09 * r.uniform(0.7, 1), at + j * passo_, pan)
    return x


@suono("amb_drone", 1, 0.07)
def _(r):   # la nota dell'Occhio: bassa, larga, mai ferma
    n = N(24)
    t = T(n)
    x = np.zeros((2, n))
    for f, v in ((55, 0.7), (82.5, 0.6), (110, 0.7), (165, 0.45), (220, 0.3), (247.5, 0.2), (330, 0.14)):
        for ch in range(2):
            for d in (-1, 0, 2):
                g = round(f * 24) + d
                x[ch] += np.sin(2 * np.pi * g * t / 24 + r.uniform(0, 6.28)) * v * lento(r, n, (1, 2, 3), 0.2, 1)
    return x + due(r, n, 200, 900, -0.5) * lento(r, n, (1, 2), 0.05, 0.25)


@suono("amb_inside", 1, 0.06)
def _(r):   # dentro: l'aria nei tubi, una goccia, ferro che si assesta
    n = N(26)
    t = T(n)
    x = due(r, n, 90, 480, -0.4) * 0.6 + due(r, n, 500, 1500, -0.5) * 0.12
    for f, v in ((100, 0.10), (200, 0.06), (300, 0.03)):
        x += np.sin(2 * np.pi * f * t) * v
    for _k in range(5):
        m = N(1.8)
        b = r.uniform(170, 420)
        y = modi(r, m, [(b, 0.6, 0.3), (b * 2.3, 0.3, 0.2), (b * 3.9, 0.15, 0.1)]) * np.minimum(1, T(m) / 0.02)
        gira(x, eco(r, y, 0.6, 0.9, 1500) * r.uniform(0.05, 0.16), 26 * r.random(), r.random())
    for _k in range(7):
        m = N(0.9)
        tt = T(m)
        y = np.sin(2 * np.pi * r.uniform(900, 1500) * tt * (1 + tt * 5)) * np.exp(-tt / 0.02)
        gira(x, eco(r, y, 0.4, 1.1, 2500) * r.uniform(0.04, 0.13), 26 * r.random(), r.random())
    return x


@suono("amb_city", 1, 0.07)
def _(r):   # la citta' che vive: motori lontani, ferraglia, un vociare senza parole
    n = N(30)
    x = due(r, n, 90, 520, -0.4) * lento(r, n, (1, 2, 4), 0.35, 0.7)
    for _k in range(26):   # voci: vocali corte, lontane
        m = N(r.uniform(0.25, 0.6))
        tt = T(m)
        f0 = r.uniform(110, 230) * (1 + 0.12 * np.sin(2 * np.pi * r.uniform(1, 3) * tt + r.uniform(0, 6)))
        saw = np.cumsum(f0) / SR % 1 * 2 - 1
        a, b = r.choice([(700, 1150), (480, 1750), (420, 800), (560, 950)])
        y = rumore(r, m, a, a) * 0  # (solo per tenere il passo del caso)
        fr = np.fft.rfftfreq(m, 1 / SR)
        form = 1 / (1 + ((fr - a) / 90) ** 2) + 0.6 / (1 + ((fr - b) / 130) ** 2)
        y = y + np.fft.irfft(np.fft.rfft(saw) * form, m) * np.sin(np.pi * np.arange(m) / m) ** 0.7
        y = np.concatenate([y / (np.abs(y).max() + 1e-9), np.zeros(N(0.8))])
        gira(x, taglia(eco(r, y, 0.35, 1.1, 1500), 200, 1700) * r.uniform(0.04, 0.16), 30 * r.random(), r.random())
    for _k in range(9):
        m = N(1.2)
        gira(x, eco(r, modi(r, m, ferro(r, r.uniform(350, 900), 5, 0.6, 0.12)), 0.4, 0.9, 1600) * r.uniform(0.03, 0.1), 30 * r.random(), r.random())
    for _k in range(4):   # un mezzo che passa
        m = N(5)
        tt = T(m)
        ph = 2 * np.pi * np.cumsum(r.uniform(70, 100) * (1.08 - 0.16 * tt / 5)) / SR
        y = (sum(np.sin(ph * k + k) / k for k in range(1, 9)) * 0.4 + rumore(r, m, 150, 900) * 0.6) * np.exp(-((tt - 2.5) / 0.95) ** 2)
        gira(x, y * 0.28, 30 * r.random(), r.random())
    return x


@suono("amb_ship", 1, 0.07)
def _(r):   # a bordo, nello spazio: i motori sotto i piedi e l'aria condizionata
    n = N(20)
    t = T(n)
    x = due(r, n, 70, 330, -0.3) * 0.5 * lento(r, n, (1, 3), 0.8, 1) + due(r, n, 600, 2400, -0.6) * 0.18
    for f, v in ((60, 0.3), (90, 0.26), (120, 0.2), (180, 0.14), (240, 0.09), (360, 0.05)):
        for ch in range(2):
            x[ch] += np.sin(2 * np.pi * (round(f * 20) + ch) * t / 20 + r.uniform(0, 6)) * v
    for _k in range(3):
        m = N(0.8)
        tt = T(m)
        y = np.sin(2 * np.pi * 880 * tt) * np.exp(-tt / 0.09) + np.sin(2 * np.pi * 1320 * tt) * np.exp(-tt / 0.06) * 0.5
        gira(x, eco(r, y, 0.4, 0.8, 2500) * 0.035, 20 * r.random(), r.random())
    return x


if __name__ == "__main__":
    dove = sys.argv[1]
    os.makedirs(dove, exist_ok=True)
    solo = sys.argv[2:]
    for nome, (quanti, forza, f) in SUONI.items():
        if solo and nome not in solo:
            continue
        for v in range(1, quanti + 1):
            r = np.random.default_rng(zlib.crc32(("%s%d" % (nome, v)).encode()))
            x = finito(f(r), forza, nome.startswith("amb_"))
            with wave.open(os.path.join(dove, nome + ("_%d" % v if v > 1 else "") + ".wav"), "wb") as w:
                w.setnchannels(x.shape[0])
                w.setsampwidth(2)
                w.setframerate(SR)
                w.writeframes((x.T * 32767).astype("<i2").tobytes())
    print("scritti in", dove)

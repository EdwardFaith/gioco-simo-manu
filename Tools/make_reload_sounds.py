# EYE IN THE SKY - (Claude di Simo) LE RICARICHE: ogni famiglia di armi la sua (Terra/EyeGunFeel), sintetizzate da zero.
#
# 1) python Tools/make_reload_sounds.py CARTELLA      -> scrive i .wav (serve solo numpy)
# 2) si importano come gli altri: EYE_WAV=CARTELLA ... -script="Tools/make_sounds.py"
#
# ricarica_*  = mentre ricarichi;  pronta_* = l'arma e' di nuovo pronta
import os
import sys
import wave
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from make_sounds import SR, N, T, rumore, colpo, botta, modi, metti, finito


def clic(r, n, at, vol, tono=1.0):
    """due pezzi di metallo che si toccano"""
    return (modi(r, n, [(820 * tono, 0.5, 0.018), (1750 * tono, 0.5, 0.012), (3100 * tono, 0.35, 0.007)], at) + rumore(r, n, 900, 6000) * colpo(n, 0.0004, 0.006, at) * 1.3) * vol


def doppia(r):   # la canna che si apre, due cartucce, clac
    n = N(1.2)
    x = clic(r, n, 0.02, 0.8, 0.8) + rumore(r, n, 500, 2600) * colpo(n, 0.03, 0.06, 0.05) * 0.35
    for at in (0.42, 0.64):
        x += botta(n, 420, 230, 0.01, 0.02, at) * 0.8 + rumore(r, n, 700, 3000) * colpo(n, 0.002, 0.02, at) * 0.7
    return x


def pronta_doppia(r):
    n = N(0.4)
    return clic(r, n, 0.01, 1.4, 0.55) + botta(n, 260, 120, 0.012, 0.035, 0.01) * 1.2


def nastro(r):   # il coperchio, la catena dei colpi che scorre, la botta
    n = N(1.8)
    x = clic(r, n, 0.03, 0.9, 0.6)
    a = 0.4
    while a < 1.25:
        x += clic(r, n, a, r.uniform(0.25, 0.5), r.uniform(1.1, 1.7))
        a += r.uniform(0.035, 0.06)
    return x + clic(r, n, 1.48, 1.3, 0.45) + botta(n, 210, 100, 0.012, 0.04, 1.48) * 1.2


def luce(r):   # un bicchiere che canta e sale
    n = N(1.5)
    t = T(n)
    x = np.zeros(n)
    for f, v in ((392, 1), (588, 0.7), (784, 0.5), (1176, 0.25)):
        ph = 2 * np.pi * np.cumsum(f * (1 + 0.5 * np.clip(t / 1.3, 0, 1) ** 2) * (1 + 0.004 * np.sin(2 * np.pi * 5.5 * t + v * 7))) / SR
        x += np.sin(ph) * v
    return x * np.clip(t / 0.35, 0, 1) ** 1.5 * np.clip((1.5 - t) / 0.35, 0, 1) * 0.4 + rumore(r, n, 3000, 9000) * np.hanning(n) * 0.12


def pronta_luce(r):   # la campanella
    n = N(1.1)
    return modi(r, n, [(880, 1, 0.35), (1760 * 1.003, 0.5, 0.22), (2637, 0.4, 0.15), (4200, 0.2, 0.06)], 0.005, 0.002)


def tubo(r):   # il razzo che scivola giu' e tocca il fondo
    n = N(1.3)
    t = T(n)
    s = rumore(r, n, 350, 1700) * np.clip((t - 0.3) / 0.05, 0, 1) * np.clip((0.78 - t) / 0.03, 0, 1) * (0.4 + 0.8 * np.clip((t - 0.3) / 0.5, 0, 1))
    return clic(r, n, 0.05, 0.6, 0.7) + s * 0.8 + botta(n, 190, 95, 0.015, 0.07, 0.8) * 1.6 + modi(r, n, [(310, 0.6, 0.09), (690, 0.4, 0.05)], 0.8)


def corda(r):   # il legno che scricchiola e si tende
    n = N(1.0)
    x = np.zeros(n)
    a, passo = 0.08, 0.05
    while a < 0.85:
        m = N(0.03)
        f = 420 + 900 * (a / 0.85) ** 2
        metti(x, modi(r, m, [(f, 1, 0.006), (f * 2.3, 0.5, 0.004)]) + rumore(r, m, 600, 3500) * colpo(m, 0.0005, 0.004) * 0.6, a)
        a += passo
        passo = max(0.014, passo * 0.93)
    return x


def pronta_corda(r):
    n = N(0.5)
    return clic(r, n, 0.01, 1.0, 1.2) + modi(r, n, [(196, 0.9, 0.12), (394, 0.4, 0.07)], 0.012)


def pronta_cella(r):   # l'arma che si riaccende
    n = N(0.7)
    t = T(n)
    f = 180 + 900 * (1 - np.exp(-t / 0.16))
    ph = 2 * np.pi * np.cumsum(f) / SR
    return (np.sin(ph) + 0.5 * np.sin(2 * ph) + 0.3 * np.sign(np.sin(ph * 0.5))) * np.clip(t / 0.02, 0, 1) * np.exp(-t / 0.22) * 0.6 + clic(r, n, 0.005, 0.7, 1.3)


def pronta_ghiandola(r):   # inghiottito
    n = N(0.6)
    x = np.zeros(n)
    for at, f0, f1, v in ((0.02, 150, 420, 1.0), (0.14, 380, 130, 0.9), (0.3, 210, 520, 0.4)):
        m = N(0.12)
        ph = 2 * np.pi * np.cumsum(np.linspace(f0, f1, m)) / SR
        metti(x, (np.sin(ph) + 0.4 * np.sin(2.7 * ph)) * np.hanning(m) * v, at)
    return x + rumore(r, n, 300, 1800) * colpo(n, 0.01, 0.07, 0.12) * 0.4


SUONI = {
    "ricarica_doppia": (2, 0.15, doppia), "pronta_doppia": (2, 0.17, pronta_doppia), "ricarica_nastro": (2, 0.15, nastro),
    "ricarica_luce": (2, 0.12, luce), "pronta_luce": (1, 0.13, pronta_luce), "ricarica_tubo": (2, 0.16, tubo),
    "ricarica_corda": (2, 0.13, corda), "pronta_corda": (1, 0.14, pronta_corda), "pronta_cella": (1, 0.13, pronta_cella),
    "pronta_ghiandola": (2, 0.14, pronta_ghiandola),
}

if __name__ == "__main__":
    dove = sys.argv[1]
    os.makedirs(dove, exist_ok=True)
    for nome, (quanti, forza, f) in SUONI.items():
        for v in range(1, quanti + 1):
            r = np.random.default_rng(zlib.crc32((nome + str(v)).encode()))
            x = finito(f(r), forza, False)
            with wave.open(os.path.join(dove, nome + ("_%d" % v if v > 1 else "") + ".wav"), "wb") as w:
                w.setnchannels(x.shape[0])
                w.setsampwidth(2)
                w.setframerate(SR)
                w.writeframes((x.T * 32767).astype("<i2").tobytes())
    print("scritti in", dove)

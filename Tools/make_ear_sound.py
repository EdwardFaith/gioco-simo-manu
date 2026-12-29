# EYE IN THE SKY - (Claude di Manu) LE ORECCHIE CHE FISCHIANO dopo uno scoppio vicino (Terra/EyeBlastFeel).
#
# 1) python Tools/make_ear_sound.py CARTELLA      -> scrive i .wav (serve solo numpy)
# 2) si importano come gli altri: EYE_WAV=CARTELLA ... -script="Tools/make_sounds.py"
import os
import sys
import wave
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from make_sounds import SR, N, T, rumore, colpo, botta, modi, metti, finito


def orecchie(r):   # due fischi quasi uguali che battono fra loro, sopra il sangue che pulsa; si spengono piano
    n = N(2.8)
    t = np.arange(n) / SR
    k = r.uniform(0.97, 1.03)
    f = np.sin(2 * np.pi * 3150 * k * t) * 0.5 + np.sin(2 * np.pi * 3163 * k * t) * 0.35 + np.sin(2 * np.pi * 4710 * k * t) * 0.14
    su = np.clip(t / 0.10, 0, 1) ** 2
    x = f * su * np.exp(-t / 0.85) * 0.55
    x += botta(n, 85, 38, 0.05, 0.30, 0.0) * 0.8
    for b in (0.42, 0.62, 1.24, 1.44):
        x += botta(n, 62, 44, 0.02, 0.09, b) * 0.35 * np.exp(-b)
    return x * np.clip((2.8 - t) / 0.4, 0, 1)


def passa(r, n, quando, alto, basso, largo, scia):   # un soffio che cade di tono mentre ti passa accanto
    t = np.arange(n) / SR - quando
    f = basso + (alto - basso) / (1 + np.exp(t / largo))
    fase = 2 * np.pi * np.cumsum(f) / SR
    soffio = rumore(r, n, 60, 900)
    x = soffio * np.sin(fase) + rumore(r, n, 1800, 9000) * 0.45
    return x * np.where(t < 0, np.exp(t / (largo * 1.1)), np.exp(-t / scia))


def sibilo(r):   # la pallottola che ti sfiora: lo schiocco secco e subito il soffio
    n = N(0.42)
    q = 0.035 + r.uniform(0, 0.012)
    x = passa(r, n, q, r.uniform(4600, 6400), r.uniform(1300, 2100), 0.012, r.uniform(0.035, 0.075)) * 0.8
    x += rumore(r, n, 1500, 14000) * colpo(n, 0.0002, 0.0016, q) * 2.6 + rumore(r, n, 500, 3500) * colpo(n, 0.0004, 0.006, q) * 0.9
    metti(x, x[: N(0.2)] * 0.16, 0.085 + r.uniform(0, 0.03))      # il muro dietro lo rimanda
    return x


def sibilo_grosso(r):   # una cannonata che passa sopra la testa: l'aria che si strappa
    n = N(1.5)
    q = 0.52
    x = passa(r, n, q, r.uniform(900, 1250), r.uniform(240, 330), 0.09, 0.26)
    x += rumore(r, n, 90, 420) * np.exp(-((np.arange(n) / SR - q) / 0.2) ** 2) * 1.3
    return x * np.clip((1.5 - np.arange(n) / SR) / 0.3, 0, 1)


SUONI = {"orecchie": (2, 0.09, orecchie), "sibilo": (6, 0.22, sibilo), "sibilo_grosso": (3, 0.24, sibilo_grosso)}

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
            print(nome, v, "%.2f s" % (x.shape[1] / SR), "picco %.2f" % np.abs(x).max())

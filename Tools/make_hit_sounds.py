# EYE IN THE SKY - (Claude di Simo) COLPO, ARTO, UCCISIONE: i tre suoni che dicono a chi spara che cosa ha fatto (AEyeSurvivor::HitFeel).
#
# 1) python Tools/make_hit_sounds.py CARTELLA      -> scrive i .wav (serve solo numpy)
# 2) si importano come gli altri: EYE_WAV=CARTELLA ... -script="Tools/make_sounds.py"
import os
import sys
import wave
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from make_sounds import SR, N, T, rumore, colpo, botta, modi, metti, finito


def feel_colpo(r):   # secco e corto: un pugno sul legno
    n = N(0.16)
    k = r.uniform(0.93, 1.07)
    return botta(n, 330 * k, 150 * k, 0.006, 0.022, 0.0) * 1.1 + rumore(r, n, 1400, 5200) * colpo(n, 0.0004, 0.009, 0.0) * 0.8 + modi(r, n, [(1250 * k, 0.25, 0.02)], 0.0)


def feel_arto(r):   # lo schiocco dell'osso, poi lo strappo
    n = N(0.5)
    x = botta(n, 210, 80, 0.012, 0.06, 0.0) * 1.2 + rumore(r, n, 900, 7000) * colpo(n, 0.0004, 0.014, 0.0) * 1.3
    a = 0.02
    while a < 0.2:   # fibre che cedono una dopo l'altra
        x += rumore(r, n, 500, 3600) * colpo(n, 0.0006, r.uniform(0.006, 0.016), a) * r.uniform(0.3, 0.8) * (1 - a * 3)
        a += r.uniform(0.012, 0.03)
    return x + rumore(r, n, 150, 900) * colpo(n, 0.02, 0.1, 0.05) * 0.6


def feel_morte(r):   # un tamburo profondo e sopra una nota che resta un attimo
    n = N(0.85)
    k = r.uniform(0.97, 1.03)
    return botta(n, 150 * k, 46 * k, 0.03, 0.17, 0.0) * 1.7 + rumore(r, n, 800, 4500) * colpo(n, 0.0005, 0.02, 0.0) * 0.9 + modi(r, n, [(523 * k, 0.32, 0.24), (784 * k, 0.22, 0.19), (1568 * k, 0.1, 0.1)], 0.045, 0.004)


SUONI = {"feel_colpo": (4, 0.15, feel_colpo), "feel_arto": (3, 0.18, feel_arto), "feel_morte": (3, 0.19, feel_morte)}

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

# EYE IN THE SKY - (Claude di Simo) I SUONI DEL FRONTE VIVO, sintetizzati da zero (nessun file scaricato).
#
# 1) python Tools/make_front_sounds.py CARTELLA      -> scrive i .wav (serve solo numpy)
# 2) si importano come gli altri: EYE_WAV=CARTELLA ... -script="Tools/make_sounds.py" (vedi make_planet_sounds.py)
#
# radio_voce  = il comando alla radio: clic, fruscio, una voce che non si capisce (le parole stanno scritte), clic
# bandiera_su = la carrucola e il telo che si apre al vento
import os
import sys
import wave
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from make_sounds import SR, N, T, rumore, colpo, finito


def voce(r):
    dur = r.uniform(1.7, 2.3)
    n = N(dur)
    x = np.zeros(n)
    t0 = 0.16
    base = r.uniform(105, 135)
    while t0 < dur - 0.4:   # una sillaba alla volta: corde vocali + due risonanze che scivolano
        d = r.uniform(0.09, 0.2)
        m = N(d)
        f = base * r.uniform(0.9, 1.18) * np.linspace(1.04, 0.95, m)
        ph = 2 * np.pi * np.cumsum(f) / SR
        f1, f2 = r.uniform(350, 800), r.uniform(1000, 2300)
        s = np.zeros(m)
        for k in range(1, 24):
            h = base * k
            g = np.exp(-((h - f1) / 160) ** 2) + 0.7 * np.exp(-((h - f2) / 230) ** 2) + 0.04
            s += g * np.sin(k * ph + r.uniform(0, 6.28))
        if r.random() < 0.4:   # una consonante
            c = N(0.035)
            s[:c] += rumore(r, c, 1800, 4200) * 2.2 * np.hanning(c)
        s *= np.hanning(m) ** 0.6 * r.uniform(0.6, 1)
        i = N(t0)
        s = s[: n - i]
        x[i:i + len(s)] += s
        t0 += d + (r.uniform(0.12, 0.25) if r.random() < 0.18 else r.uniform(0.0, 0.03))
    x = np.tanh(x * 1.6)                                  # la radio che satura
    f = np.fft.rfftfreq(n, 1 / SR)
    s = np.fft.rfft(x + rumore(r, n, 500, 3200) * 0.16)
    x = np.fft.irfft(s / np.sqrt(1 + (420 / np.maximum(f, 1)) ** 8) / np.sqrt(1 + (f / 2900) ** 10), n)
    t = T(n)
    x *= np.clip((t - 0.05) / 0.02, 0, 1) * np.clip((dur - 0.12 - t) / 0.02, 0, 1)
    c = N(0.05)
    for at, v in ((0.0, 0.6), (dur - 0.12, 0.9)):          # i clic del tasto
        i = N(at)
        x[i:i + c] += rumore(r, c, 700, 3500) * colpo(c, 0.001, 0.012) * v
    return x


def bandiera(r):
    n = N(5.0)
    t = T(n)
    x = rumore(r, n, 150, 1600) * 0.35 * np.clip(t / 0.5, 0, 1) * np.clip((5 - t) / 0.8, 0, 1) * (0.6 + 0.4 * np.sin(2 * np.pi * 1.7 * t))
    a = 0.1
    while a < 4.2:      # la carrucola cigola
        m = N(0.12)
        k = r.uniform(900, 1300)
        g = (np.sin(2 * np.pi * np.cumsum(np.linspace(k, k * 1.25, m)) / SR) + 0.4 * rumore(r, m, 900, 4000)) * np.hanning(m) * 0.16
        x[N(a):N(a) + m] += g
        a += r.uniform(0.3, 0.42)
    for a in (1.2, 2.3, 3.1, 3.8, 4.3):   # gli schiocchi del telo
        m = N(0.3)
        x[N(a):N(a) + m] += rumore(r, m, 180, 2400) * colpo(m, 0.004, 0.05) * r.uniform(0.7, 1.2)
    return x


if __name__ == "__main__":
    dove = sys.argv[1]
    os.makedirs(dove, exist_ok=True)
    for nome, quanti, forza, f in (("radio_voce", 4, 0.16, voce), ("bandiera_su", 1, 0.14, bandiera)):
        for v in range(1, quanti + 1):
            r = np.random.default_rng(zlib.crc32((nome + str(v)).encode()))
            x = finito(f(r), forza, False)
            with wave.open(os.path.join(dove, nome + ("_%d" % v if v > 1 else "") + ".wav"), "wb") as w:
                w.setnchannels(x.shape[0])
                w.setsampwidth(2)
                w.setframerate(SR)
                w.writeframes((x.T * 32767).astype("<i2").tobytes())
    print("scritti in", dove)

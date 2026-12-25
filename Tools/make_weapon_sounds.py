# EYE IN THE SKY - (Claude di Simo) IL SUONO DI OGNI ARMA, sintetizzato da zero (nessun file scaricato).
#
# 1) python Tools/make_weapon_sounds.py CARTELLA [nome ...]   -> scrive i .wav (serve solo numpy)
#    python Tools/make_weapon_sounds.py CARTELLA --parte 0/4   -> solo un quarto dei suoni (per farne quattro insieme)
# 2) (editor chiuso) EYE_WAV=CARTELLA UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript
#        -script="Tools/make_sounds.py" -unattended -nop4        -> li importa in /Game/Audio (lo stesso di tutti gli altri)
#
# Uno sparo vero e' fatto a strati: L'ONDA (un colpo d'aria di pochi millesimi, piu' lunga piu' e' grosso il calibro), il suo rimbalzo
# per terra, LO SCHIOCCO del proiettile piu' veloce del suono, il soffio dei gas, IL PUGNO basso, LA MECCANICA dell'arma e LA CODA
# (i rimbalzi lontani). Le armi a energia non hanno schiocco ne' carrello: scarica, ronzio, tonfo.
#   Seguaci dell'Occhio: elettrico e secco.   Fedeli: bronzo, coro, vampata.   Fnord: carne bagnata, chitina, ali.
# Chi usa quale: EyeArsenal::ShotSound (Terra/EyeArsenal.cpp).
import os
import sys
import wave
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from make_sounds import SR, N, T, rumore, colpo, bande, botta, modi, metti, schegge, scatto, satura, taglia, eco, soffio, finito

SUONI = {}


def suono(nome, quanti, forza, f):
    SUONI[nome] = (quanti, forza, f)


# ---------------------------------------------------------------- gli strati
def onda(n, ms, vol=1.0, ritardo=0.0):
    """l'onda d'urto della bocca (Friedlander): su di colpo, giu' sotto zero, ritorno"""
    t = np.maximum(T(n) - ritardo, 0) / (ms / 1000)
    x = (1 - t) * np.exp(-0.9 * t) * vol
    x[: N(ritardo)] = 0
    return x


def schiocco(r, n, vol, ritardo=0.0):
    """il proiettile piu' veloce del suono: due fronti a tre decimi di millesimo, e l'aria che si strappa"""
    x = np.zeros(n)
    i, w = N(ritardo), N(0.0003)
    x[i:i + w] = np.linspace(1, -1, w)
    return (x * 1.6 + rumore(r, n, 3200, 12000) * colpo(n, 0.0002, 0.0045, ritardo) * 1.3) * vol


def sparo(r, dura, ms, crack, gas, pugno, coda, spinta=2.8, mecc=(), eco_hi=2400, rimbalzi=((0.08, 0.5), (0.17, 0.35), (0.29, 0.22)), quanto=0.55):
    """ms = calibro (durata dell'onda); gas = calo del soffio; pugno = (da, a, calo, forza); mecc = (quando, forza, tono)"""
    n = N(dura)
    v = r.uniform(0.94, 1.06)
    x = onda(n, ms * v, 2.4) - onda(n, ms * v * 1.15, 1.1, r.uniform(0.0035, 0.006))
    x += schiocco(r, n, crack, 0.0004)
    k = ms / 1.0
    x += bande(r, n, [(1500, 9000, 1.1, 0.0003, gas * 0.18), (350 / k ** 0.4, 2600, 1.6, 0.0006, gas * 0.55), (90, 750 / k ** 0.3, 1.6, 0.001, gas)])
    f0, f1, d, f = pugno
    x += botta(n, f0 * v, f1 * v, 0.018 + 0.006 * k, d) * f
    x = satura(x, spinta)
    for q, vo, to in mecc:
        x += scatto(r, n, q * r.uniform(0.93, 1.07), vo, to * r.uniform(0.96, 1.04), 1.2)
    return eco(r, x, coda, quanto, eco_hi, rimbalzi)


def scende(n, f0, f1, tau, vib=0.0, vf=40.0):
    """la fase di una nota che cade da f0 a f1"""
    t = T(n)
    f = f1 + (f0 - f1) * np.exp(-t / tau)
    return 2 * np.pi * np.cumsum(f * (1 + vib * np.sin(2 * np.pi * vf * t))) / SR


def crepitio(r, n, quanti, dura, lo=2500, hi=9000):
    """scariche: tante punte cortissime, fitte all'inizio"""
    x = np.zeros(n)
    for _ in range(quanti):
        i = N(dura * r.random() ** 2.0)
        m = N(r.uniform(0.0008, 0.003))
        if i + m < n:
            x[i:i + m] += rumore(r, m + 64, lo, hi)[:m] * np.exp(-np.arange(m) / (m / 3)) * r.uniform(0.4, 1.6)
    return x


def laser(r, dura, f0, f1, tau, calo, peso, coda=0.22, scariche=14):
    """i Seguaci: il condensatore che scatta, l'aria che si ionizza, il tonfo"""
    n = N(dura)
    p = scende(n, f0 * r.uniform(0.95, 1.05), f1, tau)
    x = np.sin(p + 3.2 * np.exp(-T(n) / (tau * 1.5)) * np.sin(p * 1.504)) * colpo(n, 0.0004, calo) * 0.75
    x += np.sin(p * 0.5 + 1.8 * np.sin(p * 0.251)) * colpo(n, 0.001, calo * 1.5) * 0.55
    x += onda(n, 0.6 + peso, 1.5) + bande(r, n, [(2500, 11000, 1.2, 0.0002, 0.008), (500, 2600, 0.9, 0.0008, 0.03 + 0.03 * peso)])
    x += botta(n, 210 - 50 * peso, 62, 0.02, 0.05 + 0.08 * peso) * (0.9 + 1.2 * peso)
    x += crepitio(r, n, scariche, 0.12 + 0.2 * peso) * 0.7
    return eco(r, satura(x, 2.2 + peso), coda, 0.5, 3200, ((0.07, 0.4), (0.16, 0.25)))


def plasma(r, dura, nota, peso, coda=0.3):
    """una bolla di plasma: il risucchio brevissimo, la vampata, il gorgoglio caldo"""
    n = N(dura)
    t = T(n)
    x = np.sin(scende(n, nota * 3.2, nota, 0.035, 0.05, 47) + 2.4 * np.sin(2 * np.pi * nota * 0.5 * t)) * colpo(n, 0.002, 0.07 + 0.06 * peso) * 0.8
    bolle = 0.6 + 0.4 * np.sin(2 * np.pi * np.cumsum(28 + 50 * np.exp(-t / 0.08)) / SR)
    x += rumore(r, n, 180, 1900) * colpo(n, 0.003, 0.07 + 0.08 * peso) * bolle * 1.7
    x += rumore(r, n, 2200, 8000) * colpo(n, 0.0006, 0.018) * 0.9 + onda(n, 1.2 + peso, 1.3)
    x += botta(n, 170, 55, 0.03, 0.09 + 0.1 * peso) * (1.1 + peso)
    return eco(r, satura(x, 2.4), coda, 0.55, 2000, ((0.09, 0.45), (0.2, 0.3)))


def sacro(r, dura, nota, peso, coda=0.45):
    """i Fedeli: un colpo su una campana di bronzo dentro una vampata, e un coro che resta"""
    n = N(dura)
    t = T(n)
    x = modi(r, n, [(nota * k, v, d * (0.6 + peso)) for k, v, d in ((0.5, 0.5, 0.30), (1, 0.8, 0.22), (1.19, 0.5, 0.18), (1.5, 0.45, 0.14), (2.0, 0.5, 0.12), (2.74, 0.35, 0.08), (3.76, 0.25, 0.05), (5.4, 0.2, 0.03))], 0, 0.004)
    for k, v in ((1, 0.18), (1.5, 0.12), (2.01, 0.1)):
        x += np.sin(2 * np.pi * nota * k * t * (1 + 0.002 * np.sin(2 * np.pi * 5 * t))) * np.minimum(1, t / 0.05) * np.exp(-t / (0.16 + 0.22 * peso)) * v
    f = rumore(r, n, 140, 2600) * colpo(n, 0.0012, 0.05 + 0.09 * peso) * 1.7 + rumore(r, n, 2600, 9000) * colpo(n, 0.0004, 0.012) * 1.1
    f += onda(n, 1.0 + 2 * peso, 1.8) + botta(n, 180 - 40 * peso, 54, 0.026, 0.07 + 0.14 * peso) * (1.2 + 1.2 * peso)
    return eco(r, satura(f, 2.8) + x * 0.62, coda, 0.6, 2600, ((0.1, 0.45), (0.23, 0.3)))


def umido(r, dura, tono, peso, bolle=9, coda=0.14):
    """i Fnord: una ghiandola che si strizza, lo schizzo, le gocce"""
    n = N(dura)
    x = botta(n, 420 * tono, 95 * tono, 0.022, 0.05 + 0.04 * peso) * 1.4 + botta(n, 150, 60, 0.03, 0.06 + 0.07 * peso) * (0.7 + peso)
    x += rumore(r, n, 500 * tono, 3800 * tono) * colpo(n, 0.002, 0.03 + 0.03 * peso) * 1.6
    x += rumore(r, n, 160, 900) * colpo(n, 0.001, 0.045) * 1.2 + onda(n, 1.0 + peso, 1.0)
    for _ in range(bolle):
        q = r.uniform(0.01, 0.2 + 0.1 * peso)
        f = r.uniform(350, 1300) * tono
        x += botta(n, f * 0.6, f * 1.5, 0.012, r.uniform(0.006, 0.016), q) * r.uniform(0.2, 0.55)
    return eco(r, satura(x, 2.0), coda, 0.4, 2200, ((0.07, 0.3),))


def chitina(r, dura, tono, peso, coda=0.16):
    """una spina che parte: il tendine che schiocca, il guscio, il sibilo"""
    n = N(dura)
    x = modi(r, n, [(640 * tono, 0.9, 0.014), (1130 * tono, 0.8, 0.010), (1900 * tono, 0.6, 0.008), (3300 * tono, 0.4, 0.005), (310 * tono, 0.8, 0.022)], 0, 0.08)
    x += rumore(r, n, 1800, 9000) * colpo(n, 0.0003, 0.009) * 1.4 + rumore(r, n, 250, 1500) * colpo(n, 0.0008, 0.03 + 0.03 * peso) * 1.3
    x += botta(n, 230, 80, 0.016, 0.035 + 0.06 * peso) * (1.1 + peso) + onda(n, 0.7 + peso, 1.2)
    t = T(n)
    x += rumore(r, n, 3500, 7500) * np.exp(-((t - 0.05) / 0.03) ** 2) * 0.35
    return eco(r, satura(x, 2.3), coda, 0.45, 2600, ((0.07, 0.35), (0.15, 0.2)))


def ali(r, n, f, calo, vol):
    """uno sciame che parte: ronzio di tante ali appena stonate"""
    t = T(n)
    x = np.zeros(n)
    for _ in range(7):
        p = 2 * np.pi * np.cumsum(f * r.uniform(0.8, 1.3) * (1 + 0.07 * np.sin(2 * np.pi * r.uniform(5, 13) * t + r.uniform(0, 6)))) / SR
        x += (np.sin(p) + 0.6 * np.sin(2 * p) + 0.4 * np.sin(3 * p) + 0.25 * np.sin(5 * p)) / 7
    return x * colpo(n, 0.01, calo) * vol


def tubo(r, dura, nota, peso, coda=0.3):
    """il lanciagranate: tunk! l'aria che esce da un tubo largo"""
    n = N(dura)
    x = modi(r, n, [(nota, 1.2, 0.05), (nota * 2.1, 0.6, 0.03), (nota * 3.3, 0.35, 0.018)], 0, 0.02)
    x += botta(n, nota * 1.7, nota * 0.55, 0.025, 0.07 + 0.08 * peso) * 1.8 + onda(n, 2.5 + 2 * peso, 1.7)
    x += rumore(r, n, 200, 1500) * colpo(n, 0.002, 0.04 + 0.04 * peso) * 1.4 + rumore(r, n, 1500, 6000) * colpo(n, 0.0006, 0.01) * 0.7
    return eco(r, satura(x, 2.4) + scatto(r, n, 0.1, 0.16, 0.8), coda, 0.5, 1800, ((0.1, 0.4), (0.22, 0.28)))


def razzo(r, dura, peso, coda=0.5):
    """il razzo: la carica che lo butta fuori, il motore che si accende e se ne va"""
    n = N(dura)
    t = T(n)
    x = onda(n, 2.2 + 2.5 * peso, 1.9) + botta(n, 150, 50, 0.03, 0.1 + 0.1 * peso) * (1.4 + peso) + rumore(r, n, 250, 3500) * colpo(n, 0.001, 0.05) * 1.5
    va = np.exp(-np.maximum(t - 0.12, 0) / (0.3 + 0.25 * peso)) * np.minimum(1, t / 0.05)
    x += (soffio(r, n, 700 + 2400 * np.exp(-t / 0.35), 0.9) * 1.5 + rumore(r, n, 90, 700) * 1.1) * va * (0.8 + 0.2 * np.sin(2 * np.pi * 37 * t))
    return eco(r, satura(x, 2.5), coda, 0.5, 2000, ((0.12, 0.4), (0.28, 0.28)))


def filo(r, dura, f0, forma, vol=1.0, q=1.8):
    """una lama nell'aria: forma = (quando, larghezza)"""
    n = N(dura)
    g = np.exp(-((T(n) - forma[0]) / forma[1]) ** 2)
    return (soffio(r, n, f0 * (0.45 + 1.6 * g), q) * g + soffio(r, n, f0 * (1.2 + 2.6 * g), 1.4) * g * 0.4) * vol


def spada(r, dura, nota, forma, scariche=6):
    """la lama di luce: il ronzio che si piega quando passa"""
    n = N(dura)
    t = T(n)
    g = np.exp(-((t - forma[0]) / forma[1]) ** 2)
    p = 2 * np.pi * np.cumsum(nota * (1 + 0.55 * g)) / SR
    x = sum(np.sin(p * k + k * k) / k ** 0.8 for k in range(1, 12)) * 0.22
    x = taglia(x, 70, 2600) * (0.16 + 1.3 * g) * np.minimum(1, t / 0.02)
    return satura(x + crepitio(r, n, scariche, dura * 0.5) * 0.35 + filo(r, dura, 700, forma, 0.35), 1.6)


# ---------------------------------------------------------------- le armi di piombo
P = suono
P("arm_rivoltella", 4, 0.35, lambda r: sparo(r, 1.3, 1.1, 0.7, 0.05, (230, 78, 0.06, 1.9), 0.26, 3.0))
P("arm_silenziata", 4, 0.17, lambda r: taglia(sparo(r, 0.45, 0.8, 0, 0.022, (260, 130, 0.022, 0.7), 0.05, 1.6, ((0.024, 0.55, 1.0), (0.05, 0.5, 1.25)), quanto=0.12, rimbalzi=()), 120, 3800))
P("arm_magnum", 4, 0.39, lambda r: sparo(r, 1.7, 1.7, 1.0, 0.075, (200, 58, 0.11, 2.4), 0.38, 3.5, rimbalzi=((0.09, 0.6), (0.2, 0.45), (0.36, 0.3))))
P("arm_pistola_mitra", 4, 0.28, lambda r: sparo(r, 0.7, 0.6, 0.6, 0.026, (280, 118, 0.026, 1.2), 0.13, 2.4, ((0.024, 0.3, 1.25), (0.046, 0.26, 1.4))))
P("arm_medico", 3, 0.25, lambda r: laser(r, 0.6, 2700, 900, 0.012, 0.035, 0.0, 0.14, 5))
P("arm_pompa", 4, 0.40, lambda r: sparo(r, 1.9, 2.8, 0.25, 0.12, (165, 50, 0.13, 2.5), 0.42, 3.5, eco_hi=2100))
P("arm_pompa_auto", 4, 0.38, lambda r: sparo(r, 1.2, 2.3, 0.25, 0.085, (180, 60, 0.09, 2.2), 0.26, 3.3, ((0.06, 0.4, 0.75), (0.11, 0.35, 0.9))))
P("arm_pallettoni", 3, 0.42, lambda r: sparo(r, 2.3, 3.8, 0.3, 0.17, (140, 43, 0.2, 2.9), 0.55, 3.9, eco_hi=1800))
P("arm_freccette", 3, 0.35, lambda r: sparo(r, 1.3, 1.6, 1.3, 0.05, (210, 80, 0.06, 1.7), 0.24, 2.9) + np.pad(filo(r, 0.3, 4200, (0.06, 0.035), 0.5, 4), (0, N(1.3) - N(0.3))))
P("arm_pompa_max", 4, 0.40, lambda r: sparo(r, 1.4, 3.1, 0.2, 0.11, (150, 48, 0.12, 2.6), 0.32, 3.7, ((0.05, 0.5, 0.55), (0.12, 0.45, 0.65))))
P("arm_lupara", 4, 0.42, lambda r: sparo(r, 1.9, 3.3, 0.45, 0.14, (155, 47, 0.14, 2.6), 0.44, 4.0))
P("arm_doppietta", 4, 0.42, lambda r: sparo(r, 2.1, 2.4, 0.9, 0.11, (175, 52, 0.12, 2.4), 0.5, 3.4) + metti(np.zeros(N(2.1)), sparo(r, 1.9, 2.9, 0.6, 0.12, (150, 46, 0.15, 2.4), 0.4, 3.4) * 0.85, 0.042))
P("arm_quadricanna", 3, 0.43, lambda r: sparo(r, 2.2, 3.9, 0.4, 0.16, (145, 42, 0.2, 3.0), 0.5, 4.2) + metti(np.zeros(N(2.2)), sparo(r, 1.4, 3.0, 0.3, 0.1, (150, 50, 0.12, 2), 0.3) * 0.6, 0.014))
P("arm_drago", 3, 0.40, lambda r: sparo(r, 1.9, 2.8, 0.2, 0.13, (150, 48, 0.14, 2.3), 0.3, 3.4) + rumore(r, N(1.9), 140, 2400) * np.maximum(rumore(r, N(1.9), 7, 34), 0) * 2.4 * colpo(N(1.9), 0.04, 0.4) + schegge(r, N(1.9), 60, 0.08, 1.2, 1500, 7000, 0.3))
P("arm_mitra", 4, 0.31, lambda r: sparo(r, 0.9, 0.9, 0.9, 0.036, (220, 88, 0.038, 1.6), 0.18, 2.7, ((0.03, 0.24, 1.0), (0.06, 0.2, 1.2))))
P("arm_carabina", 4, 0.30, lambda r: sparo(r, 0.85, 0.8, 1.0, 0.03, (245, 100, 0.03, 1.4), 0.17, 2.6, ((0.026, 0.24, 1.15), (0.052, 0.2, 1.35))))
P("arm_assalto", 4, 0.33, lambda r: sparo(r, 1.0, 1.05, 1.1, 0.042, (205, 78, 0.045, 1.8), 0.21, 2.9, ((0.034, 0.24, 0.9), (0.068, 0.2, 1.1))))
P("arm_pesante", 4, 0.36, lambda r: sparo(r, 1.0, 1.4, 0.9, 0.05, (180, 64, 0.055, 2.2), 0.22, 3.3, ((0.03, 0.34, 0.65), (0.06, 0.3, 0.8), (0.075, 0.2, 1.5))))
P("arm_raffica", 4, 0.34, lambda r: sparo(r, 1.1, 1.1, 1.2, 0.045, (210, 76, 0.05, 1.8), 0.24, 3.0, ((0.036, 0.26, 1.0),)))
P("arm_gatling", 4, 0.32, lambda r: sparo(r, 0.55, 1.1, 0.8, 0.03, (190, 80, 0.032, 1.9), 0.13, 3.1, ((0.018, 0.3, 0.7), (0.036, 0.22, 1.6))))
P("arm_mitraglietta", 4, 0.28, lambda r: sparo(r, 0.6, 0.65, 0.5, 0.026, (270, 112, 0.026, 1.3), 0.13, 2.5, ((0.022, 0.32, 1.1), (0.042, 0.26, 1.3))))
P("arm_cecchino", 4, 0.42, lambda r: sparo(r, 2.6, 1.8, 1.8, 0.075, (185, 52, 0.12, 2.5), 0.75, 3.6, eco_hi=2600, rimbalzi=((0.1, 0.65), (0.24, 0.5), (0.43, 0.38), (0.7, 0.24)), quanto=0.75))
P("arm_cecchino_semi", 4, 0.39, lambda r: sparo(r, 1.9, 1.4, 1.5, 0.06, (200, 64, 0.08, 2.1), 0.5, 3.2, ((0.04, 0.28, 0.85), (0.085, 0.24, 1.05)), rimbalzi=((0.09, 0.55), (0.21, 0.42), (0.38, 0.28)), quanto=0.65))
P("arm_balestra", 3, 0.20, lambda r: modi(r, N(0.5), [(145, 1.2, 0.05), (290, 0.7, 0.04), (437, 0.4, 0.03), (870, 0.3, 0.015)], 0, 0.02) + scatto(r, N(0.5), 0.001, 0.8, 0.6) + filo(r, 0.5, 2600, (0.05, 0.03), 0.6, 3))


def antimateria(r):
    n = N(3.0)
    t = T(n)
    x = sparo(r, 3.0, 4.5, 1.6, 0.2, (120, 40, 0.3, 3.0), 0.8, 4.2, eco_hi=1700, quanto=0.7)
    gira = np.sin(2 * np.pi * np.cumsum(420 * np.exp(-t / 0.5) + 60) / SR + 3 * np.sin(2 * np.pi * 31 * t)) * np.exp(-t / 0.5) * np.minimum(1, t / 0.03)
    return x + gira * 0.35 + rumore(r, n, 200, 1400) * np.exp(-((t - 0.32) / 0.12) ** 2) * 0.4


P("arm_antimateria", 3, 0.43, antimateria)
# ---------------------------------------------------------------- energia
P("arm_raggi_rossi", 4, 0.28, lambda r: laser(r, 0.6, 2700, 430, 0.022, 0.04, 0.1, 0.15, 9))
P("arm_bordata", 3, 0.38, lambda r: sum(metti(np.zeros(N(1.1)), laser(r, 0.8, r.uniform(1900, 3000), 260, 0.03, 0.06, 0.8), 0.003 * k + r.uniform(0, 0.004)) for k in range(4)) / 2)
P("arm_occhio_rosso", 4, 0.29, lambda r: laser(r, 0.5, 2200, 360, 0.018, 0.032, 0.18, 0.13, 8))
P("arm_raggi", 4, 0.29, lambda r: laser(r, 0.55, 1900, 500, 0.02, 0.036, 0.15, 0.14, 7))
P("arm_precisione_raggi", 3, 0.38, lambda r: laser(r, 1.6, 5200, 210, 0.05, 0.16, 0.9, 0.55, 40))
P("arm_occhio_giudizio", 3, 0.41, lambda r: laser(r, 1.9, 3600, 110, 0.07, 0.22, 1.2, 0.65, 55))
P("arm_doppio_sguardo", 3, 0.40, lambda r: sum(metti(np.zeros(N(1.3)), laser(r, 1.0, 2100, 180, 0.035, 0.08, 1.0), 0.02 * k) for k in range(2)))


def fascio(r, nota, luce):
    """un raggio continuo: ogni colpo e' un pezzetto di ronzio che si attacca al prossimo"""
    n = N(0.26)
    t = T(n)
    e = np.minimum(1, t / 0.008) * np.exp(-np.maximum(t - 0.05, 0) / 0.05)
    p = 2 * np.pi * nota * t
    x = sum(np.sin(p * k + k * k * 0.7) / k ** 0.7 for k in range(1, 9)) * 0.3 + np.sin(p * luce + 2.5 * np.sin(p * 3)) * 0.3
    return satura((x + rumore(r, n, 1800, 7000) * 0.35 + rumore(r, n, 300, 1500) * 0.5) * e + crepitio(r, n, 6, 0.08) * 0.5, 1.9)


P("arm_raggio_continuo", 4, 0.20, lambda r: fascio(r, 140, 13.0))
P("arm_prisma", 4, 0.21, lambda r: fascio(r, 98, 9.5))
P("arm_plasma", 4, 0.30, lambda r: plasma(r, 0.8, 190, 0.25, 0.18))
P("arm_doppietta_plasma", 3, 0.40, lambda r: plasma(r, 1.5, 120, 1.0, 0.35))


def fulmine(r):
    n = N(1.5)
    t = T(n)
    x = crepitio(r, n, 90, 0.35, 1200, 10000) * 1.4 + rumore(r, n, 900, 9000) * colpo(n, 0.0002, 0.016) * 2.2
    x += np.sign(np.sin(2 * np.pi * 100 * t)) * rumore(r, n, 500, 5000) * colpo(n, 0.001, 0.09) * 1.2
    x += onda(n, 1.8, 2.2) + botta(n, 160, 50, 0.03, 0.12) * 1.9
    return eco(r, satura(x, 3.0), 0.5, 0.6, 2400, ((0.09, 0.5), (0.2, 0.4), (0.37, 0.25)))


def ioni(r):
    n = N(2.0)
    t = T(n)
    su = np.sin(2 * np.pi * np.cumsum(90 + 900 * np.minimum(1, t / 0.07) ** 2) / SR) * (t < 0.07) * (t / 0.07) * 0.5
    b = np.zeros(n)
    metti(b, plasma(r, 1.8, 70, 1.6, 0.5) + laser(r, 1.8, 1400, 60, 0.09, 0.2, 1.4, 0.4, 25) * 0.5, 0.065)
    return su + b


P("arm_fulminatore", 4, 0.37, fulmine)
P("arm_ioni", 3, 0.41, ioni)
# ---------------------------------------------------------------- i Fedeli
P("arm_sole_tascabile", 3, 0.32, lambda r: sacro(r, 1.1, 620, 0.15, 0.25))
P("arm_trombone", 3, 0.41, lambda r: sacro(r, 2.0, 233, 1.0, 0.5))
P("arm_archibugio", 4, 0.36, lambda r: sacro(r, 1.3, 440, 0.45, 0.35))
P("arm_dardo_sole", 3, 0.40, lambda r: sacro(r, 2.2, 330, 0.9, 0.7) + schiocco(r, N(2.2), 0.6))
P("arm_aureola", 4, 0.29, lambda r: sacro(r, 0.9, 784, 0.08, 0.25))
P("arm_tromba", 2, 0.43, lambda r: sacro(r, 3.2, 131, 1.8, 0.95) + sacro(r, 3.2, 196, 1.2, 0.6) * 0.5)
P("arm_doppia_croce", 3, 0.41, lambda r: sacro(r, 1.8, 294, 1.0, 0.45) + sparo(r, 1.8, 3.0, 0.3, 0.12, (150, 48, 0.13, 2.2), 0.3) * 0.6)
# ---------------------------------------------------------------- gli Fnord
P("arm_sputa_acido", 4, 0.28, lambda r: umido(r, 0.6, 1.25, 0.1, 10) + rumore(r, N(0.6), 3500, 10000) * colpo(N(0.6), 0.03, 0.12) * 0.25)
P("arm_sciame", 4, 0.37, lambda r: umido(r, 1.3, 0.75, 0.9, 16, 0.25) + ali(r, N(1.3), 165, 0.35, 0.9))
P("arm_spine", 4, 0.28, lambda r: chitina(r, 0.5, r.uniform(0.95, 1.1), 0.1, 0.12))
P("arm_spina_nido", 3, 0.39, lambda r: chitina(r, 1.6, 0.6, 1.2, 0.5) + schiocco(r, N(1.6), 0.7, 0.001))
P("arm_spore", 4, 0.24, lambda r: umido(r, 0.7, 0.6, 0.2, 5) * 0.6 + rumore(r, N(0.7), 300, 3200) * colpo(N(0.7), 0.02, 0.11) * 1.3)
P("arm_uovo", 3, 0.36, lambda r: umido(r, 1.1, 0.5, 1.1, 12, 0.25) + tubo(r, 1.1, 105, 0.5) * 0.7)
P("arm_mozze_nido", 3, 0.40, lambda r: chitina(r, 1.3, 0.72, 1.0, 0.3) + umido(r, 1.3, 0.7, 0.8, 10) * 0.7)
# ---------------------------------------------------------------- esplosivi
P("arm_razzo_tascabile", 3, 0.33, lambda r: razzo(r, 1.1, 0.0, 0.25))
P("arm_lanciarazzi", 3, 0.40, lambda r: razzo(r, 2.0, 0.7, 0.45))
P("arm_quadruplo", 3, 0.38, lambda r: razzo(r, 1.4, 0.4, 0.3))
P("arm_lanciagranate", 3, 0.35, lambda r: tubo(r, 1.1, 170, 0.3))
P("arm_mortaio", 3, 0.42, lambda r: tubo(r, 2.4, 88, 1.8, 0.7))
P("arm_bombarda", 3, 0.42, lambda r: tubo(r, 2.0, 115, 1.2, 0.5) + razzo(r, 2.0, 0.8, 0.4) * 0.6)
P("arm_lacrima", 3, 0.42, lambda r: plasma(r, 2.6, 58, 1.8, 0.8) + laser(r, 2.6, 900, 48, 0.2, 0.35, 1.3, 0.6, 30) * 0.5)
# ---------------------------------------------------------------- mischia: il fendente
P("mis_spada", 3, 0.17, lambda r: spada(r, 0.5, 92, (0.13, 0.06)))
P("mis_spada_doppia", 3, 0.17, lambda r: spada(r, 0.42, 124, (0.09, 0.045)) + np.pad(spada(r, 0.3, 131, (0.1, 0.04)), (N(0.42) - N(0.3), 0)) * 0.7)
P("mis_frusta", 3, 0.27, lambda r: filo(r, 0.55, 900, (0.13, 0.06), 0.4) + schiocco(r, N(0.55), 1.5, 0.2) + crepitio(r, N(0.55), 20, 0.4) * 0.5)
P("mis_coltello", 4, 0.11, lambda r: filo(r, 0.22, 2300, (0.06, 0.022), 1, 2.4))
P("mis_machete", 4, 0.14, lambda r: filo(r, 0.32, 1300, (0.1, 0.036), 1, 2.4) + modi(r, N(0.32), [(2350, 0.06, 0.09), (3900, 0.04, 0.06)], 0.09))
P("mis_martello", 3, 0.17, lambda r: filo(r, 0.6, 300, (0.22, 0.085), 1.3, 1.5))
P("mis_pugno", 3, 0.24, lambda r: rumore(r, N(0.5), 900, 5000) * colpo(N(0.5), 0.004, 0.05) + scatto(r, N(0.5), 0.09, 0.9, 0.45, 2) + botta(N(0.5), 170, 60, 0.02, 0.06, 0.09) * 1.5)
P("mis_occhio", 3, 0.18, lambda r: spada(r, 0.55, 71, (0.14, 0.065), 14))
P("mis_solare", 3, 0.20, lambda r: filo(r, 0.8, 380, (0.18, 0.075), 1.0, 1.5) + np.pad(modi(r, N(0.6), [(330, 0.3, 0.2), (495, 0.2, 0.16), (905, 0.12, 0.1)], 0.02, 0.004), (N(0.8) - N(0.6), 0)))
P("mis_artigli", 4, 0.13, lambda r: sum(np.pad(filo(r, 0.2, 2600 + 500 * k, (0.05, 0.016), 0.7, 2.6), (N(0.02 * k), N(0.06) - N(0.02 * k)))[: N(0.2)] for k in range(3)))


# ---------------------------------------------------------------- i mezzi e le navi
def carro(r, col=None):
    n = N(3.8)
    x = sparo(r, 3.8, 7.0, 1.2, 0.26, (105, 40, 0.42, 3.3), 0.9, 4.6, ((0.32, 0.18, 0.4), (0.44, 0.22, 0.5)), eco_hi=1500, rimbalzi=((0.13, 0.6), (0.31, 0.45), (0.56, 0.32), (0.9, 0.2)), quanto=0.75)
    if col == "sole":
        x += sacro(r, 3.8, 110, 2.0, 0.9) * 0.8
    if col == "fnord":
        x = x * 0.55 + umido(r, 3.8, 0.38, 2.4, 22, 0.6) * 1.0 + chitina(r, 3.8, 0.35, 2.0, 0.6) * 0.6
    return x


P("vei_carro", 3, 0.43, carro)
P("vei_carro_sole", 3, 0.43, lambda r: carro(r, "sole"))
P("vei_carro_fnord", 3, 0.42, lambda r: carro(r, "fnord"))
P("vei_mitragliera", 4, 0.35, lambda r: sparo(r, 0.75, 2.0, 1.0, 0.055, (150, 54, 0.06, 2.4), 0.2, 3.7, ((0.028, 0.35, 0.5), (0.055, 0.3, 0.62))))
P("vei_mitra_sole", 4, 0.34, lambda r: sacro(r, 0.7, 523, 0.25, 0.18) + sparo(r, 0.7, 1.6, 0.4, 0.04, (150, 58, 0.05, 1.9), 0.15) * 0.7)
P("vei_mitra_fnord", 4, 0.33, lambda r: chitina(r, 0.65, 0.62, 0.6, 0.18) + umido(r, 0.65, 0.8, 0.2, 4) * 0.4)
P("vei_razzo", 3, 0.40, lambda r: razzo(r, 1.8, 1.0, 0.45))
P("vei_gundam", 3, 0.43, lambda r: laser(r, 2.4, 1500, 52, 0.1, 0.3, 1.9, 0.8, 40) + sparo(r, 2.4, 5.0, 0.6, 0.2, (115, 42, 0.28, 2.6), 0.6) * 0.8)
P("vei_gundam_sole", 3, 0.43, lambda r: sacro(r, 2.6, 98, 2.0, 0.9) + plasma(r, 2.6, 60, 1.6, 0.6) * 0.6)
P("vei_gundam_fnord", 3, 0.42, lambda r: umido(r, 2.0, 0.42, 2.0, 20, 0.5) + chitina(r, 2.0, 0.42, 1.6, 0.5))
P("torretta", 4, 0.31, lambda r: sparo(r, 0.8, 1.2, 1.0, 0.04, (190, 72, 0.045, 1.9), 0.18, 3.0, ((0.03, 0.4, 0.6), (0.062, 0.25, 1.4))))
P("torretta_pesante", 4, 0.35, lambda r: sparo(r, 0.95, 2.2, 0.9, 0.06, (145, 52, 0.07, 2.5), 0.24, 3.8, ((0.035, 0.4, 0.45), (0.07, 0.3, 0.6))))
P("nave_laser", 4, 0.35, lambda r: laser(r, 1.2, 2000, 120, 0.05, 0.11, 0.9, 0.4, 22))
P("nave_sole", 4, 0.35, lambda r: sacro(r, 1.4, 262, 0.7, 0.45))
P("nave_acido", 4, 0.34, lambda r: umido(r, 1.1, 0.55, 1.1, 14, 0.3) + chitina(r, 1.1, 0.5, 0.7) * 0.5)
# ---------------------------------------------------------------- i soldati degli altri (si sentono fra i palazzi: piu' coda, meno acuti)
P("sol_occhio", 4, 0.28, lambda r: taglia(sparo(r, 1.0, 1.0, 0.7, 0.036, (190, 84, 0.04, 1.5), 0.3, 2.6, ((0.035, 0.25, 0.8),), 1900, ((0.1, 0.55), (0.22, 0.4)), 0.7) + laser(r, 1.0, 1700, 330, 0.02, 0.03, 0.15, 0.2, 5) * 0.45, None, 6500))
P("sol_sole", 4, 0.28, lambda r: taglia(sacro(r, 1.1, 466, 0.2, 0.32), None, 6000))
P("sol_fnord", 4, 0.27, lambda r: taglia(chitina(r, 0.8, 0.85, 0.35, 0.26) + umido(r, 0.8, 1.0, 0.1, 6) * 0.6, None, 6000))
P("sol_mitragliere", 4, 0.31, lambda r: taglia(sparo(r, 0.9, 1.5, 0.7, 0.05, (165, 62, 0.055, 2.1), 0.28, 3.2, ((0.032, 0.3, 0.7),), 1800, ((0.1, 0.5), (0.22, 0.35)), 0.65), None, 6000))
P("sol_cecchino", 3, 0.36, lambda r: sparo(r, 2.2, 1.6, 1.7, 0.06, (185, 58, 0.09, 2.0), 0.7, 3.2, eco_hi=2000, rimbalzi=((0.12, 0.65), (0.28, 0.5), (0.5, 0.35)), quanto=0.85))


# ---------------------------------------------------------------- quando il colpo arriva
def carne(r):   # un colpo grosso addosso: il tonfo nel petto, le ossa, il bagnato
    n = N(0.5)
    x = botta(n, 170, 58, 0.02, 0.07) * 2.0 + rumore(r, n, 150, 1100) * colpo(n, 0.0008, 0.04) * 1.8
    x += rumore(r, n, 900, 4200) * colpo(n, 0.001, 0.018, 0.004) * 1.0
    for _ in range(7):
        x += modi(r, n, [(r.uniform(500, 1800), 0.5, 0.004)], r.uniform(0.002, 0.05))
    for _ in range(5):
        f = r.uniform(300, 900)
        x += botta(n, f, f * 0.5, 0.01, 0.012, r.uniform(0.02, 0.12)) * 0.4
    return eco(r, satura(x, 2.6), 0.08, 0.25, 1500, ())


def tonfo(r):   # il corpo che ricade
    n = N(0.6)
    x = botta(n, 120, 48, 0.02, 0.06) * 1.8 + rumore(r, n, 90, 700) * colpo(n, 0.002, 0.05) * 1.8
    q = r.uniform(0.09, 0.14)
    x += botta(n, 140, 60, 0.015, 0.03, q) * 0.8 + rumore(r, n, 250, 1800) * colpo(n, 0.002, 0.03, q) * 0.8
    return x + schegge(r, n, 14, 0.02, 0.35, 700, 3500, 0.25) + scatto(r, n, 0.03, 0.2, 0.6)


def brucia(r):
    n = N(0.9)
    return rumore(r, n, 1800, 9000) * colpo(n, 0.006, 0.2) * (0.7 + 0.5 * rumore(r, n, 10, 60)) * 1.4 + botta(n, 260, 90, 0.02, 0.04) * 0.9 + crepitio(r, n, 40, 0.6, 1500, 8000) * 0.5


def corazza(r):
    n = N(1.1)
    x = modi(r, n, [(210, 1.0, 0.16), (347, 0.8, 0.13), (590, 0.7, 0.1), (918, 0.5, 0.07), (1540, 0.4, 0.045), (2670, 0.3, 0.025)], 0, 0.05)
    x += botta(n, 160, 60, 0.02, 0.08) * 1.7 + rumore(r, n, 1200, 8000) * colpo(n, 0.0003, 0.01) * 1.5
    return eco(r, satura(x, 2.2) + schegge(r, n, 16, 0.02, 0.4, 2500, 8000, 0.25), 0.2, 0.35, 2600, ((0.08, 0.3),))


P("hit_carne", 4, 0.28, carne)
P("hit_tonfo", 4, 0.19, tonfo)
P("hit_brucia", 3, 0.16, brucia)
P("hit_scossa", 3, 0.19, lambda r: crepitio(r, N(0.6), 60, 0.4, 1500, 9000) * 1.3 + np.sign(np.sin(2 * np.pi * 100 * T(N(0.6)))) * rumore(r, N(0.6), 400, 4000) * colpo(N(0.6), 0.002, 0.12))
P("hit_acido", 3, 0.17, lambda r: rumore(r, N(1.0), 2500, 10000) * colpo(N(1.0), 0.03, 0.3) * 0.8 + umido(r, 1.0, 0.9, 0.2, 18) * 0.8)
P("hit_corazza", 4, 0.30, corazza)
# ---------------------------------------------------------------- ricaricare: una cella che si aggancia, una ghiandola che si riempie
P("reload_cella", 2, 0.15, lambda r: scatto(r, N(0.9), 0.01, 0.6, 1.2) + scatto(r, N(0.9), 0.36, 1.0, 0.7, 1.5) + botta(N(0.9), 220, 120, 0.01, 0.025, 0.36) * 0.9 + np.sin(2 * np.pi * np.cumsum(180 + 900 * np.clip((T(N(0.9)) - 0.4) / 0.4, 0, 1) ** 1.5) / SR) * np.clip((T(N(0.9)) - 0.4) / 0.1, 0, 1) * np.exp(-np.maximum(T(N(0.9)) - 0.75, 0) / 0.04) * 0.25)
P("reload_ghiandola", 2, 0.15, lambda r: np.pad(umido(r, 0.5, 0.7, 0.0, 14), (0, N(0.9) - N(0.5))) * 0.8 + metti(np.zeros(N(0.9)), umido(r, 0.4, 1.1, 0.0, 8), 0.42) + metti(np.zeros(N(0.9)), chitina(r, 0.3, 0.9, 0), 0.6) * 0.5)


if __name__ == "__main__":
    dove = sys.argv[1]
    os.makedirs(dove, exist_ok=True)
    arg = sys.argv[2:]
    nomi = list(SUONI)
    if "--parte" in arg:
        k, tot = map(int, arg[arg.index("--parte") + 1].split("/"))
        nomi = nomi[k::tot]
    elif arg:
        nomi = [n for n in nomi if n in arg]
    for nome in nomi:
        quanti, forza, f = SUONI[nome]
        for v in range(1, quanti + 1):
            r = np.random.default_rng(zlib.crc32(("%s%d" % (nome, v)).encode()))
            x = finito(f(r), forza)
            with wave.open(os.path.join(dove, nome + ("_%d" % v if v > 1 else "") + ".wav"), "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(2)
                w.setframerate(SR)
                w.writeframes((x.T * 32767).astype("<i2").tobytes())
    print("scritti", len(nomi), "suoni in", dove)

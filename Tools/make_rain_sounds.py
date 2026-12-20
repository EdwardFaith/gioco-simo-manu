# EYE IN THE SKY - (Claude di Manu) i suoni della pioggia, sintetizzati (nessun file scaricato).
#
# 1) python Tools/make_rain_sounds.py CARTELLA          -> scrive amb_rain.wav, thunder.wav (serve numpy)
# 2) (editor chiuso) EYE_WAV=CARTELLA UnrealEditor-Cmd.exe EyeInTheSky.uproject -run=pythonscript
#        -script="Tools/make_rain_sounds.py" -unattended -nop4      -> li importa in /Game/Audio come S_<nome>
import os
import sys

NAMES = ("amb_rain", "thunder")


def synth(folder):
    import wave
    import numpy as np
    sr = 44100
    rng = np.random.default_rng(7)

    def band(n, lo, hi, tilt=0.0):
        # rumore filtrato in frequenza (e' periodico: il giro si chiude senza scatti)
        f = np.fft.rfftfreq(n, 1 / sr)
        s = np.fft.rfft(rng.standard_normal(n))
        g = (1 / (1 + (lo / np.maximum(f, 1)) ** 4)) * (1 / (1 + (f / hi) ** 4)) * np.maximum(f / 1000, 0.02) ** tilt
        x = np.fft.irfft(s * g, n)
        return x / np.abs(x).max()

    def save(name, x):
        x = np.clip(x / np.abs(x).max() * 0.85, -1, 1)
        with wave.open(os.path.join(folder, name + ".wav"), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(sr)
            w.writeframes((x * 32767).astype("<i2").tobytes())

    # pioggia: scroscio lontano + tante gocce vicine, giro di 8 secondi
    n = sr * 8
    x = band(n, 500, 7000, -0.35) * 0.5 + band(n, 120, 600) * 0.12
    for _ in range(1900):
        at = rng.integers(0, n)
        ln = int(rng.uniform(0.003, 0.02) * sr)
        t = np.arange(ln) / sr
        fr = rng.uniform(900, 5200)
        d = np.sin(2 * np.pi * fr * t * (1 + t * 12)) * np.exp(-t * rng.uniform(250, 700)) * rng.uniform(0.04, 0.4) ** 1.5
        x[(at + np.arange(ln)) % n] += d
    save("amb_rain", x)

    # tuono: lo schiocco, poi il brontolio che rotola via
    n = int(sr * 6.5)
    t = np.arange(n) / sr
    low = band(n, 25, 130)
    roll = np.zeros(n)
    for c, a, w in ((0.15, 1.0, 0.3), (0.8, 0.8, 0.5), (1.7, 0.6, 0.6), (2.9, 0.4, 0.9), (4.2, 0.2, 1.0)):
        roll += a * np.exp(-((t - c) / w) ** 2)
    x = low * roll + band(n, 200, 2500) * np.exp(-t * 7) * 0.45 * (t > 0.02)
    x *= np.minimum(1, (n - np.arange(n)) / (sr * 1.0))
    save("thunder", x)
    print("scritti in", folder)


def imp(folder):
    import unreal
    for nm in NAMES:
        t = unreal.AssetImportTask()
        t.set_editor_property("filename", os.path.join(folder, nm + ".wav"))
        t.set_editor_property("destination_path", "/Game/Audio")
        t.set_editor_property("destination_name", "S_" + nm)
        t.set_editor_property("automated", True)
        t.set_editor_property("replace_existing", True)
        t.set_editor_property("save", False)
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
        s = unreal.EditorAssetLibrary.load_asset("/Game/Audio/S_" + nm)
        s.set_editor_property("looping", nm.startswith("amb_"))
        unreal.EditorAssetLibrary.save_asset("/Game/Audio/S_" + nm, False)
        unreal.log_warning("SUONO importato: " + nm)


if os.environ.get("EYE_WAV"):
    imp(os.environ["EYE_WAV"])
else:
    synth(sys.argv[1])

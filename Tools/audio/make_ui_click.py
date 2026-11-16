"""Synthesizes the menu click (Tools/audio/sounds/ui_click.wav): a short two-tone blip plus a tiny noise transient.
build_blueprints.py imports it as /Game/Audio/UI_Click. Edit the numbers and rerun to change the sound."""
import wave
import numpy as np

SR = 44100
DUR = 0.09
TARGET_RMS_DB = -22.0
OUT = r"E:\Workspace\Slasher\Tools\audio\sounds\ui_click.wav"

rng = np.random.default_rng(7)
t = np.arange(int(SR * DUR)) / SR
tone_low = np.sin(2 * np.pi * 880 * t) * np.exp(-t / 0.025)
tone_high = np.sin(2 * np.pi * 1320 * t) * np.exp(-t / 0.015) * 0.6
noise = rng.standard_normal(len(t)) * np.exp(-t / 0.002) * 0.5
x = tone_low + tone_high + noise
x *= np.minimum(1.0, t / 0.001)                       # 1 ms attack, no pop
x *= np.minimum(1.0, (DUR - t) / 0.01)                # 10 ms release
x *= 10 ** (TARGET_RMS_DB / 20) / np.sqrt((x ** 2).mean())
peak = np.abs(x).max()
if peak > 0.9:
    x *= 0.9 / peak
pcm = (x * 32767).astype("<i2")
with wave.open(OUT, "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(SR)
    w.writeframes(pcm.tobytes())
print("rms %.1f dB, peak %.1f dB" % (20 * np.log10(np.sqrt((x ** 2).mean())), 20 * np.log10(np.abs(x).max())))

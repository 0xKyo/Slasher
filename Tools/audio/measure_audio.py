"""Step 2: measures the loudness of the exported WAVs and writes Tools/audio/audio_gains.json.

Loudness = RMS (high-passed at ~100 Hz) over the active part of the clip (blocks within 20 dB of the loudest).
Every SFX is brought to SFX_TARGET_DB and every music track to MUSIC_TARGET_DB (a bit louder). Gains are
capped so nothing is boosted past 0 dBFS peak. Edit the two targets and rerun to rebalance everything.
"""
import glob, json, os, wave
import numpy as np

SFX_TARGET_DB = -24.9         # was -23.0; x0.8 (20% quieter)
MUSIC_TARGET_DB = -20.0     # 3 dB above the effects
SRC = r"E:\Workspace\Slasher\Saved\AudioExport"
OUT = r"E:\Workspace\Slasher\Tools\audio\audio_gains.json"


def load(path):
    w = wave.open(path)
    n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
    sr = w.getframerate()
    raw = w.readframes(n)
    if sw == 2:
        x = np.frombuffer(raw, "<i2").astype(np.float64) / 32768
    elif sw == 3:
        b = np.frombuffer(raw, np.uint8).reshape(-1, 3).astype(np.int32)
        x = (((b[:, 0] | (b[:, 1] << 8) | (b[:, 2] << 16)) << 8) >> 8) / 8388608.0
    elif sw == 4:
        x = np.frombuffer(raw, "<i4").astype(np.float64) / 2 ** 31
    else:
        raise ValueError(sw)
    return x.reshape(-1, ch), sr


def loudness_db(mono, sr):
    spec = np.fft.rfft(mono)
    f = np.fft.rfftfreq(len(mono), 1 / sr)
    spec *= 1 / np.sqrt(1 + (100.0 / np.maximum(f, 1e-3)) ** 4)
    y = np.fft.irfft(spec, len(mono))
    blk = int(0.4 * sr)
    n = len(y) // blk
    e = (y[:n * blk].reshape(n, blk) ** 2).mean(axis=1) if n >= 1 else np.array([(y ** 2).mean()])
    rms = np.sqrt(e[e > e.max() * 10 ** (-2.0)].mean())
    return 20 * np.log10(rms + 1e-9)


gains = {}
for p in sorted(glob.glob(os.path.join(SRC, "*.wav"))):
    name = os.path.basename(p)[:-4]
    x, sr = load(p)
    peak_db = 20 * np.log10(np.abs(x).max() + 1e-9)
    loud = loudness_db(x.mean(axis=1), sr)
    target = MUSIC_TARGET_DB if name.startswith("music_") else SFX_TARGET_DB
    gain_db = min(target - loud, -peak_db)          # never push the peak over 0 dBFS
    gains[name] = dict(loudness_db=round(float(loud), 1), peak_db=round(float(peak_db), 1),
                       gain_db=round(float(gain_db), 2), gain=round(float(10 ** (gain_db / 20)), 4))
    print("%-34s loud %6.1f  gain %+5.1f dB -> x%.3f" % (name, loud, gain_db, gains[name]["gain"]))
json.dump(gains, open(OUT, "w"), indent=1)

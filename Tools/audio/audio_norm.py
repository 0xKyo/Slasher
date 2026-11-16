"""Normalized copies of the pack sounds. The originals in /Game/External are never touched: each sound used by
the game is duplicated into /Game/Audio with the gain from Tools/audio/audio_gains.json (see measure_audio.py).
SoundWave copies get `volume`, SoundCue copies get `volume_multiplier`.
"""
import json
import unreal

EAL = unreal.EditorAssetLibrary
GAINS = json.load(open(r"E:\Workspace\Slasher\Tools\audio\audio_gains.json", encoding="utf-8"))
DST = "/Game/Audio/"


def normalized(src_path, key):
    gain = GAINS.get(key, {}).get("gain")
    src = unreal.load_asset(src_path)
    if gain is None or src is None:
        unreal.log_warning("[audio_norm] no gain for %s, using the original" % key)
        return src
    dst_path = DST + "N_" + key
    if not EAL.does_asset_exist(dst_path):
        EAL.duplicate_asset(src_path, dst_path)
    dst = unreal.load_asset(dst_path)
    prop = "volume" if isinstance(dst, unreal.SoundWave) else "volume_multiplier"
    # Absolute: the gain was measured on the raw wave, so any multiplier the original cue carried is replaced.
    dst.set_editor_property(prop, gain)
    EAL.save_loaded_asset(dst)
    return dst


def sfx(folder, asset_path):
    return normalized(asset_path, "sfx_%s_%s" % (folder, asset_path.split("/")[-1].split(".")[0]))


def music(track):
    """track like '02_EXPLORING_THIS_LAND' -> normalized copy of its looping cue."""
    return normalized("/Game/External/FORGOTTEN_REALMS/CUES/FORGOTTEN_REALMS_%s_Loop_Cue" % track, "music_" + track)

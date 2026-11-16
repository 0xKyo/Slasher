"""Step 1 of audio normalization: exports the source WAVs of every sound the game uses to Saved/AudioExport.

Run: UnrealEditor-Cmd.exe Slasher.uproject -ExecutePythonScript=Tools/audio/export_audio.py -unattended -nullrhi
Then: python Tools/audio/measure_audio.py   (writes Tools/audio/audio_gains.json)
Then: build_blueprints.py / build_levels.py pick the gains up through Tools/audio/audio_norm.py.
"""
import os
import unreal

EAL = unreal.EditorAssetLibrary
OUT = r"E:\Workspace\Slasher\Saved\AudioExport"
os.makedirs(OUT, exist_ok=True)

items = {}
for folder in ("Swing", "Sword", "Orcs", "Combat", "Beings", "Enchantment"):
    for p in EAL.list_assets("/Game/External/RPG_Fantasy_SFX/" + folder, recursive=False, include_folder=False):
        items["sfx_%s_%s" % (folder, p.split("/")[-1].split(".")[0])] = p
for n in ("01_BATTLEFIELD", "02_EXPLORING_THIS_LAND", "03_DARKNESS_MY_FRIEND", "06_AN_EVENING_AT_THE_TAVERN"):
    items["music_" + n] = "/Game/External/FORGOTTEN_REALMS/WAVS/FORGOTTEN_REALMS_%s_Loop" % n

for name, p in items.items():
    a = unreal.load_asset(p)
    if not isinstance(a, unreal.SoundWave):
        unreal.log_warning("not a SoundWave: " + p)
        continue
    task = unreal.AssetExportTask()
    task.object = a
    task.filename = os.path.join(OUT, name + ".wav")
    task.automated = True
    task.replace_identical = True
    task.prompt = False
    unreal.Exporter.run_asset_export_task(task)

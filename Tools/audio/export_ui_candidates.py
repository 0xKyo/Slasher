"""Exports candidate click sounds (Locks, Inventory, Books) to Saved/UiCandidates for measuring."""
import os
import unreal

OUT = r"E:\Workspace\Slasher\Saved\UiCandidates"
os.makedirs(OUT, exist_ok=True)
for folder in ("Locks", "Inventory", "Books"):
    for p in unreal.EditorAssetLibrary.list_assets("/Game/External/RPG_Fantasy_SFX/" + folder, recursive=False, include_folder=False):
        a = unreal.load_asset(p)
        if not isinstance(a, unreal.SoundWave):
            continue
        t = unreal.AssetExportTask()
        t.object = a
        t.filename = os.path.join(OUT, "%s_%s.wav" % (folder, p.split("/")[-1].split(".")[0]))
        t.automated = True
        t.replace_identical = True
        t.prompt = False
        unreal.Exporter.run_asset_export_task(t)

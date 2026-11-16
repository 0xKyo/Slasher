"""Dev helper: sets the hero weapon transform (and a close camera) from env vars, to try grips.
SWORD_ROT="roll,pitch,yaw"  SWORD_LOC="x,y,z"  CAM="distance"
"""
import os
import unreal

bp = unreal.load_asset("/Game/Blueprints/BP_SlasherHero")
cdo = unreal.get_default_object(bp.generated_class())
w = cdo.get_editor_property("weapon")
if os.environ.get("SWORD_ROT"):
    r = [float(v) for v in os.environ["SWORD_ROT"].split(",")]
    w.set_editor_property("relative_rotation", unreal.Rotator(r[0], r[1], r[2]))
if os.environ.get("SWORD_LOC"):
    l = [float(v) for v in os.environ["SWORD_LOC"].split(",")]
    w.set_editor_property("relative_location", unreal.Vector(l[0], l[1], l[2]))
if os.environ.get("CAM"):
    cdo.set_editor_property("camera_distance", float(os.environ["CAM"]))
unreal.BlueprintEditorLibrary.compile_blueprint(bp)
unreal.EditorAssetLibrary.save_loaded_asset(bp)
unreal.log("[set_sword] done rot=%s loc=%s cam=%s" % (os.environ.get("SWORD_ROT"), os.environ.get("SWORD_LOC"), os.environ.get("CAM")))

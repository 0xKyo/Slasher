import sys
import traceback
import unreal
sys.path.insert(0, r"E:\Workspace\Slasher\Tools\build")
import importlib
import terrain_lib
importlib.reload(terrain_lib)

LOG = []


def log(m):
    LOG.append(str(m))


try:
    t = terrain_lib.Terrain(11, 1900, [(800, 1200, 330), (-800, -1200, 330), (1200, -800, 330)])
    terrain_lib.build_mesh_asset(t, "SM_Island_Test", log=log)
except Exception:
    LOG.append(traceback.format_exc())
open(r"E:\Workspace\Slasher\Tools\logs\test_terrain.log", "w", encoding="utf-8").write("\n".join(LOG))

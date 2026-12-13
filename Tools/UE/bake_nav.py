"""Open Lvl_Intro (the editor startup map), wait for the editor's navmesh build, verify a path, save, quit."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal
from xue import log

log("==== bake_nav")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
world = unreal.EditorLevelLibrary.get_editor_world()
V = lambda x, y, z: unreal.Vector(float(x), float(y), float(z))
if "Lvl_Intro" not in world.get_path_name():
    les.load_level("/Game/Maps/Lvl_Intro")
    world = unreal.EditorLevelLibrary.get_editor_world()
log("  world", world.get_path_name())
unreal.SystemLibrary.execute_console_command(world, "RebuildNavigation")
st = {"t": 0.0, "idle": 0.0, "next": 0.0, "h": None}

def probe():
    p = unreal.NavigationSystemV1.find_path_to_location_synchronously(world, V(-300, 1500, 100), V(13800, 0, 100))
    return len(p.get_editor_property("path_points")) if p else 0

def tick(dt):
    st["t"] += dt
    b = unreal.NavigationSystemV1.is_navigation_being_built(world)
    st["idle"] = 0.0 if b else st["idle"] + dt
    if st["t"] >= st["next"]:
        st["next"] += 10.0
        log(f"  t={st['t']:.0f}s building={b} path(start->outpost)={probe()}")
    if (st["idle"] > 5.0 and st["t"] > 8.0 and probe() > 1) or st["t"] > 600.0:
        unreal.unregister_slate_post_tick_callback(st["h"])
        les.save_current_level()
        log(f"  navmesh baked in ~{st['t']:.0f}s; path points: {probe()}; saved")
        unreal.SystemLibrary.quit_editor()
st["h"] = unreal.register_slate_post_tick_callback(tick)

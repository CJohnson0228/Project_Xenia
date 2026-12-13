"""Build /Game/Maps/Lvl_Intro: kit placements + lighting + ground stand-ins + gameplay actors.
Rebuilds the map from scratch each run (your edits belong in the kit meshes, which reimport in place,
or in a copy of this map). Placements: Modelling_WIP/environments/export/level_placements.json.
Gameplay data: builddocs/Lvl_Intro_Blockout.json (UE cm).
"""
import json, math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal
from xue import *

import traceback
try:
    log("==== build_level")
    MAP = "/Game/Maps/Lvl_Intro"
    KIT = "/Game/Xenia/Kit"
    MATP = "/Game/Xenia/Materials"
    ensure_dir("/Game/Maps")

    placements = json.load(open(os.path.join(ENV, "export", "level_placements.json")))
    blockout = json.load(open(os.path.join(PROJECT, "builddocs", "Lvl_Intro_Blockout.json")))

    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    if EAL.does_asset_exist(MAP):
        raise RuntimeError("Lvl_Intro already exists: delete Content/Maps/Lvl_Intro.umap first (run_build_level.sh does this)")
    try:
        ok = les.new_level(MAP, False)
    except TypeError:
        ok = les.new_level(MAP)
    log("new level", ok)
    world = unreal.EditorLevelLibrary.get_editor_world()
    # safety: never build into whatever map the editor happened to open
    if not ok or MAP not in world.get_path_name():
        raise RuntimeError(f"new level not active (ok={ok}, world={world.get_path_name()}); aborting without saving")

    V = lambda x, y, z: unreal.Vector(float(x), float(y), float(z))
    R = lambda yaw=0.0, pitch=0.0, roll=0.0: unreal.Rotator(roll, pitch, yaw)   # Rotator(roll, pitch, yaw)

    def spawn(cls, loc, rot=None, folder=None, label=None):
        a = eas.spawn_actor_from_class(cls, loc, rot or R())
        if folder: a.set_folder_path(folder)
        if label: a.set_actor_label(label)
        return a

    # ------------------------------------------------------------------ kit
    mesh_cache = {}
    def mesh(name):
        if name not in mesh_cache:
            found = None
            for cat in ("Architecture", "Floors", "Railings", "Cover", "Props", "Hero", "Background"):
                p = f"{KIT}/{cat}/{name}"
                if EAL.does_asset_exist(p):
                    found = unreal.load_asset(p); break
            mesh_cache[name] = found
        return mesh_cache[name]

    arch = None
    count = 0
    for p in placements:
        sm = mesh(p["mesh"])
        if not sm:
            log("missing mesh", p["mesh"]); continue
        rot = unreal.MathLibrary.make_rot_from_xz(V(*p["fwd"]), V(*p["up"]))
        a = eas.spawn_actor_from_object(sm, V(*p["loc"]), rot)
        a.set_actor_scale3d(V(*p["scale"]))
        a.set_folder_path(f"Kit/{p['zone']}")
        if p["mesh"] == "SM_stage_arch_30":
            arch = a
        count += 1
    log("kit actors", count)
    if arch:
        arch.tags = ["StageArch"]
        arch.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)

    # ------------------------------------------------------------------ lighting
    sun = spawn(unreal.DirectionalLight, V(0, 0, 3000), R(yaw=-35, pitch=-38), "Lighting", "Sun")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sc.set_editor_property("intensity", 9.0)
    sc.set_editor_property("atmosphere_sun_light", True)
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    spawn(unreal.SkyAtmosphere, V(0, 0, 0), None, "Lighting", "SkyAtmosphere")
    sky = spawn(unreal.SkyLight, V(0, 0, 2000), None, "Lighting", "SkyLight")
    skc = sky.get_component_by_class(unreal.SkyLightComponent)
    skc.set_editor_property("real_time_capture", True)
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog = spawn(unreal.ExponentialHeightFog, V(0, 0, -200), None, "Lighting", "HeightFog")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.004)
    try:
        spawn(unreal.VolumetricCloud, V(0, 0, 0), None, "Lighting", "Clouds")
    except Exception as e:
        log("clouds skipped", e)
    ppv = spawn(unreal.PostProcessVolume, V(0, 0, 0), None, "Lighting", "PostProcess")
    ppv.set_editor_property("unbound", True)
    s = ppv.get_editor_property("settings")
    s.set_editor_property("override_auto_exposure_bias", True); s.set_editor_property("auto_exposure_bias", 0.6)
    s.set_editor_property("override_bloom_intensity", True); s.set_editor_property("bloom_intensity", 0.9)
    ppv.set_editor_property("settings", s)

    # interior fill lights from the blockout light list
    for i, L in enumerate(blockout.get("lights", [])):
        pl = spawn(unreal.PointLight, V(*L), None, "Lighting/Interior", f"Interior_{i:02d}")
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        c.set_editor_property("intensity", 300.0)
        c.set_editor_property("attenuation_radius", 2200.0)
        c.set_editor_property("light_color", unreal.Color(220, 240, 255, 255))
        c.set_mobility(unreal.ComponentMobility.MOVABLE)

    # ------------------------------------------------------------------ ground stand-ins (not kit assets)
    plane = unreal.load_asset("/Engine/BasicShapes/Plane")
    for label, mi, (cx, cy, cz), (sx, sy) in (("Water", "MI_Xenia_Water", (20000, -20000, -300), (2600, 2600)),
                                              ("Sand", "MI_Xenia_Sand", (9000, -3850, -150), (420, 63)),
                                              ("Lawn", "MI_Xenia_Lawn", (7500, 16400, -150), (430, 312))):
        a = eas.spawn_actor_from_object(plane, V(cx, cy, cz), R())
        a.set_actor_scale3d(V(sx, sy, 1)); a.set_actor_label(f"Ground_{label}"); a.set_folder_path("Ground")
        a.static_mesh_component.set_material(0, unreal.load_asset(f"{MATP}/{mi}"))

    # ------------------------------------------------------------------ navigation
    nav = spawn(unreal.NavMeshBoundsVolume, V(20000, 0, 800), None, "Gameplay", "NavBounds")
    nav.set_actor_scale3d(V(52000 / 200.0, 30000 / 200.0, 3200 / 200.0))
    org, ext = nav.get_actor_bounds(False)
    log("nav bounds extent", ext)

    # ------------------------------------------------------------------ gameplay
    GM = unreal.load_class(None, "/Script/Project_Xenia.XeniaGameMode")
    world.get_world_settings().set_editor_property("default_game_mode", GM)

    C_NPC = unreal.load_class(None, "/Script/Project_Xenia.XeniaNPC")
    C_TRG = unreal.load_class(None, "/Script/Project_Xenia.XeniaTriggerVolume")
    C_INT = unreal.load_class(None, "/Script/Project_Xenia.XeniaInteractable")
    C_BLK = unreal.load_class(None, "/Script/Project_Xenia.XeniaBlocker")
    C_DIR = unreal.load_class(None, "/Script/Project_Xenia.XeniaMissionDirector")
    Team = unreal.XeniaTeam

    spawn(C_DIR, V(0, 0, 500), None, "Gameplay", "MissionDirector")

    start = blockout["routes"]["Main"][0]["points"][0]
    yaw = math.degrees(math.atan2(0 - start[1], 0 - start[0]))
    spawn(unreal.PlayerStart, V(start[0], start[1], 120), R(yaw=yaw), "Gameplay", "PlayerStart")

    for t in blockout["triggers"]:
        a = spawn(C_TRG, V(*t["center"]), None, "Gameplay/Triggers", t["id"])
        a.set_editor_property("trigger_id", t["id"])
        a.get_editor_property("box").set_box_extent(V(*t["extent"]), False)

    def point(tag, loc):
        a = spawn(unreal.TargetPoint, V(*loc), None, "Gameplay/Points", tag)
        a.tags = [tag]
    for tag, loc in (("FleePoint_West", (-3000, 0, 50)), ("FleePoint_East", (15500, 0, 50)),
                     ("Gate_HQ", (32000, 3600, 650)), ("Gate_Shelter", (32000, -5200, 50)), ("ExfilPoint", (42000, 2000, 650))):
        point(tag, loc)

    def blocker(bid, loc):
        a = spawn(C_BLK, V(*loc), None, "Gameplay", bid)
        a.set_editor_property("blocker_id", bid)
        a.set_actor_scale3d(V(10.4, 0.4, 4.6))
        a.get_editor_property("mesh").set_material(0, unreal.load_asset(f"{MATP}/MI_Xenia_Blocker"))
    blocker("Block_HQ", (32000, 1500, 830))
    blocker("Block_Shelter", (32000, -1500, 830))

    def interactable(iid, loc, prompt, hold):
        a = spawn(C_INT, V(*loc), None, "Gameplay/Interactables", iid)
        a.set_editor_property("interact_id", iid)
        a.set_editor_property("prompt", prompt)
        a.set_editor_property("hold_time", hold)

    def npc(loc, team, label, group=None, hidden=False, heavy=False, role=None, yaw=0.0):
        a = spawn(C_NPC, V(loc[0], loc[1], loc[2] + 10), R(yaw=yaw), f"Gameplay/NPC/{label.split('_')[0]}", label)
        a.set_editor_property("team", team)
        if group: a.set_editor_property("activation_id", group)
        a.set_editor_property("hidden_until_active", hidden)
        a.set_editor_property("heavy", heavy)
        if role: a.set_editor_property("story_role", role)
        return a

    blocks = blockout["blocks"]
    trg02 = next(t for t in blockout["triggers"] if t["id"] == "TRG-02")["center"]
    z1_civs = [b for b in blocks if b["code"] == "N01" and b["zone"] == "Z1"]
    trapped = min(z1_civs, key=lambda b: math.dist(b["center"][:2], trg02[:2])) if z1_civs else None

    n = 0
    for b in blocks:
        code, zone, c = b["code"], b["zone"], b["center"]
        if code == "N01":
            role = "Trapped" if b is trapped else ("Shelter" if zone == "ZA" else None)
            npc(c, Team.CIVILIAN, f"Civilian_{b['id']}", role=role, yaw=-90 if zone == "Z0" else 0)
        elif code == "N07":
            npc(c, Team.CIVILIAN, f"Performer_{b['id']}", role="Performer", yaw=90)
        elif code == "N02" and zone == "Z0":
            npc(c, Team.ALLY, "Friend", role="Friend")
        elif code == "N03":
            npc(c, Team.ALLY, "Recruit", role="Recruit")
        elif code == "N04":
            npc(c, Team.ALLY, f"Guard_{zone}")
        elif code == "N05":
            group = {"Z2": "Z2", "Z3": "Z3", "ZA": "ZA_W1"}.get(zone) or ("ZB_U" if c[2] > 1000 else "ZB_L")
            npc(c, Team.ENEMY, f"Invader_{group}_{b['id']}", group=group, hidden=True)
        elif code == "N06":
            group = "ZA_HEAVY" if zone == "ZA" else "ZB_HEAVY"
            npc(c, Team.ENEMY, f"Heavy_{group}", group=group, hidden=True, heavy=True)
        else:
            continue
        n += 1
    # second defend wave lands around the beach drop pods
    for px, py in ((41000, -9800), (38500, -10800)):
        for k, (ox, oy) in enumerate(((350, 0), (-300, 250), (0, -350))):
            npc((px + ox, py + oy, 96), Team.ENEMY, f"Invader_ZA_W2_{px}_{k}", group="ZA_W2", hidden=True)
            n += 1
    log("npcs", n)

    if trapped:
        tc = trapped["center"]
        interactable("Rescue", (tc[0], tc[1], 100), "Free the trapped civilian", 1.5)
    interactable("Weapon", (13800, 1250, 100), "Take a rifle from the rack", 0.8)
    interactable("Intel", (36300, 7550, 1300), "Download the intel", 5.0)

    les.save_current_level()
    log("saved (pre-nav)", MAP)

    log("level saved; bake_nav.py bakes the navmesh next (run_build_level.sh runs both)")
    unreal.SystemLibrary.quit_editor()
except Exception:
    log(traceback.format_exc())
    unreal.SystemLibrary.quit_editor()

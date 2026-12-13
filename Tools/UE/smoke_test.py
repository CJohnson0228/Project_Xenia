"""Automated walkthrough of Lvl_Intro in PIE: teleports through the triggers, completes interactions,
defeats each enemy group, screenshots each beat. Runs branch A (civilians) then branch B (HQ).
Results: Tools/UE/last_run.log, screenshots in Saved/Screenshots/.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal
from xue import log

log("==== smoke_test")
unreal.EditorPythonScripting.set_keep_python_script_alive(True)   # -ExecutePythonScript would otherwise quit right away
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ues = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
GS = unreal.GameplayStatics
C_NPC = unreal.load_class(None, "/Script/Project_Xenia.XeniaNPC")
C_INT = unreal.load_class(None, "/Script/Project_Xenia.XeniaInteractable")
C_DIR = unreal.load_class(None, "/Script/Project_Xenia.XeniaMissionDirector")
V = lambda x, y, z: unreal.Vector(float(x), float(y), float(z))

def world():
    return ues.get_game_world()

def pawn():
    return GS.get_player_pawn(world(), 0)

def tp(x, y, z, yaw=0):
    p = pawn()
    if p:
        p.set_actor_location_and_rotation(V(x, y, z), unreal.Rotator(0, 0, yaw), False, True)
        pc = GS.get_player_controller(world(), 0)
        if pc: pc.set_control_rotation(unreal.Rotator(0, -10, yaw))

def complete(iid):
    for a in GS.get_all_actors_of_class(world(), C_INT):
        if str(a.get_editor_property("interact_id")) == iid:
            a.complete(); return
    log("  !! interactable not found", iid)

def npcs(group=None):
    out = []
    for a in GS.get_all_actors_of_class(world(), C_NPC):
        if group is None or str(a.get_editor_property("activation_id")) == group:
            out.append(a)
    return out

def kill(group):
    pc = GS.get_player_controller(world(), 0)
    hit = 0
    for a in npcs(group):
        GS.apply_damage(a, 5000.0, pc, pawn(), None); hit += 1
    log(f"  killed {group}: {hit}")

def note(tag):
    d = GS.get_all_actors_of_class(world(), C_DIR)
    obj = d[0].get_editor_property("objective") if d else "<no director>"
    p = pawn()
    log(f"  [{tag}] objective: {obj} | player at {p.get_actor_location() if p else None}")

def shot(name):
    unreal.AutomationLibrary.take_high_res_screenshot(1600, 900, f"{name}.png")

moves = {}
def snap_positions(group):
    moves.clear()
    for a in npcs(group):
        moves[a.get_name()] = a.get_actor_location()

def report_moves(group):
    dist = [ (a.get_actor_location() - moves[a.get_name()]).length() for a in npcs(group) if a.get_name() in moves ]
    log(f"  AI movement in {group}: {[round(d) for d in dist]} cm")

all_pos = {}
def snap_all():
    all_pos.clear()
    for a in npcs():
        all_pos[a.get_name()] = (a.get_actor_location(), a)
def report_all(tag):
    moved = {}
    for name, (p0, a) in all_pos.items():
        try:
            d = (a.get_actor_location() - p0).length()
        except Exception:
            continue
        key = str(a.get_editor_property("team")).split(".")[-1] + ":" + (str(a.get_editor_property("story_role")) or "-")
        moved.setdefault(key, []).append(round(d))
    log(f"  [{tag}] NPC movement since snapshot (cm): " + "; ".join(f"{k} {sorted(v, reverse=True)[:6]}" for k, v in moved.items()))

def nav_check():
    path = unreal.NavigationSystemV1.find_path_to_location_synchronously(world(), V(-300, 1500, 100), V(13800, 0, 100))
    pts = path.get_editor_property("path_points") if path else []
    log(f"  navmesh path amphitheater->outpost: {len(pts)} points")

common = [
    (8, lambda: (nav_check(), note("start"), shot("01_festival"))),
    (0, lambda: (tp(0, 900, 150, -90), snap_all())),
    (7, lambda: (note("attack"), shot("02_attack"))),
    (5, lambda: report_all("after attack")),
    (0, lambda: tp(7000, 200, 150, 0)),
    (2, lambda: (note("rescue"), complete("Rescue"))),
    (2, lambda: (note("rescued"), shot("03_rescue"))),
    (0, lambda: (tp(13800, 1000, 150, -90), complete("Weapon"))),
    (6.5, lambda: (note("outpost squad"), snap_positions("Z2"), shot("04_outpost_squad"))),
    (4, lambda: (report_moves("Z2"), shot("05_outpost_combat"), kill("Z2"))),
    (2, lambda: note("outpost clear")),
    (0, lambda: (tp(25000, 600, 750, 0), snap_all())),
    (6, lambda: (note("terrace"), shot("06_terrace"), report_all("terrace fight"), kill("Z3"))),
    (2, lambda: note("terrace clear")),
    (0, lambda: tp(32000, 0, 750, 0)),
    (2, lambda: (note("choice"), shot("07_choice"))),
]
branch_a = [
    (0, lambda: tp(32000, -2200, 500, -90)),
    (2, lambda: note("commit A")),
    (0, lambda: tp(32000, -9200, 150, -90)),
    (2, lambda: (note("shelter"), shot("A08_shelter"))),
    (0, lambda: tp(38000, -7500, 150, 0)),
    (6, lambda: (note("defend"), shot("A09_defend"), kill("ZA_W1"))),
    (3, lambda: (note("wave 2"), kill("ZA_W2"))),
    (3, lambda: (note("heavy"), shot("A10_heavy"), kill("ZA_HEAVY"))),
    (2, lambda: note("beach clear")),
    (0, lambda: tp(42000, 2400, 750, 90)),
    (2, lambda: (note("exfil"), shot("A11_end"))),
]
branch_b = [
    (0, lambda: tp(32000, 2400, 750, 90)),
    (2, lambda: note("commit B")),
    (0, lambda: tp(32000, 7000, 750, 90)),
    (4, lambda: (note("lobby"), shot("B08_lobby"))),
    (0, lambda: (tp(36300, 7350, 1300, 90), complete("Intel"))),
    (5, lambda: (note("intel"), shot("B09_heavy"), kill("ZB_L"), kill("ZB_U"), kill("ZB_HEAVY"))),
    (2, lambda: note("hq clear")),
    (0, lambda: tp(42000, 2400, 750, 90)),
    (2, lambda: (note("exfil"), shot("B10_end"))),
]
plan = [("A", common + branch_a), ("B", common + branch_b)]

state = {"run": 0, "step": -1, "t": 0.0, "phase": "start", "handle": None}

def tick(dt):
    if state.get("busy"):      # screenshots re-enter the slate tick; ignore nested calls
        return
    state["busy"] = True
    try:
        _tick(dt)
    finally:
        state["busy"] = False

def _tick(dt):
    try:
        s = state
        if s["phase"] == "start":
            if s["run"] >= len(plan):
                s["phase"] = "quit"; return
            log(f"--- branch {plan[s['run']][0]}")
            les.editor_request_begin_play()
            s["phase"] = "wait_pie"; s["t"] = 0.0
        elif s["phase"] == "wait_pie":
            s["t"] += dt
            if world() and pawn():
                s["phase"] = "run"; s["step"] = 0; s["t"] = 0.0
            elif s["t"] > 60:
                log("  !! PIE did not start"); s["phase"] = "quit"
        elif s["phase"] == "run":
            steps = plan[s["run"]][1]
            s["t"] += dt
            wait, fn = steps[s["step"]]
            if s["t"] >= wait:
                s["step"] += 1; s["t"] = 0.0
                fn()
                if s["step"] >= len(steps):
                    s["phase"] = "end_pie"; s["t"] = 0.0
        elif s["phase"] == "end_pie":
            s["t"] += dt
            if s["t"] > 2.0:
                les.editor_request_end_play()
                s["run"] += 1; s["phase"] = "cooldown"; s["t"] = 0.0
        elif s["phase"] == "cooldown":
            s["t"] += dt
            if s["t"] > 3.0 and not world():
                s["phase"] = "start"
        elif s["phase"] == "quit":
            log("==== smoke_test done")
            unreal.unregister_slate_post_tick_callback(s["handle"])
            unreal.SystemLibrary.quit_editor()
    except Exception as e:
        import traceback
        log("  !! exception", traceback.format_exc())
        state["phase"] = "quit"

state["handle"] = unreal.register_slate_post_tick_callback(tick)

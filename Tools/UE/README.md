# Lvl_Intro playable demo: UE5 side

Everything here runs with the editor closed. One exception: the level build opens the editor window for a minute or two, then closes it.

## Rebuild pipeline

```fish
set P /mnt/projects/Project_Xenia
set UE /mnt/projects/UE5_Projects/Editor/UnrealEngine/Engine
# 1. after Blender edits: export FBX + placements (Modelling_WIP/environments/claude_scripts)
blender -b $P/Modelling_WIP/environments/claude_modular.blend --factory-startup --python $P/Modelling_WIP/environments/claude_scripts/export_fbx.py
blender -b $P/Modelling_WIP/environments/claude_modular.blend --factory-startup --python $P/Modelling_WIP/environments/claude_scripts/export_placements.py
# 2. import / reimport kit (headless). Meshes reimport in place, so placed actors keep their meshes
$UE/Binaries/Linux/UnrealEditor-Cmd $P/Project_Xenia.uproject -run=pythonscript -script=$P/Tools/UE/import_kit.py -unattended -nullrhi
# 3. rebuild the map from scratch and bake its navmesh (opens the editor briefly)
$P/Tools/UE/run_build_level.sh
# 4. optional: automated walkthrough of both branches, with screenshots in Saved/Screenshots/LinuxEditor
$UE/Binaries/Linux/UnrealEditor $P/Project_Xenia.uproject -ExecutePythonScript=$P/Tools/UE/smoke_test.py
```

Each script writes its result lines to `Tools/UE/last_run.log`.

> Step 3 deletes and rebuilds `/Game/Maps/Lvl_Intro`. Hand edits to that map are lost. Edit meshes and reimport instead, or do your level work in a copy of the map.

Known engine issue: UE 5.8.1 segfaults on exit after a script-driven session (`munmap_chunk(): invalid pointer` during shutdown). Saves complete before it happens.

## Content

| Path | What |
|---|---|
| `/Game/Xenia/Kit/<Category>/SM_*` | 116 kit meshes. Material slots are mapped by name. Assets with `UCX_` hulls use them. Everything else uses complex-as-simple collision, except the stage arch, which gets a box so it can simulate physics. |
| `/Game/Xenia/Textures/Trims` | Trim sheet and atlas textures (BC, N in DirectX convention, ORM, M, H) |
| `/Game/Xenia/Materials/M_Xenia_Surface` | Flat placeholder master (BaseColor, Roughness, Metallic, Emissive), instanced per slot (`MI_Xenia_Base`, `Secondary`, `Soil`, `Fabric`, `Invader`) and used for NPC team tints |
| `M_Xenia_Glass` | Translucent placeholder |
| `M_Xenia_MeshDecal` + `MI_Trim_Hull_01` / `MI_Decal_Atlas_01` | Masked placeholder decal layer. Color is blended by `BC.A`, roughness and metallic by `M.R` (coverage), opacity mask is `max(M.R, BC.A)`, emissive is `BC × M.G`. Swap in your DBuffer mesh-decal master when you build the real shaders. |
| `/Game/Maps/Lvl_Intro` | The playable level: game default map and editor startup map |

## Gameplay code (`Source/Project_Xenia`)

| Class | Role |
|---|---|
| `AXeniaGameMode` | Template pawn and controller Blueprints, plus `AXeniaHUD` |
| `AProject_XeniaCharacter` | Your camera code, untouched. Adds health (regenerates), the rifle (hitscan, 32-round magazine, reload), hold-to-interact, death and respawn at the last checkpoint. Demo inputs are created at runtime in `EnsureDemoInput`. |
| `AXeniaNPC` + `AXeniaAIController` | Mannequin tinted by team: civilians green, allies blue, enemies red. Enemies seek and shoot. Allies follow or hold, and shoot. Civilians flee. `ActivationId` groups wake up together. `bHiddenUntilActive` makes enemies "drop in". |
| `AXeniaMissionDirector` | Runs TRG-01 to TRG-13, the branch choice (`EXeniaBranch` typed fact), the defend waves, the Heavy fights and the ending text |
| `AXeniaTriggerVolume`, `AXeniaInteractable`, `AXeniaBlocker` | Blockout triggers, hold-E interactions (Rescue, Weapon, Intel), and the energy barriers that lock the route you didn't choose |

## Controls

| Input | Action |
|---|---|
| WASD / left stick | Move |
| Mouse / right stick | Look |
| Space | Jump |
| X / gamepad Y | Draw or holster (only after taking the rifle) |
| Left mouse / right trigger | Fire |
| R / gamepad X | Reload |
| E (hold) / gamepad B | Interact |

## Placeholders to replace (open design questions in the main README)

- **Faction names:** "Civil Guard", "Outpost 07" and "Guard HQ" stand in for the protagonist's military/order, whose name is still open.
- **Characters:** the friend and the recruit are unnamed. Ending text describes the HQ-path loss as "the intel" (intel vs. device vs. person is still open).
- **Weapons and effects:** the rifle is "Invader Rifle" in the HUD. Tracers are debug lines, and there are no weapon meshes, sounds or effects.

#!/usr/bin/env bash
# Rebuild /Game/Maps/Lvl_Intro from scratch (editor must be closed). Opens the editor briefly, runs build_level.py, quits.
set -e
P=/mnt/projects/Project_Xenia
rm -f "$P/Content/Maps/Lvl_Intro.umap"
rm -rf "$P/Content/__ExternalActors__/Maps/Lvl_Intro" "$P/Content/__ExternalObjects__/Maps/Lvl_Intro"
rm -f "$P/Tools/UE/last_run.log"
/mnt/projects/UE5_Projects/Editor/UnrealEngine/Engine/Binaries/Linux/UnrealEditor "$P/Project_Xenia.uproject" \
  -ExecutePythonScript="$P/Tools/UE/build_level.py" -nosplash -nopause > "$P/Tools/UE/build_level.editor.log" 2>&1 || true
cat "$P/Tools/UE/last_run.log"
/mnt/projects/UE5_Projects/Editor/UnrealEngine/Engine/Binaries/Linux/UnrealEditor "$P/Project_Xenia.uproject" \
  -ExecutePythonScript="$P/Tools/UE/bake_nav.py" -nosplash -nopause > "$P/Tools/UE/bake_nav.editor.log" 2>&1 || true
tail -5 "$P/Tools/UE/last_run.log"

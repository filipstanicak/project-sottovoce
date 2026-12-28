#!/usr/bin/env bash
# A hundred and four short walks through both builds, step by step: the same commands, the same walls, and
# the two pawns have to end every step in the same place (ADR-0028).
#
#     .ci/compare_unreal_walk.sh         UE_ROOT names another engine folder
#
# NOT A CI JOB: it needs an Unreal installation. Run it after touching SvBody, gait or the map.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$HOME/Epic Games/UE_5.9}"
golden="$PWD/unreal/Tests/golden"
rm -f "$golden"/walk*.txt
godot --headless --fixed-fps 60 --path . res://tools/walk_export.tscn 2>&1 | grep -aE "SCRIPT ERROR|^walk:" || true
"$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/unreal/Sottovoce.uproject")" \
	-game -nullrhi -nosound -unattended -nosplash "-abslog=$(cygpath -w "$PWD/unreal/Saved/Logs/walk.log")" \
	"-SvWalk=$(cygpath -m "$golden/walk.txt")" "-SvPath=$(cygpath -m "$golden/walk_unreal.txt")" >/dev/null 2>&1 || true
python tools/unreal/compare_walk.py "$(cygpath -m "$golden/walk_godot.txt")" "$(cygpath -m "$golden/walk_unreal.txt")"

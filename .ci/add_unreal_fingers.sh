#!/usr/bin/env bash
# Gives the figures in unreal/Content/Cast the bones their fingers bend by.
#
#     .ci/add_unreal_fingers.sh FILE.json       as sv-claude's tools/blender/knuckles.py writes it
#     SV_ONLY=vetraio,child .ci/add_unreal_fingers.sh FILE.json       of the figures in it only these
#
# To be run again after a figure's mesh was imported anew. An editor run answers 0 over a script that
# threw, so the answer is the script's own lines.
set -euo pipefail
export SV_KNUCKLES
SV_KNUCKLES="$(cygpath -m "$(realpath "$1")")"
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$HOME/Epic Games/UE_5.9}"
log="$PWD/unreal/Saved/Logs/finger_bones.log"
rm -f "$log"
"$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/unreal/Sottovoce.uproject")" \
	-run=pythonscript "-script=$(cygpath -m "$PWD/tools/unreal/finger_bones.py")" \
	-EnablePlugins=SkeletalMeshModelingTools,GeometryScripting \
	-unattended -nosplash -nopause "-abslog=$(cygpath -w "$log")" >/dev/null 2>&1 || true
grep -hE "LogPython: Error|Fatal error" "$log" | sed "s|^\[[^]]*\]\[[^]]*\]||" | cut -c1-300 | head -20 || true
grep -ohE "SVDONE .*" "$log"

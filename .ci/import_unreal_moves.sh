#!/usr/bin/env bash
# Brings the figures' movements into the content repository (tools/unreal/import_moves.py).
#
#     .ci/import_unreal_moves.sh FOLDER       a folder of NAME.glb, as moves.py writes them
#     SV_ONLY=Run,Sprint .ci/import_unreal_moves.sh FOLDER       of those only these clips, which is quicker
#
# An editor run answers 0 over a script that threw, so the answer is read from its log.
set -euo pipefail
folder="$(cd "$1" && pwd)"
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$HOME/Epic Games/UE_5.9}"
log="$PWD/unreal/Saved/Logs/import_moves.log"
rm -f "$log"
SV_MOVES="$(cygpath -m "$folder")" "$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/unreal/Sottovoce.uproject")" \
	-run=pythonscript "-script=$(cygpath -m "$PWD/tools/unreal/import_moves.py")" \
	-unattended -nosplash -nopause "-abslog=$(cygpath -w "$log")" >/dev/null 2>&1 || true
grep -hE "LogPython: Error|Fatal error" "$log" | sed "s|^\[[^]]*\]\[[^]]*\]||" | cut -c1-300 | head -20 || true
grep -ohE "SVMOVES .*" "$log"

#!/usr/bin/env bash
# Runs one of tools/unreal/*.py inside the editor, without its window.
#
#     .ci/run_unreal_script.sh see_through.py          UE_ROOT names another engine folder
#     SV_PLUGINS=A,B .ci/run_unreal_script.sh ...      with these engine plugins, which the game does without
#
# An editor run answers 0 over a script that threw, so the answer is the script's own last line.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$HOME/Epic Games/UE_5.9}"
log="$PWD/unreal/Saved/Logs/${1%.py}.log"
rm -f "$log"
"$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/unreal/Sottovoce.uproject")" \
	-run=pythonscript "-script=$(cygpath -m "$PWD/tools/unreal/$1")" \
	-AllowCommandletRendering ${SV_PLUGINS:+-EnablePlugins=$SV_PLUGINS} -unattended -nosplash -nopause "-abslog=$(cygpath -w "$log")" >/dev/null 2>&1 || true
grep -hE "LogPython: Error|Fatal error|LogMaterial: (Error|Warning)" "$log" | sed "s|^\[[^]]*\]\[[^]]*\]||" | cut -c1-300 | head -20 || true
grep -ohE "LogPython: SVDONE .*" "$log"

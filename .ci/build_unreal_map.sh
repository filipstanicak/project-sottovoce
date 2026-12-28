#!/usr/bin/env bash
# Builds /Game/Maps/Vetraio into the content repository (tools/unreal/build_map.py).
#
#     .ci/build_unreal_map.sh            UE_ROOT names another engine folder
#
# An editor run answers 0 over a script that threw, so the answer is read from its log.
set -euo pipefail
cd "$(dirname "$0")/.."
engine="${UE_ROOT:-$HOME/Epic Games/UE_5.9}"
log="$PWD/unreal/Saved/Logs/build_map.log"
if [ ! -d unreal/Content/World ]; then
	echo "no content: clone sottovoce-content into unreal/Content first" >&2
	exit 1
fi
# The level is generated and never edited, and the editor will not write over one it finds.
rm -f "$log" unreal/Content/Maps/Vetraio.umap
"$engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$(cygpath -w "$PWD/unreal/Sottovoce.uproject")" \
	-run=pythonscript "-script=$(cygpath -m "$PWD/tools/unreal/build_map.py")" \
	-unattended -nosplash -nopause "-abslog=$(cygpath -w "$log")" >/dev/null 2>&1 || true
grep -hE "LogPython: Error|Fatal error" "$log" | sed "s|^\[[^]]*\]\[[^]]*\]||" | cut -c1-300 | head -20 || true
grep -ohE "SVMAP built .*" "$log"

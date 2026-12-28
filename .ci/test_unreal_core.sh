#!/usr/bin/env bash
# Builds the Unreal project's rule core WITHOUT Unreal and holds it to the Godot build's
# recorded answers (ADR-0028). Any C++20 compiler; CXX chooses it. On Windows, run it from a
# developer prompt with CXX=cl.
set -euo pipefail
cd "$(dirname "$0")/.."
core=unreal/Source/SottovoceCore
out=unreal/Tests/build
mkdir -p "$out"
sources=()
for file in "$core"/Private/*.cpp; do
  # The one file that is Unreal's: the module's registration.
  case "$file" in */SottovoceCoreModule.cpp) continue ;; esac
  sources+=("$file")
done
if [ "${#sources[@]}" -lt 5 ]; then
  echo "test_unreal_core: found ${#sources[@]} source files, which is a broken scan" >&2
  exit 1
fi
# The core is pure: nothing of the engine, no clock and no chance of its own.
if grep -nE '#include "(CoreMinimal|Engine|Kismet|UObject|HAL|Math)|\b(FMath|UE_LOG|std::rand|random_device|std::chrono)\b' \
  "${sources[@]}" "$core"/Public/sv/*.h; then
  echo "test_unreal_core: the core reached outside itself" >&2
  exit 1
fi
if [ "${CXX:-}" = cl ]; then
  cl -nologo -std:c++20 -EHsc -W4 -WX -I "$core/Public" -Fo"$out/" -Fe"$out/test_core.exe" \
    unreal/Tests/test_core.cpp "${sources[@]}"
else
  "${CXX:-g++}" -std=c++20 -O1 -Wall -Wextra -Werror -ffp-contract=off -I "$core/Public" \
    -o "$out/test_core.exe" unreal/Tests/test_core.cpp "${sources[@]}"
fi
"$out/test_core.exe" unreal/Tests/golden/core.txt

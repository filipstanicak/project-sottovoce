#!/usr/bin/env bash
#
# Run a GUT suite and REFUSE TO PASS IF IT SILENTLY RAN THE WRONG NUMBER OF FILES.
#
# Why this exists. On 2026-08-04 CI reported "All tests passed" for a commit whose
# three new architecture guards never executed. The import cache key hashed only
# project.godot and **/*.import, so adding .gd files did not change it; the
# `import` job got a cache hit and therefore never saved its fresh result, and
# `test` restored a .godot whose script registry predated the new files. Godot
# lists only files it has imported, so GUT scanned the directory, found six
# scripts instead of nine, ran them, and exited 0.
#
# The cache key is fixed. This check exists because THE GREEN WAS THE REAL
# DEFECT: a suite that runs the wrong tests and reports success is worse than a
# red build, and nothing in GUT's exit code can tell the difference.

set -euo pipefail

DIR="${1:?usage: run_gut.sh <test dir under res://>}"
LABEL="${2:-$DIR}"

if [ ! -d "$DIR" ]; then
	echo "run_gut: $DIR does not exist — skipping"
	exit 0
fi

expected=$(find "$DIR" -name 'test_*.gd' | wc -l | tr -d '[:space:]')
if [ "$expected" -eq 0 ]; then
	echo "run_gut: no test_*.gd in $DIR yet — skipping"
	exit 0
fi

echo "run_gut: $LABEL — expecting $expected script(s)"

# -ginclude_subdirs is NOT optional. Without it GUT scans only the top level, so
# test/unit/core/tuning/*.gd would simply not run — and GUT reports "nothing was
# run" rather than failing, which is the same silent-skip shape this script
# exists to catch.
out_file=$(mktemp)
trap 'rm -f "$out_file"' EXIT

# Stream the suite while retaining a parseable copy. The old command substitution
# buffered the integration suite for three minutes, making a hung run and a busy
# run indistinguishable in CI.
set +e
godot --headless -s addons/gut/gut_cmdln.gd "-gdir=res://$DIR" -ginclude_subdirs -gexit \
	2>&1 | tee "$out_file"
gut_status=${PIPESTATUS[0]}
set -e

if [ "$gut_status" -ne 0 ]; then
	echo "run_gut: FAILED — GUT exited non-zero"
	exit "$gut_status"
fi

# Strip ANSI before parsing; GUT colours its summary.
actual=$(sed 's/\x1b\[[0-9;]*m//g' "$out_file" \
	| grep -E '^Scripts +[0-9]+' | tail -1 | grep -oE '[0-9]+' || true)

if [ -z "$actual" ]; then
	echo "run_gut: FAILED — could not find the script count in GUT's summary"
	exit 1
fi

if [ "$actual" -ne "$expected" ]; then
	cat >&2 <<-EOF

		run_gut: FAILED — $LABEL ran $actual script(s), but $expected exist on disk.

		  The suite passed while skipping $((expected - actual)) file(s). That is a
		  stale import cache, not a healthy build. Do NOT relax this check: a green
		  that runs the wrong tests is the failure mode it was written for.

	EOF
	exit 1
fi

echo "run_gut: $LABEL ran all $expected script(s)"

# THE INTEGRATION SUITE HAS A TIME BUDGET, and until 2026-12-28 three documents
# stated it and nothing checked it. A slow suite is one people stop waiting for.
# Only a CI run fails: a developer's machine running three suites at once says
# nothing about the suite, so there it is a warning.
budget=0
[ "$DIR" = "test/integration" ] && budget=220
if [ "$budget" -gt 0 ]; then
	seconds=$(sed 's/\x1b\[[0-9;]*m//g' "$out_file" \
		| grep -E '^Time +[0-9.]+s' | tail -1 | grep -oE '[0-9]+' | head -1 || true)
	if [ -z "$seconds" ]; then
		echo "run_gut: FAILED — could not find the suite's time in GUT's summary"
		exit 1
	fi
	echo "run_gut: $LABEL took ${seconds}s of its ${budget}s"
	if [ "$seconds" -ge "$budget" ]; then
		echo "run_gut: $LABEL is over its budget. Make it faster, or raise the budget" \
			"in docs/20_tdd/12_build_and_ci.md §12 with a reason." >&2
		if [ -n "${CI:-}" ]; then
			exit 1
		fi
	fi
fi

if [ -n "${GITHUB_STEP_SUMMARY:-}" ]; then
	printf -- '- **%s:** %s/%s test scripts ran\n' "$LABEL" "$actual" "$expected" \
		>> "$GITHUB_STEP_SUMMARY"
fi

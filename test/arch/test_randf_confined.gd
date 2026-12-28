## ARCHITECTURE GUARD — do not weaken. See test/arch/README.md.
##
## **GAMEPLAY RANDOMNESS COMES FROM THE MATCH'S SEED.** CLAUDE.md never-do 8: the
## engine's global `randf`, `randi` and their kin may be called under
## `scripts/presentation/` and nowhere else. A method on a generator that was
## handed in (`rng.randi_range`) is the permitted form and does not match.
##
## Why review misses this: a global roll works, looks identical to a seeded one on
## the screen, and passes every test that does not run the same match twice. What
## breaks is the promise that a seed reproduces a match.
##
## **NAMED IN FOUR DOCUMENTS SINCE M0 AND NEVER WRITTEN** until the rules review of
## 2026-12-28 looked for it. The code was clean by discipline alone.
extends GutTest

const SCRIPTS := "res://scripts"
const ALLOWED := "res://scripts/presentation/"

## A call to the global function: not preceded by a dot or by part of a name.
const GLOBAL_CALL := (
	"(^|[^.\\w])"
	+ "(randf|randi|randfn|randf_range|randi_range|randomize|seed|rand_from_seed)\\s*\\("
)


static func _calls_global(code: String) -> bool:
	return RegEx.create_from_string(GLOBAL_CALL).search(code) != null


func test_the_pattern_tells_a_global_roll_from_a_seeded_one() -> void:
	assert_true(_calls_global("\tvar x := randf()"), "a global roll was not recognised")
	assert_true(_calls_global("\treturn free[randi_range(0, 3)]"), "a global range was missed")
	assert_true(_calls_global("randomize()"), "randomize() was missed")
	assert_false(_calls_global("\tvar x := _rng.randf()"), "a seeded roll was refused")
	assert_false(
		_calls_global("\t_rng.seed = match_seed"), "setting a generator's seed was refused"
	)
	assert_false(
		_calls_global("func derive_seed(value: int) -> int:"), "a name was taken for a call"
	)


func test_the_scan_sees_the_gameplay_code() -> void:
	# Guards the guard: a stale path would read as a clean project.
	var seeded := 0
	for path: String in SourceScanner.gd_files(SCRIPTS):
		if not path.begins_with(ALLOWED) and SourceScanner.code_contains(path, "rng.rand"):
			seeded += 1
	assert_gt(seeded, 3, "no seeded generator was found outside presentation — paths are stale")


func test_nothing_outside_presentation_rolls_the_global_dice() -> void:
	var hits: PackedStringArray = []
	for path: String in SourceScanner.gd_files(SCRIPTS):
		if path.begins_with(ALLOWED):
			continue
		for pair: Array in SourceScanner.code_lines(path):
			if _calls_global(String(pair[1])):
				hits.append("%s:%d" % [path, int(pair[0])])
	assert_eq(
		hits.size(),
		0,
		(
			"The engine's global randomness is called outside scripts/presentation/.\n"
			+ "Take a RandomNumberGenerator seeded from MatchContext.rng instead:\n"
			+ "\n".join(hits)
		)
	)

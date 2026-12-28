## ARCHITECTURE GUARD — do not weaken. See test/arch/README.md.
##
## **THE PAWN IS A FUNCTION OF ITS CONTEXT, ITS INPUT AND THE STEP.** CLAUDE.md
## never-do 9: under `scripts/pawn/` there is no clock, no scene lookup, no dice
## and no autoload but `Tuning`.
##
## Why it matters: this code runs once on the server and again on the client every
## time a prediction is corrected. Anything it reads that is not in its arguments
## can differ between the two runs, and the symptom is a player who is pulled back
## now and then under load — a report nobody can reproduce.
##
## Why review misses this: `Time.get_ticks_msec()` in a state is one short line, and
## on one machine with no packet loss it behaves perfectly.
##
## **NAMED IN EIGHT PLACES SINCE M0 AND NEVER WRITTEN** until the rules review of
## 2026-12-28 looked for it. The code was clean by discipline alone.
extends GutTest

const PAWN := "res://scripts/pawn"

const CLOCKS_AND_LOOKUPS: Array[String] = [
	"Time.",
	"OS.",
	"Engine.",
	"get_node(",
	"get_node_or_null(",
	"get_tree(",
	"get_viewport(",
	"randf",
	"randi",
	"randomize(",
	"Input.",
]

## `Tuning` is the one permitted autoload: its values are the same on both sides,
## which the handshake checks by hash.
const PERMITTED := "Tuning"


## The project's autoloads by name, read from the project rather than listed here,
## so a ninth is covered the day it is added.
func _autoloads() -> PackedStringArray:
	var out: PackedStringArray = []
	for property: Dictionary in ProjectSettings.get_property_list():
		var key := str(property["name"])
		if key.begins_with("autoload/") and key != "autoload/" + PERMITTED:
			out.append(key.trim_prefix("autoload/"))
	return out


## Whether `code` uses `word` as itself and not as the end of a longer name.
static func _uses(code: String, word: String) -> bool:
	var at := code.find(word)
	while at >= 0:
		var before := code.substr(at - 1, 1) if at > 0 else " "
		if not (
			before == "." or before == "_" or before.is_valid_identifier() or before.is_valid_int()
		):
			return true
		at = code.find(word, at + 1)
	return false


func test_the_scan_sees_the_pawn_and_the_autoloads() -> void:
	# Guards the guard: an empty scan would read as a deterministic pawn.
	assert_gt(SourceScanner.gd_files(PAWN).size(), 20, "scripts/pawn/ was not found")
	assert_eq(_autoloads().size(), 7, "seven autoloads are banned here: eight, less Tuning")
	assert_true(_uses("\tvar now := Time.get_ticks_msec()", "Time."), "a clock was missed")
	assert_true(_uses("Net.send()", "Net."), "an autoload at the start of a line was missed")
	assert_false(_uses("ctx.InputTime.x", "Time."), "part of a longer name was refused")


func test_the_pawn_reads_nothing_but_its_arguments() -> void:
	var banned: PackedStringArray = PackedStringArray(CLOCKS_AND_LOOKUPS)
	for autoload: String in _autoloads():
		banned.append(autoload + ".")
	var hits: PackedStringArray = []
	for path: String in SourceScanner.gd_files(PAWN):
		for pair: Array in SourceScanner.code_lines(path):
			for word: String in banned:
				if _uses(String(pair[1]), word):
					hits.append("%s:%d uses %s" % [path, int(pair[0]), word])
	assert_eq(
		hits.size(),
		0,
		(
			"Pawn code reads something that is not in its arguments, so the server's run and\n"
			+ "the client's replay of it can differ. Pass the value in through PawnContext:\n"
			+ "\n".join(hits)
		)
	)

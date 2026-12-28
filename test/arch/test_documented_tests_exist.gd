## ARCHITECTURE GUARD — do not weaken. See test/arch/README.md.
##
## **A TEST A DOCUMENT NAMES EXISTS, OR THE DOCUMENT SAYS IT DOES NOT.** CLAUDE.md
## trap 14: a document saying "X asserts Y" is not evidence that X exists, and the
## claim is worse than the gap, because it is what stops anybody checking.
##
## **MEASURED ON 2026-12-28: OF 295 TESTS THE GOVERNING DOCUMENTS NAMED, 105 DID NOT
## EXIST.** Two of them were the guards for never-do 8 and 9. A mention of a test
## that is not on disk now carries `(no such file)` right behind it, so a reader who
## meets the claim meets the truth in the same line.
##
## **WHAT IS NOT READ, AND WHY**: stories, ADRs, the decision log, the dated audit and
## the archive are records of what was planned or believed on a day. Correcting them
## would falsify the record.
extends GutTest

const MARK := "(no such file)"
const RECORDS: Array[String] = [
	"/stories/", "/adr/", "/history/", "DECISION_LOG.md", "LOCAL_AUDIT_2026-09-06.md"
]


func _files_under(root: String, ending: String) -> PackedStringArray:
	var out: PackedStringArray = []
	for entry: String in DirAccess.get_files_at(root):
		if entry.ends_with(ending):
			out.append(root.path_join(entry))
	for folder: String in DirAccess.get_directories_at(root):
		out.append_array(_files_under(root.path_join(folder), ending))
	return out


func _governing_documents() -> PackedStringArray:
	var out: PackedStringArray = ["res://CLAUDE.md", "res://test/arch/README.md"]
	for path: String in _files_under("res://docs", ".md"):
		if not RECORDS.any(func(record: String) -> bool: return path.contains(record)):
			out.append(path)
	return out


## Every test script, and every test function in one: a document may name either.
func _tests_on_disk() -> Dictionary:
	var function := RegEx.create_from_string("(?m)^func (test_\\w+)")
	var out := {}
	for path: String in _files_under("res://test", ".gd"):
		out[path.get_file().get_basename()] = true
		for found: RegExMatch in function.search_all(SourceScanner.read(path)):
			out[found.get_string(1)] = true
	return out


## Every mention of a test in `text` that is neither in `known` nor marked: a name
## with its `.gd`, or a bare name in backticks, which is how the tables write it.
static func _unmarked(text: String, known: Dictionary) -> PackedStringArray:
	var mention := RegEx.create_from_string("\\b(test_[a-z0-9_]+)(\\.gd(`?~~|`)?|`)")
	var out: PackedStringArray = []
	var lines := text.split("\n")
	for i: int in lines.size():
		for found: RegExMatch in mention.search_all(lines[i]):
			var name := found.get_string(1)
			var after := lines[i].substr(found.get_end()).lstrip(" *")
			if not known.has(name) and not after.begins_with(MARK):
				out.append("%d: %s" % [i + 1, name])
	return out


func test_the_check_can_tell_the_three_cases_apart() -> void:
	var known := {"test_real": true}
	assert_eq(_unmarked("held by `test_real.gd`.", known).size(), 0, "a real test was refused")
	assert_eq(_unmarked("held by `test_ghost.gd`.", known).size(), 1, "a ghost was accepted")
	assert_eq(_unmarked("| `test_ghost`, `test_real` |", known).size(), 1, "a bare ghost passed")
	assert_eq(_unmarked("`test_ghost.gd` *(no such file)*", known).size(), 0, "a mark was refused")
	assert_eq(
		_unmarked("`test_ghost.gd` and `test_other.gd` *(no such file)*", known).size(),
		1,
		"one mark covered two tests"
	)


func test_the_scan_reads_the_corpus_and_the_suites() -> void:
	# Guards the guard: no documents, or no tests, would each pass or fail wholesale.
	assert_gt(_governing_documents().size(), 40, "the governing documents were not found")
	assert_gt(_tests_on_disk().size(), 300, "the test suites were not found")


func test_every_test_a_document_names_exists_or_is_marked() -> void:
	var known := _tests_on_disk()
	var ghosts: PackedStringArray = []
	for path: String in _governing_documents():
		for ghost: String in _unmarked(SourceScanner.read(path), known):
			ghosts.append("%s:%s" % [path.trim_prefix("res://"), ghost])
	assert_eq(
		ghosts.size(),
		0,
		(
			"A document names a test that does not exist. Write the test, name the one that\n"
			+ "does the job, or put *(no such file)* right behind the name:\n"
			+ "\n".join(ghosts)
		)
	)

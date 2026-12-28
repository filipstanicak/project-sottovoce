# Architecture guards

**Do not delete these tests. Do not weaken them to make a change pass.**

They protect the *architecture* rather than behaviour, they run as source scans
rather than by executing code, and every one exists because the thing it
prevents is **invisible in ordinary review**.

## If one fails

The change is wrong, or an ADR is needed. Never the test.

That is a stop-and-ask condition in
[`../../docs/30_bible/AGENT_PLAYBOOK.md`](../../docs/30_bible/AGENT_PLAYBOOK.md) §3.

## What they catch

| Test | Prevents | Why review misses it |
|---|---|---|
| `test_layer_dependencies` | A system referencing presentation | The code works; only the headless server build breaks, later |
| `test_core_is_pure` | Core acquiring a Node or autoload | Nothing fails until Core stops being unit-testable |
| `test_eventbus_is_stateless` | The bus becoming a global variable | It looks like a convenience at the time |
| `test_eventbus_signals_documented` | A signal in code but not the catalogue, **or the reverse** | Both read fine alone |
| `test_signal_naming` | `on_x` / `do_x` / `x_signal` | An imperative name invites a listener to do the emitter's work |
| `test_prey_warning_signal_arity` | A parameter on the prey warning | One token, compiles, and deletes the best moment in the game |
| `test_no_literal_strings` | A user-facing literal in code **or a scene** | It is correct, readable, and invisible to the string table |
| `test_no_gameplay_literals` *(no such file)* | A hardcoded constant two paths disagree about | Both values look reasonable in isolation |
| `test_pawn_determinism_grep` | Nondeterminism in predicted code | Surfaces only under load, intermittently |
| `test_no_client_authority` | An RPC letting a client assert an outcome | The handler reads like ordinary code |
| `test_randf_confined` | A global dice roll in gameplay | It looks like a seeded one on the screen; only the same seed played twice shows it |
| `test_documented_tests_exist` | A document claiming a test nobody wrote | The claim is what stops anybody checking; 105 of 295 were ghosts when it was first counted |
| `test_autoload_inventory` | A ninth autoload | Each addition is individually defensible |
| `test_project_settings_pinned` | The editor silently deleting a pinned setting | It only deletes keys matching a default, so nothing breaks — until a default changes |
| `test_game_state_single_writer` | A second writer to the shared mirror | The assignment reads as ordinary code and works |
| `test_ids_match_glossary` | An ID in code but not the docs, **or the reverse** | Each file reads fine alone; only the comparison shows the gap |
| `test_id_grammar` | A malformed ID | `MAT-GREY-FLOOR` and `MAT-STONE` both look like material IDs |
| `test_ids_are_stringname` | `"ID"` where `&"ID"` was meant | One character; behaviour is identical, allocation is not |
| `test_ci_guards_refuse_empty_scan` | A CI guard reporting "clean" over zero files | It passes in the work tree, where anyone would test it; only the clean checkout is vacuous |
| `test_protocol_docs_sync` | A message added to one protocol document and not its deliberate duplicate | Each table reads correctly on its own; the bible's header claimed this guard for two milestones before it existed |
| `test_claude_md_counts_are_current` | The first file a fresh session reads going stale | A number in a table is not executed by anything; this one was wrong for twelve PRs |
| `test_depends_on_resolves` | A `depends_on` naming a document that does not exist | Each dangling id is a plausible short form of a real one; the first count of them used a substring grep and was wrong by eightfold |
| `test_adrs_follow_the_template` | An ADR whose frontmatter departs from DECISION_LOG §2.2's template | The template said *exactly* while eleven ADRs left out `supersedes:`; each copied the previous ADR rather than the template, so the drift looked like a convention |
| `test_data_schema_mirrors_tuning` | DATA_SCHEMA §3 drifting from the tuning resources it documents | Every row is a plausible number; written at M0 and never re-read, thirteen of fourteen tables were wrong when it was first compared. It also refuses an `@export` its parser cannot read, which would otherwise be skipped by both sides |

The last one is the pattern: these failures are all *individually defensible*
and *collectively fatal*.

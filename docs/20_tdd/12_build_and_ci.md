---
id: TDD-12-BUILD
title: "TDD Chapter 12 — Build, CI and Tooling"
version: 0.2.0
status: draft
owner: Technical Director
last_updated: 2026-12-28
depends_on: [TDD-01-ARCHITECTURE, TDD-02-STRUCTURE, TDD-05-DATA, ADR-0001, ADR-0009, DOC-IP-GUARDRAILS]
---

# TDD Chapter 12 — Build, CI and Tooling

> **Context restated.** Project Sottovoce is a Godot 4.7.1 / GDScript game with a dedicated
> headless server, targeting Windows and Linux desktop at 1080p/60. Development is trunk-based
> on `main`, which must always be green and always playtestable, because the game can only be
> validated with 4–6 humans and a spontaneous "can we try this tonight?" must always be yes.
>
> **The tooling thesis:** the balance loop is the project's main risk-reduction activity, so the
> highest-value tools are the ones that shorten *edit → six people playing*. That is what §5
> and §6 are for.
>
> **Implements:** `SYS-DEBUG` (§5), `SYS-TELEMETRY` (§9, the `TelemetrySink` interface —
> the event catalogue is [`../10_gdd/07_balance.md`](../10_gdd/07_balance.md) §8).

---

## 1. CI pipeline

```mermaid
flowchart LR
    PUSH([push / PR]) --> VERSION["resolve engine version<br/>pin + checksum"]
    PUSH --> IMPORT["import<br/>headless + generated resources"]
    PUSH --> LINT["lint<br/>format + generated code"]
    PUSH --> IPG["ip-guard"]
    PUSH --> ASSET["asset-inventory"]
    IMPORT --> CORE["architecture + unit"]
    IMPORT --> INTEGRATION["integration<br/>headless 3-client"]
    CORE --> TEST["test<br/>required aggregator"]
    INTEGRATION --> TEST
    IMPORT --> EXPORT["export<br/>3 release PCKs + server boot"]
    VERSION --> GREEN([seven required checks green])
    LINT --> GREEN
    IPG --> GREEN
    ASSET --> GREEN
    TEST --> GREEN
    EXPORT --> GREEN
```

**Seven check names are required** on `main` (ADR-0009). Two internal test workers run the
architecture and unit suites alongside the integration suite; the required `test` check succeeds
only when both workers do. The ruleset remains stable while integration no longer delays them.

| Job | Fails on | Typical |
|---|---|---|
| `version` | Engine pin malformed, or its archive has no committed SHA-256 | ~2 s |
| `import` | Import/parse error; generated tuning or either map is stale | ~70 s cold, ~15 s cached |
| `lint` | Shell/GDScript syntax, lint or format failure; generated GDScript is stale | ~30 s |
| `ip-guard` | **Any banned term anywhere in the repo** | ~5 s |
| `asset-inventory` | An asset with no licence row, **or a stale row** | ~5 s |
| `test` | Either parallel architecture+unit or integration partition fails or skips scripts | ~190 s |
| `export` | A release PCK fails, an exclusion drifts, or the stripped server PCK cannot boot | ~25 s |

> `test/integration/` is an internal job rather than an eighth required context. It runs the real
> three-client harness in a separate imported workspace while architecture and unit tests run in
> parallel. `.ci/run_gut.sh` streams output and still refuses a green result unless every
> `test_*.gd` file was executed.
>
> It was worth adding early. Unit tests prove `step()` is correct; they cannot prove anything
> ever *calls* it, and a broken boot path has now survived a fully green suite twice — once with
> 92 tests passing, once with 222.

### 1.1 `ip-guard`

```bash
# .ci/ip_guard.sh — HARD failure, not a warning.
# Exactly two files are exempt (they necessarily contain the terms):
#   docs/00_meta/IP_GUARDRAILS.md
#   .ci/banned_terms.txt
# Adding a third requires an ADR.
grep -rIn --exclude-dir=.git \
     --exclude-from=.ci/ip_guard_exclude.txt \
     -i -f .ci/banned_terms.txt . && exit 1 || exit 0
```

It scans **everything** — code, docs, commit messages via a separate hook, asset filenames,
branch names. Renaming later does not work: names leak into history, filenames, screenshots and
playtester vocabulary.

Its file list comes from `.ci/repo_files.sh`, which refuses to return an empty one. See §1.5:
this guard spent two milestones reporting "clean" over zero files outside a work tree.

### 1.2 `asset-inventory`

Checked **in both directions**. A stale row is as much a defect as a missing one: it means
someone deleted an asset and left a claim about it, which makes the whole register untrustworthy.

Same enumeration, same refusal (§1.5) — with one asymmetry worth keeping straight. An empty
*repository* scan is always a broken scan; an empty *asset* list is legitimate, since today every
path under `assets/` is a `.gdkeep`. The emptiness check therefore belongs to the whole-tree
enumeration and only there.

### 1.3 Enforcement status — **real since 2026-08-21**

**`main` IS PROTECTED BY THE SERVER NOW, AND IT IS VERIFIED RATHER THAN ASSERTED.**
The repository went public on 2026-08-20, which makes rulesets free, and
`.github/main-ruleset.json` is applied and `active` with `current_user_can_bypass:
never`. Tested by pushing straight at `main` with `--no-verify`, so the client hook
could not answer for it:

```
remote: - Changes must be made through a pull request.
remote: - 7 of 7 required status checks are expected.
 ! [remote rejected] -> main (push declined due to repository rule violations)
```

**AND THE RULESET DID NOT EXIST.** This section said "the ruleset JSON is ready to
apply unchanged" from M0 until it was applied, and there was no such file anywhere
in the repository — trap 14, the fourth instance, and the claim is what stopped
anybody checking. It exists now, at `.github/main-ruleset.json`, and is applied
with `gh api -X POST repos/<owner>/<repo>/rulesets --input .github/main-ruleset.json`.

**What it enforces:** a pull request for every change to the default branch, squash
as the only merge method, all **seven** checks green, and no deletion or
force-push. The contexts are the job **names** from `ci.yml`, not the job ids — a
distinction that silently matches nothing if it is got wrong, since a check that
never reports is simply "expected" forever.

#### 1.3.3 A branch must be up to date before it merges — **since 2026-09-08**

`strict_required_status_checks_policy` was **`false`** from the day the ruleset was
applied until now, and with one branch open at a time that cost nothing. It
is `true` now, because two are often open at once.

**WHAT `false` LETS THROUGH IS NOT A CONFLICT.** Two branches cut from the same
`main`, each touching different files, each green: git finds nothing to resolve and
both merge cleanly — and **the second change was never once tested against the
first**. There is no textual overlap to detect, so nothing anywhere reports it. The
symptom arrives later as a defect in a system neither branch edited, which is the
most expensive shape this project has: something that looks correct and was never
reached. `true` forces the second branch to rebase, so the seven checks run against
the tree that is actually going to land.

**THE MERGE IS ALREADY BOUND TO THE COMMIT IT CHECKED, AND THAT NEEDS NO NEW RULE.**
GitHub evaluates required checks against the head SHA at merge time, so a commit
pushed after a green run invalidates it and the merge waits. What `strict` adds is
the *other* axis: not "has this tree been checked" but "has it been checked against
today's `main`".

**AND GREEN IS STILL NOT COMPATIBLE.** The checks assert what somebody thought to
assert. `NET-C2S-ABILITY-REQUEST` had its RPC, its authority row, its channel, its
router hop, its `server_root` wiring and five validations — and **no caller** —
under three completed stories with every suite green. Read a green run as "the
tests passed", never as "the feature is reachable".

**The cost is a rebase per merge** while two PRs are open, and four minutes of CI
after it. Applied with `gh api -X PUT repos/<owner>/<repo>/rulesets/<id> --input
.github/main-ruleset.json` — **`PUT` against the ruleset id, not `POST`**, which
creates a second ruleset with the same name and leaves both active.

The table below describes what was true **before** that, and is kept because §1.3.1
and §1.3.2 refer to it.

#### 1.3.0 What enforcement looked like until 2026-08-21

GitHub's **branch protection and rulesets both require GitHub Pro on a private
repository.** On the current plan the API returns:

```
403  Upgrade to GitHub Pro or make this repository public to enable this feature.
```

So the six checks are **required by agreement, not by the server**. What is
actually enforced today:

| Control | Enforced by | Real? |
|---|---|---|
| Squash-only merges, no merge commits, no rebase | GitHub repo settings | **Yes** — server-side, free |
| Branch auto-deleted on merge | GitHub repo settings | **Yes** — server-side, free |
| CI runs on every push and PR | `ci.yml` triggers | **Yes** |
| CI failure *blocks the merge* | — | **No.** Red can be merged |
| Direct push to `main` refused | `.githooks/pre-push` | **Client-side only** |

`.githooks/pre-push` is a guard rail, not a gate. It is bypassable with
`--no-verify`, it lives on the client, and **a fresh clone does not run it until
`core.hooksPath` is set**:

```bash
git config core.hooksPath .githooks
```

That single command is a required step in any new clone. It stops the accidental
push and the automated one — the actual risk on a solo repo — and it stops
nothing done deliberately.

**Promote this to real enforcement when the plan allows.** — **Done on 2026-08-21**;
see §1.3 above. The originality review it was gated on came out clean: four hits in
3390 blobs of history, every one of them a franchise-holder's name appearing inside a
*prohibition* — "never use X's terminology" — rather than as game vocabulary.

**AND `ip-guard` CAUGHT THIS PARAGRAPH ON ITS FIRST RUN**, because the sentence above
originally named the company. Only `IP_GUARDRAILS.md` and `.ci/banned_terms.txt` are
excluded, and every other file means it — including a document *about* the scan. That
is the guard behaving exactly as §6.1 intends, and it is worth knowing before writing
prose about the terms list.

### 1.3.1 Actions stopped running on 2026-08-05 and resumed on 2026-08-07

Worse than unenforced: for two days, **absent**. Zero workflow runs across a PR open, a
force-push, a close-and-reopen and a rebase. `actions/permissions` reported `enabled` throughout,
the workflow reported `active`, and no run was created for any event.

The likeliest cause is the free plan's Actions minutes being exhausted for the billing period —
this repository burned a great deal of CI in a single day — but that is **unconfirmed**: the
billing endpoint needs a `user` OAuth scope this project's token does not carry.

US-0020 to US-0023 and two checkpoints — PRs #33, #35, #36, #37 and #38 — were all merged on
local evidence, with the project owner's explicit authorisation, verified from a
`git archive HEAD` extraction running exactly what the `test` job runs. Each PR body records that
CI did not run.

That is the substitute, and it is a weaker one: it proves the suites pass on this machine, with
this Godot build, in this shell. **Three consecutive merges is where a substitute stops being a
stopgap.**

**Resolved 2026-08-07.** Run `31200490320` fired on a pull-request trigger and completed with all
seven jobs green, forty-five and a half hours after `31039868975` at 2026-08-05T19:32Z. Nothing
was changed to fix it, which is the unsatisfying part: the cause was never confirmed and the
recovery is therefore not understood either. The exhausted-minutes theory fits the timing and
remains unverified.

What this leaves behind is a **gap in the audit trail**, not a defect in the tree. Seven commits
— `d00ea86` through `1a641f1` — reached `main` without a CI run. The first post-outage run covers
the tree, not the history: it proves the current state passes, and says nothing about whether any
intermediate commit did. Every one was verified from a `git archive HEAD` extraction at the time.

If it goes quiet again, check that a run *exists* before waiting on one. `gh run list` returning
stale rows looks identical to a healthy pipeline that simply has not fired yet.

**Check whether Actions is producing runs before relying on it as a gate.** A pipeline that
silently stops firing looks identical to a pipeline with nothing to do, and §1.4's lesson applies
here too — the green was the defect, and so is the absence of red.

### 1.3.2 Confirmed on 2026-08-20, and it does not look like billing

§1.3.1 left the exhausted-minutes theory **unverified for four milestones**. It is confirmed now,
and the symptom is not the one that section teaches you to watch for.

Run `32389932998` did not go quiet. It **fired, and reported five jobs green and two failed** —
`test` and `export`, each started and completed **in the same second, with zero steps recorded and
no log to fetch**. Downloading the log returns `BlobNotFound`. That reads exactly like a suite
that crashed before it could print, which is the wrong place to start looking.

The cause is in the check-run **annotation**, which is a different endpoint from the log:

```
The job was not started because recent account payments have failed or your spending
limit needs to be increased. Please check the 'Billing & plans' section in your settings
```

```bash
gh api repos/<owner>/<repo>/check-runs/<job-id>/annotations --jq '.[].message'
```

**Why those two jobs and not the other five.** All seven run on `ubuntu-22.04`, so the runner is
not the discriminator. `test` and `export` are the only two declaring `needs: [version, import]`,
so they start last — the allowance ran out *during the run*, and the jobs still queued at that
moment are the ones refused. A partial green is therefore the expected shape of this failure, not
a contradiction of it. `gh run rerun --failed` reproduced it exactly.

**AND THE PARTIAL GREEN IS ONLY THE FIRST STAGE.** Twelve minutes later, run `32391024913`
refused **all four entry jobs** and skipped the three that depend on them — seven of seven, same
annotation. So a partial green is what the boundary looks like on the way down, not a stable
state, and a reader who calibrates on it will misread the next run entirely. **Do not diagnose
this from the pattern of which jobs failed; read the annotation.**

**Both refused jobs reproduce locally, and one of them is nearly free.** `test` is the three
suites against a `git archive HEAD` extraction, as §1.3.1 already prescribes. `export` builds
nothing at all — it is two `grep` calls over `export_presets.cfg` asserting the server preset
excludes `scripts/presentation/` and every preset excludes `addons/gut/` — so the substitute for
it is complete rather than weaker, which is worth knowing before treating a red `export` as a
blocker.

The audit-trail rule from §1.3.1 is unchanged: a merge on local evidence needs the owner's
explicit authorisation and a PR body that records CI did not run.

### 1.4 Why the test job counts its own scripts

On 2026-08-04 CI reported **All tests passed** for a commit whose three new
architecture guards never executed.

The import cache key hashed only `project.godot` and `**/*.import`. Adding `.gd`
files changed neither, so the key was byte-identical to the previous run: the
`import` job got a cache hit and therefore never saved its fresh result, and
`test` restored a `.godot` whose script registry predated the new files. Godot
lists only what it has imported, so GUT scanned `test/arch/`, found six scripts
instead of nine, ran them, and exited `0`.

Two fixes, because there were two faults:

1. **The key now covers every input Godot imports** — `.gd`, `.tscn` and `.tres`
   as well. This costs a cold import on most commits and is worth it.
2. **`.ci/run_gut.sh` compares the script count GUT reports against the number of
   `test_*.gd` files on disk** and fails on a mismatch. The `test` job also
   re-runs the import before the suites, so a stale cache can never decide which
   files a suite can see.

The second matters more than the first. The cache bug was one bug; *a suite that
silently runs the wrong tests and reports success* is a category, and nothing in
GUT's exit code distinguishes it from a real pass. **Do not relax that check** —
the green was the defect, not the red.

### 1.5 Why the guards count their own file list

It was a category, and on 2026-08-05 the second member turned up.

`ip-guard` and `asset-inventory` both enumerated with `git ls-files`. That
command fails outside a git work tree — and §8 of `.claude/commands/save.md`
verifies every checkpoint from a `git archive HEAD | tar -x` extraction, which is
not one. git wrote `fatal: not a git repository` to stderr, the read loop
received nothing, `status` was still `0` at the end, and both guards printed
**clean** and exited `0` having examined **zero of 739 files**.

Measured, not argued: in that extraction a planted banned term under `scripts/`
and an unlicensed file under `assets/` were both waved through.

So for two milestones the checkpoint procedure ran two guards that could not
fail, in the one place their result was most likely to be believed — a clean
checkout. Both had passed every time anyone tested them, because everyone tested
them in the work tree.

The fix is `.ci/repo_files.sh`, sourced by both:

1. **Enumeration falls back to `find`** when there is no work tree, so the guards
   actually work where the checkpoint procedure runs them. A guard that cannot
   run in the documented verification environment is a guard that is skipped
   there.
2. **An empty or implausible list is a hard failure.** Zero files, or a list not
   containing `project.godot`, refuses in `run_gut.sh`'s voice rather than
   reporting success. This repository tracks hundreds of files; an empty scan is
   always a broken scan, never a clean one, and the two must never again look
   alike.

`test_ci_guards_refuse_empty_scan.gd` holds the line: only `repo_files.sh` may
call `git ls-files`, every guard must load through it, and both refusals must
still be there. **Do not relax it** — same reason as §1.4.

### 1.6 Generated outputs reproduce in CI — since 2026-09-23

Two things in this repository are generated —
`scripts/core/ids.gd` plus `scripts/core/tuning/*` from
`tools/tuning_codegen/run_all.py`, and the map scenes plus `MapData` from
`tools/generate_map_vetraio.gd` and `tools/generate_map_sandbox.gd`.

`lint` now regenerates the Python outputs, formats them and requires an empty diff.
`import` regenerates the default tuning resources and both maps and requires an
empty diff. A stale generated file therefore fails before tests consume it.

This is not hypothetical: `movement_tuning.gd` was found stale against
TUNABLES.md on 2026-08-14 (#65), by hand, during a checkpoint. Regenerated on
2026-08-15 both artefacts reproduced byte-for-byte, so the tree is currently
clean — but that was established by somebody running the generators before CI closed the gap.

The implementation preserves two details that make this check meaningful:

1. **The codegen emits PRE-format output.** The committed files are
   post-`gdformat`, so a naive regenerate-and-diff reports a whitespace failure
   on every run. Format before diffing.
2. **The map generator leaks ObjectDB instances at exit** and prints warnings.
   That is noise from Godot's headless teardown, not a failure; judge it on the
   diff, not on stderr.

The checkpoint procedure still repeats the same proof locally; CI now performs it
on every pull request as well.

---

## 2. Headless import

```bash
godot --headless --editor --quit-after 200
```

Runs first because everything else depends on a clean import, and because import errors are the
most common cause of "works on my machine". The `.godot/` cache is keyed on `.godot-version`
plus a hash of `project.godot` and all `.import` files.

---

## 3. Export presets

| Preset | Platform | Excludes |
|---|---|---|
| **Server** | Linux x86_64, headless | `scripts/presentation/`, `scripts/mirrors/`, `scenes/ui/`, `assets/` (except map collision + navmesh), `addons/gut/`, `scripts/debug/`, `test/`, `tools/`, `docs/` |
| **Client (release)** | Windows + Linux x86_64 | `scripts/server/`, `addons/gut/`, `scripts/debug/`, `test/`, `tools/`, `docs/`, `data/tuning/local/` |
| **Client (debug)** | Windows + Linux x86_64 | As release, but **keeps** `scripts/debug/` |

> **The server preset's exclusion list is the architecture's proof.** If the server build cannot
> run a full match with all presentation code excluded, a dependency has leaked upward and
> [`01_architecture.md`](01_architecture.md) §1.2 has been violated.

**Status 2026-08-04.** `export_presets.cfg` exists with five presets: server, two release
clients (Windows + Linux) and two debug clients. All five exclude `addons/gut/`; the three
release presets exclude `scripts/debug/`, which is the only thing keeping the `DebugConsole`
autoload out of players' hands. Every release preset also excludes `data/tuning/local/`, which
this table did not originally require — a playtester's local override must never ship.

**Amended 2026-09-04.** All **five** presets — the two debug clients included — also exclude
`scripts/core/sandbox_layout.gd`, `scenes/map/map_sandbox*` and `data/maps/map_sandbox*`.
`MAP-SANDBOX` is a 40 m bench for reproducing defects (`docs/30_bible/MAP_SANDBOX.md`) and is a
broken *match*: no zones, no processions, and a `SpawnRules` fallback that fires on every
respawn. **The debug presets exclude it too**, which the `scripts/debug/` line above does not:
a debug client is still a build somebody plays. `test_sandbox_is_debug_only.gd` asserts the
exclusion on every preset it can find — and refuses a run that found none, because a scan over
zero presets passes perfectly.

Two things here are **not** yet true:

| Owed | Why not yet |
|---|---|
| The server preset excluding `assets/` except map collision and navmesh | There are no assets. The exclusion cannot be written meaningfully until the greybox map exists (US-0012 part 2). |
| `test_server_root_has_no_presentation.gd` | The named GUT test does not exist. The required `export` check performs its proof directly: build the filtered server PCK and boot that pack for 30 frames. |

`test_export_excludes.gd` parses all five presets and asserts every current layer exclusion,
including `addons/gut/`, the sandbox and `.mcp.json`. The last one was found inside the first real
server PCK; the former two `grep` calls could not see that leak. The `export` job now creates the
server, Windows-client and Linux-client release PCKs and boots the stripped server pack. PCK export
exercises the complete inclusion graph without downloading the 1.2 GB platform templates.

---

## 4. The `--server` entry point

```gdscript
## scripts/server/boot.gd — the ONLY branch between client and server topology.
func _ready() -> void:
    var args := OS.get_cmdline_user_args()
    if "--server" in args:
        _start_server(_parse_port(args), _parse_max_players(args))
    else:
        get_tree().change_scene_to_file("res://scenes/client_root.tscn")

func _start_server(port: int, max_players: int) -> void:
    get_tree().change_scene_to_file("res://scenes/server_root.tscn")
```

```bash
# Dedicated server
./sottovoce_server --headless -- --server --port 27015 --max-players 6

# Client
./sottovoce --  --connect 192.168.1.50:27015
```

| Flag | Default | Purpose |
|---|---|---|
| `--server` | — | Server topology, headless |
| `--port` | 27015 | |
| `--max-players` | 6 | `TUN-LOBBY-MAX-PLAYERS`. Its floor is `--min-players` rather than the tunable, so a deliberately small lobby is coherent |
| `--min-players` | 4 | `TUN-LOBBY-MIN-PLAYERS`. **How many players start the countdown, and how few end the match.** Added 2026-09-08 with `SYS-MATCH`: the server now boots into `LOBBY` and `MatchDirector` runs no stage outside a match, so a bench holding out for four peers would simulate **nothing** and come back dead with no error. `sandbox.bat` passes `1`; `play.bat` passes this session's own peer count, so the clock starts on the tick you join. Validated against `TUN-LOBBY-MAX-PLAYERS`, not clamped |
| `--connect <ip:port>` | — | Skip the menu; join directly. **The playtest flag** |
| `--tuning <path>` | `default` | Alternative profile (server only). **PARSED AND READ BY NOTHING** — `data/tuning/` holds one directory and no code loads a second. `boot.gd` warns when it is given anything but `default`, because silently running the shipped numbers looks exactly like it worked (found 2026-09-04) |
| `--seed <int>` | random | Deterministic clone roster, for reproducing a bug |
| `--record <path>` | — | Dump the `ScoreEvent` log and telemetry on match end |
| `--map <name>` | `vetraio` | Which map to open, by `MapCatalogue` key. `sandbox` is `MAP-SANDBOX`, a debug-only bench — see `docs/30_bible/MAP_SANDBOX.md`. **Every process needs it, including each bot**: a bot instantiates the client root itself and never sees `boot.gd`. An unknown name is refused at boot rather than fallen back from |
| `--crowd <int>` | the tunable | How many civilians to place. `0` is a real answer — an empty district — so `-1` is the *unset* sentinel. Validated against `TUN-CROWD-COUNT-MAX`, not clamped. Added for the sandbox, where 78 civilians in a 40 m courtyard is a wall of people |

---

## 5. The debug console

Debug builds only, stripped by the export filter. Opened with `` ` ``.

| Command | Effect |
|---|---|
| `tune <path> <value>` | Live tunable override, e.g. `tune suspicion.gain_sprint 20`. **Server broadcasts to all clients** — a playtest never has mixed values |
| `tune reload` | Re-read `.tres` from disk (§5 of [`05_data_architecture.md`](05_data_architecture.md)) |
| `tune diff` | Show every value differing from the shipped default |
| `show suspicion` | Overlay every player's suspicion, tier and active sources |
| `show cycle` | Draw the contract cycle as a graph |
| `show lagcomp` | **Draw the rewound world at the last kill/stun validation** — the only practical way to diagnose a disputed kill (ADR-0010) |
| `show crowd` | LOD bands, blend-pocket validity, spatial-hash cells |
| `show budget` | Per-system frame time against `TUN-PERF-*` |
| `noprediction` | Disable client prediction. **The only way to tell a feel bug from a prediction bug** (ADR-0002) |
| `netsim <ms> <loss%>` | Synthetic latency and packet loss |
| `spawn npc <persona> <n>` | |
| `set phase final` | Jump to the Final Contract phase |
| `dump scorelog` | Write the `ScoreEvent` log as JSON |

`noprediction` and `show lagcomp` are the two that earn the console's existence: both diagnose
classes of bug that are otherwise nearly undiagnosable from a player report.

---

## 6. One-click 3-client local playtest

The tool with the highest ratio of value to effort in the project.

```gdscript
## NEVER BUILT. What exists is play.bat: a server, N bots and one client.
## tools/local_playtest.gd — editor tool script, bound to a toolbar button.
##
## Launches a headless server plus N client instances on localhost, each
## auto-connecting and auto-readying. Turns "let me test the netcode" from a
## five-minute setup into a keypress, which is the difference between testing
## multiplayer every day and testing it before milestones.
@tool
extends EditorScript

const CLIENTS := 3

func _run() -> void:
    var exe := OS.get_executable_path()
    OS.create_process(exe, ["--headless", "--path", _project_path(),
                            "--", "--server", "--port", "27015"])
    for i in CLIENTS:
        OS.create_process(exe, ["--path", _project_path(),
                                "--", "--connect", "127.0.0.1:27015",
                                "--window-position", _tile_position(i)])
```

Windows are auto-tiled so all three clients are visible simultaneously — necessary for observing
prediction artefacts and for checking that the same player is rendered `PLAIN` on one client and
`HARD` on another.

---

## 7. Test layout

```
test/
├── unit/            mirrors scripts/ one-for-one; no scene, no engine where possible
├── integration/     headless 3-client harness
├── metrics/         map geometry assertions
└── arch/            layer rules, inventories, docs-sync  ← see test/arch/README.md
```

`test/arch/` is separated deliberately: those tests protect the *architecture* rather than
behaviour, they run as source scans rather than by executing code, and they are the ones most
likely to be deleted by someone who does not understand why they exist.

```bash
.ci/run_gut.sh test/unit unit
.ci/run_gut.sh test/arch arch
.ci/run_gut.sh test/integration integration
```

### 7.1 The integration harness

```gdscript
## Spawns a real server and three real clients IN-PROCESS, then drives them
## with scripted InputCommand sequences. This exercises the actual netcode
## rather than a mock, which is the only way prediction bugs surface.
class_name IntegrationHarness
extends Node

func start(player_count: int, seed: int) -> void
func drive(peer: int, commands: Array[InputCommand]) -> void
func advance_ticks(n: int) -> void
func simulate_latency(peer: int, rtt_ms: float, loss: float) -> void
func assert_all_peers_agree(field: StringName) -> void
```

---

## 8. Lint configuration

```
# .gdlintrc
class-definitions-order: [tools, signals, enums, consts, exports, pub-vars, prv-vars, onreadys]
function-name: "^_?[a-z][a-z0-9]*(_[a-z0-9]+)*$"
class-name: "^[A-Z][a-zA-Z0-9]*$"
max-file-lines: 400
max-line-length: 100
max-public-methods: 20
function-arguments-number: 6
```

`gdformat --check` runs in CI; `gdformat` runs on a pre-commit hook. **Formatting is never a
review topic.**

Project-specific rules beyond `gdlint`, implemented as `test/arch/` source scans because
`gdlint` cannot express them:

| Rule | Test |
|---|---|
| Max function length 40 lines | `test_function_lengths.gd` |
| No gameplay literals in systems/pawn | `test_no_gameplay_literals.gd` *(no such file)* |
| No `randf` outside presentation | `test_randf_confined.gd` |
| No autoload except `Tuning` in `scripts/pawn/` | `test_pawn_determinism_grep.gd` |
| No `get_node` outside a widget's subtree | `test_ui_no_gameplay_refs.gd` *(no such file)* |
| Typed declarations everywhere | `test_typing_coverage.gd` *(no such file)* |

---

## 9. Interfaces

```gdscript
class_name DebugConsole extends CanvasLayer
func register(name: String, callable: Callable, help: String) -> void
func execute(line: String) -> String

class_name TelemetrySink extends RefCounted
func emit_event(id: StringName, fields: Dictionary) -> void
func flush_to(path: String) -> void        ## --record
```

---

## 10. Files this chapter creates

| Path | Purpose |
|---|---|
| `.github/workflows/ci.yml` | The seven jobs |
| `.github/actions/setup-godot/action.yml` | Downloads, checksums and verifies the exact pinned engine; used by import, test workers and export |
| `.github/dependabot.yml` | Weekly reviewable updates for pinned Actions and Python tools |
| `.githooks/pre-push` | Refuses a direct push to `main` (§1.3) |
| `.ci/run_gut.sh` | Runs a GUT suite and fails if it ran fewer scripts than exist (§1.4) |
| `.ci/resolve_godot_pin.sh` · `godot_downloads.sha256` | Strict engine pin parsing and download integrity |
| `.ci/check_generated_code.sh` · `check_generated_resources.sh` | Regenerate and require a clean tree (§1.6) |
| `.ci/test_unreal_core.sh` | Builds the Unreal project's rule core with a plain C++ compiler and holds it to what the Godot build answered in the same job (ADR-0028) |
| `.ci/export_packs.sh` | Build three release PCKs and boot the stripped server |
| `.ci/repo_files.sh` | Sourced file enumeration; refuses to hand back an empty list (§1.5) |
| `.ci/banned_terms.txt` · `ip_guard_exclude.txt` · `ip_guard.sh` | IP enforcement |
| `.ci/check_asset_inventory.sh` | Bidirectional asset check |
| `.gdlintrc` · `.gdformatrc` | Lint config |
| `.godot-version` | Pinned engine version |
| `export_presets.cfg` | Five presets: server, two release clients, two debug clients |
| `scenes/boot.tscn` + `scripts/server/boot.gd` | `--server` branch. In `server/`, not the `scripts/` root: a script at the root belongs to no layer, and the layer rule is enforced by folder membership |
| `scripts/server/server_main.gd` | Headless entry |
| `scripts/debug/debug_console.gd` + `commands/*.gd` | The console |
| `play.bat` | A server, bots and a client in one command |
| `test/unit/core/tuning/test_tunables_match_the_document.gd` | TUNABLES ↔ `.tres` check |
| `test/integration/integration_harness.gd` | The harness |
| `test/arch/README.md` | Why the architecture guards exist |

---

## 11. Test hooks

> **A PLAN, NOT AN INVENTORY.** These are the guards this chapter's stories create across M0–M6,
> and **twelve of the thirteen do not exist yet.** The table is marked accordingly, because the
> §10/§11 pair reads like a list of things that are already checked — and this project has now
> twice found a document naming a guard that was never written. The seed claimed
> `test_claude_md_synced.gd` asserted CLAUDE.md matched it, from US-0001 until US-0023; the two
> diverged in the gap.
>
> The near-equivalents that DO exist are noted. `test_launch_config.gd` covers what
> `test_cli_args` *(no such file)* was going to, under a name that says which class it tests — TDD-02's naming
> rule, which this table predates.

| Test | Asserts | Built? |
|---|---|---|
| `test_export_excludes.gd` | Every current §3 exclusion is present; `addons/gut/`, sandbox and `.mcp.json` excluded from all presets | **Yes** |
| `test_server_root_has_no_presentation.gd` | A server export with all presentation excluded completes a full match. **The architecture's proof** | No — needs a full match, M4. `test_server_root_has_no_presentation.gd` guards the static half |
| `test_server_flag.gd` *(no such file)* | `--server` produces server topology; its absence produces client topology | No. `test_launch_config.gd` covers the parse; the topology branch is unbooted (trap 4) |
| `test_cli_args.gd` *(no such file)* | Every §4 flag parses, with defaults | **Yes, as `test_launch_config.gd`** |
| `test_debug_stripped.gd` *(no such file)* | A release export contains no `scripts/debug/` symbol | No — needs an export, US-0088 |
| `test_ci_required_checks.gd` | Workflow and ruleset agree on all seven required names; strict mode, read-only permissions and immutable Action pins survive | **Yes** |
| `test_banned_terms_sync.gd` *(no such file)* | `.ci/banned_terms.txt` matches IP_GUARDRAILS §2.1–2.3 exactly | No |
| `test_ip_guard_exclusions.gd` *(no such file)* | Exactly two files are exempt | No |
| `test_ci_guards_refuse_empty_scan.gd` | Only `repo_files.sh` calls `git ls-files`; both guards load through it; both refusals survive (§1.5) | **Yes** — US-0020 |
| `test_gut_excluded.gd` *(no such file)* | No GUT symbol in any release export | No — needs an export |
| `test_import_time.gd` *(no such file)* | Cold headless import ≤ 90 s | No |
| `test_suite_time.gd` *(no such file)* | Unit + arch suites ≤ 45 s combined | No |
| `test_local_playtest_launches.gd` *(no such file)* | The tool script launches 1 server + 3 clients and all connect | No — needs networking, M2 |

---

## 12. Performance budget contribution

**No runtime cost** — all tooling is stripped from release builds. Build-time budgets, recorded
so they are noticed if they grow:

| Item | Budget | Why it matters |
|---|---|---|
| Cold headless import | ≤ 90 s | Runs on every push; above ~2 min it stops being a fast gate |
| Unit + arch suites | ≤ 45 s | Must be fast enough to run before every commit, or it will not be |
| Integration suite | ≤ 220 s — reads 178 s in CI, and **`.ci/run_gut.sh` fails a CI run above it since 2026-12-28** (owner decision 2; it was 180 s and enforced nowhere) | The slowest job |
| Full CI, cached | ≤ 6 min | Above ~10 min, people stop waiting and start merging optimistically |
| Debug console overhead (debug builds) | ≤ 0.05 ms/frame | Must not distort the profiling it exists to support |

---

## 13. Open questions

| # | Question | Position | Needed by |
|---|---|---|---|
| 1 | Should the integration suite run on every push, or only on PR? At ~180 s it is the slowest job. | **Answered by what was built: it runs on every pull request and on every push to `main`** | M2 |
| 2 | The banned-terms grep is case-insensitive and substring-based, so short terms could false-positive on legitimate words. | Terms are ≥ 4 characters and reviewed for collisions. If a false positive appears, fix the term list rather than weakening the check | M0 |
| 3 | Should `data/tuning/local/` overrides be usable in a hosted local playtest (all peers on one machine)? Currently the hash check refuses them. | Refuse. The value of "a playtest never has mixed values" exceeds the convenience, and `tune` broadcasts from the server anyway | M2 |
| 4 | Godot version upgrades are pinned in `.godot-version`. What is the upgrade process? | A deliberate, tested operation with an ADR — never background drift. Upgrade on a branch, run the full suite plus a 6-player playtest, then merge | Ongoing |
| 5 | Should CI produce a downloadable playtest build on every green `main`? | Yes, and it is cheap — but it needs a distribution channel the project does not yet have. Revisit at M4 when external playtests begin | M4 |

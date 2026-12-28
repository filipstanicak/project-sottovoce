## All mutable per-pawn data. TDD-06 §1 and §2.
##
## A `RefCounted`, NOT a node, so `PawnState.step()` can be called from a unit
## test with no scene tree. That is the whole reason the state pattern is worth
## its ceremony: fifteen states with per-state physics are testable in isolation
## only if the thing they mutate is a plain object.
##
## THE PREDICTED / AUTHORITATIVE SPLIT BELOW IS LOAD-BEARING. Motion and the
## state machine are replayed during reconciliation and must be deterministic.
## Suspicion, tier, blend state and the stun lockout come from the server and are
## NEVER predicted — a client-side estimate drifts, and a HUD that disagrees with
## the server is worse than no HUD (CLAUDE.md never-do #3).
class_name PawnContext
extends RefCounted

# --- Identity ---
var peer_id: int = 0
var persona: StringName = &""

# --- Motion (PREDICTED) ---
var position: Vector3 = Vector3.ZERO
var velocity: Vector3 = Vector3.ZERO
var yaw: float = 0.0
var grounded: bool = true

# --- State machine (PREDICTED) ---
var state_id: StringName = PawnStateId.RESPAWNING

## Ticks since the current state was entered. INTEGER, never an accumulated
## float, because accumulated float error diverges between server and client.
##
## **INCREMENTED ONCE PER `step()`, SO IT COUNTS 60 Hz TICKS.** States compare it
## against `Tuning.step_ticks()`. Comparing it against `Tuning.ticks()`, which
## converts at the 30 Hz net tick, halves every duration silently — see
## `Tuning.step_ticks` for the four that shipped that way.
var state_timer_ticks: int = 0

## How many **step** ticks a `Staggered` lasts, written by whichever system put
## the pawn there. ADR-0017.
##
## **THE DEFAULT IS A CEILING, NOT A PREDICTION.** All three entries are server
## knowledge — whether a stun was valid, who won a contest, whether a dash landed
## — so a client is forced into this state by a snapshot and is never told the
## total, only the elapsed. Defaulting to the longest of the three means a
## client's stagger can only ever end **late**, never early, and the server's
## next snapshot ends it. That is UI_UX_SPEC §3.3's rule — information newer than
## the simulation is forbidden, older is fine — applied to a state.
##
## **DERIVED RATHER THAN A FOURTH TUNABLE**, which could be set to a value the
## first three contradict.
var stagger_ticks: int = 0

# --- Traversal (PREDICTED) ---
var probe_result: ProbeResult = ProbeResult.new()
var traverse_buffer_ticks: int = 0
var ability_buffer_ticks: int = 0
var ledge_magnet_ticks: int = 0

## Where the last ledge in reach was: a late press grabs that one.
var ledge_at: Vector3 = Vector3.ZERO

## What the buttons were doing on the previous `step()`, so the action buffers
## can arm on the PRESS and not on the hold.
##
## `InputCommand.buttons` is held state — the server receives it at 30 Hz having
## missed frames, so an edge is something the simulation derives rather than
## something the wire carries. This is where the previous field is kept for that
## derivation, and it lives in the context rather than in the sampler because the
## server and the client's replay must derive the same edges.
var held_buttons: int = InputBits.NONE

## THE MANOEUVRE IN PROGRESS, committed at the instant of the press.
##
## A `TraversalResolver.Case`, with the world positions it decided on. Planned
## ONCE and never re-read: the probes are refreshed every frame, and a pawn that
## re-targeted itself halfway through a vault would chase the wall it is
## currently crossing. `PawnStateId.VAULT` covers both a vault and a mantle, and
## this is what tells them apart — the duration and the suspicion cost differ.
var traverse_case: int = 0
var traverse_start: Vector3 = Vector3.ZERO
var traverse_target: Vector3 = Vector3.ZERO

## World height the manoeuvre arcs over. A vault that lerped straight from start
## to target would pass THROUGH the wall it is crossing — visibly wrong before
## any animation exists, and wrong in the simulation, which is what decides
## whether the pawn ends up on the far side.
var traverse_peak_y: float = 0.0

# --- Gameplay (SERVER-AUTHORITATIVE — mirrored, NEVER predicted) ---
var suspicion: float = 0.0
var tier: int = 0

## `SuspicionSources` bits, written by `SYS-SUSPICION` and read straight onto the
## wire. It sits beside the value it explains because the HUD prints the two
## together, and a snapshot that carried one without the other would leave a
## player looking at a number with no attribution — GDD-03 §13's failure mode 3.
var active_sources: int = 0

var blend_state: int = 0

## **A KILL PRESSED RIGHT NOW WOULD LAND.** Written by `SYS-KILL` once a tick and
## read straight onto the wire, where GDD-06 §4 expands the reticle on it — *"only
## when pressing kill would succeed"*.
##
## **SERVER-WRITTEN LIKE EVERYTHING ELSE IN THIS BLOCK, AND NEVER PREDICTED.** The
## client could compute the geometry itself and would be wrong about the one thing
## that decides it: whether that player is its contract. A reticle that guessed
## would either leak the contract or contradict the server, and both are worse
## than no reticle.
var kill_ready: bool = false

## Would a stun swing right now reach anybody, player or civilian? `SYS-STUN`'s,
## once a tick, beside `kill_ready`. Not *would it land*: since ADR-0022 A that
## would point the pursuer out of the crowd, so it names nobody (owner decision).
var stun_ready: bool = false

## **`INPUT-BLEND` WAS PRESSED, AND NOBODY HAS SPENT IT YET.** A latch rather than
## a counter: `PawnInputBuffer` arms it on the press *edge* at 60 Hz and
## `SYS-BLEND` consumes it at 30, so it exists only to survive the step between
## the two rates. Two presses inside one net tick are one intent, and the second
## is correctly lost.
##
## **NOT A BUFFER, BECAUSE A BLEND RACES NOTHING.** `TUN-TRAVERSE-INPUT-BUFFER`
## forgives an input pressed before the wall arrives; a blend has no geometry to
## be early for, so a window here would be a gameplay constant invented to fill a
## shape rather than to answer a question.
var blend_requested: bool = false
var stun_lockout_until_tick: int = 0

## The physics body, or NULL in a unit test. EVERY STATE MUST TOLERATE NULL —
## that is what keeps `step()` callable without a scene tree, and a state that
## dereferences it unguarded silently makes itself untestable.
var body: CharacterBody3D = null


## True when a body is attached and motion should be integrated against it.
func has_body() -> bool:
	return body != null


## Reset for a fresh life. Called on respawn; suspicion goes to zero because
## GDD-02 §3.1 says a life never begins already accruing it.
## Arm a stagger. **The argument is in STEP ticks and the name says so**, because
## the two systems that call this hold every other combat deadline in NET ticks
## and the two are both plausible integers — trap 9, at the one seam where the
## domains meet. `Tuning.step_ticks(&"TUN-...-STAGGER")` is the right converter;
## `Tuning.ticks()` would halve the punishment silently.
##
## Clamped to at least one, so a tunable rounded to zero still costs a tick
## rather than producing a state that ends on the step it began.
func arm_stagger(step_ticks: int) -> void:
	stagger_ticks = maxi(step_ticks, 1)


## **`persona` IS DELIBERATELY NOT RESET**, US-0100: a persona is *identity*, and a
## respawn is the same player standing up somewhere else. Clearing it would take a
## player's clones away for the rest of the match at the exact moment the crowd
## matters most, and would be invisible — the field would simply read `&""` again.
func reset_for_spawn(at: Vector3, facing: float) -> void:
	position = at
	velocity = Vector3.ZERO
	yaw = facing
	grounded = true
	state_timer_ticks = 0
	stagger_ticks = 0
	suspicion = 0.0
	tier = 0
	active_sources = 0
	blend_state = 0
	kill_ready = false
	stun_ready = false
	blend_requested = false
	traverse_buffer_ticks = 0
	ability_buffer_ticks = 0
	ledge_magnet_ticks = 0
	ledge_at = Vector3.ZERO
	held_buttons = InputBits.NONE
	traverse_case = 0
	traverse_start = Vector3.ZERO
	traverse_target = Vector3.ZERO
	traverse_peak_y = 0.0
	probe_result.clear()

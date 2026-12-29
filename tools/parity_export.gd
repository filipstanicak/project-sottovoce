## Writes what THIS build answers, for the Unreal build to be held to (ADR-0028).
##
##     godot --headless --path . res://tools/parity_export.tscn
##
## One line a case: a name, what was asked, `=`, what was answered. The C++ core reads the
## file and must answer the same (`unreal/Tests/test_core.cpp`), so a rule is carried over by
## measurement and not by reading it twice.
##
## Every number asked with is a multiple of 1/256, which a 32-bit float holds exactly: a case
## that differed only in how it was written down would accuse the wrong build.
extends Node

const MAP := "res://scenes/map/map_vetraio_collision.tscn"
const OUT := "res://unreal/Tests/golden/core.txt"
const SEED := 20261228
const SECTIONS: Array[String] = [
	"movement",
	"suspicion",
	"compass",
	"contract",
	"combat",
	"crowd",
	"match_rules",
	"scoring",
	"camera",
	"net",
	"perf",
	"ui_audio",
]
const GAITS: Array[StringName] = [
	&"Stroll", PawnStateId.RUN, PawnStateId.SPRINT, PawnStateId.CLIMB, PawnStateId.VAULT
]

var _rng := RandomNumberGenerator.new()
var _lines: PackedStringArray = []


func _ready() -> void:
	# Rays see the map's walls one physics step after they were added.
	var map := (load(MAP) as PackedScene).instantiate()
	add_child(map)
	var over := ParityCasesTraversal.new(_rng, _say)
	over.build_yard(self)
	await get_tree().physics_frame
	await get_tree().physics_frame
	_rng.seed = SEED
	_tunables()
	_compass()
	_presses()
	_rings()
	_suspicion()
	_clock()
	ParityCasesMatch.new(_rng, _say).write()
	var machine := PawnStateMachine.new()
	add_child(machine)
	ParityCasesGait.new(_rng, _say).write(machine)
	var probes := TraversalProbes.new()
	add_child(probes)
	over.write(machine, probes, map)
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(OUT.get_base_dir()))
	var file := FileAccess.open(OUT, FileAccess.WRITE)
	if file == null:
		push_error("cannot write %s" % OUT)
		get_tree().quit(1)
		return
	file.store_string("\n".join(_lines) + "\n")
	file.close()
	print("parity: %d lines" % _lines.size())
	get_tree().quit()


func _say(what: String, asked: Array, answered: Array) -> void:
	var words: PackedStringArray = [what]
	for value: Variant in asked + ["="] + answered:
		words.append(
			"%.9f" % value if value is float else str(int(value) if value is bool else value)
		)
	_lines.append(" ".join(words))


func _near(reach: float) -> float:
	return roundf(_rng.randf_range(-reach, reach) * 256.0) / 256.0


func _tunables() -> void:
	for id: StringName in TuningIndex.FIELD:
		var entry: Array = TuningIndex.FIELD[id]
		if SECTIONS.has(entry[0]):
			var holder := Tuning.get(StringName(entry[0])) as Resource
			_say("tunable", [String(id)], [float(holder.get(StringName(entry[1])))])


func _compass() -> void:
	for _i: int in 200:
		var from := Vector3(_near(60.0), _near(4.0), _near(60.0))
		var to := Vector3(_near(60.0), _near(4.0), _near(60.0))
		var contract := _rng.randi_range(1, 2000000000)
		var tick := _rng.randi_range(0, 15000)
		var far := CompassMath.distance_to(from, to)
		_say(
			"compass",
			[from.x, from.y, from.z, to.x, to.y, to.z, contract, tick],
			[
				far,
				CompassMath.period_for(far, Tuning.compass),
				CompassMath.cone_halfwidth_for(far, Tuning.compass),
				CompassMath.shown_bearing(from, to, contract, tick, Tuning.compass),
			]
		)


## Six people close enough to matter, one of them pressing. A blocked line is the plane x = 1,
## so sight is decided by the case itself and neither build needs a world for it.
func _presses() -> void:
	var sees := func(a: Vector3, b: Vector3) -> bool: return (a.x > 1.0) == (b.x > 1.0)
	for _i: int in 1200:
		var world := RewoundWorld.new()
		var asked: Array = []
		var count := _rng.randi_range(1, 6)
		for id: int in range(1, count + 1):
			var at := Vector3(_near(3.0), _near(0.5), _near(3.0))
			world.add(id, at, _near(PI))
			asked.append_array([at.x, at.y, at.z, world.yaws[id - 1]])
		var others := PackedInt32Array(range(2, count + 1))
		var hunted := _rng.randi_range(0, 6)
		var from := Vector3(_near(6.0), 0.0, _near(6.0))
		var t := Tuning.combat
		var killed := KillRules.resolve(world, 1, hunted, others, t, sees)
		var swept := KillRules.resolve_swept(world, 1, from, hunted, t, sees)
		var stunned := StunRules.resolve(world, 1, hunted, others, t)
		_say("press", [count, hunted, from.x, from.z] + asked, killed + swept + stunned)


func _rings() -> void:
	for match_seed: int in range(1, 61):
		var rng := RandomNumberGenerator.new()
		rng.seed = match_seed * 7919
		var ring := ContractCycle.new(rng)
		var players := PackedInt32Array(range(1, 4 + match_seed % 5))
		ring.open(players)
		_say("deal", [rng_seed(match_seed), players.size()], Array(ring.living()))
		for _i: int in 12:
			var peer := players[_rng.randi_range(0, players.size() - 1)]
			var killer := ring.pursuer_of(peer)
			if ring.has(peer):
				ring.remove(peer)
				_say("leave", [peer], Array(ring.living()))
			if _rng.randf() < 0.8:
				ring.insert(peer, killer)
				_say("enter", [peer, killer], Array(ring.living()))


func rng_seed(match_seed: int) -> int:
	return match_seed * 7919


func _suspicion() -> void:
	for _i: int in 600:
		var s := SuspicionState.new()
		var gait := _rng.randi_range(0, GAITS.size() - 1)
		s.value = absf(_near(100.0))
		s.speed = absf(_near(6.0)) if _rng.randf() < 0.5 else 0.0
		s.speed_state = GAITS[gait]
		s.on_roof = _rng.randf() < 0.2
		s.nearest_npc_distance = absf(_near(12.0))
		s.ticks_since_gain = _rng.randi_range(0, 40)
		s.mantling = _rng.randf() < 0.5
		s.blending = _rng.randf() < 0.2
		s.has_stillness = _rng.randf() < 0.3
		var tier := _rng.randi_range(0, 2)
		var t := Tuning.suspicion
		_say(
			"suspicion",
			(
				[s.value, s.speed, gait, s.on_roof, s.nearest_npc_distance, s.ticks_since_gain]
				+ [s.mantling, s.blending, s.has_stillness, tier]
			),
			[
				SuspicionSources.of(s, t),
				SuspicionMath.integrate(s, t, 1.0 / 30.0),
				SuspicionMath.evaluate_tier(s.value, tier, t),
			]
		)


func _clock() -> void:
	var rules := Tuning.match_rules
	for phase: int in MatchPhase.Phase.size():
		for elapsed: int in [0, 1, 449, 900, 13499, 13500, 20000]:
			var worth := ScoreEvent.points_of(125, ScoreEvent.multiplier_at(elapsed, rules))
			_say(
				"clock",
				[phase, elapsed],
				[MatchClock.remaining(phase, elapsed, rules), worth, MatchClock.warning_at(rules)]
			)

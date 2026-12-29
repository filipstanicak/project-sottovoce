## The cases of what a match remembers: chases, locks, claims, the score. ADR-0028.
##
## Written by `parity_export.gd`. A thing with memory is asked a whole sequence in one line,
## four numbers a step, and answers after every step: a wrong memory shows where it began.
class_name ParityCasesMatch
extends RefCounted

const STEPS := 60

var _rng: RandomNumberGenerator
var _say: Callable


func _init(rng: RandomNumberGenerator, say: Callable) -> void:
	_rng = rng
	_say = say


func write() -> void:
	for _i: int in 60:
		_chase()
		_lock()
		_warning()
		_claims()
		_lockouts()
		_windows()
	for _i: int in 300:
		_bonuses()
		_spawn()
		_camera()
		var rtt := _near(400.0)
		var now := _rng.randi_range(0, 60)
		_say.call(
			"rewind",
			[rtt, now],
			[
				RewindClamp.milliseconds_for(rtt),
				RewindClamp.ticks_for(rtt),
				RewindClamp.tick_for(now, rtt)
			]
		)
	for _i: int in 120:
		_log()


func _near(reach: float) -> float:
	return roundf(_rng.randf_range(-reach, reach) * 256.0) / 256.0


func _one_in(n: int) -> bool:
	return _rng.randi_range(1, n) == 1


func _chase() -> void:
	var board := PursuitBoard.new()
	var asked: Array = []
	var answered: Array = []
	for _i: int in STEPS:
		var op := _rng.randi_range(0, 9)
		var hunter := _rng.randi_range(1, 3)
		var b := _rng.randi_range(4, 6)
		var c := _rng.randi_range(1, 12)
		var emptied := PackedInt32Array()
		match op:
			0, 1, 2:
				board.refresh(hunter, b, c)
			3:
				board.close(hunter)
			4:
				board.escaped(hunter)
			5:
				board.note_blend_began(hunter, c > 4)
			6:
				board.note_sight_broken(hunter)
			7:
				board.note_sighting(hunter, float(c))
			_:
				emptied = board.drain(board.hunters())
		var seen := board.last_sighting(hunter)
		asked.append_array([op, hunter, b, c])
		answered.append_array([board.count(), board.escapes, board.prey_of(hunter)])
		answered.append_array([board.hunter_of(b), board.fraction_of(hunter, 10)])
		answered.append_array([board.watched_the_blend(hunter), -1.0 if seen == INF else seen])
		answered.append_array([emptied.size(), 0 if emptied.is_empty() else emptied[-1]])
	_say.call("chase", asked, answered)


func _lock() -> void:
	var lock := CompassLock.new()
	var asked: Array = []
	var answered: Array = []
	var contract := 1
	var can := true
	var cold := _one_in(3)
	for _i: int in 260:
		if _one_in(90):
			contract = _rng.randi_range(0, 2)
		if _one_in(12):
			can = not _one_in(4)
		asked.append_array([contract, can, cold, 0])
		answered.append(lock.advance(7, contract, can, 1.0 / 30.0, cold))
		answered.append_array([lock.fraction_of(7), lock.revealing(7)])
		answered.append_array([lock.portrait_revealed(7, contract), lock.reveal_cooldown_ticks(7)])
	_say.call("lock", asked, answered)


func _warning() -> void:
	var warning := PreyWarning.new()
	var asked: Array = []
	var answered: Array = []
	var tick := 0
	for _i: int in STEPS:
		tick += _rng.randi_range(1, 25)
		var pursuer := 2 if _one_in(6) else 1
		var within := not _one_in(4)
		var revealed := not _one_in(4)
		asked.append_array([pursuer, within, revealed, tick])
		answered.append(warning.consider(9, pursuer, within, revealed, tick))
	_say.call("warning", asked, answered)


func _claims() -> void:
	var contest := KillContest.new()
	var asked: Array = []
	var answered: Array = []
	for i: int in STEPS:
		var victim := _rng.randi_range(1, 2)
		var killer := _rng.randi_range(0, 5)
		var tick := i + _rng.randi_range(0, 8)
		var ordinal := _rng.randi_range(0, 3)
		asked.append_array([victim, killer, tick, ordinal])
		# Nobody claims: a killer of 0 lets the victim go, and 1 leaves the match.
		if killer == 0:
			contest.release(victim)
		elif killer == 1:
			contest.forget(killer)
		else:
			answered.append(contest.claim(victim, killer, tick, ordinal))
		answered.append_array([contest.holder_of(victim), contest.count()])
	_say.call("claims", asked, answered)


func _lockouts() -> void:
	var held := CombatLockouts.new()
	var asked: Array = []
	var answered: Array = []
	for now: int in STEPS:
		var op := _rng.randi_range(0, 9)
		var a := _rng.randi_range(1, 3)
		var b := _rng.randi_range(1, 3)
		var until := now + _rng.randi_range(0, 20)
		match op:
			0, 1:
				held.stagger(a, until)
			2, 3, 4:
				held.exile(a, b, until)
			5:
				held.protect(a, until)
			6:
				held.forget(a)
		asked.append_array([op, a, b, until])
		answered.append_array([held.stagger_remaining(a, now), held.remaining(a, b, now)])
		answered.append(held.protection_remaining(a, now))
	_say.call("lockouts", asked, answered)


func _windows() -> void:
	var w := ScoreWindows.new()
	var asked: Array = []
	var answered: Array = []
	for now: int in 120:
		var op := _rng.randi_range(0, 13)
		var peer := _rng.randi_range(1, 2)
		var b := _rng.randi_range(0, 3)
		var value := absf(_near(6.0))
		match op:
			0, 1:
				w.sample_tier(peer, mini(b, 2))
			2, 3, 4:
				w.sample_speed(peer, value, 5)
			5, 6, 7, 8:
				w.sample_focus(peer, b > 1, 2)
			9:
				w.begin_hunt(peer, now)
			10:
				w.note_lock(peer, now)
			11:
				w.note_killed_by(peer, b)
			12:
				w.report_death(peer)
			13:
				w.forget(peer)
		asked.append_array([op, peer, b, value])
		answered.append_array([w.anonymous_ticks(peer), w.peak_speed(peer), w.focus_ticks(peer)])
		answered.append_array([w.hunt_ticks(peer, now), w.avenges(peer, b)])
	_say.call("windows", asked, answered)


func _bonuses() -> void:
	var f := KillScoreFacts.new()
	f.tick = _rng.randi_range(0, 14400)
	f.killer = 1
	f.victim = 2
	f.tier = _rng.randi_range(0, 2)
	f.focus_ticks = _rng.randi_range(170, 190)
	f.height = _rng.randi_range(5, 7) * 0.5
	f.hunt_ticks = [599, 600, 601, 1350, 1351][_rng.randi_range(0, 4)]
	f.patient = _one_in(2)
	f.masked = _one_in(2)
	f.blended = _one_in(2)
	f.vendetta = _one_in(2)
	f.poisoned = _one_in(2)
	var answered: Array = []
	for award: ScoreAward in ScoreBonuses.for_kill(f, Tuning.scoring):
		var event := ScoreEvent.new(1, award, Tuning.match_rules)
		answered.append_array([ScoreKinds.to_byte(award.kind), event.points()])
	for award: ScoreAward in ScoreBonuses.for_escape(f.tick, 1, 2, f.patient, Tuning.scoring):
		answered.append_array([ScoreKinds.to_byte(award.kind), award.points])
	_say.call(
		"bonuses",
		(
			[f.tick, f.tier, f.focus_ticks, f.height, f.hunt_ticks, f.patient]
			+ [f.masked, f.blended, f.vendetta, f.poisoned]
		),
		answered
	)


func _spawn() -> void:
	# A third of them so crowded that no point is legal: the fallback is a rule too.
	var reach := 12.0 if _one_in(3) else 60.0
	var points: Array[Vector3] = []
	var others := PackedVector3Array()
	var asked: Array = [_rng.randi_range(1, 1000000), _one_in(4)]
	var killer := Vector3(_near(reach), 0.0, _near(reach))
	asked.append_array([killer.x, killer.z, _rng.randi_range(0, 8)])
	for _i: int in 8:
		points.append(Vector3(_near(reach), 0.0, _near(reach)))
		asked.append_array([points[-1].x, points[-1].z])
	for _i: int in int(asked[4]):
		others.append(Vector3(_near(reach), 0.0, _near(reach)))
		asked.append_array([others[-1].x, others[-1].z])
	var from := SpawnRules.NO_KILLER if asked[1] else killer
	var rng := RandomNumberGenerator.new()
	rng.seed = asked[0]
	var chosen := SpawnRules.choose(points, from, others, Tuning.contract, rng)
	var legal := SpawnRules.candidates(points, from, others, Tuning.contract)
	_say.call("spawn", asked, [chosen] + Array(legal))


func _camera() -> void:
	var feet := Vector3(_near(60.0), _near(4.0), _near(60.0))
	var yaw := _near(3.0)
	var look := _near(1.5)
	var hit := INF if _one_in(4) else absf(_near(4.0))
	var pitch := CameraArm.view_pitch(look, 1.0)
	var wanted := CameraArm.occluded_distance(CameraArm.max_distance(), hit)
	var stepped := CameraArm.step_distance(absf(look), wanted, 1.0 / 60.0)
	var at := CameraArm.position_at(feet, yaw, pitch, stepped)
	var side := CameraArm.right(yaw)
	_say.call(
		"camera",
		[feet.x, feet.y, feet.z, yaw, look, -1.0 if hit == INF else hit],
		[pitch, wanted, stepped, at.x, at.y, at.z, side.x, side.z]
	)


func _log() -> void:
	var events: Array[ScoreEvent] = []
	var asked: Array = []
	for i: int in _rng.randi_range(0, 24):
		var kind := _rng.randi_range(0, ScoreKinds.ALL.size() - 1) if _one_in(2) else 0
		var tick := _rng.randi_range(13000, 14000)
		var actor := _rng.randi_range(1, 4)
		var worth := _rng.randi_range(0, 4) * 50
		var stack := _rng.randi_range(0, 5)
		var award := ScoreAward.new(tick, ScoreKinds.from_byte(kind), actor, 9, worth)
		events.append(ScoreEvent.new(i, award, Tuning.match_rules, stack))
		asked.append_array([tick, kind, actor, worth, stack])
	var answered: Array = [ScoreLead.sole_leader(ScoreFold.fold(events))]
	for row: Dictionary in ScorePlacement.standings(events, [1, 2, 3, 4, 5]):
		answered.append_array([row["slot"], row["points"], row["place"]])
	var best := ScoreFold.best_kill(events)
	answered.append_array([best.get("actor", 0), best.get("points", 0)])
	answered.append(ScoreFold.deaths_of(events, 1))
	var mine := ScoreFold.breakdown(events, 1)
	for kind: StringName in ScoreKinds.ALL:
		answered.append(mine.get(kind, 0))
	_say.call("log", asked, answered)

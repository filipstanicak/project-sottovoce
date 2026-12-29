## The cases of getting over, up and down: what the feelers find in the district itself, what is
## made of it, and every step of the way that follows. ADR-0028. Written by `parity_export.gd`.
class_name ParityCasesTraversal
extends RefCounted

const FEELS := 1500
const WAYS := 500
const LONGEST := 260
const DT := 1.0 / 60.0
## Infinity, as a number a text file can carry.
const NOTHING := -999.0
const YARD_CELL := 0.75
const YARD_WIDTH := 14
## Off the grid the pawns stand on: a feeler that starts exactly on a face is met by one engine and
## not by the other, and no body can put its middle there.
const YARD_AT := -30.001953125
const YARD_DEPTH := 14.0
const YARD_TOPS: Array[float] = [
	0.0, 0.25, 0.5, 1.0, 1.0, 1.5, 2.0, 2.25, 3.0, 5.0, 7.5, 9.0, -13.0
]

var _rng: RandomNumberGenerator
var _say: Callable
var _boxes: Array[Array] = []
var _yard: Array[Array] = []


func _init(rng: RandomNumberGenerator, say: Callable) -> void:
	_rng = rng
	_say = say


## A YARD OF BLOCKS OF EVERY HEIGHT, because the district does not hold every situation: no wall
## in it has a deep hole behind it, and none has a second step. Beside the map, in the same world.
func build_yard(into: Node) -> void:
	for x: int in YARD_WIDTH:
		for z: int in YARD_WIDTH:
			var top := YARD_TOPS[_rng.randi_range(0, YARD_TOPS.size() - 1)]
			var size := Vector3(YARD_CELL, top + YARD_DEPTH, YARD_CELL)
			var at := Vector3(x * YARD_CELL, (top - YARD_DEPTH) * 0.5, z * YARD_CELL)
			at += Vector3(YARD_AT, 0.0, -YARD_AT)
			var shape := CollisionShape3D.new()
			shape.shape = BoxShape3D.new()
			(shape.shape as BoxShape3D).size = size
			var body := StaticBody3D.new()
			body.position = at
			body.collision_layer = CollisionLayers.WORLD
			body.add_child(shape)
			into.add_child(body)
			_yard.append([at, size])
			_say.call("yard", [at.x, at.y, at.z, size.x, size.y, size.z], [1])


func write(machine: PawnStateMachine, probes: TraversalProbes, map: Node) -> void:
	for shape: Node in map.find_children("*", "CollisionShape3D", true, false):
		var body := shape.get_parent() as StaticBody3D
		if body != null:
			_boxes.append([body.position, ((shape as CollisionShape3D).shape as BoxShape3D).size])
	var ctx: PawnContext
	for i: int in FEELS:
		ctx = _somewhere(i % 2 == 0)
		var asked := _asked(ctx)
		probes.refresh(ctx)
		TraversalResolver.tick_magnet(ctx)
		_say.call("feel", asked, _found(ctx))
	for i: int in WAYS:
		_way(machine, probes, _somewhere(i % 2 == 0))


## Beside a box or on its rim, looking roughly at it or off it, on foot or in the air: the places
## where there is something to find. A pawn dropped anywhere mostly finds open street.
func _somewhere(in_yard: bool) -> PawnContext:
	var boxes := _yard if in_yard else _boxes
	var box: Array = boxes[_rng.randi_range(0, boxes.size() - 1)]
	var middle: Vector3 = box[0]
	var half: Vector3 = box[1] * 0.5
	var out: Vector3 = [Vector3.RIGHT, Vector3.LEFT, Vector3.BACK, Vector3.FORWARD][
		_rng.randi_range(0, 3)
	]
	var along := Vector3(out.z, 0.0, out.x) * _rng.randf_range(-1.0, 1.0)
	var above := in_yard or _rng.randi_range(0, 1) == 0
	var gap := _rng.randf_range(-0.6, -0.05) if above else _rng.randf_range(0.36, 1.0)
	var at := middle + (along + out) * half + out * gap
	var ctx := PawnContext.new()
	ctx.grounded = _rng.randi_range(0, 3) > 0
	var lift := 0.0 if ctx.grounded else _rng.randf_range(-2.0, 0.5)
	at.y = (middle.y + half.y if above else middle.y - half.y) + lift
	var looking := out if above else -out
	ctx.position = Vector3(_exact(at.x), _exact(at.y), _exact(at.z))
	ctx.velocity = Vector3(
		_exact(_rng.randf_range(-3.0, 3.0)), 0.0, _exact(_rng.randf_range(-3.0, 3.0))
	)
	ctx.yaw = _exact(atan2(looking.x, looking.z) + _rng.randf_range(-0.7, 0.7))
	ctx.state_id = [PawnStateId.IDLE, PawnStateId.STROLL, PawnStateId.RUN][_rng.randi_range(0, 2)]
	return ctx


func _exact(value: float) -> float:
	return roundf(value * 256.0) / 256.0


func _asked(ctx: PawnContext) -> Array:
	var at := ctx.position
	var state := PawnStateId.ALL.find(ctx.state_id)
	return [at.x, at.y, at.z, ctx.yaw, ctx.grounded, state, ctx.velocity.x, ctx.velocity.z]


func _found(ctx: PawnContext) -> Array:
	var p := ctx.probe_result
	var out: Array = [TraversalResolver.classify(ctx), p.chest_hit, p.waist_hit, p.foot_clear]
	out.append_array([p.surface_is_climbable, p.clear_beyond, p.ground_ahead, p.ledge_found])
	var far: Array = [p.distance, p.obstacle_top, p.surface_height, p.beyond_distance]
	far.append_array([p.beyond_drop, p.gap_distance, p.drop_height, p.gap_yaw_offset])
	far.append_array([p.ledge_lateral, p.ledge_height])
	for value: float in far:
		out.append(NOTHING if value == INF else value)
	return out


## Presses once and is carried until it walks again. No body: it falls past walls and floors,
## which is how it comes by a ledge it has just missed.
## A quarter let go half way, and a quarter press again before they have arrived.
func _way(machine: PawnStateMachine, probes: TraversalProbes, ctx: PawnContext) -> void:
	var asked := _asked(ctx)
	var gives_up := _rng.randi_range(5, 80) if _rng.randi_range(0, 3) == 0 else LONGEST
	var press := _rng.randi_range(1, 25)
	var again := _rng.randi_range(5, 60) if _rng.randi_range(0, 3) == 0 else LONGEST
	var answered: Array = []
	asked.append_array([gives_up, press, again])
	var command := InputCommand.new()
	command.look_yaw = ctx.yaw
	for i: int in LONGEST:
		command.move = Vector2(0.0, -1.0) if i == gives_up else Vector2.ZERO
		command.traverse = i == press or i == again
		probes.refresh(ctx)
		machine.step(ctx, command, DT)
		if not ctx.grounded and not machine.drives_position(ctx):
			ctx.velocity.y -= Tuning.gravity * DT
			ctx.position += ctx.velocity * DT
		if i % 4 == 0 or i == gives_up:
			answered.append_array([PawnStateId.ALL.find(ctx.state_id), ctx.grounded])
			answered.append_array([ctx.position.x, ctx.position.y, ctx.position.z, ctx.velocity.y])
	_say.call("way", asked, answered)

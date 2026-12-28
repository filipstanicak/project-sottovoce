## THE SAME WALK THROUGH BOTH BUILDS. Writes a list of commands, and where the shipped Godot pawn
## stood after each of them: `.ci/compare_unreal_walk.sh` then walks the Unreal pawn by the list.
##
##     godot --headless --path . res://tools/walk_export.tscn
##
## A scene and not a `-s` script, because it needs the autoloads. One hop on the spot, and then a
## press now and again at whatever happens to be there.
##
## MANY SHORT WALKS AND NOT A FEW LONG ONES. A capsule leaves a corner a step sooner in one engine
## than in the other, which stays a few centimetres for good, and in a long walk those few decide
## one day whether a press came just before a lip or just after it.
extends Node3D

const MAP := "res://scenes/map/map_vetraio_collision.tscn"
const PAWN := "res://scenes/pawn/pawn_server.tscn"
const FOLDER := "res://unreal/Tests/golden/"
const SEED := 20281228
const WALKS := 104
## The last few begin half in a wall, where a way that was planned too close leaves a body: both
## builds have to put it out again. Beside two houses, clear of their corners.
const IN_WALLS: Array[Vector3] = [
	Vector3(30.15, 0.0, 12.0),
	Vector3(12.0, 0.0, 30.15),
	Vector3(89.85, 0.0, 20.0),
	Vector3(100.0, 0.0, 30.2),
]
const STEPS := 180
const HOP_AT := 5
const WALK_FROM := 55
const DT := 1.0 / 60.0

var _rng := RandomNumberGenerator.new()
var _step := 0
var _command := InputCommand.new()
var _ctx: PawnContext
var _spawns: Array[Vector3] = []
var _asked: PackedStringArray = []
var _answered: PackedStringArray = []

@onready var _body: CharacterBody3D = (load(PAWN) as PackedScene).instantiate()


func _ready() -> void:
	_rng.seed = SEED
	add_child((load(MAP) as PackedScene).instantiate())
	add_child(_body)
	_spawns = (load(MapCatalogue.data_path(MapCatalogue.DEFAULT)) as MapData).spawn_points


func _physics_process(_delta: float) -> void:
	if _step == STEPS * WALKS:
		return
	if _step % STEPS == 0:
		var walk := _step / STEPS
		var in_wall := walk - (WALKS - IN_WALLS.size())
		if in_wall >= 0:
			_stand_at(IN_WALLS[in_wall])
		else:
			_stand_at(_spawns[walk] if walk < _spawns.size() else _somewhere())
	_choose(_step % STEPS)
	_step += 1
	var machine: PawnStateMachine = _body.get_node("PawnStateMachine")
	var probes: TraversalProbes = _body.get_node("TraversalProbes")
	PawnMotion.advance(_ctx, machine, probes, _body, _command, DT)
	var c := _command
	_asked.append("%.9f %.9f %.9f 0 %d" % [c.move.x, c.move.y, c.look_yaw, c.buttons])
	var at := _ctx.position
	var state := PawnStateId.ALL.find(_ctx.state_id)
	_answered.append("%.6f %.6f %.6f %d %d" % [at.x, at.y, at.z, state, int(_ctx.grounded)])
	if _step == STEPS * WALKS:
		_write("walk.txt", _asked)
		_write("walk_godot.txt", _answered)
		get_tree().quit()


## On a street or a roof, wherever there is room for a body.
func _somewhere() -> Vector3:
	var space := get_world_3d().direct_space_state
	var room := PhysicsShapeQueryParameters3D.new()
	room.shape = (_body.get_node("CollisionShape3D") as CollisionShape3D).shape
	room.collision_mask = CollisionLayers.WORLD
	while true:
		var above := Vector3(_rng.randf_range(0.0, 120.0), 30.0, _rng.randf_range(0.0, 120.0))
		var down := PhysicsRayQueryParameters3D.create(above, above + Vector3.DOWN * 40.0)
		down.collision_mask = CollisionLayers.WORLD
		var hit := space.intersect_ray(down)
		if hit.is_empty():
			continue
		var feet: Vector3 = hit["position"]
		room.transform = Transform3D(Basis.IDENTITY, feet + Vector3.UP * 0.95)
		if space.intersect_shape(room, 1).is_empty():
			return feet
	return Vector3.ZERO


func _stand_at(feet: Vector3) -> void:
	_ctx = PawnContext.new()
	_ctx.position = feet
	_ctx.state_id = PawnStateId.IDLE
	_body.global_position = feet
	_body.velocity = Vector3.ZERO
	_asked.append("stand %f %f %f" % [feet.x, feet.y, feet.z])


## Ahead most of the time and turning now and then, as somebody crossing a district does. It walks
## into walls, slides along them and stands about, which is what there is to compare.
func _choose(step: int) -> void:
	if step < WALK_FROM:
		_command = InputCommand.new()
		_command.traverse = step == HOP_AT
		return
	var first := step == WALK_FROM
	if first or _rng.randi_range(0, 50) == 0:
		_command.look_yaw = InputCodec.quantise_yaw(_rng.randf_range(-PI, PI))
	if first or _rng.randi_range(0, 60) == 0:
		var side := _rng.randf_range(-0.6, 0.6)
		_command.move = InputCodec.quantise_move(Vector2(side, 1.0).limit_length(1.0))
		if _rng.randi_range(0, 6) == 0:
			_command.move = Vector2.ZERO
	_command.traverse = _rng.randi_range(0, 40) == 0
	if first or _rng.randi_range(0, 90) == 0:
		var gait: int = [0, 0, 1, 2, 2, 6][_rng.randi_range(0, 5)]
		_command.slow = gait & 1 != 0
		_command.run = gait & 2 != 0
		_command.sprint = gait & 4 != 0


func _write(file: String, lines: PackedStringArray) -> void:
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(FOLDER))
	var out := FileAccess.open(FOLDER + file, FileAccess.WRITE)
	out.store_string("\n".join(lines) + "\n")
	print("walk: %d lines to %s" % [lines.size(), file])

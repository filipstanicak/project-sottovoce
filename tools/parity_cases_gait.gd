## The cases of a pawn's feet: speeds, states, the hop and the one button of two speeds.
## ADR-0028. Written by `parity_export.gd`.
##
## The machine is the shipped one with nothing in front of it: a probe that never looked finds no
## wall, so what is recorded is walking, and a press of the traversal button is the hop.
class_name ParityCasesGait
extends RefCounted

const STEPS := 120
const DT := 1.0 / 60.0

var _rng: RandomNumberGenerator
var _say: Callable


func _init(rng: RandomNumberGenerator, say: Callable) -> void:
	_rng = rng
	_say = say


func write(machine: PawnStateMachine) -> void:
	for _i: int in 80:
		_walk(machine)
		_gate()
	for _i: int in 200:
		_wire()


func _walk(machine: PawnStateMachine) -> void:
	var ctx := PawnContext.new()
	ctx.state_id = PawnStateId.IDLE
	var asked: Array = []
	var answered: Array = []
	var command := InputCommand.new()
	for i: int in STEPS:
		# Held for a while, as a hand holds it: a new order every frame never reaches a speed.
		if _rng.randi_range(0, 14) == 0:
			var still := _rng.randi_range(0, 3) == 0
			command.move = Vector2.ZERO if still else Vector2(_axis(), _axis())
			command.look_yaw = _rng.randi_range(-12, 12) * 0.25
		if _rng.randi_range(0, 9) == 0:
			command.buttons = _rng.randi_range(0, 15)
			command.scan = _rng.randi_range(0, 5) == 0
			command.follow = _rng.randi_range(0, 3) == 0
		# In the air for the last third, where there is no hop.
		ctx.grounded = i < STEPS * 2 / 3
		ctx.velocity.y = 0.0
		machine.step(ctx, command, DT)
		asked.append_array([command.move.x, command.move.y, command.look_yaw, command.buttons])
		answered.append_array([PawnStateId.ALL.find(ctx.state_id), ctx.velocity.x, ctx.velocity.y])
		answered.append_array([ctx.velocity.z, PawnMotion.facing(ctx, command)])
		answered.append(CameraFov.wanted(machine.camera_fov(ctx), false, command.scan))
	_say.call("walk", asked, answered)


func _axis() -> float:
	return _rng.randi_range(-4, 4) * 0.25


func _gate() -> void:
	var gate := SpeedGate.new()
	var asked: Array = []
	var answered: Array = []
	var pressed := false
	for _i: int in 200:
		if _rng.randi_range(0, 6) == 0:
			pressed = not pressed
		asked.append(pressed)
		answered.append(gate.update(pressed))
	_say.call("gate", asked, answered)


func _wire() -> void:
	var move := Vector2(_rng.randf_range(-1.2, 1.2), _rng.randf_range(-1.2, 1.2))
	var yaw := _rng.randi_range(-4000, 4000) / 256.0
	var pitch := _rng.randi_range(-500, 500) / 256.0
	var sent := InputCodec.quantise_move(move)
	_say.call(
		"wire",
		[move.x, move.y, yaw, pitch],
		[sent.x, sent.y, InputCodec.quantise_yaw(yaw), InputCodec.quantise_pitch(pitch)]
	)

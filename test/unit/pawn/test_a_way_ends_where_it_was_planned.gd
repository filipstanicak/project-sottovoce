## **A VAULT, A CLIMB OR A DROP ENDS ON ITS TARGET, NOT ONE STEP SHORT.** ADR-0028.
##
## The last step of a planned way puts the pawn on the target and gives it back to the
## physics in the same step. The body used to move on from the step before: a fall ended
## nine centimetres above the street and a vault half a step short of its landing. Found
## by walking the Unreal build and this one by the same commands.
extends GutTest

const DT := 1.0 / 60.0

var _machine: PawnStateMachine
var _body: CharacterBody3D


func before_each() -> void:
	_machine = autofree(PawnStateMachine.new())
	for script: GDScript in PawnStateMachine.REGISTERED:
		_machine.register(script.new())
	_body = add_child_autofree(CharacterBody3D.new())


func test_the_body_starts_from_where_the_way_ended() -> void:
	var ctx := PawnContext.new()
	ctx.state_id = PawnStateId.IDLE
	ctx.position = Vector3(3.0, 1.0, -2.0)
	_body.global_position = ctx.position - Vector3(0.05, -0.09, 0.0)
	PawnMotion.apply(ctx, _machine, _body, InputCommand.empty(1), DT)
	# It falls for one frame, whose length outside the physics step is the engine's, so the
	# height is held only to less than the old fault.
	assert_almost_eq(ctx.position, Vector3(3.0, 1.0, -2.0), Vector3(0.0001, 0.05, 0.0001))
	assert_eq(_body.global_position, ctx.position, "the body and the pawn stand apart")

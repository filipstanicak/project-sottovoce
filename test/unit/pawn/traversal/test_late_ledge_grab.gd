## **A LATE GRAB GOES BACK TO THE LEDGE THAT WAS THERE.** Owner decision 21, TDD-06 §4.3.
##
## The window beside this file's neighbour, `test_traversal_forgiveness.gd`, says when a press still
## counts. This says where the hands then go: to the ledge as it was last seen, because on a late
## press the probes see nothing and a plan made from them would lead nowhere.
extends GutTest

var _ctx: PawnContext


func before_each() -> void:
	_ctx = PawnContext.new()
	_ctx.grounded = false
	_ctx.probe_result.valid = true


func test_a_late_grab_goes_to_the_ledge_that_was_there() -> void:
	# Seen at 5 m, pressed for a metre further down: the hands go back up to it.
	_ctx.position = Vector3(2.0, 5.0, 3.0)
	_ctx.probe_result.distance = 0.5
	_ctx.probe_result.ledge_found = true
	_ctx.probe_result.ledge_lateral = 0.3
	_ctx.probe_result.ledge_height = Tuning.movement.probe_height_chest
	TraversalResolver.tick_magnet(_ctx)
	var there := (
		_ctx.position
		+ ProbeLayout.right(0.0) * 0.3
		+ ProbeLayout.forward(0.0) * 0.5
		+ Vector3.UP * Tuning.movement.probe_height_chest
	)

	_ctx.position.y = 4.0
	_ctx.probe_result.ledge_found = false
	_ctx.probe_result.distance = 0.0
	TraversalResolver.tick_magnet(_ctx)
	TraversalResolver.plan(_ctx, TraversalResolver.classify(_ctx))
	assert_almost_eq(_ctx.traverse_target.distance_to(there), 0.0, 0.0001)


func test_a_ledge_from_before_a_respawn_is_not_one_to_grab() -> void:
	_ctx.probe_result.ledge_found = true
	_ctx.probe_result.ledge_height = Tuning.movement.probe_height_chest
	TraversalResolver.tick_magnet(_ctx)
	_ctx.reset_for_spawn(Vector3.ZERO, 0.0)
	_ctx.grounded = false
	_ctx.probe_result.valid = true
	assert_eq(_ctx.ledge_magnet_ticks, 0, "a new life begins with the last one's grab")
	assert_eq(_ctx.ledge_at, Vector3.ZERO)
	assert_ne(TraversalResolver.classify(_ctx), TraversalResolver.Case.LEDGE_GRAB)

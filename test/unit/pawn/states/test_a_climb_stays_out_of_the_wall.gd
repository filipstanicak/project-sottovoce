## **NOBODY CLIMBS THROUGH THE WALL.** ADR-0028, found while carrying the rule to Unreal.
##
## The plan runs from in front of a wall to a place on its top. Followed in a straight line it
## goes through the wall, and whoever let go halfway fell down inside it.
extends GutTest

const START := Vector3(5.0, 0.0, 5.0)
const TARGET := Vector3(5.0, 3.0, 5.9)
## Where the wall's face is, on the way to `TARGET`.
const FACE_Z := 5.5


func _way(at: Callable) -> void:
	var last := START
	for i: int in 101:
		var here: Vector3 = at.call(i / 100.0)
		if here.y < TARGET.y - 0.001:
			assert_lt(here.z, FACE_Z, "inside the wall at %s" % here)
		# One pace all the way, or a hunter watching sees a figure jump.
		assert_almost_eq(here.distance_to(last), 0.039 if i > 0 else 0.0, 0.012)
		last = here
	assert_almost_eq(last, TARGET, Vector3.ONE * 0.0001)


func test_a_climb_goes_up_and_then_over() -> void:
	_way(func(t: float) -> Vector3: return ClimbState.up_then_over(START, TARGET, t))


func test_so_does_a_mantle() -> void:
	var ctx := PawnContext.new()
	ctx.traverse_case = TraversalResolver.Case.MANTLE
	ctx.traverse_start = START
	ctx.traverse_target = TARGET
	ctx.traverse_peak_y = TARGET.y
	_way(func(t: float) -> Vector3: return VaultState.position_at(ctx, t))


func test_a_drop_clears_the_roof_before_it_falls() -> void:
	var ctx := PawnContext.new()
	ctx.traverse_case = TraversalResolver.Case.DROP
	ctx.traverse_start = Vector3(5.0, 8.5, 5.0)
	ctx.traverse_target = Vector3(5.0, 0.0, 5.6)
	ctx.traverse_peak_y = 8.5
	for i: int in 101:
		var here := DropState.position_at(ctx, i / 100.0)
		if here.z < 5.55:
			assert_gt(here.y, 8.4, "through the roof at %s" % here)
	assert_almost_eq(DropState.position_at(ctx, 1.0), ctx.traverse_target, Vector3.ONE * 0.0001)


func test_letting_go_falls_in_front_of_the_wall() -> void:
	var ctx := PawnContext.new()
	ctx.traverse_case = TraversalResolver.Case.CLIMB
	ctx.traverse_start = START
	ctx.traverse_target = TARGET
	var climb := ClimbState.new()
	ctx.state_timer_ticks = ClimbState.duration_ticks(ctx) / 2
	climb.step(ctx, InputCommand.empty(1), 1.0 / 60.0)
	var pull := InputCommand.empty(2)
	pull.move = Vector2(0.0, -1.0)
	assert_eq(climb.step(ctx, pull, 1.0 / 60.0), PawnStateId.DROP)
	assert_eq(ctx.traverse_target, START, "it lands inside the wall")

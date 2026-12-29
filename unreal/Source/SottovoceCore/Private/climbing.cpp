#include "climbing.h"

#include <algorithm>
#include <cmath>

#include "sv/camera_arm.h"
#include "sv/holds.h"
#include "sv/leaps.h"
#include "sv/ticks.h"

namespace sv::climbing {
namespace {

constexpr double kFromTheGround = 0.30;
constexpr double kArmsUp = 1.10;
constexpr double kArmsAside = 0.75;

Vec3 down(double by) { return {0.0f, float(-by), 0.0f}; }

/// What the arms alone cannot do: from a hold a long way up or aside, from the ground any rise.
bool needs_a_leap(const Pawn& pawn, const Grip& grip) {
	const Vec3 way = holds::body_at(grip) - pawn.position;
	if (!pawn.grip.found) return way.y > kFromTheGround;
	const Vec3 right{pawn.grip.out.z, 0.0f, -pawn.grip.out.x};
	const bool same_wall = grip.out.dot(pawn.grip.out) > 0.5f;
	return same_wall && (way.y > kArmsUp || std::abs(way.dot(right)) > kArmsAside);
}

PawnState over_the_rim(Pawn& pawn) {
	pawn.manoeuvre = Manoeuvre::Climb;
	pawn.way_from = pawn.position;
	pawn.way_to = pawn.grip.onto;
	pawn.peak_y = pawn.way_to.y;
	pawn.grip_before = pawn.grip;
	pawn.grip = {};
	pawn.grounded = true;
	pawn.state_timer = 0;
	return PawnState::Climb;
}

PawnState let_go(Pawn& pawn, const MovementTuning& m) {
	const double below = pawn.probe.below == kInf ? double(m.gap_probe_depth) : pawn.probe.below;
	pawn.manoeuvre = Manoeuvre::Drop;
	pawn.way_from = pawn.position;
	pawn.peak_y = pawn.position.y;
	pawn.way_to = pawn.position + down(below);
	pawn.grip_before = pawn.grip;
	pawn.grip = {};
	pawn.traverse_buffer = 0;
	return PawnState::Drop;
}

/// Hanging, and the button is pressed: a leap the way the stick points, and with the stick at
/// rest backwards off the wall. Pulled back it lets go.
PawnState leap_from(Pawn& pawn, double ahead, double right, const MovementTuning& m) {
	const Probe& p = pawn.probe;
	pawn.traverse_buffer = 0;
	if (ahead < -0.5) return let_go(pawn, m);
	if (ahead > 0.0 && ahead >= std::abs(right)) {
		if (pawn.grip.rim) return over_the_rim(pawn);
		// With nothing up there the hands come back to where they were.
		leaps::to_a_hold(pawn, p.leap_up.found ? p.leap_up : pawn.grip);
		return PawnState::Climb;
	}
	const Grip& to = right > 0.0 ? p.leap_right : p.leap_left;
	if (right != 0.0 && to.found) {
		leaps::to_a_hold(pawn, to);
		pawn.right_leads = right > 0.0;
		return PawnState::Climb;
	}
	const Landing& down = right == 0.0 ? p.off_back : right > 0.0 ? p.off_right : p.off_left;
	if (!down.found) return PawnState::Climb;
	leaps::off_the_wall(pawn, down.at, m);
	return PawnState::Drop;
}

/// Hanging, and asked where to next. Without an answer it goes on hanging.
PawnState hand_over(Pawn& pawn, const Command& c, const MovementTuning& m) {
	const Probe& p = pawn.probe;
	if (!p.by_holds) return PawnState::Climb;
	// Aside is as the player sees it, who may be looking out from the wall.
	const double facing = std::atan2(-double(pawn.grip.out.x), -double(pawn.grip.out.z));
	const bool turned = camera_arm::right(c.look_yaw).dot(camera_arm::right(facing)) < 0.0f;
	const double right = turned ? -c.right : c.right;
	if (pawn.traverse_buffer > 0) return leap_from(pawn, c.ahead, right, m);
	if (!c.wants_movement()) return PawnState::Climb;
	const Grip& aside = right > 0.0 ? p.right : p.left;
	if (std::abs(c.ahead) >= std::abs(right)) {
		if (c.ahead > 0.0 && pawn.grip.rim) return over_the_rim(pawn);
		const Grip& next = c.ahead > 0.0 ? p.up : p.down;
		if (next.found) {
			take(pawn, next);
			return PawnState::Climb;
		}
		// The last hold is above the ground: a step down, but never a fall nobody asked for.
		if (c.ahead < 0.0 && p.below <= m.traverse_drop_safe_height) return let_go(pawn, m);
	}
	if (right != 0.0 && aside.found) {
		take(pawn, aside);
		pawn.right_leads = right > 0.0;
	}
	return PawnState::Climb;
}

PawnState hold_to_hold(Pawn& pawn, const Command& c, const Tuning& t) {
	const double up = std::abs(double(pawn.way_to.y) - pawn.way_from.y);
	const double way = pawn.way_from.distance_to(pawn.way_to);
	// Along the wall a hand goes out, takes and is followed; up it, both legs push.
	const double aside = std::sqrt(std::max(way * way - up * up, 0.0));
	const double takes = std::max(way / std::max(double(t.movement.climb), 0.001),
		aside / std::max(double(t.movement.hold_aside_speed), 0.001));
	const int ticks = std::max(step_ticks(takes, t), 1);
	if (pawn.state_timer < ticks) {
		// A pull and a catch, not a lift: half of the way is eased.
		const double part = double(pawn.state_timer) / ticks;
		const double eased = part * part * (3.0 - 2.0 * part);
		pawn.position = pawn.way_from + (pawn.way_to - pawn.way_from) * float((part + eased) * 0.5);
		return PawnState::Climb;
	}
	pawn.position = pawn.way_to;
	pawn.grip_before = pawn.grip;
	return hand_over(pawn, c, t.movement);
}

PawnState leap(Pawn& pawn, const Command& c, const Tuning& t) {
	if (pawn.state_timer < leaps::flight_ticks(pawn, t)) {
		pawn.position = leaps::body(pawn, t);
		return PawnState::Climb;
	}
	pawn.position = pawn.way_to;
	pawn.way_from = pawn.way_to;
	pawn.manoeuvre = Manoeuvre::Hold;
	pawn.grip_before = pawn.grip;
	return hand_over(pawn, c, t.movement);
}

}  // namespace

void take(Pawn& pawn, const Grip& grip) {
	pawn.right_leads = !pawn.right_leads;
	if (needs_a_leap(pawn, grip)) return leaps::to_a_hold(pawn, grip);
	pawn.manoeuvre = Manoeuvre::Hold;
	pawn.grip_before = pawn.grip;
	pawn.grip = grip;
	pawn.way_from = pawn.position;
	pawn.way_to = holds::body_at(grip);
	// A low one is taken standing.
	if (pawn.grounded) pawn.way_to.y = std::max(pawn.way_to.y, pawn.position.y);
	pawn.peak_y = pawn.way_to.y;
	pawn.state_timer = 0;
	pawn.grounded = false;
	pawn.hold_magnet = 0;
}

PawnState step(Pawn& pawn, const Command& command, const Tuning& t) {
	return pawn.manoeuvre == Manoeuvre::Leap ? leap(pawn, command, t) : hold_to_hold(pawn, command, t);
}

}  // namespace sv::climbing

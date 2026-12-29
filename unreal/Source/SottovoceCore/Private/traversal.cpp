#include "sv/traversal.h"

#include <algorithm>

#include "climbing.h"
#include "sv/camera_arm.h"
#include "sv/leaps.h"
#include "sv/ticks.h"

namespace sv::traversal {
namespace {

constexpr double kFarFromTheLast = 1.0;  // Or a hand kept out would close on what it has just let go.

Vec3 up(double by) { return {0.0f, float(by), 0.0f}; }
Vec3 between(Vec3 a, Vec3 b, double part) { return a + (b - a) * float(part); }

/// Up the face and then onto the top: the straight line runs inside the wall.
Vec3 up_then_over(Vec3 from, Vec3 to, double part) {
	const double rise = double(to.y) - from.y;
	if (rise <= 0.0) return between(from, to, part);
	const double aside = double(to.x) - from.x;
	const double ahead = double(to.z) - from.z;
	const double over = std::sqrt(aside * aside + ahead * ahead);
	const double done = part * (rise + over);
	if (done < rise) return {from.x, float(from.y + done), from.z};
	const Vec3 onto = between(from, to, (done - rise) / std::max(over, 0.001));
	return {onto.x, to.y, onto.z};
}

/// From rest a fall gathers speed. The step out over the edge comes first, or the way down leads
/// through the roof and the wall under it.
Vec3 out_and_down(Vec3 from, Vec3 to, double part) {
	const double drop = double(from.y) - to.y;
	const double aside = double(to.x) - from.x;
	const double ahead = double(to.z) - from.z;
	const double over = std::sqrt(aside * aside + ahead * ahead);
	const double out = std::min(part * (over + std::max(drop, 0.0)) / std::max(over, 0.001), 1.0);
	const Vec3 line = between(from, to, out);
	return {line.x, float(from.y - drop * part * part), line.z};
}

int at_least_one(double seconds, const Tuning& t) { return std::max(step_ticks(seconds, t), 1); }

Manoeuvre over_the_edge(const Probe& p, const MovementTuning& m) {
	// The lip of something lower than a vault is a step: walk off it.
	if (p.drop_height < m.drop_min_height && p.gap_distance <= m.gap_probe_ahead + m.gap_probe_step) {
		return Manoeuvre::None;
	}
	const bool falls = p.drop_height != kInf && p.drop_height > m.traverse_drop_safe_height;
	return p.gap_distance <= m.traverse_gap_max && !falls ? Manoeuvre::GapJump : Manoeuvre::Drop;
}

Manoeuvre over_the_top(const Probe& p, const MovementTuning& m) {
	if (p.obstacle_top <= m.traverse_vault_max_height) {
		return p.clear_beyond ? Manoeuvre::Vault : Manoeuvre::None;
	}
	return p.obstacle_top <= m.traverse_mantle_max_height ? Manoeuvre::Mantle : Manoeuvre::None;
}

void plan(Pawn& pawn, Manoeuvre what, const MovementTuning& m) {
	const Probe& p = pawn.probe;
	const Vec3 ahead = camera_arm::forward(pawn.yaw);
	const double onto = p.distance + m.gap_probe_step;
	const double fall = p.drop_height == kInf ? double(m.gap_probe_depth) : p.drop_height;
	const Vec3 from = pawn.position;
	pawn.manoeuvre = what;
	pawn.way_from = from;
	Vec3 to = from;
	double peak = kInf;
	switch (what) {
		case Manoeuvre::Vault:
			to = from + ahead * float(p.beyond_distance) - up(p.beyond_drop);
			peak = from.y + p.obstacle_top + m.probe_height_foot;
			break;
		case Manoeuvre::Mantle: to = from + ahead * float(onto) + up(p.obstacle_top); break;
		case Manoeuvre::Climb: to = from + ahead * float(onto) + up(p.surface_height); break;
		case Manoeuvre::LedgeGrab: to = pawn.ledge_at; break;
		case Manoeuvre::GapJump:
			// To where the landing was found, which may be a little to the side.
			to = from + camera_arm::forward(pawn.yaw + p.gap_yaw_offset) * float(p.gap_distance) - up(fall);
			peak = from.y + m.gapjump_launch * m.gapjump_launch / (2.0 * kGravity);
			break;
		case Manoeuvre::Drop:
			to = from + ahead * float(m.gap_probe_ahead) - up(fall);
			peak = from.y;
			break;
		case Manoeuvre::Hold: climbing::take(pawn, pawn.grounded ? p.first : pawn.hold_seen); return;
		case Manoeuvre::Leap:
		case Manoeuvre::None: break;
	}
	pawn.way_to = to;
	pawn.peak_y = peak == kInf ? double(to.y) : peak;
}

PawnState state_for(Manoeuvre what) {
	switch (what) {
		case Manoeuvre::GapJump:
		case Manoeuvre::Drop: return PawnState::Drop;
		case Manoeuvre::Vault:
		case Manoeuvre::Mantle: return PawnState::Vault;
		default: return PawnState::Climb;
	}
}

PawnState arrive(Pawn& pawn) {
	pawn.position = pawn.way_to;
	pawn.velocity = {};
	pawn.grip_before = {};
	return PawnState::Idle;
}

PawnState vault(Pawn& pawn, const Tuning& t) {
	const bool low = pawn.manoeuvre == Manoeuvre::Vault;
	const int ticks = step_ticks(low ? t.movement.vault_duration : t.movement.mantle_duration, t);
	if (ticks <= 0 || pawn.state_timer >= ticks) return arrive(pawn);
	const double part = double(pawn.state_timer) / ticks;
	if (!low) {
		pawn.position = up_then_over(pawn.way_from, pawn.way_to, part);
		return PawnState::Vault;
	}
	const Vec3 line = between(pawn.way_from, pawn.way_to, part);
	const double rise = std::max(pawn.peak_y - std::max(pawn.way_from.y, pawn.way_to.y), 0.0);
	pawn.position = {line.x, float(line.y + rise * std::sin(part * kPi)), line.z};
	return PawnState::Vault;
}

PawnState climb(Pawn& pawn, const Command& c, const Tuning& t) {
	if (pawn.manoeuvre == Manoeuvre::Leap || pawn.manoeuvre == Manoeuvre::Hold) return climbing::step(pawn, c, t);
	if (c.wants_movement() && c.ahead / std::sqrt(c.right * c.right + c.ahead * c.ahead) < -0.5) {
		// Letting go: straight down from wherever the hands had come to.
		const float ground = std::min(pawn.way_from.y, pawn.position.y);
		pawn.manoeuvre = Manoeuvre::Drop;
		pawn.way_from = pawn.position;
		pawn.peak_y = pawn.position.y;
		pawn.way_to = {pawn.position.x, ground, pawn.position.z};
		return PawnState::Drop;
	}
	const double rise = std::abs(double(pawn.way_to.y) - pawn.way_from.y);
	const int ticks = at_least_one(rise / std::max(double(t.movement.climb), 0.001), t);
	if (pawn.state_timer >= ticks) return arrive(pawn);
	pawn.position = up_then_over(pawn.way_from, pawn.way_to, double(pawn.state_timer) / ticks);
	return PawnState::Climb;
}

/// Kept down for longer than a press waits, the button means hands that are out.
bool hands_out(const Pawn& pawn, const Tuning& t) { return pawn.traverse_held > step_ticks(t.movement.traverse_input_buffer, t); }

/// A press takes whatever goes by. Hands kept out do too, but not on the way across a gap, whose
/// far side they would catch at instead of landing on it.
bool catches(const Pawn& pawn, const Tuning& t) {
	if (pawn.hold_magnet <= 0) return false;
	if (pawn.traverse_buffer > 0) return true;
	const Grip& last = pawn.grip_before;
	const bool another = !last.found || last.at.distance_to(pawn.hold_seen.at) > kFarFromTheLast;
	return hands_out(pawn, t) && another && pawn.manoeuvre != Manoeuvre::GapJump;
}

PawnState drop(Pawn& pawn, const Tuning& t) {
	const int flight = flight_ticks(pawn, t);
	if (pawn.state_timer < flight && catches(pawn, t)) {
		pawn.traverse_buffer = 0;
		climbing::take(pawn, pawn.hold_seen);
		return PawnState::Climb;
	}
	if (pawn.state_timer < flight) {
		const double part = double(pawn.state_timer) / flight;
		const double rise = std::max(pawn.peak_y - pawn.way_from.y, 0.0);
		if (pawn.manoeuvre == Manoeuvre::Leap) {
			pawn.position = leaps::body(pawn, t);
		} else if (rise <= 0.0) {
			pawn.position = out_and_down(pawn.way_from, pawn.way_to, part);
		} else {
			const Vec3 line = between(pawn.way_from, pawn.way_to, part);
			pawn.position = {line.x, float(line.y + rise * std::sin(part * kPi)), line.z};
		}
		return PawnState::Drop;
	}
	pawn.position = pawn.way_to;
	pawn.grounded = true;
	const double fall = std::max(double(pawn.way_from.y) - pawn.way_to.y, 0.0);
	const int stagger = fall > t.movement.traverse_drop_safe_height ? step_ticks(t.movement.drop_stagger, t) : 0;
	return pawn.state_timer >= flight + stagger ? arrive(pawn) : PawnState::Drop;
}

/// Whether hands close on a hold without a press of their own: at the end of a jump towards the
/// wall, and while the button is kept down.
bool springs_to_a_hold(const Pawn& pawn, const Command& c, const Tuning& t) {
	const bool there = pawn.grounded ? pawn.probe.first.found : pawn.hold_magnet > 0;
	if (!pawn.probe.by_holds || !there) return false;
	if (!pawn.grounded && hands_out(pawn, t)) return true;
	const Grip& hold = pawn.grounded ? pawn.probe.first : pawn.hold_seen;
	const Vec3 way = camera_arm::right(c.look_yaw) * float(c.right) + camera_arm::forward(c.look_yaw) * float(c.ahead);
	if (way.normalized().dot(hold.out) > -0.7f) return false;
	const bool runs = pawn.state == PawnState::Run || pawn.state == PawnState::Sprint;
	return pawn.grounded ? runs && hands_out(pawn, t) : pawn.hopped;
}

}  // namespace

Manoeuvre classify(const Pawn& pawn, const MovementTuning& m) {
	const Probe& p = pawn.probe;
	if (!p.valid) return Manoeuvre::None;
	if (!pawn.grounded && pawn.ledge_magnet > 0) return Manoeuvre::LedgeGrab;
	if (!pawn.grounded && pawn.hold_magnet > 0) return Manoeuvre::Hold;
	if (p.at_edge()) return over_the_edge(p, m);
	if (p.waist_hit) {
		const Manoeuvre over = over_the_top(p, m);
		if (over != Manoeuvre::None) return over;
	}
	if (p.by_holds) return pawn.grounded && p.first.found ? Manoeuvre::Hold : Manoeuvre::None;
	const bool climbs = p.chest_hit && p.climbable && p.surface_height <= m.traverse_climb_max_height;
	return climbs ? Manoeuvre::Climb : Manoeuvre::None;
}

void tick(Pawn& pawn, const Command& command, const Tuning& t) {
	const bool pressed = command.has(buttons::kTraverse) && (pawn.held_buttons & buttons::kTraverse) == 0;
	pawn.held_buttons = command.buttons;
	pawn.traverse_held = command.has(buttons::kTraverse) ? pawn.traverse_held + 1 : 0;
	pawn.hopped = pawn.hopped && !pawn.grounded;
	pawn.traverse_buffer = pressed ? step_ticks(t.movement.traverse_input_buffer, t) : std::max(pawn.traverse_buffer - 1, 0);
	pawn.hold_magnet = std::max(pawn.hold_magnet - 1, 0);
	if (!pawn.grounded && pawn.probe.first.found) {
		pawn.hold_magnet = step_ticks(t.movement.traverse_magnet_window, t);
		pawn.hold_seen = pawn.probe.first;
	}
	pawn.ledge_magnet = std::max(pawn.ledge_magnet - 1, 0);
	if (pawn.probe.ledge_within(t.movement.traverse_magnet_radius)) {
		const Probe& p = pawn.probe;
		const Vec3 aside = camera_arm::right(pawn.yaw) * float(p.ledge_lateral);
		const double reach = p.distance > 0.0 ? p.distance : double(t.movement.probe_length);
		pawn.ledge_magnet = step_ticks(t.movement.traverse_magnet_window, t);
		pawn.ledge_at = pawn.position + aside + camera_arm::forward(pawn.yaw) * float(reach) + up(p.ledge_height);
	}
}

PawnState resolve(Pawn& pawn, const Command& command, const Tuning& t) {
	if (pawn.traverse_buffer <= 0) {
		if (!springs_to_a_hold(pawn, command, t)) return pawn.state;
		plan(pawn, Manoeuvre::Hold, t.movement);
		return PawnState::Climb;
	}
	pawn.traverse_buffer = 0;
	const Manoeuvre what = classify(pawn, t.movement);
	if (what != Manoeuvre::None) {
		plan(pawn, what, t.movement);
		return state_for(what);
	}
	if (pawn.grounded) {
		const bool committed = pawn.state == PawnState::Run || pawn.state == PawnState::Sprint;
		pawn.velocity.y = float(committed ? t.movement.hop_committed : t.movement.hop_standing);
		pawn.hopped = true;
	}
	return pawn.state;
}

PawnState follow(Pawn& pawn, const Command& command, const Tuning& t) {
	switch (pawn.state) {
		case PawnState::Vault: return vault(pawn, t);
		case PawnState::Climb: return climb(pawn, command, t);
		case PawnState::Drop: return drop(pawn, t);
		default: return pawn.state;
	}
}

int flight_ticks(const Pawn& pawn, const Tuning& t) {
	if (pawn.manoeuvre == Manoeuvre::Leap) return leaps::flight_ticks(pawn, t);
	const double fall = std::max(double(pawn.way_from.y) - pawn.way_to.y, 0.0);
	const bool leaps = pawn.manoeuvre == Manoeuvre::GapJump;
	return at_least_one(leaps ? 2.0 * t.movement.gapjump_launch / kGravity : std::sqrt(2.0 * fall / kGravity), t);
}

bool drives_position(PawnState state) {
	return state == PawnState::Vault || state == PawnState::Climb || state == PawnState::Drop;
}

}  // namespace sv::traversal

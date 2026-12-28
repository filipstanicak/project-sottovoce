#include "sv/traversal.h"

#include <algorithm>

#include "sv/camera_arm.h"
#include "sv/ticks.h"

namespace sv::traversal {
namespace {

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

/// Both hands to this hold, and the body after them.
void take(Pawn& pawn, const Grip& grip) {
	pawn.manoeuvre = Manoeuvre::Hold;
	pawn.grip_before = pawn.grip;
	pawn.grip = grip;
	pawn.right_leads = !pawn.right_leads;
	pawn.way_from = pawn.position;
	pawn.way_to = holds::body_at(grip);
	// A low one is taken standing.
	if (pawn.grounded) pawn.way_to.y = std::max(pawn.way_to.y, pawn.position.y);
	pawn.peak_y = pawn.way_to.y;
	pawn.state_timer = 0;
	pawn.grounded = false;
	pawn.hold_magnet = 0;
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
		case Manoeuvre::Hold: take(pawn, pawn.grounded ? p.first : pawn.hold_seen); return;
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
	pawn.way_to = pawn.position - up(below);
	pawn.grip = {};
	pawn.traverse_buffer = 0;
	return PawnState::Drop;
}

/// Hanging, and asked where to next. Without an answer it goes on hanging.
PawnState hand_over(Pawn& pawn, const Command& c, const MovementTuning& m) {
	const Probe& p = pawn.probe;
	if (!c.wants_movement() || !p.by_holds) return PawnState::Climb;
	if (c.ahead < -0.5 && pawn.traverse_buffer > 0) return let_go(pawn, m);
	// Aside is as the player sees it, who may be looking out from the wall.
	const double facing = std::atan2(-double(pawn.grip.out.x), -double(pawn.grip.out.z));
	const bool turned = camera_arm::right(c.look_yaw).dot(camera_arm::right(facing)) < 0.0f;
	const double right = turned ? -c.right : c.right;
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
	const double way = pawn.way_from.distance_to(pawn.way_to);
	const int ticks = at_least_one(way / std::max(double(t.movement.climb), 0.001), t);
	if (pawn.state_timer < ticks) {
		// A pull and a catch, not a lift: half of the way is eased.
		const double part = double(pawn.state_timer) / ticks;
		const double eased = part * part * (3.0 - 2.0 * part);
		pawn.position = between(pawn.way_from, pawn.way_to, (part + eased) * 0.5);
		return PawnState::Climb;
	}
	pawn.position = pawn.way_to;
	pawn.grip_before = pawn.grip;
	return hand_over(pawn, c, t.movement);
}

PawnState climb(Pawn& pawn, const Command& c, const Tuning& t) {
	if (pawn.manoeuvre == Manoeuvre::Hold) return hold_to_hold(pawn, c, t);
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

PawnState drop(Pawn& pawn, const Tuning& t) {
	const int flight = flight_ticks(pawn, t);
	if (pawn.state_timer < flight && pawn.traverse_buffer > 0 && pawn.hold_magnet > 0) {
		pawn.traverse_buffer = 0;
		take(pawn, pawn.hold_seen);
		return PawnState::Climb;
	}
	if (pawn.state_timer < flight) {
		const double part = double(pawn.state_timer) / flight;
		const double rise = std::max(pawn.peak_y - pawn.way_from.y, 0.0);
		if (rise <= 0.0) {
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

PawnState resolve(Pawn& pawn, const Tuning& t) {
	if (pawn.traverse_buffer <= 0) return pawn.state;
	pawn.traverse_buffer = 0;
	const Manoeuvre what = classify(pawn, t.movement);
	if (what != Manoeuvre::None) {
		plan(pawn, what, t.movement);
		return state_for(what);
	}
	if (pawn.grounded) {
		const bool committed = pawn.state == PawnState::Run || pawn.state == PawnState::Sprint;
		pawn.velocity.y = float(committed ? t.movement.hop_committed : t.movement.hop_standing);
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
	const double fall = std::max(double(pawn.way_from.y) - pawn.way_to.y, 0.0);
	const bool leaps = pawn.manoeuvre == Manoeuvre::GapJump;
	return at_least_one(leaps ? 2.0 * t.movement.gapjump_launch / kGravity : std::sqrt(2.0 * fall / kGravity), t);
}

bool drives_position(PawnState state) {
	return state == PawnState::Vault || state == PawnState::Climb || state == PawnState::Drop;
}

}  // namespace sv::traversal

#include "sv/figure.h"

#include <algorithm>
#include <cmath>

#include "sv/ticks.h"
#include "sv/traversal.h"

namespace sv::figure {
namespace {

double flat(Vec3 a, Vec3 b) { return std::hypot(double(b.x) - a.x, double(b.z) - a.z); }

Acting up_the_wall(const Pawn& p) {
	const double left = double(p.way_to.y) - p.position.y;
	if (left > kLastPull) {
		// Counted from the top, so that the last pull-up starts from the pose the climb ends in.
		const double rounds = (kLastPull - left) / kReach;
		return {Act::Climb, rounds - std::floor(rounds)};
	}
	const double over = flat(p.way_from, p.way_to);
	const double into = over > 0.01 ? flat(p.way_from, p.position) / over : 1.0;
	const double part = left > 0.001 ? kPullShare * (1.0 - left / kLastPull) : kPullShare + (1.0 - kPullShare) * into;
	return {Act::TopOut, std::clamp(part, 0.0, 1.0)};
}

Acting down(const Pawn& p, const Tuning& t) {
	const int flight = traversal::flight_ticks(p, t);
	if (p.state_timer >= flight) {
		const double rest = std::max(step_ticks(t.movement.drop_stagger, t), 1);
		return {Act::Land, std::min((p.state_timer - flight) / rest, 1.0)};
	}
	const double part = double(p.state_timer) / flight;
	return {Act::Air, p.manoeuvre == Manoeuvre::GapJump ? part : 0.5 + 0.5 * part};
}

Acting in_the_air(const Pawn& p, const Tuning& t) {
	const double rise = p.velocity.y / std::max(double(t.movement.hop_standing), 0.001);
	return {Act::Air, std::clamp(0.5 - 0.5 * rise, 0.0, 1.0)};
}

}  // namespace

Acting acting(const Pawn& p, const Tuning& t) {
	Acting now;
	if (p.state == PawnState::Vault && p.manoeuvre == Manoeuvre::Vault) {
		const int ticks = std::max(step_ticks(t.movement.vault_duration, t), 1);
		now = {Act::Vault, std::min(double(p.state_timer) / ticks, 1.0)};
	} else if (p.state == PawnState::Vault || p.state == PawnState::Climb) {
		now = up_the_wall(p);
	} else if (p.state == PawnState::Drop) {
		now = down(p, t);
	} else if (!p.grounded) {
		now = in_the_air(p, t);
	}
	const bool on_its_way = traversal::drives_position(p.state) && flat(p.way_from, p.way_to) > 0.05;
	now.yaw = on_its_way ? std::atan2(double(p.way_to.x) - p.way_from.x, double(p.way_to.z) - p.way_from.z) : p.yaw;
	return now;
}

}  // namespace sv::figure

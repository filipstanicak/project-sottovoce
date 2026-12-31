// Of a Round: whom one has picked out (ADR-0025, ADR-0034). A lock is the player's own choice and
// says nothing of who that is: the contract, a hunter and somebody who sells fish all take it alike.
#include <algorithm>
#include <cmath>

#include "sv/compass_math.h"
#include "sv/round.h"
#include "sv/ticks.h"

namespace sv {
namespace {

constexpr float kChest = 1.25f;

}  // namespace

const Figure* Round::somebody(int id) const {
	if (id == kNobody) return nullptr;
	if (id < kFirstCivilian) return &player(id).body;
	for (const Figure& one : crowd_.people()) if (one.id == id) return &one;
	return nullptr;
}

/// A quick press takes whoever runs before whoever walks, and then whoever is least beside the way one
/// looks. Aimed, it takes whoever is nearest the cross in the middle of the screen, and from further off.
int Round::in_view_of(int id, const Local& you, bool aimed) const {
	const Player& p = player(id);
	const double range = aimed ? tuning_.contract.pursuit_sight_range : tuning_.compass.lock_range;
	const double half = deg_to_rad(tuning_.compass.lock_cone) * 0.5;
	const double hurries = (tuning_.movement.stroll + tuning_.movement.run) * 0.5;
	int best = kNobody;
	double least = 1e9;
	const auto weigh = [&](const Figure& one) {
		if (one.id == id || one.doing == Doing::Dies || one.doing == Doing::Away) return;
		const double far = compass::distance_to(p.body.at, one.at);
		if (far > range) return;
		double beside = 0.0;
		if (aimed) {
			const Vec3 way = (one.at + Vec3{0.0f, kChest, 0.0f} - you.eye).normalized();
			beside = std::acos(clamp(double(way.dot(you.gaze.normalized())), -1.0, 1.0));
			if (beside > half) return;
		} else {
			const double off = std::abs(compass::angle_between(p.look, compass::bearing_to(p.body.at, one.at)));
			if (off > half) return;
			beside = far * std::sin(off) + (one.pace > hurries ? 0.0 : range);
		}
		if (beside >= least || !sees(p.body.at, one.at)) return;
		least = beside;
		best = one.id;
	};
	for (const Player& other : players_) weigh(other.body);
	for (const Figure& one : crowd_.people()) weigh(one);
	return best;
}

void Round::press_lock(int who, const Local& you) {
	Player& p = at(who);
	if (!living(who)) return;
	if (you.lock == Lock::Quick && p.locked != kNobody) {
		p.locked = kNobody;
		return;
	}
	const int found = in_view_of(who, you, you.lock == Lock::Aimed);
	if (found == kNobody) return;
	p.locked = found;
	p.locked_seen = clock_;
}

/// It holds while they can be seen, wherever one looks; somebody who passes in between does not break it.
void Round::keep_lock(Player& p) {
	if (p.locked == kNobody) return;
	const Figure* const one = somebody(p.locked);
	const bool there = living(p.body.id) && one != nullptr && one->doing != Doing::Dies && one->doing != Doing::Away;
	if (there && sees(p.body.at, one->at)) p.locked_seen = clock_;
	if (!there || clock_ - p.locked_seen > net_ticks(tuning_.scoring.focus_break_grace, tuning_)) p.locked = kNobody;
}

/// Whoever has locked onto somebody strikes them or nobody.
int Round::strikes_at(int id, bool leaping) const {
	const int locked = player(id).locked;
	if (locked == kNobody) return in_reach_of(id, leaping);
	return can_reach(id, *somebody(locked), leaping) ? locked : kNobody;
}

}  // namespace sv

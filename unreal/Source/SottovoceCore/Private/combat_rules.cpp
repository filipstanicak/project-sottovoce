#include "sv/combat_rules.h"

#include "sv/compass_math.h"

namespace sv {
namespace {

bool inside(Vec3 from, double yaw, Vec3 at, double cone_degrees) {
	const double off = compass::angle_between(yaw, compass::bearing_to(from, at));
	return std::abs(off) <= deg_to_rad(cone_degrees) * 0.5;
}

/// THE NEAREST, NOT THE FIRST: the order of `others` is join order, and must decide nothing.
template <class Reachable>
int nearest(const RewoundWorld& world, Vec3 here, const std::vector<int>& others, Reachable reachable) {
	int best = kNobody;
	double best_distance = kInf;
	for (const int peer : others) {
		const auto* figure = world.find(peer);
		if (figure == nullptr || !reachable(figure->at)) continue;
		const double distance = compass::distance_to(here, figure->at);
		if (distance < best_distance) {
			best_distance = distance;
			best = peer;
		}
	}
	return best;
}

Vec3 closest_on_segment(Vec3 a, Vec3 b, Vec3 p) {
	const Vec3 span = b - a;
	const double length2 = span.dot(span);
	if (length2 <= 0.000001) return a;
	return a + span * static_cast<float>(clamp((p - a).dot(span) / length2, 0.0, 1.0));
}

}  // namespace

const RewoundWorld::Figure* RewoundWorld::find(int id) const {
	for (const Figure& figure : figures) {
		if (figure.id == id) return &figure;
	}
	return nullptr;
}

namespace kill {

double reach(const CombatTuning& t) { return t.kill_range + t.kill_validation_grace; }

bool within_cone(Vec3 from, double yaw, Vec3 at, const CombatTuning& t) {
	return inside(from, yaw, at, t.kill_facing_cone);
}

bool in_reach(Vec3 from, Vec3 at, const CombatTuning& t) { return from.distance_to(at) <= reach(t); }

Ruling resolve(const RewoundWorld& world, int killer, int contract, const std::vector<int>& others,
	const CombatTuning& t, const ClearLine& sees) {
	const auto* me = world.find(killer);
	if (me == nullptr) return {Verdict::Busy, kNobody};
	const auto open = [&](Vec3 at) { return !sees || sees(me->at, at); };
	const int target = nearest(world, me->at, others, [&](Vec3 at) {
		return in_reach(me->at, at, t) && within_cone(me->at, me->yaw, at, t) && open(at);
	});
	if (target != kNobody) {
		if (contract == kNobody) return {Verdict::NoContract, target};
		return {target == contract ? Verdict::Allowed : Verdict::WrongTarget, target};
	}
	// Nobody at all: say why the contract was not, because it is all the presser learns.
	if (contract == kNobody) return {Verdict::NoContract, kNobody};
	const auto* prey = world.find(contract);
	if (prey == nullptr) return {Verdict::NoTarget, kNobody};
	if (!in_reach(me->at, prey->at, t)) return {Verdict::OutOfRange, kNobody};
	if (!within_cone(me->at, me->yaw, prey->at, t)) return {Verdict::OutOfCone, kNobody};
	if (!open(prey->at)) return {Verdict::OutOfSight, kNobody};
	return {Verdict::NoTarget, kNobody};
}

Ruling resolve_swept(const RewoundWorld& world, int killer, Vec3 from, int contract,
	const CombatTuning& t, const ClearLine& sees) {
	const auto* me = world.find(killer);
	if (me == nullptr) return {Verdict::Busy, kNobody};
	if (contract == kNobody) return {Verdict::NoContract, kNobody};
	const auto* prey = world.find(contract);
	if (prey == nullptr) return {Verdict::NoTarget, contract};
	if (compass::distance_to(closest_on_segment(from, me->at, prey->at), prey->at) > reach(t)) {
		return {Verdict::OutOfRange, contract};
	}
	if (sees && !sees(me->at, prey->at)) return {Verdict::OutOfSight, contract};
	return {Verdict::Allowed, contract};
}

bool costs_suspicion(Verdict v) {
	switch (v) {
		case Verdict::NoContract:
		case Verdict::WrongTarget:
		case Verdict::NoTarget:
		case Verdict::OutOfRange:
		case Verdict::OutOfCone:
		case Verdict::OutOfSight:
			return true;
		default:
			return false;
	}
}

}  // namespace kill

namespace stun {

double reach(const CombatTuning& t) { return t.stun_range + t.kill_validation_grace; }

bool within_cone(Vec3 from, double yaw, Vec3 at, const CombatTuning& t) {
	return inside(from, yaw, at, t.stun_facing_cone);
}

Ruling resolve(const RewoundWorld& world, int stunner, int pursuer, const std::vector<int>& others,
	const CombatTuning& t) {
	const auto* me = world.find(stunner);
	if (me == nullptr) return {Verdict::Busy, kNobody};
	const auto reachable = [&](Vec3 at) { return me->at.distance_to(at) <= reach(t); };
	const int target = nearest(world, me->at, others, [&](Vec3 at) {
		return reachable(at) && within_cone(me->at, me->yaw, at, t);
	});
	if (target != kNobody) {
		if (pursuer == kNobody) return {Verdict::NoPursuer, target};
		return {target == pursuer ? Verdict::Allowed : Verdict::WrongTarget, target};
	}
	if (pursuer == kNobody) return {Verdict::NoPursuer, kNobody};
	const auto* hunter = world.find(pursuer);
	if (hunter == nullptr) return {Verdict::NoTarget, kNobody};
	if (!reachable(hunter->at)) return {Verdict::OutOfRange, kNobody};
	if (!within_cone(me->at, me->yaw, hunter->at, t)) return {Verdict::OutOfCone, kNobody};
	return {Verdict::NoTarget, kNobody};
}

bool costs_the_stunner(Verdict v) {
	switch (v) {
		case Verdict::NoPursuer:
		case Verdict::TooCalm:
		case Verdict::WrongTarget:
		case Verdict::NoTarget:
		case Verdict::OutOfRange:
		case Verdict::OutOfCone:
			return true;
		default:
			return false;
	}
}

}  // namespace stun
}  // namespace sv

#include "bots.h"

#include <cmath>

#include "sv/compass_math.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// Seconds. A thought five times a second is quicker than a hand, and slow enough to be surprised.
constexpr double kThinks = 0.2;
constexpr double kStaysLeast = 9.0;
constexpr double kStaysMost = 24.0;
/// Metres to a company that is worth walking to, and how near one steps up to it.
constexpr float kWorthTheWay = 45.0f;
constexpr float kAlreadyThere = 4.0f;
/// Whoever is behind their company steps out this much for every metre.
constexpr double kStepsOut = 1.4;
constexpr double kLosesThem = 1.2;
/// Between two looks a company has not gone further than this.
constexpr float kTheSame = 3.5f;
constexpr double kLooksAgain = 1.0;
constexpr double kLastMinutes = 0.5;
/// How often a free seat within so many metres tempts somebody, of every time they think.
constexpr double kWouldSit = 0.03;
constexpr float kNearABench = 14.0f;

}  // namespace

int StandIn::ticks(double seconds) const { return net_ticks(seconds, round_.tuning_); }

/// With the end in sight nobody waits as long.
double StandIn::patience() const { return mind_.is.patience * (round_.phase_ == Phase::Final ? kLastMinutes : 1.0); }

double StandIn::off(const Figure& one) const {
	return std::abs(compass::angle_between(me_.body.yaw, compass::bearing_to(me_.body.at, one.at)));
}

bool StandIn::sees(const Figure& one) const {
	return compass::distance_to(me_.body.at, one.at) <= round_.tuning_.contract.pursuit_sight_range && round_.sees(me_.body.at, one.at);
}

/// What the Compass glows for, if it is the contract.
bool StandIn::in_view(const Figure& one) const {
	return off(one) <= deg_to_rad(round_.tuning_.contract.pursuit_sight_cone) * 0.5 && sees(one);
}

/// False when there is no way there.
bool StandIn::go(Vec3 to, double pace, const Shun* shun) {
	mind_.wants = pace;
	mind_.guest = {};
	mind_.seat = -1;
	std::vector<Vec3> way = round_.streets_.way(me_.body.at, to, shun);
	const bool any = !way.empty();
	mind_.feet.go(std::move(way));
	return any;
}

void StandIn::step(double dt) {
	Figure& body = me_.body;
	if (body.doing == Doing::Moves) {
		if ((round_.clock_ + body.id) % ticks(kThinks) == 0) think();
		const Vec3 before = body.at;
		if (body.doing == Doing::Moves) walk(dt);
		// A bench stands where the streets have no room to walk.
		if (body.sitting == Sitting::None) body.at = round_.streets_.step(before, body.at);
	} else {
		mind_.guest = {};
	}
	me_.heat.speed = body.pace;
	const MovementTuning& m = round_.tuning_.movement;
	me_.heat.gait = body.pace > (m.run + m.sprint) * 0.5 ? suspicion::Gait::Sprint
		: body.pace > (m.stroll + m.run) * 0.5 ? suspicion::Gait::Run : suspicion::Gait::Calm;
}

void StandIn::walk(double dt) {
	const MovementTuning& m = round_.tuning_.movement;
	if (me_.body.sitting == Sitting::Goes) {
		return carry(me_.body, round_.crowd_.benches().seats()[std::size_t(me_.body.seat)].at, round_.tuning_.crowd.npc_speed_stroll, dt, m);
	}
	if (me_.body.sitting != Sitting::None) return;
	if (!round_.crowd_.keeps(mind_.guest, round_.age_)) mind_.guest = {};
	if (!mind_.guest.any()) return mind_.feet.step(me_.body, mind_.wants, dt, m);
	const std::optional<Slot> slot = round_.crowd_.slot_of(mind_.guest);
	// They have stopped to talk: one stands with them.
	if (!slot) return carry(me_.body, me_.body.at, 0.0, dt, m);
	const double behind = (slot->at - me_.body.at).length();
	if (behind > kLosesThem && !round_.streets_.straight(me_.body.at, slot->at)) {
		mind_.guest = {};
		return;
	}
	carry(me_.body, slot->at, std::min(double(slot->velocity.length()) + behind * kStepsOut, m.stroll), dt, m);
}

void StandIn::think() {
	watch();
	if (fears()) return;
	if (round_.living(me_.contract)) hunt();
	else stroll();
}

/// Takes a place in the company one stands among. With `towards` only if it walks that way.
bool StandIn::walks_along(const Vec3* towards) {
	const auto leads_there = [&](const Guest& guest) {
		const std::optional<Slot> slot = round_.crowd_.slot_of(guest);
		if (towards == nullptr) return true;
		if (!slot || slot->velocity.length() < 0.5f) return false;
		const Vec3 way = {towards->x - me_.body.at.x, 0.0f, towards->z - me_.body.at.z};
		return way.normalized().dot(slot->velocity.normalized()) > 0.6f;
	};
	if (mind_.guest.any() && leads_there(mind_.guest)) return true;
	const Guest found = round_.crowd_.welcome(me_.body.at, round_.age_);
	if (!found.any() || !leads_there(found)) {
		if (towards != nullptr) mind_.guest = {};
		return false;
	}
	mind_.guest = found;
	return true;
}

/// On to a company within `most` metres and into it. It walks on meanwhile, so one keeps an eye on it
/// and steps out a little. False when there is none.
bool StandIn::seeks_company(float most) {
	const int now = round_.clock_;
	if (now < mind_.plans) return true;
	const Vec3 here = me_.body.at;
	const Net* best = nullptr;
	float least = most;
	const std::vector<Net> nets = round_.crowd_.nets();
	for (const Net& net : nets) {
		const bool same = mind_.joins && net.at.distance_to(mind_.company) < kTheSame;
		const float far = same ? 0.0f : net.at.distance_to(here) + float(round_.rng_.range(0, 8));
		if (far >= least || (!mind_.joins && net.at.distance_to(here) < kAlreadyThere)) continue;
		least = far;
		best = &net;
	}
	mind_.joins = best != nullptr;
	if (best == nullptr) return false;
	mind_.company = best->at;
	mind_.plans = now + ticks(kLooksAgain);
	go(best->at, best->at.distance_to(here) > kAlreadyThere ? round_.tuning_.movement.stroll : round_.tuning_.crowd.npc_speed_stroll);
	return true;
}

/// Nobody to hunt and nobody to fear: from company to company, as the street does.
void StandIn::stroll() {
	const int now = round_.clock_;
	if (rests()) return;
	if (!round_.crowd_.benches().seats().empty() && chance(kWouldSit) && makes_for_a_bench(kNearABench)) return;
	if (mind_.guest.any() && now < mind_.leaves) return;
	if (!mind_.guest.any() && now >= mind_.leaves && me_.heat.blending && walks_along(nullptr)) {
		mind_.joins = false;
		mind_.leaves = now + round_.rng_.range(ticks(kStaysLeast), ticks(kStaysMost));
		return;
	}
	mind_.guest = {};
	if (seeks_company(kWorthTheWay) || !mind_.feet.there()) return;
	go(round_.streets_.somewhere(round_.rng_), round_.tuning_.crowd.npc_speed_stroll);
}

}  // namespace sv

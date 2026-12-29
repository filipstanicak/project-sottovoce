#include "bots.h"

#include <cmath>

#include "sv/compass_math.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// Seconds between two looks at the Compass, seconds it hesitates before a blow, and the like.
constexpr double kLooksAgain = 1.6;
constexpr double kHesitates = 0.9;
constexpr double kSeesThrough = 7.0;
constexpr double kTurnsRound = 0.8;
constexpr double kRunsFor = 5.0;
constexpr double kHurriesFrom = 34.0;
constexpr double kSlowsAt = 14.0;
constexpr double kCloseEnough = 1.3;
constexpr double kFeelsIt = 0.6;
constexpr int kFeltOutOfAHundred = 30;
constexpr int kFaceOutOfAHundred = 4;

}  // namespace

void StandIn::go(Vec3 to, double pace) {
	me_.wants = pace;
	me_.feet.go(round_.streets_.way(me_.body.at, to));
}

void StandIn::step(double dt) {
	Figure& body = me_.body;
	if (body.doing == Doing::Moves) {
		tricks();
		if (!looks_round() && !escapes()) {
			if (round_.living(me_.contract)) hunt();
			else wander();
		}
		me_.feet.step(body, me_.wants, dt, round_.tuning_.movement);
	}
	me_.heat.speed = body.pace;
	const MovementTuning& m = round_.tuning_.movement;
	me_.heat.gait = body.pace > (m.run + m.sprint) * 0.5 ? suspicion::Gait::Sprint
		: body.pace > (m.stroll + m.run) * 0.5 ? suspicion::Gait::Run : suspicion::Gait::Calm;
}

void StandIn::strike_back(int hunter) {
	me_.body.yaw = compass::bearing_to(me_.body.at, round_.player(hunter).body.at);
	round_.press_stun(me_.body.id);
}

/// Smoke for a hunter who has shown himself close by, another face now and then on the way.
bool StandIn::tricks() {
	const int now = round_.clock_;
	const int hunter = round_.hunter_of(me_.body.id);
	const bool close = me_.warned_until > now && round_.living(hunter)
		&& compass::distance_to(me_.body.at, round_.player(hunter).body.at) < round_.tuning_.cinderfall.radius * 0.7;
	if (close && !me_.dares) round_.press_trick(me_.body.id, Trick::Cinderfall);
	const bool idles = now % net_ticks(kLooksAgain, round_.tuning_) == me_.body.id;
	if (idles && round_.rng_.range(1, 100) <= kFaceOutOfAHundred) round_.press_trick(me_.body.id, Trick::SecondFace);
	return close;
}

/// Even a patient hunter stands beside one in the end. Now and then somebody feels it.
bool StandIn::looks_round() {
	const int hunter = round_.hunter_of(me_.body.id);
	const bool beside = round_.living(hunter) && round_.free(hunter)
		&& compass::distance_to(me_.body.at, round_.player(hunter).body.at) < stun::reach(round_.tuning_.combat) * 0.9;
	if (!beside) {
		me_.beside_since = round_.clock_;
		me_.looks_round = false;
		return false;
	}
	if (me_.looks_round || round_.clock_ - me_.beside_since < net_ticks(kFeelsIt, round_.tuning_)) return false;
	me_.looks_round = true;
	if (round_.rng_.range(1, 100) > kFeltOutOfAHundred) return false;
	strike_back(hunter);
	return true;
}

/// Hunted by somebody careless it turns on them if it dares, and runs if it does not.
bool StandIn::escapes() {
	const int now = round_.clock_;
	const int hunter = round_.hunter_of(me_.body.id);
	if (now < me_.runs_until) return true;
	if (me_.warned_until <= now || !round_.living(hunter)) return false;
	const Vec3 there = round_.player(hunter).body.at;
	const double metres = compass::distance_to(me_.body.at, there);
	const int since = now - (me_.warned_until - net_ticks(round_.tuning_.compass.warn_duration, round_.tuning_));
	if (since < net_ticks(kTurnsRound, round_.tuning_)) return false;
	if (me_.dares && metres < stun::reach(round_.tuning_.combat) * 0.9) {
		strike_back(hunter);
		me_.dares = false;
		return true;
	}
	me_.dares = !me_.dares;
	Vec3 best = me_.body.at;
	for (int i = 0; i < 5; ++i) {
		const Vec3 to = round_.streets_.somewhere(round_.rng_);
		if (to.distance_to(there) > best.distance_to(there)) best = to;
	}
	go(best, round_.tuning_.movement.run);
	me_.runs_until = now + net_ticks(kRunsFor, round_.tuning_);
	return true;
}

void StandIn::hunt() {
	const Tuning& t = round_.tuning_;
	const int now = round_.clock_;
	const Player& prey = round_.player(me_.contract);
	const double metres = compass::distance_to(me_.body.at, prey.body.at);
	const bool near_it = metres < kill::reach(t.combat) * 0.85 && round_.sees(me_.body.at, prey.body.at);
	me_.near_since = near_it ? me_.near_since : now;
	// Somebody hidden among others is not picked out at once.
	const double hesitates = prey.heat.blending ? kSeesThrough : kHesitates;
	if (near_it && now - me_.near_since >= net_ticks(hesitates, t)) {
		me_.body.yaw = compass::bearing_to(me_.body.at, prey.body.at);
		if (round_.free(me_.body.id) && round_.lockouts_.protection_remaining(me_.contract, now) == 0) round_.begin(me_.body.id, me_.contract);
		return;
	}
	if (near_it && metres < kCloseEnough) {
		me_.feet.stop();
		return;
	}
	if (now < me_.thinks) return;
	me_.thinks = now + net_ticks(kLooksAgain, t);
	const bool hurries = metres > kHurriesFrom && me_.dares;
	const double pace = hurries ? t.movement.run : metres > kSlowsAt ? t.movement.stroll : t.movement.blend_walk * 1.15;
	go(prey.body.at, pace);
}

void StandIn::wander() {
	if (!me_.feet.there() || round_.clock_ < me_.thinks) return;
	me_.thinks = round_.clock_ + net_ticks(4.0, round_.tuning_);
	go(round_.streets_.somewhere(round_.rng_), round_.tuning_.movement.blend_walk);
}

}  // namespace sv

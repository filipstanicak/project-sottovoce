// Of a stand-in: the fear. Who comes too close, who is running, and where they are not looking.
#include <algorithm>
#include <cmath>

#include "bots.h"
#include "sv/compass_math.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// Metres within which somebody is noticed at all, and seconds after which they belong there.
constexpr double kNotices = 3.6;
constexpr double kUsedToThem = 6.0;
constexpr double kGrowsUneasy = 0.16;
constexpr double kHadEnough = 1.0;
/// Whoever comes no faster than the street walks is hardly worth a thought.
constexpr double kOneOfTheStreet = 0.4;
/// Somebody comes AT one within this much of straight.
constexpr double kStraightAt = 0.45;
constexpr double kActsOnIt = 0.4;
constexpr double kRunnerIsSeen = 13.0;
/// Seconds.
constexpr double kReactsLeast = 0.35;
constexpr double kReactsMost = 1.1;
constexpr double kFlees = 1.6;
constexpr double kLiesLow = 6.0;
constexpr double kBelievesIt = 4.0;
constexpr float kFarEnough = 28.0f;

}  // namespace

void StandIn::alarm(const Figure& by) {
	mind_.danger = by.at;
	mind_.feared = by.id;
	if (mind_.reacts > round_.clock_ || round_.clock_ < mind_.flees_until) return;
	mind_.reacts = round_.clock_ + ticks(kReactsMost - (kReactsMost - kReactsLeast) * mind_.is.eye);
	mind_.warned = mind_.reacts;
}

/// Everybody close by who could be a player. Whoever has been near for a while belongs there.
void StandIn::watch() {
	const int now = round_.clock_;
	const double runs = (round_.tuning_.movement.stroll + round_.tuning_.movement.run) * 0.5;
	const double street = round_.tuning_.crowd.npc_speed_stroll * 1.1;
	const auto look = [&](const Figure& one) {
		if (one.id == me_.body.id || one.doing != Doing::Moves || one.face >= kPersonas) return;
		const double metres = compass::distance_to(me_.body.at, one.at);
		if (metres > kRunnerIsSeen) return void(mind_.strangers.erase(one.id));
		Mind::Stranger& who = mind_.strangers[one.id];
		const bool closer = who.seen > 0 && metres < who.metres - 0.05;
		const double at_me = std::abs(compass::angle_between(one.yaw, compass::bearing_to(one.at, me_.body.at)));
		who.metres = metres;
		who.seen = now;
		if (metres > kNotices) who.near_since = now;
		const bool behind = off(one) > 1.9;
		if ((behind && !chance(0.25 + 0.4 * mind_.is.eye)) || !round_.sees(me_.body.at, one.at)) return;
		// Nobody of the street runs at anybody.
		if (one.pace > runs && closer && at_me < kStraightAt && chance(0.3 + 0.7 * mind_.is.eye)) alarm(one);
		if (metres > kNotices || now - who.near_since > ticks(kUsedToThem)) who.unease = 0.0;
		else if (closer && at_me < kStraightAt) who.unease += kGrowsUneasy * (0.5 + mind_.is.eye) * (one.pace > street ? 1.0 : kOneOfTheStreet);
		else who.unease = std::max(who.unease - kGrowsUneasy * 0.4, 0.0);
	};
	for (const Player& other : round_.players_) look(other.body);
	for (const Figure& one : round_.crowd_.people()) look(one);
	const int hunter = round_.hunter_of(me_.body.id);
	// The warning says from where (ADR-0013), and is no secret to whoever gets it.
	if (me_.warned_until > now && round_.living(hunter)) alarm(round_.player(hunter).body);
}

/// Aims at whoever it is: a wrong one costs what a wrong one costs.
void StandIn::strike_back(int who) {
	const Figure* const one = round_.somebody(who);
	if (one == nullptr) return;
	me_.body.yaw = compass::bearing_to(me_.body.at, one->at);
	me_.locked = who;
	me_.locked_seen = round_.clock_;
	round_.press_stun(me_.body.id);
	me_.locked = kNobody;
	mind_.strangers.clear();
}

/// Out of their sight, away from them, among others, and not past them.
Vec3 StandIn::refuge() const {
	const Vec3 here = me_.body.at;
	const Vec3 from = mind_.danger;
	Vec3 best = here;
	double most = -1e9;
	const auto weigh = [&](Vec3 there, double worth) {
		const Vec3 way = there - here;
		const float far = way.length();
		if (far < 6.0f || there.distance_to(from) < 9.0f) return;
		const double past_them = double(way.normalized().dot((from - here).normalized()));
		const double value = worth + std::min(there.distance_to(from), kFarEnough) - far * 0.45 - std::max(past_them, 0.0) * 18.0
			+ (round_.sees(from, there) ? 0.0 : 12.0);
		if (value <= most) return;
		most = value;
		best = there;
	};
	for (const Net& net : round_.nets()) weigh(net.at, 10.0);
	for (int i = 0; i < 14; ++i) weigh(round_.streets_.somewhere(round_.rng_), 0.0);
	return best;
}

bool StandIn::told() const { return me_.warned_until > round_.clock_ - ticks(kBelievesIt); }

/// Runs while they can see it and walks once they cannot: whoever still runs then is found again.
bool StandIn::flee(const Figure* feared) {
	const Tuning& t = round_.tuning_;
	const int now = round_.clock_;
	const double metres = compass::distance_to(me_.body.at, mind_.danger);
	const bool seen = feared != nullptr && sees(*feared);
	if (seen) mind_.danger = feared->at;
	// A stranger who has run by, or has stopped, was nobody.
	const bool still = told() || (feared != nullptr && feared->pace > t.movement.stroll * 1.15 && metres < kRunnerIsSeen * 0.5);
	if (seen && still && metres < 20.0) mind_.flees_until = now + ticks(kFlees);
	if (now >= mind_.flees_until) return false;
	if (gets_up()) return true;
	mind_.hides_until = now + ticks(kLiesLow + 6.0 * patience());
	const double pace = metres < 9.0 || mind_.is.nerve < 0.3 ? t.movement.sprint : t.movement.run;
	if (now < mind_.plans && !mind_.feet.there()) {
		mind_.wants = pace;
		return true;
	}
	mind_.plans = now + ticks(kFlees);
	const Shun shun{mind_.danger, 14.0f};
	go(refuge(), pace, &shun);
	return true;
}

/// True while it has something better to do than its contract.
bool StandIn::fears() {
	const Tuning& t = round_.tuning_;
	const int now = round_.clock_;
	const int me = me_.body.id;
	const Figure* they = round_.somebody(mind_.feared);
	if (they != nullptr && they->doing != Doing::Moves) they = nullptr;
	const double metres = compass::distance_to(me_.body.at, mind_.danger);
	for (const auto& [who, one] : mind_.strangers) {
		if (one.unease < kHadEnough || one.metres > stun::reach(t.combat) * 0.85) continue;
		if (now < me_.next_press || !chance(kActsOnIt * (0.4 + mind_.is.nerve))) { mind_.strangers[who].unease = 0.0; break; }
		strike_back(who);
		return true;
	}
	if (now < mind_.flees_until) {
		if (metres < t.cinderfall.radius * 0.7) round_.press_trick(me, Trick::Cinderfall);
		return flee(they);
	}
	if (mind_.warned > 0 && now >= mind_.warned) {
		mind_.warned = 0;
		const bool reaches = they != nullptr && sees(*they) && compass::distance_to(me_.body.at, they->at) < stun::reach(t.combat) * 0.9;
		if (reaches && now >= me_.next_press && chance(told() ? 0.25 + 0.7 * mind_.is.nerve : 0.25 * mind_.is.nerve)) {
			strike_back(mind_.feared);
			return true;
		}
		// Hidden and not yet found: whoever runs now has told them who it is.
		if (me_.heat.blending && metres > 5.0 && chance(patience())) return false;
		mind_.flees_until = now + ticks(kFlees);
		mind_.plans = 0;
		return flee(they);
	}
	if (now >= mind_.hides_until) return false;
	if (mind_.is.patience > 0.4 && chance(0.05)) round_.press_trick(me, Trick::SecondFace);
	mind_.wants = std::min(mind_.wants, t.movement.stroll);
	stroll();
	return true;
}

}  // namespace sv

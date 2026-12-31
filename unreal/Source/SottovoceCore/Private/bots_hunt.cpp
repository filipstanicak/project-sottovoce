// Of a stand-in: the hunt. A bearing with a cone to it, a glow, and a face eight others wear too.
#include <algorithm>
#include <cmath>

#include "bots.h"
#include "sv/compass_math.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// How much one look adds or takes, of what it takes to be sure.
constexpr double kSure = 1.0;
constexpr double kGlowsAndIsThere = 0.10;
constexpr double kGlowsAndIsNot = 0.16;
constexpr double kDoesNotGlow = 0.35;
constexpr double kHurriesLikeNobody = 0.22;
constexpr double kNotOnTheGround = 0.30;
constexpr double kForgets = 0.006;
/// By how much the likeliest is ahead of the next when somebody is sure.
constexpr double kAhead = 0.3;
/// Seconds: how long a glow for nobody is believed, and how long one waits for certainty.
constexpr double kAnotherFace = 3.0;
constexpr double kGuessesAfter = 6.0;
constexpr double kWaitsLonger = 20.0;
constexpr double kHesitates = 0.35;
constexpr double kLooksTwice = 1.1;
constexpr double kPlansAgain = 2.0;
constexpr double kWatchesLeast = 2.5;
constexpr double kWatchesLonger = 5.0;
/// Metres.
constexpr double kHurriesFrom = 34.0;
constexpr double kWalksFrom = 13.0;
/// How often the patient watch a place from a bench.
constexpr double kWouldWaitSitting = 0.3;
constexpr float kSearches = 16.0f;
constexpr double kBeside = 1.2;
constexpr float kShoulderToShoulder = 2.6f;
constexpr double kLostAmong = 0.9;
constexpr float kNextStop = 32.0f;
constexpr float kAside = 13.0f;

}  // namespace

/// The face in the portrait. When the Compass glows and nobody about wears it, it is another one.
bool StandIn::resembles(const Figure& one) const {
	if (one.id == me_.body.id || one.doing == Doing::Dies || one.doing == Doing::Away) return false;
	const bool disguised = mind_.glows_for_nobody > 0 && round_.clock_ - mind_.glows_for_nobody > ticks(kAnotherFace);
	return disguised ? one.face < kPersonas : one.face == round_.dealt_face(me_.contract);
}

/// How plainly one figure can be made out, from 0 to 1: worse from afar, and much worse among others.
/// It is asked of everybody alike, since nobody can see who of them is a player.
double StandIn::plainly(const Figure& one) const {
	int around = 0;
	const auto count = [&](const Figure& other) {
		around += other.id != one.id && other.doing == Doing::Moves && other.at.distance_to(one.at) < kShoulderToShoulder ? 1 : 0;
	};
	for (const Figure& other : round_.crowd_.people()) count(other);
	const double metres = compass::distance_to(me_.body.at, one.at);
	const double near = clamp(1.25 - metres / round_.tuning_.contract.pursuit_sight_range, 0.3, 1.0);
	return near / (1.0 + kLostAmong * std::min(around, 4));
}

/// Looks at everybody in view who wears that face, and weighs them by the glow and by what they do.
void StandIn::compare() {
	const bool glows = me_.sees_contract;
	const double stroll = round_.tuning_.movement.stroll;
	bool anybody = false;
	const auto look = [&](const Figure& one) {
		if (!resembles(one)) return;
		double& like = mind_.resembles[one.id];
		const bool there = in_view(one);
		anybody |= there;
		if (!chance(0.3 + 0.7 * mind_.is.eye)) return;
		const double plain = there ? plainly(one) : 1.0;
		if (glows) like += there ? kGlowsAndIsThere * plain : -kGlowsAndIsNot * 0.5;
		else if (there) like -= kDoesNotGlow * plain;
		if (there && glows && one.pace > stroll * 1.15) like += kHurriesLikeNobody;
		if (there && glows && one.at.y > 1.0f) like += kNotOnTheGround;
		like = clamp(like, -2.0, 2.0);
	};
	for (const Player& other : round_.players_) look(other.body);
	for (const Figure& one : round_.crowd_.people()) look(one);
	for (auto& [who, like] : mind_.resembles) like -= clamp(like, -kForgets, kForgets);
	if (!glows || anybody) mind_.glows_for_nobody = glows && mind_.glows_for_nobody > 0 ? mind_.glows_for_nobody : 0;
	else if (mind_.glows_for_nobody == 0) mind_.glows_for_nobody = round_.clock_;
}

/// Whom one would strike: sure of it, or tired of waiting.
int StandIn::most_like_it() const {
	int best = kNobody;
	double most = 0.05;
	double next = 0.0;
	for (const auto& [who, like] : mind_.resembles) {
		const Figure* const one = round_.somebody(who);
		if (one == nullptr || !resembles(*one) || !sees(*one)) continue;
		if (like > most) {
			next = best == kNobody ? 0.0 : most;
			most = like;
			best = who;
		} else {
			next = std::max(next, like);
		}
	}
	const bool sure = most >= kSure && most - next >= kAhead;
	const bool tired = round_.clock_ - mind_.hunts_since > ticks(kGuessesAfter + kWaitsLonger * patience()) && most > 0.2;
	return sure || tired ? best : kNobody;
}

/// Fast only where the prey is far, and only until the street begins to look: speed is spent anonymity.
double StandIn::pace_for(double metres) {
	const Tuning& t = round_.tuning_;
	const double shows = t.suspicion.tier_noticed;
	const double lets_it = shows * (mind_.is.nerve > 0.8 ? 1.6 : 0.75);
	mind_.hurries = metres > kHurriesFrom && mind_.is.nerve > 0.35 && me_.heat.value < (mind_.hurries ? lets_it : shows * 0.15);
	if (mind_.hurries) return t.movement.run;
	return metres > kWalksFrom + 8.0 * patience() ? t.movement.stroll : t.crowd.npc_speed_stroll;
}

/// Where the Compass points, about as far as its cone lets one guess. Within its full ring it says
/// nothing any more, and one looks into the companies near by.
void StandIn::search() {
	if (rests()) return;
	const Tuning& t = round_.tuning_;
	const Vec3 here = me_.body.at;
	const Vec3 there = round_.player(me_.contract).body.at;
	const double metres = compass::distance_to(here, there);
	const bool points = metres > t.compass.cone_full_radius;
	const double bearing = compass::shown_bearing(here, there, me_.contract, round_.clock_, t);
	const Vec3 way = {float(std::sin(bearing)), 0.0f, float(std::cos(bearing))};
	if (points && !mind_.hurries && patience() > 0.45) {
		const Vec3 on = here + way * 20.0f;
		if (walks_along(&on)) return;
	}
	if (!points && looks_about()) return;
	if (round_.clock_ < mind_.plans && !mind_.feet.there()) return;
	mind_.plans = points ? round_.clock_ + ticks(kPlansAgain) : round_.clock_;
	if (points) {
		mind_.joins = false;
		const double pace = pace_for(metres);
		const Vec3 to = here + way * float(metres * round_.rng_.range(75, 110) / 100.0);
		go(mind_.hurries || patience() < 0.4 ? to : by_way_of_a_company(to), pace);
		return;
	}
	search_near();
}

/// The patient go from company to company, as far as those stand on their way.
Vec3 StandIn::by_way_of_a_company(Vec3 to) const {
	const Vec3 here = me_.body.at;
	const Vec3 way = (to - here).normalized();
	Vec3 best = to;
	float least = kAside;
	for (const Net& net : round_.crowd_.nets()) {
		const Vec3 there = net.at - here;
		const float on = there.dot(way);
		if (on < 4.0f || on > kNextStop || on > to.distance_to(here)) continue;
		const float aside = (there - way * on).length() + on * 0.15f;
		if (aside >= least) continue;
		least = aside;
		best = net.at;
	}
	return best;
}

/// Hidden among others one sees more than one shows. It turns where it stands until it knows the place.
bool StandIn::looks_about() {
	const int now = round_.clock_;
	if (now < mind_.watches_until) {
		me_.body.yaw = turn_to(me_.body.yaw, me_.body.yaw + mind_.turns, 0.22);
		return true;
	}
	if (!me_.heat.blending || mind_.watches_until > now - ticks(kPlansAgain * 2.0) || !chance(0.3 + 0.7 * patience())) return false;
	mind_.feet.stop();
	mind_.guest = {};
	mind_.joins = false;
	mind_.turns = chance(0.5) ? 1.0 : -1.0;
	mind_.watches_until = now + round_.rng_.range(ticks(kWatchesLeast), ticks(kWatchesLeast + kWatchesLonger * patience()));
	return true;
}

/// Another company near by, or a corner of the place.
void StandIn::search_near() {
	if (!round_.crowd_.benches().seats().empty() && chance(kWouldWaitSitting * patience()) && makes_for_a_bench(kSearches)) return;
	if (chance(0.25 + 0.75 * patience()) || mind_.joins) {
		if (seeks_company(kSearches)) return;
	}
	const Vec3 here = me_.body.at;
	Vec3 to = here;
	for (int i = 0; i < 12 && (to.distance_to(here) < 5.0f || to.distance_to(here) > kSearches); ++i) to = round_.streets_.somewhere(round_.rng_);
	if (to.distance_to(here) > kSearches) return;
	mind_.plans = round_.clock_ + ticks(kPlansAgain * 2.0);
	go(to, round_.tuning_.crowd.npc_speed_stroll);
}

/// From behind and no faster than one has to. Whoever runs is run after.
void StandIn::close_in(const Figure& one) {
	if (gets_up()) return;
	const Tuning& t = round_.tuning_;
	const double metres = compass::distance_to(me_.body.at, one.at);
	if (metres < kBeside) {
		mind_.feet.stop();
		mind_.guest = {};
		me_.body.yaw = turn_to(me_.body.yaw, compass::bearing_to(me_.body.at, one.at), 0.5);
		return;
	}
	const bool runs = one.pace > (t.movement.stroll + t.movement.run) * 0.5;
	// Whoever waits for no moment walks up to somebody faster than the street does, and can be seen to.
	const double steps_up = t.crowd.npc_speed_stroll * (patience() > 0.5 && one.pace < 0.3 ? 1.0 : 1.25);
	double pace = metres > 6.0 ? t.movement.stroll : steps_up;
	if (runs) pace = metres > 5.0 && mind_.is.nerve > 0.3 ? t.movement.sprint : t.movement.run;
	else if (metres > 6.0 && (me_.tier != suspicion::Tier::Anonymous || patience() > 0.7)) pace = steps_up;
	go(one.at, pace);
}

void StandIn::strike(const Figure& one) {
	const int me = me_.body.id;
	const int whom = one.id;
	me_.body.yaw = compass::bearing_to(me_.body.at, one.at);
	me_.locked = whom;
	me_.locked_seen = round_.clock_;
	round_.press_kill(me);
	me_.locked = kNobody;
	// Another player's shoulder, or somebody just come back: not again at once.
	if (me_.body.doing == Doing::Moves) mind_.resembles[whom] = -1.0;
}

void StandIn::hunt() {
	const int now = round_.clock_;
	if (mind_.hunts != me_.contract) {
		mind_.hunts = me_.contract;
		mind_.hunts_since = now;
		mind_.resembles.clear();
		mind_.suspect = kNobody;
		mind_.glows_for_nobody = 0;
	}
	compare();
	const int found = most_like_it();
	if (found != mind_.suspect) mind_.beside_since = now;
	mind_.suspect = found;
	if (found == kNobody) return search();
	const Figure one = *round_.somebody(found);
	const bool level = std::abs(one.at.y - me_.body.at.y) < 1.5f;
	const bool near = level && compass::distance_to(me_.body.at, one.at) < kill::reach(round_.tuning_.combat) * 0.8 && sees(one);
	if (!near) mind_.beside_since = now;
	const bool runs = one.pace > round_.tuning_.movement.stroll * 1.15;
	// The patient let the street forget them first, for the sake of the points.
	const bool shows = me_.tier != suspicion::Tier::Anonymous && !runs;
	const double waits = runs ? kHesitates * 0.5 : kHesitates + kLooksTwice * patience() + (shows ? 4.0 * patience() : 0.0);
	if (near && now - mind_.beside_since >= ticks(waits)) return strike(one);
	close_in(one);
}

}  // namespace sv

// The scene a kill is: which one, where the two of them stand in it, and that it is the same
// one for both of them. ADR-0036.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/duel.h"
#include "sv/figure.h"
#include "sv/round.h"
#include "sv/score.h"
#include "sv/ticks.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

using sv::Doing;
using sv::Figure;
using sv::Round;
using sv::Vec3;
using sv::duel::Kind;

bool check(bool good, const char* says) {
	if (!good) std::printf("duel: %s\n", says);
	return good;
}

const sv::Streets& streets() {
	static const sv::Streets all = [] {
		sv::Streets s(sv::vetraio::kSolid, 120);
		s.open_from(sv::vetraio::kSpawns[0]);
		return s;
	}();
	return all;
}

/// Between two bounds, in thousandths.
float between(sv::Rng& rng, float low, float high) { return low + (high - low) * float(rng.range(0, 1000)) * 0.001f; }

double turned(double from, double to) { return std::abs(std::remainder(to - from, sv::kTau)); }

/// Every face has four ways of its own, and none of them is another's.
bool everybody_has_their_own() {
	bool good = true;
	bool seen[sv::duel::kScenes] = {};
	for (int face = 0; face < sv::kPersonas; ++face) {
		for (int i = 0; i < sv::duel::kKinds; ++i) {
			const bool behind = i % 2 == 1;
			const bool runs = i >= 2;
			Figure striker;
			Figure struck;
			striker.at = {10.0f, 0.0f, 10.0f};
			struck.at = {10.0f, 0.0f, 12.0f};
			struck.yaw = behind ? 0.3 : sv::kTau * 0.5 - 0.3;
			const int scene = sv::duel::choose(face, striker, struck, runs, false);
			good &= check(!seen[scene] && scene / sv::duel::kKinds == face, "two of them kill alike");
			good &= check(sv::duel::kind_of(scene) == Kind(i), "a kill from behind is not one from behind");
			good &= check((sv::duel::scene(scene).looks == 0.0) == behind, "whoever is struck from behind turns round for it");
			seen[scene] = true;
		}
		good &= check(sv::duel::choose(face, Figure{}, Figure{}, true, true) == sv::duel::kDown, "one who lies there is struck standing");
	}
	return good;
}

/// Wherever in the streets it happens: they stand as the two clips have them, and nobody falls into a wall.
bool they_stand_as_it_was_made() {
	bool good = true;
	sv::Rng rng(11);
	int gave_way = 0;
	for (int i = 0; i < 3000; ++i) {
		Figure striker;
		Figure struck;
		struck.at = streets().somewhere(rng);
		struck.yaw = between(rng, -3.0f, 3.0f);
		const double from = between(rng, -3.0f, 3.0f);
		striker.at = struck.at + Vec3{float(std::sin(from)), 0.0f, float(std::cos(from))} * between(rng, 0.5f, 2.4f);
		// One in three comes from above, one in three strikes at somebody who stands higher.
		if (i % 3 == 1) striker.at.y += 1.6f;
		if (i % 3 == 2) struck.at.y += 0.8f;
		if (!streets().open(striker.at) || !streets().straight(striker.at, struck.at)) continue;
		const int number = i % sv::duel::kBench;   // Those of a bench are test_benches.cpp's.
		const sv::duel::Scene& is = sv::duel::scene(number);
		sv::duel::place(number, striker, struck, streets());
		const Vec3 way = struck.steps_to - striker.steps_to;
		good &= check(streets().open(striker.steps_to), "somebody strikes out of a wall");
		if (sv::duel::kind_of(number) == Kind::Down) {
			good &= check(struck.steps_to.distance_to(struck.at) < 0.01f && turned(struck.yaw, struck.turns_to) < 0.001, "one who lies there is moved");
		}
		if (striker.steps_to.distance_to(striker.at) < 0.001f) continue;   // Hemmed in, one strikes from where one stands.
		good &= check(std::abs(way.length() - is.apart) < 0.01f, "they do not stand as far apart as it was made");
		good &= check(turned(striker.turns_to, std::atan2(double(way.x), double(way.z))) < 0.02, "the striker looks past them");
		good &= check(turned(striker.turns_to + is.looks, struck.turns_to) < 0.001, "the struck one looks somewhere else");
		good &= check(std::abs(way.y) < 0.001f && struck.steps_to.y <= struck.at.y, "one strikes over the other's head");
		gave_way += std::hypot(struck.steps_to.x - struck.at.x, struck.steps_to.z - struck.at.z) > 0.01f ? 1 : 0;
	}
	return good & check(gave_way > 100, "nobody ever gives way to a wall");
}

/// In a match: both of them are in the same scene, from the first moment to the last, and a child never is.
bool a_match_of(std::uint64_t seed, int (&kinds)[sv::duel::kKinds]) {
	Round round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, 6, 48);
	round.plays_itself = true;
	bool good = true;
	std::vector<Doing> did(6, Doing::Moves);
	for (int i = 0; i < 9000; ++i) {
		round.tick({});
		for (int id = 1; id <= 6; ++id) {
			const Figure& one = round.player(id).body;
			const bool begins = one.doing == Doing::Kills && did[std::size_t(id - 1)] != Doing::Kills;
			did[std::size_t(id - 1)] = one.doing;
			if (!begins) continue;
			if (one.scene != sv::duel::kDown) ++kinds[one.scene % sv::duel::kKinds];
			good &= check(one.scene == sv::duel::kDown || one.scene / sv::duel::kKinds == one.face, "somebody kills in another's way");
			const Figure* dies = nullptr;
			for (int other = 1; other <= 6; ++other) {
				const Figure& prey = round.player(other).body;
				if (prey.doing == Doing::Dies && prey.victim == id && prey.since == one.since) dies = &prey;
			}
			for (const Figure& prey : round.people()) if (prey.doing == Doing::Dies && prey.victim == id && prey.since == one.since) dies = &prey;
			if (!check(dies != nullptr, "somebody strikes and nobody dies")) return false;
			good &= check(dies->scene == one.scene, "the two of them are in two scenes");
			good &= check(dies->face != sv::kFaces - 1, "a child is struck");
			const auto a = sv::figure::acting(one, one.since + 20, kTuning);
			const auto b = sv::figure::acting(*dies, one.since + 20, kTuning);
			good &= check(a.act == sv::figure::Act::Kill && b.act == sv::figure::Act::Die && a.scene == b.scene && a.part == b.part && a.part > 0.0, "one of them is ahead of the other");
		}
	}
	return good;
}

bool a_kill_is_one_scene() {
	int kinds[sv::duel::kKinds] = {};
	bool good = true;
	for (const std::uint64_t seed : {31, 32, 33}) good &= a_match_of(seed, kinds);
	std::printf("duel: %d calm from the front, %d from behind; %d and %d at a run\n", kinds[0], kinds[1], kinds[2], kinds[3]);
	return good & check(kinds[0] > 0 && kinds[1] > 0 && kinds[2] + kinds[3] > 0, "hardly any way of it is ever seen");
}

/// A throw begins and ends where it is told, rises when somebody jumps, and goes through no wall.
bool a_leap_is_a_throw() {
	const Vec3 from = {0.0f, 6.0f, 0.0f};
	const Vec3 to = {0.0f, 0.0f, 4.0f};
	bool good = true;
	for (const bool jumps : {true, false}) {
		const double whole = double(sv::duel::flight_ticks(from, to, jumps, kTuning)) / kTuning.net.server_tick;
		good &= check(sv::duel::flown(from, to, 0.0, whole).distance_to(from) < 0.001f && sv::duel::flown(from, to, whole, whole).distance_to(to) < 0.001f, "a leap ends somewhere else");
		good &= check((sv::duel::flown(from, to, 0.1, whole).y > from.y) == jumps, "one jumps off, or lets go");
		good &= check(whole >= sv::duel::kLands, "a leap is over before the scene has landed");
	}
	good &= check(sv::duel::flight_ticks({0.0f, 0.1f, 0.0f}, to, false, kTuning) == sv::net_ticks(sv::duel::kLands, kTuning), "a low leap is shorter than its scene");
	const sv::Box wall[] = {{"wall", {0.0f, 3.0f, 2.0f}, {4.0f, 12.0f, 0.3f}}};
	return good & check(sv::duel::clear({}, from, to, 1.3) && !sv::duel::clear(wall, from, to, 1.3), "one leaps through a wall");
}

/// The nearest edge of a roof from which somebody at `prey` can be leapt at.
bool perch(Vec3 prey, Vec3& at) {
	float least = 7.6f;
	for (const sv::Box& roof : sv::vetraio::kSolid) {
		const float top = roof.at.y + roof.size.y * 0.5f;
		const float x = std::clamp(prey.x, roof.at.x - roof.size.x * 0.5f + 0.1f, roof.at.x + roof.size.x * 0.5f - 0.1f);
		const float z = std::clamp(prey.z, roof.at.z - roof.size.z * 0.5f + 0.1f, roof.at.z + roof.size.z * 0.5f - 0.1f);
		const Vec3 there = {x, top, z};
		if (top - prey.y < 3.1f || there.distance_to(prey) >= least || std::hypot(x - prey.x, z - prey.z) < 1.2f || sv::covered(sv::vetraio::kSolid, there + Vec3{0.0f, 1.0f, 0.0f})) continue;
		least = there.distance_to(prey);
		at = there;
	}
	return least < 7.6f;
}

/// Follows one leap from the press to its end. Whoever plays is where the round carries them.
bool falls_as_told(Round& round, sv::Local you, int prey) {
	const auto struck = [&]() -> const Figure& {
		if (prey <= 6) return round.player(prey).body;
		return *std::find_if(round.people().begin(), round.people().end(), [&](const Figure& one) { return one.id == prey; });
	};
	bool good = true;
	const Figure& me = round.player(sv::kYou).body;
	good &= check(me.scene == sv::duel::kAbove + me.face && struck().scene == me.scene && struck().since == me.since, "it is not the scene from above for both");
	const int lands = me.since + sv::net_ticks(sv::duel::kLands, kTuning);
	while (round.player(sv::kYou).body.doing == Doing::Kills) {
		const Vec3 was = round.player(sv::kYou).body.at;
		you.at = was;
		round.tick(you);
		const Figure& now = round.player(sv::kYou).body;
		if (now.doing != Doing::Kills) break;
		good &= check(now.at.distance_to(was) < 0.55f, "somebody jumps through the air in one tick");
		good &= check(!sv::covered(sv::vetraio::kSolid, now.at + Vec3{0.0f, 1.0f, 0.0f}), "one falls through a wall");
		const auto a = sv::figure::acting(now, round.age(), kTuning);
		const auto b = sv::figure::acting(struck(), round.age(), kTuning);
		const bool begun = round.age() >= now.since;
		good &= check((a.act == sv::figure::Act::Kill) == begun && (b.act == sv::figure::Act::Die) == begun, "the two of them begin apart");
		good &= check(begun || a.act == sv::figure::Act::Air, "somebody in the air stands");
		if (round.age() >= lands) good &= check(now.at.distance_to(now.steps_to) < 0.01f, "the feet are late on the chest");
	}
	return good;
}

/// Only from high enough, near enough, and with nothing in the way of the body.
bool only_where_one_can_leap() {
	Round round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, 45, 0, 6, 48);
	sv::Rng rng(12);
	sv::Local you;
	bool good = true;
	int leaps = 0;
	for (int i = 0; i < 6000; ++i) {
		const Figure prey = round.people()[std::size_t(i) % round.people().size()];
		// Anywhere above, on a roof or not: the rule asks only where somebody is.
		const double from = between(rng, -3.0f, 3.0f);
		you.at = prey.at + Vec3{float(std::sin(from)), 0.0f, float(std::cos(from))} * between(rng, 1.0f, 8.0f) + Vec3{0.0f, between(rng, 1.0f, 8.0f), 0.0f};
		you.look = you.yaw = std::remainder(from + sv::kTau * 0.5, sv::kTau);
		round.tick(you);
		const int struck = round.strikes_at(sv::kYou, true);
		if (struck == sv::kNobody || struck == round.strikes_at(sv::kYou) || struck <= 6) continue;
		const Figure& one = *std::find_if(round.people().begin(), round.people().end(), [&](const Figure& who) { return who.id == struck; });
		++leaps;
		good &= check(you.at.y - one.at.y >= 3.0f, "one leaps from a doorstep");
		good &= check(you.at.distance_to(one.at) <= 8.0f, "one leaps across the whole square");
		Figure striker = round.player(sv::kYou).body;
		Figure falls = one;
		good &= check(sv::duel::place(sv::duel::kAbove, striker, falls, streets()), "one leaps to where there is no room");
		const double whole = double(sv::duel::flight_ticks(you.at, striker.steps_to, false, kTuning)) / kTuning.net.server_tick;
		const double jumped = double(sv::duel::flight_ticks(you.at, striker.steps_to, true, kTuning)) / kTuning.net.server_tick;
		const auto through = [&](double takes) {
			bool any = false;
			for (double at = 0.05; at < takes; at += 0.05) any |= sv::covered(sv::vetraio::kSolid, sv::duel::flown(you.at, striker.steps_to, at, takes) + Vec3{0.0f, 1.0f, 0.0f});
			return any;
		};
		good &= check(!through(whole) || !through(jumped), "one leaps through a house");
	}
	return good & check(leaps > 200, "hardly anybody stands where one could leap at them");
}

/// From a roof one falls on whoever stands below, and that pays; and a stun has no such reach.
bool one_kills_from_a_roof() {
	int leapt = 0;
	bool good = true;
	bool paid = false;
	for (const std::uint64_t seed : {41, 42, 43, 44}) {
		Round round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, 6, 48);
		sv::Local you;
		you.at = round.player(sv::kYou).body.at;
		for (int i = 0; i < 2400; ++i) {
			const sv::Player& me = round.player(sv::kYou);
			you.kill = false;
			you.at = me.body.at;
			Vec3 edge;
			const int prey = me.contract;
			const Vec3 there = prey == sv::kNobody ? Vec3{} : round.player(prey).body.at;
			const bool may = prey != sv::kNobody && round.player(prey).body.doing == Doing::Moves && me.body.doing == Doing::Moves && perch(there, edge);
			if (may) {
				you.at = edge;
				you.look = you.yaw = std::atan2(double(there.x) - edge.x, double(there.z) - edge.z);
			}
			round.tick(you);
			if (!may || !round.kill_ready(sv::kYou) || round.strikes_at(sv::kYou, true) != prey) continue;
			good &= check(round.strikes_at(sv::kYou) != prey, "a stun reaches from a roof");
			you.kill = true;
			round.tick(you);
			you.kill = false;
			if (round.player(sv::kYou).body.doing != Doing::Kills || round.player(sv::kYou).body.scene < sv::duel::kAbove) continue;
			++leapt;
			good &= falls_as_told(round, you, prey);
			paid |= sv::score::count_of(round.log(), sv::kYou, sv::ScoreKind::FromAbove) > 0;
		}
	}
	std::printf("duel: %d leaps from a roof\n", leapt);
	return good & check(leapt >= 6, "hardly anybody can be leapt at") & check(paid, "a leap from a roof is not paid for as one");
}

/// Whoever strikes with nothing but a child in reach strikes nobody.
bool a_child_is_passed_over() {
	const sv::Streets& all = streets();
	Round round(all, sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, 34, 0, 5, 80);
	sv::Local you;
	you.at = round.player(sv::kYou).body.at;
	while (round.player(sv::kYou).contract == sv::kNobody) round.tick(you);
	int tried = 0;
	for (std::size_t i = 0; i < round.people().size(); ++i) {
		if (round.people()[i].face != sv::kFaces - 1) continue;
		const Vec3 child = round.people()[i].at;
		you.at = child - Vec3{0.0f, 0.0f, 0.7f};
		you.look = you.yaw = 0.0;
		you.kill = false;
		for (int wait = 0; wait < 120; ++wait) round.tick(you);
		you.at = round.people()[i].at - Vec3{0.0f, 0.0f, 0.7f};
		you.kill = true;
		round.tick(you);
		++tried;
		if (!check(round.people()[i].doing != Doing::Dies, "a child is struck")) return false;
	}
	return check(tried > 0, "there is no child in the street");
}

}  // namespace

bool a_kill_is_a_scene() {
	bool good = everybody_has_their_own();
	good &= they_stand_as_it_was_made();
	good &= a_leap_is_a_throw();
	good &= only_where_one_can_leap();
	good &= one_kills_from_a_roof();
	good &= a_child_is_passed_over();
	return good & a_kill_is_one_scene();
}

}  // namespace sv_test

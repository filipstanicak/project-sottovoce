// The scene a kill is: which one, where the two of them stand in it, and that it is the same
// one for both of them. ADR-0036.
#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/duel.h"
#include "sv/figure.h"
#include "sv/round.h"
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
		const int number = i % sv::duel::kScenes;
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
	good &= a_child_is_passed_over();
	return good & a_kill_is_one_scene();
}

}  // namespace sv_test

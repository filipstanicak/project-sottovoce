// Whoever has locked onto somebody strikes them and nobody else, and the lock tells nothing.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/round.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

using sv::Doing;
using sv::Figure;
using sv::Lock;
using sv::Round;
using sv::Vec3;

bool check(bool good, const char* says) {
	if (!good) std::printf("lock: %s\n", says);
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

Round begun(std::uint64_t seed) {
	Round round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, 5, 48);
	sv::Local you;
	you.at = round.player(sv::kYou).body.at;
	while (round.player(sv::kYou).contract == sv::kNobody) round.tick(you);
	return round;
}

const Figure& of(const Round& round, int id) {
	return id < sv::kFirstCivilian ? round.player(id).body : round.people()[std::size_t(id - sv::kFirstCivilian)];
}

/// So many metres from somebody, on whichever side is open, and looking at them.
sv::Local facing(const Round& round, int id, float metres, Lock lock = Lock::None) {
	const Vec3 there = of(round, id).at;
	sv::Local you;
	for (int side = 0; side < 16; ++side) {
		const double turn = sv::kTau * side / 16.0;
		const Vec3 way{float(std::sin(turn)), 0.0f, float(std::cos(turn))};
		you.at = there - way * metres;
		you.look = you.yaw = turn;
		you.eye = you.at + Vec3{0.0f, 1.6f, 0.0f};
		you.gaze = there + Vec3{0.0f, 1.25f, 0.0f} - you.eye;
		if (streets().open(you.at) && !sv::cast_ray(sv::vetraio::kSolid, you.eye, there + Vec3{0.0f, 1.55f, 0.0f})) break;
	}
	you.lock = lock;
	return you;
}

/// Two of the street who stand side by side, close enough to be mistaken for each other.
std::pair<int, int> two_together(const Round& round) {
	for (const Figure& a : round.people()) {
		for (const Figure& b : round.people()) {
			const float far = a.at.distance_to(b.at);
			if (a.id != b.id && a.pace < 0.1 && b.pace < 0.1 && far > 0.5f && far < 1.3f) return {a.id, b.id};
		}
	}
	return {sv::kNobody, sv::kNobody};
}

int locked(const Round& round) { return round.player(sv::kYou).locked; }

/// The one who is nearer lives, and the one who was picked out dies.
bool only_the_locked_one_is_struck() {
	Round round = begun(6);
	const auto [near_one, far_one] = two_together(round);
	if (!check(near_one != sv::kNobody, "nobody stands together")) return false;
	const Vec3 a = round.people()[std::size_t(near_one - sv::kFirstCivilian)].at;
	const Vec3 b = round.people()[std::size_t(far_one - sv::kFirstCivilian)].at;
	const Vec3 way = (b - a).normalized();
	sv::Local you;
	you.at = a - way * 0.8f;
	you.look = you.yaw = std::atan2(double(way.x), double(way.z));
	// Over the shoulder of the first at the second.
	you.eye = b + Vec3{0.0f, 4.0f, 0.0f} - way;
	you.gaze = b + Vec3{0.0f, 1.25f, 0.0f} - you.eye;
	you.lock = Lock::Aimed;
	round.tick(you);
	bool good = check(locked(round) == far_one, "an aimed lock takes somebody else");
	you.lock = Lock::None;
	good &= check(round.in_reach_of(sv::kYou) == near_one, "the other one is not in the way at all");
	good &= check(round.strikes_at(sv::kYou) == far_one, "a blow would strike whoever is nearer");
	you.kill = true;
	round.tick(you);
	good &= check(of(round, near_one).doing == Doing::Moves, "whoever stood nearer was struck");
	return good & check(of(round, far_one).doing == Doing::Dies, "the locked one was not struck");
}

/// Out of reach there is no blow at all, whoever stands beside one.
bool nobody_dies_for_somebody_else() {
	Round round = begun(6);
	const int beside = round.people()[3].id;
	int far_one = sv::kNobody;
	for (const Figure& one : round.people()) {
		const float far = one.at.distance_to(of(round, beside).at);
		if (far < 5.0f || far > 18.0f) continue;
		round.tick(facing(round, one.id, 4.0f, Lock::Aimed));
		if (locked(round) == one.id) { far_one = one.id; break; }
	}
	if (!check(far_one != sv::kNobody, "nobody can be locked onto")) return false;
	sv::Local you = facing(round, beside, 1.2f);
	you.kill = true;
	const bool sees = [&] { round.tick(you); return locked(round) == far_one; }();
	bool good = check(!sees || of(round, beside).doing == Doing::Moves, "somebody beside one died for somebody else");
	good &= check(round.player(sv::kYou).body.doing == Doing::Moves || !sees, "a blow was struck at nobody");
	return good;
}

/// Contract or not, near and in view it is taken, and it reads the same.
bool a_lock_says_nothing() {
	Round round = begun(5);
	const int prey = round.player(sv::kYou).contract;
	round.tick(facing(round, prey, 3.0f, Lock::Aimed));
	bool good = check(locked(round) == prey, "a contract cannot be locked onto");
	const std::size_t told = round.events().size();
	round.tick(facing(round, prey, 3.0f, Lock::Quick));
	good &= check(locked(round) == sv::kNobody, "a second press does not let go");
	round.tick(facing(round, round.people()[3].id, 3.0f, Lock::Aimed));
	good &= check(locked(round) == round.people()[3].id, "one of the street cannot be locked onto");
	for (std::size_t i = told; i < round.events().size(); ++i) good &= check(round.events()[i].who != sv::kYou, "a lock is told");
	return good & check(round.log().empty() || round.log().back().actor != sv::kYou, "a lock is paid");
}

/// Turned to whoever stands in view beside the one who runs, with the runner still in it. False: nobody does.
bool turned_aside(const Round& round, int runner, sv::Local& you) {
	const double half = sv::deg_to_rad(kTuning.compass.lock_cone) * 0.5;
	const double to_runner = you.look;
	for (const Figure& one : round.people()) {
		const Vec3 way = one.at - you.at;
		const double turn = std::atan2(double(way.x), double(way.z));
		const double off = std::abs(std::remainder(turn - to_runner, sv::kTau));
		if (one.id == runner || one.pace > 1.0 || way.length() > 15.0f || off < 0.05 || off > half * 0.9) continue;
		if (sv::cast_ray(sv::vetraio::kSolid, you.at + Vec3{0.0f, 1.55f, 0.0f}, one.at + Vec3{0.0f, 1.55f, 0.0f})) continue;
		you.look = you.yaw = turn;
		return true;
	}
	return false;
}

/// A quick press takes whoever runs, though somebody who stands is nearer the middle.
bool a_quick_one_takes_the_runner() {
	int tried = 0;
	int took = 0;
	for (std::uint64_t seed = 1; seed <= 12; ++seed) {
		Round round = begun(seed);
		for (int i = 0; i < 3000 && tried < 12; ++i) {
			sv::Local you;
			you.at = round.player(sv::kYou).body.at;
			for (const sv::Player& p : round.players()) {
				if (p.body.id == sv::kYou || p.body.pace < 3.6 || i % 10 != 0) continue;
				you = facing(round, p.body.id, 7.0f, Lock::Quick);
				if (locked(round) != sv::kNobody || !turned_aside(round, p.body.id, you)) break;
				round.tick(you);
				const int got = locked(round);
				// Gone round a corner, or down, in that same moment: nobody ran there to be taken.
				const Figure& runner = of(round, p.body.id);
				const Vec3 chest = {0.0f, 1.55f, 0.0f};
				const double beside = std::remainder(std::atan2(double(runner.at.x - you.at.x), double(runner.at.z - you.at.z)) - you.look, sv::kTau);
				if (std::abs(beside) > sv::deg_to_rad(kTuning.compass.lock_cone) * 0.5) break;
				if (got == sv::kNobody || runner.pace < 3.4 || sv::cast_ray(sv::vetraio::kSolid, you.at + chest, runner.at + chest)) break;
				++tried;
				took += of(round, got).pace > 3.0 ? 1 : 0;
				you.lock = Lock::Quick;
				round.tick(you);
				you.lock = Lock::None;
				break;
			}
			you.lock = Lock::None;
			round.tick(you);
		}
	}
	return check(tried >= 4, "nobody ever ran by") & check(took == tried, "a quick press took somebody who walks");
}

/// Behind a wall it is gone after a moment, and with the one it was on.
bool it_lets_go() {
	Round round = begun(6);
	const int one = round.people()[3].id;
	sv::Local you = facing(round, one, 1.2f, Lock::Aimed);
	round.tick(you);
	bool good = check(locked(round) == one, "it does not take whoever stands there");
	you.lock = Lock::None;
	you.look = you.yaw = you.yaw + 3.0;
	for (int i = 0; i < 30; ++i) round.tick(you);
	good &= check(locked(round) == one, "it lets go when one looks away");
	bool walled = false;
	// Where one is not seen from: some spawn point across the houses.
	for (const Vec3 spawn : sv::vetraio::kSpawns) {
		if (!sv::cast_ray(sv::vetraio::kSolid, spawn + Vec3{0.0f, 1.55f, 0.0f}, of(round, one).at + Vec3{0.0f, 1.55f, 0.0f})) continue;
		Round behind = round;
		sv::Local away;
		away.at = spawn;
		for (int i = 0; i < 6; ++i) behind.tick(away);
		good &= check(locked(behind) == one, "it lets go at the first corner");
		for (int i = 0; i < 30; ++i) behind.tick(away);
		// Whoever has been killed meanwhile has let go for that, and proves nothing about walls.
		if (behind.player(sv::kYou).body.doing != Doing::Moves) continue;
		walled = true;
		good &= check(locked(behind) == sv::kNobody, "it holds through a house");
		break;
	}
	good &= check(walled, "no house was ever in between");
	you = facing(round, one, 1.2f);
	you.kill = true;
	round.tick(you);
	you.kill = false;
	round.tick(you);
	return good & check(of(round, one).doing == Doing::Dies && locked(round) == sv::kNobody, "it stays on the dead");
}

/// Locked onto the hunter a fist finds them; locked onto anybody else it misses, hunter or not.
bool a_fist_follows_it_too() {
	bool good = true;
	for (const bool right : {true, false}) {
		Round round = begun(8);
		const int hunter = round.hunter_of(sv::kYou);
		const int other = round.people()[3].id;
		round.tick(facing(round, right ? hunter : other, 3.0f, Lock::Aimed));
		if (!check(locked(round) == (right ? hunter : other), "it does not take whom it is aimed at")) return false;
		sv::Local you = facing(round, hunter, 1.2f);
		you.stun = true;
		round.tick(you);
		const bool down = round.player(hunter).body.doing == Doing::Stunned;
		good &= check(down == right, right ? "a locked hunter is not stunned" : "a fist strikes somebody who was not picked out");
	}
	return good;
}

}  // namespace

bool strikes_whom_it_picked() {
	bool good = only_the_locked_one_is_struck();
	good &= nobody_dies_for_somebody_else();
	good &= a_lock_says_nothing();
	good &= a_quick_one_takes_the_runner();
	good &= it_lets_go();
	good &= a_fist_follows_it_too();
	if (good) std::printf("lock: only whom one picked out is struck\n");
	return good;
}

}  // namespace sv_test

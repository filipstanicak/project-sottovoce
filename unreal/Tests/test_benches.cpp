// The benches (ADR-0040): one seat for one figure, hidden there with nobody else about, the same for
// the street as for a player, and a kill there leaves whoever sat where they sat.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <set>

#include "cases.h"
#include "sv/duel.h"
#include "sv/figure.h"
#include "sv/round.h"
#include "sv/ticks.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

using sv::Benches;
using sv::Doing;
using sv::Figure;
using sv::Round;
using sv::Sitting;
using sv::Vec3;
using sv::duel::Kind;

bool check(bool good, const char* says) {
	if (!good) std::printf("benches: %s\n", says);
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

std::vector<sv::Bench> all_benches() { return {std::begin(sv::vetraio::kBenches), std::end(sv::vetraio::kBenches)}; }

Vec3 ahead(double yaw) { return {float(std::sin(yaw)), 0.0f, float(std::cos(yaw))}; }

/// Begun, with one's own hands on it.
Round begun(std::uint64_t seed, int civilians = 60) {
	Round round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, 6, civilians);
	round.furnish(all_benches());
	sv::Local you;
	you.at = round.player(sv::kYou).body.at;
	while (round.phase() == sv::Phase::Warmup) round.tick(you);
	return round;
}

/// Where a seat is, and whether anybody could ever get to it.
bool seats_are_where_they_look_like() {
	Benches benches;
	benches.furnish(all_benches());
	bool good = check(benches.seats().size() == 15, "there are not three seats to a bench");
	for (const sv::Seat& one : benches.seats()) {
		const sv::Bench& under = benches.all()[std::size_t(one.bench)];
		good &= check(!sv::covered(sv::vetraio::kSolid, one.at + Vec3{0.0f, 0.3f, 0.0f}), "one's feet are inside a bench");
		good &= check(sv::covered(sv::vetraio::kSolid, one.at - ahead(one.yaw) * (Benches::kEdge + 0.1f) + Vec3{0.0f, 0.2f, 0.0f}), "there is no bench to sit on");
		good &= check(streets().open(one.at + ahead(one.yaw) * 1.2f), "nobody can get to a seat");
		good &= check(streets().straight(one.at + ahead(one.yaw) * 1.2f, benches.before(one.bench, 1.6f)), "a seat is behind something");
		good &= check(benches.nearest(under.at - ahead(one.yaw) * 1.0f, 2.5f) < 0, "one sits down through the back of a bench");
	}
	Figure a, b, porter;
	a.id = 101, b.id = 102, porter.id = 103, porter.face = 6;
	good &= check(benches.take(a, 4, 0) && !benches.take(b, 4, 0) && a.seat == 4, "two of them sit on one seat");
	good &= check(!benches.take(a, 5, 0) && !benches.take(porter, 5, 0), "somebody takes two seats, or sits with a load on them");
	benches.rise(a, 1);
	return good & check(a.sitting == Sitting::None && benches.free(4), "whoever turns back on the way keeps the seat");
}

/// The hands of somebody who lets themselves be walked, as the pawn does.
sv::Local led(const Round& round) {
	const Figure& me = round.player(sv::kYou).body;
	sv::Local you;
	you.at = me.at;
	you.yaw = me.yaw;
	if (const auto to = round.led()) {
		const Vec3 way = to->at - me.at;
		const float far = way.length();
		const float much = std::min(far, 1.4f / 30.0f);
		if (far > 0.001f) you.at = me.at + way * (much / far);
		if (far > 0.1f) you.yaw = std::atan2(double(way.x), double(way.z));
		you.speed = far > 0.1f ? 1.4 : 0.0;
	}
	return you;
}

/// The hands of somebody who does nothing at all.
sv::Local still(const Figure& me) {
	sv::Local you;
	you.at = me.at;
	you.yaw = me.yaw;
	return you;
}

/// Beside a free seat of a bench nobody is at.
int stand_before_a_bench(Round& round) {
	for (std::size_t i = 0; i < round.benches().seats().size(); ++i) {
		const sv::Seat& one = round.benches().seats()[i];
		const bool lonely = std::none_of(round.people().begin(), round.people().end(), [&](const Figure& f) { return f.at.distance_to(one.at) < 9.0f; });
		if (!lonely || i % 3 != 1) continue;
		sv::Local you;
		you.at = one.at + ahead(one.yaw) * 1.4f;
		round.tick(you);
		if (round.seat_for(sv::kYou) == int(i)) return int(i);
	}
	return -1;
}

/// From the press to the seat, hidden there with nobody else about, and up again at the first step.
bool one_sits_and_is_hidden() {
	Round round = begun(12);
	const int seat = stand_before_a_bench(round);
	if (!check(seat >= 0, "no bench is ever free")) return false;
	// Walked up to, with the stick still held as it is pressed.
	sv::Local you = led(round);
	you.sit = you.hands_on = true;
	round.tick(you);
	you = led(round);
	you.hands_on = true;
	round.tick(you);
	bool good = check(round.player(sv::kYou).body.sitting == Sitting::Goes, "a press sits nobody down");
	int took = 0;
	for (; took < 150 && !round.seated(sv::kYou); ++took) round.tick(led(round));
	good &= check(round.seated(sv::kYou), "one never gets to the seat");
	const sv::Seat& is = round.benches().seats()[std::size_t(seat)];
	const auto me = [&]() -> const Figure& { return round.player(sv::kYou).body; };
	good &= check(me().at.distance_to(is.at) < 0.02f && std::abs(std::remainder(me().yaw - is.yaw, sv::kTau)) < 0.03, "one does not sit where the seat is");
	good &= check(sv::figure::acting(me(), round.age() + 1, kTuning).act == sv::figure::Act::SitDown, "nobody is seen to sit down");
	good &= check(!round.player(sv::kYou).heat.blending, "one is hidden before one has sat down");
	for (int i = 0; i < 90; ++i) round.tick(led(round));
	good &= check(round.player(sv::kYou).heat.blending, "a bench hides nobody");
	good &= check(sv::figure::acting(me(), round.age(), kTuning).act == sv::figure::Act::Sit, "nobody is seen to sit");
	you = led(round);
	you.hands_on = true;
	round.tick(you);
	good &= check(me().sitting == Sitting::Rises && !round.seated(sv::kYou), "a step does not get one up");
	round.tick(led(round));
	good &= check(!round.player(sv::kYou).heat.blending, "whoever gets up is hidden still");
	for (int i = 0; i < 40; ++i) round.tick(led(round));
	return good & check(me().sitting == Sitting::None && round.benches().free(seat), "whoever has got up keeps the seat");
}

/// The street sits there too: never two on one seat, nobody inside a bench, and not always the same.
bool the_street_sits() {
	Round round = begun(5);
	round.plays_itself = true;
	bool good = true;
	int sat = 0, players = 0, together = 0;
	std::set<int> who;
	for (int i = 0; i < 9000; ++i) {
		round.tick({});
		std::set<int> taken;
		std::set<int> benches;
		const auto look = [&](const Figure& one) {
			good &= check((one.seat >= 0) == (one.sitting != Sitting::None), "somebody has a seat and does not know it");
			if (one.sitting == Sitting::None) return;
			good &= check(taken.insert(one.seat).second, "two of them sit on one seat");
			if (one.sitting != Sitting::Sits) return;
			good &= check(one.pace == 0.0 && one.at.distance_to(round.benches().seats()[std::size_t(one.seat)].at) < 0.05f, "somebody sits beside the bench");
			together += benches.insert(one.seat / Benches::kOnEach).second ? 0 : 1;
			(one.player ? players : sat) += 1;
			who.insert(one.id);
		};
		for (const Figure& one : round.people()) look(one);
		for (int id = 1; id <= 6; ++id) look(round.player(id).body);
		if (!good) return false;
	}
	std::printf("benches: %d different people sit on them; %.1f of the street at any time, a player %.0f %% of it\n", int(who.size()), sat / 9000.0, players / 90.0);
	return check(who.size() > 12 && sat > 9000 && together > 900, "hardly anybody ever sits down") & check(players > 90, "no stand-in ever sits down");
}

/// Struck from before it and from behind: whoever sat stays where they were.
bool struck_where_they_sit(bool behind) {
	Round round = begun(5);
	bool good = true;
	int seen = 0;
	for (int i = 0; i < 6000 && seen < 4; ++i) {
		sv::Local you;
		you.at = round.player(sv::kYou).body.at;
		const Figure* sits = nullptr;
		for (const Figure& one : round.people()) if (one.sitting == Sitting::Sits && one.doing == Doing::Moves && one.face != sv::kFaces - 1) sits = &one;
		if (sits == nullptr || round.player(sv::kYou).body.doing != Doing::Moves) { round.tick(you); continue; }
		const Figure was = *sits;
		you.at = was.at + ahead(was.yaw) * (behind ? -1.3f : 1.1f);
		you.yaw = behind ? was.yaw : was.yaw + sv::kTau * 0.5;
		you.kill = true;
		round.tick(you);
		const Figure& me = round.player(sv::kYou).body;
		if (me.doing != Doing::Kills || me.victim != was.id) { you.kill = false; for (int k = 0; k < 90; ++k) round.tick(you); continue; }
		++seen;
		good &= check(me.scene == (behind ? sv::duel::kBehind : sv::duel::kBench + me.face), "it is not the scene of a bench");
		for (int k = 0; k < 100; ++k) { you.at = round.player(sv::kYou).body.at; you.kill = false; round.tick(you); }
		const Figure* now = nullptr;
		for (const Figure& one : round.people()) if (one.id == was.id) now = &one;
		if (now->doing != Doing::Dies) continue;
		good &= check(now->at.distance_to(was.at) < 0.02f && std::abs(std::remainder(now->yaw - was.yaw, sv::kTau)) < 0.03, "whoever is struck on a bench is moved off it");
		good &= check(!round.benches().free(was.seat), "somebody sits down on the dead");
	}
	return good & check(seen > 1, "nobody can be struck on a bench");
}

/// Where the two of them stand for it, on every seat, and that nobody strikes out of a wall.
bool scenes_fit_the_benches() {
	Benches benches;
	benches.furnish(all_benches());
	bool good = true;
	for (const sv::Seat& one : benches.seats()) {
		for (int face = 0; face <= sv::kPersonas; ++face) {
			const bool behind = face == sv::kPersonas;
			Figure striker, struck;
			striker.id = 1, struck.id = 2;
			struck.at = one.at, struck.yaw = one.yaw, struck.sitting = Sitting::Sits;
			striker.at = one.at + ahead(one.yaw) * (behind ? -1.4f : 1.2f);
			const int number = sv::duel::choose(behind ? 0 : face, striker, struck, false, false);
			good &= check(number == (behind ? sv::duel::kBehind : sv::duel::kBench + face), "the wrong scene for a bench");
			good &= check(sv::duel::kind_of(number) == (behind ? Kind::Behind : Kind::Bench) && sv::duel::face_of(number) == (behind ? -1 : face), "a scene of a bench is somebody else's");
			good &= check(sv::duel::place(number, striker, struck, streets()), "there is no room for a kill on a bench");
			good &= check(!sv::covered(sv::vetraio::kSolid, striker.steps_to + Vec3{0.0f, 1.0f, 0.0f}) && !sv::covered(sv::vetraio::kSolid, striker.steps_to + Vec3{0.0f, 0.2f, 0.0f}), "somebody strikes out of a bench");
		}
	}
	return good;
}

/// Whoever pursues one and sits there is stunned there: down before the bench, and up again without the seat.
bool a_stunned_one_falls_before_it() {
	Round round = begun(5);
	bool good = true;
	int seen = 0;
	for (int i = 0; i < 14000 && seen < 2; ++i) {
		sv::Local you;
		you.at = round.player(sv::kYou).body.at;
		const int hunter = round.hunter_of(sv::kYou);
		if (hunter == sv::kNobody || !round.seated(hunter) || round.player(sv::kYou).body.doing != Doing::Moves) { round.tick(you); continue; }
		const Figure was = round.player(hunter).body;
		you.at = was.at + ahead(was.yaw) * 1.1f;
		you.yaw = was.yaw + sv::kTau * 0.5;
		you.stun = true;
		round.tick(you);
		const Figure& now = round.player(hunter).body;
		if (now.doing != Doing::Stunned) continue;
		++seen;
		const Vec3 lands = now.steps_to + Vec3{0.0f, 0.2f, 0.0f};
		good &= check((now.steps_to - was.at).dot(ahead(was.yaw)) > 0.4f && !sv::covered(sv::vetraio::kSolid, lands), "one is struck down into a bench");
		good &= check(now.sitting == Sitting::None && round.benches().free(was.seat), "whoever is struck down keeps the seat");
	}
	return good & check(seen > 0, "nobody who sits can be stunned");
}

/// Whoever strikes from a bench has got up for it, with the blade at once and with the fist by the next moment.
bool nobody_strikes_sitting(bool blade) {
	Round round = begun(5);
	for (int i = 0; i < 9000; ++i) {
		sv::Local you = led(round);
		const Figure& me = round.player(sv::kYou).body;
		const Figure* beside = nullptr;
		for (const Figure& one : round.people()) if (one.sitting == Sitting::Sits && one.doing == Doing::Moves) beside = &one;
		if (beside != nullptr && me.doing == Doing::Moves && me.sitting == Sitting::None) {
			const int seat = round.benches().nearest(beside->at, 1.2f, beside->seat / Benches::kOnEach);
			if (seat >= 0) you.at = round.benches().seats()[std::size_t(seat)].at + ahead(beside->yaw) * 0.5f;
			you.sit = round.seat_for(sv::kYou) >= 0;
		}
		if (!round.seated(sv::kYou) || beside == nullptr || beside->at.distance_to(me.at) > 1.2f) { round.tick(you); continue; }
		you.look = you.yaw = std::atan2(double(beside->at.x - me.at.x), double(beside->at.z - me.at.z));
		(blade ? you.kill : you.stun) = true;
		round.tick(you);
		if (me.doing != (blade ? Doing::Kills : Doing::Stuns)) continue;
		if (!blade) round.tick(still(me));
		return check(me.sitting == Sitting::None && me.seat < 0, "somebody strikes and keeps the seat");
	}
	return check(false, "nobody ever strikes from a bench");
}

/// A player who is struck on a bench keeps the seat for as long as they lie there, and not a moment longer.
bool a_dead_player_keeps_the_seat() {
	Round round = begun(12);
	bool good = true;
	int seen = 0;
	for (int i = 0; i < 14000 && seen < 2; ++i) {
		const Figure was = round.player(sv::kYou).body;
		sv::Local you = led(round);
		if (was.doing == Doing::Moves && was.sitting == Sitting::None) {
			const int seat = round.benches().nearest(was.at, 200.0f);
			if (seat >= 0) you.at = round.benches().seats()[std::size_t(seat)].at + ahead(round.benches().seats()[std::size_t(seat)].yaw) * 0.5f;
			you.sit = round.seat_for(sv::kYou) >= 0;
		}
		round.tick(you);
		const Figure& now = round.player(sv::kYou).body;
		if (now.doing != Doing::Dies || was.doing == Doing::Dies || !sv::duel::on_a_bench(now.scene)) continue;
		++seen;
		const int seat = was.seat;
		for (int k = 0; k < 60; ++k) round.tick(still(now));
		good &= check(now.doing == Doing::Dies && now.seat == seat && !round.benches().free(seat), "a dead player's seat is given away");
		while (now.doing == Doing::Dies) round.tick(still(now));
		good &= check(now.seat < 0 && now.sitting == Sitting::None, "one comes back sitting");
	}
	return good & check(seen > 0, "no player is ever struck on a bench");
}

/// Somebody who does anything else has got up for it, and whoever is stunned there falls before it, not into it.
bool nobody_falls_into_a_bench(std::uint64_t seed) {
	Round round = begun(seed);
	round.plays_itself = true;
	bool good = true;
	std::vector<Sitting> was(7, Sitting::None);
	for (int i = 0; i < 9000; ++i) {
		round.tick({});
		for (int id = 1; id <= 6; ++id) {
			const Figure& one = round.player(id).body;
			good &= check(one.doing == Doing::Moves || one.doing == Doing::Dies || one.sitting == Sitting::None, "somebody acts and sits");
			const bool struck = one.doing == Doing::Stunned && was[std::size_t(id)] == Sitting::Sits;
			good &= check(!struck || one.steps_to.distance_to(one.at) > 0.1f, "one is struck down into a bench");
			was[std::size_t(id)] = one.sitting;
		}
	}
	return good;
}

}  // namespace

bool sits_on_benches() {
	streets();
	bool good = seats_are_where_they_look_like();
	good &= scenes_fit_the_benches();
	std::vector<std::future<bool>> at_once;
	const auto run = [&](auto what) { at_once.push_back(std::async(std::launch::async, what)); };
	run(one_sits_and_is_hidden);
	run(the_street_sits);
	run(a_stunned_one_falls_before_it);
	run(a_dead_player_keeps_the_seat);
	for (const bool blade : {true, false}) run([blade] { return nobody_strikes_sitting(blade); });
	run([] { return struck_where_they_sit(false); });
	run([] { return struck_where_they_sit(true); });
	for (const std::uint64_t seed : {3, 4}) run([seed] { return nobody_falls_into_a_bench(seed); });
	for (std::future<bool>& each : at_once) good &= each.get();
	return good;
}

}  // namespace sv_test

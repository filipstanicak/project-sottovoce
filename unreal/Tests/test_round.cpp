// A whole match on one machine, played out in the district by stand-ins, many times over: what it
// owes is that the contracts stay one ring, that nobody is lost, and that every point has a reason.
#include <cmath>
#include <cstdio>
#include <set>

#include "cases.h"
#include "sv/figure.h"
#include "sv/round.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

using sv::Doing;
using sv::Happened;
using sv::Round;
using sv::Streets;
using sv::Vec3;
using sv::Phase;

bool check(bool good, const char* says) {
	if (!good) std::printf("round: %s\n", says);
	return good;
}

const Streets& streets() {
	static const Streets all = [] {
		Streets s(sv::vetraio::kSolid, 120);
		s.open_from(sv::vetraio::kSpawns[0]);
		return s;
	}();
	return all;
}

Round match(std::uint64_t seed, int players = 5) {
	return Round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, players, 48);
}

/// Stands where it was put, and does nothing.
sv::Local idle(const Round& round) {
	sv::Local you;
	you.at = round.player(sv::kYou).body.at;
	return you;
}

bool ways_lead_there() {
	bool good = check(streets().count() > 3000, "there is hardly a street");
	sv::Rng rng(7);
	for (int i = 0; i < 60; ++i) {
		const Vec3 from = streets().somewhere(rng);
		const Vec3 to = streets().somewhere(rng);
		const auto way = streets().way(from, to);
		good &= check(!way.empty() && way.back().distance_to(to) < 0.01f, "a way does not lead there");
		Vec3 at = from;
		for (const Vec3 corner : way) {
			const float far = at.distance_to(corner);
			for (float gone = 0.0f; gone < far; gone += 0.25f) good &= check(streets().open(at + (corner - at) * (gone / far)), "a way goes through a wall");
			at = corner;
		}
	}
	for (const Vec3 spawn : sv::vetraio::kSpawns) good &= check(streets().open(spawn), "a spawn point is cut off");
	return good;
}

/// How many pairs of them. A few pass each other shoulder through shoulder, and that is a crowd.
int stands_in_somebody(const Round& round) {
	std::vector<Vec3> all;
	for (const sv::Player& p : round.players()) if (p.body.doing == Doing::Moves) all.push_back(p.body.at);
	for (const sv::Figure& one : round.people()) if (one.doing == Doing::Moves) all.push_back(one.at);
	int pairs = 0;
	for (std::size_t i = 0; i < all.size(); ++i) {
		for (std::size_t j = i + 1; j < all.size(); ++j) pairs += all[i].distance_to(all[j]) < 0.4f ? 1 : 0;
	}
	return pairs;
}

bool a_match_holds_together(std::uint64_t seed, std::set<sv::ScoreKind>& seen, int& kills) {
	Round round = match(seed);
	bool good = true;
	int crowded = 0;
	for (int i = 0; i < 20000 && round.phase() != Phase::Results; ++i) {
		round.tick(idle(round));
		const std::string fault = round.fault();
		if (!fault.empty()) return check(false, fault.c_str());
		if (i % 30 == 0) crowded = std::max(crowded, stands_in_somebody(round));
		for (const sv::Player& p : round.players()) {
			const bool walks = p.body.doing == Doing::Moves && p.body.id != sv::kYou;
			good &= !walks || check(p.body.pace < 6.3 && std::isfinite(p.body.at.x), "a stand-in runs away with itself");
		}
	}
	good &= check(crowded <= 6, "people stand in each other");
	good &= check(round.phase() == Phase::Results, "a match does not end");
	good &= check(round.now() == sv::match_clock::ticks_of(kTuning.match.duration, kTuning.match), "a match is not eight minutes");
	int told = 0;
	for (const sv::Event& event : round.events()) told += event.what == Happened::Killed ? 1 : 0;
	int paid = 0;
	for (const sv::ScoreEvent& event : round.log()) {
		seen.insert(event.kind);
		paid += event.kind == sv::ScoreKind::Contract ? 1 : 0;
	}
	kills += told;
	return good & check(told == paid, "a kill was not paid, or paid without one");
}

bool matches_hold_together() {
	std::set<sv::ScoreKind> seen;
	int kills = 0;
	bool good = true;
	for (std::uint64_t seed = 1; seed <= 2; ++seed) good &= a_match_holds_together(seed, seen, kills);
	std::printf("round: 2 matches, %d kills, %d kinds of points\n", kills, int(seen.size()));
	good &= check(kills >= 9, "hardly anybody is ever killed");
	return good & check(seen.count(sv::ScoreKind::FirstBlood) && seen.count(sv::ScoreKind::Silent), "nobody was paid for how");
}

bool the_same_seed_plays_the_same_match() {
	Round a = match(11);
	Round b = match(11);
	for (int i = 0; i < 3000; ++i) {
		a.tick(idle(a));
		b.tick(idle(b));
	}
	bool same = a.log().size() == b.log().size() && a.events().size() == b.events().size();
	for (std::size_t i = 0; i < a.people().size(); ++i) same &= a.people()[i].at.distance_to(b.people()[i].at) == 0.0f;
	return check(same, "one seed plays two matches");
}

/// Puts the player behind somebody and presses.
sv::Local behind(const sv::Figure& one, bool kill) {
	sv::Local you;
	you.at = one.at - Vec3{0.0f, 0.0f, 1.2f};
	you.kill = kill;
	return you;
}

Round begun(std::uint64_t seed) {
	Round round = match(seed);
	while (round.player(sv::kYou).contract == sv::kNobody) round.tick(idle(round));
	return round;
}

bool the_contract_can_be_killed() {
	Round round = begun(5);
	const int prey = round.player(sv::kYou).contract;
	for (int i = 0; i < 400 && round.player(prey).body.doing != Doing::Dies; ++i) round.tick(behind(round.player(prey).body, true));
	bool good = check(round.player(prey).body.doing == Doing::Dies, "a blow from behind does not reach");
	const auto shown = [&](int id, int since) { return sv::figure::acting(round.player(id).body, round.player(id).body.since + since, kTuning); };
	good &= check(shown(sv::kYou, 15).act == sv::figure::Act::Kill && shown(prey, 5).act == sv::figure::Act::None, "the prey dies before the blade is there");
	good &= check(shown(prey, 40).act == sv::figure::Act::Die && shown(prey, 90).part == 1.0, "the prey is not seen to die");
	const sv::Figure& me = round.player(sv::kYou).body;
	const double between = std::remainder(round.player(prey).body.turns_to - me.turns_to, sv::kTau);
	good &= check(std::abs(std::abs(between) - sv::kTau / 2) < 0.01, "they do not look at each other");
	good &= check(std::abs(me.steps_to.distance_to(round.player(prey).body.at) - 0.72f) < 0.01f, "the blow is struck from too far away");
	for (int i = 0; i < 40; ++i) round.tick(behind(round.player(prey).body, false));
	good &= check(sv::score::count_of(round.log(), sv::kYou, sv::ScoreKind::Contract) == 1, "it was not paid");
	good &= check(round.player(sv::kYou).contract == sv::kNobody, "the next contract comes at once");
	for (int i = 0; i < 160; ++i) round.tick(idle(round));
	return good & check(round.player(prey).body.doing != Doing::Dies, "the dead do not come back");
}

bool a_civilian_costs_the_contract() {
	Round round = begun(6);
	const sv::Figure one = round.people()[3];
	round.tick(behind(one, true));
	const bool struck = round.player(sv::kYou).body.doing == Doing::Kills;
	for (int i = 0; i < 30; ++i) round.tick(idle(round));
	bool good = check(struck, "a civilian cannot be mistaken for a contract");
	good &= check(round.player(sv::kYou).contract == sv::kNobody, "killing a civilian costs nothing");
	return good & check(sv::score::totals(round.log())[sv::kYou] == 0, "killing a civilian pays");
}

/// It holds the hunter and not the one who threw it, and lets go when it is gone.
bool smoke_holds_the_hunter() {
	Round round = begun(8);
	const int hunter = round.hunter_of(sv::kYou);
	sv::Local you = behind(round.player(hunter).body, false);
	for (int i = 0; i < 20; ++i) {
		you = behind(round.player(hunter).body, false);
		you.trick[0] = i == 3;
		round.tick(you);
	}
	bool good = check(round.clouds().size() == 1 && round.player(hunter).body.doing == Doing::Chokes, "the smoke holds nobody");
	good &= check(round.player(sv::kYou).body.doing == Doing::Moves, "the smoke holds whoever threw it");
	good &= check(sv::score::count_of(round.log(), sv::kYou, sv::ScoreKind::Stun) == 1, "a hunter in the smoke is no stun");
	// A second of it is half a round of the clip and more: whoever stands in it is seen to cough.
	const sv::Figure& held = round.player(hunter).body;
	const sv::figure::Acting now = sv::figure::acting(held, round.age(), kTuning);
	const sv::figure::Acting later = sv::figure::acting(held, round.age() + 30, kTuning);
	good &= check(now.act == sv::figure::Act::Cough && later.act == now.act && now.part >= 0.0 && now.part < 1.0, "nobody is seen to cough");
	good &= check(std::abs(std::abs(later.part - now.part) - 0.5) < 0.05, "a cough stands still");
	you.trick[0] = true;
	for (int i = 0; i < 200; ++i) round.tick(you);
	good &= check(round.clouds().empty() && round.player(hunter).body.doing != Doing::Chokes, "the smoke never lets go");
	return good & check(round.cooling(sv::kYou, sv::Trick::Cinderfall) > 0.5, "the smoke can be thrown again at once");
}

/// Another face for a while, one that is about, and gone at a sprint.
bool a_second_face_is_worn() {
	Round round = begun(8);
	sv::Local you = idle(round);
	you.trick[1] = true;
	for (int i = 0; i < 40; ++i) round.tick(you);
	const sv::Player& me = round.player(sv::kYou);
	bool good = check(me.body.face != 0 && me.body.face < sv::kPersonas && round.dealt_face(sv::kYou) == 0, "no second face is worn");
	you.speed = kTuning.movement.sprint;
	round.tick(you);
	return good & check(me.body.face == 0, "a second face survives a sprint");
}

/// Buried out of sight, and never under somebody's eyes.
bool the_street_buries_its_dead() {
	Round round = begun(6);
	const sv::Figure one = round.people()[3];
	round.tick(behind(one, true));
	sv::Local near_it = behind(one, false);
	for (int i = 0; i < 900; ++i) round.tick(near_it);
	bool good = check(round.people()[3].doing == Doing::Dies, "a body vanishes before one's eyes");
	bool back = false;
	for (int i = 0; i < 9000 && !back; ++i) {
		sv::Local away;
		away.at = sv::vetraio::kSpawns[std::size_t(i / 1500) % 6];
		round.tick(away);
		back = round.people()[3].doing == Doing::Moves;
	}
	return good & check(back, "a body lies there for the rest of the match");
}

bool a_hunter_can_be_stunned() {
	Round round = begun(8);
	const int hunter = round.hunter_of(sv::kYou);
	for (int i = 0; i < 6; ++i) {
		sv::Local you = behind(round.player(hunter).body, false);
		you.stun = i == 5;
		round.tick(you);
	}
	bool good = check(round.player(hunter).body.doing == Doing::Stunned, "a hunter in reach cannot be stunned");
	good &= check(sv::score::count_of(round.log(), sv::kYou, sv::ScoreKind::Stun) == 1, "a stun is not paid");
	return good & check(round.player(hunter).contract == sv::kNobody, "a stunned hunter keeps the contract");
}

}  // namespace

/// Wherever one stands in a net there are enough of the living to hide among.
bool nets_hold(const Round& round) {
	bool good = true;
	for (const sv::Net& net : round.nets()) {
		for (int side = 0; side < 8; ++side) {
			const double turn = sv::kTau * side / 8.0;
			const Vec3 edge = net.at + Vec3{float(std::sin(turn)), 0.0f, float(std::cos(turn))} * float(net.radius * 0.99);
			int around = 0;
			for (const sv::Figure& one : round.people()) {
				around += one.doing == Doing::Moves && one.at.distance_to(edge) <= kTuning.suspicion.blend_pocket_radius ? 1 : 0;
			}
			good &= check(around >= kTuning.suspicion.blend_pocket_min_npc, "a net lies where nobody could hide");
		}
	}
	return good;
}

/// And whoever stands in one is hidden, among people who are told apart from the rest.
bool a_net_keeps_its_promise() {
	bool good = true;
	int seen = 0;
	for (std::uint64_t seed = 21; seed <= 23; ++seed) {
		Round round = match(seed);
		for (int i = 0; i < 300; ++i) round.tick(idle(round));
		seen += int(round.nets().size());
		good &= nets_hold(round);
	}
	good &= check(seen >= 12, "hardly any company has a net under it");
	// One of a company dies, and lies in its middle.
	Round loses = begun(6);
	const Vec3 middle = loses.nets().front().at;
	sv::Figure dies = loses.people().front();
	for (const sv::Figure& other : loses.people()) if (other.at.distance_to(middle) < dies.at.distance_to(middle)) dies = other;
	loses.tick(behind(dies, true));
	for (int i = 0; i < 40; ++i) {
		loses.tick(idle(loses));
		good &= nets_hold(loses);
	}
	good &= check(loses.people()[std::size_t(dies.id - sv::kFirstCivilian)].doing == Doing::Dies, "nobody died in the net");
	Round round = match(24);
	sv::Local you = idle(round);
	int hidden = 0;
	for (int i = 0; i < 300; ++i) {
		if (!round.nets().empty()) you.at = round.nets().front().at;
		round.tick(you);
		if (!round.player(sv::kYou).heat.blending) continue;
		int among = 0;
		for (const sv::Figure& one : round.people()) among += round.hides(one, sv::kYou) ? 1 : 0;
		good &= check(among >= kTuning.suspicion.blend_pocket_min_npc, "hidden, and among nobody");
		++hidden;
	}
	return good & check(hidden > 100, "whoever stands in a net is not hidden");
}

bool plays_a_round() {
	bool good = ways_lead_there();
	good &= the_contract_can_be_killed();
	good &= a_civilian_costs_the_contract();
	good &= smoke_holds_the_hunter();
	good &= a_second_face_is_worn();
	good &= the_street_buries_its_dead();
	good &= a_net_keeps_its_promise();
	good &= a_hunter_can_be_stunned();
	good &= the_same_seed_plays_the_same_match();
	return good & matches_hold_together();
}

}  // namespace sv_test

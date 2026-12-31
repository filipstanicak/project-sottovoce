// Holds the C++ core to the answers of the Godot build, case by case (ADR-0028).
//
//     .ci/test_unreal_core.sh
//
// Plain C++ and no engine: it runs anywhere a compiler does, which an Unreal build does not.
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "cases.h"
#include "sv/combat_rules.h"
#include "sv/compass_math.h"
#include "sv/contract_cycle.h"
#include "sv/match_clock.h"
#include "sv/suspicion_math.h"

namespace {

/// Written with nine decimals from the other build's doubles, and pow, sin and atan2 differ
/// between maths libraries in the last places. Far below anything a rule can feel.
constexpr double kClose = 2e-6;
/// A place in the district, met by a ray: single precision a hundred metres out, both sides.
constexpr double kCloseInTheDistrict = 1e-4;

using namespace sv_test;

Answers answer_tunable(const Case& c) {
	Answers found;
	sv::for_each_tunable(kTuning, [&](const char* id, double value) {
		if (c.asked.at(0) == id) found.push_back(value);
	});
	return found;
}

Answers answer_compass(const Case& c) {
	const sv::Vec3 from = c.point(0);
	const sv::Vec3 to = c.point(3);
	const double far = sv::compass::distance_to(from, to);
	return {far, sv::compass::period_for(far, kTuning.compass),
		sv::compass::cone_halfwidth_for(far, kTuning.compass),
		sv::compass::shown_bearing(from, to, c.whole(6), c.whole(7), kTuning)};
}

Answers answer_press(const Case& c) {
	const int count = c.whole(0);
	const int hunted = c.whole(1);
	const sv::Vec3 from{float(c.num(2)), 0.0f, float(c.num(3))};
	sv::RewoundWorld world;
	std::vector<int> others;
	for (int id = 1; id <= count; ++id) {
		const std::size_t at = 4 + std::size_t(id - 1) * 4;
		world.figures.push_back({id, c.point(at), float(c.num(at + 3))});
		if (id > 1) others.push_back(id);
	}
	const auto sees = [](sv::Vec3 a, sv::Vec3 b) { return (a.x > 1.0f) == (b.x > 1.0f); };
	const auto killed = sv::kill::resolve(world, 1, hunted, others, kTuning.combat, sees);
	const auto swept = sv::kill::resolve_swept(world, 1, from, hunted, kTuning.combat, sees);
	const auto stunned = sv::stun::resolve(world, 1, hunted, others, kTuning.combat);
	return {double(killed.verdict), double(killed.target), double(swept.verdict),
		double(swept.target), double(stunned.verdict), double(stunned.target)};
}

/// One match's ring lives across its lines: a deal starts it, leaving and entering change it.
Answers answer_ring(const std::string& what, const Case& c) {
	static std::unique_ptr<sv::Rng> rng;
	static std::unique_ptr<sv::ContractCycle> ring;
	if (what == "deal") {
		rng = std::make_unique<sv::Rng>(std::stoull(c.asked.at(0)));
		ring = std::make_unique<sv::ContractCycle>(kTuning.contract, rng.get());
		std::vector<int> players;
		for (int id = 1; id <= c.whole(1); ++id) players.push_back(id);
		ring->open(players);
	} else if (what == "leave") {
		ring->remove(c.whole(0));
	} else {
		ring->insert(c.whole(0), c.whole(1));
	}
	if (!ring->fault().empty()) return {};
	return Answers(ring->living().begin(), ring->living().end());
}

Answers answer_suspicion(const Case& c) {
	sv::suspicion::State s;
	s.value = c.num(0);
	s.speed = c.num(1);
	s.gait = sv::suspicion::Gait(c.whole(2));
	s.on_roof = c.whole(3) != 0;
	s.nearest_npc_distance = c.num(4);
	s.ticks_since_gain = c.whole(5);
	s.mantling = c.whole(6) != 0;
	s.blending = c.whole(7) != 0;
	s.has_stillness = c.whole(8) != 0;
	const auto tier = sv::suspicion::Tier(c.whole(9));
	return {double(sv::suspicion::sources_of(s, kTuning.suspicion)),
		sv::suspicion::integrate(s, kTuning, 1.0 / 30.0),
		double(sv::suspicion::evaluate_tier(s.value, tier, kTuning.suspicion))};
}

Answers answer_clock(const Case& c) {
	const sv::MatchTuning& rules = kTuning.match;
	return {double(sv::match_clock::remaining(sv::Phase(c.whole(0)), c.whole(1), rules)),
		double(sv::match_clock::points_of(125, c.whole(1), rules)),
		double(sv::match_clock::warning_at(rules))};
}

Answers answer(const std::string& what, const Case& c) {
	if (what == "tunable") return answer_tunable(c);
	if (what == "compass") return answer_compass(c);
	if (what == "press") return answer_press(c);
	if (what == "suspicion") return answer_suspicion(c);
	if (what == "clock") return answer_clock(c);
	if (what == "deal" || what == "leave" || what == "enter") return answer_ring(what, c);
	if (what == "yard" || what == "feel" || what == "way") return answer_traversal(what, c);
	if (what == "walk" || what == "gate" || what == "wire") return answer_gait(what, c);
	return answer_match(what, c);
}

double close_enough(const std::string& what) {
	return what == "feel" || what == "way" ? kCloseInTheDistrict : kClose;
}

bool agrees(const Answers& ours, const std::vector<std::string>& theirs, double close) {
	if (ours.size() != theirs.size() || ours.empty()) return false;
	for (std::size_t i = 0; i < ours.size(); ++i) {
		if (!(std::abs(ours[i] - std::stod(theirs[i])) <= close)) return false;
	}
	return true;
}

/// A sequence answers after every step, so the first answer that differs says where it went wrong.
void report(const std::string& line, const Case& c, const Answers& ours, double close) {
	std::cout << "DIFFERS  " << line.substr(0, 160) << "\n    " << c.answered.size() << " answers there, "
		<< ours.size() << " here";
	for (std::size_t i = 0; i < std::min(ours.size(), c.answered.size()); ++i) {
		if (std::abs(ours[i] - std::stod(c.answered[i])) <= close) continue;
		std::cout << "; first at " << i << ": " << c.answered[i] << " there, " << ours[i] << " here";
		break;
	}
	std::cout << '\n';
}

}  // namespace

int main(int argc, char** argv) {
	std::ifstream golden(argc > 1 ? argv[1] : "unreal/Tests/golden/core.txt");
	std::map<std::string, int> judged;
	int wrong = 0;
	for (const auto holds : {figure_holds, climbs_by_holds, holds_lead_up, leaps_from_hold_to_hold, faces_its_own_way,
			pays_as_the_reference, plays_a_round, walks_along, strikes_whom_it_picked, a_kill_is_a_scene, sits_on_benches, stand_ins_play_fair}) {
		wrong += holds() ? 0 : 1;
	}
	for (std::string line; std::getline(golden, line);) {
		std::istringstream words(line);
		std::string what;
		words >> what;
		Case c;
		bool after = false;
		for (std::string word; words >> word;) {
			if (word == "=") after = true;
			else (after ? c.answered : c.asked).push_back(word);
		}
		++judged[what];
		const Answers ours = answer(what, c);
		// A ring may honestly be empty; everything else must say something.
		if (ours.empty() && c.answered.empty()) continue;
		if (agrees(ours, c.answered, close_enough(what))) continue;
		if (++wrong > 20) continue;
		report(line, c, ours, close_enough(what));
	}
	for (const auto& [what, count] : judged) std::cout << what << ' ' << count << '\n';
	// A run over nothing is not a pass: each kind, and as many tunables as the core holds.
	int held = 0;
	sv::for_each_tunable(kTuning, [&](const char*, double) { ++held; });
	const char* kinds[] = {"compass", "press", "deal", "leave", "enter", "suspicion", "clock",
		"chase", "lock", "warning", "claims", "lockouts", "windows", "bonuses", "spawn", "camera",
		"rewind", "log", "walk", "gate", "wire", "feel", "way"};
	for (const char* kind : kinds) {
		if (judged[kind] == 0) { std::cout << "NOT JUDGED  " << kind << '\n'; ++wrong; }
	}
	if (judged["tunable"] != held) { std::cout << "TUNABLES  " << judged["tunable"] << " of " << held << '\n'; ++wrong; }
	std::cout << (wrong == 0 ? "core: every answer agrees\n" : "core: FAILED\n");
	return wrong == 0 ? 0 : 1;
}

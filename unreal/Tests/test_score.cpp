// WHAT A KILL AND AN ESCAPE ARE WORTH SINCE ADR-0032: the reference's list, which the Godot build
// does not pay. What the two builds agree on is in test_match.cpp.
#include <algorithm>
#include <cstdio>

#include "cases.h"
#include "sv/score.h"
#include "sv/ticks.h"

namespace sv_test {
namespace {

using sv::KillFacts;
using sv::ScoreAward;
using sv::ScoreKind;
namespace score = sv::score;

const sv::ScoringTuning& kPays = kTuning.scoring;

bool check(bool good, const char* says) {
	if (!good) std::printf("score: %s\n", says);
	return good;
}

/// What a kind was paid, or -1 for a kind that was not.
double paid(const std::vector<ScoreAward>& awards, ScoreKind kind) {
	const auto at = std::find_if(awards.begin(), awards.end(), [&](const ScoreAward& a) { return a.kind == kind; });
	return at == awards.end() ? -1.0 : at->points;
}

/// Nothing earned but the base.
KillFacts careless() {
	KillFacts kill;
	kill.killer = 1;
	kill.victim = 2;
	kill.tier = sv::suspicion::Tier::Exposed;
	return kill;
}

bool a_careless_kill_earns_none() {
	const auto awards = score::for_kill(careless(), kTuning);
	bool good = check(paid(awards, ScoreKind::Contract) == 100.0, "the base is not 100");
	for (const ScoreKind kind : {ScoreKind::FirstBlood, ScoreKind::Acrobatic, ScoreKind::Grounded, ScoreKind::Poacher,
			ScoreKind::Savior, ScoreKind::Chain}) {
		good &= check(paid(awards, kind) < 0.0, "a careless kill was paid a bonus nobody earned");
	}
	return good;
}

bool each_is_paid_for_its_own_reason() {
	KillFacts kill = careless();
	kill.first_blood = true;
	bool good = check(paid(score::for_kill(kill, kTuning), ScoreKind::FirstBlood) == 50.0, "first blood is not 50");
	kill = careless();
	kill.acrobatic = true;
	good &= check(paid(score::for_kill(kill, kTuning), ScoreKind::Acrobatic) == 100.0, "acrobatic is not 100");
	kill = careless();
	kill.grounded = true;
	good &= check(paid(score::for_kill(kill, kTuning), ScoreKind::Grounded) == 50.0, "grounded is not 50");
	kill = careless();
	kill.rival = kPays.near_radius;
	good &= check(paid(score::for_kill(kill, kTuning), ScoreKind::Poacher) == 50.0, "a rival at the radius is not near");
	kill.rival = kPays.near_radius + 0.1;
	good &= check(paid(score::for_kill(kill, kTuning), ScoreKind::Poacher) < 0.0, "a rival beyond it is");
	kill = careless();
	kill.prey = 3.0;
	good &= check(paid(score::for_kill(kill, kTuning), ScoreKind::Savior) == 50.0, "saviour is not 50");
	good &= check(paid(score::for_kill(kill, kTuning), ScoreKind::Poacher) < 0.0, "saving pays for poaching");
	return good;
}

bool an_escape_stays_warm() {
	const int warm = sv::net_ticks(kPays.chain_window, kTuning);
	sv::ScoreWindows windows;
	KillFacts kill = careless();
	const auto chained = [&](int now) {
		kill.since_escape = windows.since_escape(1, now);
		return paid(score::for_kill(kill, kTuning), ScoreKind::Chain) > 0.0;
	};
	bool good = check(!chained(50), "a kill was chained to an escape that never was");
	windows.note_escape(1, 100);
	good &= check(chained(100) && chained(100 + warm), "an escape went cold too soon");
	good &= check(!chained(101 + warm), "an escape stays warm for ever");
	windows.report_death(1);
	good &= check(!chained(110), "an escape outlived the one who made it");
	windows.note_escape(1, 100);
	windows.forget(1);
	return good & check(!chained(110), "an escape outlived the player");
}

bool shaking_off_more_pays_more() {
	const auto from = [](int hunters) { return score::for_escape(9, 1, 2, false, kPays, hunters); };
	bool good = check(from(1).size() == 1, "one hunter paid more than an escape");
	good &= check(paid(from(2), ScoreKind::Shaken) == 50.0, "two hunters are not 50 more");
	return good & check(paid(from(3), ScoreKind::Shaken) == 100.0, "three hunters are not 100 more");
}

bool a_double_takes_the_blow() {
	bool good = check(paid(score::for_lure(9, 1, 2, 4.0, kPays), ScoreKind::Lure) == kPays.lure, "a lure paid nothing");
	return good & check(score::for_lure(9, 1, 2, 10.5, kPays).empty(), "a lure paid somebody who was not there");
}

/// The five steps of a match in which one player keeps finding a new way.
bool variety_is_counted_over_the_match() {
	score::Log log;
	const auto earn = [&](ScoreKind kind, int actor = 1) { log.emplace_back(ScoreAward{9, kind, actor, 2, 50.0}, kTuning.match); };
	const auto pay = [&] {
		double sum = 0.0;
		for (const ScoreAward& award : score::for_variety(log, 1, 9, kPays)) {
			log.emplace_back(award, kTuning.match);
			sum += award.points;
		}
		return sum;
	};
	for (const ScoreKind kind : {ScoreKind::Contract, ScoreKind::Silent, ScoreKind::Patient, ScoreKind::Focus, ScoreKind::Stun,
			ScoreKind::Death, ScoreKind::Reckless, ScoreKind::Silent}) earn(kind);
	earn(ScoreKind::Escape, 3);
	bool good = check(score::kinds_earned(log, 1) == 4, "what is no bonus, or another's, was counted");
	good &= check(pay() == 0.0, "four kinds were paid");
	earn(ScoreKind::Escape);
	good &= check(pay() == 200.0, "five kinds are not 200");
	good &= check(pay() == 0.0, "the first step was paid twice");
	for (int kind = int(ScoreKind::FirstBlood); kind < int(ScoreKind::FirstBlood) + 5; ++kind) earn(ScoreKind(kind));
	good &= check(pay() == 400.0, "ten kinds are not 400");
	for (const ScoreKind kind : {ScoreKind::Chain, ScoreKind::Lure, ScoreKind::Shaken, ScoreKind::Blended, ScoreKind::Vendetta}) earn(kind);
	good &= check(pay() == 600.0, "fifteen kinds are not 600");
	return good & check(pay() == 0.0, "variety never ends");
}

bool one_kill_can_be_two_steps() {
	score::Log log;
	for (int kind = int(ScoreKind::Silent); kind <= int(ScoreKind::Poisoned); ++kind) log.emplace_back(ScoreAward{9, ScoreKind(kind), 1, 2, 50.0}, kTuning.match);
	log.emplace_back(ScoreAward{9, ScoreKind::Stun, 1, 2, 50.0}, kTuning.match);
	return check(score::for_variety(log, 1, 9, kPays).size() == 2, "ten kinds at once are not both steps");
}

bool only_a_contract_is_first_blood() {
	score::Log log;
	log.emplace_back(ScoreAward{9, ScoreKind::Stun, 1, 2, 200.0}, kTuning.match);
	bool good = check(score::nobody_has_killed(log), "a stun drew first blood");
	log.emplace_back(ScoreAward{9, ScoreKind::Contract, 3, 2, 100.0}, kTuning.match);
	return good & check(!score::nobody_has_killed(log), "first blood is drawn again and again");
}

}  // namespace

bool pays_as_the_reference() {
	bool good = a_careless_kill_earns_none();
	good &= each_is_paid_for_its_own_reason();
	good &= an_escape_stays_warm();
	good &= shaking_off_more_pays_more();
	good &= a_double_takes_the_blow();
	good &= variety_is_counted_over_the_match();
	good &= one_kill_can_be_two_steps();
	return good & only_a_contract_is_first_blood();
}

}  // namespace sv_test

// One recorded case, and who answers it. See test_core.cpp.
#pragma once

#include <string>
#include <vector>

#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv_test {

inline const sv::Tuning kTuning;

using Answers = std::vector<double>;

struct Case {
	std::vector<std::string> asked;
	std::vector<std::string> answered;

	double num(std::size_t i) const { return std::stod(asked.at(i)); }
	int whole(std::size_t i) const { return std::stoi(asked.at(i)); }
	bool yes(std::size_t i) const { return whole(i) != 0; }
	sv::Vec3 point(std::size_t i) const { return {float(num(i)), float(num(i + 1)), float(num(i + 2))}; }
	sv::Vec3 on_ground(std::size_t i) const { return {float(num(i)), 0.0f, float(num(i + 1))}; }
	/// Of a sequence: four numbers a step.
	std::size_t steps() const { return asked.size() / 4; }
};

/// What a match remembers: test_match.cpp. Empty for a kind it does not know.
Answers answer_match(const std::string& what, const Case& c);
/// A pawn's feet: test_gait.cpp.
Answers answer_gait(const std::string& what, const Case& c);
/// Over, up and down, in the district itself: test_traversal.cpp.
Answers answer_traversal(const std::string& what, const Case& c);
/// How a figure is drawn on its way, which the reference has no answer to: test_figure.cpp.
bool figure_holds();
/// Hand over hand, which it does not know either: test_holds.cpp, and over the whole district
/// test_holds_routes.cpp.
bool climbs_by_holds();
bool holds_lead_up();
/// And through the air from one to the next: test_leaps.cpp.
bool leaps_from_hold_to_hold();
/// A body turns to where it goes: test_facing.cpp.
bool faces_its_own_way();
/// What the reference pays for and the Godot build does not: test_score.cpp.
bool pays_as_the_reference();
/// A whole match by stand-ins: test_round.cpp.
bool plays_a_round();
bool walks_along();
/// And only whom one has picked out is struck: test_lock.cpp.
bool strikes_whom_it_picked();
/// A kill is one scene for everybody who sees it: test_duel.cpp.
bool a_kill_is_a_scene();
/// Who sits where, and what a bench is worth: test_benches.cpp.
bool sits_on_benches();
/// They can be fooled, and patience beats them.
bool stand_ins_play_fair();

}  // namespace sv_test

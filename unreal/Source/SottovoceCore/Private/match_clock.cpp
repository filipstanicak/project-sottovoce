#include "sv/match_clock.h"

#include <algorithm>

namespace sv::match_clock {

int ticks_of(double seconds, const MatchTuning& rules) {
	return round_to_int(seconds * std::max(rules.tick_rate, 1.0));
}

int duration_ticks(Phase phase, const MatchTuning& rules) {
	switch (phase) {
		case Phase::Warmup: return ticks_of(rules.lobby_countdown, rules);
		case Phase::Active: return ticks_of(rules.duration - rules.finalphase_duration, rules);
		case Phase::Final: return ticks_of(rules.finalphase_duration, rules);
		case Phase::Results: return ticks_of(rules.results_duration, rules);
		case Phase::Lobby: break;
	}
	return kNoClock;
}

int final_opens_at(const MatchTuning& rules) { return duration_ticks(Phase::Active, rules); }

int warning_at(const MatchTuning& rules) {
	return final_opens_at(rules) - ticks_of(rules.finalphase_warning, rules);
}

int remaining(Phase phase, int phase_elapsed, const MatchTuning& rules) {
	const int total = duration_ticks(phase, rules);
	if (total == kNoClock) return kNoClock;
	const int to_come = phase == Phase::Active ? duration_ticks(Phase::Final, rules) : 0;
	return std::max(total - phase_elapsed + to_come, 0);
}

double multiplier_at(int tick, const MatchTuning& rules) {
	return tick >= final_opens_at(rules) ? rules.finalphase_mult : 1.0;
}

int points_of(double base, int tick, const MatchTuning& rules) {
	return round_to_int(round_to_int(base) * multiplier_at(tick, rules));
}

}  // namespace sv::match_clock

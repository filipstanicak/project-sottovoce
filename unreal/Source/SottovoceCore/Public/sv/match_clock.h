// Eight minutes, in ticks, and which part of them this is.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv {

enum class Phase { Lobby, Warmup, Active, Final, Results };

namespace match_clock {

inline constexpr int kNoClock = -1;

SV_API int ticks_of(double seconds, const MatchTuning& rules);
SV_API int duration_ticks(Phase phase, const MatchTuning& rules);
SV_API int final_opens_at(const MatchTuning& rules);
SV_API int warning_at(const MatchTuning& rules);

/// What the HUD counts down. During Active it includes the final phase still to come.
SV_API int remaining(Phase phase, int phase_elapsed, const MatchTuning& rules);

/// Frozen into a score event at its own tick, never asked for later.
SV_API double multiplier_at(int tick, const MatchTuning& rules);

/// What one event is worth. Rounded once, here.
SV_API int points_of(double base, int tick, const MatchTuning& rules);

}  // namespace match_clock
}  // namespace sv

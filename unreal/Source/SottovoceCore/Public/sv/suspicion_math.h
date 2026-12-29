// SPEED IS SPENT ANONYMITY, in numbers. GDD-03 sections 3 and 4.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv::suspicion {

enum class Tier { Anonymous, Noticed, Exposed };

/// What the feet are doing, as far as suspicion cares.
enum class Gait { Calm, Run, Sprint, Climb, Vault };

/// Bits, because sources add up and the HUD names each one. Append only: they travel.
enum Source : int { kNone = 0, kSprint = 1, kRoof = 2, kClimb = 4, kOpen = 8, kRun = 16 };

struct State {
	double value = 0.0;
	double speed = 0.0;
	Gait gait = Gait::Calm;
	bool on_roof = false;
	double nearest_npc_distance = kInf;
	int ticks_since_gain = 0;
	bool mantling = false;
	bool blending = false;
	bool has_stillness = false;
};

/// A source that pays nothing is not listed (ADR-0020): the HUD must not name it.
SV_API int sources_of(const State& s, const SuspicionTuning& t);
SV_API double rate(int sources, const SuspicionTuning& t);

/// One step. A blend overrides gain and decay both: a fixed time from anywhere to nothing.
SV_API double integrate(const State& s, const Tuning& t, double dt);

/// With hysteresis, so a value resting on a border does not flicker.
SV_API Tier evaluate_tier(double value, Tier current, const SuspicionTuning& t);

}  // namespace sv::suspicion

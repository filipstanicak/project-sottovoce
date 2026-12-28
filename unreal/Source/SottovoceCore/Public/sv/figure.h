// WHAT A FIGURE IS SEEN DOING on its way over, up or down. For drawing alone: nothing in here
// decides anything, and no rule may read it.
//
// The clips are played by PLACE and not by the clock, so a hand stays where it took hold however
// long the climb lasts. They are made by tools/blender/moves.py, which has the same two lengths.
#pragma once

#include "sv/pawn.h"
#include "sv/tuning.gen.h"

namespace sv::figure {

/// Metres of wall in one round of the climb.
inline constexpr double kReach = 0.90;
/// Metres of wall left when the last pull-up begins.
inline constexpr double kLastPull = 1.30;
/// The share of the last pull-up that still goes up; the rest goes in over the edge.
inline constexpr double kPullShare = 0.60;

enum class Act { None, Climb, TopOut, Vault, Air, Land };

struct Acting {
	Act act = Act::None;
	/// How far through the clip, 0 to 1.
	double part = 0.0;
	/// Where it faces: along its way while it is on one, or it would turn round on the wall
	/// with its player's view.
	double yaw = 0.0;
};

SV_API Acting acting(const Pawn& pawn, const Tuning& t);

}  // namespace sv::figure

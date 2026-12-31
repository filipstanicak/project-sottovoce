// WHAT A FIGURE IS SEEN DOING on its way over, up or down. For drawing alone: nothing in here
// decides anything, and no rule may read it.
//
// The clips are played by PLACE and not by the clock, so a hand stays where it took hold however
// long the climb lasts. They are made by tools/blender/moves.py, which has the same two lengths.
#pragma once

#include "sv/crowd.h"
#include "sv/pawn.h"
#include "sv/tuning.gen.h"

namespace sv::figure {

/// Metres of wall in one round of the climb.
inline constexpr double kReach = 0.90;
/// Metres of wall left when the last pull-up begins.
inline constexpr double kLastPull = 1.30;
/// Off a wall further than this the feet find nothing to push against, and hang.
inline constexpr double kFeetReach = 0.35;
/// Falling faster than this, in metres a second, it is no jump any more: the arms go looking for hold.
inline constexpr double kPlunges = 6.5;
/// Metres of air in one round of that.
inline constexpr double kPlungeRound = 6.0;
/// The share of the last pull-up that still goes up; the rest goes in over the edge.
inline constexpr double kPullShare = 0.60;

enum class Act { None, Climb, TopOut, Vault, Air, Land, Hang, LeapUp, LeapLeft, LeapRight, WallRun, Plunge,
	Kill, Stun, Die, Fall, Rise, Talk, Cough, SitDown, Sit, StandUp };

struct Acting {
	Act act = Act::None;
	/// How far through the clip, 0 to 1.
	double part = 0.0;
	/// Where it faces: along its way while it is on one, or it would turn round on the wall
	/// with its player's view.
	double yaw = 0.0;
	/// Of a kill, which one: sv/duel.h.
	int scene = 0;
};

SV_API Acting acting(const Pawn& pawn, const Tuning& t);
/// The same for a blow and what it does, `now` ticks into the round.
SV_API Acting acting(const Figure& body, double now, const Tuning& t);
/// Whether it lies on the ground, `now` ticks into the round: stunned, and not getting up yet.
SV_API bool lies(const Figure& body, double now, const Tuning& t);

/// Where the wrists are while there is something to hold. A clip cannot know how high the next
/// sill is, so the arms are bent to these places after it.
struct Hands {
	Vec3 left;
	Vec3 right;
	/// How firmly each is there: 0 leaves it where the clip has it.
	double left_holds = 0.0;
	double right_holds = 0.0;
};

SV_API Hands hands(const Pawn& pawn, const Tuning& t);

}  // namespace sv::figure

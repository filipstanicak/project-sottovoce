// WHAT A HAND CAN TAKE HOLD OF: sills, courses, grilles, pipes, creepers, hanging cloths. ADR-0029.
//
// A wall is climbed from one of these to the next and never by its own face. Where they are comes
// from the makers of the houses themselves (vetraio_holds.gen.h), so there is no hold that cannot
// be seen, and hands that are drawn on one are drawn where the rule has them.
#pragma once

#include <span>

#include "sv/pawn.h"
#include "sv/solids.h"
#include "sv/tuning.gen.h"

namespace sv {

/// A line along the outermost edge a hand closes on. One end may be the other.
struct Hold {
	Vec3 from;
	Vec3 to;
	/// Away from the wall, and how far off it the edge is.
	Vec3 out;
	float proud;
	/// How high one stands having climbed over it. Below everything when there is nothing up there.
	float top = kNoTop;

	static constexpr float kNoTop = -1000.0f;
};

using Holds = std::span<const Hold>;

namespace holds {

/// The body of a grown figure hanging from its hands. The poses are made to the same two lengths
/// (tools/blender/moves.py), so moving one here alone would leave the hands beside the hold.
inline constexpr double kHang = 1.86;
inline constexpr double kOffTheHold = 0.44;

/// Where the feet of somebody hanging there are.
SV_API Vec3 body_at(const Grip& grip);

/// The hold to take from where the pawn stands or falls, if any.
SV_API Grip first(const Pawn& pawn, Solids solids, Holds all, const MovementTuning& m);

/// What can be reached from the hold the pawn hangs on. Written into its probe.
SV_API void around(const Pawn& pawn, Solids solids, Holds all, const MovementTuning& m, Probe& probe);

}  // namespace holds
}  // namespace sv

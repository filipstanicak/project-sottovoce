// THROUGH THE AIR, from a wall or at one: a leap to a hold, or off the wall and down. ADR-0030.
//
// The way is a throw's: gravity says how long it takes, and nobody steers it. Where it ends is
// known when the feet leave, so a replay flies the same way.
#pragma once

#include "sv/pawn.h"
#include "sv/solids.h"
#include "sv/tuning.gen.h"

namespace sv::leaps {

/// Sets out for a hold. The body goes a little higher than the hold needs and comes down to it.
void to_a_hold(Pawn& pawn, const Grip& grip);

/// Pushes off the wall, to come down where the feelers said.
void off_the_wall(Pawn& pawn, Vec3 down_at, const MovementTuning& m);

SV_API int flight_ticks(const Pawn& pawn, const Tuning& t);

/// Where the body is after `state_timer` steps of it.
Vec3 body(const Pawn& pawn, const Tuning& t);

/// Where somebody comes down who pushes off that way. A wall in the way stops them, and they
/// fall along it.
SV_API Landing landing(Solids solids, Vec3 from, Vec3 way, const MovementTuning& m);

}  // namespace sv::leaps

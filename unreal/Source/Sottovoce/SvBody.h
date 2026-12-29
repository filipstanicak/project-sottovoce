// Moves a pawn's body through the district: the part of a step the core cannot do, because it
// has no world. Its own sweep and not the engine's character movement: a step is replayed
// during reconciliation, and must give the same answer the second time.
#pragma once

#include "CoreMinimal.h"
#include "sv/gait.h"

class UWorld;

/// Solid district and nothing else: no figure, no dressing.
inline constexpr ECollisionChannel SvWorldChannel = ECC_GameTraceChannel1;
/// Carts, stalls and pots, which the core's own district does not hold. They stop a body and no camera.
inline constexpr ECollisionChannel SvThingChannel = ECC_GameTraceChannel2;

namespace SvBody
{
	inline constexpr double Radius = 35.0;
	inline constexpr double HalfHeight = 90.0;

	/// Position, velocity and footing after `Dt`. The pawn's position is its feet.
	void Move(const UWorld& World, sv::Pawn& Pawn, double Dt);
}

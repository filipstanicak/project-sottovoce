// ON THE WALL: from one hold to the next, by the arms or through the air. ADR-0029 and ADR-0030.
#pragma once

#include "sv/pawn.h"
#include "sv/tuning.gen.h"

namespace sv::climbing {

/// Both hands to this hold, and the body after them: a pull, or a leap where a pull is too short.
void take(Pawn& pawn, const Grip& grip);

/// One step of somebody who hangs, or is on the way from one hold to the next.
PawnState step(Pawn& pawn, const Command& command, const Tuning& t);

}  // namespace sv::climbing

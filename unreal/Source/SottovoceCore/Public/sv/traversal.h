// OVER, UP AND DOWN: vault, mantle, climb, drop, gap jump and the caught ledge. GDD-02 section 7.
//
// Planned once from what the feelers found, then followed step by step. The body is carried
// along the plan and not pushed by it, so a replay passes through the same places.
#pragma once

#include "sv/holds.h"
#include "sv/pawn.h"
#include "sv/solids.h"
#include "sv/tuning.gen.h"

namespace sv::traversal {

/// Feels ahead of the pawn. Before the step, never inside it.
SV_API Probe look(const Pawn& pawn, Solids solids, const MovementTuning& m);
/// The same where a wall is climbed by what is on it (ADR-0029).
SV_API Probe look(const Pawn& pawn, Solids solids, Holds all, const MovementTuning& m);

SV_API Manoeuvre classify(const Pawn& pawn, const MovementTuning& m);

/// Counts the forgiveness of a press made too early and of a ledge caught too late.
void tick(Pawn& pawn, const Command& command, const Tuning& t);

/// Spends a waiting press: plans the way and answers the state for it, or hops and stays. A jump
/// at a wall takes hold of it without a second press.
PawnState resolve(Pawn& pawn, const Command& command, const Tuning& t);

/// One step along the plan. Answers the state to go to, or the one it is in.
PawnState follow(Pawn& pawn, const Command& command, const Tuning& t);

/// How many steps a drop or a leap is in the air.
int flight_ticks(const Pawn& pawn, const Tuning& t);

/// True while the plan and not the physics says where the pawn is.
SV_API bool drives_position(PawnState state);

}  // namespace sv::traversal

// HOW A PAWN MOVES: what the feet are asked for, and how fast they get there. GDD-02 sections 2-3.
//
// Replayed during reconciliation, so it is deterministic: no clock, no world, nothing but its
// arguments. The world comes in before a step, as what the feelers found (traversal.h), and
// after it, when whoever owns the body moves it.
#pragma once

#include "sv/api.h"
#include "sv/pawn.h"
#include "sv/tuning.gen.h"

namespace sv {

namespace gait {

/// One step: walking, or being carried over something along a planned way.
SV_API void step(Pawn& pawn, const Command& command, double dt, const Tuning& t);

/// Where the body turns: with the view, or along its way while a group walks it.
SV_API double facing(const Pawn& pawn, const Command& command);

/// Where a body that faces its own way is turned after `dt`: toward the stick, at the pace of a
/// turn; along a planned way or to the wall it hangs on; and standing, wherever it was left.
/// Asked BEFORE a step and before its feelers, which reach out the way the body faces.
SV_API double turned(const Pawn& pawn, const Command& command, double dt, const MovementTuning& m);

/// The field of view follows the STATE, never the velocity: it is feedback for a decision.
SV_API double wanted_fov(PawnState state, bool scanning, bool motion_reduction, const CameraTuning& t);
SV_API double step_fov(double current, double wanted, double dt, const CameraTuning& t);

}  // namespace gait

/// One button for two speeds: held it runs, tapped and held again it sprints.
class SV_API SpeedGate {
public:
	enum class Want { None, Run, Sprint };
	Want update(bool pressed, const Tuning& t);

private:
	int since_press_ = -1;
	int since_release_ = -1;
	bool held_ = false;
	Want want_ = Want::None;
};

/// What the wire can carry, applied before the pawn is moved: the prediction and the server must
/// be given the same numbers.
SV_API Command quantised(Command command);

}  // namespace sv

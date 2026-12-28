// TWO TICK DOMAINS, AND MIXING THEM HALVES A DURATION. A decision happens at the 30 Hz net
// tick; the pawn is integrated at the 60 Hz input rate. Systems compare integers, never
// accumulated floats.
#pragma once

#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv {

inline int net_ticks(double seconds, const Tuning& t) { return round_to_int(seconds * t.net.server_tick); }

/// For anything counted inside a pawn state's step.
inline int step_ticks(double seconds, const Tuning& t) { return round_to_int(seconds * t.net.client_input_rate); }

}  // namespace sv

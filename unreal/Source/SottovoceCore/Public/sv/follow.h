// WALKED ALONG BY A COMPANY (US-0107): what somebody holding the stick perfectly would press, so
// that the server judges it as it judges any other command. The reference build's
// group_follow_steer.gd.
#pragma once

#include "sv/crowd.h"
#include "sv/pawn.h"

namespace sv::follow {

/// Is there a hand on the controls? Looking round is none.
SV_API bool hands_on(const Command& command);
/// `asked` with the walking filled in, for a body at `here` whose place was measured `lead` seconds ago.
SV_API Command steer(const Command& asked, Vec3 here, const Slot& slot, double lead, const Tuning& t);

}  // namespace sv::follow

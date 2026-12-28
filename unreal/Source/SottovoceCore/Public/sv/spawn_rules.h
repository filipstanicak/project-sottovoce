// WHERE A PLAYER COMES BACK: away from who killed them, and beside nobody. GDD-05 section 2.7.
#pragma once

#include <optional>
#include <vector>

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/rng.h"
#include "sv/tuning.gen.h"

namespace sv::spawn {

/// The points that keep both distances.
SV_API std::vector<int> candidates(const std::vector<Vec3>& points, std::optional<Vec3> killer_at,
	const std::vector<Vec3>& others, const ContractTuning& t);

/// When no point is legal, the farthest from the killer, or from everybody. -1 without points.
SV_API int choose(const std::vector<Vec3>& points, std::optional<Vec3> killer_at, const std::vector<Vec3>& others,
	const ContractTuning& t, Rng* rng);

}  // namespace sv::spawn

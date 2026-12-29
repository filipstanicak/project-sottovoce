// THE SOLID WORLD AS THE RULES KNOW IT: upright boxes, the same on every machine. A ray is cast
// here and not by an engine, so the server, a client and a replay cannot disagree about it.
#pragma once

#include <optional>
#include <span>

#include "sv/api.h"
#include "sv/maths.h"

namespace sv {

/// Upright. `at` is the middle.
struct Box {
	const char* name;
	Vec3 at;
	Vec3 size;
};

using Solids = std::span<const Box>;

struct RayHit {
	Vec3 at;
	Vec3 normal;
};

/// The first face met on the way. A box the ray starts inside is not met at all.
SV_API std::optional<RayHit> cast_ray(Solids solids, Vec3 from, Vec3 to);

/// Whether the point lies in one of them.
SV_API bool covered(Solids solids, Vec3 at);

}  // namespace sv

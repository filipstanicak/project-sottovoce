// WHETHER A PRESS LANDS, decided against the rewound world. ADR-0010, GDD-03 section 10.
//
// No signature here takes the live match, so a present-tense version of these checks cannot be
// written. And nothing reads the victim's yaw: killing somebody who faces away is the intended
// patient play (ASM-0010). Refusals are ordered as in the reference build: their order travels.
#pragma once

#include <functional>
#include <vector>

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv {

inline constexpr int kNobody = 0;

/// Everybody as they stood at the tick the presser saw.
struct SV_API RewoundWorld {
	struct Figure { int id; Vec3 at; float yaw; };
	std::vector<Figure> figures;

	const Figure* find(int id) const;
};

/// Does solid geometry leave the line open? Detection owns the one query; unset means open.
using ClearLine = std::function<bool(Vec3, Vec3)>;

namespace kill {

enum class Verdict {
	Allowed, NoContract, WrongTarget, NoTarget, OutOfRange, OutOfCone, InCinderfall, LostContest,
	Busy, LockedOut, TargetConcealed, TargetProtected, OutOfSight
};

struct Ruling { Verdict verdict; int target; };

/// The range is the straight line and the cone is horizontal: they are different questions.
SV_API double reach(const CombatTuning& t);
SV_API bool within_cone(Vec3 from, double yaw, Vec3 at, const CombatTuning& t);
SV_API bool in_reach(Vec3 from, Vec3 at, const CombatTuning& t);

/// `contract` is the ANNOUNCED contract; `others` is every other living player.
SV_API Ruling resolve(const RewoundWorld& world, int killer, int contract, const std::vector<int>& others,
	const CombatTuning& t, const ClearLine& sees = {});

/// A Lunge arrives along a corridor, not in a cone: judged over the whole dash from `from`.
SV_API Ruling resolve_swept(const RewoundWorld& world, int killer, Vec3 from, int contract,
	const CombatTuning& t, const ClearLine& sees = {});

/// A press the game was never going to hear is not charged for.
SV_API bool costs_suspicion(Verdict v);

}  // namespace kill

namespace stun {

enum class Verdict {
	Allowed, NoPursuer, TooCalm, WrongTarget, NoTarget, OutOfRange, OutOfCone, TargetCommitted,
	Busy, TargetConcealed, TargetProtected
};

struct Ruling { Verdict verdict; int target; };

/// Longer than the kill's, and that is a design law: never weaken it (never-do 13).
SV_API double reach(const CombatTuning& t);
SV_API bool within_cone(Vec3 from, double yaw, Vec3 at, const CombatTuning& t);

/// No sight gate, deliberately (ADR-0015).
SV_API Ruling resolve(const RewoundWorld& world, int stunner, int pursuer, const std::vector<int>& others,
	const CombatTuning& t);

SV_API bool costs_the_stunner(Verdict v);

}  // namespace stun
}  // namespace sv

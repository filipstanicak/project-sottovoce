// ONE BODY IN THE STREET, whoever it belongs to: nothing in here says whether that is a player's.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"

namespace sv {

/// What a body is busy with. Moves is walking, running and standing alike.
enum class Doing { Moves, Kills, Stuns, Stunned, Dies, Away, Chokes };

/// On the way to a seat, turning round before it, on it, and getting up from it.
enum class Sitting { None, Goes, Turns, Sits, Rises };

struct Figure {
	int id = 0;
	/// 0 to 5 are the personas, the rest the trades no player wears.
	int face = 0;
	bool player = false;
	Vec3 at;
	double yaw = 0.0;
	double pace = 0.0;
	Doing doing = Doing::Moves;
	/// The tick it began.
	int since = 0;
	/// Who fell to it, or whom it fell to.
	int victim = 0;
	/// Which scene that is, for both of them the same (sv/duel.h).
	int scene = 0;
	/// Ticks before `since` that it began with a leap from above, and where from (ADR-0039).
	int lead = 0;
	Vec3 leaves;
	/// Where a blow is struck from: one step up to the other.
	Vec3 steps_to;
	/// Whom the two of them look at: a hand on the shoulder turns the other one round.
	double turns_to = 0.0;
	/// Has the word while its company stands together. The others listen.
	bool talks = false;
	/// The seat it goes to, has or gets up from (sv/benches.h), and since when.
	int seat = -1;
	Sitting sitting = Sitting::None;
	int sat = 0;
};

inline constexpr int kPersonas = 6;
inline constexpr int kFaces = 11;
inline constexpr int kFirstCivilian = 100;

/// The way a body turns: the short one, `most` radians of it.
SV_API double turn_to(double from, double to, double most);

/// A place in which whoever stands is hidden, on the ground.
struct Net {
	Vec3 at;
	double radius = 0.0;
};

}  // namespace sv

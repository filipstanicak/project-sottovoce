#include "sv/leaps.h"

#include <algorithm>

#include "sv/holds.h"
#include "sv/ticks.h"

namespace sv::leaps {
namespace {

constexpr double kOverTheHold = 0.05;  // Up: the hands close as the body stops rising.
constexpr double kLeastRise = 0.35;    // Aside: no throw is flat.
constexpr double kLongestFall = 5.0;   // Seconds.
constexpr double kLook = 0.05;

Vec3 up(double by) { return {0.0f, float(by), 0.0f}; }
double flat(Vec3 a, Vec3 b) { return std::hypot(double(b.x) - a.x, double(b.z) - a.z); }

double seconds(const Pawn& p) {
	const double rise = std::max(p.peak_y - p.way_from.y, 0.0);
	const double fall = std::max(p.peak_y - p.way_to.y, 0.0);
	return std::sqrt(2.0 * rise / kGravity) + std::sqrt(2.0 * fall / kGravity);
}

bool in_the_way(Solids solids, Vec3 from, Vec3 to) {
	for (const double height : {0.4, 1.0, 1.7}) {
		if (covered(solids, to + up(height)) || cast_ray(solids, from + up(height), to + up(height))) return true;
	}
	return false;
}

}  // namespace

void to_a_hold(Pawn& pawn, const Grip& grip) {
	pawn.manoeuvre = Manoeuvre::Leap;
	pawn.grip_before = pawn.grip;
	pawn.grip = grip;
	pawn.way_from = pawn.position;
	pawn.way_to = holds::body_at(grip);
	pawn.peak_y = std::max(pawn.way_to.y + kOverTheHold, pawn.way_from.y + kLeastRise);
	pawn.state_timer = 0;
	pawn.grounded = false;
	pawn.hold_magnet = 0;
}

void off_the_wall(Pawn& pawn, Vec3 down_at, const MovementTuning& m) {
	pawn.manoeuvre = Manoeuvre::Leap;
	pawn.grip_before = pawn.grip;
	pawn.grip = {};
	pawn.way_from = pawn.position;
	pawn.way_to = down_at;
	pawn.peak_y = pawn.position.y + m.gapjump_launch * m.gapjump_launch / (2.0 * kGravity);
	pawn.state_timer = 0;
}

int flight_ticks(const Pawn& pawn, const Tuning& t) { return std::max(step_ticks(seconds(pawn), t), 1); }

Vec3 body(const Pawn& pawn, const Tuning& t) {
	const double whole = seconds(pawn);
	const double now = whole * std::min(double(pawn.state_timer) / flight_ticks(pawn, t), 1.0);
	const double launch = std::sqrt(2.0 * kGravity * std::max(pawn.peak_y - pawn.way_from.y, 0.0));
	const double over = flat(pawn.way_from, pawn.way_to);
	// To a hold as evenly as can be; off the wall at a run, until something is in the way.
	const double gone = pawn.grip.found ? now / std::max(whole, 0.001) : std::min(t.movement.run * now / std::max(over, 0.001), 1.0);
	const Vec3 line = pawn.way_from + (pawn.way_to - pawn.way_from) * float(gone);
	return {line.x, float(pawn.way_from.y + launch * now - 0.5 * kGravity * now * now), line.z};
}

Landing landing(Solids solids, Vec3 from, Vec3 way, const MovementTuning& m) {
	Vec3 at = from;
	double gone = 0.0;
	bool stopped = false;
	for (double now = kLook; now < kLongestFall; now += kLook) {
		const double height = m.gapjump_launch * now - 0.5 * kGravity * now * now;
		const double further = stopped ? gone : m.run * now;
		Vec3 to = from + way * float(further) + up(height);
		if (to.y < at.y) {
			// A step's height above the feet, or an edge that is just reached counts as a wall.
			const auto floor = cast_ray(solids, {to.x, at.y + 0.3f, to.z}, to);
			if (floor && floor->normal.y > 0.5f) return {true, floor->at};
		}
		if (!stopped && in_the_way(solids, at, to)) {
			stopped = true;
			to = from + way * float(gone) + up(height);
		}
		if (!stopped) gone = further;
		at = to;
	}
	return {};
}

}  // namespace sv::leaps

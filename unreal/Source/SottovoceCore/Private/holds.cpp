#include "sv/holds.h"

#include <algorithm>
#include <optional>

#include "sv/camera_arm.h"
#include "sv/leaps.h"

namespace sv::holds {
namespace {

constexpr double kStride = 0.50;         // Along one hold, hand over hand.
constexpr double kLeast = 0.20;          // Nearer than this is where the hands already are.
constexpr double kHandsApart = 0.20;     // From the middle, on something wide enough.
constexpr double kOneOverTheOther = 0.24;  // On something upright.
constexpr double kInwards = 0.50;        // How far past an edge one stands up.
constexpr double kMostInOrOut = 1.0;     // Under a balcony's edge the hands go this far out.
constexpr double kAtChest = 1.2;
constexpr double kFurther = 0.30;        // Past the near end of what is leapt to, or half a hand misses it.
constexpr double kLeastLeap = 0.75;      // Aside. Nearer than this is hand over hand.
constexpr double kMostDown = 1.2;        // How much lower than it began a leap aside may end.

Vec3 up(double by) { return {0.0f, float(by), 0.0f}; }
double flat(Vec3 v) { return std::sqrt(double(v.x) * v.x + double(v.z) * v.z); }
/// To the right hand of somebody who faces the wall.
Vec3 rightwards(Vec3 out) { return {out.z, 0.0f, -out.x}; }

/// The place on the line that is nearest to a point.
Vec3 nearest(const Hold& hold, Vec3 to) {
	const Vec3 line = hold.to - hold.from;
	const double size = line.dot(line);
	if (size < 1e-6) return hold.from;
	return hold.from + line * float(clamp((to - hold.from).dot(line) / size, 0.0, 1.0));
}

Grip grip_on(const Hold& hold, Vec3 at) {
	Grip g;
	g.found = true;
	g.at = at;
	g.out = hold.out;
	g.proud = hold.proud;
	const Vec3 line = hold.to - hold.from;
	if (std::abs(double(line.y)) > flat(line)) {
		g.left = at;
		g.right = nearest(hold, at - up(kOneOverTheOther));
	} else {
		const Vec3 aside = rightwards(hold.out) * float(kHandsApart);
		g.left = nearest(hold, at - aside);
		g.right = nearest(hold, at + aside);
	}
	if (hold.top != Hold::kNoTop) {
		g.onto = at - hold.out * float(hold.proud + kInwards);
		g.onto.y = hold.top;
		g.rim = true;
	}
	return g;
}

/// Room for the body there, and nothing solid on the way.
bool clear(Solids solids, Vec3 from, const Grip& g) {
	const Vec3 to = body_at(g);
	if (cast_ray(solids, from + up(kAtChest), to + up(kAtChest))) return false;
	for (const double height : {0.4, 1.0, 1.7}) {
		if (covered(solids, to + up(height))) return false;
	}
	return true;
}

/// An edge is only one to climb over if there is something behind it to stand on.
void check_the_top(Solids solids, Grip& g) {
	if (!g.rim) return;
	const auto floor = cast_ray(solids, g.onto + up(0.5), g.onto - up(0.3));
	g.rim = floor && std::abs(floor->at.y - g.onto.y) < 0.15f && !covered(solids, g.onto + up(kAtChest));
	if (g.rim) g.onto.y = floor->at.y;
}

struct Search {
	const Pawn& pawn;
	Solids solids;
	Holds all;
	const MovementTuning& m;

	/// The next hold that way: the nearest, and rather straight on than askew.
	Grip next(Vec3 way, double reach) const {
		const Vec3 here = body_at(pawn.grip);
		const Vec3 aside = rightwards(pawn.grip.out);
		const bool upright = way.y != 0.0f;
		Grip best;
		double least = kInf;
		for (const Hold& hold : all) {
			Vec3 at = nearest(hold, pawn.grip.at + way * float(kStride));
			// To the very end rather than a hand's breadth short of it, where nothing is in reach.
			for (const Vec3 end : {hold.from, hold.to}) {
				if ((end - at).dot(way) > 0.0f && at.distance_to(end) < kLeast) at = end;
			}
			if (pawn.grip.at.distance_to(at) > reach + kMostInOrOut) continue;
			Grip g = grip_on(hold, at);
			const Vec3 by = body_at(g) - here;
			const double along = by.dot(way);
			const double askew = upright ? std::abs(by.dot(aside)) : std::abs(double(by.y));
			const double in_or_out = std::abs(double(by.dot(pawn.grip.out)));
			// Round a corner the body goes further than the hands do.
			const bool corner = hold.out.dot(pawn.grip.out) < 0.5f;
			if (along < (corner ? 0.01 : kLeast) || along > reach) continue;
			if (askew > m.traverse_magnet_radius || in_or_out > kMostInOrOut) continue;
			if (hold.out.dot(pawn.grip.out) < -0.5f || (corner && upright)) continue;
			const double cost = along + 2.0 * askew + 0.5 * in_or_out;
			if (cost >= least || !clear(solids, here, g)) continue;
			best = g;
			least = cost;
		}
		check_the_top(solids, best);
		return best;
	}

	/// What a leap that way ends at. Up it is the highest thing in reach. Aside it is the next
	/// thing along, and only if there is none as far along the same one as a leap goes.
	Grip leap(Vec3 way, double reach) const {
		const bool upright = way.y != 0.0f;
		Grip best;
		double most = -kInf;
		const auto weigh = [&](const Hold& hold, Vec3 at, double worth) {
			const Grip g = grip_on(hold, at);
			const Vec3 by = body_at(g) - body_at(pawn.grip);
			const double along = by.dot(way);
			const double askew = upright ? std::abs(double(by.dot(rightwards(pawn.grip.out)))) : std::abs(double(by.y));
			if (along < (upright ? kLeast : kLeastLeap) || along > reach) return;
			if (askew > (!upright && by.y < 0.0f ? kMostDown : double(m.traverse_magnet_radius))) return;
			if (std::abs(double(by.dot(pawn.grip.out))) > kMostInOrOut) return;
			const double score = worth + (upright ? along : -along) - 2.0 * askew;
			if (score <= most || !clear(solids, body_at(pawn.grip), g)) return;
			best = g;
			most = score;
		};
		for (const Hold& hold : all) {
			const Vec3 near_end = nearest(hold, pawn.grip.at);
			if (near_end.distance_to(pawn.grip.at) > reach + kMostInOrOut || hold.out.dot(pawn.grip.out) < 0.5f) continue;
			const Vec3 far_end = nearest(hold, pawn.grip.at + way * float(reach - kLeast));
			weigh(hold, upright ? far_end : nearest(hold, near_end + way * float(kFurther)), 0.0);
			if (!upright) weigh(hold, far_end, -100.0);
		}
		check_the_top(solids, best);
		return best;
	}
};

/// How high a hold may be for somebody who jumps at the wall from the ground, wherever in the
/// jump they come to it: the last of the height is a step up the wall.
double highest(const Pawn& pawn, Solids solids, const MovementTuning& m) {
	const bool runs = pawn.state == PawnState::Run || pawn.state == PawnState::Sprint;
	const double from_ground = runs ? m.hold_first_running : m.hold_first;
	if (pawn.grounded) return from_ground;
	const double in_the_air = kHang + m.traverse_magnet_radius;
	if (!pawn.hopped || pawn.state == PawnState::Drop) return in_the_air;
	const auto ground = cast_ray(solids, pawn.position + up(0.1), pawn.position - up(m.hold_first));
	return ground ? std::max(in_the_air, from_ground - (double(pawn.position.y) - ground->at.y)) : in_the_air;
}

/// The bare top of a wall is an edge like any other, whatever has been built on its face.
std::optional<Hold> own_edge(const Pawn& pawn, Solids solids, const MovementTuning& m) {
	const Vec3 from = pawn.position + up(m.probe_height_chest);
	const auto face = cast_ray(solids, from, from + camera_arm::forward(pawn.yaw) * float(m.probe_length));
	if (!face || std::abs(face->normal.y) > 0.5f) return std::nullopt;
	const auto top = cast_ray(solids, face->at - face->normal * 0.1f + up(m.hold_first_running), face->at - face->normal * 0.1f);
	if (!top) return std::nullopt;
	const Vec3 edge{face->at.x, top->at.y, face->at.z};
	return Hold{edge, edge, face->normal, 0.0f, edge.y};
}

}  // namespace

Vec3 body_at(const Grip& grip) { return grip.at + grip.out * float(kOffTheHold) - up(kHang); }

Grip first(const Pawn& pawn, Solids solids, Holds all, const MovementTuning& m) {
	const bool falls = pawn.state == PawnState::Drop;
	const double most = highest(pawn, solids, m);
	const double least = pawn.grounded ? double(m.probe_height_chest) : kHang - m.traverse_magnet_radius;
	const Vec3 ahead = camera_arm::forward(pawn.yaw);
	Grip best;
	double height = -kInf;
	const auto weigh = [&](const Hold& hold) {
		// Somebody who falls turns to the wall; anybody else must be facing it.
		if (!falls && ahead.dot(hold.out) > -0.5f) return;
		const Vec3 at = nearest(hold, pawn.position + up(most - 0.01));
		const Vec3 off = pawn.position - at;
		const double away = off.dot(hold.out);
		const double askew = std::abs(double(off.dot(rightwards(hold.out))));
		const double rise = -double(off.y);
		if (away < -0.3 || away > m.probe_length || askew > m.traverse_magnet_radius || rise < least || rise > most) return;
		// The highest, but not one far to the side for the sake of a hand's breadth.
		if (rise - askew <= height) return;
		Grip g = grip_on(hold, at);
		const Vec3 body = body_at(g);
		const float feet = pawn.grounded ? std::max(body.y, pawn.position.y) : body.y;
		if (covered(solids, {body.x, feet + 1.0f, body.z})) return;
		if (cast_ray(solids, pawn.position + up(kAtChest), {body.x, feet + float(kAtChest), body.z})) return;
		best = g;
		height = rise - askew;
	};
	for (const Hold& hold : all) {
		if (std::abs(hold.from.x - pawn.position.x) + std::abs(hold.from.z - pawn.position.z) < 40.0f) weigh(hold);
	}
	if (const auto edge = own_edge(pawn, solids, m)) weigh(*edge);
	check_the_top(solids, best);
	return best;
}

void around(const Pawn& pawn, Solids solids, Holds all, const MovementTuning& m, Probe& probe) {
	const Search search{pawn, solids, all, m};
	const Vec3 right = rightwards(pawn.grip.out);
	probe.up = search.next(up(1.0), m.hold_reach_up);
	probe.down = search.next(up(-1.0), m.hold_reach_up);
	probe.right = search.next(right, m.hold_reach_aside);
	probe.left = search.next(right * -1.0f, m.hold_reach_aside);
	probe.leap_up = search.leap(up(1.0), m.leap_up);
	probe.leap_right = search.leap(right, m.leap_aside);
	probe.leap_left = search.leap(right * -1.0f, m.leap_aside);
	probe.off_right = leaps::landing(solids, pawn.position, right, m);
	probe.off_left = leaps::landing(solids, pawn.position, right * -1.0f, m);
	probe.off_back = leaps::landing(solids, pawn.position, pawn.grip.out, m);
	const Vec3 feet = pawn.position + up(0.2);
	if (const auto ground = cast_ray(solids, feet, feet - up(m.gap_probe_depth))) {
		probe.below = std::max(double(pawn.position.y) - ground->at.y, 0.0);
		// Hanging from it, the feet would be in the ground.
		if (probe.down.found && body_at(probe.down).y < ground->at.y) probe.down = {};
	}
}

}  // namespace sv::holds

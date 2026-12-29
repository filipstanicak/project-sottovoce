// The feelers. What each of them is for: scripts/pawn/traversal/ of the Godot build, whose
// single-precision steps are kept where a comparison hangs on them.
#include <algorithm>

#include "sv/camera_arm.h"
#include "sv/traversal.h"

namespace sv::traversal {
namespace {

constexpr double kTopSamples[] = {0.25, 0.5, 1.0};
constexpr double kClimbableMostUp = 0.5;

Vec3 up(double by) { return {0.0f, float(by), 0.0f}; }

struct Feeler {
	Solids solids;
	Vec3 feet;
	double yaw;
	const MovementTuning& m;

	Vec3 ahead(double by) const { return feet + camera_arm::forward(yaw) * float(by); }
	std::optional<RayHit> down(Vec3 from, double by) const { return cast_ray(solids, from, from - up(by)); }
	std::optional<RayHit> forward(double height) const {
		const Vec3 from = feet + up(height);
		return cast_ray(solids, from, from + camera_arm::forward(yaw) * float(m.probe_length));
	}
	double along_ground(Vec3 at) const {
		const float x = float(double(at.x) - feet.x);
		const float z = float(double(at.z) - feet.z);
		return std::sqrt(x * x + z * z);
	}
	double above_feet(Vec3 at) const { return double(at.y) - feet.y; }
};

/// The HIGHEST surface under a few samples behind a hit: one that overshoots a thin wall lands on
/// the floor behind it. Nothing at or below `least` is a top.
double highest(const Feeler& f, double distance, double from, double reach, double least) {
	double best = kInf;
	for (const double part : kTopSamples) {
		const auto hit = f.down(f.ahead(distance + f.m.gap_probe_step * part) + up(from), reach);
		if (!hit || f.above_feet(hit->at) <= least) continue;
		const double top = f.above_feet(hit->at);
		best = best == kInf ? top : std::max(best, top);
	}
	return best;
}

void feel_forward(const Feeler& f, Probe& p) {
	const auto chest = f.forward(f.m.probe_height_chest);
	const auto waist = f.forward(f.m.probe_height_waist);
	const auto foot = f.forward(f.m.probe_height_foot);
	p.chest_hit = chest.has_value();
	p.waist_hit = waist.has_value();
	p.foot_clear = !foot.has_value();
	const auto& nearest = waist ? waist : chest ? chest : foot;
	if (nearest) p.distance = f.along_ground(nearest->at);
	if (chest) p.climbable = std::abs(chest->normal.y) <= kClimbableMostUp;
}

void feel_beyond(const Feeler& f, Probe& p) {
	const Vec3 from = f.ahead(p.distance + f.m.gap_probe_step * 2.0) + up(f.m.traverse_mantle_max_height);
	const auto landing = f.down(from, f.m.gap_probe_depth);
	if (!landing) return;
	const double drop = double(f.feet.y) - landing->at.y;
	p.clear_beyond = drop <= f.m.traverse_drop_safe_height;
	if (!p.clear_beyond) return;
	p.beyond_distance = f.along_ground(landing->at);
	p.beyond_drop = drop;
}

void feel_tops(const Feeler& f, Probe& p) {
	if (p.waist_hit) {
		p.obstacle_top = highest(f, p.distance, f.m.traverse_mantle_max_height, f.m.gap_probe_depth, f.m.probe_height_foot);
		if (p.obstacle_top != kInf) feel_beyond(f, p);
	}
	if (p.chest_hit && p.obstacle_top == kInf) {
		const double reach = f.m.traverse_climb_max_height;
		p.surface_height = highest(f, p.distance, reach, reach, f.m.traverse_mantle_max_height);
	}
}

/// How far below the feet the ground is, `ahead` of them.
double drop_at(const Feeler& f, double ahead) {
	const auto hit = f.down(f.ahead(ahead) + up(f.m.probe_height_foot), f.m.gap_probe_depth);
	return hit ? double(f.feet.y) - hit->at.y : kInf;
}

/// At an edge: outward for a far side worth jumping to. Ground far below is a fall, not a landing.
void feel_gap(const Feeler& f, Probe& p) {
	const double step = std::max(double(f.m.gap_probe_step), 0.05);
	const double limit = f.m.traverse_gap_max + step * 0.5;
	bool first = true;
	for (double offset = f.m.gap_probe_ahead; offset <= limit; offset += step) {
		const double drop = drop_at(f, float(offset));
		if (first) {
			first = false;
			if (drop == kInf) continue;
			p.ground_ahead = std::abs(drop) <= f.m.probe_height_foot;
			p.drop_height = p.ground_ahead ? 0.0 : drop;
			if (p.ground_ahead) return;
			continue;
		}
		if (drop == kInf) continue;
		if (p.drop_height == kInf) p.drop_height = drop;
		if (std::abs(drop) <= f.m.traverse_drop_safe_height) {
			p.gap_distance = float(offset);
			return;
		}
	}
}

/// A gap missed straight ahead may be crossed a little to the side.
void feel_gap_aside(const Feeler& f, Probe& p) {
	if (!p.foot_clear || p.ground_ahead || p.gap_distance != kInf) return;
	const double arc = deg_to_rad(f.m.gap_align_arc);
	for (const double aside : {-arc * 0.5, arc * 0.5, -arc, arc}) {
		Probe tried;
		const double offset = float(aside);
		feel_gap(Feeler{f.solids, f.feet, f.yaw + offset, f.m}, tried);
		if (tried.gap_distance == kInf) continue;
		p.gap_distance = tried.gap_distance;
		p.drop_height = tried.drop_height;
		p.gap_yaw_offset = offset;
		return;
	}
}

void feel_ledge(const Feeler& f, Probe& p) {
	const double radius = f.m.traverse_magnet_radius;
	const Vec3 ahead = camera_arm::forward(f.yaw);
	for (const double aside : {0.0, -radius * 0.5, radius * 0.5, -radius, radius}) {
		const float lateral = float(aside);
		const Vec3 from = f.feet + up(f.m.probe_height_chest) + camera_arm::right(f.yaw) * lateral;
		const auto face = cast_ray(f.solids, from, from + ahead * float(f.m.probe_length));
		if (!face) continue;
		const double in = double(from.distance_to(face->at)) + f.m.gap_probe_step;
		const double rise = f.m.traverse_mantle_max_height - f.m.probe_height_chest;
		const auto top = f.down(from + ahead * float(in) + up(rise), f.m.gap_probe_depth);
		if (!top || std::abs(f.above_feet(top->at) - f.m.probe_height_chest) > radius) continue;
		p.ledge_found = true;
		p.ledge_lateral = lateral;
		p.ledge_height = f.above_feet(top->at);
		return;
	}
}

}  // namespace

Probe look(const Pawn& pawn, Solids solids, const MovementTuning& m) {
	const Feeler f{solids, pawn.position, pawn.yaw, m};
	Probe p;
	feel_forward(f, p);
	feel_tops(f, p);
	feel_gap(f, p);
	feel_gap_aside(f, p);
	if (!pawn.grounded) feel_ledge(f, p);
	p.valid = true;
	return p;
}

Probe look(const Pawn& pawn, Solids solids, Holds all, const MovementTuning& m) {
	if (pawn.state == PawnState::Climb && pawn.grip.found) {
		Probe p;
		holds::around(pawn, solids, all, m, p);
		p.valid = true;
		p.by_holds = true;
		return p;
	}
	Probe p = look(pawn, solids, m);
	p.by_holds = true;
	p.first = holds::first(pawn, solids, all, m);
	return p;
}

}  // namespace sv::traversal

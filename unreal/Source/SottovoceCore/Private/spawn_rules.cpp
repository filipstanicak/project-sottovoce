#include "sv/spawn_rules.h"

#include <algorithm>

namespace sv::spawn {
namespace {

double nearest(Vec3 at, const std::vector<Vec3>& others) {
	double found = kInf;
	for (const Vec3 other : others) found = std::min(found, double(at.distance_to(other)));
	return found;
}

}  // namespace

std::vector<int> candidates(const std::vector<Vec3>& points, std::optional<Vec3> killer_at,
	const std::vector<Vec3>& others, const ContractTuning& t) {
	std::vector<int> out;
	for (int i = 0; i < int(points.size()); ++i) {
		if (killer_at && points[i].distance_to(*killer_at) < t.respawn_min_dist_from_killer) continue;
		if (nearest(points[i], others) < t.min_dist_from_any_player) continue;
		out.push_back(i);
	}
	return out;
}

int choose(const std::vector<Vec3>& points, std::optional<Vec3> killer_at, const std::vector<Vec3>& others,
	const ContractTuning& t, Rng* rng) {
	if (points.empty()) return -1;
	const std::vector<int> legal = candidates(points, killer_at, others, t);
	if (!legal.empty()) return legal[rng != nullptr ? rng->range(0, int(legal.size()) - 1) : 0];
	int best = 0;
	double best_clearance = -kInf;
	for (int i = 0; i < int(points.size()); ++i) {
		const double clearance = killer_at ? points[i].distance_to(*killer_at) : nearest(points[i], others);
		if (clearance > best_clearance) {
			best_clearance = clearance;
			best = i;
		}
	}
	return best;
}

}  // namespace sv::spawn

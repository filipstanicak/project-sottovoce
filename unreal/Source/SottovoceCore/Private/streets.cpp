#include "sv/streets.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace sv {
namespace {

/// Half a body and a hand's breadth.
constexpr float kElbow = 0.42f;
constexpr float kDiagonal = 1.4142f;
/// How many times as long a step seems right beside somebody one shuns.
constexpr float kDread = 6.0f;

bool room_for_a_body(Solids solids, Vec3 at) {
	const auto floor = cast_ray(solids, at + Vec3{0.0f, 0.9f, 0.0f}, at - Vec3{0.0f, 0.6f, 0.0f});
	if (!floor || std::abs(floor->at.y) > 0.25f) return false;
	for (const float dx : {-kElbow, 0.0f, kElbow}) {
		for (const float dz : {-kElbow, 0.0f, kElbow}) {
			for (const float up : {0.45f, 1.1f, 1.7f}) {
				if (covered(solids, {at.x + dx, up, at.z + dz})) return false;
			}
		}
	}
	return true;
}

struct Step { int by_x; int by_z; float far; };
constexpr Step kSteps[] = {{1, 0, 1}, {-1, 0, 1}, {0, 1, 1}, {0, -1, 1},
	{1, 1, kDiagonal}, {1, -1, kDiagonal}, {-1, 1, kDiagonal}, {-1, -1, kDiagonal}};

}  // namespace

Streets::Streets(Solids solids, int metres) : side_(metres), free_(std::size_t(metres) * metres, 0) {
	for (int i = 0; i < side_ * side_; ++i) free_[i] = room_for_a_body(solids, middle(i)) ? 1 : 0;
}

int Streets::cell(Vec3 at) const {
	const int x = int(std::floor(at.x));
	const int z = int(std::floor(at.z));
	return x < 0 || z < 0 || x >= side_ || z >= side_ ? -1 : z * side_ + x;
}

Vec3 Streets::middle(int cell) const { return {float(cell % side_) + 0.5f, 0.0f, float(cell / side_) + 0.5f}; }

void Streets::block(Vec3 low, Vec3 high) {
	for (int i = 0; i < side_ * side_; ++i) {
		const Vec3 at = middle(i);
		const bool on_it = at.x > low.x - kElbow && at.x < high.x + kElbow && at.z > low.z - kElbow && at.z < high.z + kElbow;
		if (on_it) free_[i] = 0;
	}
}

void Streets::open_from(Vec3 start) {
	std::vector<char> seen(free_.size(), 0);
	reached_.clear();
	std::vector<int> todo;
	const auto reach = [&](int at) {
		if (at < 0 || seen[at] || !free_[at]) return;
		seen[at] = 1;
		todo.push_back(at);
	};
	reach(nearest_open(start));
	while (!todo.empty()) {
		const int at = todo.back();
		todo.pop_back();
		reached_.push_back(at);
		for (int k = 0; k < 4; ++k) {
			const int x = at % side_ + kSteps[k].by_x;
			if (x >= 0 && x < side_) reach(cell(middle(at) + Vec3{float(kSteps[k].by_x), 0.0f, float(kSteps[k].by_z)}));
		}
	}
	std::sort(reached_.begin(), reached_.end());
	free_ = seen;
}

bool Streets::open(Vec3 at) const {
	const int here = cell(at);
	return here >= 0 && free_[here] != 0;
}

Vec3 Streets::step(Vec3 from, Vec3 to) const {
	// Whoever is outside already may come back in.
	if (open(to) || !open(from)) return to;
	const Vec3 along_x = {to.x, to.y, from.z};
	const Vec3 along_z = {from.x, to.y, to.z};
	const bool rather_x = std::abs(to.x - from.x) > std::abs(to.z - from.z);
	const Vec3 first = rather_x ? along_x : along_z;
	const Vec3 second = rather_x ? along_z : along_x;
	return open(first) ? first : open(second) ? second : Vec3{from.x, to.y, from.z};
}

int Streets::nearest_open(Vec3 at) const {
	int best = -1;
	float least = std::numeric_limits<float>::max();
	for (int i = 0; i < side_ * side_; ++i) {
		if (!free_[i]) continue;
		const Vec3 there = middle(i);
		const float far = (there.x - at.x) * (there.x - at.x) + (there.z - at.z) * (there.z - at.z);
		if (far < least) {
			least = far;
			best = i;
		}
	}
	return best;
}

bool Streets::straight(Vec3 from, Vec3 to) const {
	const Vec3 way = {to.x - from.x, 0.0f, to.z - from.z};
	const int parts = std::max(int(way.length() / 0.3f), 1);
	const Vec3 side = way.length() > 0.01f ? Vec3{way.z, 0.0f, -way.x} * (0.3f / way.length()) : Vec3{};
	for (int i = 0; i <= parts; ++i) {
		const Vec3 at = from + way * (float(i) / parts);
		if (!open(at + side) || !open(at - side)) return false;
	}
	return true;
}

std::vector<Vec3> Streets::unwind(const std::vector<int>& came, int from, int to, Vec3 end, const Shun* shun) const {
	std::vector<Vec3> back{open(end) ? Vec3{end.x, 0.0f, end.z} : middle(to)};
	for (int at = to; at != from; at = came[at]) back.push_back(middle(at));
	std::reverse(back.begin(), back.end());
	std::vector<Vec3> corners;
	Vec3 here = middle(from);
	for (std::size_t i = 0; i < back.size();) {
		// The furthest one that can be walked to without turning.
		std::size_t next = i;
		// Straight across is what the way round was found to avoid.
		const std::size_t most = shun != nullptr && here.distance_to(shun->at) < shun->metres * 1.5f ? 4 : 40;
		for (std::size_t j = i; j < back.size() && j < i + most; ++j) {
			if (straight(here, back[j])) next = j;
		}
		corners.push_back(back[next]);
		here = back[next];
		i = next + 1;
	}
	return corners;
}

std::vector<Vec3> Streets::way(Vec3 from, Vec3 to, const Shun* shun) const {
	const int start = open(from) ? cell(from) : nearest_open(from);
	const int goal = open(to) ? cell(to) : nearest_open(to);
	if (start < 0 || goal < 0) return {};
	std::vector<float> cost(free_.size(), std::numeric_limits<float>::max());
	std::vector<int> came(free_.size(), -1);
	using Row = std::pair<float, int>;
	std::priority_queue<Row, std::vector<Row>, std::greater<Row>> open_rows;
	const auto left = [&](int at) { return (middle(at) - middle(goal)).length(); };
	const auto dread = [&](Vec3 at) {
		const float far = shun == nullptr ? 1.0f : std::min(at.distance_to(shun->at) / shun->metres, 1.0f);
		return 1.0f + kDread * (1.0f - far);
	};
	cost[start] = 0.0f;
	open_rows.push({left(start), start});
	while (!open_rows.empty()) {
		const int at = open_rows.top().second;
		open_rows.pop();
		if (at == goal) return unwind(came, start, goal, to, shun);
		for (const Step& step : kSteps) {
			const Vec3 here = middle(at);
			const int next = cell(here + Vec3{float(step.by_x), 0.0f, float(step.by_z)});
			// No cutting of corners: both neighbours of a diagonal must be free as well.
			if (next < 0 || !free_[next] || !open(here + Vec3{float(step.by_x), 0.0f, 0.0f}) || !open(here + Vec3{0.0f, 0.0f, float(step.by_z)})) continue;
			const float much = cost[at] + step.far * dread(here);
			if (much >= cost[next]) continue;
			cost[next] = much;
			came[next] = at;
			open_rows.push({much + left(next), next});
		}
	}
	return {};
}

Vec3 Streets::somewhere(Rng& rng) const {
	return reached_.empty() ? Vec3{} : middle(reached_[std::size_t(rng.range(0, int(reached_.size()) - 1))]);
}

}  // namespace sv

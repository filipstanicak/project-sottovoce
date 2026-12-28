// WHERE THE DISTRICT CAN BE CLIMBED (ADR-0029). Every grip that can be come to is come to here, by
// the rule itself, from every metre of every street front, and each has to lead somewhere.
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "cases.h"
#include "sv/traversal.h"
#include "sv/vetraio.gen.h"
#include "sv/vetraio_holds.gen.h"

namespace sv_test {
namespace {

using Key = std::tuple<int, int, int, int>;

struct Node {
	sv::Grip grip;
	std::vector<Key> to;
	bool up = false;
};

struct Routes {
	const sv::Tuning& t;
	std::map<Key, Node> nodes;

	static Key key(const sv::Grip& g) {
		const auto tenth = [](float v) { return int(std::lround(v * 10.0f)); };
		return {tenth(g.at.x), tenth(g.at.y), tenth(g.at.z), int(g.out.x * 2.0f + g.out.z)};
	}

	/// Everything that can be come to from there.
	Key follow(const sv::Grip& start) {
		std::vector<sv::Grip> open{start};
		while (!open.empty()) {
			const sv::Grip g = open.back();
			open.pop_back();
			if (!nodes.emplace(key(g), Node{g, {}, g.rim}).second) continue;
			sv::Pawn pawn;
			pawn.state = sv::PawnState::Climb;
			pawn.grounded = false;
			pawn.grip = g;
			pawn.position = sv::holds::body_at(g);
			const sv::Probe p = sv::traversal::look(pawn, sv::vetraio::kSolid, sv::vetraio::kHolds, t.movement);
			for (const sv::Grip* next : {&p.up, &p.left, &p.right, &p.down}) {
				if (!next->found) continue;
				nodes[key(g)].to.push_back(key(*next));
				open.push_back(*next);
			}
		}
		return key(start);
	}

	void look_for_the_top() {
		for (bool again = true; again;) {
			again = false;
			for (auto& [at, node] : nodes) {
				if (node.up) continue;
				for (const Key& next : node.to) node.up |= nodes[next].up;
				again |= node.up;
			}
		}
	}
};

struct Front {
	std::string wall;
	sv::Vec3 feet;
	bool walked = false;
	bool run = false;
	Key from_walk;
	Key from_run;
};

std::vector<Front> fronts(const sv::Tuning& t, Routes& routes) {
	std::vector<Front> all;
	for (const sv::Box& box : sv::vetraio::kSolid) {
		if (box.size.y < 3.0f) continue;
		for (int side = 0; side < 4; ++side) {
			const bool along_x = side < 2;
			const float sign = side % 2 == 0 ? 1.0f : -1.0f;
			const float width = along_x ? box.size.x : box.size.z;
			for (float u = 0.5f; u < width; u += 1.0f) {
				const float off = (along_x ? box.size.z : box.size.x) * 0.5f + 0.6f;
				sv::Vec3 at = box.at;
				at.x += along_x ? u - width * 0.5f : sign * off;
				at.z += along_x ? sign * off : u - width * 0.5f;
				at.y = 2.0f;
				if (sv::covered(sv::vetraio::kSolid, at)) continue;
				const auto ground = sv::cast_ray(sv::vetraio::kSolid, at, at - sv::Vec3{0.0f, 2.2f, 0.0f});
				if (!ground || ground->at.y > 0.4f) continue;
				Front f{box.name, ground->at, false, false, {}, {}};
				sv::Pawn pawn;
				pawn.position = f.feet;
				pawn.yaw = along_x ? (sign > 0.0f ? sv::kPi : 0.0) : (sign > 0.0f ? -sv::kPi / 2 : sv::kPi / 2);
				for (const bool runs : {false, true}) {
					pawn.state = runs ? sv::PawnState::Run : sv::PawnState::Idle;
					const sv::Grip g = sv::traversal::look(pawn, sv::vetraio::kSolid, sv::vetraio::kHolds, t.movement).first;
					if (!g.found) continue;
					(runs ? f.run : f.walked) = true;
					(runs ? f.from_run : f.from_walk) = routes.follow(g);
				}
				all.push_back(f);
			}
		}
	}
	return all;
}

}  // namespace

/// Their roofs are pitched, and nobody can stand on them: up their walls, along, and down again.
const std::set<std::string> kPitched = {"LampeIsland", "LoggiaPier", "PesaWeighHouse"};

bool holds_lead_up() {
	Routes routes{kTuning, {}};
	std::vector<Front> all = fronts(kTuning, routes);
	routes.look_for_the_top();
	std::map<std::string, std::vector<int>> sums;
	for (const Front& f : all) {
		auto& s = sums[f.wall];
		s.resize(5);
		++s[0];
		s[1] += f.walked;
		s[2] += f.walked && routes.nodes[f.from_walk].up;
		s[3] += f.run;
		s[4] += f.run && routes.nodes[f.from_run].up;
	}
	bool good = sums.size() >= 10;
	int metres = 0, walked = 0, run = 0;
	for (const auto& [wall, s] : sums) {
		metres += s[0];
		walked += s[1];
		run += s[3];
		// Somebody who only walks gets onto every roof there is to stand on, somewhere; and who
		// has hold of one of these walls nearly always has a way to its top.
		const bool roof = kPitched.count(wall) == 0;
		const bool here = !roof || (s[2] > 0 && (s[2] + s[4]) * 10 >= (s[1] + s[3]) * 9);
		if (here) continue;
		good = false;
		std::printf("routes: %s: %d m, walking %d (up %d), running %d (up %d)\n", wall.c_str(), s[0], s[1], s[2], s[3], s[4]);
	}
	good &= walked * 10 >= metres * 4 && run * 10 >= metres * 7;
	std::printf("routes: %zu grips; %d m of street front, a hold for a walker at %d of them, for a runner at %d\n", routes.nodes.size(), metres, walked, run);
	return good;
}

}  // namespace sv_test

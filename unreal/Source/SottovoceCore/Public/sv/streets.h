// WHERE SOMEBODY CAN WALK, and how to get there: a grid laid over the solid world at street
// height. For whoever has no player: civilians and bots. It decides nothing about a player.
#pragma once

#include <vector>

#include "sv/api.h"
#include "sv/rng.h"
#include "sv/solids.h"

namespace sv {

class SV_API Streets {
public:
	/// A square of `metres` from the origin, in steps of one metre.
	Streets(Solids solids, int metres);
	/// Something stands there that is no solid: a cart, a table.
	void block(Vec3 low, Vec3 high);
	/// Leaves only what can be reached from `start`. Nothing is open before.
	void open_from(Vec3 start);

	bool open(Vec3 at) const;
	/// Whether one can walk from one to the other without turning.
	bool straight(Vec3 from, Vec3 to) const;
	/// The corners on the way, the end among them. Empty when there is none.
	std::vector<Vec3> way(Vec3 from, Vec3 to) const;
	Vec3 somewhere(Rng& rng) const;
	int count() const { return int(reached_.size()); }

private:
	int cell(Vec3 at) const;
	Vec3 middle(int cell) const;
	int nearest_open(Vec3 at) const;
	std::vector<Vec3> unwind(const std::vector<int>& came, int from, int to, Vec3 end) const;

	int side_;
	std::vector<char> free_;
	std::vector<int> reached_;
};

}  // namespace sv

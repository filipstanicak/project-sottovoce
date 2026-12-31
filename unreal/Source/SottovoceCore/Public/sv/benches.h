// WHO SITS WHERE. A bench hides whoever sits on it, with nobody else about (GDD-03 §4.1.3), and any
// step ends it. One and the same for a player, a stand-in and the street, so that nothing about a
// figure on a bench says which of them it is. ADR-0040.
#pragma once

#include <vector>

#include "sv/crowd_figure.h"
#include "sv/streets.h"
#include "sv/tuning.gen.h"

namespace sv {

/// The middle of its top, how long and how deep it is, and which way those on it look.
struct Bench {
	Vec3 at;
	float wide = 0.0f;
	float deep = 0.0f;
	double yaw = 0.0;
};

/// `at` is where whoever sits there has their feet, and stood before.
struct Seat {
	Vec3 at;
	double yaw = 0.0;
	int bench = 0;
};

class SV_API Benches {
public:
	/// Metres from somebody's feet to the bench behind them, and the seconds of it: tools/blender/seated.py.
	static constexpr float kEdge = 0.36f;
	static constexpr double kSits = 1.0;
	static constexpr double kRises = 0.8;
	static constexpr int kOnEach = 3;

	void furnish(std::vector<Bench> benches);
	const std::vector<Bench>& all() const { return benches_; }
	const std::vector<Seat>& seats() const { return seats_; }
	/// Whoever carries a load on a yoke or on the back stays on their feet.
	static bool may_sit(int face) { return face != 6 && face != 9; }
	bool free(int seat) const { return holders_[std::size_t(seat)] == 0; }
	/// The nearest seat nobody has, of one bench or of all, from before it and not from behind. -1 where there is none.
	int nearest(Vec3 at, float within, int bench = -1) const;
	/// It is theirs from now on, and they go there.
	bool take(Figure& who, int seat, int tick);
	/// Gets up; whoever is only on the way there turns away.
	void rise(Figure& who, int tick);
	/// Not there any more, at once.
	void leave(Figure& who);
	/// The last hand's breadth, the turn and the time it takes. The way there is walked by whoever moves them.
	void step(Figure& who, int tick, double dt, const Tuning& t);
	/// A step before the middle of a bench: where others stand and talk to those on it.
	Vec3 before(int bench, float metres) const;
	/// Under each of them, always: whoever looks for a place to hide sees one.
	std::vector<Net> nets() const;

private:
	std::vector<Bench> benches_;
	std::vector<Seat> seats_;
	/// Who has it, by id. Nobody is 0.
	std::vector<int> holders_;
};

}  // namespace sv

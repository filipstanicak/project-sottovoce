// THE STREET'S OWN PEOPLE, for a round on one machine: small companies that walk somewhere, stand
// together and walk on. A player hides among them, so nothing here knows who is a player.
#pragma once

#include <map>
#include <optional>
#include <vector>

#include "sv/api.h"
#include "sv/benches.h"
#include "sv/crowd_figure.h"
#include "sv/rng.h"
#include "sv/streets.h"
#include "sv/tuning.gen.h"

namespace sv {

/// Somebody's own feet on a way through the streets.
class SV_API Feet {
public:
	void go(std::vector<Vec3> way) { way_ = std::move(way); next_ = 0; }
	void stop() { way_.clear(); }
	bool there() const { return next_ >= way_.size(); }
	/// One step towards the next corner. The pace is reached and left, never jumped to.
	void step(Figure& body, double pace, double dt, const MovementTuning& m);

private:
	std::vector<Vec3> way_;
	std::size_t next_ = 0;
};

/// The one step and turn of whoever strikes or is struck, `since` ticks after it began.
SV_API void step_up(Figure& body, int since, const Tuning& t);
/// Turns a body towards `to` and carries it there, `pace` metres a second at the most.
SV_API void carry(Figure& body, Vec3 to, double pace, double dt, const MovementTuning& m);

/// The place somebody walking along has among a company, and how it moves.
struct Slot { Vec3 at; Vec3 velocity; };
/// Whose guest somebody is: which company, and which place behind its own people.
struct Guest {
	int company = -1;
	int index = 0;
	bool any() const { return company >= 0; }
};

class SV_API Crowd {
public:
	Crowd(const Streets& streets, Rng& rng, const Tuning& tuning, int people);
	/// Seats to sit on. Without them nobody of the street ever sits, and nothing else is any different.
	void furnish(std::vector<Bench> benches) { benches_.furnish(std::move(benches)); }
	Benches& benches() { return benches_; }
	const Benches& benches() const { return benches_; }
	void step(int tick, double dt);
	/// Whoever is within `metres` runs from it.
	void startle(Vec3 at, int tick, double metres);
	/// The dead lie for a while, and are back among their company once nobody is near to see it.
	void bury(int tick, const std::vector<Vec3>& eyes);
	const std::vector<Figure>& people() const { return people_; }
	/// Under every company large enough to hide in, standing or walking. Made from the people of the
	/// street alone: a net that moved for a player would be a marker over them (never-do 12).
	std::vector<Net> nets() const;
	Figure* find(int id);
	/// The company somebody at `at` is among, if it is large enough to hide them all by itself.
	Guest welcome(Vec3 at, int tick) const;
	/// Nothing while the company stands.
	std::optional<Slot> slot_of(const Guest& guest) const;
	/// The same for whoever is at `from`: where a wall is in between, the next corner on the way there. Of a
	/// company that stands, a place in their circle for a guest still outside it.
	std::optional<Slot> slot_of(const Guest& guest, Vec3 from) const;
	/// Nobody runs from a corpse in step with it.
	bool keeps(const Guest& guest, int tick) const;

private:
	struct Company {
		std::vector<int> members;
		Figure lead;
		Feet feet;
		int stands_until = 0;
		int flees_until = 0;
		/// The bench it is on the way to, or at.
		int bench = -1;
	};
	void walk_on(Company& company, int tick);
	void step(Company& company, int tick, double dt);
	void keep_up(Figure& one, Vec3 place, double led, double pace, int tick, double dt);
	Vec3 place_of(const Company& company, int index) const;
	// crowd_benches.cpp
	int chooses_a_bench(Vec3 from);
	void sit_down(Company& company, int tick);
	/// False where there is nothing of it to do, and it stands or walks as the others do.
	bool sits(Figure& one, int tick, double dt);
	Vec3 place_before(const Company& company, int index) const;

	const Streets& streets_;
	Rng& rng_;
	Tuning tuning_;
	std::vector<Figure> people_;
	std::vector<Company> companies_;
	/// Ways of those who have lost their company round a corner.
	std::map<int, Feet> detours_;
	Benches benches_;
};

}  // namespace sv

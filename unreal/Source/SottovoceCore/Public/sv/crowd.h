// THE STREET'S OWN PEOPLE, for a round on one machine: small companies that walk somewhere, stand
// together and walk on. A player hides among them, so nothing here knows who is a player.
#pragma once

#include <map>
#include <optional>
#include <vector>

#include "sv/api.h"
#include "sv/rng.h"
#include "sv/streets.h"
#include "sv/tuning.gen.h"

namespace sv {

/// What a body is busy with. Moves is walking, running and standing alike.
enum class Doing { Moves, Kills, Stuns, Stunned, Dies, Away, Chokes };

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
};

inline constexpr int kPersonas = 6;
inline constexpr int kFaces = 11;
inline constexpr int kFirstCivilian = 100;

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

/// The way a body turns: the short one, `most` radians of it.
SV_API double turn_to(double from, double to, double most);
/// The one step and turn of whoever strikes or is struck, `since` ticks after it began.
SV_API void step_up(Figure& body, int since, const Tuning& t);
/// Turns a body towards `to` and carries it there, `pace` metres a second at the most.
SV_API void carry(Figure& body, Vec3 to, double pace, double dt, const MovementTuning& m);

/// A place in which whoever stands is hidden, on the ground.
struct Net {
	Vec3 at;
	double radius = 0.0;
};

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
	};
	void walk_on(Company& company);
	void step(Company& company, int tick, double dt);
	void keep_up(Figure& one, Vec3 place, double led, double pace, int tick, double dt);
	Vec3 place_of(const Company& company, int index) const;

	const Streets& streets_;
	Rng& rng_;
	Tuning tuning_;
	std::vector<Figure> people_;
	std::vector<Company> companies_;
	/// Ways of those who have lost their company round a corner.
	std::map<int, Feet> detours_;
};

}  // namespace sv

// HOW A STAND-IN PLAYS when nobody holds the controls (ADR-0035). It is no rule. It presses what a
// player presses, and it knows what a player knows: the Compass with its cone and its glow, the face
// in the portrait, the warning, and what can be seen from where it stands. So it can be fooled.
#pragma once

#include "sv/round.h"

namespace sv {

class StandIn {
public:
	StandIn(Round& round, Player& who) : round_(round), me_(who), mind_(who.mind) {}
	void step(double dt);

private:
	// bots.cpp: the feet, and what somebody does whom nothing troubles.
	void think();
	void walk(double dt);
	bool go(Vec3 to, double pace, const Shun* shun = nullptr);
	void stroll();
	bool seeks_company(float most);
	bool walks_along(const Vec3* towards);
	bool sees(const Figure& one) const;
	bool in_view(const Figure& one) const;
	double off(const Figure& one) const;
	bool chance(double part) const { return round_.rng_.range(0, 9999) < int(part * 10000.0); }
	int ticks(double seconds) const;
	double patience() const;

	// bots_bench.cpp
	bool makes_for_a_bench(float most);
	bool rests();
	bool gets_up();

	// bots_hunt.cpp
	void hunt();
	void compare();
	bool resembles(const Figure& one) const;
	double plainly(const Figure& one) const;
	int most_like_it() const;
	void search();
	bool looks_about();
	Vec3 by_way_of_a_company(Vec3 to) const;
	void search_near();
	void close_in(const Figure& one);
	void strike(const Figure& one);
	double pace_for(double metres);

	// bots_fear.cpp
	bool fears();
	void watch();
	void strike_back(int who);
	void alarm(const Figure& by);
	/// Whether the game itself has just told them of a hunter, and not only their own nerves.
	bool told() const;
	bool flee(const Figure* feared);
	Vec3 refuge() const;

	Round& round_;
	Player& me_;
	Mind& mind_;
};

}  // namespace sv

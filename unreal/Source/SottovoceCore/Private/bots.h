// HOW A STAND-IN PLAYS when nobody holds the controls. It is no rule: it asks the round for what a
// player could ask for, sees what a player could see, and is as patient as somebody new to it.
#pragma once

#include "sv/round.h"

namespace sv {

class StandIn {
public:
	StandIn(Round& round, Player& who) : round_(round), me_(who) {}
	void step(double dt);

private:
	void hunt();
	void wander();
	bool escapes();
	bool looks_round();
	void strike_back(int hunter);
	bool tricks();
	void go(Vec3 to, double pace);

	Round& round_;
	Player& me_;
};

}  // namespace sv

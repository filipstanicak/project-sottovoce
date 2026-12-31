// WHAT A STAND-IN KNOWS AND WANTS. It is part of no rule, and nothing on a screen reads it.
#pragma once

#include <map>

#include "sv/crowd.h"

namespace sv {

/// How somebody plays, each from 0 to 1. No two of them are met alike.
struct Character {
	/// Turns round and strikes instead of running, and hurries where others walk.
	double nerve = 0.5;
	/// Waits until they are sure, and walks with the crowd until then.
	double patience = 0.5;
	/// How much of what can be seen they see.
	double eye = 0.5;
};

struct Mind {
	Character is;
	Feet feet;
	double wants = 0.0;
	Guest guest;
	/// When the next way is thought about, and when a company is left again.
	int plans = 0;
	int leaves = 0;
	/// The company one is on the way to, where it was last seen.
	Vec3 company;
	bool joins = false;
	/// The seat one is on the way to, or -1.
	int seat = -1;

	/// THE HUNT. Whose, since when, and how much each figure seen looks like the one in the portrait.
	int hunts = 0;
	int hunts_since = 0;
	std::map<int, double> resembles;
	int suspect = 0;
	int beside_since = 0;
	/// Catching up with a Compass that points far off, until the street has begun to look.
	bool hurries = false;
	/// Stands among others and looks about, until then, and that way round.
	int watches_until = 0;
	double turns = 1.0;
	/// The Compass glows for nobody who wears that face: since when.
	int glows_for_nobody = 0;

	/// THE FEAR. Who has come close, how close and how suspiciously.
	struct Stranger { double metres = 0.0; double unease = 0.0; int near_since = 0; int seen = 0; };
	std::map<int, Stranger> strangers;
	/// Whom they fear, which need not be who hunts them.
	int feared = 0;
	Vec3 danger;
	int warned = 0;
	int reacts = 0;
	int flees_until = 0;
	int hides_until = 0;
};

}  // namespace sv

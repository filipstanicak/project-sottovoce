// What the feelers of one step found, and what can be made of it. GDD-02 section 7.
#pragma once

#include "sv/maths.h"

namespace sv {

enum class Manoeuvre { None, LedgeGrab, GapJump, Drop, Vault, Mantle, Climb };

/// Distances along the ground from the feet, heights above them, infinite for "nothing found".
struct Probe {
	/// Whether anybody looked at all. Not looked is not the same as nothing there.
	bool valid = false;

	bool chest_hit = false;
	bool waist_hit = false;
	bool foot_clear = true;
	double distance = 0.0;
	bool climbable = false;

	double obstacle_top = kInf;
	bool clear_beyond = false;
	double beyond_distance = kInf;
	double beyond_drop = kInf;
	/// The top of a wall too high to reach.
	double surface_height = kInf;

	bool ground_ahead = false;
	double gap_distance = kInf;
	double drop_height = kInf;
	double gap_yaw_offset = 0.0;

	bool ledge_found = false;
	double ledge_lateral = 0.0;
	double ledge_height = kInf;

	bool at_edge() const { return valid && foot_clear && !ground_ahead; }
	bool ledge_within(double radius) const { return valid && ledge_found && std::abs(ledge_lateral) <= radius; }
};

}  // namespace sv

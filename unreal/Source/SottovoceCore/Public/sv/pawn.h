// ONE PLAYER'S BODY as the rules see it, and one sample of what its player asks for.
//
// Everything in here is replayed during reconciliation: no clock, no world.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/probe.h"

namespace sv {

/// The reference build's project setting, in metres a second a second.
inline constexpr double kGravity = 9.8;

/// The order is the wire. Append only, with a new protocol version.
enum class PawnState {
	Respawning, Idle, BlendWalk, Stroll, Run, Sprint, Climb, Vault, Drop, Blended, KillAnim,
	StunAnim, Stunned, Dead, Staggered, Lunging, Choking
};

/// They travel as well.
namespace buttons {
inline constexpr int kSlow = 1 << 0;
inline constexpr int kRun = 1 << 1;
inline constexpr int kSprint = 1 << 2;
inline constexpr int kTraverse = 1 << 3;
inline constexpr int kScan = 1 << 9;
inline constexpr int kFollow = 1 << 11;
}  // namespace buttons

/// One 60 Hz sample of what the player asks for. `right` and `ahead` are of the view.
struct Command {
	double right = 0.0;
	double ahead = 0.0;
	double look_yaw = 0.0;
	double look_pitch = 0.0;
	int buttons = 0;

	bool has(int bit) const { return (buttons & bit) != 0; }
	bool wants_movement() const { return right != 0.0 || ahead != 0.0; }
};

struct Pawn {
	Vec3 position;
	Vec3 velocity;
	double yaw = 0.0;
	/// The body turns to where it goes, and there is no walking backwards (ADR-0031). Not so in the
	/// reference build, whose pawn faces the view.
	bool faces_its_way = false;
	bool grounded = true;
	PawnState state = PawnState::Idle;
	int held_buttons = 0;

	/// In input steps, as is everything counted here.
	int state_timer = 0;
	/// A press of the traversal button waits this long for something to do.
	int traverse_buffer = 0;
	/// For how long the button has been down. Kept down, the hands are out for whatever goes by.
	int traverse_held = 0;
	/// Off the ground by a jump of its own, until it stands again.
	bool hopped = false;
	/// How long ago a ledge was in reach: a hand that closes late still catches it.
	int ledge_magnet = 0;
	/// Where that ledge was, which is where a late hand goes.
	Vec3 ledge_at;
	/// The same for the last hold that went by.
	int hold_magnet = 0;
	Grip hold_seen;

	/// The hold the hands are on or on their way to, the one they come from, and which goes first.
	Grip grip;
	Grip grip_before;
	bool right_leads = false;

	/// What the feelers found before this step, and the way planned from it.
	Probe probe;
	Manoeuvre manoeuvre = Manoeuvre::None;
	Vec3 way_from;
	Vec3 way_to;
	double peak_y = 0.0;
};

}  // namespace sv

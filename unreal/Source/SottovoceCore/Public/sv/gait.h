// HOW A PAWN MOVES: what the feet are asked for, and how fast they get there. GDD-02 sections 2-3.
//
// Replayed during reconciliation, so it is deterministic: no clock, no world, nothing but its
// arguments. The world comes in afterwards, when whoever owns the body moves it.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv {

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
	bool grounded = true;
	PawnState state = PawnState::Idle;
	int held_buttons = 0;
};

namespace gait {

/// One step of the five walking states: speed first, then the hop, then the next state.
SV_API void step(Pawn& pawn, const Command& command, double dt, const Tuning& t);

/// Where the body turns: with the view, or along its way while a group walks it.
SV_API double facing(const Pawn& pawn, const Command& command);

/// The field of view follows the STATE, never the velocity: it is feedback for a decision.
SV_API double wanted_fov(PawnState state, bool scanning, bool motion_reduction, const CameraTuning& t);
SV_API double step_fov(double current, double wanted, double dt, const CameraTuning& t);

}  // namespace gait

/// One button for two speeds: held it runs, tapped and held again it sprints.
class SV_API SpeedGate {
public:
	enum class Want { None, Run, Sprint };
	Want update(bool pressed, const Tuning& t);

private:
	int since_press_ = -1;
	int since_release_ = -1;
	bool held_ = false;
	Want want_ = Want::None;
};

/// What the wire can carry, applied before the pawn is moved: the prediction and the server must
/// be given the same numbers.
SV_API Command quantised(Command command);

}  // namespace sv

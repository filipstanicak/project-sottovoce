// Somebody at a wall made for a test, stepped as the game steps them, on a flat street.
#pragma once

#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/gait.h"
#include "sv/holds.h"
#include "sv/ticks.h"
#include "sv/traversal.h"

namespace sv_test {

inline constexpr double kDt = 1.0 / 60.0;
/// A rule gone wrong ends a test; it never hangs it.
inline constexpr int kLongest = 1200;

struct Climber {
	sv::Solids solids;
	sv::Holds front;
	sv::Pawn pawn;
	sv::Command asked;

	Climber(sv::Solids s, sv::Holds f, sv::Vec3 at, sv::PawnState state = sv::PawnState::Idle) : solids(s), front(f) {
		pawn.position = at;
		pawn.state = state;
	}
	/// The body stops at the wall and at the street, as the game's own does.
	void step(int times = 1) {
		for (int i = 0; i < times; ++i) {
			pawn.probe = sv::traversal::look(pawn, solids, front, kTuning.movement);
			sv::gait::step(pawn, asked, kDt, kTuning);
			if (sv::traversal::drives_position(pawn.state)) continue;
			if (!pawn.grounded) pawn.velocity.y -= float(sv::kGravity * kDt);
			if (pawn.grounded && pawn.velocity.y <= 0.0f) pawn.velocity.y = 0.0f;
			const sv::Vec3 to = pawn.position + pawn.velocity * float(kDt);
			if (sv::covered(solids, {to.x, to.y + 1.0f, to.z + 0.35f})) {
				pawn.position.y = to.y;
			} else {
				pawn.position = to;
			}
			const auto floor = sv::cast_ray(solids, pawn.position + sv::Vec3{0.0f, 0.5f, 0.0f}, pawn.position - sv::Vec3{0.0f, 0.02f, 0.0f});
			pawn.grounded = floor.has_value() && pawn.velocity.y <= 0.0f;
			if (pawn.grounded) pawn.position.y = floor->at.y;
		}
	}
	void press() {
		asked.buttons |= sv::buttons::kTraverse;
		step();
		asked.buttons &= ~sv::buttons::kTraverse;
	}
	void ask(double right, double ahead, int times) {
		asked.right = right;
		asked.ahead = ahead;
		step(times);
	}
	void up_to(float height) {
		ask(0.0, 1.0, 0);
		for (int i = 0; i < kLongest && !on(height); ++i) step();
		ask(0.0, 0.0, 60);
	}
	bool climbs() const { return pawn.state == sv::PawnState::Climb; }
	bool on(float height) const { return climbs() && pawn.grip.found && std::fabs(pawn.grip.at.y - height) < 0.01f; }
};

}  // namespace sv_test

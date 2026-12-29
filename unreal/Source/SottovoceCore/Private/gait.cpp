#include "sv/gait.h"

#include <algorithm>

#include "sv/camera_arm.h"
#include "sv/ticks.h"
#include "sv/traversal.h"

namespace sv {
namespace {

Vec3 toward(Vec3 from, Vec3 to, double by) {
	const Vec3 way = to - from;
	const float left = way.length();
	return left <= float(by) || left < 0.00001f ? to : from + way / left * float(by);
}

double target_speed(PawnState state, const MovementTuning& m) {
	switch (state) {
		case PawnState::BlendWalk: return m.blend_walk;
		case PawnState::Stroll: return m.stroll;
		case PawnState::Run: return m.run;
		case PawnState::Sprint: return m.sprint;
		default: return 0.0;
	}
}

double wanted_speed(const Pawn& pawn, const Command& c, const MovementTuning& m) {
	if (!c.wants_movement()) return 0.0;
	double wanted = target_speed(pawn.state, m);
	if (c.has(buttons::kSlow) || c.has(buttons::kScan)) wanted = std::min(wanted, double(m.blend_walk));
	if (pawn.faces_its_way) return wanted;
	const bool backwards = c.ahead / std::sqrt(c.right * c.right + c.ahead * c.ahead) < -0.5;
	return backwards && !c.has(buttons::kFollow) ? wanted * m.backpedal_mult : wanted;
}

void accelerate(Pawn& pawn, const Command& c, double dt, const MovementTuning& m) {
	Vec3 desired = camera_arm::right(c.look_yaw) * float(c.right) + camera_arm::forward(c.look_yaw) * float(c.ahead);
	if (desired.dot(desired) > 1.0f) desired = desired.normalized();
	desired = desired * float(wanted_speed(pawn, c, m));
	const Vec3 flat{pawn.velocity.x, 0.0f, pawn.velocity.z};
	const double rate = desired.length() < flat.length() ? m.decel : m.accel;
	const Vec3 stepped = toward(flat, desired, rate * dt);
	pawn.velocity = {stepped.x, pawn.velocity.y, stepped.z};
}

PawnState next(PawnState state, const Command& c) {
	const bool slow = c.has(buttons::kSlow);
	if (!c.wants_movement()) {
		// Slowing takes the walk before it notices that nobody is walking.
		return slow && state != PawnState::Idle && state != PawnState::BlendWalk ? PawnState::BlendWalk : PawnState::Idle;
	}
	if (slow) return PawnState::BlendWalk;
	switch (state) {
		case PawnState::Stroll: return c.has(buttons::kRun) ? PawnState::Run : PawnState::Stroll;
		case PawnState::Run:
			if (c.has(buttons::kSprint)) return PawnState::Sprint;
			return c.has(buttons::kRun) ? PawnState::Run : PawnState::Stroll;
		case PawnState::Sprint: return c.has(buttons::kSprint) ? PawnState::Sprint : PawnState::Run;
		default: return PawnState::Stroll;
	}
}

void enter(Pawn& pawn, PawnState state) {
	pawn.state = state;
	pawn.state_timer = 0;
	if (traversal::drives_position(state)) pawn.velocity = {};
	if (state == PawnState::Drop) pawn.grounded = false;
}

}  // namespace

namespace gait {

void step(Pawn& pawn, const Command& command, double dt, const Tuning& t) {
	++pawn.state_timer;
	traversal::tick(pawn, command, t);
	PawnState to = pawn.state;
	if (traversal::drives_position(pawn.state)) {
		to = traversal::follow(pawn, command, t);
	} else {
		accelerate(pawn, command, dt, t.movement);
		to = traversal::resolve(pawn, command, t);
		if (to == pawn.state) to = next(pawn.state, command);
	}
	if (to != pawn.state) enter(pawn, to);
}

double facing(const Pawn& pawn, const Command& command) {
	const double speed = std::hypot(double(pawn.velocity.x), double(pawn.velocity.z));
	if (!command.has(buttons::kFollow) || speed < 0.2) return command.look_yaw;
	return std::atan2(double(pawn.velocity.x), double(pawn.velocity.z));
}

double turned(const Pawn& pawn, const Command& command, double dt, const MovementTuning& m) {
	Vec3 to = camera_arm::right(command.look_yaw) * float(command.right) + camera_arm::forward(command.look_yaw) * float(command.ahead);
	// A press is for what lies that way, now: it may not wait for the body to come round.
	bool at_once = command.has(buttons::kTraverse);
	if (command.has(buttons::kFollow)) {
		to = pawn.velocity;
	} else if (traversal::drives_position(pawn.state)) {
		to = pawn.state == PawnState::Climb && pawn.grip.found ? pawn.grip.out * -1.0f : pawn.way_to - pawn.way_from;
		at_once = true;
	} else if (at_once && !command.wants_movement()) {
		to = camera_arm::forward(command.look_yaw);
	}
	if (std::hypot(double(to.x), double(to.z)) < 0.05) return pawn.yaw;
	const double left = std::remainder(std::atan2(double(to.x), double(to.z)) - pawn.yaw, kTau);
	const double most = at_once ? kPi : deg_to_rad(m.turn_rate_ground) * dt;
	return std::remainder(pawn.yaw + std::clamp(left, -most, most), kTau);
}

double wanted_fov(PawnState state, bool scanning, bool motion_reduction, const CameraTuning& t) {
	if (scanning) return t.crowdscan_fov;
	if (motion_reduction) return t.fov_motion_reduced;
	switch (state) {
		case PawnState::BlendWalk: return t.fov_blend;
		case PawnState::Climb: return t.fov_climb;
		case PawnState::Drop:
		case PawnState::Run: return t.fov_run;
		case PawnState::Sprint: return t.fov_sprint;
		default: return t.fov_stroll;
	}
}

double step_fov(double current, double wanted, double dt, const CameraTuning& t) {
	return move_toward(current, wanted, t.fov_blend_rate * std::max(dt, 0.0));
}

}  // namespace gait

SpeedGate::Want SpeedGate::update(bool pressed, const Tuning& t) {
	const int window = step_ticks(t.movement.run_resolve, t);
	const bool rising = pressed && !held_;
	const bool falling = held_ && !pressed;
	held_ = pressed;
	if (falling) {
		since_release_ = 0;
		since_press_ = -1;
		return want_ = Want::None;
	}
	if (!pressed) {
		if (since_release_ >= 0 && ++since_release_ >= window) since_release_ = -1;
		return want_;
	}
	if (rising) {
		want_ = since_release_ >= 0 ? Want::Sprint : Want::None;
		since_press_ = 0;
		since_release_ = -1;
	} else {
		++since_press_;
	}
	if (want_ == Want::None && since_press_ >= window) want_ = Want::Run;
	return want_;
}

Command quantised(Command command) {
	const auto axis = [](double v) { return round_to_int(clamp(v, -1.0, 1.0) * 127.0) / 127.0; };
	const auto angle = [](double v, double span) {
		return (round_to_int((v / span + 0.5) * 65535.0) / 65535.0 - 0.5) * span;
	};
	// Into [-half a turn, half a turn), as the wire holds it.
	const auto wrapped = [](double v) {
		const double turns = std::floor((v + kPi) / kTau);
		return v - turns * kTau;
	};
	command.right = axis(command.right);
	command.ahead = axis(command.ahead);
	command.look_yaw = wrapped(angle(wrapped(command.look_yaw), kTau));
	command.look_pitch = angle(clamp(command.look_pitch, -kPi / 2.0, kPi / 2.0), kPi);
	return command;
}

}  // namespace sv

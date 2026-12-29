#include "sv/follow.h"

#include "sv/camera_arm.h"
#include "sv/gait.h"

namespace sv::follow {

bool hands_on(const Command& command) {
	const int walks = buttons::kRun | buttons::kSprint | buttons::kTraverse;
	return !command.has(buttons::kFollow) && (command.wants_movement() || (command.buttons & walks) != 0);
}

Command steer(const Command& asked, Vec3 here, const Slot& slot, double lead, const Tuning& t) {
	const SuspicionTuning& s = t.suspicion;
	const Vec3 aim = slot.at + slot.velocity * float(lead);
	Vec3 want = slot.velocity + (aim - here) * float(s.follow_gain);
	want.y = 0.0f;
	const float most = float(t.movement.stroll * s.follow_headroom);
	if (want.length() > most) want = want.normalized() * most;
	Command command = asked;
	command.buttons |= buttons::kFollow;
	if (want.length() < float(s.follow_deadband)) return command;
	const bool slow = want.length() <= float(t.movement.blend_walk);
	const Vec3 stick = want * float(1.0 / (slow ? t.movement.blend_walk : t.movement.stroll));
	command.right = stick.dot(camera_arm::right(asked.look_yaw));
	command.ahead = stick.dot(camera_arm::forward(asked.look_yaw));
	if (slow) command.buttons |= buttons::kSlow;
	return quantised(command);
}

}  // namespace sv::follow

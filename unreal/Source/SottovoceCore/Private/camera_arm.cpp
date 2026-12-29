#include "sv/camera_arm.h"

namespace sv::camera_arm {

double view_pitch(double look, double limit, const CameraTuning& t) {
	return clamp(look + deg_to_rad(t.rest_pitch), -limit, limit);
}

Vec3 forward(double yaw) { return {float(std::sin(yaw)), 0.0f, float(std::cos(yaw))}; }

Vec3 right(double yaw) {
	const Vec3 ahead = forward(yaw);
	return Vec3{-ahead.z, 0.0f, ahead.x}.normalized();
}

Vec3 position_at(Vec3 feet, double yaw, double pitch, double distance, const CameraTuning& t) {
	const Vec3 pivot = feet + Vec3{0.0f, float(t.arm_height), 0.0f};
	const Vec3 behind = forward(yaw) * float(-std::cos(pitch) * distance);
	return pivot + behind + Vec3{0.0f, float(-std::sin(pitch) * distance), 0.0f};
}

double occluded_distance(double ideal, double hit, const CameraTuning& t) {
	return hit == kInf ? ideal : clamp(hit - t.occlusion_margin, 0.0, ideal);
}

double step_distance(double current, double wanted, double dt, const CameraTuning& t) {
	return move_toward(current, wanted, (wanted < current ? t.occlusion_pull_rate : t.occlusion_restore_rate) * dt);
}

}  // namespace sv::camera_arm

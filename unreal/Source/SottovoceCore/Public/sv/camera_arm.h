// The camera's arm: behind and above, pulled in by a wall and never pushed aside. GDD-02 section 4.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv::camera_arm {

/// A look is measured from the resting pitch; positive lowers the arm.
SV_API double view_pitch(double look, double limit, const CameraTuning& t);
SV_API Vec3 forward(double yaw);
SV_API Vec3 right(double yaw);
SV_API Vec3 position_at(Vec3 feet, double yaw, double pitch, double distance, const CameraTuning& t);
/// `hit` is infinite when the arm is clear.
SV_API double occluded_distance(double ideal, double hit, const CameraTuning& t);
/// In fast, out slowly.
SV_API double step_distance(double current, double wanted, double dt, const CameraTuning& t);

}  // namespace sv::camera_arm

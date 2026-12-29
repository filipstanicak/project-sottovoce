// What the Compass shows: a bearing, a cone and a pulse. GDD-03 section 8.
#pragma once

#include "sv/api.h"
#include "sv/maths.h"
#include "sv/tuning.gen.h"

namespace sv::compass {

/// Seconds between pulses. A power curve, so the last fifteen metres feel different.
SV_API double period_for(double distance, const CompassTuning& t);

/// Half the drawn cone, in degrees. A whole ring at the lock range, narrowing with distance.
/// In degrees, as the tunables are.
SV_API double cone_halfwidth_for(double distance, const CompassTuning& t);
/// The same in radians, which is what a ring is drawn with: taken for each other, it is always full.
SV_API double arc_halfwidth_for(double distance, const CompassTuning& t);

SV_API double bearing_to(Vec3 from, Vec3 to);

/// HORIZONTAL. "Which way and how far along the ground", never the straight line.
SV_API double distance_to(Vec3 from, Vec3 to);

/// The authored imprecision: bounded, deterministic, different for each contract.
SV_API double wobble_radians(int contract, int tick, const Tuning& t);
SV_API double shown_bearing(Vec3 from, Vec3 to, int contract, int tick, const Tuning& t);

SV_API double wrap_angle(double radians);
SV_API double angle_between(double from_radians, double to_radians);

}  // namespace sv::compass

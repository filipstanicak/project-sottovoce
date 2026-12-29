#include "sv/compass_math.h"

#include <algorithm>

namespace sv::compass {
namespace {

double falloff(const CompassTuning& t) {
	const double span = t.cone_full_radius / std::max(t.range_max, 0.001);
	if (span <= 0.0 || span >= 1.0 || t.cone_halfwidth <= 0.0) return 1.0;
	return std::log(t.cone_halfwidth / 180.0) / std::log(span);
}

/// The reference build's integer hash, kept bit for bit: the wobble's phase comes from it, and
/// a client and a server that hashed differently would wobble apart.
std::uint32_t hash_of(std::int64_t value) {
	std::uint64_t v = static_cast<std::uint64_t>(value);
	v = (~v) + (v << 18);
	v = v ^ (v >> 31);
	v = v * 21;
	v = v ^ (v >> 11);
	v = v + (v << 6);
	v = v ^ (v >> 22);
	return static_cast<std::uint32_t>(v);
}

}  // namespace

double period_for(double distance, const CompassTuning& t) {
	const double normalised = clamp(distance / std::max(t.range_max, 0.001), 0.0, 1.0);
	return t.pulse_min + (t.pulse_max - t.pulse_min) * std::pow(normalised, 1.0 / std::max(t.pulse_exp, 0.001));
}

double arc_halfwidth_for(double distance, const CompassTuning& t) { return deg_to_rad(cone_halfwidth_for(distance, t)); }

double cone_halfwidth_for(double distance, const CompassTuning& t) {
	if (distance <= 0.0) return 180.0;
	return clamp(180.0 * std::pow(t.cone_full_radius / distance, falloff(t)), t.cone_halfwidth, 180.0);
}

double bearing_to(Vec3 from, Vec3 to) {
	return std::atan2(double(to.x) - double(from.x), double(to.z) - double(from.z));
}

double distance_to(Vec3 from, Vec3 to) {
	const float x = static_cast<float>(double(to.x) - double(from.x));
	const float z = static_cast<float>(double(to.z) - double(from.z));
	return std::sqrt(x * x + z * z);
}

double wobble_radians(int contract, int tick, const Tuning& t) {
	const CompassTuning& c = t.compass;
	if (c.cone_wobble <= 0.0 || c.cone_wobble_period <= 0.0) return 0.0;
	const double seconds = double(tick) / std::max(double(t.net.server_tick), 1.0);
	const double phase = std::fmod(double(hash_of(contract)), kTau);
	return deg_to_rad(c.cone_wobble) * std::sin(kTau * (seconds / c.cone_wobble_period) + phase);
}

double shown_bearing(Vec3 from, Vec3 to, int contract, int tick, const Tuning& t) {
	return wrap_angle(bearing_to(from, to) + wobble_radians(contract, tick, t));
}

double wrap_angle(double radians) {
	const double folded = std::fmod(radians, kTau);
	return folded < 0.0 ? folded + kTau : folded;
}

double angle_between(double from_radians, double to_radians) {
	double difference = std::fmod(to_radians - from_radians + kPi, kTau);
	if (difference < 0.0) difference += kTau;
	return difference - kPi;
}

}  // namespace sv::compass

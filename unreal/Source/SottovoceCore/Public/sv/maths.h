// The small mathematics the rules need. METRES, Y UP, YAW 0 LOOKING ALONG +Z: the same
// space the tunables, the map tables and the wire are written in. Unreal's centimetres
// with z up begin at the boundary (sv_unreal.h), and nowhere in here (ADR-0028).
#pragma once

#include <cmath>
#include <cstdint>
#include <limits>

namespace sv {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kTau = 2.0 * kPi;
inline constexpr double kInf = std::numeric_limits<double>::infinity();

/// Single precision on purpose: positions travel and are stored that way, and a rule judged
/// in double would disagree with the reference build at the edge of a reach.
struct Vec3 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;

	friend Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
	friend Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
	friend Vec3 operator*(Vec3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }

	float dot(Vec3 b) const { return x * b.x + y * b.y + z * b.z; }
	float distance_to(Vec3 b) const { return std::sqrt((b - *this).dot(b - *this)); }
};

inline double clamp(double v, double low, double high) { return v < low ? low : (v > high ? high : v); }
inline double deg_to_rad(double degrees) { return degrees * kPi / 180.0; }

/// Half away from zero, which is what the reference build's `round` does.
inline int round_to_int(double v) { return static_cast<int>(std::round(v)); }

inline double move_toward(double from, double to, double by) {
	if (std::abs(to - from) <= by) return to;
	return from + (to > from ? by : -by);
}

}  // namespace sv

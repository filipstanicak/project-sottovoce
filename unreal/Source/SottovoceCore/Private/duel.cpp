#include "sv/duel.h"

#include <algorithm>
#include <cmath>

#include "sv/ticks.h"

namespace sv::duel {
namespace {

constexpr double kFacing = kTau * 0.5;
/// As tools/blender/slayings.py and encores.py have them, scene by scene.
constexpr Scene kAll[kScenes] = {
	{0.78f, kFacing, 1.5f}, {0.46f, 0.0, 0.5f}, {0.42f, kFacing, 1.8f}, {0.42f, 0.0, 1.8f},   // vetraio
	{1.18f, kFacing, 0.8f}, {0.42f, 0.0, 1.6f}, {1.05f, kFacing, 1.4f}, {1.05f, 0.0, 0.8f},   // lucerna
	{0.92f, kFacing, 0.5f}, {1.46f, 0.0, 1.4f}, {1.96f, kFacing, 1.4f}, {0.50f, 0.0, 0.9f},   // pesatore
	{0.80f, kFacing, 0.5f}, {0.44f, 0.0, 0.5f}, {0.82f, kFacing, 1.5f}, {0.40f, 0.0, 1.7f},   // cantatrice
	{0.76f, kFacing, 0.5f}, {0.46f, 0.0, 0.5f}, {0.42f, kFacing, 1.5f}, {0.50f, 0.0, 1.8f},   // cerusico
	{0.80f, kFacing, 0.5f}, {0.56f, 0.0, 1.4f}, {0.42f, kFacing, 1.4f}, {0.46f, 0.0, 1.7f},   // giullare
	{0.62f, kTau * 0.25, 0.0f},                                                               // whoever lies there
	{0.42f, kFacing, 1.4f}, {0.42f, kFacing, 1.4f}, {0.42f, kFacing, 1.5f},                   // from above, in the same order
	{0.42f, kFacing, 1.4f}, {0.42f, kFacing, 1.4f}, {0.42f, kFacing, 1.4f},
	{0.56f, kFacing, 0.0f}, {0.98f, kFacing, 0.0f}, {1.02f, kFacing, 0.0f},                   // before a bench, in the same order
	{0.46f, kFacing, 0.0f}, {0.50f, kFacing, 0.0f}, {0.86f, kFacing, 0.0f},
	{1.30f, 0.0, 0.0f}};                                                                      // and from behind it
/// Metres by which both give way to a wall at a time, and at the most.
constexpr float kGives = 0.25f;
constexpr float kGivesMost = 2.0f;
/// Metres behind the feet of somebody who sits: from there on one is behind the bench, and not beside it.
constexpr float kEdgeOfIt = 0.86f;

/// Seconds between two looks along a flight.
constexpr double kLook = 0.04;

Vec3 ahead(double yaw) { return {float(std::sin(yaw)), 0.0f, float(std::cos(yaw))}; }

}  // namespace

const Scene& scene(int number) { return kAll[std::clamp(number, 0, kScenes - 1)]; }

Kind kind_of(int number) {
	if (number >= kBehind) return Kind::Behind;
	return number >= kBench ? Kind::Bench : number >= kAbove ? Kind::Above : number == kDown ? Kind::Down : Kind(number % kKinds);
}

int face_of(int number) {
	if (number == kDown || number >= kBehind) return -1;
	return number >= kBench ? number - kBench : number >= kAbove ? number - kAbove : number / kKinds;
}

bool on_a_bench(int number) { return number >= kBench; }

int choose(int face, const Figure& striker, const Figure& struck, bool runs, bool lies) {
	if (lies || face < 0 || face >= kPersonas) return kDown;
	if (struck.sitting == Sitting::Sits) {
		const Vec3 from = striker.at - struck.at;
		return from.dot(ahead(struck.yaw)) < -kEdgeOfIt ? kBehind : kBench + face;
	}
	const Vec3 way = struck.at - striker.at;
	const Vec3 looks = ahead(struck.yaw);
	const bool from_behind = double(way.x) * looks.x + double(way.z) * looks.z > 0.0;
	return face * kKinds + (runs ? 2 : 0) + (from_behind ? 1 : 0);
}

bool place(int number, Figure& striker, Figure& struck, const Streets& streets) {
	const Scene& is = scene(number);
	struck.steps_to = struck.at;
	if (on_a_bench(number)) {
		struck.turns_to = struck.yaw;
		striker.turns_to = std::remainder(struck.yaw - is.looks, kTau);
		striker.steps_to = struck.at - ahead(striker.turns_to) * is.apart;
		return streets.open(striker.steps_to);
	}
	if (kind_of(number) == Kind::Down) {
		// Whoever lies there stays as they lie, and is gone round.
		struck.turns_to = struck.yaw;
		striker.turns_to = std::remainder(struck.yaw - is.looks, kTau);
	} else {
		striker.turns_to = std::atan2(double(struck.at.x) - striker.at.x, double(struck.at.z) - striker.at.z);
		struck.turns_to = std::remainder(striker.turns_to + is.looks, kTau);
	}
	const Vec3 way = ahead(striker.turns_to);
	// It happens on the lower ground of the two: one jumps down to it, or pulls the other down.
	// Whoever lies there stays.
	const float ground = kind_of(number) == Kind::Down ? struck.at.y : std::min(struck.at.y, striker.at.y);
	const Vec3 meets = {struck.at.x, ground, struck.at.z};
	for (float back = 0.0f; back <= kGivesMost; back += kGives) {
		const Vec3 falls = meets - way * back;
		const Vec3 stands = falls - way * is.apart;
		const bool room = streets.open(stands) && streets.straight(falls, falls + way * is.room);
		if (!room) continue;
		struck.steps_to = falls;
		striker.steps_to = stands;
		return true;
	}
	striker.steps_to = meets - way * is.apart;
	if (!streets.open(striker.steps_to)) striker.steps_to = striker.at;
	return false;
}

int flight_ticks(Vec3 from, Vec3 to, bool jumps, const Tuning& t) {
	const double launch = jumps ? t.movement.gapjump_launch : 0.0;
	const double drop = std::max(double(from.y) - to.y, 0.0);
	const double takes = (launch + std::sqrt(launch * launch + 2.0 * kGravity * drop)) / kGravity;
	return net_ticks(std::max(takes, kLands), t);
}

Vec3 flown(Vec3 from, Vec3 to, double gone, double whole) {
	const double now = std::clamp(gone, 0.0, whole);
	const double rises = (double(to.y) - from.y) / whole + 0.5 * kGravity * whole;
	const Vec3 line = from + (to - from) * float(now / whole);
	return {line.x, float(from.y + rises * now - 0.5 * kGravity * now * now), line.z};
}

Vec3 carried(const Figure& striker, double now, const Tuning& t) {
	const double gone = (now - striker.since + striker.lead) / t.net.server_tick;
	return flown(striker.leaves, striker.steps_to, gone, double(striker.lead + net_ticks(kLands, t)) / t.net.server_tick);
}

bool flies(const Figure& striker, double now, const Tuning& t) {
	return striker.doing == Doing::Kills && kind_of(striker.scene) == Kind::Above && now - striker.since < net_ticks(kLands, t);
}

bool clear(Solids solids, Vec3 from, Vec3 to, double whole) {
	Vec3 at = from;
	for (double now = kLook; now < whole; now += kLook) {
		const Vec3 next = flown(from, to, now, whole);
		for (const float height : {0.4f, 1.0f, 1.7f}) {
			const Vec3 up = {0.0f, height, 0.0f};
			if (covered(solids, next + up) || cast_ray(solids, at + up, next + up)) return false;
		}
		at = next;
	}
	return true;
}

}  // namespace sv::duel

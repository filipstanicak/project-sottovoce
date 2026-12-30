#include "sv/duel.h"

#include <algorithm>
#include <cmath>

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
	{0.62f, kTau * 0.25, 0.0f}};
/// Metres by which both give way to a wall at a time, and at the most.
constexpr float kGives = 0.25f;
constexpr float kGivesMost = 2.0f;

Vec3 ahead(double yaw) { return {float(std::sin(yaw)), 0.0f, float(std::cos(yaw))}; }

}  // namespace

const Scene& scene(int number) { return kAll[std::clamp(number, 0, kScenes - 1)]; }

Kind kind_of(int number) { return number == kDown ? Kind::Down : Kind(number % kKinds); }

int choose(int face, const Figure& striker, const Figure& struck, bool runs, bool lies) {
	if (lies || face < 0 || face >= kPersonas) return kDown;
	const Vec3 way = struck.at - striker.at;
	const Vec3 looks = ahead(struck.yaw);
	const bool from_behind = double(way.x) * looks.x + double(way.z) * looks.z > 0.0;
	return face * kKinds + (runs ? 2 : 0) + (from_behind ? 1 : 0);
}

void place(int number, Figure& striker, Figure& struck, const Streets& streets) {
	const Scene& is = scene(number);
	struck.steps_to = struck.at;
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
		return;
	}
	striker.steps_to = meets - way * is.apart;
	if (!streets.open(striker.steps_to)) striker.steps_to = striker.at;
}

}  // namespace sv::duel

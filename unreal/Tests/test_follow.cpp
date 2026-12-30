// WALKED ALONG BY A COMPANY (US-0107), and what the Compass is drawn with.
#include <algorithm>
#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/camera_arm.h"
#include "sv/compass_math.h"
#include "sv/follow.h"
#include "sv/gait.h"
#include "sv/round.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

using sv::Round;
using sv::Vec3;

constexpr double kStep = 1.0 / 60.0;

bool check(bool good, const char* says) {
	if (!good) std::printf("follow: %s\n", says);
	return good;
}

/// Somebody with hands in the street, stepped as the game steps them, on open ground.
struct Walker {
	Round round;
	sv::Pawn pawn;
	sv::Command asked;
	/// Off for whoever is put somewhere and walks on open ground.
	bool walls = false;

	explicit Walker(std::uint64_t seed) : round(streets(), sv::vetraio::kSolid,
		{std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, 5, 48) {
		pawn.faces_its_way = true;
		pawn.position = round.player(sv::kYou).body.at;
		for (int i = 0; i < 400; ++i) tick();
	}
	static const sv::Streets& streets() {
		static const sv::Streets all = [] {
			sv::Streets s(sv::vetraio::kSolid, 120);
			s.open_from(sv::vetraio::kSpawns[0]);
			return s;
		}();
		return all;
	}
	void tick() {
		sv::Command last;
		for (int i = 0; i < 2; ++i) {
			last = asked;
			const auto led = round.led();
			if (led && !sv::follow::hands_on(asked)) last = sv::follow::steer(asked, pawn.position, *led, i * kStep, kTuning);
			pawn.yaw = sv::gait::turned(pawn, last, kStep, kTuning.movement);
			sv::gait::step(pawn, last, kStep, kTuning);
			const Vec3 before = pawn.position;
			pawn.position = pawn.position + pawn.velocity * float(kStep);
			if (walls) pawn.position = streets().step(before, pawn.position);
		}
		sv::Local you;
		you.at = pawn.position;
		you.yaw = pawn.yaw;
		you.look = asked.look_yaw;
		you.speed = pawn.velocity.length();
		you.state = pawn.state;
		you.hands_on = sv::follow::hands_on(last);
		round.tick(you);
	}
	bool somebody_runs() const {
		for (const sv::Figure& one : round.people()) {
			if (one.pace > 2.4 && one.at.distance_to(pawn.position) < 12.0f) return true;
		}
		return false;
	}
	bool hidden() const { return round.player(sv::kYou).heat.blending; }
	/// Goes into the net of a company that does, or does not, walk. False when there is none.
	bool walk_in(bool walking, bool with_hands) {
		const auto before = round.nets();
		tick();
		const auto after = round.nets();
		if (before.size() != after.size()) return false;
		for (std::size_t i = 0; i < after.size(); ++i) {
			const double pace = after[i].at.distance_to(before[i].at) * kTuning.net.server_tick;
			if (walking ? pace < 1.2 : pace > 0.05) continue;
			for (int n = 0; n < 20 && i < round.nets().size(); ++n) {
				pawn.position = round.nets()[i].at;
				asked.ahead = with_hands ? 0.01 : 0.0;
				tick();
			}
			asked.ahead = 0.0;
			return hidden();
		}
		return false;
	}
};

bool joins(Walker& w, bool walking, bool with_hands) {
	for (int i = 0; i < 200; ++i) if (w.walk_in(walking, with_hands)) return true;
	return check(false, "nobody to walk with");
}

/// No hand on the stick, and still hidden after as many metres as the company went.
bool goes_where_they_go() {
	bool good = true;
	int walks = 0;
	for (std::uint64_t seed = 31; seed <= 35; ++seed) {
		Walker w(seed);
		good &= joins(w, true, true);
		int led = 0;
		int hidden = 0;
		int lost = 0;
		double far = 0.0;
		for (int i = 0; i < 240; ++i) {
			const Vec3 from = w.pawn.position;
			w.tick();
			if (!w.round.led()) continue;
			far += w.pawn.position.distance_to(from);
			++led;
			hidden += w.hidden() ? 1 : 0;
			// Round a corner they draw in, and whoever is outside has a second and a half to catch up.
			lost = w.round.led()->at.distance_to(w.pawn.position) < 0.8f ? 0 : lost + 1;
			if (led > 60) good &= check(lost < 45, "falls out of its place");
		}
		if (led < 90) continue;
		++walks;
		good &= check(far > led * 0.8 * kTuning.crowd.npc_speed_stroll / kTuning.net.server_tick, "is not walked along");
		good &= check(hidden == led, "is walked along in the open");
	}
	return good & check(walks >= 3, "hardly anybody was walked along");
}

/// Between walls as well: where they go round a corner so does whoever is with them, and where they
/// stop to talk they make room.
bool goes_round_corners() {
	int walks = 0;
	int lost = 0;
	for (std::uint64_t seed = 60; seed < 84; ++seed) {
		Walker w(seed);
		if (!joins(w, true, true)) return false;
		w.walls = true;
		++walks;
		for (int i = 0; i < 900; ++i) {
			w.tick();
			// Struck down, or among people who run for their lives, nobody stays hidden.
			if (w.round.player(sv::kYou).body.doing != sv::Doing::Moves || w.somebody_runs()) break;
			if (w.hidden()) continue;
			++lost;
			break;
		}
	}
	std::printf("follow: %d of %d lost on the way\n", lost, walks);
	return check(lost * 12 <= walks, "a corner takes people from their company");
}

/// They stop to talk, and whoever came along steps up into their circle instead of standing behind them.
bool stops_among_them() {
	const float ring = float(kTuning.crowd.circle_radius);
	int stops = 0;
	bool good = true;
	for (std::uint64_t seed = 60; seed < 72; ++seed) {
		Walker w(seed);
		if (!joins(w, true, true)) return false;
		w.walls = true;
		int stands = 0;
		for (int i = 0; i < 1200 && stands < 90 && w.hidden() && !w.somebody_runs(); ++i) {
			w.tick();
			const auto led = w.round.led();
			stands = !led || led->velocity.length() < 0.01f ? stands + 1 : 0;
		}
		if (stands < 90) continue;
		++stops;
		float near = 99.0f;
		for (const sv::Net& net : w.round.nets()) near = std::min(near, net.at.distance_to(w.pawn.position));
		good &= check(near < ring + 0.5f, "is left standing behind them");
	}
	return good & check(stops >= 4, "hardly any company stopped");
}

/// Standing with them it stands, and when they set off it sets off.
bool sets_off_with_them() {
	Walker w(32);
	bool good = joins(w, false, true);
	const Vec3 from = w.pawn.position;
	good &= check(!w.round.led(), "is led by a company that stands");
	for (int i = 0; i < 900 && !w.round.led(); ++i) w.tick();
	good &= check(w.round.led().has_value() && w.pawn.position.distance_to(from) < 0.1f, "a company sets off without its guest");
	for (int i = 0; i < 90; ++i) w.tick();
	return good & check(w.pawn.position.distance_to(from) > 2.0f && w.hidden(), "a guest is left standing");
}

bool walks_out_at_once() {
	Walker w(33);
	bool good = joins(w, true, true);
	for (int i = 0; i < 20; ++i) w.tick();
	good &= check(w.round.led().has_value(), "is not led");
	w.asked.right = 1.0;
	w.tick();
	good &= check(!w.round.led(), "the stick does not take them out");
	for (int i = 0; i < 6; ++i) w.tick();
	const Vec3 side = sv::camera_arm::right(w.asked.look_yaw);
	return good & check(w.pawn.velocity.dot(side) > 1.5f, "the stick does not lead");
}

/// Whoever only stands there is not swept off by people who come by.
bool nobody_is_swept_along() {
	Walker w(34);
	for (int i = 0; i < 60; ++i) w.tick();
	bool good = joins(w, true, false);
	good &= check(!w.round.led(), "somebody standing there is swept along");
	return good;
}

/// Drawn with it, a ring is a wedge far off and whole at arm's length.
bool the_ring_opens() {
	const sv::CompassTuning& t = kTuning.compass;
	bool good = check(std::abs(sv::compass::arc_halfwidth_for(60.0, t) - 12.0 * sv::kPi / 180.0) < 0.01, "far off the Compass is no wedge");
	good &= check(sv::compass::arc_halfwidth_for(40.0, t) < 0.6, "at forty metres it is too wide");
	good &= check(sv::compass::arc_halfwidth_for(25.0, t) < sv::kPi * 0.6, "it is full too early");
	return good & check(std::abs(sv::compass::arc_halfwidth_for(t.lock_range, t) - sv::kPi) < 0.01, "in reach it is not whole");
}

}  // namespace

bool walks_along() {
	bool good = goes_where_they_go();
	good &= goes_round_corners();
	good &= stops_among_them();
	good &= sets_off_with_them();
	good &= walks_out_at_once();
	good &= nobody_is_swept_along();
	return good & the_ring_opens();
}

}  // namespace sv_test

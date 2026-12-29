// THROUGH THE AIR AND ONTO A HOLD (ADR-0030): a jump at a wall, a leap from window to window, a
// push off the wall, and hands kept out on the way down.
#include "climber.h"
#include "sv/figure.h"
#include "sv/leaps.h"
#include "sv/vetraio.gen.h"
#include "sv/vetraio_holds.gen.h"

namespace sv_test {
namespace {

using sv::PawnState;
using sv::Vec3;
using sv::figure::Act;

constexpr Vec3 kOut{0.0f, 0.0f, -1.0f};
/// Looked at from the side of the smaller z, where right is the smaller x. A house, one across the
/// street from its left half, and a flat roof beside it.
const sv::Box kStreet[] = {
	{"street", {0.0f, -0.5f, 0.0f}, {80.0f, 1.0f, 80.0f}},
	{"house", {0.0f, 6.0f, 5.0f}, {30.0f, 12.0f, 10.0f}},
	{"across", {10.0f, 3.0f, -5.0f}, {8.0f, 6.0f, 4.0f}},
	{"shed", {-12.0f, 1.5f, -3.0f}, {4.0f, 3.0f, 3.0f}},
	{"buttress", {-12.4f, 6.0f, -0.6f}, {0.4f, 12.0f, 1.2f}},
};
constexpr sv::Hold sill(float from, float to, float y) { return {{from, y, -0.1f}, {to, y, -0.1f}, kOut, 0.1f}; }
const sv::Hold kFront[] = {
	sill(-1.0f, 0.0f, 3.6f),   // The first window, 3.6 m up: for a runner alone.
	sill(-2.0f, -1.9f, 3.6f),  // 0.9 m on: a bracket, further than an arm reaches.
	sill(-4.6f, -3.6f, 3.4f),  // 1.6 m on again.
	sill(-8.5f, -7.5f, 3.4f),  // 2.9 m on: too far.
	sill(-1.0f, 0.0f, 5.5f),   // 1.9 m above the first: beyond a pull.
	sill(-1.0f, 0.0f, 8.1f),   // 2.6 m above that: beyond a leap.
	sill(4.0f, 14.0f, 3.6f),   // A long course.
	sill(4.0f, 5.0f, 2.4f),    // And something under it.
	sill(1.8f, 2.2f, 4.3f),    // Higher than anybody comes from the street.
	sill(-11.6f, -11.0f, 3.6f), sill(-14.0f, -13.2f, 3.6f),  // On either side of the buttress.
};
constexpr double kOff = 0.54;  // The body of somebody hanging there, from the wall.

struct Runner : Climber {
	Runner(float x, float from_the_wall, PawnState state = PawnState::Run) : Climber(kStreet, kFront, {x, 0.0f, -from_the_wall}, state) {
		asked.ahead = 1.0;
		asked.buttons = state == PawnState::Run ? sv::buttons::kRun : 0;
		pawn.velocity = {0.0f, 0.0f, state == PawnState::Run ? 4.5f : 2.2f};
	}
	/// Hanging still at the hold it began at.
	void rest() { ask(0.0, 0.0, 90); }
	void leap(double right, double ahead) {
		ask(right, ahead, 0);
		press();
	}
	/// Steps until it is not in the air any more, and says how many that took.
	int land() {
		int steps = 0;
		const auto flies = [&] { return pawn.manoeuvre == sv::Manoeuvre::Leap || pawn.state == PawnState::Drop || !(pawn.grounded || climbs()); };
		while (flies() && steps < kLongest) {
			step();
			++steps;
		}
		return steps;
	}
};

Runner hangs_at(float x, float height) {
	Runner c(x, 0.6f);
	c.press();
	c.rest();
	if (!c.on(height)) std::printf("leaps: nobody hangs at %.1f, %.1f to begin with\n", x, height);
	return c;
}

bool check(bool good, const char* what) {
	if (!good) std::printf("leaps: %s\n", what);
	return good;
}

/// Runs, presses that far from the wall and does nothing more.
bool jumps_and_hangs(float from_the_wall, PawnState state, float x, float height) {
	Runner c(x, from_the_wall, state);
	c.press();
	for (int i = 0; i < 90 && !c.climbs(); ++i) c.step();
	return c.climbs() && c.pawn.grip.at.y == height;
}

bool a_jump_at_a_wall_takes_hold() {
	bool good = check(jumps_and_hangs(0.7f, PawnState::Run, -0.5f, 3.6f), "a runner at the wall does not get up to the sill");
	good &= check(jumps_and_hangs(2.0f, PawnState::Run, -0.5f, 3.6f), "a jump two metres before the wall ends at no hold");
	good &= check(jumps_and_hangs(1.4f, PawnState::Stroll, 4.5f, 2.4f), "a walker's jump ends at no hold");
	good &= check(!jumps_and_hangs(1.4f, PawnState::Stroll, -0.5f, 3.6f), "a walker jumps as high as a runner");
	good &= check(!jumps_and_hangs(2.0f, PawnState::Run, 2.0f, 4.3f), "jumping first makes the wall lower");
	Runner away(4.5f, 1.1f);
	away.press();
	away.asked.ahead = 0.0;
	away.step(90);
	good &= check(!away.climbs(), "a jump takes hold of a wall nobody asked for");
	Runner walks(-0.5f, 2.0f);
	walks.step(90);
	return good & check(!walks.climbs(), "running at a wall climbs it without the button");
}

bool a_button_kept_down_runs_up_the_wall() {
	Runner c(-0.5f, 6.0f);
	c.asked.buttons |= sv::buttons::kTraverse;
	c.step(150);
	return check(c.climbs(), "with the button kept down the wall is not taken");
}

bool goes_up_as_a_throw_does() {
	Runner c(-0.5f, 0.6f);
	c.press();
	bool good = check(sv::figure::acting(c.pawn, kTuning).act == Act::WallRun, "no foot is set on the wall");
	const double rise = 3.6 - sv::holds::kHang;
	const int steps = c.land();
	good &= check(std::abs(steps * kDt - std::sqrt(2.0 * rise / sv::kGravity)) < 0.15, "gravity does not say how long it takes");
	const Vec3 at = c.pawn.position;
	return good & check(std::abs(at.y - rise) < 0.01 && std::abs(at.z + kOff) < 0.01, "the body is not under the hold");
}

bool crosses_from_window_to_window() {
	Runner c = hangs_at(-0.9f, 3.6f);
	c.leap(1.0, 0.0);
	bool good = check(sv::figure::acting(c.pawn, kTuning).act == Act::LeapRight, "it does not leap to the right");
	good &= check(c.land() * kDt < 0.8 && c.climbs() && c.pawn.grip.at.x < -1.8f, "the next hold is not leapt to");
	c.leap(1.0, 0.0);
	c.asked.right = 0.0;
	c.land();
	good &= check(c.on(3.4f) && c.pawn.grip.at.x < -3.8f, "a window a little lower is not leapt to, or only by a finger");
	c.rest();
	c.leap(-1.0, 0.0);
	good &= check(sv::figure::acting(c.pawn, kTuning).act == Act::LeapLeft, "it does not leap to the left");
	c.asked.right = 0.0;
	c.land();
	good &= check(c.on(3.6f), "there is no way back");
	Runner beside = hangs_at(-11.4f, 3.6f);
	beside.leap(1.0, 0.0);
	beside.step(120);
	return good & check(beside.pawn.position.x > -12.2f, "it leaps through a buttress");
}

/// With the stick alone: hand over hand where something is, through the air where nothing is.
bool never_glides_over_bare_wall() {
	Runner c = hangs_at(-0.9f, 3.6f);
	c.ask(1.0, 0.0, 0);
	bool leapt = false;
	for (int i = 0; i < 120; ++i) {
		c.step();
		leapt = leapt || c.pawn.manoeuvre == sv::Manoeuvre::Leap;
		const float x = c.pawn.position.x;
		if (x < -1.1f && x > -1.8f && c.pawn.manoeuvre != sv::Manoeuvre::Leap) return check(false, "it glides over the bare wall");
	}
	bool good = check(leapt && c.pawn.grip.at.x < -1.8f && c.pawn.grip.at.x > -2.1f, "the stick alone does not cross a short gap");
	Runner along = hangs_at(12.0f, 3.6f);
	along.ask(1.0, 0.0, 0);
	for (int i = 0; i < 120; ++i) {
		along.step();
		good &= along.pawn.manoeuvre != sv::Manoeuvre::Leap;
	}
	return check(good, "it leaps where there is a course to hold on to");
}

bool leaps_up_and_no_further_than_it_may() {
	Runner c = hangs_at(-0.5f, 3.6f);
	c.ask(0.0, 1.0, 120);
	bool good = check(c.on(3.6f), "a pull is as long as a leap");
	c.leap(0.0, 1.0);
	good &= check(sv::figure::acting(c.pawn, kTuning).act == Act::LeapUp, "it does not leap upwards");
	c.asked.ahead = 0.0;
	c.land();
	good &= check(c.on(5.5f), "the sill above is not leapt to");
	c.leap(0.0, 1.0);
	c.step(8);
	good &= check(c.pawn.position.y > 5.5f - sv::holds::kHang + 0.1f, "with nothing in reach it does not even try");
	c.asked.ahead = 0.0;
	c.land();
	return good & check(c.on(5.5f), "it does not come back to where it held on");
}

bool pushes_off_the_wall() {
	Runner c = hangs_at(-0.5f, 3.6f);
	c.leap(0.0, 0.0);
	c.step(5);
	bool good = check(c.pawn.state == PawnState::Drop && std::cos(sv::figure::acting(c.pawn, kTuning).yaw) < -0.9, "it does not turn from the wall");
	good &= check(c.pawn.position.y > 3.6f - sv::holds::kHang, "a push off the wall gains no height");
	c.land();
	good &= check(c.pawn.grounded && c.pawn.position.y == 0.0f && c.pawn.position.z < -3.5f, "it does not come down in the street");
	Runner blocked = hangs_at(10.0f, 3.6f);
	blocked.leap(0.0, 0.0);
	bool through = false;
	for (int i = 0; i < 120; ++i) {
		blocked.step();
		through = through || sv::covered(kStreet, blocked.pawn.position + Vec3{0.0f, 1.0f, 0.0f});
	}
	good &= check(!through && blocked.pawn.grounded && blocked.pawn.position.y == 0.0f, "it goes through the house across the street");
	return good;
}

bool lands_on_what_is_beside_it() {
	const sv::Landing on = sv::leaps::landing(kStreet, {-8.0f, 2.5f, -2.5f}, {-1.0f, 0.0f, 0.0f}, kTuning.movement);
	bool good = check(on.found && on.at.y == 3.0f && on.at.x < -10.0f, "a roof beside the wall is not landed on");
	const sv::Landing none = sv::leaps::landing(kStreet, {0.0f, 90.0f, -60.0f}, kOut, kTuning.movement);
	return good & check(!none.found, "there is ground where there is none");
}

/// From the end of the last window, where nothing is in reach to the right.
bool hands_kept_out_catch() {
	Runner c = hangs_at(4.5f, 3.6f);
	c.asked.ahead = -1.0;
	c.asked.buttons = sv::buttons::kTraverse;
	c.step();
	c.asked.ahead = 0.0;
	c.step(90);
	bool good = check(c.on(2.4f), "a hand kept out does not close on the hold below");
	Runner taps = hangs_at(4.5f, 3.6f);
	taps.asked.ahead = -1.0;
	taps.press();
	taps.asked.ahead = 0.0;
	taps.step(90);
	good &= check(taps.pawn.grounded && !taps.climbs(), "a press that has ended still holds on");
	Runner same = hangs_at(12.0f, 3.6f);
	same.asked.ahead = -1.0;
	same.asked.buttons = sv::buttons::kTraverse;
	same.step(90);
	return good & check(!same.climbs(), "it takes hold again of what it has just let go");
}

bool one_leap_follows_another() {
	Runner c = hangs_at(-0.9f, 3.6f);
	c.leap(1.0, 0.0);
	const int flight = sv::leaps::flight_ticks(c.pawn, kTuning);
	c.step(flight - 5);
	c.press();
	c.step(8);
	return check(c.pawn.manoeuvre == sv::Manoeuvre::Leap && c.pawn.grip.at.x < -3.0f, "a press just before the catch is lost");
}

/// They leave the one hold, are nobody's on the way, and are on the other when the body is.
bool hands_leave_and_arrive() {
	Runner c = hangs_at(-0.9f, 3.6f);
	c.leap(1.0, 0.0);
	bool free = false, one = false;
	while (c.pawn.manoeuvre == sv::Manoeuvre::Leap) {
		const sv::figure::Hands now = sv::figure::hands(c.pawn, kTuning);
		free = free || (now.left_holds == 0.0 && now.right_holds == 0.0);
		one = one || (now.right_holds == 1.0 && now.left_holds < 1.0);
		c.step();
	}
	const sv::figure::Hands there = sv::figure::hands(c.pawn, kTuning);
	bool good = check(free && one, "the hands never let go, or both close at once");
	return good & check(there.left_holds == 1.0 && std::abs(there.right.x + 2.0f) < 0.11f, "the hands are not where the hold is");
}

/// In the district itself: where the arms can go no further along, a leap mostly can, and every
/// one of them ends hanging from something without having been in a wall.
bool the_district_can_be_leapt() {
	int ends = 0, onwards = 0, flown = 0;
	bool good = true;
	for (std::size_t i = 0; i < std::size(sv::vetraio::kHolds); i += 3) {
		const sv::Hold& hold = sv::vetraio::kHolds[i];
		const Vec3 right{hold.out.z, 0.0f, -hold.out.x};
		const Vec3 end = (hold.to - hold.from).dot(right) > 0.0f ? hold.to : hold.from;
		Climber c(sv::vetraio::kSolid, sv::vetraio::kHolds, {}, PawnState::Climb);
		c.pawn.grounded = false;
		c.pawn.grip = {true, end, end, end, hold.out, hold.proud, false, {}};
		c.pawn.position = sv::holds::body_at(c.pawn.grip);
		c.pawn.manoeuvre = sv::Manoeuvre::Hold;
		c.pawn.way_from = c.pawn.way_to = c.pawn.position;
		c.asked.look_yaw = std::atan2(-hold.out.x, -hold.out.z);
		const sv::Probe p = sv::traversal::look(c.pawn, c.solids, c.front, kTuning.movement);
		if (p.right.found && p.right.at.distance_to(end) < 0.75f) continue;
		++ends;
		if (!p.leap_right.found) continue;
		++onwards;
		if (onwards % 6 != 0) continue;
		++flown;
		c.asked.right = 1.0;
		c.press();
		c.asked.right = 0.0;
		for (int k = 0; k < kLongest && c.pawn.manoeuvre == sv::Manoeuvre::Leap; ++k) {
			c.step();
			good &= !sv::covered(c.solids, c.pawn.position + Vec3{0.0f, 1.0f, 0.0f});
		}
		good &= c.climbs() && c.pawn.grip.at.distance_to(p.leap_right.at) < 0.01f;
	}
	std::printf("leaps: %d places where the arms end; at %d a leap goes on, %d of them flown\n", ends, onwards, flown);
	good = check(good, "a leap in the district ends in a wall or in the air");
	return good & check(flown > 30 && onwards * 10 >= ends * 6, "most windows cannot be leapt between");
}

}  // namespace

bool leaps_from_hold_to_hold() {
	bool good = a_jump_at_a_wall_takes_hold();
	good &= a_button_kept_down_runs_up_the_wall();
	good &= goes_up_as_a_throw_does();
	good &= crosses_from_window_to_window();
	good &= never_glides_over_bare_wall();
	good &= leaps_up_and_no_further_than_it_may();
	good &= pushes_off_the_wall();
	good &= lands_on_what_is_beside_it();
	good &= hands_kept_out_catch();
	good &= one_leap_follows_another();
	good &= hands_leave_and_arrive();
	good &= the_district_can_be_leapt();
	return good;
}

}  // namespace sv_test

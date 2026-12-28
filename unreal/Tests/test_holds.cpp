// CLIMBING FROM HOLD TO HOLD (ADR-0029), which the reference build does not know: a wall made for
// it, with a course, two sills and a rim, and what may and may not be done there.
#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/figure.h"
#include "sv/gait.h"
#include "sv/holds.h"
#include "sv/ticks.h"
#include "sv/traversal.h"

namespace sv_test {
namespace {

using sv::PawnState;
using sv::Vec3;

constexpr double kDt = 1.0 / 60.0;
constexpr int kLongest = 1200;
/// Its face is the plane z = 0, and it is looked at from the side of the smaller z.
const sv::Box kWorld[] = {{"street", {0.0f, -0.5f, 0.0f}, {60.0f, 1.0f, 60.0f}}, {"house", {0.0f, 4.0f, 5.0f}, {20.0f, 8.0f, 10.0f}}};
constexpr Vec3 kOut{0.0f, 0.0f, -1.0f};
const sv::Hold kFront[] = {
	{{-4.0f, 2.8f, -0.1f}, {-3.0f, 2.8f, -0.1f}, kOut, 0.1f},
	{{-6.0f, 3.6f, -0.1f}, {6.0f, 3.6f, -0.1f}, kOut, 0.1f},
	{{-3.0f, 5.0f, -0.2f}, {-2.0f, 5.0f, -0.2f}, kOut, 0.2f},
	{{-3.0f, 6.4f, -0.1f}, {-2.0f, 6.4f, -0.1f}, kOut, 0.1f},
	{{-6.0f, 7.8f, -0.6f}, {6.0f, 7.8f, -0.6f}, kOut, 0.6f, 8.0f},
};

/// The same house with its traps, one to a place along it: `odd_places`.
const sv::Box kOddWorld[] = {kWorld[0], kWorld[1], {"slab", {0.0f, 4.92f, -0.5f}, {2.0f, 0.16f, 1.0f}}, {"board", {4.0f, 4.35f, -0.5f}, {2.0f, 0.1f, 1.0f}}};
constexpr sv::Hold spot(float x, float y, float top = sv::Hold::kNoTop) { return {{x, y, -0.1f}, {x, y, -0.1f}, kOut, 0.1f, top}; }
const sv::Hold kOddFront[] = {
	spot(-9.5f, 2.8f), spot(-9.5f, 1.6f), spot(-7.5f, 5.0f), spot(-7.5f, 6.9f), spot(-4.0f, 5.0f), spot(-3.1f, 6.0f),
	spot(0.0f, 3.6f), spot(0.0f, 5.1f), spot(4.0f, 3.6f), spot(4.0f, 5.1f), spot(8.0f, 7.35f, 7.6f),
};

struct Climber {
	sv::Solids solids = kWorld;
	sv::Holds front = kFront;
	sv::Pawn pawn;
	sv::Command asked;
	bool good = true;

	explicit Climber(float x, PawnState state = PawnState::Idle) {
		pawn.position = {x, 0.0f, -0.6f};
		pawn.state = state;
	}
	void step(int times = 1) {
		for (int i = 0; i < times; ++i) {
			pawn.probe = sv::traversal::look(pawn, solids, front, kTuning.movement);
			sv::gait::step(pawn, asked, kDt, kTuning);
			if (sv::traversal::drives_position(pawn.state) || pawn.grounded) continue;
			pawn.velocity.y -= float(sv::kGravity * kDt);
			pawn.position = pawn.position + pawn.velocity * float(kDt);
		}
	}
	void press() {
		asked.buttons |= sv::buttons::kTraverse;
		step();
		asked.buttons &= ~sv::buttons::kTraverse;
	}
	void ask(double right, double ahead, int times) {
		asked.right = right;
		asked.ahead = ahead;
		step(times);
	}
	/// Climbs until it hangs at that height. A rule gone wrong ends the test; it never hangs it.
	void up_to(float height) {
		ask(0.0, 1.0, 0);
		for (int i = 0; i < kLongest && !on(height); ++i) step();
		ask(0.0, 0.0, 60);
	}
	bool on(float height) const { return pawn.state == PawnState::Climb && pawn.grip.found && std::fabs(pawn.grip.at.y - height) < 0.01f; }
};

bool check(bool good, const char* what) {
	if (!good) std::printf("holds: %s\n", what);
	return good;
}

bool takes_only_what_is_in_reach() {
	Climber blank(3.0f);
	blank.press();
	bool good = check(blank.pawn.state != PawnState::Climb, "a bare wall is climbed from a standstill");
	Climber stands(-3.5f);
	stands.press();
	good &= check(stands.on(2.8f), "a low sill is not taken standing");
	Climber runs(3.0f, PawnState::Run);
	runs.press();
	good &= check(runs.on(3.6f), "the course is not taken at a run");
	Climber away(-3.5f);
	away.pawn.yaw = sv::kPi;
	away.press();
	good &= check(!away.pawn.grip.found, "a hold behind the back is taken");
	sv::Pawn bare = blank.pawn;
	bare.probe = sv::traversal::look(bare, kWorld, kTuning.movement);
	return good & check(sv::traversal::classify(Climber(3.0f).pawn, kTuning.movement) == sv::Manoeuvre::None, "not looked is not nothing there");
}

bool hangs_until_it_is_asked() {
	Climber c(-2.5f, PawnState::Run);
	c.press();
	c.step(60);
	const Vec3 there = c.pawn.position;
	c.step(120);
	bool good = check(c.on(3.6f) && there.distance_to(c.pawn.position) == 0.0f, "it climbs on by itself");
	const sv::figure::Hands hands = sv::figure::hands(c.pawn, kTuning);
	good &= check(hands.left_holds == 1.0 && std::fabs(hands.left.y - 3.6f) < 1e-4f && std::fabs(hands.left.z + 0.1f) < 1e-4f, "the left hand is beside the hold");
	good &= check(hands.right.x < hands.left.x, "the hands are crossed");
	c.ask(0.0, 1.0, 1);
	c.ask(0.0, 0.0, 60);
	good &= check(c.on(5.0f), "one push does not reach the next sill");
	c.ask(0.0, 1.0, 200);
	return good & check(c.pawn.state != PawnState::Climb && std::fabs(c.pawn.position.y - 8.0f) < 0.01f && c.pawn.position.z > 0.3f, "it does not end standing on the roof");
}

bool goes_aside_and_ends_where_the_hold_does() {
	Climber c(2.9f, PawnState::Run);
	c.press();
	c.step(60);
	const float from = c.pawn.position.x;
	c.ask(1.0, 0.0, 60);
	bool good = check(c.pawn.position.x < from - 1.5f, "right is not to the right");
	c.asked.look_yaw = sv::kPi;
	const float turned = c.pawn.position.x;
	c.ask(1.0, 0.0, 60);
	good &= check(c.pawn.position.x > turned + 1.5f, "aside does not follow the view");
	c.ask(1.0, 0.0, 300);
	good &= check(c.on(3.6f) && std::fabs(c.pawn.grip.at.x - 6.0f) < 0.01f, "it goes on beyond the end");
	c.asked.look_yaw = 0.0;
	c.ask(0.0, 1.0, 60);
	return good & check(c.on(3.6f), "there is a way up where nothing is");
}

bool lets_go_only_when_it_means_to() {
	Climber low(-3.5f);
	low.press();
	low.step(60);
	low.ask(0.0, -1.0, 90);
	bool good = check(low.pawn.grounded && std::fabs(low.pawn.position.y) < 0.01f, "it does not step down from the last hold");
	Climber high(-2.5f, PawnState::Run);
	high.press();
	high.up_to(6.4f);
	good &= check(high.on(6.4f), "it did not stop where it was asked to");
	high.asked.ahead = -1.0;
	high.press();
	good &= check(high.pawn.state == PawnState::Drop, "pulling back and pressing does not let go");
	return good;
}

/// Lets go of the upper sill and presses again `late` steps after the lower one went by.
bool catches(int late) {
	Climber c(-2.2f, PawnState::Run);
	c.press();
	c.up_to(6.4f);
	c.asked.ahead = -1.0;
	c.press();
	c.asked.ahead = 0.0;
	for (int i = 0; i < kLongest && c.pawn.position.y > 1.7f; ++i) c.step();
	int since = 0;
	while (c.pawn.state == PawnState::Drop && since < late) {
		c.step();
		since = c.pawn.probe.first.found ? 0 : since + 1;
	}
	if (c.pawn.state != PawnState::Drop) return false;
	c.press();
	return c.on(3.6f);
}

/// High in the air beside nothing, `after` steps since the last hold went by.
bool forgives(int after) {
	Climber c(0.0f);
	c.pawn.position.y = 50.0f;
	c.pawn.grounded = false;
	c.pawn.hold_magnet = sv::step_ticks(kTuning.movement.traverse_magnet_window, kTuning);
	c.pawn.hold_seen.found = true;
	c.step(after);
	c.press();
	return c.pawn.state == PawnState::Climb;
}

bool catches_a_hold_late() {
	bool good = check(catches(0), "a fall is not caught at a hold");
	good &= check(catches(1), "a hold that has just gone by is not caught");
	const int window = sv::step_ticks(kTuning.movement.traverse_magnet_window, kTuning);
	good &= check(forgives(window - 2) && !forgives(window - 1), "the late grab is not as long as its tunable");
	return good;
}

/// Hangs at one of the odd places, having caught it in a fall, and is asked for something.
bool stays(float x, float y, double ahead) {
	Climber c(x, PawnState::Drop);
	c.solids = kOddWorld;
	c.front = kOddFront;
	c.pawn.manoeuvre = sv::Manoeuvre::Drop;
	c.pawn.grounded = false;
	c.pawn.position.y = y - float(sv::holds::kHang);
	c.pawn.way_from = c.pawn.position;
	c.pawn.way_to = {x, 0.0f, -0.6f};
	c.pawn.peak_y = c.pawn.position.y;
	c.press();
	c.step(30);
	if (!check(c.on(y), "an odd place is not hung from at all")) return false;
	c.ask(0.0, ahead, 120);
	if (!c.on(y)) std::printf("holds: from %.1f at %.1f it went to %.2f\n", y, x, c.pawn.position.y);
	return c.on(y);
}

bool odd_places() {
	bool good = check(stays(-7.5f, 5.0f, 1.0), "it reaches further than its tunable");
	good &= check(stays(-7.5f, 6.9f, -1.0), "it lets itself fall five metres unasked");
	good &= check(stays(-4.0f, 5.0f, 1.0), "it climbs askew");
	good &= check(stays(0.0f, 3.6f, 1.0), "it hangs with its head in a slab");
	good &= check(stays(4.0f, 3.6f, 1.0), "it climbs through a board");
	good &= check(stays(8.0f, 7.35f, 1.0), "it stands up on a roof that is not there");
	Climber low(-9.5f);
	low.solids = kOddWorld;
	low.front = kOddFront;
	low.press();
	low.step(60);
	good &= check(low.on(2.8f), "the low hold is not taken");
	bool under = false;
	low.asked.ahead = -1.0;
	for (int i = 0; i < 90; ++i) {
		low.step();
		under = under || low.pawn.position.y < -0.01f;
	}
	return good & check(!under && low.pawn.grounded, "it climbs down into the ground");
}

bool hands_do_not_jump() {
	Climber c(-2.5f, PawnState::Run);
	c.press();
	c.asked.ahead = 1.0;
	bool good = true;
	sv::figure::Hands last;
	double turn = 0.0;
	bool over = false, held = false;
	for (int i = 0; i < kLongest && c.pawn.state == PawnState::Climb; ++i) {
		const sv::figure::Hands now = sv::figure::hands(c.pawn, kTuning);
		const double yaw = sv::figure::acting(c.pawn, kTuning).yaw;
		over = over || c.pawn.manoeuvre == sv::Manoeuvre::Climb;
		held = held || (c.pawn.manoeuvre == sv::Manoeuvre::Climb && now.left_holds == 1.0 && now.right_holds == 1.0);
		if (last.left_holds == 1.0 && now.left_holds == 1.0) {
			good &= now.left.distance_to(last.left) < 0.2f && now.right.distance_to(last.right) < 0.2f;
		}
		good &= std::fabs(yaw - turn) < 1e-6;
		last = now;
		turn = yaw;
		c.step();
	}
	good &= check(over && held, "the hands leave the rim before the body is over it");
	good &= c.pawn.state != PawnState::Climb;
	return check(good, "a hand jumps, or the figure turns from the wall");
}

}  // namespace

bool climbs_by_holds() {
	bool good = takes_only_what_is_in_reach();
	good &= hangs_until_it_is_asked();
	good &= goes_aside_and_ends_where_the_hold_does();
	good &= lets_go_only_when_it_means_to();
	good &= catches_a_hold_late();
	good &= odd_places();
	good &= hands_do_not_jump();
	return good;
}

}  // namespace sv_test

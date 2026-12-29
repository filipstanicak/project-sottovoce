// The poses of a climb have nothing to agree with in the reference build, which has none. What
// they owe the eye is held here: no jump between two steps, and the wall where the hands are.
#include <cmath>
#include <cstdio>

#include "cases.h"
#include "sv/figure.h"
#include "sv/traversal.h"

namespace {

using sv::figure::Act;

sv::Pawn climber(double height) {
	sv::Pawn pawn;
	pawn.state = sv::PawnState::Climb;
	pawn.manoeuvre = sv::Manoeuvre::Climb;
	pawn.way_to = {0.6f, float(height), 0.0f};
	pawn.yaw = 2.0;  // Its player looks elsewhere.
	return pawn;
}

bool check(bool good, const char* what) {
	if (!good) std::printf("figure: %s\n", what);
	return good;
}

/// Climbs by hand, a centimetre at a time, and watches the pose.
bool climbs_without_a_jump(const sv::Tuning& t) {
	sv::Pawn pawn = climber(4.4);
	sv::figure::Acting last = sv::figure::acting(pawn, t);
	bool good = check(last.act == Act::Climb, "a climb does not begin with climbing");
	for (int cm = 1; cm <= 500; ++cm) {
		pawn.position = cm <= 440 ? sv::Vec3{0.0f, float(cm / 100.0), 0.0f} : sv::Vec3{float((cm - 440) / 100.0), 4.4f, 0.0f};
		const sv::figure::Acting now = sv::figure::acting(pawn, t);
		const double turned = now.act == Act::Climb ? 1.0 : 0.0;
		double by = now.part - last.part;
		if (now.act != last.act) by = now.part + (1.0 - last.part);
		by -= by < -0.5 ? -turned : 0.0;
		good &= check(by >= 0.0 && by < 0.03, "the pose jumps on the wall");
		good &= check(std::fabs(now.yaw - 1.5707963) < 1e-6, "it turns away from the wall");
		last = now;
	}
	return good & check(last.act == Act::TopOut && last.part > 0.999, "it does not end standing on top");
}

/// A jump keeps its arms; a fall from a roof goes round and round, by the metre.
bool plunges_from_high_up(const sv::Tuning& t) {
	sv::Pawn pawn;
	pawn.grounded = false;
	pawn.velocity.y = -6.0f;
	bool good = check(sv::figure::acting(pawn, t).act == Act::Air, "a jump down flails");
	pawn.velocity.y = -7.0f;
	pawn.position.y = 9.0f;
	double last = sv::figure::acting(pawn, t).part;
	for (int cm = 0; cm < 900; cm += 10) {
		pawn.position.y -= 0.1f;
		const sv::figure::Acting now = sv::figure::acting(pawn, t);
		const double by = now.part - last + (now.part < last - 0.5 ? 1.0 : 0.0);
		good &= check(now.act == Act::Plunge && by > 0.0 && by < 0.05, "a fall does not go round");
		last = now.part;
	}
	return good;
}

bool falls_and_lands(const sv::Tuning& t) {
	sv::Pawn pawn = climber(0.0);
	pawn.state = sv::PawnState::Drop;
	pawn.manoeuvre = sv::Manoeuvre::Drop;
	pawn.way_from = {0.0f, 6.0f, 0.0f};
	const int flight = sv::traversal::flight_ticks(pawn, t);
	bool good = check(sv::figure::acting(pawn, t).part == 0.5, "a drop is not a leap");
	pawn.state_timer = flight - 1;
	good &= check(sv::figure::acting(pawn, t).act == Act::Air, "it lands before the ground");
	pawn.state_timer = flight;
	good &= check(sv::figure::acting(pawn, t).act == Act::Land, "it does not land");
	pawn.state = sv::PawnState::Idle;
	good &= check(sv::figure::acting(pawn, t).act == Act::None, "it goes on landing");
	pawn.grounded = false;
	pawn.velocity.y = float(t.movement.hop_standing);
	return good & check(sv::figure::acting(pawn, t).part < 1e-6, "a hop does not begin at its beginning");
}

}  // namespace

bool sv_test::figure_holds() {
	return climbs_without_a_jump(kTuning) & falls_and_lands(kTuning) & plunges_from_high_up(kTuning);
}

// A BODY TURNS TO WHERE IT GOES (ADR-0031), which the reference build's does not.
#include <cmath>
#include <cstdio>

#include "climber.h"

namespace sv_test {
namespace {

using sv::Command;
using sv::Pawn;
namespace gait = sv::gait;

bool check(bool good, const char* says) {
	if (!good) std::printf("facing: %s\n", says);
	return good;
}

Pawn stood(double yaw) {
	Pawn pawn;
	pawn.faces_its_way = true;
	pawn.yaw = yaw;
	return pawn;
}

double apart(double a, double b) { return std::abs(std::remainder(a - b, sv::kTau)); }

void go(Pawn& pawn, const Command& asked, int steps) {
	for (int i = 0; i < steps; ++i) {
		pawn.yaw = gait::turned(pawn, asked, kDt, kTuning.movement);
		gait::step(pawn, asked, kDt, kTuning);
	}
}

bool goes_where_it_faces() {
	bool good = true;
	for (double look = -3.0; look < 3.1; look += 0.7) {
		for (double stick = 0.0; stick < 6.2; stick += 0.785) {
			Pawn pawn = stood(1.0);
			go(pawn, {std::sin(stick), std::cos(stick), look, 0.0, 0}, 60);
			good &= apart(pawn.yaw, std::atan2(double(pawn.velocity.x), double(pawn.velocity.z))) < 0.01;
			// And as fast to the camera as away from it.
			good &= std::abs(pawn.velocity.length() - kTuning.movement.stroll) < 0.01;
		}
	}
	return check(good, "a body goes one way and faces another, or slower one way than another");
}

bool stands_while_its_player_looks_round() {
	Pawn pawn = stood(0.4);
	for (int i = 0; i < 90; ++i) go(pawn, {0.0, 0.0, i * 0.1, 0.0, 0}, 1);
	return check(pawn.yaw == 0.4, "a standing body turns with the view");
}

bool turns_no_faster_than_a_body() {
	Pawn pawn = stood(0.0);
	const double most = sv::deg_to_rad(kTuning.movement.turn_rate_ground) * kDt;
	double before = 0.0;
	bool good = true;
	int steps = 0;
	for (; steps < 60 && apart(pawn.yaw, sv::kPi) > 0.001; ++steps) {
		go(pawn, {0.0, -1.0, 0.0, 0.0, 0}, 1);
		good &= apart(pawn.yaw, before) <= most + 1e-9;
		before = pawn.yaw;
	}
	return check(good && std::abs(steps * kDt - 180.0 / kTuning.movement.turn_rate_ground) < 0.03, "an about-turn takes another time than its rate says");
}

bool a_press_means_what_is_looked_at() {
	Pawn pawn = stood(0.0);
	const double at = gait::turned(pawn, {0.0, 0.0, 2.0, 0.0, sv::buttons::kTraverse}, kDt, kTuning.movement);
	const double walked = gait::turned(pawn, {0.0, 1.0, 2.0, 0.0, sv::buttons::kTraverse}, kDt, kTuning.movement);
	return check(apart(at, 2.0) < 1e-6 && apart(walked, 2.0) < 1e-6, "a press waits for the body to come round");
}

bool hangs_face_to_the_wall() {
	Pawn pawn = stood(0.0);
	pawn.state = sv::PawnState::Climb;
	pawn.grip.found = true;
	pawn.grip.out = {1.0f, 0.0f, 0.0f};
	bool good = apart(gait::turned(pawn, {1.0, 0.0, 0.0, 0.0, 0}, kDt, kTuning.movement), -sv::kPi / 2.0) < 1e-6;
	pawn = stood(0.0);
	pawn.state = sv::PawnState::Vault;
	pawn.way_from = {0.0f, 0.0f, 0.0f};
	pawn.way_to = {0.0f, 0.0f, -2.0f};
	good &= apart(gait::turned(pawn, {1.0, 0.0, 0.0, 0.0, 0}, kDt, kTuning.movement), sv::kPi) < 1e-6;
	pawn = stood(0.0);
	pawn.velocity = {1.0f, 0.0f, 0.0f};
	good &= gait::turned(pawn, {1.0, 0.0, 0.0, 0.0, sv::buttons::kFollow}, kDt, kTuning.movement) > 0.0;
	return check(good, "on a wall, on a way or led by a group a body faces something else");
}

}  // namespace

bool faces_its_own_way() {
	bool good = goes_where_it_faces();
	good &= stands_while_its_player_looks_round();
	good &= turns_no_faster_than_a_body();
	good &= a_press_means_what_is_looked_at();
	good &= hangs_face_to_the_wall();
	return good;
}

}  // namespace sv_test

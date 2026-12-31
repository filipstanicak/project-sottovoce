// Of a Round: the players on the benches (GDD-03 §4.1.3, ADR-0040).
#include <cmath>

#include "sv/round.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// Metres above the ground from which nobody sits down any more.
constexpr float kOnTheGround = 0.3f;
/// Metres before a bench that somebody struck off it lands, and between the two of them in a stun.
constexpr float kBeforeIt = 0.55f;
constexpr float kArmsLength = 0.72f;

}  // namespace

int Round::seat_for(int id) const {
	const Player& p = player(id);
	if (!free(id) || p.body.sitting != Sitting::None || p.airborne || p.body.at.y > kOnTheGround || !Benches::may_sit(p.body.face)) return -1;
	return crowd_.benches().nearest(p.body.at, float(tuning_.suspicion.blend_group_join_radius));
}

bool Round::seated(int id) const { return free(id) && player(id).body.sitting == Sitting::Sits; }

/// The same press sits down, thinks better of it on the way, and gets up.
void Round::press_sit(int who) {
	Player& p = at(who);
	if (!free(who)) return;
	if (p.body.sitting != Sitting::None) return crowd_.benches().rise(p.body, age_);
	if (who == kYou) let_go_ = false;
	crowd_.benches().take(p.body, seat_for(who), age_);
}

void Round::sit(const Local& you) {
	const double dt = 1.0 / tuning_.net.server_tick;
	Benches& benches = crowd_.benches();
	let_go_ |= !you.hands_on;
	for (Player& p : players_) {
		Figure& body = p.body;
		if (body.sitting == Sitting::None) continue;
		// Whoever was struck down there stays there, and keeps the seat.
		if (body.doing == Doing::Dies) continue;
		if (body.doing != Doing::Moves) {
			benches.leave(body);
			continue;
		}
		if (body.id == kYou && !plays_itself && you.hands_on && let_go_) benches.rise(body, age_);
		benches.step(body, age_, dt, tuning_);
	}
}

/// Somebody struck off it goes down along it and not into it: both of them step before it.
void Round::off_the_bench(Figure& striker, Figure& struck) {
	const Vec3 out = {float(std::sin(struck.yaw)), 0.0f, float(std::cos(struck.yaw))};
	const Vec3 along = {out.z, 0.0f, -out.x};
	const float side = (striker.at - struck.at).dot(along) < 0.0f ? -1.0f : 1.0f;
	struck.steps_to = struck.at + out * kBeforeIt;
	striker.steps_to = struck.steps_to + along * (side * kArmsLength);
	striker.turns_to = std::atan2(double(along.x) * -side, double(along.z) * -side);
	struck.turns_to = std::remainder(striker.turns_to + kTau * 0.5, kTau);
	crowd_.benches().leave(struck);
}

std::optional<Slot> Round::led() const {
	const Figure& body = player(kYou).body;
	if (body.sitting == Sitting::Goes) return Slot{crowd_.benches().seats()[std::size_t(body.seat)].at, {}};
	return crowd_.slot_of(guest_, body.at);
}

std::vector<Net> Round::nets() const {
	std::vector<Net> all = crowd_.nets();
	const std::vector<Net> under = crowd_.benches().nets();
	all.insert(all.end(), under.begin(), under.end());
	return all;
}

}  // namespace sv

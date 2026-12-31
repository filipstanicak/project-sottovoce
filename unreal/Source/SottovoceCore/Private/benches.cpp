#include "sv/benches.h"

#include <algorithm>
#include <cmath>

#include "sv/ticks.h"

namespace sv {
namespace {

/// So near they stop and turn round, metres; and there they are.
constexpr float kBeforeIt = 0.15f;
constexpr float kThere = 0.02f;
/// Metres and radians a second of that last bit.
constexpr double kShuffles = 0.7;
constexpr double kTurns = 5.5;
/// Seconds after which somebody who cannot get there thinks better of it.
constexpr double kGivesUp = 5.0;
constexpr double kAligned = 0.03;
/// Metres past somebody's own feet from which a bench is behind them already.
constexpr float kFromBehind = -0.1f;
/// Metres beyond the ends of a bench that its net reaches.
constexpr double kNetBeyond = 0.25;

Vec3 ahead(double yaw) { return {float(std::sin(yaw)), 0.0f, float(std::cos(yaw))}; }

Vec3 flat(Vec3 way) { return {way.x, 0.0f, way.z}; }

}  // namespace

void Benches::furnish(std::vector<Bench> benches) {
	benches_ = std::move(benches);
	seats_.clear();
	for (std::size_t i = 0; i < benches_.size(); ++i) {
		const Bench& one = benches_[i];
		const Vec3 along = {float(std::cos(one.yaw)), 0.0f, -float(std::sin(one.yaw))};
		for (int k = 0; k < kOnEach; ++k) {
			const float off = ((float(k) + 0.5f) / float(kOnEach) - 0.5f) * one.wide;
			seats_.push_back({before(int(i), kEdge) + along * off, one.yaw, int(i)});
		}
	}
	holders_.assign(seats_.size(), 0);
}

Vec3 Benches::before(int bench, float metres) const {
	const Bench& one = benches_[std::size_t(bench)];
	return Vec3{one.at.x, 0.0f, one.at.z} + ahead(one.yaw) * (one.deep * 0.5f + metres);
}

int Benches::nearest(Vec3 at, float within, int bench) const {
	int best = -1;
	for (std::size_t i = 0; i < seats_.size(); ++i) {
		const Seat& one = seats_[i];
		const Vec3 way = flat(at - one.at);
		const float far = way.length();
		if (holders_[i] != 0 || (bench >= 0 && one.bench != bench) || far > within || std::abs(at.y) > 0.5f) continue;
		if (way.dot(ahead(one.yaw)) < kFromBehind) continue;
		within = far;
		best = int(i);
	}
	return best;
}

bool Benches::take(Figure& who, int seat, int tick) {
	if (seat < 0 || seat >= int(seats_.size()) || !free(seat) || who.sitting != Sitting::None || !may_sit(who.face)) return false;
	holders_[std::size_t(seat)] = who.id;
	who.seat = seat;
	who.sitting = Sitting::Goes;
	who.sat = tick;
	return true;
}

void Benches::rise(Figure& who, int tick) {
	if (who.sitting == Sitting::Goes || who.sitting == Sitting::Turns) return leave(who);
	if (who.sitting != Sitting::Sits) return;
	who.sitting = Sitting::Rises;
	who.sat = tick;
}

void Benches::leave(Figure& who) {
	if (who.seat >= 0 && who.seat < int(holders_.size()) && holders_[std::size_t(who.seat)] == who.id) holders_[std::size_t(who.seat)] = 0;
	who.seat = -1;
	who.sitting = Sitting::None;
}

void Benches::step(Figure& who, int tick, double dt, const Tuning& t) {
	if (who.sitting == Sitting::None) return;
	const Seat& seat = seats_[std::size_t(who.seat)];
	const Vec3 way = flat(seat.at - who.at);
	const float far = way.length();
	const auto becomes = [&](Sitting next) { who.sitting = next; who.sat = tick; };
	switch (who.sitting) {
	case Sitting::Goes:
		if (far <= kBeforeIt) becomes(Sitting::Turns);
		else if (tick - who.sat > net_ticks(kGivesUp, t)) leave(who);
		break;
	case Sitting::Turns: {
		who.pace = 0.0;
		const float much = std::min(float(kShuffles * dt), far);
		if (far > 0.0001f) who.at = who.at + way * (much / far);
		who.yaw = turn_to(who.yaw, seat.yaw, kTurns * dt);
		if (far > kThere || std::abs(std::remainder(who.yaw - seat.yaw, kTau)) > kAligned) break;
		who.at = {seat.at.x, who.at.y, seat.at.z};
		who.yaw = seat.yaw;
		becomes(Sitting::Sits);
		break;
	}
	case Sitting::Sits: who.pace = 0.0; break;
	case Sitting::Rises:
		who.pace = 0.0;
		if (tick - who.sat >= net_ticks(kRises, t)) leave(who);
		break;
	default: break;
	}
}

std::vector<Net> Benches::nets() const {
	std::vector<Net> all;
	for (std::size_t i = 0; i < benches_.size(); ++i) all.push_back({before(int(i), 0.0f), benches_[i].wide * 0.5 + kNetBeyond});
	return all;
}

}  // namespace sv

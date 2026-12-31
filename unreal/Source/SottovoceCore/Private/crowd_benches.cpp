// Of the Crowd: the companies that go to a bench instead of standing about. Two of them sit, so that
// there is always a seat left, and the others stand before it and talk to them.
#include <algorithm>
#include <cmath>

#include "sv/crowd.h"
#include "sv/ticks.h"

namespace sv {
namespace {

constexpr int kSitTogether = 2;
/// Metres before the bench's edge that the others stand, and from one of them to the next.
constexpr float kStandsBefore = 1.45f;
constexpr float kBeside = 0.78f;
/// Metres from which somebody makes for a seat of their own.
constexpr float kSeesASeat = 3.2f;

}  // namespace

/// The nearest one no company is at or on the way to. -1 where this one goes elsewhere.
int Crowd::chooses_a_bench(Vec3 from) {
	if (benches_.all().empty() || rng_.range(0, 9999) >= int(tuning_.crowd.lean_chance * 10000.0)) return -1;
	int best = -1;
	float least = float(kInf);
	for (int i = 0; i < int(benches_.all().size()); ++i) {
		const float far = benches_.before(i, 0.0f).distance_to(from);
		const bool had = std::any_of(companies_.begin(), companies_.end(), [i](const Company& other) { return other.bench == i; });
		if (had || far >= least || !streets_.open(benches_.before(i, kStandsBefore))) continue;
		least = far;
		best = i;
	}
	return best;
}

/// Whoever has come near enough takes a seat, until as many sit as should.
void Crowd::sit_down(Company& company, int tick) {
	int sit = 0;
	for (const int member : company.members) sit += people_[std::size_t(member)].sitting != Sitting::None ? 1 : 0;
	for (const int member : company.members) {
		Figure& one = people_[std::size_t(member)];
		if (sit >= kSitTogether) return;
		if (one.sitting != Sitting::None || one.doing != Doing::Moves) continue;
		sit += benches_.take(one, benches_.nearest(one.at, kSeesASeat, company.bench), tick) ? 1 : 0;
	}
}

bool Crowd::sits(Figure& one, int tick, double dt) {
	if (one.sitting == Sitting::None) return false;
	// The bench stands where the streets have no room to walk, so the last step is not theirs.
	if (one.sitting == Sitting::Goes) carry(one, benches_.seats()[std::size_t(one.seat)].at, tuning_.crowd.npc_speed_stroll, dt, tuning_.movement);
	benches_.step(one, tick, dt, tuning_);
	return true;
}

/// In a row before it, those who sit left out.
Vec3 Crowd::place_before(const Company& company, int index) const {
	int before = 0;
	int all = 0;
	for (int i = 0; i < int(company.members.size()); ++i) {
		const bool stands = people_[std::size_t(company.members[std::size_t(i)])].sitting == Sitting::None;
		before += stands && i < index ? 1 : 0;
		all += stands ? 1 : 0;
	}
	const double yaw = benches_.all()[std::size_t(company.bench)].yaw;
	const Vec3 along = {float(std::cos(yaw)), 0.0f, -float(std::sin(yaw))};
	return benches_.before(company.bench, kStandsBefore) + along * ((float(before) - float(all - 1) * 0.5f) * kBeside);
}

}  // namespace sv

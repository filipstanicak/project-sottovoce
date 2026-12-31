// Of a StandIn: that it sits down now and then, as anybody does who waits, looks about or lies low.
#include "bots.h"
#include "sv/compass_math.h"

namespace sv {
namespace {

/// Metres from which a free seat is walked to, and from which one sits down on it.
constexpr float kSitsDownFrom = 1.7f;
constexpr double kSitsLeast = 7.0;
constexpr double kSitsMost = 18.0;

}  // namespace

/// False where there is no free seat within `most` metres.
bool StandIn::makes_for_a_bench(float most) {
	const Benches& benches = round_.crowd_.benches();
	const int seat = benches.nearest(me_.body.at, most);
	if (seat < 0 || !Benches::may_sit(me_.body.face)) return false;
	if (!go(benches.seats()[std::size_t(seat)].at, round_.tuning_.crowd.npc_speed_stroll)) return false;
	mind_.joins = false;
	mind_.seat = seat;
	return true;
}

/// True while it sits, or is on its way to that. After a while it has sat long enough.
bool StandIn::rests() {
	Benches& benches = round_.crowd_.benches();
	Figure& body = me_.body;
	if (body.sitting != Sitting::None) {
		if (body.sitting == Sitting::Sits && round_.clock_ >= mind_.leaves) benches.rise(body, round_.age_);
		return true;
	}
	if (mind_.seat < 0) return false;
	const Vec3 there = benches.seats()[std::size_t(mind_.seat)].at;
	if (compass::distance_to(body.at, there) < kSitsDownFrom) {
		const bool sits = benches.take(body, mind_.seat, round_.age_);
		mind_.leaves = round_.clock_ + round_.rng_.range(ticks(kSitsLeast), ticks(kSitsMost));
		mind_.seat = -1;
		return sits;
	}
	if (benches.free(mind_.seat) && !mind_.feet.there()) return true;
	mind_.seat = -1;
	return false;
}

/// There is something to do that nobody does sitting. True while it is not yet on its feet.
bool StandIn::gets_up() {
	mind_.seat = -1;
	round_.crowd_.benches().rise(me_.body, round_.age_);
	return me_.body.sitting != Sitting::None;
}

}  // namespace sv

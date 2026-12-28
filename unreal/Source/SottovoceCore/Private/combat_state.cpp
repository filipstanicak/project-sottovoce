#include "sv/combat_state.h"

#include <algorithm>

#include "sv/ticks.h"

namespace sv {

bool KillContest::claim(int victim, int killer, int tick, int ordinal, const Tuning& t) {
	const auto held = claims_.find(victim);
	const int window = std::max(net_ticks(t.combat.kill_contest_window, t), 1);
	if (held == claims_.end() || tick - held->second.tick >= window) {
		claims_[victim] = {killer, tick, ordinal};
		return true;
	}
	Claim& standing = held->second;
	if (killer == standing.killer) return true;
	if (std::pair(tick, ordinal) >= std::pair(standing.tick, standing.ordinal)) return false;
	standing = {killer, tick, ordinal};
	return true;
}

int KillContest::holder_of(int victim) const {
	const auto held = claims_.find(victim);
	return held == claims_.end() ? kNobody : held->second.killer;
}

void KillContest::forget(int peer) {
	release(peer);
	std::erase_if(claims_, [&](const auto& row) { return row.second.killer == peer; });
}

void CombatLockouts::forget(int peer) {
	stagger_.erase(peer);
	protected_.erase(peer);
	std::erase_if(exile_, [&](const auto& row) { return row.first.first == peer || row.first.second == peer; });
}

namespace rewind {

double milliseconds_for(double rtt_ms, const NetTuning& t) {
	return clamp(std::max(rtt_ms, 0.0) * 0.5 + t.interp_buffer, t.lagcomp_min, t.lagcomp_max);
}

int ticks_for(double rtt_ms, const NetTuning& t) {
	return round_to_int(milliseconds_for(rtt_ms, t) / 1000.0 * t.server_tick);
}

int tick_for(int now, double rtt_ms, const NetTuning& t) { return std::max(now - ticks_for(rtt_ms, t), 0); }

}  // namespace rewind
}  // namespace sv

// WHAT COMBAT REMEMBERS: who claimed a victim first, who may not act or be hunted, and how far
// back a press is judged. ADR-0010, GDD-03 section 10.
#pragma once

#include <map>
#include <utility>

#include "sv/api.h"
#include "sv/combat_rules.h"
#include "sv/tuning.gen.h"

namespace sv {

/// Two killers, one victim: the earlier press wins, and `ordinal` settles one tick.
class SV_API KillContest {
public:
	bool claim(int victim, int killer, int tick, int ordinal, const Tuning& t);
	int holder_of(int victim) const;
	void release(int victim) { claims_.erase(victim); }
	void forget(int peer);
	int count() const { return int(claims_.size()); }

private:
	struct Claim { int killer; int tick; int ordinal; };
	std::map<int, Claim> claims_;
};

/// Deadlines in ticks. A second one never shortens the first.
class SV_API CombatLockouts {
public:
	void stagger(int peer, int until_tick) { extend(stagger_[peer], until_tick); }
	void exile(int hunter, int target, int until_tick) { extend(exile_[{hunter, target}], until_tick); }
	void protect(int peer, int until_tick) { extend(protected_[peer], until_tick); }

	int stagger_remaining(int peer, int now) const { return left(stagger_, peer, now); }
	int exile_remaining(int hunter, int target, int now) const { return left(exile_, std::pair(hunter, target), now); }
	int protection_remaining(int peer, int now) const { return left(protected_, peer, now); }
	void forget(int peer);

private:
	static void extend(int& until, int to) { until = until > to ? until : to; }

	template <class Key>
	static int left(const std::map<Key, int>& in, const Key& key, int now) {
		const auto at = in.find(key);
		return at == in.end() || at->second <= now ? 0 : at->second - now;
	}

	std::map<int, int> stagger_;
	std::map<std::pair<int, int>, int> exile_;
	std::map<int, int> protected_;
};

namespace rewind {

/// Half the round trip and what the client draws behind, inside fixed limits: a bad line may be
/// helped, and may not reach into a past its victim has long left.
SV_API double milliseconds_for(double rtt_ms, const NetTuning& t);
SV_API int ticks_for(double rtt_ms, const NetTuning& t);
SV_API int tick_for(int now, double rtt_ms, const NetTuning& t);

}  // namespace rewind
}  // namespace sv

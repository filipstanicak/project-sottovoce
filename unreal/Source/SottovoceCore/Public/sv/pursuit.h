// THE CHASE, THE LOCK AND THE WARNING. GDD-03 sections 8 and 9.
#pragma once

#include <map>
#include <utility>
#include <vector>

#include "sv/api.h"
#include "sv/combat_rules.h"
#include "sv/tuning.gen.h"

namespace sv {

/// Who is chasing whom, and how much of the bar is left.
///
/// A CHASE LIVES ONLY WHILE ITS PREY IS THE ANNOUNCED CONTRACT. Whoever owns the contracts must
/// `close` it when that ends: left alone it drains, and pays the prey for an escape never made.
class SV_API PursuitBoard {
public:
	void refresh(int hunter, int prey, int ticks);
	/// One tick off each named chase. Returns those now empty; they stay until told how they ended.
	std::vector<int> drain(const std::vector<int>& hunters);
	void close(int hunter);
	void escaped(int hunter);

	void note_blend_began(int hunter, bool under_sight);
	void note_sight_broken(int hunter);
	void note_sighting(int hunter, double metres);

	std::vector<int> hunters() const;
	int prey_of(int hunter) const;
	int hunter_of(int prey) const;
	double fraction_of(int hunter, int full_ticks) const;
	bool watched_the_blend(int hunter) const;
	/// Infinite when never seen: a close call must have been close.
	double last_sighting(int hunter) const;
	int count() const { return int(chases_.size()); }
	int escapes() const { return escapes_; }

private:
	struct Chase { int hunter; int prey; int ticks; bool watched_blend = false; double last_seen_at = kInf; };
	Chase* find(int hunter);
	const Chase* find(int hunter) const { return const_cast<PursuitBoard*>(this)->find(hunter); }

	/// In the order they began, which is the order they are paid in.
	std::vector<Chase> chases_;
	int escapes_ = 0;
};

/// The Compass lock: an arc that fills while the contract is in it, then shows the true body.
class SV_API CompassLock {
public:
	/// True on the tick a reveal is granted.
	bool advance(int peer, int contract, bool can_lock, double dt, bool cold_read, const Tuning& t);
	void forget(int peer) { locks_.erase(peer); }

	double fraction_of(int peer) const { return row(peer).fraction; }
	bool revealing(int peer) const { return row(peer).reveal > 0; }
	int reveal_cooldown_ticks(int peer) const { return row(peer).cooldown; }
	bool portrait_revealed(int peer, int contract) const;

private:
	struct Row { double fraction = 0.0; int reveal = 0; int cooldown = 0; int portrait = kNobody; int arc_for = kNobody; };
	Row row(int peer) const;

	std::map<int, Row> locks_;
};

/// Tells the prey once, and again only after a while or for somebody new.
class SV_API PreyWarning {
public:
	bool consider(int prey, int pursuer, bool within, bool revealed, int tick, const Tuning& t);
	void forget(int peer) { last_.erase(peer); }

private:
	std::map<int, std::pair<int, int>> last_;
};

}  // namespace sv

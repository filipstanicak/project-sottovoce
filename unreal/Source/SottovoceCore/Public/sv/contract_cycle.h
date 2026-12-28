// WHO HUNTS WHOM: one ring through every living player, so everybody holds one contract and is
// one. Repaired in the tick a death resolves. GDD-03 section 7.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "sv/api.h"
#include "sv/combat_rules.h"
#include "sv/rng.h"
#include "sv/tuning.gen.h"

namespace sv {

class SV_API ContractCycle {
public:
	/// Without an `rng` the deal is in order: what a test wants, and never a match.
	explicit ContractCycle(const ContractTuning& rules, Rng* rng = nullptr) : rules_(rules), rng_(rng) {}

	void open(const std::vector<int>& players);
	bool remove(int peer);

	/// Puts `peer` back where they do not hunt whom they just hunted, nor are hunted by `killer`,
	/// as far as the ring's size allows. Never themselves.
	bool insert(int peer, int killer = kNobody);

	int contract_of(int peer) const { return neighbour(peer, 1); }
	int pursuer_of(int peer) const { return neighbour(peer, -1); }
	const std::vector<int>& living() const { return ring_; }

	/// Empty when the ring is sound, else what is wrong with it.
	std::string fault() const;

private:
	enum class Relaxation { All, WithoutAntiRepeat, SelfOnly };

	int neighbour(int peer, int step) const;
	int index_of(int peer) const;
	std::vector<int> candidates(int peer, int killer, Relaxation stage) const;
	int choose_index(int peer, int killer);
	bool held_recently(int peer, int candidate) const;
	void remember(int peer, int contract);

	ContractTuning rules_;
	Rng* rng_;
	std::vector<int> ring_;
	std::map<int, std::vector<int>> recent_;
};

}  // namespace sv

#include "sv/contract_cycle.h"

#include <algorithm>
#include <set>

namespace sv {

void ContractCycle::open(const std::vector<int>& players) {
	ring_ = players;
	recent_.clear();
	for (int index = int(ring_.size()) - 1; index > 0; --index) {
		std::swap(ring_[index], ring_[rng_ != nullptr ? rng_->range(0, index) : index]);
	}
	// The opening deal is a contract held. Unremembered, the first respawn could repeat it.
	for (const int peer : ring_) remember(peer, contract_of(peer));
}

bool ContractCycle::remove(int peer) {
	const int index = index_of(peer);
	if (index < 0) return false;
	ring_.erase(ring_.begin() + index);
	return true;
}

bool ContractCycle::insert(int peer, int killer) {
	if (peer == kNobody || index_of(peer) >= 0) return false;
	ring_.insert(ring_.begin() + choose_index(peer, killer), peer);
	remember(peer, contract_of(peer));
	return true;
}

std::string ContractCycle::fault() const {
	// One vector read as a ring is one cycle by construction, so only its members can be wrong.
	std::set<int> seen;
	for (const int peer : ring_) {
		if (peer == kNobody) return "the ring holds nobody";
		if (!seen.insert(peer).second) return "peer " + std::to_string(peer) + " stands twice";
	}
	return "";
}

int ContractCycle::index_of(int peer) const {
	const auto at = std::find(ring_.begin(), ring_.end(), peer);
	return at == ring_.end() ? -1 : int(at - ring_.begin());
}

int ContractCycle::neighbour(int peer, int step) const {
	const int index = index_of(peer);
	const int count = int(ring_.size());
	return index < 0 || count < 2 ? kNobody : ring_[(index + step + count) % count];
}

std::vector<int> ContractCycle::candidates(int peer, int killer, Relaxation stage) const {
	std::vector<int> out;
	const int count = int(ring_.size());
	for (int index = 0; count > 0 && index <= count; ++index) {
		const int predecessor = ring_[(index - 1 + count) % count];
		const int successor = ring_[index % count];
		if (stage == Relaxation::All && held_recently(peer, successor)) continue;
		if (stage != Relaxation::SelfOnly && killer != kNobody && predecessor == killer) continue;
		out.push_back(index);
	}
	return out;
}

int ContractCycle::choose_index(int peer, int killer) {
	for (const auto stage : {Relaxation::All, Relaxation::WithoutAntiRepeat, Relaxation::SelfOnly}) {
		const std::vector<int> open = candidates(peer, killer, stage);
		if (!open.empty()) return open[rng_ != nullptr ? rng_->range(0, int(open.size()) - 1) : 0];
	}
	return int(ring_.size());
}

bool ContractCycle::held_recently(int peer, int candidate) const {
	const auto held = recent_.find(peer);
	return held != recent_.end()
		&& std::find(held->second.begin(), held->second.end(), candidate) != held->second.end();
}

void ContractCycle::remember(int peer, int contract) {
	if (contract == kNobody) return;
	std::vector<int>& held = recent_[peer];
	held.insert(held.begin(), contract);
	const auto depth = std::size_t(std::max(rules_.anti_repeat_depth, 1));
	if (held.size() > depth) held.resize(depth);
}

}  // namespace sv

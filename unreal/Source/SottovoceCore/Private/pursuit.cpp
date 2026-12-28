#include "sv/pursuit.h"

#include <algorithm>

#include "sv/ticks.h"

namespace sv {

PursuitBoard::Chase* PursuitBoard::find(int hunter) {
	const auto at = std::find_if(chases_.begin(), chases_.end(), [&](const Chase& c) { return c.hunter == hunter; });
	return at == chases_.end() ? nullptr : &*at;
}

void PursuitBoard::refresh(int hunter, int prey, int ticks) {
	Chase* chase = find(hunter);
	if (chase == nullptr) {
		chases_.push_back({hunter, prey, ticks});
	} else if (chase->prey != prey) {
		*chase = {hunter, prey, ticks};
	} else {
		chase->ticks = ticks;
	}
}

std::vector<int> PursuitBoard::drain(const std::vector<int>& hunters) {
	std::vector<int> emptied;
	for (const int hunter : hunters) {
		Chase* chase = find(hunter);
		if (chase != nullptr && --chase->ticks <= 0) emptied.push_back(hunter);
	}
	return emptied;
}

void PursuitBoard::close(int hunter) {
	std::erase_if(chases_, [&](const Chase& c) { return c.hunter == hunter; });
}

void PursuitBoard::escaped(int hunter) {
	if (find(hunter) != nullptr) ++escapes_;
	close(hunter);
}

void PursuitBoard::note_blend_began(int hunter, bool under_sight) {
	if (Chase* chase = find(hunter)) chase->watched_blend = under_sight;
}

void PursuitBoard::note_sight_broken(int hunter) { note_blend_began(hunter, false); }

void PursuitBoard::note_sighting(int hunter, double metres) {
	if (Chase* chase = find(hunter)) chase->last_seen_at = metres;
}

std::vector<int> PursuitBoard::hunters() const {
	std::vector<int> out;
	for (const Chase& chase : chases_) out.push_back(chase.hunter);
	return out;
}

int PursuitBoard::prey_of(int hunter) const {
	const Chase* chase = find(hunter);
	return chase == nullptr ? kNobody : chase->prey;
}

int PursuitBoard::hunter_of(int prey) const {
	for (const Chase& chase : chases_) {
		if (chase.prey == prey) return chase.hunter;
	}
	return kNobody;
}

double PursuitBoard::fraction_of(int hunter, int full_ticks) const {
	const Chase* chase = find(hunter);
	if (chase == nullptr || full_ticks <= 0) return 0.0;
	return clamp(double(chase->ticks) / double(full_ticks), 0.0, 1.0);
}

bool PursuitBoard::watched_the_blend(int hunter) const {
	const Chase* chase = find(hunter);
	return chase != nullptr && chase->watched_blend;
}

double PursuitBoard::last_sighting(int hunter) const {
	const Chase* chase = find(hunter);
	return chase == nullptr ? kInf : chase->last_seen_at;
}

CompassLock::Row CompassLock::row(int peer) const {
	const auto at = locks_.find(peer);
	return at == locks_.end() ? Row{} : at->second;
}

bool CompassLock::advance(int peer, int contract, bool can_lock, double dt, bool cold_read, const Tuning& t) {
	Row& held = locks_[peer];
	if (contract != kNobody && held.arc_for != contract) {
		held.fraction = 0.0;
		if (held.portrait != contract) held.portrait = kNobody;
		held.arc_for = contract;
	}
	held.reveal = std::max(held.reveal - 1, 0);
	held.cooldown = std::max(held.cooldown - 1, 0);
	if (contract == kNobody) {
		held.fraction = 0.0;
		return false;
	}
	double fill = 1.0 / std::max(t.compass.lock_fill_time, 0.001);
	if (cold_read) fill *= t.compass.cold_read_mult;
	held.fraction = clamp(held.fraction + (can_lock ? fill : -fill * t.compass.lock_decay_rate) * dt, 0.0, 1.0);
	if (held.fraction < 1.0 || held.cooldown > 0) return false;
	held.reveal = std::max(net_ticks(t.compass.reveal_duration, t), 1);
	held.cooldown = std::max(net_ticks(t.compass.reveal_cooldown, t), 1);
	held.portrait = contract;
	return true;
}

bool CompassLock::portrait_revealed(int peer, int contract) const {
	return contract != kNobody && row(peer).portrait == contract;
}

bool PreyWarning::consider(int prey, int pursuer, bool within, bool revealed, int tick, const Tuning& t) {
	if (!within || !revealed) return false;
	const auto held = last_.find(prey);
	const int wait = std::max(net_ticks(t.compass.warn_cooldown, t), 1);
	if (held != last_.end() && held->second.first == pursuer && tick - held->second.second < wait) return false;
	last_[prey] = {pursuer, tick};
	return true;
}

}  // namespace sv

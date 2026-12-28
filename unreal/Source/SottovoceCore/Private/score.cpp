#include "sv/score.h"

#include <algorithm>

#include "sv/ticks.h"

namespace sv {
namespace score {
namespace {

int found(const std::map<int, int>& in, int key, int otherwise = 0) {
	const auto at = in.find(key);
	return at == in.end() ? otherwise : at->second;
}

}  // namespace

double longhunt_points(int hunt_ticks, const Tuning& t) {
	const double seconds = double(hunt_ticks) / std::max(double(t.net.server_tick), 1.0);
	if (seconds > t.scoring.longhunt_t2) return t.scoring.longhunt_2;
	if (seconds > t.scoring.longhunt_t1) return t.scoring.longhunt_1;
	return 0.0;
}

std::vector<ScoreAward> for_kill(const KillFacts& f, const Tuning& t) {
	const ScoringTuning& s = t.scoring;
	std::vector<ScoreAward> awards;
	const auto pay = [&](bool earned, ScoreKind kind, double points) {
		if (earned) awards.push_back({f.tick, kind, f.killer, f.victim, points});
	};
	pay(true, ScoreKind::Contract, s.contract);
	pay(f.tier == suspicion::Tier::Exposed, ScoreKind::Reckless, s.reckless);
	pay(f.tier == suspicion::Tier::Noticed, ScoreKind::Halfseen, s.halfseen);
	pay(f.tier == suspicion::Tier::Anonymous, ScoreKind::Silent, s.silent);
	pay(f.patient, ScoreKind::Patient, s.patient);
	pay(f.masked, ScoreKind::Masked, s.masked);
	pay(f.focus_ticks >= net_ticks(s.focus_window, t), ScoreKind::Focus, s.focus);
	pay(f.height >= s.fromabove_height, ScoreKind::FromAbove, s.fromabove);
	pay(f.blended, ScoreKind::Blended, s.blended);
	const double hunt = longhunt_points(f.hunt_ticks, t);
	pay(hunt > 0.0, ScoreKind::LongHunt, hunt);
	pay(f.vendetta, ScoreKind::Vendetta, s.vendetta);
	pay(f.poisoned, ScoreKind::Poisoned, s.poisoned);
	return awards;
}

std::vector<ScoreAward> for_escape(int tick, int prey, int hunter, bool close_call, const ScoringTuning& s) {
	std::vector<ScoreAward> awards{{tick, ScoreKind::Escape, prey, hunter, s.escape}};
	if (close_call) awards.push_back({tick, ScoreKind::CloseCall, prey, hunter, s.closecall});
	return awards;
}

std::map<int, int> totals(const Log& log) {
	std::map<int, int> sums;
	for (const ScoreEvent& event : log) sums[event.actor] += event.points;
	return sums;
}

Breakdown breakdown(const Log& log, int actor) {
	Breakdown by_kind{};
	for (const ScoreEvent& event : log) {
		if (event.actor == actor) by_kind[std::size_t(event.kind)] += event.points;
	}
	return by_kind;
}

int count_of(const Log& log, int actor, ScoreKind kind) {
	return int(std::count_if(log.begin(), log.end(),
		[&](const ScoreEvent& event) { return event.actor == actor && event.kind == kind; }));
}

BestKill best_kill(const Log& log) {
	BestKill best{0, 0};
	bool any = false;
	for (const ScoreEvent& kill : log) {
		if (kill.kind != ScoreKind::Contract || kill.group <= 0) continue;
		int points = 0;
		for (const ScoreEvent& part : log) {
			if (part.group == kill.group && part.actor == kill.actor) points += part.points;
		}
		if (any && points <= best.points) continue;
		best = {kill.actor, points};
		any = true;
	}
	return best;
}

std::vector<Standing> standings(const Log& log, const std::vector<int>& slots) {
	const std::map<int, int> sums = totals(log);
	std::vector<Standing> rows;
	for (const int slot : slots) rows.push_back({slot, found(sums, slot), 0});
	std::sort(rows.begin(), rows.end(), [](const Standing& a, const Standing& b) {
		return a.points != b.points ? a.points > b.points : a.slot < b.slot;
	});
	int ahead = 0;
	for (int i = 0; i < int(rows.size()); ++i) {
		if (i > 0 && rows[i].points != rows[i - 1].points) ahead = i;
		rows[i].place = ahead + 1;
	}
	return rows;
}

int sole_leader(const std::map<int, int>& points) {
	int best = 0;
	int leader = 0;
	for (const auto& [peer, held] : points) {
		if (held > best) {
			best = held;
			leader = peer;
		} else if (held == best) {
			leader = 0;
		}
	}
	return leader;
}

}  // namespace score

void ScoreWindows::sample_tier(int peer, suspicion::Tier tier) {
	if (tier == suspicion::Tier::Anonymous) ++anonymous_[peer];
}

void ScoreWindows::sample_speed(int peer, double horizontal, int window_ticks) {
	const auto size = std::size_t(std::max(window_ticks, 1));
	Speeds& held = speeds_[peer];
	if (held.ring.size() != size) held = {std::vector<float>(size, 0.0f), 0};
	held.ring[held.next] = float(horizontal);
	held.next = (held.next + 1) % size;
}

void ScoreWindows::sample_focus(int peer, bool has_los, int grace_ticks) {
	Focus& held = focus_[peer];
	if (has_los) {
		held = {held.ticks + 1, std::max(grace_ticks, 0)};
	} else if (held.grace > 0) {
		held = {held.ticks + 1, held.grace - 1};
	} else {
		held = {};
	}
}

void ScoreWindows::break_focus(int peer) { focus_[peer] = {}; }

void ScoreWindows::note_lock(int peer, int tick) {
	if (tick > score::found(hunt_from_, peer)) hunt_from_[peer] = tick;
}

void ScoreWindows::report_death(int peer) {
	break_focus(peer);
	hunt_from_.erase(peer);
}

void ScoreWindows::forget(int peer) {
	anonymous_.erase(peer);
	speeds_.erase(peer);
	focus_.erase(peer);
	hunt_from_.erase(peer);
	killed_by_.erase(peer);
	std::erase_if(killed_by_, [&](const auto& row) { return row.second == peer; });
}

int ScoreWindows::anonymous_ticks(int peer) const { return score::found(anonymous_, peer); }

double ScoreWindows::peak_speed(int peer) const {
	const auto at = speeds_.find(peer);
	if (at == speeds_.end()) return 0.0;
	return std::max(0.0f, *std::max_element(at->second.ring.begin(), at->second.ring.end()));
}

int ScoreWindows::focus_ticks(int peer) const {
	const auto at = focus_.find(peer);
	return at == focus_.end() ? 0 : at->second.ticks;
}

int ScoreWindows::hunt_ticks(int peer, int now) const {
	const auto at = hunt_from_.find(peer);
	return at == hunt_from_.end() ? 0 : std::max(now - at->second, 0);
}

bool ScoreWindows::avenges(int killer, int victim) const {
	return victim != 0 && score::found(killed_by_, killer) == victim;
}

}  // namespace sv

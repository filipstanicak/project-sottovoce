// THE SCORE: what a kill, a stun and an escape are worth, and who is ahead. GDD-07.
//
// Bonuses are judged when a kill BEGINS and paid at its contact frame. The log is the truth and
// every total is folded from it, so a results screen cannot disagree with the match.
#pragma once

#include <array>
#include <map>
#include <vector>

#include "sv/api.h"
#include "sv/match_clock.h"
#include "sv/suspicion_math.h"

namespace sv {

/// The order travels. Append only.
enum class ScoreKind {
	Contract, Silent, Patient, Masked, Focus, FromAbove, Blended, LongHunt, Vendetta, Poisoned,
	Variety, Halfseen, Reckless, Stun, Escape, CloseCall, Death,
	// The reference's own, which the Godot build does not pay: ADR-0032.
	FirstBlood, Acrobatic, Grounded, Poacher, Savior, Chain, Lure, Shaken, Count
};

struct ScoreAward {
	int tick = 0;
	ScoreKind kind = ScoreKind::Contract;
	int actor = 0;
	int subject = 0;
	double points = 0.0;
};

/// One line of the log, its multiplier frozen from its own tick.
struct ScoreEvent {
	int tick;
	ScoreKind kind;
	int actor;
	int subject;
	int group;
	int points;

	ScoreEvent(const ScoreAward& award, const MatchTuning& rules, int of_group = 0)
		: tick(award.tick), kind(award.kind), actor(award.actor), subject(award.subject),
		  group(of_group), points(match_clock::points_of(award.points, award.tick, rules)) {}
};

/// What was true of a kill as it began.
struct KillFacts {
	int tick = 0;
	int killer = 0;
	int victim = 0;
	suspicion::Tier tier = suspicion::Tier::Anonymous;
	bool patient = false;
	bool masked = false;
	int focus_ticks = 0;
	double height = 0.0;
	bool blended = false;
	int hunt_ticks = 0;
	bool vendetta = false;
	bool poisoned = false;
	/// ADR-0032, all of them as the kill began.
	bool first_blood = false;    ///< Nobody had killed a contract in this match.
	bool acrobatic = false;      ///< On a wall or in the air.
	bool grounded = false;       ///< The target was stunned, staggered or choking.
	double rival = kNobodyNear;  ///< Metres from the target to the nearest other hunter of it.
	double prey = kNobodyNear;   ///< Metres from the target to the target's own contract.
	int since_escape = kNever;   ///< Ticks since the killer shook off a hunter.

	static constexpr double kNobodyNear = 1.0e9;
	static constexpr int kNever = -1;
};

namespace score {

using Log = std::vector<ScoreEvent>;
using Breakdown = std::array<int, std::size_t(ScoreKind::Count)>;

/// The base, exactly one of Silent, Halfseen and Reckless, and whatever else was earned.
SV_API std::vector<ScoreAward> for_kill(const KillFacts& facts, const Tuning& t);
/// `hunters` is how many were shaken off in this tick, `hunter` the nearest of them.
SV_API std::vector<ScoreAward> for_escape(int tick, int prey, int hunter, bool close_call, const ScoringTuning& s,
	int hunters = 1);
/// The hunter killed a civilian with the prey's face, `apart` metres from the prey.
SV_API std::vector<ScoreAward> for_lure(int tick, int prey, int hunter, double apart, const ScoringTuning& s);
/// The steps of variety a player has reached and not been paid for: ask after every award.
SV_API std::vector<ScoreAward> for_variety(const Log& log, int actor, int tick, const ScoringTuning& s);
/// How many different bonuses a player has earned in this match.
SV_API int kinds_earned(const Log& log, int actor);
SV_API bool nobody_has_killed(const Log& log);
SV_API double longhunt_points(int hunt_ticks, const Tuning& t);

SV_API std::map<int, int> totals(const Log& log);
SV_API Breakdown breakdown(const Log& log, int actor);
SV_API int count_of(const Log& log, int actor, ScoreKind kind);

struct BestKill { int actor; int points; };
/// A kill is all its bonuses together. The first of equals stands.
SV_API BestKill best_kill(const Log& log);

struct Standing { int slot; int points; int place; };
/// Equal points share a place, and the next place is skipped.
SV_API std::vector<Standing> standings(const Log& log, const std::vector<int>& slots);

/// Nobody while two share the top, and nobody at zero.
SV_API int sole_leader(const std::map<int, int>& points);

}  // namespace score

/// What each player has been doing, kept tick by tick because a bonus asks about the past.
class SV_API ScoreWindows {
public:
	void sample_tier(int peer, suspicion::Tier tier);
	void sample_speed(int peer, double horizontal, int window_ticks);
	/// Sight may be lost for `grace_ticks` and the focus still holds.
	void sample_focus(int peer, bool has_los, int grace_ticks);
	void break_focus(int peer);
	void begin_hunt(int peer, int tick) { hunt_from_[peer] = tick; }
	/// A later lock restarts the hunt: it was found again.
	void note_lock(int peer, int tick);
	void note_killed_by(int victim, int killer) { killed_by_[victim] = killer; }
	void note_escape(int peer, int tick) { escaped_[peer] = tick; }
	void report_death(int peer);
	void forget(int peer);

	int anonymous_ticks(int peer) const;
	double peak_speed(int peer) const;
	int focus_ticks(int peer) const;
	int hunt_ticks(int peer, int now) const;
	bool avenges(int killer, int victim) const;
	/// `KillFacts::kNever` for somebody who has shaken nobody off in this life.
	int since_escape(int peer, int now) const;

private:
	struct Speeds { std::vector<float> ring; std::size_t next = 0; };
	struct Focus { int ticks = 0; int grace = 0; };

	std::map<int, int> anonymous_;
	std::map<int, Speeds> speeds_;
	std::map<int, Focus> focus_;
	std::map<int, int> hunt_from_;
	std::map<int, int> killed_by_;
	std::map<int, int> escaped_;
};

}  // namespace sv

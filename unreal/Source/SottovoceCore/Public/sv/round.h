// A WHOLE MATCH ON ONE MACHINE (ADR-0033): one player with hands, the others played by the game,
// a street full of people, and the rules the server will run. It moves nobody who has hands, draws
// nothing and says what happened; it is what the network build's MatchDirector is later made from.
#pragma once

#include <functional>
#include <map>
#include <optional>
#include <vector>

#include "sv/combat_rules.h"
#include "sv/combat_state.h"
#include "sv/contract_cycle.h"
#include "sv/crowd.h"
#include "sv/match_clock.h"
#include "sv/mind.h"
#include "sv/pawn.h"
#include "sv/pursuit.h"
#include "sv/score.h"
#include "sv/suspicion_math.h"

namespace sv {

/// The one with hands. The others count on from here.
inline constexpr int kYou = 1;

/// How one picks somebody out: with a quick press, or aimed at while it was held and then let go.
enum class Lock { None, Quick, Aimed };

/// What the one with hands did since the last tick.
struct Local {
	Vec3 at;
	double yaw = 0.0;
	/// Where the player looks. A blow is aimed with the eye and not with the body.
	double look = 0.0;
	double speed = 0.0;
	PawnState state = PawnState::Idle;
	bool grounded = true;
	/// Do they walk of their own accord? Whoever is walked along by a company does not.
	bool hands_on = false;
	bool kill = false;
	bool stun = false;
	/// Sits down on the nearest seat, or gets up.
	bool sit = false;
	Lock lock = Lock::None;
	/// From where and which way the screen looks. Only an aimed lock asks for it.
	Vec3 eye;
	Vec3 gaze = {0.0f, 0.0f, 1.0f};
	/// The two tricks of the kit, by Trick.
	bool trick[2] = {};
};

/// Cinderfall and Second Face. The order is the slots'.
enum class Trick { Cinderfall, SecondFace };

struct Cloud { Vec3 at; int caster; int from; int until; };

enum class Happened {
	Begun, NewContract, ContractLost, Killed, KilledCivilian, Stunned, Missed, Escaped, LostSight,
	Pursued, TookTheLead, FinalPhase, Over, Cast
};
/// `who` did it to `whom`; either may be nobody.
struct Event { int tick; Happened what; int who; int whom; };

struct Player {
	Figure body;
	double look = 0.0;
	suspicion::State heat;
	suspicion::Tier tier = suspicion::Tier::Anonymous;
	/// Announced. Nobody while the next one is still to come.
	int contract = kNobody;
	int contract_due = 0;
	int comes_back = 0;
	int among = 0;
	int last_blended = -100000;
	int warned_until = 0;
	bool airborne = false;
	bool sees_contract = false;
	int next_press = 0;
	/// Whom they have picked out, and when they last saw them.
	int locked = kNobody;
	int locked_seen = 0;
	/// When each trick may be used again, the one in hand and when it is thrown.
	int ready[2] = {};
	int casts = -1;
	int cast_lands = 0;
	/// One's own face while another is worn, and until when.
	int own_face = -1;
	int worn_until = 0;
	/// Of whoever has no hands on the controls: bots.h.
	Mind mind;
};

class SV_API Round {
public:
	Round(const Streets& streets, Solids solids, std::vector<Vec3> spawns, const Tuning& tuning, std::uint64_t seed,
		int your_face, int players, int people);
	/// Puts benches into the street, before the first tick.
	void furnish(std::vector<Bench> benches) { crowd_.furnish(std::move(benches)); }
	void tick(const Local& you);
	/// Nobody holds the controls: the first player is played as the others are.
	bool plays_itself = false;

	Phase phase() const { return phase_; }
	int remaining() const;
	/// Ticks since the match began, as a score event has them.
	int now() const { return clock_; }
	const std::vector<Player>& players() const { return players_; }
	const std::vector<Figure>& people() const { return crowd_.people(); }
	const Player& player(int id) const { return players_[std::size_t(id - 1)]; }
	const Vec3& spawn_of(int id) const { return player(id).body.at; }
	const score::Log& log() const { return log_; }
	const std::vector<Event>& events() const { return events_; }
	int age() const { return age_; }
	const PursuitBoard& pursuit() const { return pursuit_; }
	const CompassLock& lock() const { return lock_; }
	const std::vector<Cloud>& clouds() const { return clouds_; }
	/// Wherever one can hide: under every company large enough, and under every bench.
	std::vector<Net> nets() const;
	/// Where one is walked: to the seat one has picked, or along with the company one has joined. Nothing
	/// once a hand is on the stick.
	std::optional<Slot> led() const;
	const Benches& benches() const { return crowd_.benches(); }
	/// The seat a press would take, or -1; and whether somebody sits on one, and is hidden by it.
	int seat_for(int id) const;
	bool seated(int id) const;
	/// Is this one of the people somebody is hidden among right now?
	bool hides(const Figure& civilian, int id) const;
	/// 0 is ready, 1 just used.
	double cooling(int id, Trick which) const;
	/// The face somebody was dealt, whatever they wear.
	int dealt_face(int id) const { return player(id).own_face < 0 ? player(id).body.face : player(id).own_face; }
	const Tuning& tuning() const { return tuning_; }
	std::vector<score::Standing> standings() const;
	int hunter_of(int id) const;
	/// Whom a press would reach: anybody, because it may not say who is who (ADR-0025). `leaping`: from above too.
	int in_reach_of(int id, bool leaping = false) const;
	/// The one picked out if a blow reaches them; whoever is nearest if nobody is picked out.
	int strikes_at(int id, bool leaping = false) const;
	bool kill_ready(int id) const { return free(id) && strikes_at(id, true) != kNobody; }
	/// Whom a lock would take now.
	int in_view_of(int id, const Local& you, bool aimed) const;
	bool stun_ready(int id) const;
	/// Empty while everything holds together.
	std::string fault() const;

private:
	friend class StandIn;
	struct Blow { KillFacts facts; int victim; int lands; bool done = false; };

	Player& at(int id) { return players_[std::size_t(id - 1)]; }
	bool living(int id) const { return id != kNobody && player(id).body.doing != Doing::Dies && player(id).body.doing != Doing::Away; }
	bool free(int id) const { return living(id) && player(id).body.doing == Doing::Moves; }
	bool sees(Vec3 from, Vec3 to) const;
	void say(Happened what, int who = kNobody, int whom = kNobody) { events_.push_back({clock_, what, who, whom}); }
	void next_phase();
	void follow(const Local& you);
	void heat_up(Player& p, double dt);
	bool close_by(const Figure& civilian, const Player& p) const;
	void hide(Player& p);
	/// Whether the stick has been let go of since one asked for a seat. Until then it says nothing new.
	bool let_go_ = false;
	void press_sit(int who);
	void sit(const Local& you);
	void walk_along(const Local& you);
	void hunt(Player& p);
	void drain_chases();
	bool can_reach(int id, const Figure& one, bool leaping) const;
	/// Whether `one` stands far enough below to be leapt at, and what of it nothing is in the way of (ADR-0039).
	bool leaps_at(int id, const Figure& one) const;
	const Figure* somebody(int id) const;
	void press_lock(int who, const Local& you);
	void keep_lock(Player& p);
	void press_kill(int killer);
	void press_stun(int stunner);
	void begin(int killer, int victim);
	KillFacts facts_of(int killer, int victim) const;
	void land(int killer, Blow& blow);
	void step_to(Figure& striker, Figure& struck);
	void off_the_bench(Figure& striker, Figure& struck);
	/// Which of the scenes it is and where the two of them go for it. The ticks of air before it begins.
	int set_the_scene(Player& killer, Figure& dies);
	/// Nobody stands in anybody. The one with hands is given way to.
	void keep_apart();
	void land_on_a_civilian(int killer, int victim);
	void finish_deeds();
	void press_trick(int who, Trick which);
	void work_tricks();
	void burst(Player& caster);
	void put_on(Player& p);
	void take_off(Player& p);
	void smother();
	void come_back();
	void lose_contract(int hunter, int prey);
	void follow_the_ring();
	void pay(const std::vector<ScoreAward>& awards);
	RewoundWorld world() const;

	const Streets& streets_;
	Solids solids_;
	std::vector<Vec3> spawns_;
	Tuning tuning_;
	Rng rng_;
	Crowd crowd_;
	ContractCycle ring_;
	PursuitBoard pursuit_;
	CompassLock lock_;
	PreyWarning warning_;
	CombatLockouts lockouts_;
	ScoreWindows windows_;
	std::vector<Player> players_;
	std::map<int, Blow> blows_;
	std::vector<Cloud> clouds_;
	score::Log log_;
	std::vector<Event> events_;
	Phase phase_ = Phase::Warmup;
	int phase_ticks_ = 0;
	int clock_ = 0;
	/// Counts from the first tick on, through every phase: the street keeps no match time.
	int age_ = 0;
	int groups_ = 0;
	int leader_ = kNobody;
	Guest guest_;
	/// When a hand was last on the stick.
	int walked_ = -1000;
};

}  // namespace sv

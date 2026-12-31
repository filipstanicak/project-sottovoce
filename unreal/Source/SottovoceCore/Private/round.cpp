#include "sv/round.h"

#include <algorithm>
#include <cmath>

#include "bots.h"
#include "sv/compass_math.h"
#include "sv/spawn_rules.h"
#include "sv/ticks.h"

namespace sv {
namespace {

constexpr float kEyes = 1.55f;
/// From one middle to the next, and how much of it is made up for in one tick.
constexpr float kElbowRoom = 0.68f;
/// Whoever is higher by that is on a roof or in the air, and in nobody's way.
constexpr float kOverhead = 1.5f;
constexpr float kGivesWay = 0.035f;
/// Seconds. Whoever has walked into a company this lately has joined it; whoever only stood there
/// while it came by has not.
constexpr double kWalkedIn = 1.0;

Vec3 eyes(Vec3 feet) { return feet + Vec3{0.0f, kEyes, 0.0f}; }

suspicion::Gait gait_of(PawnState state) {
	switch (state) {
	case PawnState::Run: return suspicion::Gait::Run;
	case PawnState::Sprint: return suspicion::Gait::Sprint;
	case PawnState::Climb: return suspicion::Gait::Climb;
	case PawnState::Vault: return suspicion::Gait::Vault;
	default: return suspicion::Gait::Calm;
	}
}

}  // namespace

Round::Round(const Streets& streets, Solids solids, std::vector<Vec3> spawns, const Tuning& tuning, std::uint64_t seed,
	int your_face, int players, int people)
	: streets_(streets), solids_(solids), spawns_(std::move(spawns)), tuning_(tuning), rng_(seed),
	  crowd_(streets, rng_, tuning_, people), ring_(tuning_.contract, &rng_) {
	std::vector<int> ids;
	const int first = rng_.range(0, int(spawns_.size()) - 1);
	for (int id = 1; id <= players; ++id) {
		Player p;
		p.body.id = id;
		p.body.player = true;
		p.body.face = id == kYou ? your_face : (your_face + id - 1) % kPersonas;
		p.body.at = spawns_[std::size_t(first + id - 1) % spawns_.size()];
		p.mind.is = {rng_.range(0, 100) / 100.0, rng_.range(0, 100) / 100.0, rng_.range(35, 100) / 100.0};
		players_.push_back(p);
		ids.push_back(id);
	}
	ring_.open(ids);
}

bool Round::sees(Vec3 from, Vec3 to) const { return !cast_ray(solids_, eyes(from), eyes(to)); }

int Round::remaining() const { return match_clock::remaining(phase_, phase_ticks_, tuning_.match); }

void Round::next_phase() {
	++phase_ticks_;
	if (phase_ == Phase::Results || phase_ticks_ < match_clock::duration_ticks(phase_, tuning_.match)) return;
	phase_ticks_ = 0;
	if (phase_ == Phase::Warmup) {
		phase_ = Phase::Active;
		say(Happened::Begun);
		follow_the_ring();
		// The first deal is told at once: nobody has just lost anything.
		for (Player& p : players_) p.contract_due = clock_ + 1;
	} else if (phase_ == Phase::Active) {
		phase_ = Phase::Final;
		say(Happened::FinalPhase);
	} else {
		phase_ = Phase::Results;
		say(Happened::Over);
	}
}

void Round::tick(const Local& you) {
	const double dt = 1.0 / tuning_.net.server_tick;
	++age_;
	next_phase();
	if (!plays_itself) follow(you);
	crowd_.step(age_, dt);
	keep_apart();
	// Nobody minds a stand-in seeing it: only whoever sits at a screen would see a body vanish.
	crowd_.bury(age_, {at(kYou).body.at});
	if (phase_ != Phase::Active && phase_ != Phase::Final) return;
	++clock_;
	for (Player& p : players_) {
		if (p.body.id != kYou || plays_itself) StandIn(*this, p).step(dt);
	}
	if (you.sit) press_sit(kYou);
	sit(you);
	for (Player& p : players_) heat_up(p, dt);
	walk_along(you);
	for (Player& p : players_) hunt(p);
	drain_chases();
	for (Player& p : players_) keep_lock(p);
	if (you.lock != Lock::None) press_lock(kYou, you);
	if (you.kill) press_kill(kYou);
	if (you.stun) press_stun(kYou);
	for (const Trick which : {Trick::Cinderfall, Trick::SecondFace}) {
		if (you.trick[int(which)]) press_trick(kYou, which);
	}
	work_tricks();
	finish_deeds();
	come_back();
	follow_the_ring();
}

void Round::keep_apart() {
	std::vector<Figure*> all;
	for (Player& p : players_) all.push_back(&p.body);
	for (const Figure& one : crowd_.people()) all.push_back(crowd_.find(one.id));
	const auto give_way = [&](Figure& one, Vec3 by) {
		const bool has_hands = one.id == kYou && !plays_itself;
		const bool sits = one.sitting != Sitting::None && one.sitting != Sitting::Goes;
		if (!has_hands && !sits && one.doing == Doing::Moves && streets_.open(one.at + by)) one.at = one.at + by;
	};
	for (std::size_t i = 0; i < all.size(); ++i) {
		for (std::size_t j = i + 1; j < all.size(); ++j) {
			const Vec3 way = {all[j]->at.x - all[i]->at.x, 0.0f, all[j]->at.z - all[i]->at.z};
			const float far = way.length();
			const bool above = std::abs(all[j]->at.y - all[i]->at.y) > kOverhead;
			if (above || far >= kElbowRoom || all[i]->doing == Doing::Dies || all[j]->doing == Doing::Dies) continue;
			const Vec3 aside = far > 0.01f ? way * (1.0f / far) : Vec3{1.0f, 0.0f, 0.0f};
			const float much = std::min((kElbowRoom - far) * 0.5f, kGivesWay);
			give_way(*all[i], aside * -much);
			give_way(*all[j], aside * much);
		}
	}
}

void Round::follow(const Local& you) {
	Player& p = at(kYou);
	p.look = you.look;
	if (p.body.doing == Doing::Away) return;
	p.body.at = you.at;
	const bool turned = p.body.sitting != Sitting::None && p.body.sitting != Sitting::Goes;
	if (p.body.doing == Doing::Moves && !turned) p.body.yaw = you.yaw;
	p.body.pace = you.speed;
	p.heat.speed = you.speed;
	p.heat.gait = gait_of(you.state);
	p.airborne = !you.grounded || you.state == PawnState::Climb || you.state == PawnState::Drop;
}

bool Round::close_by(const Figure& civilian, const Player& p) const {
	return civilian.doing == Doing::Moves && civilian.at.distance_to(p.body.at) <= tuning_.suspicion.blend_pocket_radius;
}

bool Round::hides(const Figure& civilian, int id) const {
	if (civilian.player || !living(id) || !player(id).heat.blending) return false;
	if (!seated(id)) return close_by(civilian, player(id));
	// On a bench it is those who share it.
	const std::vector<Seat>& seats = crowd_.benches().seats();
	return civilian.doing == Doing::Moves && civilian.sitting == Sitting::Sits
		&& seats[std::size_t(civilian.seat)].bench == seats[std::size_t(player(id).body.seat)].bench;
}

void Round::hide(Player& p) {
	int around = 0;
	for (const Figure& one : crowd_.people()) {
		around += close_by(one, p) ? 1 : 0;
	}
	const bool calm = p.body.pace <= tuning_.suspicion.break_on_speed && p.body.doing == Doing::Moves;
	// Nobody hides while getting up, or on the way to a seat, unless there are people enough.
	const bool hidden = seated(p.body.id) || around >= tuning_.suspicion.blend_pocket_min_npc;
	p.among = calm && hidden ? p.among + 1 : 0;
	p.heat.blending = p.among > net_ticks(tuning_.suspicion.blend_entry_time, tuning_);
	if (p.heat.blending) p.last_blended = clock_;
}

void Round::heat_up(Player& p, double dt) {
	if (!living(p.body.id)) return;
	hide(p);
	p.heat.on_roof = p.body.at.y >= tuning_.suspicion.roof_height;
	const double before = p.heat.value;
	p.heat.value = suspicion::integrate(p.heat, tuning_, dt);
	p.heat.ticks_since_gain = p.heat.value > before ? 0 : p.heat.ticks_since_gain + 1;
	p.tier = suspicion::evaluate_tier(p.heat.value, p.tier, tuning_.suspicion);
	windows_.sample_tier(p.body.id, p.tier);
	windows_.sample_speed(p.body.id, p.body.pace, net_ticks(tuning_.scoring.patient_window, tuning_));
}

/// As in the reference, whoever walks into a company is taken along by it, until they walk out.
void Round::walk_along(const Local& you) {
	if (you.hands_on) walked_ = clock_;
	const bool may = free(kYou) && player(kYou).body.sitting == Sitting::None && player(kYou).heat.blending && !you.hands_on && !plays_itself;
	if (!may || !crowd_.keeps(guest_, age_)) guest_ = {};
	if (may && !guest_.any() && clock_ - walked_ <= net_ticks(kWalkedIn, tuning_)) guest_ = crowd_.welcome(player(kYou).body.at, age_);
}

/// One hunter and whom they hunt: sight, the chase, the lock and the warning.
void Round::hunt(Player& p) {
	const int me = p.body.id;
	p.sees_contract = false;
	if (!living(me) || !living(p.contract)) {
		windows_.break_focus(me);
		lock_.advance(me, kNobody, false, 1.0 / tuning_.net.server_tick, false, tuning_);
		return;
	}
	Player& prey = at(p.contract);
	const double metres = compass::distance_to(p.body.at, prey.body.at);
	const double eye = me == kYou ? p.look : p.body.yaw;
	const double off = std::abs(compass::angle_between(eye, compass::bearing_to(p.body.at, prey.body.at)));
	const ContractTuning& c = tuning_.contract;
	const bool in_view = metres <= c.pursuit_sight_range && off <= deg_to_rad(c.pursuit_sight_cone) * 0.5;
	p.sees_contract = in_view && sees(p.body.at, prey.body.at);
	windows_.sample_focus(me, p.sees_contract, net_ticks(tuning_.scoring.focus_break_grace, tuning_));

	const CompassTuning& t = tuning_.compass;
	const bool locks = p.sees_contract && metres <= t.lock_range && off <= deg_to_rad(t.lock_cone) * 0.5;
	if (lock_.advance(me, p.contract, locks, 1.0 / tuning_.net.server_tick, false, tuning_)) windows_.note_lock(me, clock_);

	const bool within = metres <= t.warn_radius;
	const bool careless = p.heat.value >= t.warn_min_tier;
	if (warning_.consider(p.contract, me, within, careless, clock_, tuning_)) {
		prey.warned_until = clock_ + net_ticks(t.warn_duration, tuning_);
		say(Happened::Pursued, me, p.contract);
	}
	if (within && careless && pursuit_.prey_of(me) != p.contract) {
		pursuit_.refresh(me, p.contract, net_ticks(c.pursuit_duration, tuning_));
	}
	if (pursuit_.prey_of(me) != p.contract) return;
	if (!prey.heat.blending) {
		pursuit_.note_blend_began(me, p.sees_contract);
	} else if (!p.sees_contract) {
		pursuit_.note_sight_broken(me);
	}
	if (!p.sees_contract || (prey.heat.blending && !pursuit_.watched_the_blend(me))) return;
	pursuit_.refresh(me, p.contract, net_ticks(c.pursuit_duration, tuning_));
	pursuit_.note_sighting(me, metres);
}

void Round::drain_chases() {
	std::vector<int> idle;
	const int full = net_ticks(tuning_.contract.pursuit_duration, tuning_);
	for (const int hunter : pursuit_.hunters()) {
		// Refreshed in this very tick it is full, and is not drained.
		if (pursuit_.fraction_of(hunter, full) < 1.0 || !player(hunter).sees_contract) idle.push_back(hunter);
	}
	for (const int hunter : pursuit_.drain(idle)) {
		const int prey = pursuit_.prey_of(hunter);
		const bool close = pursuit_.last_sighting(hunter) <= tuning_.contract.pursuit_closecall_radius;
		pursuit_.escaped(hunter);
		windows_.note_escape(prey, clock_);
		pay(score::for_escape(clock_, prey, hunter, close, tuning_.scoring));
		say(Happened::Escaped, prey, hunter);
		say(Happened::LostSight, hunter, prey);
		lose_contract(hunter, prey);
	}
}

void Round::lose_contract(int hunter, int prey) {
	lockouts_.exile(hunter, prey, clock_ + net_ticks(tuning_.combat.stun_lockout, tuning_));
	pursuit_.close(hunter);
	if (ring_.remove(hunter)) ring_.insert(hunter, kNobody);
	at(hunter).contract = kNobody;
	at(hunter).contract_due = clock_ + net_ticks(tuning_.contract.reassign_delay, tuning_);
}

/// Announces what the ring says: at once that a contract is gone, and after a while the next one.
void Round::follow_the_ring() {
	for (Player& p : players_) {
		const int me = p.body.id;
		const int now = living(me) ? ring_.contract_of(me) : kNobody;
		if (p.contract != kNobody && p.contract != now) {
			p.contract = kNobody;
			p.contract_due = clock_ + net_ticks(tuning_.contract.reassign_delay, tuning_);
		}
		if (p.contract == kNobody) pursuit_.close(me);
		if (p.contract != kNobody || now == kNobody || clock_ < p.contract_due) continue;
		p.contract = now;
		windows_.break_focus(me);
		windows_.begin_hunt(me, clock_);
		say(Happened::NewContract, me, now);
	}
}

void Round::come_back() {
	for (Player& p : players_) {
		if (p.comes_back == 0 || clock_ < p.comes_back) continue;
		std::vector<Vec3> others;
		std::optional<Vec3> killer_at;
		for (const Player& other : players_) {
			if (other.body.id == p.body.id || !living(other.body.id)) continue;
			others.push_back(other.body.at);
			if (other.body.id == p.body.victim) killer_at = other.body.at;
		}
		const int point = spawn::choose(spawns_, killer_at, others, tuning_.contract, &rng_);
		const int killer = p.body.victim;
		p.comes_back = 0;
		crowd_.benches().leave(p.body);
		p.body.at = spawns_[std::size_t(std::max(point, 0))];
		p.body.doing = Doing::Moves;
		p.body.victim = kNobody;
		p.body.pace = 0.0;
		p.heat = {};
		take_off(p);
		p.casts = -1;
		p.tier = suspicion::Tier::Anonymous;
		const Character stays = p.mind.is;
		p.mind = {};
		p.mind.is = stays;
		p.contract_due = clock_ + net_ticks(tuning_.contract.reassign_delay, tuning_);
		lockouts_.protect(p.body.id, clock_ + net_ticks(tuning_.contract.respawn_invuln, tuning_));
		ring_.insert(p.body.id, killer);
	}
}

std::vector<score::Standing> Round::standings() const {
	std::vector<int> ids;
	for (const Player& p : players_) ids.push_back(p.body.id);
	return score::standings(log_, ids);
}

int Round::hunter_of(int id) const {
	for (const Player& p : players_) {
		if (p.contract == id && living(p.body.id)) return p.body.id;
	}
	return kNobody;
}

std::string Round::fault() const {
	int alive = 0;
	for (const Player& p : players_) {
		alive += living(p.body.id) ? 1 : 0;
		if (p.contract == p.body.id) return "somebody hunts themselves";
		if (p.contract != kNobody && ring_.contract_of(p.body.id) != p.contract) return "a contract is not the ring's";
		const int prey = pursuit_.prey_of(p.body.id);
		if (prey != kNobody && prey != p.contract) return "a chase outlived its contract";
	}
	return alive >= 2 ? ring_.fault() : "";
}

}  // namespace sv

// Of a Round: the blow, the stun, and what they come to.
#include <algorithm>
#include <cmath>

#include "sv/compass_math.h"
#include "sv/duel.h"
#include "sv/figure.h"
#include "sv/round.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// From one middle to the other in a stun, as the two clips of it were made.
constexpr float kArmsLength = 0.72f;
/// Nobody raises a hand to a child: the last of the faces.
constexpr int kChild = kFaces - 1;

/// How long after the press the blow is told.
int lands_after(const Tuning& t) { return net_ticks(t.combat.kill_scene_contact, t); }

}  // namespace

/// Everybody who can be reached for, as each of them stands and looks now.
RewoundWorld Round::world() const {
	RewoundWorld seen;
	for (const Player& p : players_) {
		if (!living(p.body.id)) continue;
		seen.figures.push_back({p.body.id, p.body.at, float(p.body.id == kYou ? p.look : p.body.yaw)});
	}
	return seen;
}

bool Round::can_reach(int id, const Figure& one, bool leaping) const {
	const Player& p = player(id);
	const double eye = id == kYou ? p.look : p.body.yaw;
	if (one.id == id || one.doing == Doing::Dies || one.doing == Doing::Away || one.face == kChild) return false;
	if (!kill::within_cone(p.body.at, eye, one.at, tuning_.combat)) return false;
	return (kill::in_reach(p.body.at, one.at, tuning_.combat) || (leaping && leaps_at(id, one))) && sees(p.body.at, one.at);
}

bool Round::leaps_at(int id, const Figure& one) const {
	const Player& p = player(id);
	if (double(p.body.at.y) - one.at.y < tuning_.scoring.fromabove_height || p.body.at.distance_to(one.at) > tuning_.combat.kill_leap_range) return false;
	// A leap needs somebody who stands: on a bench there is no way to fall.
	if (p.body.face >= kPersonas || figure::lies(one, age_, tuning_) || one.sitting == Sitting::Sits) return false;
	Figure striker = p.body;
	Figure struck = one;
	if (!duel::place(duel::kAbove + striker.face, striker, struck, streets_)) return false;
	const double whole = double(duel::flight_ticks(striker.at, striker.steps_to, !p.airborne, tuning_)) / tuning_.net.server_tick;
	return duel::clear(solids_, striker.at, striker.steps_to, whole);
}

int Round::in_reach_of(int id, bool leaping) const {
	const Player& p = player(id);
	int nearest = kNobody;
	float least = sv::kInf;
	const auto weigh = [&](const Figure& one) {
		const float far = one.at.distance_to(p.body.at);
		if (far >= least || !can_reach(id, one, leaping)) return;
		least = far;
		nearest = one.id;
	};
	for (const Player& other : players_) weigh(other.body);
	for (const Figure& one : crowd_.people()) weigh(one);
	return nearest;
}

bool Round::stun_ready(int id) const { return free(id) && strikes_at(id) != kNobody; }

void Round::press_kill(int killer) {
	Player& p = at(killer);
	if (!free(killer) || clock_ < p.next_press || p.contract == kNobody) return;
	const int aimed = strikes_at(killer, true);
	if (aimed == kNobody) return;
	if (aimed != p.contract && aimed < kFirstCivilian) {
		// Another player: not the contract, and the street has seen the hand go up.
		p.heat.value = std::min(p.heat.value + tuning_.suspicion.gain_failed_kill, tuning_.suspicion.max_value);
		p.next_press = clock_ + net_ticks(tuning_.combat.kill_contest_stagger, tuning_);
		say(Happened::Missed, killer, aimed);
		return;
	}
	if (aimed == p.contract && lockouts_.protection_remaining(aimed, clock_) > 0) return;
	begin(killer, aimed);
}

KillFacts Round::facts_of(int killer, int victim) const {
	const Player& p = player(killer);
	const Player& prey = player(victim);
	KillFacts f;
	f.tick = clock_;
	f.killer = killer;
	f.victim = victim;
	f.tier = p.tier;
	f.patient = windows_.peak_speed(killer) <= tuning_.scoring.patient_speed;
	f.focus_ticks = windows_.focus_ticks(killer);
	f.height = double(p.body.at.y) - prey.body.at.y;
	f.blended = clock_ - p.last_blended <= net_ticks(tuning_.suspicion.blend_score_grace, tuning_);
	f.hunt_ticks = windows_.hunt_ticks(killer, clock_);
	f.vendetta = windows_.avenges(killer, victim);
	f.first_blood = score::nobody_has_killed(log_);
	f.acrobatic = p.airborne;
	f.grounded = prey.body.doing == Doing::Stunned || prey.body.doing == Doing::Chokes;
	f.masked = p.own_face >= 0;
	f.since_escape = windows_.since_escape(killer, clock_);
	if (living(prey.contract)) f.prey = compass::distance_to(prey.body.at, player(prey.contract).body.at);
	return f;
}

/// They turn to each other, and the one who strikes takes the step that is missing or too much, so
/// no blade is drawn through air and nobody stands in anybody.
void Round::step_to(Figure& striker, Figure& struck) {
	const Vec3 way = {struck.at.x - striker.at.x, 0.0f, struck.at.z - striker.at.z};
	const float far = std::max(way.length(), 0.01f);
	striker.turns_to = std::atan2(double(way.x), double(way.z));
	struck.turns_to = std::remainder(striker.turns_to + kTau * 0.5, kTau);
	struck.steps_to = struck.at;
	const Vec3 there = striker.at + way * ((far - kArmsLength) / far);
	const bool level = std::abs(struck.at.y - striker.at.y) < 0.4f;
	striker.steps_to = level && (far > kArmsLength || streets_.open(there)) ? there : striker.at;
	if (struck.sitting != Sitting::None && struck.sitting != Sitting::Goes) off_the_bench(striker, struck);
}

int Round::set_the_scene(Player& p, Figure& dies) {
	if (leaps_at(p.body.id, dies)) {
		p.body.scene = dies.scene = duel::kAbove + p.body.face;
		duel::place(p.body.scene, p.body, dies, streets_);
		p.body.leaves = p.body.at;
		return duel::flight_ticks(p.body.at, p.body.steps_to, !p.airborne, tuning_) - net_ticks(duel::kLands, tuning_);
	}
	const MovementTuning& m = tuning_.movement;
	const bool runs = p.airborne || p.body.pace > (m.stroll + m.run) * 0.5;
	int scene = duel::choose(p.body.face, p.body, dies, runs, figure::lies(dies, age_, tuning_));
	// Behind a bench against a wall there is nowhere to stand. Whoever got there anyway goes round it.
	if (!duel::place(scene, p.body, dies, streets_) && scene == duel::kBehind) duel::place(scene = duel::kBench + p.body.face, p.body, dies, streets_);
	if (!duel::on_a_bench(scene)) crowd_.benches().leave(dies);
	p.body.scene = dies.scene = scene;
	return 0;
}

void Round::begin(int killer, int victim) {
	Player& p = at(killer);
	Figure* const dies = victim < kFirstCivilian ? &at(victim).body : crowd_.find(victim);
	const KillFacts facts = victim < kFirstCivilian ? facts_of(killer, victim) : KillFacts{};
	if (tuning_.secondface.break_on_kill) take_off(p);
	crowd_.benches().leave(p.body);
	const int lead = set_the_scene(p, *dies);
	const Blow blow{facts, victim, clock_ + lead + lands_after(tuning_)};
	p.body.lead = dies->lead = lead;
	p.body.pace = dies->pace = 0.0;
	p.body.doing = Doing::Kills;
	dies->doing = Doing::Dies;
	p.body.since = dies->since = age_ + lead;
	dies->victim = killer;
	p.body.victim = victim;
	p.mind.feet.stop();
	blows_[killer] = blow;
}

void Round::land(int killer, Blow& blow) {
	blow.done = true;
	crowd_.startle(player(killer).body.at, age_, tuning_.crowd.startle_radius_violence);
	if (blow.victim >= kFirstCivilian) return land_on_a_civilian(killer, blow.victim);
	Player& dead = at(blow.victim);
	pay(score::for_kill(blow.facts, tuning_));
	pay({{clock_, ScoreKind::Death, blow.victim, killer, 0.0}});
	windows_.note_killed_by(blow.victim, killer);
	windows_.report_death(blow.victim);
	say(Happened::Killed, killer, blow.victim);
	pursuit_.close(killer);
	pursuit_.close(blow.victim);
	ring_.remove(blow.victim);
	dead.contract = kNobody;
	dead.comes_back = clock_ + net_ticks(tuning_.contract.respawn_delay, tuning_);
	Player& p = at(killer);
	p.heat.value = std::min(p.heat.value + tuning_.suspicion.gain_witnessed_kill, tuning_.suspicion.max_value);
}

/// The wrong one. It costs the contract, and pays whoever wore that face and stood by (ADR-0025).
void Round::land_on_a_civilian(int killer, int victim) {
	Player& p = at(killer);
	const int prey = p.contract;
	p.heat.value = std::min(p.heat.value + tuning_.suspicion.gain_failed_kill, tuning_.suspicion.max_value);
	say(Happened::KilledCivilian, killer, victim);
	if (prey == kNobody) return;
	const Figure& double_ = *crowd_.find(victim);
	if (double_.face == dealt_face(prey) && living(prey)) {
		pay(score::for_lure(clock_, prey, killer, double_.at.distance_to(player(prey).body.at), tuning_.scoring));
	}
	say(Happened::ContractLost, killer, prey);
	lose_contract(killer, prey);
}

void Round::press_stun(int stunner) {
	Player& p = at(stunner);
	if (!free(stunner) || clock_ < p.next_press) return;
	std::vector<int> others;
	for (const Player& other : players_) {
		if (other.body.id != stunner && living(other.body.id)) others.push_back(other.body.id);
	}
	const int hunter = hunter_of(stunner);
	const int aimed = strikes_at(stunner);
	// Whoever has picked somebody out strikes at them alone.
	const bool right = p.locked == kNobody ? aimed == hunter || aimed == kNobody : p.locked == hunter;
	const stun::Ruling ruling = stun::resolve(world(), stunner, hunter, others, tuning_.combat);
	p.body.doing = Doing::Stuns;
	p.body.since = age_;
	p.body.steps_to = p.body.at;
	p.body.turns_to = p.body.yaw;
	p.next_press = clock_ + net_ticks(tuning_.combat.stun_cooldown, tuning_);
	// Every miss costs the same and looks the same, whoever stood there.
	if (ruling.verdict != stun::Verdict::Allowed || !right) {
		p.next_press = clock_ + net_ticks(tuning_.combat.stun_cooldown + tuning_.combat.stun_invalid_stagger, tuning_);
		p.heat.value = std::min(p.heat.value + tuning_.combat.stun_invalid_suspicion, tuning_.suspicion.max_value);
		say(Happened::Missed, stunner, kNobody);
		return;
	}
	Player& down = at(hunter);
	// A blow that has begun is not taken back (ADR-0013).
	if (down.body.doing == Doing::Kills) return;
	down.body.doing = Doing::Stunned;
	down.body.since = age_;
	step_to(p.body, down.body);
	down.body.pace = 0.0;
	down.mind.feet.stop();
	pay({{clock_, ScoreKind::Stun, stunner, hunter, tuning_.scoring.stun}});
	say(Happened::Stunned, stunner, hunter);
	lose_contract(hunter, stunner);
}

void Round::finish_deeds() {
	for (auto& [killer, blow] : blows_) {
		Figure* const civilian = crowd_.find(blow.victim);
		if (civilian != nullptr && civilian->doing == Doing::Dies) step_up(*civilian, age_ - civilian->since, tuning_);
		if (!blow.done && clock_ >= blow.lands) land(killer, blow);
	}
	const auto over = [&](const Figure& one, double seconds) { return age_ - one.since >= net_ticks(seconds, tuning_); };
	const CombatTuning& c = tuning_.combat;
	for (Player& p : players_) {
		Figure& body = p.body;
		const Vec3 stands = body.at;
		if (body.doing != Doing::Moves) step_up(body, age_ - body.since, tuning_);
		// Whoever comes from above is carried by the throw. And whoever has hands by the pawn, and only turned here.
		const bool flies = body.doing == Doing::Kills && duel::kind_of(body.scene) == duel::Kind::Above;
		if (flies) body.at = duel::carried(body, age_, tuning_);
		else body.at = body.id == kYou && !plays_itself ? stands : streets_.step(stands, body.at);
		if ((body.doing == Doing::Kills && over(body, c.kill_scene_duration)) || (body.doing == Doing::Stuns && over(body, c.stun_anim_duration))
			|| (body.doing == Doing::Stunned && over(body, c.stun_freeze))) {
			body.doing = Doing::Moves;
		}
	}
}

void Round::pay(const std::vector<ScoreAward>& awards) {
	if (awards.empty()) return;
	++groups_;
	const int actor = awards.front().actor;
	for (const ScoreAward& award : awards) log_.emplace_back(award, tuning_.match, groups_);
	for (const ScoreAward& award : score::for_variety(log_, actor, clock_, tuning_.scoring)) log_.emplace_back(award, tuning_.match, groups_);
	const int leads = score::sole_leader(score::totals(log_));
	if (leads == leader_ || leads == kNobody) return;
	leader_ = leads;
	say(Happened::TookTheLead, leads);
}

}  // namespace sv

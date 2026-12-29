// Of a Round: Cinderfall and Second Face (GDD-04, ADR-0023).
#include <algorithm>

#include "sv/compass_math.h"
#include "sv/round.h"
#include "sv/ticks.h"

namespace sv {

void Round::press_trick(int who, Trick which) {
	Player& p = at(who);
	if (!free(who) || p.casts >= 0 || clock_ < p.ready[int(which)]) return;
	const bool smoke = which == Trick::Cinderfall;
	p.casts = int(which);
	p.cast_lands = clock_ + net_ticks(smoke ? tuning_.cinderfall.cast_time : tuning_.secondface.cast_time, tuning_);
	// From the press on, so that nobody is better off for being interrupted.
	p.ready[int(which)] = clock_ + net_ticks(smoke ? tuning_.cinderfall.cooldown : tuning_.secondface.cooldown, tuning_);
	const double costs = smoke ? tuning_.cinderfall.suspicion_cost : tuning_.secondface.suspicion_cost;
	p.heat.value = std::min(p.heat.value + costs, tuning_.suspicion.max_value);
	say(Happened::Cast, who, int(which));
}

double Round::cooling(int id, Trick which) const {
	const double whole = net_ticks(which == Trick::Cinderfall ? tuning_.cinderfall.cooldown : tuning_.secondface.cooldown, tuning_);
	return std::clamp((player(id).ready[int(which)] - clock_) / whole, 0.0, 1.0);
}

void Round::work_tricks() {
	for (Player& p : players_) {
		if (p.casts >= 0 && !living(p.body.id)) p.casts = -1;
		if (p.casts >= 0 && clock_ >= p.cast_lands) {
			const Trick which = Trick(p.casts);
			p.casts = -1;
			if (which == Trick::Cinderfall) burst(p);
			else put_on(p);
		}
		const bool hit = p.body.doing == Doing::Stunned || p.body.doing == Doing::Dies;
		const bool shows = p.body.pace >= tuning_.secondface.break_speed - 0.05 || (hit && tuning_.secondface.break_on_hit);
		if (p.own_face >= 0 && (shows || clock_ >= p.worn_until)) take_off(p);
	}
	smother();
}

/// At the caster's own feet, and the hunter it catches is stunned by it.
void Round::burst(Player& caster) {
	const CinderfallTuning& c = tuning_.cinderfall;
	const int me = caster.body.id;
	clouds_.push_back({caster.body.at, me, clock_, clock_ + net_ticks(c.duration, tuning_)});
	crowd_.startle(caster.body.at, age_, c.startle_radius);
	const int hunter = hunter_of(me);
	if (!free(hunter) || player(hunter).body.at.distance_to(caster.body.at) > float(c.radius)) return;
	pay({{clock_, ScoreKind::Stun, me, hunter, tuning_.scoring.stun}});
	say(Happened::Stunned, me, hunter);
	lose_contract(hunter, me);
}

/// The face of whoever stands nearest, so that there is always a second one of it about.
void Round::put_on(Player& p) {
	const Figure* nearest = nullptr;
	for (const Figure& one : crowd_.people()) {
		if (one.face >= kPersonas || one.face == p.body.face || one.doing != Doing::Moves) continue;
		if (nearest == nullptr || one.at.distance_to(p.body.at) < nearest->at.distance_to(p.body.at)) nearest = &one;
	}
	if (nearest == nullptr) return;
	if (p.own_face < 0) p.own_face = p.body.face;
	p.body.face = nearest->face;
	p.worn_until = clock_ + net_ticks(tuning_.secondface.duration, tuning_);
}

void Round::take_off(Player& p) {
	if (p.own_face < 0) return;
	p.body.face = p.own_face;
	p.own_face = -1;
}

/// Everybody in a cloud but its caster coughs until no cloud holds them, whoever walks in later too.
void Round::smother() {
	std::erase_if(clouds_, [this](const Cloud& one) { return clock_ >= one.until; });
	const auto held = [this](const Figure& body) {
		return std::any_of(clouds_.begin(), clouds_.end(), [&](const Cloud& one) {
			return one.caster != body.id && one.at.distance_to(body.at) <= float(tuning_.cinderfall.radius);
		});
	};
	const auto work = [&](Figure& body) {
		const bool in_it = held(body);
		if (body.doing == Doing::Moves && in_it) {
			body.doing = Doing::Chokes;
			body.since = age_;
			body.pace = 0.0;
			body.steps_to = body.at;
			body.turns_to = body.yaw;
		} else if (body.doing == Doing::Chokes && !in_it) {
			body.doing = Doing::Moves;
		}
	};
	for (Player& p : players_) work(p.body);
	for (const Figure& one : crowd_.people()) work(*crowd_.find(one.id));
}

}  // namespace sv

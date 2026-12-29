#include "sv/suspicion_math.h"

#include "sv/ticks.h"

namespace sv::suspicion {

int sources_of(const State& s, const SuspicionTuning& t) {
	if (s.blending) return kNone;
	int bits = kNone;
	if (s.gait == Gait::Run) bits |= kRun;
	if (s.gait == Gait::Sprint) bits |= kSprint;
	// Hauling yourself onto a ledge is climbing to anyone watching; vaulting a rail costs nothing.
	if (s.gait == Gait::Climb || (s.gait == Gait::Vault && s.mantling)) bits |= kClimb;
	if (s.on_roof) bits |= kRoof;
	if (t.gain_open > 0.0 && s.nearest_npc_distance > t.open_radius) bits |= kOpen;
	return bits;
}

double rate(int sources, const SuspicionTuning& t) {
	double total = 0.0;
	if (sources & kSprint) total += t.gain_sprint;
	if (sources & kRoof) total += t.gain_roof;
	if (sources & kClimb) total += t.gain_climb;
	if (sources & kOpen) total += t.gain_open;
	if (sources & kRun) total += t.gain_run;
	return total;
}

double integrate(const State& s, const Tuning& all, double dt) {
	const SuspicionTuning& t = all.suspicion;
	if (s.blending) return move_toward(s.value, 0.0, t.max_value / t.blend_crush_time * dt);
	const double gain = rate(sources_of(s, t), t);
	double decay = 0.0;
	const bool settled = s.ticks_since_gain >= net_ticks(t.decay_delay, all);
	if (gain <= 0.0 && s.speed <= t.decay_speed_ceiling && settled) {
		decay = t.decay_base;
		if (s.has_stillness && s.speed <= t.stillness_speed_ceiling) decay *= t.stillness_mult;
	}
	return clamp(s.value + (gain - decay) * dt, t.min, t.max_value);
}

Tier evaluate_tier(double value, Tier current, const SuspicionTuning& t) {
	if (value >= t.tier_exposed) return Tier::Exposed;
	if (current == Tier::Exposed) {
		return value >= t.tier_exposed - t.hysteresis ? Tier::Exposed : Tier::Noticed;
	}
	if (value >= t.tier_noticed) return Tier::Noticed;
	if (current == Tier::Noticed && value >= t.tier_noticed - t.hysteresis) return Tier::Noticed;
	return Tier::Anonymous;
}

}  // namespace sv::suspicion

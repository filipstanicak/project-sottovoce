#include "sv/figure.h"

#include <algorithm>
#include <cmath>

#include "sv/duel.h"
#include "sv/leaps.h"
#include "sv/ticks.h"
#include "sv/traversal.h"

namespace sv::figure {
namespace {

/// Of the way: when the first hand is there, and when the other lets go.
constexpr double kLeadArrives = 0.65;
constexpr double kTrailLeaves = 0.35;
/// The same of a flight: both hands let go at once, and one closes before the other.
constexpr double kLetGo = 0.12;
constexpr double kFirstCloses = 0.90;
constexpr double kClosing = 0.22;
/// Of the striker's clip: where the hand arrives (tools/blender/moves.py).
constexpr double kHandArrives = 0.34;
/// Seconds that going down, getting up and a round of talking or of coughing take.
constexpr double kFalls = 1.1;
constexpr double kGetsUp = 1.5;
constexpr double kTalks = 5.0;
constexpr double kCoughs = 1.9;
constexpr double kRests = 6.0;

/// Of the clip of a jump: its highest.
constexpr double kTopOfIt = 0.5;

/// How far through a round of it.
double turned(double rounds) { return rounds - std::floor(rounds); }

double flat(Vec3 a, Vec3 b) { return std::hypot(double(b.x) - a.x, double(b.z) - a.z); }

Acting up_the_wall(const Pawn& p) {
	const double left = double(p.way_to.y) - p.position.y;
	if (left > kLastPull) {
		// Counted from the top, so that the last pull-up starts from the pose the climb ends in.
		const double rounds = (kLastPull - left) / kReach;
		return {Act::Climb, rounds - std::floor(rounds)};
	}
	const double over = flat(p.way_from, p.way_to);
	const double into = over > 0.01 ? flat(p.way_from, p.position) / over : 1.0;
	const double part = left > 0.001 ? kPullShare * (1.0 - left / kLastPull) : kPullShare + (1.0 - kPullShare) * into;
	return {Act::TopOut, std::clamp(part, 0.0, 1.0)};
}

double yaw_of(const Grip& g) { return std::atan2(-double(g.out.x), -double(g.out.z)); }

/// How much of the way from one hold to the next is behind it.
double part_of(const Pawn& p) {
	const double way = p.way_from.distance_to(p.way_to);
	return way < 0.001 ? 1.0 : std::clamp(double(p.way_from.distance_to(p.position)) / way, 0.0, 1.0);
}

Acting hanging(const Pawn& p) {
	// By how far it has come along the wall, up or aside, so the feet step as the body goes.
	const double rounds = (double(p.position.x) + p.position.y + p.position.z) / kReach;
	Acting now{p.grip.proud > kFeetReach ? Act::Hang : Act::Climb, rounds - std::floor(rounds)};
	now.yaw = yaw_of(p.grip);
	if (p.grip_before.found) {
		const double before = yaw_of(p.grip_before);
		now.yaw = before + std::remainder(now.yaw - before, kTau) * part_of(p);
	}
	return now;
}

double flown(const Pawn& p, const Tuning& t) { return std::min(double(p.state_timer) / leaps::flight_ticks(p, t), 1.0); }

/// Through the air to a hold: up it, along it, or from the street with a step on the wall.
Acting leaping(const Pawn& p, const Tuning& t) {
	const Vec3 way = p.way_to - p.way_from;
	const double aside = way.x * p.grip.out.z - way.z * p.grip.out.x;
	const Act along = aside > 0.0 ? Act::LeapRight : Act::LeapLeft;
	const Act act = !p.grip_before.found ? Act::WallRun : std::abs(aside) > std::abs(double(way.y)) ? along : Act::LeapUp;
	return {act, flown(p, t), yaw_of(p.grip)};
}

/// The hands of somebody who leaps: off the one hold, and onto the other as the body gets there.
Hands flying(const Pawn& p, const Tuning& t) {
	const double part = flown(p, t);
	if (part < kLetGo) {
		if (!p.grip_before.found) return {};
		return {p.grip_before.left, p.grip_before.right, 1.0 - part / kLetGo, 1.0 - part / kLetGo};
	}
	const double first = std::clamp((part - kFirstCloses + kClosing) / kClosing, 0.0, 1.0);
	const double second = std::clamp((part - 1.0 + kClosing) / kClosing, 0.0, 1.0);
	return {p.grip.left, p.grip.right, p.right_leads ? second : first, p.right_leads ? first : second};
}

/// One wrist on its way: off the wall in the middle of it, and there before the body is.
Vec3 reaching(Vec3 from, Vec3 to, Vec3 out, double part) {
	const double eased = part * part * (3.0 - 2.0 * part);
	return from + (to - from) * float(eased) + out * float(0.10 * std::sin(part * kPi));
}

Acting down(const Pawn& p, const Tuning& t) {
	const int flight = traversal::flight_ticks(p, t);
	if (p.state_timer >= flight) {
		const double rest = std::max(step_ticks(t.movement.drop_stagger, t), 1);
		return {Act::Land, std::min((p.state_timer - flight) / rest, 1.0)};
	}
	const double part = double(p.state_timer) / flight;
	return {Act::Air, p.manoeuvre == Manoeuvre::GapJump || p.manoeuvre == Manoeuvre::Leap ? part : 0.5 + 0.5 * part};
}

Acting plunging(const Pawn& p) {
	const double rounds = -double(p.position.y) / kPlungeRound;
	return {Act::Plunge, rounds - std::floor(rounds)};
}

Acting in_the_air(const Pawn& p, const Tuning& t) {
	if (p.velocity.y < -kPlunges) return plunging(p);
	const double rise = p.velocity.y / std::max(double(t.movement.hop_standing), 0.001);
	return {Act::Air, std::clamp(0.5 - 0.5 * rise, 0.0, 1.0)};
}

/// Down onto a bench, round and round on it, and up again. Before it, while it turns, it stands.
Acting resting(const Figure& body, double now, const Tuning& t) {
	const double since = std::max((now - body.sat) / t.net.server_tick, 0.0);
	if (body.sitting == Sitting::Rises) return {Act::StandUp, std::min(since / Benches::kRises, 1.0), body.yaw};
	if (body.sitting != Sitting::Sits) return {Act::None, 0.0, body.yaw};
	if (since < Benches::kSits) return {Act::SitDown, since / Benches::kSits, body.yaw};
	return {Act::Sit, turned((since - Benches::kSits) / kRests), body.yaw};
}

}  // namespace

Acting acting(const Pawn& p, const Tuning& t) {
	Acting now;
	if (p.state == PawnState::Climb && p.manoeuvre == Manoeuvre::Hold) return hanging(p);
	if (p.state == PawnState::Climb && p.manoeuvre == Manoeuvre::Leap) return leaping(p, t);
	if (p.state == PawnState::Vault && p.manoeuvre == Manoeuvre::Vault) {
		const int ticks = std::max(step_ticks(t.movement.vault_duration, t), 1);
		now = {Act::Vault, std::min(double(p.state_timer) / ticks, 1.0)};
	} else if (p.state == PawnState::Vault || p.state == PawnState::Climb) {
		now = up_the_wall(p);
	} else if (p.state == PawnState::Drop) {
		now = down(p, t);
	} else if (!p.grounded) {
		now = in_the_air(p, t);
	}
	const bool on_its_way = traversal::drives_position(p.state) && flat(p.way_from, p.way_to) > 0.05;
	now.yaw = on_its_way ? std::atan2(double(p.way_to.x) - p.way_from.x, double(p.way_to.z) - p.way_from.z) : p.yaw;
	return now;
}

Acting acting(const Figure& body, double now, const Tuning& t) {
	const double since = (now - body.since) / t.net.server_tick;
	const auto played = [&](Act act, double from, double takes) {
		return Acting{since < from ? Act::None : act, std::clamp((since - from) / takes, 0.0, 1.0), body.yaw, body.scene};
	};
	const CombatTuning& c = t.combat;
	switch (body.doing) {
	case Doing::Kills:
		// Off the edge first, and only then arms wide and down.
		if (since < 0.0) return {Act::Air, kTopOfIt * (1.0 + since * t.net.server_tick / std::max(body.lead, 1)), body.yaw};
		return played(Act::Kill, 0.0, c.kill_scene_duration);
	case Doing::Stuns: return played(Act::Stun, 0.0, c.stun_anim_duration);
	case Doing::Dies: return played(Act::Die, 0.0, c.kill_scene_duration);
	case Doing::Stunned:
		if (since >= c.stun_freeze - kGetsUp) return played(Act::Rise, c.stun_freeze - kGetsUp, kGetsUp);
		return played(Act::Fall, kHandArrives * c.stun_anim_duration, kFalls);
	case Doing::Chokes:
		// Round and round, and no two of them in step.
		return {Act::Cough, turned(since / kCoughs + body.id * 0.37), body.yaw};
	default: break;
	}
	if (body.sitting != Sitting::None && body.sitting != Sitting::Goes) return resting(body, now, t);
	if (!body.talks) return {Act::None, 0.0, body.yaw};
	// No two of them in step.
	return {Act::Talk, turned(now / t.net.server_tick / kTalks + body.id * 0.37), body.yaw};
}

bool lies(const Figure& body, double now, const Tuning& t) {
	const double since = (now - body.since) / t.net.server_tick;
	return body.doing == Doing::Stunned && since > kHandArrives * t.combat.stun_anim_duration + kFalls * 0.6 && since < t.combat.stun_freeze - kGetsUp;
}

Hands hands(const Pawn& p, const Tuning& t) {
	if (p.state != PawnState::Climb) return {};
	if (p.manoeuvre == Manoeuvre::Leap) return flying(p, t);
	if (p.manoeuvre == Manoeuvre::Climb && p.grip_before.found) {
		// Over an edge: they hold it until the last pull-up takes them on top of it.
		const double holds = double(p.way_to.y) - p.position.y > kLastPull ? 1.0 : 0.0;
		return {p.grip_before.left, p.grip_before.right, holds, holds};
	}
	if (p.manoeuvre != Manoeuvre::Hold || !p.grip.found) return {};
	const double part = part_of(p);
	const double first = std::min(part / kLeadArrives, 1.0);
	const double second = std::max((part - kTrailLeaves) / (1.0 - kTrailLeaves), 0.0);
	const double left = p.right_leads ? second : first;
	const double right = p.right_leads ? first : second;
	if (!p.grip_before.found) return {p.grip.left, p.grip.right, left, right};
	return {reaching(p.grip_before.left, p.grip.left, p.grip.out, left),
		reaching(p.grip_before.right, p.grip.right, p.grip.out, right), 1.0, 1.0};
}

}  // namespace sv::figure

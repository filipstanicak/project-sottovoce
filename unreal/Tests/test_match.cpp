// The answers of what a match remembers. The steps are tools/parity_cases_match.gd's.
#include <optional>

#include "cases.h"
#include "sv/camera_arm.h"
#include "sv/combat_state.h"
#include "sv/pursuit.h"
#include "sv/score.h"
#include "sv/spawn_rules.h"

namespace sv_test {
namespace {

void say(Answers& out, std::initializer_list<double> values) { out.insert(out.end(), values); }

Answers chase(const Case& c) {
	sv::PursuitBoard board;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		const int op = c.whole(i * 4);
		const int hunter = c.whole(i * 4 + 1);
		const int b = c.whole(i * 4 + 2);
		const int n = c.whole(i * 4 + 3);
		std::vector<int> emptied;
		if (op <= 2) board.refresh(hunter, b, n);
		else if (op == 3) board.close(hunter);
		else if (op == 4) board.escaped(hunter);
		else if (op == 5) board.note_blend_began(hunter, n > 4);
		else if (op == 6) board.note_sight_broken(hunter);
		else if (op == 7) board.note_sighting(hunter, n);
		else emptied = board.drain(board.hunters());
		const double seen = board.last_sighting(hunter);
		say(out, {double(board.count()), double(board.escapes()), double(board.prey_of(hunter)),
			double(board.hunter_of(b)), board.fraction_of(hunter, 10), double(board.watched_the_blend(hunter)),
			seen == sv::kInf ? -1.0 : seen, double(emptied.size()), emptied.empty() ? 0.0 : double(emptied.back())});
	}
	return out;
}

Answers lock(const Case& c) {
	sv::CompassLock held;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		const int contract = c.whole(i * 4);
		const bool granted = held.advance(7, contract, c.yes(i * 4 + 1), 1.0 / 30.0, c.yes(i * 4 + 2), kTuning);
		say(out, {double(granted), held.fraction_of(7), double(held.revealing(7)),
			double(held.portrait_revealed(7, contract)), double(held.reveal_cooldown_ticks(7))});
	}
	return out;
}

Answers warning(const Case& c) {
	sv::PreyWarning held;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		out.push_back(held.consider(9, c.whole(i * 4), c.yes(i * 4 + 1), c.yes(i * 4 + 2), c.whole(i * 4 + 3), kTuning));
	}
	return out;
}

Answers claims(const Case& c) {
	sv::KillContest contest;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		const int victim = c.whole(i * 4);
		const int killer = c.whole(i * 4 + 1);
		if (killer == 0) contest.release(victim);
		else if (killer == 1) contest.forget(killer);
		else out.push_back(contest.claim(victim, killer, c.whole(i * 4 + 2), c.whole(i * 4 + 3), kTuning));
		say(out, {double(contest.holder_of(victim)), double(contest.count())});
	}
	return out;
}

Answers lockouts(const Case& c) {
	sv::CombatLockouts held;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		const int op = c.whole(i * 4);
		const int a = c.whole(i * 4 + 1);
		const int b = c.whole(i * 4 + 2);
		const int until = c.whole(i * 4 + 3);
		if (op <= 1) held.stagger(a, until);
		else if (op <= 4) held.exile(a, b, until);
		else if (op == 5) held.protect(a, until);
		else if (op == 6) held.forget(a);
		say(out, {double(held.stagger_remaining(a, int(i))), double(held.exile_remaining(a, b, int(i))),
			double(held.protection_remaining(a, int(i)))});
	}
	return out;
}

Answers windows(const Case& c) {
	sv::ScoreWindows w;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		const int now = int(i);
		const int op = c.whole(i * 4);
		const int peer = c.whole(i * 4 + 1);
		const int b = c.whole(i * 4 + 2);
		if (op <= 1) w.sample_tier(peer, sv::suspicion::Tier(b > 2 ? 2 : b));
		else if (op <= 4) w.sample_speed(peer, c.num(i * 4 + 3), 5);
		else if (op <= 8) w.sample_focus(peer, b > 1, 2);
		else if (op == 9) w.begin_hunt(peer, now);
		else if (op == 10) w.note_lock(peer, now);
		else if (op == 11) w.note_killed_by(peer, b);
		else if (op == 12) w.report_death(peer);
		else w.forget(peer);
		say(out, {double(w.anonymous_ticks(peer)), w.peak_speed(peer), double(w.focus_ticks(peer)),
			double(w.hunt_ticks(peer, now)), double(w.avenges(peer, b))});
	}
	return out;
}

Answers bonuses(const Case& c) {
	sv::KillFacts f;
	f.tick = c.whole(0);
	f.killer = 1;
	f.victim = 2;
	f.tier = sv::suspicion::Tier(c.whole(1));
	f.focus_ticks = c.whole(2);
	f.height = c.num(3);
	f.hunt_ticks = c.whole(4);
	f.patient = c.yes(5);
	f.masked = c.yes(6);
	f.blended = c.yes(7);
	f.vendetta = c.yes(8);
	f.poisoned = c.yes(9);
	Answers out;
	for (const sv::ScoreAward& award : sv::score::for_kill(f, kTuning)) {
		say(out, {double(award.kind), double(sv::ScoreEvent(award, kTuning.match).points)});
	}
	for (const sv::ScoreAward& award : sv::score::for_escape(f.tick, 1, 2, f.patient, kTuning.scoring)) {
		say(out, {double(award.kind), award.points});
	}
	return out;
}

Answers spawn(const Case& c) {
	std::optional<sv::Vec3> killer;
	if (!c.yes(1)) killer = c.on_ground(2);
	std::vector<sv::Vec3> points;
	std::vector<sv::Vec3> others;
	for (std::size_t i = 0; i < 8; ++i) points.push_back(c.on_ground(5 + i * 2));
	for (std::size_t i = 0; i < std::size_t(c.whole(4)); ++i) others.push_back(c.on_ground(21 + i * 2));
	sv::Rng rng(std::uint64_t(c.whole(0)));
	Answers out{double(sv::spawn::choose(points, killer, others, kTuning.contract, &rng))};
	for (const int index : sv::spawn::candidates(points, killer, others, kTuning.contract)) out.push_back(index);
	return out;
}

Answers camera(const Case& c) {
	const sv::CameraTuning& t = kTuning.camera;
	const double yaw = c.num(3);
	const double pitch = sv::camera_arm::view_pitch(c.num(4), 1.0, t);
	const double wanted = sv::camera_arm::occluded_distance(t.arm_length, c.num(5) < 0.0 ? sv::kInf : c.num(5), t);
	const double stepped = sv::camera_arm::step_distance(std::abs(c.num(4)), wanted, 1.0 / 60.0, t);
	const sv::Vec3 at = sv::camera_arm::position_at(c.point(0), yaw, pitch, stepped, t);
	const sv::Vec3 side = sv::camera_arm::right(yaw);
	return {pitch, wanted, stepped, at.x, at.y, at.z, side.x, side.z};
}

Answers log(const Case& c) {
	sv::score::Log events;
	for (std::size_t i = 0; i < c.asked.size(); i += 5) {
		const sv::ScoreAward award{c.whole(i), sv::ScoreKind(c.whole(i + 1)), c.whole(i + 2), 9, c.num(i + 3)};
		events.emplace_back(award, kTuning.match, c.whole(i + 4));
	}
	Answers out{double(sv::score::sole_leader(sv::score::totals(events)))};
	for (const auto& row : sv::score::standings(events, {1, 2, 3, 4, 5})) {
		say(out, {double(row.slot), double(row.points), double(row.place)});
	}
	const auto best = sv::score::best_kill(events);
	say(out, {double(best.actor), double(best.points),
		double(sv::score::count_of(events, 1, sv::ScoreKind::Death))});
	for (const int points : sv::score::breakdown(events, 1)) out.push_back(points);
	return out;
}

}  // namespace

Answers answer_match(const std::string& what, const Case& c) {
	if (what == "chase") return chase(c);
	if (what == "lock") return lock(c);
	if (what == "warning") return warning(c);
	if (what == "claims") return claims(c);
	if (what == "lockouts") return lockouts(c);
	if (what == "windows") return windows(c);
	if (what == "bonuses") return bonuses(c);
	if (what == "spawn") return spawn(c);
	if (what == "camera") return camera(c);
	if (what == "log") return log(c);
	if (what == "rewind") {
		return {sv::rewind::milliseconds_for(c.num(0), kTuning.net), double(sv::rewind::ticks_for(c.num(0), kTuning.net)),
			double(sv::rewind::tick_for(c.whole(1), c.num(0), kTuning.net))};
	}
	return {};
}

}  // namespace sv_test

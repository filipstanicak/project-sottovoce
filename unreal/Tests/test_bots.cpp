// What the stand-ins owe whoever plays against them (ADR-0035): they can be fooled, they are found
// out themselves, and it is patience that beats them.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <map>

#include "cases.h"
#include "sv/round.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

using sv::Doing;
using sv::Happened;
using sv::Round;
using sv::Vec3;

constexpr double kStep = 1.0 / 30.0;

bool check(bool good, const char* says) {
	if (!good) std::printf("bots: %s\n", says);
	return good;
}

const sv::Streets& streets() {
	static const sv::Streets all = [] {
		sv::Streets s(sv::vetraio::kSolid, 120);
		s.open_from(sv::vetraio::kSpawns[0]);
		return s;
	}();
	return all;
}

Round match(std::uint64_t seed) {
	Round round(streets(), sv::vetraio::kSolid, {std::begin(sv::vetraio::kSpawns), std::end(sv::vetraio::kSpawns)}, kTuning, seed, 0, 6, 60);
	round.furnish({std::begin(sv::vetraio::kBenches), std::end(sv::vetraio::kBenches)});
	return round;
}

/// A player with one idea, on legs that are as fast as anybody's.
class Simple {
public:
	explicit Simple(const Round& round) { me_.at = net_ = round.player(sv::kYou).body.at; }

	sv::Local hides(const Round& round) {
		float least = sv::kInf;
		Vec3 to = me_.at;
		for (const sv::Net& net : round.nets()) {
			const float far = net.at.distance_to(net_);
			if (far < least) least = far, to = net.at;
		}
		net_ = to;
		const float far = me_.at.distance_to(to);
		return walk(round, far < 1.2f ? me_.at : to, far > 3.0f ? kTuning.movement.stroll : kTuning.movement.blend_walk);
	}
	sv::Local roams(const Round& round, sv::Rng& rng, double pace) {
		if (feet_.there()) goal_ = streets().somewhere(rng);
		return walk(round, goal_, pace);
	}
	/// Straight at somebody it has no business with.
	sv::Local comes_at(const Round& round, int whom, double pace) {
		const Vec3 there = round.player(whom).body.at;
		return walk(round, there.distance_to(me_.at) < 1.5f ? me_.at : there, pace);
	}
	/// After its contract, whom it always knows to find: only the pace is on trial.
	sv::Local hunts(const Round& round, double pace) {
		const int prey = round.player(sv::kYou).contract;
		if (prey == sv::kNobody) return walk(round, me_.at, 0.0);
		const Vec3 there = round.player(prey).body.at;
		const float far = there.distance_to(me_.at);
		sv::Local you = walk(round, far < 1.3f ? me_.at : there, pace);
		you.kill = far < 1.9f;
		if (you.kill) you.look = you.yaw = std::atan2(double(there.x - me_.at.x), double(there.z - me_.at.z));
		return you;
	}

private:
	sv::Local walk(const Round& round, Vec3 to, double pace) {
		const sv::Figure& body = round.player(sv::kYou).body;
		const bool moves = body.doing == Doing::Moves;
		if (!moves || !moved_) me_.at = net_ = body.at, me_.pace = 0.0, feet_.stop();
		moved_ = moves;
		if (moves && (round.age() % 15 == 0 || feet_.there())) feet_.go(streets().way(me_.at, to));
		if (moves && me_.at.distance_to(to) > 0.1f) feet_.step(me_, pace, kStep, kTuning.movement);
		sv::Local you;
		you.at = me_.at;
		you.yaw = you.look = me_.yaw;
		you.speed = me_.pace;
		you.hands_on = true;
		you.state = me_.pace > 3.3 ? sv::PawnState::Run : sv::PawnState::Stroll;
		return you;
	}

	sv::Figure me_;
	sv::Feet feet_;
	Vec3 net_;
	Vec3 goal_;
	bool moved_ = true;
};

int count(const Round& round, Happened what, int who, int whom) {
	int n = 0;
	for (const sv::Event& e : round.events()) n += e.what == what && (who == 0 || e.who == who) && (whom == 0 || e.whom == whom) ? 1 : 0;
	return n;
}

/// `seen` and `sure`: moments in which the hunter's Compass glowed, and in which they had picked one out.
struct Tally { int seen = 0; int sure = 0; int deaths = 0; int wrong = 0; int points = 0; int stunned = 0; int escapes = 0; };

template <typename Plays>
Tally one_match(int seed, Plays plays) {
	Tally all;
	Round round = match(std::uint64_t(seed) + 200);
	Simple me(round);
	sv::Rng rng{std::uint64_t(seed)};
	while (round.phase() != sv::Phase::Results) {
		round.tick(plays(me, round, rng));
		for (const sv::Player& p : round.players()) {
			if (p.contract != sv::kYou || !p.sees_contract) continue;
			const auto like = p.mind.resembles.find(sv::kYou);
			++all.seen;
			all.sure += like != p.mind.resembles.end() && like->second >= 1.0 ? 1 : 0;
		}
	}
	all.deaths = count(round, Happened::Killed, 0, sv::kYou);
	all.wrong = count(round, Happened::KilledCivilian, 0, 0);
	all.escapes = count(round, Happened::Escaped, 0, 0);
	all.stunned = count(round, Happened::Stunned, 0, sv::kYou);
	all.points = sv::score::totals(round.log())[sv::kYou];
	return all;
}

/// Side by side: no match knows of another.
template <typename Plays>
Tally played(int matches, Plays plays) {
	std::vector<std::future<Tally>> at_once;
	for (int seed = 1; seed <= matches; ++seed) at_once.push_back(std::async(std::launch::async, [=] { return one_match(seed, plays); }));
	Tally all;
	for (std::future<Tally>& each : at_once) {
		const Tally one = each.get();
		all.seen += one.seen;
		all.sure += one.sure;
		all.deaths += one.deaths;
		all.wrong += one.wrong;
		all.points += one.points;
		all.stunned += one.stunned;
		all.escapes += one.escapes;
	}
	return all;
}

/// LAW 4. Whoever hides among others is found less often than whoever runs about, and is harder to
/// make out than whoever walks alone, though the Compass glows for both.
bool hiding_beats_running() {
	// Six were too few: where one kill happens moves every step after it, and the same rules gave 25 to 36 and 13 to 30.
	constexpr int kMatches = 12;
	const Tally hides = played(kMatches, [](Simple& me, const Round& round, sv::Rng&) { return me.hides(round); });
	const Tally alone = played(4, [](Simple& me, const Round& round, sv::Rng& rng) { return me.roams(round, rng, kTuning.movement.blend_walk); });
	const Tally runs = played(kMatches, [](Simple& me, const Round& round, sv::Rng& rng) { return me.roams(round, rng, kTuning.movement.run); });
	const double hidden = hides.sure * 100.0 / std::max(hides.seen, 1);
	const double open = alone.sure * 100.0 / std::max(alone.seen, 1);
	std::printf("bots: hidden one dies %d times, running %d times; made out in %.0f of 100 moments, alone in %.0f\n", hides.deaths, runs.deaths, hidden, open);
	bool good = check(hides.deaths * 3 < runs.deaths * 2, "hiding does not help against them");
	good &= check(hidden * 1.5 < open, "a crowd hides nobody from them");
	good &= check(hides.deaths > 0, "whoever hides is never found");
	good &= check(hides.wrong + alone.wrong + runs.wrong > 0, "they never take the wrong one");
	return good & check(hides.escapes + runs.escapes > 12, "nobody ever escapes");
}

/// LAW 1. The same hunter, who knows the way, at a walk and at a run.
bool walking_up_beats_running_up() {
	const Tally walks = played(6, [](Simple& me, const Round& round, sv::Rng&) { return me.hunts(round, 1.7); });
	const Tally runs = played(6, [](Simple& me, const Round& round, sv::Rng&) { return me.hunts(round, kTuning.movement.run); });
	std::printf("bots: walking hunter %d points, running %d; stunned %d and %d times\n", walks.points, runs.points, walks.stunned, runs.stunned);
	return check(walks.points * 4 > runs.points * 5, "a hunter who runs earns nearly as much");
}

/// How often somebody flees, in a hundred moments with a stranger near who comes at them so fast.
double startled_by(double pace) {
	int near = 0;
	int flees = 0;
	for (std::uint64_t seed = 1; seed <= 4; ++seed) {
		Round round = match(seed + 60);
		Simple me(round);
		for (int i = 0; i < 6000; ++i) {
			const int whom = round.player(sv::kYou).contract == 3 ? 4 : 3;
			round.tick(me.comes_at(round, whom, pace));
			const sv::Player& they = round.player(whom);
			if (they.body.doing != Doing::Moves || they.body.at.distance_to(round.player(sv::kYou).body.at) > 8.0f) continue;
			++near;
			flees += they.mind.flees_until > round.now() ? 1 : 0;
		}
	}
	return near == 0 ? 0.0 : flees * 100.0 / near;
}

/// Nobody of the street runs at anybody: they need no warning to run from whoever does.
bool a_runner_startles_them() {
	const double runs = startled_by(kTuning.movement.run);
	const double walks = startled_by(kTuning.movement.blend_walk);
	std::printf("bots: a runner makes them flee in %.0f of 100 moments, a walker in %.0f\n", runs, walks);
	return check(runs > walks * 2.0 && runs > 25.0, "nobody minds a stranger who runs at them");
}

/// Whoever sits, or has just got up, stands where the streets have no room to walk.
bool beside_a_bench(const Round& round, Vec3 at) {
	const std::vector<sv::Seat>& seats = round.benches().seats();
	return std::any_of(seats.begin(), seats.end(), [&](const sv::Seat& one) { return one.at.distance_to(at) < 1.3f; });
}

/// They stay in the streets, as do the people, and nobody is anybody's twin.
bool they_keep_to_the_streets() {
	bool good = true;
	bool street = true;
	int hidden = 0;
	int walked = 0;
	int low = 0;
	int lies = 0;
	for (std::uint64_t seed = 31; seed <= 34; ++seed) {
		Round round = match(seed);
		round.plays_itself = true;
		for (int i = 0; i < 6000; ++i) {
			round.tick({});
			for (const sv::Figure& one : round.people()) street &= streets().open(one.at) || one.at.y > 0.5f || beside_a_bench(round, one.at);
			for (const sv::Player& p : round.players()) {
				if (p.body.doing != Doing::Moves || round.now() == 0) continue;
				good &= streets().open(p.body.at) || p.body.at.y > 0.5f || beside_a_bench(round, p.body.at);
				++walked;
				hidden += p.heat.blending ? 1 : 0;
				if (round.now() < p.mind.flees_until || round.now() >= p.mind.hides_until) continue;
				++low;
				lies += p.heat.blending || p.mind.joins || p.mind.guest.any() ? 1 : 0;
			}
		}
	}
	std::printf("bots: hidden %.0f %% of the time, after a flight among others or on the way there %.0f %%\n", hidden * 100.0 / walked, lies * 100.0 / std::max(low, 1));
	good = check(good, "one of them stands in a wall");
	good &= check(street, "one of the street stands in a wall");
	good &= check(lies * 2 > low, "they do not go to ground after a flight");
	good &= check(hidden * 10 > walked, "they hardly ever hide");
	const Round round = match(31);
	bool alike = false;
	for (const sv::Player& a : round.players()) {
		for (const sv::Player& b : round.players()) {
			const sv::Character& x = a.mind.is;
			const sv::Character& y = b.mind.is;
			alike |= a.body.id != b.body.id && std::abs(x.nerve - y.nerve) + std::abs(x.patience - y.patience) + std::abs(x.eye - y.eye) < 0.02;
		}
	}
	return good & check(!alike, "two of them have one character");
}

/// Whoever is startled by a stranger does not learn from it who hunts them: what they run from is
/// where the one they fear was seen, and nobody else.
bool they_fear_whom_they_saw() {
	bool good = true;
	int fled = 0;
	for (std::uint64_t seed = 41; seed <= 43; ++seed) {
		Round round = match(seed);
		round.plays_itself = true;
		std::map<int, Vec3> before;
		for (int i = 0; i < 6000; ++i) {
			round.tick({});
			for (const sv::Player& p : round.players()) {
				const Vec3 was = before[p.body.id];
				before[p.body.id] = p.mind.danger;
				if (p.mind.danger.distance_to(was) < 0.01f || p.mind.feared == sv::kNobody || p.mind.flees_until <= round.now()) continue;
				float off = sv::kInf;
				for (const sv::Player& o : round.players()) if (o.body.id == p.mind.feared) off = o.body.at.distance_to(p.mind.danger);
				for (const sv::Figure& o : round.people()) if (o.id == p.mind.feared) off = o.at.distance_to(p.mind.danger);
				++fled;
				good &= off < 0.6f;
			}
		}
	}
	return check(good, "they run from somebody they were never told of") & check(fled > 50, "hardly anybody ever fled");
}

float nearest(const std::vector<Vec3>& way, Vec3 from, Vec3 to) {
	float least = sv::kInf;
	for (const Vec3& corner : way) {
		for (int i = 0; i <= 20; ++i) least = std::min(least, (from + (corner - from) * (i / 20.0f)).distance_to(to));
		from = corner;
	}
	return least;
}

/// A way that shuns somebody keeps further from them, and still leads there.
bool a_way_leads_round_somebody() {
	sv::Rng rng(9);
	int further = 0;
	int tried = 0;
	bool good = true;
	for (int i = 0; i < 300; ++i) {
		const Vec3 from = streets().somewhere(rng);
		const Vec3 to = streets().somewhere(rng);
		const std::vector<Vec3> straight = streets().way(from, to);
		if (from.distance_to(to) < 40.0f || straight.empty()) continue;
		const Vec3 middle = straight[straight.size() / 2];
		if (middle.distance_to(from) < 15.0f || middle.distance_to(to) < 15.0f) continue;
		const sv::Shun shun{middle, 12.0f};
		const std::vector<Vec3> round = streets().way(from, to, &shun);
		++tried;
		further += nearest(round, from, middle) > nearest(straight, from, middle) + 2.0f ? 1 : 0;
		good &= check(!round.empty() && round.back().distance_to(to) < 0.01f, "a way round somebody leads nowhere");
	}
	return good & check(tried >= 80 && further * 5 > tried * 4, "a way leads straight past whom it shuns");
}

}  // namespace

bool stand_ins_play_fair() {
	bool good = a_way_leads_round_somebody();
	good &= a_runner_startles_them();
	good &= they_keep_to_the_streets();
	good &= they_fear_whom_they_saw();
	good &= hiding_beats_running();
	return good & walking_up_beats_running_up();
}

}  // namespace sv_test

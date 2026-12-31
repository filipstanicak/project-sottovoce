#include "sv/crowd.h"

#include <algorithm>
#include <cmath>

#include "sv/maths.h"
#include "sv/ticks.h"

namespace sv {
namespace {

/// How a company stands and walks. It is what the street looks like, and no rule.
constexpr int kTogether = 4;
/// Metres. A company strung out further than this leaves offers nothing worth drawing.
constexpr double kSmallestNet = 0.3;
constexpr double kStandsLeast = 10.0;
constexpr double kStandsMost = 26.0;
constexpr double kFlees = 3.5;
constexpr float kAbreast = 0.48f;
constexpr float kBehind = 1.05f;
constexpr double kNearEnough = 0.05;
/// Metres a second for every metre a walker is behind its place.
constexpr double kCatchesUp = 1.6;
/// A company comes to rest over this last stretch, instead of stopping dead.
constexpr float kArrived = 0.6f;
/// Metres before a bench that whoever leads a company to it comes to.
constexpr float kBeforeABench = 1.2f;
constexpr int kSitsLonger = 3;

/// Metres behind, with a corner in between, and ticks between two looks for a way.
constexpr double kLosesThem = 1.2;
constexpr int kLooksAgain = 30;

/// Metres outside a circle that is no longer among them.
constexpr float kStandsOutside = 0.35f;

constexpr double kHasTheWord = 5.0;
constexpr double kLies = 14.0;
constexpr float kOutOfSight = 26.0f;
constexpr double kStepsUp = 0.30;

/// Two and two behind the one who leads.
Vec3 walking_place(const Figure& lead, int index) {
	const float right = index % 2 == 0 ? -kAbreast : kAbreast;
	const float back = -kBehind * float(index / 2);
	const float s = float(std::sin(lead.yaw));
	const float c = float(std::cos(lead.yaw));
	return {right * c + back * s, 0.0f, -right * s + back * c};
}

}  // namespace

double turn_to(double from, double to, double most) {
	return std::remainder(from + std::clamp(std::remainder(to - from, kTau), -most, most), kTau);
}

void step_up(Figure& body, int since, const Tuning& t) {
	const int whole = net_ticks(kStepsUp, t);
	since += body.doing == Doing::Kills || body.doing == Doing::Dies ? body.lead : 0;
	if (since < 0 || since >= whole) return;
	const double part = 1.0 / double(whole - since);
	body.at = body.at + (body.steps_to - body.at) * float(part);
	body.yaw = std::remainder(body.yaw + std::remainder(body.turns_to - body.yaw, kTau) * part, kTau);
}

void carry(Figure& body, Vec3 to, double pace, double dt, const MovementTuning& m) {
	const Vec3 way = {to.x - body.at.x, 0.0f, to.z - body.at.z};
	const double far = way.length();
	const double wants = far < kNearEnough ? 0.0 : std::min(pace, far / dt);
	const double change = (wants > body.pace ? m.accel : m.decel) * 0.35 * dt;
	body.pace += std::clamp(wants - body.pace, -change, change);
	if (far < kNearEnough || body.pace <= 0.0) return;
	body.at = body.at + way * float(std::min(body.pace * dt, far) / far);
	body.yaw = turn_to(body.yaw, std::atan2(double(way.x), double(way.z)), deg_to_rad(m.turn_rate_ground) * 0.6 * dt);
}

void Feet::step(Figure& body, double pace, double dt, const MovementTuning& m) {
	while (!there()) {
		const Vec3 to = way_[next_];
		const bool last = next_ + 1 == way_.size();
		const Vec3 left = {to.x - body.at.x, 0.0f, to.z - body.at.z};
		if (left.length() > (last ? float(kNearEnough) : kArrived)) {
			carry(body, to, pace, dt, m);
			return;
		}
		++next_;
	}
	carry(body, body.at, 0.0, dt, m);
}

Crowd::Crowd(const Streets& streets, Rng& rng, const Tuning& tuning, int people)
	: streets_(streets), rng_(rng), tuning_(tuning) {
	const int clones = tuning.crowd.clones_per_persona_min * kPersonas;
	for (int i = 0; i < people; ++i) {
		Figure one;
		one.id = kFirstCivilian + i;
		// The clones first, then the trades. They are mixed below.
		one.face = i < clones ? i % kPersonas : kPersonas + (i - clones) % (kFaces - kPersonas);
		people_.push_back(one);
	}
	std::vector<int> left(people_.size());
	for (std::size_t i = 0; i < left.size(); ++i) left[i] = int(i);
	for (std::size_t i = left.size(); i > 1; --i) std::swap(left[i - 1], left[std::size_t(rng_.range(0, int(i) - 1))]);
	while (!left.empty()) {
		Company company;
		// Two of three walk in company, the rest alone.
		const int size = companies_.size() % 3 == 2 ? 1 : std::min(kTogether, int(left.size()));
		company.members.assign(left.end() - size, left.end());
		left.resize(left.size() - std::size_t(size));
		company.lead.at = streets_.somewhere(rng_);
		company.stands_until = rng_.range(0, net_ticks(kStandsMost, tuning_));
		companies_.push_back(company);
		for (int i = 0; i < size; ++i) people_[std::size_t(company.members[std::size_t(i)])].at = place_of(companies_.back(), i);
	}
}

Figure* Crowd::find(int id) {
	const int at = id - kFirstCivilian;
	return at < 0 || at >= int(people_.size()) ? nullptr : &people_[std::size_t(at)];
}

void Crowd::walk_on(Company& company, int tick) {
	company.bench = -1;
	company.bench = chooses_a_bench(company.lead.at);
	const Vec3 to = company.bench >= 0 ? benches_.before(company.bench, kBeforeABench) : streets_.somewhere(rng_);
	company.feet.go(streets_.way(company.lead.at, to));
	company.stands_until = 0;
	for (const int member : company.members) benches_.rise(people_[std::size_t(member)], tick);
}

/// Walking they go two and two, standing they face each other round a middle.
Vec3 Crowd::place_of(const Company& company, int index) const {
	if (company.members.size() == 1) return company.lead.at;
	if (company.stands_until > 0 && company.bench >= 0) return place_before(company, index);
	Vec3 place;
	if (company.stands_until > 0) {
		const double turn = company.lead.yaw + kTau * (index + 0.5) / double(company.members.size());
		place = Vec3{float(std::sin(turn)), 0.0f, float(std::cos(turn))} * float(tuning_.crowd.circle_radius);
	} else {
		place = walking_place(company.lead, index);
	}
	// Where it is narrow they draw in, and no further than they must: a place that leaps is lost.
	float out = 1.0f;
	while (out > 0.3f && !streets_.open(company.lead.at + place * out)) out -= 0.1f;
	return company.lead.at + place * out;
}

/// Everybody to their own place, along walls and not through them; whoever has lost sight of it
/// finds a way of their own.
void Crowd::keep_up(Figure& one, Vec3 place, double led, double pace, int tick, double dt) {
	const MovementTuning& m = tuning_.movement;
	const Vec3 before = one.at;
	const double behind = (place - one.at).length();
	const double wants = behind < 0.12 && led < 0.1 ? 0.0 : std::min(led + behind * kCatchesUp, pace * 1.5);
	const auto mine = detours_.find(one.id);
	const bool on_the_way = mine != detours_.end() && !mine->second.there();
	if ((behind > kLosesThem || on_the_way) && !streets_.straight(one.at, place)) {
		Feet& own = detours_[one.id];
		if (own.there() || (tick + one.id) % kLooksAgain == 0) own.go(streets_.way(one.at, place));
		own.step(one, wants, dt, m);
	} else {
		detours_.erase(one.id);
		carry(one, place, wants, dt, m);
	}
	one.at = streets_.step(before, one.at);
	if (one.at.distance_to(before) >= float(one.pace * dt * 0.2)) return;
	// Up against a wall: legs that walk on the spot are worse than a gap in a circle, and whoever is
	// led on goes round it.
	if (led < 0.1) one.pace = 0.0;
	else if (!on_the_way) detours_[one.id].go(streets_.way(one.at, place));
}

void Crowd::step(Company& company, int tick, double dt) {
	const MovementTuning& m = tuning_.movement;
	const bool flees = tick < company.flees_until;
	const double pace = flees ? tuning_.crowd.npc_speed_flee : tuning_.crowd.npc_speed_stroll;
	if (company.stands_until > 0 && tick >= company.stands_until) walk_on(company, tick);
	if (company.stands_until == 0) {
		company.feet.step(company.lead, pace, dt, m);
		if (company.feet.there()) {
			company.stands_until = tick + rng_.range(net_ticks(kStandsLeast, tuning_), net_ticks(kStandsMost, tuning_)) * (company.bench >= 0 ? kSitsLonger : 1);
		}
	}
	const bool rests = company.bench >= 0 && company.stands_until > 0;
	if (rests) sit_down(company, tick);
	const Vec3 middle = rests ? benches_.before(company.bench, 0.0f) : company.lead.at;
	for (std::size_t i = 0; i < company.members.size(); ++i) {
		Figure& one = people_[std::size_t(company.members[i])];
		const bool together = company.stands_until > 0 && company.members.size() > 1;
		one.talks = together && one.pace < 0.1 && one.sitting == Sitting::None && std::size_t(tick / net_ticks(kHasTheWord, tuning_)) % company.members.size() == i;
		if (one.doing != Doing::Moves && one.doing != Doing::Dies) benches_.leave(one);
		if (one.doing != Doing::Moves || sits(one, tick, dt)) continue;
		const Vec3 place = place_of(company, int(i));
		keep_up(one, place, company.lead.pace, pace, tick, dt);
		if (together && one.pace < 0.1) {
			const Vec3 in = middle - one.at;
			one.yaw = turn_to(one.yaw, std::atan2(double(in.x), double(in.z)), 2.5 * dt);
		}
	}
}

void Crowd::step(int tick, double dt) {
	for (Company& company : companies_) step(company, tick, dt);
}

/// A promise kept at every point of it: whoever is `radius` from the middle is no further than the
/// pocket's own reach from each of the people it takes.
std::vector<Net> Crowd::nets() const {
	const std::size_t needed = std::size_t(std::max(tuning_.suspicion.blend_pocket_min_npc, 1));
	std::vector<Net> all;
	for (const Company& company : companies_) {
		std::vector<Vec3> there;
		for (const int member : company.members) {
			const Figure& one = people_[std::size_t(member)];
			if (one.doing == Doing::Moves) there.push_back(one.at);
		}
		if (there.size() < needed) continue;
		Vec3 middle;
		for (const Vec3& at : there) middle = middle + at * (1.0f / float(there.size()));
		std::vector<double> away;
		for (const Vec3& at : there) away.push_back(middle.distance_to(at));
		std::sort(away.begin(), away.end());
		const double radius = tuning_.suspicion.blend_pocket_radius - away[needed - 1];
		if (radius >= kSmallestNet) all.push_back({middle, radius});
	}
	return all;
}

Guest Crowd::welcome(Vec3 at, int tick) const {
	Guest best;
	float nearest = float(tuning_.suspicion.blend_pocket_radius);
	for (std::size_t i = 0; i < companies_.size(); ++i) {
		const Company& company = companies_[i];
		int around = 0;
		float near = nearest;
		for (const int member : company.members) {
			const Figure& one = people_[std::size_t(member)];
			const float far = one.at.distance_to(at);
			if (one.doing != Doing::Moves || far > float(tuning_.suspicion.blend_pocket_radius)) continue;
			++around;
			near = std::min(near, far);
		}
		if (around < tuning_.suspicion.blend_pocket_min_npc || near >= nearest || tick < company.flees_until) continue;
		nearest = near;
		const int first = int(company.members.size());
		const auto away = [&](int index) { return (company.lead.at + walking_place(company.lead, index)).distance_to(at); };
		best = {int(i), away(first) <= away(first + 1) ? first : first + 1};
	}
	return best;
}

bool Crowd::keeps(const Guest& guest, int tick) const {
	return guest.any() && tick >= companies_[std::size_t(guest.company)].flees_until;
}

std::optional<Slot> Crowd::slot_of(const Guest& guest) const {
	if (!guest.any()) return std::nullopt;
	const Company& company = companies_[std::size_t(guest.company)];
	if (company.stands_until > 0) return std::nullopt;
	const Vec3 way = {float(std::sin(company.lead.yaw)), 0.0f, float(std::cos(company.lead.yaw))};
	return Slot{place_of(company, guest.index), way * float(company.lead.pace)};
}

std::optional<Slot> Crowd::slot_of(const Guest& guest, Vec3 from) const {
	std::optional<Slot> slot = slot_of(guest);
	// Before a bench there is no circle: whoever stands among them stands well.
	if (guest.any() && !slot && companies_[std::size_t(guest.company)].bench < 0) {
		// They have stopped and turned to each other. Whoever is left outside their circle steps up to it.
		const Company& company = companies_[std::size_t(guest.company)];
		const Vec3 middle = company.lead.at;
		const Vec3 out = {from.x - middle.x, 0.0f, from.z - middle.z};
		const float ring = float(tuning_.crowd.circle_radius);
		if (out.length() > ring + kStandsOutside) {
			// Into the nearest gap between two of them.
			const double apart = kTau / double(company.members.size());
			const double turn = company.lead.yaw + std::round((std::atan2(double(out.x), double(out.z)) - company.lead.yaw) / apart) * apart;
			slot = Slot{middle + Vec3{float(std::sin(turn)), 0.0f, float(std::cos(turn))} * ring, {}};
		}
	}
	if (!slot || streets_.straight(from, slot->at)) return slot;
	const std::vector<Vec3> corners = streets_.way(from, slot->at);
	if (corners.empty()) return slot;
	const Vec3 way = {corners[0].x - from.x, 0.0f, corners[0].z - from.z};
	return Slot{corners[0], way.normalized() * std::max(slot->velocity.length(), 0.5f)};
}

void Crowd::bury(int tick, const std::vector<Vec3>& eyes) {
	for (Company& company : companies_) {
		for (std::size_t i = 0; i < company.members.size(); ++i) {
			Figure& one = people_[std::size_t(company.members[i])];
			if (one.doing != Doing::Dies || tick - one.since < net_ticks(kLies, tuning_)) continue;
			const Vec3 place = place_of(company, int(i));
			const auto seen = [&](Vec3 eye) { return eye.distance_to(place) < kOutOfSight || eye.distance_to(one.at) < kOutOfSight; };
			if (std::any_of(eyes.begin(), eyes.end(), seen)) continue;
			benches_.leave(one);
			one.at = place;
			one.doing = Doing::Moves;
			one.pace = 0.0;
		}
	}
}

void Crowd::startle(Vec3 at, int tick, double metres) {
	for (Company& company : companies_) {
		const float far = company.lead.at.distance_to(at);
		if (far > float(metres)) continue;
		// Of a few places the one furthest from it.
		Vec3 best = company.lead.at;
		for (int i = 0; i < 6; ++i) {
			const Vec3 there = streets_.somewhere(rng_);
			if (there.distance_to(at) > best.distance_to(at) && there.distance_to(company.lead.at) < 45.0f) best = there;
		}
		company.feet.go(streets_.way(company.lead.at, best));
		company.stands_until = 0;
		company.bench = -1;
		for (const int member : company.members) benches_.rise(people_[std::size_t(member)], tick);
		company.flees_until = tick + net_ticks(kFlees, tuning_);
	}
}

}  // namespace sv

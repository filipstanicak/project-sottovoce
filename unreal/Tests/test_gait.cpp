// The answers of a pawn's feet. The steps are tools/parity_cases_gait.gd's.
#include "cases.h"
#include "sv/gait.h"

namespace sv_test {
namespace {

Answers walk(const Case& c) {
	sv::Pawn pawn;
	Answers out;
	for (std::size_t i = 0; i < c.steps(); ++i) {
		const sv::Command command{c.num(i * 4), c.num(i * 4 + 1), c.num(i * 4 + 2), 0.0, c.whole(i * 4 + 3)};
		pawn.grounded = i < c.steps() * 2 / 3;
		pawn.velocity.y = 0.0f;
		sv::gait::step(pawn, command, 1.0 / 60.0, kTuning);
		out.insert(out.end(), {double(pawn.state), pawn.velocity.x, pawn.velocity.y, pawn.velocity.z,
			sv::gait::facing(pawn, command),
			sv::gait::wanted_fov(pawn.state, command.has(sv::buttons::kScan), false, kTuning.camera)});
	}
	return out;
}

Answers gate(const Case& c) {
	sv::SpeedGate held;
	Answers out;
	for (std::size_t i = 0; i < c.asked.size(); ++i) out.push_back(double(held.update(c.yes(i), kTuning)));
	return out;
}

}  // namespace

Answers answer_gait(const std::string& what, const Case& c) {
	if (what == "walk") return walk(c);
	if (what == "gate") return gate(c);
	if (what != "wire") return {};
	const sv::Command sent = sv::quantised({c.num(0), c.num(1), c.num(2), c.num(3), 0});
	return {sent.right, sent.ahead, sent.look_yaw, sent.look_pitch};
}

}  // namespace sv_test

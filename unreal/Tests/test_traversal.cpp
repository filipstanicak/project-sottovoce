// The answers of getting over, up and down. The places are tools/parity_cases_traversal.gd's, and
// the walls are the ones the game stands on.
#include "cases.h"
#include "sv/gait.h"
#include "sv/traversal.h"
#include "sv/vetraio.gen.h"

namespace sv_test {
namespace {

constexpr int kLongest = 260;

/// The district, and beside it the yard of blocks the first lines describe.
std::vector<sv::Box>& world() {
	static std::vector<sv::Box> boxes(std::begin(sv::vetraio::kSolid), std::end(sv::vetraio::kSolid));
	return boxes;
}

double written(double value) { return value == sv::kInf ? -999.0 : value; }

sv::Pawn asked_for(const Case& c) {
	sv::Pawn pawn;
	pawn.position = c.point(0);
	pawn.yaw = c.num(3);
	pawn.grounded = c.yes(4);
	pawn.state = sv::PawnState(c.whole(5));
	pawn.velocity = {float(c.num(6)), 0.0f, float(c.num(7))};
	return pawn;
}

Answers feel(const Case& c) {
	sv::Pawn pawn = asked_for(c);
	pawn.probe = sv::traversal::look(pawn, world(), kTuning.movement);
	sv::traversal::tick(pawn, {}, kTuning);
	const sv::Probe& p = pawn.probe;
	return {double(sv::traversal::classify(pawn, kTuning.movement)), double(p.chest_hit), double(p.waist_hit),
		double(p.foot_clear), double(p.climbable), double(p.clear_beyond), double(p.ground_ahead), double(p.ledge_found),
		p.distance, written(p.obstacle_top), written(p.surface_height), written(p.beyond_distance), written(p.beyond_drop),
		written(p.gap_distance), written(p.drop_height), p.gap_yaw_offset, p.ledge_lateral, written(p.ledge_height)};
}

Answers way(const Case& c) {
	sv::Pawn pawn = asked_for(c);
	Answers out;
	for (int i = 0; i < kLongest; ++i) {
		sv::Command command;
		command.look_yaw = pawn.yaw;
		command.ahead = i == c.whole(8) ? -1.0 : 0.0;
		command.buttons = i == c.whole(9) || i == c.whole(10) ? sv::buttons::kTraverse : 0;
		pawn.probe = sv::traversal::look(pawn, world(), kTuning.movement);
		sv::gait::step(pawn, command, 1.0 / 60.0, kTuning);
		if (!pawn.grounded && !sv::traversal::drives_position(pawn.state)) {
			pawn.velocity.y = float(pawn.velocity.y - sv::kGravity / 60.0);
			pawn.position = pawn.position + pawn.velocity * float(1.0 / 60.0);
		}
		if (i % 4 != 0 && i != c.whole(8)) continue;
		out.insert(out.end(), {double(pawn.state), double(pawn.grounded), pawn.position.x, pawn.position.y,
			pawn.position.z, pawn.velocity.y});
	}
	return out;
}

}  // namespace

Answers answer_traversal(const std::string& what, const Case& c) {
	if (what == "yard") {
		world().push_back({"block", c.point(0), c.point(3)});
		return {1.0};
	}
	return what == "feel" ? feel(c) : way(c);
}

}  // namespace sv_test

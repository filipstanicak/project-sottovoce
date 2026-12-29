#include "sv/solids.h"

#include <cmath>
#include <utility>

namespace sv {
namespace {

struct Entry {
	double at = kInf;
	int axis = 0;
};

/// Where along the way the box is entered, or infinity.
Entry entry_of(const Box& box, const double (&from)[3], const double (&way)[3]) {
	const double middle[3] = {box.at.x, box.at.y, box.at.z};
	const double size[3] = {box.size.x, box.size.y, box.size.z};
	Entry in{-kInf, 0};
	double out = kInf;
	for (int axis = 0; axis < 3; ++axis) {
		const double low = middle[axis] - size[axis] * 0.5 - from[axis];
		const double high = middle[axis] + size[axis] * 0.5 - from[axis];
		if (way[axis] == 0.0) {
			if (low > 0.0 || high < 0.0) return {};
			continue;
		}
		double near = low / way[axis];
		double far = high / way[axis];
		if (near > far) std::swap(near, far);
		if (near > in.at) in = {near, axis};
		out = far < out ? far : out;
	}
	return in.at < 0.0 || in.at > 1.0 || in.at > out ? Entry{} : in;
}

}  // namespace

std::optional<RayHit> cast_ray(Solids solids, Vec3 from, Vec3 to) {
	const double start[3] = {from.x, from.y, from.z};
	const double way[3] = {double(to.x) - from.x, double(to.y) - from.y, double(to.z) - from.z};
	Entry first;
	for (const Box& box : solids) {
		const Entry met = entry_of(box, start, way);
		if (met.at < first.at) first = met;
	}
	if (first.at == kInf) return std::nullopt;
	const float back = way[first.axis] > 0.0 ? -1.0f : 1.0f;
	return RayHit{
		{float(start[0] + way[0] * first.at), float(start[1] + way[1] * first.at), float(start[2] + way[2] * first.at)},
		{first.axis == 0 ? back : 0.0f, first.axis == 1 ? back : 0.0f, first.axis == 2 ? back : 0.0f}};
}

bool covered(Solids solids, Vec3 at) {
	for (const Box& box : solids) {
		const Vec3 off = at - box.at;
		if (std::abs(off.x) < box.size.x * 0.5f && std::abs(off.y) < box.size.y * 0.5f && std::abs(off.z) < box.size.z * 0.5f) {
			return true;
		}
	}
	return false;
}

}  // namespace sv

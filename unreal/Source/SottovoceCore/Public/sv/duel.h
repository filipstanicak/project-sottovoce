// THE SCENE A KILL IS, and where the two of them stand in it. ADR-0036.
//
// Each persona has their own way of it: calm or at a run, from the front or from behind, and
// one from a roof (ADR-0039), and all of them one more for somebody who lies on the ground already. The rules choose, once and for everybody,
// so whoever watches from across the street sees the very thing the two of them see. Only the
// camera of the two is another (Sottovoce/SvFilm.h). Made by tools/blender/slayings.py.
#pragma once

#include "sv/crowd.h"
#include "sv/pawn.h"
#include "sv/tuning.gen.h"

namespace sv::duel {

/// In this order they are numbered: four to a face, then `Down`, then one from above to each face, one
/// before a bench to each face, and `Behind` it, which all of them have alike (ADR-0040).
enum class Kind { Front, Back, RunFront, RunBack, Down, Above, Bench, Behind };
inline constexpr int kKinds = 4;
inline constexpr int kDown = kPersonas * kKinds;
inline constexpr int kAbove = kDown + 1;
inline constexpr int kBench = kAbove + kPersonas;
inline constexpr int kBehind = kBench + kPersonas;
inline constexpr int kScenes = kBehind + 1;
/// Seconds into a scene from above when the feet are on the other's chest (tools/blender/skyfalls.py).
inline constexpr double kLands = 0.75;

struct Scene {
	/// From the feet of one to the feet of the other, metres.
	float apart = 0.0f;
	/// The victim's yaw against the striker's: a half turn face to face, none from behind.
	double looks = 0.0;
	/// How much ground behind the victim it takes, metres.
	float room = 0.0f;
};

SV_API const Scene& scene(int number);
SV_API Kind kind_of(int number);
/// Whose way of it that is, or nobody's.
SV_API int face_of(int number);
/// Which it is, for `face` striking from where `striker` stands. `runs`: at a run, or out of the air.
SV_API int choose(int face, const Figure& striker, const Figure& struck, bool runs, bool lies);
/// Whether it is one of somebody who sits, and stays where they sit.
SV_API bool on_a_bench(int number);
/// Where both of them go for it, and which way they look: into `steps_to` and `turns_to`. Where a
/// wall is in the way of a fall, both of them stand that much further from it. False where there is no room.
SV_API bool place(int number, Figure& striker, Figure& struck, const Streets& streets);

/// The flight of whoever comes from above, a throw's. In ticks, and never shorter than the scene has air.
SV_API int flight_ticks(Vec3 from, Vec3 to, bool jumps, const Tuning& t);
/// Where the body is after `gone` of its `whole` seconds.
SV_API Vec3 flown(Vec3 from, Vec3 to, double gone, double whole);
/// The same of somebody who strikes from above, `now` ticks into the round; from the landing on, where they stand.
SV_API Vec3 carried(const Figure& striker, double now, const Tuning& t);
/// Whether that somebody is in the air just now.
SV_API bool flies(const Figure& striker, double now, const Tuning& t);
/// Nothing in the way of it.
SV_API bool clear(Solids solids, Vec3 from, Vec3 to, double whole);

}  // namespace sv::duel

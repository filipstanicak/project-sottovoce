// THE SCENE A KILL IS, and where the two of them stand in it. ADR-0036.
//
// Each of the four has their own way of it: calm or at a run, from the front or from behind, and
// one more for somebody who lies on the ground already. The rules choose, once and for everybody,
// so whoever watches from across the street sees the very thing the two of them see. Only the
// camera of the two is another (Sottovoce/SvFilm.h). Made by tools/blender/slayings.py.
#pragma once

#include "sv/crowd.h"
#include "sv/tuning.gen.h"

namespace sv::duel {

/// In this order they are numbered, four to a face; `Down` is the last number of all.
enum class Kind { Front, Back, RunFront, RunBack, Down };
inline constexpr int kKinds = 4;
inline constexpr int kDown = kPersonas * kKinds;
inline constexpr int kScenes = kDown + 1;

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
/// Which it is, for `face` striking from where `striker` stands. `runs`: at a run, or out of the air.
SV_API int choose(int face, const Figure& striker, const Figure& struck, bool runs, bool lies);
/// Where both of them go for it, and which way they look: into `steps_to` and `turns_to`. Where a
/// wall is in the way of a fall, both of them stand that much further from it.
SV_API void place(int number, Figure& striker, Figure& struck, const Streets& streets);

}  // namespace sv::duel

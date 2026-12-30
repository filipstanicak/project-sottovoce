#pragma once

#include "CoreMinimal.h"
#include "sv/figure.h"

class USvFigure;

/// WHAT A KILL NEEDS BESIDES ITS TWO CLIPS: the hands of the one on the body of the other, for no
/// two of them are of one height, and the blade. Drawn alike on every screen. ADR-0036.
namespace SvDuel
{
	struct FBlade
	{
		/// 0 the left hand, 1 the right one.
		int32 Side = 1;
		/// Seconds into the scene in which it is out.
		double From = 0.0;
		double To = 0.0;
		/// His own sword and no dagger.
		bool bSword = false;
	};

	/// For as long as `Does` is a kill; anything else, and the hands and the blade are put away.
	void Play(USvFigure& Striker, const USvFigure* Struck, const sv::figure::Acting& Does, double Takes);
	/// Where the hands are on whoever is struck, `Seconds` into a scene.
	sv::figure::Hands On(const USvFigure& Struck, int32 Scene, double Seconds);
	FBlade BladeOf(int32 Scene);
}

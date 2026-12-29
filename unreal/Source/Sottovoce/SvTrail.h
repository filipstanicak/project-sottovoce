#pragma once

#include "CoreMinimal.h"
#include "SvEase.h"
#include "sv/maths.h"

/// THE EYE SETS OFF A MOMENT AFTER THE BODY, and comes to rest a moment after it. Nailed to it, the
/// figure hangs still in the middle of the screen and the street jerks. At an even pace nothing is left
/// of it: the figure stands where the Compass has its ring.
class FSvTrail
{
public:
	sv::Vec3 After(sv::Vec3 Feet, double Seconds)
	{
		const FVector At(Feet.x, Feet.y, Feet.z);
		const FVector Way = (At - Was) * FVector(1.0, 0.0, 1.0);
		Was = At;
		if (Way.Size() > PutThere)
		{
			Now = Slow = NowSpeed = SlowSpeed = FVector::ZeroVector;
		}
		else if (Seconds > 0.0)
		{
			SvSpring::Follow(Now, NowSpeed, Way / Seconds, 0.03, Seconds);
			SvSpring::Follow(Slow, SlowSpeed, Now, 0.11, Seconds);
		}
		const FVector Off = (Slow - Now) * Behind;
		return Feet + sv::Vec3{float(Off.X), 0.0f, float(Off.Z)};
	}

private:
	static constexpr double PutThere = 1.0;   // Metres in a frame.
	static constexpr double Behind = 0.11;    // Seconds.
	FVector Was = FVector::ZeroVector;
	FVector Now = FVector::ZeroVector;
	FVector NowSpeed = FVector::ZeroVector;
	FVector Slow = FVector::ZeroVector;
	FVector SlowSpeed = FVector::ZeroVector;
};

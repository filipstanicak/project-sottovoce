#pragma once

#include "CoreMinimal.h"
#include "BonePose.h"
#include "sv/figure.h"

/// THE FINGERS. A hand hangs half open, shuts as its owner runs, hooks over a sill, lies flat on what it
/// leans on and spreads when there is nothing to hold. No clip knows of any of it: it is read from what
/// the body does, so it is the same for everybody who does that. A hand without the bones for it was
/// made round something it always carries, and stays shut (tools/unreal/finger_bones.py).
class FSvFingers
{
public:
	/// `Firm`: how firmly each hand holds a sill. `bBraced`: thrown into a stop, or rolling.
	void Update(double Dt, const sv::figure::Acting& Does, double Pace, const double (&Firm)[2], bool bBraced);
	void Apply(FCompactPose& Pose) const;

private:
	/// In degrees: how far the first joints of the four are bent, and the second ones.
	struct FBent
	{
		double Knuckles = 0.0;
		double Middles = 0.0;
		/// As it was sculpted, which is round a handle.
		double Grips = 0.0;
	};
	static FBent Wants(const sv::figure::Acting& Does, double Pace, bool bBraced);

	FBent Is[2] = {{15.0, 24.0, 0.0}, {15.0, 24.0, 0.0}};
	FBent Speed[2];
	double Waited = 0.0;
};

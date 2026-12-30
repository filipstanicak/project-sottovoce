#pragma once

#include "CoreMinimal.h"
#include "BonePose.h"

/// THE TOES STAY DOWN WHEN THE HEEL IS UP ALREADY: whoever pushes off rolls over the ball of the foot, and
/// whoever kneels has the toes under it. A clip knows only whole feet; how far a shoe bends is read from
/// how steep the foot stands and how close its tip is to the ground. Bones: tools/unreal/toe_bones.py.
class FSvToes
{
public:
	/// `Ground`: under each foot, against the ground under the body. `Stands`: the figure in the world.
	/// `bWalks`: its legs may be moved for it.
	void Apply(FCompactPose& Pose, const double (&Ground)[2], const FTransform& Stands, bool bWalks, double Dt);

private:
	FVector Was[2] = {FVector::ZeroVector, FVector::ZeroVector};
	double Bent[2] = {};
	double Speed[2] = {};
};

#include "SvToes.h"

#include "BoneContainer.h"
#include "SvEase.h"
#include "SvLimbs.h"

namespace
{
	const FName Balls[] = {TEXT("Ball0"), TEXT("Ball1")};
	const FName Tips[] = {TEXT("Toe0"), TEXT("Toe1")};
	constexpr double Half = 0.022;            // Seconds.
	constexpr double Most = 52.0;             // Degrees toes bend back in a walk; in a stiff shoe no more.
	constexpr double MostStill = 38.0;        // On one's knees the foot stays where the clip has it: less, or they hang in the air.
	constexpr double Near[] = {3.6, 8.0};     // Centimetres the tip's middle is off the ground: it still pushes, and is on its way.
	constexpr double Goes[] = {90.0, 240.0};  // Centimetres a second: so does the tip of a foot that swings, however low.

	FCompactPoseBoneIndex Find(const FCompactPose& Pose, FName Name)
	{
		const int32 Bone = Pose.GetBoneContainer().GetPoseBoneIndexForBoneName(Name);
		return Bone == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Pose.GetBoneContainer().MakeCompactPoseIndex(FMeshPoseBoneIndex(Bone));
	}
}

void FSvToes::Apply(FCompactPose& Pose, const double (&Ground)[2], const FTransform& Stands, bool bWalks, double Dt)
{
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FCompactPoseBoneIndex Ball = Find(Pose, Balls[Side]);
		const FCompactPoseBoneIndex Tip = Find(Pose, Tips[Side]);
		FTransform Foot;
		if (Ball == INDEX_NONE || Tip == INDEX_NONE || !SvLimbs::EndOf(Pose, SvLimbs::Legs[Side], Foot))
		{
			continue;
		}
		const FTransform Made = Pose.GetRefPose(Ball);
		const double Long = Pose.GetRefPose(Tip).GetLocation().Y;
		const FTransform At = Made * Foot;
		const double Down = FMath::Asin(FMath::Clamp(-At.GetRotation().RotateVector(FVector::YAxisVector).Z, -1.0, 1.0));
		const double Over = At.GetLocation().Z - Ground[Side] - Long * FMath::Sin(Down);
		// Of the tip and not of the ankle, which goes round it.
		const FVector Here = Stands.TransformPosition((Pose.GetRefPose(Tip) * At).GetLocation());
		const double Way = bWalks && Dt > 0.0 ? FVector::Dist2D(Here, Was[Side]) / Dt : 0.0;
		Was[Side] = Dt > 0.0 ? Here : Was[Side];
		const double Pushes = (1.0 - FMath::SmoothStep(Near[0], Near[1], Over)) * (1.0 - FMath::SmoothStep(Goes[0], Goes[1], Way));
		const double Want = FMath::Clamp(Down, 0.0, FMath::DegreesToRadians(bWalks ? Most : MostStill)) * Pushes;
		SvSpring::Follow(Bent[Side], Speed[Side], Want, Half, Dt);
		if (Bent[Side] < 0.002)
		{
			continue;
		}
		if (bWalks)
		{
			// Bent, a foot is shorter: it comes down until the toes push again.
			Foot.AddToTranslation(FVector(0.0, 0.0, -Long * (FMath::Sin(Down) - FMath::Sin(Down - FMath::Min(Bent[Side], FMath::Max(Down, 0.0))))));
			SvLimbs::Reach(Pose, SvLimbs::Legs[Side], Foot, FVector(0.0, 40.0, 0.0));
		}
		FTransform Bends = Made;
		Bends.SetRotation((Made.GetRotation() * FQuat(FVector::XAxisVector, Bent[Side])).GetNormalized());
		Pose[Ball] = Bends;
	}
}

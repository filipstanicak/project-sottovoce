#include "SvEase.h"

namespace
{
	FVector From(const FQuat& A, const FQuat& B)
	{
		FQuat Q = B * A.Inverse();
		Q.EnforceShortestArcWith(FQuat::Identity);
		return Q.ToRotationVector();
	}

	/// Faster than this no limb goes on by itself.
	constexpr double MostSpin = 14.0;
	constexpr double MostSpeed = 300.0;
}

void FSvEase::Begin(const FCompactPose& Next, const FCompactPose& Earlier, double InHalf, double Dt)
{
	if (Joints.Num() != Next.GetNumBones() || Dt <= 0.0)
	{
		return;
	}
	Half = InHalf;
	for (const FCompactPoseBoneIndex Bone : Next.ForEachBoneIndex())
	{
		FJoint& J = Joints[Bone.GetInt()];
		J.TurnOff = From(Next[Bone].GetRotation(), J.Turn);
		J.TurnOffSpeed = (J.Spin - From(Earlier[Bone].GetRotation(), Next[Bone].GetRotation()) / Dt).GetClampedToMaxSize(MostSpin);
		J.PlaceOff = J.Place - Next[Bone].GetLocation();
		J.PlaceOffSpeed = (J.Speed - (Next[Bone].GetLocation() - Earlier[Bone].GetLocation()) / Dt).GetClampedToMaxSize(MostSpeed);
	}
}

void FSvEase::Apply(FCompactPose& Pose, double Dt)
{
	const bool bFirst = Joints.Num() != Pose.GetNumBones();
	Joints.SetNum(Pose.GetNumBones());
	for (const FCompactPoseBoneIndex Bone : Pose.ForEachBoneIndex())
	{
		FJoint& J = Joints[Bone.GetInt()];
		SvSpring::Rest(J.TurnOff, J.TurnOffSpeed, Half, Dt);
		SvSpring::Rest(J.PlaceOff, J.PlaceOffSpeed, Half, Dt);
		FTransform& At = Pose[Bone];
		At.SetRotation((FQuat::MakeFromRotationVector(J.TurnOff) * At.GetRotation()).GetNormalized());
		At.AddToTranslation(J.PlaceOff);
		if (Dt > 0.0)
		{
			J.Spin = bFirst ? FVector::ZeroVector : From(J.Turn, At.GetRotation()) / Dt;
			J.Speed = bFirst ? FVector::ZeroVector : (At.GetLocation() - J.Place) / Dt;
			J.Turn = At.GetRotation();
			J.Place = At.GetLocation();
		}
	}
}

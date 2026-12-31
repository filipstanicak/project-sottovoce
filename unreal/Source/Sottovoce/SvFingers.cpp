#include "SvFingers.h"

#include "BoneContainer.h"
#include "SvEase.h"

namespace
{
	const FName Joints[2][4] = {{TEXT("Fist0"), TEXT("Grip0"), TEXT("Tip0"), TEXT("Thumb0")}, {TEXT("Fist1"), TEXT("Grip1"), TEXT("Tip1"), TEXT("Thumb1")}};
	constexpr double Half = 0.055;            // Seconds.
	constexpr double TipShare = 0.65;         // The last joint cannot be bent alone: it goes with the one before it.
	constexpr double ThumbShare = 0.45;
	constexpr double Beside = 26.0;           // Degrees an idle thumb lies closer to the first finger than one that holds.
	constexpr double BesideUntil = 60.0;      // Bent as far as this, the fingers are what it lies on.
	constexpr double Runs[] = {1.6, 4.5};     // Metres a second: from here on a hand shuts, and here it is a loose fist.
	constexpr double Stirs = 3.0;             // Degrees, and the seconds they take: no hand hangs quite still.
	constexpr double StirsIn = 4.3;
	constexpr double Speaks = 14.0;
	constexpr double SpeaksIn = 1.7;

	FCompactPoseBoneIndex Find(const FBoneContainer& Bones, FName Name)
	{
		const int32 Bone = Bones.GetPoseBoneIndexForBoneName(Name);
		return Bone == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bone));
	}

	/// How far a joint was bent as it was sculpted: between where its bone comes from and where the next one
	/// goes, about its own x, which is the axis it closes about.
	double SculptedAt(const FTransform& Joint, const FTransform& Next)
	{
		const FVector From = Joint.GetRotation().UnrotateVector(Joint.GetLocation());
		const FVector To = Next.GetLocation();
		return FMath::Atan2(From.Y * To.Z - From.Z * To.Y, From.Y * To.Y + From.Z * To.Z);
	}
}

FSvFingers::FBent FSvFingers::Wants(const sv::figure::Acting& Does, double Pace, bool bBraced)
{
	using EAct = sv::figure::Act;
	constexpr FBent Flat{4.0, 12.0};
	constexpr FBent Spread{0.0, 9.0};
	constexpr FBent Hangs{15.0, 24.0};
	constexpr FBent Fist{74.0, 92.0};
	if (bBraced)
	{
		return Flat;
	}
	switch (Does.act)
	{
	case EAct::None:
	{
		const double Shut = FMath::SmoothStep(Runs[0], Runs[1], Pace);
		return {FMath::Lerp(Hangs.Knuckles, 46.0, Shut), FMath::Lerp(Hangs.Middles, 70.0, Shut)};
	}
	case EAct::Kill:
		return {Hangs.Knuckles, Hangs.Middles, 1.0};
	case EAct::Stun:
	case EAct::Cough:
		return Fist;
	case EAct::Talk:
		return {9.0, 16.0};
	case EAct::SitDown:
	case EAct::Sit:
	case EAct::StandUp:
		return Hangs;
	case EAct::Plunge:
		return Spread;
	case EAct::Die:
	case EAct::Fall:
	{
		// Struck, a hand flies open; whoever lies still has let go of everything.
		const double Lies = FMath::SmoothStep(0.62, 0.95, Does.part);
		return {FMath::Lerp(Spread.Knuckles, Hangs.Knuckles, Lies), FMath::Lerp(Spread.Middles, Hangs.Middles, Lies)};
	}
	case EAct::Air:
	case EAct::Land:
		return {12.0, 24.0};
	default:
		return Flat;
	}
}

void FSvFingers::Update(double Dt, const sv::figure::Acting& Does, double Pace, const double (&Firm)[2], bool bBraced)
{
	constexpr FBent Hook{26.0, 82.0};
	Waited = FMath::Fmod(Waited + Dt, StirsIn * SpeaksIn * 100.0);
	const bool bSpeaks = Does.act == sv::figure::Act::Talk;
	const double Stir = bSpeaks ? Speaks : Does.act == sv::figure::Act::None ? Stirs : 0.0;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FBent Want = Wants(Does, Pace, bBraced);
		const double Moves = Stir * FMath::Sin((Waited / (bSpeaks ? SpeaksIn : StirsIn) + 0.37 * Side) * UE_TWO_PI);
		Want.Knuckles = FMath::Lerp(Want.Knuckles + Moves, Hook.Knuckles, Firm[Side]);
		Want.Middles = FMath::Lerp(Want.Middles + Moves, Hook.Middles, Firm[Side]);
		SvSpring::Follow(Is[Side].Knuckles, Speed[Side].Knuckles, Want.Knuckles, Half, Dt);
		SvSpring::Follow(Is[Side].Middles, Speed[Side].Middles, Want.Middles, Half, Dt);
		SvSpring::Follow(Is[Side].Grips, Speed[Side].Grips, Want.Grips, Half, Dt);
	}
}

void FSvFingers::Apply(FCompactPose& Pose) const
{
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FCompactPoseBoneIndex At[4] = {Find(Bones, Joints[Side][0]), Find(Bones, Joints[Side][1]), Find(Bones, Joints[Side][2]), Find(Bones, Joints[Side][3])};
		if (At[0] == INDEX_NONE || At[1] == INDEX_NONE || At[2] == INDEX_NONE || At[3] == INDEX_NONE)
		{
			continue;
		}
		const FTransform Made[3] = {Pose.GetRefPose(At[0]), Pose.GetRefPose(At[1]), Pose.GetRefPose(At[2])};
		const double Lets = 1.0 - Is[Side].Grips;
		const double First = Lets * (FMath::DegreesToRadians(Is[Side].Knuckles) - SculptedAt(Made[0], Made[1]));
		const double Second = Lets * (FMath::DegreesToRadians(Is[Side].Middles) - SculptedAt(Made[1], Made[2]));
		const double Turns[4] = {First, Second, TipShare * Second, ThumbShare * (First + Second) * 0.5};
		// Its own length is its y; the first finger's second joint is what it comes to lie beside.
		const FTransform Thumb = Pose.GetRefPose(At[3]);
		const FVector Finger = Thumb.InverseTransformPosition(Made[0].TransformPosition(Made[1].GetLocation())).GetSafeNormal();
		const double Idle = Lets * FMath::Clamp(1.0 - Is[Side].Knuckles / BesideUntil, 0.0, 1.0);
		const FQuat Lies(FVector::CrossProduct(FVector::YAxisVector, Finger).GetSafeNormal(), Idle * FMath::DegreesToRadians(Beside));
		for (int32 K = 0; K < 4; ++K)
		{
			FTransform Joint = Pose.GetRefPose(At[K]);
			Joint.SetRotation((Joint.GetRotation() * (K == 3 ? Lies : FQuat::Identity) * FQuat(FVector::XAxisVector, Turns[K])).GetNormalized());
			Pose[At[K]] = Joint;
		}
	}
}

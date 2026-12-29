#include "SvLimbs.h"

#include "BoneContainer.h"
#include "SvEase.h"
#include "TwoBoneIK.h"

const FName SvLimbs::Arms[2][3] = {{TEXT("Shoulder0"), TEXT("Elbow0"), TEXT("Hand0")}, {TEXT("Shoulder1"), TEXT("Elbow1"), TEXT("Hand1")}};
const FName SvLimbs::Legs[2][3] = {{TEXT("Thigh0"), TEXT("Knee0"), TEXT("Foot0")}, {TEXT("Thigh1"), TEXT("Knee1"), TEXT("Foot1")}};

namespace
{
	constexpr double OutOfPlace = 5.0;        // Centimetres a standing foot may be from where it belongs.
	constexpr double OutOfTurn = 0.35;        // Radians.
	constexpr double TooFar = 75.0;           // No leg holds on to that.
	constexpr double StepTakes = 0.20;        // Seconds, and more for a longer one.
	constexpr double StepTakesPerMetre = 0.28;
	constexpr double StepLifts = 2.0;         // Centimetres, and more for a longer one.
	constexpr double StepLiftsShare = 0.14;
	constexpr double GroundHalf = 0.045;

	bool Find(const FCompactPose& Pose, const FName (&Limb)[3], FCompactPoseBoneIndex (&At)[3])
	{
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		for (int32 I = 0; I < 3; ++I)
		{
			const int32 Bone = Bones.GetPoseBoneIndexForBoneName(Limb[I]);
			if (Bone == INDEX_NONE)
			{
				return false;
			}
			At[I] = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bone));
			if (At[I] == INDEX_NONE)
			{
				return false;
			}
		}
		return true;
	}

	double Eased(double Part) { return Part * Part * (3.0 - 2.0 * Part); }
}

bool SvLimbs::EndOf(const FCompactPose& Pose, const FName (&Limb)[3], FTransform& Out)
{
	FCompactPoseBoneIndex At[3] = {FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE)};
	if (!Find(Pose, Limb, At))
	{
		return false;
	}
	Out = FTransform::Identity;
	for (FCompactPoseBoneIndex Bone = At[2]; Bone != INDEX_NONE; Bone = Pose.GetParentBoneIndex(Bone))
	{
		Out = Out * Pose[Bone];
	}
	return true;
}

void SvLimbs::Reach(FCompactPose& Pose, const FName (&Limb)[3], const FTransform& To, const FVector& Pole)
{
	FCompactPoseBoneIndex At[3] = {FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE)};
	if (!Find(Pose, Limb, At))
	{
		return;
	}
	FCSPose<FCompactPose> Whole;
	Whole.InitPose(Pose);
	FTransform Root = Whole.GetComponentSpaceTransform(At[0]);
	FTransform Middle = Whole.GetComponentSpaceTransform(At[1]);
	FTransform End = Whole.GetComponentSpaceTransform(At[2]);
	AnimationCore::SolveTwoBoneIK(Root, Middle, End, Middle.GetLocation() + Pole, To.GetLocation(), false, 1.0, 1.0);
	End.SetRotation(To.GetRotation());
	Whole.SetComponentSpaceTransform(At[0], Root);
	Whole.SetComponentSpaceTransform(At[1], Middle);
	Whole.SetComponentSpaceTransform(At[2], End);
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Whole), Pose);
}

void FSvFeet::Update(double InDt, bool bInStand, bool bInOnGround, const double (&InGround)[2], const FTransform& InStands, double Dip)
{
	Dt = InDt;
	bStand = bInStand;
	bOnGround = bInOnGround;
	Stands = InStands;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		SvSpring::Follow(Feet[Side].Ground, Feet[Side].GroundSpeed, bOnGround ? InGround[Side] : 0.0, GroundHalf, Dt);
	}
	Lowered = FMath::Min3(Feet[0].Ground, Feet[1].Ground, 0.0) + Dip;
}

FTransform FSvFeet::Stand(FFoot& Foot, const FFoot& Other, const FTransform& Wants)
{
	const double Off = FVector::Dist2D(Foot.Held.GetLocation(), Wants.GetLocation());
	if (Foot.Step < 0.0)
	{
		const bool bTurned = Foot.Held.GetRotation().AngularDistance(Wants.GetRotation()) > OutOfTurn;
		if (Off > TooFar)
		{
			Foot.Held = Wants;
		}
		else if (Other.Step < 0.0 && (Off > OutOfPlace || bTurned))
		{
			Foot.Step = 0.0;
			Foot.From = Foot.Held;
			Foot.Takes = StepTakes + StepTakesPerMetre * Off / 100.0;
		}
		// Up and down it goes with the ground it is on.
		FVector At = Foot.Held.GetLocation();
		At.Z = Wants.GetLocation().Z;
		Foot.Held.SetLocation(At);
		return Foot.Held;
	}
	Foot.Step += Dt / Foot.Takes;
	const double Part = Eased(FMath::Min(Foot.Step, 1.0));
	const double Way = FVector::Dist2D(Foot.From.GetLocation(), Wants.GetLocation());
	Foot.Held.SetLocation(FMath::Lerp(Foot.From.GetLocation(), Wants.GetLocation(), Part)
		+ FVector(0.0, 0.0, (StepLifts + StepLiftsShare * Way) * FMath::Sin(Part * UE_PI)));
	Foot.Held.SetRotation(FQuat::Slerp(Foot.From.GetRotation(), Wants.GetRotation(), Part));
	if (Foot.Step >= 1.0)
	{
		Foot.Step = -1.0;
	}
	return Foot.Held;
}

void FSvFeet::Apply(FCompactPose& Pose)
{
	FTransform Wants[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (!SvLimbs::EndOf(Pose, SvLimbs::Legs[Side], Wants[Side]))
		{
			return;
		}
		Wants[Side].AddToTranslation(FVector(0.0, 0.0, Feet[Side].Ground));
		Wants[Side] = Wants[Side] * Stands;
	}
	Pose[FCompactPoseBoneIndex(0)].AddToTranslation(FVector(0.0, 0.0, Lowered));
	const bool bBegins = bStand && !bStood;
	const bool bEnds = !bStand && bStood;
	bStood = bStand;
	// Whichever is further from its place steps first.
	const int32 First = FVector::Dist2D(Feet[1].Seen, Wants[1].GetLocation()) > FVector::Dist2D(Feet[0].Seen, Wants[0].GetLocation()) ? 1 : 0;
	for (const int32 Side : {First, 1 - First})
	{
		FFoot& Foot = Feet[Side];
		const bool bNear = FVector::Dist(Foot.Seen, Wants[Side].GetLocation()) < TooFar;
		if (bBegins)
		{
			Foot.Held = bNear ? FTransform(Foot.SeenTurn, Foot.Seen) : Wants[Side];
			Foot.Step = -1.0;
			// One that was in the air comes down where it belongs.
			if (Foot.Held.GetLocation().Z > Wants[Side].GetLocation().Z + StepLifts)
			{
				Foot.Step = 0.0;
				Foot.From = Foot.Held;
				Foot.Takes = StepTakes;
			}
		}
		FTransform At = Wants[Side];
		if (bStand)
		{
			At = Stand(Foot, Feet[1 - Side], Wants[Side]);
		}
		else
		{
			if (bEnds)
			{
				Foot.Off = bNear ? Foot.Seen - Wants[Side].GetLocation() : FVector::ZeroVector;
				Foot.OffSpeed = FVector::ZeroVector;
			}
			SvSpring::Rest(Foot.Off, Foot.OffSpeed, 0.05, Dt);
			At.AddToTranslation(Foot.Off);
		}
		Foot.Seen = At.GetLocation();
		Foot.SeenTurn = At.GetRotation();
		// Knees bend to the front, which is the figure's own +y.
		if (bOnGround || !Foot.Off.IsNearlyZero(0.1))
		{
			SvLimbs::Reach(Pose, SvLimbs::Legs[Side], At.GetRelativeTransform(Stands), FVector(0.0, 40.0, 0.0));
		}
	}
}

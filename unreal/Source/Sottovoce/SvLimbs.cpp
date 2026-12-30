#include "SvLimbs.h"

#include "BoneContainer.h"
#include "SvEase.h"
#include "TwoBoneIK.h"

const FName SvLimbs::Arms[2][3] = {{TEXT("Shoulder0"), TEXT("Elbow0"), TEXT("Hand0")}, {TEXT("Shoulder1"), TEXT("Elbow1"), TEXT("Hand1")}};
const FName SvLimbs::Legs[2][3] = {{TEXT("Thigh0"), TEXT("Knee0"), TEXT("Foot0")}, {TEXT("Thigh1"), TEXT("Knee1"), TEXT("Foot1")}};

namespace
{
	constexpr double TooFar = 75.0;           // Centimetres. No leg holds on to that,
	constexpr double TooFarThrown = 170.0;    // but a runner's last step covers it.
	constexpr double ThrowTakes = 0.13;       // Seconds that step has.
	constexpr double StepTakes = 0.20;        // Seconds, and more for a longer one.
	constexpr double StepTakesPerMetre = 0.28;
	constexpr double StepLifts = 2.0;         // Centimetres, and more for a longer one.
	constexpr double StepLiftsShare = 0.14;
	constexpr double StepSwings[] = {0.08, 0.86};   // Of its time: up before it goes, and there before it is down.
	constexpr double SetsOffIn = 0.30;        // Seconds: the first stride out of standing, blended with standing,
	constexpr double SetsOffLifts = 7.0;      // drags its foot. It is lifted by so much more.
	constexpr double SwingsAt[] = {50.0, 330.0};    // Centimetres a second: so fast no foot goes along the ground,
	constexpr double SwingsOver = 5.0;        // but by so much above it, and comes down as it slows.
	constexpr double SwingsHalf = 0.012;
	constexpr double GroundHalf = 0.045;
	constexpr double ComesDown = 1.5;         // Centimetres above where a foot stands: it is down,
	constexpr double LiftsOff = 3.0;          // and above this it is not.
	constexpr double HoldsOn = 16.0;          // Further than this it lets go of its place.
	constexpr double LetsGoHalf = 0.05;       // Seconds.
	constexpr double MostSetOff = 1000.0;     // Centimetres a second.
	constexpr double Behind = 8.0;            // Centimetres one foot is behind the other to go first.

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

	/// How high the joint of a foot is that stands: as the skeleton was built.
	double RestOf(const FCompactPose& Pose, int32 Side)
	{
		FCompactPoseBoneIndex At[3] = {FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE)};
		FTransform Whole = FTransform::Identity;
		for (FCompactPoseBoneIndex Bone = Find(Pose, SvLimbs::Legs[Side], At) ? At[2] : FCompactPoseBoneIndex(INDEX_NONE); Bone != INDEX_NONE; Bone = Pose.GetParentBoneIndex(Bone))
		{
			Whole = Whole * Pose.GetRefPose(Bone);
		}
		return Whole.GetLocation().Z;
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

/// What a hand is turned by, along the forearm: none of it at the elbow, half in the middle.
static void Unwind(FCompactPose& Pose)
{
	static const FName Parts[2][2] = {{TEXT("Fore0"), TEXT("Mid0")}, {TEXT("Fore1"), TEXT("Mid1")}};
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FCompactPoseBoneIndex At[3] = {FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE)};
		const int32 Own[2] = {Bones.GetPoseBoneIndexForBoneName(Parts[Side][0]), Bones.GetPoseBoneIndexForBoneName(Parts[Side][1])};
		if (Own[0] == INDEX_NONE || Own[1] == INDEX_NONE || !Find(Pose, SvLimbs::Arms[Side], At))
		{
			continue;
		}
		const FVector Along = Pose.GetRefPose(At[2]).GetLocation().GetSafeNormal();
		const FQuat Turned = Pose.GetRefPose(At[1]).GetRotation().Inverse() * Pose[At[1]].GetRotation();
		const FQuat Back(Along, -FMath::UnwindRadians(Turned.GetTwistAngle(Along)));
		const double Shares[2] = {1.0, 0.5};
		for (int32 K = 0; K < 2; ++K)
		{
			const FCompactPoseBoneIndex Bone = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Own[K]));
			if (Bone != INDEX_NONE)
			{
				Pose[Bone] = Pose.GetRefPose(Bone);
				Pose[Bone].SetRotation(FQuat::Slerp(FQuat::Identity, Back, Shares[K]));
			}
		}
	}
}

/// The corner of the trunk goes up with an arm, from a little below level on.
static void Shrug(FCompactPose& Pose)
{
	static const FName Caps[2] = {TEXT("Cap0"), TEXT("Cap1")};
	constexpr double From = 1.05, To = 2.90;      // Radians the arm is raised by, from hanging.
	constexpr double Rises = 0.24, Closes = 0.07; // In lengths of an upper arm: up, and towards the neck.
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FCompactPoseBoneIndex At[3] = {FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE)};
		const int32 Own = Bones.GetPoseBoneIndexForBoneName(Caps[Side]);
		const FCompactPoseBoneIndex Cap = Own == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE) : Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Own));
		if (Cap == INDEX_NONE || !Find(Pose, SvLimbs::Arms[Side], At))
		{
			continue;
		}
		const FVector Upper = Pose.GetRefPose(At[1]).GetLocation();
		const FVector Way = Pose[At[0]].GetRotation().RotateVector(Upper.GetSafeNormal());
		const double Up = FMath::SmoothStep(From, To, FMath::Acos(FMath::Clamp(-Way.Z, -1.0, 1.0))) * Upper.Size();
		const FTransform Rest = Pose.GetRefPose(Cap);
		Pose[Cap] = Rest;
		Pose[Cap].AddToTranslation(FVector(-FMath::Sign(Rest.GetLocation().X) * Closes * Up, 0.0, Rises * Up));
	}
}

void SvLimbs::ShareOut(FCompactPose& Pose)
{
	Unwind(Pose);
	Shrug(Pose);
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	const int32 Own[2] = {Bones.GetPoseBoneIndexForBoneName(TEXT("Spine")), Bones.GetPoseBoneIndexForBoneName(TEXT("Loin"))};
	if (Own[0] == INDEX_NONE || Own[1] == INDEX_NONE)
	{
		return;
	}
	const FCompactPoseBoneIndex Spine = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Own[0]));
	const FCompactPoseBoneIndex Loin = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Own[1]));
	if (Spine != INDEX_NONE && Loin != INDEX_NONE)
	{
		const FQuat Turned = Pose.GetRefPose(Spine).GetRotation().Inverse() * Pose[Spine].GetRotation();
		Pose[Loin] = Pose.GetRefPose(Loin);
		Pose[Loin].SetRotation(FQuat::Slerp(FQuat::Identity, Turned.Inverse(), 0.5));
	}
}

void FSvFeet::Update(double InDt, bool bInStand, bool bInOnGround, bool bInCovers, const double (&InGround)[2], const FTransform& InStands, double Dip, const FStance& InStance)
{
	Dt = InDt;
	Stance = InStance;
	bStand = bInStand;
	bOnGround = bInOnGround;
	bCovers = bInCovers;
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
		const bool bTurned = Foot.Held.GetRotation().AngularDistance(Wants.GetRotation()) > Stance.Turned;
		if (Off > (Stance.Throws == INDEX_NONE ? TooFar : TooFarThrown))
		{
			Foot.Held = Wants;
		}
		else if (Other.Step < 0.0 && (Off > Stance.Far || bTurned))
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
	const double Part = Eased(FMath::Clamp((Foot.Step - StepSwings[0]) / (StepSwings[1] - StepSwings[0]), 0.0, 1.0));
	const double Way = FVector::Dist2D(Foot.From.GetLocation(), Wants.GetLocation());
	FVector Goes = FMath::Lerp(Foot.From.GetLocation(), Wants.GetLocation(), Part);
	// It is there first and then comes down.
	const double Falls = FMath::Min(Foot.Step, 1.0);
	Goes.Z = FMath::Lerp(Foot.From.GetLocation().Z, Wants.GetLocation().Z, Falls * Falls) + (StepLifts + StepLiftsShare * Way) * FMath::Sin(Falls * UE_PI);
	Foot.Held.SetLocation(Goes);
	Foot.Held.SetRotation(FQuat::Slerp(Foot.From.GetRotation(), Wants.GetRotation(), Part));
	if (Foot.Step >= 1.0)
	{
		Foot.Step = -1.0;
	}
	return Foot.Held;
}

int32 FSvFeet::StepsFirst(const FTransform& Body, double TurnsRight) const
{
	const double Ahead = Body.InverseTransformVectorNoScale(Feet[0].Seen - Feet[1].Seen).Y;
	return FMath::Abs(Ahead) > Behind ? (Ahead < 0.0 ? 0 : 1) : (TurnsRight < 0.0 ? 0 : 1);
}

/// The clip says when a foot is down; where, says the ground it came down on.
void FSvFeet::Walk(FFoot& Foot, FTransform& At, double Rest)
{
	const FVector Clips = At.GetLocation();
	const FVector Own = Stands.InverseTransformPosition(Clips);
	const FVector Went = (Clips - Foot.Clips) * FVector(1.0, 1.0, 0.0);
	// A foot that comes down still swings ahead; one that carries is left behind by the body.
	const bool bCarries = Own.Y < Foot.Own.Y;
	const double Above = Clips.Z - Stands.GetLocation().Z - Foot.Ground - Rest;
	const bool bWasDown = Foot.bDown;
	Foot.bDown = bOnGround && bCovers && (bWasDown ? Above < LiftsOff : Above < ComesDown && bCarries) && (!bWasDown || FVector::Dist2D(Foot.Held.GetLocation(), Clips) < HoldsOn);
	if (Foot.bDown)
	{
		if (!bWasDown)
		{
			Foot.Held = FTransform(At.GetRotation(), Clips + Foot.Off);
		}
		Foot.Off = (Foot.Held.GetLocation() - Clips) * FVector(1.0, 1.0, 0.0);
		Foot.OffSpeed = FVector::ZeroVector;
	}
	else
	{
		if (bWasDown && Dt > 0.0)
		{
			// It stood: it sets off from standing, and is with the clip's own a moment later.
			Foot.OffSpeed = (-Went / Dt).GetClampedToMaxSize(MostSetOff);
		}
		SvSpring::Rest(Foot.Off, Foot.OffSpeed, LetsGoHalf, Dt);
	}
	if (Foot.Sets >= 0.0)
	{
		Foot.Sets += Dt / SetsOffIn;
		At.AddToTranslation(FVector(0.0, 0.0, SetsOffLifts * FMath::Sin(UE_PI * FMath::Min(Foot.Sets, 1.0))));
		Foot.Sets = Foot.Sets < 1.0 ? Foot.Sets : -1.0;
	}
	// The clips' feet skim the last quarter of a metre; a heel comes down from above.
	const double Goes = Dt > 0.0 && !Foot.bDown ? FVector::Dist2D(Clips + Foot.Off, Foot.Seen) / Dt : 0.0;
	const double Clears = SwingsOver * FMath::SmoothStep(SwingsAt[0], SwingsAt[1], Goes);
	if (Dt > 0.0)
	{
		SvSpring::Follow(Foot.Lift, Foot.LiftSpeed, FMath::Max(Clears - Above, 0.0), SwingsHalf, Dt);
	}
	At.AddToTranslation(FVector(0.0, 0.0, bOnGround ? Foot.Lift : 0.0));
	Foot.Clips = Clips;
	Foot.Own = Own;
	At.AddToTranslation(Foot.Off);
}

void FSvFeet::Apply(FCompactPose& Pose)
{
	FTransform Wants[2];
	double Rest[2];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (!SvLimbs::EndOf(Pose, SvLimbs::Legs[Side], Wants[Side]))
		{
			return;
		}
		Rest[Side] = RestOf(Pose, Side);
		Wants[Side].AddToTranslation(FVector(0.0, 0.0, Feet[Side].Ground));
		Wants[Side] = Wants[Side] * Stands;
		Wants[Side].AddToTranslation(Stance.Ahead);
	}
	Pose[FCompactPoseBoneIndex(0)].AddToTranslation(FVector(0.0, 0.0, Lowered));
	const bool bBegins = bStand && !bStood;
	const double Holds = Stance.Throws == INDEX_NONE ? TooFar : TooFarThrown;
	const bool bEnds = !bStand && bStood;
	const int32 Sets = StepsFirst(Stands, 0.0);
	bStood = bStand;
	// Whichever is further from its place steps first.
	const int32 First = FVector::Dist2D(Feet[1].Seen, Wants[1].GetLocation()) > FVector::Dist2D(Feet[0].Seen, Wants[0].GetLocation()) ? 1 : 0;
	for (const int32 Side : {First, 1 - First})
	{
		FFoot& Foot = Feet[Side];
		const bool bNear = FVector::Dist(Foot.Seen, Wants[Side].GetLocation()) < Holds;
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
			if (Side == Stance.Throws)
			{
				Foot.Step = 0.0;
				Foot.From = Foot.Held;
				Foot.Takes = ThrowTakes;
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
				// However far behind it was left: it comes after and is not suddenly there.
				Foot.Off = FVector::Dist(Foot.Seen, Wants[Side].GetLocation()) < TooFarThrown ? Foot.Seen - Wants[Side].GetLocation() : FVector::ZeroVector;
				Foot.OffSpeed = FVector::ZeroVector;
				Foot.bDown = false;
				Foot.Sets = Side == Sets ? 0.0 : -1.0;
			}
			Walk(Foot, At, Rest[Side]);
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

#include "SvSway.h"

#include "BoneContainer.h"
#include "SvEase.h"

namespace
{
	constexpr double Jumped = 200.0;         // Centimetres in a frame: put there, not walked.
	constexpr double SpeedHalf = 0.04;       // Seconds; see SvSpring.
	constexpr double TrunkSwings = 9.0;      // Radians a second, and how much of a swing is lost on the way:
	constexpr double TrunkDamped = 0.95;     // the trunk comes to rest without going past, or it rocks in every curve,
	constexpr double ArmsSwing = 6.5;
	constexpr double ArmsDamped = 0.60;      // the arms swing a little past.
	constexpr double Finest = 1.0 / 240.0;   // Seconds a step of that is taken in.
	constexpr double LeansAhead = 0.065;     // Radians for each metre a second it has not caught up with.
	constexpr double LeansAside = 0.09;
	constexpr double MostLean = 0.27;
	constexpr double BendsAhead = 0.35;      // Of the lean, into a start;
	constexpr double BendsOnStop = 0.80;     // the feet stand, the shoulders have not heard yet.
	constexpr double ArmsAfter = 0.085;      // Radians for each metre a second.
	constexpr double MostArms = 0.42;
	constexpr double HeadLevel = 0.75;       // Of all that, taken back at the neck.
	constexpr double FaceLeads = 0.10;       // Seconds the face is ahead of a turn,
	constexpr double MostFace = 0.45;
	constexpr double TrunkLeads = 0.35;      // and the shoulders by a share of that.
	constexpr double LooksHalf = 0.09;
	constexpr double BendsTurning = 0.032;   // Radians for each radian a second: whoever turns about goes into it,
	constexpr double MostWinds = 0.26;       // and gives at the knees.
	constexpr double WindsHalf = 0.07;
	constexpr double GivesWinding = 14.0;    // Centimetres for each radian of that.
	constexpr double BowsHalf = 0.16;        // Seconds. Whoever hides makes himself small: radians
	constexpr double BowsHead = 0.33;        // of the head,
	constexpr double BowsTrunk = 0.11;       // of the back,
	constexpr double BowsArms = 0.17;        // and of the arms, which hang ahead of it and closer in.
	constexpr double FreeHalf = 0.06;
	constexpr double GivesPerSpeed = 1.1;    // Centimetres for each metre a second.
	constexpr double MostGives = 6.0;

	FVector2D AtMost(const FVector2D& Lean, double Most)
	{
		const double Size = Lean.Size();
		return Size < 1e-6 ? Lean : Lean * (Most * FMath::Tanh(Size / Most) / Size);
	}

	/// To the right and ahead, as a turn of the figure, which looks along its own +y.
	FQuat Tilt(const FVector2D& Lean) { return FQuat(FVector::YAxisVector, Lean.X) * FQuat(FVector::XAxisVector, -Lean.Y); }

	/// Turns a joint by a turn given in the figure's own space, whatever is above it.
	void TurnJoint(FCompactPose& Pose, const TCHAR* Name, const FQuat& Turn)
	{
		const FBoneContainer& Bones = Pose.GetBoneContainer();
		const int32 Joint = Bones.GetPoseBoneIndexForBoneName(Name);
		if (Joint == INDEX_NONE)
		{
			return;
		}
		const FCompactPoseBoneIndex At = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Joint));
		if (At == INDEX_NONE)
		{
			return;
		}
		FQuat Above = FQuat::Identity;
		for (FCompactPoseBoneIndex Bone = Pose.GetParentBoneIndex(At); Bone != INDEX_NONE; Bone = Pose.GetParentBoneIndex(Bone))
		{
			Above = Pose[Bone].GetRotation() * Above;
		}
		Pose[At].SetRotation((Above.Inverse() * Turn * Above * Pose[At].GetRotation()).GetNormalized());
	}
}

void FSvSway::FHung::Follow(const FVector& Goal, double Swings, double Damped, double Dt)
{
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(Dt / Finest), 1, 60);
	const double Step = FMath::Min(Dt / Steps, Finest);
	for (int32 I = 0; I < Steps; ++I)
	{
		Speed += ((Goal - At) * (Swings * Swings) - Speed * (2.0 * Damped * Swings)) * Step;
		At += Speed * Step;
	}
}

void FSvSway::Update(const FTransform& Now, const FTransform& Before, bool bInFree, bool bBows, double Dt)
{
	const FVector Way = Now.GetLocation() - Before.GetLocation();
	if (Dt <= 0.0 || Way.Size() > Jumped)
	{
		return;
	}
	Up = Way.Z / Dt;
	Turns = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(Before.Rotator().Yaw, Now.Rotator().Yaw)) / Dt;
	Faces = Now.GetRotation();
	SvSpring::Follow(Speed, SpeedSpeed, Way * FVector(0.01, 0.01, 0.0) / Dt, SpeedHalf, Dt);
	Trunk.Follow(Speed, TrunkSwings, TrunkDamped, Dt);
	Arms.Follow(Speed, ArmsSwing, ArmsDamped, Dt);
	SvSpring::Follow(Free, FreeSpeed, bInFree ? 1.0 : 0.0, FreeHalf, Dt);
	SvSpring::Follow(Bowed, BowedSpeed, bBows && bInFree ? 1.0 : 0.0, BowsHalf, Dt);
	SvSpring::Follow(Looks, LooksSpeed, FMath::Clamp(Turns * FaceLeads, -MostFace, MostFace), LooksHalf, Dt);
	SvSpring::Follow(Winds, WindsSpeed, FMath::Min(FMath::Abs(Turns) * BendsTurning, MostWinds), WindsHalf, Dt);
}

double FSvSway::Gives() const { return -Free * (FMath::Min((Speed - Trunk.At).Size() * GivesPerSpeed, MostGives) + Winds * GivesWinding); }

void FSvSway::Apply(FCompactPose& Pose) const
{
	const FVector Off = Faces.UnrotateVector(Speed - Trunk.At) * Free;
	const FVector Swung = Faces.UnrotateVector(Speed - Arms.At) * Free;
	const FVector2D Lean = AtMost(FVector2D(Off.X * LeansAside, Off.Y * LeansAhead), MostLean);
	// Over its feet it leans towards where it is being taken. The trunk goes on from there into a
	// start, and against it when it is stopped: that is what being stopped looks like.
	const FVector2D Bend(-0.35 * Lean.X, Lean.Y > 0.0 ? Lean.Y * BendsAhead : -Lean.Y * BendsOnStop);
	const FVector2D Wound = Bend + FVector2D(0.0, Winds * Free);
	// An arm hangs: tilted ahead, its hand goes back.
	const FVector2D Hang = AtMost(FVector2D(Swung.X, Swung.Y) * ArmsAfter, MostArms) - (Lean + Bend) * 0.5;
	const double Face = Looks * Free;

	FTransform& Root = Pose[FCompactPoseBoneIndex(0)];
	const FQuat Over = Tilt(Lean);
	Root.SetRotation(Over * Root.GetRotation());
	Root.SetLocation(Over.RotateVector(Root.GetLocation()));
	TurnJoint(Pose, TEXT("Spine"), FQuat(FVector::ZAxisVector, Face * TrunkLeads) * Tilt(Wound + FVector2D(0.0, Bowed * BowsTrunk)));
	TurnJoint(Pose, TEXT("Shoulder0"), Tilt(Hang + FVector2D(BowsArms * 0.5, -BowsArms) * Bowed));
	TurnJoint(Pose, TEXT("Shoulder1"), Tilt(Hang + FVector2D(-BowsArms * 0.5, -BowsArms) * Bowed));
	TurnJoint(Pose, TEXT("Neck"), FQuat(FVector::ZAxisVector, Face * (1.0 - TrunkLeads)) * Tilt(-(Lean + Wound) * HeadLevel + FVector2D(0.0, Bowed * BowsHead)));
}

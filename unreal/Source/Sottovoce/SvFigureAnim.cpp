#include "SvFigureAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "SvSpace.h"
#include "TwoBoneIK.h"

namespace
{
	enum EClip { Idle, Walk, Run, Sprint, Climb, TopOut, Vault, Air, Land, Hang, LeapUp, LeapLeft, LeapRight, WallRun };
	const TCHAR* const Names[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Sprint"), TEXT("Climb"),
		TEXT("TopOut"), TEXT("Vault"), TEXT("Air"), TEXT("Land"), TEXT("Hang"), TEXT("LeapUp"), TEXT("LeapLeft"), TEXT("LeapRight"),
		TEXT("WallRun")};
	static_assert(UE_ARRAY_COUNT(Names) == USvFigureAnim::ClipCount);

	/// The paces the clips were made at, by the metre a second (tools/blender: motion.py, moves.py).
	constexpr double MadeAt[] = {0.0, 1.4, 5.18, 7.97};
	constexpr double FullWalkAt = 0.7;   // Below this the stride fades into standing.
	constexpr double WalkEnds = 2.6;     // A stroll is 2.2, a run 4.5 and a sprint 6.2.
	constexpr double RunBegins = 3.6;
	constexpr double RunEnds = 5.0;
	constexpr double SprintBegins = 6.0;
	constexpr double BlendPerSecond = 7.0;
	constexpr double LetGoPerSecond = 8.0;
	/// The left arm and the right, from the shoulder down.
	const FName Arms[2][3] = {{TEXT("Shoulder0"), TEXT("Elbow0"), TEXT("Hand0")}, {TEXT("Shoulder1"), TEXT("Elbow1"), TEXT("Hand1")}};

	double Between(double From, double To, double At) { return FMath::Clamp((At - From) / (To - From), 0.0, 1.0); }

	/// Lives on the animation thread: takes what it needs from the instance once a frame.
	struct FSvFigureProxy : public FAnimInstanceProxy
	{
		explicit FSvFigureProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

		virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
		{
			FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
			const USvFigureAnim* Figure = CastChecked<USvFigureAnim>(Instance);
			for (int32 I = 0; I < USvFigureAnim::ClipCount; ++I)
			{
				Clips[I] = Figure->Clips.IsValidIndex(I) ? Figure->Clips[I] : nullptr;
			}
			Pace = Figure->Pace;
			Act = Figure->Act;
			Part = Figure->Part;
			const FTransform Stands = Figure->GetSkelMeshComponent()->GetComponentTransform();
			const double Holds[] = {Figure->Hands.left_holds, Figure->Hands.right_holds};
			const sv::Vec3 Places[] = {Figure->Hands.left, Figure->Hands.right};
			for (int32 Side = 0; Side < 2; ++Side)
			{
				// A hand that has let go comes off the wall and does not jump off it.
				Firm[Side] = FMath::Max(Holds[Side], Firm[Side] - DeltaSeconds * LetGoPerSecond);
				if (Holds[Side] > 0.0)
				{
					Place[Side] = SvSpace::ToUnreal(Places[Side]);
				}
				Goal[Side] = Stands.InverseTransformPosition(Place[Side]);
			}
		}

		virtual void Update(float DeltaSeconds) override
		{
			double Wanted[USvFigureAnim::ClipCount] = {};
			Choose(Wanted);
			for (int32 I = 0; I < USvFigureAnim::ClipCount; ++I)
			{
				Weight[I] = FMath::FInterpConstantTo(Weight[I], Wanted[I], DeltaSeconds, BlendPerSecond);
				if (Clips[I] == nullptr || I >= Climb)
				{
					continue;
				}
				// The feet must cover the ground the body does.
				const double By = I == Idle ? DeltaSeconds : DeltaSeconds * FMath::Max(Pace, 0.5) / MadeAt[I];
				Phase[I] = FMath::Frac(Phase[I] + By / FMath::Max(double(Clips[I]->GetPlayLength()), 0.01));
			}
		}

		virtual bool Evaluate(FPoseContext& Output) override
		{
			double Sum = 0.0;
			for (int32 I = 0; I < USvFigureAnim::ClipCount; ++I)
			{
				if (Clips[I] == nullptr || Weight[I] <= 0.001)
				{
					continue;
				}
				const bool bFirst = Sum <= 0.0;
				Sum += Weight[I];
				if (bFirst)
				{
					Pose(Output, I);
					continue;
				}
				FPoseContext Before(Output);
				FPoseContext Also(Output);
				Before = Output;
				Pose(Also, I);
				const FAnimationPoseData A(Before);
				const FAnimationPoseData B(Also);
				FAnimationPoseData Out(Output);
				FAnimationRuntime::BlendTwoPosesTogether(A, B, float(1.0 - Weight[I] / Sum), Out);
			}
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (Firm[Side] > 0.001)
				{
					Reach(Output, Side);
				}
			}
			return Sum > 0.0;
		}

	private:
		void Choose(double (&Wanted)[USvFigureAnim::ClipCount])
		{
			const int32 Doing = Climb + int32(Act) - 1;
			if (Act != sv::figure::Act::None && Clips[Doing] != nullptr)
			{
				Wanted[Doing] = 1.0;
				Phase[Doing] = Part;
				return;
			}
			const double Stride = Between(0.0, FullWalkAt, Pace);
			const double Running = Clips[Run] != nullptr ? Between(WalkEnds, RunBegins, Pace) : 0.0;
			const double Sprinting = Clips[Sprint] != nullptr ? Between(RunEnds, SprintBegins, Pace) : 0.0;
			Wanted[Idle] = 1.0 - Stride;
			Wanted[Walk] = Stride * (1.0 - Running);
			Wanted[Run] = Running * (1.0 - Sprinting);
			Wanted[Sprint] = Sprinting;
		}

		/// Bends one arm until the wrist is where the hand holds on.
		void Reach(FPoseContext& Output, int32 Side) const
		{
			const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
			FCompactPoseBoneIndex At[3] = {FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE)};
			for (int32 I = 0; I < 3; ++I)
			{
				const int32 Bone = Bones.GetPoseBoneIndexForBoneName(Arms[Side][I]);
				if (Bone == INDEX_NONE)
				{
					return;
				}
				At[I] = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bone));
			}
			FCSPose<FCompactPose> Whole;
			Whole.InitPose(Output.Pose);
			FTransform Shoulder = Whole.GetComponentSpaceTransform(At[0]);
			FTransform Elbow = Whole.GetComponentSpaceTransform(At[1]);
			FTransform Wrist = Whole.GetComponentSpaceTransform(At[2]);
			const FVector To = FMath::Lerp(Wrist.GetLocation(), Goal[Side], Firm[Side]);
			AnimationCore::SolveTwoBoneIK(Shoulder, Elbow, Wrist, Elbow.GetLocation(), To, false, 1.0, 1.0);
			Whole.SetComponentSpaceTransform(At[0], Shoulder);
			Whole.SetComponentSpaceTransform(At[1], Elbow);
			Whole.SetComponentSpaceTransform(At[2], Wrist);
			FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Whole), Output.Pose);
		}

		void Pose(FPoseContext& Into, int32 I) const
		{
			FAnimationPoseData Data(Into);
			Clips[I]->GetAnimationPose(Data, FAnimExtractContext(Phase[I] * Clips[I]->GetPlayLength()));
		}

		const UAnimSequence* Clips[USvFigureAnim::ClipCount] = {};
		double Weight[USvFigureAnim::ClipCount] = {1.0};
		double Phase[USvFigureAnim::ClipCount] = {};
		FVector Place[2] = {FVector::ZeroVector, FVector::ZeroVector};
		FVector Goal[2] = {FVector::ZeroVector, FVector::ZeroVector};
		double Firm[2] = {};
		double Pace = 0.0;
		double Part = 0.0;
		sv::figure::Act Act = sv::figure::Act::None;
	};
}

void USvFigureAnim::Wear(const TMap<FString, UAnimSequence*>& InClips)
{
	Clips.Reset();
	for (const TCHAR* Name : Names)
	{
		Clips.Add(InClips.FindRef(Name));
	}
}

FAnimInstanceProxy* USvFigureAnim::CreateAnimInstanceProxy()
{
	return new FSvFigureProxy(this);
}

#include "SvFigureAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "SvBody.h"
#include "SvEase.h"
#include "SvLimbs.h"
#include "SvSpace.h"

namespace
{
	enum EClip { Idle, Walk, Stroll, Run, Sprint, Climb, TopOut, Vault, Air, Land, Hang, LeapUp, LeapLeft, LeapRight, WallRun, Plunge,
		Kill, Stun, Die, Fall, Rise, Talk, Cough, Roll };
	const TCHAR* const Names[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Stroll"), TEXT("Run"), TEXT("Sprint"), TEXT("Climb"),
		TEXT("TopOut"), TEXT("Vault"), TEXT("Air"), TEXT("Land"), TEXT("Hang"), TEXT("LeapUp"), TEXT("LeapLeft"), TEXT("LeapRight"),
		TEXT("WallRun"), TEXT("Plunge"), TEXT("Kill"), TEXT("Stun"), TEXT("Die"), TEXT("Fall"), TEXT("Rise"), TEXT("Talk"), TEXT("Cough"), TEXT("Roll")};
	static_assert(UE_ARRAY_COUNT(Names) == USvFigureAnim::ClipCount);

	/// The paces the gaits were made at, by the metre a second (tools/blender: motion.py, moves.py),
	/// which are the paces of the game. All of them begin with the left foot furthest ahead.
	constexpr double MadeAt[] = {0.0, 1.4, 2.2, 4.5, 6.2};
	constexpr double Moves = 0.25;           // Below this it stands,
	constexpr double Stops = 0.15;           // and from walking it stands below this,
	constexpr double StopsAfter = 0.09;      // for so many seconds: whoever turns about does not stand.
	constexpr double SlowestStep = 0.45;     // Rounds a second: nobody walks in slow motion.
	constexpr double FeetTogether = 0.20;    // Of a round: where a stride out of standing begins.
	constexpr double PaceHalf = 0.05;        // Seconds; see SvSpring.
	constexpr double MixHalf = 0.11;         // The arms of a stroll are not those of a walk: not in two frames.
	constexpr double GaitHalf = 0.085;
	constexpr double ActHalf = 0.055;
	constexpr double TalkHalf = 0.17;
	constexpr double LeanHalf = 0.09;
	constexpr double LetGoPerSecond = 8.0;
	constexpr double Gravity = 981.0;
	constexpr double LeansIntoTurns = 0.65;  // Of what would balance it: legs do the rest.
	constexpr double LeansIntoPace = 0.35;
	constexpr double MostAside = 0.24;       // Radians.
	constexpr double MostAhead = 0.14;
	constexpr double FaceLeads = 0.10;       // Seconds the face is ahead of a turn.
	constexpr double MostFace = 0.45;
	constexpr double DipHalf = 0.10;
	constexpr double DipsFrom = 150.0;       // Centimetres a second it comes down with, above which the knees give.
	constexpr double DeepestDip = 1000.0;
	constexpr double RollsFrom = 850.0;      // So fast nobody runs on: he goes over his shoulder.
	constexpr double RollsAtPace = 2.5;
	constexpr double RollBegins = 0.10;      // Of the clip, which stands up at its end.
	constexpr double RollEnds = 0.80;
	constexpr double RollTakes = 0.72;       // Seconds.
	constexpr double Jumped = 200.0;         // Centimetres in a frame: put there, not walked.
	constexpr double StepsOver = 55.0;       // How far above and below the ground is looked for.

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
			WantedPace = Figure->Pace;
			Act = Figure->Act;
			Part = Figure->Part;
			const FTransform Here = Figure->GetSkelMeshComponent()->GetComponentTransform();
			Swing(Here, DeltaSeconds);
			Stands = Here;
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
				Ground[Side] = GroundUnder(Figure->GetWorld(), Feet.Seen(Side));
			}
		}

		virtual void Update(float DeltaSeconds) override
		{
			Dt = DeltaSeconds;
			SvSpring::Follow(Pace, PaceSpeed, WantedPace, PaceHalf, Dt);
			SvSpring::Follow(Mix, MixSpeed, WantedPace, MixHalf, Dt);
			int32 Doing = Act == sv::figure::Act::None ? INDEX_NONE : Climb + int32(Act) - 1;
			Land(Doing);
			const bool bActs = Doing != INDEX_NONE && Clips[Doing] != nullptr;
			const bool bWalked = Now == Walk;
			Slow = FMath::Min(Pace, WantedPace) > (bWalked ? Stops : Moves) ? 0.0 : Slow + Dt;
			const int32 Next = bActs ? Doing : Slow <= (bWalked ? StopsAfter : 0.0) ? int32(Walk) : int32(Idle);
			bCut = Next != Now;
			Half = Next == Talk || Now == Talk || Now == Cough ? TalkHalf : bActs || Now >= Climb ? ActHalf : GaitHalf;
			if (bCut && Next == Walk && Now == Idle)
			{
				Phase = FeetTogether;
			}
			Now = Next;
			Weigh();
			if (Now == Walk)
			{
				// One count for every gait, so they are blended foot by foot, and as fast as makes
				// the feet cover the ground the body does.
				double Stride = 0.0;
				for (int32 I = Walk; I <= Sprint; ++I)
				{
					Stride += Clips[I] != nullptr ? Weight[I] * MadeAt[I] * Clips[I]->GetPlayLength() : 0.0;
				}
				Turned = FMath::Max(Pace / FMath::Max(Stride, 0.1), SlowestStep) * Dt;
				Phase = FMath::Frac(Phase + Turned);
			}
			else if (Now == Idle)
			{
				Turned = Clips[Idle] != nullptr ? Dt / Clips[Idle]->GetPlayLength() : 0.0;
				Waited = FMath::Frac(Waited + Turned);
			}
			else
			{
				Turned = 0.0;
			}
			SvSpring::Rest(Dip, DipSpeed, DipHalf, Dt);
			Feet.Update(Dt, Now == Idle, !bActs, Ground, Stands, Dip);
		}

		virtual bool Evaluate(FPoseContext& Output) override
		{
			if (Clips[Now == Walk ? Walk : Now] == nullptr)
			{
				return false;
			}
			Pose(Output, 0.0);
			if (bCut)
			{
				FPoseContext Earlier(Output);
				Pose(Earlier, Turned);
				Ease.Begin(Output.Pose, Earlier.Pose, Half, Dt);
			}
			Ease.Apply(Output.Pose, Dt);
			Lean(Output.Pose);
			Feet.Apply(Output.Pose);
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (Firm[Side] > 0.001)
				{
					FTransform Wrist;
					if (SvLimbs::EndOf(Output.Pose, SvLimbs::Arms[Side], Wrist))
					{
						Wrist.SetLocation(FMath::Lerp(Wrist.GetLocation(), Goal[Side], Firm[Side]));
						SvLimbs::Reach(Output.Pose, SvLimbs::Arms[Side], Wrist, FVector::ZeroVector);
					}
				}
			}
			// Asked twice in one frame, nothing moves on.
			bCut = false;
			Dt = 0.0;
			return true;
		}

	private:
		/// Out of the air the knees give, by how fast it came down; and at a run from high up it
		/// rolls. Drawn only: the rule has it running on at once, and so it does, over the shoulder.
		void Land(int32& Doing)
		{
			const bool bAir = Doing == Air || Doing == Plunge;
			if (bAir)
			{
				Fell = FMath::Max(-Sinks, 0.0);
				Rolling = 0.0;
			}
			else if (bWasAir && Doing == INDEX_NONE)
			{
				DipSpeed = -FMath::Min(FMath::Max(Fell - DipsFrom, 0.0), DeepestDip);
				Rolling = Fell > RollsFrom && WantedPace > RollsAtPace && Clips[Roll] != nullptr ? RollTakes : 0.0;
			}
			bWasAir = bAir;
			Rolling = Doing == INDEX_NONE && WantedPace > Moves ? FMath::Max(Rolling - Dt, 0.0) : 0.0;
			if (Rolling > 0.0)
			{
				Doing = Roll;
				Part = FMath::Lerp(RollEnds, RollBegins, Rolling / RollTakes);
				Dip = DipSpeed = 0.0;
			}
		}

		/// How it is thrown about by its own way: read from where it is drawn, for whoever it is.
		void Swing(const FTransform& Next, double Seconds)
		{
			const FVector Way = Next.GetLocation() - Stands.GetLocation();
			if (Seconds <= 0.0 || Way.Size() > Jumped)
			{
				return;
			}
			Sinks = Way.Z / Seconds;
			const FVector Went = Speed;
			SvSpring::Follow(Speed, SpeedSpeed, Way * FVector(1.0, 1.0, 0.0) / Seconds, PaceHalf, Seconds);
			const FVector Pushed = Next.InverseTransformVectorNoScale((Speed - Went) / Seconds);
			const double Turns = FMath::FindDeltaAngleDegrees(Stands.Rotator().Yaw, Next.Rotator().Yaw) / Seconds;
			const bool bFree = Act == sv::figure::Act::None;
			// Leaning is where the feet go to from under it: against the push of the ground.
			const FVector Wants = !bFree ? FVector::ZeroVector : FVector(
				FMath::Clamp(Pushed.X / Gravity * LeansIntoTurns, -MostAside, MostAside),
				FMath::Clamp(Pushed.Y / Gravity * LeansIntoPace, -MostAhead, MostAhead),
				FMath::Clamp(FMath::DegreesToRadians(Turns) * FaceLeads, -MostFace, MostFace));
			SvSpring::Follow(Leaning, LeaningSpeed, Wants, LeanHalf, Seconds);
		}

		static double GroundUnder(const UWorld* World, const FVector& Foot, double Body)
		{
			FHitResult Hit;
			const FVector From(Foot.X, Foot.Y, Body + StepsOver);
			const bool bHit = World != nullptr && World->LineTraceSingleByChannel(Hit, From, From - FVector(0.0, 0.0, 2.0 * StepsOver), SvWorldChannel);
			return bHit && !Hit.bStartPenetrating && Hit.Normal.Z > 0.6 ? Hit.Location.Z - Body : 0.0;
		}

		double GroundUnder(const UWorld* World, const FVector& Foot) const { return GroundUnder(World, Foot, Stands.GetLocation().Z); }

		void Weigh()
		{
			FMemory::Memzero(Weight);
			int32 Below = Walk;
			for (int32 I = Walk; I <= Sprint; ++I)
			{
				if (Clips[I] == nullptr)
				{
					continue;
				}
				if (Mix <= MadeAt[I] && I > Walk)
				{
					const double Share = FMath::Clamp((Mix - MadeAt[Below]) / (MadeAt[I] - MadeAt[Below]), 0.0, 1.0);
					Weight[Below] = 1.0 - Share;
					Weight[I] = Share;
					return;
				}
				Below = I;
			}
			Weight[Below] = 1.0;
		}

		/// What the figure does now, `Earlier` a share of its clip ago.
		void Pose(FPoseContext& Into, double Earlier) const
		{
			if (Now != Walk)
			{
				Sample(Into, Now, Now == Idle ? FMath::Frac(Waited - Earlier + 1.0) : Part);
				return;
			}
			const double At = FMath::Frac(Phase - Earlier + 1.0);
			double Sum = 0.0;
			for (int32 I = Walk; I <= Sprint; ++I)
			{
				if (Weight[I] <= 0.001)
				{
					continue;
				}
				const bool bFirst = Sum <= 0.0;
				Sum += Weight[I];
				if (bFirst)
				{
					Sample(Into, I, At);
					continue;
				}
				FPoseContext Before(Into);
				FPoseContext Also(Into);
				Before = Into;
				Sample(Also, I, At);
				const FAnimationPoseData A(Before);
				const FAnimationPoseData B(Also);
				FAnimationPoseData Out(Into);
				FAnimationRuntime::BlendTwoPosesTogether(A, B, float(1.0 - Weight[I] / Sum), Out);
			}
		}

		void Sample(FPoseContext& Into, int32 I, double At) const
		{
			FAnimationPoseData Data(Into);
			Clips[I]->GetAnimationPose(Data, FAnimExtractContext(At * Clips[I]->GetPlayLength()));
		}

		void Lean(FCompactPose& Pose) const
		{
			FTransform& Root = Pose[FCompactPoseBoneIndex(0)];
			// The figure looks along its own +y, and its right is +x.
			const FQuat Over = FQuat(FVector::YAxisVector, Leaning.X) * FQuat(FVector::XAxisVector, -Leaning.Y);
			Root.SetRotation(Over * Root.GetRotation());
			Root.SetLocation(Over.RotateVector(Root.GetLocation()));
			const FBoneContainer& Bones = Pose.GetBoneContainer();
			const int32 Neck = Bones.GetPoseBoneIndexForBoneName(TEXT("Neck"));
			if (Neck == INDEX_NONE)
			{
				return;
			}
			const FCompactPoseBoneIndex At = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Neck));
			FQuat Above = FQuat::Identity;
			for (FCompactPoseBoneIndex Bone = Pose.GetParentBoneIndex(At); Bone != INDEX_NONE; Bone = Pose.GetParentBoneIndex(Bone))
			{
				Above = Pose[Bone].GetRotation() * Above;
			}
			// The head stays upright while the body leans, and looks where the turn goes.
			const FQuat Turn = FQuat(FVector::ZAxisVector, Leaning.Z) * FQuat(FVector::YAxisVector, -0.7 * Leaning.X);
			Pose[At].SetRotation(Above.Inverse() * Turn * Above * Pose[At].GetRotation());
		}

		const UAnimSequence* Clips[USvFigureAnim::ClipCount] = {};
		double Weight[USvFigureAnim::ClipCount] = {};
		FSvEase Ease;
		FSvFeet Feet;
		FTransform Stands;
		FVector Speed = FVector::ZeroVector;
		FVector SpeedSpeed = FVector::ZeroVector;
		/// Aside, ahead, and the face round, in radians.
		FVector Leaning = FVector::ZeroVector;
		FVector LeaningSpeed = FVector::ZeroVector;
		FVector Place[2] = {FVector::ZeroVector, FVector::ZeroVector};
		FVector Goal[2] = {FVector::ZeroVector, FVector::ZeroVector};
		double Firm[2] = {};
		double Ground[2] = {};
		double WantedPace = 0.0;
		double Pace = 0.0;
		double PaceSpeed = 0.0;
		double Slow = 1.0;
		/// The pace whose gait it wears.
		double Mix = 0.0;
		double MixSpeed = 0.0;
		double Part = 0.0;
		/// Where in its round every gait is, and where the standing one is in its own.
		double Phase = 0.0;
		double Waited = 0.0;
		double Turned = 0.0;
		double Half = GaitHalf;
		/// Up and down, in centimetres a second, and the last of it before the ground.
		double Sinks = 0.0;
		double Fell = 0.0;
		double Dip = 0.0;
		double DipSpeed = 0.0;
		double Rolling = 0.0;
		bool bWasAir = false;
		double Dt = 0.0;
		/// `Walk` stands for every gait.
		int32 Now = Idle;
		bool bCut = false;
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

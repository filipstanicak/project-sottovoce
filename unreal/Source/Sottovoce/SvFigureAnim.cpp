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
#include "SvBrake.h"
#include "SvEase.h"
#include "SvFingers.h"
#include "SvLimbs.h"
#include "SvSpace.h"
#include "SvSway.h"
#include "SvToes.h"
#include "sv/duel.h"

namespace
{
	enum EClip { Idle, Walk, Stroll, Run, Sprint, Climb, TopOut, Vault, Air, Land, Hang, LeapUp, LeapLeft, LeapRight, WallRun, Plunge,
		Kill, Stun, Die, Fall, Rise, Talk, Cough, Roll, BrakeL, BrakeR,
		/// The kills: what the striker does, and from `Slain` on what is done to somebody, as sv/duel.h counts them.
		Slay, Slain = Slay + sv::duel::kKinds + 1 };
	const TCHAR* const Names[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Stroll"), TEXT("Run"), TEXT("Sprint"), TEXT("Climb"),
		TEXT("TopOut"), TEXT("Vault"), TEXT("Air"), TEXT("Land"), TEXT("Hang"), TEXT("LeapUp"), TEXT("LeapLeft"), TEXT("LeapRight"),
		TEXT("WallRun"), TEXT("Plunge"), TEXT("Kill"), TEXT("Stun"), TEXT("Die"), TEXT("Fall"), TEXT("Rise"), TEXT("Talk"), TEXT("Cough"), TEXT("Roll"),
		TEXT("BrakeL"), TEXT("BrakeR"),
		TEXT("SlayFront"), TEXT("SlayBack"), TEXT("SlayRunFront"), TEXT("SlayRunBack"), TEXT("SlayDown"),
		TEXT("SlainVetraioFront"), TEXT("SlainVetraioBack"), TEXT("SlainVetraioRunFront"), TEXT("SlainVetraioRunBack"), TEXT("SlainLucernaFront"),
		TEXT("SlainLucernaBack"), TEXT("SlainLucernaRunFront"), TEXT("SlainLucernaRunBack"), TEXT("SlainPesatoreFront"), TEXT("SlainPesatoreBack"),
		TEXT("SlainPesatoreRunFront"), TEXT("SlainPesatoreRunBack"), TEXT("SlainCantatriceFront"), TEXT("SlainCantatriceBack"), TEXT("SlainCantatriceRunFront"),
		TEXT("SlainCantatriceRunBack"), TEXT("SlainAnyDown")};
	static_assert(UE_ARRAY_COUNT(Names) == USvFigureAnim::ClipCount);

	/// The paces the gaits were made at, by the metre a second (tools/blender: motion.py, moves.py),
	/// which are the paces of the game. All of them begin with the left foot furthest ahead.
	constexpr double MadeAt[] = {0.0, 1.4, 2.2, 4.5, 6.2};
	constexpr double Moves = 0.25;           // Below this it stands,
	constexpr double Stops = 0.15;           // and from walking it stands below this,
	constexpr double StopsAfter = 0.15;      // for so many seconds: whoever turns about does not stand.
	constexpr double SlowestStep = 0.45;     // Rounds a second: nobody walks in slow motion.
	constexpr double QuickestStep = 2.2;
	constexpr double FeetTogether = 0.20;    // Of a round: where a stride out of standing begins.
	constexpr double PaceHalf = 0.05;        // Seconds; see SvSpring.
	constexpr double MixHalf = 0.11;         // The arms of a stroll are not those of a walk: not in two frames.
	constexpr double RestsHalf = 0.07;
	constexpr double GaitHalf = 0.11;
	constexpr double ActHalf = 0.055;
	constexpr double KillHalf = 0.075;
	constexpr double TalkHalf = 0.17;
	constexpr double LetGoPerSecond = 8.0;
	constexpr double DipHalf = 0.10;
	constexpr double DipsFrom = 150.0;       // Centimetres a second it comes down with, above which the knees give.
	constexpr double DeepestDip = 1000.0;
	constexpr double RollsFrom = 850.0;      // So fast nobody runs on: he goes over his shoulder.
	constexpr double RollsAtPace = 2.5;
	constexpr double RollBegins = 0.10;      // Of the clip, which stands up at its end.
	constexpr double RollEnds = 0.80;
	constexpr double RollTakes = 0.72;       // Seconds.
	constexpr double BrakeHalf = 0.07;       // Into the wide step he is thrown,
	constexpr double RisesHalf = 0.09;       // and out of it he comes by himself.
	constexpr double BracesFar = 24.0;       // Centimetres and radians a foot stays put in it,
	constexpr double BracesTurned = 1.2;
	constexpr double PivotsFar = 34.0;       // and under a body that turns about.
	constexpr double PivotsTurned = 2.2;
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
			Scene = Figure->Scene;
			const FTransform Here = Figure->GetSkelMeshComponent()->GetComponentTransform();
			Sway.Update(Here, Stands, Act == sv::figure::Act::None, Figure->bBowed, DeltaSeconds);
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
			// Slower than any walk, it is partly standing already.
			SvSpring::Follow(Rests, RestsSpeed, 1.0 - FMath::Clamp(WantedPace / MadeAt[Walk], 0.0, 1.0), RestsHalf, Dt);
			int32 Doing = ClipOf();
			Land(Doing);
			const bool bActs = Doing != INDEX_NONE && Clips[Doing] != nullptr;
			const bool bWalked = Now == Walk;
			Slow = FMath::Min(Pace, WantedPace) > (bWalked ? Stops : Moves) ? 0.0 : Slow + Dt;
			const int32 Next = bActs ? Doing : OnFoot(Slow <= (bWalked ? StopsAfter : 0.0) ? int32(Walk) : int32(Idle));
			const bool bBraked = Brakes(Now);
			bCut = Next != Now;
			Half = Next == Talk || Now == Talk || Now == Cough ? TalkHalf : Brakes(Next) ? BrakeHalf : Next >= Slay ? KillHalf : bBraked ? RisesHalf : bActs || Now >= Climb ? ActHalf : GaitHalf;
			if (bCut && Next == Walk && Now == Idle)
			{
				Mix = MadeAt[Walk];
				MixSpeed = RestsSpeed = 0.0;
				Rests = 1.0;
			}
			if (bCut && Next == Walk && (Now == Idle || bBraked))
			{
				Phase = FeetTogether + (Feet.StepsFirst(Stands, Sway.Turning()) == 0 ? 0.5 : 0.0);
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
				// Slower than a walk the steps get shorter and not slower: that is how a body comes to a stand.
				Turned = FMath::Clamp(Pace / FMath::Max(Stride * (1.0 - Rests), 0.1), SlowestStep, QuickestStep) * Dt;
				Phase = FMath::Frac(Phase + Turned);
				Waited = Clips[Idle] != nullptr ? FMath::Frac(Waited + Dt / Clips[Idle]->GetPlayLength()) : 0.0;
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
			Feet.Update(Dt, Now == Idle || Brakes(Now), !bActs, Sway.Goes() > 0.5 * Pace, Ground, Stands, Dip + (bActs ? 0.0 : Sway.Gives()), Stance());
			Fingers.Update(Dt, {Act, Part}, Pace, Firm, Brakes(Now) || Now == Roll);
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
			Sway.Apply(Output.Pose);
			Feet.Apply(Output.Pose);
			Toes.Apply(Output.Pose, Ground, Stands, Now <= Sprint, Dt);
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
			Fingers.Apply(Output.Pose);
			SvLimbs::ShareOut(Output.Pose);
			// Asked twice in one frame, nothing moves on.
			bCut = false;
			Dt = 0.0;
			return true;
		}

	private:
		static bool Brakes(int32 Clip) { return Clip == BrakeL || Clip == BrakeR; }

		int32 ClipOf() const
		{
			using EAct = sv::figure::Act;
			switch (Act)
			{
			case EAct::None: return INDEX_NONE;
			case EAct::Kill: return Slay + (Scene == sv::duel::kDown ? sv::duel::kKinds : Scene % sv::duel::kKinds);
			case EAct::Die: return Slain + Scene;
			default: return Climb + int32(Act) - 1;
			}
		}

		/// Somebody on his own two feet: whether he walks as asked, turns about first, or is being stopped.
		int32 OnFoot(int32 Asked)
		{
			Pivot.Update(Now == Idle, Sway.Way(), Stands.GetRotation().RotateVector(FVector::YAxisVector), Sway.Turning(), Feet.OffFeet(Stands), Dt);
			Brake.Update(WantedPace, Phase, Now == Walk || Brakes(Now), Dt);
			const int32 Braces = Brake.Foot() == 0 ? BrakeL : BrakeR;
			Part = Brake.Is() ? Brake.At() : Part;
			return Brake.Is() && Clips[Braces] != nullptr ? Braces : Pivot.Is() ? int32(Idle) : Asked;
		}

		FSvFeet::FStance Stance() const
		{
			if (Brakes(Now))
			{
				return {BracesFar, BracesTurned, Brake.Foot(), Sway.Way().GetSafeNormal2D() * FSvBrake::Left(WantedPace) * 100.0};
			}
			return Pivot.Is() ? FSvFeet::FStance{PivotsFar, PivotsTurned} : FSvFeet::FStance{};
		}

		/// Out of the air the knees give, by how fast it came down; and at a run from high up it
		/// rolls. Drawn only: the rule has it running on at once, and so it does, over the shoulder.
		void Land(int32& Doing)
		{
			const bool bAir = Doing == Air || Doing == Plunge;
			if (bAir)
			{
				Fell = FMath::Max(-Sway.Rises(), 0.0);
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
					// Eased, or every gait passed on the way down from a run is a jolt in the arms.
					const double Share = FMath::SmoothStep(MadeAt[Below], MadeAt[I], Mix);
					Weight[Below] = 1.0 - Share;
					Weight[I] = Share;
					return;
				}
				Below = I;
			}
			Weight[Below] = 1.0;
		}

		/// `Share` of clip `I` at `At`, over what is there.
		void Over(FPoseContext& Into, int32 I, double At, double Share) const
		{
			FPoseContext Before(Into);
			FPoseContext Also(Into);
			Before = Into;
			Sample(Also, I, At);
			const FAnimationPoseData A(Before);
			const FAnimationPoseData B(Also);
			FAnimationPoseData Out(Into);
			FAnimationRuntime::BlendTwoPosesTogether(A, B, float(1.0 - Share), Out);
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
				Over(Into, I, At, Weight[I] / Sum);
			}
			if (Rests > 0.001 && Clips[Idle] != nullptr)
			{
				Over(Into, Idle, Waited, Rests);
			}
		}

		void Sample(FPoseContext& Into, int32 I, double At) const
		{
			FAnimationPoseData Data(Into);
			Clips[I]->GetAnimationPose(Data, FAnimExtractContext(At * Clips[I]->GetPlayLength()));
		}

		const UAnimSequence* Clips[USvFigureAnim::ClipCount] = {};
		double Weight[USvFigureAnim::ClipCount] = {};
		FSvEase Ease;
		FSvFeet Feet;
		FSvFingers Fingers;
		FSvToes Toes;
		FSvSway Sway;
		FSvBrake Brake;
		FSvPivot Pivot;
		FTransform Stands;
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
		/// How much of it is standing.
		double Rests = 1.0;
		double RestsSpeed = 0.0;
		double Part = 0.0;
		/// Where in its round every gait is, and where the standing one is in its own.
		double Phase = 0.0;
		double Waited = 0.0;
		double Turned = 0.0;
		double Half = GaitHalf;
		/// Centimetres a second downwards, the last of it before the ground.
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
		int32 Scene = 0;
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

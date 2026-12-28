#include "SvFigureAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
	enum EClip { Idle, Walk, Run, Sprint, Climb, TopOut, Vault, Air, Land };
	const TCHAR* const Names[] = {TEXT("Idle"), TEXT("Walk"), TEXT("Run"), TEXT("Sprint"), TEXT("Climb"),
		TEXT("TopOut"), TEXT("Vault"), TEXT("Air"), TEXT("Land")};
	static_assert(UE_ARRAY_COUNT(Names) == USvFigureAnim::ClipCount);

	/// The paces the clips were made at, by the metre a second (tools/blender: motion.py, moves.py).
	constexpr double MadeAt[] = {0.0, 1.4, 5.18, 7.97};
	constexpr double FullWalkAt = 0.7;   // Below this the stride fades into standing.
	constexpr double WalkEnds = 2.6;     // A stroll is 2.2, a run 4.5 and a sprint 6.2.
	constexpr double RunBegins = 3.6;
	constexpr double RunEnds = 5.0;
	constexpr double SprintBegins = 6.0;
	constexpr double BlendPerSecond = 7.0;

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

		void Pose(FPoseContext& Into, int32 I) const
		{
			FAnimationPoseData Data(Into);
			Clips[I]->GetAnimationPose(Data, FAnimExtractContext(Phase[I] * Clips[I]->GetPlayLength()));
		}

		const UAnimSequence* Clips[USvFigureAnim::ClipCount] = {};
		double Weight[USvFigureAnim::ClipCount] = {1.0};
		double Phase[USvFigureAnim::ClipCount] = {};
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

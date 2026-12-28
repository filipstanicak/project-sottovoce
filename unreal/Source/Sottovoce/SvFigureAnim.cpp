#include "SvFigureAnim.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequence.h"
#include "AnimationRuntime.h"

namespace
{
	constexpr double ClipPace = 1.4;     // The recorded walk was set to the crowd's pace.
	constexpr double FullWalkAt = 0.7;   // Below this the stride fades into standing.
	constexpr double BlendPerSecond = 6.0;

	/// Lives on the animation thread: takes what it needs from the instance once a frame.
	struct FSvFigureProxy : public FAnimInstanceProxy
	{
		explicit FSvFigureProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

		virtual void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
		{
			FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
			const USvFigureAnim* Figure = CastChecked<USvFigureAnim>(Instance);
			Idle = Figure->Idle;
			Walk = Figure->Walk;
			Pace = Figure->Pace;
		}

		virtual void Update(float DeltaSeconds) override
		{
			const double Wanted = FMath::Clamp(Pace / FullWalkAt, 0.0, 1.0);
			Stride = FMath::FInterpConstantTo(Stride, Wanted, DeltaSeconds, BlendPerSecond);
			Advance(IdleTime, Idle, DeltaSeconds);
			// The feet must cover the ground the body does.
			Advance(WalkTime, Walk, DeltaSeconds * FMath::Max(Pace, 0.5) / ClipPace);
		}

		virtual bool Evaluate(FPoseContext& Output) override
		{
			if (Idle == nullptr || Walk == nullptr)
			{
				return false;
			}
			if (Stride <= 0.0 || Stride >= 1.0)
			{
				Pose(Output, Stride <= 0.0 ? Idle : Walk, Stride <= 0.0 ? IdleTime : WalkTime);
				return true;
			}
			FPoseContext Standing(Output);
			FPoseContext Walking(Output);
			Pose(Standing, Idle, IdleTime);
			Pose(Walking, Walk, WalkTime);
			const FAnimationPoseData A(Standing);
			const FAnimationPoseData B(Walking);
			FAnimationPoseData Out(Output);
			FAnimationRuntime::BlendTwoPosesTogether(A, B, float(1.0 - Stride), Out);
			return true;
		}

	private:
		static void Advance(double& Time, const UAnimSequence* Clip, double By)
		{
			if (Clip != nullptr && Clip->GetPlayLength() > 0.0f)
			{
				Time = FMath::Fmod(Time + By, double(Clip->GetPlayLength()));
			}
		}

		static void Pose(FPoseContext& Into, const UAnimSequence* Clip, double Time)
		{
			FAnimationPoseData Data(Into);
			Clip->GetAnimationPose(Data, FAnimExtractContext(Time));
		}

		const UAnimSequence* Idle = nullptr;
		const UAnimSequence* Walk = nullptr;
		double Pace = 0.0;
		double Stride = 0.0;
		double IdleTime = 0.0;
		double WalkTime = 0.0;
	};
}

FAnimInstanceProxy* USvFigureAnim::CreateAnimInstanceProxy()
{
	return new FSvFigureProxy(this);
}

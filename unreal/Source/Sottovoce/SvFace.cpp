#include "SvFace.h"

#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace
{
// A lid is down in a third of a blink and takes the rest to come up again. Seconds.
constexpr double Takes = 0.20;
constexpr double DownAfter = 0.35;
// People at rest blink every two to six seconds, and now and then twice.
constexpr double Soonest = 1.8;
constexpr double Latest = 6.0;
constexpr double Twice = 0.15;
// The dead do not quite close their eyes.
constexpr double Dead = 0.72;
constexpr double DeadFrom = 0.55;
// The importer drops the shapes' names but keeps their order: `likeness` in the figure bench.
constexpr int32 Blink = 0;
constexpr int32 Frown = 5;
constexpr int32 Shapes = 8;

void Set(USkeletalMeshComponent& One, int32 Shape, float To) { One.SetMorphTarget(One.GetSkeletalMeshAsset()->GetMorphTargets()[Shape]->GetFName(), To); }
}  // namespace

double FSvFace::Lids(double Now, const sv::figure::Acting& Does)
{
	if (Next < 0.0)
	{
		Next = Now + FMath::FRandRange(0.0, Latest);
	}
	if (Does.act == sv::figure::Act::Die)
	{
		return Dead * FMath::SmoothStep(DeadFrom, 1.0, Does.part);
	}
	const double Part = (Now - Next) / Takes;
	if (Part >= 1.0)
	{
		Next = Now + (FMath::FRand() < Twice ? 0.08 : FMath::FRandRange(Soonest, Latest));
	}
	if (Part <= 0.0 || Part >= 1.0)
	{
		return 0.0;
	}
	return Part < DownAfter ? FMath::SmoothStep(0.0, DownAfter, Part) : 1.0 - FMath::SmoothStep(DownAfter, 1.0, Part);
}

void FSvFace::Update(double Now, const sv::figure::Acting& Does, const TArray<TObjectPtr<USkeletalMeshComponent>>& Parts)
{
	const bool bStrikes = Does.act == sv::figure::Act::Kill || Does.act == sv::figure::Act::Stun;
	const float ToShut = float(Lids(Now, Does)), ToKnit = bStrikes ? float(FMath::Sin(PI * FMath::Clamp(Does.part, 0.0, 1.0))) : 0.0f;
	if (FMath::IsNearlyEqual(ToShut, Shut, 0.004f) && FMath::IsNearlyEqual(ToKnit, Knit, 0.01f))
	{
		return;
	}
	Shut = ToShut;
	Knit = ToKnit;
	for (USkeletalMeshComponent* One : Parts)
	{
		// Shown or not: whoever dies across a square has his eyes shut when somebody walks up to him.
		if (One->GetSkeletalMeshAsset() != nullptr && One->GetSkeletalMeshAsset()->GetMorphTargets().Num() == Shapes)
		{
			Set(*One, Blink, Shut);
			Set(*One, Frown, Knit);
		}
	}
}

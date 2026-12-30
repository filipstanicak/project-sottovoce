#include "SvVeil.h"

#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	constexpr double GoesIn = 0.95;       // Seconds, as measured in the reference,
	constexpr double ComesBackIn = 1.7;   // and the way back.
	constexpr double PalesFrom = 0.30;    // Of the way: the ground is lit first,
	constexpr double PalesTo = 0.85;
	constexpr double RunsFrom = 0.12;     // and out of it the threads run up.
	constexpr double WholeIs = 200.0;     // What tools/unreal/make_hiding.py reads as all of it.
}

void FSvVeil::Update(bool bHidden, double Dt, const TArray<TObjectPtr<USkeletalMeshComponent>>& Parts)
{
	const double Was = Far;
	Far = FMath::FInterpConstantTo(Far, bHidden ? 1.0 : 0.0, Dt, 1.0 / (bHidden ? GoesIn : ComesBackIn));
	if (Far == Was && (Far == 0.0 || Far == 1.0) && !bRuns)
	{
		return;
	}
	const int32 Mark = FMath::RoundToInt32(FMath::SmoothStep(PalesFrom, PalesTo, Far) * WholeIs);
	const bool bWillRun = Far > RunsFrom && Far < 1.0;
	if (bWillRun && !Threads.IsValid())
	{
		Threads.Reset(UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fx/M_Threads.M_Threads")), nullptr));
	}
	for (USkeletalMeshComponent* Part : Parts)
	{
		if ((Mark > 0) != (Marked > 0))
		{
			Part->SetRenderCustomDepth(Mark > 0);
		}
		if (Mark != Marked)
		{
			Part->SetCustomDepthStencilValue(Mark);
		}
		if (bWillRun != bRuns)
		{
			Part->SetOverlayMaterial(bWillRun ? Threads.Get() : nullptr);
		}
	}
	Marked = Mark;
	bRuns = bWillRun;
	if (bRuns)
	{
		Threads->SetScalarParameterValue(TEXT("Runs"), float((Far - RunsFrom) / (1.0 - RunsFrom)));
	}
}

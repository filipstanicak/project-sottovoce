#include "SvNets.h"

#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "SvSpace.h"

namespace
{
	/// Centimetres above and below the ground a net is laid on: a step, and no window sill.
	constexpr double Deep = 45.0;
	constexpr double ComesASecond = 2.5;
}

void USvNets::Show(const std::vector<sv::Net>& Nets, double DeltaSeconds)
{
	while (Drawn.Num() < int32(Nets.size()))
	{
		UDecalComponent* One = NewObject<UDecalComponent>(GetOwner());
		One->SetupAttachment(this);
		One->SetDecalMaterial(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fx/M_Net.M_Net")));
		One->CreateDynamicMaterialInstance();
		One->RegisterComponent();
		Drawn.Add(One);
		There.Add(0.0);
	}
	for (int32 I = 0; I < Drawn.Num(); ++I)
	{
		const bool bThere = I < int32(Nets.size());
		There[I] = FMath::FInterpConstantTo(There[I], bThere ? 1.0 : 0.0, DeltaSeconds, ComesASecond);
		Drawn[I]->SetVisibility(There[I] > 0.0);
		if (bThere)
		{
			const double Wide = Nets[I].radius * 100.0;
			Drawn[I]->SetWorldLocationAndRotation(SvSpace::ToUnreal(Nets[I].at), FRotator(-90.0, 0.0, 0.0));
			Drawn[I]->DecalSize = FVector(Deep, Wide, Wide);
			Drawn[I]->MarkRenderStateDirty();
		}
		if (UMaterialInstanceDynamic* Look = Cast<UMaterialInstanceDynamic>(Drawn[I]->GetDecalMaterial()))
		{
			Look->SetScalarParameterValue(TEXT("There"), float(There[I]));
		}
	}
}

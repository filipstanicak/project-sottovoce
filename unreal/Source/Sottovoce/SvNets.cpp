#include "SvNets.h"

#include "Components/DecalComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "SvEase.h"
#include "SvSpace.h"

namespace
{
	/// Centimetres above and below the ground a net is laid on: a step, and no window sill.
	constexpr double Deep = 45.0;
	constexpr double ComesASecond = 2.5;
	constexpr double WovenWide = 340.0;    // Centimetres: under everybody of the company, and a little further.
	constexpr double LightsIn = 0.18;      // Seconds,
	constexpr double DrawnIn = 0.40;
	constexpr double DarkIn = 0.95;        // before the colour is back.
	constexpr double MiddleHalf = 0.12;
}

UDecalComponent* USvNets::Lay(const TCHAR* Material)
{
	UDecalComponent* One = NewObject<UDecalComponent>(GetOwner());
	One->SetupAttachment(this);
	One->SetDecalMaterial(LoadObject<UMaterialInterface>(nullptr, Material));
	One->CreateDynamicMaterialInstance();
	One->RegisterComponent();
	return One;
}

void USvNets::Show(const std::vector<sv::Net>& Nets, double DeltaSeconds)
{
	while (Drawn.Num() < int32(Nets.size()))
	{
		Drawn.Add(Lay(TEXT("/Game/Fx/M_Net.M_Net")));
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

void USvNets::Weave(const std::vector<sv::Net>& Nets, const FVector& Feet, bool bHidden, double DeltaSeconds)
{
	if (!bHidden && Bright <= 0.0)
	{
		return;
	}
	if (Woven == nullptr)
	{
		Woven = Lay(TEXT("/Game/Fx/M_Woven.M_Woven"));
		Woven->DecalSize = FVector(Deep, WovenWide, WovenWide);
		// Over the honeycomb.
		Woven->SetSortOrder(1);
	}
	FVector Wants = Feet;
	double Nearest = WovenWide;
	for (const sv::Net& Net : Nets)
	{
		const FVector At = SvSpace::ToUnreal(Net.at);
		if (const double Far = FVector::Dist(At, Feet); Far < Nearest)
		{
			Nearest = Far;
			Wants = At;
		}
	}
	if (Bright <= 0.0)
	{
		Middle = Wants;
		MiddleSpeed = FVector::ZeroVector;
		Out = 0.0;
	}
	SvSpring::Follow(Middle, MiddleSpeed, Wants, MiddleHalf, DeltaSeconds);
	Bright = FMath::FInterpConstantTo(Bright, bHidden ? 1.0 : 0.0, DeltaSeconds, 1.0 / (bHidden ? LightsIn : DarkIn));
	Out = FMath::Min(Out + DeltaSeconds / DrawnIn, 1.0);
	Woven->SetVisibility(Bright > 0.0);
	Woven->SetWorldLocationAndRotation(Middle, FRotator(-90.0, 0.0, 0.0));
	if (UMaterialInstanceDynamic* Look = Cast<UMaterialInstanceDynamic>(Woven->GetDecalMaterial()))
	{
		Look->SetScalarParameterValue(TEXT("There"), float(FMath::SmoothStep(0.0, 1.0, Bright)));
		Look->SetScalarParameterValue(TEXT("Drawn"), float(FMath::InterpEaseOut(0.0, 1.0, Out, 2.0)));
	}
}

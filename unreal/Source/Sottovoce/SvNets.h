#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "sv/crowd.h"

#include "SvNets.generated.h"

/// The faint honeycomb on the ground under everybody one can hide among: always there, the same
/// for every player, and under people of the street only (UI_UX_SPEC, "the blend net").
UCLASS()
class USvNets : public USceneComponent
{
	GENERATED_BODY()

public:
	void Show(const std::vector<sv::Net>& Nets, double DeltaSeconds);
	/// Threads of light under one's own company while one is hidden in it, drawn from its middle out.
	/// Without a company, among people who only happen to stand there, they are drawn from `Feet`.
	void Weave(const std::vector<sv::Net>& Nets, const FVector& Feet, bool bHidden, double DeltaSeconds);

private:
	class UDecalComponent* Lay(const TCHAR* Material);

	UPROPERTY()
	TArray<TObjectPtr<class UDecalComponent>> Drawn;
	/// How much of each is there, 0 to 1: a company that sets off takes its net along, one that
	/// breaks up lets it fade.
	TArray<double> There;
	UPROPERTY()
	TObjectPtr<class UDecalComponent> Woven;
	/// How bright, and how far out, 0 to 1 each.
	double Bright = 0.0;
	double Out = 0.0;
	FVector Middle = FVector::ZeroVector;
	FVector MiddleSpeed = FVector::ZeroVector;
};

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

private:
	UPROPERTY()
	TArray<TObjectPtr<class UDecalComponent>> Drawn;
	/// How much of each is there, 0 to 1: a company that sets off takes its net along, one that
	/// breaks up lets it fade.
	TArray<double> There;
};

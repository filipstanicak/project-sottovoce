#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SvFigure.generated.h"

class USkeletalMeshComponent;

/// One figure of the cast, dressed from the content repository: body, face and clothes on one
/// skeleton. Without that repository it is a plain capsule, and the game still runs.
UCLASS()
class USvFigure : public USceneComponent
{
	GENERATED_BODY()

public:
	/// The folder under /Game/Cast, in small letters.
	void Wear(const FString& Who);
	void SetPace(double MetresPerSecond);

private:
	void StandIn();

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
};

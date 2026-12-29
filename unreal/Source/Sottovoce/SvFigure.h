#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "sv/figure.h"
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
	/// What it does with its hands and feet, and how far through it is.
	void SetAct(sv::figure::Act Act, double Part);
	/// In the core's metres.
	void SetHands(const sv::figure::Hands& Hands);
	/// Where a joint of it was last drawn. For measuring.
	FVector Joint(FName Name) const;

private:
	void StandIn();
	class USvFigureAnim* Anim() const;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
};

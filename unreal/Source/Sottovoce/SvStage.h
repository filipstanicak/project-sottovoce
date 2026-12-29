#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "SvStage.generated.h"

class USvFigure;

/// Every figure of the cast in a row, doing every clip one after the other, for looking at them.
/// `-SvStage=<folder>` takes six pictures of each clip and quits. Not in a shipping build.
UCLASS()
class ASvStage : public AActor
{
	GENERATED_BODY()

public:
	ASvStage();
	static bool IsAskedFor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<USvFigure>> Cast;
	UPROPERTY()
	TObjectPtr<class UCameraComponent> Eye;
	double Seconds = 0.0;
	int32 Pictures = 0;
};

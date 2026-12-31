#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SvFilm.h"

#include "SvDuelStage.generated.h"

class USvFigure;

/// Every kill there is, one after the other in one place, for looking at them. `-SvDuel=<folder>`
/// takes each moment twice: as the two of them see it (`_a`) and as somebody across the street does
/// (`_b`), and quits. Not in a shipping build.
UCLASS()
class ASvDuelStage : public AActor
{
	GENERATED_BODY()

public:
	ASvDuelStage();
	static bool IsAskedFor();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void Cast(int32 InScene);

	UPROPERTY()
	TObjectPtr<USvFigure> Striker;
	UPROPERTY()
	TObjectPtr<USvFigure> Struck;
	UPROPERTY()
	TObjectPtr<class UCameraComponent> Eye;
	FSvFilm Film;
	FSvShot Near;
	/// Where the striker of this scene stands, and which way they look.
	FVector From = FVector::ZeroVector;
	double Looks = 0.0;
	int32 Scene = 0;
	int32 Moment = 0;
	/// Frames until the next picture may be taken.
	int32 Waits = 0;
	double Warm = 6.0;
	double Seconds = 0.0;
	/// Of a leap: seconds from the edge to the chest.
	double Whole = 0.0;
};

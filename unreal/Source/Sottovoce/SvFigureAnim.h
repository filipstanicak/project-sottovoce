#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "SvFigureAnim.generated.h"

class UAnimSequence;

/// A figure's pose, READ FROM HOW ITS BODY MOVES and never from who it is: a player and a
/// civilian at one speed stand in one pose, and nothing tells them apart (law 2, clone parity).
UCLASS(Transient, NotBlueprintable)
class USvFigureAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	void Wear(UAnimSequence* InIdle, UAnimSequence* InWalk) { Idle = InIdle; Walk = InWalk; }
	/// Metres a second along the ground.
	void SetPace(double InPace) { Pace = InPace; }

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> Idle;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> Walk;
	double Pace = 0.0;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

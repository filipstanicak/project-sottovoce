#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "sv/figure.h"
#include "SvFigureAnim.generated.h"

class UAnimSequence;

/// A figure's pose, READ FROM HOW ITS BODY MOVES and never from who it is: a player and a
/// civilian at one speed stand in one pose, and nothing tells them apart (law 2, clone parity).
UCLASS(Transient, NotBlueprintable)
class USvFigureAnim : public UAnimInstance
{
	GENERATED_BODY()

public:
	/// By the clip's own name: Idle, Walk, Run, Sprint, Climb, TopOut, Vault, Air, Land. One that
	/// is missing is never asked for, and the figure stands or walks instead.
	void Wear(const TMap<FString, UAnimSequence*>& InClips);
	/// Metres a second along the ground.
	void SetPace(double InPace) { Pace = InPace; }
	void SetAct(sv::figure::Act InAct, double InPart) { Act = InAct; Part = InPart; }

	static constexpr int32 ClipCount = 9;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequence>> Clips;
	double Pace = 0.0;
	double Part = 0.0;
	sv::figure::Act Act = sv::figure::Act::None;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

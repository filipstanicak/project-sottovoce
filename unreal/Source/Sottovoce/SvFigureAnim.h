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
	/// By the clip's own name, as SvFigureAnim.cpp lists them. One that is missing is never asked
	/// for, and the figure stands or walks instead.
	void Wear(const TMap<FString, UAnimSequence*>& InClips);
	/// Metres a second along the ground.
	void SetPace(double InPace) { Pace = InPace; }
	void SetAct(const sv::figure::Acting& Is) { Act = Is.act; Part = Is.part; Scene = Is.scene; }

	/// Head down and shoulders round: see USvFigure::Bow.
	void SetBowed(bool bIs) { bBowed = bIs; }
	void SetHands(const sv::figure::Hands& InHands) { Hands = InHands; }

	static constexpr int32 ClipCount = 63;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UAnimSequence>> Clips;
	double Pace = 0.0;
	bool bBowed = false;
	double Part = 0.0;
	int32 Scene = 0;
	sv::figure::Act Act = sv::figure::Act::None;
	sv::figure::Hands Hands;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};

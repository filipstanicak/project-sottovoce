#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SvVeil.h"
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
	/// The folder under /Game/Cast, in small letters. Somebody of the street brings the plainer
	/// meshes for a distance along, and SeeFrom chooses.
	void Wear(const FString& Who, bool bOfTheStreet = false);
	void TakeOff();
	/// In metres from the eye.
	void SeeFrom(double Metres);
	void SetPace(double MetresPerSecond);
	/// What it does with its hands and feet, and how far through it is.
	void SetAct(sv::figure::Act Act, double Part);
	/// Without colour, on the screen of the player who hides among them and on no other. Once a frame.
	void Hide(bool bIs, double DeltaSeconds) { Veil.Update(bIs, DeltaSeconds, Parts); }
	bool Hidden() const { return Veil.Is(); }
	/// Head down and shoulders round. FOR THE PLAYER'S OWN FIGURE ON THEIR OWN SCREEN ONLY: on anybody
	/// else's it would point out who among a company is no civilian (law 2, clone parity).
	void Bow(bool bIs);
	/// In the core's metres.
	void SetHands(const sv::figure::Hands& Hands);
	/// Where a joint of it was last drawn. For measuring.
	FVector Joint(FName Name) const;

private:
	void StandIn();
	void LetTheClothLie(sv::figure::Act Act, double Part);
	void PutOn(class USkeletalMesh* Mesh, int32 Plainness);
	class USvFigureAnim* Anim() const;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	UPROPERTY()
	TObjectPtr<USceneComponent> Capsule;
	/// Of each part: 0 the full one, 1 and 2 the plainer ones.
	TArray<int32> Plain;
	int32 Shown = 0;
	double Lying = 0.0;
	FSvVeil Veil;
};

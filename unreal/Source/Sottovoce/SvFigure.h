#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "SvFace.h"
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
	void Wear(const FString& InWho, bool bOfTheStreet = false);
	void TakeOff();
	/// In metres from the eye.
	void SeeFrom(double Metres);
	void SetPace(double MetresPerSecond);
	/// What it does with its hands and feet, and how far through it is.
	void SetAct(const sv::figure::Acting& Is);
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
	/// A place on its body, `Off` metres from a joint as that joint is turned now, by its own size.
	FVector On(FName Name, const FVector& Off) const;
	/// The blade in one of its hands, or none. A sword is the one from its own hip, which is gone from there meanwhile.
	void Show(int32 InHand, bool bIs, bool bSword = false);
	bool Armed() const { return Blade != nullptr; }

private:
	void StandIn();
	void LetTheClothLie(const sv::figure::Acting& Does);
	void Forge(int32 InHand);
	void Draw(bool bIs);
	void PutAway();
	void PutOn(class USkeletalMesh* Mesh, int32 Plainness);
	class USvFigureAnim* Anim() const;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	UPROPERTY()
	TObjectPtr<USceneComponent> Capsule;
	/// Made when it is first drawn.
	UPROPERTY()
	TObjectPtr<USceneComponent> Blade;
	int32 BladeIn = INDEX_NONE;
	bool bDrawn = false;
	FString Who;
	/// Of each part: 0 the full one, 1 and 2 the plainer ones.
	TArray<int32> Plain;
	int32 Shown = 0;
	double Lying = 0.0;
	double Sitting = 0.0;
	FSvVeil Veil;
	FSvFace Face;
};

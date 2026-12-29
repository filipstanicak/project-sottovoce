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
	/// The folder under /Game/Cast, in small letters. Somebody of the street brings the plainer
	/// meshes for a distance along, and SeeFrom chooses.
	void Wear(const FString& Who, bool bOfTheStreet = false);
	void TakeOff();
	/// In metres from the eye.
	void SeeFrom(double Metres);
	void SetPace(double MetresPerSecond);
	/// What it does with its hands and feet, and how far through it is.
	void SetAct(sv::figure::Act Act, double Part);
	/// Slightly greyed, for the player who is hidden among them and for nobody else.
	void Grey(bool bIs);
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
	bool bGrey = false;
};

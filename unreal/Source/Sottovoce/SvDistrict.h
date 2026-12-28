#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SvDistrict.generated.h"

/// THE DISTRICT AS THE RULES KNOW IT: the solid boxes of the map table, unseen. What is seen is
/// the level's dressing, which collides with nothing, so a prettier wall never changes a chase.
/// Without a dressed level (a clone of the public repository alone) the boxes show themselves.
UCLASS()
class ASvDistrict : public AActor
{
	GENERATED_BODY()

public:
	ASvDistrict();
	virtual void BeginPlay() override;

	/// What the level builder calls every piece of dressing.
	static const FName DressingTag;

private:
	bool IsDressed() const;
	void LightTheBoxes();

	UPROPERTY()
	TObjectPtr<class UStaticMesh> Cube;
};

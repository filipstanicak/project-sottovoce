#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SvGameMode.generated.h"

/// Puts the district's solid shapes into whatever level was opened, and a pawn on a spawn point.
/// THE MATCH IS NOT HERE YET: phases, contracts and the rest come with step 6 (UNREAL_MIGRATION).
UCLASS()
class ASvGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASvGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};

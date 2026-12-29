#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SvGameMode.generated.h"

/// Puts the district's solid shapes into whatever level was opened, and a pawn on a spawn point.
/// The menus and a match on this machine are ASvHud and ASvMatch; the one over a network is step 6.
UCLASS()
class ASvGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASvGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};

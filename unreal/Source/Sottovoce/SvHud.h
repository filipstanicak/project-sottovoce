#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SvMenu.h"
#include "SvView.h"
#include "SvHud.generated.h"

class ASvMatch;
class UTexture2D;

/// Between the menus, the match and the pawn: opens the one, starts the other and tells the third
/// whether anybody plays. What it shows is drawn by SSvHudView and SSvMenu.
UCLASS()
class ASvHud : public AHUD
{
	GENERATED_BODY()

public:
	ASvHud();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	void Play(uint64 Seed);
	void Open(ESvScreen Which);
	ESvScreen Shown() const;
	ASvMatch* Match() const { return Game; }

private:
	void Asked(ESvAsk What);
	void LoadFaces();
	void TakeHands(bool bMenu);

	UPROPERTY()
	TObjectPtr<ASvMatch> Game;
	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> Cuts;
	FSvFaces Faces;
	FSvReader Reader;
	TSharedPtr<SSvHudView> Instruments;
	TSharedPtr<SSvMenu> Menu;
	bool bToldTheEnd = false;
	bool bMet = false;
};

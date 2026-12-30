#include "SvGameMode.h"

#include "Engine/World.h"
#include "SvDistrict.h"
#include "SvDuelStage.h"
#include "SvHud.h"
#include "SvPawn.h"
#include "SvStage.h"
#include "SvWalkProbe.h"

ASvGameMode::ASvGameMode()
{
	DefaultPawnClass = ASvPawn::StaticClass();
	HUDClass = ASvHud::StaticClass();
}

void ASvGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	GetWorld()->SpawnActor<ASvDistrict>();
#if !UE_BUILD_SHIPPING
	if (ASvStage::IsAskedFor())
	{
		GetWorld()->SpawnActor<ASvStage>();
	}
	if (ASvDuelStage::IsAskedFor())
	{
		GetWorld()->SpawnActor<ASvDuelStage>();
	}
	if (ASvWalkProbe::IsAskedFor())
	{
		GetWorld()->SpawnActor<ASvWalkProbe>();
	}
#endif
}

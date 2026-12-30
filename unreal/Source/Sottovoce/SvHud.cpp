#include "SvHud.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Styling/SlateBrush.h"
#include "SvMatch.h"
#include "SvPawn.h"
#include "SvDuelStage.h"
#include "SvStage.h"
#include "SvWalkProbe.h"
#include "SvWords.h"

ASvHud::ASvHud() { PrimaryActorTick.bCanEverTick = true; }

void ASvHud::LoadFaces()
{
	for (int32 Face = 0; Face < sv::kPersonas; ++Face)
	{
		UTexture2D* Cut = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Ui/face_%s.face_%s"), *ASvMatch::Folder(Face), *ASvMatch::Folder(Face)));
		Cuts.Add(Cut);
		TSharedPtr<FSlateBrush> Brush;
		if (Cut != nullptr)
		{
			Brush = MakeShared<FSlateBrush>();
			Brush->SetResourceObject(Cut);
			Brush->ImageSize = FVector2D(256.0, 256.0);
			Brush->DrawAs = ESlateBrushDrawType::Image;
		}
		Faces.Add(Brush);
	}
}

void ASvHud::BeginPlay()
{
	Super::BeginPlay();
	Game = GetWorld()->SpawnActor<ASvMatch>();
	UGameViewportClient* Screen = GetWorld()->GetGameViewport();
#if !UE_BUILD_SHIPPING
	uint64 Seed = 0;
	const bool bAtOnce = FParse::Value(FCommandLine::Get(), TEXT("SvPlay="), Seed);
	if (ASvStage::IsAskedFor() || ASvDuelStage::IsAskedFor())
	{
		return;
	}
	if (ASvWalkProbe::IsAskedFor() && !bAtOnce && !FParse::Param(FCommandLine::Get(), TEXT("SvMenus")) && !FParse::Param(FCommandLine::Get(), TEXT("SvHands")))
	{
		return;
	}
#endif
	if (Screen == nullptr)
	{
		return;
	}
	// What the engine has to say goes to its log and not over the picture.
	GAreScreenMessagesEnabled = false;
	LoadFaces();
	Instruments = SNew(SSvHudView).View(&Reader.View()).Faces(&Faces);
	Menu = SNew(SSvMenu).View(&Reader.View()).Faces(&Faces).Ask([this](ESvAsk What) { Asked(What); });
	Screen->AddViewportWidgetContent(Instruments.ToSharedRef(), 1);
	Screen->AddViewportWidgetContent(Menu.ToSharedRef(), 2);
	Open(ESvScreen::Main);
#if !UE_BUILD_SHIPPING
	if (bAtOnce)
	{
		Play(Seed);
	}
#endif
}

void ASvHud::EndPlay(const EEndPlayReason::Type Reason)
{
	UGameViewportClient* Screen = GetWorld()->GetGameViewport();
	if (Screen != nullptr && Menu.IsValid())
	{
		Screen->RemoveViewportWidgetContent(Instruments.ToSharedRef());
		Screen->RemoveViewportWidgetContent(Menu.ToSharedRef());
	}
	Super::EndPlay(Reason);
}

void ASvHud::TakeHands(bool bMenu)
{
	APlayerController* Player = GetOwningPlayerController();
	if (Player == nullptr)
	{
		return;
	}
	Player->bShowMouseCursor = bMenu;
	if (bMenu)
	{
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Menu);
		Player->SetInputMode(Mode);
		Player->FlushPressedKeys();
	}
	else
	{
		Player->SetInputMode(FInputModeGameOnly());
	}
}

void ASvHud::Open(ESvScreen Which)
{
	if (!Menu.IsValid())
	{
		return;
	}
	Menu->Open(Which);
	const bool bMenu = Which != ESvScreen::None;
	Game->bWaits = bMenu;
	TakeHands(bMenu);
	if (ASvPawn* Pawn = Cast<ASvPawn>(GetOwningPawn()))
	{
		Pawn->Show(bMenu, Which == ESvScreen::Main);
	}
}

ESvScreen ASvHud::Shown() const { return Menu.IsValid() ? Menu->Shown() : ESvScreen::None; }

void ASvHud::Play(uint64 Seed)
{
	Reader.Forget();
	bToldTheEnd = false;
	int32 Face = FSvSettings::Get().Face;
#if !UE_BUILD_SHIPPING
	FParse::Value(FCommandLine::Get(), TEXT("SvFace="), Face);
#endif
	Game->Begin(Face, Seed);
	Open(ESvScreen::None);
}

void ASvHud::Asked(ESvAsk What)
{
	switch (What)
	{
	case ESvAsk::Play: Play(FPlatformTime::Cycles64()); break;
	case ESvAsk::Resume: Open(ESvScreen::None); break;
	case ESvAsk::Quit: FPlatformMisc::RequestExit(false); break;
	case ESvAsk::Leave:
		Game->End();
		Reader.Forget();
		Open(ESvScreen::Main);
		break;
	case ESvAsk::Look:
		// Out of a match the figure behind the menu is the one the list is on.
		if (ASvPawn* Pawn = Cast<ASvPawn>(GetOwningPawn()); Pawn != nullptr && Game->Round() == nullptr)
		{
			Pawn->Wear(ASvMatch::Folder(Menu->Looked()));
		}
		break;
	}
}

void ASvHud::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* Player = GetOwningPlayerController();
	const ASvPawn* Pawn = Cast<ASvPawn>(GetOwningPawn());
	if (!Menu.IsValid() || Player == nullptr || Pawn == nullptr)
	{
		return;
	}
	if (!bMet)
	{
		// The first menu opened before there was anybody to show.
		bMet = true;
		if (Menu->Shown() == ESvScreen::Main)
		{
			Open(ESvScreen::Main);
			Asked(ESvAsk::Look);
		}
	}
	const bool bPlays = Menu->Shown() == ESvScreen::None;
	if (Game->Round() != nullptr && bPlays)
	{
		Reader.Read(*Game, *Player, Pawn->LooksAt(), DeltaSeconds);
	}
	if (bPlays && Reader.View().Phase == sv::Phase::Results && !bToldTheEnd)
	{
		bToldTheEnd = true;
		Open(ESvScreen::Results);
	}
	else if (bPlays && (Player->WasInputKeyJustPressed(EKeys::Escape) || Player->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)))
	{
		Open(ESvScreen::Pause);
	}
}

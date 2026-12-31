#include "SvStage.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SvFigure.h"
#include "SvMatch.h"
#include "SvSpace.h"
#include "UnrealClient.h"

namespace
{
	/// What is shown, for how long, and at what pace over the ground.
	struct FAct { sv::figure::Act Act; double Takes; double Pace; };
	constexpr FAct Scenes[] = {
		{sv::figure::Act::None, 2.0, 0.0}, {sv::figure::Act::None, 2.0, 1.4}, {sv::figure::Act::None, 1.5, 4.5}, {sv::figure::Act::None, 1.5, 6.2},
		{sv::figure::Act::Talk, 3.0, 0.0}, {sv::figure::Act::Stun, 1.0, 0.0},
		{sv::figure::Act::Fall, 1.2, 0.0}, {sv::figure::Act::Rise, 1.2, 0.0}, {sv::figure::Act::Cough, 1.9, 0.0}, {sv::figure::Act::Climb, 1.2, 0.0},
		{sv::figure::Act::Vault, 0.8, 0.0}, {sv::figure::Act::Hang, 1.0, 0.0},
		{sv::figure::Act::SitDown, 1.0, 0.0}, {sv::figure::Act::Sit, 3.0, 0.0}, {sv::figure::Act::StandUp, 0.8, 0.0}};
	constexpr int32 Each = 6;
	constexpr double Apart = 128.0;
	constexpr double Warm = 6.0;   // Seconds in which the meshes and shaders come.

	FString Folder()
	{
		FString Is;
		FParse::Value(FCommandLine::Get(), TEXT("SvStage="), Is);
		return Is;
	}
}

ASvStage::ASvStage()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
	Eye->SetFieldOfView(76.0f);
}

bool ASvStage::IsAskedFor() { return !Folder().IsEmpty(); }

void ASvStage::BeginPlay()
{
	Super::BeginPlay();
	const FVector Middle = SvSpace::ToUnreal({24.5f, 0.0f, 74.5f});
	for (int32 I = 0; I < sv::kFaces; ++I)
	{
		USvFigure* Figure = NewObject<USvFigure>(this);
		Figure->SetupAttachment(RootComponent);
		Figure->RegisterComponent();
		Figure->Wear(ASvMatch::Folder(I));
		// Half from the side: a fall and a lean are seen there, a face as well.
		Figure->SetWorldLocationAndRotation(Middle + FVector((I - (sv::kFaces - 1) * 0.5) * Apart, 0.0, 0.0), SvSpace::FigureTurn(UE_DOUBLE_PI - 0.9));
		Cast.Add(Figure);
	}
	Eye->SetWorldLocationAndRotation(Middle + FVector(0.0, -780.0, 150.0), FRotator(-6.0, 90.0, 0.0));
}

void ASvStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController(); Player != nullptr && Player->GetViewTarget() != this)
	{
		Player->SetViewTarget(this);
	}
	Seconds += DeltaSeconds;
	double Since = FMath::Max(Seconds - Warm, 0.0);
	int32 Scene = 0;
	while (Scene < UE_ARRAY_COUNT(Scenes) && Since >= Scenes[Scene].Takes)
	{
		Since -= Scenes[Scene++].Takes;
	}
	if (Scene == UE_ARRAY_COUNT(Scenes))
	{
		FPlatformMisc::RequestExit(false);
		return;
	}
	const FAct& Now = Scenes[Scene];
	for (USvFigure* Figure : Cast)
	{
		Figure->SetPace(Now.Pace);
		Figure->SetAct({Now.Act, Since / Now.Takes});
		Figure->SeeFrom(0.0);
	}
	if (Pictures < Scene * Each + 1 + int32(Since / Now.Takes * Each) && Seconds > Warm)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/s_%03d.png"), *Folder(), Pictures++), false, false);
	}
}

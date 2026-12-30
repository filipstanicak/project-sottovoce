#include "SvDuelStage.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SvDuel.h"
#include "SvFigure.h"
#include "SvMatch.h"
#include "SvSpace.h"
#include "UnrealClient.h"
#include "sv/duel.h"

namespace
{
	const sv::Tuning Rules;
	constexpr float Step = 1.0f / 60.0f;
	constexpr double Moments[] = {0.08, 0.35, 0.65, 0.95, 1.12, 1.40, 1.75, 2.10, 2.50};
	const FVector Middle = SvSpace::ToUnreal({26.0f, 0.0f, 68.0f});

	FString Folder()
	{
		FString Is;
		FParse::Value(FCommandLine::Get(), TEXT("SvDuel="), Is);
		return Is;
	}
}

ASvDuelStage::ASvDuelStage()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Eye = CreateDefaultSubobject<UCameraComponent>(TEXT("Eye"));
	Eye->SetupAttachment(RootComponent);
}

bool ASvDuelStage::IsAskedFor() { return !Folder().IsEmpty(); }

void ASvDuelStage::BeginPlay()
{
	Super::BeginPlay();
	for (TObjectPtr<USvFigure>* One : {&Striker, &Struck})
	{
		*One = NewObject<USvFigure>(this);
		(*One)->SetupAttachment(RootComponent);
		(*One)->RegisterComponent();
	}
	FParse::Value(FCommandLine::Get(), TEXT("SvFrom="), Scene);
	Cast(Scene);
}

void ASvDuelStage::Cast(int32 InScene)
{
	const sv::duel::Scene& Is = sv::duel::scene(InScene);
	const int32 Face = InScene == sv::duel::kDown ? 0 : InScene / sv::duel::kKinds;
	// Somebody else every time, and never the child.
	const int32 Other = (Face + 1 + InScene) % (sv::kFaces - 1);
	for (const auto& [Figure, Wears, Yaw, Ahead] : {MakeTuple(Striker.Get(), Face, 0.6, 0.0), MakeTuple(Struck.Get(), Other, 0.6 + Is.looks, double(Is.apart))})
	{
		Figure->TakeOff();
		Figure->Wear(ASvMatch::Folder(Wears));
		const FVector Way = SvSpace::FigureTurn(0.6).RotateVector(FVector::YAxisVector);
		Figure->SetWorldLocationAndRotation(Middle + Way * Ahead * 100.0, SvSpace::FigureTurn(Yaw));
	}
	Film.End();
	Warm = FMath::Max(Warm, 0.5);
	Seconds = 0.0;
	Moment = 0;
	Waits = 0;
}

void ASvDuelStage::Tick(float DeltaSeconds)
{
	Super::Tick(Step);
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController(); Player != nullptr && Player->GetViewTarget() != this)
	{
		Player->SetViewTarget(this);
	}
	Warm -= DeltaSeconds;
	int32 Last = sv::duel::kScenes - 1;
	FParse::Value(FCommandLine::Get(), TEXT("SvTo="), Last);
	if (Waits == 0 && Moment == UE_ARRAY_COUNT(Moments))
	{
		if (Scene == Last)
		{
			FPlatformMisc::RequestExit(false);
			return;
		}
		Cast(++Scene);
	}
	const bool bStill = Waits > 0;
	if (!bStill && Warm < 0.0)
	{
		Seconds += Step;
	}
	const double Takes = Rules.combat.kill_scene_duration;
	const double Part = FMath::Min(Seconds / Takes, 1.0);
	const sv::figure::Acting Does{sv::figure::Act::Kill, Part, 0.0, Scene};
	// First they stand there, as they do in the street.
	Struck->SetAct(Warm < 0.0 ? sv::figure::Acting{sv::figure::Act::Die, Part, 0.0, Scene} : sv::figure::Acting());
	Striker->SetAct(Warm < 0.0 ? Does : sv::figure::Acting());
	SvDuel::Play(*Striker, Struck, Does, Takes);
	Near = Film.Update(*GetWorld(), *Striker, *Struck, SvSpace::FigureTurn(0.6).RotateVector(FVector::YAxisVector), Seconds, {}, bStill ? 0.0 : Step);
	if (!bStill && Warm < 0.0 && Moment < UE_ARRAY_COUNT(Moments) && Seconds >= Moments[Moment])
	{
		Waits = 6;
	}
	// The same moment from the two places, and time stands still for it.
	const bool bNear = Waits > 3 || Waits == 0;
	const FVector Across = Middle + FVector(330.0, -330.0, 160.0);
	Eye->SetWorldLocationAndRotation(bNear ? Near.Eye : Across, ((bNear ? Near.At : Middle + FVector(0.0, 0.0, 75.0)) - (bNear ? Near.Eye : Across)).Rotation());
	Eye->SetFieldOfView(bNear ? 66.0f : 50.0f);
	if (Waits == 4 || Waits == 1)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/d_%02d_%d_%s.png"), *Folder(), Scene, Moment, bNear ? TEXT("a") : TEXT("b")), false, false);
		Moment += bNear ? 0 : 1;
	}
	Waits = FMath::Max(Waits - 1, 0);
}

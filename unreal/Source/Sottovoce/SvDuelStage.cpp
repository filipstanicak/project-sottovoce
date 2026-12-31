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
#include "sv/benches.h"
#include "sv/duel.h"
#include "sv/vetraio.gen.h"

namespace
{
	const sv::Tuning Rules;
	constexpr float Step = 1.0f / 60.0f;
	constexpr double Moments[] = {0.08, 0.35, 0.65, 0.95, 1.12, 1.40, 1.75, 2.10, 2.50};
	/// Of a leap, which begins before its scene does.
	constexpr double InTheAir[] = {-0.55, 0.05, 0.30, 0.55, 0.74, 0.92, 1.12, 1.60, 2.40};
	/// Metres from which it is leapt here: so far behind the one and so far above the other.
	constexpr float Back = 3.6f;
	constexpr float Above = 5.2f;

	bool Leaps(int32 Scene) { return sv::duel::kind_of(Scene) == sv::duel::Kind::Above; }
	const FVector Middle = SvSpace::ToUnreal({26.0f, 0.0f, 68.0f});

	/// Where the striker stands: in the open, or before or behind a bench that is there.
	FVector StandsFor(int32 Scene, double& Yaw)
	{
		Yaw = 0.6;
		if (!sv::duel::on_a_bench(Scene))
		{
			return Middle;
		}
		sv::Benches All;
		All.furnish({std::begin(sv::vetraio::kBenches), std::end(sv::vetraio::kBenches)});
		const sv::Seat& Is = All.seats()[4];
		Yaw = Is.yaw - sv::duel::scene(Scene).looks;
		const sv::Vec3 Way = {float(FMath::Sin(Yaw)), 0.0f, float(FMath::Cos(Yaw))};
		return SvSpace::ToUnreal(Is.at - Way * sv::duel::scene(Scene).apart);
	}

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
	const int32 Face = FMath::Max(sv::duel::face_of(InScene), 0);
	// Somebody else every time, and never the child.
	const int32 Other = (Face + 1 + InScene) % (sv::kFaces - 1);
	From = StandsFor(InScene, Looks);
	for (const auto& [Figure, Wears, Yaw, Ahead] : {MakeTuple(Striker.Get(), Face, Looks, 0.0), MakeTuple(Struck.Get(), Other, Looks + Is.looks, double(Is.apart))})
	{
		Figure->TakeOff();
		Figure->Wear(ASvMatch::Folder(Wears));
		const FVector Way = SvSpace::FigureTurn(Looks).RotateVector(FVector::YAxisVector);
		Figure->SetWorldLocationAndRotation(From + Way * Ahead * 100.0, SvSpace::FigureTurn(Yaw));
	}
	Film.End();
	Warm = FMath::Max(Warm, 0.5);
	Whole = Leaps(InScene) ? double(sv::duel::flight_ticks({0.0f, Above, 0.0f}, {}, true, Rules)) / Rules.net.server_tick : sv::duel::kLands;
	Seconds = sv::duel::kLands - Whole;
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
	const double Part = FMath::Clamp(Seconds / Takes, 0.0, 1.0);
	const bool bLeaps = Leaps(Scene);
	const bool bBegun = Warm < 0.0 && Seconds >= 0.0;
	const sv::figure::Acting Does = bBegun ? sv::figure::Acting{sv::figure::Act::Kill, Part, 0.0, Scene}
		: sv::figure::Acting{bLeaps ? sv::figure::Act::Air : sv::figure::Act::None, 0.5 * (1.0 + Seconds / FMath::Max(Whole - sv::duel::kLands, 0.01)), 0.0, Scene};
	const FVector Way = SvSpace::FigureTurn(Looks).RotateVector(FVector::YAxisVector);
	if (bLeaps)
	{
		const sv::Vec3 To = SvSpace::FromUnreal(Middle);
		const sv::Vec3 Jumps = SvSpace::FromUnreal(Middle - Way * Back * 100.0) + sv::Vec3{0.0f, Above, 0.0f};
		Striker->SetWorldLocation(SvSpace::ToUnreal(sv::duel::flown(Jumps, To, Seconds + Whole - sv::duel::kLands, Whole)));
	}
	// First they stand there, as they do in the street.
	Struck->SetAct(bBegun ? sv::figure::Acting{sv::figure::Act::Die, Part, 0.0, Scene} : sv::figure::Acting{sv::duel::on_a_bench(Scene) ? sv::figure::Act::Sit : sv::figure::Act::None, 0.0});
	Striker->SetAct(Does);
	SvDuel::Play(*Striker, Struck, Does, Takes);
	Near = Film.Update(*GetWorld(), *Striker, *Struck, Way, Seconds, {}, bStill ? 0.0 : Step, sv::duel::kind_of(Scene));
	if (!bStill && Warm < 0.0 && Moment < UE_ARRAY_COUNT(Moments) && Seconds >= (bLeaps ? InTheAir : Moments)[Moment])
	{
		Waits = 6;
	}
	// The same moment from the two places, and time stands still for it.
	const bool bNear = Waits > 3 || Waits == 0;
	// Before a bench, or its back would hide the half of it.
	const FVector Side = sv::duel::on_a_bench(Scene) ? FVector(-300.0, sv::duel::kind_of(Scene) == sv::duel::Kind::Behind ? 420.0 : 230.0, 160.0) : FVector(330.0, -330.0, 160.0);
	const FVector Across = From + Side * (bLeaps ? 1.7 : 1.0);
	Eye->SetWorldLocationAndRotation(bNear ? Near.Eye : Across, ((bNear ? Near.At : From + FVector(0.0, 0.0, bLeaps ? 210.0 : 75.0)) - (bNear ? Near.Eye : Across)).Rotation());
	Eye->SetFieldOfView(bNear ? float(FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Near.Degrees * 0.5)) * 16.0 / 9.0))) : 50.0f);
	if (Waits == 4 || Waits == 1)
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/d_%02d_%d_%s.png"), *Folder(), Scene, Moment, bNear ? TEXT("a") : TEXT("b")), false, false);
		Moment += bNear ? 0 : 1;
	}
	Waits = FMath::Max(Waits - 1, 0);
}

#include "SvPawn.h"

#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SvBody.h"
#include "SvFigure.h"
#include "SvSpace.h"
#include "sv/camera_arm.h"
#include "sv/figure.h"
#include "sv/traversal.h"
#include "sv/vetraio.gen.h"
#include "sv/vetraio_holds.gen.h"

namespace
{
	/// A long frame is caught up with, a stall is not: eight steps is where the reference stops.
	constexpr int32 MostStepsAFrame = 8;
	/// With the camera pushed into its back, a figure would be all there is to see.
	constexpr double ShowFrom = 0.8;
	/// Radians a second. Off a wall and onto it the rule turns a body round at once; a body cannot.
	constexpr double TurnsAt = 12.0;
	const double PitchLimit = sv::deg_to_rad(70.0);

	sv::Vec3 Between(sv::Vec3 A, sv::Vec3 B, double Part) { return A + (B - A) * float(Part); }
}

ASvPawn::ASvPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Figure = CreateDefaultSubobject<USvFigure>(TEXT("Figure"));
	Figure->SetupAttachment(RootComponent);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetUsingAbsoluteLocation(true);
	Camera->SetUsingAbsoluteRotation(true);
	Arm = Tuning.camera.arm_length;
	Fov = sv::gait::wanted_fov(sv::PawnState::Idle, false, false, Tuning.camera);
}

double ASvPawn::StepSeconds() const { return 1.0 / Tuning.net.client_input_rate; }

void ASvPawn::BeginPlay()
{
	Super::BeginPlay();
	// Until personas are dealt; -SvWear=lucerna to look at another.
	FString Who = TEXT("vetraio");
	FParse::Value(FCommandLine::Get(), TEXT("SvWear="), Who);
	Figure->Wear(Who.ToLower());
	SeeThrough = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/World/Mat/SeeThrough.SeeThrough"));
	StandAt(sv::vetraio::kSpawns[0]);
}

void ASvPawn::StandAt(sv::Vec3 Feet)
{
	Now = sv::Pawn();
	Now.position = Feet;
	Now.faces_its_way = !bBareWalls;
	Before = Now;
	Owed = 0.0;
}

void ASvPawn::Step(const sv::Command& Command)
{
	Before = Now;
	if (Now.faces_its_way)
	{
		Now.yaw = sv::gait::turned(Now, Command, StepSeconds(), Tuning.movement);
	}
	Now.probe = bBareWalls ? sv::traversal::look(Now, sv::vetraio::kSolid, Tuning.movement)
		: sv::traversal::look(Now, sv::vetraio::kSolid, sv::vetraio::kHolds, Tuning.movement);
	sv::gait::step(Now, Command, StepSeconds(), Tuning);
	if (!Now.faces_its_way)
	{
		Now.yaw = sv::gait::facing(Now, Command);
	}
	if (!sv::traversal::drives_position(Now.state))
	{
		SvBody::Move(*GetWorld(), Now, StepSeconds());
	}
	Last = Command;
}

void ASvPawn::HoldTheMouse()
{
	APlayerController* Player = GetController<APlayerController>();
	const bool bLetGo = Player->WasInputKeyJustPressed(EKeys::Escape);
	const bool bTake = !bMouseHeld && (Player->WasInputKeyJustPressed(EKeys::LeftMouseButton) || !Player->bShowMouseCursor);
	if (bLetGo)
	{
		Player->SetInputMode(FInputModeGameAndUI());
		Player->bShowMouseCursor = true;
		bMouseHeld = false;
	}
	else if (bTake)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->bShowMouseCursor = false;
		bMouseHeld = true;
	}
}

void ASvPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Player = GetController<APlayerController>();
	if (Player == nullptr)
	{
		return;
	}
	HoldTheMouse();
	if (bMouseHeld)
	{
		Hands.Look(*Player);
	}
	Owed = FMath::Min(Owed + DeltaSeconds, MostStepsAFrame * StepSeconds());
	while (Owed >= StepSeconds())
	{
		Owed -= StepSeconds();
		Step(Script ? Script() : Hands.Sample(*Player, StepSeconds(), Tuning));
	}
	Draw(Owed / StepSeconds(), DeltaSeconds);
}

void ASvPawn::Draw(double Part, double DeltaSeconds)
{
	const sv::Vec3 Feet = Between(Before.position, Now.position, Part);
	const sv::figure::Acting Was = sv::figure::acting(Before, Tuning);
	const sv::figure::Acting Is = sv::figure::acting(Now, Tuning);
	const double Turn = Was.yaw + FMath::FindDeltaAngleRadians(Was.yaw, Is.yaw) * Part;
	const double Most = TurnsAt * DeltaSeconds;
	Facing += FMath::Clamp(FMath::FindDeltaAngleRadians(Facing, Turn), -Most, Most);
	SetActorLocationAndRotation(SvSpace::ToUnreal(Feet), SvSpace::FigureTurn(Facing));
	Figure->SetPace(FMath::Sqrt(FMath::Square(double(Now.velocity.x)) + FMath::Square(double(Now.velocity.z))));
	Figure->SetAct(Is.act, Is.part);
	sv::figure::Hands Reach = sv::figure::hands(Now, Tuning);
	const sv::figure::Hands Reached = sv::figure::hands(Before, Tuning);
	if (Reached.left_holds + Reached.right_holds > 0.0)
	{
		Reach.left = Between(Reached.left, Reach.left, Part);
		Reach.right = Between(Reached.right, Reach.right, Part);
	}
	Figure->SetHands(Reach);
	PlaceCamera(Feet, DeltaSeconds);
	Figure->SetVisibility(Arm > ShowFrom, true);
}

void ASvPawn::PlaceCamera(sv::Vec3 Feet, double DeltaSeconds)
{
	const sv::CameraTuning& T = Tuning.camera;
	const double Pitch = sv::camera_arm::view_pitch(Last.look_pitch, PitchLimit, T);
	const FVector Pivot = SvSpace::ToUnreal(sv::camera_arm::position_at(Feet, Last.look_yaw, Pitch, 0.0, T));
	const FVector Ideal = SvSpace::ToUnreal(sv::camera_arm::position_at(Feet, Last.look_yaw, Pitch, T.arm_length, T));
	FHitResult Hit;
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, Pivot, Ideal, SvWorldChannel);
	const double Wanted = sv::camera_arm::occluded_distance(T.arm_length, bWall ? Hit.Distance / 100.0 : sv::kInf, T);
	Arm = sv::camera_arm::step_distance(Arm, Wanted, DeltaSeconds, T);
	const FVector At = SvSpace::ToUnreal(sv::camera_arm::position_at(Feet, Last.look_yaw, Pitch, Arm, T));
	Camera->SetWorldLocationAndRotation(At, (Pivot - Ideal).Rotation());
	if (SeeThrough != nullptr)
	{
		// Cloth and leaves give way where they hang between the eye and the figure's chest.
		const FVector Chest = SvSpace::ToUnreal(Feet) + FVector(0.0, 0.0, 110.0);
		UKismetMaterialLibrary::SetVectorParameterValue(this, SeeThrough, TEXT("Figure"), FLinearColor(Chest));
	}

	Fov = sv::gait::step_fov(Fov, sv::gait::wanted_fov(Now.state, Last.has(sv::buttons::kScan), false, T), DeltaSeconds, T);
	FVector2D Screen(16.0, 9.0);
	if (const UGameViewportClient* View = GetWorld()->GetGameViewport())
	{
		View->GetViewportSize(Screen);
	}
	// The tunable is the angle from top to bottom; Unreal is told the one from side to side.
	const double Wide = Screen.Y > 0.0 ? Screen.X / Screen.Y : 16.0 / 9.0;
	Camera->SetFieldOfView(float(FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov) * 0.5) * Wide))));
}

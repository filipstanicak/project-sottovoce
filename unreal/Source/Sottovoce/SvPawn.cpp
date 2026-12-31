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
#include "SvEase.h"
#include "SvFigure.h"
#include "SvSpace.h"
#include "sv/camera_arm.h"
#include "sv/figure.h"
#include "sv/follow.h"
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
	constexpr double FacingHalf = 0.03;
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
	Wear(Who.ToLower());
	SeeThrough = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/World/Mat/SeeThrough.SeeThrough"));
	StandAt(sv::vetraio::kSpawns[0]);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("SvPortrait")))
	{
		// Where the sun comes over one shoulder.
		StandAt({24.0f, 0.05f, 41.0f});
		Now.yaw = 0.3;
		Show(true, true);
	}
#endif
}

void ASvPawn::Wear(const FString& Who)
{
	if (Who == Worn)
	{
		return;
	}
	Worn = Who;
	Figure->TakeOff();
	Figure->Wear(Who);
}

void ASvPawn::Show(bool bInMenu, bool bFromTheFront)
{
	bMenu = bInMenu;
	bFace = bFromTheFront;
	Shown = 0.0;
}

void ASvPawn::Carry(sv::Vec3 From, const sv::Figure& Body, double Part)
{
	bCarried = true;
	CarriedPart = Part;
	Before.position = From;
	Now.position = Body.at;
	Before.yaw = Now.yaw;
	Now.yaw = Body.yaw;
	const sv::Vec3 Way = {float(FMath::Sin(Body.yaw)), 0.0f, float(FMath::Cos(Body.yaw))};
	Now.velocity = Way * float(Body.pace);
	// The eye comes after the body, as a player's would; -SvAside looks at a blow from the side.
	const double Aside = FParse::Param(FCommandLine::Get(), TEXT("SvAside")) ? UE_DOUBLE_HALF_PI : 0.0;
	Last.look_yaw = FMath::UnwindRadians(Last.look_yaw + FMath::FindDeltaAngleRadians(Last.look_yaw, Body.yaw + Aside) * 0.04);
}

void ASvPawn::StandAt(sv::Vec3 Feet)
{
	Now = sv::Pawn();
	Now.position = Feet;
	Now.faces_its_way = !bBareWalls;
	Before = Now;
	Owed = 0.0;
}

void ASvPawn::Hold(const FHeld& How)
{
	if (How.Seconds > 0.0 && sv::traversal::drives_position(Now.state))
	{
		// Off the wall and down to whom it strikes.
		Now.state = sv::PawnState::Idle;
		Now.velocity = {};
	}
	Held = How;
}

void ASvPawn::Step(const sv::Command& Asked)
{
	Before = Now;
	sv::Command Command = Asked;
	bHandsOn = sv::follow::hands_on(Asked);
	if (Led && (bLedOn || !bHandsOn))
	{
		Command = sv::follow::steer(Asked, Now.position, *Led, LedFor, Tuning);
	}
	LedFor += StepSeconds();
	if (Held.bHeld)
	{
		Command.right = Command.ahead = 0.0;
		Command.buttons &= sv::buttons::kScan;
		if (Held.Seconds > 0.0)
		{
			Now.position = Between(Now.position, Held.To, FMath::Min(StepSeconds() / Held.Seconds, 1.0));
			Held.Seconds -= StepSeconds();
		}
		Now.yaw = Held.Looks.yaw;
		if (Held.bFlies)
		{
			Now.velocity = {};
			Last = Command;
			return;
		}
	}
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
	if (Script && (bMenu || bCarried))
	{
		Script();   // It is what counts the time.
	}
	if (bMenu)
	{
		bMouseHeld = false;
		Draw(1.0, DeltaSeconds);
		return;
	}
	if (bCarried)
	{
		Draw(CarriedPart, DeltaSeconds);
		return;
	}
	HoldTheMouse();
	if (bMouseHeld)
	{
		Hands.Look(*Player, DeltaSeconds, Tuning);
	}
	Owed = FMath::Min(Owed + DeltaSeconds, MostStepsAFrame * StepSeconds());
	while (Owed >= StepSeconds())
	{
		Owed -= StepSeconds();
		Step(Script ? Script() : Hands.Sample(*Player, StepSeconds(), Tuning));
	}
	if (!Script)
	{
		Looks = Hands.LooksAt();
		LooksUp = Hands.LooksUp();
	}
	Draw(Owed / StepSeconds(), DeltaSeconds);
}

void ASvPawn::Draw(double Part, double DeltaSeconds)
{
	if (Script || bCarried || bMenu)
	{
		Looks = Last.look_yaw;
		LooksUp = Last.look_pitch;
	}
	const sv::figure::Acting Was = sv::figure::acting(Before, Tuning);
	const sv::figure::Acting Is = Held.bHeld ? Held.Looks : sv::figure::acting(Now, Tuning);
	const bool bGoes = Is.act == sv::figure::Act::None;
	const sv::Vec3 Feet = SvSpace::FromUnreal(Heft.After(SvSpace::ToUnreal(Between(Before.position, Now.position, Part)), bGoes, DeltaSeconds));
	const double Turn = Was.yaw + FMath::FindDeltaAngleRadians(Was.yaw, Is.yaw) * Part;
	// It begins to turn and it ends turning: at one even rate a body turns like a door.
	const double From = Facing;
	double Off = FMath::FindDeltaAngleRadians(Turn, Facing);
	SvSpring::Rest(Off, FacingSpeed, FacingHalf, DeltaSeconds);
	const double Most = TurnsAt * DeltaSeconds;
	Facing = FMath::UnwindRadians(From + FMath::Clamp(FMath::FindDeltaAngleRadians(From, Turn + Off), -Most, Most));
	SetActorLocationAndRotation(SvSpace::ToUnreal(Feet), SvSpace::FigureTurn(Facing));
	Figure->SetPace(bGoes ? Heft.Pace() : FMath::Sqrt(FMath::Square(double(Now.velocity.x)) + FMath::Square(double(Now.velocity.z))));
	Figure->SetAct(Is);
	sv::figure::Hands Reach = sv::figure::hands(Now, Tuning);
	const sv::figure::Hands Reached = sv::figure::hands(Before, Tuning);
	if (Reached.left_holds + Reached.right_holds > 0.0)
	{
		Reach.left = Between(Reached.left, Reach.left, Part);
		Reach.right = Between(Reached.right, Reach.right, Part);
	}
	if (Is.act != sv::figure::Act::Kill)
	{
		Figure->SetHands(Reach);
	}
	if (bMenu && bFace)
	{
		ShowFace(Feet, DeltaSeconds);
		return;
	}
	PlaceCamera(Feet, DeltaSeconds);
	Figure->SetVisibility(Arm > ShowFrom || Shot, true);
	if (Shot)
	{
		Camera->SetWorldLocationAndRotation(Shot->Eye, (Shot->At - Shot->Eye).Rotation());
		Lens(Shot->Degrees);
	}
}

void ASvPawn::PlaceCamera(sv::Vec3 Feet, double DeltaSeconds)
{
	const sv::CameraTuning& T = Tuning.camera;
	const double Pitch = sv::camera_arm::view_pitch(LooksUp, PitchLimit, T);
	Feet = Trail.After(Feet, DeltaSeconds);
	const FVector Pivot = SvSpace::ToUnreal(sv::camera_arm::position_at(Feet, Looks, Pitch, 0.0, T));
	const FVector Ideal = SvSpace::ToUnreal(sv::camera_arm::position_at(Feet, Looks, Pitch, T.arm_length, T));
	FHitResult Hit;
	const bool bWall = GetWorld()->LineTraceSingleByChannel(Hit, Pivot, Ideal, SvWorldChannel);
	const double Wanted = sv::camera_arm::occluded_distance(T.arm_length, bWall ? Hit.Distance / 100.0 : sv::kInf, T);
	Arm = sv::camera_arm::step_distance(Arm, Wanted, DeltaSeconds, T);
	const FVector At = SvSpace::ToUnreal(sv::camera_arm::position_at(Feet, Looks, Pitch, Arm, T));
	Camera->SetWorldLocationAndRotation(At, (Pivot - Ideal).Rotation());
	if (SeeThrough != nullptr)
	{
		// Cloth and leaves give way where they hang between the eye and the figure's chest.
		const FVector Chest = SvSpace::ToUnreal(Feet) + FVector(0.0, 0.0, 110.0);
		UKismetMaterialLibrary::SetVectorParameterValue(this, SeeThrough, TEXT("Figure"), FLinearColor(Chest));
	}

	Fov = sv::gait::step_fov(Fov, sv::gait::wanted_fov(Now.state, Last.has(sv::buttons::kScan), false, T), DeltaSeconds, T);
	Lens(Fov);
}

/// Three steps in front of it and to one side, so that a menu has the other half of the screen.
void ASvPawn::ShowFace(sv::Vec3 Feet, double DeltaSeconds)
{
	Shown += DeltaSeconds;
	const FRotator Turn = SvSpace::FigureTurn(Facing);
	const FVector Ahead = Turn.RotateVector(FVector::YAxisVector);
	const FVector Aside = FVector::CrossProduct(FVector::ZAxisVector, Ahead);
	const FVector Body = SvSpace::ToUnreal(Feet);
	// It breathes a little: a still picture of somebody standing still looks like a photograph.
	const double Sways = FMath::Sin(Shown * 0.35) * 14.0;
	FVector Eye = Body + Ahead * 330.0 + Aside * (-40.0 + Sways) + FVector(0.0, 0.0, 128.0);
	FVector At = Body + Aside * 92.0 + FVector(0.0, 0.0, 100.0);
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("SvPortrait")))
	{
		// For cutting the faces the contract shows: tools/unreal/import_faces.py.
		At = Figure->Joint(TEXT("Neck")) + FVector(0.0, 0.0, 15.0);
		Eye = At + Ahead * 150.0 + Aside * 38.0 + FVector(0.0, 0.0, -14.0);   // From a little below, or a brim hides whose eyes they are.
	}
#endif
	Camera->SetWorldLocationAndRotation(Eye, (At - Eye).Rotation());
	Figure->SetVisibility(true, true);
	Lens(FParse::Param(FCommandLine::Get(), TEXT("SvPortrait")) ? 28.0 : 38.0);
}

void ASvPawn::Lens(double Degrees)
{
	FVector2D Screen(16.0, 9.0);
	if (const UGameViewportClient* View = GetWorld()->GetGameViewport())
	{
		View->GetViewportSize(Screen);
	}
	// The tunable is the angle from top to bottom; Unreal is told the one from side to side.
	const double Wide = Screen.Y > 0.0 ? Screen.X / Screen.Y : 16.0 / 9.0;
	Camera->SetFieldOfView(float(FMath::RadiansToDegrees(2.0 * FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Degrees) * 0.5) * Wide))));
}

void ASvPawn::Hide(bool bIs, double DeltaSeconds)
{
	Figure->Hide(bIs, DeltaSeconds);
	Figure->Bow(bIs);
}

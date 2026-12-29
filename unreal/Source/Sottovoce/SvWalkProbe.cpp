#include "SvWalkProbe.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "SvFigure.h"
#include "SvPawn.h"
#include "UnrealClient.h"

namespace
{
	constexpr int32 Numbers = 5;
	constexpr double BetweenPictures = 2.0;   // -SvEvery= names another number of seconds.

	FString Argument(const TCHAR* Name)
	{
		FString Value;
		FParse::Value(FCommandLine::Get(), Name, Value);
		return Value;
	}
}

ASvWalkProbe::ASvWalkProbe() { PrimaryActorTick.bCanEverTick = true; }

bool ASvWalkProbe::IsAskedFor()
{
	return !Argument(TEXT("SvWalk=")).IsEmpty() || FParse::Param(FCommandLine::Get(), TEXT("SvHands"));
}

void ASvWalkProbe::Read()
{
	TArray<FString> Lines;
	FFileHelper::LoadFileToStringArray(Lines, *Argument(TEXT("SvWalk=")));
	for (const FString& Line : Lines)
	{
		TArray<FString> Words;
		const int32 Count = Line.ParseIntoArrayWS(Words);
		if (Count == 4)
		{
			Stands.Add(Asked.Num(), FVector(FCString::Atod(*Words[1]), FCString::Atod(*Words[2]), FCString::Atod(*Words[3])));
		}
		if (Count != Numbers)
		{
			continue;
		}
		for (const FString& Word : Words)
		{
			Asked.Add(FCString::Atod(*Word));
		}
	}
}

void ASvWalkProbe::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	ASvPawn* Pawn = Player != nullptr ? Player->GetPawn<ASvPawn>() : nullptr;
	if (Pawn == nullptr)
	{
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("SvHands")))
	{
		Seconds += DeltaSeconds;
		PressKeys(*Player, *Pawn);
		return;
	}
	if (!bStarted)
	{
		bStarted = true;
		Read();
		Pawn->Script = [this, Pawn] { return Ask(*Pawn); };
		if (!Argument(TEXT("SvPath=")).IsEmpty())
		{
			WalkAtOnce(*Pawn);
		}
	}
	Seconds += DeltaSeconds;
	// The first seconds load and compile; they say nothing about playing.
	if (Seconds > 3.0)
	{
		++Frames;
		Slowest = FMath::Max(Slowest, double(DeltaSeconds));
	}
	const FString Feet = Argument(TEXT("SvFeet="));
	if (!Feet.IsEmpty())
	{
		Watch(*Pawn, DeltaSeconds);
	}
	const FString Folder = Argument(TEXT("SvShots="));
	double Every = BetweenPictures;
	FParse::Value(FCommandLine::Get(), TEXT("SvEvery="), Every);
	if (!Folder.IsEmpty() && Seconds >= (Pictures + 1) * Every)
	{
		++Pictures;
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/walk_%03d.png"), *Folder, Pictures), false, false);
	}
	if (Next >= Asked.Num() && (Folder.IsEmpty() || Seconds > Asked.Num() / Numbers * Pawn->StepSeconds() + 3.0))
	{
		UE_LOG(LogTemp, Display, TEXT("SVWALK %d frames, %.1f ms on average, %.1f ms at worst"), Frames, (Seconds - 3.0) / FMath::Max(Frames, 1) * 1000.0, Slowest * 1000.0);
		if (!Feet.IsEmpty())
		{
			FFileHelper::SaveStringToFile(Seen, *Feet);
		}
		FPlatformMisc::RequestExit(false);
	}
}

void ASvWalkProbe::Watch(const ASvPawn& Pawn, double DeltaSeconds)
{
	const sv::Pawn& S = Pawn.State();
	Seen += FString::Printf(TEXT("%.4f %.3f %d"), Seconds, FMath::Sqrt(FMath::Square(double(S.velocity.x)) + FMath::Square(double(S.velocity.z))), int(S.state));
	for (const TCHAR* Joint : {TEXT("Foot0"), TEXT("Foot1"), TEXT("Hips"), TEXT("Neck"), TEXT("Hand0"), TEXT("Hand1")})
	{
		const FVector At = Pawn.Body().Joint(Joint);
		Seen += FString::Printf(TEXT(" %.2f %.2f %.2f"), At.X, At.Y, At.Z);
	}
	Seen += TEXT("\n");
}

void ASvWalkProbe::PressKeys(APlayerController& Player, const ASvPawn& Pawn)
{
	struct FPress { const TCHAR* Says; FKey Key; EInputEvent Event; float Amount; };
	// One a second, each read a second later: walk, run, let go, tap for a sprint, look, stop.
	static const FPress Presses[] = {
		{TEXT("standing"), EKeys::W, IE_Pressed, 1.0f},
		{TEXT("W: walks"), EKeys::LeftShift, IE_Pressed, 1.0f},
		{TEXT("shift held: runs"), EKeys::LeftShift, IE_Released, 0.0f},
		{TEXT("shift let go: walks"), EKeys::MouseX, IE_Axis, 100.0f},
		{TEXT("mouse 100 right: yaw -0.22"), EKeys::MouseY, IE_Axis, 100.0f},
		{TEXT("mouse 100 up: pitch 0.22"), EKeys::LeftControl, IE_Pressed, 1.0f},
		{TEXT("control: blend-walks"), EKeys::SpaceBar, IE_Pressed, 1.0f},
		{TEXT("space: hopped and landed"), EKeys::LeftControl, IE_Released, 0.0f},
		{TEXT("control let go: walks"), EKeys::W, IE_Released, 0.0f},
		{TEXT("W let go: stands"), EKeys::Gamepad_LeftY, IE_Axis, 1.0f},
		{TEXT("pad stick full: walks"), EKeys::Gamepad_LeftY, IE_Axis, 0.25f},
		{TEXT("pad stick a little: blend"), EKeys::Gamepad_LeftY, IE_Axis, 0.0f},
		{TEXT("pad stick home: stands"), EKeys::Gamepad_RightX, IE_Axis, 1.0f},
		{TEXT("pad right stick: turns"), EKeys::Gamepad_RightX, IE_Axis, 0.0f},
		{TEXT("pad right stick home"), EKeys::Escape, IE_Pressed, 1.0f},
		{TEXT("escape: mouse free"), EKeys::MouseX, IE_Axis, 100.0f},
		{TEXT("free mouse: same yaw"), EKeys::LeftMouseButton, IE_Pressed, 1.0f},
		{TEXT("click: mouse held"), EKeys::W, IE_Released, 0.0f},
	};
	if (Seconds < Next + 1.0)
	{
		return;
	}
	const sv::Pawn& S = Pawn.State();
	const double Speed = FMath::Sqrt(FMath::Square(double(S.velocity.x)) + FMath::Square(double(S.velocity.z)));
	const sv::Command& Hand = Pawn.LastCommand();
	UE_LOG(LogTemp, Display, TEXT("SVHANDS %-28s state %d, %.2f m/s, yaw %.3f, pitch %.3f, mouse %s"), Presses[Next].Says, int(S.state), Speed, Hand.look_yaw, Hand.look_pitch, Player.bShowMouseCursor ? TEXT("free") : TEXT("held"));
	const FPress& Press = Presses[Next];
	Player.InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Press.Key, Press.Event, Press.Amount, false, 0));
	if (++Next == UE_ARRAY_COUNT(Presses))
	{
		FPlatformMisc::RequestExit(false);
	}
}

sv::Command ASvWalkProbe::Ask(ASvPawn& Pawn)
{
	if (Next + Numbers > Asked.Num())
	{
		return {};
	}
	if (const FVector* Feet = Stands.Find(Next))
	{
		Pawn.StandAt({float(Feet->X), float(Feet->Y), float(Feet->Z)});
	}
	const double* N = &Asked[Next];
	Next += Numbers;
	return {N[0], N[1], N[2], N[3], int(N[4])};
}

void ASvWalkProbe::WalkAtOnce(ASvPawn& Pawn)
{
	Pawn.bBareWalls = true;
	FString Out;
	while (Next < Asked.Num())
	{
		Pawn.Step(Pawn.Script());
		const sv::Pawn& S = Pawn.State();
		Out += FString::Printf(TEXT("%.6f %.6f %.6f %d %d\n"), S.position.x, S.position.y, S.position.z, int(S.state), S.grounded ? 1 : 0);
	}
	FFileHelper::SaveStringToFile(Out, *Argument(TEXT("SvPath=")));
}

#include "SvWalkProbe.h"

#include <cmath>

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "SvFigure.h"
#include "SvHud.h"
#include "SvMatch.h"
#include "SvPawn.h"
#include "SvPresses.h"
#include "UnrealClient.h"
#include "sv/vetraio.gen.h"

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
		if (Count == 2 && Words[0] == TEXT("join"))
		{
			// One step in the middle of a company, on its own feet: as many lines as steps.
			Joins.Add(Asked.Num(), FCString::Atoi(*Words[1]));
			Asked.Append({0.0, 0.01, 0.0, 0.0, 0.0});
		}
		if (Count == 2 && Words[0] == TEXT("strike"))
		{
			// Behind this player, looking at their back, with the hand on the blade.
			Strikes.Add(Asked.Num(), FCString::Atoi(*Words[1]));
			Asked.Append({0.0, 0.0, 0.0, 0.0, 0.0});
		}
		if (Count == 2 && Words[0] == TEXT("bench"))
		{
			// `sit` presses the key; `before` and `behind` stand there of somebody who sits, and strike.
			Pressed.Add(Asked.Num(), Words[1]);
			Asked.Append({0.0, 0.0, 0.0, 0.0, 0.0});
		}
		if (Count == 2 && Words[0] == TEXT("perch"))
		{
			Leaps.Add(Asked.Num(), FCString::Atoi(*Words[1]));
			Asked.Append({0.0, 0.0, 0.0, 0.0, 0.0});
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
	Photograph(Folder);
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

void ASvWalkProbe::Photograph(const FString& Folder)
{
	double Every = BetweenPictures;
	FParse::Value(FCommandLine::Get(), TEXT("SvEvery="), Every);
	double From = 0.0;
	FParse::Value(FCommandLine::Get(), TEXT("SvFrom="), From);
	const bool bWithUi = !Argument(TEXT("SvPlay=")).IsEmpty() || FParse::Param(FCommandLine::Get(), TEXT("SvMenus"));
	const ASvHud* Hud = GetWorld()->GetFirstPlayerController()->GetHUD<ASvHud>();
	const bool bAlways = !FParse::Param(FCommandLine::Get(), TEXT("SvKills"));
	const bool bSees = bAlways || (Hud != nullptr && Hud->Match() != nullptr && Hud->Match()->Filming());
	Waited += GetWorld()->GetDeltaSeconds();
	if (!Folder.IsEmpty() && bSees && Seconds >= From && Waited >= Every)
	{
		Waited = 0.0;
		++Pictures;
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/walk_%03d.png"), *Folder, Pictures), bWithUi, false);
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
	if (Seconds < Next + 1.0)
	{
		return;
	}
	const TConstArrayView<SvPresses::FPress> Presses = SvPresses::All();
	const SvPresses::FPress& Press = Presses[Next];
	const sv::Pawn& S = Pawn.State();
	const double Speed = FMath::Sqrt(FMath::Square(double(S.velocity.x)) + FMath::Square(double(S.velocity.z)));
	const sv::Command& Hand = Pawn.LastCommand();
	const ASvHud* Hud = Player.GetHUD<ASvHud>();
	const sv::Round* Round = Hud->Match()->Round();
	UE_LOG(LogTemp, Display, TEXT("SVHANDS %-28s menu %d, match %d, state %d, %.2f m/s, yaw %.3f, pitch %.3f, mouse %s, smoke %d"), Press.Says, int(Hud->Shown()), Round != nullptr ? 1 + int(Round->phase()) : 0,
		int(S.state), Speed, Hand.look_yaw, Hand.look_pitch, Player.bShowMouseCursor ? TEXT("free") : TEXT("held"), Round != nullptr ? int(Round->clouds().size()) : 0);
	const FString Folder = Argument(TEXT("SvShots="));
	if (!Folder.IsEmpty())
	{
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("%s/walk_%03d.png"), *Folder, Next + 1), true, false);
	}
	SvPresses::Do(Press, Player);
	if (++Next == Presses.Num())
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
	const ASvHud* Hud = GetWorld()->GetFirstPlayerController()->GetHUD<ASvHud>();
	const sv::Round* Round = Hud != nullptr ? Hud->Match()->Round() : nullptr;
	const int32* Joined = Joins.Find(Next);
	if (Joined != nullptr && Round != nullptr && !Round->nets().empty())
	{
		Pawn.StandAt(Round->nets()[size_t(*Joined) % Round->nets().size()].at);
	}
	const int32* Struck = Strikes.Find(Next);
	if (Struck != nullptr && Round != nullptr)
	{
		const sv::Figure& One = Round->player(*Struck).body;
		const sv::Vec3 Looks = {float(FMath::Sin(One.yaw)), 0.0f, float(FMath::Cos(One.yaw))};
		Pawn.StandAt(One.at - Looks * 1.2f);
		Hud->Match()->Kill();
		Next += Numbers;
		return {0.0, 0.0, One.yaw, 0.0, 0};
	}
	if (const int32* Presses = Leaps.Find(Next); Presses != nullptr && Round != nullptr)
	{
		Next += Numbers;
		return Perch(Pawn, *Hud->Match(), *Presses != 0);
	}
	if (const FString* What = Pressed.Find(Next); What != nullptr && Round != nullptr)
	{
		Next += Numbers;
		return AtABench(Pawn, *Hud->Match(), *What);
	}
	const double* N = &Asked[Next];
	Next += Numbers;
	return {N[0], N[1], N[2], N[3], int(N[4])};
}

sv::Command ASvWalkProbe::AtABench(ASvPawn& Pawn, ASvMatch& Match, const FString& What) const
{
	const sv::Round& Round = *Match.Round();
	if (What == TEXT("sit"))
	{
		Match.Sit();
		return {0.0, 0.0, Pawn.State().yaw + UE_DOUBLE_PI, 0.0, 0};
	}
	if (Round.player(sv::kYou).body.doing != sv::Doing::Moves)
	{
		return {};
	}
	for (const sv::Figure& One : Round.people())
	{
		if (One.sitting == sv::Sitting::Sits && One.doing == sv::Doing::Moves && One.face != sv::kFaces - 1)
		{
			const bool bBehind = What == TEXT("behind");
			const sv::Vec3 Looks = {float(FMath::Sin(One.yaw)), 0.0f, float(FMath::Cos(One.yaw))};
			Pawn.StandAt(One.at + Looks * (bBehind ? -1.3f : 1.1f));
			Match.Kill();
			return {0.0, 0.0, bBehind ? One.yaw : One.yaw + UE_DOUBLE_PI, 0.0, 0};
		}
	}
	return {};
}

sv::Command ASvWalkProbe::Perch(ASvPawn& Pawn, ASvMatch& Match, bool bPress) const
{
	const sv::Round& Round = *Match.Round();
	const sv::Player& You = Round.player(sv::kYou);
	if (You.body.doing != sv::Doing::Moves || You.contract == sv::kNobody)
	{
		return {};
	}
	// One's contract if there is a roof near them, and otherwise whoever walks by below one.
	std::vector<sv::Vec3> Below = {Round.player(You.contract).body.at};
	for (const sv::Figure& One : Round.people())
	{
		Below.push_back(One.at);
	}
	sv::Vec3 At = Pawn.State().position;
	sv::Vec3 Prey = Below.front();
	const auto Fits = [&Prey](sv::Vec3 There) { return There.y - Prey.y > 3.1f && There.distance_to(Prey) < 7.6f && std::hypot(There.x - Prey.x, There.z - Prey.z) > 1.2f; };
	for (size_t I = 0; I < Below.size() && !Fits(At); ++I)
	{
		Prey = Below[I];
		for (const sv::Box& Roof : sv::vetraio::kSolid)
		{
			const sv::Vec3 Half = Roof.size * 0.5f;
			const sv::Vec3 Edge = {FMath::Clamp(Prey.x, Roof.at.x - Half.x + 0.1f, Roof.at.x + Half.x - 0.1f), Roof.at.y + Half.y, FMath::Clamp(Prey.z, Roof.at.z - Half.z + 0.1f, Roof.at.z + Half.z - 0.1f)};
			if (!Fits(At) && Fits(Edge) && !sv::covered(sv::vetraio::kSolid, Edge + sv::Vec3{0.0f, 1.0f, 0.0f}))
			{
				At = Edge;
				Pawn.StandAt(At);
			}
		}
	}
	if (bPress)
	{
		Match.Kill();
	}
	return {0.0, 0.0, FMath::Atan2(double(Prey.x - At.x), double(Prey.z - At.z)), -0.6, 0};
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

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "sv/gait.h"
#include "SvWalkProbe.generated.h"

/// Walks the pawn by a list instead of by hand, to MEASURE the build against the other one.
///
///     -SvWalk=<commands> -SvPath=<answers>     every step at once, then quits
///     -SvWalk=<commands> -SvShots=<folder>     as played, a picture every two seconds
///                                              (-SvEvery=<seconds>, the first after -SvFrom=<seconds>)
///
///     -SvWalk=<commands> -SvFeet=<answers>     as played, and where the joints were in every frame
///
///     -SvHands                              presses real keys, turns a real mouse, says what came of it
///
/// The commands are tools/walk_export.gd's: one line a step, and `stand x y z` before a walk. In a match
/// also `join N`, `strike N`, `perch 0` and `perch 1`. Not in a shipping build.
UCLASS()
class ASvWalkProbe : public AActor
{
	GENERATED_BODY()

public:
	ASvWalkProbe();
	static bool IsAskedFor();
	virtual void Tick(float DeltaSeconds) override;

private:
	void Read();
	/// Every so many seconds, into `Folder`. With -SvKills only while a kill is filmed.
	void Photograph(const FString& Folder);
	/// The next command, after standing the pawn where the list says a new walk begins.
	sv::Command Ask(class ASvPawn& Pawn);
	/// The way from a key to a step, which a scripted walk goes round.
	void PressKeys(class APlayerController& Player, const class ASvPawn& Pawn);
	/// The same from a roof.
	sv::Command AtABench(class ASvPawn& Pawn, class ASvMatch& Match, const FString& What) const;
	sv::Command Perch(class ASvPawn& Pawn, class ASvMatch& Match, bool bPress) const;
	void WalkAtOnce(class ASvPawn& Pawn);
	/// Where the feet, the hips and the head were drawn, a line a frame.
	void Watch(const class ASvPawn& Pawn, double DeltaSeconds);

	/// Five numbers a step: right, ahead, yaw, pitch, buttons.
	TArray<double> Asked;
	TMap<int32, FVector> Stands;
	TMap<int32, int32> Joins;
	TMap<int32, int32> Strikes;
	/// On the edge of a roof over somebody, looking down: 0 only so, 1 with the hand on the blade.
	TMap<int32, int32> Leaps;
	TMap<int32, FString> Pressed;
	int32 Next = 0;
	int32 Pictures = 0;
	double Seconds = 0.0;
	double Waited = 0.0;
	int32 Frames = 0;
	double Slowest = 0.0;
	bool bStarted = false;
	FString Seen;
};

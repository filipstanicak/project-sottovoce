#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "sv/round.h"
#include "sv/streets.h"
#include "SvMatch.generated.h"

class ASvPawn;
class USvFigure;

/// A match on this machine: the core's Round at 30 Hz, a figure for everybody in it, and the local
/// pawn's hands and feet told to it. It decides nothing (ADR-0033), and a server takes its place.
UCLASS()
class ASvMatch : public AActor
{
	GENERATED_BODY()

public:
	ASvMatch();
	virtual void Tick(float DeltaSeconds) override;

	void Begin(int32 Face, uint64 Seed);
	/// Everybody goes home.
	void End();
	/// While a menu is open. Nobody else plays here, so the street may wait.
	bool bWaits = false;

	const sv::Round* Round() const { return Now.Get(); }
	const sv::Tuning& Tuning() const { return Rules; }
	/// Where the top of somebody's head is drawn.
	FVector HeadOf(int32 Id) const;
	/// The folder of a face's figure.
	static FString Folder(int32 Face);

private:
	/// Where somebody was a tick ago.
	struct FWas
	{
		sv::Vec3 At;
		double Yaw = 0.0;
	};
	struct FSeen
	{
		TObjectPtr<USvFigure> Figure;
		double Ground = 0.0;
		int32 Face = 0;
	};

	void LayStreets();
	static void StandInTheWay(class UStaticMeshComponent& Thing);
	void TickOnce(ASvPawn& Pawn);
	void Told(ASvPawn& Pawn, const sv::Player& You, bool bWasDead);
	void Draw(double Part, double DeltaSeconds);
	void DrawOne(const sv::Figure& One, double Part, double DeltaSeconds, const FVector& Eye);
	TArray<const sv::Figure*> Everybody() const;
	FSeen& Dress(const sv::Figure& One);
	void DrawClouds();

	TUniquePtr<sv::Streets> Streets;
	TUniquePtr<sv::Round> Now;
	sv::Tuning Rules;
	TMap<int32, FWas> Was;
	TMap<int32, FSeen> Seen;
	UPROPERTY()
	TArray<TObjectPtr<USvFigure>> Figures;
	UPROPERTY()
	TArray<TObjectPtr<class UStaticMeshComponent>> Clouds;
	UPROPERTY()
	TObjectPtr<class USvNets> Nets;
	double Owed = 0.0;
	bool bKill = false;
	bool bStun = false;
	bool bTrick[2] = {};
};

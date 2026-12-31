#include "SvFilm.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "SvBody.h"
#include "SvEase.h"
#include "SvFigure.h"

namespace
{
	constexpr double Lasts = 2.6;            // Seconds, as long as the scenes are.
	struct FRound { double From; double To; };
	constexpr FRound Usual{104.0, 52.0};     // Degrees off the way the striker looks: from the side, and round until the face is there.
	constexpr FRound Falls{40.0, 52.0};      // Nearly from where his face is coming to.
	constexpr FRound AtABench{128.0, 104.0}; // From the street, or those beside him on the bench would sit in between:
	constexpr FRound OverABench{52.0, 34.0}; // it is there on both sides of it.
	constexpr double Far = 200.0;            // Centimetres, while they stand breast to breast,
	constexpr double Farther = 0.42;         // and by so much of what there is between one's head and the other's feet.
	constexpr double Nearest = 95.0;
	constexpr double High = 112.0;           // The eye above the ground, at first
	constexpr double Low = 84.0;             // and at last.
	constexpr double Crown = 44.0;           // Centimetres of head and air above a neck.
	constexpr double Under = 24.0;           // Centimetres of somebody lying, and of ground, below the middle of him.
	constexpr double LiesAt = 40.0;          // Centimetres above the ground is a neck that lies,
	constexpr double StandsAt = 110.0;       // and one that does not yet.
	constexpr double HighForWide = 9.0 / 16.0;
	constexpr double Close = 0.80;           // Of the way back at which both would be in the picture with air round them.
	constexpr double LooksHalf = 0.10;       // Seconds.
	constexpr double LeavesHalf = 0.40;
	constexpr double ReachHalf = 0.16;
	constexpr double Lifts[] = {0.0, 30.0, 60.0, 90.0};   // Centimetres: over a balustrade, a barrel or a table.
	constexpr double Enough = 0.97;          // Of the way: as good as free.
	constexpr double LiftHalf = 0.12;
	constexpr double ComesBackHalf = 0.35;
	constexpr double Lens = 42.0;
	constexpr double Shoulders = 42.0;       // Centimetres round somebody that hide what is behind.
	constexpr double Beside = 95.0;          // Centimetres from the lens that fill it from beside.
	constexpr double Skin = 14.0;            // Off a wall.
	constexpr double WallCosts = 3.0;
	constexpr double LegsCost = 1.5;         // A parapet that hides them from the waist down.
	constexpr double Waist = 55.0;           // Centimetres above the ground.
	constexpr double LensHas = 130.0;
	constexpr double CutsAt = 0.40;          // Seconds into a scene from above: from the one who falls to the one below.
	constexpr double FellHigh = 42.0;        // Centimetres above the ground, and with both feet off it a good way to go.
	constexpr double FellFar = 250.0;
	constexpr double FellLens = 60.0;
	constexpr double LensUntil = 1.15;       // Seconds in at which it is as narrow as ever.
	constexpr double BehindHim = 200.0;      // Centimetres behind and over whoever leaps.
	constexpr double OverHim = 150.0;
	constexpr double BesideHim = 95.0;       // Or his own back would hide whom he falls on.
	constexpr double AloftHalf = 0.09;
	constexpr double CutsFrom = 700.0;       // Centimetres off, one does not fly there.
	const FName Seen[] = {TEXT("Neck"), TEXT("Neck"), TEXT("Hips")};

	/// The middle of what there is to see of the two.
	FVector MiddleOf(const USvFigure& A, const USvFigure& B)
	{
		FVector Sum = FVector::ZeroVector;
		for (const FName Joint : Seen)
		{
			Sum += A.Joint(Joint) + B.Joint(Joint);
		}
		return Sum / (2.0 * UE_ARRAY_COUNT(Seen));
	}

	/// From 0 for somebody upright to 1 for one on the ground.
	double Lies(const USvFigure& Struck, double Ground)
	{
		return 1.0 - FMath::SmoothStep(LiesAt, StandsAt, Struck.Joint(TEXT("Neck")).Z - Ground);
	}

	/// How much of the way from the middle to the eye is free, from 0 to 1.
	double Free(const UWorld& World, const FVector& Middle, const FVector& Eye)
	{
		const FCollisionShape Ball = FCollisionShape::MakeSphere(float(Skin));
		double Is = 1.0;
		for (const ECollisionChannel Channel : {SvWorldChannel, SvThingChannel})
		{
			FHitResult Hit;
			const bool bHit = World.SweepSingleByChannel(Hit, Middle, Eye, FQuat::Identity, Channel, Ball) && !Hit.bStartPenetrating;
			Is = bHit ? FMath::Min(Is, double(Hit.Time)) : Is;
		}
		return Is;
	}
}

FVector FSvFilm::Around(const FVector& Middle, const FVector& Ahead, int32 OnSide, double Seconds) const
{
	const double Part = FMath::SmoothStep(0.0, 1.0, FMath::Min(Seconds / Lasts, 1.0));
	const double Off = FMath::Lerp(Begins, Ends, Part) * OnSide;
	const FVector Way = Ahead.RotateAngleAxis(Off, FVector::ZAxisVector);
	return FVector(Middle.X + Way.X * Reach, Middle.Y + Way.Y * Reach, Floor + FMath::Lerp(bFell ? FellHigh : High, Low, Part));
}

FSvShot FSvFilm::Aloft(const UWorld& World, const USvFigure& Striker, const USvFigure& Struck, const FVector& Ahead, double Dt)
{
	const FVector Hips = Striker.Joint(TEXT("Hips"));
	FVector Wants = Hips - Ahead * BehindHim + FVector(-Ahead.Y, Ahead.X, 0.0) * BesideHim + FVector(0.0, 0.0, OverHim);
	Wants = Hips + (Wants - Hips) * Free(World, Hips, Wants);
	const FVector Down = FMath::Lerp(Hips, Struck.Joint(TEXT("Neck")), 0.6);
	if (!bAloft)
	{
		// Whoever leaps is taken along from where he looks already.
		const APlayerController* Player = World.GetFirstPlayerController();
		const FVector Has = Player != nullptr && Player->PlayerCameraManager != nullptr ? Player->PlayerCameraManager->GetCameraLocation() : Wants;
		Eye = FVector::Dist(Has, Wants) < CutsFrom ? Has : Wants;
		Looks = Down;
		EyeSpeed = LooksSpeed = FVector::ZeroVector;
		bAloft = true;
	}
	SvSpring::Follow(Eye, EyeSpeed, Wants, AloftHalf, Dt);
	SvSpring::Follow(Looks, LooksSpeed, Down, AloftHalf, Dt);
	return {Eye, Looks, FellLens};
}

bool FSvFilm::Over(double Seconds) { return Seconds > Lasts; }

double FSvFilm::Rises(const UWorld& World, const FVector& Middle, const FVector& Eye)
{
	double Best = 0.0;
	double Sees = 0.0;
	for (const double By : Lifts)
	{
		const double Is = Free(World, Middle, Eye + FVector(0.0, 0.0, By));
		if (Is > Sees + 0.05)
		{
			Best = By;
			Sees = Is;
		}
		if (Is >= Enough)
		{
			break;
		}
	}
	return Best;
}

void FSvFilm::Choose(const UWorld& World, const FVector& Middle, const FVector& Ahead, const TArray<FVector>& Others)
{
	double Least = UE_DOUBLE_BIG_NUMBER;
	for (const int32 Way : {1, -1})
	{
		double Costs = 0.0;
		for (double At = 0.0; At <= Lasts; At += Lasts / 4.0)
		{
			FVector There = Around(Middle, Ahead, Way, At);
			There.Z += Rises(World, Middle, There);
			Costs += (1.0 - Free(World, Middle, There)) * WallCosts;
			Costs += (1.0 - Free(World, FVector(Middle.X, Middle.Y, Floor + Waist), There)) * LegsCost;
			for (const FVector& One : Others)
			{
				Costs += FMath::PointDistToSegment(FVector(One.X, One.Y, There.Z), FVector(Middle.X, Middle.Y, There.Z), There) < Shoulders ? 1.0 : 0.0;
			}
		}
		if (Costs < Least)
		{
			Least = Costs;
			Side = Way;
		}
	}
}

FSvShot FSvFilm::Update(const UWorld& World, const USvFigure& Striker, const USvFigure& Struck, const FVector& Ahead, double Seconds, const TArray<FVector>& Others, double Dt, sv::duel::Kind Kind)
{
	const bool bLeaps = Kind == sv::duel::Kind::Above;
	if (bLeaps && Seconds < CutsAt && Side == 0)
	{
		return Aloft(World, Striker, Struck, Ahead, Dt);
	}
	const bool bBegun = Side != 0;
	const bool bOver = Over(Seconds) && bBegun;
	if (bOver)
	{
		// It stays where it is and sinks its look to whoever is left there.
		SvSpring::Follow(Looks, LooksSpeed, (Struck.Joint(TEXT("Neck")) + Struck.Joint(TEXT("Hips"))) * 0.5, LeavesHalf, Dt);
		return {Eye, Looks, Lens};
	}
	FVector Middle = MiddleOf(Striker, Struck);
	// Whoever did it is never seen without his head.
	const double Top = Striker.Joint(TEXT("Neck")).Z + Crown;
	const double Opens = FMath::Tan(FMath::DegreesToRadians(Lens * 0.5));
	Middle.Z = FMath::Max(Middle.Z, Top - Reach * (bBegun ? Arm : 1.0) * Opens);
	if (!bBegun)
	{
		bFell = bLeaps;
		const FRound& Is = bLeaps ? Falls : Kind == sv::duel::Kind::Bench ? AtABench : Kind == sv::duel::Kind::Behind ? OverABench : Usual;
		Begins = Is.From;
		Ends = Is.To;
		Floor = (bLeaps ? Struck : Striker).GetComponentLocation().Z;
		Choose(World, Middle, Ahead, Others);
		Looks = Middle;
		LooksSpeed = FVector::ZeroVector;
		Arm = 1.0;
		Reach = bFell ? FellFar : Far;
		Lift = Rises(World, Middle, Around(Middle, Ahead, Side, 0.0));
		LiftSpeed = 0.0;
	}
	// And once the other lies there, he is seen as whole as the one who stands over him.
	const double Down = Lies(Struck, Floor);
	const double Lowest = FMath::Min(Struck.Joint(TEXT("Neck")).Z, Struck.Joint(TEXT("Hips")).Z) - Under;
	Middle.Z = FMath::Lerp(Middle.Z, (Top + Lowest) * 0.5, Down);
	SvSpring::Follow(Looks, LooksSpeed, Middle, LooksHalf, Dt);
	const double Spread = FMath::Max(FVector::Dist2D(Striker.Joint(TEXT("Hips")), Struck.Joint(TEXT("Neck"))), FVector::Dist2D(Struck.Joint(TEXT("Foot0")), Struck.Joint(TEXT("Neck"))));
	SvSpring::Follow(Reach, ReachSpeed, FMath::Max((bFell ? FellFar : Far) + Farther * Spread, Down * Close * (Top - Lowest) * 0.5 / (Opens * HighForWide)), ReachHalf, Dt);
	FVector Wants = Around(Looks, Ahead, Side, Seconds);
	SvSpring::Follow(Lift, LiftSpeed, Rises(World, Looks, Wants), LiftHalf, Dt);
	Wants.Z += Lift;
	// A wall pushes it nearer at once, and it goes back slowly.
	const double Has = Free(World, Looks, Wants);
	Arm = Has < Arm ? Has : FMath::Lerp(Arm, Has, 1.0 - FMath::Exp2(-Dt / ComesBackHalf));
	Eye = Looks + (Wants - Looks) * FMath::Max(Arm, Nearest / Reach);
	const double Narrow = bFell ? FMath::SmoothStep(CutsAt, LensUntil, Seconds) : 1.0;
	return {Eye, Looks, FMath::Lerp(FellLens, Lens, Narrow)};
}

bool FSvFilm::InTheWay(const FVector& Feet) const
{
	const FVector Here(Feet.X, Feet.Y, Eye.Z);
	return Runs() && (FVector::Dist2D(Feet, Eye) < Beside || FMath::PointDistToSegment(Here, FVector(Looks.X, Looks.Y, Eye.Z), Eye) < Shoulders);
}

bool FSvFilm::AtTheLens(const FVector& Feet) const { return FVector::Dist2D(Feet, Eye) < LensHas; }

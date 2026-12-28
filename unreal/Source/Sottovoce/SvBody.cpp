#include "SvBody.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "SvSpace.h"

namespace
{
	constexpr double Gravity = 9.8;      // The reference build's project setting.
	constexpr double Skin = 0.1;         // Centimetres kept from a surface, so a sweep never starts in it.
	constexpr double SnapDown = 10.0;    // How far a walking pawn is held to the floor below it.
	const double Walkable = FMath::Cos(FMath::DegreesToRadians(45.0));
	/// A walker who meets a wall this squarely stops instead of creeping along it.
	const double Squarely = FMath::Cos(FMath::DegreesToRadians(15.0));

	bool Sweep(const UWorld& World, const FVector& From, const FVector& To, FHitResult& Hit)
	{
		return World.SweepSingleByChannel(Hit, From, To, FQuat::Identity, SvWorldChannel,
			FCollisionShape::MakeCapsule(SvBody::Radius, SvBody::HalfHeight));
	}
}

void SvBody::Move(const UWorld& World, sv::Pawn& Pawn, double Dt)
{
	const FVector Middle(0.0, 0.0, HalfHeight);
	if (!Pawn.grounded)
	{
		Pawn.velocity.y -= float(Gravity * Dt);
	}
	const bool bRising = Pawn.velocity.y > 0.0f;
	const bool bWalking = Pawn.grounded && !bRising;
	FVector At = SvSpace::ToUnreal(Pawn.position) + Middle;
	FVector Speed = SvSpace::ToUnreal(Pawn.velocity);
	FVector Left = Speed * Dt;
	FHitResult Hit;
	const FVector Way = Left.GetSafeNormal2D();
	bool bLanded = false;
	FVector Wall = FVector::ZeroVector;
	for (int32 Turn = 0; Turn < 4 && !Left.IsNearlyZero(); ++Turn)
	{
		if (!Sweep(World, At, At + Left, Hit))
		{
			At += Left;
			break;
		}
		// The body's own, not the box's: at the corner of a house they differ, and the body is round.
		FVector Normal = Hit.Normal;
		At = Hit.Location + Normal * Skin;
		Left *= 1.0 - Hit.Time;
		if (Normal.Z >= Walkable)
		{
			bLanded = true;
		}
		else if (bWalking)
		{
			// A wall is a wall however the capsule's round end meets it: it never lifts a walker.
			Normal = Normal.GetSafeNormal2D();
			// A second wall is a corner, where sliding would only tremble between the two.
			const bool bCorner = !Wall.IsZero() && (Wall | Normal) < Squarely;
			if (bCorner || -(Way | Normal) > Squarely)
			{
				Speed = FVector::ZeroVector;
				break;
			}
			Wall = Normal;
		}
		Left = FVector::VectorPlaneProject(Left, Normal);
		Speed = FVector::VectorPlaneProject(Speed, Normal);
	}
	if (bWalking && !bLanded && Sweep(World, At, At - FVector(0.0, 0.0, SnapDown), Hit) && Hit.Normal.Z >= Walkable)
	{
		At = Hit.Location + FVector(0.0, 0.0, Skin);
		bLanded = true;
	}
	Pawn.velocity = SvSpace::FromUnreal(Speed);
	Pawn.grounded = bLanded && !bRising;
	if (Pawn.grounded)
	{
		Pawn.velocity.y = 0.0f;
	}
	Pawn.position = SvSpace::FromUnreal(At - Middle);
}

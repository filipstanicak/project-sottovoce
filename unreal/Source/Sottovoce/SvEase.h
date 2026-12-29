#pragma once

#include "CoreMinimal.h"
#include "BonePose.h"

/// Something that comes to rest without overshooting, whatever the frame rate. `Half` is how many
/// seconds it takes for half of what is left.
namespace SvSpring
{
	template <typename T>
	void Rest(T& Off, T& Speed, double Half, double Dt)
	{
		const double Y = 2.0 * UE_LN2 / FMath::Max(Half, 0.001);
		const T J = Speed + Off * Y;
		const double E = FMath::Exp(-Y * Dt);
		Off = (Off + J * Dt) * E;
		Speed = (Speed - J * (Y * Dt)) * E;
	}

	template <typename T>
	void Follow(T& At, T& Speed, const T& Goal, double Half, double Dt)
	{
		T Off = At - Goal;
		Rest(Off, Speed, Half, Dt);
		At = Goal + Off;
	}
}

/// FROM ONE MOVEMENT INTO ANOTHER AS A BODY DOES IT. Two poses laid over each other are a third
/// that nobody ever stood in; instead the new movement plays at once, and what the body still has
/// of the old one, its place and its swing, dies away on top of it.
class FSvEase
{
public:
	/// `Next` begins now, `Earlier` is the same movement a frame before: how fast it already goes.
	void Begin(const FCompactPose& Next, const FCompactPose& Earlier, double InHalf, double Dt);
	void Apply(FCompactPose& Pose, double Dt);

private:
	struct FJoint
	{
		FQuat Turn = FQuat::Identity;
		FVector Place = FVector::ZeroVector;
		FVector Spin = FVector::ZeroVector;
		FVector Speed = FVector::ZeroVector;
		FVector TurnOff = FVector::ZeroVector;
		FVector TurnOffSpeed = FVector::ZeroVector;
		FVector PlaceOff = FVector::ZeroVector;
		FVector PlaceOffSpeed = FVector::ZeroVector;
	};
	TArray<FJoint> Joints;
	double Half = 0.1;
};

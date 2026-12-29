#pragma once

#include "CoreMinimal.h"
#include "BonePose.h"

/// Arms and legs that end where they must: a hand on its sill, a foot on the ground it stands on.
namespace SvLimbs
{
	/// The left limb's three joints and the right one's, from the body outwards.
	extern const FName Arms[2][3];
	extern const FName Legs[2][3];

	/// The last joint of a limb in the figure's own space. False on a skeleton without one.
	bool EndOf(const FCompactPose& Pose, const FName (&Limb)[3], FTransform& Out);
	/// Bends the limb until it ends at `To`; the end keeps the turn `To` has. `Pole` is where the
	/// middle joint points, added to where it is.
	void Reach(FCompactPose& Pose, const FName (&Limb)[3], const FTransform& To, const FVector& Pole);
}

/// THE FEET OF SOMEBODY WHO STANDS, STAND. When a walk ends they are where the last stride left
/// them, and come under the body one after the other, by a step; the same when it turns on the
/// spot. On the way they are the clip's own, lifted or lowered to the ground under each.
class FSvFeet
{
public:
	/// The ground under each foot against the ground under the body, and how far the knees give, in
	/// centimetres.
	void Update(double Dt, bool bInStand, bool bInOnGround, const double (&InGround)[2], const FTransform& InStands, double Dip);
	void Apply(FCompactPose& Pose);
	/// Where each foot was last put, in the world.
	const FVector& Seen(int32 Side) const { return Feet[Side].Seen; }

private:
	struct FFoot
	{
		FTransform Held;
		FTransform From;
		FVector Seen = FVector::ZeroVector;
		FQuat SeenTurn = FQuat::Identity;
		FVector Off = FVector::ZeroVector;
		FVector OffSpeed = FVector::ZeroVector;
		double Ground = 0.0;
		double GroundSpeed = 0.0;
		/// Of its step; below nothing while it stands.
		double Step = -1.0;
		double Takes = 0.3;
	};
	FTransform Stand(FFoot& Foot, const FFoot& Other, const FTransform& Wants);

	FFoot Feet[2];
	FTransform Stands;
	double Lowered = 0.0;
	double Dt = 0.0;
	bool bStand = false;
	bool bStood = false;
	bool bOnGround = false;
};

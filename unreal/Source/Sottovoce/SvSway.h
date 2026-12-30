#pragma once

#include "CoreMinimal.h"
#include "BonePose.h"

/// A BODY HAS WEIGHT. The rules set somebody going within a tenth of a second and stop them as
/// soon, and that stays so; what is drawn is a body to which it happens. It leans into its start,
/// leans back against its stop, lies into a turn, and its arms come after. All of it is read from
/// the way it goes, for whoever it is, and at an even pace straight ahead nothing of it is left.
class FSvSway
{
public:
	/// Once a frame: where the figure stands now and stood before, and whether it goes by itself,
	/// and whether it makes itself small.
	void Update(const FTransform& Now, const FTransform& Before, bool bInFree, bool bBows, double Dt);
	/// Bends the pose: the whole body over its feet, the trunk, the arms, and the head last, which
	/// stays level.
	void Apply(FCompactPose& Pose) const;

	/// How far the knees give under a change of pace, in centimetres, never above nothing.
	double Gives() const;
	/// Centimetres a second upwards.
	double Rises() const { return Up; }
	/// Metres a second over the ground.
	double Goes() const { return Speed.Size(); }
	/// The same, with its direction in the world.
	const FVector& Way() const { return Speed; }
	/// Radians a second to its right.
	double Turning() const { return Turns; }

private:
	/// Something hung on something else: comes after it, goes a little past it, comes to rest.
	struct FHung
	{
		FVector At = FVector::ZeroVector;
		FVector Speed = FVector::ZeroVector;
		void Follow(const FVector& Goal, double Swings, double Damped, double Dt);
	};
	/// Over the ground, in metres a second: the feet, the trunk they carry, the arms on that.
	FVector Speed = FVector::ZeroVector;
	FVector SpeedSpeed = FVector::ZeroVector;
	FHung Trunk;
	FHung Arms;
	FQuat Faces = FQuat::Identity;
	double Up = 0.0;
	double Turns = 0.0;
	/// The turn the face is ahead by.
	double Looks = 0.0;
	double LooksSpeed = 0.0;
	/// Radians it bends ahead for turning quickly.
	double Winds = 0.0;
	double WindsSpeed = 0.0;
	/// How far it is bowed, 0 to 1.
	double Bowed = 0.0;
	double BowedSpeed = 0.0;
	double Free = 1.0;
	double FreeSpeed = 0.0;
};

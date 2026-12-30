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
	/// What one joint turns by is spread as in a body: a palm's turn along the forearm, none of it at the
	/// elbow, a trunk's bend over the small of the back, and a raised arm takes its shoulder along. Bones:
	/// tools/unreal/forearm_bones.py, spine_bones.py and shoulder_bones.py; without them it is all in the joint.
	void ShareOut(FCompactPose& Pose);
}

/// THE FEET OF SOMEBODY WHO STANDS, STAND. When a walk ends they are where the last stride left
/// them, and come under the body one after the other, by a step; the same when it turns on the
/// spot. On the way they are the clip's own, lifted or lowered to the ground under each; and one
/// that is down stays where it came down until the clip lifts it, whatever the body does above it.
class FSvFeet
{
public:
	/// How somebody stands: how far, in centimetres and radians, a foot may be from its place before it
	/// steps there, and which foot has yet to come down and how far ahead of the body, if one has.
	struct FStance
	{
		double Far = 5.0;
		double Turned = 0.35;
		int32 Throws = INDEX_NONE;
		FVector Ahead = FVector::ZeroVector;
	};
	/// `bInCovers`: the body goes as fast as its legs do, and is not walking on the spot.
	/// The ground under each foot against the ground under the body, and how far the knees give, in
	/// centimetres.
	void Update(double Dt, bool bInStand, bool bInOnGround, bool bInCovers, const double (&InGround)[2], const FTransform& InStands, double Dip, const FStance& InStance);
	void Apply(FCompactPose& Pose);
	/// Which foot goes first out of standing: the one left behind, else the one on the side it turns to.
	int32 StepsFirst(const FTransform& Body, double TurnsRight) const;
	/// Centimetres from the middle between its feet to the middle of the body.
	double OffFeet(const FTransform& Body) const { return FVector::Dist2D((Feet[0].Seen + Feet[1].Seen) * 0.5, Body.GetLocation()); }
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
		/// Seconds since it was the first to leave a stand; below nothing when it was not.
		double Sets = -1.0;
		/// Centimetres it is held above the ground while it swings.
		double Lift = 0.0;
		double LiftSpeed = 0.0;
		/// On its way: down, and kept there.
		bool bDown = false;
		/// Where the clip had it a frame ago: in the world, and as the figure sees it.
		FVector Clips = FVector::ZeroVector;
		FVector Own = FVector::ZeroVector;
	};
	void Walk(FFoot& Foot, FTransform& At, double Rest);
	FTransform Stand(FFoot& Foot, const FFoot& Other, const FTransform& Wants);

	FFoot Feet[2];
	FStance Stance;
	FTransform Stands;
	double Lowered = 0.0;
	double Dt = 0.0;
	bool bStand = false;
	bool bStood = false;
	bool bOnGround = false;
	bool bCovers = false;
};

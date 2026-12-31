#pragma once

#include "CoreMinimal.h"
#include "sv/duel.h"

class USvFigure;

/// Where one looks from, instead of from behind one's own back.
struct FSvShot
{
	FVector Eye = FVector::ZeroVector;
	FVector At = FVector::ZeroVector;
	/// From top to bottom.
	double Degrees = 40.0;
};

/// THE CAMERA OF A KILL, for the two it is between and for nobody else: close by, no higher than a
/// chest, and slowly round to the face of whoever did it. What it looks at happens in the street as
/// everybody there sees it (ADR-0036); here it is only looked at from nearer. A leap from a roof is
/// followed from behind and above, and then awaited from below, behind whoever it falls on (ADR-0039).
class FSvFilm
{
public:
	/// Once a frame. `Ahead` is the way the striker looks in the scene, `Seconds` how far into it, `Others` where everybody else stands.
	FSvShot Update(const UWorld& World, const USvFigure& Striker, const USvFigure& Struck, const FVector& Ahead, double Seconds, const TArray<FVector>& Others, double Dt, sv::duel::Kind Kind);
	void End() { Side = 0; bAloft = false; }
	bool Runs() const { return Side != 0 || bAloft; }
	/// Once it is over, whoever is left there is looked at, and the other may go.
	static bool Over(double Seconds);
	/// Whether somebody at `Feet` would be all there is to see.
	bool InTheWay(const FVector& Feet) const;
	bool AtTheLens(const FVector& Feet) const;

private:
	/// The side from which more of it is seen: no wall and nobody in between.
	void Choose(const UWorld& World, const FVector& Middle, const FVector& Ahead, const TArray<FVector>& Others);
	/// Around `Middle`, `Seconds` in.
	FVector Around(const FVector& Middle, const FVector& Ahead, int32 OnSide, double Seconds) const;
	/// With whoever leaps, over their shoulder and down.
	FSvShot Aloft(const UWorld& World, const USvFigure& Striker, const USvFigure& Struck, const FVector& Ahead, double Dt);
	/// By how much the eye goes up to see over what is in between, in centimetres.
	static double Rises(const UWorld& World, const FVector& Middle, const FVector& Eye);

	int32 Side = 0;
	bool bAloft = false;
	/// It fell from above: seen from its front and from low down, instead of from the side.
	bool bFell = false;
	/// Degrees off the way the striker looks, at first and at last.
	double Begins = 0.0;
	double Ends = 0.0;
	FVector EyeSpeed = FVector::ZeroVector;
	double Floor = 0.0;
	double Arm = 0.0;
	double Reach = 200.0;
	double ReachSpeed = 0.0;
	double Lift = 0.0;
	double LiftSpeed = 0.0;
	FVector Looks = FVector::ZeroVector;
	FVector LooksSpeed = FVector::ZeroVector;
	FVector Eye = FVector::ZeroVector;
};

#pragma once

#include "CoreMinimal.h"

/// A RUNNER WHO IS STOPPED. He does not run ever slower: he throws one foot far ahead, side on, and
/// comes up over it. When, on which foot and how far off it comes down is all read from the pace he
/// is drawn at, so it is the same for a player and a civilian. No rule knows of it.
class FSvBrake
{
public:
	/// Once a frame. `Round` is where in its stride the figure is, 0 with the left foot furthest ahead.
	void Update(double Pace, double Round, bool bFree, double Dt)
	{
		if (Dt <= 0.0)
		{
			return;
		}
		const double Loses = (Was - Pace) / Dt;
		Was = Pace;
		Ran = FMath::Max(Pace, Ran - Forgets * Dt);
		if (!bFree)
		{
			Part = -1.0;
			Ran = 0.0;
		}
		else if (Part >= 0.0)
		{
			Part += Dt / Takes;
			// He runs on, or the other way.
			if (Part >= 1.0 || (Loses < 0.0 && Pace > GoesOn))
			{
				Part = -1.0;
				Ran = Pace;
			}
		}
		else if (Ran > RanAt && Loses > StopsBy && Pace > GoesOn && Left(Pace) < Reach)
		{
			Part = 0.0;
			// The foot that is in the air comes down for it: the left one from half a round on.
			Front = Round > 0.07 && Round < 0.57 ? 1 : 0;
		}
	}

	bool Is() const { return Part >= 0.0; }
	double At() const { return Part; }
	int32 Foot() const { return Front; }
	/// How far, in metres, somebody who is being stopped still goes before he stands: the rule takes the
	/// pace off by TUN-SPEED-DECEL, FSvHeft draws it later, and this is what is left at each pace.
	static double Left(double Pace) { return Pace * (0.062 + 0.012 * Pace); }

private:
	static constexpr double Takes = 0.60;     // Seconds, as in the reference: upright after 0.4 of them.
	static constexpr double RanAt = 3.0;      // Metres a second. Whoever walked just stands still.
	static constexpr double StopsBy = 7.0;    // And a second: no other change of pace is as quick.
	static constexpr double GoesOn = 1.0;
	static constexpr double Reach = 0.50;     // Metres: further off than that he takes another stride first.
	static constexpr double Forgets = 8.0;
	double Was = 0.0;
	double Ran = 0.0;
	double Part = -1.0;
	int32 Front = 0;
};

/// SOMEBODY WHO TURNS ABOUT OUT OF STANDING. His feet stay where they are while the body comes round
/// over them, and then he goes.
class FSvPivot
{
public:
	/// `Goes` is the way over the ground and `Faces` where the figure looks, `Turns` radians a second,
	/// `OffFeet` centimetres the body has already gone from over its feet.
	void Update(bool bStood, const FVector& Goes, const FVector& Faces, double Turns, double OffFeet, double Dt)
	{
		const double Way = FMath::Acos(FMath::Clamp(FVector::DotProduct(Goes.GetSafeNormal2D(), Faces.GetSafeNormal2D()), -1.0, 1.0));
		const bool bRound = FMath::Abs(Turns) > StillTurns || (Goes.SizeSquared2D() > 0.01 && Way > StillOff);
		if (!bIs)
		{
			Since = 0.0;
			bIs = bStood && Goes.SizeSquared2D() > 0.01 && Way > BeginsAt;
			return;
		}
		Since += Dt;
		bIs = bRound && Since < Longest && OffFeet < Furthest;
	}
	bool Is() const { return bIs; }

private:
	static constexpr double BeginsAt = 1.0;     // Radians.
	static constexpr double StillOff = 0.45;
	static constexpr double StillTurns = 3.0;
	static constexpr double Longest = 0.40;     // Seconds; the reference takes 0.35.
	static constexpr double Furthest = 30.0;
	double Since = 0.0;
	bool bIs = false;
};

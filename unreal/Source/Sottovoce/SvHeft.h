#pragma once

#include "CoreMinimal.h"
#include "SvEase.h"

/// NOBODY STOPS DEAD. The rules have a runner standing a fifth of a second after the stick is let go,
/// and that stays so. What is drawn comes a tenth of a second after it, and so it gathers pace, loses
/// it and turns about as a body does. For whoever climbs, strikes or falls it closes up within a moment: there
/// a hand has a place to be.
class FSvHeft
{
public:
	FVector After(const FVector& Rule, bool bGoes, double Dt)
	{
		if (!bThere || FVector::Dist(Rule, At) > PutThere)
		{
			At = Rule;
			Speed = FVector::ZeroVector;
			Half = bGoes ? GoesHalf : ActsHalf;
			bThere = true;
		}
		// Caught up all at once, a runner who takes a counter shot forwards at twice his pace.
		Half = FMath::Lerp(bGoes ? GoesHalf : ActsHalf, Half, FMath::Exp(-Dt / ChangesIn));
		SvSpring::Follow(At, Speed, Rule, Half, Dt);
		return At;
	}
	/// Metres a second over the ground.
	double Pace() const { return Speed.Size2D() * 0.01; }

private:
	static constexpr double PutThere = 250.0;   // Centimetres off: put there, not walked.
	static constexpr double GoesHalf = 0.075;   // Seconds; see SvSpring. It is 1.44 times that behind.
	static constexpr double ActsHalf = 0.03;
	static constexpr double ChangesIn = 0.1;
	double Half = GoesHalf;
	FVector At = FVector::ZeroVector;
	FVector Speed = FVector::ZeroVector;
	bool bThere = false;
};

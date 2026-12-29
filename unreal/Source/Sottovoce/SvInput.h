// The hands: keyboard, mouse and pad become one command. SAMPLED ONCE A STEP AND BY ONE CALLER:
// the speed gate counts steps, and a second caller would halve every hold.
#pragma once

#include "CoreMinimal.h"
#include "sv/gait.h"

class APlayerController;

class FSvInput
{
public:
	/// Every drawn frame, and the eye turns with it: the steps are sixty a second, a screen may show
	/// a hundred and forty-four, and a view that waits for the steps judders.
	void Look(const APlayerController& Hands, double Dt, const sv::Tuning& Tuning);
	/// The key that locks onto somebody: pressed, or held to aim.
	static bool Marks(const APlayerController& Hands);
	double LooksAt() const { return Yaw; }
	double LooksUp() const { return Pitch; }
	sv::Command Sample(const APlayerController& Hands, double Dt, const sv::Tuning& Tuning);

private:
	sv::SpeedGate Gate;
	double Yaw = 0.0;
	double Pitch = 0.0;
	/// Seconds the key to aim has been held: a press alone does not slow one down.
	double Aims = 0.0;
};

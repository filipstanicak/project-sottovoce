// The hands: keyboard, mouse and pad become one command. SAMPLED ONCE A STEP AND BY ONE CALLER:
// the speed gate counts steps, and a second caller would halve every hold.
#pragma once

#include "CoreMinimal.h"
#include "sv/gait.h"

class APlayerController;

class FSvInput
{
public:
	/// Every drawn frame: the mouse reports movement, and a step may be a frame away.
	void Look(const APlayerController& Hands);
	sv::Command Sample(const APlayerController& Hands, double Dt, const sv::Tuning& Tuning);

private:
	sv::SpeedGate Gate;
	FVector2D Mouse = FVector2D::ZeroVector;
	double Yaw = 0.0;
	double Pitch = 0.0;
};

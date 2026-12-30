#pragma once

#include "CoreMinimal.h"
#include "sv/figure.h"

class USkeletalMeshComponent;

/// What a face does of its own accord: it blinks, it knits its brow over a blow, and the lids of the
/// dead come down. Everybody's does it alike, player or not, so it tells nobody anything (law 2).
struct FSvFace
{
	/// Once a frame. `Now` in seconds.
	void Update(double Now, const sv::figure::Acting& Does, const TArray<TObjectPtr<USkeletalMeshComponent>>& Parts);
	void Forget() { *this = FSvFace(); }

private:
	double Lids(double Now, const sv::figure::Acting& Does);

	double Next = -1.0;
	float Shut = 0.0f;
	float Knit = 0.0f;
};

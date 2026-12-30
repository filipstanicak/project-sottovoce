#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;

/// HOW THE COLOUR LEAVES SOMEBODY WHO IS HIDDEN, and comes back: threads of light run up over the
/// clothes from the shoes, and what they have passed is black and white (US-0107). It is quicker gone
/// than back. Drawn on the hidden player's own screen alone, for them and their company.
class FSvVeil
{
public:
	/// Once a frame, with everything the figure wears.
	void Update(bool bHidden, double Dt, const TArray<TObjectPtr<USkeletalMeshComponent>>& Parts);
	/// Other clothes, and nothing laid over them.
	void Forget() { *this = {}; }
	/// Whether any colour is missing.
	bool Is() const { return Marked > 0; }

private:
	/// 0 is in colour and 1 is without.
	double Far = 0.0;
	int32 Marked = 0;
	bool bRuns = false;
	TStrongObjectPtr<class UMaterialInstanceDynamic> Threads;
};

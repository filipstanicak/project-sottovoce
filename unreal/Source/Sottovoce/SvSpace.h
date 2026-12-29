// THE BORDER BETWEEN THE CORE'S SPACE AND UNREAL'S, and the only place that knows both.
// The core: metres, y up, yaw 0 along +z. Unreal: centimetres, z up. Swapping y and z also
// turns right-handed into left-handed, which is what makes the two agree on left and right.
#pragma once

#include "CoreMinimal.h"
#include "sv/maths.h"

namespace SvSpace
{
	inline FVector ToUnreal(sv::Vec3 V) { return FVector(V.x, V.z, V.y) * 100.0; }
	inline sv::Vec3 FromUnreal(const FVector& V)
	{
		return {float(V.X / 100.0), float(V.Z / 100.0), float(V.Y / 100.0)};
	}

	/// A figure is modelled looking along the core's +z, which is Unreal's +y.
	inline FRotator FigureTurn(double Yaw) { return FRotator(0.0, -FMath::RadiansToDegrees(Yaw), 0.0); }
}

#include "SvDuel.h"

#include "SvFigure.h"
#include "SvSpace.h"
#include "sv/duel.h"

namespace
{
	/// Of each scene: which hand, from which second, on which joint of the other, and how far from
	/// it in metres. Between two of them the hand goes over from one to the next.
	struct FGrip { int32 Scene; int32 Side; double At; const TCHAR* Joint; FVector Off; };
	const FGrip Grips[] = {
#include "SvGrips.inl"
	};

	/// The longest any of them is out: from before the blow until it is put away again.
	constexpr SvDuel::FBlade Usual = {1, 0.50, 1.95};
}

SvDuel::FBlade SvDuel::BladeOf(int32 Scene)
{
	switch (Scene)
	{
	case 8: return {0, 0.60, 1.95};      // The weigher's right hand is being shaken.
	case 9: return {1, 0.36, 2.40, true};      // He wears a sword, and two of his four are fought with it.
	case 10: return {1, 0.36, 2.45, true};
	case 2: return {1, 0.72, 1.90};
	case 3: case 11: case 15: return {1, 0.70, 1.90};
	case 13: return {1, 0.45, 2.15};     // The singer puts it back into her hair,
	case 14: return {1, 0.30, 2.40};     // and once she shows it round.
	case 25: return {1, 0.60, 1.90};     // From above: out in the air already, or there would be no time for it.
	case 27: return {1, 0.06, 2.45, true};
	case 28: return {1, 0.40, 1.74};
	case 29: return {1, 0.50, 1.80};
	case 30: return {1, 0.60, 1.62};
	case 31: return {1, 0.60, 1.90};     // On a bench, in the same order.
	case 33: return {1, 0.50, 2.45, true};
	case 34: return {1, 0.56, 2.10};
	case 35: return {1, 0.62, 2.00};
	case 36: return {1, 0.80, 1.50};
	case 37: return {1, 0.62, 1.95};
	default: return Usual;
	}
}

sv::figure::Hands SvDuel::On(const USvFigure& Struck, int32 Scene, double Seconds)
{
	sv::figure::Hands Is;
	for (int32 I = 0; I + 1 < UE_ARRAY_COUNT(Grips); ++I)
	{
		const FGrip& A = Grips[I];
		const FGrip& B = Grips[I + 1];
		if (A.Scene != Scene || B.Scene != Scene || A.Side != B.Side || A.Side > 1 || Seconds < A.At || Seconds >= B.At)
		{
			continue;
		}
		if (A.Joint == nullptr && B.Joint == nullptr)
		{
			continue;
		}
		const double Part = FMath::SmoothStep(A.At, B.At, Seconds);
		const FVector From = A.Joint != nullptr ? Struck.On(A.Joint, A.Off) : Struck.On(B.Joint, B.Off);
		const FVector To = B.Joint != nullptr ? Struck.On(B.Joint, B.Off) : From;
		const double Holds = A.Joint == nullptr ? Part : B.Joint == nullptr ? 1.0 - Part : 1.0;
		(A.Side == 0 ? Is.left : Is.right) = SvSpace::FromUnreal(FMath::Lerp(From, To, Part));
		(A.Side == 0 ? Is.left_holds : Is.right_holds) = Holds;
	}
	return Is;
}

void SvDuel::Play(USvFigure& Striker, const USvFigure* Struck, const sv::figure::Acting& Does, double Takes)
{
	const bool bKills = Does.act == sv::figure::Act::Kill;
	const double Seconds = Does.part * Takes;
	Striker.SetHands(bKills && Struck != nullptr ? On(*Struck, Does.scene, Seconds) : sv::figure::Hands());
	const FBlade Blade = BladeOf(Does.scene);
	Striker.Show(Blade.Side, bKills && Seconds > Blade.From && Seconds < Blade.To && Does.part < 1.0, Blade.bSword);
}

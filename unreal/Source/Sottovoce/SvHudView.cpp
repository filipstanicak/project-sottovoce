#include "SvHudView.h"

#include "SvPaint.h"
#include "SvView.h"
#include "SvWords.h"

namespace
{
	const FLinearColor ByTier[] = {SvColour::Safe, SvColour::Doubt, SvColour::Alarm};
	const FVector2D RingAt(960.0, 864.0);       // UI_UX_SPEC 1.1: 80 % of the height, round the legs.
	const FVector2D Ring(150.0, 72.0);
	constexpr double LastMinute = 60.0;
	constexpr double Stagger = 0.12;            // TUN-UI-SCOREFEED-STAGGER
	constexpr double AwardFades = 3.5;

	/// Comes in within 0.15 s and is gone within the last 0.3 of `Stays`.
	double Shows(double Age, double Stays) { return FMath::Clamp(Age / 0.15, 0.0, 1.0) * FMath::Clamp((Stays - Age) / 0.3, 0.0, 1.0); }

	TArray<FVector2D> Triangle(FVector2D At, double Size, bool bDown = true)
	{
		const double Up = bDown ? -1.0 : 1.0;
		return {At + FVector2D(-Size, Up * Size * 0.8), At + FVector2D(Size, Up * Size * 0.8), At + FVector2D(0.0, -Up * Size * 0.8)};
	}

	/// Smoke: three rings that rise. Another face: two halves of one that do not match.
	void Sign(FSvPaint& P, int32 Which, FVector2D At)
	{
		if (Which == 0)
		{
			P.Arc(At + FVector2D(-10.0, 10.0), {11.0, 11.0}, 0.0, UE_DOUBLE_TWO_PI, 3.0, SvColour::Paper);
			P.Arc(At + FVector2D(11.0, 7.0), {8.0, 8.0}, 0.0, UE_DOUBLE_TWO_PI, 3.0, SvColour::Paper);
			P.Arc(At + FVector2D(1.0, -11.0), {13.0, 13.0}, 0.0, UE_DOUBLE_TWO_PI, 3.0, SvColour::Paper);
			return;
		}
		P.Arc(At + FVector2D(-3.0, 0.0), {17.0, 22.0}, UE_DOUBLE_PI, UE_DOUBLE_TWO_PI, 3.0, SvColour::Paper);
		P.Wedge(At + FVector2D(3.0, 0.0), {17.0, 22.0}, 0.0, UE_DOUBLE_PI, 0.0, SvColour::Paper);
		P.Line({At + FVector2D(0.0, -24.0), At + FVector2D(0.0, 24.0)}, SvColour::Paper, 2.0);
	}

	void Bar(FSvPaint& P, double X, double Y, double W, double H, double Part, const FLinearColor& Colour)
	{
		P.Plate(X - 2.0, Y - 2.0, W + 4.0, H + 4.0, SvColour::Deep);
		P.Plate(X, Y, W * FMath::Clamp(Part, 0.0, 1.0), H, Colour);
	}
}

void SSvHudView::Construct(const FArguments& Args)
{
	View = Args._View;
	Faces = Args._Faces;
	SetVisibility(EVisibility::HitTestInvisible);
	SetCanTick(false);
}

int32 SSvHudView::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	if (View == nullptr || View->Phase == sv::Phase::Lobby || View->Phase == sv::Phase::Results)
	{
		return Layer;
	}
	FSvPaint P(Out, Geometry, Layer);
	if (View->bWarned)
	{
		P.Edges(SvColour::Faded(SvColour::Alarm, 0.34), 150.0);
	}
	Marks(P);
	Clock(P);
	Standing(P);
	Contract(P);
	Deeds(P);
	Tricks(P);
	if (View->bDead)
	{
		Death(P);
	}
	else if (!View->bFilmed)
	{
		Compass(P);
		Centre(P);
	}
	Awards(P);
	Notices(P);
	if (View->bRows)
	{
		Rows(P);
	}
	return P.Reached() + 1;
}

void SSvHudView::Clock(FSvPaint& P) const
{
	const bool bWarmup = View->Phase == sv::Phase::Warmup;
	const bool bLate = !bWarmup && View->SecondsLeft <= LastMinute;
	P.Slate(884.0, 40.0, 152.0, 54.0, SvColour::Ink, bLate ? SvColour::Alarm : SvColour::Brass);
	P.Above();
	P.Text(960.0, 42.0, SvWords::Clock(View->SecondsLeft), 34.0, bLate ? FLinearColor(0.95f, 0.16f, 0.10f) : SvColour::Paper, ESvAlign::Middle);
	if (View->Times > 1.0)
	{
		P.Text(960.0, 98.0, SvWords::Say(TEXT("ui.timer.times"), {int32(View->Times)}), 22.0, SvColour::Doubt, ESvAlign::Middle);
	}
	if (bWarmup)
	{
		P.Slate(700.0, 330.0, 520.0, 150.0, SvColour::Ink, SvColour::Brass, 18.0);
		P.Above();
		P.Text(960.0, 348.0, SvWords::Say(TEXT("ui.warmup")), 26.0, SvColour::Paper, ESvAlign::Middle);
		P.Text(960.0, 384.0, FString::FromInt(View->SecondsLeft), 68.0, SvColour::Paper, ESvAlign::Middle);
	}
}

/// One's own place, points, and how many are after one; below it how the escape goes.
void SSvHudView::Standing(FSvPaint& P) const
{
	P.Slate(96.0, 54.0, 286.0, 76.0, SvColour::Ink, SvColour::Brass);
	P.Above();
	P.Text(114.0, 60.0, SvWords::Place(View->Place), 42.0, SvColour::Paper);
	P.Text(226.0, 62.0, FString::FromInt(View->Points), 28.0, SvColour::Paper);
	P.Text(226.0, 98.0, SvWords::Say(TEXT("ui.points")), 15.0, SvColour::Quiet);
	for (int32 I = 0; I < View->Hunters; ++I)
	{
		P.Shape(Triangle({350.0 - I * 28.0, 82.0}, 12.0), SvColour::Alarm);
	}
	if (View->Run == ESvChase::None)
	{
		return;
	}
	const bool bSeen = View->Run == ESvChase::Seen;
	const FLinearColor Colour = bSeen ? SvColour::Alarm : View->Run == ESvChase::Hidden ? SvColour::Safe : SvColour::Doubt;
	const TCHAR* const Says = bSeen ? TEXT("ui.chase.seen") : View->Run == ESvChase::Hidden ? TEXT("ui.chase.hidden") : TEXT("ui.chase.lost");
	P.Slate(96.0, 138.0, 286.0, 52.0, SvColour::Ink, Colour);
	P.Above();
	P.Text(114.0, 142.0, SvWords::Say(Says), 18.0, SvColour::Paper);
	Bar(P, 114.0, 170.0, 250.0, 10.0, View->RunLeft, Colour);
}

/// The face one is looking for, and beside it how much one stands out oneself.
void SSvHudView::Contract(FSvPaint& P) const
{
	const double X = 1624.0;
	P.Slate(X, 54.0, 200.0, 248.0, SvColour::Ink, View->bContract ? SvColour::Brass : SvColour::Quiet, 14.0);
	P.Above();
	if (View->bContract)
	{
		P.Plate(X + 10.0, 64.0, 180.0, 180.0, SvColour::Faded(SvColour::Persona(View->Face), 0.55));
		if (Faces != nullptr && Faces->IsValidIndex(View->Face) && (*Faces)[View->Face].IsValid())
		{
			P.Picture((*Faces)[View->Face].Get(), X + 10.0, 64.0, 180.0, 180.0);
		}
		P.Above();
		P.Plate(X + 10.0, 240.0, 180.0, 4.0, SvColour::Persona(View->Face));
		P.Text(X + 100.0, 246.0, SvWords::Persona(View->Face), 23.0, SvColour::Paper, ESvAlign::Middle);
		P.Text(X + 100.0, 276.0, View->Name, 16.0, SvColour::Quiet, ESvAlign::Middle);
	}
	else
	{
		P.Text(X + 100.0, 150.0, SvWords::Say(TEXT("ui.contract.none")), 20.0, SvColour::Quiet, ESvAlign::Middle);
	}
	const double High = 232.0;
	const double Full = High * FMath::Clamp(View->Heat, 0.0, 1.0);
	P.Slate(X - 34.0, 54.0, 26.0, 248.0, SvColour::Ink, ByTier[FMath::Clamp(View->Tier, 0, 2)], 6.0);
	P.Plate(X - 28.0, 62.0 + High - Full, 14.0, Full, ByTier[FMath::Clamp(View->Tier, 0, 2)]);
	static const TCHAR* const Tiers[] = {TEXT("ui.tier.anonymous"), TEXT("ui.tier.noticed"), TEXT("ui.tier.exposed")};
	const FString Tier = SvWords::Say(View->bHidden ? TEXT("ui.tier.hidden") : Tiers[FMath::Clamp(View->Tier, 0, 2)]);
	P.Slate(X - 34.0, 310.0, 234.0, 34.0, SvColour::Ink, SvColour::Faded(ByTier[FMath::Clamp(View->Tier, 0, 2)], 0.8), 6.0);
	P.Above();
	P.Text(X + 83.0, 313.0, Tier, 20.0, SvColour::Paper, ESvAlign::Middle);
	if (View->bHunting)
	{
		P.Text(X + 83.0, 352.0, SvWords::Say(TEXT("ui.chase.yours")), 18.0, SvColour::Paper, ESvAlign::Middle);
		Bar(P, X - 32.0, 380.0, 230.0, 10.0, View->HuntLeft, SvColour::Doubt);
	}
}

void SSvHudView::Compass(FSvPaint& P) const
{
	P.Arc(RingAt, Ring, 0.0, UE_DOUBLE_TWO_PI, 9.0, SvColour::Faded(SvColour::Deep, 0.55));
	P.Arc(RingAt, Ring, 0.0, UE_DOUBLE_TWO_PI, 1.5, SvColour::Faded(SvColour::Paper, 0.30));
	if (!View->bContract)
	{
		return;
	}
	P.Above();
	const double Beats = FMath::Frac(View->Now / FMath::Max(View->Beat, 0.05));
	const FLinearColor Glow = View->bSeen ? SvColour::Paper : FLinearColor(1.0f, 0.62f, 0.16f);
	const double Bright = 0.45 + 0.40 * FMath::Exp(-5.0 * Beats);
	const double Half = FMath::Min(View->HalfWidth, UE_DOUBLE_PI);
	P.Wedge(RingAt, Ring * 1.02, View->Bearing - Half, View->Bearing + Half, 0.52, SvColour::Faded(Glow, View->bSeen ? 0.95 : Bright));
	// What points is all that is bright: a whole ring in this colour says he is in reach.
	P.Arc(RingAt, Ring, View->Bearing - Half, View->Bearing + Half, 8.0, SvColour::Faded(Glow, 0.70 + 0.30 * FMath::Exp(-5.0 * Beats)));
	const FVector2D Wave = Ring * (1.0 + 0.16 * Beats);
	P.Arc(RingAt, Wave, View->Bearing - Half, View->Bearing + Half, 2.5, SvColour::Faded(Glow, 0.5 * (1.0 - Beats)));
	if (View->Above != 0)
	{
		const double Y = View->Above > 0 ? RingAt.Y - 104.0 : RingAt.Y + 98.0;
		P.Shape(Triangle({RingAt.X, Y}, 13.0, View->Above < 0), Glow);
	}
	if (View->bWarned)
	{
		P.Wedge(RingAt, Ring * 1.42, View->WarnedFrom - 0.30, View->WarnedFrom + 0.30, 0.80, SvColour::Alarm);
	}
}

/// A dot, and a ring round it for anybody a blow would reach: it does not say who they are.
void SSvHudView::Centre(FSvPaint& P) const
{
	P.Plate(958.0, 538.0, 4.0, 4.0, SvColour::Paper);
	if (View->bAims)
	{
		// Four corners to put somebody between.
		for (const FVector2D Side : {FVector2D(-1.0, -1.0), FVector2D(1.0, -1.0), FVector2D(1.0, 1.0), FVector2D(-1.0, 1.0)})
		{
			const FVector2D At = FVector2D(960.0, 540.0) + Side * 30.0;
			P.Line({At - FVector2D(Side.X * 13.0, 0.0), At, At - FVector2D(0.0, Side.Y * 13.0)}, SvColour::Paper, 2.5);
		}
	}
	const auto Key = [&P](double X, double Y, const TCHAR* Says, const TCHAR* With, const FLinearColor& Colour)
	{
		P.Slate(X, Y, 188.0, 40.0, SvColour::Ink, Colour, 8.0);
		P.Text(X + 94.0, Y + 5.0, SvWords::Say(TEXT("ui.prompt.key"), {SvWords::Say(With), SvWords::Say(Says)}), 19.0, SvColour::Paper, ESvAlign::Middle);
	};
	if (View->bMaySit)
	{
		Key(866.0, 936.0, TEXT("ui.prompt.sit"), TEXT("ui.key.sit"), SvColour::Brass);
	}
	if (!View->bInReach && !View->bKills)
	{
		return;
	}
	P.Arc({960.0, 540.0}, {16.0, 16.0}, 0.0, UE_DOUBLE_TWO_PI, 2.0, SvColour::Paper);
	// From a roof one can only kill, and it stands in the middle then.
	if (View->bKills)
	{
		Key(View->bInReach ? 762.0 : 866.0, 984.0, TEXT("ui.prompt.kill"), TEXT("ui.key.kill"), SvColour::Alarm);
	}
	if (View->bInReach)
	{
		Key(970.0, 984.0, TEXT("ui.prompt.stun"), TEXT("ui.key.stun"), SvColour::Safe);
	}
}

/// The two tricks of the kit in their hexagons, filled again from below while they cool.
void SSvHudView::Tricks(FSvPaint& P) const
{
	static const TCHAR* const Names[] = {TEXT("ability.cinderfall.name"), TEXT("ability.secondface.name")};
	static const TCHAR* const Keys[] = {TEXT("ui.key.first"), TEXT("ui.key.second")};
	constexpr double Size = 48.0;
	for (int32 I = 0; I < 2; ++I)
	{
		const FVector2D At(150.0 + I * 118.0, 940.0);
		const bool bReady = View->Cooling[I] <= 0.0;
		const auto Hexagon = [&At](double Of)
		{
			TArray<FVector2D> Round;
			for (int32 K = 0; K < 6; ++K)
			{
				const double Turn = UE_DOUBLE_PI / 3.0 * K;
				Round.Add(At + FVector2D(FMath::Sin(Turn), -FMath::Cos(Turn)) * Of);
			}
			return Round;
		};
		P.Shape(Hexagon(Size), SvColour::Ink);
		P.Above();
		P.Shape(Hexagon((Size - 6.0) * (1.0 - View->Cooling[I])), SvColour::Faded(I == 1 && View->bMasked ? SvColour::Safe : SvColour::Brass, bReady ? 0.55 : 0.25));
		TArray<FVector2D> Edge = Hexagon(Size);
		Edge.Add(FVector2D(Edge[0]));
		P.Line(Edge, bReady ? SvColour::Paper : SvColour::Quiet, 2.0);
		P.Above();
		if (bReady)
		{
			Sign(P, I, At);
		}
		else
		{
			P.Text(At.X, At.Y - 22.0, FString::FromInt(View->ReadyIn[I]), 32.0, SvColour::Paper, ESvAlign::Middle);
		}
		P.Text(At.X, At.Y + 50.0, SvWords::Say(Keys[I]), 17.0, SvColour::Paper, ESvAlign::Middle);
		P.Text(At.X, At.Y - 76.0, SvWords::Say(Names[I]), 15.0, SvColour::Paper, ESvAlign::Middle);
	}
}

/// Under each other in the middle, one after the other, and their sum below.
void SSvHudView::Awards(FSvPaint& P) const
{
	int32 Sum = 0;
	double Y = 330.0;
	double Last = 0.0;
	for (int32 I = 0; I < View->Awards.Num(); ++I)
	{
		const FSvAward& One = View->Awards[I];
		const double Age = View->Now - One.At - I * Stagger;
		if (Age < 0.0)
		{
			break;
		}
		const double Is = Shows(Age, AwardFades - I * Stagger);
		Sum += One.Points;
		Last = Age;
		P.Slate(820.0, Y - 2.0, 280.0, 32.0, SvColour::Faded(SvColour::Ink, Is), SvColour::Faded(SvColour::Quiet, Is * 0.4), 6.0);
		P.Text(834.0, Y, One.Says, 21.0, SvColour::Faded(SvColour::Paper, Is));
		P.Text(1086.0, Y, FString::Printf(TEXT("+%d"), One.Points), 21.0, SvColour::Faded(SvColour::Doubt, Is), ESvAlign::Right);
		Y += 36.0;
	}
	if (View->Awards.Num() > 1 && Last > 0.0)
	{
		const double Is = Shows(Last, AwardFades - View->Awards.Num() * Stagger);
		P.Slate(820.0, Y + 2.0, 280.0, 46.0, SvColour::Faded(SvColour::Deep, Is), SvColour::Faded(SvColour::Brass, Is), 8.0);
		P.Text(1086.0, Y + 5.0, FString::Printf(TEXT("= %d"), Sum), 32.0, SvColour::Faded(SvColour::Paper, Is), ESvAlign::Right);
	}
}

void SSvHudView::Deeds(FSvPaint& P) const
{
	double Y = 214.0;
	for (const FSvDeed& One : View->Deeds)
	{
		const double Is = Shows(View->Now - One.At, 6.0);
		const FString Says = SvWords::Say(One.bStun ? TEXT("ui.feed.stun") : TEXT("ui.feed.kill"), {One.Who, One.Whom});
		P.Slate(96.0, Y, P.Width(Says, 18.0) + 32.0, 32.0, SvColour::Faded(SvColour::Ink, Is), SvColour::Faded(One.bYours ? SvColour::Brass : SvColour::Quiet, Is * 0.7), 6.0);
		P.Text(112.0, Y + 3.0, Says, 18.0, SvColour::Faded(SvColour::Paper, Is));
		Y += 38.0;
	}
}

void SSvHudView::Notices(FSvPaint& P) const
{
	double Low = 700.0;
	double High = 150.0;
	for (const FSvSaying& One : View->Notices)
	{
		const double Is = Shows(View->Now - One.At, 3.0);
		const double Size = One.bLoud ? 34.0 : 23.0;
		double& Y = One.bLoud ? High : Low;
		const double W = P.Width(One.Says, Size) + 56.0;
		P.Slate(960.0 - W * 0.5, Y, W, Size * 1.8, SvColour::Faded(SvColour::Ink, Is), SvColour::Faded(SvColour::Brass, Is));
		P.Text(960.0, Y + Size * 0.18, One.Says, Size, SvColour::Faded(SvColour::Paper, Is), ESvAlign::Middle);
		Y += One.bLoud ? Size * 2.0 : -Size * 2.1;
	}
}

void SSvHudView::Rows(FSvPaint& P) const
{
	double Y = 380.0;
	P.Slate(96.0, Y, 430.0, 20.0 + View->Rows.Num() * 38.0, SvColour::Deep, SvColour::Brass);
	P.Above();
	for (const FSvRow& Row : View->Rows)
	{
		if (Row.bYou)
		{
			P.Plate(100.0, Y + 9.0, 422.0, 36.0, SvColour::Faded(SvColour::Brass, 0.45));
		}
		P.Plate(108.0, Y + 13.0, 6.0, 28.0, SvColour::Persona(Row.Face));
		P.Text(126.0, Y + 12.0, SvWords::Place(Row.Place), 21.0, SvColour::Quiet);
		P.Text(196.0, Y + 12.0, Row.Name, 21.0, SvColour::Paper);
		P.Text(506.0, Y + 12.0, FString::FromInt(Row.Points), 21.0, SvColour::Paper, ESvAlign::Right);
		Y += 38.0;
	}
}

void SSvHudView::Death(FSvPaint& P) const
{
	if (View->BackIn <= 0.0)
	{
		return;  // The blade is still on its way: who it was, and how long, is told when it lands.
	}
	P.Edges(SvColour::Faded(FLinearColor(0.02f, 0.0f, 0.0f), 0.85), 420.0);
	// At the foot of the screen, so that the fall itself is seen.
	P.Slate(690.0, 888.0, 540.0, 168.0, SvColour::Deep, SvColour::Alarm, 18.0);
	P.Above();
	P.Plate(714.0, 908.0, 128.0, 128.0, SvColour::Faded(SvColour::Persona(View->KillerFace), 0.6));
	if (Faces != nullptr && Faces->IsValidIndex(View->KillerFace) && (*Faces)[View->KillerFace].IsValid())
	{
		P.Picture((*Faces)[View->KillerFace].Get(), 714.0, 908.0, 128.0, 128.0);
	}
	P.Text(866.0, 912.0, SvWords::Say(TEXT("ui.death.by")), 18.0, SvColour::Quiet);
	P.Text(866.0, 934.0, View->Killer, 34.0, SvColour::Paper);
	P.Text(866.0, 978.0, SvWords::Persona(View->KillerFace), 20.0, SvColour::Paper);
	P.Text(866.0, 1008.0, SvWords::Say(TEXT("ui.death.back"), {FMath::CeilToInt32(View->BackIn)}), 18.0, SvColour::Doubt);
}

void SSvHudView::Marks(FSvPaint& P) const
{
	const auto Mark = [&P](const TOptional<FVector2D>& At, const FLinearColor& Colour)
	{
		if (At.IsSet())
		{
			const FVector2D Here = P.FromWindow(At.GetValue());
			P.Shape(Triangle(Here, 15.0), SvColour::Deep);
			P.Shape(Triangle(Here, 11.0), Colour);
		}
	};
	if (View->MarkAim.IsSet())
	{
		P.Clasp(P.FromWindow(View->MarkAim.GetValue()), SvColour::Faded(SvColour::Paper, 0.6), false);
	}
	if (View->MarkLock.IsSet())
	{
		// Red once a blow would reach them.
		P.Clasp(P.FromWindow(View->MarkLock.GetValue()), View->bInReach || View->bKills ? SvColour::Alarm : SvColour::Brass, true);
	}
	Mark(View->MarkHunter, SvColour::Alarm);
}

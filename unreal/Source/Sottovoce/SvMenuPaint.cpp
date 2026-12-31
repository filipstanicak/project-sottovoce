// Of SSvMenu: how it looks.
#include "SvMenu.h"
#include "SvPaint.h"
#include "SvView.h"
#include "SvWords.h"
#include "sv/crowd.h"

namespace
{
	constexpr double ItemHigh = 56.0;
	constexpr double ItemWide = 480.0;
}

FString SSvMenu::Title() const
{
	switch (Screen)
	{
	case ESvScreen::Figures: return SvWords::Say(TEXT("menu.figures"));
	case ESvScreen::Options: return SvWords::Say(TEXT("menu.options"));
	case ESvScreen::Controls: return SvWords::Say(TEXT("menu.controls"));
	case ESvScreen::Pause: return SvWords::Say(TEXT("menu.pause"));
	case ESvScreen::Results: return SvWords::Say(TEXT("menu.results.title"));
	default: return SvWords::Say(TEXT("menu.title"));
	}
}

int32 SSvMenu::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const
{
	FSvPaint P(Out, Geometry, Layer);
	const bool bWhole = Screen == ESvScreen::Results || Screen == ESvScreen::Controls;
	P.Everywhere(SvColour::Faded(SvColour::Deep, bWhole ? 0.80 : Screen == ESvScreen::Pause ? 0.55 : 0.18));
	if (!bWhole)
	{
		// A slate the height of the screen behind the list.
		const FVector2D Top = P.FromWindow({0.0, 0.0});
		const FVector2D Low = P.FromWindow({0.0, 1.0});
		P.Plate(Top.X, Top.Y, 640.0 - Top.X, Low.Y - Top.Y, SvColour::Ink);
		P.Plate(640.0, Top.Y, 3.0, Low.Y - Top.Y, SvColour::Brass);
	}
	P.Above();
	const bool bMain = Screen == ESvScreen::Main;
	P.Text(96.0, bMain ? 150.0 : 72.0, Title(), bMain ? 76.0 : 52.0, SvColour::Paper);
	P.Plate(98.0, bMain ? 262.0 : 146.0, 220.0, 3.0, SvColour::Brass);
	if (bMain)
	{
		P.Text(98.0, 278.0, SvWords::Say(TEXT("menu.subtitle")), 21.0, SvColour::Quiet, ESvAlign::Left, false);
	}
	if (Screen == ESvScreen::Controls)
	{
		Controls(P);
	}
	if (Screen == ESvScreen::Results)
	{
		Results(P);
	}
	if (Screen == ESvScreen::Main || Screen == ESvScreen::Figures)
	{
		About(P);
	}
	Items(P);
	P.Text(96.0, 1016.0, SvWords::Say(Screen == ESvScreen::Results ? TEXT("menu.hint.results") : TEXT("menu.hint")), 16.0, SvColour::Quiet, ESvAlign::Left, false);
	return P.Reached() + 1;
}

void SSvMenu::Items(FSvPaint& P) const
{
	for (int32 I = 0; I < List.Num(); ++I)
	{
		const FItem& One = List[I];
		const FVector2D From = PlaceOf(I);
		const bool bOn = I == At;
		if (bOn)
		{
			P.Slate(From.X, From.Y, ItemWide, ItemHigh, SvColour::Faded(SvColour::Brass, 0.75), SvColour::Paper, 12.0);
		}
		P.Text(From.X + 22.0, From.Y + 10.0, One.Says, 27.0, bOn ? SvColour::Paper : SvColour::Faded(SvColour::Paper, 0.72));
		if (One.Value)
		{
			P.Text(From.X + ItemWide - 22.0, From.Y + 12.0, FString::Printf(TEXT("‹  %s  ›"), *One.Value()), 24.0, SvColour::Paper, ESvAlign::Right);
		}
		if (Screen == ESvScreen::Figures && I < sv::kPersonas)
		{
			P.Plate(From.X + 6.0, From.Y + 12.0, 5.0, ItemHigh - 24.0, SvColour::Persona(I));
		}
	}
}

/// Beside the figure itself, which stands in the street behind this menu.
void SSvMenu::About(FSvPaint& P) const
{
	const int32 Face = Looked();
	static const TCHAR* const Tells[] = {TEXT("persona.vetraio.about"), TEXT("persona.lucerna.about"), TEXT("persona.pesatore.about"), TEXT("persona.cantatrice.about"),
		TEXT("persona.cerusico.about"), TEXT("persona.giullare.about")};
	static_assert(UE_ARRAY_COUNT(Tells) == sv::kPersonas);
	const FString Says = SvWords::Say(Tells[FMath::Clamp(Face, 0, sv::kPersonas - 1)]);
	const double W = FMath::Max(P.Width(Says, 20.0, false), P.Width(SvWords::Persona(Face), 36.0)) + 56.0;
	P.Slate(1824.0 - W, 900.0, W, 104.0, SvColour::Ink, SvColour::Persona(Face), 14.0);
	P.Above();
	P.Text(1796.0, 908.0, SvWords::Persona(Face), 36.0, SvColour::Paper, ESvAlign::Right);
	P.Text(1796.0, 960.0, Says, 20.0, SvColour::Paper, ESvAlign::Right, false);
}

void SSvMenu::Controls(FSvPaint& P) const
{
	static const TCHAR* const Rows[] = {TEXT("walk"), TEXT("look"), TEXT("run"), TEXT("slow"), TEXT("climb"), TEXT("kill"), TEXT("stun"), TEXT("first"), TEXT("second"), TEXT("sit"), TEXT("scan"), TEXT("scores"), TEXT("pause")};
	double Y = 200.0;
	P.Text(560.0, Y - 34.0, SvWords::Say(TEXT("menu.keyboard")), 18.0, SvColour::Quiet);
	P.Text(1080.0, Y - 34.0, SvWords::Say(TEXT("menu.pad")), 18.0, SvColour::Quiet);
	for (const TCHAR* Row : Rows)
	{
		P.Plate(96.0, Y, 1500.0, 48.0, SvColour::Ink);
		P.Text(116.0, Y + 7.0, SvWords::Say(FString::Printf(TEXT("ui.control.%s.name"), Row)), 23.0, SvColour::Paper);
		P.Text(560.0, Y + 10.0, SvWords::Say(FString::Printf(TEXT("ui.control.%s.keys"), Row)), 21.0, SvColour::Paper, ESvAlign::Left, false);
		P.Text(1080.0, Y + 10.0, SvWords::Say(FString::Printf(TEXT("ui.control.%s.pad"), Row)), 21.0, SvColour::Paper, ESvAlign::Left, false);
		Y += 54.0;
	}
}

void SSvMenu::Results(FSvPaint& P) const
{
	if (View == nullptr)
	{
		return;
	}
	static const TCHAR* const Names[] = {TEXT("menu.tab.standings"), TEXT("menu.tab.highlights"), TEXT("menu.tab.score")};
	double X = 96.0;
	for (int32 I = 0; I < UE_ARRAY_COUNT(Names); ++I)
	{
		const FString Says = SvWords::Say(Names[I]);
		const double W = P.Width(Says, 24.0) + 48.0;
		P.Slate(X, 174.0, W, 46.0, I == Tab ? SvColour::Faded(SvColour::Brass, 0.75) : SvColour::Ink, I == Tab ? SvColour::Paper : SvColour::Quiet, 8.0);
		P.Text(X + 24.0, 180.0, Says, 24.0, SvColour::Paper);
		X += W + 12.0;
	}
	if (Tab == 0) { Standings(P); }
	else if (Tab == 1) { Highlights(P); }
	else { Sums(P); }
}

void SSvMenu::Standings(FSvPaint& P) const
{
	static const TCHAR* const Heads[] = {TEXT("ui.points"), TEXT("ui.col.kills"), TEXT("ui.col.deaths"), TEXT("ui.col.stuns"), TEXT("ui.col.escapes")};
	for (int32 I = 0; I < UE_ARRAY_COUNT(Heads); ++I)
	{
		P.Text(1000.0 + I * 170.0, 244.0, SvWords::Say(Heads[I]), 18.0, SvColour::Quiet, ESvAlign::Right);
	}
	double Y = 276.0;
	for (const FSvRow& Row : View->Rows)
	{
		P.Plate(96.0, Y, 1620.0, 84.0, Row.bYou ? SvColour::Faded(SvColour::Brass, 0.42) : SvColour::Ink);
		P.Plate(96.0, Y, 6.0, 84.0, SvColour::Persona(Row.Face));
		if (Faces != nullptr && Faces->IsValidIndex(Row.Face) && (*Faces)[Row.Face].IsValid())
		{
			P.Picture((*Faces)[Row.Face].Get(), 200.0, Y + 2.0, 80.0, 80.0);
		}
		P.Text(120.0, Y + 20.0, SvWords::Place(Row.Place), 32.0, SvColour::Paper);
		P.Text(300.0, Y + 12.0, Row.Name, 30.0, SvColour::Paper);
		P.Text(300.0, Y + 50.0, SvWords::Persona(Row.Face), 18.0, SvColour::Quiet);
		const int32 Much[] = {Row.Points, Row.Kills, Row.Deaths, Row.Stuns, Row.Escapes};
		for (int32 I = 0; I < UE_ARRAY_COUNT(Much); ++I)
		{
			P.Text(1000.0 + I * 170.0, Y + 22.0, FString::FromInt(Much[I]), I == 0 ? 34.0 : 28.0, SvColour::Paper, ESvAlign::Right);
		}
		Y += 92.0;
	}
}

void SSvMenu::Highlights(FSvPaint& P) const
{
	double X = 96.0;
	double Y = 260.0;
	for (const FSvHighlight& One : View->Highlights)
	{
		P.Slate(X, Y, 540.0, 260.0, SvColour::Ink, SvColour::Persona(One.Face), 18.0);
		if (Faces != nullptr && Faces->IsValidIndex(One.Face) && (*Faces)[One.Face].IsValid())
		{
			P.Picture((*Faces)[One.Face].Get(), X + 20.0, Y + 60.0, 180.0, 180.0);
		}
		P.Text(X + 24.0, Y + 14.0, One.Says, 24.0, SvColour::Doubt);
		P.Text(X + 224.0, Y + 86.0, One.Who, 28.0, SvColour::Paper);
		P.Text(X + 224.0, Y + 136.0, One.Much, 54.0, SvColour::Paper);
		X += 564.0;
		if (X > 1300.0)
		{
			X = 96.0;
			Y += 284.0;
		}
	}
	if (View->Highlights.IsEmpty())
	{
		P.Text(96.0, Y, SvWords::Say(TEXT("ui.results.no_bonuses")), 24.0, SvColour::Quiet);
	}
}

void SSvMenu::Sums(FSvPaint& P) const
{
	double X = 96.0;
	double Y = 256.0;
	for (const FSvAward& One : View->Sums)
	{
		P.Plate(X, Y, 780.0, 44.0, SvColour::Ink);
		P.Text(X + 18.0, Y + 6.0, One.Says, 23.0, SvColour::Paper);
		P.Text(X + 560.0, Y + 6.0, SvWords::Say(TEXT("ui.results.times"), {One.Group}), 23.0, SvColour::Quiet, ESvAlign::Right);
		P.Text(X + 762.0, Y + 6.0, FString::FromInt(One.Points), 23.0, SvColour::Doubt, ESvAlign::Right);
		Y += 50.0;
		if (Y > 760.0)
		{
			Y = 256.0;
			X += 804.0;
		}
	}
	if (View->Sums.IsEmpty())
	{
		P.Text(96.0, 256.0, SvWords::Say(TEXT("ui.results.no_bonuses")), 24.0, SvColour::Quiet);
	}
	P.Text(1716.0, 800.0, SvWords::Say(TEXT("ui.results.total"), {View->Points}), 40.0, SvColour::Paper, ESvAlign::Right);
}

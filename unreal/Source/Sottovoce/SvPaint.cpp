#include "SvPaint.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"

namespace
{
	const FSlateBrush* White() { return FCoreStyle::Get().GetBrush("WhiteBrush"); }
	FSlateFontInfo Font(double Size, bool bBold) { return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", float(FMath::Max(Size, 1.0))); }
	/// A font's size is in points, and everything here in pixels.
	constexpr double PointsAPixel = 0.75;

	FVector2D OnRing(FVector2D Middle, FVector2D Radius, double Angle)
	{
		return Middle + FVector2D(FMath::Sin(Angle), -FMath::Cos(Angle)) * Radius;
	}

	int32 PiecesOf(double From, double To) { return FMath::Clamp(int32(FMath::Abs(To - From) / 0.06), 2, 128); }
}

FLinearColor SvColour::Persona(int32 Face)
{
	static const FLinearColor Hues[] = {FLinearColor(0.72f, 0.40f, 0.08f), FLinearColor(0.10f, 0.44f, 0.52f), FLinearColor(0.10f, 0.30f, 0.16f), FLinearColor(0.46f, 0.12f, 0.22f),
		FLinearColor(0.27f, 0.17f, 0.46f), FLinearColor(0.62f, 0.09f, 0.04f)};
	return Face >= 0 && Face < UE_ARRAY_COUNT(Hues) ? Hues[Face] : Quiet;
}

FSvPaint::FSvPaint(FSlateWindowElementList& InOut, const FGeometry& InGeometry, int32 InLayer)
	: Out(InOut), Geometry(InGeometry), Layer(InLayer)
{
	const FVector2D Size(Geometry.GetLocalSize());
	Unit = FMath::Min(Size.X / Wide, Size.Y / High);
	Origin = (Size - FVector2D(Wide, High) * Unit) * 0.5;
}

FVector2D FSvPaint::FromWindow(FVector2D Share) const { return (Share * FVector2D(Geometry.GetLocalSize()) - Origin) / FMath::Max(Unit, 0.01); }

void FSvPaint::Plate(double X, double Y, double W, double H, const FLinearColor& Colour)
{
	Picture(White(), X, Y, W, H, Colour);
}

void FSvPaint::Picture(const FSlateBrush* Brush, double X, double Y, double W, double H, const FLinearColor& Tint)
{
	FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(float(W * Unit), float(H * Unit)), FSlateLayoutTransform(Place({X, Y}))), Brush, ESlateDrawEffect::None, Tint);
}

void FSvPaint::Slate(double X, double Y, double W, double H, const FLinearColor& Colour, const FLinearColor& Edge, double Cut)
{
	TArray<FVector2D> Round = {{X + Cut, Y}, {X + W, Y}, {X + W, Y + H - Cut}, {X + W - Cut, Y + H}, {X, Y + H}, {X, Y + Cut}};
	Shape(Round, Colour);
	Round.Add(FVector2D(Round[0]));
	Line(Round, Edge, 1.6);
	// What is written on it lies above it.
	Above();
}

double FSvPaint::Width(const FString& Words, double Size, bool bBold) const
{
	const FVector2f Is = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Words, Font(Size * PointsAPixel * 4.0, bBold));
	return Is.X / 4.0;
}

void FSvPaint::Text(double X, double Y, const FString& Words, double Size, const FLinearColor& Colour, ESvAlign Align, bool bBold)
{
	const double W = Width(Words, Size, bBold);
	const double Left = Align == ESvAlign::Left ? X : Align == ESvAlign::Middle ? X - W * 0.5 : X - W;
	FSlateDrawElement::MakeText(Out, Layer, Geometry.ToPaintGeometry(FVector2f(float(W * Unit + 8.0), float(Size * 1.4 * Unit)), FSlateLayoutTransform(Place({Left, Y}))),
		Words, Font(Size * PointsAPixel * Unit, bBold), ESlateDrawEffect::None, Colour);
}

void FSvPaint::Mesh(const TArray<FVector2D>& Points, const TArray<FLinearColor>& Colours, const TArray<SlateIndex>& Corners)
{
	const FSlateRenderTransform& Turn = Geometry.GetAccumulatedRenderTransform();
	TArray<FSlateVertex> Vertices;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Turn, Place(Points[I]), FVector2f(0.5f, 0.5f), Colours[I].ToFColor(true)));
	}
	const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*White());
	FSlateDrawElement::MakeCustomVerts(Out, Layer, Handle, Vertices, Corners, nullptr, 0, 0);
}

void FSvPaint::Shape(const TArray<FVector2D>& Round, const FLinearColor& Colour)
{
	TArray<SlateIndex> Corners;
	for (int32 I = 2; I < Round.Num(); ++I)
	{
		Corners.Append({SlateIndex(0), SlateIndex(I - 1), SlateIndex(I)});
	}
	TArray<FLinearColor> Colours;
	Colours.Init(Colour, Round.Num());
	Mesh(Round, Colours, Corners);
}

void FSvPaint::Line(const TArray<FVector2D>& Way, const FLinearColor& Colour, double Thick)
{
	TArray<FVector2f> Points;
	for (const FVector2D& At : Way)
	{
		Points.Add(Place(At));
	}
	FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), MoveTemp(Points), ESlateDrawEffect::None, Colour, true, float(FMath::Max(Thick * Unit, 1.0)));
}

void FSvPaint::Arc(FVector2D Middle, FVector2D Radius, double From, double To, double Thick, const FLinearColor& Colour)
{
	TArray<FVector2D> Way;
	const int32 Pieces = PiecesOf(From, To);
	for (int32 I = 0; I <= Pieces; ++I)
	{
		Way.Add(OnRing(Middle, Radius, FMath::Lerp(From, To, double(I) / Pieces)));
	}
	Line(Way, Colour, Thick);
}

void FSvPaint::Wedge(FVector2D Middle, FVector2D Radius, double From, double To, double Inner, const FLinearColor& Colour)
{
	TArray<FVector2D> Points;
	TArray<FLinearColor> Colours;
	TArray<SlateIndex> Corners;
	const int32 Pieces = PiecesOf(From, To);
	for (int32 I = 0; I <= Pieces; ++I)
	{
		const double Angle = FMath::Lerp(From, To, double(I) / Pieces);
		Points.Add(OnRing(Middle, Radius * Inner, Angle));
		Points.Add(OnRing(Middle, Radius, Angle));
		Colours.Add(SvColour::Faded(Colour, 0.10));
		Colours.Add(Colour);
		if (I > 0)
		{
			const SlateIndex A = SlateIndex(2 * I - 2);
			Corners.Append({A, SlateIndex(A + 1), SlateIndex(A + 2), SlateIndex(A + 1), SlateIndex(A + 3), SlateIndex(A + 2)});
		}
	}
	Mesh(Points, Colours, Corners);
}

void FSvPaint::Everywhere(const FLinearColor& Colour)
{
	const FVector2D A = FromWindow({0.0, 0.0});
	const FVector2D B = FromWindow({1.0, 1.0});
	Plate(A.X, A.Y, B.X - A.X, B.Y - A.Y, Colour);
}

void FSvPaint::Edges(const FLinearColor& Colour, double Deep)
{
	const FVector2D A = FromWindow({0.0, 0.0});
	const FVector2D B = FromWindow({1.0, 1.0});
	const FVector2D In(Deep, Deep);
	const TArray<FVector2D> Points = {A, {B.X, A.Y}, B, {A.X, B.Y}, A + In, {B.X - Deep, A.Y + Deep}, B - In, {A.X + Deep, B.Y - Deep}};
	TArray<FLinearColor> Colours;
	Colours.Init(Colour, 4);
	for (int32 I = 0; I < 4; ++I)
	{
		Colours.Add(SvColour::Faded(Colour, 0.0));
	}
	TArray<SlateIndex> Corners;
	for (SlateIndex I = 0; I < 4; ++I)
	{
		const SlateIndex J = (I + 1) % 4;
		Corners.Append({I, J, SlateIndex(I + 4), J, SlateIndex(J + 4), SlateIndex(I + 4)});
	}
	Mesh(Points, Colours, Corners);
}

void FSvPaint::Clasp(FVector2D At, const FLinearColor& Colour, bool bShut)
{
	const auto Around = [&At](double Size) { return TArray<FVector2D>{At + FVector2D(0.0, -Size), At + FVector2D(Size, 0.0), At + FVector2D(0.0, Size), At + FVector2D(-Size, 0.0)}; };
	TArray<FVector2D> Edge = Around(19.0);
	Edge.Add(FVector2D(Edge[0]));
	if (bShut)
	{
		Shape(Around(24.0), SvColour::Deep);
		Shape(Around(12.0), Colour);
	}
	Line(Edge, Colour, 3.0);
}

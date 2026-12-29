// DRAWING THE SCREEN by the unit of a 1920 x 1080 one, whatever the window is: UI_UX_SPEC 1. What
// is wider than 16:9 keeps its instruments in the middle. Every colour the screen has is here.
#pragma once

#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

namespace SvColour
{
	inline const FLinearColor Ink(0.012f, 0.010f, 0.008f, 0.78f);
	inline const FLinearColor Deep(0.006f, 0.005f, 0.004f, 0.90f);
	inline const FLinearColor Paper(0.88f, 0.80f, 0.66f);
	inline const FLinearColor Quiet(0.50f, 0.45f, 0.37f);
	inline const FLinearColor Brass(0.62f, 0.38f, 0.10f);
	inline const FLinearColor Alarm(0.66f, 0.05f, 0.03f);
	inline const FLinearColor Doubt(0.80f, 0.48f, 0.05f);
	inline const FLinearColor Safe(0.10f, 0.36f, 0.60f);
	inline const FLinearColor Good(0.20f, 0.42f, 0.14f);
	/// By the core's number of a face: UI_UX_SPEC 7.2.
	FLinearColor Persona(int32 Face);
	inline FLinearColor Faded(FLinearColor Colour, double Share) { Colour.A *= float(Share); return Colour; }
}

enum class ESvAlign { Left, Middle, Right };

class FSvPaint
{
public:
	FSvPaint(FSlateWindowElementList& InOut, const FGeometry& InGeometry, int32 InLayer);

	void Plate(double X, double Y, double W, double H, const FLinearColor& Colour);
	/// The same with its corners cut, a brass line round it: what every sign and slate here has.
	void Slate(double X, double Y, double W, double H, const FLinearColor& Colour, const FLinearColor& Edge, double Cut = 10.0);
	void Text(double X, double Y, const FString& Words, double Size, const FLinearColor& Colour, ESvAlign Align = ESvAlign::Left, bool bBold = true);
	double Width(const FString& Words, double Size, bool bBold = true) const;
	void Shape(const TArray<FVector2D>& Round, const FLinearColor& Colour);
	void Line(const TArray<FVector2D>& Way, const FLinearColor& Colour, double Thick);
	/// A piece of a ring lying flat: angles from the top, clockwise, in radians.
	void Arc(FVector2D Middle, FVector2D Radius, double From, double To, double Thick, const FLinearColor& Colour);
	/// The same from the middle outwards, its colour gone where it begins.
	void Wedge(FVector2D Middle, FVector2D Radius, double From, double To, double Inner, const FLinearColor& Colour);
	/// A sign over somebody's head: open while one aims, shut once it holds.
	void Clasp(FVector2D At, const FLinearColor& Colour, bool bShut);
	void Picture(const FSlateBrush* Brush, double X, double Y, double W, double H, const FLinearColor& Tint = FLinearColor::White);
	/// The whole window, past the instruments' own band.
	void Everywhere(const FLinearColor& Colour);
	/// Dark or red from the edges inwards.
	void Edges(const FLinearColor& Colour, double Deep);
	/// Where a point of the window lies in these units.
	FVector2D FromWindow(FVector2D Share) const;
	void Above() { ++Layer; }
	int32 Reached() const { return Layer; }

	static constexpr double Wide = 1920.0;
	static constexpr double High = 1080.0;

private:
	FVector2f Place(FVector2D At) const { return FVector2f((At * Unit + Origin)); }
	void Mesh(const TArray<FVector2D>& Points, const TArray<FLinearColor>& Colours, const TArray<SlateIndex>& Corners);

	FSlateWindowElementList& Out;
	const FGeometry& Geometry;
	int32 Layer;
	double Unit = 1.0;
	FVector2D Origin = FVector2D::ZeroVector;
};

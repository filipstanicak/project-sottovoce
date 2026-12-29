#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

struct FSvView;
class FSvPaint;

/// The faces of the cast as they are cut for a portrait. Filled by ASvHud, empty without the art.
using FSvFaces = TArray<TSharedPtr<FSlateBrush>>;

/// The instruments of a match, laid out as the reference has them, in a look of our own (ADR-0033):
/// clock above, one's own standing left, the contract right, the Compass round the legs.
class SSvHudView : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSvHudView) {}
		SLATE_ARGUMENT(const FSvView*, View)
		SLATE_ARGUMENT(const FSvFaces*, Faces)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }

private:
	void Clock(FSvPaint& P) const;
	void Standing(FSvPaint& P) const;
	void Contract(FSvPaint& P) const;
	void Compass(FSvPaint& P) const;
	void Centre(FSvPaint& P) const;
	void Tricks(FSvPaint& P) const;
	void Awards(FSvPaint& P) const;
	void Deeds(FSvPaint& P) const;
	void Notices(FSvPaint& P) const;
	void Rows(FSvPaint& P) const;
	void Death(FSvPaint& P) const;
	void Marks(FSvPaint& P) const;

	const FSvView* View = nullptr;
	const FSvFaces* Faces = nullptr;
};

#pragma once

#include "CoreMinimal.h"
#include "SvHudView.h"
#include "Widgets/SLeafWidget.h"

struct FSvView;

enum class ESvScreen { None, Main, Figures, Options, Controls, Pause, Results };
enum class ESvAsk { Play, Resume, Leave, Quit, Look };

/// Every menu there is: a list on the left, whoever it is about on the right, and the same three
/// ways through it - mouse, keys, pad. It holds no rule and asks its owner for everything (ADR-0033).
class SSvMenu : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSvMenu) {}
		SLATE_ARGUMENT(const FSvView*, View)
		SLATE_ARGUMENT(const FSvFaces*, Faces)
		SLATE_ARGUMENT(TFunction<void(ESvAsk)>, Ask)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	void Open(ESvScreen Which);
	ESvScreen Shown() const { return Screen; }
	/// Which face the list is on: to be looked at before it is chosen.
	int32 Looked() const;

	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle&, bool) const override;
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry&, const FKeyEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	/// One line of a list. With `Value` it is changed to the left and right, otherwise it is pressed.
	struct FItem
	{
		FString Says;
		TFunction<void()> Press;
		TFunction<FString()> Value;
		TFunction<void(int32)> Change;
	};
	void Fill();
	void FillOptions();
	void Go(ESvScreen Which);
	void Back();
	void Move(int32 By);
	void Turn(int32 By);
	int32 ItemAt(const FGeometry& Geometry, const FPointerEvent& Event) const;
	FVector2D PlaceOf(int32 Item) const;
	FString Title() const;

	void Items(class FSvPaint& P) const;
	void Controls(FSvPaint& P) const;
	void About(FSvPaint& P) const;
	void Results(FSvPaint& P) const;
	void Standings(FSvPaint& P) const;
	void Highlights(FSvPaint& P) const;
	void Sums(FSvPaint& P) const;

	const FSvView* View = nullptr;
	const FSvFaces* Faces = nullptr;
	TFunction<void(ESvAsk)> Ask;
	TArray<FItem> List;
	ESvScreen Screen = ESvScreen::None;
	TArray<ESvScreen> Before;
	int32 At = 0;
	int32 Tab = 0;
	int32 FirstTab = 0;
};

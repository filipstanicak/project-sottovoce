#include "SvMenu.h"

#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "SvPaint.h"
#include "SvWords.h"
#include "sv/crowd.h"

namespace
{
	constexpr double ItemHigh = 56.0;
	constexpr double ItemWide = 480.0;
	constexpr int32 Tabs = 3;
}

void SSvMenu::Construct(const FArguments& Args)
{
	View = Args._View;
	Faces = Args._Faces;
	Ask = Args._Ask;
	SetCanTick(false);
	Open(ESvScreen::None);
#if !UE_BUILD_SHIPPING
	FParse::Value(FCommandLine::Get(), TEXT("SvTab="), FirstTab);
#endif
}

void SSvMenu::Open(ESvScreen Which)
{
	Before.Reset();
	Screen = Which;
	At = 0;
	Tab = FirstTab;
	Fill();
	SetVisibility(Which == ESvScreen::None ? EVisibility::Collapsed : EVisibility::Visible);
}

void SSvMenu::Go(ESvScreen Which)
{
	Before.Push(Screen);
	Screen = Which;
	At = Which == ESvScreen::Figures ? FSvSettings::Get().Face : 0;
	Fill();
	Ask(ESvAsk::Look);
}

void SSvMenu::Back()
{
	if (!Before.IsEmpty())
	{
		Screen = Before.Pop();
		At = 0;
		Fill();
		Ask(ESvAsk::Look);
	}
	else if (Screen == ESvScreen::Pause)
	{
		Ask(ESvAsk::Resume);
	}
}

int32 SSvMenu::Looked() const { return Screen == ESvScreen::Figures && At < sv::kPersonas ? At : FSvSettings::Get().Face; }

void SSvMenu::Fill()
{
	List.Reset();
	const auto Add = [this](const TCHAR* Key, TFunction<void()> Press) { List.Add({SvWords::Say(Key), MoveTemp(Press)}); };
	const auto Asks = [this](ESvAsk What) { return [this, What] { Ask(What); }; };
	const auto Goes = [this](ESvScreen Where) { return [this, Where] { Go(Where); }; };
	const auto Returns = [this] { Back(); };
	switch (Screen)
	{
	case ESvScreen::Main:
		Add(TEXT("menu.play"), Asks(ESvAsk::Play));
		Add(TEXT("menu.figures"), Goes(ESvScreen::Figures));
		Add(TEXT("menu.controls"), Goes(ESvScreen::Controls));
		Add(TEXT("menu.options"), Goes(ESvScreen::Options));
		Add(TEXT("menu.quit"), Asks(ESvAsk::Quit));
		break;
	case ESvScreen::Figures:
		for (int32 Face = 0; Face < sv::kPersonas; ++Face)
		{
			List.Add({SvWords::Persona(Face), [this, Face]
			{
				FSvSettings::Get().Face = Face;
				FSvSettings::Get().Save();
				Back();
			}});
		}
		Add(TEXT("menu.back"), Returns);
		break;
	case ESvScreen::Options: FillOptions(); Add(TEXT("menu.back"), Returns); break;
	case ESvScreen::Controls: Add(TEXT("menu.back"), Returns); break;
	case ESvScreen::Pause:
		Add(TEXT("menu.resume"), Asks(ESvAsk::Resume));
		Add(TEXT("menu.controls"), Goes(ESvScreen::Controls));
		Add(TEXT("menu.options"), Goes(ESvScreen::Options));
		Add(TEXT("menu.leave"), Asks(ESvAsk::Leave));
		break;
	case ESvScreen::Results:
		Add(TEXT("menu.again"), Asks(ESvAsk::Play));
		Add(TEXT("menu.leave"), Asks(ESvAsk::Leave));
		break;
	default: break;
	}
}

void SSvMenu::FillOptions()
{
	const auto Share = [](double Part) { return FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Part * 100.0)); };
	const auto Number = [this, Share](const TCHAR* Key, double FSvSettings::* Of, double Step, double Least, double Most)
	{
		List.Add({SvWords::Say(Key), nullptr, [Share, Of] { return Share(FSvSettings::Get().*Of); }, [=](int32 By)
		{
			double& Is = FSvSettings::Get().*Of;
			Is = FMath::Clamp(Is + By * Step, Least, Most);
			FSvSettings::Get().Save();
		}});
	};
	Number(TEXT("menu.look_speed"), &FSvSettings::LookSpeed, 0.1, 0.2, 3.0);
	List.Add({SvWords::Say(TEXT("menu.invert")), nullptr, [] { return SvWords::Say(FSvSettings::Get().bInvertLook ? TEXT("menu.on") : TEXT("menu.off")); }, [](int32)
	{
		FSvSettings::Get().bInvertLook = !FSvSettings::Get().bInvertLook;
		FSvSettings::Get().Save();
	}});
}

void SSvMenu::Move(int32 By)
{
	At = List.IsEmpty() ? 0 : (At + By + List.Num()) % List.Num();
	Ask(ESvAsk::Look);
}

void SSvMenu::Turn(int32 By)
{
	if (Screen == ESvScreen::Results)
	{
		Tab = (Tab + By + Tabs) % Tabs;
	}
	else if (List.IsValidIndex(At) && List[At].Change)
	{
		List[At].Change(By);
	}
}

FReply SSvMenu::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	const auto Is = [&Key](std::initializer_list<FKey> Any) { return Algo::Find(Any, Key) != nullptr; };
	if (Is({EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_LeftStick_Up})) { Move(-1); }
	else if (Is({EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_LeftStick_Down})) { Move(1); }
	else if (Is({EKeys::Left, EKeys::A, EKeys::Q, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftStick_Left, EKeys::Gamepad_LeftShoulder})) { Turn(-1); }
	else if (Is({EKeys::Right, EKeys::D, EKeys::E, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftStick_Right, EKeys::Gamepad_RightShoulder})) { Turn(1); }
	else if (Is({EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom}) && !Event.IsRepeat() && List.IsValidIndex(At))
	{
		if (List[At].Press)
		{
			// A copy: pressing it may fill the list anew.
			const TFunction<void()> Press = List[At].Press;
			Press();
		}
		else
		{
			Turn(1);
		}
	}
	else if (Is({EKeys::Escape, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_Special_Right}) && !Event.IsRepeat()) { Back(); }
	else { return FReply::Unhandled(); }
	return FReply::Handled();
}

FVector2D SSvMenu::PlaceOf(int32 Item) const
{
	const double Top = Screen == ESvScreen::Results ? 890.0 : Screen == ESvScreen::Controls ? 860.0 : 380.0;
	return {96.0, Top + Item * (ItemHigh + 8.0)};
}

int32 SSvMenu::ItemAt(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const FVector2D Size(Geometry.GetLocalSize());
	const FVector2D Local(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	const double Unit = FMath::Max(FMath::Min(Size.X / FSvPaint::Wide, Size.Y / FSvPaint::High), 0.01);
	const FVector2D Here = (Local - (Size - FVector2D(FSvPaint::Wide, FSvPaint::High) * Unit) * 0.5) / Unit;
	for (int32 I = 0; I < List.Num(); ++I)
	{
		const FVector2D From = PlaceOf(I);
		if (Here.X >= From.X && Here.X <= From.X + ItemWide && Here.Y >= From.Y && Here.Y <= From.Y + ItemHigh)
		{
			return I;
		}
	}
	return INDEX_NONE;
}

FReply SSvMenu::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	// Slate tells of a mouse that lies still as well, and that must not take the choice from the keys.
	const int32 On = Event.GetCursorDelta().IsNearlyZero() ? INDEX_NONE : ItemAt(Geometry, Event);
	if (On != INDEX_NONE && On != At)
	{
		At = On;
		Ask(ESvAsk::Look);
	}
	return FReply::Handled();
}

FReply SSvMenu::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const int32 On = ItemAt(Geometry, Event);
	if (On != INDEX_NONE)
	{
		At = On;
		if (List[On].Press)
		{
			const TFunction<void()> Press = List[On].Press;
			Press();
		}
		else
		{
			const double Middle = Geometry.GetAbsolutePosition().X + Geometry.GetAbsoluteSize().X * (96.0 + ItemWide * 0.75) / FSvPaint::Wide;
			Turn(Event.GetScreenSpacePosition().X < Middle ? -1 : 1);
		}
	}
	else if (Screen == ESvScreen::Results)
	{
		Turn(1);
	}
	return FReply::Handled().SetUserFocus(AsShared(), EFocusCause::Mouse);
}

#include "SvPresses.h"

#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"

namespace SvPresses
{
	/// Made when first asked for: the engine's keys are not there before it is.
	struct FTable
	{
		const FPress Rows[50] = {
			{TEXT("main menu"), EKeys::Down},
			{TEXT("on the figures"), EKeys::Enter},
			{TEXT("the figures"), EKeys::Down},
			{TEXT("the second of them"), EKeys::Escape},
			{TEXT("back in the main menu"), EKeys::Down},
			{TEXT("on the figures"), EKeys::Down},
			{TEXT("on the controls"), EKeys::Enter},
			{TEXT("the controls"), EKeys::Escape},
			{TEXT("back in the main menu"), EKeys::Up},
			{TEXT("on quit"), EKeys::Up},
			{TEXT("on the options"), EKeys::Enter},
			{TEXT("the options"), EKeys::Right},
			{TEXT("looks faster"), EKeys::Left},
			{TEXT("as before"), EKeys::Escape},
			{TEXT("back in the main menu"), EKeys::Enter},
			{TEXT("a match, counting down"), EKeys::MouseX, IE_Axis, 0.0f},
			{TEXT("a match, counting down"), EKeys::MouseX, IE_Axis, 0.0f},
			{TEXT("a match, counting down"), EKeys::MouseX, IE_Axis, 0.0f},
			{TEXT("a match, counting down"), EKeys::MouseX, IE_Axis, 0.0f},
			{TEXT("a match, counting down"), EKeys::MouseX, IE_Axis, 0.0f},
			{TEXT("it runs"), EKeys::W},
			{TEXT("W: walks"), EKeys::LeftShift},
			{TEXT("shift held: runs"), EKeys::LeftShift, IE_Released},
			{TEXT("shift let go: walks"), EKeys::MouseX, IE_Axis, 100.0f},
			{TEXT("mouse 100 right: yaw -0.22"), EKeys::MouseY, IE_Axis, 100.0f},
			{TEXT("mouse 100 up: pitch 0.22"), EKeys::LeftControl},
			{TEXT("control: blend-walks"), EKeys::SpaceBar},
			{TEXT("space: hopped and landed"), EKeys::LeftControl, IE_Released},
			{TEXT("control let go: walks"), EKeys::W, IE_Released},
			{TEXT("W let go: stands"), EKeys::Gamepad_LeftY, IE_Axis, 1.0f},
			{TEXT("pad stick full: walks"), EKeys::Gamepad_LeftY, IE_Axis, 0.25f},
			{TEXT("pad stick a little: blend"), EKeys::Gamepad_LeftY, IE_Axis, 0.0f},
			{TEXT("pad stick home: stands"), EKeys::Gamepad_RightX, IE_Axis, 1.0f},
			{TEXT("pad right stick: turns"), EKeys::Gamepad_RightX, IE_Axis, 0.0f},
			{TEXT("pad right stick home"), EKeys::Tab},
			{TEXT("tab: the standings"), EKeys::Tab, IE_Released},
			{TEXT("tab let go"), EKeys::Q},
			{TEXT("Q: smoke"), EKeys::F},
			{TEXT("F: another face"), EKeys::R},
			{TEXT("R: aims"), EKeys::R, IE_Released},
			{TEXT("R let go: locks onto somebody or nobody"), EKeys::LeftMouseButton},
			{TEXT("a blade at nobody"), EKeys::RightMouseButton},
			{TEXT("a fist at nobody"), EKeys::E},
			{TEXT("E: a seat, where there is one"), EKeys::Escape},
			{TEXT("escape: pause, mouse free"), EKeys::MouseX, IE_Axis, 100.0f},
			{TEXT("free mouse: same yaw"), EKeys::Escape},
			{TEXT("escape: plays on"), EKeys::Escape},
			{TEXT("pause"), EKeys::Up},
			{TEXT("on leaving"), EKeys::Enter},
			{TEXT("main menu, no match"), EKeys::Up},
		};
	};

	TConstArrayView<FPress> All()
	{
		static const FTable Table;
		return Table.Rows;
	}

	void Do(const FPress& Press, APlayerController& Player)
	{
		if (Press.Event == IE_Axis || Press.Key.IsMouseButton())
		{
			Player.InputKey(FInputKeyEventArgs(nullptr, INPUTDEVICEID_NONE, Press.Key, Press.Event, Press.Amount, false, 0));
			return;
		}
		const FKeyEvent Event(Press.Key, FModifierKeysState(), 0, false, 0, 0);
		if (Press.Event == IE_Pressed)
		{
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
		}
		else
		{
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		}
	}
}

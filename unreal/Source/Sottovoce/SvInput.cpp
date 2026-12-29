#include "SvInput.h"

#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "SvWords.h"

namespace
{
	constexpr double MouseSensitivity = 0.0022;  // Radians a count.
	constexpr double PadLookSpeed = 3.2;         // Radians a second at full tilt.

	/// A round dead zone, and full tilt still reaches one.
	FVector2D Stick(const APlayerController& Hands, FKey X, FKey Y, double DeadZone)
	{
		const FVector2D Raw(Hands.GetInputAnalogKeyState(X), Hands.GetInputAnalogKeyState(Y));
		const double Length = Raw.Size();
		if (Length <= DeadZone)
		{
			return FVector2D::ZeroVector;
		}
		return Raw / Length * FMath::Min((Length - DeadZone) / (1.0 - DeadZone), 1.0);
	}

	double Axis(const APlayerController& Hands, FKey Plus, FKey Minus)
	{
		return double(Hands.IsInputKeyDown(Plus)) - double(Hands.IsInputKeyDown(Minus));
	}

}

bool FSvInput::Marks(const APlayerController& Hands)
{
	return Hands.IsInputKeyDown(EKeys::R) || Hands.IsInputKeyDown(EKeys::MiddleMouseButton) || Hands.IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
}

void FSvInput::Look(const APlayerController& Hands, double Dt, const sv::Tuning& Tuning)
{
	float X = 0.0f;
	float Y = 0.0f;
	Hands.GetInputMouseDelta(X, Y);
	const FVector2D Pad = Stick(Hands, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY, Tuning.movement.stick_deadzone);
	Aims = Marks(Hands) ? Aims + Dt : 0.0;
	const FSvSettings& Likes = FSvSettings::Get();
	const double Scale = (Aims > Tuning.movement.run_resolve ? Tuning.camera.crowdscan_speed : 1.0) * Likes.LookSpeed;
	const double Up = Likes.bInvertLook ? -Scale : Scale;
	Yaw = FMath::UnwindRadians(Yaw - (X * MouseSensitivity + Pad.X * PadLookSpeed * Dt) * Scale);
	Pitch = FMath::Clamp(Pitch + (Y * MouseSensitivity + Pad.Y * PadLookSpeed * Dt) * Up, -UE_DOUBLE_HALF_PI, UE_DOUBLE_HALF_PI);
}

sv::Command FSvInput::Sample(const APlayerController& Hands, double Dt, const sv::Tuning& Tuning)
{
	const double DeadZone = Tuning.movement.stick_deadzone;
	const FVector2D PadMove = Stick(Hands, EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY, DeadZone);
	FVector2D Move = PadMove + FVector2D(Axis(Hands, EKeys::D, EKeys::A), Axis(Hands, EKeys::W, EKeys::S));
	if (Move.SizeSquared() > 1.0)
	{
		Move.Normalize();
	}

	sv::Command Command;
	Command.right = Move.X;
	Command.ahead = Move.Y;
	const auto Set = [&Command](int Bit, bool bOn) { Command.buttons |= bOn ? Bit : 0; };
	const bool bPadJump = Hands.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
	const bool bFast = Hands.IsInputKeyDown(EKeys::LeftShift) || Hands.IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)
		|| Hands.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis) >= Tuning.movement.trigger_run;
	const sv::SpeedGate::Want Want = Gate.update(bFast, Tuning);
	const bool bSprint = Want == sv::SpeedGate::Want::Sprint || (bFast && bPadJump);
	Set(sv::buttons::kRun, bSprint || Want != sv::SpeedGate::Want::None);
	Set(sv::buttons::kSprint, bSprint);
	Set(sv::buttons::kTraverse, bPadJump || Hands.IsInputKeyDown(EKeys::SpaceBar));
	Set(sv::buttons::kScan, Aims > Tuning.movement.run_resolve);
	const double Tilt = Move.Size();
	Set(sv::buttons::kSlow, Hands.IsInputKeyDown(EKeys::LeftControl) || Hands.IsInputKeyDown(EKeys::Gamepad_LeftThumbstick)
		|| (Tilt > 0.0 && Tilt <= Tuning.movement.stick_blendwalk_max));

	Command.look_yaw = Yaw;
	Command.look_pitch = Pitch;
	return sv::quantised(Command);
}

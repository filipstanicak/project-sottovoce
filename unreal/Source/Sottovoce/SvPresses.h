#pragma once

#include "Containers/ArrayView.h"
#include "Engine/EngineBaseTypes.h"
#include "InputCoreTypes.h"

class APlayerController;

/// What -SvHands presses, one a second: through every menu, into a match, through it and out again.
namespace SvPresses
{
	/// `Says` is what the presses before this one should have come to.
	struct FPress
	{
		const TCHAR* Says;
		FKey Key;
		EInputEvent Event = IE_Pressed;
		float Amount = 1.0f;
	};

	TConstArrayView<FPress> All();
	/// Keys go the way a real one does, to whatever has the focus; the mouse and the stick to the game.
	void Do(const FPress& Press, APlayerController& Player);
}

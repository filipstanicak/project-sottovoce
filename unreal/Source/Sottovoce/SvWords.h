// WHAT THE SCREEN SAYS comes from data/strings/en.csv, as in the reference build, and what the
// player has set comes from the game's own settings file.
#pragma once

#include "CoreMinimal.h"

namespace SvWords
{
	/// The words under this key. The key itself when there are none, so that it is seen.
	FString Say(const FString& Key);
	/// The same with {0}, {1} filled in.
	FString Say(const FString& Key, std::initializer_list<FStringFormatArg> With);
	/// By the core's number of a face.
	FString Persona(int32 Face);
	FString Bonus(int32 Kind);
	FString Place(int32 Place);
	FString Clock(int32 Seconds);
}

struct FSvSettings
{
	double LookSpeed = 1.0;
	bool bInvertLook = false;
	int32 Face = 0;

	static FSvSettings& Get();
	void Save() const;
};

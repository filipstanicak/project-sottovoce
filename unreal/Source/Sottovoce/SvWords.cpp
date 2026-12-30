#include "SvWords.h"

#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/Csv/CsvParser.h"

namespace
{
	const TCHAR* const Section = TEXT("Sottovoce");
	const TCHAR* const Personas[] = {TEXT("vetraio"), TEXT("lucerna"), TEXT("pesatore"), TEXT("cantatrice"), TEXT("cerusico"), TEXT("giullare")};
	/// In the order of sv::ScoreKind.
	const TCHAR* const Bonuses[] = {TEXT("contract"), TEXT("silent"), TEXT("patient"), TEXT("masked"), TEXT("focus"),
		TEXT("fromabove"), TEXT("blended"), TEXT("longhunt"), TEXT("vendetta"), TEXT("poisoned"), TEXT("variety"),
		TEXT("halfseen"), TEXT("reckless"), TEXT("stun"), TEXT("escape"), TEXT("closecall"), TEXT("death"),
		TEXT("firstblood"), TEXT("acrobatic"), TEXT("grounded"), TEXT("poacher"), TEXT("savior"), TEXT("chain"),
		TEXT("lure"), TEXT("shaken")};

	const TMap<FString, FString>& Table()
	{
		static const TMap<FString, FString> All = []
		{
			TMap<FString, FString> Read;
			FString Text;
			FFileHelper::LoadFileToString(Text, *(FPaths::ProjectDir() / TEXT("../data/strings/en.csv")));
			const FCsvParser Parser(MoveTemp(Text));
			for (const TArray<const TCHAR*>& Row : Parser.GetRows())
			{
				if (Row.Num() >= 2)
				{
					Read.Add(Row[0], Row[1]);
				}
			}
			return Read;
		}();
		return All;
	}
}

FString SvWords::Say(const FString& Key)
{
	const FString* Found = Table().Find(Key);
	return Found != nullptr ? *Found : Key;
}

FString SvWords::Say(const FString& Key, std::initializer_list<FStringFormatArg> With)
{
	return FString::Format(*Say(Key), FStringFormatOrderedArguments(With));
}

FString SvWords::Persona(int32 Face)
{
	return Face >= 0 && Face < UE_ARRAY_COUNT(Personas) ? Say(FString::Printf(TEXT("persona.%s.name"), Personas[Face])) : Say(TEXT("ui.contract.unknown"));
}

FString SvWords::Bonus(int32 Kind)
{
	return Kind >= 0 && Kind < UE_ARRAY_COUNT(Bonuses) ? Say(FString(TEXT("bonus.")) + Bonuses[Kind]) : FString();
}

FString SvWords::Place(int32 Place) { return Say(FString::Printf(TEXT("ui.place.%d"), FMath::Clamp(Place, 1, 6))); }

FString SvWords::Clock(int32 Seconds) { return FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60); }

FSvSettings& FSvSettings::Get()
{
	static FSvSettings Now = []
	{
		FSvSettings Read;
		GConfig->GetDouble(Section, TEXT("LookSpeed"), Read.LookSpeed, GGameUserSettingsIni);
		GConfig->GetBool(Section, TEXT("InvertLook"), Read.bInvertLook, GGameUserSettingsIni);
		GConfig->GetInt(Section, TEXT("Face"), Read.Face, GGameUserSettingsIni);
		Read.LookSpeed = FMath::Clamp(Read.LookSpeed, 0.2, 3.0);
		Read.Face = FMath::Clamp(Read.Face, 0, int32(UE_ARRAY_COUNT(Personas)) - 1);
		return Read;
	}();
	return Now;
}

void FSvSettings::Save() const
{
	GConfig->SetDouble(Section, TEXT("LookSpeed"), LookSpeed, GGameUserSettingsIni);
	GConfig->SetBool(Section, TEXT("InvertLook"), bInvertLook, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("Face"), Face, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

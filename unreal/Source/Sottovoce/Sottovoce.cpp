#include "GameMapsSettings.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"

namespace
{
	/// The engine quits when its first level is missing, and ours is in the private content
	/// repository. Without it an empty level opens, and ASvDistrict stands the boxes up in it.
	class FSottovoceModule : public FDefaultGameModuleImpl
	{
		virtual void StartupModule() override
		{
			if (!FPackageName::DoesPackageExist(UGameMapsSettings::GetGameDefaultMap()))
			{
				UGameMapsSettings::SetGameDefaultMap(TEXT("/Engine/Maps/Entry"));
			}
		}
	};
}

IMPLEMENT_PRIMARY_GAME_MODULE(FSottovoceModule, Sottovoce, "Sottovoce");

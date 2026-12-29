using UnrealBuildTool;

public class Sottovoce : ModuleRules
{
	public Sottovoce(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Every file on its own. Joined, two files' private names meet - and only once they are
		// committed, so whoever wrote them builds and whoever pulls them does not.
		bUseUnity = false;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SottovoceCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "AnimationCore", "AssetRegistry", "EngineSettings", "Slate", "SlateCore" });
	}
}

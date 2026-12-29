using UnrealBuildTool;

public class Sottovoce : ModuleRules
{
	public Sottovoce(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "SottovoceCore" });
		PrivateDependencyModuleNames.AddRange(new[] { "AnimationCore", "AssetRegistry", "EngineSettings", "Slate", "SlateCore" });
	}
}

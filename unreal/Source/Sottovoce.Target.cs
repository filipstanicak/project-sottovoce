using UnrealBuildTool;

public class SottovoceTarget : TargetRules
{
	public SottovoceTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Sottovoce");
	}
}

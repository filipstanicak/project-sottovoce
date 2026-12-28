using UnrealBuildTool;

public class SottovoceServerTarget : TargetRules
{
	public SottovoceServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Sottovoce");
	}
}

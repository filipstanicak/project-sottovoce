using UnrealBuildTool;

public class SottovoceEditorTarget : TargetRules
{
	public SottovoceEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Sottovoce");
	}
}

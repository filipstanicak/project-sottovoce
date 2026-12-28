using UnrealBuildTool;

/// The rules, and nothing of Unreal but this module's registration (ADR-0028).
public class SottovoceCore : ModuleRules
{
	public SottovoceCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		PrivateDependencyModuleNames.Add("Core");
	}
}

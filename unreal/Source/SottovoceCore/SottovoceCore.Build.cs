using UnrealBuildTool;

/// The rules, and nothing of Unreal but this module's registration (ADR-0028).
public class SottovoceCore : ModuleRules
{
	public SottovoceCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		// Every file on its own. Joined, two files' private names meet - and only once they are
		// committed, so whoever wrote them builds and whoever pulls them does not.
		bUseUnity = false;
		PrivateDependencyModuleNames.Add("Core");
		if (Target.LinkType == TargetLinkType.Modular)
		{
			PublicDefinitions.Add("SV_SHARED=1");
			PrivateDefinitions.Add("SV_INSIDE=1");
		}
	}
}

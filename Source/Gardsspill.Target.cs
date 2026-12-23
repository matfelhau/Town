using UnrealBuildTool;

public class GardsspillTarget : TargetRules
{
	public GardsspillTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Gardsspill");
	}
}

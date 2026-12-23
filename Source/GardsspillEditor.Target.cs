using UnrealBuildTool;

public class GardsspillEditorTarget : TargetRules
{
	public GardsspillEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Gardsspill");
	}
}

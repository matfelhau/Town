using UnrealBuildTool;

public class Gardsspill : ModuleRules
{
	public Gardsspill(ReadOnlyTargetRules Target) : base(Target)
	{
		bUseUnity = false;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "ApplicationCore", "ImageCore", "RenderCore", "RHI", "ProceduralMeshComponent" });
	}
}

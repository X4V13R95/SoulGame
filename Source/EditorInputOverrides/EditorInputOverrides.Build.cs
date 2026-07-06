using UnrealBuildTool;

public class EditorInputOverrides : ModuleRules
{
	public EditorInputOverrides(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", 
			"CoreUObject", 
			"Engine",
			"UnrealEd",
			"Slate",
			"SlateCore",
			"InputCore",
			"DeveloperSettings"
		});
	}
}
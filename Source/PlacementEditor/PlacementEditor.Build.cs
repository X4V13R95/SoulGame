using UnrealBuildTool;

public class PlacementEditor : ModuleRules
{
    public PlacementEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core",
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "CoreUObject",
                "Engine",
                "Slate",
                "SlateCore",
                "PlacementMode",
                "UnrealEd",
                "EditorFramework",
                "DeveloperSettings"
            }
        );
    }
}
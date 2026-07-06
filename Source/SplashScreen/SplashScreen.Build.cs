using UnrealBuildTool;

public class SplashScreen : ModuleRules
{
	public SplashScreen(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"UMG",
			"DeveloperSettings"
		});
	}
}

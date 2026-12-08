using UnrealBuildTool;

public class SignalUnderLights : ModuleRules
{
	public SignalUnderLights(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "UMG", "Slate", "SlateCore", "AudioExtensions"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// Allow #include "Interaction/..." from module root (no Public/Private split yet)
		PublicIncludePaths.Add(ModuleDirectory);
		PrivateIncludePaths.Add(ModuleDirectory);
	}
}

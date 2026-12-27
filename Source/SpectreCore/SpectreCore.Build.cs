// Star Wars: The Spectre - core gameplay module.

using UnrealBuildTool;

public class SpectreCore : ModuleRules
{
	public SpectreCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Files are grouped by feature folder (Story/, Quests/, ...), so includes are written from the module root.
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "GameplayTags",
			"AIModule", "GameplayStateTreeModule", "StateTreeModule"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "EngineSettings", "LevelSequence", "MovieScene", "NavigationSystem", "ProceduralMeshComponent", "Slate", "SlateCore" });
	}
}

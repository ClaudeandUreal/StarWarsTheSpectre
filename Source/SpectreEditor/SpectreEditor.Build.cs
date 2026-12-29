// Star Wars: The Spectre - editor-only content pipeline.

using UnrealBuildTool;

public class SpectreEditor : ModuleRules
{
	public SpectreEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "GameplayTags",
			"UnrealEd", "AssetRegistry", "Json", "JsonUtilities", "MaterialEditor", "AudioEditor", "NavigationSystem",
			"AIModule", "GameplayStateTreeModule", "StateTreeModule", "StateTreeEditorModule", "PropertyBindingUtils",
			"LevelSequence", "MovieScene", "MovieSceneTracks", "MeshDescription", "StaticMeshDescription", "ImageCore", "SpectreCore"
		});
	}
}

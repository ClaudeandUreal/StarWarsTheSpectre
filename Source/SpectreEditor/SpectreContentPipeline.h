// Star Wars: The Spectre - builds content assets from their sources.

#pragma once

#include "Commandlets/Commandlet.h"
#include "CoreMinimal.h"
#include "SpectreContentPipeline.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSpectreContent, Log, All);

namespace SpectreContentPipeline
{
	/**
	 * Narrative/*.json is the source of truth for quests, dialogue and the cast: it can be reviewed and merged as text.
	 * Nothing is written unless every file parses and validates. Unchanged assets are left alone.
	 */
	bool ImportNarrative();

	/** Combat/*.json is the source of truth for attacks, fighters, Force powers and tuning. Works like the narrative import. */
	bool ImportCombat();

	/** Materials, synthesised sounds and the enemy StateTree. Existing assets are kept unless bRebuild. */
	bool BuildCombatArt(bool bRebuild);

	/** Input actions and contexts. Existing assets are kept unless bRebuild, so key changes made in the editor survive. */
	bool BuildInput(bool bRebuild);

	/** Greybox maps. Existing maps are kept unless bRebuild, so work done in the editor survives. Only limits it to the named maps. */
	bool BuildGreybox(bool bRebuild, const TArray<FString>& Only = {});

	/** Saves an asset or map to its package file. */
	bool SaveAsset(UObject& Asset);
}

/**
 * UnrealEditor-Cmd <project> -run=SpectreContent [-Narrative] [-Combat] [-Art] [-Input] [-Greybox] [-Rebuild] [-Only=Map,Map]
 * Without a step name, all of them run.
 */
UCLASS()
class USpectreContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};

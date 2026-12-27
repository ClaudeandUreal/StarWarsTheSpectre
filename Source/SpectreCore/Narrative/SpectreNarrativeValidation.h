// Star Wars: The Spectre - checks that narrative data cannot leave the player stuck.

#pragma once

#include "CoreMinimal.h"

struct FSpectreCastData;
struct FSpectreEconomyData;
struct FSpectreDialogueData;
struct FSpectreQuestData;

/** Each function returns readable problems; an empty array means the data is sound. */
namespace SpectreNarrativeValidation
{
	SPECTRECORE_API TArray<FString> ValidateQuest(const FSpectreQuestData& Quest);

	/** Cast is optional; without it speaker ids are not checked. */
	SPECTRECORE_API TArray<FString> ValidateDialogue(const FSpectreDialogueData& Dialogue, const FSpectreCastData* Cast = nullptr);

	/** Checks that quests and dialogue refer to things that exist, including the dialogue an objective waits for. */
	SPECTRECORE_API TArray<FString> ValidateReferences(const TArray<FSpectreQuestData>& Quests, const TArray<FSpectreDialogueData>& Dialogues, const FSpectreCastData& Cast, const FSpectreEconomyData& Economy);
}

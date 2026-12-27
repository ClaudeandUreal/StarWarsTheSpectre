// Star Wars: The Spectre - native gameplay tags.

#pragma once

#include "NativeGameplayTags.h"

/**
 * Persistent story flags. The names match the canonical identifiers in GDD 15.1.
 * Values that can be derived from other state (for example JediTrials_Available) are deliberately
 * not flags: see FSpectreStoryRules.
 */
namespace SpectreTags
{
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Story);

	// Prologue
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Knows_Resolute_Plans);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Gave_Resolute_Plans_To_Sith);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Interrogation_Release_Closed);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Admitted_Resolute_Leak_To_Council);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(JediTrials_Completed);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Jorad_In_Temple);

	// Coruscant
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Lightsaber_Built);

	// Senate
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SenateAlliance_Eligible);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SenateAlliance_Active);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(SenateCorruption_Resolved);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(TempleSiege_Completed);

	// Investigation
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(CorruptionEvidence_Acquired);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Harrower_SidedWithTovan);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Harrower_SidedWithNira);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Spectre_TrackerAttached);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Spectre_TrackerDestroyed);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Spectre_Located);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Spectre_PlayerOwned);

	// Path campaigns
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(KorribanCampaign_Completed);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(NewOrder_BaseDefended);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(BountyHunter_ThreeContractsComplete);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(BountyHunter_RevengeComplete);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(BountyHunter_AlternativeRoute);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(NoLooseEnds_Completed);

	// Finale
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dathomir_Slaves_Freed);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(VarnakVeyr_KilledByPlayer);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(VarnakVeyr_KilledByCompanion);
	SPECTRECORE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Dathomir_FinaleSurvived);
}

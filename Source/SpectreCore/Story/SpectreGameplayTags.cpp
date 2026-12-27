// Star Wars: The Spectre - native gameplay tags.

#include "Story/SpectreGameplayTags.h"

namespace SpectreTags
{
	UE_DEFINE_GAMEPLAY_TAG(State_Attacking, "State.Combat.Attacking");
	UE_DEFINE_GAMEPLAY_TAG(State_Blocking, "State.Combat.Blocking");
	UE_DEFINE_GAMEPLAY_TAG(State_Parrying, "State.Combat.Parrying");
	UE_DEFINE_GAMEPLAY_TAG(State_Dodging, "State.Combat.Dodging");
	UE_DEFINE_GAMEPLAY_TAG(State_UsingForce, "State.Combat.UsingForce");
	UE_DEFINE_GAMEPLAY_TAG(State_Staggered, "State.Combat.Staggered");
	UE_DEFINE_GAMEPLAY_TAG(State_GuardBroken, "State.Combat.GuardBroken");
	UE_DEFINE_GAMEPLAY_TAG(State_Exposed, "State.Combat.Exposed");
	UE_DEFINE_GAMEPLAY_TAG(State_Dead, "State.Combat.Dead");

	UE_DEFINE_GAMEPLAY_TAG(Story, "Story");
	UE_DEFINE_GAMEPLAY_TAG(Knows_Resolute_Plans, "Story.Knows_Resolute_Plans");
	UE_DEFINE_GAMEPLAY_TAG(Gave_Resolute_Plans_To_Sith, "Story.Gave_Resolute_Plans_To_Sith");
	UE_DEFINE_GAMEPLAY_TAG(Interrogation_Release_Closed, "Story.Interrogation_Release_Closed");
	UE_DEFINE_GAMEPLAY_TAG(Admitted_Resolute_Leak_To_Council, "Story.Admitted_Resolute_Leak_To_Council");
	UE_DEFINE_GAMEPLAY_TAG(JediTrials_Completed, "Story.JediTrials_Completed");
	UE_DEFINE_GAMEPLAY_TAG(Jorad_In_Temple, "Story.Jorad_In_Temple");
	UE_DEFINE_GAMEPLAY_TAG(Lightsaber_Confiscated, "Story.Lightsaber_Confiscated");

	UE_DEFINE_GAMEPLAY_TAG(Lightsaber_Built, "Story.Lightsaber_Built");
	UE_DEFINE_GAMEPLAY_TAG(SenateAlliance_Eligible, "Story.SenateAlliance_Eligible");
	UE_DEFINE_GAMEPLAY_TAG(SenateAlliance_Active, "Story.SenateAlliance_Active");
	UE_DEFINE_GAMEPLAY_TAG(SenateCorruption_Resolved, "Story.SenateCorruption_Resolved");
	UE_DEFINE_GAMEPLAY_TAG(TempleSiege_Completed, "Story.TempleSiege_Completed");
	UE_DEFINE_GAMEPLAY_TAG(CorruptionEvidence_Acquired, "Story.CorruptionEvidence_Acquired");
	UE_DEFINE_GAMEPLAY_TAG(Harrower_SidedWithTovan, "Story.Harrower_SidedWithTovan");
	UE_DEFINE_GAMEPLAY_TAG(Harrower_SidedWithNira, "Story.Harrower_SidedWithNira");
	UE_DEFINE_GAMEPLAY_TAG(Spectre_TrackerAttached, "Story.Spectre_TrackerAttached");
	UE_DEFINE_GAMEPLAY_TAG(Spectre_TrackerDestroyed, "Story.Spectre_TrackerDestroyed");
	UE_DEFINE_GAMEPLAY_TAG(Spectre_Located, "Story.Spectre_Located");
	UE_DEFINE_GAMEPLAY_TAG(Spectre_PlayerOwned, "Story.Spectre_PlayerOwned");
	UE_DEFINE_GAMEPLAY_TAG(KorribanCampaign_Completed, "Story.KorribanCampaign_Completed");
	UE_DEFINE_GAMEPLAY_TAG(NewOrder_BaseDefended, "Story.NewOrder_BaseDefended");
	UE_DEFINE_GAMEPLAY_TAG(BountyHunter_ThreeContractsComplete, "Story.BountyHunter_ThreeContractsComplete");
	UE_DEFINE_GAMEPLAY_TAG(BountyHunter_RevengeComplete, "Story.BountyHunter_RevengeComplete");
	UE_DEFINE_GAMEPLAY_TAG(BountyHunter_AlternativeRoute, "Story.BountyHunter_AlternativeRoute");
	UE_DEFINE_GAMEPLAY_TAG(NoLooseEnds_Completed, "Story.NoLooseEnds_Completed");
	UE_DEFINE_GAMEPLAY_TAG(Dathomir_Slaves_Freed, "Story.Dathomir_Slaves_Freed");
	UE_DEFINE_GAMEPLAY_TAG(VarnakVeyr_KilledByPlayer, "Story.VarnakVeyr_KilledByPlayer");
	UE_DEFINE_GAMEPLAY_TAG(VarnakVeyr_KilledByCompanion, "Story.VarnakVeyr_KilledByCompanion");
	UE_DEFINE_GAMEPLAY_TAG(Dathomir_FinaleSurvived, "Story.Dathomir_FinaleSurvived");
}

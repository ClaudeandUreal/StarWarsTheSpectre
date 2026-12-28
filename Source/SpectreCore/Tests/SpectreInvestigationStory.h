// Star Wars: The Spectre - plays the investigation on the story level, for every test that starts there or later.

#pragma once

#include "Tests/SpectreCoruscantStory.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SpectreInvestigationTests
{
	using SpectreCoruscantTests::Dispatch;
	using SpectreCoruscantTests::HasFlag;
	using SpectreCoruscantTests::IsActive;
	using SpectreCoruscantTests::IsDone;

	inline const FName Delegation(TEXT("M6_1_NeutralDelegation"));
	inline const FName Passage(TEXT("M6_2_ReachingTheWreck"));
	inline const FName Wreck(TEXT("M6_3_HarrowerWreck"));
	inline const FName Sticker(TEXT("M6_4_EriaduSticker"));
	inline const FName Cinderworks(TEXT("M7_1_Cinderworks"));
	inline const FName Signal(TEXT("M7_2_CatchTheSignal"));
	inline const FName Vanguard(TEXT("M7_3_VanguardStation"));
	inline const FName DeadDrop(TEXT("M7_4_DeadDrop"));
	inline const FName Traitors(TEXT("M8_1_ReturnToCoruscant"));
	inline const FName Temple(TEXT("M8_1a_TempleLeak"));
	inline const FName Senate(TEXT("M8_1b_SenateLeak"));
	inline const FName LowerCity(TEXT("M8_1c_UnderworldLeak"));
	inline const FName Korriban(TEXT("M8_1d_Korriban"));
	inline const FName Courier(TEXT("M8_1e_NeutralHands"));

	/** Through the senator's letter, by way of the Sith house or of Strategic Command. */
	inline void ReachSenate(FSpectreTestGame& Game, bool bSith = false, ESpectreEscapeMethod Method = ESpectreEscapeMethod::Solo)
	{
		SpectreCoruscantTests::Settle(Game, Method);
		if (bSith) { SpectreCoruscantTests::TakeSithTrial(Game, TEXT("Spare")); } else { SpectreCoruscantTests::Evaluate(Game, TEXT("Senate")); }
		Talk(Game, TEXT("OrlinLetter"));
		Talk(Game, TEXT("RaalTernDoor"));
	}

	inline void HearDelegation(FSpectreTestGame& Game, const TArray<FName>& ToThorne = { TEXT("Jedi"), TEXT("Agree") }, const TArray<FName>& ToNalia = { TEXT("Accept") })
	{
		Dispatch(Game, { TEXT("Delegation.Arrived") });
		Talk(Game, TEXT("OrlinWelcome"));
		Talk(Game, TEXT("VeyrProgress"));
		Talk(Game, TEXT("ThorneOversight"), ToThorne);
		Talk(Game, TEXT("NaliaDelegation"), ToNalia);
		Talk(Game, TEXT("BeranDelegation"));
		Talk(Game, TEXT("TernSecurity"), { TEXT("Else") });
		Talk(Game, TEXT("OrlinCharge"));
	}

	inline void SearchWreck(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("HarrowerArrival"));
		Talk(Game, TEXT("HarrowerBridge"), { TEXT("Marks") });
		Talk(Game, TEXT("HarrowerOvercharge"));
		Talk(Game, TEXT("HarrowerTacticalLog"));
	}

	inline void FindSticker(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("HarrowerLog"));
		Talk(Game, TEXT("HarrowerDroid"));
		Talk(Game, TEXT("OrlinHolocomm"));
	}

	inline void ClearCinderworks(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("CinderworksArrival"));
		Talk(Game, TEXT("NaraShift"));
		Talk(Game, TEXT("ComponentKnees"));
		Talk(Game, TEXT("ComponentEyes"));
		Talk(Game, TEXT("ComponentLabels"));
		Dispatch(Game, { TEXT("Encounter.Cinderworks.Assembly"), TEXT("Encounter.Cinderworks.Saboteurs"), TEXT("Encounter.Cinderworks.Bodyguard") });
	}

	inline void AttachTracker(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("JinxMeeting"));
		Game.Story->SetFlag(SpectreTags::Spectre_TrackerAttached);
		Dispatch(Game, { TEXT("Tracker.DuelOver") });
		Talk(Game, TEXT("AxiomDeparture"));
	}

	inline void HoldVanguard(FSpectreTestGame& Game)
	{
		Dispatch(Game, { TEXT("Vanguard.Arrived") });
		Talk(Game, TEXT("RuskVanguard"));
		Dispatch(Game, { TEXT("Encounter.Vanguard.Hangar") });
		Talk(Game, TEXT("RuskPlatform"));
		Dispatch(Game, { TEXT("Vanguard.Breaker"), TEXT("Vanguard.Breaker"), TEXT("Vanguard.Breaker") });
		Talk(Game, TEXT("PlatformConsole"));
		Dispatch(Game, { TEXT("Encounter.Vanguard.Reactor"), TEXT("Encounter.Vanguard.Bodyguard"), TEXT("Encounter.Vanguard.Craft"), TEXT("Vanguard.CraftReleased") });
		Talk(Game, TEXT("RuskAftermath"));
	}

	inline void TakeDeadDrop(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("DeadDropArrival"));
		Dispatch(Game, { TEXT("Encounter.DeadDrop.RepairBay"), TEXT("DeadDrop.MastDown"), TEXT("DeadDrop.MastDown"), TEXT("DeadDrop.MastDown"), TEXT("Encounter.DeadDrop.Array") });
		Talk(Game, TEXT("AxiomVault"));
		Dispatch(Game, { TEXT("Encounter.DeadDrop.Axiom") });
		Talk(Game, TEXT("JinxFarewell"));
		Talk(Game, TEXT("ColumnRepublic"));
		Talk(Game, TEXT("ColumnSith"));
		Talk(Game, TEXT("ColumnKeys"));
	}

	/** From the Senate's door to the pirates' data. */
	inline void Investigate(FSpectreTestGame& Game, const TArray<FName>& ToThorne = { TEXT("Jedi"), TEXT("Agree") }, const TArray<FName>& ToNalia = { TEXT("Accept") })
	{
		HearDelegation(Game, ToThorne, ToNalia);
		Talk(Game, TEXT("JunoPassage"), { TEXT("Fly"), TEXT("Wreck"), TEXT("Know"), TEXT("Go") });
		SearchWreck(Game);
		FindSticker(Game);
		ClearCinderworks(Game);
		AttachTracker(Game);
		HoldVanguard(Game);
		TakeDeadDrop(Game);
		Talk(Game, TEXT("OrlinEvidence"));
	}

	/** Back on Coruscant with the pirates' data, and every investigation on offer. */
	inline void ReachTraitors(FSpectreTestGame& Game, bool bSith = false, const TArray<FName>& ToThorne = { TEXT("Jedi"), TEXT("Agree") }, const TArray<FName>& ToNalia = { TEXT("Accept") })
	{
		ReachSenate(Game, bSith);
		Investigate(Game, ToThorne, ToNalia);
	}

	inline void SolveTemple(FSpectreTestGame& Game, FName Answer)
	{
		Talk(Game, TEXT("MeralArchive"));
		Talk(Game, TEXT("ArchiveAccessLog"));
		Talk(Game, TEXT("ArchiveReports"));
		Talk(Game, TEXT("ArchiveRota"));
		Talk(Game, TEXT("MeralArchive"), { TEXT("Selan") });
		Talk(Game, TEXT("MeralArchive"), { TEXT("Davin") });
		Talk(Game, TEXT("DavinReading"), { Answer });
	}

	inline void ReadRecords(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("RecordsLedger"));
		Talk(Game, TEXT("RecordsContracts"));
		Talk(Game, TEXT("RecordsLetters"));
		Talk(Game, TEXT("IlanDace"));
	}

	inline void FindBroker(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("MeliBrokers"));
		Talk(Game, TEXT("PaymentPolice"));
		Talk(Game, TEXT("PaymentCounting"));
		Talk(Game, TEXT("PaymentDock"));
	}

	inline void SearchKorriban(FSpectreTestGame& Game)
	{
		Dispatch(Game, { TEXT("Korriban.Arrived") });
		Talk(Game, TEXT("VorunKorriban"));
		Talk(Game, TEXT("KorribanComm"));
		Talk(Game, TEXT("KorribanTomb"));
		Talk(Game, TEXT("TavikRecords"), { TEXT("Safe") });
	}
}

#endif

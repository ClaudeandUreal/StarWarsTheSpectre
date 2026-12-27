// Star Wars: The Spectre - plays the Coruscant hub on the story level, for every test that starts there or later.

#pragma once

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreGameplayTags.h"

namespace SpectreCoruscantTests
{
	inline const FName Workshop(TEXT("M4_2_BuildALightsaber"));
	inline const FName Trials(TEXT("M4_3_JediTrials"));
	inline const FName Sith(TEXT("M4_4_SithInitiation"));
	inline const FName NewOrder(TEXT("M4_5_NewOrderFirstSteps"));
	inline const FName Crossroads(TEXT("M5_1_Crossroads"));
	inline const FName Underworld(TEXT("M5_2_Underworld"));
	inline const FName Prove(TEXT("M5_3_ProveYourself"));
	inline const FName Command(TEXT("M5_4_StrategicCommand"));
	inline const FName Contracts(TEXT("M5_5_IndependentContracts"));
	inline const FName Invitation(TEXT("M5_6_SenatorsInvitation"));

	inline bool HasFlag(const FSpectreTestGame& Game, const TCHAR* Name)
	{
		return Game.State().HasFlag(FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Story.")) + Name)));
	}

	inline void Dispatch(FSpectreTestGame& Game, const TArray<FName>& Events)
	{
		for (const FName Event : Events) { Game.Quests->DispatchEvent(Event); }
	}

	inline bool IsActive(const FSpectreTestGame& Game, FName QuestId) { return Game.Quests->GetStatus(QuestId) == ESpectreQuestStatus::Active; }
	inline bool IsDone(const FSpectreTestGame& Game, FName QuestId) { return Game.Quests->GetStatus(QuestId) == ESpectreQuestStatus::Completed; }

	/** Escapes, and answers the Council. */
	inline void Debrief(FSpectreTestGame& Game, ESpectreEscapeMethod Method, const TArray<FName>& Answers = {})
	{
		Game.Story->SetFlag(SpectreTags::Knows_Resolute_Plans);
		if (Method == ESpectreEscapeMethod::Cooperation) { Game.Story->ResolveInterrogation(true); }
		Game.Story->Escape(Method);
		Game.Quests->StartQuest(SpectreTestQuests::Council);
		Talk(Game, TEXT("CouncilDebrief"), Answers);
	}

	/** On to the Crossroads, with a lightsaber. */
	inline void Settle(FSpectreTestGame& Game, ESpectreEscapeMethod Method, const TArray<FName>& Answers = {})
	{
		Debrief(Game, Method, Answers);
		Talk(Game, TEXT("WorkshopKeeper"), { TEXT("Keep") });
		Game.Armoury->BuildLightsaber(Game.Armoury->GetSaberCatalogue().Standard);
		Dispatch(Game, { TEXT("Crossroads.Arrived") });
		Talk(Game, TEXT("MeliSorn"), { TEXT("Take"), TEXT("Leave") });
	}

	inline void TakeTrials(FSpectreTestGame& Game, FName Judgement)
	{
		Talk(Game, TEXT("RhyneTrials"));
		Dispatch(Game, { TEXT("Encounter.Trials.Marksman"), TEXT("Encounter.Trials.Duelist"), TEXT("Encounter.Trials.Pair") });
		Talk(Game, TEXT("SelanChallenge"));
		Dispatch(Game, { TEXT("Encounter.Trials.Duel"), TEXT("Trials.RemotesSurvived") });
		Talk(Game, TEXT("TrialDoor"), { Judgement });
		Talk(Game, TEXT("RhyneKnighting"));
	}

	inline void TakeSithTrial(FSpectreTestGame& Game, FName Fate)
	{
		Talk(Game, TEXT("VorunMessage"), { TEXT("Want"), TEXT("Accept") });
		Talk(Game, TEXT("NiraThreshold"));
		Dispatch(Game, { TEXT("Encounter.Sith.Initiates") });
		Talk(Game, TEXT("SithDroidConsole"), { TEXT("Cut") });
		Talk(Game, TEXT("SithExaminer"), { TEXT("Wait") });
		Dispatch(Game, { TEXT("Encounter.Sith.Examiner") });
		Talk(Game, TEXT("SithRival"), { Fate });
		Talk(Game, TEXT("VorunWelcome"));
	}

	inline void FoundNewOrder(FSpectreTestGame& Game, FName SenatorDialogue, const TArray<FName>& Grant, const TArray<FName>& Terms)
	{
		Talk(Game, TEXT("JoradNewOrder"), { TEXT("Accept") });
		Talk(Game, TEXT("MalastareDelegation"), { TEXT("Principle"), TEXT("Honest") });
		Talk(Game, TEXT("KelnGrant"), Grant);
		Talk(Game, SenatorDialogue, Terms);
	}

	inline void ReachVorga(FSpectreTestGame& Game)
	{
		Talk(Game, TEXT("MeliSorn"), { TEXT("Fang"), TEXT("Leave") });
		Dispatch(Game, { TEXT("LowerLevels.Arrived"), TEXT("LowerLevels.CourtReached") });
		Talk(Game, TEXT("VorgaAudience"), { TEXT("Work"), TEXT("Accept") });
	}

	inline void Evaluate(FSpectreTestGame& Game, FName Recipient)
	{
		Talk(Game, TEXT("ArenCrossroads"), { TEXT("Accept") });
		Talk(Game, TEXT("RuskHolocomm"));
		Talk(Game, TEXT("ReportConvoy"));
		Talk(Game, TEXT("ReportPatrol"));
		Talk(Game, TEXT("ReportSighting"));
		Talk(Game, TEXT("ArenReports"), { TEXT("Sighting") });
		Talk(Game, TEXT("AdjutantDoor"), { TEXT("Tell") });
		Talk(Game, TEXT("ArenDecision"), { Recipient });
	}

	inline void CloseContract(FSpectreTestGame& Game, FName Notice, FName End)
	{
		Talk(Game, TEXT("BountyBoard"), { Notice, TEXT("Leave") });
		if (Notice == TEXT("Vorn"))
		{
			Dispatch(Game, { TEXT("Bounty.VornSign"), TEXT("Bounty.VornSign"), TEXT("Bounty.VornSign") });
			Talk(Game, TEXT("VornKade"));
			Dispatch(Game, { TEXT("Encounter.Bounty.VornKade") });
			Talk(Game, TEXT("VornFate"), { End });
		}
		else if (Notice == TEXT("Ghakko"))
		{
			Talk(Game, TEXT("DenHatch"));
			Talk(Game, TEXT("DenDealer"));
			Dispatch(Game, { TEXT("Encounter.Bounty.Ghakko") });
			Talk(Game, TEXT("GhakkoFate"), { End });
		}
		else
		{
			Dispatch(Game, { TEXT("Bounty.TarinTrace"), TEXT("Bounty.TarinTrace"), TEXT("Bounty.TarinTrace") });
			Talk(Game, TEXT("TarinVale"));
			Dispatch(Game, { TEXT("Encounter.Bounty.TarinVale"), TEXT("Bounty.ClampsLocked") });
			Talk(Game, TEXT("TarinFate"), { End });
		}
	}
}

#endif

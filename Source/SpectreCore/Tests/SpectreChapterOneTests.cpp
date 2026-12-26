// Star Wars: The Spectre - plays Chapter 1 through its shipped data, without a level.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Narrative/SpectreNarrativeAssets.h"
#include "Narrative/SpectreNarrativeValidation.h"
#include "Story/SpectreGameplayTags.h"

namespace
{
	const FName NameAndPromise(TEXT("M1_1_NameAndPromise"));
	const FName DisillusionedJedi(TEXT("M1_2_DisillusionedJedi"));
	const FName WarBriefing(TEXT("M1_3_WarBriefing"));

	/** Plays a conversation to its end: the first of the preferred choices that is on offer, or else the first choice. */
	bool Talk(FSpectreTestGame& Game, FName DialogueId, const TArray<FName>& Preferred = {})
	{
		if (!Game.Dialogue->StartDialogue(DialogueId))
		{
			return false;
		}
		for (int32 Steps = 0; Game.Dialogue->IsActive() && Steps < 100; ++Steps)
		{
			const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
			if (Choices.IsEmpty())
			{
				Game.Dialogue->Advance();
				continue;
			}
			FName Pick = Choices[0]->ChoiceId;
			for (const FSpectreDialogueChoice* Choice : Choices)
			{
				if (Preferred.Contains(Choice->ChoiceId))
				{
					Pick = Choice->ChoiceId;
				}
			}
			Game.Dialogue->Choose(Pick, true);
		}
		return !Game.Dialogue->IsActive();
	}

	void SaveAndReload(FSpectreTestGame& Game)
	{
		Game.Saves->SaveToSlot(TEXT("Midway"));
		Game.Saves->StartNewGame(TEXT("Somebody else"), NAME_None);
		Game.Saves->LoadFromSlot(TEXT("Midway"), false);
	}
}

SPECTRE_TEST(FSpectreShippedDataTest, "ChapterOne.DataIsSound")
bool FSpectreShippedDataTest::RunTest(const FString&)
{
	FSpectreCastData Cast;
	TArray<FSpectreQuestData> Quests;
	TArray<FSpectreDialogueData> Dialogues;
	for (const USpectreCastAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreCastAsset>()) { Cast.Members.Append(Asset->Data.Members); }
	for (const USpectreQuestAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreQuestAsset>()) { Quests.Add(Asset->Data); }
	for (const USpectreDialogueAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreDialogueAsset>()) { Dialogues.Add(Asset->Data); }

	TestTrue("The cast is there", Cast.Members.Num() > 40);
	TestTrue("The Chapter 1 quests are there", Quests.Num() >= 3);
	TestTrue("The Chapter 1 conversations are there", Dialogues.Num() >= 12);

	TArray<FString> Problems = SpectreNarrativeValidation::ValidateReferences(Quests, Dialogues, Cast);
	for (const FSpectreQuestData& Quest : Quests) { Problems.Append(SpectreNarrativeValidation::ValidateQuest(Quest)); }
	for (const FSpectreDialogueData& Dialogue : Dialogues) { Problems.Append(SpectreNarrativeValidation::ValidateDialogue(Dialogue, &Cast)); }
	for (const FString& Problem : Problems)
	{
		AddError(Problem);
	}

	// The story rules name these characters directly.
	for (const FName Id : { SpectreCharacters::Tovan, SpectreCharacters::Nira, SpectreCharacters::Sella, SpectreCharacters::Kadr })
	{
		TestTrue(FString::Printf(TEXT("%s is a companion"), *Id.ToString()), Cast.IsCompanion(Id));
	}
	for (const FName Id : { SpectreCharacters::Senya, SpectreCharacters::Rhyne, SpectreCharacters::Malivar, SpectreCharacters::Vorga, SpectreCharacters::Veyr, SpectreCharacters::Sira, SpectreCharacters::Axiom, SpectreCharacters::Jinx })
	{
		TestTrue(FString::Printf(TEXT("%s is in the cast"), *Id.ToString()), Cast.Find(Id) != nullptr);
	}
	return true;
}

SPECTRE_TEST(FSpectreChapterOneTest, "ChapterOne.EveryBranchFinishes")
bool FSpectreChapterOneTest::RunTest(const FString&)
{
	struct FStance { FName Choice; FGameplayTag Flag; };
	const FStance Stances[] = {
		{ TEXT("CouncilMustLead"), FGameplayTag::RequestGameplayTag(TEXT("Story.Jorad_Heard_CouncilMustLead")) },
		{ TEXT("TooPolitical"), FGameplayTag::RequestGameplayTag(TEXT("Story.Jorad_Heard_JediTooPolitical")) },
		{ TEXT("AskAlternative"), FGameplayTag::RequestGameplayTag(TEXT("Story.Jorad_Heard_AskedForAlternative")) }
	};
	const FStance Droids[] = {
		{ TEXT("Help"), FGameplayTag::RequestGameplayTag(TEXT("Story.Droid_HelpedPadawan")) },
		{ TEXT("Lesson"), FGameplayTag::RequestGameplayTag(TEXT("Story.Droid_KeptToLesson")) },
		{ TEXT("Report"), FGameplayTag::RequestGameplayTag(TEXT("Story.Droid_ReportedViolation")) }
	};
	const FGameplayTag ChapterDone = FGameplayTag::RequestGameplayTag(TEXT("Story.Chapter1_Completed"));

	FSpectreTestGame Game;
	for (const bool bHearJorad : { true, false })
	{
		for (const FStance& Stance : Stances)
		{
			for (const FStance& Droid : Droids)
			{
				const FString Branch = FString::Printf(TEXT("[%s, %s, %s] "), bHearJorad ? TEXT("Jorad") : TEXT("Padawan"), *Stance.Choice.ToString(), *Droid.Choice.ToString());

				Game.Saves->StartNewGame(TEXT("Tester"), NameAndPromise);
				TestEqual(Branch + TEXT("opens with Talia"), Game.Stage(NameAndPromise), FName(TEXT("MeetTalia")));

				TestTrue(Branch + TEXT("Talia"), Talk(Game, TEXT("TaliaWelcome"), { bHearJorad ? FName(TEXT("HearHim")) : FName(TEXT("LeaveHim")) }));
				TestEqual(Branch + TEXT("Jorad is where Talia said"), Game.State().HasFlag(SpectreTags::Jorad_In_Temple), bHearJorad);

				Game.Quests->DispatchEvent(TEXT("Temple.Course.Walk"));
				Game.Quests->DispatchEvent(TEXT("Temple.Course.Jump"));
				SaveAndReload(Game);
				Game.Quests->DispatchEvent(TEXT("Temple.Course.Crouch"));
				Game.Quests->DispatchEvent(TEXT("Temple.Course.Sprint"));
				TestTrue(Branch + TEXT("the course ends the first mission"), Game.Quests->GetStatus(NameAndPromise) == ESpectreQuestStatus::Completed);
				TestEqual(Branch + TEXT("the second begins"), Game.Stage(DisillusionedJedi), FName(TEXT("Question")));

				TestTrue(Branch + TEXT("the question"), Talk(Game, bHearJorad ? TEXT("JoradAtrium") : TEXT("DoubtingPadawan"), { Stance.Choice }));
				TestTrue(Branch + TEXT("the stance is remembered"), Game.State().HasFlag(Stance.Flag));
				TestEqual(Branch + TEXT("the droid is next"), Game.Stage(DisillusionedJedi), FName(TEXT("Droid")));
				SaveAndReload(Game);

				TestTrue(Branch + TEXT("the droid"), Talk(Game, TEXT("DamagedDroid"), { Droid.Choice }));
				TestTrue(Branch + TEXT("what the player did is remembered"), Game.State().HasFlag(Droid.Flag));
				TestEqual(Branch + TEXT("the briefing is next"), Game.Stage(WarBriefing), FName(TEXT("Assemble")));

				TestTrue(Branch + TEXT("the briefing"), Talk(Game, TEXT("BriefingArrival")));
				TestTrue(Branch + TEXT("the plans"), Talk(Game, TEXT("ResolutePlans")));
				TestTrue(Branch + TEXT("the player knows the plans"), Game.State().HasFlag(SpectreTags::Knows_Resolute_Plans));
				SaveAndReload(Game);
				TestTrue(Branch + TEXT("the debrief"), Talk(Game, TEXT("BriefingEnd")));

				TestTrue(Branch + TEXT("the chapter is finished"), Game.Quests->GetStatus(WarBriefing) == ESpectreQuestStatus::Completed && Game.State().HasFlag(ChapterDone));
				TestEqual(Branch + TEXT("nothing is left open"), Game.Quests->GetActiveQuests().Num(), 0);

				// GDD: no answer to Jorad's question may lock the New Order later.
				FSpectreStoryState Later = Game.State();
				Later.Factions.FindOrAdd(ESpectreFaction::NewOrder).bInitiated = true;
				Later.NewOrder.BaseWorld = ESpectreBaseWorld::Ryloth;
				TestTrue(Branch + TEXT("the New Order stays open"), FSpectreStoryRules::CanCommit(Later, ESpectrePath::NewOrder).bAllowed);
			}
		}
	}
	return true;
}

SPECTRE_TEST(FSpectreChapterOneOptionalTest, "ChapterOne.OptionalVisits")
bool FSpectreChapterOneOptionalTest::RunTest(const FString&)
{
	FSpectreTestGame Game;
	Game.Saves->StartNewGame(TEXT("Tester"), WarBriefing);
	for (const FName Visit : { FName(TEXT("HealersWing")), FName(TEXT("ArchiveVisit")), FName(TEXT("CommandDebate")), FName(TEXT("SupplyManifest")) })
	{
		TestTrue(Visit.ToString(), Talk(Game, Visit));
	}
	TestEqual("Optional visits do not skip the briefing", Game.Stage(WarBriefing), FName(TEXT("Assemble")));
	TestEqual("All four are remembered", Game.Quests->GetLog().Find(WarBriefing)->CompletedObjectives.Num(), 4);

	Talk(Game, TEXT("BriefingArrival"));
	Talk(Game, TEXT("ResolutePlans"));
	Game.Dialogue->StartDialogue(TEXT("BriefingEnd"));
	TestTrue("Reading the manifest gives the player something to say", Game.Dialogue->Choose(TEXT("Shipment")) == ESpectreChoiceResult::Taken);
	return true;
}

#endif

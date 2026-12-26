// Star Wars: The Spectre - quests, dialogue and saves working together.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Narrative/SpectreNarrativeValidation.h"
#include "Story/SpectreGameplayTags.h"

namespace
{
	FSpectreQuestStage MakeStage(FName StageId, FName ObjectiveId, FName EventId, int32 Count = 1)
	{
		FSpectreQuestStage Stage;
		Stage.StageId = StageId;
		FSpectreQuestObjective& Objective = Stage.Objectives.AddDefaulted_GetRef();
		Objective.ObjectiveId = ObjectiveId;
		Objective.EventId = EventId;
		Objective.RequiredCount = Count;
		return Stage;
	}

	FSpectreAction MakeAction(ESpectreActionType Type, int32 Value = 1, FName Id = NAME_None)
	{
		FSpectreAction Action;
		Action.Type = Type;
		Action.Value = Value;
		Action.Id = Id;
		return Action;
	}

	FSpectreCondition HasFlag(const FGameplayTag& Flag)
	{
		FSpectreCondition Condition;
		Condition.Flag = Flag;
		return Condition;
	}

	FSpectreDialogueNode MakeNode(FName NodeId, FName NextNodeId = NAME_None)
	{
		FSpectreDialogueNode Node;
		Node.NodeId = NodeId;
		Node.SpeakerId = TEXT("Narrator");
		Node.Line = FText::FromString(TEXT("Hello {PlayerName}."));
		Node.NextNodeId = NextNodeId;
		return Node;
	}
}

SPECTRE_TEST(FSpectreQuestFlowTest, "Systems.QuestStartsUpdatesCompletes")
bool FSpectreQuestFlowTest::RunTest(const FString&)
{
	FSpectreQuestData Quest;
	Quest.QuestId = TEXT("Test");
	Quest.Stages = { MakeStage(TEXT("Fight"), TEXT("Defeat"), TEXT("Enemy.Defeated"), 3), MakeStage(TEXT("Return"), TEXT("Report"), TEXT("Dialogue.Report")), MakeStage(TEXT("Skipped"), TEXT("Never"), TEXT("Never")) };
	FSpectreQuestObjective& Optional = Quest.Stages[0].Objectives.AddDefaulted_GetRef();
	Optional.ObjectiveId = TEXT("Loot");
	Optional.EventId = TEXT("Chest.Opened");
	Optional.bOptional = true;
	Quest.Stages[1].Branches.AddDefaulted_GetRef().OutcomeId = TEXT("Peaceful");
	Quest.Stages[1].Branches[0].Conditions.Add(HasFlag(SpectreTags::Spectre_Located));
	Quest.Rewards.Add(MakeAction(ESpectreActionType::GrantCredits, 50));

	FSpectreTestGame Game;
	Game.Quests->RegisterQuest(Quest);
	Game.Story->ResetForNewGame(TEXT("Tester"));

	Game.Quests->DispatchEvent(TEXT("Enemy.Defeated"));
	TestTrue("The quest starts", Game.Quests->StartQuest(Quest.QuestId));
	TestFalse("It starts only once", Game.Quests->CanStartQuest(Quest.QuestId));

	bool bListShowsLoot = false;
	const FDelegateHandle Listener = Game.Quests->OnQuestUpdated.AddLambda([&](FName) { bListShowsLoot = Game.Quests->IsObjectiveComplete(Quest.QuestId, Optional); });
	Game.Quests->DispatchEvent(TEXT("Chest.Opened"));
	TestTrue("Whoever lists objectives hears about it once an optional one is done", bListShowsLoot);
	Game.Quests->OnQuestUpdated.Remove(Listener);

	Game.Quests->DispatchEvent(TEXT("Enemy.Defeated"), 2);
	TestEqual("Two of three is not enough", Game.Stage(Quest.QuestId), FName(TEXT("Fight")));
	Game.Quests->DispatchEvent(TEXT("Enemy.Defeated"));
	TestEqual("The quest moves on without the optional objective", Game.Stage(Quest.QuestId), FName(TEXT("Return")));

	Game.Story->SetFlag(SpectreTags::Spectre_Located);
	Game.Quests->DispatchEvent(TEXT("Dialogue.Report"));
	TestTrue("The branch completes the quest", Game.Quests->GetStatus(Quest.QuestId) == ESpectreQuestStatus::Completed);
	TestEqual("The outcome is recorded", Game.Quests->GetLog().Find(Quest.QuestId)->OutcomeId, FName(TEXT("Peaceful")));
	TestEqual("The reward is paid once", Game.State().Credits, 50);
	return true;
}

SPECTRE_TEST(FSpectreQuestEdgeTest, "Systems.QuestCannotGetStuck")
bool FSpectreQuestEdgeTest::RunTest(const FString&)
{
	FSpectreTestGame Game;

	// The player did the work before the quest asked for it.
	FSpectreQuestData Early;
	Early.QuestId = TEXT("Early");
	Early.Stages = { MakeStage(TEXT("Find"), TEXT("Find"), TEXT("Never")) };
	Early.Stages[0].Objectives[0].SatisfiedWhen.Add(HasFlag(SpectreTags::Spectre_Located));
	Game.Quests->RegisterQuest(Early);
	Game.Story->SetFlag(SpectreTags::Spectre_Located);
	Game.Quests->StartQuest(Early.QuestId);
	TestTrue("Work done early counts", Game.Quests->GetStatus(Early.QuestId) == ESpectreQuestStatus::Completed);

	// Committing to a path fails quests that belong to another.
	FSpectreQuestData JediOnly;
	JediOnly.QuestId = TEXT("JediOnly");
	JediOnly.Stages = { MakeStage(TEXT("A"), TEXT("A"), TEXT("Never")) };
	JediOnly.CompatiblePaths = { ESpectrePath::Jedi };
	Game.Quests->RegisterQuest(JediOnly);
	Game.Quests->StartQuest(JediOnly.QuestId);
	Game.Story->Initiate(ESpectreFaction::Sith);
	Game.Story->CommitPath(ESpectrePath::Sith);
	TestTrue("The Sith commitment closes a Jedi quest", Game.Quests->GetStatus(JediOnly.QuestId) == ESpectreQuestStatus::Failed);

	// Broken data must not hang the game.
	FSpectreQuestData Loop;
	Loop.QuestId = TEXT("Loop");
	Loop.Stages = { MakeStage(TEXT("A"), TEXT("A"), TEXT("Go")) };
	Loop.Stages[0].Branches.AddDefaulted_GetRef().NextStageId = TEXT("A");
	Game.Quests->RegisterQuest(Loop);
	Game.Quests->StartQuest(Loop.QuestId);
	AddExpectedErrorPlain(TEXT("did not settle"));
	Game.Quests->DispatchEvent(TEXT("Go"));
	return true;
}

SPECTRE_TEST(FSpectreDialogueFlowTest, "Systems.BranchingDialogue")
bool FSpectreDialogueFlowTest::RunTest(const FString&)
{
	FSpectreDialogueData Talk;
	Talk.DialogueId = TEXT("Talk");
	Talk.StartNodeId = TEXT("Start");
	Talk.Nodes = { MakeNode(TEXT("Start"), TEXT("Ask")), MakeNode(TEXT("Ask")), MakeNode(TEXT("Agreed")), MakeNode(TEXT("Caught")) };

	FSpectreDialogueChoice& Agree = Talk.Nodes[1].Choices.AddDefaulted_GetRef();
	Agree.ChoiceId = TEXT("Agree");
	Agree.bIrreversible = true;
	Agree.NextNodeId = TEXT("Agreed");
	Agree.Actions.Add(MakeAction(ESpectreActionType::SetFlag));
	Agree.Actions[0].Flag = SpectreTags::Spectre_Located;

	FSpectreDialogueChoice& Hidden = Talk.Nodes[1].Choices.AddDefaulted_GetRef();
	Hidden.ChoiceId = TEXT("Hidden");
	Hidden.Conditions.Add(HasFlag(SpectreTags::Spectre_Located));

	FSpectreDialogueChoice& Lie = Talk.Nodes[1].Choices.AddDefaulted_GetRef();
	Lie.ChoiceId = TEXT("Lie");
	Lie.TopicId = TEXT("Cargo");
	Lie.Statement = ESpectreStatementKind::Lie;
	Lie.ExposedWhen.Add(HasFlag(SpectreTags::Knows_Resolute_Plans));
	Lie.ExposedNodeId = TEXT("Caught");

	FSpectreTestGame Game;
	Game.Dialogue->RegisterDialogue(Talk);
	Game.Story->ResetForNewGame(TEXT("Tester"));

	TestTrue("The conversation starts", Game.Dialogue->StartDialogue(Talk.DialogueId));
	TestEqual("The player is addressed by name", Game.Dialogue->GetCurrentLine().ToString(), FString(TEXT("Hello Tester.")));
	Game.Dialogue->Advance();
	TestEqual("A choice whose conditions fail is hidden", Game.Dialogue->GetAvailableChoices().Num(), 2);
	TestFalse("A choice cannot be skipped", Game.Dialogue->Advance());
	TestTrue("A hidden choice cannot be taken", Game.Dialogue->Choose(TEXT("Hidden")) == ESpectreChoiceResult::Unavailable);
	TestTrue("An irreversible choice asks first", Game.Dialogue->Choose(TEXT("Agree")) == ESpectreChoiceResult::NeedsConfirmation);
	TestFalse("Asking changes nothing", Game.State().HasFlag(SpectreTags::Spectre_Located));
	TestTrue("Confirming takes it", Game.Dialogue->Choose(TEXT("Agree"), true) == ESpectreChoiceResult::Taken);
	TestTrue("Its consequence is recorded", Game.State().HasFlag(SpectreTags::Spectre_Located));
	Game.Dialogue->Advance();
	TestFalse("The conversation ends", Game.Dialogue->IsActive());

	Game.Dialogue->StartDialogue(Talk.DialogueId);
	Game.Dialogue->Advance();
	Game.Dialogue->Choose(TEXT("Lie"));
	TestTrue("An uncaught lie is remembered", Game.State().GetStatement(TEXT("Cargo")) == ESpectreStatementKind::Lie);
	Game.Dialogue->Abort();

	Game.Story->SetFlag(SpectreTags::Knows_Resolute_Plans);
	Game.Dialogue->StartDialogue(Talk.DialogueId);
	Game.Dialogue->Advance();
	Game.Dialogue->Choose(TEXT("Lie"));
	TestEqual("A side-quest lie can be caught", Game.Node(), FName(TEXT("Caught")));

	Talk.bMainStory = true;
	TestTrue("Validation refuses catchable lies in the main story", SpectreNarrativeValidation::ValidateDialogue(Talk).Num() > 0);
	return true;
}

SPECTRE_TEST(FSpectreSaveTest, "Systems.StorySurvivesSaveAndLoad")
bool FSpectreSaveTest::RunTest(const FString&)
{
	FSpectreQuestData Quest;
	Quest.QuestId = TEXT("Test");
	Quest.Stages = { MakeStage(TEXT("A"), TEXT("A"), TEXT("Go"), 2), MakeStage(TEXT("B"), TEXT("B"), TEXT("Go")) };

	FSpectreTestGame Game;
	Game.Quests->RegisterQuest(Quest);
	Game.Saves->StartNewGame(TEXT("Tester"), Quest.QuestId);
	Game.Story->SetFlag(SpectreTags::Knows_Resolute_Plans);
	Game.Story->Escape(ESpectreEscapeMethod::RepublicSoldiers);
	Game.Story->ChangeReputation(ESpectreFaction::Jedi, 7);
	Game.Story->AddItem(TEXT("Spice"), 3);
	Game.Story->RecordDecision(FText::FromString(TEXT("Saved the soldiers.")));
	Game.Story->KillCharacter(TEXT("Talia"), TEXT("Meridian"));
	Game.Quests->DispatchEvent(TEXT("Go"));
	TestTrue("The game saves", Game.Saves->SaveToSlot(TEXT("Slot1")));

	Game.Saves->StartNewGame(TEXT("Somebody else"), NAME_None);
	TestFalse("A new game forgets the old story", Game.State().HasFlag(SpectreTags::Knows_Resolute_Plans));
	TestTrue("And its quests", Game.Quests->GetStatus(Quest.QuestId) == ESpectreQuestStatus::Inactive);

	TestTrue("The game loads", Game.Saves->LoadFromSlot(TEXT("Slot1"), false));
	TestEqual("Name", Game.State().PlayerName, FString(TEXT("Tester")));
	TestTrue("Story flag", Game.State().HasFlag(SpectreTags::Knows_Resolute_Plans));
	TestTrue("Escape method", Game.State().EscapeMethod == ESpectreEscapeMethod::RepublicSoldiers);
	TestEqual("Reputation", Game.State().GetFaction(ESpectreFaction::Jedi).Reputation, 7);
	TestEqual("Items", Game.State().Items.FindRef(TEXT("Spice")), 3);
	TestEqual("Decisions", Game.State().Decisions.Num(), 1);
	TestFalse("Deaths", Game.State().IsAlive(TEXT("Talia")));
	Game.Quests->DispatchEvent(TEXT("Go"));
	TestEqual("Objective progress", Game.Stage(Quest.QuestId), FName(TEXT("B")));

	AddExpectedErrorPlain(TEXT("Save slot Missing is missing"));
	TestFalse("A missing slot is refused", Game.Saves->LoadFromSlot(TEXT("Missing"), false));
	TestEqual("And leaves the running game alone", Game.State().PlayerName, FString(TEXT("Tester")));
	return true;
}

SPECTRE_TEST(FSpectreAutosaveTest, "Systems.AutosaveNeverRepeatsConsequences")
bool FSpectreAutosaveTest::RunTest(const FString&)
{
	// The autosave is asked for between two payments: saved there and then, loading it would make the first one again.
	FSpectreQuestData Quest;
	Quest.QuestId = TEXT("Test");
	Quest.Stages = { MakeStage(TEXT("A"), TEXT("A"), TEXT("Go")) };
	Quest.Stages[0].OnComplete = { MakeAction(ESpectreActionType::GrantCredits, 50), MakeAction(ESpectreActionType::Autosave), MakeAction(ESpectreActionType::GrantCredits, 50) };
	Quest.Rewards = { MakeAction(ESpectreActionType::GrantCredits, 100) };

	FSpectreTestGame Game;
	Game.Quests->RegisterQuest(Quest);
	Game.Saves->StartNewGame(TEXT("Tester"), Quest.QuestId);
	Game.Quests->DispatchEvent(TEXT("Go"));
	TestEqual("The quest pays once", Game.State().Credits, 200);

	const TArray<FSpectreSaveMetadata> Saves = Game.Saves->ListSaves();
	if (!TestEqual("One autosave was made", Saves.Num(), 1))
	{
		return false;
	}
	Game.Saves->LoadFromSlot(Saves[0].SlotName, false);
	TestEqual("Loading it does not pay again", Game.State().Credits, 200);
	TestTrue("The quest is finished in the save", Game.Quests->GetStatus(Quest.QuestId) == ESpectreQuestStatus::Completed);

	for (int32 Index = 0; Index < 10; ++Index)
	{
		Game.Saves->RequestAutosave();
	}
	TestEqual("Autosaves rotate", Game.Saves->ListSaves().Num(), USpectreSaveSubsystem::AutosaveSlots);

	Game.Saves->StartNewGame(FString(), NAME_None);
	for (const FSpectreSaveMetadata& Save : Game.Saves->ListSaves())
	{
		Game.Saves->DeleteSlot(Save.SlotName);
	}
	Game.Saves->RequestAutosave();
	TestEqual("Nothing is saved before a playthrough begins", Game.Saves->ListSaves().Num(), 0);
	return true;
}

#endif

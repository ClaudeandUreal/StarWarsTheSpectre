// Star Wars: The Spectre - plays the opening, the Meridian, the prison and the Council through their shipped data, without levels.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStoryRules.h"

namespace
{
	const FName GhostShip(TEXT("M0_1_GhostShip"));
	const FName SupplyRun(TEXT("M2_1_SupplyRun"));
	const FName NoSignal(TEXT("M2_2_NoSignal"));
	const FName Rescued(TEXT("M3_1_RescuedByScavengers"));
	const FName Questioned(TEXT("M3_2_Interrogation"));
	const FName PrisonBreak(TEXT("M3_3_PrisonBreak"));
	const FName Council(TEXT("M4_1_CouncilsQuestions"));

	FGameplayTag Flag(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Story.")) + Name)); }

	/** The answers that lead to the release. Any other set returns the player to the cell. */
	const TArray<FName> TruthfulAnswers = { TEXT("Truth"), TEXT("TellAll") };

	void Send(FSpectreTestGame& Game, std::initializer_list<const TCHAR*> Events)
	{
		for (const TCHAR* Event : Events) { Game.Quests->DispatchEvent(Event); }
	}

	/** Starts in the prison, knowing the plans as every player does, and answers Vorun. */
	void ReachCells(FSpectreTestGame& Game, const TArray<FName>& Answers)
	{
		Game.Saves->StartNewGame(TEXT("Tester"), NAME_None);
		Game.Story->SetFlag(SpectreTags::Knows_Resolute_Plans);
		Game.Quests->StartQuest(Questioned);
		Talk(Game, TEXT("CellGuard"));
		Talk(Game, TEXT("Interrogation"), Answers);
	}

	struct FRoute
	{
		ESpectreEscapeMethod Method;
		FName DialogueId;
		FName FirstStage;
		TArray<FName> Answers;
		TFunction<void(FSpectreTestGame&)> Play;
		FName Companion;
	};

	TArray<FRoute> GetRoutes()
	{
		return {
			{ ESpectreEscapeMethod::Cooperation, TEXT("EscortOffer"), TEXT("Coop_Hangar"), TruthfulAnswers, [](FSpectreTestGame& Game)
			{
				Talk(Game, TEXT("EscortHangar"), { TEXT("Steal") });
				Send(Game, { TEXT("Keizar.BeaconRemoved"), TEXT("Keizar.Coop.Boarded") });
			}, NAME_None },
			{ ESpectreEscapeMethod::Solo, TEXT("ServiceVent"), TEXT("Solo_Cameras"), { TEXT("Lie") }, [](FSpectreTestGame& Game)
			{
				Send(Game, { TEXT("Keizar.CamerasDisabled"), TEXT("Keizar.CredentialsStolen"), TEXT("Keizar.Solo.Boarded") });
			}, NAME_None },
			{ ESpectreEscapeMethod::JediPrisoner, TEXT("TovanGrille"), TEXT("Jedi_Guards"), { TEXT("Lie") }, [](FSpectreTestGame& Game)
			{
				Game.Quests->DispatchEvent(TEXT("Encounter.Keizar.CellBlock"), 3);
				Game.Quests->DispatchEvent(TEXT("Encounter.Keizar.ServiceDeck"), 3);
				Send(Game, { TEXT("Keizar.Jedi.Boarded") });
			}, SpectreCharacters::Tovan },
			{ ESpectreEscapeMethod::CriminalPrisoner, TEXT("SellaGrille"), TEXT("Criminal_Controls"), { TEXT("Withhold") }, [](FSpectreTestGame& Game)
			{
				Talk(Game, TEXT("CellControls"));
				Send(Game, { TEXT("Keizar.LowerDeckCrossed") });
				Talk(Game, TEXT("SmugglingHatch"));
				Send(Game, { TEXT("Keizar.Criminal.Boarded") });
			}, SpectreCharacters::Sella },
			{ ESpectreEscapeMethod::RepublicSoldiers, TEXT("SoldiersSlot"), TEXT("Republic_Keys"), { TEXT("Other") }, [](FSpectreTestGame& Game)
			{
				Send(Game, { TEXT("Encounter.Keizar.Keys"), TEXT("Keizar.SoldiersFreed") });
				Game.Quests->DispatchEvent(TEXT("Encounter.Keizar.CargoRoute"), 6);
				Send(Game, { TEXT("Keizar.Republic.Boarded") });
			}, NAME_None }
		};
	}
}

SPECTRE_TEST(FSpectreOpeningTest, "Prologue.OpeningKeepsTheScript")
bool FSpectreOpeningTest::RunTest(const FString&)
{
	FSpectreTestGame Game;
	const FSpectreDialogueData* Script = Game.Dialogue->FindDefinition(TEXT("GhostShip"));
	if (!TestNotNull("The opening has a script", Script))
	{
		return false;
	}

	// GDD: both lines word for word, one directly after the other.
	const int32 Answer = Script->Nodes.IndexOfByPredicate([](const FSpectreDialogueNode& Node) { return Node.Line.ToString().Equals(TEXT("I beg to differ"), ESearchCase::CaseSensitive); });
	if (TestTrue("AXIOM-0's line is exact", Answer > 0))
	{
		TestEqual("AXIOM-0 says it", Script->Nodes[Answer].SpeakerId, SpectreCharacters::Axiom);
		TestTrue("It answers the Sith warrior's line, which is exact", Script->Nodes[Answer - 1].Line.ToString().Equals(TEXT("You are no match for the dark side"), ESearchCase::CaseSensitive));
		TestEqual("A Sith warrior says it", Script->Nodes[Answer - 1].SpeakerId, FName(TEXT("SithWarrior")));
	}
	for (const FSpectreDialogueNode& Node : Script->Nodes)
	{
		TestTrue("JINX-7 neither speaks nor is spoken of", Node.SpeakerId != SpectreCharacters::Jinx && !Node.Line.ToString().Contains(TEXT("JINX")));
	}

	Game.Saves->StartNewGame(TEXT("Tester"), GhostShip);
	TestEqual("A new game opens on the Sith ship", Game.Saves->GetDestination(), FName(TEXT("/Game/Levels/Prologue/L_Harrower")));
	Send(Game, { TEXT("Cinematic.GhostShip") });
	TestEqual("The Temple tutorial follows", Game.Stage(TEXT("M1_1_NameAndPromise")), FName(TEXT("MeetTalia")));
	TestEqual("The story moves to the Temple", Game.Saves->GetDestination(), FName(TEXT("/Game/Levels/Coruscant/L_JediTemple")));
	return true;
}

SPECTRE_TEST(FSpectreMeridianTest, "Prologue.MeridianIsLost")
bool FSpectreMeridianTest::RunTest(const FString&)
{
	FSpectreTestGame Game;
	for (const bool bRepaired : { false, true })
	{
		const FString Branch = bRepaired ? TEXT("[coupler repaired] ") : TEXT("[coupler left] ");
		Game.Saves->StartNewGame(TEXT("Tester"), SupplyRun);
		TestEqual(Branch + TEXT("the Meridian is the place"), Game.Saves->GetDestination(), FName(TEXT("/Game/Levels/Meridian/L_Meridian")));
		if (bRepaired)
		{
			TestTrue(Branch + TEXT("Torra"), Talk(Game, TEXT("TorraCoupler")));
			TestTrue(Branch + TEXT("the coupler"), Talk(Game, TEXT("PowerCoupler"), { TEXT("Bleed"), TEXT("SeatNow"), TEXT("MainLast") }));
			Game.Dialogue->StartDialogue(TEXT("TorraCoupler"));
			TestEqual(Branch + TEXT("Torra notices"), Game.Node(), FName(TEXT("Thanks")));
			Game.Dialogue->Advance();
		}
		TestEqual(Branch + TEXT("the coupler is optional"), Game.State().HasFlag(Flag(TEXT("Meridian_CouplerRepaired"))), bRepaired);
		for (const FName Visit : { FName(TEXT("MeridianSoldiers")), FName(TEXT("ResoluteCargo")) })
		{
			TestTrue(Branch + Visit.ToString(), Talk(Game, Visit));
		}
		TestEqual(Branch + TEXT("visits do not start the attack"), Game.Stage(SupplyRun), FName(TEXT("Aboard")));
		SaveAndReload(Game);

		TestTrue(Branch + TEXT("waiting with Talia starts it"), Talk(Game, TEXT("TaliaFuture"), { TEXT("Stay") }));
		TestTrue(Branch + TEXT("the power goes"), Game.State().HasFlag(Flag(TEXT("Meridian_Attacked"))));
		TestTrue(Branch + TEXT("Talia"), Talk(Game, TEXT("TaliaBlackout")));
		Game.Quests->DispatchEvent(TEXT("Encounter.Meridian.Boarding"), 2);
		TestEqual(Branch + TEXT("two droids are not all of them"), Game.Stage(NoSignal), FName(TEXT("Boarders")));
		SaveAndReload(Game);
		Send(Game, { TEXT("Encounter.Meridian.Boarding") });
		TestEqual(Branch + TEXT("repairing the coupler opens the bulkhead"), Game.Stage(NoSignal), FName(bRepaired ? TEXT("Junction") : TEXT("Bulkhead")));
		Send(Game, { TEXT("Meridian.BulkheadReleased"), TEXT("Meridian.Junction") });
		TestTrue(Branch + TEXT("the route collapses"), Game.State().HasFlag(Flag(TEXT("Meridian_RouteCollapsed"))));
		Game.Quests->DispatchEvent(TEXT("Encounter.Meridian.PodDeck"), 2);
		TestTrue(Branch + TEXT("the farewell"), Talk(Game, TEXT("TaliaFarewell")));
		Send(Game, { TEXT("Meridian.EnteredPod") });
		TestTrue(Branch + TEXT("Talia lives until the player has seen it"), Game.State().IsAlive(SpectreCharacters::Talia));
		SaveAndReload(Game);
		Send(Game, { TEXT("Cinematic.TaliaDeath") });
		TestFalse(Branch + TEXT("Talia is dead"), Game.State().IsAlive(SpectreCharacters::Talia));
		TestEqual(Branch + TEXT("salvagers find the pod"), Game.Stage(Rescued), FName(TEXT("Found")));

		TestTrue(Branch + TEXT("the captain"), Talk(Game, TEXT("ScavengerWelcome")));
		TestTrue(Branch + TEXT("the crate"), Talk(Game, TEXT("ScavengerSigil")));
		TestTrue(Branch + TEXT("the medic"), Talk(Game, TEXT("ScavengerMedic"), { TEXT("Sigil") }));
		TestEqual(Branch + TEXT("the player wakes up in a cell"), Game.Stage(Questioned), FName(TEXT("Cell")));
		TestEqual(Branch + TEXT("aboard the Keizar-Volvec"), Game.Saves->GetDestination(), FName(TEXT("/Game/Levels/Keizar/L_KeizarVolvec")));
	}
	return true;
}

SPECTRE_TEST(FSpectreInterrogationStoryTest, "Prologue.OnlyTheTruthBuysRelease")
bool FSpectreInterrogationStoryTest::RunTest(const FString&)
{
	FSpectreTestGame Game;

	ReachCells(Game, TruthfulAnswers);
	TestTrue("The Sith have the plans", Game.State().HasFlag(SpectreTags::Gave_Resolute_Plans_To_Sith));
	TestFalse("Release is open", Game.State().HasFlag(SpectreTags::Interrogation_Release_Closed));
	TestEqual("The mission says so", Game.Quests->GetLog().Find(Questioned)->OutcomeId, FName(TEXT("Released")));
	TestTrue("The escort offer is accepted", Talk(Game, TEXT("EscortOffer"), { TEXT("Commit") }));
	TestEqual("The way out is the hangar", Game.Stage(PrisonBreak), FName(TEXT("Coop_Hangar")));

	// Every other answer ends in the same words, so nothing tells the player that a lie was noticed.
	const TArray<FName> Others[] = { { TEXT("Lie") }, { TEXT("Withhold") }, { TEXT("Other") }, { TEXT("Truth"), TEXT("FalseDetails") }, { TEXT("Truth"), TEXT("Stop") } };
	for (const TArray<FName>& Answers : Others)
	{
		const FString Case = TEXT("[") + Answers.Last().ToString() + TEXT("] ");
		ReachCells(Game, Answers);
		TestFalse(Case + TEXT("the Sith do not have the plans"), Game.State().HasFlag(SpectreTags::Gave_Resolute_Plans_To_Sith));
		TestTrue(Case + TEXT("release is closed for good"), Game.State().HasFlag(SpectreTags::Interrogation_Release_Closed));
		TestEqual(Case + TEXT("back to the cell"), Game.Quests->GetLog().Find(Questioned)->OutcomeId, FName(TEXT("ReturnedToCell")));
		TestEqual(Case + TEXT("the other routes are still there"), Game.Stage(PrisonBreak), FName(TEXT("Cells")));
		SaveAndReload(Game);
		TestFalse(Case + TEXT("trying again does not help"), Game.Story->ResolveInterrogation(true));
		TestFalse(Case + TEXT("nor does walking out"), FSpectreStoryRules::CanEscape(Game.State(), ESpectreEscapeMethod::Cooperation).bAllowed);
	}
	const FSpectreDialogueData* Script = Game.Dialogue->FindDefinition(TEXT("Interrogation"));
	for (const FSpectreDialogueNode& Node : Script->Nodes)
	{
		for (const FSpectreDialogueChoice& Choice : Node.Choices)
		{
			TestFalse("Nothing interrupts the interrogation", Choice.bIrreversible);
			if (Choice.Statement == ESpectreStatementKind::Lie || Choice.Statement == ESpectreStatementKind::Withheld)
			{
				TestEqual("Lies and silence get the same reply", Choice.NextNodeId, FName(TEXT("Neutral")));
			}
		}
	}
	return true;
}

SPECTRE_TEST(FSpectreEscapeStoryTest, "Prologue.FiveWaysOut")
bool FSpectreEscapeStoryTest::RunTest(const FString&)
{
	FSpectreTestGame Game;
	const TArray<FRoute> Routes = GetRoutes();
	for (const FRoute& Route : Routes)
	{
		const FString Case = TEXT("[") + StaticEnum<ESpectreEscapeMethod>()->GetNameStringByValue(static_cast<int64>(Route.Method)) + TEXT("] ");
		ReachCells(Game, Route.Answers);
		TestEqual(Case + TEXT("starts in the cells"), Game.Stage(PrisonBreak), FName(TEXT("Cells")));

		TestTrue(Case + TEXT("commitment"), Talk(Game, Route.DialogueId, { TEXT("Commit") }));
		TestEqual(Case + TEXT("the route begins"), Game.Stage(PrisonBreak), Route.FirstStage);
		SaveAndReload(Game);
		TestEqual(Case + TEXT("a save keeps the route"), Game.Stage(PrisonBreak), Route.FirstStage);

		// GDD: nobody can start one route and finish another.
		for (const FRoute& Other : Routes)
		{
			if (Other.Method != Route.Method)
			{
				Talk(Game, Other.DialogueId, { TEXT("Commit"), TEXT("Leave"), TEXT("NotYet") });
			}
		}
		TestEqual(Case + TEXT("asking the others changes nothing"), Game.Stage(PrisonBreak), Route.FirstStage);
		TestTrue(Case + TEXT("nobody joins before the escape"), Game.State().EscapeMethod == ESpectreEscapeMethod::None && !Game.State().HasEverRecruited());

		Route.Play(Game);
		TestTrue(Case + TEXT("the escape is recorded"), Game.State().EscapeMethod == Route.Method);
		TestEqual(Case + TEXT("the mission is complete"), Game.Quests->GetLog().Find(PrisonBreak)->OutcomeId, FName(StaticEnum<ESpectreEscapeMethod>()->GetNameStringByValue(static_cast<int64>(Route.Method))));
		for (const FName Companion : { SpectreCharacters::Tovan, SpectreCharacters::Sella })
		{
			TestEqual(Case + Companion.ToString() + TEXT(" joins only on their own route"), Game.State().HasCompanion(Companion), Companion == Route.Companion);
		}
		TestEqual(Case + TEXT("only a solo escape opens the bounty route"), FSpectreStoryRules::CanTakeBountyContracts(Game.State()).bAllowed, Route.Method == ESpectreEscapeMethod::Solo);
		TestEqual(Case + TEXT("only the soldiers bring Rusk's thanks"), FSpectreStoryRules::DoesRuskRecognisePlayer(Game.State()), Route.Method == ESpectreEscapeMethod::RepublicSoldiers);
		TestEqual(Case + TEXT("the Council is next"), Game.Stage(Council), FName(TEXT("Report")));
		TestEqual(Case + TEXT("on Coruscant"), Game.Saves->GetDestination(), FName(TEXT("/Game/Levels/Coruscant/L_CouncilChamber")));
	}

	// The released player can still turn the offer down and help someone instead.
	ReachCells(Game, TruthfulAnswers);
	Talk(Game, TEXT("EscortOffer"), { TEXT("Wait") });
	TestTrue("Release does not close the other routes", Talk(Game, TEXT("TovanGrille"), { TEXT("Commit") }) && Game.Stage(PrisonBreak) == FName(TEXT("Jedi_Guards")));

	// The three ways to handle the escort.
	struct FEscort { FName Choice; const TCHAR* Flag; FName Stage; };
	for (const FEscort& Escort : { FEscort{ TEXT("Steal"), TEXT("Escort_KeycardStolen"), TEXT("Coop_Beacon") }, FEscort{ TEXT("Disable"), TEXT("Escort_Disabled"), TEXT("Coop_Shuttle") }, FEscort{ TEXT("Leave"), TEXT("Player_TrackedBySith"), TEXT("Coop_Shuttle") } })
	{
		ReachCells(Game, TruthfulAnswers);
		Talk(Game, TEXT("EscortOffer"), { TEXT("Commit") });
		Talk(Game, TEXT("EscortHangar"), { Escort.Choice });
		TestEqual(FString::Printf(TEXT("[%s] leads on"), *Escort.Choice.ToString()), Game.Stage(PrisonBreak), Escort.Stage);
		for (const TCHAR* Name : { TEXT("Escort_KeycardStolen"), TEXT("Escort_Disabled"), TEXT("Player_TrackedBySith") })
		{
			TestEqual(FString::Printf(TEXT("[%s] %s"), *Escort.Choice.ToString(), Name), Game.State().HasFlag(Flag(Name)), FCString::Strcmp(Name, Escort.Flag) == 0);
		}
	}
	return true;
}

SPECTRE_TEST(FSpectreCouncilStoryTest, "Prologue.CouncilNeverCatchesALie")
bool FSpectreCouncilStoryTest::RunTest(const FString&)
{
	FSpectreTestGame Game;

	// GDD: seven topics, each with one truth and two lies.
	const FSpectreDialogueData* Script = Game.Dialogue->FindDefinition(TEXT("CouncilDebrief"));
	TSet<FName> Topics;
	for (const FSpectreDialogueNode& Node : Script->Nodes)
	{
		if (Node.Choices.IsEmpty())
		{
			continue;
		}
		int32 Truths = 0;
		int32 Lies = 0;
		for (const FSpectreDialogueChoice& Choice : Node.Choices)
		{
			Truths += Choice.Statement == ESpectreStatementKind::Truth;
			Lies += Choice.Statement == ESpectreStatementKind::Lie;
			Topics.Add(Choice.TopicId);
			TestEqual(Node.NodeId.ToString() + TEXT(": every answer gets the same reply"), Choice.NextNodeId, Node.Choices[0].NextNodeId);
		}
		TestTrue(Node.NodeId.ToString() + TEXT(": one truth and two lies"), Truths == 1 && Lies == 2 && Node.Choices.Num() == 3);
	}
	TestEqual("Seven topics", Topics.Num(), 7);

	struct FCase { const TCHAR* Name; TArray<FName> Interrogation; TArray<FName> Debrief; bool bTrials; FName LastNode; };
	const TArray<FName> LiesOnly = { TEXT("Fleet"), TEXT("Men"), TEXT("Patrol"), TEXT("Blindfold"), TEXT("Nothing"), TEXT("Stole"), TEXT("NoOthers"), TEXT("Collapse") };
	const FCase Cases[] = {
		{ TEXT("[gave the plans, admits it] "), TruthfulAnswers, { TEXT("Truth") }, false, TEXT("TrialsClosed") },
		{ TEXT("[gave the plans, lies] "), TruthfulAnswers, LiesOnly, true, TEXT("TrialsOpen") },
		{ TEXT("[gave nothing, tells the truth] "), { TEXT("Lie") }, { TEXT("Truth") }, true, TEXT("TrialsOpen") },
		{ TEXT("[gave the name, tells the truth] "), { TEXT("Truth"), TEXT("Stop") }, { TEXT("Truth") }, true, TEXT("TrialsOpen") }
	};
	for (const FCase& Case : Cases)
	{
		ReachCells(Game, Case.Interrogation);
		const bool bReleased = Game.State().HasFlag(SpectreTags::Gave_Resolute_Plans_To_Sith);
		const TArray<FRoute> Routes = GetRoutes();
		const FRoute& Route = Routes[bReleased ? 0 : 1];
		Talk(Game, Route.DialogueId, { TEXT("Commit") });
		Route.Play(Game);

		FName LastNode;
		Game.Dialogue->StartDialogue(TEXT("CouncilDebrief"));
		for (int32 Step = 0; Game.Dialogue->IsActive() && Step < 50; ++Step)
		{
			LastNode = Game.Node();
			const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
			if (Choices.IsEmpty())
			{
				Game.Dialogue->Advance();
				continue;
			}
			const FSpectreDialogueChoice* const* Pick = Choices.FindByPredicate([&Case](const FSpectreDialogueChoice* Choice) { return Case.Debrief.Contains(Choice->ChoiceId); });
			if (!TestNotNull(FString(Case.Name) + LastNode.ToString() + TEXT(" has the answer"), Pick))
			{
				return false;
			}
			TestTrue(FString(Case.Name) + LastNode.ToString() + TEXT(" is simply accepted"), Game.Dialogue->Choose((*Pick)->ChoiceId) == ESpectreChoiceResult::Taken);
		}
		TestEqual(FString(Case.Name) + TEXT("how it ends"), LastNode, Case.LastNode);
		TestEqual(FString(Case.Name) + TEXT("the Jedi trials"), FSpectreStoryRules::AreJediTrialsAvailable(Game.State()), Case.bTrials);
		TestTrue(FString(Case.Name) + TEXT("the mission is finished"), Game.Quests->GetStatus(Council) == ESpectreQuestStatus::Completed);
		const bool bLied = Case.Debrief.Num() > 1;
		TestTrue(FString(Case.Name) + TEXT("what the player claimed is remembered"), Game.State().GetStatement(TEXT("Council.Talia")) == (bLied ? ESpectreStatementKind::Lie : ESpectreStatementKind::Truth));
	}
	return true;
}

SPECTRE_TEST(FSpectreOldSaveTest, "Prologue.OldSavesContinue")
bool FSpectreOldSaveTest::RunTest(const FString&)
{
	// A save from before Chapter 2 existed: Chapter 1 is complete and nothing follows it.
	FSpectreTestGame Game;
	Game.Saves->StartNewGame(TEXT("Tester"), NAME_None);
	FSpectreQuestLog Log;
	Log.Quests.Add(TEXT("M1_3_WarBriefing")).Status = ESpectreQuestStatus::Completed;
	Game.Quests->RestoreLog(Log);
	TestEqual("Nothing is active in the old save", Game.Quests->GetActiveQuests().Num(), 0);
	SaveAndReload(Game);
	TestEqual("Loading it goes on with the story", Game.Stage(SupplyRun), FName(TEXT("Aboard")));
	TestEqual("and with the right level", Game.Saves->GetDestination(), FName(TEXT("/Game/Levels/Meridian/L_Meridian")));
	return true;
}

#endif

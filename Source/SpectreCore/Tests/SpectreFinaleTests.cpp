// Star Wars: The Spectre - tests for the ghost ship, Dathomir, the hunter's own route and the endings (GDD chapters 11 and 12, 18).

#include "Tests/SpectreFinaleStory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreStoryRules.h"

SPECTRE_TEST(FSpectreEveryEndingTest, "Finale.EveryPathHasItsEnding")
bool FSpectreEveryEndingTest::RunTest(const FString&)
{
	using namespace SpectreFinaleTests;
	struct FCase { ESpectrePath Path; bool bAlliance; bool bFree; ESpectreEnding Ending; };
	for (const FCase& Case : { FCase{ ESpectrePath::Jedi, false, true, ESpectreEnding::JediGrandmaster }, FCase{ ESpectrePath::Jedi, true, false, ESpectreEnding::SenatorOfDathomir }, FCase{ ESpectrePath::Sith, false, false, ESpectreEnding::SithEmperor },
		FCase{ ESpectrePath::NewOrder, false, true, ESpectreEnding::FounderOfTheNewOrder }, FCase{ ESpectrePath::Criminal, false, false, ESpectreEnding::CriminalBoss }, FCase{ ESpectrePath::BountyHunter, false, true, ESpectreEnding::BountyHunter } })
	{
		const FString Which = StaticEnum<ESpectreEnding>()->GetNameStringByValue(static_cast<int64>(Case.Ending));
		FSpectreTestGame Game;
		ReachFinale(Game, Case.Path, Case.bAlliance);
		TestTrue(Which + TEXT(": the ghost ship is next"), IsActive(Game, Ghost) && Game.Stage(Ghost) == TEXT("Lead"));
		SinkTheSpectre(Game);
		TestTrue(Which + TEXT(": the ship is gone, and so is its droid"), IsDone(Game, Ghost) && !Game.State().IsAlive(SpectreCharacters::Axiom));
		TestEqual(Which + TEXT(": on Dathomir"), Game.Stage(Source), FName(TEXT("Landing")));
		SaveAndReload(Game);
		CrossTheWorks(Game, Case.bFree);
		TestTrue(Which + TEXT(": through the works"), IsDone(Game, Source) && IsActive(Game, Circle));
		TestEqual(Which + TEXT(": the workers"), HasFlag(Game, TEXT("Dathomir_Slaves_Freed")), Case.bFree);
		BringDownVeyr(Game);
		TestEqual(Which + TEXT(": he waits for an answer"), Game.Stage(Circle), FName(TEXT("Fate")));
		TestTrue(Which + TEXT(": alive"), Game.State().IsAlive(SpectreCharacters::Veyr));
		SaveAndReload(Game);
		const bool bHunter = Case.Path == ESpectrePath::BountyHunter;
		Talk(Game, TEXT("VeyrFate"), { TEXT("Spare"), TEXT("Kill") });
		// GDD 11.4, 18: whoever spares him sees somebody else do it, and a hunter is never asked.
		TestFalse(Which + TEXT(": he dies either way"), Game.State().IsAlive(SpectreCharacters::Veyr));
		TestEqual(Which + TEXT(": by whose hand"), Game.State().VeyrKiller == SpectreCharacters::Player, bHunter);
		TestTrue(Which + TEXT(": no ending before the last word"), FSpectreStoryRules::DetermineEnding(Game.State()) == ESpectreEnding::None);
		LeaveTheCity(Game);
		TestTrue(Which + TEXT(": the ending"), IsDone(Game, Circle) && FSpectreStoryRules::DetermineEnding(Game.State()) == Case.Ending);
		TestTrue(Which + TEXT(": it is waiting to be told"), IsActive(Game, Written));
		SaveAndReload(Game);
		Dispatch(Game, { TEXT("Cinematic.Ending") });
		TestTrue(Which + TEXT(": told"), IsDone(Game, Written) && HasFlag(Game, TEXT("Ending_Seen")));
		TestFalse(Which + TEXT(": nobody owns the ship"), FSpectreStoryRules::IsLoneSpectreVariant(Game.State()));
	}
	return true;
}

SPECTRE_TEST(FSpectreExecutionerTest, "Finale.WhoeverSparesVeyrSeesHimDie")
bool FSpectreExecutionerTest::RunTest(const FString&)
{
	using namespace SpectreFinaleTests;
	FSpectreTestGame Game;
	ReachFinale(Game, ESpectrePath::Jedi);
	SinkTheSpectre(Game);
	CrossTheWorks(Game, true);
	BringDownVeyr(Game);
	const FSpectreStoryState Before = Game.State();
	const TArray<FName> Everybody = { TEXT("Tovan"), TEXT("Mira"), TEXT("Nira"), TEXT("Aren"), TEXT("Sella"), TEXT("Raxen"), TEXT("Juno"), TEXT("Brakk"), TEXT("Kadr"), TEXT("Elo"), NAME_None };
	for (const FName Friend : Everybody)
	{
		// One friend at a time, and once nobody at all.
		FSpectreStoryState State = Before;
		State.Companions.Reset();
		State.ActiveParty.Reset();
		if (!Friend.IsNone()) { State.Characters.Remove(Friend); State.Companions.FindOrAdd(Friend).bRecruited = true; }
		Game.Story->RestoreState(State);
		const FName Expected = Friend.IsNone() ? SpectreCharacters::Senya : Friend;
		Game.Dialogue->StartDialogue(TEXT("VeyrFate"));
		bool bSpoke = false;
		for (int32 Steps = 0; Game.Dialogue->IsActive() && Steps < 40; ++Steps)
		{
			bSpoke |= Game.Node() == FName(TEXT("By") + Expected.ToString());
			const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
			if (Choices.IsEmpty()) { Game.Dialogue->Advance(); }
			else { Game.Dialogue->Choose(Choices.ContainsByPredicate([](const FSpectreDialogueChoice* Choice) { return Choice->ChoiceId == TEXT("Spare"); }) ? FName(TEXT("Spare")) : Choices[0]->ChoiceId, true); }
		}
		TestTrue(Expected.ToString() + TEXT(" does it, and says so"), bSpoke && Game.State().VeyrKiller == Expected && !Game.State().IsAlive(SpectreCharacters::Veyr));
	}
	return true;
}

SPECTRE_TEST(FSpectreNameKeptTest, "Finale.NobodySaysHisNameTooEarly")
bool FSpectreNameKeptTest::RunTest(const FString&)
{
	using namespace SpectreFinaleTests;
	// GDD 11.3, 18: who the man in the middle is comes out in the white house, and nowhere before it.
	FSpectreTestGame Game;
	for (const TCHAR* Id : { TEXT("FinaleLead"), TEXT("SpectreArrival"), TEXT("SpectreGuns"), TEXT("AxiomLast"), TEXT("AxiomLastBanter"), TEXT("SpectreDestruct"), TEXT("SpectreShuttle"), TEXT("SpectreHold"), TEXT("SpectreHelm"), TEXT("DathomirLanding"), TEXT("DathomirEarly"), TEXT("YaraCompound"), TEXT("SenyaMeet"), TEXT("SenyaRising"),
		TEXT("VeshaNames"), TEXT("FoundryPlate"), TEXT("FoundryDrawings"), TEXT("DathomirDuct"), TEXT("DathomirGate"), TEXT("FactoryHood"), TEXT("AxiomEarly"), TEXT("AxiomEarlyEnd"), TEXT("CityArrival"), TEXT("HuttaLanding"), TEXT("HuttaCook"), TEXT("HuttaThrone"), TEXT("SiraStep"), TEXT("SiraFate"), TEXT("FlatsLanding"), TEXT("JinxLastWords"), TEXT("FlatsRamp") })
	{
		const FSpectreDialogueData* Data = Game.Dialogue->FindDefinition(Id);
		if (!TestNotNull(FString(Id) + TEXT(" exists"), Data)) { continue; }
		for (const FSpectreDialogueNode& Node : Data->Nodes)
		{
			FString All = Node.SpeakerId.ToString() + TEXT(" ") + Node.Line.ToString();
			for (const FSpectreDialogueChoice& Choice : Node.Choices) { All += TEXT(" ") + Choice.Text.ToString(); }
			TestFalse(FString(Id) + TEXT(" / ") + Node.NodeId.ToString() + TEXT(" says who he is"), All.Contains(TEXT("Veyr")) || All.Contains(TEXT("Varnak")));
		}
	}
	return true;
}

SPECTRE_TEST(FSpectreWorksTest, "Finale.WhatIsDoneForTheWorkersCounts")
bool FSpectreWorksTest::RunTest(const FString&)
{
	using namespace SpectreFinaleTests;
	FSpectreTestGame Game;
	ReachFinale(Game, ESpectrePath::Criminal);
	SinkTheSpectre(Game);
	Talk(Game, TEXT("DathomirLanding"));
	Dispatch(Game, { TEXT("Encounter.Dathomir.Landing") });
	HelpTheWorkers(Game);
	TestTrue("All three", IsDone(Game, Grates) && IsDone(Game, Heart) && IsDone(Game, Names));
	TestTrue("Remembered", HasFlag(Game, TEXT("Dathomir_ChainBroken")) && HasFlag(Game, TEXT("Foundry_HeartStopped")) && HasFlag(Game, TEXT("Dathomir_NamesRecovered")));
	TestEqual("The gate can wait", Game.Stage(Source), FName(TEXT("Compound")));
	Talk(Game, TEXT("YaraCompound"), { TEXT("Free"), TEXT("Do") });
	TestEqual("They rise", Game.Stage(Source), FName(TEXT("Rising")));
	Dispatch(Game, { TEXT("Encounter.Dathomir.Overseers"), TEXT("Encounter.Dathomir.Foundry"), TEXT("Encounter.Dathomir.Gate") });
	Talk(Game, TEXT("DathomirGate"));
	Talk(Game, TEXT("CityArrival"));
	Dispatch(Game, { TEXT("Encounter.City.Avenue") });
	// He has to listen to all of it.
	Game.Dialogue->StartDialogue(TEXT("VeyrHall"));
	TSet<FName> Heard;
	TSet<FName> Said;
	for (int32 Steps = 0; Game.Dialogue->IsActive() && Steps < 60; ++Steps)
	{
		Heard.Add(Game.Node());
		const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
		if (Choices.IsEmpty()) { Game.Dialogue->Advance(); continue; }
		const FSpectreDialogueChoice* const* Next = Choices.FindByPredicate([&Said](const FSpectreDialogueChoice* Choice) { return !Said.Contains(Choice->ChoiceId) && Choice->ChoiceId != TEXT("Enough"); });
		const FName Pick = Next ? (*Next)->ChoiceId : FName(TEXT("Enough"));
		Said.Add(Pick);
		Game.Dialogue->Choose(Choices.ContainsByPredicate([Pick](const FSpectreDialogueChoice* Choice) { return Choice->ChoiceId == Pick; }) ? Pick : Choices[0]->ChoiceId, true);
	}
	TestTrue("The collars, the names, the drawings", Heard.Contains(TEXT("Freed")) && Heard.Contains(TEXT("Names")) && Heard.Contains(TEXT("Heart")) && !Heard.Contains(TEXT("Workers")));
	TestEqual("Then the animal", Game.Stage(Circle), FName(TEXT("Gorvath")));
	return true;
}

SPECTRE_TEST(FSpectreLonelyFinaleTest, "Finale.CanBeFinishedWhoeverIsDead")
bool FSpectreLonelyFinaleTest::RunTest(const FString&)
{
	using namespace SpectreFinaleTests;
	// GDD 18: nobody whose life is in the player's hands is needed to reach an ending.
	FSpectreTestGame Game;
	ReachFinale(Game, ESpectrePath::Sith);
	for (const TCHAR* Who : { TEXT("Tovan"), TEXT("Mira"), TEXT("Nira"), TEXT("Aren"), TEXT("Sella"), TEXT("Raxen"), TEXT("Juno"), TEXT("Brakk"), TEXT("Kadr"), TEXT("Elo"), TEXT("Rusk"), TEXT("RaalTern"), TEXT("Kell"), TEXT("Varko"), TEXT("Marren"), TEXT("Drel"), TEXT("Orlin"), TEXT("Selka"), TEXT("Selan"), TEXT("Sira") })
	{
		Game.Story->KillCharacter(Who, TEXT("Test"));
	}
	PlayFinale(Game, false, true);
	TestEqual("Senya does it", Game.State().VeyrKiller, SpectreCharacters::Senya);
	LeaveTheCity(Game);
	TestTrue("The Emperor all the same", FSpectreStoryRules::DetermineEnding(Game.State()) == ESpectreEnding::SithEmperor);
	return true;
}

SPECTRE_TEST(FSpectreLoneRouteTest, "Finale.TheHuntersOwnRoute")
bool FSpectreLoneRouteTest::RunTest(const FString&)
{
	using namespace SpectreFinaleTests;
	for (const bool bEarly : { true, false })
	{
		const FString When = bEarly ? TEXT("early, freed: ") : TEXT("late, quiet: ");
		FSpectreTestGame Game;
		FinishPathMission(Game, ESpectrePath::BountyHunter);
		if (!bEarly) { SolveMandalore(Game); }
		VisitTheHutt(Game, true);
		TestTrue(When + TEXT("she lives, and he has the map"), IsDone(Game, Bounty) && Game.State().IsAlive(TEXT("Sira")) && !Game.State().IsAlive(TEXT("Korga")) && HasFlag(Game, TEXT("BountyHunter_AlternativeRoute")));
		TestTrue(When + TEXT("to the ship's maker"), IsActive(Game, Maker) && !IsActive(Game, Ghost));
		FindTheMaker(Game, bEarly);
		TestTrue(When + TEXT("AXIOM-0 is dead"), IsDone(Game, Maker) && !Game.State().IsAlive(SpectreCharacters::Axiom));
		TestEqual(When + TEXT("who was seen"), HasFlag(Game, TEXT("Factory_HoodSeen")), !bEarly);
		SaveAndReload(Game);
		TakeTheShip(Game);
		TestTrue(When + TEXT("the ship is his"), IsDone(Game, Crew) && !Game.State().IsAlive(SpectreCharacters::Jinx) && HasFlag(Game, TEXT("Spectre_PlayerOwned")));
		if (bEarly)
		{
			TestFalse(When + TEXT("the register comes first"), IsActive(Game, LooseEnds));
			SolveMandalore(Game);
		}
		FinishEndgame(Game, ESpectrePath::BountyHunter, false, bEarly ? TEXT("Capture") : TEXT("Kill"));
		TestTrue(When + TEXT("nobody may know"), IsActive(Game, LooseEnds) && !IsActive(Game, Ghost));
		TieLooseEnds(Game, !bEarly);
		TestTrue(When + TEXT("nobody does"), IsDone(Game, LooseEnds) && HasFlag(Game, TEXT("NoLooseEnds_Completed")));
		for (const TCHAR* Who : { TEXT("Sira"), TEXT("Kadr"), TEXT("Rusk"), TEXT("RaalTern"), TEXT("Meli"), TEXT("Varko"), TEXT("Kell"), TEXT("Marren"), TEXT("Drel") }) { TestFalse(When + Who, Game.State().IsAlive(Who)); }
		SaveAndReload(Game);
		CrossTheWorks(Game, false);
		TestTrue(When + TEXT("the main road again"), IsDone(Game, Source));
		BringDownVeyr(Game);
		Talk(Game, TEXT("VeyrFate"));
		TestEqual(When + TEXT("by his own hand"), Game.State().VeyrKiller, SpectreCharacters::Player);
		LeaveTheCity(Game);
		TestTrue(When + TEXT("the Lone Spectre"), IsActive(Game, Written) && FSpectreStoryRules::IsLoneSpectreVariant(Game.State()) && FSpectreStoryRules::DetermineEnding(Game.State()) == ESpectreEnding::BountyHunter);
	}
	{
		// Without her there is no map, and he goes the way that everybody goes.
		FSpectreTestGame Game;
		FinishPathMission(Game, ESpectrePath::BountyHunter);
		VisitTheHutt(Game, false);
		TestTrue("No other way", IsDone(Game, Bounty) && !Game.State().IsAlive(TEXT("Sira")) && !IsActive(Game, Maker) && !Game.Quests->StartQuest(Maker));
		SolveMandalore(Game);
		FinishEndgame(Game, ESpectrePath::BountyHunter);
		TestTrue("The ghost ship as for the others", IsActive(Game, Ghost));
		PlayFinale(Game, true, false);
		LeaveTheCity(Game);
		TestTrue("An ending without a ship", FSpectreStoryRules::DetermineEnding(Game.State()) == ESpectreEnding::BountyHunter && !FSpectreStoryRules::IsLoneSpectreVariant(Game.State()));
	}
	return true;
}

#endif

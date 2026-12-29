// Star Wars: The Spectre - plays the ghost ship, Dathomir, the hunter's own route and every ending by pressing keys (GDD chapters 11 and 12).

#include "Tests/SpectreCommitmentJourney.h"
#include "Tests/SpectreFinaleStory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "World/SpectreCinematic.h"
#include "World/SpectreStageActors.h"

namespace SpectreFinaleJourneys
{
	namespace Story = SpectreFinaleTests;
	using namespace SpectreCommitmentJourneys;

	void Way(FSpectreAutopilot& P, const TArray<FVector2D>& Points) { for (const FVector2D& Point : Points) { Travel(P, Point.X, Point.Y); } }

	void Put(FSpectreAutopilot& P, float X, float Y, float Yaw = 0.f)
	{
		P.Do(FString::Printf(TEXT("to (%.0f, %.0f)"), X, Y), [&P, X, Y, Yaw] { P.Player().TeleportTo(FVector(X, Y, 100.0), FRotator(0.0, Yaw, 0.0)); });
		P.Wait(0.3f);
	}

	void SeeTo(FSpectreAutopilot& P, FName Who, FName Dialogue, const TArray<FName>& Answers = {})
	{
		Meet(P, Who);
		P.TalkTo(Who, Dialogue, Answers);
	}

	void Alive(FSpectreAutopilot& P, FName Who, bool bAlive)
	{
		P.Check(Who.ToString() + (bAlive ? TEXT(" lives") : TEXT(" is dead")), [&P, Who, bAlive] { return P.Subsystem<USpectreStorySubsystem>().GetState().IsAlive(Who) == bAlive; });
	}

	/** From the wood to the yard, with whatever landed first. */
	void ComeOutOfTheWood(FSpectreAutopilot& P)
	{
		P.Shot(TEXT("Dathomir_Wood"));
		P.Hear(TEXT("DathomirLanding"));
		WinFight(P, TEXT("Encounter.Dathomir.Landing"));
	}

	/** Into the registry and under the works, past everybody. */
	void CreepThrough(FSpectreAutopilot& P)
	{
		Way(P, { { -3800.f, 1200.f }, { -3800.f, 1650.f }, { -3500.f, 1880.f } });
		P.UseProp(TEXT("DathomirDuct"), { TEXT("In") });
		P.Wait(1.f);
		P.CheckReturnPoints();
		P.WalkPath({ { -1200.f, -1700.f }, { -850.f, -1700.f } });
		P.Shot(TEXT("Dathomir_Duct"));
		P.Sneak({ { -850.f, -1300.f }, { -600.f, -1240.f }, { -350.f, -1300.f }, { 100.f, -1300.f } });
		P.Sneak({ { 90.f, -1830.f }, { 420.f, -1890.f }, { 800.f, -1700.f }, { 800.f, -1290.f }, { 1050.f, -1250.f }, { 1350.f, -1300.f } });
		P.CheckNeverNoticed();
		Way(P, { { 1600.f, -1300.f }, { 1600.f, -850.f } });
	}

	void TakeTheRoad(FSpectreAutopilot& P)
	{
		WinFight(P, TEXT("Encounter.Dathomir.Gate"));
		Travel(P, 2950.f, -265.f);
		P.UseProp(TEXT("DathomirGate"), { TEXT("Go") });
		P.AwaitMap(TEXT("L_DathomirCity"));
		ExpectDone(P, Story::Source);
	}

	/** Watches the ending from its first line to the title, and hears that the story is over. */
	void WatchEnding(FSpectreAutopilot& P, const FString& Name)
	{
		const FString Script = TEXT("Ending") + Name;
		P.AwaitCinematic(Script);
		P.Check(Script + TEXT(" is the one that is shown"), [&P, Script] { const ASpectreCinematic* Playing = P.FindCinematic(); return Playing && Playing->ScriptId == FName(Script); });
		if (FSpectreAutopilot::WantsPictures())
		{
			for (int32 Line = 0; Line < 9; ++Line)
			{
				// Late in the shot, when whoever walks has got somewhere.
				P.Add(FString::Printf(TEXT("%s, line %d"), *Script, Line), [&P, Line](float)
				{
					const ASpectreCinematic* Playing = P.FindCinematic();
					return !Playing || !Playing->Cues.IsValidIndex(Line) || Playing->GetTime() >= Playing->Cues[Line].Time + Playing->Cues[Line].Duration * 0.6f;
				}, 60.f);
				P.Do(TEXT("picture"), [Script, Line] { FSpectreAutopilot::RequestPicture(FString::Printf(TEXT("%s_%d"), *Script, Line)); });
				P.Wait(0.2f);
			}
			P.Add(TEXT("title"), [&P](float) { const ASpectreCinematic* Playing = P.FindCinematic(); return !Playing || Playing->GetTime() >= Playing->TitleTime + 2.5f; }, 60.f);
			P.Do(TEXT("picture"), [Script] { FSpectreAutopilot::RequestPicture(Script + TEXT("_Title")); });
		}
		P.Add(Script + TEXT(" ends"), [&P](float) { return !P.FindCinematic(); }, 200.f);
		ExpectDone(P, Story::Written);
		P.Hear(TEXT("EndingDone"), { TEXT("Stay") });
		ExpectFlag(P, TEXT("Ending_Told"));
	}

	/** Everything before the last chapter, told quickly. */
	bool PlayEnding(FAutomationTestBase& Test, const FString& Name, const FString& Level, ESpectrePath Path, bool bAlliance = false, ESpectreBaseWorld World = ESpectreBaseWorld::None)
	{
		return LaunchJourney(Test, [&](FSpectreAutopilot& P)
		{
			StartAt(P, Level, [Path, bAlliance, World](FSpectreTestGame& Game)
			{
				Story::ReachFinale(Game, Path, bAlliance);
				Story::PlayFinale(Game, true, true);
				if (World != ESpectreBaseWorld::None)
				{
					FSpectreStoryState State = Game.State();
					State.NewOrder.BaseWorld = World;
					Game.Story->RestoreState(State);
				}
				Story::LeaveTheCity(Game);
			});
			WatchEnding(P, Name);
		});
	}
}

SPECTRE_TEST(FSpectrePlayGhostShipTest, "Play.TheGhostAtAnchor")
bool FSpectrePlayGhostShipTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Coruscant/L_Crossroads"), [](FSpectreTestGame& Game) { Story::ReachFinale(Game, ESpectrePath::Jedi); });
		P.Hear(TEXT("FinaleLead"), { TEXT("Go") });
		P.AwaitMap(TEXT("L_Spectre"));
		P.Shot(TEXT("Spectre_Dock"));
		P.Hear(TEXT("SpectreArrival"));
		Way(P, { { -200.f, 0.f }, { 250.f, 0.f } });
		WinFight(P, TEXT("Encounter.Spectre.Engines"));
		P.Shot(TEXT("Spectre_Engines"));
		P.Wait(1.5f);
		Way(P, { { 1300.f, 0.f }, { 1700.f, 0.f } });
		WinFight(P, TEXT("Encounter.Spectre.Weapons"));
		Way(P, { { 2200.f, 220.f } });
		P.Shot(TEXT("Spectre_Weapons"));
		P.UseProp(TEXT("SpectreGuns"), { TEXT("Cut") });
		P.Wait(1.5f);
		Way(P, { { 2150.f, 450.f }, { 2150.f, 850.f } });
		WinFight(P, TEXT("Encounter.Spectre.Maintenance"));
		P.Shot(TEXT("Spectre_Crawl"));
		P.Wait(1.5f);
		Way(P, { { 2150.f, 1950.f } });
		WalkInto(P, 2150.f, 2500.f, TEXT("AxiomLast"), { TEXT("Warrior") });
		WinFight(P, TEXT("Encounter.Spectre.Axiom"));
		Alive(P, SpectreCharacters::Axiom, false);
		P.Hear(TEXT("SpectreDestruct"));
		P.Shot(TEXT("Spectre_Escape"));
		Way(P, { { 2650.f, 2800.f }, { 3150.f, 2800.f }, { 3150.f, 2080.f }, { 3230.f, 1300.f }, { 3230.f, 900.f }, { 3080.f, 480.f }, { 3080.f, 150.f }, { 3230.f, -350.f }, { 3150.f, -1130.f } });
		P.Shot(TEXT("Spectre_Keel"));
		Way(P, { { 2100.f, -1150.f }, { 1750.f, -1050.f }, { 1100.f, -1240.f }, { 200.f, -1060.f }, { -250.f, -1150.f }, { -440.f, -1150.f } });
		P.UseProp(TEXT("SpectreShuttle"));
		P.AwaitMap(TEXT("L_Dathomir"));
		ExpectDone(P, Story::Ghost);
	});
}

SPECTRE_TEST(FSpectrePlayTooSlowTest, "Play.TheGhostShipDoesNotWait")
bool FSpectrePlayTooSlowTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Spectre/L_Spectre"), [](FSpectreTestGame& Game)
		{
			Story::ReachFinale(Game, ESpectrePath::Criminal);
			Talk(Game, TEXT("FinaleLead"), { TEXT("Wait") });
			Talk(Game, TEXT("SpectreArrival"));
			Story::Dispatch(Game, { TEXT("Encounter.Spectre.Engines"), TEXT("Encounter.Spectre.Weapons") });
			Talk(Game, TEXT("SpectreGuns"));
			Story::Dispatch(Game, { TEXT("Encounter.Spectre.Maintenance") });
			Talk(Game, TEXT("AxiomLast"));
			Story::Dispatch(Game, { TEXT("Encounter.Spectre.Axiom") });
		});
		P.Hear(TEXT("SpectreDestruct"));
		P.Wait(20.f);
		P.Check(TEXT("There is still time"), [&P] { return !P.Controller().IsDefeated(); });
		P.Add(TEXT("the ship blows up"), [&P](float) { return P.Controller().IsDefeated(); }, 110.f);
		P.CheckStage(Story::Ghost, TEXT("Escape"));
	});
}

SPECTRE_TEST(FSpectrePlayRisingTest, "Play.TheWorkersRise")
bool FSpectrePlayRisingTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Dathomir/L_Dathomir"), [](FSpectreTestGame& Game) { Story::ReachFinale(Game, ESpectrePath::Sith); Story::SinkTheSpectre(Game); });
		ComeOutOfTheWood(P);
		Way(P, { { -6000.f, 900.f } });
		SeeTo(P, TEXT("Vesha"), TEXT("VeshaNames"), { TEXT("What"), TEXT("Take") });
		SeeTo(P, TEXT("Senya"), TEXT("SenyaMeet"), { TEXT("Help"), TEXT("Take") });
		Way(P, { { -4500.f, 0.f }, { -4050.f, 0.f } });
		SeeTo(P, TEXT("Yara"), TEXT("YaraCompound"), { TEXT("What"), TEXT("Chain") });
		P.Shot(TEXT("Dathomir_Yard"));
		// The Broken Chain.
		GoAndUse(P, -3700.f, -1080.f, TEXT("Chain.GrateLoose"));
		GoAndUse(P, -1990.f, -700.f, TEXT("Chain.GrateLoose"));
		GoAndUse(P, -2500.f, 1020.f, TEXT("Chain.GrateLoose"));
		ExpectDone(P, Story::Grates);
		// The Foundry's Heart.
		Way(P, { { -2300.f, 1200.f }, { -2300.f, 1700.f } });
		WinFight(P, TEXT("Encounter.Dathomir.Heart"));
		P.Shot(TEXT("Dathomir_Press"));
		Way(P, { { -1930.f, 1990.f } });
		P.UseProp(TEXT("FoundryDrawings"));
		Way(P, { { -2250.f, 2110.f } });
		P.UseProp(TEXT("FoundryPlate"), { TEXT("Break") });
		ExpectDone(P, Story::Heart);
		// The Names of the Taken.
		Way(P, { { -2300.f, 1650.f }, { -2300.f, 1200.f }, { -3800.f, 1200.f }, { -3800.f, 1650.f } });
		GoAndUse(P, -3990.f, 1715.f, TEXT("Names.Drawer"));
		GoAndUse(P, -3990.f, 1885.f, TEXT("Names.Drawer"));
		GoAndUse(P, -3990.f, 2055.f, TEXT("Names.Drawer"));
		GoAndUse(P, -3780.f, 1850.f, TEXT("Names.Book"));
		P.Shot(TEXT("Dathomir_Registry"));
		Way(P, { { -3800.f, 1650.f }, { -3800.f, 1200.f }, { -4050.f, 0.f }, { -4500.f, 0.f }, { -6000.f, 900.f } });
		SeeTo(P, TEXT("Vesha"), TEXT("VeshaNames"), { TEXT("Read") });
		ExpectDone(P, Story::Names);
		Way(P, { { -4500.f, 0.f }, { -4050.f, 0.f } });
		SeeTo(P, TEXT("Yara"), TEXT("YaraCompound"), { TEXT("Free"), TEXT("Do") });
		ExpectFlag(P, TEXT("Dathomir_Slaves_Freed"));
		WinFight(P, TEXT("Encounter.Dathomir.Overseers"));
		P.Wait(1.5f);
		Way(P, { { -1900.f, 0.f }, { -1450.f, 0.f } });
		P.Shot(TEXT("Dathomir_Foundry"));
		WinFight(P, TEXT("Encounter.Dathomir.Foundry"));
		P.Wait(1.5f);
		Way(P, { { 1050.f, 0.f }, { 1500.f, 0.f } });
		TakeTheRoad(P);
	});
}

SPECTRE_TEST(FSpectrePlayDuctsTest, "Play.UnderTheWorks")
bool FSpectrePlayDuctsTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Dathomir/L_Dathomir"), [](FSpectreTestGame& Game) { Story::ReachFinale(Game, ESpectrePath::NewOrder); Story::SinkTheSpectre(Game); });
		ComeOutOfTheWood(P);
		Way(P, { { -4500.f, 0.f }, { -4050.f, 0.f } });
		SeeTo(P, TEXT("Yara"), TEXT("YaraCompound"), { TEXT("What"), TEXT("Leave"), TEXT("Do") });
		CreepThrough(P);
		TakeTheRoad(P);
		ExpectFlag(P, TEXT("Dathomir_Slaves_Freed"), false);
	});
}

SPECTRE_TEST(FSpectrePlayWhiteCityTest, "Play.TheWhiteCity")
bool FSpectrePlayWhiteCityTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Dathomir/L_DathomirCity"), [](FSpectreTestGame& Game) { Story::ReachFinale(Game, ESpectrePath::Jedi); Story::SinkTheSpectre(Game); Story::CrossTheWorks(Game, true, true); });
		P.Shot(TEXT("City_Avenue"));
		P.Hear(TEXT("CityArrival"));
		WinFight(P, TEXT("Encounter.City.Avenue"));
		P.Wait(1.5f);
		Way(P, { { -2850.f, 0.f }, { -2300.f, 0.f } });
		SeeTo(P, TEXT("Veyr"), TEXT("VeyrHall"), { TEXT("You"), TEXT("Plan"), TEXT("Enough") });
		P.Wait(1.5f);
		Way(P, { { -1350.f, 0.f }, { -850.f, 0.f } });
		P.Shot(TEXT("City_Arena"));
		WinFight(P, TEXT("Encounter.City.Gorvath"));
		P.Hear(TEXT("VeyrHarness"), { TEXT("Look") });
		P.Shot(TEXT("City_Harness"));
		WinFight(P, TEXT("Encounter.City.Harness"));
		SeeTo(P, TEXT("Veyr"), TEXT("VeyrFalls"));
		WinFight(P, TEXT("Encounter.City.Veyr"));
		P.Shot(TEXT("City_Fate"));
		SeeTo(P, TEXT("Veyr"), TEXT("VeyrFate"), { TEXT("Spare") });
		Alive(P, SpectreCharacters::Veyr, false);
		P.Check(TEXT("Somebody else did it"), [&P] { const FName Killer = P.Subsystem<USpectreStorySubsystem>().GetState().VeyrKiller; return !Killer.IsNone() && Killer != SpectreCharacters::Player; });
		P.Wait(1.f);
		Way(P, { { -850.f, 0.f }, { -1350.f, 0.f }, { -2300.f, 0.f }, { -2700.f, 0.f } });
		P.Shot(TEXT("City_After"));
		SeeTo(P, TEXT("Senya"), TEXT("AfterSenya"));
		SeeTo(P, TEXT("Yara"), TEXT("AfterYara"));
		Way(P, { { -4550.f, 0.f }, { -4900.f, -320.f }, { -5500.f, 0.f }, { -7250.f, 0.f } });
		P.UseProp(TEXT("CityExit"), { TEXT("Go") });
		P.AwaitMap(TEXT("L_CouncilChamber"));
		P.Skip(TEXT("EndingJedi"));
		ExpectDone(P, Story::Written);
	});
}

SPECTRE_TEST(FSpectrePlayMastsTest, "Play.TheMastsInTheArena")
bool FSpectrePlayMastsTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Dathomir/L_DathomirCity"), [](FSpectreTestGame& Game)
		{
			Story::ReachFinale(Game, ESpectrePath::BountyHunter);
			Story::SinkTheSpectre(Game);
			Story::CrossTheWorks(Game, false);
			Talk(Game, TEXT("CityArrival"));
			Story::Dispatch(Game, { TEXT("Encounter.City.Avenue") });
			Talk(Game, TEXT("VeyrHall"), { TEXT("You"), TEXT("Plan"), TEXT("Enough") });
			Story::Dispatch(Game, { TEXT("Encounter.City.Gorvath") });
			Talk(Game, TEXT("VeyrHarness"));
		});
		// Both of them before anything else: nobody else comes then.
		Put(P, -100.f, 1240.f, 90.f);
		P.UseProp(TEXT("ArenaMast"), { TEXT("Pull") });
		Put(P, 1100.f, -1240.f, -90.f);
		P.UseProp(TEXT("ArenaMast"), { TEXT("Pull") });
		P.Check(TEXT("Both masts are down"), [&P] { const FSpectreQuestProgress* Progress = P.Quests().GetLog().Find(Story::Circle); return Progress && Progress->CompletedObjectives.Contains(TEXT("Masts")); });
		WinFight(P, TEXT("Encounter.City.Harness"));
		SeeTo(P, TEXT("Veyr"), TEXT("VeyrFalls"));
		WinFight(P, TEXT("Encounter.City.Veyr"));
		// Nobody asks a hunter for mercy.
		SeeTo(P, TEXT("Veyr"), TEXT("VeyrFate"), { TEXT("Spare") });
		P.Check(TEXT("By the hunter's own hand"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().VeyrKiller == SpectreCharacters::Player; });
		P.CheckStage(Story::Circle, TEXT("After"));
	});
}

SPECTRE_TEST(FSpectrePlayHuttTest, "Play.OneHuttOverdue")
bool FSpectrePlayHuttTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_NalHutta"), [](FSpectreTestGame& Game) { Story::FinishPathMission(Game, ESpectrePath::BountyHunter); Talk(Game, TEXT("BountyBoard"), { TEXT("Take") }); });
		P.Shot(TEXT("Hutta_Mud"));
		P.Hear(TEXT("HuttaLanding"));
		Way(P, { { -1900.f, 0.f }, { -1350.f, 0.f }, { -900.f, -60.f } });
		SeeTo(P, TEXT("HuttCook"), TEXT("HuttaCook"), { TEXT("Three"), TEXT("Go") });
		Way(P, { { -900.f, 0.f }, { -450.f, 0.f } });
		WalkInto(P, 300.f, 0.f, TEXT("HuttaThrone"), { TEXT("Hutt") });
		P.Shot(TEXT("Hutta_Throne"));
		WinFight(P, TEXT("Encounter.Hutta.Hunters"));
		P.Hear(TEXT("SiraStep"), { TEXT("No") });
		WinFight(P, TEXT("Encounter.Hutta.Sira"));
		SeeTo(P, TEXT("Sira"), TEXT("SiraFate"), { TEXT("Tell"), TEXT("Ship"), TEXT("Spare") });
		ExpectFlag(P, TEXT("BountyHunter_AlternativeRoute"));
		Way(P, { { 100.f, 0.f }, { -450.f, 0.f }, { -900.f, 0.f }, { -1900.f, 0.f }, { -3190.f, -260.f } });
		P.UseProp(TEXT("HuttaExit"), { TEXT("Go") });
		P.AwaitMap(TEXT("L_Crossroads"));
		ExpectDone(P, Story::Bounty);
	});
}

SPECTRE_TEST(FSpectrePlayMakerQuietTest, "Play.TheShipsMakerQuietly")
bool FSpectrePlayMakerQuietTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Dathomir/L_Dathomir"), [](FSpectreTestGame& Game) { Story::FinishPathMission(Game, ESpectrePath::BountyHunter); Story::VisitTheHutt(Game, true); });
		P.Hear(TEXT("DathomirEarly"));
		P.Wait(1.f);
		Way(P, { { -4500.f, 0.f }, { -4050.f, 0.f } });
		SeeTo(P, TEXT("Yara"), TEXT("YaraCompound"), { TEXT("What"), TEXT("Leave"), TEXT("Do") });
		Way(P, { { -3800.f, 1200.f }, { -3800.f, 1650.f }, { -3500.f, 1880.f } });
		P.UseProp(TEXT("DathomirDuct"), { TEXT("In") });
		P.Wait(1.f);
		P.WalkPath({ { -1200.f, -1700.f }, { -850.f, -1700.f } });
		P.Sneak({ { -850.f, -1300.f }, { -600.f, -1240.f }, { -350.f, -1300.f }, { 100.f, -1300.f } });
		P.Sneak({ { 90.f, -1830.f }, { 420.f, -1890.f }, { 800.f, -1700.f }, { 800.f, -1290.f }, { 1050.f, -1250.f } });
		WalkInto(P, 1400.f, -1300.f, TEXT("FactoryHood"), { TEXT("Listen") });
		P.Shot(TEXT("Dathomir_Hood"));
		ExpectFlag(P, TEXT("Factory_HoodSeen"));
		Way(P, { { 1600.f, -1300.f } });
		WalkInto(P, 1600.f, -700.f, TEXT("AxiomEarly"), { TEXT("Who") });
		WinFight(P, TEXT("Encounter.Dathomir.Axiom"));
		P.Hear(TEXT("AxiomEarlyEnd"));
		P.AwaitMap(TEXT("L_Crossroads"));
		Alive(P, SpectreCharacters::Axiom, false);
		ExpectDone(P, Story::Maker);
	});
}

SPECTRE_TEST(FSpectrePlayMakerLoudTest, "Play.TheShipsMakerLoudly")
bool FSpectrePlayMakerLoudTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Dathomir/L_Dathomir"), [](FSpectreTestGame& Game) { Story::FinishPathMission(Game, ESpectrePath::BountyHunter); Story::VisitTheHutt(Game, true); });
		P.Hear(TEXT("DathomirEarly"));
		Way(P, { { -4500.f, 0.f }, { -4050.f, 0.f } });
		SeeTo(P, TEXT("Yara"), TEXT("YaraCompound"), { TEXT("What"), TEXT("Free"), TEXT("Do") });
		P.Wait(1.5f);
		Way(P, { { -1900.f, 0.f }, { -1450.f, 0.f } });
		WinFight(P, TEXT("Encounter.Dathomir.EarlyFoundry"));
		P.Wait(1.5f);
		Way(P, { { 1050.f, 0.f } });
		WalkInto(P, 1600.f, 0.f, TEXT("AxiomEarly"), { TEXT("Ship") });
		WinFight(P, TEXT("Encounter.Dathomir.Axiom"));
		P.Hear(TEXT("AxiomEarlyEnd"));
		P.AwaitMap(TEXT("L_Crossroads"));
		ExpectDone(P, Story::Maker);
		ExpectFlag(P, TEXT("Factory_HoodSeen"), false);
	});
}

SPECTRE_TEST(FSpectrePlayFlatsTest, "Play.TheLastOfTheCrew")
bool FSpectrePlayFlatsTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_SaltFlats"), [](FSpectreTestGame& Game) { Story::FinishPathMission(Game, ESpectrePath::BountyHunter); Story::VisitTheHutt(Game, true); Story::FindTheMaker(Game, false); });
		P.Shot(TEXT("Flats"));
		P.Hear(TEXT("FlatsLanding"));
		Way(P, { { -2600.f, 0.f } });
		WinFight(P, TEXT("Encounter.Flats.Crew"));
		P.Shot(TEXT("Flats_Ship"));
		P.Hear(TEXT("JinxLastWords"), { TEXT("Ship") });
		WinFight(P, TEXT("Encounter.Flats.Jinx"));
		Alive(P, SpectreCharacters::Jinx, false);
		Way(P, { { -100.f, 250.f }, { 450.f, 200.f }, { 500.f, 0.f } });
		P.UseProp(TEXT("FlatsRamp"), { TEXT("In") });
		P.AwaitMap(TEXT("L_Spectre"));
		P.Hear(TEXT("SpectreHold"));
		Way(P, { { -200.f, 0.f }, { 250.f, 0.f } });
		WinFight(P, TEXT("Encounter.Spectre.Stowaways"));
		Way(P, { { 1300.f, 0.f }, { 1700.f, 0.f }, { 2150.f, 450.f }, { 2150.f, 1100.f }, { 2150.f, 1950.f }, { 2150.f, 2500.f }, { 2010.f, 3230.f } });
		P.Shot(TEXT("Spectre_Helm"));
		P.UseProp(TEXT("SpectreHelm"), { TEXT("Take"), TEXT("On"), TEXT("Crossroads") });
		P.AwaitMap(TEXT("L_Crossroads"));
		ExpectFlag(P, TEXT("Spectre_PlayerOwned"));
		ExpectDone(P, Story::Crew);
	});
}

SPECTRE_TEST(FSpectrePlayLooseEndsTest, "Play.NoLooseEnds")
bool FSpectrePlayLooseEndsTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_NalHutta"), [](FSpectreTestGame& Game)
		{
			Story::FinishPathMission(Game, ESpectrePath::BountyHunter);
			Story::SolveMandalore(Game);
			Story::VisitTheHutt(Game, true);
			Story::FindTheMaker(Game, false);
			Story::TakeTheShip(Game);
			Story::FinishEndgame(Game, ESpectrePath::BountyHunter);
		});
		P.CheckStage(Story::LooseEnds, TEXT("Targets"));
		Way(P, { { -2700.f, 500.f }, { -2450.f, 750.f }, { -2450.f, 1100.f } });
		SeeTo(P, TEXT("Sira"), TEXT("LooseSira"), { TEXT("Quiet") });
		WinFight(P, TEXT("Encounter.Loose.Sira"));
		SeeTo(P, TEXT("Sira"), TEXT("LooseSiraEnd"), { TEXT("End") });
		Alive(P, TEXT("Sira"), false);

		P.Jump(TEXT("Mandalore/L_Mandalore"));
		P.Wait(2.5f);
		CheckWay(P, TEXT("to Kadr's ring"), FVector2D(-6000.f, 0.f), FVector2D(1700.f, 0.f));
		Put(P, 1700.f, 0.f);
		SeeTo(P, TEXT("Kadr"), TEXT("LooseKadr"), { TEXT("Open") });
		WinFight(P, TEXT("Encounter.Loose.Kadr"));
		SeeTo(P, TEXT("Kadr"), TEXT("LooseKadrEnd"), { TEXT("End") });
		Alive(P, TEXT("Kadr"), false);

		P.Jump(TEXT("Vanguard/L_VanguardStation"));
		SeeTo(P, TEXT("Rusk"), TEXT("LooseRusk"), { TEXT("Who"), TEXT("Quiet") });
		WinFight(P, TEXT("Encounter.Loose.Rusk"));
		SeeTo(P, TEXT("Rusk"), TEXT("LooseRuskEnd"), { TEXT("End") });
		Alive(P, TEXT("Rusk"), false);

		P.Jump(TEXT("L_DelegationHall"));
		SeeTo(P, TEXT("RaalTern"), TEXT("LooseTern"), { TEXT("Notes"), TEXT("Open") });
		WinFight(P, TEXT("Encounter.Loose.Tern"));
		SeeTo(P, TEXT("RaalTern"), TEXT("LooseTernEnd"), { TEXT("End") });
		Alive(P, TEXT("RaalTern"), false);

		P.Jump(TEXT("L_Crossroads"));
		SeeTo(P, TEXT("Meli"), TEXT("LooseMeli"), { TEXT("Told"), TEXT("Open") });
		WinFight(P, TEXT("Encounter.Loose.Meli"));
		SeeTo(P, TEXT("Meli"), TEXT("LooseMeliEnd"), { TEXT("End") });
		Alive(P, TEXT("Meli"), false);

		P.Jump(TEXT("Hunter/L_Scrapyard"));
		P.Wait(2.5f);
		CheckWay(P, TEXT("to the lamp in the shed"), FVector2D(-2200.f, 0.f), FVector2D(1500.f, -250.f));
		Put(P, 1500.f, -250.f, 45.f);
		P.Shot(TEXT("Loose_Spared"));
		SeeTo(P, TEXT("Varko"), TEXT("LooseSpared"), { TEXT("Quiet") });
		WinFight(P, TEXT("Encounter.Loose.Spared"));
		SeeTo(P, TEXT("Varko"), TEXT("LooseSparedEnd"), { TEXT("End") });
		for (const TCHAR* Who : { TEXT("Varko"), TEXT("Kell"), TEXT("Marren"), TEXT("Drel") }) { Alive(P, Who, false); }

		P.Jump(TEXT("Spectre/L_Spectre"));
		P.CheckStage(Story::LooseEnds, TEXT("Burn"));
		Way(P, { { -200.f, 0.f }, { 250.f, 0.f }, { 1300.f, 0.f }, { 1700.f, 0.f }, { 2150.f, 450.f }, { 2150.f, 1950.f }, { 2010.f, 3230.f } });
		P.UseProp(TEXT("SpectreHelm"), { TEXT("Wipe"), TEXT("Home") });
		P.AwaitMap(TEXT("L_Dathomir"));
		ExpectDone(P, Story::LooseEnds);
	});
}

SPECTRE_TEST(FSpectrePlayEndingJediTest, "Play.EndingOfTheJedi")
bool FSpectrePlayEndingJediTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("Jedi"), TEXT("Coruscant/L_CouncilChamber"), ESpectrePath::Jedi); }

SPECTRE_TEST(FSpectrePlayEndingSenatorTest, "Play.EndingOfTheSenator")
bool FSpectrePlayEndingSenatorTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("Senator"), TEXT("Coruscant/L_DelegationHall"), ESpectrePath::Jedi, true); }

SPECTRE_TEST(FSpectrePlayEndingSithTest, "Play.EndingOfTheSith")
bool FSpectrePlayEndingSithTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("Sith"), TEXT("Korriban/L_DarkCourt"), ESpectrePath::Sith); }

SPECTRE_TEST(FSpectrePlayEndingCriminalTest, "Play.EndingOfTheBoss")
bool FSpectrePlayEndingCriminalTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("Criminal"), TEXT("Coruscant/L_FangHouse"), ESpectrePath::Criminal); }

SPECTRE_TEST(FSpectrePlayEndingHunterTest, "Play.EndingOfTheHunter")
bool FSpectrePlayEndingHunterTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("Hunter"), TEXT("Coruscant/L_Crossroads"), ESpectrePath::BountyHunter); }

SPECTRE_TEST(FSpectrePlayEndingBothawuiTest, "Play.EndingOnBothawui")
bool FSpectrePlayEndingBothawuiTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("NewOrder"), TEXT("NewOrder/L_TempleBothawui"), ESpectrePath::NewOrder, false, ESpectreBaseWorld::Bothawui); }

SPECTRE_TEST(FSpectrePlayEndingRylothTest, "Play.EndingOnRyloth")
bool FSpectrePlayEndingRylothTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("NewOrder"), TEXT("NewOrder/L_TempleRyloth"), ESpectrePath::NewOrder, false, ESpectreBaseWorld::Ryloth); }

SPECTRE_TEST(FSpectrePlayEndingOrdMantellTest, "Play.EndingOnOrdMantell")
bool FSpectrePlayEndingOrdMantellTest::RunTest(const FString&) { return SpectreFinaleJourneys::PlayEnding(*this, TEXT("NewOrder"), TEXT("NewOrder/L_TempleOrdMantell"), ESpectrePath::NewOrder, false, ESpectreBaseWorld::OrdMantell); }

SPECTRE_TEST(FSpectrePlayEndingLoneTest, "Play.EndingOfTheLoneSpectre")
bool FSpectrePlayEndingLoneTest::RunTest(const FString&)
{
	using namespace SpectreFinaleJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Prologue/L_Harrower"), [](FSpectreTestGame& Game)
		{
			Story::FinishPathMission(Game, ESpectrePath::BountyHunter);
			Story::VisitTheHutt(Game, true);
			Story::FindTheMaker(Game, false);
			Story::TakeTheShip(Game);
			Story::SolveMandalore(Game);
			Story::FinishEndgame(Game, ESpectrePath::BountyHunter);
			Story::TieLooseEnds(Game, true);
			Story::CrossTheWorks(Game, false);
			Story::BringDownVeyr(Game);
			Talk(Game, TEXT("VeyrFate"));
			Story::LeaveTheCity(Game);
		});
		WatchEnding(P, TEXT("Lone"));
	});
}

#endif

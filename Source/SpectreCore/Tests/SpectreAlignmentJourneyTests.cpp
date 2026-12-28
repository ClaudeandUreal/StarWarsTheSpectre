// Star Wars: The Spectre - plays Mandalore, the old quarter and the last mission of each path by pressing keys (GDD chapters 9 and 10).

#include "Tests/SpectreAlignmentStory.h"
#include "Tests/SpectreCommitmentJourney.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "World/SpectreStageActors.h"

namespace SpectreAlignmentJourneys
{
	namespace Late = SpectreAlignmentTests;
	using namespace SpectreCommitmentJourneys;

	void Alive(FSpectreAutopilot& P, FName Who, bool bAlive)
	{
		P.Check(Who.ToString() + (bAlive ? TEXT(" lives") : TEXT(" is dead")), [&P, Who, bAlive] { return P.Subsystem<USpectreStorySubsystem>().GetState().IsAlive(Who) == bAlive; });
	}

	void Together(FSpectreAutopilot& P, FName Who, bool bTogether = true)
	{
		P.Check(Who.ToString() + (bTogether ? TEXT(" comes along") : TEXT(" stays behind")), [&P, Who, bTogether] { return P.Subsystem<USpectreStorySubsystem>().GetState().HasCompanion(Who) == bTogether; });
	}

	/** Does something to the story in the middle of a journey. */
	void Tell(FSpectreAutopilot& P, const FString& Name, TFunction<void(FSpectreTestGame&)> What)
	{
		P.Do(Name, [&P, What] { FSpectreTestGame Game(*P.World().GetGameInstance()); What(Game); });
	}

	void Put(FSpectreAutopilot& P, float X, float Y, float Yaw = 0.f)
	{
		P.Do(FString::Printf(TEXT("to (%.0f, %.0f)"), X, Y), [&P, X, Y, Yaw] { P.Player().TeleportTo(FVector(X, Y, 100.0), FRotator(0.0, Yaw, 0.0)); });
		P.Wait(0.3f);
	}

	void Way(FSpectreAutopilot& P, const TArray<FVector2D>& Points) { for (const FVector2D& Point : Points) { Travel(P, Point.X, Point.Y); } }

	void SeeTo(FSpectreAutopilot& P, FName Who, FName Dialogue, const TArray<FName>& Answers = {})
	{
		Meet(P, Who);
		P.TalkTo(Who, Dialogue, Answers);
	}

	/** From the ring to the ship: who Kadr is, and what lies on the table. */
	void RingAndTable(FSpectreAutopilot& P, const TArray<FName>& Answers)
	{
		WalkInto(P, 1650.f, 0.f, TEXT("KadrRing"));
		WinFight(P, TEXT("Encounter.Mando.Kadr"));
		SeeTo(P, TEXT("Kadr"), TEXT("KadrFate"), Answers);
		ExpectDone(P, Late::Second);
		Way(P, { { 1150.f, 0.f }, { 900.f, 190.f }, { 650.f, 190.f } });
		P.UseProp(TEXT("MandoNetwork"));
		ExpectFlag(P, TEXT("Network_Seen"));
		Way(P, { { 650.f, 250.f }, { 150.f, 0.f }, { -130.f, -80.f }, { -160.f, -260.f } });
		P.UseProp(TEXT("MandoExit"), { TEXT("Leave") });
		P.AwaitMap(TEXT("L_Crossroads"));
		ExpectDone(P, Late::Puppet);
	}

	void ReadTheHouse(FSpectreAutopilot& P)
	{
		P.CheckStage(Late::Road, TEXT("Compound"));
		SeeTo(P, TEXT("MandoArmourer"), TEXT("MandoArmourer"), { TEXT("Beasts") });
		Way(P, { { -130.f, 0.f }, { 200.f, 0.f }, { 450.f, -190.f }, { 650.f, -190.f } });
		P.Shot(TEXT("Mando_House"));
		P.UseProp(TEXT("MandoOrders"));
		Way(P, { { 450.f, -190.f }, { 390.f, 330.f } });
		P.UseProp(TEXT("MandoPay"));
		Way(P, { { 650.f, 250.f }, { 950.f, 0.f }, { 950.f, -800.f } });
		P.UseProp(TEXT("MandoTapes"));
		ExpectDone(P, Late::Road);
		Way(P, { { 950.f, 0.f }, { 1150.f, 0.f } });
	}
}

SPECTRE_TEST(FSpectrePlayMandaloreTest, "Play.MandaloreThroughTheFront")
bool FSpectrePlayMandaloreTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Mandalore/L_Mandalore"), [](FSpectreTestGame& Game) { Late::FinishPathMission(Game, ESpectrePath::Jedi); });
		P.Shot(TEXT("Mando_Field"));
		P.Hear(TEXT("MandoLanding"), { TEXT("Who") });
		WinFight(P, TEXT("Encounter.Mando.Field"));
		Way(P, { { -4300.f, 0.f }, { -3700.f, 0.f } });
		SeeTo(P, TEXT("MandoSentry"), TEXT("MandoRoadPost"), { TEXT("Fight") });
		WinFight(P, TEXT("Encounter.Mando.Road"));
		P.Wait(1.5f);
		Way(P, { { -3000.f, 0.f }, { -2500.f, 0.f }, { -2400.f, 780.f } });
		P.UseProp(TEXT("MandoRoadHut"));
		Way(P, { { -2280.f, 600.f } });
		P.UseProp(TEXT("MandoRoadLever"), { TEXT("Pull") });
		P.Wait(1.5f);
		Way(P, { { -2280.f, 300.f }, { -2300.f, 0.f }, { -1900.f, 0.f } });
		SeeTo(P, TEXT("MandoSentry"), TEXT("MandoBridgePost"), { TEXT("Word") });
		ExpectFlag(P, TEXT("Mando_BridgeOpen"));
		P.Wait(1.5f);
		Way(P, { { -1500.f, -40.f }, { -950.f, 0.f }, { -700.f, 0.f } });
		ReadTheHouse(P);
		RingAndTable(P, Late::WinKadr());
		Together(P, TEXT("Kadr"));
		P.Check(TEXT("The Council is waiting"), [&P] { return P.Quests().GetStatus(Late::Chair) == ESpectreQuestStatus::Active; });
	});
}

SPECTRE_TEST(FSpectrePlayMandalorePipesTest, "Play.MandaloreUnderTheBridge")
bool FSpectrePlayMandalorePipesTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Mandalore/L_Mandalore"), [](FSpectreTestGame& Game)
		{
			Late::FinishPathMission(Game, ESpectrePath::Criminal);
			Talk(Game, TEXT("MandoLanding"));
			Late::Dispatch(Game, { TEXT("Encounter.Mando.Field") });
		});
		// Nobody has to fight at either post.
		Put(P, -4100.f, 0.f);
		P.Sneak({ { -3780.f, -200.f }, { -3600.f, -700.f } });
		P.Sneak({ { -3600.f, -1400.f }, { -3150.f, -1420.f }, { -2700.f, -1400.f }, { -2700.f, -800.f } });
		P.Shot(TEXT("Mando_Generators"));
		Way(P, { { -2500.f, 0.f }, { -2280.f, 350.f }, { -2280.f, 600.f } });
		P.UseProp(TEXT("MandoRoadLever"), { TEXT("Pull") });
		P.Wait(1.5f);
		Way(P, { { -2280.f, 300.f }, { -2300.f, 0.f }, { -1900.f, 0.f }, { -1680.f, 390.f } });
		P.UseProp(TEXT("MandoPipes"), { TEXT("Walk") });
		P.Wait(1.f);
		P.Check(TEXT("Neither post was alarmed"), [&P]
		{
			return !P.Subsystem<USpectreStorySubsystem>().HasFlag(FGameplayTag::RequestGameplayTag(TEXT("Story.Mando_RoadAlarm"))) && !P.Subsystem<USpectreStorySubsystem>().HasFlag(FGameplayTag::RequestGameplayTag(TEXT("Story.Mando_BridgeAlarm")));
		});
		ReadTheHouse(P);
		RingAndTable(P, { TEXT("Kill") });
		Alive(P, TEXT("Kadr"), false);
	});
}

SPECTRE_TEST(FSpectrePlayMandaloreBridgeTest, "Play.MandaloreOverTheBridge")
bool FSpectrePlayMandaloreBridgeTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Mandalore/L_Mandalore"), [](FSpectreTestGame& Game)
		{
			Late::FinishPathMission(Game, ESpectrePath::NewOrder);
			Talk(Game, TEXT("MandoLanding"));
			Late::Dispatch(Game, { TEXT("Encounter.Mando.Field") });
			Talk(Game, TEXT("MandoRoadLever"), { TEXT("Pull") });
		});
		Put(P, -1950.f, 0.f);
		SeeTo(P, TEXT("MandoSentry"), TEXT("MandoBridgePost"), { TEXT("Fight") });
		WinFight(P, TEXT("Encounter.Mando.Bridge"));
		P.Wait(1.5f);
		Way(P, { { -1450.f, 0.f }, { -950.f, 0.f }, { -700.f, 0.f } });
		P.CheckStage(Late::Road, TEXT("Compound"));
	});
}

// --- The old quarter ---

namespace SpectreAlignmentJourneys
{
	/** Everybody has come along, and nobody is in the active party: they are all at home. */
	void AtHome(FSpectreAutopilot& P, const TArray<FName>& Friends)
	{
		StartAt(P, TEXT("Coruscant/L_OldQuarter"), [Friends](FSpectreTestGame& Game)
		{
			Late::FinishPathMission(Game, ESpectrePath::NewOrder);
			if (Friends.Contains(TEXT("Kadr"))) { Game.Story->SpareCharacter(TEXT("Kadr"), TEXT("Mandalore")); }
			for (const FName Friend : Friends) { Game.Story->RecruitCompanion(Friend); }
			Game.Story->SetActiveParty({});
		});
	}

	void AskAtHome(FSpectreAutopilot& P, FName Who)
	{
		Put(P, -2150.f, 480.f, 90.f);
		Meet(P, Who);
		P.TalkTo(Who, FName(TEXT("Flat") + Who.ToString()), { TEXT("Trouble"), TEXT("Go") });
	}
}

SPECTRE_TEST(FSpectrePlayQuarterEastTest, "Play.OldQuarterChapelAndWarehouse")
bool FSpectrePlayQuarterEastTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		AtHome(P, { TEXT("Tovan"), TEXT("Nira"), TEXT("Sella"), TEXT("Kadr") });
		P.Shot(TEXT("Quarter_Street"));
		AskAtHome(P, TEXT("Tovan"));
		P.Shot(TEXT("Quarter_Flat"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -500.f, 0.f }, { 900.f, 0.f }, { 1000.f, 480.f }, { 1000.f, 1300.f } });
		SeeTo(P, TEXT("Ilka"), TEXT("CodeIlka"));
		Way(P, { { 620.f, 1280.f }, { 540.f, 1100.f } });
		P.UseProp(TEXT("CodeList"));
		WinFight(P, TEXT("Encounter.Old.List"));
		Way(P, { { 1000.f, 1250.f }, { 1000.f, 700.f } });
		SeeTo(P, TEXT("Bren"), TEXT("CodeBren"), { TEXT("True"), TEXT("Neither") });
		ExpectDone(P, TEXT("C1_WeightOfTheCode"));

		AskAtHome(P, TEXT("Nira"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -1400.f, 100.f }, { -1400.f, 600.f }, { -1180.f, 700.f } });
		P.UseProp(TEXT("NiraLetter"));
		Way(P, { { -1400.f, 600.f }, { -1400.f, 100.f }, { 900.f, 0.f }, { 1950.f, 0.f }, { 2140.f, 0.f } });
		WinFight(P, TEXT("Encounter.Old.Collectors"));
		SeeTo(P, TEXT("Nira"), TEXT("NiraDecide"), { TEXT("Independent") });
		ExpectDone(P, TEXT("C3_SithWithoutMaster"));

		AskAtHome(P, TEXT("Sella"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -1400.f, 100.f }, { -1400.f, 650.f } });
		SeeTo(P, TEXT("Slate"), TEXT("PawnSlate"), { TEXT("Who") });
		Way(P, { { -1400.f, 600.f }, { -1400.f, 100.f }, { 900.f, 0.f }, { 1950.f, 0.f }, { 2140.f, 0.f } });
		WinFight(P, TEXT("Encounter.Old.Crew"));
		SeeTo(P, TEXT("Sella"), TEXT("SellaDecide"), { TEXT("Burn") });
		ExpectDone(P, TEXT("C5_DebtInTheDark"));

		AskAtHome(P, TEXT("Kadr"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -550.f, 0.f }, { -550.f, -600.f } });
		SeeTo(P, TEXT("Dral"), TEXT("ClansDral"));
		Way(P, { { -550.f, -600.f }, { -550.f, 0.f }, { 900.f, 0.f }, { 1950.f, 0.f }, { 2140.f, 0.f } });
		WinFight(P, TEXT("Encounter.Old.Sellers"));
		SeeTo(P, TEXT("Kadr"), TEXT("ClansDecide"), { TEXT("Apart") });
		ExpectDone(P, TEXT("C9_NoOnesCommand"));
	});
}

SPECTRE_TEST(FSpectrePlayQuarterSouthTest, "Play.OldQuarterRelayBarAndYard")
bool FSpectrePlayQuarterSouthTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		AtHome(P, { TEXT("Aren"), TEXT("Juno"), TEXT("Brakk"), TEXT("Mira") });
		AskAtHome(P, TEXT("Aren"));
		P.Wait(1.5f);
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -1350.f, 0.f }, { -1350.f, -700.f } });
		for (const FName Reel : { FName(TEXT("ChainReelOne")), FName(TEXT("ChainReelTwo")), FName(TEXT("ChainReelThree")) })
		{
			P.Add(TEXT("walk to ") + Reel.ToString(), [&P, Reel, Bot = MakeShared<FSpectreFighterBot>(P)](float)
			{
				for (TActorIterator<ASpectreInteractableProp> It(&P.World()); It; ++It)
				{
					if (It->DialogueId == Reel) { return Bot->Travel(FVector2D(It->GetComponentsBoundingBox().GetCenter()) + FVector2D(0.0, 110.0), FApp::GetDeltaTime()); }
				}
				return false;
			});
			P.UseProp(Reel);
		}
		Way(P, { { -1350.f, -500.f }, { -1350.f, -150.f } });
		WinFight(P, TEXT("Encounter.Old.Relay"));
		Way(P, { { -1350.f, -100.f }, { -1350.f, -500.f } });
		SeeTo(P, TEXT("Aren"), TEXT("ChainDecide"), { TEXT("Senate") });
		ExpectDone(P, TEXT("C4_CivilianChain"));

		AskAtHome(P, TEXT("Juno"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -550.f, 0.f }, { -550.f, -600.f } });
		P.Shot(TEXT("Quarter_Bar"));
		SeeTo(P, TEXT("Teck"), TEXT("FlightTeck"), { TEXT("Sent") });
		Way(P, { { -560.f, -850.f }, { -520.f, -1090.f } });
		P.UseProp(TEXT("FlightPhoto"));
		WinFight(P, TEXT("Encounter.Old.Squadron"));
		SeeTo(P, TEXT("Juno"), TEXT("FlightDecide"), { TEXT("Unnamed") });
		ExpectDone(P, TEXT("C7_FlightPlan"));

		AskAtHome(P, TEXT("Brakk"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { 500.f, 0.f }, { 500.f, -600.f }, { 560.f, -990.f } });
		P.UseProp(TEXT("RelicRunes"));
		WinFight(P, TEXT("Encounter.Old.Hunters"));
		SeeTo(P, TEXT("Brakk"), TEXT("RelicDecide"), { TEXT("Return") });
		ExpectDone(P, TEXT("C8_LastContract"));

		AskAtHome(P, TEXT("Mira"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -2100.f, -550.f } });
		P.Shot(TEXT("Quarter_Clinic"));
		for (const FName Patient : { FName(TEXT("PatientSilent")), FName(TEXT("PatientYoung")), FName(TEXT("PatientOld")) }) { SeeTo(P, Patient, Patient); }
		Way(P, { { -2050.f, -620.f }, { -1850.f, -900.f }, { -1850.f, -1230.f } });
		P.UseProp(TEXT("UncountedReports"));
		SeeTo(P, TEXT("Mira"), TEXT("UncountedDecide"), { TEXT("Publish") });
		ExpectDone(P, TEXT("C2_TheUncounted"));
	});
}

SPECTRE_TEST(FSpectrePlayQuarterStreetTest, "Play.OldQuarterStreetAndPrint")
bool FSpectrePlayQuarterStreetTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		AtHome(P, { TEXT("Raxen"), TEXT("Elo") });
		AskAtHome(P, TEXT("Raxen"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 0.f }, { -1000.f, -200.f } });
		P.UseSwitch(TEXT("Safehouse.BoxFound"));
		Way(P, { { 200.f, 230.f } });
		P.UseSwitch(TEXT("Safehouse.BoxFound"));
		Way(P, { { 900.f, 0.f }, { 1710.f, -230.f } });
		P.UseSwitch(TEXT("Safehouse.BoxFound"));
		WinFight(P, TEXT("Encounter.Old.Trackers"));
		SeeTo(P, TEXT("Raxen"), TEXT("RaxenDecide"), { TEXT("Turn") });
		ExpectDone(P, TEXT("C6_LastSafehouse"));

		AskAtHome(P, TEXT("Elo"));
		Way(P, { { -2150.f, 480.f }, { -2150.f, 100.f }, { -650.f, 100.f }, { -650.f, 650.f }, { -580.f, 890.f } });
		P.UseProp(TEXT("BeliefOld"));
		Travel(P, -380.f, 890.f);
		P.UseProp(TEXT("BeliefNew"));
		SeeTo(P, TEXT("Jorad"), TEXT("BeliefJorad"), { TEXT("Open") });
		ExpectDone(P, TEXT("C10_ShapeOfBelief"));
	});
}

SPECTRE_TEST(FSpectrePlayRecruitsTest, "Play.BandagesHornAndCandle")
bool FSpectrePlayRecruitsTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_TempleWorkshop"), [](FSpectreTestGame& Game)
		{
			SpectreCommitmentTests::ReachEvidence(Game);
			SpectreCommitmentTests::Join(Game, ESpectreFaction::NewOrder);
		});
		Travel(P, -300.f, 0.f);
		SeeTo(P, TEXT("Mira"), TEXT("MiraTemple"), { TEXT("Need"), TEXT("Accept") });
		Travel(P, -430.f, 220.f);
		P.UseSwitch(TEXT("Mira.CrateTaken"));
		Travel(P, 400.f, -170.f);
		P.UseSwitch(TEXT("Mira.CrateTaken"));
		Travel(P, 410.f, -290.f);
		P.UseSwitch(TEXT("Mira.CrateTaken"));
		ExpectFlag(P, TEXT("Mira_CratesTaken"));
		P.Jump(TEXT("L_LowerLevels"));
		Put(P, 2800.f, -1250.f, 180.f);
		SeeTo(P, TEXT("Brakk"), TEXT("BrakkPit"), { TEXT("Hunting"), TEXT("Horn"), TEXT("Accept") });
		P.Jump(TEXT("Coruscant/L_OldQuarter"));
		Way(P, { { -2150.f, 0.f }, { -2100.f, -500.f } });
		SeeTo(P, TEXT("Mira"), TEXT("MiraClinic"), { TEXT("Join") });
		Together(P, TEXT("Mira"));
		Way(P, { { -2100.f, -500.f }, { -2100.f, 0.f }, { -1400.f, 100.f }, { -1400.f, 650.f } });
		SeeTo(P, TEXT("Slate"), TEXT("PawnSlate"), { TEXT("Horn"), TEXT("Threaten") });
		WinFight(P, TEXT("Encounter.Old.Pawn"));
		Way(P, { { -1400.f, 100.f }, { -1400.f, 550.f }, { -1190.f, 520.f } });
		P.UseProp(TEXT("PawnHorn"));
		ExpectFlag(P, TEXT("Horn_Stolen"));
		Way(P, { { -1400.f, 550.f }, { -1400.f, 100.f }, { -650.f, 100.f }, { -650.f, 600.f } });
		SeeTo(P, TEXT("Elo"), TEXT("EloPrint"), { TEXT("Need"), TEXT("Who"), TEXT("Accept") });
		Way(P, { { -650.f, 600.f }, { -650.f, 100.f }, { 900.f, 0.f }, { 1000.f, 250.f } });
		P.Sneak({ { 1000.f, 470.f }, { 1500.f, 520.f }, { 1505.f, 800.f } });
		P.UseProp(TEXT("EloCandle"), { TEXT("Take") });
		P.Sneak({ { 1500.f, 520.f }, { 1000.f, 470.f }, { 1000.f, 250.f } });
		Way(P, { { 900.f, 0.f }, { -650.f, 100.f }, { -650.f, 600.f } });
		SeeTo(P, TEXT("Elo"), TEXT("EloPrint"), { TEXT("Join") });
		Together(P, TEXT("Elo"));
		P.Jump(TEXT("L_LowerLevels"));
		Put(P, 2800.f, -1250.f, 180.f);
		SeeTo(P, TEXT("Brakk"), TEXT("BrakkPit"), { TEXT("Stop"), TEXT("Come"), TEXT("Thank"), TEXT("Money") });
		ExpectDone(P, TEXT("C0_TheHorn"));
	});
}

// --- Jedi ---

SPECTRE_TEST(FSpectrePlayDamTest, "Play.TheDamAtOrval")
bool FSpectrePlayDamTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_CouncilChamber"), [](FSpectreTestGame& Game) { Late::ReachEndgame(Game, ESpectrePath::Jedi); });
		P.WalkPath({ { -300.f, 0.f }, { 300.f, 0.f }, { 1180.f, 80.f } });
		P.TalkTo(TEXT("CouncilMaster"), TEXT("ChairReport"), { TEXT("Hand"), TEXT("Go") });
		P.Jump(TEXT("Republic/L_OrvalDam"));
		P.Shot(TEXT("Dam_Shore"));
		SeeTo(P, TEXT("RepublicCaptain"), TEXT("DamCaptain"), { TEXT("Tap"), TEXT("Go") });
		Travel(P, -2600.f, 0.f);
		WinFight(P, TEXT("Encounter.Dam.Shore"));
		P.Wait(1.5f);
		Way(P, { { -800.f, 0.f }, { -400.f, 0.f }, { 200.f, 0.f } });
		P.UseProp(TEXT("DamLevers"), { TEXT("Rescue") });
		ExpectFlag(P, TEXT("Dam_Rescued"));
		Way(P, { { -20.f, 300.f }, { -20.f, 470.f } });
		P.UseSwitch(TEXT("Dam.ToGallery"));
		P.Wait(1.f);
		WinFight(P, TEXT("Encounter.Dam.Gallery"));
		P.Shot(TEXT("Dam_Gallery"));
		SeeTo(P, TEXT("RepublicCaptain"), TEXT("DamGallery"), { TEXT("Home") });
		Way(P, { { -200.f, 3420.f }, { -480.f, 3300.f } });
		P.UseSwitch(TEXT("Dam.ToControl"));
		P.Wait(1.f);
		Way(P, { { -200.f, 0.f }, { -700.f, 0.f }, { -900.f, 0.f } });
		WinFight(P, TEXT("Encounter.Dam.Commander"));
		P.CheckStage(Late::Chair, TEXT("Officer"));
		Way(P, { { -2800.f, 300.f }, { -3330.f, 440.f } });
		P.UseProp(TEXT("DamExit"), { TEXT("Leave") });
		P.AwaitMap(TEXT("L_TempleHalls"));
	});
}

SPECTRE_TEST(FSpectrePlayChairTest, "Play.TheEmptyChair")
bool FSpectrePlayChairTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Coruscant/L_TempleHalls"), [](FSpectreTestGame& Game) { Late::ReachEndgame(Game, ESpectrePath::Jedi); Late::TakeTheDam(Game, TEXT("Rescue")); });
		P.Shot(TEXT("Temple_Front"));
		Way(P, { { -1800.f, -40.f }, { -1200.f, 0.f }, { -600.f, 0.f }, { -100.f, 0.f } });
		SeeTo(P, TEXT("Selan"), TEXT("HallSelan"), { TEXT("List"), TEXT("Stop"), TEXT("Trial") });
		WinFight(P, TEXT("Encounter.Chair.Selan"));
		SeeTo(P, TEXT("Selan"), TEXT("HallSelanJudged"), { TEXT("Write") });
		P.CheckStage(Late::Chair, TEXT("Masters"));
		P.Wait(1.5f);
		Way(P, { { 800.f, 0.f }, { 1200.f, 0.f } });
		SeeTo(P, TEXT("Bren"), TEXT("MasterBren"), { TEXT("Why"), TEXT("Again"), TEXT("Truth") });
		SeeTo(P, TEXT("Dane"), TEXT("MasterDane"), { TEXT("Yes"), TEXT("Back"), TEXT("Nineteen") });
		Way(P, { { 2150.f, 0.f }, { 2500.f, 0.f } });
		P.Shot(TEXT("Temple_Chamber"));
		SeeTo(P, TEXT("Toll"), TEXT("MasterToll"), { TEXT("Ask"), TEXT("You") });
		Way(P, { { 3000.f, 0.f }, { 3420.f, 60.f } });
		P.TalkTo(TEXT("CouncilMaster"), TEXT("ChairSeat"), { TEXT("Sit") });
		ExpectDone(P, Late::Chair);
		ExpectFlag(P, TEXT("Jedi_Grandmaster"));
	});
}

SPECTRE_TEST(FSpectrePlaySiegeTempleTest, "Play.TheSiegeOfTheTemple")
bool FSpectrePlaySiegeTempleTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_DelegationHall"), [](FSpectreTestGame& Game) { Late::ReachEndgame(Game, ESpectrePath::Jedi, true); });
		P.WalkPath({ { -350.f, -160.f }, { -210.f, -240.f }, { 80.f, -340.f } });
		P.TalkTo(TEXT("Elira"), TEXT("ThorneWarrant"), { TEXT("Read"), TEXT("Ready") });
		P.Jump(TEXT("Coruscant/L_TempleHalls"));
		SeeTo(P, TEXT("SenateOfficer"), TEXT("SiegeOfficer"), { TEXT("Read") });
		WinFight(P, TEXT("Encounter.Siege.Steps"));
		P.Wait(1.5f);
		Way(P, { { -1500.f, -100.f }, { -1200.f, 0.f }, { -900.f, 0.f } });
		WinFight(P, TEXT("Encounter.Siege.Hall"));
		Way(P, { { 600.f, -300.f }, { 600.f, -850.f } });
		SeeTo(P, TEXT("JuniorPadawan"), TEXT("SiegeChildren"), { TEXT("Out") });
		ExpectFlag(P, TEXT("Siege_PadawansOut"));
		P.Shot(TEXT("Siege_Barricade"));
		P.Wait(1.5f);
		Way(P, { { 600.f, -300.f }, { 750.f, 0.f }, { 1100.f, 0.f } });
		WinFight(P, TEXT("Encounter.Siege.Selan"));
		P.Wait(1.5f);
		Way(P, { { 2150.f, 0.f }, { 2500.f, 0.f }, { 3200.f, 0.f } });
		SeeTo(P, TEXT("Rhyne"), TEXT("SiegeRhyne"), { TEXT("Warrant"), TEXT("Put") });
		WinFight(P, TEXT("Encounter.Siege.Rhyne"));
		Alive(P, SpectreCharacters::Rhyne, true);
		SeeTo(P, TEXT("Rhyne"), TEXT("SiegeRhyneFallen"), { TEXT("Healer") });
		Alive(P, SpectreCharacters::Rhyne, false);
		SeeTo(P, TEXT("Elira"), TEXT("SiegeThorne"), { TEXT("Now"), TEXT("Good") });
		ExpectDone(P, Late::Siege);
	});
}

// --- Sith ---

SPECTRE_TEST(FSpectrePlayCourtTest, "Play.TheEmperorsRivals")
bool FSpectrePlayCourtTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Korriban/L_DarkCourt"), [](FSpectreTestGame& Game) { Late::ReachEndgame(Game, ESpectrePath::Sith); });
		P.Shot(TEXT("Court_Lower"));
		Way(P, { { -1000.f, 0.f }, { -300.f, 0.f }, { 1200.f, 0.f } });
		SeeTo(P, TEXT("Malivar"), TEXT("CourtMalivarReport"));
		Way(P, { { 500.f, 0.f }, { -700.f, 0.f }, { -1900.f, -350.f } });
		SeeTo(P, TEXT("Raxus"), TEXT("CourtRaxus"), { TEXT("Duel") });
		WinFight(P, TEXT("Encounter.Court.Raxus"));
		P.Hear(TEXT("CourtRaxusFallen"));
		Alive(P, TEXT("Raxus"), false);
		Way(P, { { -1550.f, 350.f } });
		SeeTo(P, TEXT("Morrow"), TEXT("CourtMorrow"), { TEXT("Orders"), TEXT("One") });
		Way(P, { { -1800.f, 250.f }, { -2150.f, 350.f } });
		SeeTo(P, TEXT("Vane"), TEXT("CourtVane"), { TEXT("Boy"), TEXT("Sorry"), TEXT("Eleven") });
		Way(P, { { -1200.f, -300.f }, { -1200.f, -700.f }, { -1200.f, -1000.f } });
		WinFight(P, TEXT("Encounter.Court.Trial"));
		Way(P, { { -1200.f, -1970.f } });
		P.UseProp(TEXT("CourtTable"), { TEXT("Korriban") });
		P.Wait(1.5f);
		Way(P, { { -1200.f, -1000.f }, { -1200.f, 700.f }, { -1200.f, 1000.f }, { -1200.f, 1650.f } });
		P.Shot(TEXT("Court_Stair"));
		SeeTo(P, TEXT("Rhyne"), TEXT("CourtRhyne"), { TEXT("Fight") });
		WinFight(P, TEXT("Encounter.Court.Rhyne"));
		Alive(P, SpectreCharacters::Rhyne, false);
		P.CheckStage(Late::Shadow, TEXT("Teacher"));
	});
}

SPECTRE_TEST(FSpectrePlayThroneTest, "Play.TheEmperorsChair")
bool FSpectrePlayThroneTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Korriban/L_DarkCourt"), [](FSpectreTestGame& Game)
		{
			Late::ReachEndgame(Game, ESpectrePath::Sith);
			Talk(Game, TEXT("CourtMalivarReport"));
			Talk(Game, TEXT("CourtRaxus"), { TEXT("Cells"), TEXT("Red"), TEXT("Expose") });
			Talk(Game, TEXT("CourtMorrow"), { TEXT("Orders"), TEXT("One") });
			Late::Dispatch(Game, { TEXT("Encounter.Court.Trial") });
			Talk(Game, TEXT("CourtTable"), { TEXT("Korriban") });
			Talk(Game, TEXT("CourtRhyne"), { TEXT("Fight") });
			Late::Dispatch(Game, { TEXT("Encounter.Court.Rhyne") });
		});
		Way(P, { { -2400.f, 0.f }, { -2400.f, 700.f }, { -2400.f, 1050.f } });
		SeeTo(P, TEXT("Vorun"), TEXT("CourtVorun"), { TEXT("Duel") });
		WinFight(P, TEXT("Encounter.Court.Vorun"));
		P.Hear(TEXT("CourtVorunFallen"));
		Way(P, { { -2400.f, 1050.f }, { -2400.f, 700.f }, { -2600.f, 300.f }, { -2300.f, 0.f }, { -1050.f, 0.f } });
		SeeTo(P, TEXT("Shyrra"), TEXT("CourtShyrra"), { TEXT("Duel") });
		WinFight(P, TEXT("Encounter.Court.Shyrra"));
		P.Hear(TEXT("CourtShyrraFallen"));
		P.Wait(1.5f);
		Way(P, { { -750.f, 0.f }, { -300.f, 0.f }, { 1200.f, 0.f } });
		SeeTo(P, TEXT("Malivar"), TEXT("CourtThrone"), { TEXT("Alone"), TEXT("Yes") });
		WinFight(P, TEXT("Encounter.Court.Malivar"));
		WinFight(P, TEXT("Encounter.Court.Storm"));
		P.Shot(TEXT("Court_Storm"));
		Alive(P, SpectreCharacters::Malivar, true);
		Way(P, { { 1300.f, 0.f }, { 1640.f, 0.f } });
		P.UseProp(TEXT("CourtThroneTaken"), { TEXT("Sit") });
		Alive(P, SpectreCharacters::Malivar, false);
		ExpectDone(P, Late::Shadow);
	});
}

// --- New Order ---

namespace SpectreAlignmentJourneys
{
	bool PlayTheNight(FAutomationTestBase& Test, const FString& Level, ESpectreBaseWorld Place, bool bManyFriends)
	{
		return LaunchJourney(Test, [Level, Place, bManyFriends](FSpectreAutopilot& P)
		{
			StartAt(P, TEXT("NewOrder/") + Level, [Place](FSpectreTestGame& Game)
			{
				Late::ReachEndgame(Game, ESpectrePath::NewOrder);
				FSpectreStoryState State = Game.State();
				State.NewOrder.BaseWorld = Place;
				Game.Story->RestoreState(State);
			});
			Way(P, { { 0.f, -800.f }, { 0.f, -300.f }, { 40.f, 60.f } });
			P.TalkTo(TEXT("Jorad"), TEXT("WayJorad"), { TEXT("Tell"), TEXT("Do") });
			P.CheckStage(Late::Way, TEXT("Build"));
			const TArray<FName> Answers = bManyFriends ? TArray<FName>{ TEXT("Open"), TEXT("Elected"), TEXT("Neutral"), TEXT("Shared"), TEXT("Internal") } : TArray<FName>{ TEXT("Controlled"), TEXT("Founder"), TEXT("Intervene"), TEXT("Restricted"), TEXT("Civilian") };
			for (const TPair<FName, FName>& Question : { TPair<FName, FName>(TEXT("GateMother"), TEXT("WayAskDoor")), TPair<FName, FName>(TEXT("Adjutant"), TEXT("WayAskLead")), TPair<FName, FName>(TEXT("Refugee"), TEXT("WayAskWar")), TPair<FName, FName>(TEXT("YoungScholar"), TEXT("WayAskBooks")), TPair<FName, FName>(TEXT("VillageElder"), TEXT("WayAskWatch")) })
			{
				Travel(P, 0.f, -60.f);
				SeeTo(P, Question.Key, Question.Value, Answers);
			}
			Way(P, { { 0.f, -100.f }, { 0.f, 262.f } });
			for (const FName Work : bManyFriends ? TArray<FName>{ TEXT("Training"), TEXT("Dormitory"), TEXT("Archive"), TEXT("Hangar"), TEXT("Embassy") } : TArray<FName>{ TEXT("Archive"), TEXT("Embassy"), TEXT("Hall"), TEXT("Dormitory") }) { P.UseProp(TEXT("WayWorks"), { Work, TEXT("Leave") }); }
			for (const FName Answer : Answers) { ExpectFlag(P, TEXT("Way_") + Answer.ToString()); }
			if (!bManyFriends) { ExpectFlag(P, TEXT("Built_Hall")); ExpectFlag(P, TEXT("Built_Dormitory")); }
			ExpectFlag(P, TEXT("Built_Archive"));
			ExpectFlag(P, TEXT("Built_Embassy"));
			P.Wait(1.f);
			Way(P, { { 0.f, -50.f }, { 600.f, 0.f }, { 1100.f, 0.f }, { 2100.f, -200.f }, { 2270.f, -380.f }, { 2270.f, -650.f } });
			P.Shot(TEXT("Way_Grounds"));
			for (const TPair<FName, FName>& Newcomer : { TPair<FName, FName>(TEXT("HaleOrin"), TEXT("WayRecruitJedi")), TPair<FName, FName>(TEXT("NanPerrit"), TEXT("WayRecruitHermit")), TPair<FName, FName>(TEXT("VesKarr"), TEXT("WayRecruitSith")), TPair<FName, FName>(TEXT("Nara"), TEXT("WayRecruitEnvoy")), TPair<FName, FName>(TEXT("CollAmbry"), TEXT("WayRecruitPilot")) })
			{
				Travel(P, 1420.f, -1200.f);
				SeeTo(P, Newcomer.Key, Newcomer.Value, { TEXT("Yes"), TEXT("Later") });
			}
			ExpectFlag(P, TEXT("Mentor_Hermit"));
			ExpectFlag(P, TEXT("Staff_Envoy"));
			ExpectFlag(P, bManyFriends ? TEXT("Way_Internal") : TEXT("Way_Civilian"));
			ExpectFlag(P, bManyFriends ? TEXT("Way_Shared") : TEXT("Way_Restricted"));
			P.CheckStage(Late::Way, TEXT("Learn"));
			if (bManyFriends)
			{
				// What the rooms and the mentors are for.
				Travel(P, 1700.f, -830.f);
				P.Do(TEXT("the teachings"), [&P] { P.Controller().OpenTeachings(); });
				P.CheckPanel(TEXT("Teachings"));
				P.Shot(TEXT("Way_Teachings"));
				P.ClickButton(TEXT("Learn it"));
				P.ClickButton(TEXT("Learn it"));
				P.Check(TEXT("Two teachings"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().Teachings.Num() == 2; });
				P.LeavePanel();
			}
			Way(P, { { 2200.f, -900.f }, { 2270.f, -650.f }, { 2270.f, -380.f }, { 2100.f, -200.f }, { 1100.f, 0.f }, { 600.f, 0.f }, { 40.f, 60.f } });
			P.TalkTo(TEXT("Jorad"), TEXT("WayJorad"), { TEXT("Ready"), TEXT("Later") });
			P.TalkTo(TEXT("Jorad"), TEXT("WayJorad"), { TEXT("Later") });
			P.CheckStage(Late::Way, TEXT("Alarm"));
			Way(P, { { -600.f, 0.f }, { -1100.f, 0.f } });
			WinFight(P, TEXT("Encounter.Way.Court"));
			Way(P, { { -1100.f, 0.f }, { -600.f, 0.f }, { 600.f, 0.f }, { 1100.f, 0.f }, { 2100.f, -200.f }, { 2270.f, -380.f }, { 2270.f, -650.f }, { 2300.f, -1230.f } });
			P.UseProp(TEXT("WayLift"), { TEXT("Fly") });
			P.AwaitMap(TEXT("L_SecondPage"));
			P.Hear(TEXT("WayOrbitArrival"));
			P.Shot(TEXT("Way_Orbit"));
			P.WalkPath({ { 0.f, -500.f }, { 0.f, -80.f } });
			ClearTheSky(P);
			P.WalkPath({ { 0.f, -500.f }, { 0.f, -970.f } });
			P.UseProp(TEXT("WayDown"), { TEXT("Bothawui"), TEXT("Ryloth"), TEXT("OrdMantell") });
			P.AwaitMap(Level);
			Way(P, { { 0.f, -800.f }, { 0.f, -300.f }, { -150.f, 0.f } });
			SeeTo(P, TEXT("Dane"), TEXT("WayLeaders"), { TEXT("Together"), TEXT("Table") });
			WinFight(P, TEXT("Encounter.Way.Leaders"));
			Travel(P, 40.f, 60.f);
			P.TalkTo(TEXT("Jorad"), TEXT("WayJorad"), { TEXT("Count"), TEXT("Vote"), TEXT("Sign") });
			ExpectDone(P, Late::Way);
			ExpectFlag(P, TEXT("NewOrder_BaseDefended"));
		});
	}
}

SPECTRE_TEST(FSpectrePlayWayRylothTest, "Play.ADifferentWayWithFriends")
bool FSpectrePlayWayRylothTest::RunTest(const FString&) { return SpectreAlignmentJourneys::PlayTheNight(*this, TEXT("L_TempleRyloth"), ESpectreBaseWorld::Ryloth, true); }

SPECTRE_TEST(FSpectrePlayWayBothawuiTest, "Play.ADifferentWayAlone")
bool FSpectrePlayWayBothawuiTest::RunTest(const FString&) { return SpectreAlignmentJourneys::PlayTheNight(*this, TEXT("L_TempleBothawui"), ESpectreBaseWorld::Bothawui, false); }

// --- The Gilded Fang ---

namespace SpectreAlignmentJourneys
{
	bool PlayTheHouse(FAutomationTestBase& Test, bool bShown)
	{
		return LaunchJourney(Test, [bShown](FSpectreAutopilot& P)
		{
			StartAt(P, TEXT("Coruscant/L_FangHouse"), [](FSpectreTestGame& Game) { Late::ReachEndgame(Game, ESpectrePath::Criminal); });
			P.Shot(TEXT("Fang_Landing"));
			Way(P, { { -1600.f, 0.f }, { -1000.f, 0.f }, { 350.f, -60.f } });
			SeeTo(P, TEXT("Vorga"), TEXT("BossVorgaReport"), { TEXT("Mandalore"), TEXT("Cellar") });
			WinFight(P, TEXT("Encounter.Boss.Raid"));
			Way(P, { { -500.f, -600.f }, { -500.f, -900.f } });
			WinFight(P, TEXT("Encounter.Boss.Stairs"));
			P.CheckStage(Late::Boss, TEXT("Study"));
			P.Wait(1.5f);
			Way(P, { { -500.f, -600.f }, { -700.f, 200.f }, { -900.f, 650.f }, { -900.f, 1000.f }, { -1050.f, 1260.f } });
			P.UseProp(TEXT("BossStudyLetter"), { TEXT("Read") });
			Way(P, { { -1000.f, 1500.f }, { -920.f, 1585.f }, { -750.f, 1585.f } });
			P.UseProp(TEXT("BossStudyDesk"), { TEXT("Open") });
			P.CheckStage(Late::Boss, TEXT("Turn"));
			P.Wait(1.f);
			Way(P, { { -950.f, 1570.f }, { -1000.f, 1400.f }, { -900.f, 1000.f }, { -900.f, 650.f }, { -700.f, 200.f } });
			if (bShown)
			{
				SeeTo(P, TEXT("Odo"), TEXT("BossOdo"), { TEXT("Show") });
				Way(P, { { -500.f, 0.f }, { -500.f, -600.f }, { -500.f, -950.f } });
				SeeTo(P, TEXT("Quill"), TEXT("BossQuill"), { TEXT("Show") });
				Way(P, { { -500.f, -950.f }, { -500.f, -600.f } });
			}
			Way(P, { { 0.f, 200.f }, { 200.f, 600.f }, { 200.f, 1000.f }, { 260.f, 1140.f } });
			P.UseProp(TEXT("BossCounting"), { TEXT("Families") });
			Way(P, { { 200.f, 1000.f }, { 200.f, 600.f }, { 350.f, -60.f } });
			SeeTo(P, TEXT("Vorga"), TEXT("BossVorgaFace"));
			WinFight(P, TEXT("Encounter.Boss.Vorga"));
			P.Shot(TEXT("Fang_Pen"));
			Alive(P, SpectreCharacters::Vorga, false);
			SeeTo(P, TEXT("Quill"), TEXT("BossHeirs"), { TEXT("Accept"), TEXT("Fight") });
			if (!bShown) { WinFight(P, TEXT("Encounter.Boss.Lieutenants")); }
			Way(P, { { 500.f, -60.f }, { 680.f, -65.f } });
			P.UseProp(TEXT("BossChair"), { TEXT("Disciplined") });
			ExpectDone(P, Late::Boss);
			ExpectFlag(P, TEXT("Fang_LieutenantsAccepted"), bShown);
		});
	}
}

SPECTRE_TEST(FSpectrePlayHouseTest, "Play.TheHouseOnTheCanal")
bool FSpectrePlayHouseTest::RunTest(const FString&) { return SpectreAlignmentJourneys::PlayTheHouse(*this, true); }

SPECTRE_TEST(FSpectrePlayHouseBrawlTest, "Play.TheHouseTheOldWay")
bool FSpectrePlayHouseBrawlTest::RunTest(const FString&) { return SpectreAlignmentJourneys::PlayTheHouse(*this, false); }

// --- The hunter ---

namespace SpectreAlignmentJourneys
{
	/** Until the steam has just stopped, when there is time to pass. */
	void AwaitGap(FSpectreAutopilot& P)
	{
		P.Add(TEXT("wait for the steam"), [&P, bWasLive = MakeShared<bool>(false)](float)
		{
			bool bLive = false;
			for (TActorIterator<ASpectreHazard> It(&P.World()); It; ++It) { bLive |= It->IsLive(); }
			const bool bNow = *bWasLive && !bLive;
			*bWasLive = bLive;
			return bNow;
		}, 15.f);
	}

	bool PlayThePost(FAutomationTestBase& Test, bool bInTime)
	{
		return LaunchJourney(Test, [bInTime](FSpectreAutopilot& P)
		{
			StartAt(P, TEXT("L_Crossroads"), [](FSpectreTestGame& Game) { Late::ReachEndgame(Game, ESpectrePath::BountyHunter); });
			P.WalkTo(330.f, -760.f);
			P.UseProp(TEXT("DeadRegister"), { TEXT("Names"), TEXT("Take") });
			P.Jump(TEXT("Hunter/L_ListeningPost"));
			P.Shot(TEXT("Post_Ice"));
			Way(P, { { -1500.f, 0.f }, { -1100.f, 0.f }, { -750.f, 270.f } });
			P.UseProp(TEXT("PostTalven"), { TEXT("Hold") });
			if (bInTime)
			{
				Way(P, { { -450.f, 0.f }, { -180.f, 0.f }, { -180.f, 600.f }, { 500.f, 600.f } });
				AwaitGap(P);
				Way(P, { { 1080.f, 600.f }, { 1200.f, 600.f } });
				P.UseProp(TEXT("PostJammer"));
			}
			else
			{
				P.Do(TEXT("the time runs out"), [&P] { for (TActorIterator<ASpectreCountdown> It(&P.World()); It; ++It) { It->Seconds = 1.f; } });
				P.Hear(TEXT("PostTooLate"));
			}
			Alive(P, TEXT("Rusk"), bInTime);
			P.CheckStage(Late::Squadron, TEXT("Power"));
			if (bInTime) { Way(P, { { 1000.f, 600.f } }); AwaitGap(P); }
			else { Way(P, { { -450.f, 0.f }, { -180.f, 0.f }, { -180.f, 600.f } }); }
			Way(P, { { 450.f, 600.f }, { 90.f, 730.f } });
			P.UseSwitch(TEXT("Post.GeneratorOn"));
			Way(P, { { -180.f, 600.f }, { -180.f, -600.f }, { 90.f, -730.f } });
			P.UseSwitch(TEXT("Post.GeneratorOn"));
			P.Wait(1.5f);
			Way(P, { { 700.f, -600.f }, { 1000.f, -600.f } });
			WinFight(P, TEXT("Encounter.Post.Team"));
			SeeTo(P, TEXT("Varko"), TEXT("PostVarko"));
			WinFight(P, TEXT("Encounter.Post.Varko"));
			SeeTo(P, TEXT("Varko"), TEXT("PostVarkoFate"), { bInTime ? FName(TEXT("Capture")) : FName(TEXT("Kill")) });
			ExpectDone(P, Late::Squadron);
		});
	}
}

SPECTRE_TEST(FSpectrePlayPostTest, "Play.TheListeningPost")
bool FSpectrePlayPostTest::RunTest(const FString&) { return SpectreAlignmentJourneys::PlayThePost(*this, true); }

SPECTRE_TEST(FSpectrePlayPostLateTest, "Play.TooLateAtTheListeningPost")
bool FSpectrePlayPostLateTest::RunTest(const FString&) { return SpectreAlignmentJourneys::PlayThePost(*this, false); }

SPECTRE_TEST(FSpectrePlayScrapTest, "Play.TheScrapyardOnTell")
bool FSpectrePlayScrapTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_Scrapyard"), [](FSpectreTestGame& Game)
		{
			Late::ReachEndgame(Game, ESpectrePath::BountyHunter);
			Late::SmuggleFriends(Game, { TEXT("Tovan"), TEXT("Mira") });
			Talk(Game, TEXT("DeadRegister"), { TEXT("Names"), TEXT("Take") });
			Late::Dispatch(Game, { TEXT("Post.Arrived") });
			Talk(Game, TEXT("PostJammer"));
			Late::Dispatch(Game, { TEXT("Post.GeneratorOn"), TEXT("Post.GeneratorOn"), TEXT("Encounter.Post.Team") });
			Talk(Game, TEXT("PostVarko"));
			Late::Dispatch(Game, { TEXT("Encounter.Post.Varko") });
			Talk(Game, TEXT("PostVarkoFate"), { TEXT("Kill") });
		});
		P.Shot(TEXT("Scrap_Yard"));
		P.Add(TEXT("walk up to the pilot"), [&P, Bot = MakeShared<FSpectreFighterBot>(P)](float) { return Bot->Travel(FVector2D(-1500.0, 60.0), FApp::GetDeltaTime()); }, 40.f);
		P.Talk(TEXT("ScrapPilot"), [&P]() -> AActor* { for (TActorIterator<ASpectreNPC> It(&P.World()); It; ++It) { if (!It->IsHidden() && It->CanInteract()) { return *It; } } return nullptr; });
		Way(P, { { -1100.f, 0.f }, { -880.f, -60.f } });
		P.UseSwitch(TEXT("Scrap.EchoFound"));
		Way(P, { { -600.f, 100.f }, { -350.f, 230.f } });
		P.UseSwitch(TEXT("Scrap.EchoFound"));
		Way(P, { { 0.f, 100.f }, { 300.f, -60.f } });
		P.UseSwitch(TEXT("Scrap.EchoFound"));
		P.Wait(1.5f);
		Way(P, { { 600.f, 0.f }, { 900.f, 0.f } });
		WinFight(P, TEXT("Encounter.Scrap.Crew"));
		SeeTo(P, TEXT("Kell"), TEXT("ScrapKell"), { TEXT("Wave") });
		WinFight(P, TEXT("Encounter.Scrap.Kell"));
		SeeTo(P, TEXT("Kell"), TEXT("ScrapKellFate"), { TEXT("Kill") });
		Tell(P, TEXT("the other two contacts"), [](FSpectreTestGame& Game)
		{
			Talk(Game, TEXT("ServiceOrlin"));
			Late::Dispatch(Game, { TEXT("Service.SignFound"), TEXT("Service.SignFound"), TEXT("Service.SignFound") });
			Talk(Game, TEXT("ServiceMarren"));
			Late::Dispatch(Game, { TEXT("Encounter.Service.Marren") });
			Talk(Game, TEXT("ServiceMarrenFate"), { TEXT("Kill") });
			Talk(Game, TEXT("MarketSelka"));
			Late::Dispatch(Game, { TEXT("Encounter.Market.Raid") });
			Talk(Game, TEXT("MarketSelkaFound"));
			for (const FName Seller : { FName(TEXT("MarketRugs")), FName(TEXT("MarketClocks")), FName(TEXT("MarketMasks")) }) { Talk(Game, Seller); }
			Talk(Game, TEXT("MarketDrel"));
			Late::Dispatch(Game, { TEXT("Encounter.Market.Drel") });
			Talk(Game, TEXT("MarketDrelFate"), { TEXT("Kill") });
			Talk(Game, TEXT("DeadRegister"), { TEXT("Next") });
		});
		P.CheckStage(Late::OldFriends, TEXT("Hunt"));
		Travel(P, 1000.f, 0.f);
		WinFight(P, TEXT("Encounter.Scrap.Friends"));
		P.Jump(TEXT("L_Crossroads"));
		P.WalkTo(330.f, -760.f);
		P.UseProp(TEXT("DeadRegister"), { TEXT("Down") });
		ExpectDone(P, Late::Alone);
		ExpectFlag(P, TEXT("BountyHunter_RevengeComplete"));
	});
}

SPECTRE_TEST(FSpectrePlayServiceTest, "Play.TheSenatesServiceLevels")
bool FSpectrePlayServiceTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_ServiceLevels"), [](FSpectreTestGame& Game)
		{
			Late::ReachEndgame(Game, ESpectrePath::BountyHunter);
			Talk(Game, TEXT("DeadRegister"), { TEXT("Names"), TEXT("Take") });
			Late::HuntTheFirstTwo(Game, TEXT("Kill"));
		});
		P.Shot(TEXT("Service_Entry"));
		Travel(P, -1450.f, 60.f);
		SeeTo(P, TEXT("Orlin"), TEXT("ServiceOrlin"), { TEXT("Healer"), TEXT("Wife") });
		Alive(P, TEXT("Orlin"), false);
		P.Wait(1.5f);
		P.CheckStage(Late::Silence, TEXT("Trail"));
	});
}

SPECTRE_TEST(FSpectrePlayLaundryRoomTest, "Play.MarrenInTheLaundry")
bool FSpectrePlayLaundryRoomTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_ServiceLevels"), [](FSpectreTestGame& Game)
		{
			Late::ReachEndgame(Game, ESpectrePath::BountyHunter);
			Talk(Game, TEXT("DeadRegister"), { TEXT("Names"), TEXT("Take") });
			Late::HuntTheFirstTwo(Game, TEXT("Kill"));
			Talk(Game, TEXT("ServiceOrlin"));
			Late::Dispatch(Game, { TEXT("Service.SignFound"), TEXT("Service.SignFound"), TEXT("Service.SignFound") });
		});
		Put(P, 700.f, -550.f);
		Way(P, { { 1300.f, -400.f } });
		SeeTo(P, TEXT("Marren"), TEXT("ServiceMarren"));
		WinFight(P, TEXT("Encounter.Service.Marren"));
		SeeTo(P, TEXT("Marren"), TEXT("ServiceMarrenFate"), { TEXT("Capture") });
		ExpectDone(P, Late::Silence);
	});
}

SPECTRE_TEST(FSpectrePlayMarketTest, "Play.TheAntiquitiesMarket")
bool FSpectrePlayMarketTest::RunTest(const FString&)
{
	using namespace SpectreAlignmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Hunter/L_AntiquitiesMarket"), [](FSpectreTestGame& Game)
		{
			Late::ReachEndgame(Game, ESpectrePath::BountyHunter);
			Talk(Game, TEXT("DeadRegister"), { TEXT("Names"), TEXT("Take") });
			Late::HuntTheFirstTwo(Game, TEXT("Kill"));
			Talk(Game, TEXT("ServiceOrlin"));
			Late::Dispatch(Game, { TEXT("Service.SignFound"), TEXT("Service.SignFound"), TEXT("Service.SignFound") });
			Talk(Game, TEXT("ServiceMarren"));
			Late::Dispatch(Game, { TEXT("Encounter.Service.Marren") });
			Talk(Game, TEXT("ServiceMarrenFate"), { TEXT("Kill") });
		});
		P.Shot(TEXT("Market"));
		Way(P, { { -1000.f, 0.f }, { -400.f, 100.f }, { -400.f, 1050.f }, { -380.f, 1200.f } });
		SeeTo(P, TEXT("Selka"), TEXT("MarketSelka"));
		Way(P, { { -400.f, 1050.f }, { -400.f, 700.f } });
		WinFight(P, TEXT("Encounter.Market.Raid"));
		Way(P, { { -400.f, 600.f }, { -400.f, 1050.f }, { -380.f, 1330.f } });
		P.UseProp(TEXT("MarketSelkaFound"), { TEXT("Play") });
		Alive(P, TEXT("Selka"), false);
		Way(P, { { -400.f, 1050.f }, { -400.f, 600.f }, { -400.f, 0.f } });
		for (const TPair<FName, FName>& Seller : { TPair<FName, FName>(TEXT("RugSeller"), TEXT("MarketRugs")), TPair<FName, FName>(TEXT("ClockSeller"), TEXT("MarketClocks")), TPair<FName, FName>(TEXT("MaskSeller"), TEXT("MarketMasks")) })
		{
			P.Add(TEXT("walk to the stall of ") + Seller.Key.ToString(), [&P, Who = Seller.Key, Bot = MakeShared<FSpectreFighterBot>(P)](float)
			{
				for (TActorIterator<ASpectreNPC> It(&P.World()); It; ++It)
				{
					if (It->CharacterId == Who && !It->IsHidden()) { const FVector There = It->GetActorLocation(); return Bot->Travel(FVector2D(There.X, There.Y > 0.0 ? There.Y - 185.0 : There.Y + 185.0), FApp::GetDeltaTime()); }
				}
				return false;
			}, 40.f);
			P.TalkTo(Seller.Key, Seller.Value);
			Travel(P, -300.f, 0.f);
		}
		P.Wait(1.5f);
		Way(P, { { 600.f, 0.f }, { 1100.f, 0.f } });
		SeeTo(P, TEXT("Drel"), TEXT("MarketDrel"), { TEXT("Damp") });
		WinFight(P, TEXT("Encounter.Market.Drel"));
		SeeTo(P, TEXT("Drel"), TEXT("MarketDrelFate"), { TEXT("Kill") });
		ExpectDone(P, Late::Price);
	});
}

#endif

// Star Wars: The Spectre - plays the Coruscant hub, every initiation and all three bounties in their levels, by pressing keys (GDD 4.2 to 5.6).

#include "Tests/SpectreAutopilot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Armoury/SpectreArmourySubsystem.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreWeaponComponent.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreGameplayTags.h"

namespace SpectreHubJourneys
{
	inline const FName Trials(TEXT("M4_3_JediTrials"));
	inline const FName Sith(TEXT("M4_4_SithInitiation"));
	inline const FName Founding(TEXT("M4_5_NewOrderFirstSteps"));
	inline const FName Elbows(TEXT("M5_2_Underworld"));
	inline const FName Prove(TEXT("M5_3_ProveYourself"));
	inline const FName Boots(TEXT("M5_4_StrategicCommand"));

	const FSpectreStoryState& State(const FSpectreAutopilot& P) { return P.Subsystem<USpectreStorySubsystem>().GetState(); }

	/** Back from the prison, and past the Council: the story then leads to the workshop by itself. */
	void Return(FSpectreAutopilot& P, ESpectreEscapeMethod Method, TArray<FName> Answers = {})
	{
		P.Begin(SpectreTestQuests::Council);
		P.AwaitMap(TEXT("L_CouncilChamber"));
		P.Do(TEXT("escape"), [&P, Method]
		{
			USpectreStorySubsystem& Story = P.Subsystem<USpectreStorySubsystem>();
			Story.SetFlag(SpectreTags::Knows_Resolute_Plans);
			Story.SetFlag(SpectreTags::Lightsaber_Confiscated);
			Story.ResolveInterrogation(Method == ESpectreEscapeMethod::Cooperation);
			Story.Escape(Method);
		});
		P.Converse(TEXT("CouncilDebrief"), MoveTemp(Answers));
		P.AwaitMap(TEXT("L_TempleWorkshop"));
	}

	void Arrive(FSpectreAutopilot& P)
	{
		P.WalkPath({ { -850.f, 0.f } });
		P.Check(TEXT("The Crossroads are reached"), [&P] { return P.Quests().GetStatus(TEXT("M5_1_Crossroads")) == ESpectreQuestStatus::Active && !P.AtStage(TEXT("M5_1_Crossroads"), TEXT("Descend")); });
	}

	/** On to the Crossroads, with a standard lightsaber. */
	void Settle(FSpectreAutopilot& P, ESpectreEscapeMethod Method, TArray<FName> Answers = {})
	{
		Return(P, Method, MoveTemp(Answers));
		P.Converse(TEXT("WorkshopKeeper"), { TEXT("Keep") });
		P.Do(TEXT("build a lightsaber"), [&P]
		{
			USpectreArmourySubsystem& Armoury = P.Subsystem<USpectreArmourySubsystem>();
			Armoury.BuildLightsaber(Armoury.GetSaberCatalogue().Standard);
		});
		P.Jump(TEXT("L_Crossroads"));
		Arrive(P);
	}

	/** From somewhere near the lift in the hub. */
	void TravelFromHub(FSpectreAutopilot& P, FName Choice, const FString& Level)
	{
		P.WalkPath({ { -790.f, 200.f }, { -790.f, 330.f } });
		P.UseProp(TEXT("TravelTerminal"), { Choice });
		P.AwaitMap(Level);
	}

	void ReturnToHub(FSpectreAutopilot& P)
	{
		P.UseProp(TEXT("TravelReturn"), { TEXT("Crossroads") });
		P.AwaitMap(TEXT("L_Crossroads"));
		P.WalkPath({ { -850.f, 0.f } });
	}

	void CheckInitiated(FSpectreAutopilot& P, ESpectreFaction Faction)
	{
		P.Check(TEXT("The initiation is over"), [&P, Faction] { return State(P).IsInitiated(Faction); });
		P.Check(TEXT("and commits to nothing"), [&P] { return State(P).CommittedPath == ESpectrePath::None; });
	}

	/** Behind the barricade, from the street to the seat in Vorga's court. */
	void MeetVorga(FSpectreAutopilot& P, FName Opening)
	{
		P.WalkPath({ { 3000.f, 0.f }, { 3200.f, 0.f } });
		P.CheckStage(Elbows, TEXT("Audience"));
		P.Shot(TEXT("Lower_Court"));
		P.WalkTo(3780.f, 0.f);
		P.TalkTo(TEXT("Vorga"), TEXT("VorgaAudience"), { Opening, TEXT("Accept") });
		P.CheckStage(Prove, TEXT("Jobs"));
		P.WalkPath({ { 3650.f, 440.f } });
	}
}

SPECTRE_TEST(FSpectrePlayTrialsTest, "Play.WorkshopTrialsAndLetter")
bool FSpectrePlayTrialsTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Return(P, ESpectreEscapeMethod::Solo);
		P.Shot(TEXT("Workshop"));
		P.WalkPath({ { 200.f, 100.f }, { 330.f, 110.f } });
		P.TalkTo(TEXT("WorkshopKeeper"), TEXT("WorkshopKeeper"), { TEXT("Keep") });
		P.WalkTo(50.f, 180.f);
		P.UseSwitch(TEXT("Workshop"));
		P.CheckPanel(TEXT("Workshop"));
		P.ClickButton(TEXT(">"));
		P.Check(TEXT("There is nothing on the belt yet"), [&P] { return P.Player().GetCombat()->GetFighter().Data->Weapon == ESpectreWeapon::BareHands; });
		P.ClickButton(TEXT("Build your lightsaber"));
		P.Check(TEXT("The lightsaber is built"), [&P] { return State(P).Lightsaber.IsBuilt(); });
		P.Check(TEXT("and on the belt, in the colour of its crystal"), [&P]
		{
			return P.Player().GetCombat()->GetFighter().Data->Weapon == ESpectreWeapon::Lightsaber
				&& P.Player().GetWeapon()->GetColour() == P.Subsystem<USpectreArmourySubsystem>().GetBladeColour();
		});
		P.LeavePanel();
		P.Tap(EKeys::T);
		P.Wait(0.8f);
		P.Shot(TEXT("Workshop_NewBlade"));
		P.Check(TEXT("It lights"), [&P] { return P.Player().GetCombat()->GetState().bArmed; });
		P.Tap(EKeys::T);
		P.Wait(0.5f);

		P.WalkPath({ { 550.f, 0.f }, { 760.f, 0.f }, { 850.f, 290.f } });
		P.Shot(TEXT("TrialHall"));
		P.TalkTo(TEXT("Rhyne"), TEXT("RhyneTrials"), { TEXT("Ready"), TEXT("Begin") });
		P.CheckStage(Trials, TEXT("Projections"));
		P.WalkTo(1000.f, 100.f);
		P.Shot(TEXT("Trial_Projections"));
		P.StrikeDown(TEXT("Encounter.Trials.Duelist"), 1);
		P.StrikeDown(TEXT("Encounter.Trials.Pair"), 2);
		P.StrikeDown(TEXT("Encounter.Trials.Marksman"), 1);
		P.CheckStage(Trials, TEXT("Challenger"));
		P.WalkPath({ { 1600.f, 200.f }, { 1180.f, 430.f } });
		P.TalkTo(TEXT("Selan"), TEXT("SelanChallenge"));
		P.StrikeDown(TEXT("Encounter.Trials.Duel"), 1);
		P.CheckStage(Trials, TEXT("Remotes"));
		P.Shot(TEXT("Trial_Remotes"));
		P.OutlastDroids(FVector2D(1550.f, 0.f), 300.f);
		P.CheckStage(Trials, TEXT("Judgement"));
		P.WalkTo(2260.f, -600.f);
		P.UseProp(TEXT("TrialDoor"), { TEXT("Open") });
		P.WalkPath({ { 1600.f, -100.f }, { 860.f, 290.f } });
		P.TalkTo(TEXT("Rhyne"), TEXT("RhyneKnighting"));
		CheckInitiated(P, ESpectreFaction::Jedi);

		// The senator's letter finds the player at the Crossroads.
		P.WalkPath({ { 760.f, 0.f }, { 400.f, 0.f }, { -400.f, -150.f }, { -530.f, -200.f } });
		ReturnToHub(P);
		P.WalkPath({ { -600.f, 0.f }, { 0.f, 40.f }, { 900.f, 180.f }, { 1100.f, 420.f } });
		P.TalkTo(TEXT("Meli"), TEXT("MeliSorn"), { TEXT("Knew"), TEXT("Take"), TEXT("Leave") });
		P.WalkPath({ { 900.f, 180.f }, { 0.f, 40.f }, { -680.f, 60.f } });
		P.TalkTo(TEXT("Marren"), TEXT("OrlinLetter"), { TEXT("Letter") });
		TravelFromHub(P, TEXT("Senate"), TEXT("L_SenateOffices"));
		P.WalkPath({ { 500.f, 100.f }, { 700.f, 200.f }, { 930.f, 180.f } });
		P.Shot(TEXT("Senate_Line"));
		P.TalkTo(TEXT("RaalTern"), TEXT("RaalTernDoor"), { TEXT("Light") });
		P.Check(TEXT("The Senate's investigation is open to the player"), [&P] { return P.Quests().GetStatus(TEXT("M5_6_SenatorsInvitation")) == ESpectreQuestStatus::Completed; });
	});
}

SPECTRE_TEST(FSpectrePlayHubTest, "Play.CrossroadsHub")
bool FSpectrePlayHubTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::JediPrisoner);
		P.Shot(TEXT("Crossroads_Hall"));
		P.WalkPath({ { -600.f, 0.f }, { 0.f, 40.f }, { 360.f, 180.f } });
		P.TalkTo(TEXT("Tovan"), TEXT("TovanHub"), { TEXT("Party") });
		P.CheckPanel(TEXT("Companions"));
		P.ClickButton(TEXT("Come with me"));
		P.Check(TEXT("Tovan comes along"), [&P] { return State(P).ActiveParty.Contains(SpectreCharacters::Tovan); });
		P.ClickButton(TEXT("Stay here"));
		P.Check(TEXT("Tovan stays"), [&P] { return !State(P).ActiveParty.Contains(SpectreCharacters::Tovan); });
		P.LeavePanel();
		P.WalkPath({ { 360.f, 40.f }, { 900.f, 100.f }, { 1100.f, 420.f } });
		P.TalkTo(TEXT("Meli"), TEXT("MeliSorn"), { TEXT("Knew"), TEXT("Take"), TEXT("Leave") });

		// Every stall opens its own shop, and buying costs what it says.
		const TSharedRef<int32> Credits = MakeShared<int32>(0);
		for (const TPair<FName, float>& Stall : { TPair<FName, float>(TEXT("PartsVendor"), 875.f), TPair<FName, float>(TEXT("SuppliesVendor"), 325.f), TPair<FName, float>(TEXT("DaroVenn"), -225.f) })
		{
			P.WalkPath({ { Stall.Value + 60.f, 470.f }, { Stall.Value, 560.f } });
			const FName Dialogue = Stall.Key == TEXT("PartsVendor") ? TEXT("VendorParts") : Stall.Key == TEXT("DaroVenn") ? TEXT("VendorArms") : TEXT("VendorSupplies");
			P.TalkTo(Stall.Key, Dialogue, { TEXT("Shop") });
			P.CheckPanel(TEXT("Shop"));
			if (Stall.Key == TEXT("SuppliesVendor"))
			{
				P.Do(TEXT("count the money"), [&P, Credits] { *Credits = State(P).Credits; });
				P.ClickButton(TEXT("Buy for"));
				P.Check(TEXT("Something was bought"), [&P, Credits] { return State(P).Credits < *Credits; });
				// The page has been built again, and a gamepad has to find its way all the same.
				P.Do(TEXT("count the money"), [&P, Credits] { *Credits = State(P).Credits; });
				P.PressOnPanel(EKeys::Gamepad_FaceButton_Bottom);
				P.Check(TEXT("Something was bought with the gamepad"), [&P, Credits] { return State(P).Credits < *Credits; });
			}
			P.LeavePanel(Stall.Key == TEXT("DaroVenn") ? EKeys::Escape : Stall.Key == TEXT("SuppliesVendor") ? EKeys::Gamepad_FaceButton_Right : FKey());
		}

		P.WalkPath({ { -225.f, 440.f }, { -200.f, 0.f }, { 100.f, -740.f } });
		P.UseProp(TEXT("BountyBoard"), { TEXT("Tarin"), TEXT("Leave") });
		P.Check(TEXT("The board has nothing for somebody with friends"), [&P] { return P.Quests().GetStatus(TEXT("M5_5c_TarinVale")) == ESpectreQuestStatus::Inactive; });
		P.WalkPath({ { -100.f, -700.f }, { -500.f, -800.f }, { -430.f, -1060.f } });
		P.UseProp(TEXT("TrainingCorner"), { TEXT("Try") });
		P.OutlastDroids(FVector2D(-500.f, -1380.f), 210.f);
		P.WalkPath({ { -500.f, -1100.f }, { -500.f, -780.f } });
	});
}

SPECTRE_TEST(FSpectrePlayDroidsTest, "Play.DroidsPunishStandingStill")
bool FSpectrePlayDroidsTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::Solo);
		P.WalkPath({ { -600.f, 0.f }, { -500.f, -800.f }, { -430.f, -1060.f } });
		P.Check(TEXT("The droids wait to be asked"), [&P] { return !P.FindDroids()->IsRunning(); });
		P.UseProp(TEXT("TrainingCorner"), { TEXT("Try") });
		P.WalkTo(-500.f, -1380.f);
		P.Add(TEXT("three hits"), [&P](float) { return P.FindDroids()->GetRestarts() == 1; });
		P.Check(TEXT("The round starts again"), [&P] { return P.FindDroids()->IsRunning() && P.FindDroids()->GetElapsed() < 1.f; });
		P.Wait(2.f);
		P.WalkPath({ { -500.f, -1000.f }, { -500.f, -780.f } });
		P.Wait(20.f);
		P.Check(TEXT("Nobody passes by waiting outside"), [&P] { return P.FindDroids()->IsRunning() && P.FindDroids()->GetElapsed() == 0.f; });
	});
}

SPECTRE_TEST(FSpectrePlayParryTest, "Play.DroidBoltsCanBeParried")
bool FSpectrePlayParryTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::Solo);
		P.WalkPath({ { -600.f, 0.f }, { -500.f, -800.f }, { -430.f, -1060.f } });
		P.UseProp(TEXT("TrainingCorner"), { TEXT("Try") });
		// With a wall at the back, nearly everything comes from in front.
		P.WalkTo(-500.f, -1720.f);
		P.Tap(EKeys::T);
		P.Do(TEXT("face the droids"), [&P] { P.Controller().SetControlRotation(FRotator(-5.0, 90.0, 0.0)); });
		P.Hold(EKeys::RightMouseButton);
		P.Add(TEXT("stand and parry"), [&P](float) { return !P.FindDroids()->IsRunning(); }, 60.f);
		P.Release(EKeys::RightMouseButton);
		P.Check(TEXT("Bolts were turned aside"), [&P] { return P.FindDroids()->GetParried() >= 5; });
		P.Check(TEXT("and the round was won standing still"), [&P] { return P.FindDroids()->GetRestarts() == 0; });
	});
}

SPECTRE_TEST(FSpectrePlayTarinTest, "Play.TarinVale")
bool FSpectrePlayTarinTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::Solo);
		P.WalkPath({ { -600.f, 0.f }, { 0.f, -200.f }, { 100.f, -740.f } });
		P.UseProp(TEXT("BountyBoard"), { TEXT("Tarin"), TEXT("Leave") });
		P.CheckStage(TEXT("M5_5c_TarinVale"), TEXT("Trail"));
		P.WalkPath({ { 100.f, -200.f }, { 1200.f, 0.f }, { 1620.f, 0.f }, { 1590.f, -375.f } });
		P.Shot(TEXT("Crossroads_Dockside"));
		P.UseSwitch(TEXT("Bounty.TarinTrace"));
		P.WalkTo(1870.f, 190.f);
		P.UseSwitch(TEXT("Bounty.TarinTrace"));
		P.WalkTo(1660.f, 1170.f);
		P.UseSwitch(TEXT("Bounty.TarinTrace"));
		P.CheckStage(TEXT("M5_5c_TarinVale"), TEXT("Berth"));
		P.WalkPath({ { 1900.f, 1000.f }, { 2200.f, 1000.f } });
		P.UseProp(TEXT("BerthEmpty"));
		P.WalkPath({ { 1900.f, 1000.f }, { 1880.f, 0.f }, { 2110.f, 90.f } });
		P.Shot(TEXT("Crossroads_BerthTwo"));
		P.TalkTo(TEXT("Tarin"), TEXT("TarinVale"), { TEXT("Name") });
		P.CheckStage(TEXT("M5_5c_TarinVale"), TEXT("Launch"));
		P.StrikeDown(TEXT("Encounter.Bounty.TarinVale"), 3);
		P.WalkPath({ { 2060.f, 0.f }, { 2170.f, -200.f }, { 2200.f, -290.f } });
		P.UseSwitch(TEXT("Bounty.ClampsLocked"));
		P.CheckStage(TEXT("M5_5c_TarinVale"), TEXT("Fate"));
		P.WalkTo(2120.f, 0.f);
		P.TalkTo(TEXT("Tarin"), TEXT("TarinFate"), { TEXT("Alive") });
		P.Check(TEXT("The contract is closed"), [&P] { return P.Quests().GetStatus(TEXT("M5_5c_TarinVale")) == ESpectreQuestStatus::Completed; });
	});
}

SPECTRE_TEST(FSpectrePlaySithHouseTest, "Play.SithHouse")
bool FSpectrePlaySithHouseTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::Cooperation, { TEXT("Truth") });
		P.WalkPath({ { -750.f, 300.f }, { -750.f, 800.f }, { -750.f, 1050.f } });
		P.UseProp(TEXT("VorunMessage"), { TEXT("Want"), TEXT("Accept") });
		P.CheckStage(Sith, TEXT("Threshold"));
		P.WalkPath({ { -750.f, 800.f }, { -760.f, 420.f } });
		TravelFromHub(P, TEXT("Laundry"), TEXT("L_SithHouse"));
		P.WalkTo(20.f, 60.f);
		P.Shot(TEXT("Sith_Threshold"));
		P.TalkTo(TEXT("Nira"), TEXT("NiraThreshold"));
		P.CheckStage(Sith, TEXT("Initiates"));
		P.Wait(0.8f);
		P.WalkPath({ { 200.f, 0.f }, { 500.f, 0.f } });
		P.Shot(TEXT("Sith_Floor"));
		P.StrikeDown(TEXT("Encounter.Sith.Initiates"), 3);
		P.CheckStage(Sith, TEXT("Droids"));
		P.WalkPath({ { 1060.f, 400.f }, { 1060.f, 690.f } });
		P.UseProp(TEXT("SithDroidConsole"), { TEXT("Cut") });
		P.CheckStage(Sith, TEXT("Examiner"));
		P.WalkPath({ { 1300.f, 200.f }, { 1710.f, 0.f } });
		P.TalkTo(TEXT("SithExaminer"), TEXT("SithExaminer"), { TEXT("Wait") });
		P.StrikeDown(TEXT("Encounter.Sith.Examiner"), 1);
		P.CheckStage(Sith, TEXT("Rival"));
		P.WalkTo(1290.f, 0.f);
		P.TalkTo(TEXT("SithInitiate"), TEXT("SithRival"), { TEXT("Spare") });
		P.WalkPath({ { 1700.f, -380.f } });
		P.Shot(TEXT("Sith_Holocomm"));
		P.TalkTo(TEXT("Vorun"), TEXT("VorunWelcome"));
		CheckInitiated(P, ESpectreFaction::Sith);
	});
}

SPECTRE_TEST(FSpectrePlayNewOrderTest, "Play.NewOrder")
bool FSpectrePlayNewOrderTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Return(P, ESpectreEscapeMethod::Solo);
		P.Do(TEXT("remember Jorad's question"), [&P] { P.Subsystem<USpectreStorySubsystem>().SetFlag(FGameplayTag::RequestGameplayTag(TEXT("Story.Jorad_Heard_AskedForAlternative"))); });
		P.Converse(TEXT("WorkshopKeeper"), { TEXT("Dismantle") });
		P.WalkPath({ { -100.f, -300.f }, { -100.f, -600.f }, { -70.f, -690.f } });
		P.Shot(TEXT("Workshop_Court"));
		P.TalkTo(TEXT("Jorad"), TEXT("JoradNewOrder"), { TEXT("Remember"), TEXT("Accept") });
		P.CheckStage(Founding, TEXT("Delegation"));
		P.WalkPath({ { -100.f, -600.f }, { -100.f, -300.f }, { -500.f, -190.f } });
		ReturnToHub(P);
		TravelFromHub(P, TEXT("Senate"), TEXT("L_SenateOffices"));
		P.Shot(TEXT("Senate_Lobby"));
		P.WalkTo(-60.f, 100.f);
		P.TalkTo(TEXT("MalastareDelegate"), TEXT("MalastareDelegation"), { TEXT("Trade"), TEXT("Refuse") });
		P.CheckStage(Founding, TEXT("Grant"));
		P.WalkPath({ { 600.f, -200.f }, { 720.f, -240.f }, { 900.f, -240.f }, { 970.f, -150.f } });
		P.TalkTo(TEXT("DaroKeln"), TEXT("KelnGrant"), { TEXT("Founder"), TEXT("Open"), TEXT("Neutral") });
		P.CheckStage(Founding, TEXT("World"));
		P.WalkPath({ { 900.f, -240.f }, { 700.f, -240.f }, { 500.f, -200.f }, { 0.f, -300.f }, { 0.f, -560.f }, { -100.f, -650.f } });
		P.Shot(TEXT("Senate_Ryloth"));
		P.TalkTo(TEXT("Sura"), TEXT("SuraTerms"), { TEXT("Terms"), TEXT("Share"), TEXT("Open"), TEXT("Work"), TEXT("Join"), TEXT("Shelter") });
		P.CheckStage(Founding, TEXT("Founding"));
		P.WalkPath({ { 0.f, -560.f }, { 0.f, -300.f }, { -500.f, -190.f }, { -680.f, -190.f } });
		ReturnToHub(P);
		TravelFromHub(P, TEXT("Temple"), TEXT("L_TempleWorkshop"));
		P.WalkPath({ { -100.f, -200.f }, { -100.f, -600.f }, { -70.f, -690.f } });
		P.TalkTo(TEXT("Jorad"), TEXT("JoradNewOrder"));
		CheckInitiated(P, ESpectreFaction::NewOrder);
	});
}

SPECTRE_TEST(FSpectrePlayFrontDoorTest, "Play.UnderworldByTheStreet")
bool FSpectrePlayFrontDoorTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::Solo);
		TravelFromHub(P, TEXT("Lower"), TEXT("L_LowerLevels"));
		P.WalkTo(-420.f, 0.f);
		P.CheckStage(Elbows, TEXT("WayIn"));
		P.Shot(TEXT("Lower_Street"));
		P.WalkTo(1100.f, 0.f);
		P.Shot(TEXT("Lower_Barricade"));
		P.StrikeDown(TEXT("Encounter.LowerLevels.Underlings"), 4);
		P.Wait(1.f);
		P.WalkTo(2150.f, 0.f);
		MeetVorga(P, TEXT("Fought"));
		P.TalkTo(TEXT("Raxen"), TEXT("RaxenJobs"), { TEXT("Cylinder"), TEXT("Record"), TEXT("Accept"), TEXT("Leave") });

		// The counting house: two men and a camera.
		P.WalkPath({ { 3200.f, 0.f }, { 2100.f, 0.f }, { 700.f, -100.f }, { 620.f, -250.f }, { 620.f, -470.f } });
		P.CheckReturnPoints();
		P.Shot(TEXT("Lower_CountingHouse"));
		P.Sneak({ { 680.f, -610.f }, { 820.f, -600.f }, { 860.f, -450.f } });
		P.Sneak({ { 910.f, -620.f }, { 1050.f, -610.f }, { 1310.f, -670.f }, { 1320.f, -850.f } });
		P.Sneak({ { 1300.f, -1010.f }, { 1130.f, -1070.f } });
		P.UseSwitch(TEXT("Fang.CylinderTaken"));
		P.CheckStage(TEXT("M5_3a_DataCylinder"), TEXT("Bring"));
		P.CheckNeverNoticed();

		// The police post: one constable and a partition.
		P.WalkPath({ { 1310.f, -1000.f }, { 1320.f, -670.f }, { 820.f, -620.f }, { 680.f, -610.f }, { 620.f, -470.f }, { 620.f, -150.f }, { -380.f, -100.f }, { -450.f, -260.f }, { -450.f, -500.f } });
		P.CheckReturnPoints();
		P.Shot(TEXT("Lower_Police"));
		P.Sneak({ { -130.f, -530.f }, { 50.f, -720.f }, { 170.f, -880.f }, { 210.f, -1030.f } });
		P.UseProp(TEXT("PoliceTerminal"), { TEXT("Plant") });
		P.CheckNeverNoticed();
		P.WalkPath({ { 170.f, -880.f }, { 50.f, -720.f }, { -130.f, -530.f }, { -450.f, -500.f }, { -450.f, -200.f }, { 600.f, 0.f }, { 3200.f, 0.f }, { 3650.f, 440.f } });
		P.TalkTo(TEXT("Raxen"), TEXT("RaxenJobs"), { TEXT("CylinderDone"), TEXT("Leave") });
		P.CheckStage(Prove, TEXT("Verdict"));
		P.WalkTo(3780.f, 0.f);
		P.TalkTo(TEXT("Vorga"), TEXT("VorgaAudience"), { TEXT("Chair") });
		CheckInitiated(P, ESpectreFaction::GildedFang);
	});
}

SPECTRE_TEST(FSpectrePlayBackWayTest, "Play.UnderworldByTheDrains")
bool FSpectrePlayBackWayTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::Solo);
		TravelFromHub(P, TEXT("Lower"), TEXT("L_LowerLevels"));
		P.WalkPath({ { -420.f, 0.f }, { 780.f, 60.f }, { 850.f, 250.f }, { 850.f, 550.f } });
		P.CheckReturnPoints();
		P.Shot(TEXT("Lower_ServiceWay"));
		P.Sneak({ { 890.f, 690.f }, { 1050.f, 730.f }, { 1350.f, 870.f }, { 1350.f, 1060.f }, { 1640.f, 1150.f } });
		P.Sneak({ { 1350.f, 1070.f }, { 1360.f, 890.f }, { 1660.f, 800.f }, { 1810.f, 740.f }, { 1850.f, 500.f } });
		P.Sneak({ { 2150.f, 520.f }, { 2350.f, 500.f }, { 2350.f, 200.f } });
		P.CheckNeverNoticed();
		P.CheckStage(Elbows, TEXT("WayIn"));
		MeetVorga(P, TEXT("Drains"));
		P.TalkTo(TEXT("Raxen"), TEXT("RaxenJobs"), { TEXT("Debt"), TEXT("Shipment"), TEXT("Pit"), TEXT("Accept"), TEXT("Leave") });

		// The rifles: three crates in three corners.
		P.WalkPath({ { 3200.f, 0.f }, { 2790.f, 0.f }, { 2790.f, 650.f }, { 2790.f, 1040.f } });
		P.CheckReturnPoints();
		P.Shot(TEXT("Lower_Dock"));
		P.Sneak({ { 2690.f, 1100.f }, { 2690.f, 1290.f }, { 3140.f, 1270.f }, { 3300.f, 1260.f }, { 3310.f, 1080.f } });
		P.UseSwitch(TEXT("Fang.ChargePlaced"));
		P.Sneak({ { 3300.f, 1270.f }, { 3170.f, 1500.f }, { 3180.f, 1760.f } });
		P.UseSwitch(TEXT("Fang.ChargePlaced"));
		P.Sneak({ { 3190.f, 1520.f }, { 3500.f, 1520.f }, { 3790.f, 1590.f }, { 3890.f, 1420.f } });
		P.UseSwitch(TEXT("Fang.ChargePlaced"));
		P.CheckNeverNoticed();
		P.Check(TEXT("The rifles are taken care of"), [&P] { return P.Quests().GetStatus(TEXT("M5_3d_Shipment")) == ESpectreQuestStatus::Completed; });

		// The pit.
		P.WalkPath({ { 3790.f, 1590.f }, { 3300.f, 1500.f }, { 2690.f, 1300.f }, { 2690.f, 1100.f }, { 2790.f, 1000.f }, { 2790.f, 200.f }, { 2700.f, -200.f }, { 2700.f, -760.f }, { 2700.f, -900.f } });
		P.Shot(TEXT("Lower_Pit"));
		P.TalkTo(TEXT("PitMaster"), TEXT("PitMaster"), { TEXT("Fang"), TEXT("Me") });
		P.WalkPath({ { 2760.f, -1120.f }, { 2800.f, -1310.f }, { 3050.f, -1310.f } });
		P.StrikeDown(TEXT("Encounter.Pit.Match"), 1);
		P.CheckStage(Prove, TEXT("Verdict"));

		// The debt, the ugly way.
		P.WalkPath({ { 2800.f, -1310.f }, { 2700.f, -1000.f }, { 2700.f, -200.f }, { 2100.f, 0.f }, { 0.f, 60.f }, { 0.f, 550.f }, { -110.f, 770.f } });
		P.Shot(TEXT("Lower_Market"));
		P.TalkTo(TEXT("NoodleSeller"), TEXT("NoodleStall"), { TEXT("Debt"), TEXT("Threaten") });
		P.StrikeDown(TEXT("Encounter.LowerLevels.StallGuard"), 1);
		P.WalkPath({ { 190.f, 790.f } });
		P.TalkTo(TEXT("UndercityVendor"), TEXT("UndercityStall"), { TEXT("Shop") });
		P.CheckPanel(TEXT("Shop"));
		P.LeavePanel();
		P.WalkPath({ { 0.f, 550.f }, { 0.f, 60.f }, { 3200.f, 0.f }, { 3780.f, 0.f } });
		P.TalkTo(TEXT("Vorga"), TEXT("VorgaAudience"), { TEXT("Money") });
		CheckInitiated(P, ESpectreFaction::GildedFang);
	});
}

SPECTRE_TEST(FSpectrePlaySellaDoorTest, "Play.UnderworldWithSella")
bool FSpectrePlaySellaDoorTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::CriminalPrisoner);
		TravelFromHub(P, TEXT("Lower"), TEXT("L_LowerLevels"));
		P.WalkPath({ { -420.f, 0.f }, { -260.f, 110.f } });
		P.CheckStage(Elbows, TEXT("Introduction"));
		P.TalkTo(TEXT("Sella"), TEXT("SellaIntroduction"), { TEXT("Go") });
		P.Check(TEXT("Sella leads the way into the court"), [&P] { return FVector::Dist2D(P.Player().GetActorLocation(), FVector(3250.0, 0.0, 0.0)) < 80.0; });
		P.WalkTo(3780.f, 0.f);
		P.TalkTo(TEXT("Vorga"), TEXT("VorgaAudience"), { TEXT("Sella"), TEXT("Accept") });
		P.CheckStage(Prove, TEXT("Jobs"));
		P.WalkPath({ { 3000.f, 0.f }, { 1800.f, 0.f } });
		P.Check(TEXT("The barricade is open"), [&P] { return P.Player().GetActorLocation().X < 1900.0; });
	});
}

SPECTRE_TEST(FSpectrePlayCommandTest, "Play.StrategicCommand")
bool FSpectrePlayCommandTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		Settle(P, ESpectreEscapeMethod::RepublicSoldiers);
		P.WalkPath({ { -600.f, 0.f }, { 200.f, -200.f }, { 420.f, -490.f } });
		P.TalkTo(TEXT("Aren"), TEXT("ArenCrossroads"), { TEXT("Who"), TEXT("Accept") });
		P.WalkPath({ { 200.f, -200.f }, { -600.f, 0.f } });
		TravelFromHub(P, TEXT("Command"), TEXT("L_StrategicCommand"));
		P.WalkPath({ { 250.f, 0.f }, { 500.f, 0.f } });
		P.Shot(TEXT("Command_Operations"));
		P.WalkPath({ { 650.f, -190.f }, { 1330.f, -190.f }, { 1420.f, 0.f } });
		P.TalkTo(TEXT("Rusk"), TEXT("RuskHolocomm"), { TEXT("Welcome"), TEXT("Report") });
		P.CheckStage(Boots, TEXT("FalseReport"));
		P.WalkTo(1330.f, -190.f);
		P.WalkTo(1160.f, -170.f);
		P.UseProp(TEXT("ReportSighting"));
		P.WalkTo(1000.f, -170.f);
		P.UseProp(TEXT("ReportPatrol"));
		P.WalkTo(840.f, -170.f);
		P.UseProp(TEXT("ReportConvoy"));
		P.WalkPath({ { 650.f, -150.f }, { 650.f, 170.f }, { 880.f, 200.f } });
		P.TalkTo(TEXT("Aren"), TEXT("ArenReports"), { TEXT("Sighting") });
		P.CheckStage(Boots, TEXT("CommandKey"));
		P.WalkPath({ { 1000.f, 430.f }, { 1205.f, 570.f } });
		P.UseProp(TEXT("AdjutantDoor"), { TEXT("Force") });
		P.Wait(0.8f);
		P.WalkPath({ { 1050.f, 600.f }, { 1050.f, 850.f } });
		P.Shot(TEXT("Command_Annexe"));
		P.StrikeDown(TEXT("Encounter.Command.Adjutant"), 1);
		P.WalkTo(1180.f, 960.f);
		P.UseProp(TEXT("CommandKeyDrawer"), { TEXT("Take") });
		P.CheckStage(Boots, TEXT("Intelligence"));
		P.WalkPath({ { 1050.f, 850.f }, { 1050.f, 600.f }, { 1000.f, 400.f } });
		P.TalkTo(TEXT("Aren"), TEXT("ArenDecision"), { TEXT("Senate") });
		P.Check(TEXT("Strategic Command trusts the player"), [&P] { return P.Quests().GetStatus(Boots) == ESpectreQuestStatus::Completed && State(P).GetFaction(ESpectreFaction::RepublicStrategicCommand).bAffiliated; });
	});
}

SPECTRE_TEST(FSpectrePlayBountiesTest, "Play.VornKadeAndGhakko")
bool FSpectrePlayBountiesTest::RunTest(const FString&)
{
	using namespace SpectreHubJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		const FName Vorn(TEXT("M5_5a_VornKade"));
		const FName Ghakko(TEXT("M5_5b_Ghakko"));
		Settle(P, ESpectreEscapeMethod::Solo);
		P.WalkPath({ { -600.f, 0.f }, { 0.f, -200.f }, { 100.f, -740.f } });
		P.UseProp(TEXT("BountyBoard"), { TEXT("Vorn"), TEXT("Ghakko"), TEXT("Leave") });
		P.WalkPath({ { 0.f, -200.f }, { -600.f, 0.f } });
		TravelFromHub(P, TEXT("Yard"), TEXT("L_TransportYard"));
		P.Shot(TEXT("Yard"));
		P.WalkTo(-20.f, 110.f);
		P.UseSwitch(TEXT("Bounty.VornSign"));
		P.WalkPath({ { 200.f, 0.f }, { 330.f, -160.f } });
		P.UseSwitch(TEXT("Bounty.VornSign"));
		P.WalkPath({ { 900.f, 0.f }, { 1400.f, -200.f } });
		P.UseSwitch(TEXT("Bounty.VornSign"));
		P.CheckStage(Vorn, TEXT("Hulk"));
		P.WalkPath({ { 1100.f, 100.f }, { 925.f, 470.f } });
		P.UseProp(TEXT("HulkDry"));
		P.WalkPath({ { 925.f, 0.f }, { 1040.f, -420.f } });
		P.Shot(TEXT("Yard_Hatch"));
		P.UseProp(TEXT("VornKade"), { TEXT("Come") });
		P.StrikeDown(TEXT("Encounter.Bounty.VornKade"), 1);
		P.CheckStage(Vorn, TEXT("Fate"));
		P.TalkTo(TEXT("VornKade"), TEXT("VornFate"), { TEXT("Alive") });
		P.Check(TEXT("Vorn Kade is brought in"), [&P, Vorn] { return P.Quests().GetStatus(Vorn) == ESpectreQuestStatus::Completed; });
		P.WalkPath({ { 800.f, 0.f }, { -1300.f, 0.f }, { -1590.f, -240.f } });
		ReturnToHub(P);
		TravelFromHub(P, TEXT("Lower"), TEXT("L_LowerLevels"));

		// In by the hatch, off with the floor, and then the red door.
		P.WalkPath({ { -420.f, 0.f }, { 1400.f, 0.f }, { 1640.f, -40.f }, { 1700.f, -200.f }, { 1885.f, -230.f } });
		P.UseProp(TEXT("DenHatch"), { TEXT("Crawl") });
		P.CheckStage(Ghakko, TEXT("Table"));
		P.WalkTo(2100.f, -540.f);
		P.Shot(TEXT("Lower_Den"));
		P.WalkPath({ { 2060.f, -500.f }, { 1700.f, -520.f }, { 1600.f, -640.f }, { 1600.f, -890.f } });
		P.UseProp(TEXT("DenFuseBox"), { TEXT("Cut") });
		P.WalkPath({ { 1600.f, -640.f }, { 1700.f, -540.f }, { 1810.f, -580.f } });
		P.TalkTo(TEXT("Dealer"), TEXT("DenDealer"), { TEXT("Losers"), TEXT("Out") });
		P.CheckStage(Ghakko, TEXT("Fight"));
		P.WalkPath({ { 1860.f, -500.f }, { 2060.f, -500.f }, { 2160.f, -660.f }, { 2160.f, -960.f } });
		P.StrikeDown(TEXT("Encounter.Bounty.Ghakko"), 3);
		P.CheckStage(Ghakko, TEXT("Fate"));
		P.TalkTo(TEXT("Ghakko"), TEXT("GhakkoFate"), { TEXT("Losers"), TEXT("Alive") });
		P.Check(TEXT("Ghakko is brought in"), [&P, Ghakko] { return P.Quests().GetStatus(Ghakko) == ESpectreQuestStatus::Completed; });
	});
}

#endif

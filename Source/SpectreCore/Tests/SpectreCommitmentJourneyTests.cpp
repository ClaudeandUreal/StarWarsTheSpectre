// Star Wars: The Spectre - plays the evidence decision, the commitment and the five missions behind it by pressing keys (GDD 8.2, 8.3).

#include "Tests/SpectreCommitmentStory.h"
#include "Tests/SpectreFighterBot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/SpectreCombatComponent.h"
#include "World/SpectreWarActors.h"

namespace SpectreCommitmentJourneys
{
	namespace Paths = SpectreCommitmentTests;

	/** Gets the story to where a journey begins, then goes to its level. */
	void StartAt(FSpectreAutopilot& P, const FString& Level, TFunction<void(FSpectreTestGame&)> Before)
	{
		P.Begin(SpectreTestQuests::Council);
		P.AwaitMap(TEXT("L_CouncilChamber"));
		P.Do(TEXT("the story so far"), [&P, Before]
		{
			FSpectreTestGame Game(*P.World().GetGameInstance());
			Before(Game);
		});
		P.Jump(Level);
	}

	void ExpectFlag(FSpectreAutopilot& P, const TCHAR* Name, bool bExpected = true)
	{
		P.Check(FString(Name) + (bExpected ? TEXT(" is remembered") : TEXT(" is not set")), [&P, Name, bExpected]
		{
			return P.Subsystem<USpectreStorySubsystem>().HasFlag(FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Story.")) + Name))) == bExpected;
		});
	}

	void ExpectDone(FSpectreAutopilot& P, FName QuestId)
	{
		P.Check(QuestId.ToString() + TEXT(" is completed"), [&P, QuestId] { return P.Quests().GetStatus(QuestId) == ESpectreQuestStatus::Completed; });
	}

	void ExpectPath(FSpectreAutopilot& P, ESpectrePath Path)
	{
		P.Check(TEXT("the player has chosen"), [&P, Path] { return P.Subsystem<USpectreStorySubsystem>().GetState().CommittedPath == Path; });
	}

	/** Stands at the gun, aims ahead of the bombers and fires in bursts until the sky is empty. */
	void ClearTheSky(FSpectreAutopilot& Pilot)
	{
		FSpectreAutopilot* P = &Pilot;
		const TSharedRef<int32> Restarts = MakeShared<int32>(0);
		const TSharedRef<bool> bCooling = MakeShared<bool>(false);
		Pilot.Add(TEXT("reach the gun"), [P](float)
		{
			TActorIterator<ASpectreSkyGun> Gun(&P->World());
			if (!Gun) { return false; }
			P->Controller().SetControlRotation(FRotator(-8.0, (Gun->GetActorLocation() - P->Player().GetActorLocation()).Rotation().Yaw, 0.0));
			return P->Player().GetInteraction()->GetFocus() == *Gun;
		});
		Pilot.Tap(EKeys::E);
		Pilot.Check(TEXT("The player looks through the sight"), [P] { return Cast<ASpectreSkyGun>(P->Controller().GetViewTarget()) != nullptr; });
		Pilot.Add(TEXT("clear the sky"), [P, Restarts, bCooling](float Elapsed)
		{
			TActorIterator<ASpectreSkyGun> Gun(&P->World());
			if (!Gun || !Gun->IsManned())
			{
				P->SetHeld(EKeys::LeftMouseButton, false);
				P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] The gun: %.1f s, started over %d times, shield %.0f%%"), Elapsed, *Restarts, Gun ? Gun->GetShield() * 100.f : 0.f));
				return true;
			}
			*Restarts = Gun->GetRestarts();
			const ASpectreSkyGun::FBomber* Nearest = nullptr;
			for (const ASpectreSkyGun::FBomber& Bomber : Gun->GetBombers())
			{
				if (!Bomber.bDropped && (!Nearest || Bomber.Way > Nearest->Way)) { Nearest = &Bomber; }
			}
			if (Gun->GetHeat() > 0.8f) { *bCooling = true; }
			if (Gun->GetHeat() < 0.35f) { *bCooling = false; }
			bool bFire = false;
			if (Nearest)
			{
				const FRotator Aim = (Gun->GetLead(*Nearest) - Gun->GetEye()).Rotation();
				const FRotator Now = P->Controller().GetControlRotation();
				// A steady hand, not a machine.
				P->Controller().SetControlRotation(FMath::RInterpConstantTo(Now, Aim, FApp::GetDeltaTime(), 55.f));
				bFire = FMath::Abs((Aim - P->Controller().GetControlRotation()).GetNormalized().Yaw) < 1.2 && FMath::Abs((Aim - P->Controller().GetControlRotation()).GetNormalized().Pitch) < 1.2;
			}
			if (Elapsed > 9.f && Elapsed < 9.1f) { FSpectreAutopilot::Snap(TEXT("Roof_Bombers")); }
			P->SetHeld(EKeys::LeftMouseButton, bFire && !*bCooling);
			return false;
		}, 150.f);
		Pilot.Check(TEXT("The shield held at the first attempt"), [Restarts] { return *Restarts == 0; });
		Pilot.Check(TEXT("The player is back in their own body"), [P] { return P->Controller().GetViewTarget() == &P->Player() && !P->Player().GetOccupation(); });
	}

	/** Lifts whoever is nearest, and brings them along this path. */
	void Rescue(FSpectreAutopilot& Pilot, const TArray<FVector2D>& Way)
	{
		FSpectreAutopilot* P = &Pilot;
		Pilot.Add(TEXT("focus on somebody wounded"), [P](float)
		{
			ASpectreWounded* Found = nullptr;
			for (TActorIterator<ASpectreWounded> It(&P->World()); It; ++It)
			{
				if (It->CanInteract() && (!Found || It->GetDistanceTo(&P->Player()) < Found->GetDistanceTo(&P->Player()))) { Found = *It; }
			}
			if (Found) { P->Controller().SetControlRotation(FRotator(-20.0, (Found->GetActorLocation() - P->Player().GetActorLocation()).Rotation().Yaw, 0.0)); }
			return Found && P->Player().GetInteraction()->GetFocus() == Found;
		});
		Pilot.Tap(EKeys::E);
		Pilot.Check(TEXT("Somebody is carried"), [P] { return Cast<ASpectreWounded>(P->Player().GetOccupation()) != nullptr; });
		for (const FVector2D& Point : Way) { Travel(Pilot, Point.X, Point.Y); }
		Pilot.Check(TEXT("They are safe, and the hands are free"), [P] { return !P->Player().GetOccupation(); });
	}

	/** Walks towards a place where somebody will begin to speak. */
	void WalkInto(FSpectreAutopilot& Pilot, float X, float Y, FName DialogueId, const TArray<FName>& Preferred = {})
	{
		FSpectreAutopilot* P = &Pilot;
		const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
		Pilot.Add(TEXT("walk into ") + DialogueId.ToString(), [P, Bot, X, Y](float)
		{
			const bool bThere = P->Dialogue().IsActive() || Bot->Travel(FVector2D(X, Y), FApp::GetDeltaTime());
			if (bThere) { Bot->Stand(); }
			return bThere;
		}, 40.f);
		Pilot.Hear(DialogueId, Preferred);
	}

	/** Uses the thing that sends an event, after walking up to it from wherever a fight has ended. */
	void GoAndUse(FSpectreAutopilot& P, float X, float Y, FName EventId)
	{
		Travel(P, X, Y);
		P.UseSwitch(EventId);
	}

	void PlayAttack(FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Korriban/L_KorribanWar"), [](FSpectreTestGame& Game) { Paths::ReachPath(Game, ESpectrePath::Jedi); });
		P.Hear(TEXT("WarLanding"));
		WinFight(P, TEXT("Encounter.War.Landing"));
		P.CheckStage(Paths::RedValley, TEXT("Guns"));
		Travel(P, -4350.f, 650.f);
		Travel(P, -4000.f, 900.f);
		WinFight(P, TEXT("Encounter.War.Gun"));
		GoAndUse(P, -3700.f, 1070.f, TEXT("War.GunCharged"));
		GoAndUse(P, -3150.f, -1070.f, TEXT("War.GunCharged"));
		P.CheckStage(Paths::RedValley, TEXT("Gate"));
		WalkInto(P, -2150.f, 100.f, TEXT("WarEngineer"));
		WinFight(P, TEXT("Encounter.War.Gate"));
		P.Wait(1.5f);
		CheckWay(P, TEXT("through the gate"), FVector2D(-2200.f, 0.f), FVector2D(-800.f, 0.f));
		P.Shot(TEXT("War_Gate"));
		Travel(P, -1650.f, 160.f);
		WalkInto(P, -900.f, 0.f, TEXT("WarVorun"));
		WinFight(P, TEXT("Encounter.War.Vorun"));
	}
}

SPECTRE_TEST(FSpectrePlayCommitmentTest, "Play.CommitmentInTheCouncil")
bool FSpectrePlayCommitmentTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_CouncilChamber"), [](FSpectreTestGame& Game)
		{
			Paths::ReachEvidence(Game);
			Paths::Join(Game, ESpectreFaction::Jedi);
			Paths::Join(Game, ESpectreFaction::NewOrder);
			Game.Story->RecruitCompanion(TEXT("Nira"));
		});
		P.WalkPath({ { -300.f, 0.f }, { 300.f, 0.f }, { 1180.f, -60.f } });
		P.TalkTo(TEXT("Rhyne"), TEXT("RhyneCouncil"), { TEXT("Give"), TEXT("Hand"), TEXT("Wait") });
		P.CheckStage(Paths::Stand, TEXT("Choose"));

		// The page that says where one stands, by way of the menu.
		P.Tap(EKeys::Escape);
		P.ClickButton(TEXT("Paths"));
		P.CheckPanel(TEXT("Paths"));
		P.LeavePanel();

		// The warning is shown before anything happens, and no is an answer.
		P.Do(TEXT("start the conversation"), [&P] { P.Dialogue().StartDialogue(TEXT("RhyneCouncil")); });
		P.Add(TEXT("as far as the question"), [&P](float)
		{
			if (P.Controller().GetPathToConfirm() == ESpectrePath::Jedi) { return true; }
			const TArray<const FSpectreDialogueChoice*> Choices = P.Dialogue().GetAvailableChoices();
			const int32 Commit = Choices.IndexOfByPredicate([](const FSpectreDialogueChoice* Choice) { return Choice->ChoiceId == TEXT("Commit"); });
			P.Click(Commit == INDEX_NONE ? EKeys::E : Commit == 0 ? EKeys::One : EKeys::Two);
			return false;
		});
		P.Wait(0.3f);
		P.Shot(TEXT("Commitment_Warning"));
		P.Check(TEXT("Nothing has happened yet"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().CommittedPath == ESpectrePath::None; });
		P.Tap(EKeys::Two);
		P.Check(TEXT("No takes the player back to the question"), [&P] { return P.Controller().GetPathToConfirm() == ESpectrePath::None && P.Dialogue().IsActive(); });
		P.Answer(TEXT("RhyneCouncil"), { TEXT("Commit") });
		ExpectPath(P, ESpectrePath::Jedi);
		P.Check(TEXT("The mission begins"), [&P] { return P.AtStage(Paths::RedValley, TEXT("Muster")); });
	});
}

SPECTRE_TEST(FSpectrePlayQuietWordTest, "Play.QuietWordWithTheSenator")
bool FSpectrePlayQuietWordTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_DelegationHall"), [](FSpectreTestGame& Game)
		{
			Paths::ReachEvidence(Game);
			Paths::Join(Game, ESpectreFaction::Jedi);
		});
		P.WalkPath({ { -350.f, -160.f }, { -210.f, -240.f } });
		P.TalkTo(TEXT("Orlin"), TEXT("OrlinChoice"), { TEXT("Senate"), TEXT("Give"), TEXT("Know") });
		P.Do(TEXT("the oath"), [&P] { FSpectreTestGame Game(*P.World().GetGameInstance()); Paths::Commit(Game, ESpectrePath::Jedi); });
		P.WalkTo(80.f, -340.f);
		P.TalkTo(TEXT("Elira"), TEXT("ThornePlan"), { TEXT("Listen"), TEXT("Point"), TEXT("Rhyne"), TEXT("Join") });
		P.Check(TEXT("The alliance stands"), [&P] { return P.Subsystem<USpectreStorySubsystem>().HasFlag(SpectreTags::SenateAlliance_Active); });
		ExpectDone(P, Paths::QuietWord);
	});
}

SPECTRE_TEST(FSpectrePlayAttackTest, "Play.KorribanAttack")
bool FSpectrePlayAttackTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayAttack(P);
		P.Hear(TEXT("WarVorunLeaves"));
		P.Hear(TEXT("WarRhyneOrders"));
		P.CheckStage(Paths::RedValley, TEXT("Wounded"));
	});
}

namespace SpectreCommitmentJourneys
{
	bool PlayLastStand(FAutomationTestBase& Test, bool bAllied)
	{
		return LaunchJourney(Test, [bAllied](FSpectreAutopilot& P)
		{
			StartAt(P, TEXT("Korriban/L_KorribanWar"), [bAllied](FSpectreTestGame& Game)
			{
				Paths::ReachPath(Game, ESpectrePath::Jedi, ESpectreEvidenceRecipient::RepublicSenate);
				Talk(Game, TEXT("ThornePlan"), { bAllied ? FName(TEXT("Join")) : FName(TEXT("Refuse")) });
				Talk(Game, TEXT("WarLanding"));
				Paths::Dispatch(Game, { TEXT("War.Landed"), TEXT("Encounter.War.Landing"), TEXT("Encounter.War.Gun"), TEXT("War.GunCharged"), TEXT("War.GunCharged"), TEXT("Encounter.War.Gate") });
				Talk(Game, TEXT("WarVorun"));
				Paths::Dispatch(Game, { TEXT("Encounter.War.Vorun") });
				Talk(Game, TEXT("WarVorunLeaves"));
			});
			P.Hear(TEXT("WarRhyneOrders"));
			P.Do(TEXT("into the court"), [&P] { P.Player().TeleportTo(FVector(-900.0, 0.0, 100.0), FRotator::ZeroRotator); });
			WinFight(P, TEXT("Encounter.War.Rear"));
			// Round the statues, which stand in the way of everybody who can't fly.
			Travel(P, 390.f, -430.f);
			Rescue(P, { { 100.f, -380.f }, { -700.f, -380.f }, { -1200.f, -330.f } });
			Travel(P, -760.f, 440.f);
			Rescue(P, { { -760.f, 100.f }, { -1200.f, -330.f } });
			Travel(P, -300.f, 380.f);
			Travel(P, 390.f, 430.f);
			P.Shot(TEXT("War_Wounded"));
			Rescue(P, { { 100.f, 330.f }, { -700.f, -100.f }, { -1200.f, -330.f } });
			P.CheckStage(Paths::RedValley, TEXT("LastStand"));
			P.Wait(1.5f);
			Travel(P, 700.f, 0.f);
			Travel(P, 1100.f, 0.f);
			P.Shot(TEXT("War_Pass"));
			WalkInto(P, 2150.f, 0.f, bAllied ? TEXT("RhyneCarried") : TEXT("RhyneFalls"));
			P.Check(TEXT("Whether Rhyne lives"), [&P, bAllied] { return P.Subsystem<USpectreStorySubsystem>().GetState().IsAlive(SpectreCharacters::Rhyne) == bAllied; });
			P.CheckStage(Paths::RedValley, TEXT("Return"));
			Travel(P, 2020.f, 100.f);
			P.UseProp(TEXT("TravelReturn"), { TEXT("Crossroads") });
			P.AwaitMap(TEXT("L_Crossroads"));
			P.Jump(TEXT("L_CouncilChamber"));
			P.WalkPath({ { -300.f, 0.f }, { 300.f, 0.f }, { 1180.f, 80.f } });
			P.TalkTo(TEXT("CouncilMaster"), TEXT("CouncilAfterWar"));
			ExpectDone(P, Paths::RedValley);
		});
	}
}

SPECTRE_TEST(FSpectrePlayRhyneFallsTest, "Play.KorribanRhyneFalls")
bool FSpectrePlayRhyneFallsTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlayLastStand(*this, false); }

SPECTRE_TEST(FSpectrePlayRhyneLivesTest, "Play.KorribanRhyneLives")
bool FSpectrePlayRhyneLivesTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlayLastStand(*this, true); }

SPECTRE_TEST(FSpectrePlayDefenceTest, "Play.KorribanDefence")
bool FSpectrePlayDefenceTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Coruscant/L_SithHouse"), [](FSpectreTestGame& Game)
		{
			Paths::ReachEvidence(Game, true);
			Paths::Decide(Game, ESpectreEvidenceRecipient::None);
		});
		P.Do(TEXT("into the hall"), [&P] { P.Player().TeleportTo(FVector(1650.0, 300.0, 100.0), FRotator::ZeroRotator); });
		Meet(P, TEXT("Vorun"));
		P.TalkTo(TEXT("Vorun"), TEXT("VorunChoice"), { TEXT("Commit") });
		ExpectPath(P, ESpectrePath::Sith);
		P.Jump(TEXT("Korriban/L_KorribanDefence"));
		P.Shot(TEXT("Defence_Court"));
		Meet(P, TEXT("Shyrra"));
		P.TalkTo(TEXT("Shyrra"), TEXT("ShyrraWar"), { TEXT("Shield"), TEXT("Spare") });
		WinFight(P, TEXT("Encounter.Defence.Wall"));
		P.CheckStage(Paths::Wall, TEXT("Power"));
		P.Wait(1.5f);
		Travel(P, -300.f, -780.f);
		Travel(P, -300.f, -1100.f);
		GoAndUse(P, -720.f, -1180.f, TEXT("Defence.CellReset"));
		GoAndUse(P, 150.f, -1420.f, TEXT("Defence.CellReset"));
		GoAndUse(P, -190.f, -1770.f, TEXT("Defence.CellReset"));
		ExpectFlag(P, TEXT("Defence_ShieldUp"));
		Travel(P, 120.f, -1700.f);
		Travel(P, 150.f, -1100.f);
		Travel(P, -300.f, -1050.f);
		Travel(P, -300.f, -700.f);
		Travel(P, -1000.f, 0.f);
		Travel(P, -2500.f, 0.f);
		Travel(P, -3450.f, 60.f);
		WinFight(P, TEXT("Encounter.Defence.Field"));
		Travel(P, -5540.f, 0.f);
		P.UseSwitch(TEXT("Defence.BeaconDown"));
		P.CheckStage(Paths::Wall, TEXT("Knight"));
		WalkInto(P, -4750.f, 0.f, TEXT("DefenceSelan"));
		WinFight(P, TEXT("Encounter.Defence.Selan"));
		Meet(P, TEXT("Selan"));
		P.TalkTo(TEXT("Selan"), TEXT("SelanFate"), { TEXT("Release") });
		ExpectFlag(P, TEXT("Selan_Released"));
		Travel(P, -1900.f, 0.f);
		Travel(P, -1100.f, 0.f);
		Travel(P, 200.f, 250.f);
		Meet(P, TEXT("Malivar"));
		P.TalkTo(TEXT("Malivar"), TEXT("MalivarHolo"), { TEXT("Wall") });
		ExpectDone(P, Paths::Wall);
	});
}

/** Nobody is lost below a level: neither the player, nor somebody whose death a fight is waiting for. */
SPECTRE_TEST(FSpectrePlayFallingTest, "Play.FallingOutOfTheWorld")
bool FSpectrePlayFallingTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	AddExpectedMessagePlain(TEXT("fell out of the world"), ELogVerbosity::Warning, EAutomationExpectedErrorFlags::Contains, 2);
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Korriban/L_KorribanWar"), [](FSpectreTestGame& Game) { Paths::ReachPath(Game, ESpectrePath::Jedi); });
		P.Hear(TEXT("WarLanding"));
		P.Wait(2.f);
		const TSharedRef<TWeakObjectPtr<ASpectreEnemyCharacter>> Fallen = MakeShared<TWeakObjectPtr<ASpectreEnemyCharacter>>();
		P.Do(TEXT("both go over the edge"), [&P, Fallen]
		{
			const ASpectreEncounter* Encounter = FindStoryFight(P, TEXT("Encounter.War.Landing"));
			if (!Encounter || Encounter->GetEnemies().IsEmpty()) { P.GetTest().AddError(TEXT("Nobody to push.")); return; }
			*Fallen = Encounter->GetEnemies()[0];
			Fallen->Get()->TeleportTo(FVector(60000.0, 0.0, -300.0), FRotator::ZeroRotator, false, true);
			P.Player().TeleportTo(FVector(60000.0, 900.0, -300.0), FRotator::ZeroRotator, false, true);
		});
		P.Wait(2.5f);
		P.Check(TEXT("The player stands on the ground again"), [&P] { return P.Player().GetActorLocation().Z > 0.0 && P.Player().GetActorLocation().X < 10000.0; });
		P.Check(TEXT("So does the enemy"), [Fallen] { return Fallen->IsValid() && Fallen->Get()->GetActorLocation().Z > 0.0 && Fallen->Get()->GetActorLocation().X < 10000.0; });
		WinFight(P, TEXT("Encounter.War.Landing"));
	});
}

/** The other answer to Darth Shyrra: the youngest ones stand in front. */
SPECTRE_TEST(FSpectrePlayInitiatesTest, "Play.KorribanInitiates")
bool FSpectrePlayInitiatesTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Korriban/L_KorribanDefence"), [](FSpectreTestGame& Game) { Paths::ReachPath(Game, ESpectrePath::Sith); });
		Meet(P, TEXT("Shyrra"));
		P.TalkTo(TEXT("Shyrra"), TEXT("ShyrraWar"), { TEXT("Doubt"), TEXT("Spend") });
		ExpectFlag(P, TEXT("Defence_InitiatesSpent"));
		WinFight(P, TEXT("Encounter.Defence.Wall"));
		P.CheckStage(Paths::Wall, TEXT("Power"));
	});
}

namespace SpectreCommitmentJourneys
{
	/** Speaks with the four at the door, and pays for two works. */
	void Settle(FSpectreAutopilot& P, const TArray<FName>& Works, bool bWelcome)
	{
		P.CheckStage(Paths::Roof, TEXT("Recruit"));
		P.WalkPath({ { 0.f, -800.f }, { 0.f, -300.f }, { 40.f, 80.f } });
		P.TalkTo(TEXT("Jorad"), TEXT("RoofArrival"));
		for (const TPair<FName, FName>& Visitor : { TPair<FName, FName>(TEXT("DoubtingPadawan"), TEXT("VisitorPadawan")), TPair<FName, FName>(TEXT("SithInitiate"), TEXT("VisitorDefector")), TPair<FName, FName>(TEXT("VillageHealer"), TEXT("VisitorHealer")), TPair<FName, FName>(TEXT("OldGunner"), TEXT("VisitorGunner")) })
		{
			P.WalkTo(0.f, -100.f);
			Meet(P, Visitor.Key);
			P.TalkTo(Visitor.Key, Visitor.Value, bWelcome ? TArray<FName>{ TEXT("Join") } : TArray<FName>{ TEXT("Home"), TEXT("Refuse") });
		}
		P.CheckStage(Paths::Roof, TEXT("Build"));
		P.WalkPath({ { 0.f, -100.f }, { -30.f, 230.f } });
		P.UseProp(TEXT("RoofWorks"), Works);
		P.WalkTo(20.f, 100.f);
		P.TalkTo(TEXT("Jorad"), TEXT("JoradRoof"), { TEXT("Ready") });
		P.CheckStage(Paths::Roof, TEXT("Ground"));
	}

	bool PlaySiege(FAutomationTestBase& Test, const FString& Level, ESpectreBaseWorld Place, bool bToTheEnd, bool bWelcome = true)
	{
		return LaunchJourney(Test, [Level, Place, bToTheEnd, bWelcome](FSpectreAutopilot& P)
		{
			StartAt(P, TEXT("L_TempleWorkshop"), [Place](FSpectreTestGame& Game)
			{
				Paths::ReachEvidence(Game);
				Game.Story->ChooseBaseWorld(Place);
				for (const FName Topic : FSpectreStoryRules::GetOpenFoundingTopics(Game.State())) { Game.Story->SetNewOrderTerm(Topic, TEXT("Agreed")); }
				Game.Story->Initiate(ESpectreFaction::NewOrder);
				Paths::Fund(Game, 4000);
				Paths::Decide(Game, ESpectreEvidenceRecipient::None);
				Game.Story->SetFlag(FGameplayTag::RequestGameplayTag(TEXT("Story.Jorad_Heard_JediTooPolitical")));
			});
			if (bToTheEnd)
			{
				P.Do(TEXT("into the small court"), [&P] { P.Player().TeleportTo(FVector(-60.0, -640.0, 100.0), FRotator(0.0, -90.0, 0.0)); });
				Meet(P, TEXT("Jorad"));
				P.TalkTo(TEXT("Jorad"), TEXT("JoradChoice"), { TEXT("Commit") });
			}
			else { P.Do(TEXT("sign"), [&P] { FSpectreTestGame Game(*P.World().GetGameInstance()); Paths::Commit(Game, ESpectrePath::NewOrder); }); }
			ExpectPath(P, ESpectrePath::NewOrder);
			P.Jump(Level);
			P.Shot(FPaths::GetBaseFilename(Level));
			Settle(P, bToTheEnd ? TArray<FName>{ TEXT("Shield"), TEXT("Sentries") } : TArray<FName>{ TEXT("Infirmary"), TEXT("Workshop") }, bWelcome);
			Travel(P, -500.f, 0.f);
			Travel(P, -1150.f, -150.f);
			WinFight(P, TEXT("Encounter.Roof.West"));
			P.CheckStage(Paths::Roof, TEXT("Sky"));
			Travel(P, -900.f, 0.f);
			Travel(P, -300.f, 0.f);
			Travel(P, 260.f, 120.f);
			Travel(P, 340.f, 470.f);
			P.UseSwitch(TEXT("Roof.ToTop"));
			P.Wait(0.5f);
			P.Check(TEXT("On the roof"), [&P] { return P.Player().GetActorLocation().Y > 11000.0; });
			P.WalkTo(0.f, 11830.f);
			P.Shot(TEXT("Roof_Top"));
			ClearTheSky(P);
			P.CheckStage(Paths::Roof, TEXT("Breach"));
			P.WalkPath({ { -300.f, 11700.f }, { -590.f, 11440.f } });
			P.UseSwitch(TEXT("Roof.ToHall"));
			P.Wait(0.5f);
			Travel(P, 300.f, 0.f);
			Travel(P, 850.f, 0.f);
			WinFight(P, TEXT("Encounter.Roof.East"));
			GoAndUse(P, 1460.f, 340.f, TEXT("Roof.DoorSealed"));
			GoAndUse(P, 2290.f, 190.f, TEXT("Roof.DoorSealed"));
			Travel(P, 1000.f, 0.f);
			WalkInto(P, 600.f, 0.f, TEXT("RoofSpeech"));
			WinFight(P, TEXT("Encounter.Roof.Captains"));
			Travel(P, 0.f, 60.f);
			Meet(P, TEXT("Jorad"));
			P.TalkTo(TEXT("Jorad"), TEXT("JoradRoof"), { TEXT("Invite") });
			ExpectFlag(P, TEXT("NewOrder_FirstSiegeHeld"));
			ExpectDone(P, Paths::Roof);
		});
	}
}

SPECTRE_TEST(FSpectrePlayRylothTest, "Play.NewOrderOnRyloth")
bool FSpectrePlayRylothTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlaySiege(*this, TEXT("NewOrder/L_TempleRyloth"), ESpectreBaseWorld::Ryloth, true); }

/** Whoever sends everybody away has to hold it alone. It has to be possible. */
SPECTRE_TEST(FSpectrePlayAloneTest, "Play.NewOrderAlone")
bool FSpectrePlayAloneTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlaySiege(*this, TEXT("NewOrder/L_TempleBothawui"), ESpectreBaseWorld::Bothawui, false, false); }

SPECTRE_TEST(FSpectrePlayBothawuiTest, "Play.NewOrderOnBothawui")
bool FSpectrePlayBothawuiTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlaySiege(*this, TEXT("NewOrder/L_TempleBothawui"), ESpectreBaseWorld::Bothawui, false); }

SPECTRE_TEST(FSpectrePlayOrdMantellTest, "Play.NewOrderOnOrdMantell")
bool FSpectrePlayOrdMantellTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlaySiege(*this, TEXT("NewOrder/L_TempleOrdMantell"), ESpectreBaseWorld::OrdMantell, false); }

namespace SpectreCommitmentJourneys
{
	bool PlayHeist(FAutomationTestBase& Test, FName Way, bool bPolite)
	{
		return LaunchJourney(Test, [Way, bPolite](FSpectreAutopilot& P)
		{
			StartAt(P, TEXT("L_LowerLevels"), [](FSpectreTestGame& Game)
			{
				Paths::ReachEvidence(Game, false, true);
				Paths::Join(Game, ESpectreFaction::GildedFang);
				Paths::Decide(Game, ESpectreEvidenceRecipient::None);
			});
			P.Do(TEXT("into the court"), [&P] { P.Player().TeleportTo(FVector(3500.0, 0.0, 100.0), FRotator::ZeroRotator); });
			Meet(P, TEXT("Vorga"));
			P.TalkTo(TEXT("Vorga"), TEXT("VorgaChoice"), { TEXT("Commit") });
			ExpectPath(P, ESpectrePath::Criminal);
			Meet(P, TEXT("Raxen"));
			P.TalkTo(TEXT("Raxen"), TEXT("RaxenHeist"), { Way, TEXT("Go") });
			P.AwaitMap(TEXT("L_HolocronVault"));
			P.Hear(TEXT("HeistArrival"));
			P.Wait(0.3f);
			P.CheckReturnPoints();
			P.Shot(TEXT("Heist_Inside"));
			if (Way == TEXT("Drains"))
			{
				P.WalkTo(-3350.f, -400.f);
				P.Sneak({ { -3350.f, 0.f }, { -2700.f, 0.f }, { -2700.f, 420.f }, { -2430.f, 440.f } });
				P.Sneak({ { -2700.f, 420.f }, { -2700.f, 0.f }, { -1900.f, 0.f }, { -1900.f, 420.f }, { -1630.f, 440.f } });
			}
			else if (Way == TEXT("Laundry")) { P.WalkPath({ { -1250.f, -500.f }, { -1150.f, -560.f }, { -1090.f, -760.f } }); }
			else { P.WalkTo(-230.f, 440.f); }
			if (Way != TEXT("Pass"))
			{
				const TArray<FVector2D> OutOf = Way == TEXT("Drains") ? TArray<FVector2D>{ { -1900.f, 420.f }, { -1900.f, 0.f } } : TArray<FVector2D>{ { -1250.f, -520.f }, { -1250.f, 0.f } };
				TArray<FVector2D> Past = OutOf;
				Past.Append({ { -500.f, 0.f }, { -500.f, 420.f }, { -230.f, 440.f } });
				P.Sneak(Past);
			}
			P.Sneak({ { -500.f, 420.f }, { -500.f, 0.f }, { 300.f, 0.f }, { 300.f, 420.f }, { 40.f, 440.f } });
			P.Sneak({ { 300.f, 420.f }, { 300.f, 0.f }, { 800.f, 0.f }, { 1000.f, 200.f } });
			P.CheckNeverNoticed();
			P.CheckStage(Paths::Holocrons, TEXT("Seals"));
			P.WalkTo(1000.f, 330.f);
			P.UseProp(TEXT("VaultVerse"));
			P.WalkTo(1000.f, -330.f);
			P.UseProp(TEXT("VaultPlaque"));
			P.WalkTo(1270.f, 240.f);
			P.Shot(TEXT("Heist_Stones"));
			P.UseProp(TEXT("VaultStones"), { TEXT("Eye") });
			ExpectFlag(P, TEXT("Vault_Open"), false);
			// The first stone alone, then the rest: a different answer each time, so by hand.
			P.UseProp(TEXT("VaultStones"), { TEXT("Hand"), TEXT("Leave") });
			P.UseProp(TEXT("VaultStones"), { TEXT("Eye"), TEXT("Leave") });
			P.UseProp(TEXT("VaultStones"), { TEXT("Flame") });
			ExpectFlag(P, TEXT("Vault_Open"));
			P.Wait(1.5f);
			P.WalkPath({ { 1250.f, 0.f }, { 1700.f, 0.f } });
			P.Shot(TEXT("Heist_Vault"));
			P.WalkTo(1960.f, 210.f);
			P.UseProp(TEXT("FourthHolocron"), { bPolite ? FName(TEXT("Leave")) : FName(TEXT("Take")) });
			for (const float Y : { 190.f, 0.f, -190.f })
			{
				P.WalkTo(1990.f, Y);
				P.UseSwitch(TEXT("Heist.HolocronTaken"));
			}
			P.CheckStage(Paths::Holocrons, TEXT("Caught"));
			P.WalkPath({ { 1700.f, 0.f }, { 1050.f, 30.f } });
			P.TalkTo(TEXT("Meral"), TEXT("MeralCaught"), { bPolite ? FName(TEXT("Sorry")) : FName(TEXT("Aside")), TEXT("Vorga") });
			WinFight(P, TEXT("Encounter.Heist.Guard"));
			P.Wait(1.5f);
			Travel(P, 250.f, 0.f);
			Travel(P, 250.f, -810.f);
			P.UseSwitch(TEXT("Heist.Away"));
			P.AwaitMap(TEXT("L_LowerLevels"));
			P.CheckStage(Paths::Holocrons, TEXT("Return"));
			P.Do(TEXT("into the court"), [&P] { P.Player().TeleportTo(FVector(3500.0, 0.0, 100.0), FRotator::ZeroRotator); });
			Meet(P, TEXT("Vorga"));
			P.TalkTo(TEXT("Vorga"), TEXT("VorgaHolocrons"), { bPolite ? FName(TEXT("All")) : FName(TEXT("Three")) });
			ExpectDone(P, Paths::Holocrons);
			ExpectFlag(P, TEXT("Holocron_KeptBack"), !bPolite);
		});
	}
}

SPECTRE_TEST(FSpectrePlayHeistPassTest, "Play.HeistWithAPass")
bool FSpectrePlayHeistPassTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlayHeist(*this, TEXT("Pass"), true); }

SPECTRE_TEST(FSpectrePlayHeistLaundryTest, "Play.HeistWithTheLaundry")
bool FSpectrePlayHeistLaundryTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlayHeist(*this, TEXT("Laundry"), false); }

SPECTRE_TEST(FSpectrePlayHeistDrainsTest, "Play.HeistThroughTheDrains")
bool FSpectrePlayHeistDrainsTest::RunTest(const FString&) { return SpectreCommitmentJourneys::PlayHeist(*this, TEXT("Drains"), true); }

/** Only the fight on the way out, between a wall, two doorways and a corridor: worth playing often. */
SPECTRE_TEST(FSpectrePlayHeistGuardsTest, "Play.HeistGuards")
bool FSpectrePlayHeistGuardsTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("Coruscant/L_HolocronVault"), [](FSpectreTestGame& Game)
		{
			Paths::ReachPath(Game, ESpectrePath::Criminal);
			Talk(Game, TEXT("RaxenHeist"), { TEXT("Pass"), TEXT("Go") });
			Talk(Game, TEXT("HeistArrival"));
			Paths::Dispatch(Game, { TEXT("Heist.Anteroom") });
			for (const FName Stone : { FName(TEXT("Hand")), FName(TEXT("Eye")) }) { Talk(Game, TEXT("VaultStones"), { Stone, TEXT("Leave") }); }
			Talk(Game, TEXT("VaultStones"), { TEXT("Flame") });
			Paths::Dispatch(Game, { TEXT("Heist.HolocronTaken"), TEXT("Heist.HolocronTaken"), TEXT("Heist.HolocronTaken") });
		});
		P.CheckStage(Paths::Holocrons, TEXT("Caught"));
		P.Do(TEXT("into the anteroom"), [&P]
		{
			P.Player().TeleportTo(FVector(1080.0, 30.0, 100.0), FRotator(0.0, 180.0, 0.0));
			FSpectreTestGame Game(*P.World().GetGameInstance());
			Talk(Game, TEXT("MeralCaught"), { TEXT("Aside"), TEXT("Vorga") });
		});
		WinFight(P, TEXT("Encounter.Heist.Guard"));
	});
}

/** A guard whose mind has stopped is shaken awake, or the bell would ring for ever. */
SPECTRE_TEST(FSpectrePlayStandstillTest, "Play.StandingStill")
bool FSpectrePlayStandstillTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	AddExpectedMessagePlain(TEXT("is shaken awake"), ELogVerbosity::Warning, EAutomationExpectedErrorFlags::Contains, 0);
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_TransportYard"), [](FSpectreTestGame& Game)
		{
			SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
			for (const FName Notice : { FName(TEXT("Vorn")), FName(TEXT("Ghakko")), FName(TEXT("Tarin")) }) { SpectreCoruscantTests::CloseContract(Game, Notice, TEXT("Kill")); }
			Talk(Game, TEXT("BountyBoard"), { TEXT("Sign") });
			Talk(Game, TEXT("OrlinLetter"));
			Talk(Game, TEXT("RaalTernDoor"));
			SpectreInvestigationTests::Investigate(Game);
			Paths::SolveCases(Game);
			Paths::Decide(Game, ESpectreEvidenceRecipient::None);
			Talk(Game, TEXT("ArrestBoard"), { TEXT("Read"), TEXT("Take") });
			Talk(Game, TEXT("ArrestCamp"));
			Talk(Game, TEXT("ArrestLetter"));
		});
		P.Do(TEXT("to Pell Damar"), [&P]
		{
			P.Player().TeleportTo(FVector(180.0, 10.0, 100.0), FRotator::ZeroRotator);
			FSpectreTestGame Game(*P.World().GetGameInstance());
			Talk(Game, TEXT("PellMeeting"), { TEXT("Letter"), TEXT("Three"), TEXT("Leave"), TEXT("Refuse") });
		});
		P.Wait(1.f);
		P.Do(TEXT("their mind stops"), [&P]
		{
			for (TActorIterator<ASpectreEnemyController> It(&P.World()); It; ++It) { It->StopThinking(); }
		});
		P.Wait(12.f);
		P.Check(TEXT("Somebody was shaken awake"), [&P]
		{
			for (TActorIterator<ASpectreEnemyController> It(&P.World()); It; ++It) { if (It->GetWakings() > 0) { return true; } }
			return false;
		});
		WinFight(P, TEXT("Encounter.Arrest.Pell"));
	});
}

SPECTRE_TEST(FSpectrePlayArrestTest, "Play.TheArrest")
bool FSpectrePlayArrestTest::RunTest(const FString&)
{
	using namespace SpectreCommitmentJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		StartAt(P, TEXT("L_Crossroads"), [](FSpectreTestGame& Game)
		{
			SpectreCoruscantTests::Settle(Game, ESpectreEscapeMethod::Solo);
			for (const FName Notice : { FName(TEXT("Vorn")), FName(TEXT("Ghakko")), FName(TEXT("Tarin")) }) { SpectreCoruscantTests::CloseContract(Game, Notice, TEXT("Kill")); }
			Talk(Game, TEXT("BountyBoard"), { TEXT("Sign") });
			Talk(Game, TEXT("OrlinLetter"));
			Talk(Game, TEXT("RaalTernDoor"));
			SpectreInvestigationTests::Investigate(Game);
			Paths::SolveCases(Game);
			Paths::Decide(Game, ESpectreEvidenceRecipient::None);
		});
		P.CheckStage(Paths::Arrest, TEXT("Board"));
		P.WalkTo(230.f, -760.f);
		P.UseProp(TEXT("ArrestBoard"), { TEXT("Read"), TEXT("Take") });
		P.Jump(TEXT("L_TransportYard"));
		P.WalkPath({ { -900.f, 0.f }, { -500.f, 200.f }, { -410.f, 270.f } });
		P.UseProp(TEXT("ArrestCamp"));
		P.WalkPath({ { -300.f, 100.f }, { 50.f, 0.f }, { 60.f, -310.f } });
		P.UseProp(TEXT("ArrestLetter"));
		P.CheckStage(Paths::Arrest, TEXT("Meet"));
		P.WalkPath({ { 60.f, -100.f }, { 220.f, 10.f } });
		P.TalkTo(TEXT("PellDamar"), TEXT("PellMeeting"), { TEXT("Letter"), TEXT("Three"), TEXT("Leave"), TEXT("Refuse") });
		WinFight(P, TEXT("Encounter.Arrest.Pell"));
		P.Check(TEXT("The Order has expelled the player"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().GetFaction(ESpectreFaction::Jedi).bExpelled; });
		P.Jump(TEXT("L_Crossroads"));
		P.WalkTo(230.f, -760.f);
		P.UseProp(TEXT("ArrestBoard"));
		ExpectDone(P, Paths::Arrest);
	});
}

#endif

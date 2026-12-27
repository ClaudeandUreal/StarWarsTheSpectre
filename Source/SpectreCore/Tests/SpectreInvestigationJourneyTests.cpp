// Star Wars: The Spectre - plays the investigation in its levels by pressing keys, from the delegation to Korriban (GDD 6 to 8.1).

#include "Tests/SpectreFighterBot.h"
#include "Tests/SpectreInvestigationStory.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/SpectreCombatComponent.h"
#include "Story/SpectreCast.h"
#include "World/SpectreMissionActors.h"

namespace SpectreInvestigationJourneys
{
	namespace Story = SpectreInvestigationTests;

	/** Gets the story to where a journey begins, then goes to its level. */
	void BeginAt(FSpectreAutopilot& P, const FString& Level, TFunction<void(FSpectreTestGame&)> Before)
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

	void BoardWreck(FSpectreTestGame& Game, FName Passage)
	{
		Story::ReachSenate(Game);
		Story::HearDelegation(Game);
		Talk(Game, Passage);
	}

	/** Everything up to the freight lift of the Cinderworks. */
	void ReachDeck(FSpectreTestGame& Game)
	{
		BoardWreck(Game, TEXT("ShuttleCrate"));
		Story::SearchWreck(Game);
		Story::FindSticker(Game);
		Story::ClearCinderworks(Game);
	}

	void CheckFlag(FSpectreAutopilot& P, const TCHAR* Name, bool bExpected = true)
	{
		P.Check(FString(Name) + (bExpected ? TEXT(" is remembered") : TEXT(" is not set")), [&P, Name, bExpected]
		{
			return P.Subsystem<USpectreStorySubsystem>().HasFlag(FGameplayTag::RequestGameplayTag(FName(FString(TEXT("Story.")) + Name))) == bExpected;
		});
	}

	void CheckDone(FSpectreAutopilot& P, FName QuestId)
	{
		P.Check(QuestId.ToString() + TEXT(" is completed"), [&P, QuestId] { return P.Quests().GetStatus(QuestId) == ESpectreQuestStatus::Completed; });
	}

	/** Fights JINX-7 until there is an opening, and then uses it, or lets it pass. */
	void FightJinx(FSpectreAutopilot& Pilot, bool bAttach)
	{
		FSpectreAutopilot* P = &Pilot;
		const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
		const TSharedRef<int32> Windows = MakeShared<int32>(0);
		const TSharedRef<float> Next = MakeShared<float>(10.f);
		Pilot.Add(TEXT("the duel begins"), [P, Bot](float)
		{
			const ASpectreEncounter* Encounter = FindStoryFight(*P, TEXT("Tracker.DuelOver"));
			if (!Encounter || !Encounter->IsRunning() || Encounter->CountAlive() == 0) { return false; }
			Bot->Begin();
			FixTheDice();
			return true;
		});
		Pilot.Add(TEXT("duel with JINX-7"), [P, Bot, Windows, Next, bAttach](float Elapsed)
		{
			if (!P->AtStage(Story::Signal, TEXT("Duel")))
			{
				P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] Duel with JINX-7: over after %.1f s, %d openings, health %.0f"), Elapsed, *Windows, P->Player().GetCombat()->GetState().Health));
				Bot->End();
				return true;
			}
			TActorIterator<ASpectreTracker> Tracker(&P->World());
			*Windows = Tracker ? Tracker->GetWindows() : 0;
			if (P->Controller().IsDefeated())
			{
				P->GetTest().AddError(FString::Printf(TEXT("JINX-7 defeated the player after %.1f s: %d openings, %d hits dealt, %d taken for %.0f."), Elapsed, *Windows, Bot->Tally.HitsDealt, Bot->Tally.HitsTaken, Bot->Tally.DamageTaken));
				P->ReleaseAll();
				return true;
			}
			if (!Bot->Me().GetState().bArmed)
			{
				Bot->Stand();
				P->Click(EKeys::T);
				return false;
			}
			if (bAttach && Tracker && Tracker->IsOpen())
			{
				if (P->Player().GetInteraction()->GetFocus() == *Tracker)
				{
					Bot->Stand();
					P->Click(EKeys::E);
				}
				else
				{
					Bot->Travel(FVector2D(Tracker->GetActorLocation()), FApp::GetDeltaTime());
				}
				return false;
			}
			if (Elapsed >= *Next)
			{
				*Next += 10.f;
				const USpectreCombatComponent* Foe = Bot->Nearest();
				P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] duel at %.0f s: player %s health %.0f, player doing %s, nearest %s %s doing %s, health %.0f posture %.0f, dealt %d, taken %d, openings %d"), Elapsed, *P->Player().GetActorLocation().ToCompactString(), P->Player().GetCombat()->GetState().Health,
					*(FString::FromInt(static_cast<int32>(Bot->Me().GetState().Action)) + TEXT(" ") + Bot->Me().GetState().MoveId.ToString()), Foe ? *Foe->CombatantId.ToString() : TEXT("nobody"), Foe ? *Foe->GetOwner()->GetActorLocation().ToCompactString() : TEXT(""), Foe ? *(FString::FromInt(static_cast<int32>(Foe->GetState().Action)) + TEXT(" ") + Foe->GetState().MoveId.ToString()) : TEXT(""), Foe ? Foe->GetState().Health : 0.f, Foe ? Foe->GetState().Posture : 0.f, Bot->Tally.HitsDealt, Bot->Tally.HitsTaken, *Windows));
			}
			Duelist(*Bot, FApp::GetDeltaTime());
			Bot->Watch(FApp::GetDeltaTime());
			return false;
		}, 150.f);
		Pilot.Check(TEXT("There was at least one opening"), [Windows, bAttach] { return !bAttach || *Windows > 0; });
		Pilot.Wait(0.2f);
	}
}

SPECTRE_TEST(FSpectrePlayDelegationTest, "Play.NeutralDelegation")
bool FSpectrePlayDelegationTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("L_SenateOffices"), [](FSpectreTestGame& Game) { Story::ReachSenate(Game); });
		P.WalkPath({ { 500.f, 100.f }, { 700.f, 200.f }, { 960.f, 260.f }, { 1230.f, 260.f } });
		P.UseProp(TEXT("DelegationDoor"), { TEXT("In") });
		P.AwaitMap(TEXT("L_DelegationHall"));
		P.WalkTo(-600.f, 0.f);
		P.Shot(TEXT("Delegation_Hall"));
		P.CheckStage(Story::Delegation, TEXT("Audience"));
		P.WalkPath({ { -350.f, -160.f }, { -210.f, -240.f } });
		P.TalkTo(TEXT("Orlin"), TEXT("OrlinWelcome"));
		P.WalkPath({ { -250.f, 0.f }, { -270.f, 290.f } });
		P.TalkTo(TEXT("Veyr"), TEXT("VeyrProgress"));
		P.WalkTo(90.f, 390.f);
		P.TalkTo(TEXT("Sura"), TEXT("SuraDelegation"));
		P.WalkPath({ { 380.f, 410.f }, { 580.f, 260.f } });
		P.TalkTo(TEXT("Nalia"), TEXT("NaliaDelegation"), { TEXT("Accept") });
		P.WalkPath({ { 700.f, 0.f }, { 650.f, -230.f } });
		P.TalkTo(TEXT("Beran"), TEXT("BeranDelegation"));
		P.WalkPath({ { 420.f, -410.f }, { 260.f, -420.f } });
		P.TalkTo(TEXT("Elira"), TEXT("ThorneOversight"), { TEXT("Jedi"), TEXT("Agree") });
		P.WalkPath({ { 0.f, -400.f }, { -250.f, -180.f }, { -600.f, 240.f } });
		P.TalkTo(TEXT("RaalTern"), TEXT("TernSecurity"), { TEXT("Else") });
		P.CheckStage(Story::Delegation, TEXT("Charge"));
		P.WalkPath({ { -350.f, -160.f }, { -210.f, -240.f } });
		P.TalkTo(TEXT("Orlin"), TEXT("OrlinCharge"));
		P.CheckStage(Story::Passage, TEXT("Passage"));
		// Out through the corridor to the pad, and into somebody else's crate.
		P.WalkPath({ { -200.f, 330.f }, { 420.f, 340.f }, { 800.f, 60.f }, { 1100.f, 0.f }, { 2300.f, 0.f }, { 2650.f, 40.f }, { 2650.f, 330.f }, { 2740.f, 440.f } });
		P.Shot(TEXT("Delegation_Pad"));
		P.TalkTo(TEXT("DelegationGuard"), TEXT("GuardPassage"), { TEXT("Leave") });
		P.WalkPath({ { 3000.f, 450.f }, { 3390.f, 450.f } });
		P.UseProp(TEXT("ShuttleCrate"), { TEXT("Hide") });
		P.AwaitMap(TEXT("L_HarrowerWreck"));
		CheckFlag(P, TEXT("Passage_Stowaway"));
		P.Hear(TEXT("HarrowerArrival"));
		P.CheckStage(Story::Wreck, TEXT("Search"));
	});
}

SPECTRE_TEST(FSpectrePlayWreckTest, "Play.HarrowerWreck")
bool FSpectrePlayWreckTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("Harrower/L_HarrowerWreck"), [](FSpectreTestGame& Game) { BoardWreck(Game, TEXT("ShuttleCrate")); });
		P.Hear(TEXT("HarrowerArrival"));
		P.Check(TEXT("A stowaway climbs out among the cargo"), [&P] { return FVector::Dist2D(P.Player().GetActorLocation(), FVector(1700.f, -1140.f, 0.f)) < 260.0; });
		P.Shot(TEXT("Harrower_Cargo"));
		WinFight(P, TEXT("Encounter.Harrower.Scavengers"));
		Travel(P, 1010.f, -700.f);
		P.UseProp(TEXT("HarrowerCargo"), { TEXT("Tin") });
		Travel(P, 1350.f, -420.f);
		P.WalkPath({ { 1350.f, -100.f }, { 1250.f, 60.f }, { 1250.f, 400.f }, { 1160.f, 670.f } });
		P.UseProp(TEXT("HarrowerQuarters"));
		P.WalkPath({ { 1400.f, 600.f }, { 1550.f, 640.f } });
		P.UseProp(TEXT("HarrowerLocker"));
		P.WalkPath({ { 1250.f, 420.f }, { 1250.f, 40.f } });
		P.Shot(TEXT("Harrower_Spine"));
		P.WalkPath({ { 2050.f, 40.f }, { 2050.f, 400.f }, { 2250.f, 590.f } });
		P.UseProp(TEXT("HarrowerBunks"));
		P.WalkPath({ { 2050.f, 400.f }, { 2050.f, 0.f }, { 2250.f, -40.f }, { 2250.f, -470.f } });
		P.Shot(TEXT("Harrower_Trunk"));
		P.UseProp(TEXT("HarrowerOvercharge"));
		P.WalkPath({ { 2250.f, -40.f }, { 2800.f, 0.f } });
		P.Shot(TEXT("Harrower_Bridge"));
		P.WalkPath({ { 3270.f, -140.f } });
		P.UseProp(TEXT("HarrowerBridge"), { TEXT("Window"), TEXT("Marks") });
		P.WalkPath({ { 3340.f, 60.f }, { 3400.f, 280.f } });
		P.UseProp(TEXT("HarrowerTacticalLog"));
		P.CheckStage(Story::Wreck, TEXT("Knowledge"));
		P.WalkPath({ { 3600.f, 60.f } });
		P.UseProp(TEXT("HarrowerLog"));
		CheckDone(P, Story::Wreck);
		CheckFlag(P, TEXT("Harrower_InsideInformation"));
		P.WalkPath({ { 3000.f, 0.f }, { 700.f, 0.f }, { 380.f, 60.f } });
		P.UseProp(TEXT("HarrowerDroid"));
		P.WalkPath({ { 460.f, -160.f } });
		P.UseProp(TEXT("OrlinHolocomm"));
		CheckDone(P, Story::Sticker);
		P.WalkPath({ { 200.f, 0.f }, { 110.f, 0.f } });
		P.UseProp(TEXT("HarrowerExit"), { TEXT("Leave") });
		P.AwaitMap(TEXT("L_Crossroads"));
		P.WalkPath({ { -850.f, 0.f }, { -790.f, 200.f }, { -790.f, 330.f } });
		P.UseProp(TEXT("TravelTerminal"), { TEXT("Offworld"), TEXT("Eriadu") });
		P.AwaitMap(TEXT("L_Cinderworks"));
		P.Hear(TEXT("CinderworksArrival"));
	});
}

namespace SpectreInvestigationJourneys
{
	bool PlayQuarrel(FAutomationTestBase& Test, bool bWithTovan)
	{
		return LaunchJourney(Test, [bWithTovan](FSpectreAutopilot& P)
		{
			BeginAt(P, TEXT("Harrower/L_HarrowerWreck"), [](FSpectreTestGame& Game)
			{
				BoardWreck(Game, TEXT("GuardPassage"));
				Game.Story->RecruitCompanion(SpectreCharacters::Tovan);
				Game.Story->RecruitCompanion(SpectreCharacters::Nira);
				Game.Story->SetActiveParty({ SpectreCharacters::Tovan, SpectreCharacters::Nira });
				Story::SearchWreck(Game);
			});
			P.CheckStage(Story::Wreck, TEXT("Quarrel"));
			P.WalkPath({ { 700.f, 0.f }, { 2800.f, 0.f }, { 3000.f, 0.f } });
			P.Shot(TEXT("Harrower_Quarrel"));
			P.TalkTo(bWithTovan ? TEXT("Tovan") : TEXT("Nira"), TEXT("HarrowerQuarrel"), { TEXT("Stop"), bWithTovan ? TEXT("Tovan") : TEXT("Nira") });
			WinFight(P, TEXT("Encounter.Harrower.Quarrel"));
			P.CheckStage(Story::Wreck, TEXT("Aftermath"));
			Meet(P, bWithTovan ? TEXT("Nira") : TEXT("Tovan"));
			P.TalkTo(bWithTovan ? TEXT("Nira") : TEXT("Tovan"), bWithTovan ? TEXT("HarrowerNiraLast") : TEXT("HarrowerTovanLast"));
			P.CheckStage(Story::Wreck, TEXT("Knowledge"));
			P.Check(TEXT("One of them is dead"), [&P, bWithTovan]
			{
				const FSpectreStoryState& State = P.Subsystem<USpectreStorySubsystem>().GetState();
				return State.IsAlive(SpectreCharacters::Tovan) == bWithTovan && State.IsAlive(SpectreCharacters::Nira) != bWithTovan;
			});
			Travel(P, 3600.f, 60.f);
			P.UseProp(TEXT("HarrowerLog"));
			CheckDone(P, Story::Wreck);
		});
	}
}

SPECTRE_TEST(FSpectrePlayQuarrelTovanTest, "Play.QuarrelWithTovan")
bool FSpectrePlayQuarrelTovanTest::RunTest(const FString&) { return SpectreInvestigationJourneys::PlayQuarrel(*this, true); }

SPECTRE_TEST(FSpectrePlayQuarrelNiraTest, "Play.QuarrelWithNira")
bool FSpectrePlayQuarrelNiraTest::RunTest(const FString&) { return SpectreInvestigationJourneys::PlayQuarrel(*this, false); }

SPECTRE_TEST(FSpectrePlayCinderworksTest, "Play.Cinderworks")
bool FSpectrePlayCinderworksTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("Eriadu/L_Cinderworks"), [](FSpectreTestGame& Game)
		{
			BoardWreck(Game, TEXT("ShuttleCrate"));
			Story::SearchWreck(Game);
			Story::FindSticker(Game);
		});
		P.Hear(TEXT("CinderworksArrival"));
		P.Shot(TEXT("Eriadu_Yard"));
		P.WalkPath({ { -350.f, 300.f }, { -350.f, 760.f }, { -390.f, 830.f } });
		P.TalkTo(TEXT("Leston"), TEXT("LestonOffice"), { TEXT("Line") });
		P.WalkPath({ { -350.f, 700.f }, { -350.f, 500.f }, { -200.f, 200.f }, { 150.f, 250.f } });
		P.TalkTo(TEXT("Nara"), TEXT("NaraShift"));
		P.CheckStage(Story::Cinderworks, TEXT("Components"));
		P.WalkPath({ { 400.f, 0.f }, { 760.f, 0.f }, { 770.f, -290.f } });
		P.UseProp(TEXT("ComponentKnees"));
		P.WalkPath({ { 900.f, 0.f }, { 980.f, 0.f } });
		P.UseProp(TEXT("ComponentLabels"));
		P.Shot(TEXT("Eriadu_Depot"));
		P.WalkPath({ { 1000.f, 160.f }, { 1330.f, 170.f }, { 1420.f, 300.f } });
		P.UseProp(TEXT("ComponentEyes"));
		P.CheckStage(Story::Cinderworks, TEXT("Assembly"));
		P.Wait(1.f);
		P.WalkPath({ { 1450.f, 0.f }, { 1720.f, 0.f } });
		P.Shot(TEXT("Eriadu_Line"));
		WinFight(P, TEXT("Encounter.Cinderworks.Assembly"));
		P.CheckStage(Story::Cinderworks, TEXT("Dark"));
		Travel(P, 3250.f, 0.f);
		P.WalkPath({ { 3560.f, 0.f } });
		P.Shot(TEXT("Eriadu_Dark"));
		WinFight(P, TEXT("Encounter.Cinderworks.Saboteurs"));
		P.Shot(TEXT("Eriadu_LightsBack"));
		WinFight(P, TEXT("Encounter.Cinderworks.Bodyguard"));
		CheckDone(P, Story::Cinderworks);
		Travel(P, 4600.f, 0.f);
		P.WalkPath({ { 5050.f, 0.f } });
		P.UseSwitch(TEXT("Cinderworks.ToDeck"));
		P.Hear(TEXT("JinxMeeting"));
		P.CheckStage(Story::Signal, TEXT("Duel"));
	});
}

SPECTRE_TEST(FSpectrePlayTrackerTest, "Play.TrackerInTheDuel")
bool FSpectrePlayTrackerTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("Eriadu/L_Cinderworks"), [](FSpectreTestGame& Game) { ReachDeck(Game); });
		P.Do(TEXT("ride the lift"), [&P] { P.Subsystem<USpectreStorySubsystem>().BroadcastWorldEvent(TEXT("Cinderworks.ToDeck")); });
		P.Hear(TEXT("JinxMeeting"));
		P.Shot(TEXT("Eriadu_Deck"));
		FightJinx(P, true);
		CheckFlag(P, TEXT("Spectre_TrackerAttached"));
		P.CheckStage(Story::Signal, TEXT("Away"));
		P.Hear(TEXT("AxiomDeparture"));
		CheckDone(P, Story::Signal);
		Travel(P, 6650.f, -480.f);
		P.UseProp(TEXT("CinderworksExit"), { TEXT("Vanguard") });
		P.AwaitMap(TEXT("L_VanguardStation"));
	});
}

SPECTRE_TEST(FSpectrePlayClawTest, "Play.TrackerWithTheClaw")
bool FSpectrePlayClawTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("Eriadu/L_Cinderworks"), [](FSpectreTestGame& Game) { ReachDeck(Game); });
		P.Do(TEXT("ride the lift"), [&P] { P.Subsystem<USpectreStorySubsystem>().BroadcastWorldEvent(TEXT("Cinderworks.ToDeck")); });
		P.Hear(TEXT("JinxMeeting"));
		FightJinx(P, false);
		CheckFlag(P, TEXT("Spectre_TrackerAttached"), false);
		P.CheckStage(Story::Signal, TEXT("Claw"));
		P.Hear(TEXT("JinxLeaves"));
		Travel(P, 7000.f, 330.f);
		P.UseProp(TEXT("ClawControl"), { TEXT("Drop") });
		P.WalkPath({ { 7180.f, 0.f }, { 7210.f, -110.f } });
		P.Shot(TEXT("Eriadu_Claw"));
		P.TalkTo(TEXT("JINX-7"), TEXT("JinxCaught"));
		CheckFlag(P, TEXT("Spectre_TrackerAttached"));
		P.Hear(TEXT("AxiomDeparture"));
		CheckDone(P, Story::Signal);
	});
}

SPECTRE_TEST(FSpectrePlayVanguardTest, "Play.VanguardStation")
bool FSpectrePlayVanguardTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("Vanguard/L_VanguardStation"), [](FSpectreTestGame& Game)
		{
			ReachDeck(Game);
			Story::AttachTracker(Game);
		});
		P.WalkTo(-640.f, -420.f);
		P.CheckStage(Story::Vanguard, TEXT("General"));
		P.Shot(TEXT("Vanguard_Hangar"));
		P.WalkTo(-520.f, -330.f);
		P.TalkTo(TEXT("Rusk"), TEXT("RuskVanguard"));
		WinFight(P, TEXT("Encounter.Vanguard.Hangar"));
		P.CheckStage(Story::Vanguard, TEXT("Orders"));
		Travel(P, -20.f, 220.f);
		Travel(P, -520.f, 0.f);
		Meet(P, TEXT("Rusk"));
		P.TalkTo(TEXT("Rusk"), TEXT("RuskPlatform"));
		P.CheckStage(Story::Vanguard, TEXT("Platform"));
		P.WalkPath({ { -600.f, -450.f }, { -500.f, -700.f }, { -500.f, -950.f } });
		P.Shot(TEXT("Vanguard_HullWalk"));
		P.WalkPath({ { -500.f, -1500.f } });
		P.UseSwitch(TEXT("Vanguard.Breaker"));
		P.WalkPath({ { -500.f, -1900.f }, { 460.f, -1890.f } });
		P.UseSwitch(TEXT("Vanguard.Breaker"));
		P.WalkPath({ { 1200.f, -1900.f } });
		P.UseSwitch(TEXT("Vanguard.Breaker"));
		P.WalkPath({ { 1500.f, -1900.f } });
		P.Shot(TEXT("Vanguard_Platform"));
		P.WalkPath({ { 1810.f, -1900.f } });
		P.UseProp(TEXT("PlatformConsole"), { TEXT("Fire") });
		P.CheckStage(Story::Vanguard, TEXT("Reactor"));
		P.WalkPath({ { -500.f, -1900.f }, { -500.f, -700.f }, { -600.f, -500.f }, { -640.f, 80.f }, { 0.f, 240.f }, { 800.f, -300.f }, { 1120.f, -300.f } });
		WinFight(P, TEXT("Encounter.Vanguard.Reactor"));
		P.CheckStage(Story::Vanguard, TEXT("Guard"));
		WinFight(P, TEXT("Encounter.Vanguard.Bodyguard"));
		P.CheckStage(Story::Vanguard, TEXT("Craft"));
		Travel(P, 1200.f, -300.f);
		P.WalkPath({ { 860.f, -300.f }, { 860.f, 500.f }, { 1130.f, 500.f } });
		P.Shot(TEXT("Vanguard_Craft"));
		WinFight(P, TEXT("Encounter.Vanguard.Craft"));
		Travel(P, 1130.f, 500.f);
		P.WalkPath({ { 850.f, 540.f }, { 860.f, 700.f } });
		P.UseSwitch(TEXT("Vanguard.CraftReleased"));
		P.CheckStage(Story::Vanguard, TEXT("Report"));
		P.WalkPath({ { 100.f, 240.f }, { -560.f, 40.f } });
		Meet(P, TEXT("Rusk"));
		P.TalkTo(TEXT("Rusk"), TEXT("RuskAftermath"));
		CheckDone(P, Story::Vanguard);
		P.WalkPath({ { -700.f, -200.f } });
		P.UseProp(TEXT("VanguardExit"), { TEXT("Drop") });
		P.AwaitMap(TEXT("L_DeadDrop"));
	});
}

SPECTRE_TEST(FSpectrePlayDeadDropTest, "Play.DeadDrop")
bool FSpectrePlayDeadDropTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("DeadDrop/L_DeadDrop"), [](FSpectreTestGame& Game)
		{
			ReachDeck(Game);
			Story::AttachTracker(Game);
			Story::HoldVanguard(Game);
		});
		P.Hear(TEXT("DeadDropArrival"));
		P.WalkPath({ { -160.f, 0.f }, { 60.f, 0.f } });
		P.Shot(TEXT("DeadDrop_Bay"));
		WinFight(P, TEXT("Encounter.DeadDrop.RepairBay"));
		Travel(P, 1300.f, 0.f);
		P.WalkPath({ { 1560.f, 0.f } });
		P.Shot(TEXT("DeadDrop_Array"));
		WinFight(P, TEXT("Encounter.DeadDrop.Array"));
		Travel(P, 1850.f, -290.f);
		P.UseSwitch(TEXT("DeadDrop.MastDown"));
		Travel(P, 2250.f, 300.f);
		P.UseSwitch(TEXT("DeadDrop.MastDown"));
		Travel(P, 2650.f, -250.f);
		P.UseSwitch(TEXT("DeadDrop.MastDown"));
		P.CheckStage(Story::DeadDrop, TEXT("Axiom"));
		Travel(P, 2780.f, 0.f);
		P.WalkPath({ { 3010.f, 0.f } });
		P.Hear(TEXT("AxiomVault"), { TEXT("Why") });
		WinFight(P, TEXT("Encounter.DeadDrop.Axiom"));
		P.CheckStage(Story::DeadDrop, TEXT("Farewell"));
		P.Check(TEXT("AXIOM-0 is alive"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().IsAlive(TEXT("AXIOM-0")); });
		Travel(P, 3150.f, 360.f);
		P.UseProp(TEXT("JinxFarewell"));
		CheckFlag(P, TEXT("Spectre_TrackerDestroyed"));
		Travel(P, 3840.f, 300.f);
		P.UseProp(TEXT("ColumnKeys"));
		Travel(P, 3920.f, 0.f);
		P.UseProp(TEXT("ColumnSith"));
		Travel(P, 3840.f, -300.f);
		P.UseProp(TEXT("ColumnRepublic"));
		CheckDone(P, Story::DeadDrop);
		P.Shot(TEXT("DeadDrop_Vault"));
	});
}

SPECTRE_TEST(FSpectrePlayArchiveTest, "Play.TempleArchive")
bool FSpectrePlayArchiveTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("L_DelegationHall"), [](FSpectreTestGame& Game)
		{
			ReachDeck(Game);
			Story::AttachTracker(Game);
			Story::HoldVanguard(Game);
			Story::TakeDeadDrop(Game);
		});
		P.WalkPath({ { -350.f, -160.f }, { -210.f, -240.f } });
		P.TalkTo(TEXT("Orlin"), TEXT("OrlinEvidence"));
		P.CheckStage(Story::Traitors, TEXT("Cases"));
		P.WalkPath({ { -500.f, -200.f }, { -740.f, -400.f } });
		P.UseProp(TEXT("DelegationWay"), { TEXT("Hub") });
		P.AwaitMap(TEXT("L_Crossroads"));
		P.WalkPath({ { -850.f, 0.f }, { -790.f, 200.f }, { -790.f, 330.f } });
		P.UseProp(TEXT("TravelTerminal"), { TEXT("TempleAgain"), TEXT("Archive") });
		P.AwaitMap(TEXT("L_TempleArchive"));
		P.Shot(TEXT("Archive"));
		P.WalkPath({ { -80.f, -30.f } });
		P.TalkTo(TEXT("Meral"), TEXT("MeralArchive"));
		P.WalkPath({ { -200.f, 0.f }, { -480.f, 200.f } });
		P.UseProp(TEXT("ArchiveAccessLog"));
		P.WalkPath({ { -200.f, 0.f }, { 440.f, 110.f } });
		P.UseProp(TEXT("ArchiveReports"));
		P.WalkPath({ { 540.f, -80.f }, { 570.f, -380.f } });
		P.UseProp(TEXT("ArchiveRota"));
		P.CheckStage(Story::Temple, TEXT("Name"));
		P.WalkPath({ { 500.f, -50.f }, { 0.f, -20.f } });
		P.TalkTo(TEXT("Meral"), TEXT("MeralArchive"), { TEXT("Davin") });
		P.WalkPath({ { 500.f, 0.f }, { 1100.f, 0.f }, { 1780.f, 0.f } });
		P.Shot(TEXT("Archive_Reading"));
		P.TalkTo(TEXT("Davin"), TEXT("DavinReading"), { TEXT("Private") });
		WinFight(P, TEXT("Encounter.Archive.Davin"));
		P.CheckStage(Story::Temple, TEXT("Surrender"));
		Meet(P, TEXT("Davin"));
		P.TalkTo(TEXT("Davin"), TEXT("DavinBeaten"));
		CheckDone(P, Story::Temple);
	});
}

SPECTRE_TEST(FSpectrePlayRecordsTest, "Play.SenateRecords")
bool FSpectrePlayRecordsTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("L_DelegationHall"), [](FSpectreTestGame& Game) { Story::ReachTraitors(Game, false, { TEXT("Jedi"), TEXT("Agree") }, { TEXT("Refuse") }); });
		P.CheckReturnPoints();
		P.WalkPath({ { -500.f, 200.f }, { -200.f, 330.f }, { 420.f, 340.f }, { 800.f, 60.f }, { 1040.f, 20.f } });
		P.TalkTo(TEXT("Nalia"), TEXT("NaliaRecords"), { TEXT("Help") });
		P.CheckStage(Story::Senate, TEXT("WayIn"));
		// Around the screen when the guard walks the other way, and into the shaft.
		P.WalkPath({ { 2300.f, 0.f }, { 2560.f, 60.f }, { 2710.f, -130.f } });
		P.Shot(TEXT("Senate_Service"));
		P.Sneak({ { 2850.f, -130.f }, { 2840.f, -430.f } });
		P.UseProp(TEXT("SenateVent"), { TEXT("Crawl") });
		P.CheckNeverNoticed();
		P.CheckStage(Story::Senate, TEXT("Records"));
		P.WalkPath({ { 2850.f, -130.f }, { 2560.f, 30.f }, { 2300.f, 0.f }, { 1500.f, 0.f }, { 1500.f, -400.f } });
		P.Shot(TEXT("Senate_Records"));
		P.UseProp(TEXT("RecordsLedger"));
		P.WalkPath({ { 1640.f, -470.f } });
		P.UseProp(TEXT("RecordsContracts"));
		P.WalkPath({ { 1500.f, -400.f }, { 1390.f, -400.f } });
		P.UseProp(TEXT("RecordsLetters"));
		P.CheckStage(Story::Senate, TEXT("Aide"));
		P.WalkPath({ { 1500.f, -330.f }, { 1500.f, 330.f }, { 1420.f, 440.f } });
		P.TalkTo(TEXT("IlanDace"), TEXT("IlanDace"));
		P.CheckStage(Story::Senate, TEXT("Decide"));
		P.WalkPath({ { 1500.f, 330.f }, { 1500.f, 0.f }, { 800.f, 0.f }, { 640.f, -250.f }, { 420.f, -410.f }, { 260.f, -420.f } });
		P.TalkTo(TEXT("Elira"), TEXT("ThorneHearing"), { TEXT("Give"), TEXT("Stand") });
		CheckFlag(P, TEXT("SenateHearing_WithThorne"));
		CheckDone(P, Story::Senate);
	});
}

SPECTRE_TEST(FSpectrePlayBrokerTest, "Play.DirtyMoney")
bool FSpectrePlayBrokerTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("L_Crossroads"), [](FSpectreTestGame& Game) { Story::ReachTraitors(Game); });
		P.WalkPath({ { -850.f, 0.f }, { -600.f, 0.f }, { 900.f, 40.f }, { 1300.f, -300.f }, { 1290.f, -500.f } });
		P.TalkTo(TEXT("NeutralCourier"), TEXT("CourierMeeting"), { TEXT("Leave") });
		P.WalkPath({ { 1250.f, -200.f }, { 1100.f, 100.f }, { 1100.f, 420.f } });
		P.TalkTo(TEXT("Meli"), TEXT("MeliBrokers"));
		P.CheckStage(Story::LowerCity, TEXT("Trace"));
		P.WalkPath({ { 900.f, 100.f }, { -700.f, 60.f }, { -790.f, 200.f }, { -790.f, 330.f } });
		P.UseProp(TEXT("TravelTerminal"), { TEXT("Lower") });
		P.AwaitMap(TEXT("L_LowerLevels"));
		P.WalkPath({ { -450.f, 0.f }, { -450.f, -480.f }, { -150.f, -540.f }, { -70.f, -1000.f } });
		P.UseProp(TEXT("PaymentPolice"));
		P.WalkPath({ { -150.f, -540.f }, { -450.f, -500.f }, { -450.f, 0.f }, { 620.f, -60.f }, { 620.f, -650.f }, { 1320.f, -680.f }, { 1320.f, -900.f }, { 1090.f, -1040.f } });
		P.UseProp(TEXT("PaymentCounting"));
		// Whoever Meli has not told anything is let through the barricade.
		P.WalkPath({ { 1320.f, -900.f }, { 1320.f, -680.f }, { 620.f, -650.f }, { 620.f, -60.f }, { 2300.f, 0.f }, { 2790.f, 200.f }, { 2790.f, 1060.f }, { 2670.f, 1250.f }, { 2730.f, 1500.f } });
		P.Shot(TEXT("Lower_Dock"));
		P.UseProp(TEXT("PaymentDock"));
		P.CheckStage(Story::LowerCity, TEXT("Broker"));
		P.WalkPath({ { 3100.f, 1500.f }, { 3480.f, 1480.f }, { 3680.f, 1640.f } });
		P.TalkTo(TEXT("JassOrlo"), TEXT("BrokerOrlo"), { TEXT("Teeth"), TEXT("End") });
		WinFight(P, TEXT("Encounter.Underworld.Broker"));
		Travel(P, 3850.f, 1690.f);
		P.UseProp(TEXT("OrloLedger"));
		CheckFlag(P, TEXT("Underworld_LedgerHeld"));
		CheckDone(P, Story::LowerCity);
	});
}

namespace SpectreInvestigationJourneys
{
	bool PlayKorriban(FAutomationTestBase& Test, bool bFrame)
	{
		return LaunchJourney(Test, [bFrame](FSpectreAutopilot& P)
		{
			BeginAt(P, TEXT("Korriban/L_Korriban"), [](FSpectreTestGame& Game) { Story::ReachTraitors(Game, true); });
			P.WalkPath({ { -560.f, 0.f } });
			P.Shot(TEXT("Korriban_Court"));
			P.WalkPath({ { -300.f, 180.f } });
			P.TalkTo(TEXT("Vorun"), TEXT("VorunKorriban"));
			P.CheckStage(Story::Korriban, TEXT("Evidence"));
			P.WalkPath({ { -150.f, 0.f }, { 300.f, 500.f }, { 300.f, 1000.f }, { 220.f, 1190.f } });
			P.UseProp(TEXT("KorribanComm"));
			P.WalkPath({ { 420.f, 1080.f } });
			P.TalkTo(TEXT("Tavik"), TEXT("TavikRecords"), { TEXT("Safe") });
			P.WalkPath({ { 300.f, 950.f }, { 300.f, -950.f }, { 300.f, -1400.f }, { 450.f, -1480.f } });
			P.Shot(TEXT("Korriban_Tomb"));
			P.UseProp(TEXT("KorribanTomb"));
			P.CheckStage(Story::Korriban, TEXT("Judgement"));
			P.WalkPath({ { 300.f, -1300.f }, { 300.f, -500.f }, { 1000.f, -200.f }, { 1100.f, -110.f } });
			P.TalkTo(TEXT("Shyrra"), TEXT("ShyrraKorriban"), { bFrame ? TEXT("Frame") : TEXT("Expose") });
			WinFight(P, bFrame ? TEXT("Encounter.Korriban.Raxus") : TEXT("Encounter.Korriban.Vethric"));
			CheckFlag(P, bFrame ? TEXT("Korriban_FramedRaxus") : TEXT("Korriban_Exposed"));
			CheckDone(P, Story::Korriban);
			P.Check(TEXT("The accused is dead, and the other one is not"), [&P, bFrame]
			{
				const FSpectreStoryState& State = P.Subsystem<USpectreStorySubsystem>().GetState();
				return State.IsAlive(TEXT("Raxus")) != bFrame && State.IsAlive(TEXT("Vethric")) == bFrame;
			});
			Travel(P, -640.f, -480.f);
			P.UseProp(TEXT("KorribanExit"), { TEXT("Hub") });
			P.AwaitMap(TEXT("L_Crossroads"));
		});
	}
}

SPECTRE_TEST(FSpectrePlayTruceTest, "Play.NobodyStrikesDuringAConversation")
bool FSpectrePlayTruceTest::RunTest(const FString&)
{
	using namespace SpectreInvestigationJourneys;
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		BeginAt(P, TEXT("L_LowerLevels"), [](FSpectreTestGame& Game)
		{
			Story::ReachTraitors(Game);
			Talk(Game, TEXT("MeliBrokers"));
			for (const TCHAR* Payment : { TEXT("PaymentPolice"), TEXT("PaymentCounting"), TEXT("PaymentDock") }) { Talk(Game, Payment); }
		});
		P.Do(TEXT("stand in front of the broker"), [&P] { P.Player().SetActorLocation(FVector(3680.f, 1640.f, 94.f)); });
		P.TalkTo(TEXT("JassOrlo"), TEXT("BrokerOrlo"), { TEXT("Teeth"), TEXT("End") });
		const TSharedRef<float> Health = MakeShared<float>(0.f);
		// Until somebody is close enough to strike. Then the player begins to talk about something else.
		P.Add(TEXT("wait for the first blow"), [&P](float)
		{
			const ASpectreEncounter* Encounter = FindStoryFight(P, TEXT("Encounter.Underworld.Broker"));
			return Encounter && Encounter->IsRunning() && P.Player().GetCombat()->GetHealthFraction() < 1.f;
		});
		P.Do(TEXT("begin to talk"), [&P] { P.Dialogue().StartDialogue(TEXT("PaymentPolice")); });
		P.Wait(0.4f);
		P.Do(TEXT("remember the health"), [&P, Health] { *Health = P.Player().GetCombat()->GetState().Health; });
		P.Wait(8.f);
		P.Check(TEXT("Nobody struck during the conversation"), [&P, Health] { return P.Dialogue().IsActive() && P.Player().GetCombat()->GetState().Health >= *Health; });
		P.Answer(TEXT("PaymentPolice"), {});
		P.Add(TEXT("the fight goes on"), [&P, Health](float) { return P.Player().GetCombat()->GetState().Health < *Health; });
	});
}

SPECTRE_TEST(FSpectrePlayVethricTest, "Play.KorribanVethric")
bool FSpectrePlayVethricTest::RunTest(const FString&) { return SpectreInvestigationJourneys::PlayKorriban(*this, false); }

SPECTRE_TEST(FSpectrePlayRaxusTest, "Play.KorribanRaxus")
bool FSpectrePlayRaxusTest::RunTest(const FString&) { return SpectreInvestigationJourneys::PlayKorriban(*this, true); }

#endif

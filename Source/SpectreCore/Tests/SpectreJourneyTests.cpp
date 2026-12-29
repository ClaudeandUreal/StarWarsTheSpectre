// Star Wars: The Spectre - plays the opening, the Meridian, all five prison escapes and the Council in their levels, by pressing keys.

#include "Tests/SpectreFighterBot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/SpectreCombatAssets.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "Story/SpectreGameplayTags.h"

namespace
{
	using namespace SpectreTestQuests;

	/** From the first cell to the return from Vorun. */
	void PlayInterrogation(FSpectreAutopilot& P, TArray<FName> Answers)
	{
		P.Begin(Questioned);
		P.AwaitMap(TEXT("L_KeizarVolvec"));
		P.Do(TEXT("know the plans, and have lost the lightsaber"), [&P]
		{
			P.Subsystem<USpectreStorySubsystem>().SetFlag(SpectreTags::Knows_Resolute_Plans);
			P.Subsystem<USpectreStorySubsystem>().SetFlag(SpectreTags::Lightsaber_Confiscated);
		});
		P.Check(TEXT("Nothing on the belt"), [&P] { return P.Player().GetCombat()->GetFighter().Data->Weapon == ESpectreWeapon::BareHands; });
		P.WalkTo(400.f, 360.f);
		P.UseProp(TEXT("CellGuard"));
		P.CheckStage(Questioned, TEXT("Questions"));
		P.WalkTo(5235.f, 300.f);
		P.TalkTo(TEXT("Vorun"), TEXT("Interrogation"), MoveTemp(Answers));
		P.CheckStage(PrisonBreak, TEXT("Cells"));
		P.Check(TEXT("The player is back in the cell"), [&P] { return FVector::Dist2D(P.Player().GetActorLocation(), FVector(250.0, 300.0, 0.0)) < 80.0; });
	}

	void CheckEscaped(FSpectreAutopilot& P, ESpectreEscapeMethod Method)
	{
		P.AwaitMap(TEXT("L_CouncilChamber"));
		P.Check(TEXT("The escape is remembered"), [&P, Method] { return P.Subsystem<USpectreStorySubsystem>().GetState().EscapeMethod == Method; });
		P.CheckStage(Council, TEXT("Report"));
	}
}

#if WITH_EDITOR
/** Looks from every floor towards the sun. These rooms have no windows to it, so whatever gets in comes through a gap between walls. */
SPECTRE_TEST(FSpectrePlaySunlightTest, "Play.NoSunlightThroughTheWalls")
bool FSpectrePlaySunlightTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [this](FSpectreAutopilot& P)
	{
		for (const TCHAR* Level : { TEXT("Meridian/L_Meridian"), TEXT("Keizar/L_SalvageShip"), TEXT("Keizar/L_KeizarVolvec") })
		{
			P.Do(FString(TEXT("open ")) + Level, [&P, Level] { UGameplayStatics::OpenLevel(&P.World(), FName(FString(TEXT("/Game/Levels/")) + Level)); });
			P.AwaitMap(FPaths::GetBaseFilename(Level));
			P.Do(TEXT("look for sunlight"), [this, &P, Level]
			{
				TActorIterator<ADirectionalLight> Sun(&P.World());
				if (!TestTrue(FString(Level) + TEXT(" has a sun"), !!Sun)) { return; }
				const FVector ToSun = -Sun->GetActorForwardVector() * 20000.0;
				int32 Floors = 0;
				for (TActorIterator<AStaticMeshActor> It(&P.World()); It; ++It)
				{
					if (!It->GetActorLabel().Contains(TEXT("_Floor"))) { continue; }
					++Floors;
					const FBox Box = It->GetComponentsBoundingBox(true);
					int32 Lit = 0;
					FVector First = FVector::ZeroVector;
					for (double X = Box.Min.X + 4.0; X < Box.Max.X; X += 12.0)
					{
						for (double Y = Box.Min.Y + 4.0; Y < Box.Max.Y; Y += 12.0)
						{
							const FVector From(X, Y, Box.Max.Z + 2.0);
							FCollisionQueryParams Query(NAME_None, false, &P.Player());
							if (!P.World().LineTraceTestByChannel(From, From + ToSun, ECC_Visibility, Query))
							{
								if (++Lit == 1) { First = From; }
							}
						}
					}
					TestTrue(FString::Printf(TEXT("%s: no sun on %s (%d places, first at %s)"), Level, *It->GetActorLabel(), Lit, *First.ToCompactString()), Lit == 0);
				}
				AddInfo(FString::Printf(TEXT("Autopilot: %s has %d floors"), Level, Floors));
				TestTrue(FString(Level) + TEXT(" has floors"), Floors > 0);
			});
		}
	});
}
#endif

SPECTRE_TEST(FSpectrePlayOpeningTest, "Play.Opening")
bool FSpectrePlayOpeningTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		P.Begin(TEXT("M0_1_GhostShip"));
		P.AwaitMap(TEXT("L_Harrower"));
		P.Watch(TEXT("Opening"), { 2.5f, 7.2f, 9.f, 12.f, 16.f, 21.f, 26.3f, 29.5f, 33.5f, 37.2f, 41.f, 44.5f, 46.6f, 49.5f, 53.f, 57.f, 60.1f, 61.6f, 63.f, 66.f, 69.f, 72.f, 77.f, 80.f, 83.f }, 87.f);
		P.AwaitMap(TEXT("L_JediTemple"));
		P.CheckStage(TEXT("M1_1_NameAndPromise"), TEXT("MeetTalia"));
	});
}

SPECTRE_TEST(FSpectrePlayLooksTest, "Play.NameAndLooks")
bool FSpectrePlayLooksTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		// GDD 1.3: the player has a name and a face before the tutorial begins.
		P.Wait(1.f);
		P.Shot(TEXT("Title"));
		P.UseOwnSaves();
		P.TypeOnPanel(TEXT("Kaelen Ro"));
		for (int32 Row = 0; Row < 5; ++Row)
		{
			for (int32 Press = 0; Press <= Row; ++Press) { P.ClickButton(TEXT(">"), Row); }
		}
		P.Wait(0.3f);
		P.Shot(TEXT("Title_Changed"));
		const TSharedRef<FSpectreAppearance> Chosen = MakeShared<FSpectreAppearance>();
		P.ClickButton(TEXT("Begin"));
		P.Wait(1.f);
		P.Check(TEXT("The story knows both"), [&P, Chosen]
		{
			const FSpectreStoryState& State = P.Subsystem<USpectreStorySubsystem>().GetState();
			*Chosen = State.Appearance;
			return State.PlayerName == TEXT("Kaelen Ro") && State.Appearance.BodyId == TEXT("Broad") && State.Appearance.CosmeticSlots.FindRef(TEXT("Hair")) == TEXT("Bald");
		});
		P.Add(TEXT("the game has begun"), [&P](float) { return P.Controller().GetControlMode() == ESpectreControlMode::Exploration || P.Controller().GetControlMode() == ESpectreControlMode::Cinematic; });
		P.Check(TEXT("The body wears what was chosen"), [&P, Chosen] { return P.Player().PlaceholderColour.Equals(Chosen->RobeColour) && Chosen->RobeColour != FSpectreAppearance().RobeColour && Chosen->SkinTone != FSpectreAppearance().SkinTone; });
	});
}

SPECTRE_TEST(FSpectrePlayMeridianTest, "Play.MeridianToThePrison")
bool FSpectrePlayMeridianTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		P.Begin(SupplyRun);
		P.AwaitMap(TEXT("L_Meridian"));
		P.CheckStage(SupplyRun, TEXT("Aboard"));
		P.Shot(TEXT("Meridian_CrewDeck"));

		// The hold, engineering, and the coupler that opens a bulkhead later.
		P.WalkPath({ { 500.f, 350.f }, { 500.f, 700.f }, { 510.f, 950.f } });
		P.TalkTo(TEXT("RepublicSergeant"), TEXT("MeridianSoldiers"));
		P.WalkPath({ { 800.f, 1000.f }, { 890.f, 1200.f } });
		P.UseProp(TEXT("ResoluteCargo"));
		P.WalkPath({ { 800.f, 1000.f }, { 500.f, 700.f }, { 490.f, 350.f }, { 450.f, -350.f }, { 450.f, -750.f }, { 500.f, -930.f } });
		P.TalkTo(TEXT("Torra"), TEXT("TorraCoupler"));
		P.WalkPath({ { 700.f, -1000.f }, { 740.f, -1290.f } });
		P.UseProp(TEXT("PowerCoupler"), { TEXT("Bleed"), TEXT("SeatNow"), TEXT("MainLast") });
		P.WalkPath({ { 700.f, -950.f }, { 450.f, -750.f }, { 450.f, -350.f }, { 1080.f, -230.f } });
		P.TalkTo(TEXT("Talia"), TEXT("TaliaFuture"), { TEXT("Stay") });

		P.CheckStage(NoSignal, TEXT("Blackout"));
		P.WalkTo(1050.f, 60.f);
		P.Shot(TEXT("Meridian_Dark"));
		P.TalkTo(TEXT("Talia"), TEXT("TaliaBlackout"));
		P.Check(TEXT("The lightsaber is still there"), [&P] { return P.Player().GetCombat()->GetFighter().Data->Weapon == ESpectreWeapon::Lightsaber; });
		WinFight(P, TEXT("Encounter.Meridian.Boarding"));
		P.CheckStage(NoSignal, TEXT("Junction"));
		P.Wait(0.8f);
		Travel(P, 2620.f, 0.f);
		P.WalkPath({ { 3000.f, 0.f }, { 3600.f, 0.f } });
		P.CheckStage(NoSignal, TEXT("PodDeck"));
		P.Wait(1.f);
		P.Do(TEXT("look back"), [&P] { P.Controller().SetControlRotation(FRotator(-5.f, 180.f, 0.f)); });
		P.Shot(TEXT("Meridian_Collapse"));
		WinFight(P, TEXT("Encounter.Meridian.PodDeck"));
		Travel(P, 4450.f, 0.f);
		P.WalkPath({ { 5000.f, 0.f }, { 5260.f, 60.f } });
		P.TalkTo(TEXT("Talia"), TEXT("TaliaFarewell"));
		P.WalkPath({ { 5450.f, -100.f }, { 5700.f, 60.f }, { 5730.f, 180.f } });
		P.Shot(TEXT("Meridian_Pod"));
		P.UseSwitch(TEXT("Meridian.EnteredPod"));
		P.Watch(TEXT("Death"), { 1.5f, 5.f, 8.9f, 11.2f, 14.f, 17.f, 18.8f, 20.2f, 21.6f, 24.f, 28.6f, 31.2f, 33.f, 35.5f }, 37.f);
		P.AwaitMap(TEXT("L_SalvageShip"));
		P.Check(TEXT("Talia is dead"), [&P] { return !P.Subsystem<USpectreStorySubsystem>().GetState().IsAlive(SpectreCharacters::Talia); });
		P.Shot(TEXT("Salvage_Cabin"));
		P.WalkTo(440.f, -20.f);
		P.TalkTo(TEXT("SalvageCaptain"), TEXT("ScavengerWelcome"));
		P.WalkPath({ { 480.f, 160.f }, { 780.f, 190.f } });
		P.UseProp(TEXT("ScavengerSigil"));
		P.WalkPath({ { 900.f, 150.f }, { 1090.f, -80.f } });
		P.TalkTo(TEXT("SalvageMedic"), TEXT("ScavengerMedic"), { TEXT("Sigil") });
		P.AwaitMap(TEXT("L_KeizarVolvec"));
		P.Check(TEXT("The salvagers took the lightsaber"), [&P] { return P.Player().GetCombat()->GetFighter().Data->Weapon == ESpectreWeapon::BareHands; });
		P.CheckStage(Questioned, TEXT("Cell"));
	});
}

SPECTRE_TEST(FSpectrePlayMeridianAloneTest, "Play.MeridianDoesNotWait")
bool FSpectrePlayMeridianAloneTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		// The player speaks with nobody. The attack comes anyway, and the bulkhead has to be opened by hand.
		P.Begin(SupplyRun);
		P.AwaitMap(TEXT("L_Meridian"));
		P.Wait(240.f);
		P.CheckStage(SupplyRun, TEXT("Aboard"));
		P.Add(TEXT("the attack"), [&P](float) { return P.AtStage(NoSignal, TEXT("Blackout")); }, 90.f);
		P.WalkTo(1050.f, 60.f);
		P.TalkTo(TEXT("Talia"), TEXT("TaliaBlackout"));
		WinFight(P, TEXT("Encounter.Meridian.Boarding"));
		P.CheckStage(NoSignal, TEXT("Bulkhead"));
		Travel(P, 2590.f, 40.f);
		P.UseSwitch(TEXT("Meridian.BulkheadReleased"));
		P.CheckStage(NoSignal, TEXT("Junction"));
		P.Wait(0.8f);
		P.WalkPath({ { 2620.f, 0.f }, { 3000.f, 0.f }, { 3600.f, 0.f } });
		WinFight(P, TEXT("Encounter.Meridian.PodDeck"));
		Travel(P, 4450.f, 0.f);
		P.WalkPath({ { 5000.f, 0.f }, { 5260.f, 60.f } });
		P.TalkTo(TEXT("Talia"), TEXT("TaliaFarewell"));
		P.WalkPath({ { 5450.f, -100.f }, { 5700.f, 60.f }, { 5730.f, 180.f } });
		P.UseSwitch(TEXT("Meridian.EnteredPod"));

		// GDD 2.2: this one cannot be skipped until the player has seen it.
		P.AwaitCinematic(TEXT("Death"));
		for (int32 Press = 0; Press < 6; ++Press) { P.Tap(EKeys::E); }
		P.Check(TEXT("The player has to watch"), [&P] { return P.FindCinematic() && P.Subsystem<USpectreStorySubsystem>().GetState().IsAlive(SpectreCharacters::Talia); });
		P.Add(TEXT("until it is over"), [&P](float) { const ASpectreCinematic* Playing = P.FindCinematic(); return Playing && Playing->CanSkip(); }, 60.f);
		P.Tap(EKeys::E);
		P.Tap(EKeys::E);
		P.AwaitMap(TEXT("L_SalvageShip"));
	});
}

/** Losing a fight, and loading a save in the middle of one, both lead back into it. Neither may leave the mission stuck. */
SPECTRE_TEST(FSpectrePlayDefeatTest, "Play.StoryFightSurvivesDefeatAndLoading")
bool FSpectrePlayDefeatTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		const FName Boarding(TEXT("Encounter.Meridian.Boarding"));
		auto Running = [&P, Boarding](int32 Allies)
		{
			const ASpectreEncounter* Encounter = FindStoryFight(P, Boarding);
			return Encounter && Encounter->IsRunning() && Encounter->CountAlive() == 2 && Encounter->GetAllies().Num() == Allies;
		};
		P.Begin(SupplyRun);
		P.AwaitMap(TEXT("L_Meridian"));
		P.Check(TEXT("Nobody is there before the attack"), [&P] { return USpectreCombatSubsystem::Get(&P.World())->GetFighters().Num() == 1; });
		P.WalkTo(1080.f, -230.f);
		P.TalkTo(TEXT("Talia"), TEXT("TaliaFuture"), { TEXT("Stay") });
		P.WalkTo(1050.f, 60.f);
		P.TalkTo(TEXT("Talia"), TEXT("TaliaBlackout"));
		P.Add(TEXT("the fight begins, with Talia"), [Running](float) { return Running(1); });

		P.Wait(20.f);
		P.Check(TEXT("Talia does not win it alone"), [&P] { return P.AtStage(NoSignal, TEXT("Boarders")); });
		P.Add(TEXT("lose"), [&P, Boarding](float)
		{
			if (P.Controller().IsDefeated()) { return true; }
			const ASpectreEncounter* Encounter = FindStoryFight(P, Boarding);
			if (Encounter->CountAlive() == 0)
			{
				// It has been lost already and is about to start over.
				return false;
			}
			// As if every blow found its way.
			USpectreCombatComponent& Droid = *Encounter->GetEnemies()[0]->GetCombat();
			USpectreCombatComponent& Player = *P.Player().GetCombat();
			USpectreCombatSubsystem::Get(&Player)->Strike(Droid, Player, *Droid.GetFighter().Moveset->Find(TEXT("Slash")), Player.GetChestLocation());
			return false;
		});
		P.Check(TEXT("The mission waits"), [&P] { return P.AtStage(NoSignal, TEXT("Boarders")); });
		P.Add(TEXT("get up"), [&P](float) { return !P.Controller().IsDefeated(); });
		P.Check(TEXT("The player gets up where the fight began"), [&P] { return FVector::Dist2D(P.Player().GetActorLocation(), FVector(1050.0, 60.0, 0.0)) < 150.0; });
		P.Add(TEXT("everyone is back"), [Running](float) { return Running(1); });

		P.Wait(0.5f);
		P.Do(TEXT("save and load"), [&P]
		{
			P.GetTest().TestTrue(TEXT("Saved in the middle of a fight"), P.Saves().SaveToSlot(TEXT("Fight")));
			P.GetTest().TestTrue(TEXT("Loaded again"), P.Saves().LoadFromSlot(TEXT("Fight")));
		});
		P.Wait(0.5f);
		P.AwaitMap(TEXT("L_Meridian"));
		P.Add(TEXT("the fight is on after loading"), [Running](float) { return Running(1); });
		WinFight(P, Boarding);
		P.CheckStage(NoSignal, TEXT("Bulkhead"));
	});
}

SPECTRE_TEST(FSpectrePlayCooperationTest, "Play.EscapeByCooperation")
bool FSpectrePlayCooperationTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayInterrogation(P, { TEXT("Truth"), TEXT("TellAll") });
		P.WalkTo(250.f, 480.f);
		P.TalkTo(TEXT("EscortOfficer"), TEXT("EscortOffer"), { TEXT("Commit") });
		P.CheckStage(PrisonBreak, TEXT("Coop_Hangar"));
		P.Wait(0.8f);
		P.WalkPath({ { 250.f, 720.f }, { -320.f, 740.f }, { -325.f, 1050.f }, { -325.f, 2350.f }, { -350.f, 2640.f } });
		P.Shot(TEXT("Keizar_Hangar"));
		P.TalkTo(TEXT("EscortOfficer"), TEXT("EscortHangar"), { TEXT("Steal") });
		P.CheckStage(PrisonBreak, TEXT("Coop_Beacon"));
		P.WalkTo(230.f, 2690.f);
		P.UseSwitch(TEXT("Keizar.BeaconRemoved"));
		P.WalkPath({ { -150.f, 2640.f }, { -580.f, 2640.f }, { -650.f, 2960.f } });
		P.UseSwitch(TEXT("Keizar.Coop.Boarded"));

		// The Council, told the truth: no trials.
		CheckEscaped(P, ESpectreEscapeMethod::Cooperation);
		P.WalkTo(-520.f, 40.f);
		P.TalkTo(TEXT("Mira"), TEXT("MiraAntechamber"));
		P.WalkPath({ { -200.f, 0.f }, { 150.f, 0.f } });
		P.Shot(TEXT("Council_Chamber"));
		P.WalkPath({ { 900.f, 0.f }, { 1120.f, -40.f } });
		P.TalkTo(TEXT("Rhyne"), TEXT("CouncilDebrief"), { TEXT("Truth") });
		P.Check(TEXT("The Council has finished"), [&P] { return P.Quests().GetStatus(Council) == ESpectreQuestStatus::Completed; });
	});
}

SPECTRE_TEST(FSpectrePlaySoloTest, "Play.EscapeAlone")
bool FSpectrePlaySoloTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayInterrogation(P, { TEXT("Lie") });
		P.Shot(TEXT("Keizar_Cell"));
		P.WalkTo(330.f, 130.f);
		P.UseProp(TEXT("ServiceVent"), { TEXT("Commit") });
		P.CheckStage(PrisonBreak, TEXT("Solo_Cameras"));
		P.Wait(0.8f);
		P.WalkTo(275.f, 70.f);
		P.Tap(EKeys::C);
		P.WalkTo(275.f, -690.f);
		P.Tap(EKeys::C);
		P.Check(TEXT("The player can stand up in the service corridor"), [&P] { return !P.Player().IsCrouched(); });
		P.Shot(TEXT("Keizar_Alley"));
		P.Wait(5.f);
		P.CheckNeverNoticed();
		P.CheckReturnPoints();

		P.Sneak({ { -100.f, -700.f }, { -180.f, -830.f } });
		P.Shot(TEXT("Keizar_Camera"));
		P.Sneak({ { -270.f, -640.f }, { -450.f, -600.f }, { -600.f, -690.f }, { -710.f, -610.f } });
		P.Sneak({ { -850.f, -770.f }, { -1180.f, -640.f }, { -1330.f, -650.f }, { -1560.f, -730.f } });
		P.UseSwitch(TEXT("Keizar.CamerasDisabled"));
		P.CheckNeverNoticed();
		P.CheckStage(PrisonBreak, TEXT("Solo_Credentials"));
		P.CheckReturnPoints();

		// The guard outside the guard room goes down from behind. The one at the desk is avoided.
		P.WalkPath({ { -1000.f, -780.f }, { -300.f, -640.f }, { 275.f, -700.f } });
		P.TakeDownGuard();
		P.WalkTo(1150.f, -850.f);
		P.Sneak({ { 1010.f, -860.f }, { 1000.f, -1000.f }, { 750.f, -1300.f }, { 720.f, -1440.f } });
		P.UseSwitch(TEXT("Keizar.CredentialsStolen"));
		P.CheckStage(PrisonBreak, TEXT("Solo_Skiff"));
		P.Sneak({ { 850.f, -1560.f }, { 900.f, -1790.f } });
		P.Shot(TEXT("Keizar_Gallery"));
		P.Sneak({ { 1130.f, -2250.f } });
		P.Sneak({ { 1930.f, -2250.f } });
		P.Shot(TEXT("Keizar_GalleryCover"));
		P.Sneak({ { 2700.f, -2250.f }, { 3150.f, -2250.f } });
		P.CheckNeverNoticed();
		P.WalkPath({ { 3200.f, -2600.f }, { 3610.f, -2560.f } });
		P.UseSwitch(TEXT("Keizar.Solo.Boarded"));
		CheckEscaped(P, ESpectreEscapeMethod::Solo);
	});
}

SPECTRE_TEST(FSpectrePlayCaughtTest, "Play.BeingNoticedCostsGroundOnly")
bool FSpectrePlayCaughtTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayInterrogation(P, { TEXT("Withhold") });
		P.WalkTo(330.f, 130.f);
		P.UseProp(TEXT("ServiceVent"), { TEXT("Commit") });
		P.Wait(0.8f);
		P.WalkTo(275.f, 70.f);
		P.Tap(EKeys::C);
		P.WalkTo(275.f, -690.f);
		P.Tap(EKeys::C);
		// Straight into the first camera's light, and waiting there.
		P.WalkTo(-150.f, -640.f);
		P.Add(TEXT("the camera notices"), [&P](float) { return P.CountNoticed() == 1; });
		P.Wait(0.3f);
		P.Check(TEXT("The player falls back to the vent"), [&P] { return FVector::Dist2D(P.Player().GetActorLocation(), FVector(275.0, -640.0, 0.0)) < 80.0; });
		P.CheckStage(PrisonBreak, TEXT("Solo_Cameras"));
		P.Check(TEXT("and keeps playing"), [&P] { return P.Controller().GetControlMode() == ESpectreControlMode::Exploration; });
		P.Wait(6.f);
		P.Check(TEXT("The vent is a safe place"), [&P] { return P.CountNoticed() == 1; });
	});
}

SPECTRE_TEST(FSpectrePlayTovanTest, "Play.EscapeWithTovan")
bool FSpectrePlayTovanTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayInterrogation(P, { TEXT("Lie") });
		P.WalkTo(160.f, 250.f);
		P.UseProp(TEXT("TovanGrille"), { TEXT("Commit") });
		P.CheckStage(PrisonBreak, TEXT("Jedi_Guards"));
		P.Wait(1.5f);
		CheckWay(P, TEXT("out of the player's cell"), { 250.f, 200.f }, { 0.f, 725.f });
		CheckWay(P, TEXT("out of Tovan's cell"), { -170.f, 250.f }, { 0.f, 725.f });
		WinFight(P, TEXT("Encounter.Keizar.CellBlock"));
		P.CheckStage(PrisonBreak, TEXT("Jedi_Deck"));
		WinFight(P, TEXT("Encounter.Keizar.ServiceDeck"));
		P.CheckStage(PrisonBreak, TEXT("Jedi_Shuttle"));
		Travel(P, -2550.f, 725.f);
		P.WalkPath({ { -2850.f, 725.f }, { -3000.f, 430.f }, { -3250.f, 440.f } });
		P.Shot(TEXT("Keizar_ServiceShuttle"));
		P.UseSwitch(TEXT("Keizar.Jedi.Boarded"));
		CheckEscaped(P, ESpectreEscapeMethod::JediPrisoner);
		P.Check(TEXT("Tovan is a companion"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().HasCompanion(SpectreCharacters::Tovan); });
	});
}

SPECTRE_TEST(FSpectrePlaySellaTest, "Play.EscapeWithSella")
bool FSpectrePlaySellaTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayInterrogation(P, { TEXT("Truth"), TEXT("Stop") });
		P.WalkTo(340.f, 250.f);
		P.UseProp(TEXT("SellaGrille"), { TEXT("Commit") });
		P.CheckStage(PrisonBreak, TEXT("Criminal_Controls"));
		P.WalkTo(120.f, 380.f);
		P.UseProp(TEXT("CellControls"), { TEXT("Find"), TEXT("StarveNow"), TEXT("Ask") });
		P.CheckStage(PrisonBreak, TEXT("Criminal_Decks"));
		P.WalkTo(250.f, 420.f);
		P.Wait(0.8f);
		P.WalkPath({ { 250.f, 760.f }, { 1000.f, 780.f }, { 1230.f, 725.f } });
		P.CheckReturnPoints();
		P.Shot(TEXT("Keizar_LowerDecks"));
		P.Sneak({ { 1420.f, 700.f } });
		P.Sneak({ { 1440.f, 980.f }, { 1740.f, 980.f }, { 1980.f, 760.f }, { 2140.f, 760.f } });
		P.Shot(TEXT("Keizar_DecksCover"));
		P.Sneak({ { 2430.f, 760.f }, { 2560.f, 1010.f }, { 2820.f, 1010.f }, { 3120.f, 800.f } });
		P.CheckNeverNoticed();
		P.CheckStage(PrisonBreak, TEXT("Criminal_Hatch"));
		P.WalkTo(3170.f, 555.f);
		P.UseProp(TEXT("SmugglingHatch"));
		P.Wait(0.8f);
		P.WalkPath({ { 3200.f, 725.f }, { 3480.f, 725.f }, { 3600.f, 350.f }, { 3980.f, 380.f } });
		P.UseSwitch(TEXT("Keizar.Criminal.Boarded"));
		CheckEscaped(P, ESpectreEscapeMethod::CriminalPrisoner);
		P.Check(TEXT("Sella is a companion"), [&P] { return P.Subsystem<USpectreStorySubsystem>().GetState().HasCompanion(SpectreCharacters::Sella); });
	});
}

SPECTRE_TEST(FSpectrePlaySoldiersTest, "Play.EscapeWithSoldiers")
bool FSpectrePlaySoldiersTest::RunTest(const FString&)
{
	return LaunchJourney(*this, [](FSpectreAutopilot& P)
	{
		PlayInterrogation(P, { TEXT("Other") });
		P.WalkTo(400.f, 360.f);
		P.UseProp(TEXT("SoldiersSlot"), { TEXT("Commit") });
		P.CheckStage(PrisonBreak, TEXT("Republic_Keys"));
		WinFight(P, TEXT("Encounter.Keizar.Keys"));
		Travel(P, 400.f, 760.f);
		P.UseSwitch(TEXT("Keizar.SoldiersFreed"));
		P.CheckStage(PrisonBreak, TEXT("Republic_Cargo"));
		P.WalkPath({ { 850.f, 740.f }, { 1000.f, 800.f }, { 1010.f, 1080.f } });
		WinFight(P, TEXT("Encounter.Keizar.CargoRoute"));
		P.CheckStage(PrisonBreak, TEXT("Republic_Lifter"));
		Travel(P, 1025.f, 3250.f);
		P.WalkPath({ { 1050.f, 3620.f }, { 1230.f, 3800.f }, { 1340.f, 3850.f } });
		P.Shot(TEXT("Keizar_Lifter"));
		P.UseSwitch(TEXT("Keizar.Republic.Boarded"));
		CheckEscaped(P, ESpectreEscapeMethod::RepublicSoldiers);

		// The Council, lied to from the first question to the last.
		P.WalkPath({ { -200.f, 0.f }, { 900.f, 0.f }, { 1120.f, -40.f } });
		P.TalkTo(TEXT("Rhyne"), TEXT("CouncilDebrief"), { TEXT("Fleet"), TEXT("Men"), TEXT("Patrol"), TEXT("Blindfold"), TEXT("Nothing"), TEXT("Stole"), TEXT("NoOthers"), TEXT("Collapse") });
		P.Check(TEXT("The Council has finished"), [&P] { return P.Quests().GetStatus(Council) == ESpectreQuestStatus::Completed; });
	});
}

#endif

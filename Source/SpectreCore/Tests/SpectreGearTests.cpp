// Star Wars: The Spectre - weapons, armour, gadgets, climbing and companions: first the rules, then in the arena by pressing keys (GDD 5.1, 5.3, 9).

#include "Tests/SpectreFighterBot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AI/SpectreParty.h"
#include "Armoury/SpectreArmouryRules.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreGadget.h"
#include "World/SpectreStageActors.h"

namespace SpectreGearTests
{
	const FSpectreCombatDatabase& Data()
	{
		static const FSpectreCombatDatabase Loaded = FSpectreCombatDatabase::LoadFromAssets();
		return Loaded;
	}

	struct FOne
	{
		FSpectreFighter Fighter;
		FSpectreCombatState State;
		TArray<FSpectreCombatEvent> Events;

		explicit FOne(FName Id, const FSpectreOutfit* Outfit = nullptr)
			: Fighter(Data().MakeFighter(Id, ESpectreDifficulty::Normal))
		{
			if (Outfit) { Fighter.Wear(*Outfit, Data().Movesets); }
			State = FSpectreCombatRules::MakeState(Fighter);
		}

		void Wait(float Seconds)
		{
			for (; Seconds > 0.f; Seconds -= 1.f / 60.f) { FSpectreCombatRules::Advance(State, Fighter, 1.f / 60.f, Events); }
		}

		FSpectreHitResult Take(float Damage)
		{
			FSpectreStrike Strike;
			Strike.Damage = Damage;
			return FSpectreCombatRules::ResolveStrike(nullptr, nullptr, State, Fighter, Strike, FSpectreHitContext());
		}
	};

	void Carry(FSpectreStoryState& State, const TArray<FName>& Items)
	{
		for (const FName Item : Items) { State.Items.Add(Item, 3); }
	}

	FSpectreLightsaber Shaped(const FSpectreSaberCatalogue& Catalogue, const FSpectreStoryState& State, FName Shape)
	{
		FSpectreLightsaber Saber = FSpectreArmouryRules::GetCarried(Catalogue, State);
		Saber.ConfigurationId = Shape;
		return Saber;
	}

	// --- In the arena ---

	const TCHAR* const Arena = TEXT("/Game/Levels/Testing/L_CombatArena");
	const TCHAR* const Everything[] = { TEXT("BlasterPistol"), TEXT("HeavyPistol"), TEXT("StunPistol"), TEXT("BlasterRifle"), TEXT("Carbine"), TEXT("ScatterBlaster"), TEXT("SniperRifle"), TEXT("Repeater") };

	ASpectreEncounter* Find(const FSpectreAutopilot& Pilot, FName StartEvent)
	{
		for (TActorIterator<ASpectreEncounter> It(&Pilot.World()); It; ++It)
		{
			if (It->StartEvent == StartEvent) { return *It; }
		}
		return nullptr;
	}

	void Enter(FSpectreAutopilot& P)
	{
		P.Wait(1.f);
		P.Do(TEXT("empty pockets"), [&P]
		{
			P.Subsystem<USpectreCombatLibrary>().SetDifficulty(ESpectreDifficulty::Normal);
			P.Subsystem<USpectreStorySubsystem>().ResetForNewGame(TEXT("Tester"));
			P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Stop"));
			P.Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-1400.f, 0.f, 100.f)));
			FixTheDice();
		});
		P.Wait(0.3f);
	}

	void Edit(FSpectreAutopilot& P, TFunction<void(FSpectreStoryState&)> Change)
	{
		P.Do(TEXT("change what is carried"), [&P, Change]
		{
			P.Subsystem<USpectreStorySubsystem>().Change(TEXT("Test"), [&](FSpectreStoryState& State)
			{
				Change(State);
				return FSpectreRuleResult::Allow();
			});
		});
		P.Wait(0.2f);
	}

	/** Keeps the trigger down while somebody is in front, steps back from blades and waits out the heat. */
	void Gunslinger(FSpectreFighterBot& Bot, float DeltaTime)
	{
		USpectreCombatComponent* Foe = Bot.Nearest();
		if (!Foe)
		{
			Bot.Pilot.SetHeld(EKeys::LeftMouseButton, false);
			Bot.Stand();
			return;
		}
		Bot.LookAt(*Foe);
		float Seconds = 0.f;
		if ((Bot.NextStriker(Seconds) && Seconds < 0.14f) || Bot.NextBolt() < 0.1f)
		{
			Bot.Pilot.SetHeld(EKeys::LeftMouseButton, false);
			Bot.Pilot.SetHeld(EKeys::W, false);
			Bot.Pilot.SetHeld(EKeys::A, true);
			Bot.Pilot.Click(EKeys::C);
			return;
		}
		const bool bSees = USpectreCombatSubsystem::Get(&Bot.Pilot.World())->HasLineOfSight(Bot.Me().GetChestLocation(), Foe->GetChestLocation());
		Bot.Approach(*Foe, bSees ? 900.f : 100.f, DeltaTime);
		Bot.Pilot.SetHeld(EKeys::S, bSees && Bot.Distance(*Foe) < 350.f);
		Bot.Pilot.SetHeld(EKeys::LeftMouseButton, bSees && !Bot.Me().GetState().bOverheated);
	}

	void FightWith(FSpectreAutopilot& Pilot, FName Event, const FString& Name, TFunction<void(FSpectreFighterBot&, float)> Style, TFunction<void(FSpectreFighterBot&)> Verify)
	{
		FSpectreAutopilot* P = &Pilot;
		const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
		Pilot.Do(TEXT("start with ") + Name, [P, Bot, Event]
		{
			P->Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-900.f, 0.f, 100.f)));
			P->Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(Event);
			Bot->Begin();
		});
		Pilot.Wait(0.2f);
		Pilot.Shot(Name + TEXT("_Ready"));
		Pilot.Add(Name, [P, Bot, Event, Name, Style](float Elapsed)
		{
			const bool bLost = P->Controller().IsDefeated();
			if (!bLost)
			{
				Style(*Bot, FApp::GetDeltaTime());
				Bot->Watch(FApp::GetDeltaTime());
			}
			if (!bLost && Find(*P, Event)->IsRunning()) { return false; }
			P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] %s: %s after %.1f s, health %.0f, parries %d, hits dealt %d, taken %d, finishers %d"), *Name, bLost ? TEXT("lost") : TEXT("won"), Elapsed,
				P->Player().GetCombat()->GetState().Health, Bot->Tally.Parries, Bot->Tally.HitsDealt, Bot->Tally.HitsTaken, Bot->Tally.Finishers));
			if (bLost) { P->GetTest().AddError(Name + TEXT(": the player was defeated.")); }
			return true;
		}, 120.f);
		Pilot.Do(TEXT("judge ") + Name, [P, Bot, Event, Verify]
		{
			Bot->End();
			Find(*P, Event)->Stop();
			Verify(*Bot);
		});
		Pilot.Add(TEXT("on the feet again"), [P](float) { return !P->Controller().IsDefeated(); });
		Pilot.Wait(0.3f);
	}

	bool InArena(FAutomationTestBase& Test, TFunctionRef<void(FSpectreAutopilot&)> Script)
	{
		if (!Test.TestTrue("The arena opens", AutomationOpenMap(Arena))) { return false; }
		const TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(Test);
		Enter(*Pilot);
		Script(*Pilot);
		// Tests that follow share the game.
		Pilot->Do(TEXT("leave nothing behind"), [P = &Pilot.Get()] { P->Subsystem<USpectreStorySubsystem>().ResetForNewGame(FString()); });
		Pilot->Wait(0.2f);
		FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
		return true;
	}
}

SPECTRE_TEST(FSpectreOutfitTest, "Combat.WhatIsWornCounts")
bool FSpectreOutfitTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	FSpectreTestGame Game;
	const FSpectreEconomyData& Economy = Game.Armoury->GetEconomy();
	const FSpectreSaberCatalogue& Catalogue = Game.Armoury->GetSaberCatalogue();
	FSpectreStoryState State;

	const FSpectreOutfit Bare = FSpectreArmouryRules::MakeSaberOutfit(Economy, Catalogue, State, false);
	Carry(State, { TEXT("PaddedJacket"), TEXT("PlatedVest"), TEXT("SealedGreaves") });
	const FSpectreOutfit Plated = FSpectreArmouryRules::MakeSaberOutfit(Economy, Catalogue, State, false);
	TestEqual("One piece for each part of the body, the better one", FSpectreArmouryRules::GetWorn(Economy, State).Num(), 2);
	FOne Without(SpectreCombatants::Player, &Bare);
	FOne With(SpectreCombatants::Player, &Plated);
	TestTrue("Armour adds health", With.State.Health > Without.State.Health);
	TestTrue("Armour takes something off every hit", With.Take(20.f).Damage < Without.Take(20.f).Damage);

	// GDD 5.3: every shape is a weapon of its own.
	TSet<FName> Movesets;
	Carry(State, { TEXT("Part_SplitCoupling") });
	for (const FSpectreSaberConfiguration& Shape : Catalogue.Configurations)
	{
		State.Lightsaber = Shaped(Catalogue, State, Shape.ConfigurationId);
		for (const bool bOther : { false, true })
		{
			if (bOther && Shape.OtherMovesetId.IsNone()) { continue; }
			const FSpectreOutfit Outfit = FSpectreArmouryRules::MakeSaberOutfit(Economy, Catalogue, State, bOther);
			Movesets.Add(Outfit.MovesetId);
			FOne Holder(SpectreCombatants::Player, &Outfit);
			const FString Where = Shape.ConfigurationId.ToString() + (bOther ? TEXT(", taken apart") : TEXT(""));
			TestTrue(TEXT("It can be fought with: ") + Where, Holder.Fighter.IsValid());
			TestEqual(TEXT("A light attack starts: ") + Where, FSpectreCombatRules::RequestAttack(Holder.State, Holder.Fighter, false), ESpectreRequestResult::Started);
			FOne Heavy(SpectreCombatants::Player, &Outfit);
			TestEqual(TEXT("A heavy attack starts: ") + Where, FSpectreCombatRules::RequestAttack(Heavy.State, Heavy.Fighter, true), ESpectreRequestResult::Started);
		}
	}
	TestTrue("At least four different ways to fight", Movesets.Num() >= 4);
	return true;
}

SPECTRE_TEST(FSpectreHeatTest, "Combat.BlastersOverheat")
bool FSpectreHeatTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	FSpectreTestGame Game;
	for (const TCHAR* Gun : Everything)
	{
		FSpectreStoryState State;
		Carry(State, { Gun });
		const FSpectreOutfit Outfit = FSpectreArmouryRules::MakeBlasterOutfit(Game.Armoury->GetEconomy(), State);
		FOne Shooter(SpectreCombatants::PlayerRanged, &Outfit);
		if (!TestTrue(FString::Printf(TEXT("%s can be fired"), Gun), Shooter.Fighter.IsValid() && Shooter.Fighter.Attributes().RangedDamage > 0.f)) { continue; }
		float Seconds = 0.f;
		while (!Shooter.State.bOverheated && Seconds < 30.f)
		{
			FSpectreCombatRules::RequestAttack(Shooter.State, Shooter.Fighter, false);
			Shooter.Wait(1.f / 60.f);
			Seconds += 1.f / 60.f;
		}
		const int32 Shots = Shooter.Events.FilterByPredicate([](const FSpectreCombatEvent& Event) { return Event.Type == ESpectreCombatEventType::ShotFired; }).Num();
		TestTrue(FString::Printf(TEXT("%s overheats if the trigger is never let go (%d shots in %.1f s)"), Gun, Shots, Seconds), Shooter.State.bOverheated && Shots > 1);
		Shooter.Wait(1.2f);
		Shooter.Events.Reset();
		FSpectreCombatRules::RequestAttack(Shooter.State, Shooter.Fighter, false);
		if (Shooter.State.bOverheated) { TestTrue(FString::Printf(TEXT("%s does not fire while overheated"), Gun), Shooter.State.Action != ESpectreCombatAction::Attacking); }
		Shooter.Wait(6.f);
		TestFalse(FString::Printf(TEXT("%s cools down"), Gun), Shooter.State.bOverheated);
		TestEqual(FString::Printf(TEXT("%s fires again"), Gun), FSpectreCombatRules::RequestAttack(Shooter.State, Shooter.Fighter, false), ESpectreRequestResult::Started);
	}
	return true;
}

SPECTRE_TEST(FSpectreYieldTest, "Combat.PeopleOfTheStoryYield")
bool FSpectreYieldTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	for (const TCHAR* Id : { TEXT("Selan"), TEXT("Ghakko"), TEXT("VornKade"), TEXT("SithExaminer"), TEXT("Adjutant") })
	{
		FOne Foe(Id);
		FOne Me(SpectreCombatants::Player);
		Foe.State.Health = 5.f;
		TestEqual(FString::Printf(TEXT("%s is beaten"), Id), Foe.Take(200.f).Outcome, ESpectreHitOutcome::Killed);
		TestEqual(FString::Printf(TEXT("%s goes down on one knee"), Id), Foe.State.MoveId, SpectreMoves::Yield);
		TestFalse(FString::Printf(TEXT("%s cannot be finished off: the story decides"), Id), FSpectreCombatRules::CanFinish(Me.State, Me.Fighter, Foe.State, Foe.Fighter, 100.f));
	}

	// The level itself can hurt, and neither guard nor dodge helps.
	FOne Walker(SpectreCombatants::Player);
	FSpectreCombatRules::SetGuard(Walker.State, Walker.Fighter, true);
	Walker.Wait(0.05f);
	const float Before = Walker.State.Health;
	TestTrue("A trapped floor hurts through a raised guard", FSpectreCombatRules::ResolveHazard(Walker.State, Walker.Fighter, 12.f) > 0.f && Walker.State.Health < Before);
	return true;
}

SPECTRE_TEST(FSpectreItemTest, "Armoury.Items")
bool FSpectreItemTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	FSpectreTestGame Game;
	TestTrue("Nothing to shoot with at first", Game.Armoury->GetBlaster() == nullptr && Game.Armoury->GetQuickItem() == nullptr);
	Game.Story->AddItem(TEXT("BlasterPistol"), 1);
	Game.Story->AddItem(TEXT("Repeater"), 1);
	TestTrue("The first blaster is at hand at once", Game.Armoury->GetBlaster() != nullptr);
	TestTrue("The player picks another", Game.Armoury->ChooseBlaster(TEXT("Repeater")) && Game.Armoury->GetBlaster()->ItemId == TEXT("Repeater"));
	AddExpectedErrorPlain(TEXT("The player has no blaster called SniperRifle"));
	TestFalse("But only what they own", Game.Armoury->ChooseBlaster(TEXT("SniperRifle")));

	Game.Story->AddItem(TEXT("Medpac"), 1);
	Game.Story->AddItem(TEXT("FragGrenade"), 2);
	Game.Armoury->ChooseQuickItem(TEXT("Medpac"));
	SaveAndReload(Game);
	TestTrue("Both choices are saved", Game.Armoury->GetQuickItem() && Game.Armoury->GetQuickItem()->ItemId == TEXT("Medpac") && Game.Armoury->GetBlaster()->ItemId == TEXT("Repeater"));
	TestTrue("A medpac is used up", Game.Armoury->UseItem(TEXT("Medpac")) && Game.State().Items.FindRef(TEXT("Medpac")) == 0);
	TestTrue("The next thing in the bag takes its place", Game.Armoury->GetQuickItem() && Game.Armoury->GetQuickItem()->ItemId == TEXT("FragGrenade"));

	// GDD 5.3: the split saber takes a part that has to be bought.
	FSpectreLightsaber Split = Shaped(Game.Armoury->GetSaberCatalogue(), Game.State(), TEXT("Split"));
	TestFalse("No split saber without its coupling", FSpectreArmouryRules::CanCarry(Game.Armoury->GetSaberCatalogue(), Split, Game.State(), Game.Quests->GetLog()).bAllowed);
	Game.Story->AddItem(TEXT("Part_SplitCoupling"), 1);
	TestTrue("With it the player builds one", Game.Armoury->BuildLightsaber(Split) && Game.Armoury->HasOtherShape());
	return true;
}

SPECTRE_TEST(FSpectreShapesPlayTest, "Play.Arena.EveryLightsaberShape")
bool FSpectreShapesPlayTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	return InArena(*this, [this](FSpectreAutopilot& P)
	{
		for (const TCHAR* Shape : { TEXT("DoubleBladed"), TEXT("Dual"), TEXT("Pike"), TEXT("Split") })
		{
			Edit(P, [&P, Shape](FSpectreStoryState& State)
			{
				State.Items.Add(TEXT("Part_SplitCoupling"), 1);
				State.Lightsaber = Shaped(P.Subsystem<USpectreArmourySubsystem>().GetSaberCatalogue(), State, Shape);
			});
			P.Wait(0.5f);
			if (FCString::Strcmp(Shape, TEXT("Split")) == 0)
			{
				P.Tap(EKeys::X);
				P.Wait(0.5f);
				P.Check(TEXT("X takes the split saber apart"), [&P] { return P.Player().GetCombat()->GetFighter().Moveset->MovesetId == TEXT("DualSaber"); });
			}
			FightWith(P, TEXT("Arena.Blades"), Shape, Duelist, [this, Shape](FSpectreFighterBot& Bot)
			{
				TestTrue(FString::Printf(TEXT("%s hits"), Shape), Bot.Tally.HitsDealt > 1);
			});
		}
		P.Tap(EKeys::X);
		P.Wait(0.5f);
		P.Check(TEXT("X joins it again"), [&P] { return P.Player().GetCombat()->GetFighter().Moveset->MovesetId == TEXT("DoubleSaber"); });
	});
}

SPECTRE_TEST(FSpectreBlasterPlayTest, "Play.Arena.EveryBlaster")
bool FSpectreBlasterPlayTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	return InArena(*this, [this](FSpectreAutopilot& P)
	{
		P.Tap(EKeys::X);
		P.Wait(0.3f);
		P.Check(TEXT("Without a blaster X changes nothing"), [&P] { return !P.Player().IsShooting(); });
		for (const TCHAR* Gun : Everything)
		{
			Edit(P, [Gun](FSpectreStoryState& State)
			{
				State.Items.Add(Gun, 1);
				State.BlasterId = Gun;
			});
			if (Gun == Everything[0]) { P.Tap(EKeys::X); }
			P.Wait(0.5f);
			P.Check(FString::Printf(TEXT("%s is in hand"), Gun), [&P, Gun] { return P.Player().IsShooting() && P.Subsystem<USpectreArmourySubsystem>().GetBlaster()->ItemId == Gun; });
			FightWith(P, TEXT("Arena.Blades"), Gun, Gunslinger, [this, Gun](FSpectreFighterBot& Bot)
			{
				TestTrue(FString::Printf(TEXT("%s hits"), Gun), Bot.Tally.HitsDealt > 1);
			});
		}
		P.Tap(EKeys::X);
		P.Wait(0.5f);
		P.Check(TEXT("X brings the lightsaber back"), [&P] { return !P.Player().IsShooting() && P.Player().GetCombat()->CombatantId == SpectreCombatants::Player; });
	});
}

SPECTRE_TEST(FSpectreItemsPlayTest, "Play.Arena.ItemsAndClimbing")
bool FSpectreItemsPlayTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	return InArena(*this, [](FSpectreAutopilot& P)
	{
		auto Carried = [&P](FName Item) { return P.Subsystem<USpectreStorySubsystem>().GetState().Items.FindRef(Item); };
		auto Gadgets = [&P](ESpectreGadgetKind Kind)
		{
			int32 Count = 0;
			for (TActorIterator<ASpectreGadget> It(&P.World()); It; ++It) { Count += It->GetKind() == Kind ? 1 : 0; }
			return Count;
		};
		Edit(P, [](FSpectreStoryState& State)
		{
			State.Items.Add(TEXT("Medpac"), 2);
			State.QuickItemId = TEXT("Medpac");
		});
		P.Tap(EKeys::G);
		P.Wait(0.2f);
		P.Check(TEXT("Nobody wastes a medpac on good health"), [Carried] { return Carried(TEXT("Medpac")) == 2; });
		P.Do(TEXT("be hurt"), [&P] { P.Player().GetCombat()->EditState().Health = 40.f; });
		P.Tap(EKeys::G);
		P.Wait(0.2f);
		P.Check(TEXT("G uses the medpac"), [&P, Carried] { return Carried(TEXT("Medpac")) == 1 && P.Player().GetCombat()->GetState().Health > 70.f; });

		// B goes through the bag.
		Edit(P, [](FSpectreStoryState& State)
		{
			State.Items.Add(TEXT("StimShot"), 1);
			State.Items.Add(TEXT("FragGrenade"), 1);
			State.Items.Add(TEXT("ProximityMine"), 1);
			State.Items.Add(TEXT("PocketTurret"), 1);
			State.Items.Add(TEXT("PlatedVest"), 1);
			State.Items.Add(TEXT("Carbine"), 1);
			State.Items.Add(TEXT("HeavyPistol"), 1);
		});
		auto Ready = [&P](const TCHAR* Item)
		{
			for (int32 Press = 0; Press < 6; ++Press)
			{
				P.Do(TEXT("look in the bag"), [&P, Item]
				{
					if (P.Subsystem<USpectreArmourySubsystem>().GetQuickItem()->ItemId != Item) { P.Click(EKeys::B); }
				});
				P.Wait(0.25f);
			}
			P.Check(FString::Printf(TEXT("B finds the %s"), Item), [&P, Item] { return P.Subsystem<USpectreArmourySubsystem>().GetQuickItem()->ItemId == Item; });
		};
		Ready(TEXT("StimShot"));
		P.Tap(EKeys::G);
		P.Wait(0.2f);
		P.Check(TEXT("A stim shot works for a while"), [&P] { return P.Player().GetCombat()->GetState().Boost > 15.f; });

		P.Tap(EKeys::I);
		P.Wait(0.4f);
		P.CheckPanel(TEXT("Loadout"));
		P.Shot(TEXT("Loadout"));
		P.LeavePanel();

		// Everything that goes bang, with two droids to try it on.
		const TSharedRef<float> Health = MakeShared<float>(0.f);
		auto Total = [&P]
		{
			float Sum = 0.f;
			for (const USpectreCombatComponent* Fighter : USpectreCombatSubsystem::Get(&P.World())->GetFighters()) { Sum += Fighter->Team == ESpectreTeam::Enemies ? Fighter->GetState().Health : 0.f; }
			return Sum;
		};
		Ready(TEXT("PocketTurret"));
		P.Do(TEXT("bring in the droids"), [&P] { P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Blades")); });
		P.Wait(0.5f);
		P.Tap(EKeys::G);
		P.Wait(0.3f);
		P.Check(TEXT("The turret stands"), [Gadgets] { return Gadgets(ESpectreGadgetKind::Turret) == 1; });
		P.Shot(TEXT("Turret"));
		P.Do(TEXT("remember their health"), [Health, Total] { *Health = Total(); });
		P.Add(TEXT("the turret hits somebody"), [Health, Total](float) { return Total() < *Health; }, 12.f);
		Ready(TEXT("FragGrenade"));
		P.Do(TEXT("start over"), [&P]
		{
			P.Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-900.f, 0.f, 100.f)));
			for (TActorIterator<ASpectreGadget> It(&P.World()); It; ++It) { It->Destroy(); }
			P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Stop"));
			P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Blades"));
		});
		P.Wait(1.f);
		P.Do(TEXT("remember their health"), [Health, Total] { *Health = Total(); });
		P.Tap(EKeys::G);
		P.Wait(0.2f);
		P.Shot(TEXT("Grenade"));
		P.Add(TEXT("the grenade hurts somebody"), [Health, Total](float) { return Total() < *Health - 10.f; }, 6.f);
		P.Shot(TEXT("Explosion"));
		Ready(TEXT("ProximityMine"));
		P.Do(TEXT("start over"), [&P]
		{
			P.Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-900.f, 0.f, 100.f)));
			P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Stop"));
			P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Blades"));
		});
		P.Do(TEXT("remember their health"), [Health, Total] { *Health = Total(); });
		P.Tap(EKeys::G);
		P.Wait(0.2f);
		P.Check(TEXT("The mine lies there"), [Gadgets] { return Gadgets(ESpectreGadgetKind::Mine) == 1; });
		P.Hold(EKeys::S);
		P.Add(TEXT("somebody steps on it"), [Health, Total](float) { return Total() < *Health - 10.f; }, 12.f);
		P.Release(EKeys::S);
		P.Check(TEXT("Everything is used up"), [Carried] { return Carried(TEXT("FragGrenade")) + Carried(TEXT("ProximityMine")) + Carried(TEXT("PocketTurret")) == 0; });
		P.Do(TEXT("send them home"), [&P]
		{
			P.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Stop"));
			P.Player().Revive(FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.f, 150.f, 100.f)));
		});
		P.Wait(0.3f);

		// GDD 5.1: onto a block up to the chest, and from there onto a ledge that no jump reaches from the floor.
		P.Hold(EKeys::W);
		P.Wait(0.8f);
		P.Release(EKeys::W);
		P.Tap(EKeys::SpaceBar);
		P.Wait(0.2f);
		P.Shot(TEXT("Mantle"));
		P.Wait(0.7f);
		P.Check(TEXT("On top of the cover"), [&P] { return P.Player().GetActorLocation().Z > 180.0 && !P.Player().IsMantling() && P.Player().GetCharacterMovement()->IsMovingOnGround(); });
		P.Do(TEXT("to the gallery"), [&P] { P.Player().Revive(FTransform(FRotator::ZeroRotator, FVector(1100.f, 0.f, 200.f))); });
		P.Wait(0.3f);
		P.Hold(EKeys::W);
		P.Wait(0.4f);
		P.Release(EKeys::W);
		P.Tap(EKeys::SpaceBar);
		P.Wait(0.9f);
		P.Check(TEXT("On the gallery"), [&P] { return P.Player().GetActorLocation().Z > 280.0; });
	});
}

SPECTRE_TEST(FSpectrePartyPlayTest, "Play.Arena.CompanionsComeAlong")
bool FSpectrePartyPlayTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	return InArena(*this, [this](FSpectreAutopilot& P)
	{
		const TSharedRef<TWeakObjectPtr<ASpectreParty>> Party = MakeShared<TWeakObjectPtr<ASpectreParty>>();
		Edit(P, [](FSpectreStoryState& State) { State.ActiveParty = { TEXT("Mira"), TEXT("Raxen") }; });
		P.Do(TEXT("a level with companions"), [&P, Party] { *Party = P.World().SpawnActor<ASpectreParty>(); });
		P.Wait(1.f);
		P.Check(TEXT("Both are there, close by"), [&P, Party]
		{
			bool bClose = (*Party)->GetMembers().Num() == 2;
			for (const auto& Member : (*Party)->GetMembers()) { bClose &= FVector::Dist(Member.Value->GetActorLocation(), P.Player().GetActorLocation()) < 500.0; }
			return bClose;
		});
		P.Shot(TEXT("Party"));
		P.WalkTo(-200.f, 0.f);
		P.Wait(2.f);
		P.Check(TEXT("They keep up"), [&P, Party]
		{
			bool bClose = true;
			for (const auto& Member : (*Party)->GetMembers()) { bClose &= FVector::Dist(Member.Value->GetActorLocation(), P.Player().GetActorLocation()) < 600.0; }
			return bClose;
		});
		// A hurt player, and a doctor.
		P.Do(TEXT("be hurt"), [&P] { P.Player().GetCombat()->EditState().Health = 40.f; });
		P.Wait(0.6f);
		P.Check(TEXT("Mira closes the wound"), [&P] { return P.Player().GetCombat()->GetState().Health > 55.f; });
		const TSharedRef<bool> bTurret = MakeShared<bool>(false);
		FightWith(P, TEXT("Arena.Bodyguard"), TEXT("ThreeAgainstOne"), [&P, bTurret](FSpectreFighterBot& Bot, float DeltaTime)
		{
			Duelist(Bot, DeltaTime);
			*bTurret |= static_cast<bool>(TActorIterator<ASpectreGadget>(&P.World()));
		}, [this, bTurret](FSpectreFighterBot&) { TestTrue("Raxen has set up a turret", *bTurret); });
		// Whoever went down gets up again.
		P.Do(TEXT("one of them falls"), [Party] { (*Party)->GetMembers()[TEXT("Raxen")]->GetCombat()->Burn(1000.f); });
		P.Wait(0.5f);
		P.Check(TEXT("Raxen is down"), [Party] { return !(*Party)->GetMembers()[TEXT("Raxen")]->GetCombat()->IsAlive(); });
		P.Wait(1.f);
		P.Shot(TEXT("PartyDown"));
		P.Wait(3.5f);
		P.Check(TEXT("And up again"), [Party] { return (*Party)->GetMembers()[TEXT("Raxen")]->GetCombat()->IsAlive(); });
		Edit(P, [](FSpectreStoryState& State) { State.ActiveParty = { TEXT("Mira") }; });
		P.Wait(0.5f);
		P.Check(TEXT("Whoever is sent home is gone"), [Party] { return (*Party)->GetMembers().Num() == 1; });
		P.Do(TEXT("goodbye"), [Party]
		{
			for (const auto& Member : (*Party)->GetMembers()) { Member.Value->Destroy(); }
			(*Party)->Destroy();
		});
	});
}

SPECTRE_TEST(FSpectreHazardPlayTest, "Play.Arena.TrappedFloor")
bool FSpectreHazardPlayTest::RunTest(const FString&)
{
	using namespace SpectreGearTests;
	return InArena(*this, [](FSpectreAutopilot& P)
	{
		const TSharedRef<TWeakObjectPtr<ASpectreHazard>> Trap = MakeShared<TWeakObjectPtr<ASpectreHazard>>();
		P.Do(TEXT("lay a trap"), [&P, Trap]
		{
			*Trap = P.World().SpawnActor<ASpectreHazard>(FVector(-900.f, 0.f, 60.f), FRotator::ZeroRotator);
			(*Trap)->SetExtent(FVector(150.f, 150.f, 60.f));
		});
		P.Wait(4.f);
		P.Check(TEXT("It harms nobody who stands elsewhere"), [&P] { return P.Player().GetCombat()->GetHealthFraction() == 1.f; });
		P.WalkTo(-900.f, 0.f);
		P.Add(TEXT("it bites"), [&P](float) { return P.Player().GetCombat()->GetHealthFraction() < 1.f; }, 5.f);
		P.Shot(TEXT("Trap"));
		P.Do(TEXT("take it up"), [Trap] { (*Trap)->Destroy(); });
	});
}

#endif

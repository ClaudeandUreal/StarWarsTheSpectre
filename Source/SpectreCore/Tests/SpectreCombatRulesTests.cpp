// Star Wars: The Spectre - the rules of a fight, tested without a level.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatRules.h"
#include "Combat/SpectreCombatValidation.h"
#include "Story/SpectreGameplayTags.h"

using FRules = FSpectreCombatRules;
using EAction = ESpectreCombatAction;
using EOutcome = ESpectreHitOutcome;

namespace
{
	const FSpectreCombatDatabase& GetData()
	{
		static const FSpectreCombatDatabase Data = FSpectreCombatDatabase::LoadFromAssets();
		return Data;
	}

	/** One side of a fight, with its own clock. */
	struct FTestFighter
	{
		FSpectreFighter Fighter;
		FSpectreCombatState State;
		TArray<FSpectreCombatEvent> Events;

		explicit FTestFighter(FName Id, ESpectreDifficulty Difficulty = ESpectreDifficulty::Normal)
			: Fighter(GetData().MakeFighter(Id, Difficulty))
			, State(FRules::MakeState(Fighter))
		{
		}

		void Wait(float Seconds, float Frame = 1.f / 60.f)
		{
			while (Seconds > UE_KINDA_SMALL_NUMBER)
			{
				const float Now = FMath::Min(Seconds, Frame);
				FRules::Advance(State, Fighter, Now, Events);
				Seconds -= Now;
			}
		}

		/** Presses the guard and holds it for a while. */
		void Raise(float HeldFor = 0.f)
		{
			FRules::SetGuard(State, Fighter, true);
			Wait(1.f / 120.f, 1.f / 120.f);
			Wait(HeldFor, 1.f / 120.f);
		}

		void Lower() { FRules::SetGuard(State, Fighter, false); }

		int32 Count(ESpectreCombatEventType Type) const
		{
			return Events.FilterByPredicate([Type](const FSpectreCombatEvent& Event) { return Event.Type == Type; }).Num();
		}

		/** Plays the move up to its strike and lands it. */
		FSpectreHitResult Strike(FName MoveId, FTestFighter& Target, float Angle = 0.f)
		{
			const FSpectreMove* Move = Fighter.Moveset->Find(MoveId);
			check(Move);
			if (State.MoveId != MoveId)
			{
				State.Action = EAction::Ready;
				FRules::StartAttack(State, Fighter, MoveId);
			}
			State.Time = Move->Windup + 0.01f;
			return Hit(*Move, Target, Angle);
		}

		FSpectreHitResult Hit(const FSpectreMove& Move, FTestFighter& Target, float Angle = 0.f)
		{
			FSpectreHitContext Context;
			Context.Angle = Angle;
			return FRules::ResolveStrike(&State, &Fighter, Target.State, Target.Fighter, FRules::MakeStrike(Fighter, Move), Context);
		}
	};

	const TCHAR* const PlayerId = TEXT("Player");
	const TCHAR* const BladeId = TEXT("PirateBlade");
	const TCHAR* const GunnerId = TEXT("PirateBlaster");
	const TCHAR* const EliteId = TEXT("Bodyguard");
}

SPECTRE_TEST(FSpectreCombatDataTest, "Combat.Data")
bool FSpectreCombatDataTest::RunTest(const FString&)
{
	for (const FString& Problem : SpectreCombatValidation::Validate(GetData()))
	{
		AddError(Problem);
	}
	for (const TCHAR* Id : { PlayerId, BladeId, GunnerId, EliteId, TEXT("PlayerUnarmed"), TEXT("CellGuard"), TEXT("CellGunner"), TEXT("Talia"), TEXT("Tovan"), TEXT("RepublicSoldier") })
	{
		UTEST_TRUE(FString::Printf(TEXT("%s is complete"), Id), GetData().MakeFighter(Id).IsValid());
	}

	// The checks themselves must notice mistakes.
	FSpectreCombatDatabase Damaged = GetData();
	Damaged.Combatants[BladeId].Behaviour.Attacks[0].MaxRange = 900.f;
	TestEqual(TEXT("An attack that cannot reach is reported"), SpectreCombatValidation::Validate(Damaged).Num(), 1);
	Damaged = GetData();
	FSpectreMove* Slash = Damaged.Movesets[TEXT("Vibroblade")].Moves.FindByPredicate([](const FSpectreMove& Move) { return Move.MoveId == TEXT("Slash"); });
	Slash->Windup = 0.1f;
	// By everyone who fights with these moves.
	int32 Users = 0;
	for (const TPair<FName, FSpectreCombatantData>& Combatant : Damaged.Combatants)
	{
		Users += Combatant.Value.MovesetId == TEXT("Vibroblade") && Combatant.Value.Behaviour.Attacks.ContainsByPredicate([](const FSpectreAttackOption& Choice) { return Choice.MoveId == TEXT("Slash"); }) ? 1 : 0;
	}
	const TArray<FString> Unreadable = SpectreCombatValidation::Validate(Damaged);
	TestTrue(TEXT("An unreadable attack is reported"), Users > 1 && Unreadable.Num() >= Users - 1);
	for (const FString& Problem : Unreadable) { TestTrue(TEXT("And nothing else is: ") + Problem, Problem.Contains(TEXT("Slash"))); }
	return true;
}

SPECTRE_TEST(FSpectreCombatComboTest, "Combat.Combo")
bool FSpectreCombatComboTest::RunTest(const FString&)
{
	FTestFighter Me(PlayerId);
	const FSpectreMoveset& Moveset = *Me.Fighter.Moveset;
	TestEqual(TEXT("The first attack starts at once"), FRules::RequestAttack(Me.State, Me.Fighter, false), ESpectreRequestResult::Started);
	TestEqual(TEXT("It is the light opener"), Me.State.MoveId, Moveset.Light);

	// Pressing again and again walks through the whole combo, and only a strike that has ended can be followed.
	TArray<FName> Played = { Me.State.MoveId };
	for (int32 Press = 0; Press < 200 && Played.Num() < 5; ++Press)
	{
		const float Phase = FRules::GetPhase(Me.State, Me.Fighter);
		const FName Before = Me.State.MoveId;
		FRules::RequestAttack(Me.State, Me.Fighter, false);
		Me.Wait(0.05f);
		if (Me.State.MoveId != Before)
		{
			TestTrue(TEXT("Never cuts off a strike"), Phase >= 1.9f);
			Played.Add(Me.State.MoveId);
		}
	}
	TestEqual(TEXT("Four attacks, then the first again"), Played, TArray<FName>{ TEXT("Light1"), TEXT("Light2"), TEXT("Light3"), TEXT("Light4"), TEXT("Light1") });

	FTestFighter Slow(PlayerId);
	FRules::RequestAttack(Slow.State, Slow.Fighter, false);
	Slow.Wait(0.03f);
	TestEqual(TEXT("An early press is remembered"), FRules::RequestAttack(Slow.State, Slow.Fighter, true), ESpectreRequestResult::Buffered);
	Slow.Wait(GetData().Tuning.InputBuffer + 0.1f);
	TestEqual(TEXT("But not for long"), Slow.State.MoveId, Moveset.Light);
	Slow.Wait(1.f);
	TestEqual(TEXT("And then nothing happens"), Slow.State.Action, EAction::Ready);

	FTestFighter Runner(PlayerId);
	FRules::RequestAttack(Runner.State, Runner.Fighter, false, true);
	TestEqual(TEXT("A sprinting attack is a thrust"), Runner.State.MoveId, Moveset.Sprint);

	FTestFighter Unarmed(PlayerId);
	Unarmed.State.bArmed = false;
	TestEqual(TEXT("No attack without a weapon"), FRules::RequestAttack(Unarmed.State, Unarmed.Fighter, false), ESpectreRequestResult::Refused);
	TestEqual(TEXT("But a dodge"), FRules::RequestDodge(Unarmed.State, Unarmed.Fighter), ESpectreRequestResult::Started);
	return true;
}

SPECTRE_TEST(FSpectreCombatParryTest, "Combat.Parry")
bool FSpectreCombatParryTest::RunTest(const FString&)
{
	const float Window = FRules::GetParryWindow(GetData().MakeFighter(PlayerId));

	// Exactly the window, at any moment inside it.
	for (float Held = 0.f; Held < Window * 2.f; Held += 0.013f)
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.Raise(Held);
		const EOutcome Expected = Held + 1.f / 120.f < Window ? EOutcome::Parried : EOutcome::Blocked;
		if (FMath::Abs(Held + 1.f / 120.f - Window) > 0.005f)
		{
			TestEqual(FString::Printf(TEXT("Guard raised %.0f ms before the strike"), Held * 1000.f), Foe.Strike(TEXT("Slash"), Me).Outcome, Expected);
		}
	}

	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.State.Focus = 0.f;
		Me.Raise(0.05f);
		TestTrue(TEXT("Shown as parrying"), FRules::GetTags(Me.State, Me.Fighter).HasTag(SpectreTags::State_Parrying));
		const FSpectreHitResult Result = Foe.Strike(TEXT("Slash"), Me);
		TestEqual(TEXT("No damage"), Me.State.Health, 100.f);
		TestEqual(TEXT("No guard lost"), Me.State.Guard, 100.f);
		TestTrue(TEXT("Focus gained"), Me.State.Focus >= GetData().Tuning.ParryFocus);
		TestEqual(TEXT("The attacker recoils"), Foe.State.Action, EAction::Recoiling);
		TestEqual(TEXT("And loses balance"), Foe.State.Posture, GetData().Tuning.ParryPosture);
		TestFalse(TEXT("But one parry does not finish it"), Result.bPostureBroken);
		FRules::RequestAttack(Me.State, Me.Fighter, false);
		TestEqual(TEXT("The answer is a riposte"), Me.State.MoveId, Me.Fighter.Moveset->Riposte);
		TestTrue(TEXT("It lands before the attacker recovers"), Me.Fighter.Moveset->Find(Me.State.MoveId)->Windup < Foe.Fighter.Moveset->Find(TEXT("Recoil"))->GetLength() * 0.5f);
		const FSpectreHitResult Riposte = Me.Strike(Me.State.MoveId, Foe);
		TestEqual(TEXT("It hits"), Riposte.Outcome, EOutcome::Hit);
		TestTrue(TEXT("And brings the common droid to its knees"), Foe.State.Action == EAction::Flinching || Foe.State.Action == EAction::Broken);
	}

	{
		// People tap the button. The parry must not end with the finger.
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.Raise(0.03f);
		Me.Lower();
		Me.Wait(Window - 0.06f);
		TestEqual(TEXT("A tap parries for the whole window"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
		FTestFighter Late(PlayerId);
		Late.Raise(0.03f);
		Late.Lower();
		Late.Wait(Window);
		TestEqual(TEXT("But not longer"), Foe.Strike(TEXT("Slash"), Late).Outcome, EOutcome::Hit);
	}

	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.Raise();
		Me.Lower();
		Me.Wait(Window + 0.1f);
		Me.Raise(0.03f);
		TestEqual(TEXT("Mashing the button only blocks"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Blocked);
		Me.Lower();
		Me.Wait(GetData().Tuning.ParryLockout + 0.05f);
		Me.Raise(0.03f);
		TestEqual(TEXT("After a pause it parries again"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
		Me.Lower();
		Me.Wait(0.05f);
		Me.Raise(0.03f);
		TestEqual(TEXT("A good parry may be followed by another"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
	}

	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		FTestFighter Second(BladeId);
		Me.Raise(0.05f);
		TestEqual(TEXT("First of two strikes"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
		Me.Wait(0.15f);
		TestEqual(TEXT("One reaction covers both"), Second.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
	}

	{
		FTestFighter Me(PlayerId);
		FTestFighter Droid(EliteId);
		Me.Raise(0.05f);
		TestEqual(TEXT("A guard-breaker can be parried"), Droid.Strike(TEXT("Slam"), Me).Outcome, EOutcome::Parried);
		FTestFighter Other(PlayerId);
		Other.Raise(0.05f);
		TestEqual(TEXT("A charge cannot"), Droid.Strike(TEXT("Charge"), Other).Outcome, EOutcome::Hit);
		FTestFighter Back(PlayerId);
		Back.Raise(0.05f);
		TestEqual(TEXT("Nor can a strike from behind"), Droid.Strike(TEXT("Sweep"), Back, 170.f).Outcome, EOutcome::Hit);
	}

	{
		// Pressed while an attack is still ending: the guard comes up as soon as it can, and counts.
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		FRules::RequestAttack(Me.State, Me.Fighter, false);
		const FSpectreMove* Light = FRules::GetMove(Me.State, Me.Fighter);
		Me.Wait(Light->SecondsAt(Light->CancelFrom) - 0.1f);
		FRules::SetGuard(Me.State, Me.Fighter, true);
		Me.Wait(0.13f);
		TestEqual(TEXT("A press just before the recovery ends still parries"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatFrameRateTest, "Combat.FrameRate")
bool FSpectreCombatFrameRateTest::RunTest(const FString&)
{
	// The same button presses give the same fight, however long the frames are.
	for (const float Frame : { 1.f / 24.f, 1.f / 30.f, 1.f / 60.f, 1.f / 144.f })
	{
		FTestFighter Me(PlayerId);
		FRules::RequestAttack(Me.State, Me.Fighter, true);
		Me.Wait(1.f / 2.4f, Frame);
		const FString Name = FString::Printf(TEXT("%.0f frames per second"), 1.f / Frame);
		TestNearlyEqual(Name + TEXT(": time"), Me.State.Time, 1.f / 2.4f, 0.002f);
		Me.Wait(3.f, Frame);
		TestEqual(Name + TEXT(": one strike begins"), Me.Count(ESpectreCombatEventType::StrikeBegan), 1);
		TestEqual(Name + TEXT(": and ends"), Me.Count(ESpectreCombatEventType::StrikeEnded), 1);

		FTestFighter Shooter(GunnerId);
		FRules::StartAttack(Shooter.State, Shooter.Fighter, TEXT("Burst"));
		Shooter.Wait(3.f, Frame);
		TestEqual(Name + TEXT(": three bolts"), Shooter.Count(ESpectreCombatEventType::ShotFired), 3);
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatGuardTest, "Combat.Guard")
bool FSpectreCombatGuardTest::RunTest(const FString&)
{
	const FSpectreCombatTuning& Tuning = GetData().Tuning;
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.Raise(0.5f);
		TestEqual(TEXT("Blocked"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Blocked);
		TestEqual(TEXT("Costs no health"), Me.State.Health, 100.f);
		TestEqual(TEXT("But guard"), Me.State.Guard, 100.f - 22.f);
		TestEqual(TEXT("The attacker is not stopped"), Foe.State.Action, EAction::Attacking);
		{
			// The weapon stays where the guard caught it instead of passing through.
			const FVector Caught = FRules::GetPose(Foe.State, Foe.Fighter).Grip;
			Foe.Wait(0.04f);
			TestTrue(TEXT("The weapon stops at the guard"), FRules::IsStriking(Foe.State, Foe.Fighter) && FRules::GetPose(Foe.State, Foe.Fighter).Grip.Equals(Caught, 0.5));
			FRules::StartAttack(Foe.State, Foe.Fighter, TEXT("Slash"));
		}
		TestEqual(TEXT("Nothing from the side"), Foe.Strike(TEXT("Slash"), Me, 100.f).Outcome, EOutcome::Hit);
	}
	{
		// Every guard breaks at the same point, and leaves its owner open for the same time.
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.Raise(0.5f);
		int32 Strikes = 0;
		while (Strikes < 20)
		{
			++Strikes;
			if (Foe.Strike(TEXT("Slash"), Me).Outcome == EOutcome::GuardBroken) { break; }
		}
		TestEqual(TEXT("The fifth slash breaks the guard"), Strikes, 5);
		TestEqual(TEXT("Guard broken"), Me.State.Action, EAction::GuardBroken);
		TestTrue(TEXT("Tagged"), FRules::GetTags(Me.State, Me.Fighter).HasTag(SpectreTags::State_GuardBroken));
		TestEqual(TEXT("Open"), Foe.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Hit);
		TestTrue(TEXT("For more damage"), Me.State.Health < 100.f - 14.f);
		const float Length = Me.Fighter.Moveset->Find(SpectreMoves::GuardBroken)->GetLength();
		Me.Wait(Length - 0.1f);
		TestEqual(TEXT("Still open"), Me.State.Action, EAction::GuardBroken);
		TestEqual(TEXT("No acting"), FRules::RequestDodge(Me.State, Me.Fighter), ESpectreRequestResult::Buffered);
		Me.Wait(0.15f);
		TestEqual(TEXT("The dodge comes as soon as possible"), Me.State.Action, EAction::Dodging);
		TestEqual(TEXT("With a fresh guard"), Me.State.Guard, 100.f);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Droid(EliteId);
		Me.Raise(0.5f);
		TestEqual(TEXT("A guard-breaker breaks even a full guard"), Droid.Strike(TEXT("Slam"), Me).Outcome, EOutcome::GuardBroken);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		FRules::SetGuard(Foe.State, Foe.Fighter, true);
		Foe.Wait(0.2f);
		TestEqual(TEXT("Enemies do not parry"), Me.Strike(TEXT("Light1"), Foe).Outcome, EOutcome::Blocked);
		TestEqual(TEXT("One heavy attack breaks what is left"), Me.Strike(TEXT("Heavy1"), Foe).Outcome, EOutcome::GuardBroken);
		TestTrue(TEXT("Which costs balance"), Foe.State.Posture >= Foe.Fighter.Attributes().MaxPosture * Tuning.GuardBreakPosture);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Me.Raise(0.5f);
		Foe.Strike(TEXT("Slash"), Me);
		Me.Wait(3.f);
		TestEqual(TEXT("A raised guard does not recover"), Me.State.Guard, 78.f);
		Me.Lower();
		Me.Wait(2.f);
		TestEqual(TEXT("A lowered one does"), Me.State.Guard, 100.f);
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatDodgeTest, "Combat.Dodge")
bool FSpectreCombatDodgeTest::RunTest(const FString&)
{
	const float Safe = GetData().Tuning.DodgeInvulnerability;
	for (const TCHAR* MoveId : { TEXT("Sweep"), TEXT("Slam"), TEXT("Charge") })
	{
		FTestFighter Me(PlayerId);
		FTestFighter Droid(EliteId);
		FRules::RequestDodge(Me.State, Me.Fighter);
		Me.Wait(Safe * 0.5f);
		TestEqual(FString(TEXT("Dodged: ")) + MoveId, Droid.Strike(MoveId, Me).Outcome, EOutcome::Avoided);
		TestEqual(TEXT("Unhurt"), Me.State.Health, 100.f);
		Me.Wait(Safe * 0.5f + 0.03f);
		TestEqual(TEXT("Not safe forever"), Droid.Strike(MoveId, Me).Outcome, EOutcome::Hit);
	}

	FTestFighter Me(PlayerId);
	FRules::RequestAttack(Me.State, Me.Fighter, true);
	Me.Wait(0.2f);
	TestEqual(TEXT("A heavy attack can be abandoned early"), FRules::RequestDodge(Me.State, Me.Fighter), ESpectreRequestResult::Started);
	Me.Wait(1.f);
	FRules::RequestAttack(Me.State, Me.Fighter, true);
	Me.Wait(0.4f);
	TestEqual(TEXT("But not once it comes down"), FRules::RequestDodge(Me.State, Me.Fighter), ESpectreRequestResult::Buffered);

	// Mashing the dodge must leave gaps, or nothing could ever hit.
	FTestFighter Masher(PlayerId);
	int32 Open = 0;
	for (int32 Tick = 0; Tick < 300; ++Tick)
	{
		FRules::RequestDodge(Masher.State, Masher.Fighter);
		Masher.Wait(1.f / 60.f);
		Open += FRules::IsInvulnerable(Masher.State, Masher.Fighter) ? 0 : 1;
	}
	TestTrue(TEXT("A chain of dodges is vulnerable at times"), Open > 45);
	return true;
}

SPECTRE_TEST(FSpectreCombatStaggerTest, "Combat.Stagger")
bool FSpectreCombatStaggerTest::RunTest(const FString&)
{
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		FRules::StartAttack(Foe.State, Foe.Fighter, TEXT("Slash"));
		Foe.Wait(0.3f);
		TestTrue(TEXT("A light attack stops a common droid"), Me.Strike(TEXT("Light1"), Foe).bInterrupted);
		TestEqual(TEXT("It flinches"), Foe.State.Action, EAction::Flinching);
		TestTrue(TEXT("Tagged"), FRules::GetTags(Foe.State, Foe.Fighter).HasTag(SpectreTags::State_Staggered));
		Foe.Wait(1.f);
		TestEqual(TEXT("And recovers"), Foe.State.Action, EAction::Ready);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Droid(EliteId);
		TestFalse(TEXT("The elite droid shrugs off a light attack"), Me.Strike(TEXT("Light1"), Droid).bInterrupted);
		TestTrue(TEXT("But not a heavy one"), Me.Strike(TEXT("Heavy1"), Droid).bInterrupted);
		Droid.Wait(2.f);
		FRules::StartAttack(Droid.State, Droid.Fighter, TEXT("Slam"));
		Droid.Wait(0.3f);
		TestFalse(TEXT("Unless it is already swinging"), Me.Strike(TEXT("Heavy1"), Droid).bInterrupted);
		TestEqual(TEXT("It keeps coming"), Droid.State.Action, EAction::Attacking);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		TestTrue(TEXT("More damage from behind"), Me.Strike(TEXT("Light1"), Foe, 170.f).Damage > 20.f);
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatFinisherTest, "Combat.Finisher")
bool FSpectreCombatFinisherTest::RunTest(const FString&)
{
	const FSpectreCombatTuning& Tuning = GetData().Tuning;
	auto Break = [](FTestFighter& Me, FTestFighter& Foe)
	{
		for (int32 Parries = 0; Parries < 20; ++Parries)
		{
			Me.State = FRules::MakeState(Me.Fighter);
			Me.Raise(0.05f);
			if (Foe.Strike(Foe.Fighter.Moveset->Light, Me).bPostureBroken) { return Parries + 1; }
			Me.Lower();
		}
		return 0;
	};

	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		TestFalse(TEXT("Not on an opponent who stands"), FRules::CanFinish(Me.State, Me.Fighter, Foe.State, Foe.Fighter, 150.f));
		TestEqual(TEXT("Two parries expose a pirate droid"), Break(Me, Foe), 2);
		TestTrue(TEXT("Tagged"), FRules::GetTags(Foe.State, Foe.Fighter).HasTag(SpectreTags::State_Exposed));
		TestFalse(TEXT("Not from afar"), FRules::CanFinish(Me.State, Me.Fighter, Foe.State, Foe.Fighter, 600.f));
		TestTrue(TEXT("Up close"), FRules::CanFinish(Me.State, Me.Fighter, Foe.State, Foe.Fighter, 150.f));

		Me.State.Health = 50.f;
		TestTrue(TEXT("Starts"), FRules::StartFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter));
		FTestFighter Friend(BladeId);
		TestEqual(TEXT("Nobody interrupts it"), Friend.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Avoided);
		Me.Wait(2.f);
		TestEqual(TEXT("It lands once"), Me.Count(ESpectreCombatEventType::FinisherStruck), 1);
		TestTrue(TEXT("It kills"), FRules::ResolveFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter));
		TestEqual(TEXT("And heals"), Me.State.Health, 50.f + Tuning.FinisherHealth);
		TestFalse(TEXT("Dead"), Foe.State.IsAlive());
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Droid(EliteId);
		TestEqual(TEXT("The elite droid takes five parries"), Break(Me, Droid), 5);
		FRules::StartFinisher(Me.State, Me.Fighter, Droid.State, Droid.Fighter);
		TestEqual(TEXT("With a longer finisher"), Me.State.MoveId, Me.Fighter.Moveset->EliteFinisher);
		TestFalse(TEXT("It survives the first"), FRules::ResolveFinisher(Me.State, Me.Fighter, Droid.State, Droid.Fighter));
		TestEqual(TEXT("At half health"), Droid.State.Health, 140.f);
		Droid.Wait(3.f);
		TestEqual(TEXT("Gets up"), Droid.State.Action, EAction::Ready);
		Break(Me, Droid);
		FRules::StartFinisher(Me.State, Me.Fighter, Droid.State, Droid.Fighter);
		TestEqual(TEXT("The second is the last"), Me.State.MoveId, Me.Fighter.Moveset->Finisher);
		TestTrue(TEXT("And kills"), FRules::ResolveFinisher(Me.State, Me.Fighter, Droid.State, Droid.Fighter));
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		Break(Me, Foe);
		Foe.Wait(Tuning.BrokenSeconds + 0.05f);
		TestEqual(TEXT("The chance passes"), Foe.State.Action, EAction::Ready);
		TestNearlyEqual(TEXT("With part of its balance back"), Foe.State.Posture, Foe.Fighter.Attributes().MaxPosture * Tuning.PostureAfterRecovery, 0.5f);
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatForceTest, "Combat.Force")
bool FSpectreCombatForceTest::RunTest(const FString&)
{
	const FSpectreAbilityData& Push = GetData().Abilities[TEXT("ForcePush")];
	const FSpectreAbilityData& Pull = GetData().Abilities[TEXT("ForcePull")];
	{
		FTestFighter Me(PlayerId);
		TestEqual(TEXT("Starts"), FRules::RequestAbility(Me.State, Me.Fighter, Push.AbilityId), ESpectreRequestResult::Started);
		TestEqual(TEXT("Not paid yet"), Me.State.Focus, 100.f);
		Me.Wait(0.5f);
		TestEqual(TEXT("Released once"), Me.Count(ESpectreCombatEventType::ForceReleased), 1);
		TestTrue(TEXT("Paid"), Me.State.Focus < 75.f);
		TestEqual(TEXT("On cooldown"), FRules::RequestAbility(Me.State, Me.Fighter, Push.AbilityId), ESpectreRequestResult::OnCooldown);
		TestEqual(TEXT("The other one is not"), FRules::RequestAbility(Me.State, Me.Fighter, Pull.AbilityId), ESpectreRequestResult::Started);
		Me.State.Focus = 5.f;
		TestEqual(TEXT("Not without focus"), FRules::RequestAbility(Me.State, Me.Fighter, Pull.AbilityId), ESpectreRequestResult::NotEnoughFocus);
		TestEqual(TEXT("Unknown powers"), FRules::RequestAbility(Me.State, Me.Fighter, TEXT("ForceNonsense")), ESpectreRequestResult::Refused);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		const FSpectreForceResult Result = FRules::ResolveAbility(Me.Fighter, Foe.State, Foe.Fighter, Push);
		TestEqual(TEXT("A droid flies"), Foe.State.Action, EAction::Airborne);
		TestEqual(TEXT("The full distance"), Result.Throw, 1.f);
		Foe.Wait(5.f);
		TestEqual(TEXT("Until it lands"), Foe.State.Action, EAction::Airborne);
		const float Before = Foe.State.Health;
		TestTrue(TEXT("Hitting a wall hurts"), FRules::ResolveImpact(Foe.State, Foe.Fighter, 1200.f) > 0.f && Foe.State.Health < Before);
		TestEqual(TEXT("Leaning against one does not"), FRules::ResolveImpact(Foe.State, Foe.Fighter, 200.f), 0.f);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(GunnerId);
		FRules::ResolveAbility(Me.Fighter, Foe.State, Foe.Fighter, Push);
		FRules::Land(Foe.State, Foe.Fighter);
		TestTrue(TEXT("Pushed droids lie down, or kneel if that was too much"), Foe.State.Action == EAction::Down || Foe.State.Action == EAction::Broken);
		FTestFighter Other(GunnerId);
		FRules::ResolveAbility(Me.Fighter, Other.State, Other.Fighter, Pull);
		FRules::Land(Other.State, Other.Fighter);
		TestEqual(TEXT("Pulled ones stumble"), Other.State.Action, EAction::Recoiling);
	}
	{
		FTestFighter Me(PlayerId);
		FTestFighter Droid(EliteId);
		const FSpectreForceResult Result = FRules::ResolveAbility(Me.Fighter, Droid.State, Droid.Fighter, Push);
		TestTrue(TEXT("The elite droid only slides"), Result.Throw < 0.3f && Droid.State.Action != EAction::Airborne);
		TestEqual(TEXT("But is interrupted"), Droid.State.Action, EAction::Flinching);
		FTestFighter Guarding(EliteId);
		FRules::SetGuard(Guarding.State, Guarding.Fighter, true);
		Guarding.Wait(0.2f);
		FRules::ResolveAbility(Me.Fighter, Guarding.State, Guarding.Fighter, Pull);
		TestEqual(TEXT("A pull tears at its guard"), Guarding.State.Guard, 110.f - Pull.GuardDamage);
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatDifficultyTest, "Combat.Difficulty")
bool FSpectreCombatDifficultyTest::RunTest(const FString&)
{
	FTestFighter Easy(PlayerId, ESpectreDifficulty::Story);
	FTestFighter Normal(PlayerId);
	FTestFighter Hard(PlayerId, ESpectreDifficulty::Hard);
	TestTrue(TEXT("Parry windows shrink"), FRules::GetParryWindow(Easy.Fighter) > FRules::GetParryWindow(Normal.Fighter) && FRules::GetParryWindow(Normal.Fighter) > FRules::GetParryWindow(Hard.Fighter));
	TestTrue(TEXT("A parry stays humanly possible"), FRules::GetParryWindow(Hard.Fighter) >= 0.12f);
	FTestFighter Foe(BladeId);
	const float EasyDamage = Foe.Strike(TEXT("Slash"), Easy).Damage;
	const float NormalDamage = Foe.Strike(TEXT("Slash"), Normal).Damage;
	const float HardDamage = Foe.Strike(TEXT("Slash"), Hard).Damage;
	TestTrue(TEXT("Damage grows"), EasyDamage < NormalDamage && NormalDamage < HardDamage);

	FTestFighter EasyFoe(BladeId, ESpectreDifficulty::Story);
	FTestFighter HardFoe(BladeId, ESpectreDifficulty::Hard);
	TestEqual(TEXT("Enemies are not affected: strategy changes, not their armour"), Normal.Strike(TEXT("Light1"), EasyFoe).Damage, Normal.Strike(TEXT("Light1"), HardFoe).Damage);
	return true;
}

SPECTRE_TEST(FSpectreCombatAnimationTest, "Combat.Animation")
bool FSpectreCombatAnimationTest::RunTest(const FString&)
{
	// What the player sees is the same function the rules use. These tests keep it smooth and honest.
	for (const auto& Entry : GetData().Combatants)
	{
		FTestFighter One(Entry.Key);
		for (const FSpectreMove& Move : One.Fighter.Moveset->Moves)
		{
			if (!Move.IsAttack())
			{
				continue;
			}
			One.State = FRules::MakeState(One.Fighter);
			One.Wait(1.f);
			FRules::StartAttack(One.State, One.Fighter, Move.MoveId);
			FVector Hand = FRules::GetPose(One.State, One.Fighter).Grip;
			float Fastest = 0.f;
			for (float Time = 0.f; Time < Move.GetLength() + 0.4f; Time += 1.f / 60.f)
			{
				One.Wait(1.f / 60.f);
				const FVector Now = FRules::GetPose(One.State, One.Fighter).Grip;
				Fastest = FMath::Max(Fastest, static_cast<float>(FVector::Dist(Hand, Now)));
				Hand = Now;
			}
			TestTrue(FString::Printf(TEXT("%s, %s: the hand never jumps (%.0f cm in a frame)"), *Entry.Key.ToString(), *Move.MoveId.ToString(), Fastest), Fastest < 32.f);
			TestTrue(TEXT("Ends in the resting pose"), Hand.Equals(One.Fighter.Moveset->Ready.Grip, 1.f));
		}
	}

	// On the frame a parry counts, the two weapons touch, wherever the strike arrives.
	for (const FVector& Contact : { FVector(50.f, 10.f, 30.f), FVector(55.f, -20.f, 0.f), FVector(45.f, 25.f, 10.f), FVector(48.f, 0.f, 70.f) })
	{
		FTestFighter Me(PlayerId);
		FTestFighter Foe(BladeId);
		FRules::StartAttack(Foe.State, Foe.Fighter, TEXT("Slash"));
		Me.Raise(0.05f);
		FSpectreHitContext Context;
		Context.Contact = Contact;
		FRules::ResolveStrike(&Foe.State, &Foe.Fighter, Me.State, Me.Fighter, FRules::MakeStrike(Foe.Fighter, *FRules::GetMove(Foe.State, Foe.Fighter)), Context);
		const FSpectrePose Pose = FRules::GetPose(Me.State, Me.Fighter);
		const FVector Tip = Pose.Grip + Pose.GetBladeDirection() * Me.Fighter.Moveset->BladeLength;
		const double Gap = FMath::PointDistToSegment(Contact, Pose.Grip, Tip);
		TestTrue(FString::Printf(TEXT("The blade meets a strike at %s (%.1f cm away)"), *Contact.ToCompactString(), Gap), Gap < 6.0);
	}
	return true;
}

/** Three ways to fight, against every enemy: each must win with rules alone, before AI and level come into play. */
SPECTRE_TEST(FSpectreCombatTacticsTest, "Combat.Tactics")
bool FSpectreCombatTacticsTest::RunTest(const FString&)
{
	for (const TCHAR* Id : { BladeId, GunnerId, EliteId })
	{
		// Wait, parry, answer.
		{
			FTestFighter Me(PlayerId);
			FTestFighter Foe(Id);
			float Seconds = 0.f;
			for (int32 Round = 0; Round < 40 && Foe.State.IsAlive(); ++Round)
			{
				Me.Raise(0.05f);
				const FName Attack = Foe.Fighter.Moveset->Find(TEXT("Shove")) ? FName(TEXT("Shove")) : FName(TEXT("Slash"));
				Foe.Strike(Attack, Me);
				Me.Lower();
				if (FRules::StartFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter)) { FRules::ResolveFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter); }
				else { Me.Strike(Me.Fighter.Moveset->Riposte, Foe); }
				Me.State.Action = EAction::Ready;
				Me.Wait(2.f);
				Foe.Wait(2.f);
				Seconds += 2.f;
			}
			TestFalse(FString::Printf(TEXT("%s falls to parries (%.0f s)"), Id, Seconds), Foe.State.IsAlive());
			TestEqual(TEXT("Without a scratch"), Me.State.Health, 100.f);
		}
		// Heavy attacks into a guard.
		{
			FTestFighter Me(PlayerId);
			FTestFighter Foe(Id);
			int32 Hits = 0;
			for (; Hits < 60 && Foe.State.IsAlive(); ++Hits)
			{
				FRules::SetGuard(Foe.State, Foe.Fighter, true);
				Foe.Wait(1.f);
				Me.Strike(Hits % 2 ? TEXT("Heavy2") : TEXT("Heavy1"), Foe);
				if (FRules::StartFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter)) { FRules::ResolveFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter); }
				Me.State.Action = EAction::Ready;
			}
			TestTrue(FString::Printf(TEXT("%s falls to heavy attacks (%d)"), Id, Hits), !Foe.State.IsAlive() && Hits <= 14);
		}
		// The Force, and a strike while they lie there.
		{
			FTestFighter Me(PlayerId);
			FTestFighter Foe(Id);
			int32 Pushes = 0;
			for (; Pushes < 30 && Foe.State.IsAlive(); ++Pushes)
			{
				FRules::ResolveAbility(Me.Fighter, Foe.State, Foe.Fighter, GetData().Abilities[TEXT("ForcePush")]);
				FRules::Land(Foe.State, Foe.Fighter);
				if (FRules::StartFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter)) { FRules::ResolveFinisher(Me.State, Me.Fighter, Foe.State, Foe.Fighter); }
				else { Me.Strike(TEXT("SprintThrust"), Foe); }
				Me.State.Action = EAction::Ready;
				Foe.Wait(2.f);
			}
			TestTrue(FString::Printf(TEXT("%s falls to the Force (%d)"), Id, Pushes), !Foe.State.IsAlive() && Pushes <= 10);
		}
	}
	return true;
}

SPECTRE_TEST(FSpectreCombatAllyTest, "Combat.Allies")
bool FSpectreCombatAllyTest::RunTest(const FString&)
{
	FTestFighter Talia(TEXT("Talia"));
	FTestFighter Droid(BladeId);
	for (int32 Blow = 0; Blow < 60; ++Blow)
	{
		Talia.State.Action = EAction::Ready;
		Droid.Strike(TEXT("Slash"), Talia);
	}
	TestTrue(TEXT("Hits wear an ally down"), Talia.State.Health < 20.f);
	TestTrue(TEXT("but only the story ends them"), Talia.State.IsAlive());
	for (int32 Blow = 0; Blow < 60 && Droid.State.Health > 1.f; ++Blow)
	{
		Droid.State.Action = EAction::Ready;
		Droid.State.Posture = 0.f;
		Talia.Strike(TEXT("Heavy1"), Droid);
	}
	TestTrue(TEXT("An ally leaves the last blow to the player"), Droid.State.IsAlive() && Droid.State.Action == EAction::Broken);
	FTestFighter Padawan(PlayerId);
	Padawan.State.bArmed = true;
	TestTrue(TEXT("who can finish it"), FRules::CanFinish(Padawan.State, Padawan.Fighter, Droid.State, Droid.Fighter, 150.f));
	Droid.State.Action = EAction::Ready;
	TestTrue(TEXT("Everybody else falls"), [&]
	{
		FTestFighter Me(PlayerId);
		for (int32 Blow = 0; Blow < 60 && Me.State.IsAlive(); ++Blow)
		{
			Me.State.Action = EAction::Ready;
			Droid.Strike(TEXT("Slash"), Me);
		}
		return !Me.State.IsAlive();
	}());
	return true;
}

SPECTRE_TEST(FSpectreCombatUnarmedTest, "Combat.Unarmed")
bool FSpectreCombatUnarmedTest::RunTest(const FString&)
{
	const TCHAR* const Unarmed = TEXT("PlayerUnarmed");
	FTestFighter Me(Unarmed);
	Me.State.bArmed = true;
	FTestFighter Guard(TEXT("CellGuard"));
	TestTrue(TEXT("Still the player, with the difficulty that goes with it"), Me.Fighter.bPlayer);
	TestFalse(TEXT("Bare hands do not send bolts back"), Me.Fighter.Moveset->bDeflectsBolts);
	TestEqual(TEXT("The Force is all there"), Me.Fighter.Abilities.Num(), 2);

	Me.Raise();
	TestEqual(TEXT("A baton can be turned aside"), Guard.Strike(TEXT("Slash"), Me).Outcome, EOutcome::Parried);
	TestEqual(TEXT("Even one that breaks a guard"), [&] { FTestFighter Other(Unarmed); Other.State.bArmed = true; Other.Raise(); return Guard.Strike(TEXT("Thrust"), Other).Outcome; }(), EOutcome::Parried);

	// No blade, no quick kill: a guard takes several blows, and fewer from a lightsaber.
	auto CountBlows = [](const TCHAR* Who, FName Move)
	{
		FTestFighter Hero(Who);
		FTestFighter Victim(TEXT("CellGuard"));
		int32 Blows = 0;
		for (; Blows < 40 && Victim.State.IsAlive(); ++Blows)
		{
			Victim.State.Action = EAction::Ready;
			Victim.State.Posture = 0.f;
			Hero.Strike(Move, Victim);
		}
		return Blows;
	};
	const int32 WithHands = CountBlows(Unarmed, TEXT("Straight"));
	const int32 WithSaber = CountBlows(PlayerId, TEXT("Light1"));
	TestTrue(FString::Printf(TEXT("%d punches against %d cuts"), WithHands, WithSaber), WithSaber < WithHands && WithHands <= 8);
	return true;
}

#endif

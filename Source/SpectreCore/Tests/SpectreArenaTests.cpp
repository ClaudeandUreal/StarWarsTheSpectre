// Star Wars: The Spectre - fights in the arena, by pressing keys. The enemies fight back with the AI the game uses.

#include "Tests/SpectreAutopilot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AI/SpectreEncounter.h"
#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Player/SpectreFigureComponent.h"
#include "Player/SpectreTargetingComponent.h"

using FRules = FSpectreCombatRules;
using EAction = ESpectreCombatAction;
using EOutcome = ESpectreHitOutcome;

namespace
{
	const TCHAR* const ArenaMap = TEXT("/Game/Levels/Testing/L_CombatArena");

	/** What happened in a fight, collected from the same events the effects and sounds use. */
	struct FTally
	{
		int32 Parries = 0;
		int32 Deflections = 0;
		int32 Blocks = 0;
		int32 Dodges = 0;
		int32 GuardBreaks = 0;
		int32 Finishers = 0;
		int32 HitsDealt = 0;
		int32 HitsTaken = 0;
		int32 ForceUses = 0;
		int32 ThrowImpacts = 0;
		int32 Kills = 0;
		int32 Attacks = 0;
		/** Most enemies in the middle of a melee attack at the same time. */
		int32 AttackersAtOnce = 0;
		float DamageTaken = 0.f;
	};

	/** Watches and acts for the player. Everything it does goes through keys and the camera. */
	class FFighterBot
	{
	public:
		explicit FFighterBot(FSpectreAutopilot& InPilot) : Pilot(InPilot) {}

		void Begin()
		{
			Tally = FTally();
			USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(&Pilot.World());
			ImpactHandle = Fights->OnImpact.AddLambda([this](const FSpectreImpact& Impact) { Count(Impact); });
			ForceHandle = Fights->OnForce.AddLambda([this](USpectreCombatComponent&, const FSpectreAbilityData& Ability, const FVector&)
			{
				++Tally.ForceUses;
				ForceName = Ability.AbilityId.ToString();
				ForceAgo = 0.f;
			});
			DeathHandle = Fights->OnDeath.AddLambda([this](USpectreCombatComponent& Who)
			{
				Tally.Kills += Who.Team == ESpectreTeam::Enemies ? 1 : 0;
				DeathAgo = 0.f;
			});
			EventHandle = Fights->OnEvent.AddLambda([this](USpectreCombatComponent& Who, const FSpectreCombatEvent& Event)
			{
				if (Event.Type == ESpectreCombatEventType::StrikeBegan && Who.Team == ESpectreTeam::Enemies) { ++Tally.Attacks; }
				if (Event.Type == ESpectreCombatEventType::StrikeEnded && Who.Team == ESpectreTeam::Heroes) { Snap(TEXT("Swing")); }
			});
		}

		/** Pictures of what takes a moment to unfold. */
		void Watch(float DeltaTime)
		{
			auto Passed = [DeltaTime](float& Ago, float Moment)
			{
				const float Before = Ago;
				Ago += DeltaTime;
				return Before < Moment && Ago >= Moment;
			};
			int32 Attackers = 0;
			for (const USpectreCombatComponent* Other : USpectreCombatSubsystem::Get(&Pilot.World())->GetFighters())
			{
				const FSpectreMove* Move = Other->Team == ESpectreTeam::Enemies && Other->IsActing(EAction::Attacking) ? FRules::GetMove(Other->GetState(), Other->GetFighter()) : nullptr;
				Attackers += Move && Move->Shots == 0 && FRules::GetPhase(Other->GetState(), Other->GetFighter()) < 2.f ? 1 : 0;
			}
			Tally.AttackersAtOnce = FMath::Max(Tally.AttackersAtOnce, Attackers);
			if (Passed(ForceAgo, 0.12f)) { Snap(ForceName); }
			if (Passed(DeathAgo, 0.35f)) { Snap(TEXT("Death")); }
			float Seconds = 0.f;
			if (const USpectreCombatComponent* Striker = NextStriker(Seconds); Striker && Seconds < 0.3f) { Snap(TEXT("Warning_") + Striker->GetState().MoveId.ToString()); }
			if (NextBolt() < 0.25f) { Snap(TEXT("Bolts")); }
		}

		void End()
		{
			Pilot.ReleaseAll();
			if (USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(&Pilot.World()))
			{
				Fights->OnImpact.Remove(ImpactHandle);
				Fights->OnForce.Remove(ForceHandle);
				Fights->OnDeath.Remove(DeathHandle);
				Fights->OnEvent.Remove(EventHandle);
			}
		}

		USpectreCombatComponent& Me() const { return *Pilot.Player().GetCombat(); }
		bool Doing(EAction Action) const { return Me().GetState().Action == Action; }
		bool Free() const { return Doing(EAction::Ready) || Doing(EAction::Blocking) || Doing(EAction::Parrying); }

		USpectreCombatComponent* Nearest() const
		{
			USpectreCombatComponent* Best = nullptr;
			for (USpectreCombatComponent* Other : USpectreCombatSubsystem::Get(&Pilot.World())->GetFighters())
			{
				if (Other->IsAlive() && Me().IsHostileTo(*Other) && (!Best || Distance(*Other) < Distance(*Best))) { Best = Other; }
			}
			return Best;
		}

		float Distance(const USpectreCombatComponent& Other) const { return FVector::Dist2D(Other.GetOwner()->GetActorLocation(), Pilot.Player().GetActorLocation()); }

		/** Whose blow arrives next, and when. */
		USpectreCombatComponent* NextStriker(float& OutSeconds) const
		{
			USpectreCombatComponent* Next = nullptr;
			OutSeconds = MAX_flt;
			for (USpectreCombatComponent* Other : USpectreCombatSubsystem::Get(&Pilot.World())->GetFighters())
			{
				const FSpectreMove* Move = Other->IsReady() ? FRules::GetMove(Other->GetState(), Other->GetFighter()) : nullptr;
				const float Seconds = Other->IsReady() ? FRules::GetTimeToStrike(Other->GetState(), Other->GetFighter()) : MAX_flt;
				if (Move && Move->Shots == 0 && Other->Team == ESpectreTeam::Enemies && Seconds < OutSeconds && Distance(*Other) < Other->GetFighter().GetReach() + Move->Lunge + 150.f)
				{
					Next = Other;
					OutSeconds = Seconds;
				}
			}
			return Next;
		}

		/** Seconds until a hostile bolt reaches the player. */
		float NextBolt() const
		{
			float Soonest = MAX_flt;
			const FVector Here = Me().GetChestLocation();
			for (const FSpectreBolt& Bolt : USpectreCombatSubsystem::Get(&Pilot.World())->GetBolts())
			{
				const FVector Offset = Here - Bolt.Position;
				const bool bComing = !Bolt.bSpent && Bolt.Shooter.IsValid() && Bolt.Shooter->Team == ESpectreTeam::Enemies && FVector::DotProduct(Offset.GetSafeNormal(), Bolt.Velocity.GetSafeNormal()) > 0.97;
				if (bComing) { Soonest = FMath::Min(Soonest, static_cast<float>(Offset.Size() / Bolt.Velocity.Size())); }
			}
			return Soonest;
		}

		void LookAt(const USpectreCombatComponent& Other) const
		{
			const FVector Offset = Other.GetOwner()->GetActorLocation() - Pilot.Player().GetActorLocation();
			Pilot.Controller().SetControlRotation(FRotator(-8.0, Offset.Rotation().Yaw, 0.0));
		}

		/** Around obstacles the way a person would: sideways along them. */
		void Approach(const USpectreCombatComponent& Other, float Until, float DeltaTime)
		{
			const bool bFar = Distance(Other) > Until;
			const bool bMoving = Pilot.Player().GetVelocity().Size2D() > 60.0;
			Blocked = bFar && Free() && !bMoving ? Blocked + DeltaTime : FMath::Max(Blocked - DeltaTime * 0.5f, 0.f);
			if (Blocked > 0.4f)
			{
				Detour = 0.9f;
				Blocked = 0.f;
				bDetourLeft = !bDetourLeft;
			}
			Detour = FMath::Max(Detour - DeltaTime, 0.f);
			Pilot.SetHeld(EKeys::W, bFar);
			Pilot.SetHeld(EKeys::A, bFar && Detour > 0.f && bDetourLeft);
			Pilot.SetHeld(EKeys::D, bFar && Detour > 0.f && !bDetourLeft);
			// Up onto the gallery.
			if (bFar && Detour > 0.f && Other.GetOwner()->GetActorLocation().Z > Pilot.Player().GetActorLocation().Z + 60.0) { Pilot.Click(EKeys::SpaceBar, 0.2f); }
		}

		void Stand()
		{
			for (const FKey& Key : { EKeys::W, EKeys::A, EKeys::S, EKeys::D }) { Pilot.SetHeld(Key, false); }
		}

		FSpectreAutopilot& Pilot;
		FTally Tally;
		float Pause = 0.f;

	private:
		/** A picture of the first few times something happens. */
		void Snap(const FString& What)
		{
			int32& Taken = Snaps.FindOrAdd(What);
			if (Taken < 3) { FSpectreAutopilot::Snap(FString::Printf(TEXT("%s_%d"), *What, ++Taken)); }
		}

		void Count(const FSpectreImpact& Impact)
		{
			const EOutcome Outcome = Impact.Result.Outcome;
			if (Impact.Defender)
			{
				Snap(FString(Impact.Defender == &Me() ? TEXT("Player_") : TEXT("Enemy_")) + (Impact.bFinisher ? TEXT("Finisher") : Impact.bRanged ? TEXT("Bolt") : TEXT("Blade"))
					+ (Outcome == EOutcome::Parried ? TEXT("_Parried") : Outcome == EOutcome::Blocked ? TEXT("_Blocked") : Outcome == EOutcome::GuardBroken ? TEXT("_GuardBroken") : TEXT("_Hit")));
			}
			if (Impact.Defender == &Me())
			{
				Tally.Parries += Outcome == EOutcome::Parried && !Impact.bRanged ? 1 : 0;
				Tally.Deflections += Outcome == EOutcome::Parried && Impact.bRanged ? 1 : 0;
				Tally.Blocks += Outcome == EOutcome::Blocked ? 1 : 0;
				Tally.Dodges += Outcome == EOutcome::Avoided ? 1 : 0;
				Tally.HitsTaken += Outcome == EOutcome::Hit || Outcome == EOutcome::GuardBroken || Outcome == EOutcome::Killed ? 1 : 0;
				Tally.DamageTaken += Impact.Result.Damage;
			}
			else if (Impact.Defender)
			{
				Tally.HitsDealt += Outcome == EOutcome::Hit || Outcome == EOutcome::Killed ? 1 : 0;
				Tally.GuardBreaks += Outcome == EOutcome::GuardBroken ? 1 : 0;
				Tally.Finishers += Impact.bFinisher ? 1 : 0;
				Tally.ThrowImpacts += !Impact.Attacker ? 1 : 0;
			}
		}

		TMap<FString, int32> Snaps;
		FString ForceName;
		float ForceAgo = 1.f;
		float DeathAgo = 1.f;
		FDelegateHandle ImpactHandle;
		FDelegateHandle ForceHandle;
		FDelegateHandle DeathHandle;
		FDelegateHandle EventHandle;
		float Blocked = 0.f;
		float Detour = 0.f;
		bool bDetourLeft = false;
	};

	using FStyle = TFunction<void(FFighterBot&, float /*DeltaTime*/)>;

	/** Waits for the opponent's mistake: parries everything that can be parried, ripostes, finishes. */
	void Duelist(FFighterBot& Bot, float DeltaTime)
	{
		USpectreCombatComponent* Foe = Bot.Nearest();
		if (!Foe)
		{
			Bot.Stand();
			return;
		}
		Bot.LookAt(*Foe);
		float Seconds = 0.f;
		const USpectreCombatComponent* Striker = Bot.NextStriker(Seconds);
		const FSpectreMove* Move = Striker ? FRules::GetMove(Striker->GetState(), Striker->GetFighter()) : nullptr;
		if (Move && Move->Kind == ESpectreStrikeKind::Unblockable)
		{
			Bot.Stand();
			if (Seconds < 0.12f)
			{
				Bot.Pilot.SetHeld(EKeys::D, true);
				Bot.Pilot.Click(EKeys::C);
			}
			return;
		}
		if (Seconds < 0.05f || Bot.NextBolt() < 0.09f) { Bot.Pilot.Click(EKeys::RightMouseButton, 0.12f); }
		if (Bot.Me().FindFinisherTarget() || Bot.Me().GetState().RiposteTime > 0.f || Foe->IsActing(EAction::Broken) || Foe->IsActing(EAction::Recoiling))
		{
			Bot.Approach(*Foe, 170.f, DeltaTime);
			if (Bot.Distance(*Foe) < 260.f) { Bot.Pilot.Click(EKeys::LeftMouseButton); }
			return;
		}
		// Guns do not come closer on their own.
		const bool bGunner = Foe->GetFighter().Data->Attributes.RangedDamage > 0.f;
		Bot.Approach(*Foe, bGunner ? 170.f : 240.f, DeltaTime);
		if (bGunner && Bot.Distance(*Foe) < 230.f) { Bot.Pilot.Click(EKeys::LeftMouseButton); }
	}

	/** Never stops: light combos, heavy blows against a raised guard, a dodge when a blow is due. */
	void Aggressor(FFighterBot& Bot, float DeltaTime)
	{
		USpectreCombatComponent* Foe = Bot.Nearest();
		if (!Foe)
		{
			Bot.Stand();
			return;
		}
		Bot.LookAt(*Foe);
		float Seconds = 0.f;
		if ((Bot.NextStriker(Seconds) && Seconds < 0.14f) || Bot.NextBolt() < 0.12f)
		{
			Bot.Stand();
			Bot.Pilot.SetHeld(EKeys::A, true);
			Bot.Pilot.Click(EKeys::C);
			return;
		}
		Bot.Approach(*Foe, 170.f, DeltaTime);
		Bot.Pilot.SetHeld(EKeys::LeftShift, Bot.Distance(*Foe) > 500.f);
		if (Bot.Distance(*Foe) < 250.f)
		{
			// An opponent winding up is left alone until the blow has been dodged.
			if (Seconds < 0.45f) { return; }
			const bool bGuarded = Foe->IsActing(EAction::Blocking);
			Bot.Pilot.Click(bGuarded ? EKeys::F : EKeys::LeftMouseButton);
		}
	}

	/** Lets the Force do the work: throws opponents about, strikes them on the ground, sends bolts back with a push. */
	void ForceUser(FFighterBot& Bot, float DeltaTime)
	{
		USpectreCombatComponent* Foe = Bot.Nearest();
		if (!Foe)
		{
			Bot.Stand();
			return;
		}
		Bot.LookAt(*Foe);
		const FSpectreCombatState& State = Bot.Me().GetState();
		auto CanUse = [&](const TCHAR* Id)
		{
			const FSpectreAbilityData* Ability = Bot.Me().GetFighter().FindAbility(Id);
			return Ability && State.Focus >= Ability->FocusCost && State.Cooldowns.FindRef(Id) <= 0.f;
		};
		const float Distance = Bot.Distance(*Foe);
		float Seconds = 0.f;
		const bool bStruckAt = Bot.NextStriker(Seconds) != nullptr && Seconds < 0.3f;
		// Too heavy to be thrown out of an attack.
		const bool bElite = Foe->GetFighter().Data->bElite;
		const bool bDown = Foe->IsActing(EAction::Down) || Foe->IsActing(EAction::Broken) || Foe->IsActing(EAction::Flinching) || Foe->IsActing(EAction::GuardBroken);
		const float Bolt = Bot.NextBolt();
		if (bStruckAt || Bolt < 0.35f)
		{
			if (!bElite && CanUse(TEXT("ForcePush")) && Seconds > 0.18f) { Bot.Pilot.Click(EKeys::Q); }
			else if (FMath::Min(Seconds, Bolt) < 0.14f)
			{
				Bot.Pilot.SetHeld(EKeys::S, true);
				Bot.Pilot.Click(EKeys::C);
			}
			return;
		}
		Bot.Pilot.SetHeld(EKeys::S, false);
		if (bDown || State.Focus < 25.f || Distance < 200.f)
		{
			Bot.Approach(*Foe, 170.f, DeltaTime);
			if (Distance < 250.f && Seconds > 0.45f) { Bot.Pilot.Click(Foe->IsActing(EAction::Blocking) ? EKeys::F : EKeys::LeftMouseButton); }
			return;
		}
		if (Seconds < 0.8f)
		{
			Bot.Stand();
			return;
		}
		if (Distance > 450.f && Distance < 1100.f && CanUse(TEXT("ForcePull"))) { Bot.Pilot.Click(EKeys::R); }
		else if (Distance < 500.f && CanUse(TEXT("ForcePush"))) { Bot.Pilot.Click(EKeys::Q); }
		Bot.Approach(*Foe, 300.f, DeltaTime);
	}

	ASpectreEncounter* FindEncounter(FSpectreAutopilot& Pilot, FName StartEvent)
	{
		for (TActorIterator<ASpectreEncounter> It(&Pilot.World()); It; ++It)
		{
			if (It->StartEvent == StartEvent) { return *It; }
		}
		return nullptr;
	}

	void OpenArena(FSpectreAutopilot& Pilot)
	{
		// Tests that follow each other share the open level.
		Pilot.Wait(1.f);
		Pilot.Add(TEXT("begin on the feet"), [&Pilot](float) { return !Pilot.Controller().IsDefeated(); });
		Pilot.Do(TEXT("tidy the arena"), [&Pilot]
		{
			Pilot.Subsystem<USpectreCombatLibrary>().SetDifficulty(ESpectreDifficulty::Normal);
			Pilot.Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Stop"));
			Pilot.Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-1400.f, 0.f, 100.f)));
		});
		Pilot.Wait(0.2f);
		Pilot.Check(TEXT("The arena starts without a title screen, saber in hand"), [&Pilot]
		{
			return Pilot.Controller().GetControlMode() == ESpectreControlMode::Exploration && Pilot.Player().GetCombat()->GetState().bArmed;
		});
		Pilot.Do(TEXT("fix the dice"), []
		{
			// -SpectreSeed= plays the same fights with other decisions by the enemies.
			int32 Seed = 4711;
			FParse::Value(FCommandLine::Get(), TEXT("SpectreSeed="), Seed);
			FMath::RandInit(Seed);
			FMath::SRandInit(Seed);
		});
	}

	/** Starts an encounter and lets a style fight until it is won. Verify sees the tally afterwards. */
	void Fight(FSpectreAutopilot& Pilot, const TSharedRef<FFighterBot>& Bot, FName Event, const FString& Name, const FStyle& Style, TFunction<void(const FTally&)> Verify)
	{
		FSpectreAutopilot* P = &Pilot;

		Pilot.Add(TEXT("get up for ") + Name, [P](float) { return !P->Controller().IsDefeated(); });
		Pilot.Do(TEXT("start ") + Name, [P, Bot, Event]
		{
			P->Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-900.f, 0.f, 100.f)));
			P->Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(Event);
			Bot->Begin();
		});
		Pilot.Add(Name, [P, Bot, Event, Name, Style](float Elapsed)
		{
			const bool bLost = P->Controller().IsDefeated();
			if (!bLost)
			{
				Style(*Bot, FApp::GetDeltaTime());
				Bot->Watch(FApp::GetDeltaTime());
			}
			const ASpectreEncounter* Encounter = FindEncounter(*P, Event);
			if (bLost || (Encounter && !Encounter->IsRunning()))
			{
				if (bLost) { P->GetTest().AddError(Name + TEXT(": the player was defeated.")); }
				const FTally& Tally = Bot->Tally;
				P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] %s: over after %.1f s, health %.0f, attacks faced %d, parries %d, deflections %d, blocks %d, dodges %d, hits dealt %d, taken %d, guard breaks %d, finishers %d, Force %d, throws into walls %d"),
					*Name, Elapsed, P->Player().GetCombat()->GetState().Health, Tally.Attacks, Tally.Parries, Tally.Deflections, Tally.Blocks, Tally.Dodges, Tally.HitsDealt, Tally.HitsTaken, Tally.GuardBreaks, Tally.Finishers, Tally.ForceUses, Tally.ThrowImpacts));
				return true;
			}
			return false;
		}, 150.f);
		Pilot.Do(TEXT("judge ") + Name, [P, Bot, Event, Verify]
		{
			Bot->End();
			if (ASpectreEncounter* Encounter = FindEncounter(*P, Event)) { Encounter->Stop(); }
			P->GetTest().TestTrue(TEXT("Opponents take turns"), Bot->Tally.AttackersAtOnce <= P->Player().GetCombat()->GetFighter().Difficulty->MeleeAttackers);
			Verify(Bot->Tally);
		});
		Pilot.Wait(0.3f);
	}

	bool RunStyle(FAutomationTestBase& Test, const TCHAR* StyleName, const FStyle& Style, TFunction<void(FName, const FTally&)> Verify)
	{
		if (!Test.TestTrue("The arena opens", AutomationOpenMap(ArenaMap)))
		{
			return false;
		}
		const TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(Test);
		const TSharedRef<FFighterBot> Bot = MakeShared<FFighterBot>(*Pilot);
		OpenArena(*Pilot);
		for (const TCHAR* Event : { TEXT("Arena.Blades"), TEXT("Arena.Gunners"), TEXT("Arena.Bodyguard") })
		{
			Fight(*Pilot, Bot, Event, FString::Printf(TEXT("%s against %s"), StyleName, Event), Style, [Verify, Event](const FTally& Tally) { Verify(Event, Tally); });
		}
		FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
		return true;
	}
}

SPECTRE_TEST(FSpectreArenaDuelistTest, "Play.Arena.TacticParryAndFinish")
bool FSpectreArenaDuelistTest::RunTest(const FString&)
{
	return RunStyle(*this, TEXT("Parry"), Duelist, [this](FName Event, const FTally& Tally)
	{
		const FString Where = TEXT(" (") + Event.ToString() + TEXT(")");
		if (Event == TEXT("Arena.Gunners")) { TestTrue(TEXT("Bolts are sent back") + Where, Tally.Deflections > 0); }
		else
		{
			TestTrue(TEXT("Blows are parried") + Where, Tally.Parries > 0);
			TestTrue(TEXT("Opponents are finished") + Where, Tally.Finishers > 0);
		}
	});
}

SPECTRE_TEST(FSpectreArenaAggressorTest, "Play.Arena.TacticPressAndDodge")
bool FSpectreArenaAggressorTest::RunTest(const FString&)
{
	return RunStyle(*this, TEXT("Pressure"), Aggressor, [this](FName Event, const FTally& Tally)
	{
		const FString Where = TEXT(" (") + Event.ToString() + TEXT(")");
		TestEqual(TEXT("It wins without a single parry") + Where, Tally.Parries, 0);
		TestTrue(TEXT("It wins with the blade") + Where, Tally.HitsDealt > 2);
	});
}

SPECTRE_TEST(FSpectreArenaForceTest, "Play.Arena.TacticForce")
bool FSpectreArenaForceTest::RunTest(const FString&)
{
	return RunStyle(*this, TEXT("Force"), ForceUser, [this](FName Event, const FTally& Tally)
	{
		const FString Where = TEXT(" (") + Event.ToString() + TEXT(")");
		TestTrue(TEXT("The Force is used again and again") + Where, Tally.ForceUses >= 2);
		TestEqual(TEXT("It wins without a parry") + Where, Tally.Parries, 0);
	});
}

// --- The way a player gets there ---

SPECTRE_TEST(FSpectreArenaVisitTest, "Play.Arena.ConsoleDefeatAndRetry")
bool FSpectreArenaVisitTest::RunTest(const FString&)
{
	if (!TestTrue("The arena opens", AutomationOpenMap(ArenaMap)))
	{
		return false;
	}
	const TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(*this);
	FSpectreAutopilot* P = &Pilot.Get();
	OpenArena(*P);
	P->Shot(TEXT("Arena"));

	// The saber, and keys that are already down when the controls change.
	P->Tap(EKeys::T);
	P->Wait(0.3f);
	P->Check(TEXT("T puts the lightsaber away"), [P] { return !P->Player().GetCombat()->GetState().bArmed; });
	P->Tap(EKeys::C);
	P->Check(TEXT("Without the saber C crouches"), [P] { return P->Player().IsCrouched(); });
	P->Hold(EKeys::W);
	P->Wait(0.4f);
	P->Tap(EKeys::LeftMouseButton);
	P->Wait(0.5f);
	P->Check(TEXT("A click lights it, and the player stands up"), [P] { return P->Player().GetCombat()->GetState().bArmed && !P->Player().IsCrouched(); });
	P->Check(TEXT("Walking goes on while it is lit"), [P] { return P->Player().GetVelocity().Size2D() > 100.0; });
	P->Release(EKeys::W);
	P->Wait(0.4f);
	P->Check(TEXT("The click that lit it was not an attack"), [P] { return P->Player().GetCombat()->GetState().Action == EAction::Ready; });

	// Dodge, guard, and the console.
	const TSharedRef<FVector> Before = MakeShared<FVector>(FVector::ZeroVector);
	P->Do(TEXT("remember"), [P, Before] { *Before = P->Player().GetActorLocation(); });
	P->Tap(EKeys::C);
	P->Wait(0.6f);
	P->Check(TEXT("With the saber C dodges"), [P, Before] { return !P->Player().IsCrouched() && FVector::Dist2D(*Before, P->Player().GetActorLocation()) > 250.0; });
	P->WalkTo(-1330.f, 390.f);
	P->Talk(TEXT("ArenaConsole"), [P]() -> AActor*
	{
		for (TActorIterator<ASpectreInteractableProp> It(&P->World()); It; ++It) { return *It; }
		return nullptr;
	}, { TEXT("Blades") });
	P->Wait(0.3f);
	P->Check(TEXT("The console starts the exercise"), [P] { const ASpectreEncounter* Blades = FindEncounter(*P, TEXT("Arena.Blades")); return Blades && Blades->IsRunning() && Blades->CountAlive() == 2; });
	P->Check(TEXT("The saber is back in hand after the conversation"), [P] { return P->Player().GetCombat()->GetState().bArmed; });

	// Lock-on follows an opponent and moves to the next one.
	const TSharedRef<TWeakObjectPtr<USpectreCombatComponent>> First = MakeShared<TWeakObjectPtr<USpectreCombatComponent>>();
	P->Do(TEXT("look at them"), [P] { P->Controller().SetControlRotation(FRotator(-8.0, -12.0, 0.0)); });
	P->Tap(EKeys::Tab);
	P->Check(TEXT("Tab locks on"), [P, First] { *First = P->Player().GetTargeting()->GetLocked(); return First->IsValid(); });
	P->Wait(0.8f);
	P->Shot(TEXT("LockOn"));
	P->Check(TEXT("The camera follows"), [P, First]
	{
		const FVector Offset = (*First)->GetOwner()->GetActorLocation() - P->Player().GetActorLocation();
		return FMath::Abs(FMath::FindDeltaAngleDegrees(Offset.Rotation().Yaw, P->Controller().GetControlRotation().Yaw)) < 14.0;
	});
	P->Add(TEXT("switch target"), [P, First](float Elapsed)
	{
		P->Player().GetTargeting()->Switch(FMath::Frac(Elapsed) < 0.5f ? 1 : -1);
		return P->Player().GetTargeting()->GetLocked() != First->Get() && P->Player().GetTargeting()->GetLocked() != nullptr;
	});

	// Standing still loses, and then there is another chance.
	P->Add(TEXT("lose"), [P](float) { return P->Controller().IsDefeated(); }, 60.f);
	P->Shot(TEXT("Defeated"));
	P->Add(TEXT("get up again"), [P](float) { return !P->Controller().IsDefeated(); });
	P->Check(TEXT("The player is whole again"), [P] { return P->Player().GetCombat()->IsAlive() && P->Player().GetCombat()->GetHealthFraction() == 1.f; });
	P->Wait(1.8f);
	P->Check(TEXT("The exercise starts over"), [P] { const ASpectreEncounter* Blades = FindEncounter(*P, TEXT("Arena.Blades")); return Blades->IsRunning() && Blades->CountAlive() == 2; });
	P->Hold(EKeys::W);
	P->Wait(0.4f);
	P->Check(TEXT("The controls work again"), [P] { return P->Player().GetVelocity().Size2D() > 100.0; });
	P->Release(EKeys::W);
	P->Do(TEXT("stop"), [P] { FindEncounter(*P, TEXT("Arena.Blades"))->Stop(); });
	P->Wait(0.2f);

	FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
	return true;
}

// --- Bodies made of simple shapes ---

/** Levels and cinematics move and tip over characters that nobody is looking at. Their bodies have to come along. */
SPECTRE_TEST(FSpectreArenaFigureTest, "Play.Arena.FiguresFollowTheirOwners")
bool FSpectreArenaFigureTest::RunTest(const FString&)
{
	if (!TestTrue("The arena opens", AutomationOpenMap(ArenaMap)))
	{
		return false;
	}
	const TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(*this);
	FSpectreAutopilot* P = &Pilot.Get();
	const TSharedRef<TWeakObjectPtr<ASpectreNPC>> Someone = MakeShared<TWeakObjectPtr<ASpectreNPC>>();
	auto GetBody = [Someone]
	{
		FBox Body(ForceInit);
		(*Someone)->ForEachComponent<UStaticMeshComponent>(false, [&Body](const UStaticMeshComponent* Part) { Body += Part->Bounds.GetBox(); });
		return Body;
	};
	OpenArena(*P);
	P->Do(TEXT("place someone behind the player"), [P, Someone]
	{
		*Someone = P->World().SpawnActor<ASpectreNPC>(FVector(-1700.f, -600.f, 95.f), FRotator::ZeroRotator);
	});
	P->Wait(0.2f);
	P->Do(TEXT("standing"), [P, Someone, GetBody]
	{
		// With a skeletal mesh there is no figure to check.
		if (!(*Someone)->GetFigure()->IsBuilt()) { return; }
		P->GetTest().TestTrue(TEXT("Stands"), GetBody().GetSize().Z > 150.0);
		(*Someone)->SetActorRotation(FRotator(-88.f, 0.f, 0.f));
	});
	P->Wait(0.2f);
	P->Do(TEXT("fallen"), [P, Someone, GetBody]
	{
		if (!(*Someone)->GetFigure()->IsBuilt()) { return; }
		P->GetTest().TestTrue(FString::Printf(TEXT("Lies down (%.0f cm high)"), GetBody().GetSize().Z), GetBody().GetSize().Z < 100.0);
		(*Someone)->SetActorLocationAndRotation(FVector(-1700.f, 600.f, 95.f), FRotator::ZeroRotator);
	});
	P->Wait(0.2f);
	P->Do(TEXT("moved"), [P, Someone, GetBody]
	{
		if ((*Someone)->GetFigure()->IsBuilt())
		{
			P->GetTest().TestTrue(TEXT("Comes along"), FVector::Dist2D(GetBody().GetCenter(), (*Someone)->GetActorLocation()) < 60.0);
			P->GetTest().TestTrue(TEXT("Stands again"), GetBody().GetSize().Z > 150.0);
		}
		(*Someone)->Destroy();
	});
	FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
	return true;
}

// --- Parry, guard-break and what is on screen ---

SPECTRE_TEST(FSpectreArenaSyncTest, "Play.Arena.ParryMeetsTheBlade")
bool FSpectreArenaSyncTest::RunTest(const FString&)
{
	if (!TestTrue("The arena opens", AutomationOpenMap(ArenaMap)))
	{
		return false;
	}
	const TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(*this);
	FSpectreAutopilot* P = &Pilot.Get();
	OpenArena(*P);

	struct FContact
	{
		bool bHappened = false;
		FSpectreHitResult Result;
		FVector Location = FVector::ZeroVector;
		float WeaponGap = MAX_flt;
		float GuardGap = MAX_flt;
		float StrikeGap = MAX_flt;
		float ContactGap = MAX_flt;
		/** How long the guard had been up when the frame of the contact began, and the longest frame since it went up. */
		float GuardAge = 0.f;
		float LongestFrame = 0.f;
		int32 Frames = 0;
		FString Gaps;
	};
	struct FCase { FName Who; FName Move; float PressBefore; EOutcome Expected; };
	const FCase Cases[] = {
		// Pressed early or late within the window, against every attack that can be parried. The blow lands up to 0.1 s after
		// the strike begins, so "early" leaves two frames of the 0.2 s window at 60 fps.
		{ TEXT("PirateBlade"), TEXT("Slash"), 0.03f, EOutcome::Parried }, { TEXT("PirateBlade"), TEXT("Slash"), 0.12f, EOutcome::Parried },
		{ TEXT("PirateBlade"), TEXT("Thrust"), 0.03f, EOutcome::Parried }, { TEXT("PirateBlade"), TEXT("Thrust"), 0.12f, EOutcome::Parried },
		{ TEXT("Bodyguard"), TEXT("Sweep"), 0.03f, EOutcome::Parried }, { TEXT("Bodyguard"), TEXT("Sweep"), 0.07f, EOutcome::Parried },
		{ TEXT("Bodyguard"), TEXT("Slam"), 0.03f, EOutcome::Parried }, { TEXT("Bodyguard"), TEXT("Slam"), 0.08f, EOutcome::Parried },
		// Held too long it is a block, and a guard-breaker gets through a block.
		{ TEXT("PirateBlade"), TEXT("Slash"), 0.6f, EOutcome::Blocked }, { TEXT("Bodyguard"), TEXT("Sweep"), 0.6f, EOutcome::Blocked },
		{ TEXT("PirateBlade"), TEXT("Thrust"), 0.6f, EOutcome::GuardBroken }, { TEXT("Bodyguard"), TEXT("Slam"), 0.6f, EOutcome::GuardBroken } };

	for (const FCase& Case : Cases)
	{
		const FString Name = FString::Printf(TEXT("%s, guard raised %.2f s before"), *Case.Move.ToString(), Case.PressBefore);
		const TSharedRef<FContact> Contact = MakeShared<FContact>();
		const TSharedRef<TWeakObjectPtr<ASpectreEnemyCharacter>> Enemy = MakeShared<TWeakObjectPtr<ASpectreEnemyCharacter>>();
		const TSharedRef<FDelegateHandle> Handle = MakeShared<FDelegateHandle>();
		P->Do(TEXT("place ") + Name, [P, Case, Contact, Enemy, Handle]
		{
			P->Player().Revive(FTransform(FRotator::ZeroRotator, FVector(-900.f, 0.f, 95.f)));
			const FTransform Where(FRotator(0.f, 180.f, 0.f), FVector(-640.f, 0.f, 95.f));
			ASpectreEnemyCharacter* New = P->World().SpawnActorDeferred<ASpectreEnemyCharacter>(ASpectreEnemyCharacter::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			New->CombatantId = Case.Who;
			New->FinishSpawning(Where);
			CastChecked<ASpectreEnemyController>(New->GetController())->bPassive = true;
			*Enemy = New;
			*Handle = USpectreCombatSubsystem::Get(New)->OnImpact.AddLambda([P, Contact, New](const FSpectreImpact& Impact)
			{
				USpectreCombatComponent& Me = *P->Player().GetCombat();
				if (Impact.Defender != &Me || Contact->bHappened) { return; }
				Contact->bHappened = true;
				Contact->Result = Impact.Result;
				Contact->Location = Impact.Location;
				FVector Base;
				FVector Tip;
				New->GetCombat()->GetBlade(Base, Tip);
				Contact->ContactGap = FMath::PointDistToSegment(Impact.Location, Base, Tip);
			});
		});
		P->Wait(0.5f);
		P->Do(TEXT("attack ") + Name, [P, Case, Enemy]
		{
			USpectreCombatComponent& Foe = *(*Enemy)->GetCombat();
			Foe.SetTarget(P->Player().GetCombat());
			Foe.bFaceTarget = true;
			P->GetTest().TestTrue(Case.Move.ToString() + TEXT(" starts"), Foe.StartAttack(Case.Move));
			P->Controller().SetControlRotation(FRotator(-8.0, 0.0, 0.0));
		});
		P->Add(Name, [P, Case, Contact, Enemy](float Elapsed)
		{
			USpectreCombatComponent& Foe = *(*Enemy)->GetCombat();
			const float Seconds = FRules::GetTimeToStrike(Foe.GetState(), Foe.GetFighter());
			const FSpectreCombatState& Mine = P->Player().GetCombat()->GetState();
			if (!Contact->bHappened && Mine.Action == EAction::Blocking) { Contact->GuardAge = Mine.Time; }
			if (P->IsDown(EKeys::RightMouseButton)) { Contact->LongestFrame = FMath::Max(Contact->LongestFrame, static_cast<float>(FApp::GetDeltaTime())); }
			P->SetHeld(EKeys::RightMouseButton, (Seconds <= Case.PressBefore || P->IsDown(EKeys::RightMouseButton)) && !Contact->bHappened);
			return Contact->bHappened || Elapsed > 3.f;
		});
		// The two bodies move one after the other, so the contact is on screen within two frames, however long those are.
		P->Add(TEXT("measure ") + Name, [P, Case, Contact, Enemy](float)
		{
			FVector Base[2];
			FVector Tip[2];
			P->Player().GetCombat()->GetBlade(Base[0], Tip[0]);
			(*Enemy)->GetCombat()->GetBlade(Base[1], Tip[1]);
			FVector A;
			FVector B;
			FMath::SegmentDistToSegmentSafe(Base[0], Tip[0], Base[1], Tip[1], A, B);
			const float Gap = FVector::Dist(A, B);
			Contact->Gaps += FString::Printf(TEXT(" %.1f"), Gap);
			const bool bLast = ++Contact->Frames >= 2;
			if (Gap >= Contact->WeaponGap) { return bLast; }
			Contact->WeaponGap = Gap;
			FSpectreAutopilot::Snap(FString::Printf(TEXT("Contact_%s_%s_%03d"), *Case.Who.ToString(), *Case.Move.ToString(), FMath::RoundToInt32(Case.PressBefore * 100.f)));
			Contact->GuardGap = FMath::PointDistToSegment(Contact->Location, Base[0], Tip[0]);
			Contact->StrikeGap = FMath::PointDistToSegment(Contact->Location, Base[1], Tip[1]);
			return bLast;
		});
		P->Wait(0.1f);
		P->Do(TEXT("judge ") + Name, [P, Case, Contact, Enemy, Handle, Name]
		{
			P->ReleaseAll();
			FAutomationTestBase& Test = P->GetTest();
			Test.TestTrue(Name + TEXT(": the attack arrives"), Contact->bHappened);
			Test.TestEqual(Name + TEXT(": outcome"), static_cast<int32>(Contact->Result.Outcome), static_cast<int32>(Case.Expected));
			Test.TestTrue(FString::Printf(TEXT("%s: the contact lies on the attacking weapon (%.0f cm)"), *Name, Contact->ContactGap), Contact->ContactGap < 5.f);
			if (Case.Expected != EOutcome::GuardBroken) { Test.TestTrue(FString::Printf(TEXT("%s: the weapons visibly meet (%.0f cm apart)"), *Name, Contact->WeaponGap), Contact->WeaponGap < 10.f); }
			Test.AddInfo(FString::Printf(TEXT("[SPECTRE] %s: weapons %.1f cm apart (frame by frame%s); from the contact: guard %.1f cm, attacking weapon %.1f cm; guard up for %.3f s, longest frame %.0f ms"),
				*Name, Contact->WeaponGap, *Contact->Gaps, Contact->GuardGap, Contact->StrikeGap, Contact->GuardAge, Contact->LongestFrame * 1000.f));
			USpectreCombatSubsystem::Get(&P->Player())->OnImpact.Remove(*Handle);
			(*Enemy)->Destroy();
		});
		P->Wait(0.2f);
	}
	FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
	return true;
}

// --- Performance ---

/** Needs a renderer and real time, so it only measures when asked: -SpectreMeasure. */
SPECTRE_TEST(FSpectreArenaFrameTest, "Play.Arena.FrameRate")
bool FSpectreArenaFrameTest::RunTest(const FString&)
{
	if (!FParse::Param(FCommandLine::Get(), TEXT("SpectreMeasure")))
	{
		AddInfo(TEXT("[SPECTRE] Frame rate not measured: run with a renderer and -SpectreMeasure."));
		return true;
	}
	if (!TestTrue("The arena opens", AutomationOpenMap(ArenaMap)))
	{
		return false;
	}
	const TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(*this);
	FSpectreAutopilot* P = &Pilot.Get();
	const TSharedRef<FFighterBot> Bot = MakeShared<FFighterBot>(*Pilot);
	const TSharedRef<TArray<float>> Frames = MakeShared<TArray<float>>();
	OpenArena(*P);
	P->Wait(6.f);
	P->Do(TEXT("start"), [P, Bot]
	{
		P->Subsystem<USpectreCombatLibrary>().SetDifficulty(ESpectreDifficulty::Story);
		P->Subsystem<USpectreStorySubsystem>().OnWorldEvent.Broadcast(TEXT("Arena.Squad"));
		Bot->Begin();
	});
	P->Wait(2.f);
	P->Add(TEXT("fight the squad"), [P, Bot, Frames](float Elapsed)
	{
		Frames->Add(FApp::GetDeltaTime() * 1000.f);
		Duelist(*Bot, FApp::GetDeltaTime());
		const ASpectreEncounter* Squad = FindEncounter(*P, TEXT("Arena.Squad"));
		return Elapsed > 30.f || !Squad->IsRunning();
	}, 90.f);
	P->Do(TEXT("report"), [this, P, Bot, Frames]
	{
		Bot->End();
		P->Subsystem<USpectreCombatLibrary>().SetDifficulty(ESpectreDifficulty::Normal);
		FindEncounter(*P, TEXT("Arena.Squad"))->Stop();
		Frames->Sort();
		float Sum = 0.f;
		for (const float Frame : *Frames) { Sum += Frame; }
		const float Average = Sum / FMath::Max(Frames->Num(), 1);
		auto Percentile = [&](float Part) { return (*Frames)[FMath::Clamp(FMath::FloorToInt32(Frames->Num() * Part), 0, Frames->Num() - 1)]; };
		const int32 Hitches = Frames->FilterByPredicate([](float Frame) { return Frame > 50.f; }).Num();
		AddInfo(FString::Printf(TEXT("[SPECTRE] %d frames, average %.1f ms (%.0f fps), median %.1f ms, 95%% %.1f ms, 99%% %.1f ms, worst %.1f ms, %d over 50 ms"),
			Frames->Num(), Average, 1000.f / Average, Percentile(0.5f), Percentile(0.95f), Percentile(0.99f), Frames->Last(), Hitches));
		TestTrue(TEXT("The arena runs at 60 frames per second or better"), Average < 16.7f);
		TestTrue(TEXT("Few frames take much longer than the others"), Percentile(0.99f) < Percentile(0.5f) * 2.5f);
	});
	P->Wait(0.2f);
	FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
	return true;
}

#endif

// Star Wars: The Spectre - fights for the player by pressing keys, for automated tests.

#pragma once

#include "Tests/SpectreAutopilot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AI/SpectreEncounter.h"
#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Combat/SpectreGadget.h"
#include "Components/CapsuleComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "World/SpectreWorldActors.h"

/** What happened in a fight, collected from the same events the effects and sounds use. */
struct FSpectreFightTally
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
	/** Who did it, and with what. */
	TMap<FString, float> DamageBy;

	FString Blame() const
	{
		FString Result;
		for (const TPair<FString, float>& One : DamageBy) { Result += FString::Printf(TEXT(" %s %.0f"), *One.Key, One.Value); }
		return Result;
	}
};

/** Watches and acts for the player. Everything it does goes through keys and the camera. */
class FSpectreFighterBot
{
public:
	explicit FSpectreFighterBot(FSpectreAutopilot& InPilot) : Pilot(InPilot) {}

	void Begin()
	{
		Tally = FSpectreFightTally();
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
			const FSpectreMove* Move = Other->Team == ESpectreTeam::Enemies && Other->IsActing(ESpectreCombatAction::Attacking) ? FSpectreCombatRules::GetMove(Other->GetState(), Other->GetFighter()) : nullptr;
			Attackers += Move && Move->Shots == 0 && FSpectreCombatRules::GetPhase(Other->GetState(), Other->GetFighter()) < 2.f ? 1 : 0;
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
	bool Doing(ESpectreCombatAction Action) const { return Me().GetState().Action == Action; }
	bool Free() const { return Doing(ESpectreCombatAction::Ready) || Doing(ESpectreCombatAction::Blocking) || Doing(ESpectreCombatAction::Parrying); }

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
			const FSpectreMove* Move = Other->IsReady() ? FSpectreCombatRules::GetMove(Other->GetState(), Other->GetFighter()) : nullptr;
			const float Seconds = Other->IsReady() ? FSpectreCombatRules::GetTimeToStrike(Other->GetState(), Other->GetFighter()) : MAX_flt;
			if (Move && Move->Shots == 0 && Other->Team == ESpectreTeam::Enemies && Other->GetTarget() == &Me() && Seconds < OutSeconds && Distance(*Other) < Other->GetFighter().GetReach() + Move->Lunge + 150.f)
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
		const FVector Goal = Other.GetOwner()->GetActorLocation();
		const FVector Step = NextStep(Goal, DeltaTime);
		const bool bFar = Distance(Other) > Until || !Step.Equals(Goal);
		if (bFar && !Step.Equals(Goal)) { Turn(Step); }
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

	/** Along corridors and through doors, without anybody to fight. Returns true on arrival. */
	bool Travel(const FVector2D& Goal, float DeltaTime)
	{
		const FVector Here = Pilot.Player().GetActorLocation();
		if (FVector2D::Distance(FVector2D(Here), Goal) < 45.0)
		{
			Stand();
			return true;
		}
		// Whoever pushes against a corner takes a step to the side, as anybody would.
		Stuck = FVector::Dist2D(Here, LastSeen) < 60.0 * DeltaTime ? Stuck + DeltaTime : 0.f;
		LastSeen = Here;
		if (Stuck > 0.6f)
		{
			Stuck = 0.f;
			SideStep = 0.45f;
			bStepLeft = !bStepLeft;
		}
		SideStep -= DeltaTime;
		Pilot.SetHeld(EKeys::A, SideStep > 0.f && bStepLeft);
		Pilot.SetHeld(EKeys::D, SideStep > 0.f && !bStepLeft);
		Turn(NextStep(FVector(Goal, Here.Z), DeltaTime));
		Pilot.SetHeld(EKeys::W, SideStep <= 0.f);
		return false;
	}

	/** Out of the ring, straight away from the middle. */
	bool RunFromGrenade()
	{
		for (TActorIterator<ASpectreGadget> It(&Pilot.World()); It; ++It)
		{
			const FVector Away = (Pilot.Player().GetActorLocation() - It->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
			const float Danger = It->GetDangerTo(Me());
			if (Danger <= 0.f || Away.Size() > Danger + 40.f) { continue; }
			Pilot.Controller().SetControlRotation(FRotator(-8.0, Away.IsNearlyZero(5.0) ? Pilot.Player().GetActorRotation().Yaw : Away.Rotation().Yaw, 0.0));
			for (const FKey& Key : { EKeys::A, EKeys::S, EKeys::D }) { Pilot.SetHeld(Key, false); }
			Pilot.SetHeld(EKeys::W, true);
			return true;
		}
		return false;
	}

	void Stand()
	{
		for (const FKey& Key : { EKeys::W, EKeys::A, EKeys::S, EKeys::D }) { Pilot.SetHeld(Key, false); }
	}

	FSpectreAutopilot& Pilot;
	FSpectreFightTally Tally;
	float Pause = 0.f;

private:
	FVector LastSeen = FVector::ZeroVector;
	float Stuck = 0.f;
	float SideStep = 0.f;
	bool bStepLeft = false;

	void Turn(const FVector& Towards) const
	{
		Pilot.Controller().SetControlRotation(FRotator(-8.0, (Towards - Pilot.Player().GetActorLocation()).Rotation().Yaw, 0.0));
	}

	/** The goal itself if nothing is in the way, the next corner of the way there otherwise. */
	FVector NextStep(const FVector& Goal, float DeltaTime)
	{
		const ASpectreCharacter& Body = Pilot.Player();
		const FVector From = Body.GetActorLocation();
		PathTimer -= DeltaTime;
		if (PathTimer <= 0.f)
		{
			PathTimer = 0.25f;
			Path.Reset();
			const UCapsuleComponent* Capsule = Body.GetCapsuleComponent();
			const FVector Lift(0.f, 0.f, 25.f);
			FCollisionObjectQueryParams Solid(ECC_WorldStatic);
			Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
			const bool bBlocked = Pilot.World().SweepTestByObjectType(From + Lift, FVector(Goal.X, Goal.Y, From.Z) + Lift, FQuat::Identity, Solid,
				FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() * 0.9f, Capsule->GetScaledCapsuleHalfHeight() * 0.7f));
			UNavigationSystemV1* Navigation = bBlocked ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(&Pilot.World()) : nullptr;
			const UNavigationPath* Found = Navigation ? Navigation->FindPathToLocationSynchronously(&Pilot.World(), From, Goal, &Pilot.Player()) : nullptr;
			if (Found && Found->IsValid() && !Found->IsPartial() && Found->PathPoints.Num() > 2)
			{
				Path = Found->PathPoints;
				Path.RemoveAt(0);
			}
		}
		while (Path.Num() > 1 && FVector::Dist2D(From, Path[0]) < 50.0) { Path.RemoveAt(0); }
		return Path.Num() > 1 ? Path[0] : Goal;
	}

	/** A picture of the first few times something happens. */
	void Snap(const FString& What)
	{
		int32& Taken = Snaps.FindOrAdd(What);
		if (Taken < 3) { FSpectreAutopilot::Snap(FString::Printf(TEXT("%s_%d"), *What, ++Taken)); }
	}

	void Count(const FSpectreImpact& Impact)
	{
		const ESpectreHitOutcome Outcome = Impact.Result.Outcome;
		if (Impact.Defender)
		{
			Snap(FString(Impact.Defender == &Me() ? TEXT("Player_") : TEXT("Enemy_")) + (Impact.bFinisher ? TEXT("Finisher") : Impact.bRanged ? TEXT("Bolt") : TEXT("Blade"))
				+ (Outcome == ESpectreHitOutcome::Parried ? TEXT("_Parried") : Outcome == ESpectreHitOutcome::Blocked ? TEXT("_Blocked") : Outcome == ESpectreHitOutcome::GuardBroken ? TEXT("_GuardBroken") : TEXT("_Hit")));
		}
		if (Impact.Defender == &Me())
		{
			Tally.Parries += Outcome == ESpectreHitOutcome::Parried && !Impact.bRanged ? 1 : 0;
			Tally.Deflections += Outcome == ESpectreHitOutcome::Parried && Impact.bRanged ? 1 : 0;
			Tally.Blocks += Outcome == ESpectreHitOutcome::Blocked ? 1 : 0;
			Tally.Dodges += Outcome == ESpectreHitOutcome::Avoided ? 1 : 0;
			Tally.HitsTaken += Outcome == ESpectreHitOutcome::Hit || Outcome == ESpectreHitOutcome::GuardBroken || Outcome == ESpectreHitOutcome::Killed ? 1 : 0;
			Tally.DamageTaken += Impact.Result.Damage;
			if (Impact.Result.Damage > 0.f) { Tally.DamageBy.FindOrAdd((Impact.Attacker ? Impact.Attacker->CombatantId : FName(TEXT("Nobody"))).ToString() + TEXT(".") + Impact.MoveId.ToString()) += Impact.Result.Damage; }
		}
		else if (Impact.Defender)
		{
			Tally.HitsDealt += Outcome == ESpectreHitOutcome::Hit || Outcome == ESpectreHitOutcome::Killed ? 1 : 0;
			Tally.GuardBreaks += Outcome == ESpectreHitOutcome::GuardBroken ? 1 : 0;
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
	float PathTimer = 0.f;
	TArray<FVector> Path;
};

/** The same decisions in every run. -SpectreSeed= plays the same fights with other decisions by the enemies. */
inline void FixTheDice()
{
	int32 Seed = 4711;
	FParse::Value(FCommandLine::Get(), TEXT("SpectreSeed="), Seed);
	FMath::RandInit(Seed);
	FMath::SRandInit(Seed);
}

/** Waits for the opponent's mistake: parries everything that can be parried, ripostes, finishes. */
inline void Duelist(FSpectreFighterBot& Bot, float DeltaTime)
{
	USpectreCombatComponent* Foe = Bot.Nearest();
	if (!Foe)
	{
		Bot.Stand();
		return;
	}
	if (Bot.RunFromGrenade()) { return; }
	Bot.LookAt(*Foe);
	float Seconds = 0.f;
	const USpectreCombatComponent* Striker = Bot.NextStriker(Seconds);
	const FSpectreMove* Move = Striker ? FSpectreCombatRules::GetMove(Striker->GetState(), Striker->GetFighter()) : nullptr;
	// Nobody parries with their back.
	if (Striker && Seconds < 0.4f) { Bot.LookAt(*Striker); }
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
	if (Bot.Me().FindFinisherTarget() || Bot.Me().GetState().RiposteTime > 0.f || Foe->IsActing(ESpectreCombatAction::Broken) || Foe->IsActing(ESpectreCombatAction::Recoiling))
	{
		Bot.Approach(*Foe, 170.f, DeltaTime);
		if (Bot.Distance(*Foe) < 260.f) { Bot.Pilot.Click(EKeys::LeftMouseButton); }
		return;
	}
	// Guns do not come closer on their own, and whoever fights an ally will not wait for an answer.
	const bool bOpen = Foe->GetFighter().Data->Attributes.RangedDamage > 0.f || Foe->GetTarget() != &Bot.Me();
	Bot.Approach(*Foe, bOpen ? 170.f : 240.f, DeltaTime);
	if (bOpen && Bot.Distance(*Foe) < 230.f && Seconds > 0.3f) { Bot.Pilot.Click(EKeys::LeftMouseButton); }
}

/** Without a blade: the Force first, then whoever is off balance. Parries what comes in the meantime. */
inline void Brawler(FSpectreFighterBot& Bot, float DeltaTime)
{
	USpectreCombatComponent* Foe = Bot.Nearest();
	if (!Foe)
	{
		Bot.Stand();
		return;
	}
	Bot.LookAt(*Foe);
	float Seconds = 0.f;
	Bot.NextStriker(Seconds);
	if (Seconds < 0.05f || Bot.NextBolt() < 0.09f)
	{
		Bot.Pilot.Click(EKeys::RightMouseButton, 0.12f);
		return;
	}
	const FSpectreCombatState& State = Bot.Me().GetState();
	const FSpectreAbilityData* Push = Bot.Me().GetFighter().FindAbility(TEXT("ForcePush"));
	const bool bCanPush = Push && State.Focus >= Push->FocusCost && State.Cooldowns.FindRef(Push->AbilityId) <= 0.f;
	if (bCanPush && Seconds > 0.3f && Bot.Distance(*Foe) < 420.f && !FSpectreCombatRules::IsHelpless(Foe->GetState()))
	{
		Bot.Pilot.Click(EKeys::Q);
		return;
	}
	Bot.Approach(*Foe, 165.f, DeltaTime);
	if (Bot.Distance(*Foe) < 230.f && Seconds > 0.35f) { Bot.Pilot.Click(EKeys::LeftMouseButton); }
}

/** The encounter that reports this event to the quests. */
inline ASpectreEncounter* FindStoryFight(const FSpectreAutopilot& Pilot, FName CompletedEvent)
{
	// Two fights may report the same event: whichever is on, then.
	ASpectreEncounter* Found = nullptr;
	for (TActorIterator<ASpectreEncounter> It(&Pilot.World()); It; ++It)
	{
		if (It->CompletedEvent == CompletedEvent && (!Found || It->IsRunning())) { Found = *It; }
	}
	return Found;
}

/** Wins a fight of the story. Being beaten is an error: whoever parries should get through at the first attempt. */
inline void WinFight(FSpectreAutopilot& Pilot, FName CompletedEvent)
{
	FSpectreAutopilot* P = &Pilot;
	const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
	const TSharedRef<bool> bWon = MakeShared<bool>(false);
	const TSharedRef<bool> bLost = MakeShared<bool>(false);
	const TSharedRef<int32> Losses = MakeShared<int32>(0);
	const FString Name = CompletedEvent.ToString();
	Pilot.Add(Name + TEXT(" begins"), [P, Bot, bWon, CompletedEvent](float)
	{
		ASpectreEncounter* Encounter = FindStoryFight(*P, CompletedEvent);
		if (!Encounter || !Encounter->IsRunning() || Encounter->CountAlive() == 0) { return false; }
		Encounter->OnWon.AddLambda([bWon](ASpectreEncounter&) { *bWon = true; });
		Bot->Begin();
		FixTheDice();
		return true;
	});
	Pilot.Add(Name, [P, Bot, bWon, bLost, Losses, Name, CompletedEvent](float Elapsed)
	{
		auto Report = [&](const TCHAR* Outcome)
		{
			const FSpectreFightTally& Tally = Bot->Tally;
			const ASpectreEncounter* Encounter = FindStoryFight(*P, CompletedEvent);
			P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] %s: %s after %.1f s, health %.0f, parries %d, blocks %d, hits dealt %d, taken %d for %.0f, finishers %d, Force %d, left standing %d, hurt by%s"),
				*Name, Outcome, Elapsed, P->Player().GetCombat()->GetState().Health, Tally.Parries + Tally.Deflections, Tally.Blocks, Tally.HitsDealt, Tally.HitsTaken, Tally.DamageTaken, Tally.Finishers, Tally.ForceUses, Encounter ? Encounter->CountAlive() : 0, *Tally.Blame()));
		};
		if (*bWon)
		{
			Report(TEXT("won"));
			Bot->End();
			return true;
		}
		if (P->Controller().IsDefeated())
		{
			if (!*bLost)
			{
				Report(TEXT("lost"));
				// One defeat is part of the game, which offers another try. Losing that as well means that the fight is too hard.
				if (++*Losses > 1) { P->GetTest().AddError(Name + TEXT(": the player was defeated twice.")); }
			}
			*bLost = true;
			P->ReleaseAll();
			return false;
		}
		*bLost = false;
		// A fight that takes this long has gone wrong, and whoever is still alive says how.
		if (Elapsed > 60.f && FMath::Fmod(Elapsed, 20.f) < FApp::GetDeltaTime())
		{
			if (const ASpectreEncounter* Encounter = FindStoryFight(*P, CompletedEvent))
			{
				for (const ASpectreEnemyCharacter* Enemy : Encounter->GetEnemies())
				{
					if (!Enemy || !Enemy->GetCombat()->IsAlive()) { continue; }
					const USpectreCombatComponent& Foe = *Enemy->GetCombat();
					const ASpectreEnemyController* Mind = Cast<ASpectreEnemyController>(Enemy->GetController());
					const FVector Way = Enemy->GetActorLocation() - P->Player().GetActorLocation();
					P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] %s after %.0f s: %s stands at %s, %.0f from the player at %s, action %d, tactic %d, facts %x, %s, %s, health %.0f, posture %.0f; the player's action %d, health %.0f, armed %d, looks %.0f past it"), *Name, Elapsed,
						*Enemy->GetName(), *Enemy->GetActorLocation().ToCompactString(), Way.Size2D(), *P->Player().GetActorLocation().ToCompactString(), static_cast<int32>(Foe.GetState().Action), Mind ? static_cast<int32>(Mind->GetTactic()) : -1, Mind ? Mind->GetFacts() : 0,
						Mind && Mind->IsEngaged() ? TEXT("engaged") : TEXT("not engaged"), Foe.GetTarget() == &Bot->Me() ? TEXT("after the player") : TEXT("after nobody"), Foe.GetState().Health, Foe.GetState().Posture,
						static_cast<int32>(Bot->Me().GetState().Action), Bot->Me().GetState().Health, Bot->Me().GetState().bArmed, (Way.Rotation() - P->Controller().GetControlRotation()).GetNormalized().Yaw));
				}
			}
		}
		if (!Bot->Me().GetState().bArmed)
		{
			Bot->Stand();
			P->Click(EKeys::T);
			return false;
		}
		if (Bot->Me().GetFighter().Data->Weapon == ESpectreWeapon::BareHands) { Brawler(*Bot, FApp::GetDeltaTime()); }
		else { Duelist(*Bot, FApp::GetDeltaTime()); }
		Bot->Watch(FApp::GetDeltaTime());
		return false;
	}, 150.f);
	Pilot.Wait(0.2f);
}

/** Whether fighters can find a way. Doors that have opened have to count. */
inline void CheckWay(FSpectreAutopilot& Pilot, const FString& Name, const FVector2D& From, const FVector2D& To)
{
	FSpectreAutopilot* P = &Pilot;
	Pilot.Do(TEXT("way: ") + Name, [P, Name, From, To]
	{
		const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&P->World());
		const UNavigationPath* Found = Navigation ? const_cast<UNavigationSystemV1*>(Navigation)->FindPathToLocationSynchronously(&P->World(), FVector(From, 95.f), FVector(To, 95.f), &P->Player()) : nullptr;
		P->GetTest().TestTrue(FString::Printf(TEXT("There is a way: %s (%s)"), *Name, !Found || !Found->IsValid() ? TEXT("none") : Found->IsPartial() ? TEXT("only part of it") : TEXT("found")),
			Found && Found->IsValid() && !Found->IsPartial());
	});
}

/** Walks up to somebody, wherever they are by now. */
inline void Meet(FSpectreAutopilot& Pilot, FName CharacterId)
{
	FSpectreAutopilot* P = &Pilot;
	const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
	Pilot.Add(TEXT("walk up to ") + CharacterId.ToString(), [P, Bot, CharacterId](float Elapsed)
	{
		for (TActorIterator<ASpectreNPC> Person(&P->World()); Person; ++Person)
		{
			if (Person->CharacterId != CharacterId || Person->IsHidden()) { continue; }
			const FVector There = Person->GetActorLocation();
			const FVector2D Offset = FVector2D(P->Player().GetActorLocation() - There);
			if (Offset.Size() < 150.0)
			{
				Bot->Stand();
				return true;
			}
			Bot->Travel(FVector2D(There) + Offset.GetSafeNormal() * 60.0, FApp::GetDeltaTime());
			// Held up by a table or an onlooker: a step to one side, then to the other.
			const bool bStuck = P->Player().GetVelocity().Size2D() < 40.0;
			Bot->Pause = bStuck && Bot->Pause <= 0.f ? 0.7f : Bot->Pause - FApp::GetDeltaTime();
			const bool bLeft = FMath::Fmod(Elapsed, 3.f) < 1.5f;
			P->SetHeld(EKeys::A, Elapsed > 0.5f && Bot->Pause > 0.f && bLeft);
			P->SetHeld(EKeys::D, Elapsed > 0.5f && Bot->Pause > 0.f && !bLeft);
			return false;
		}
		return false;
	}, 40.f);
	Pilot.Wait(0.2f);
}

/** Walks there from wherever a fight has ended. */
inline void Travel(FSpectreAutopilot& Pilot, float X, float Y)
{
	const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
	Pilot.Add(FString::Printf(TEXT("travel to (%.0f, %.0f)"), X, Y), [Bot, X, Y](float) { return Bot->Travel(FVector2D(X, Y), FApp::GetDeltaTime()); }, 40.f);
	Pilot.Wait(0.1f);
}

#endif

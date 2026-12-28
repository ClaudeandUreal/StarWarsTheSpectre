// Star Wars: The Spectre - the senses, memory and legs of an enemy.

#include "AI/SpectreEnemyController.h"
#include "AI/SpectreEnemyCharacter.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Combat/SpectreGadget.h"
#include "Components/CapsuleComponent.h"
#include "Components/StateTreeAIComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/PackageName.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Player/SpectrePlayerController.h"
#include "SpectreCore.h"
#include "StateTree.h"

using FRules = FSpectreCombatRules;
using EAction = ESpectreCombatAction;

namespace
{
	const TCHAR* const TreePackage = TEXT("/Game/Combat/AI/ST_Enemy");
	constexpr float SenseInterval = 0.1f;
	/** Seconds an enemy keeps fighting without seeing its opponent. */
	/** Longer than any pause between two attacks. */
	constexpr float StandstillSeconds = 8.f;
	constexpr float StandstillRange = 700.f;
	constexpr float MemorySeconds = 5.f;
	/** It decides to block this long before a strike arrives. */
	constexpr float ReactionBeforeStrike = 0.26f;
	constexpr float FollowUpChance = 0.7f;
	constexpr float ErrandReach = 190.f;
	/** Whoever comes closer than this is in the way. */
	constexpr float ErrandRoom = 270.f;
	constexpr float DisturbedSeconds = 3.5f;
	constexpr float PatrolRadius = 320.f;
	/** Allies walk beside the player, where they neither stand in the way nor in the picture. */
	constexpr float FollowAside = 150.f;
	constexpr float FollowSlack = 170.f;

	float Yaw(const FVector& Direction) { return static_cast<float>(Direction.Rotation().Yaw); }
	float YawBetween(const FVector& A, const FVector& B) { return FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw(A), Yaw(B))); }
}

ASpectreEnemyController::ASpectreEnemyController()
{
	PrimaryActorTick.bCanEverTick = true;
	bStartAILogicOnPossess = false;
	bSetControlRotationFromPawnOrientation = true;
	Brain = CreateDefaultSubobject<UStateTreeAIComponent>(TEXT("Brain"));
	Brain->SetStartLogicAutomatically(false);
	BrainComponent = Brain;
}

void ASpectreEnemyController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Body = Cast<ASpectreEnemyCharacter>(InPawn);
	Combat = Body ? Body->GetCombat() : nullptr;
	Subsystem = USpectreCombatSubsystem::Get(this);
	if (!Combat || !Subsystem)
	{
		return;
	}
	Home = Body->GetActorLocation();
	StrafeSide = FMath::RandBool() ? 1.f : -1.f;
	// A group does not attack in step.
	Pause = FMath::FRandRange(0.2f, 1.2f);
	SenseTimer = FMath::FRandRange(0.f, SenseInterval);
	Subsystem->OnImpact.AddUObject(this, &ThisClass::HandleImpact);

	UStateTree* Tree = FPackageName::DoesPackageExist(TreePackage) ? LoadObject<UStateTree>(nullptr, *(FString(TreePackage) + TEXT(".ST_Enemy"))) : nullptr;
	if (!Tree)
	{
		UE_LOG(LogSpectre, Error, TEXT("%s has no brain: %s is missing. Run the SpectreContent commandlet."), *GetNameSafe(InPawn), TreePackage);
		return;
	}
	Brain->AddTickPrerequisiteActor(this);
	Brain->SetStateTree(Tree);
	Brain->StartLogic();
}

void ASpectreEnemyController::OnUnPossess()
{
	if (Subsystem)
	{
		Subsystem->OnImpact.RemoveAll(this);
		if (Combat) { Subsystem->ReleaseToken(*Combat); }
	}
	Brain->StopLogic(TEXT("Unpossessed"));
	Body = nullptr;
	Combat = nullptr;
	Super::OnUnPossess();
}

FVector ASpectreEnemyController::GetLocation() const
{
	return Body->GetActorLocation();
}

const FSpectreBehaviour& ASpectreEnemyController::GetBehaviour() const
{
	return Combat->GetFighter().Data->Behaviour;
}

float ASpectreEnemyController::GetDistance() const
{
	return Opponent.IsValid() ? FVector::Dist2D(GetLocation(), Opponent->GetOwner()->GetActorLocation()) : MAX_flt;
}

// --- Senses ---

bool ASpectreEnemyController::CanSee(const USpectreCombatComponent& Other, bool bWholeCircle) const
{
	const FVector Offset = Other.GetOwner()->GetActorLocation() - GetLocation();
	if (Offset.Size() > GetBehaviour().SightRange || (!bWholeCircle && YawBetween(Offset, Body->GetActorForwardVector()) > GetBehaviour().SightAngle))
	{
		return false;
	}
	return Subsystem->HasLineOfSight(Combat->GetChestLocation() + FVector(0.f, 0.f, 30.f), Other.GetChestLocation());
}

USpectreCombatComponent* ASpectreEnemyController::FindOpponent() const
{
	USpectreCombatComponent* Best = nullptr;
	float BestDistance = MAX_flt;
	for (USpectreCombatComponent* Other : Subsystem->GetFighters())
	{
		if (!Other->IsAlive() || !Combat->IsHostileTo(*Other))
		{
			continue;
		}
		const ACharacter* Someone = Other->GetCharacter();
		const float Distance = FVector::Dist(Someone->GetActorLocation(), GetLocation());
		// Steps give people away, sneaking does not.
		const bool bHeard = Distance < GetBehaviour().HearingRange * (Someone->bIsCrouched || Someone->GetVelocity().Size2D() < 50.0 ? 0.35f : 1.f);
		if (Distance < BestDistance && (bHeard ? Subsystem->HasLineOfSight(Combat->GetChestLocation(), Other->GetChestLocation()) : CanSee(*Other, false)))
		{
			Best = Other;
			BestDistance = Distance;
		}
	}
	return Best;
}

void ASpectreEnemyController::Engage(USpectreCombatComponent& NewOpponent, float Delay)
{
	if (!Combat || bEngaged)
	{
		return;
	}
	Opponent = &NewOpponent;
	LastKnown = NewOpponent.GetOwner()->GetActorLocation();
	bRemembers = true;
	if (Delay > 0.f)
	{
		EngageDelay = EngageDelay < 0.f ? Delay : FMath::Min(EngageDelay, Delay);
		bCalled = true;
		return;
	}
	bEngaged = true;
	EngageDelay = -1.f;
	UnseenFor = 0.f;
	Combat->SetTarget(&NewOpponent);
	// Whoever was called does not call others, or one shout would wake the whole ship.
	if (bCalled)
	{
		bCalled = false;
		return;
	}
	for (USpectreCombatComponent* Ally : Subsystem->GetFighters())
	{
		const APawn* AllyBody = Cast<APawn>(Ally->GetOwner());
		ASpectreEnemyController* Other = AllyBody && Ally != Combat ? Cast<ASpectreEnemyController>(AllyBody->GetController()) : nullptr;
		if (Other && Ally->Team == Combat->Team && FVector::Dist(Ally->GetOwner()->GetActorLocation(), GetLocation()) < GetBehaviour().CallRange)
		{
			Other->Engage(NewOpponent, FMath::FRandRange(0.25f, 0.8f));
		}
	}
}

void ASpectreEnemyController::Sense(float DeltaTime)
{
	if (EngageDelay >= 0.f && Opponent.IsValid())
	{
		EngageDelay -= DeltaTime;
		if (EngageDelay < 0.f) { Engage(*Opponent); }
	}
	SenseTimer -= DeltaTime;
	if (SenseTimer <= 0.f)
	{
		SenseTimer += SenseInterval;
		if (bEngaged)
		{
			bSees = Opponent.IsValid() && CanSee(*Opponent, true);
		}
		else if (USpectreCombatComponent* Noticed = FindOpponent())
		{
			Opponent = Noticed;
			bSees = true;
		}
		else
		{
			bSees = false;
		}
	}
	if (bEngaged && (!Opponent.IsValid() || !Opponent->IsAlive()))
	{
		// It is over.
		bEngaged = false;
		bSees = false;
		bRemembers = false;
		Opponent.Reset();
		EndTurn();
		Combat->SetTarget(nullptr);
		return;
	}
	if (bSees)
	{
		SeenFor += DeltaTime;
		UnseenFor = 0.f;
		LastKnown = Opponent->GetOwner()->GetActorLocation();
		bRemembers = true;
		if (!bEngaged && SeenFor >= GetBehaviour().ReactionTime) { Engage(*Opponent); }
	}
	else
	{
		SeenFor = FMath::Max(SeenFor - DeltaTime * 0.5f, 0.f);
		UnseenFor += DeltaTime;
		if (bEngaged && UnseenFor > MemorySeconds)
		{
			bEngaged = false;
			EndTurn();
			Combat->SetTarget(nullptr);
		}
	}
}

void ASpectreEnemyController::HandleImpact(const FSpectreImpact& Impact)
{
	// Being hit is hard to miss.
	if (Impact.Defender == Combat)
	{
		bWaits = false;
		DisturbedFor = DisturbedSeconds;
	}
	if (Impact.Defender != Combat || !Impact.Attacker || !Combat->IsHostileTo(*Impact.Attacker))
	{
		return;
	}
	if (bEngaged && Opponent != Impact.Attacker && !Chosen && !bCountering)
	{
		// Whoever strikes is a better opponent than whoever does not.
		Opponent = Impact.Attacker;
		bSees = true;
		bThreatJudged = false;
		Combat->SetTarget(Impact.Attacker);
	}
	Engage(*Impact.Attacker);
}

const USpectreCombatComponent* ASpectreEnemyController::FindLeader() const
{
	for (const USpectreCombatComponent* Other : Subsystem->GetFighters())
	{
		if (Other != Combat && Other->Team == Combat->Team && Other->IsReady() && Other->GetFighter().bPlayer) { return Other; }
	}
	return nullptr;
}

// --- Every frame ---

void ASpectreEnemyController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Body || !Combat || !Combat->IsReady())
	{
		return;
	}
	for (auto& Entry : Cooldowns) { Entry.Value = FMath::Max(Entry.Value - DeltaSeconds, 0.f); }
	WantedDirection = FVector::ZeroVector;

	FSpectreSituation Situation;
	Situation.bAlive = Combat->IsAlive();
	Situation.bHelpless = Situation.bAlive && FRules::IsHelpless(Combat->GetState());
	if (Situation.bAlive)
	{
		if (bWaits && !bEngaged) { bSees = false; }
		else { Sense(DeltaSeconds); }
		if ((Situation.bHelpless || HoldsBack()) && (Chosen || bCountering)) { EndTurn(0.5f); }
		if (!Situation.bHelpless)
		{
			UpdateGuard(DeltaSeconds);
			UpdateTurn(DeltaSeconds);
			UpdateThrow(DeltaSeconds);
		}
	}
	Situation.bEngaged = bEngaged;
	Situation.bSees = bSees;
	Situation.bRemembers = bRemembers;
	Situation.bHasTurn = Chosen != nullptr || bCountering;
	Situation.bFlanking = bFlanking;
	Situation.Distance = GetDistance();
	Facts = FSpectreTactics::Assess(Situation, GetBehaviour(), Facts);

	Combat->bFaceTarget = bEngaged || Current == ESpectreTactic::Watch;
	WatchForStandstill(DeltaSeconds);
}

void ASpectreEnemyController::StopThinking()
{
	Brain->StopLogic(TEXT("Test"));
}

void ASpectreEnemyController::WatchForStandstill(float DeltaTime)
{
	const uint8 Doing = static_cast<uint8>(Combat->GetState().Action);
	const bool bMayStand = !Combat->IsAlive() || !bEngaged || HoldsBack() || bWaits || IsOnErrand() || Body->IsHanging() || GetDistance() > StandstillRange;
	if (bMayStand || Doing != StoodDoing || FVector::Dist2D(GetLocation(), StoodAt) > 15.0)
	{
		StoodAt = GetLocation();
		StoodDoing = Doing;
		StoodFor = 0.f;
		return;
	}
	StoodFor += DeltaTime;
	if (StoodFor < StandstillSeconds) { return; }
	StoodFor = 0.f;
	++Wakings;
	UE_LOG(LogSpectre, Warning, TEXT("%s (%s) stood still in front of its opponent and is shaken awake: at %s, distance %.0f, action %d for %.1f s, tactic %d for %.1f s, sees %d, turn %d, started %d, countering %d, pause %.2f, guard %.2f, facts %x, tree %d, ticking %d, moving %d."),
		*Body->GetName(), *Combat->GetFighter().Data->DisplayName.ToString(), *GetLocation().ToCompactString(), GetDistance(), Doing, Combat->GetState().Time, static_cast<int32>(Current), TacticTime, bSees, Chosen != nullptr, bAttackStarted, bCountering,
		Pause, GuardFor, Facts, static_cast<int32>(Brain->GetStateTreeRunStatus()), Brain->IsComponentTickEnabled(), static_cast<int32>(Body->GetCharacterMovement()->MovementMode));
	GuardFor = 0.f;
	EndTurn(0.25f);
	Brain->RestartLogic();
}

void ASpectreEnemyController::UpdateGuard(float DeltaTime)
{
	const FSpectreBehaviour& Behaviour = GetBehaviour();
	GuardFor = FMath::Max(GuardFor - DeltaTime, 0.f);
	const bool bBusy = Combat->IsActing(EAction::Attacking);
	if (bEngaged && Opponent.IsValid() && !bBusy && Behaviour.BlockChance > 0.f && !bPassive)
	{
		const float TimeToStrike = FRules::GetTimeToStrike(Opponent->GetState(), Opponent->GetFighter());
		if (TimeToStrike > ThreatTime + 0.02f || TimeToStrike == MAX_flt) { bThreatJudged = false; }
		ThreatTime = TimeToStrike;
		const float Reach = Opponent->GetFighter().GetReach() + 190.f;
		const bool bAimedAtMe = GetDistance() < Reach && YawBetween(GetLocation() - Opponent->GetOwner()->GetActorLocation(), Opponent->GetOwner()->GetActorForwardVector()) < 55.f;
		if (!bThreatJudged && TimeToStrike < ReactionBeforeStrike && bAimedAtMe)
		{
			// One decision per attack. Whoever is blocking already tends to stay behind the guard.
			bThreatJudged = true;
			if (FMath::FRand() < Behaviour.BlockChance + (GuardFor > 0.f ? 0.2f : 0.f)) { GuardFor = TimeToStrike + 0.55f; }
		}

		// An elite does not let itself be pinned down (GDD 4.3).
		if (Behaviour.CounterAfterBlocks > 0 && Combat->GetState().BlocksInARow >= Behaviour.CounterAfterBlocks && !Behaviour.CounterMove.IsNone())
		{
			Combat->SetGuard(false);
			if (Combat->StartAttack(Behaviour.CounterMove))
			{
				GuardFor = 0.f;
				bCountering = true;
				bAttackStarted = true;
				bFollowUpDecided = false;
				AttackMove = Behaviour.CounterMove;
				AttackFor = 0.f;
			}
		}
	}
	Combat->SetGuard(GuardFor > 0.f && !Combat->IsActing(EAction::Attacking));
}

bool ASpectreEnemyController::IsOnErrand() const
{
	return Errand.IsValid() && !bWaits && DisturbedFor <= 0.f && !Chosen && !bCountering;
}

bool ASpectreEnemyController::HoldsBack() const
{
	const APawn* Other = Opponent.IsValid() ? Cast<APawn>(Opponent->GetOwner()) : nullptr;
	const ASpectrePlayerController* Player = Other ? Cast<ASpectrePlayerController>(Other->GetController()) : nullptr;
	return bPassive || (Player && Player->GetControlMode() != ESpectreControlMode::Exploration);
}

bool ASpectreEnemyController::IsAtErrand() const
{
	return IsOnErrand() && Combat && Combat->IsAlive() && !FRules::IsHelpless(Combat->GetState()) && FVector::Dist2D(Errand->GetActorLocation(), GetLocation()) < ErrandReach;
}

void ASpectreEnemyController::UpdateThrow(float DeltaTime)
{
	const FSpectreCombatantData& Data = *Combat->GetFighter().Data;
	ThrowIn -= bEngaged && bSees ? DeltaTime : 0.f;
	const float Distance = GetDistance();
	if (Data.Throws == ESpectreGadgetKind::None || ThrowIn > 0.f || HoldsBack() || !Combat->IsActing(EAction::Ready) || !Opponent.IsValid() || Distance < 380.f || Distance > 1500.f)
	{
		return;
	}
	ThrowIn = Data.ThrowPause * FMath::FRandRange(0.8f, 1.2f);
	ASpectreGadget::Deploy(*Combat, Data.Throws, Opponent->GetOwner()->GetActorLocation() - GetLocation(), Opponent.Get());
}

void ASpectreEnemyController::UpdateTurn(float DeltaTime)
{
	const FSpectreBehaviour& Behaviour = GetBehaviour();
	Pause = FMath::Max(Pause - DeltaTime, 0.f);
	FlankTimer = FMath::Max(FlankTimer - DeltaTime, 0.f);
	const bool bFree = Combat->IsActing(EAction::Ready);
	DisturbedFor = GetDistance() < ErrandRoom ? DisturbedSeconds : FMath::Max(DisturbedFor - DeltaTime, 0.f);
	if (!bEngaged || !bSees || Chosen || bCountering || Pause > 0.f || !bFree || GuardFor > 0.f || HoldsBack() || !Opponent->IsAlive() || IsOnErrand())
	{
		return;
	}
	const FSpectreAttackOption* Option = FSpectreTactics::ChooseAttack(Behaviour, GetDistance(), Combat->GetHealthFraction(), Cooldowns, FMath::FRand());
	const FSpectreMove* Move = Option ? Combat->GetFighter().Moveset->Find(Option->MoveId) : nullptr;
	if (!Move)
	{
		// Nothing reaches from here. The StateTree moves it to its preferred distance in the meantime.
		Pause = 0.15f;
		return;
	}
	if (Subsystem->AcquireToken(*Combat, Move->Shots > 0))
	{
		Chosen = Option;
		AttackMove = Option->MoveId;
		bAttackStarted = false;
		bFollowUpDecided = false;
		bFlanking = false;
		AttackFor = 0.f;
	}
	else
	{
		// Someone else is attacking. Use the time.
		Pause = 0.3f;
		if (!bFlanking && FlankTimer <= 0.f)
		{
			FlankTimer = 4.f;
			bFlanking = FMath::FRand() < Behaviour.FlankChance;
		}
	}
}

void ASpectreEnemyController::EndTurn(float PauseScale)
{
	Subsystem->ReleaseToken(*Combat);
	Chosen = nullptr;
	bCountering = false;
	bAttackStarted = false;
	Pause = FSpectreTactics::ChoosePause(GetBehaviour(), Combat->GetFighter().Difficulty->Aggression, FMath::FRand()) * PauseScale;
}

// --- Tactics ---

bool ASpectreEnemyController::MayReconsider() const
{
	const bool bOut = FSpectreTactics::Has(Facts, ESpectreFact::Dead) || FSpectreTactics::Has(Facts, ESpectreFact::Helpless);
	return bOut || Current != ESpectreTactic::Attack || !(Chosen || bCountering);
}

void ASpectreEnemyController::BeginTactic(ESpectreTactic Tactic)
{
	Current = Tactic;
	TacticTime = 0.f;
	StuckFor = 0.f;
	PathTimer = 0.f;
	WaitTimer = 0.f;
	Path.Reset();
	if (Tactic == ESpectreTactic::Watch && Opponent.IsValid() && Combat)
	{
		Combat->SetAim(Opponent->GetOwner()->GetActorLocation() - GetLocation());
	}
	if (Tactic == ESpectreTactic::Patrol)
	{
		WaitTimer = FMath::FRandRange(1.f, 3.f);
		PatrolGoal = Home;
	}
}

bool ASpectreEnemyController::RunTactic(ESpectreTactic Tactic, float DeltaTime)
{
	if (!Body || !Combat || bPassive)
	{
		return true;
	}
	TacticTime += DeltaTime;
	const FSpectreBehaviour& Behaviour = GetBehaviour();
	bool bContinues = true;
	if (IsOnErrand() && Tactic != ESpectreTactic::Nothing)
	{
		WalkTo(Errand->GetActorLocation(), Behaviour.RunSpeed, ErrandReach * 0.7f, DeltaTime);
		Tactic = ESpectreTactic::Nothing;
	}
	switch (Tactic)
	{
	case ESpectreTactic::Nothing:
	case ESpectreTactic::Watch:
		break;
	case ESpectreTactic::Attack:
		bContinues = RunAttack(DeltaTime);
		break;
	case ESpectreTactic::Retreat:
		{
			const FVector Away = (GetLocation() - LastKnown).GetSafeNormal2D();
			// With its back to a wall it slips past instead.
			Steer(IsStuck() ? FVector(-Away.Y, Away.X, 0.f) * StrafeSide : Away, Behaviour.RunSpeed * 0.8f);
			if (StuckFor > 1.2f)
			{
				StrafeSide = -StrafeSide;
				StuckFor = 0.f;
			}
		}
		break;
	case ESpectreTactic::Flank:
		bContinues = RunFlank(DeltaTime);
		break;
	case ESpectreTactic::Approach:
		WalkTo(LastKnown, GetDistance() > Behaviour.MaxDistance + 150.f || !bSees ? Behaviour.RunSpeed : Behaviour.WalkSpeed, 60.f, DeltaTime);
		break;
	case ESpectreTactic::Strafe:
		RunStrafe(DeltaTime);
		break;
	case ESpectreTactic::Investigate:
		bContinues = RunInvestigate(DeltaTime);
		break;
	case ESpectreTactic::Patrol:
		RunPatrol(DeltaTime);
		break;
	}

	// Getting nowhere?
	const bool bWants = !WantedDirection.IsNearlyZero() && Combat->GetMoveScale() > 0.5f;
	const bool bMoves = Body->GetVelocity().Size2D() > WantedSpeed * 0.25f;
	StuckFor = bWants && !bMoves ? StuckFor + DeltaTime : FMath::Max(StuckFor - DeltaTime * 2.f, 0.f);
	return bContinues;
}

bool ASpectreEnemyController::RunAttack(float DeltaTime)
{
	if (!Opponent.IsValid() || !(Chosen || bCountering))
	{
		return false;
	}
	AttackFor += DeltaTime;
	if (!bAttackStarted)
	{
		const float Distance = GetDistance();
		if (AttackFor > 3.f || Distance < Chosen->MinRange * 0.8f)
		{
			EndTurn(0.25f);
			return false;
		}
		const FVector ToOpponent = Opponent->GetOwner()->GetActorLocation() - GetLocation();
		if (Distance > Chosen->MaxRange * 0.95f || !bSees)
		{
			WalkTo(LastKnown, GetBehaviour().RunSpeed, 40.f, DeltaTime);
		}
		else if (YawBetween(ToOpponent, Body->GetActorForwardVector()) < 25.f && Combat->StartAttack(Chosen->MoveId))
		{
			bAttackStarted = true;
			Cooldowns.Add(Chosen->MoveId, Chosen->Cooldown);
		}
		return true;
	}

	const FSpectreCombatState& State = Combat->GetState();
	if (State.Action != EAction::Attacking)
	{
		EndTurn();
		return false;
	}
	const FSpectreMove* Move = FRules::GetMove(State, Combat->GetFighter());
	if (Move && !Move->NextLight.IsNone() && !bFollowUpDecided && FRules::GetPhase(State, Combat->GetFighter()) >= Move->CancelFrom)
	{
		// One follow-up at most, and not into thin air.
		bFollowUpDecided = true;
		if (Opponent->IsAlive() && GetDistance() < Combat->GetFighter().GetReach() + 190.f && FMath::FRand() < FollowUpChance) { Combat->StartAttack(Move->NextLight); }
	}
	return true;
}

bool ASpectreEnemyController::RunFlank(float DeltaTime)
{
	if (!Opponent.IsValid() || !bFlanking)
	{
		return false;
	}
	const FVector Centre = Opponent->GetOwner()->GetActorLocation();
	const FVector Behind = -Opponent->GetOwner()->GetActorForwardVector().GetSafeNormal2D();
	const FVector Outwards = (GetLocation() - Centre).GetSafeNormal2D();
	const float Left = FMath::FindDeltaAngleDegrees(Yaw(Outwards), Yaw(Behind));
	if (FMath::Abs(Left) < 35.f || TacticTime > 3.5f || IsStuck())
	{
		bFlanking = false;
		return false;
	}
	// Along the circle around the opponent, on the shorter side.
	const FVector Next = Centre + FRotator(0.f, FMath::Clamp(Left, -40.f, 40.f), 0.f).RotateVector(Outwards) * GetBehaviour().MaxDistance * 0.9f;
	Steer(Next - GetLocation(), GetBehaviour().RunSpeed);
	return true;
}

void ASpectreEnemyController::RunStrafe(float DeltaTime)
{
	const FSpectreBehaviour& Behaviour = GetBehaviour();
	StrafeTimer -= DeltaTime;
	if (StrafeTimer <= 0.f || IsStuck())
	{
		StrafeSide = IsStuck() || FMath::RandBool() ? -StrafeSide : StrafeSide;
		StrafeTimer = FMath::FRandRange(1.2f, 2.8f);
		StuckFor = 0.f;
	}
	const FVector ToOpponent = (LastKnown - GetLocation()).GetSafeNormal2D();
	const float Middle = (Behaviour.MinDistance + Behaviour.MaxDistance) * 0.5f;
	const float HalfBand = FMath::Max((Behaviour.MaxDistance - Behaviour.MinDistance) * 0.5f, 1.f);
	const float Correction = FMath::Clamp((GetDistance() - Middle) / HalfBand, -1.5f, 1.5f);
	Steer(FVector(-ToOpponent.Y, ToOpponent.X, 0.f) * StrafeSide + ToOpponent * Correction, Behaviour.WalkSpeed);
}

bool ASpectreEnemyController::RunInvestigate(float DeltaTime)
{
	if (WaitTimer <= 0.f)
	{
		if (WalkTo(LastKnown, GetBehaviour().WalkSpeed * 1.3f, 90.f, DeltaTime) || StuckFor > 1.f || TacticTime > 14.f) { WaitTimer = 2.5f; }
		return true;
	}
	WaitTimer -= DeltaTime;
	if (WaitTimer <= 0.f)
	{
		// Nobody here.
		bRemembers = false;
		return false;
	}
	return true;
}

void ASpectreEnemyController::RunPatrol(float DeltaTime)
{
	if (const USpectreCombatComponent* Leader = FindLeader())
	{
		const FVector Centre = Leader->GetOwner()->GetActorLocation();
		const FRotator View(0.f, Leader->GetCharacter()->GetControlRotation().Yaw, 0.f);
		const FVector Right = View.RotateVector(FVector::RightVector);
		const FVector Goal = Centre + Right * (FVector::DotProduct(GetLocation() - Centre, Right) < 0.0 ? -FollowAside : FollowAside);
		const float Distance = FVector::Dist2D(Goal, GetLocation());
		bFollowing = Distance > (bFollowing ? 60.f : FollowSlack);
		// Beside the player there may be a wall. Close enough, then.
		if (bFollowing && !(IsStuck() && Distance < 400.f)) { WalkTo(Goal, Distance > 350.f ? GetBehaviour().RunSpeed : GetBehaviour().WalkSpeed, 50.f, DeltaTime); }
		return;
	}
	if (WaitTimer > 0.f)
	{
		WaitTimer -= DeltaTime;
		if (WaitTimer <= 0.f)
		{
			if (!Body->PatrolPoints.IsEmpty())
			{
				PatrolIndex = (PatrolIndex + 1) % Body->PatrolPoints.Num();
				PatrolGoal = Body->PatrolPoints[PatrolIndex];
			}
			else
			{
				PatrolGoal = Home + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(0.f, PatrolRadius);
			}
		}
		return;
	}
	if (WalkTo(PatrolGoal, GetBehaviour().WalkSpeed * 0.8f, 70.f, DeltaTime) || StuckFor > 1.f) { WaitTimer = FMath::FRandRange(1.5f, 4.f); }
}

// --- Legs ---

bool ASpectreEnemyController::WalkTo(const FVector& Goal, float Speed, float Tolerance, float DeltaTime)
{
	const FVector From = GetLocation();
	if (FVector::Dist2D(From, Goal) <= Tolerance && FMath::Abs(From.Z - Goal.Z) < 120.0)
	{
		return true;
	}
	PathTimer -= DeltaTime;
	if (PathTimer <= 0.f)
	{
		PathTimer = 0.4f;
		Path.Reset();
		const UCapsuleComponent* Capsule = Body->GetCapsuleComponent();
		// Above the height of a step.
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() * 0.9f, Capsule->GetScaledCapsuleHalfHeight() * 0.7f);
		const FVector Lift(0.f, 0.f, Capsule->GetScaledCapsuleHalfHeight() * 0.25f);
		// Doors move, but a closed one is as solid as a wall.
		FCollisionObjectQueryParams Solid(ECC_WorldStatic);
		Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
		bDirect = FMath::Abs(From.Z - Goal.Z) < 60.0
			&& !GetWorld()->SweepTestByObjectType(From + Lift, FVector(Goal.X, Goal.Y, From.Z) + Lift, FQuat::Identity, Solid, Shape);
		if (!bDirect)
		{
			UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			const UNavigationPath* Found = Navigation ? Navigation->FindPathToLocationSynchronously(GetWorld(), From, Goal, Body) : nullptr;
			if (Found && Found->IsValid() && Found->PathPoints.Num() > 1)
			{
				Path = Found->PathPoints;
				Path.RemoveAt(0);
			}
		}
	}
	while (Path.Num() > 1 && FVector::Dist2D(From, Path[0]) < 60.0) { Path.RemoveAt(0); }
	FVector Direction = ((Path.IsEmpty() ? Goal : Path[0]) - From).GetSafeNormal2D();
	if (bEngaged)
	{
		// People are not on any map. Round them, a little further every time, and to the other side.
		SinceDetour += DeltaTime;
		if (SinceDetour > 3.f) { Detours = 0; }
		if (IsStuck())
		{
			Detours = FMath::Min(Detours + 1, 4);
			DetourFor = 0.45f * Detours;
			DetourSide = -DetourSide;
			SinceDetour = 0.f;
			StuckFor = 0.f;
		}
		if (DetourFor > 0.f)
		{
			DetourFor -= DeltaTime;
			SinceDetour = 0.f;
			Direction = FRotator(0.f, 80.f * DetourSide, 0.f).RotateVector(Direction);
		}
	}
	Steer(Direction, Speed);
	return false;
}

void ASpectreEnemyController::Steer(FVector Direction, float Speed)
{
	Direction = Direction.GetSafeNormal2D();
	// Keeps a little room around its allies.
	for (const USpectreCombatComponent* Ally : Subsystem->GetFighters())
	{
		if (Ally != Combat && Ally->Team == Combat->Team && Ally->IsAlive())
		{
			const FVector Apart = GetLocation() - Ally->GetOwner()->GetActorLocation();
			const float Distance = Apart.Size2D();
			if (Distance < 170.f) { Direction += Apart.GetSafeNormal2D() * (1.f - Distance / 170.f) * 1.2f; }
		}
	}
	WantedDirection = Direction.GetSafeNormal2D();
	WantedSpeed = Speed;
	const float Scale = Combat->GetMoveScale();
	Body->GetCharacterMovement()->MaxWalkSpeed = Speed * FMath::Max(Scale, 0.05f);
	if (Scale > 0.f) { Body->AddMovementInput(WantedDirection); }
}

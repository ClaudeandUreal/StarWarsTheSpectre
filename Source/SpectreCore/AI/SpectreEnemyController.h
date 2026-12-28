// Star Wars: The Spectre - the senses, memory and legs of an enemy. ST_Enemy decides what it does with them.

#pragma once

#include "AI/SpectreTactics.h"
#include "AIController.h"
#include "CoreMinimal.h"
#include "SpectreEnemyController.generated.h"

class ASpectreEnemyCharacter;
class UStateTreeAIComponent;
class USpectreCombatComponent;
class USpectreCombatSubsystem;
struct FSpectreImpact;

UCLASS()
class SPECTRECORE_API ASpectreEnemyController : public AAIController
{
	GENERATED_BODY()

public:
	ASpectreEnemyController();

	virtual void Tick(float DeltaSeconds) override;

	/** For the StateTree: see FSpectreFactCondition and FSpectreTacticTask. */
	uint32 GetFacts() const { return Facts; }
	void BeginTactic(ESpectreTactic Tactic);
	/** Returns false once there is nothing left to do. */
	bool RunTactic(ESpectreTactic Tactic, float DeltaTime);
	/** False while an attack is under way that only a hit may interrupt. */
	bool MayReconsider() const;

	/** Learns of an opponent, from an ally or an encounter. */
	void Engage(USpectreCombatComponent& Opponent, float Delay = 0.f);

	ESpectreTactic GetTactic() const { return Current; }
	USpectreCombatComponent* GetOpponent() const { return Opponent.Get(); }
	bool IsEngaged() const { return bEngaged; }

	/** Tests hold an enemy still to look at one thing at a time. */
	bool bPassive = false;
	/** Companions wait for somebody else to begin, or nobody could sneak past anybody with them. */
	bool bWaits = false;
	/** Something it would rather get to than fight: the player has to come close, or hit it, to be noticed. */
	TWeakObjectPtr<AActor> Errand;
	/** How often this one had to be shaken awake. Never, one hopes. */
	int32 GetWakings() const { return Wakings; }
	/** Tests only: what happens if the tree that moves the legs stops. */
	void StopThinking();
	/** Standing at its errand with nobody bothering it. */
	bool IsAtErrand() const;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	/** Nobody stands in front of an opponent for ever: a fight that waits for this one could not end. */
	void WatchForStandstill(float DeltaTime);
	FVector StoodAt = FVector::ZeroVector;
	uint8 StoodDoing = 0;
	float StoodFor = 0.f;
	int32 Wakings = 0;

	void Sense(float DeltaTime);
	USpectreCombatComponent* FindOpponent() const;
	/** The player, for allies. */
	const USpectreCombatComponent* FindLeader() const;
	bool CanSee(const USpectreCombatComponent& Other, bool bWholeCircle) const;
	void UpdateGuard(float DeltaTime);
	void UpdateTurn(float DeltaTime);
	void HandleImpact(const FSpectreImpact& Impact);

	bool RunAttack(float DeltaTime);
	bool RunFlank(float DeltaTime);
	bool RunInvestigate(float DeltaTime);
	void RunPatrol(float DeltaTime);
	void RunStrafe(float DeltaTime);
	void UpdateThrow(float DeltaTime);
	bool IsOnErrand() const;
	/** Nobody strikes at somebody who is in the middle of a conversation or a cinematic, with their weapon put away. */
	bool HoldsBack() const;
	/** Ends its turn and rests. */
	void EndTurn(float PauseScale = 1.f);

	/** Walks straight if nothing is in the way, along the navigation mesh otherwise. Returns true on arrival. */
	bool WalkTo(const FVector& Goal, float Speed, float Tolerance, float DeltaTime);
	void Steer(FVector Direction, float Speed);
	/** True after trying to move without getting anywhere. */
	bool IsStuck() const { return StuckFor > 0.35f; }

	FVector GetLocation() const;
	float GetDistance() const;
	const FSpectreBehaviour& GetBehaviour() const;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<UStateTreeAIComponent> Brain;

	UPROPERTY(Transient)
	TObjectPtr<ASpectreEnemyCharacter> Body;

	UPROPERTY(Transient)
	TObjectPtr<USpectreCombatComponent> Combat;

	UPROPERTY(Transient)
	TObjectPtr<USpectreCombatSubsystem> Subsystem;

	TWeakObjectPtr<USpectreCombatComponent> Opponent;
	uint32 Facts = 0;
	ESpectreTactic Current = ESpectreTactic::Nothing;

	// Senses and memory.
	bool bEngaged = false;
	bool bSees = false;
	bool bRemembers = false;
	float SenseTimer = 0.f;
	float SeenFor = 0.f;
	float UnseenFor = 0.f;
	float EngageDelay = -1.f;
	/** Answers somebody else's call. */
	bool bCalled = false;
	FVector LastKnown = FVector::ZeroVector;
	FVector Home = FVector::ZeroVector;

	// Attacks.
	const FSpectreAttackOption* Chosen = nullptr;
	FName AttackMove;
	bool bAttackStarted = false;
	bool bFollowUpDecided = false;
	bool bCountering = false;
	float AttackFor = 0.f;
	float Pause = 0.f;
	float ThrowIn = 4.f;
	/** Too busy defending itself to run errands. */
	float DisturbedFor = 0.f;
	TMap<FName, float> Cooldowns;

	// Defence.
	float GuardFor = 0.f;
	float ThreatTime = MAX_flt;
	bool bThreatJudged = false;

	// Movement.
	bool bFollowing = false;
	bool bFlanking = false;
	float FlankTimer = 0.f;
	float TacticTime = 0.f;
	float StrafeSide = 1.f;
	float StrafeTimer = 0.f;
	float WaitTimer = 0.f;
	int32 PatrolIndex = 0;
	FVector PatrolGoal = FVector::ZeroVector;
	float StuckFor = 0.f;
	/** Steps to the side while something that no path knows of is in the way. */
	float DetourFor = 0.f;
	float DetourSide = 1.f;
	int32 Detours = 0;
	float SinceDetour = 0.f;
	float PathTimer = 0.f;
	bool bDirect = true;
	TArray<FVector> Path;
	FVector WantedDirection = FVector::ZeroVector;
	float WantedSpeed = 0.f;
};

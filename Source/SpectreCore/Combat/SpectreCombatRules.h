// Star Wars: The Spectre - the rules of a fight (GDD 5.6).

#pragma once

#include "Combat/SpectreCombatTypes.h"
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/** What a fighter is doing. Exactly one at a time. */
enum class ESpectreCombatAction : uint8
{
	/** Free to move and act. */
	Ready,
	Attacking,
	Blocking,
	/** Just turned a strike aside. */
	Parrying,
	Dodging,
	UsingForce,
	/** Interrupted by a hit. */
	Flinching,
	/** Own strike was parried. */
	Recoiling,
	GuardBroken,
	/** Posture is gone: open to a finisher. */
	Broken,
	/** Thrown by the Force. Ends on landing. */
	Airborne,
	Down,
	Finishing,
	/** On the receiving end of a finisher. */
	Finished,
	Dead
};

enum class ESpectreCombatRequest : uint8
{
	None,
	Light,
	Heavy,
	Dodge,
	Ability
};

/** The parts of the data that describe one fighter. Constant during a fight. */
struct SPECTRECORE_API FSpectreFighter
{
	const FSpectreCombatantData* Data = nullptr;
	const FSpectreMoveset* Moveset = nullptr;
	const FSpectreCombatTuning* Tuning = nullptr;
	const FSpectreDifficultyData* Difficulty = nullptr;
	TArray<const FSpectreAbilityData*> Abilities;
	/** Difficulty applies to the player only, never to companions fighting each other or to enemies. */
	bool bPlayer = false;

	/** Filled in by Wear: a fighter with an outfit has data of their own. */
	TSharedPtr<FSpectreCombatantData> OwnData;
	TSharedPtr<FSpectreMoveset> OwnMoveset;
	/** Call after everything else is set. Movesets is where the outfit's moveset is looked up. */
	void Wear(const FSpectreOutfit& Outfit, const TMap<FName, FSpectreMoveset>& Movesets);

	bool IsValid() const { return Data && Moveset && Tuning && Difficulty; }
	const FSpectreAttributes& Attributes() const { return Data->Attributes; }
	const FSpectreAbilityData* FindAbility(FName AbilityId) const;
	float GetReach() const { return Moveset->BladeLength * Data->GetScale(); }
};

/** Everything that changes during a fight. Plain data, so a whole fight can be tested without a level. */
struct SPECTRECORE_API FSpectreCombatState
{
	float Health = 0.f;
	float Guard = 0.f;
	float Focus = 0.f;
	float Posture = 0.f;
	/** Of a blaster. */
	float Heat = 0.f;
	float HeatDelay = 0.f;
	bool bOverheated = false;
	/** Seconds a stim shot still lasts. */
	float Boost = 0.f;

	/** Weapon in hand. Without it nothing but dodging is possible. */
	bool bArmed = true;

	ESpectreCombatAction Action = ESpectreCombatAction::Ready;
	/** The move being played, or None while ready or blocking. */
	FName MoveId;
	/** Seconds since the action began, at the action's own speed. */
	float Time = 0.f;
	float Speed = 1.f;
	/** The pose the body was in when the action began. */
	FSpectrePose From;

	/** The guard button, or an enemy's decision to defend. */
	bool bWantsGuard = false;
	/** This raising of the guard can still parry. It stays up for that even if the button was only tapped. */
	bool bParryArmed = false;
	/** In a conversation or a cinematic: whatever was already on its way goes past. */
	bool bSheltered = false;
	float GuardPressedAgo = MAX_flt;
	float ParryLockout = 0.f;
	float ParryGrace = 0.f;
	float RiposteTime = 0.f;

	float GuardDelay = 0.f;
	float PostureDelay = 0.f;

	ESpectreCombatRequest Buffered = ESpectreCombatRequest::None;
	FName BufferedAbility;
	bool bBufferedSprint = false;
	float BufferedAgo = 0.f;

	FName AbilityId;
	TMap<FName, float> Cooldowns;

	/** Blocked strikes since the last time this fighter was hit or attacked. */
	int32 BlocksInARow = 0;
	bool bKnockdown = false;

	/** Where the last blocked strike met the guard, in pose space. */
	FVector Contact = FVector::ZeroVector;
	float ContactAgo = MAX_flt;

	/** The phase at which a guard stopped the current strike, or 0. The weapon stays there until the strike is over. */
	float StoppedAt = 0.f;

	/** Whoever the current strike has already hit. */
	TArray<uint32> Struck;

	bool IsAlive() const { return Action != ESpectreCombatAction::Dead; }
};

struct FSpectreStrike
{
	/** From an ally of the player: it brings an opponent to the edge and leaves the last blow to the player. */
	bool bLeavesLastBlow = false;
	ESpectreStrikeKind Kind = ESpectreStrikeKind::Normal;
	/** Health, before armour and difficulty. */
	float Damage = 0.f;
	float GuardDamage = 0.f;
	float PostureDamage = 0.f;
	float Stagger = 0.f;
	bool bRanged = false;
};

/** Where a strike comes from, seen by whoever it hits. */
struct FSpectreHitContext
{
	/** Degrees between the defender's facing and the attacker. 0 is straight ahead. */
	float Angle = 0.f;
	/** In the defender's pose space. */
	FVector Contact = FVector(50.f, 0.f, 20.f);
};

enum class ESpectreHitOutcome : uint8
{
	/** Dodged, or the defender cannot be hit right now. */
	Avoided,
	Parried,
	Blocked,
	GuardBroken,
	Hit,
	Killed
};

struct FSpectreHitResult
{
	ESpectreHitOutcome Outcome = ESpectreHitOutcome::Avoided;
	/** Health the defender lost. */
	float Damage = 0.f;
	/** Someone's posture gave way: the attacker's after a parry, the defender's otherwise. */
	bool bPostureBroken = false;
	/** The defender was stopped in the middle of something. */
	bool bInterrupted = false;
};

struct FSpectreForceResult
{
	bool bAffected = false;
	bool bKilled = false;
	float Damage = 0.f;
	/** Multiplies the ability's impulse for this target. */
	float Throw = 0.f;
	bool bPostureBroken = false;
	bool bGuardBroken = false;
};

enum class ESpectreRequestResult : uint8
{
	Started,
	/** Remembered for a moment and started as soon as the current action allows. */
	Buffered,
	NotEnoughFocus,
	OnCooldown,
	/** Not possible at all: unknown, unarmed or dead. */
	Refused
};

enum class ESpectreCombatEventType : uint8
{
	/** Any move: an attack, a dodge, a gesture or a reaction. */
	MoveStarted,
	StrikeBegan,
	StrikeEnded,
	/** Fire one bolt now. */
	ShotFired,
	/** Apply the ability now. */
	ForceReleased,
	/** The finisher lands now. */
	FinisherStruck,
	ParryReady,
	/** Back on its feet with some posture restored. */
	Recovered
};

struct FSpectreCombatEvent
{
	ESpectreCombatEventType Type;
	/** The move or ability. */
	FName Id;
};

/**
 * Pure functions on FSpectreCombatState. Components, AI and tests all go through here, so a rule such as "a broken guard
 * leaves you open" holds for every fighter in the game.
 */
struct SPECTRECORE_API FSpectreCombatRules
{
	static FSpectreCombatState MakeState(const FSpectreFighter& Fighter);

	// --- Requests. Pressing a button a little early is fine: it is remembered for Tuning.InputBuffer seconds. ---

	static ESpectreRequestResult RequestAttack(FSpectreCombatState& State, const FSpectreFighter& Fighter, bool bHeavy, bool bSprinting = false);
	static ESpectreRequestResult RequestDodge(FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static ESpectreRequestResult RequestAbility(FSpectreCombatState& State, const FSpectreFighter& Fighter, FName AbilityId);
	static void SetGuard(FSpectreCombatState& State, const FSpectreFighter& Fighter, bool bWanted);
	/** Starts a named attack, for enemies that choose their own. */
	static bool StartAttack(FSpectreCombatState& State, const FSpectreFighter& Fighter, FName MoveId);

	// --- Time ---

	/** Moves the clock in small steps, so every window is as long at 30 frames per second as at 144. */
	static void Advance(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Seconds, TArray<FSpectreCombatEvent>& OutEvents);

	// --- Contact ---

	static FSpectreStrike MakeStrike(const FSpectreFighter& Attacker, const FSpectreMove& Move);

	/** Attacker is null for bolts, whose shooter is not in reach of a parry. */
	static FSpectreHitResult ResolveStrike(FSpectreCombatState* Attacker, const FSpectreFighter* AttackerFighter,
		FSpectreCombatState& Defender, const FSpectreFighter& DefenderFighter, const FSpectreStrike& Strike, const FSpectreHitContext& Context);

	static FSpectreForceResult ResolveAbility(const FSpectreFighter& User, FSpectreCombatState& Target, const FSpectreFighter& TargetFighter, const FSpectreAbilityData& Ability);

	/** Thrown into something solid. Returns the damage. */
	static float ResolveImpact(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Speed);
	static void Land(FSpectreCombatState& State, const FSpectreFighter& Fighter);
	/** Something in the level that hurts: no guard, no dodge, no flinching. Returns the damage done. */
	static float ResolveHazard(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Damage);

	static bool CanFinish(const FSpectreCombatState& Attacker, const FSpectreFighter& AttackerFighter, const FSpectreCombatState& Target, const FSpectreFighter& TargetFighter, float Distance);
	static bool StartFinisher(FSpectreCombatState& Attacker, const FSpectreFighter& AttackerFighter, FSpectreCombatState& Target, const FSpectreFighter& TargetFighter);
	/** Returns true if the target died. */
	static bool ResolveFinisher(FSpectreCombatState& Attacker, const FSpectreFighter& AttackerFighter, FSpectreCombatState& Target, const FSpectreFighter& TargetFighter);

	// --- Questions ---

	static const FSpectreMove* GetMove(const FSpectreCombatState& State, const FSpectreFighter& Fighter) { return Fighter.Moveset->Find(State.MoveId); }
	/** 0 to 3, see FSpectrePoseKey::At. */
	static float GetPhase(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static FSpectrePose GetPose(const FSpectreCombatState& State, const FSpectreFighter& Fighter);

	static bool IsStriking(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	/** Seconds until the current attack can hit, or MAX_flt if none is coming. */
	static float GetTimeToStrike(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static bool IsParryOpen(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static bool IsInvulnerable(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	/** Cannot act: staggered, broken, thrown, being finished or dead. */
	static bool IsHelpless(const FSpectreCombatState& State);
	static bool CanInterrupt(const FSpectreCombatState& State, const FSpectreFighter& Fighter, ESpectreCombatRequest Request);
	/** Part of normal walking speed that the current action allows. */
	static float GetMoveScale(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static float GetStaggerResistance(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static float GetParryWindow(const FSpectreFighter& Fighter);
	/** The states of GDD 16.2, for AI, interface and effects. */
	static FGameplayTagContainer GetTags(const FSpectreCombatState& State, const FSpectreFighter& Fighter);

private:
	static void Begin(FSpectreCombatState& State, const FSpectreFighter& Fighter, ESpectreCombatAction Action, FName MoveId);
	static bool TryStart(FSpectreCombatState& State, const FSpectreFighter& Fighter, ESpectreCombatRequest Request, FName AbilityId, bool bSprinting);
	static ESpectreRequestResult Ask(FSpectreCombatState& State, const FSpectreFighter& Fighter, ESpectreCombatRequest Request, FName AbilityId, bool bSprinting);
	/** Holds the button, or has tapped it and can still parry. */
	static bool KeepsGuardUp(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static float GetActionLength(const FSpectreCombatState& State, const FSpectreFighter& Fighter);
	static void Step(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Seconds, TArray<FSpectreCombatEvent>& OutEvents);
	/** Returns true if the posture gave way. */
	static bool AddPosture(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Amount);
	/** Returns true if the guard gave way. */
	static bool SpendGuard(FSpectreCombatState& State, const FSpectreFighter& Fighter, float Amount);
};

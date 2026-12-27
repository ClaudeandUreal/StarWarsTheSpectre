// Star Wars: The Spectre - a fighter in the world: runs the combat rules and moves the body and blade.

#pragma once

#include "Combat/SpectreCombatRules.h"
#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SpectreCombatComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;
class USpectreCombatLibrary;
class USpectreCombatSubsystem;

UENUM(BlueprintType)
enum class ESpectreTeam : uint8
{
	Heroes,
	Enemies
};

DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreFighterEvent, const FSpectreCombatEvent&);
DECLARE_MULTICAST_DELEGATE(FSpectreFighterChanged);

/**
 * Connects FSpectreCombatRules to a character. It ticks after the character's movement, advances the rules in steps of at
 * most 1/120 second, and during a strike sweeps the blade the player is about to see - so what looks like a hit is a hit,
 * at any frame rate.
 */
UCLASS(ClassGroup = "Spectre", meta = (BlueprintSpawnableComponent))
class SPECTRECORE_API USpectreCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpectreCombatComponent();

	/** A file in Combat/Combatants, for example "PirateBlade". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Combat")
	FName CombatantId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Combat")
	ESpectreTeam Team = ESpectreTeam::Enemies;

	/** Turns towards the target while standing and walking, not only while attacking. */
	bool bFaceTarget = false;
	/** Upside down under a ceiling. */
	bool bHanging = false;

	/** Loads the fighter's data and starts it at full health. Returns false if the data does not exist. */
	bool Setup(FName InCombatantId, bool bArmed, const FSpectreOutfit* InOutfit = nullptr);
	/** Changes weapon or armour in the middle of things: health, guard and focus stay as they are. Only between moves. */
	bool Swap(FName InCombatantId, const FSpectreOutfit& InOutfit);
	/** Whether Swap would do anything now. */
	bool CanSwap() const { return IsReady() && State.Action == ESpectreCombatAction::Ready; }
	/** Full health, on its feet. */
	void Restore();

	// --- What a fighter can do ---

	ESpectreRequestResult RequestAttack(bool bHeavy, bool bSprinting = false);
	/** Direction is in world space. Zero steps back. */
	ESpectreRequestResult RequestDodge(const FVector& Direction);
	ESpectreRequestResult RequestAbility(FName AbilityId);
	void SetGuard(bool bWanted);
	bool StartAttack(FName MoveId);
	void SetArmed(bool bArmed);
	/** Finishes the nearest exposed opponent in reach. Returns false if there is none. */
	bool TryFinisher();
	/** The opponent TryFinisher would pick. */
	USpectreCombatComponent* FindFinisherTarget() const;

	/** Whom attacks turn and step towards. */
	void SetTarget(USpectreCombatComponent* NewTarget) { Target = NewTarget; }
	USpectreCombatComponent* GetTarget() const { return Target.Get(); }
	/** Where attacks and Force powers go without a target. Horizontal, in world space. */
	void SetAim(const FVector& Direction) { Aim = Direction.GetSafeNormal2D(); }

	// --- What happens to it ---

	/** Thrown by the Force or an explosion. Only takes effect while the rules say Airborne. */
	void Throw(const FVector& Velocity);
	/** Movement ran into something. */
	void HandleBlocked(const FHitResult& Hit);
	void HandleLanded();
	/** Freezes the fighter for a moment to give a hit weight. */
	void AddHitStop(float Seconds);
	/** Fire, current, a trapped floor. Returns the damage done. */
	float Burn(float Damage);
	void Heal(float Amount);
	/** The rules changed this fighter from outside its own tick. */
	void HandleStruck();

	// --- State ---

	bool IsReady() const { return Fighter.IsValid(); }
	const FSpectreFighter& GetFighter() const { return Fighter; }
	const FSpectreCombatState& GetState() const { return State; }
	FSpectreCombatState& EditState() { return State; }
	bool IsAlive() const { return IsReady() && State.IsAlive(); }
	bool IsActing(ESpectreCombatAction Action) const { return State.Action == Action; }
	float GetHealthFraction() const { return IsReady() ? State.Health / Fighter.Attributes().MaxHealth : 0.f; }
	bool IsHostileTo(const USpectreCombatComponent& Other) const { return Other.Team != Team; }

	/** Part of normal speed the current action allows. */
	float GetMoveScale() const { return IsReady() ? FSpectreCombatRules::GetMoveScale(State, Fighter) : 1.f; }

	// --- Body ---

	ACharacter* GetCharacter() const { return Character; }
	/** From pose space, in centimetres of the reference body, to the world. Does not include the pose's tilt. */
	FTransform GetPoseSpace() const;
	/** The pose to show now, with everything the situation adds to it. */
	const FSpectrePose& GetPose() const { return Pose; }
	/** The hand and the tip of the weapon in the world. */
	void GetBlade(FVector& OutBase, FVector& OutTip) const { OutBase = BladeBase; OutTip = BladeTip; }
	/** The blade in the other hand, or out of the other end of the hilt. Returns false if there is none. */
	bool GetSecondBlade(FVector& OutBase, FVector& OutTip) const;
	/** The middle of the upper body: what others aim at. */
	FVector GetChestLocation() const;
	float GetBodyRadius() const;

	/** Positions of the blade during the current strike, oldest first, for the trail behind it. */
	struct FTrailPoint
	{
		FVector Base;
		FVector Tip;
		float Age = 0.f;
	};
	const TArray<FTrailPoint>& GetTrail() const { return Trail; }
	/** The same for the second blade, if there is one. */
	const TArray<FTrailPoint>& GetSecondTrail() const { return SecondTrail; }

	/** Applies a pose's tilt and moves a point from pose space to the world. */
	static FVector ToWorld(const FTransform& Space, const FSpectrePose& Pose, const FVector& Point);

	FSpectreFighterEvent OnEvent;
	/** Health, action or weapon changed because of someone else. */
	FSpectreFighterChanged OnStruck;
	FSpectreFighterChanged OnDied;
	FSpectreFighterChanged OnArmedChanged;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void RefreshFighter();
	void HandleEvent(const FSpectreCombatEvent& Event);
	void UpdateFacing(float DeltaTime);
	void UpdatePose(const FTransform& Space);
	void UpdateLunge();
	void SweepStrike();
	void Fire(const FSpectreMove& Move);
	/** Moves the character along the ground, regardless of input. */
	void Slide(const FVector& Velocity, float Seconds);
	void StopSlide();
	void AnnounceDeath();
	/** From this fighter to its target, or along its aim. Horizontal. */
	FVector GetIntendedDirection() const;

	UPROPERTY(Transient)
	TObjectPtr<ACharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<USpectreCombatSubsystem> Subsystem;

	TWeakObjectPtr<USpectreCombatLibrary> Library;
	TWeakObjectPtr<USpectreCombatComponent> Target;
	/** The other half of a finisher. */
	TWeakObjectPtr<USpectreCombatComponent> FinisherTarget;

	FSpectreFighter Fighter;
	FSpectreCombatState State;
	TArray<FSpectreCombatEvent> Events;

	FVector Aim = FVector::ForwardVector;
	FVector DodgeDirection = FVector::ForwardVector;
	FTransform PreviousSpace;
	FSpectrePose Pose;
	FVector BladeBase = FVector::ZeroVector;
	FVector BladeTip = FVector::ZeroVector;
	/** The second blade, while there is one. */
	FVector SecondBase = FVector::ZeroVector;
	FVector SecondTip = FVector::ZeroVector;
	TArray<FTrailPoint> Trail;
	TArray<FTrailPoint> SecondTrail;
	TOptional<FSpectreOutfit> Outfit;

	float HitStop = 0.f;
	/** Of the movement kind, blended in and out. */
	float CrouchAmount = 0.f;
	bool bLunged = false;
	bool bDeathAnnounced = false;
	bool bStruckLevel = false;
	/** One wall per throw. */
	bool bImpactPending = false;
	float AirborneTime = 0.f;
};

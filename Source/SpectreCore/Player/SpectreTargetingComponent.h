// Star Wars: The Spectre - lock-on, and the target of attacks without it (GDD 5.1).

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SpectreTargetingComponent.generated.h"

class ASpectreCharacter;
class USpectreCombatComponent;
class USpectreCombatSubsystem;

/**
 * Lock-on is a help, not a requirement: without it, attacks turn towards whoever the player is steering or looking at.
 */
UCLASS(ClassGroup = "Spectre")
class SPECTRECORE_API USpectreTargetingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpectreTargetingComponent();

	/** Locks on to the best target in view, or lets go. Without a target the camera moves behind the player. */
	void ToggleLock();
	void Lock(USpectreCombatComponent* NewTarget);
	/** Moves the lock to the next target on the left (-1) or right (1) of the screen. */
	void Switch(int32 Direction);
	USpectreCombatComponent* GetLocked() const;

	/** Whom an attack in this direction is meant for, or null. */
	USpectreCombatComponent* FindForAttack(const FVector& Direction, bool bRanged = false) const;
	/** The nearest opponent the guard should face, or null. */
	USpectreCombatComponent* FindThreat() const;

	/** Look input while locked on. A flick of the stick or mouse switches targets. */
	void HandleLook(FVector2D Look);

	/** Turns the player towards an opponent when attacking without lock-on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectre|Targeting")
	bool bAssistAim = true;

	/** Chooses the next target when the current one falls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectre|Targeting")
	bool bLockNextTarget = true;

	UPROPERTY(EditDefaultsOnly, Category = "Spectre|Targeting")
	float LockRange = 2000.f;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	USpectreCombatComponent* FindBest(float MaxAngle, float MaxDistance, const USpectreCombatComponent* Except) const;
	bool CanTarget(const USpectreCombatComponent& Other, float MaxDistance) const;

	UPROPERTY(Transient)
	TObjectPtr<ASpectreCharacter> Player;

	UPROPERTY(Transient)
	TObjectPtr<USpectreCombatSubsystem> Subsystem;

	TWeakObjectPtr<USpectreCombatComponent> Locked;
	float HiddenFor = 0.f;
	float Flick = 0.f;
	float SwitchPause = 0.f;
	/** Seconds left of moving the camera behind the player. */
	float Recentre = 0.f;
};

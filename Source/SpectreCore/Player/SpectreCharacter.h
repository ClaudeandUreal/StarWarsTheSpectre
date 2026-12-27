// Star Wars: The Spectre - the player character (GDD 5.1).

#pragma once

#include "CoreMinimal.h"
#include "Player/SpectreCharacterBase.h"
#include "SpectreCharacter.generated.h"

class UCameraComponent;
class USpectreInputConfig;
class USpectreInteractionComponent;
class USpectreTargetingComponent;
class USpectreWeaponComponent;
class USpringArmComponent;
struct FInputActionValue;
struct FSpectreImpact;

/**
 * Third-person movement: walk, jog, sprint, crouch, jump and dodge; a lightsaber, two Force powers and lock-on. The rules
 * of the fight are in USpectreCombatComponent - this class turns buttons and the camera into requests to it.
 */
UCLASS()
class SPECTRECORE_API ASpectreCharacter : public ASpectreCharacterBase
{
	GENERATED_BODY()

public:
	ASpectreCharacter(const FObjectInitializer& ObjectInitializer);

	/** Called by the controller, which owns the input assets. */
	void BindMovementInput(class UEnhancedInputComponent& Input, const USpectreInputConfig& Config);
	void BindCombatInput(class UEnhancedInputComponent& Input, const USpectreInputConfig& Config);

	/** Moves relative to the camera. X is right, Y is forward. */
	void ApplyMove(FVector2D Direction);
	void SetSprinting(bool bInSprinting);
	void ToggleWalk();
	void ToggleCrouch();

	// --- Combat ---

	/** Happens as soon as the current move allows it. */
	void SetWeaponDrawn(bool bDrawn);
	void Attack(bool bHeavy);
	void Guard(bool bRaised);
	void Dodge();
	void UseForce(FName AbilityId);
	/** Lets go of everything that is held down: used before menus and conversations. */
	void ReleaseControls();
	/** On its feet with full health, at a place. */
	void Revive(const FTransform& Where);
	/** Shakes the camera, from 0 to 1. */
	void AddShake(float Strength);

	USpectreInteractionComponent* GetInteraction() const { return Interaction; }
	USpectreTargetingComponent* GetTargeting() const { return Targeting; }
	USpectreWeaponComponent* GetWeapon() const { return Weapon; }

	/** The last Force power that could not be used, and when. The interface points it out. */
	FName GetRefusedAbility() const { return RefusedAbility; }
	float GetRefusedTime() const { return RefusedTime; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spectre|Movement")
	float WalkSpeed = 190.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spectre|Movement")
	float JogSpeed = 450.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spectre|Movement")
	float SprintSpeed = 720.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Spectre|Movement")
	float CrouchSpeed = 220.f;

	/** Accessibility: press once to sprint instead of holding (GDD 18). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectre|Movement")
	bool bSprintIsToggle = false;

	/** Accessibility: press once to raise the guard instead of holding (GDD 18). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectre|Combat")
	bool bGuardIsToggle = false;

	/** Accessibility: 0 turns camera shake off (GDD 18). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spectre|Camera", meta = (ClampMin = "0", ClampMax = "1"))
	float CameraShake = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleMoveEnded();
	void HandleLook(const FInputActionValue& Value);
	void HandleAttack() { Attack(false); }
	void HandleHeavyAttack() { Attack(true); }
	void HandleGuardStarted();
	void HandleGuardEnded();
	void HandleDraw();
	void HandlePush();
	void HandlePull();
	void HandleLockOn();
	void HandleSwitchTarget(const FInputActionValue& Value);
	void HandleImpact(const FSpectreImpact& Impact);
	/** With or without the lightsaber, as the story has it. */
	FName ChooseCombatant() const;
	void Equip(bool bDrawn);
	/** The crystal chosen at the workbench. */
	void UpdateBladeColour();
	void HandleStoryChanged();
	/** Where the player steers, in world space, or zero. */
	FVector GetSteering() const;
	FVector GetCameraDirection() const;
	void UpdateCombatStance();
	void UpdateCamera(float DeltaSeconds);
	void HandleJump();
	void HandleSprintStarted();
	void HandleSprintEnded();
	void UpdateSpeed();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Interaction", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpectreInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpectreWeaponComponent> Weapon;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Combat", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpectreTargetingComponent> Targeting;

	FVector2D MoveInput = FVector2D::ZeroVector;
	float Shake = 0.f;
	FName RefusedAbility;
	float RefusedTime = -10.f;
	/** From the calm camera to the one for fights, 0 to 1. */
	float FightView = 0.f;
	bool bWantsWeapon = false;
	bool bSprinting = false;
	bool bWalking = false;
};

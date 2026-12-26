// Star Wars: The Spectre - the player character (GDD 5.1).

#pragma once

#include "CoreMinimal.h"
#include "Player/SpectreCharacterBase.h"
#include "SpectreCharacter.generated.h"

class UCameraComponent;
class USpectreInputConfig;
class USpectreInteractionComponent;
class USpringArmComponent;
struct FInputActionValue;

/**
 * Third-person movement: walk, jog, sprint, crouch and jump. Dodge, mantle, lock-on and combat arrive with the combat
 * slice (GDD phase 2).
 */
UCLASS()
class SPECTRECORE_API ASpectreCharacter : public ASpectreCharacterBase
{
	GENERATED_BODY()

public:
	ASpectreCharacter(const FObjectInitializer& ObjectInitializer);

	/** Called by the controller, which owns the input assets. */
	void BindMovementInput(class UEnhancedInputComponent& Input, const USpectreInputConfig& Config);

	/** Moves relative to the camera. X is right, Y is forward. */
	void ApplyMove(FVector2D Direction);
	void SetSprinting(bool bInSprinting);
	void ToggleWalk();
	void ToggleCrouch();

	USpectreInteractionComponent* GetInteraction() const { return Interaction; }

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

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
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

	bool bSprinting = false;
	bool bWalking = false;
};

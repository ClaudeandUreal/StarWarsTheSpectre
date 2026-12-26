// Star Wars: The Spectre - the player character (GDD 5.1).

#include "Player/SpectreCharacter.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameInstance.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/SpectreInteractionComponent.h"
#include "Player/SpectreInputConfig.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreCast.h"

ASpectreCharacter::ASpectreCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	CharacterId = SpectreCharacters::Player;

	// The body turns towards movement; only the camera follows the controller.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 640.f, 0.f);
	Movement->MaxAcceleration = 2600.f;
	Movement->BrakingDecelerationWalking = 2200.f;
	Movement->GroundFriction = 8.f;
	Movement->GravityScale = 1.6f;
	Movement->JumpZVelocity = 640.f;
	Movement->AirControl = 0.35f;
	JumpMaxHoldTime = 0.12f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 380.f;
	CameraBoom->SocketOffset = FVector(0.f, 45.f, 55.f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;
	CameraBoom->CameraLagMaxDistance = 60.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	Interaction = CreateDefaultSubobject<USpectreInteractionComponent>(TEXT("Interaction"));

	UpdateSpeed();
}

void ASpectreCharacter::BeginPlay()
{
	Super::BeginPlay();
	UpdateSpeed();

	FTransform SavedTransform;
	FRotator SavedControlRotation;
	USpectreSaveSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>() : nullptr;
	if (Saves && Saves->ConsumePendingTransform(SavedTransform, SavedControlRotation))
	{
		TeleportTo(SavedTransform.GetLocation(), SavedTransform.Rotator());
		if (Controller)
		{
			Controller->SetControlRotation(SavedControlRotation);
		}
	}
}

void ASpectreCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// A toggled sprint ends when the player stops, so it never carries over into the next step.
	if (bSprinting && bSprintIsToggle && GetVelocity().IsNearlyZero(10.f))
	{
		SetSprinting(false);
	}
}

void ASpectreCharacter::BindMovementInput(UEnhancedInputComponent& Input, const USpectreInputConfig& Config)
{
	Input.BindAction(Config.Move, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
	Input.BindAction(Config.Look, ETriggerEvent::Triggered, this, &ThisClass::HandleLook);
	Input.BindAction(Config.Jump, ETriggerEvent::Started, this, &ThisClass::HandleJump);
	Input.BindAction(Config.Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input.BindAction(Config.Sprint, ETriggerEvent::Started, this, &ThisClass::HandleSprintStarted);
	Input.BindAction(Config.Sprint, ETriggerEvent::Completed, this, &ThisClass::HandleSprintEnded);
	Input.BindAction(Config.Sprint, ETriggerEvent::Canceled, this, &ThisClass::HandleSprintEnded);
	Input.BindAction(Config.Walk, ETriggerEvent::Started, this, &ThisClass::ToggleWalk);
	Input.BindAction(Config.Crouch, ETriggerEvent::Started, this, &ThisClass::ToggleCrouch);
}

void ASpectreCharacter::ApplyMove(FVector2D Direction)
{
	const FRotator Yaw(0.f, GetControlRotation().Yaw, 0.f);
	const FRotationMatrix Axes(Yaw);
	AddMovementInput(Axes.GetUnitAxis(EAxis::X), Direction.Y);
	AddMovementInput(Axes.GetUnitAxis(EAxis::Y), Direction.X);
}

void ASpectreCharacter::SetSprinting(bool bInSprinting)
{
	bSprinting = bInSprinting;
	if (bSprinting)
	{
		bWalking = false;
		UnCrouch();
	}
	UpdateSpeed();
}

void ASpectreCharacter::ToggleWalk()
{
	bWalking = !bWalking;
	UpdateSpeed();
}

void ASpectreCharacter::ToggleCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		SetSprinting(false);
		Crouch();
	}
}

void ASpectreCharacter::HandleMove(const FInputActionValue& Value)
{
	ApplyMove(Value.Get<FVector2D>());
}

void ASpectreCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Look = Value.Get<FVector2D>();
	AddControllerYawInput(Look.X);
	AddControllerPitchInput(Look.Y);
}

void ASpectreCharacter::HandleJump()
{
	// Standing up is what the player means by jumping while crouched.
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Jump();
	}
}

void ASpectreCharacter::HandleSprintStarted()
{
	SetSprinting(bSprintIsToggle ? !bSprinting : true);
}

void ASpectreCharacter::HandleSprintEnded()
{
	if (!bSprintIsToggle)
	{
		SetSprinting(false);
	}
}

void ASpectreCharacter::UpdateSpeed()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = bSprinting ? SprintSpeed : bWalking ? WalkSpeed : JogSpeed;
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;
}

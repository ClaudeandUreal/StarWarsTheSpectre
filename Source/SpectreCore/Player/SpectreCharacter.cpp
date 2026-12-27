// Star Wars: The Spectre - the player character (GDD 5.1).

#include "Player/SpectreCharacter.h"
#include "Armoury/SpectreArmourySubsystem.h"
#include "Camera/CameraComponent.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Combat/SpectreWeaponComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Interaction/SpectreInteractionComponent.h"
#include "Player/SpectreGameMode.h"
#include "Player/SpectreInputConfig.h"
#include "Player/SpectreTargetingComponent.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreCast.h"
#include "Story/SpectreGameplayTags.h"
#include "Story/SpectreStorySubsystem.h"

using EAction = ESpectreCombatAction;

namespace
{
	constexpr float ArmedSpeed = 420.f;
	constexpr float CameraDistance = 380.f;
	/** Further back in a fight, to see what comes from the side. */
	constexpr float FightDistance = 470.f;
	const FVector CameraOffset(0.f, 45.f, 55.f);
	/** Over the shoulder, so the player's own body does not hide the blade that is coming. */
	const FVector FightOffset(0.f, 85.f, 95.f);
	const FName ForcePush(TEXT("ForcePush"));
	const FName ForcePull(TEXT("ForcePull"));
}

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
	CameraBoom->TargetArmLength = CameraDistance;
	CameraBoom->SocketOffset = CameraOffset;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.f;
	CameraBoom->CameraLagMaxDistance = 60.f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	Interaction = CreateDefaultSubobject<USpectreInteractionComponent>(TEXT("Interaction"));

	Combat = CreateDefaultSubobject<USpectreCombatComponent>(TEXT("Combat"));
	Combat->CombatantId = SpectreCombatants::Player;
	Combat->Team = ESpectreTeam::Heroes;
	Weapon = CreateDefaultSubobject<USpectreWeaponComponent>(TEXT("Weapon"));
	Weapon->SetupAttachment(RootComponent);
	Targeting = CreateDefaultSubobject<USpectreTargetingComponent>(TEXT("Targeting"));

	UpdateSpeed();
}

void ASpectreCharacter::BeginPlay()
{
	Super::BeginPlay();
	UpdateSpeed();
	const ASpectreGameMode* GameMode = GetWorld()->GetAuthGameMode<ASpectreGameMode>();
	Equip(GameMode && GameMode->bStartsArmed);
	// The body is drawn from the pose, so it waits for this frame's.
	GetMesh()->AddTickPrerequisiteComponent(Combat);
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr)
	{
		Story->OnStoryChanged.AddUObject(this, &ThisClass::HandleStoryChanged);
	}
	if (USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this))
	{
		Fights->OnImpact.AddUObject(this, &ThisClass::HandleImpact);
	}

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

void ASpectreCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this))
	{
		Fights->OnImpact.RemoveAll(this);
	}
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr)
	{
		Story->OnStoryChanged.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

FName ASpectreCharacter::ChooseCombatant() const
{
	const USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr;
	return Story && Story->GetState().HasFlag(SpectreTags::Lightsaber_Confiscated) ? SpectreCombatants::PlayerUnarmed : SpectreCombatants::Player;
}

void ASpectreCharacter::Equip(bool bDrawn)
{
	bWantsWeapon = bDrawn;
	if (Combat->Setup(ChooseCombatant(), bDrawn))
	{
		Weapon->Build(*Combat);
		UpdateBladeColour();
		Combat->OnArmedChanged.Broadcast();
	}
}

void ASpectreCharacter::UpdateBladeColour()
{
	const USpectreArmourySubsystem* Armoury = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>() : nullptr;
	if (Armoury && Armoury->GetLightsaber().IsBuilt() && Combat->IsReady() && Combat->GetFighter().Data->Weapon == ESpectreWeapon::Lightsaber && Weapon->GetColour() != Armoury->GetBladeColour())
	{
		Weapon->SetColour(Armoury->GetBladeColour());
	}
}

void ASpectreCharacter::HandleStoryChanged()
{
	// The lightsaber was taken away, or came back.
	if (Combat->CombatantId != ChooseCombatant()) { Equip(false); }
	else { UpdateBladeColour(); }
}

void ASpectreCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateCombatStance();
	UpdateCamera(DeltaSeconds);

	// A toggled sprint ends when the player stops, so it never carries over into the next step.
	if (bSprinting && bSprintIsToggle && GetVelocity().IsNearlyZero(10.f))
	{
		SetSprinting(false);
	}
}

void ASpectreCharacter::BindMovementInput(UEnhancedInputComponent& Input, const USpectreInputConfig& Config)
{
	Input.BindAction(Config.Move, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
	Input.BindAction(Config.Move, ETriggerEvent::Completed, this, &ThisClass::HandleMoveEnded);
	Input.BindAction(Config.Move, ETriggerEvent::Canceled, this, &ThisClass::HandleMoveEnded);
	Input.BindAction(Config.Look, ETriggerEvent::Triggered, this, &ThisClass::HandleLook);
	Input.BindAction(Config.Jump, ETriggerEvent::Started, this, &ThisClass::HandleJump);
	Input.BindAction(Config.Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input.BindAction(Config.Sprint, ETriggerEvent::Started, this, &ThisClass::HandleSprintStarted);
	Input.BindAction(Config.Sprint, ETriggerEvent::Completed, this, &ThisClass::HandleSprintEnded);
	Input.BindAction(Config.Sprint, ETriggerEvent::Canceled, this, &ThisClass::HandleSprintEnded);
	Input.BindAction(Config.Walk, ETriggerEvent::Started, this, &ThisClass::ToggleWalk);
	Input.BindAction(Config.Crouch, ETriggerEvent::Started, this, &ThisClass::ToggleCrouch);
}

void ASpectreCharacter::BindCombatInput(UEnhancedInputComponent& Input, const USpectreInputConfig& Config)
{
	Input.BindAction(Config.DrawWeapon, ETriggerEvent::Started, this, &ThisClass::HandleDraw);
	Input.BindAction(Config.Attack, ETriggerEvent::Started, this, &ThisClass::HandleAttack);
	Input.BindAction(Config.HeavyAttack, ETriggerEvent::Started, this, &ThisClass::HandleHeavyAttack);
	Input.BindAction(Config.Guard, ETriggerEvent::Started, this, &ThisClass::HandleGuardStarted);
	Input.BindAction(Config.Guard, ETriggerEvent::Completed, this, &ThisClass::HandleGuardEnded);
	Input.BindAction(Config.Guard, ETriggerEvent::Canceled, this, &ThisClass::HandleGuardEnded);
	Input.BindAction(Config.Dodge, ETriggerEvent::Started, this, &ThisClass::Dodge);
	Input.BindAction(Config.ForcePush, ETriggerEvent::Started, this, &ThisClass::HandlePush);
	Input.BindAction(Config.ForcePull, ETriggerEvent::Started, this, &ThisClass::HandlePull);
	Input.BindAction(Config.LockOn, ETriggerEvent::Started, this, &ThisClass::HandleLockOn);
	Input.BindAction(Config.SwitchTarget, ETriggerEvent::Started, this, &ThisClass::HandleSwitchTarget);
}

void ASpectreCharacter::ApplyMove(FVector2D Direction)
{
	MoveInput = Direction;
	if (Combat->GetMoveScale() <= 0.f)
	{
		// The move being played decides where the body goes.
		return;
	}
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

void ASpectreCharacter::HandleMoveEnded()
{
	MoveInput = FVector2D::ZeroVector;
}

void ASpectreCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Look = Value.Get<FVector2D>();
	if (Targeting->GetLocked())
	{
		Targeting->HandleLook(Look);
		return;
	}
	AddControllerYawInput(Look.X);
	AddControllerPitchInput(Look.Y);
}

void ASpectreCharacter::HandleJump()
{
	if (Combat->GetState().Action != EAction::Ready)
	{
		return;
	}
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
	const float Jog = Combat->GetState().bArmed && Combat->bFaceTarget ? ArmedSpeed : JogSpeed;
	Movement->MaxWalkSpeed = (bSprinting ? SprintSpeed : bWalking ? WalkSpeed : Jog) * Combat->GetMoveScale();
	Movement->MaxWalkSpeedCrouched = CrouchSpeed;
}

// --- Combat ---

FVector ASpectreCharacter::GetSteering() const
{
	return FRotator(0.f, GetControlRotation().Yaw, 0.f).RotateVector(FVector(MoveInput.Y, MoveInput.X, 0.f)).GetSafeNormal();
}

FVector ASpectreCharacter::GetCameraDirection() const
{
	return FRotator(0.f, GetControlRotation().Yaw, 0.f).Vector();
}

void ASpectreCharacter::SetWeaponDrawn(bool bDrawn)
{
	bWantsWeapon = bDrawn;
	if (bDrawn) { UnCrouch(); }
	else { ReleaseControls(); }
	Combat->SetArmed(bDrawn);
}

void ASpectreCharacter::Attack(bool bHeavy)
{
	if (bIsCrouched) { UnCrouch(); }
	if (Combat->TryFinisher())
	{
		return;
	}
	// Steering says whom the player means; standing still, the camera does.
	const FVector Steering = GetSteering();
	const FVector Wanted = Steering.IsNearlyZero() ? GetCameraDirection() : Steering;
	Combat->SetTarget(Targeting->FindForAttack(Wanted));
	Combat->SetAim(Wanted);
	Combat->RequestAttack(bHeavy, bSprinting && GetVelocity().Size2D() > JogSpeed);
}

void ASpectreCharacter::Guard(bool bRaised)
{
	if (bRaised && bIsCrouched) { UnCrouch(); }
	Combat->SetGuard(bRaised && Combat->GetState().bArmed);
}

void ASpectreCharacter::Dodge()
{
	if (bIsCrouched) { UnCrouch(); }
	Combat->RequestDodge(GetSteering());
}

void ASpectreCharacter::UseForce(FName AbilityId)
{
	const FSpectreAbilityData* Ability = Combat->IsReady() ? Combat->GetFighter().FindAbility(AbilityId) : nullptr;
	const USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this);
	if (!Ability || !Fights)
	{
		return;
	}
	USpectreCombatComponent* Locked = Targeting->GetLocked();
	Combat->SetTarget(Locked ? Locked : Fights->FindForceTarget(*Combat, *Ability, GetCameraDirection()));
	Combat->SetAim(GetCameraDirection());
	const ESpectreRequestResult Result = Combat->RequestAbility(AbilityId);
	if (Result == ESpectreRequestResult::NotEnoughFocus || Result == ESpectreRequestResult::OnCooldown)
	{
		RefusedAbility = AbilityId;
		RefusedTime = GetWorld()->GetTimeSeconds();
	}
}

void ASpectreCharacter::ReleaseControls()
{
	SetSprinting(false);
	StopJumping();
	MoveInput = FVector2D::ZeroVector;
	Combat->SetGuard(false);
	Targeting->Lock(nullptr);
}

void ASpectreCharacter::Revive(const FTransform& Where)
{
	ReleaseControls();
	GetCharacterMovement()->StopMovementImmediately();
	TeleportTo(Where.GetLocation(), FRotator(0.f, Where.Rotator().Yaw, 0.f), false, true);
	if (Controller) { Controller->SetControlRotation(FRotator(-8.f, Where.Rotator().Yaw, 0.f)); }
	Combat->Restore();
}

void ASpectreCharacter::HandleGuardStarted()
{
	Guard(bGuardIsToggle ? !Combat->GetState().bWantsGuard : true);
}

void ASpectreCharacter::HandleGuardEnded()
{
	if (!bGuardIsToggle) { Guard(false); }
}

void ASpectreCharacter::HandleDraw()
{
	SetWeaponDrawn(!bWantsWeapon);
}

void ASpectreCharacter::HandlePush()
{
	UseForce(ForcePush);
}

void ASpectreCharacter::HandlePull()
{
	UseForce(ForcePull);
}

void ASpectreCharacter::HandleLockOn()
{
	Targeting->ToggleLock();
}

void ASpectreCharacter::HandleSwitchTarget(const FInputActionValue& Value)
{
	Targeting->Switch(Value.Get<float>() > 0.f ? 1 : -1);
}

void ASpectreCharacter::UpdateCombatStance()
{
	const FSpectreCombatState& State = Combat->GetState();
	if (State.bArmed != bWantsWeapon) { Combat->SetArmed(bWantsWeapon); }
	USpectreCombatComponent* Locked = Targeting->GetLocked();
	// A tap keeps the guard up a little longer than the button.
	const bool bGuarding = State.bWantsGuard || State.Action == EAction::Blocking;
	// Sprinting away from a locked target turns the back on it, as it should.
	Combat->bFaceTarget = State.bArmed && (bGuarding || (Locked && !bSprinting));
	const bool bFree = State.Action == EAction::Ready || State.Action == EAction::Blocking;
	if (bFree)
	{
		Combat->SetTarget(Locked ? Locked : bGuarding ? Targeting->FindThreat() : nullptr);
		Combat->SetAim(GetCameraDirection());
	}
	UpdateSpeed();
}

void ASpectreCharacter::AddShake(float Strength)
{
	Shake = FMath::Clamp(Shake + Strength, 0.f, 1.f);
}

void ASpectreCharacter::HandleImpact(const FSpectreImpact& Impact)
{
	if (Impact.Defender != Combat && Impact.Attacker != Combat)
	{
		return;
	}
	switch (Impact.Result.Outcome)
	{
	case ESpectreHitOutcome::Avoided: break;
	case ESpectreHitOutcome::Blocked: AddShake(0.12f); break;
	case ESpectreHitOutcome::Parried: AddShake(0.3f); break;
	default: AddShake(Impact.bFinisher || Impact.Defender == Combat ? 0.5f : Impact.Defender ? 0.18f : 0.f); break;
	}
}

void ASpectreCharacter::UpdateCamera(float DeltaSeconds)
{
	const bool bFighting = Combat->GetState().bArmed;
	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, bFighting ? FightDistance : CameraDistance, DeltaSeconds, 4.f);

	Shake = FMath::Max(Shake - DeltaSeconds * 2.2f, 0.f);
	const float Strength = Shake * Shake * CameraShake;
	const float Time = GetWorld()->GetTimeSeconds() * 26.f;
	FightView = FMath::FInterpTo(FightView, bFighting ? 1.f : 0.f, DeltaSeconds, 4.f);
	CameraBoom->SocketOffset = FMath::Lerp(CameraOffset, FightOffset, FightView) + FVector(0.f, FMath::PerlinNoise1D(Time) * 26.f, FMath::PerlinNoise1D(Time + 57.f) * 26.f) * Strength;
}

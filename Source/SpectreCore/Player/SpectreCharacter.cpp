// Star Wars: The Spectre - the player character (GDD 5.1).

#include "Player/SpectreCharacter.h"
#include "Armoury/SpectreArmourySubsystem.h"
#include "Camera/CameraComponent.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Combat/SpectreGadget.h"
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
#include "UI/SpectreHUD.h"
#include "Components/CapsuleComponent.h"

#define LOCTEXT_NAMESPACE "SpectreCharacter"

using EAction = ESpectreCombatAction;

namespace
{
	constexpr float ArmedSpeed = 420.f;
	constexpr float CameraDistance = 380.f;
	/** The highest edge the player can pull themselves up to. */
	constexpr float MantleHeight = 170.f;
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
	if (const USpectreStorySubsystem* Told = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr; Told && !Told->GetState().PlayerName.IsEmpty()) { ApplyAppearance(Told->GetState().Appearance); }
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

// --- What the player carries ---

TArray<ASpectreCharacter::EStance> ASpectreCharacter::GetStances() const
{
	const USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr;
	const USpectreArmourySubsystem* Armoury = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>() : nullptr;
	// Bare hands stand in for the lightsaber while it is gone.
	TArray<EStance> Stances = { EStance::Saber };
	const bool bTaken = Story && Story->GetState().HasFlag(SpectreTags::Lightsaber_Confiscated);
	if (Armoury && !bTaken && Armoury->HasOtherShape()) { Stances.Add(EStance::OtherShape); }
	if (Armoury && Armoury->GetBlaster()) { Stances.Add(EStance::Blaster); }
	return Stances;
}

FName ASpectreCharacter::ChooseCombatant() const
{
	if (Stance == EStance::Blaster)
	{
		return SpectreCombatants::PlayerRanged;
	}
	const USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr;
	return Story && Story->GetState().HasFlag(SpectreTags::Lightsaber_Confiscated) ? SpectreCombatants::PlayerUnarmed : SpectreCombatants::Player;
}

FSpectreOutfit ASpectreCharacter::ChooseOutfit() const
{
	const USpectreArmourySubsystem* Armoury = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>() : nullptr;
	if (!Armoury)
	{
		return FSpectreOutfit();
	}
	return Stance == EStance::Blaster ? Armoury->MakeBlasterOutfit()
		: ChooseCombatant() == SpectreCombatants::PlayerUnarmed ? Armoury->MakeOutfit() : Armoury->MakeSaberOutfit(Stance == EStance::OtherShape);
}

void ASpectreCharacter::Equip(bool bDrawn)
{
	bWantsWeapon = bDrawn;
	bLoadoutChanged = false;
	Worn = ChooseOutfit();
	if (Combat->Setup(ChooseCombatant(), bDrawn, &Worn))
	{
		Weapon->Build(*Combat);
		Combat->OnArmedChanged.Broadcast();
	}
}

void ASpectreCharacter::HandleStoryChanged()
{
	if (!GetStances().Contains(Stance)) { Stance = EStance::Saber; }
	const FName Wanted = ChooseCombatant();
	if (Combat->CombatantId != Wanted && (Combat->CombatantId == SpectreCombatants::PlayerUnarmed || Wanted == SpectreCombatants::PlayerUnarmed))
	{
		// The lightsaber was taken away, or came back.
		Equip(false);
		return;
	}
	bLoadoutChanged = true;
	UpdateLoadout();
}

void ASpectreCharacter::UpdateLoadout()
{
	if (!bLoadoutChanged || !Combat->CanSwap())
	{
		return;
	}
	bLoadoutChanged = false;
	const FSpectreOutfit Wanted = ChooseOutfit();
	if ((Combat->CombatantId != ChooseCombatant() || !(Worn == Wanted)) && Combat->Swap(ChooseCombatant(), Wanted))
	{
		Worn = Wanted;
		Weapon->Build(*Combat);
	}
}

void ASpectreCharacter::SwapWeapon()
{
	if (Occupation.IsValid()) { return; }
	const TArray<EStance> Stances = GetStances();
	if (Stances.Num() < 2)
	{
		Tell(LOCTEXT("NoOtherWeapon", "You carry no other weapon"));
		return;
	}
	Stance = Stances[(Stances.IndexOfByKey(Stance) + 1) % Stances.Num()];
	bLoadoutChanged = true;
	UpdateLoadout();
}

bool ASpectreCharacter::IsShooting() const
{
	return Combat->IsReady() && Combat->CombatantId == SpectreCombatants::PlayerRanged;
}

void ASpectreCharacter::UseItem()
{
	if (Occupation.IsValid()) { return; }
	USpectreArmourySubsystem* Armoury = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>() : nullptr;
	const FSpectreItemData* Item = Armoury ? Armoury->GetQuickItem() : nullptr;
	if (!Item || !Combat->IsAlive() || FSpectreCombatRules::IsHelpless(Combat->GetState()))
	{
		if (Combat->IsAlive() && !Item) { Tell(LOCTEXT("NothingToUse", "You carry nothing to use")); }
		return;
	}
	const FSpectreItemData Used = *Item;
	if (Used.Heals > 0.f && Combat->GetHealthFraction() >= 1.f)
	{
		Tell(LOCTEXT("NotHurt", "You are not hurt"));
		return;
	}
	if (Used.bCools && Combat->GetState().Heat <= 0.f)
	{
		Tell(LOCTEXT("NotHot", "Your blaster is cool already"));
		return;
	}
	if (Used.Gadget != ESpectreGadgetKind::None)
	{
		USpectreCombatComponent* Locked = Targeting->GetLocked();
		if (!ASpectreGadget::Deploy(*Combat, Used.Gadget, Locked ? Locked->GetOwner()->GetActorLocation() - GetActorLocation() : GetCameraDirection(), Locked ? Locked : Targeting->FindForAttack(GetCameraDirection(), true))) { return; }
	}
	Combat->Heal(Used.Heals);
	if (Used.BoostSeconds > 0.f) { Combat->EditState().Boost = Used.BoostSeconds; }
	if (Used.bCools)
	{
		Combat->EditState().Heat = 0.f;
		Combat->EditState().bOverheated = false;
	}
	Armoury->UseItem(Used.ItemId);
}

void ASpectreCharacter::NextItem()
{
	USpectreArmourySubsystem* Armoury = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreArmourySubsystem>() : nullptr;
	if (Armoury && !Armoury->NextQuickItem()) { Tell(LOCTEXT("NothingToUse", "You carry nothing to use")); }
}

void ASpectreCharacter::Tell(const FText& Notice) const
{
	const APlayerController* Viewer = Cast<APlayerController>(Controller);
	if (ASpectreHUD* Hud = Viewer ? Cast<ASpectreHUD>(Viewer->GetHUD()) : nullptr) { Hud->ShowNotice(Notice); }
}

void ASpectreCharacter::ApplyAppearance(const FSpectreAppearance& Appearance)
{
	Look.Skin = Appearance.SkinTone;
	Look.HairColour = Appearance.HairColour;
	Look.Hair = Appearance.CosmeticSlots.FindRef(TEXT("Hair"));
	const bool bBroad = Appearance.BodyId == TEXT("Broad");
	Look.Breadth = bBroad ? 1.12f : 0.95f;
	PlaceholderColour = Appearance.RobeColour;
	SkeletalBody = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(bBroad ? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple") : TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")));
	ApplyBody();
}

// --- Climbing (GDD 5.1) ---

bool ASpectreCharacter::TryMantle()
{
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Here = GetActorLocation();
	const float Feet = Here.Z - HalfHeight;
	const FVector Ahead = GetSteering().IsNearlyZero() ? GetActorForwardVector() : GetSteering();
	if (IsMantling() || bIsCrouched || Combat->GetState().Action != EAction::Ready)
	{
		return false;
	}
	FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	Solid.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Without(SCENE_QUERY_STAT(SpectreMantle), false, this);
	// Something in the way, and its top.
	FHitResult Wall;
	const FVector Low(Here.X, Here.Y, Feet + 50.f);
	if (!GetWorld()->SweepSingleByObjectType(Wall, Low, Low + Ahead * 85.0, FQuat::Identity, Solid, FCollisionShape::MakeSphere(12.f), Without) || Wall.ImpactNormal.Z > 0.5f)
	{
		return false;
	}
	const FVector Over = Wall.ImpactPoint + Ahead * 32.0;
	FHitResult Top;
	if (!GetWorld()->LineTraceSingleByObjectType(Top, FVector(Over.X, Over.Y, Feet + MantleHeight + 5.f), FVector(Over.X, Over.Y, Feet + 45.f), Solid, Without) || Top.bStartPenetrating || Top.ImpactNormal.Z < 0.75f)
	{
		return false;
	}
	// Room to rise, and room to stand.
	const FVector Goal = Top.ImpactPoint + FVector(0.f, 0.f, HalfHeight + 3.f);
	const FCollisionShape Body = FCollisionShape::MakeCapsule(Radius * 0.9f, HalfHeight * 0.95f);
	FHitResult Blocked;
	if (GetWorld()->OverlapAnyTestByObjectType(Goal, FQuat::Identity, Solid, Body, Without)
		|| GetWorld()->SweepSingleByObjectType(Blocked, Here, FVector(Here.X, Here.Y, FMath::Max(Goal.Z, Here.Z)), FQuat::Identity, Solid, FCollisionShape::MakeCapsule(Radius * 0.8f, HalfHeight * 0.9f), Without))
	{
		return false;
	}
	MantleFrom = Here;
	MantleTo = Goal;
	MantleSeconds = 0.28f + 0.0018f * (Goal.Z - Here.Z);
	MantleLeft = MantleSeconds;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	SetActorRotation(FRotator(0.f, Ahead.Rotation().Yaw, 0.f));
	return true;
}

void ASpectreCharacter::UpdateMantle(float DeltaSeconds)
{
	if (MantleLeft <= 0.f)
	{
		return;
	}
	MantleLeft = FMath::Max(MantleLeft - DeltaSeconds, 0.f);
	// Up first, then over the edge.
	const float Done = 1.f - MantleLeft / MantleSeconds;
	const float Up = FMath::SmoothStep(0.f, 0.7f, Done);
	const float Over = FMath::SmoothStep(0.45f, 1.f, Done);
	SetActorLocation(FVector(FMath::Lerp(MantleFrom.X, MantleTo.X, Over), FMath::Lerp(MantleFrom.Y, MantleTo.Y, Over), FMath::Lerp(MantleFrom.Z, MantleTo.Z, Up)));
	GetCharacterMovement()->Velocity = FVector::ZeroVector;
	if (MantleLeft <= 0.f) { GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
}

void ASpectreCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateMantle(DeltaSeconds);
	UpdateLoadout();
	// A blaster keeps firing while the trigger is held.
	if (bFiring && IsShooting() && !Combat->GetState().bOverheated && Combat->GetState().Buffered == ESpectreCombatRequest::None) { Attack(false); }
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
	Input.BindAction(Config.Attack, ETriggerEvent::Completed, this, &ThisClass::HandleAttackEnded);
	Input.BindAction(Config.Attack, ETriggerEvent::Canceled, this, &ThisClass::HandleAttackEnded);
	Input.BindAction(Config.SwapWeapon, ETriggerEvent::Started, this, &ThisClass::SwapWeapon);
	Input.BindAction(Config.UseItem, ETriggerEvent::Started, this, &ThisClass::UseItem);
	Input.BindAction(Config.NextItem, ETriggerEvent::Started, this, &ThisClass::NextItem);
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
	if (Combat->GetMoveScale() <= 0.f || IsMantling() || (Occupation.IsValid() && OccupiedPace <= 0.f))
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
	bSprinting = bInSprinting && !Occupation.IsValid();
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
	if (Occupation.IsValid()) { return; }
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
	const FVector2D Turn = Value.Get<FVector2D>();
	if (Targeting->GetLocked())
	{
		Targeting->HandleLook(Turn);
		return;
	}
	AddControllerYawInput(Turn.X);
	AddControllerPitchInput(Turn.Y);
}

void ASpectreCharacter::HandleJump()
{
	if (Occupation.IsValid()) { return; }
	if (Combat->GetState().Action != EAction::Ready)
	{
		return;
	}
	// Standing up is what the player means by jumping while crouched.
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else if (!TryMantle())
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
	Movement->MaxWalkSpeed = (bSprinting ? SprintSpeed : bWalking ? WalkSpeed : Jog) * Combat->GetMoveScale() * (Occupation.IsValid() ? OccupiedPace : 1.f);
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
	if (Occupation.IsValid()) { return; }
	if (bIsCrouched) { UnCrouch(); }
	if (Combat->TryFinisher())
	{
		return;
	}
	// Steering says whom the player means; standing still, the camera does.
	const FVector Steering = GetSteering();
	const FVector Wanted = Steering.IsNearlyZero() || IsShooting() ? GetCameraDirection() : Steering;
	Combat->SetTarget(Targeting->FindForAttack(Wanted, IsShooting()));
	Combat->SetAim(Wanted);
	Combat->RequestAttack(bHeavy, bSprinting && GetVelocity().Size2D() > JogSpeed);
}

void ASpectreCharacter::Guard(bool bRaised)
{
	if (bRaised && Occupation.IsValid()) { return; }
	if (bRaised && bIsCrouched) { UnCrouch(); }
	Combat->SetGuard(bRaised && Combat->GetState().bArmed);
}

void ASpectreCharacter::Dodge()
{
	if (Occupation.IsValid()) { return; }
	if (bIsCrouched) { UnCrouch(); }
	Combat->RequestDodge(GetSteering());
}

void ASpectreCharacter::UseForce(FName AbilityId)
{
	if (Occupation.IsValid()) { return; }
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
	bFiring = false;
	MoveInput = FVector2D::ZeroVector;
	Combat->SetGuard(false);
	Targeting->Lock(nullptr);
}

void ASpectreCharacter::Occupy(AActor* Thing, float Pace)
{
	if (Thing)
	{
		if (bIsCrouched) { UnCrouch(); }
		SetWeaponDrawn(false);
		if (Pace <= 0.f) { GetCharacterMovement()->StopMovementImmediately(); }
	}
	Occupation = Thing;
	OccupiedPace = Pace;
	bFiring = false;
	UpdateSpeed();
	Combat->OnArmedChanged.Broadcast();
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
	if (Occupation.IsValid()) { return; }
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
	if (Occupation.IsValid()) { return; }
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

#undef LOCTEXT_NAMESPACE

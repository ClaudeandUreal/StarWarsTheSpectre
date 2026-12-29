// Star Wars: The Spectre - an enemy, or an ally of the player. Which one is a matter of data: see Combat/Combatants.

#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreWeaponComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Player/SpectreFigureComponent.h"
#include "World/SpectreStageActors.h"

namespace
{
	/** Scrap lies around for a moment and is then cleared away. */
	constexpr float WreckSeconds = 7.f;
	/** Bodies closer to the camera than this fill the screen. */
	constexpr float CameraRoom = 85.f;
	/** How long somebody who gets away stays on one knee first. */
	constexpr float EscapeSeconds = 1.1f;
	constexpr float CreepSpeed = 330.f;
	constexpr float DropDistance = 260.f;
	/** Nobody can be waited out from the floor. */
	constexpr float LongestHang = 7.f;
}

ASpectreEnemyCharacter::ASpectreEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Combat = CreateDefaultSubobject<USpectreCombatComponent>(TEXT("Combat"));
	Combat->Team = ESpectreTeam::Enemies;
	Weapon = CreateDefaultSubobject<USpectreWeaponComponent>(TEXT("Weapon"));
	Weapon->SetupAttachment(RootComponent);

	// Droids are built from shapes even when the project has skeletal people.
	SkeletalBody = nullptr;
	FigureKind = ESpectreFigure::PirateDroid;

	// Whoever stands behind the player must not push the camera into the player's back. See StepOutOfPicture.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	bUseControllerRotationYaw = false;
	AIControllerClass = ASpectreEnemyController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 420.f, 0.f);
	Movement->MaxAcceleration = 1400.f;
	Movement->BrakingDecelerationWalking = 1600.f;
	// Nobody fights themselves off a ledge. The Force is another matter: it throws them, they do not walk.
	Movement->bCanWalkOffLedges = false;
}

void ASpectreEnemyCharacter::BeginPlay()
{
	if (Combat->Setup(CombatantId, true))
	{
		const FSpectreCombatantData& Data = *Combat->GetFighter().Data;
		const float Before = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		if (!Data.CharacterId.IsNone()) { CharacterId = Data.CharacterId; }
		Combat->Team = Data.bAlly ? ESpectreTeam::Heroes : ESpectreTeam::Enemies;
		FigureKind = Data.Figure;
		RiderId = Data.RiderId;
		PlaceholderColour = Data.BodyColour;
		if (FigureKind == ESpectreFigure::Person)
		{
			SkeletalBody = GetDefault<ASpectreCharacterBase>()->SkeletalBody;
			// The body is drawn from the pose, so it waits for this frame's.
			GetMesh()->AddTickPrerequisiteComponent(Combat);
		}
		GetCapsuleComponent()->SetCapsuleSize(38.f * Data.GetScale(), 92.f * Data.GetScale());
		AddActorWorldOffset(FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Before));
		LastHealth = Combat->GetState().Health;
		Combat->OnStruck.AddUObject(this, &ThisClass::HandleStruck);
		Combat->OnDied.AddUObject(this, &ThisClass::HandleDied);
		Weapon->Build(*Combat);
	}
	// Builds the figure, which has to know its kind by now.
	Super::BeginPlay();
}

void ASpectreEnemyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsHanging()) { Creep(DeltaSeconds); }
	StepOutOfPicture();
	if (GetRider()) { GetRider()->SetActorHiddenInGame(bOutOfPicture || IsHidden()); }
}

void ASpectreEnemyCharacter::Hang()
{
	HangTime = 0.f;
	Combat->bHanging = true;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	if (ASpectreEnemyController* Mind = Cast<ASpectreEnemyController>(GetController())) { Mind->bPassive = true; }
}

void ASpectreEnemyCharacter::Creep(float DeltaSeconds)
{
	const ASpectreEnemyController* Mind = Cast<ASpectreEnemyController>(GetController());
	if (Mind && Mind->bWaits) { return; }
	HangTime += DeltaSeconds;
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const APawn* Hero = Viewer ? Viewer->GetPawn() : nullptr;
	if (!Hero || !Combat->IsAlive())
	{
		Drop();
		return;
	}
	const FVector Offset = (Hero->GetActorLocation() - GetActorLocation()) * FVector(1.f, 1.f, 0.f);
	if (Offset.Size() < DropDistance || HangTime > LongestHang)
	{
		Drop();
		return;
	}
	SetActorRotation(FRotator(0.f, Offset.Rotation().Yaw, 0.f));
	AddActorWorldOffset(Offset.GetSafeNormal() * CreepSpeed * DeltaSeconds, true);
	// For the legs. It also carries the leap when it lets go.
	GetCharacterMovement()->Velocity = Offset.GetSafeNormal() * CreepSpeed;
}

void ASpectreEnemyCharacter::Drop()
{
	HangTime = -1.f;
	Combat->bHanging = false;
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	ASpectreEnemyController* Mind = Cast<ASpectreEnemyController>(GetController());
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const ASpectreCharacterBase* Hero = Viewer ? Cast<ASpectreCharacterBase>(Viewer->GetPawn()) : nullptr;
	if (!Mind) { return; }
	Mind->bPassive = false;
	if (Hero && Hero->GetCombat() && Hero->GetCombat()->IsAlive()) { Mind->Engage(*Hero->GetCombat(), 0.35f); }
}

void ASpectreEnemyCharacter::StepOutOfPicture()
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	const APawn* Hero = Viewer ? Viewer->GetPawn() : nullptr;
	if (!Hero || !Viewer->PlayerCameraManager)
	{
		return;
	}
	const FVector Eye = Viewer->PlayerCameraManager->GetCameraLocation();
	const FVector Here = GetActorLocation();
	const FVector Low = Here - FVector(0.f, 0.f, 70.f);
	const FVector High = Here + FVector(0.f, 0.f, 80.f);
	bool bInTheWay = FMath::PointDistToSegment(Eye, Low, High) < CameraRoom;
	if (!bInTheWay && Combat->Team == ESpectreTeam::Heroes)
	{
		// An opponent between the camera and the player is a threat to be seen; an ally only hides one.
		FVector OnSight;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(Eye, Hero->GetActorLocation() + FVector(0.f, 0.f, 40.f), Low, High, OnSight, OnBody);
		bInTheWay = FVector::Dist(OnSight, OnBody) < 45.0 && FVector::DistSquared(Eye, Here) < FVector::DistSquared(Eye, Hero->GetActorLocation());
	}
	if (bInTheWay != bOutOfPicture)
	{
		bOutOfPicture = bInTheWay;
		for (USceneComponent* Part : TArray<USceneComponent*>{ GetFigure(), GetMesh(), Weapon }) { Part->SetHiddenInGame(bOutOfPicture, true); }
	}
}

void ASpectreEnemyCharacter::HandleStruck()
{
	const float Health = Combat->GetState().Health;
	if (Health < LastHealth) { GetFigure()->Flash(); }
	if (IsHanging()) { Drop(); }
	LastHealth = Health;
}

void ASpectreEnemyCharacter::HandleDied()
{
	Weapon->SetVisibility(false, true);
	Weapon->SetComponentTickEnabled(false);
	if (Combat->GetFighter().Data->bYields)
	{
		if (Combat->GetFighter().Data->bEscapes) { SetLifeSpan(EscapeSeconds); }
		// On one knee, until the story decides or the fight is over.
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		return;
	}
	SetLifeSpan(WreckSeconds);
	if (FigureKind == ESpectreFigure::Person)
	{
		// People fall over, wherever they come down, and nobody trips over them.
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		return;
	}
	const FVector Velocity = GetVelocity();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetFigure()->Shatter(Velocity);
}

void ASpectreEnemyCharacter::GetUp()
{
	Combat->Restore();
	LastHealth = Combat->GetState().Health;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Weapon->SetVisibility(true, true);
	Weapon->SetComponentTickEnabled(true);
	Weapon->Build(*Combat);
}

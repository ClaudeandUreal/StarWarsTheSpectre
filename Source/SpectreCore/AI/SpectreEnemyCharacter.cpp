// Star Wars: The Spectre - an enemy. Which one is a matter of data: see Combat/Combatants.

#include "AI/SpectreEnemyCharacter.h"
#include "AI/SpectreEnemyController.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreWeaponComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/SpectreFigureComponent.h"

namespace
{
	/** Scrap lies around for a moment and is then cleared away. */
	constexpr float WreckSeconds = 7.f;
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
		FigureKind = Data.Figure;
		PlaceholderColour = Data.BodyColour;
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

void ASpectreEnemyCharacter::HandleStruck()
{
	const float Health = Combat->GetState().Health;
	if (Health < LastHealth) { GetFigure()->Flash(); }
	LastHealth = Health;
}

void ASpectreEnemyCharacter::HandleDied()
{
	const FVector Velocity = GetVelocity();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	Weapon->SetVisibility(false, true);
	Weapon->SetComponentTickEnabled(false);
	GetFigure()->Shatter(Velocity);
	SetLifeSpan(WreckSeconds);
}

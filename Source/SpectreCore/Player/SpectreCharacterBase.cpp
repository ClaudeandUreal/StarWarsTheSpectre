// Star Wars: The Spectre - shared body for the player, NPCs and enemies.

#include "Player/SpectreCharacterBase.h"
#include "Animation/AnimInstance.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/PackageName.h"
#include "Player/SpectreBodyMeshComponent.h"
#include "Player/SpectreFigureComponent.h"

namespace
{
	constexpr float StandingHalfHeight = 92.f;
	constexpr float CrouchedHalfHeight = 56.f;
}

ASpectreCharacterBase::ASpectreCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<USpectreBodyMeshComponent>(ACharacter::MeshComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(38.f, StandingHalfHeight);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -StandingHalfHeight), FRotator(0.f, -90.f, 0.f));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(CrouchedHalfHeight);

	Figure = CreateDefaultSubobject<USpectreFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetCapsuleComponent());

	SkeletalBody = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")));
	BodyAnimation = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));
}

void ASpectreCharacterBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyBody();
}

void ASpectreCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	// Construction does not run again for characters placed in a level.
	ApplyBody();
}

void ASpectreCharacterBase::ApplyBody()
{
	const bool bHasBody = !SkeletalBody.IsNull() && FPackageName::DoesPackageExist(SkeletalBody.GetLongPackageName());
	if (bHasBody)
	{
		GetMesh()->SetSkeletalMesh(SkeletalBody.LoadSynchronous());
		if (!BodyAnimation.IsNull() && FPackageName::DoesPackageExist(BodyAnimation.GetLongPackageName()))
		{
			GetMesh()->SetAnimInstanceClass(BodyAnimation.LoadSynchronous());
		}
		if (HasActorBegunPlay() || IsActorBeginningPlay())
		{
			// Tells the cast apart until they have bodies of their own.
			for (int32 Slot = 0; Slot < GetMesh()->GetNumMaterials(); ++Slot)
			{
				if (UMaterialInstanceDynamic* Paint = GetMesh()->CreateDynamicMaterialInstance(Slot))
				{
					Paint->SetVectorParameterValue(TEXT("Paint Tint"), PlaceholderColour);
				}
			}
		}
		Figure->Clear();
		return;
	}
	Figure->Build(FigureKind, PlaceholderColour);
	// In the editor nothing ticks: take up a first pose now.
	FTransform Space;
	FSpectrePose Pose;
	FSpectreBodyMotion Motion;
	DescribeBody(Space, Pose, Motion);
	Figure->Animate(Space, Pose, Motion, 0.f);
}

void ASpectreCharacterBase::DescribeBody(FTransform& OutSpace, FSpectrePose& OutPose, FSpectreBodyMotion& OutMotion) const
{
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	OutMotion.Velocity = Movement->Velocity;
	OutMotion.bAirborne = Movement->IsFalling();
	if (Combat && Combat->IsReady())
	{
		OutSpace = Combat->GetPoseSpace();
		OutPose = Combat->GetPose();
		OutMotion.bArmed = Combat->GetState().bArmed;
		if (const USpectreCombatComponent* Target = Combat->GetTarget(); Target && Combat->IsAlive()) { OutMotion.LookAt = Target->GetChestLocation(); }
		return;
	}
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	// With every rotation, not only the turn: levels and cinematics tip over whoever falls.
	const FQuat Rotation = Capsule->GetComponentQuat();
	OutSpace = FTransform(Rotation, Capsule->GetComponentLocation() - Rotation.GetUpVector() * (Capsule->GetScaledCapsuleHalfHeight() + SpectreBody::FeetZ));
	OutPose = FSpectrePose();
}

void ASpectreCharacterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Figure->SetComponentTickEnabled(Figure->IsBuilt() && !IsHidden());
}

void ASpectreCharacterBase::MoveBlockedBy(const FHitResult& Impact)
{
	Super::MoveBlockedBy(Impact);
	if (Combat && Combat->IsReady()) { Combat->HandleBlocked(Impact); }
}

void ASpectreCharacterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	if (Combat && Combat->IsReady()) { Combat->HandleLanded(); }
}

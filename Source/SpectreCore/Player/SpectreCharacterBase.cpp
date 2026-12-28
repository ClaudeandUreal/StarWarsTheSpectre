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
#include "SpectreCore.h"

namespace
{
	constexpr float StandingHalfHeight = 92.f;
	constexpr float CrouchedHalfHeight = 56.f;
	/** How far below the last footing somebody may be before it is asked whether there is any ground at all. */
	constexpr float DeepFall = 600.f;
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
	Figure->Build(FigureKind, PlaceholderColour, GetLook());
	// In the editor nothing ticks: take up a first pose now.
	FTransform Space;
	FSpectrePose Pose;
	FSpectreBodyMotion Motion;
	DescribeBody(Space, Pose, Motion);
	Figure->Animate(Space, Pose, Motion, 0.f);
}

FSpectreLook ASpectreCharacterBase::GetLook() const
{
	// The same person always looks the same, and two people seldom do.
	static const FLinearColor Skins[] = { { 0.55f, 0.36f, 0.26f }, { 0.42f, 0.24f, 0.15f }, { 0.24f, 0.12f, 0.07f }, { 0.12f, 0.055f, 0.03f }, { 0.62f, 0.45f, 0.35f }, { 0.33f, 0.18f, 0.1f } };
	static const FLinearColor Hairs[] = { { 0.02f, 0.015f, 0.012f }, { 0.08f, 0.035f, 0.015f }, { 0.3f, 0.2f, 0.09f }, { 0.35f, 0.34f, 0.33f }, { 0.16f, 0.04f, 0.015f } };
	static const FName Styles[] = { TEXT("Short"), TEXT("Long"), TEXT("Tied"), TEXT("Bald"), TEXT("Short") };
	FSpectreLook Look;
	const uint32 Hash = FCrc::StrCrc32(*CharacterId.ToString());
	Look.Skin = Skins[Hash % UE_ARRAY_COUNT(Skins)];
	Look.HairColour = Hairs[(Hash >> 6) % UE_ARRAY_COUNT(Hairs)];
	Look.Hair = Styles[(Hash >> 12) % UE_ARRAY_COUNT(Styles)];
	return Look;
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
	KeepInWorld(DeltaSeconds);
}

void ASpectreCharacterBase::KeepInWorld(float DeltaSeconds)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const FVector Here = GetActorLocation();
	if (Movement->IsMovingOnGround())
	{
		FootingTimer -= DeltaSeconds;
		if (FootingTimer > 0.f) { return; }
		FootingTimer = 0.5f;
		Footing[0] = Footings > 0 ? Footing[1] : Here;
		Footing[1] = Here;
		Footings = FMath::Min(Footings + 1, 2);
		return;
	}
	if (Footings == 0 || !Movement->IsFalling() || Here.Z > Footing[0].Z - DeepFall || (Combat && Combat->IsReady() && !Combat->IsAlive())) { return; }
	// A long way down is fine, as long as there is something at the end of it.
	FHitResult Below;
	if (GetWorld()->LineTraceSingleByObjectType(Below, Here, Here - FVector(0.f, 0.f, 20000.f), FCollisionObjectQueryParams(ECC_WorldStatic))) { return; }
	UE_LOG(LogSpectre, Warning, TEXT("%s fell out of the world near %s, and is put back."), *GetName(), *Footing[1].ToCompactString());
	Movement->StopMovementImmediately();
	TeleportTo(Footing[0], GetActorRotation());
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

// Star Wars: The Spectre - shared body for the player and NPCs.

#include "Player/SpectreCharacterBase.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float StandingHalfHeight = 92.f;
	constexpr float CrouchedHalfHeight = 56.f;
	constexpr float HeadRadius = 16.f;
}

ASpectreCharacterBase::ASpectreCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GetCapsuleComponent()->InitCapsuleSize(38.f, StandingHalfHeight);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -StandingHalfHeight), FRotator(0.f, -90.f, 0.f));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(CrouchedHalfHeight);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	PlaceholderTorso = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderTorso"));
	PlaceholderTorso->SetupAttachment(GetCapsuleComponent());
	PlaceholderTorso->SetStaticMesh(Cylinder.Object);
	PlaceholderTorso->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PlaceholderHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderHead"));
	PlaceholderHead->SetupAttachment(GetCapsuleComponent());
	PlaceholderHead->SetStaticMesh(Sphere.Object);
	PlaceholderHead->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlaceholderHead->SetRelativeScale3D(FVector(HeadRadius / 50.f));

	SkeletalBody = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple")));
	BodyAnimation = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed.ABP_Unarmed_C")));

	UpdatePlaceholderHeight(StandingHalfHeight);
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
	}

	for (UStaticMeshComponent* Shape : { PlaceholderTorso.Get(), PlaceholderHead.Get() })
	{
		Shape->SetVisibility(!bHasBody);
		if (!bHasBody)
		{
			if (UMaterialInstanceDynamic* Material = Shape->CreateDynamicMaterialInstance(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))))
			{
				Material->SetVectorParameterValue(TEXT("Color"), PlaceholderColour);
			}
		}
	}
}

void ASpectreCharacterBase::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UpdatePlaceholderHeight(CrouchedHalfHeight);
}

void ASpectreCharacterBase::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UpdatePlaceholderHeight(StandingHalfHeight);
}

void ASpectreCharacterBase::UpdatePlaceholderHeight(float HalfHeight)
{
	// The engine shapes are 100 units across, centred on their origin.
	const float TorsoHeight = 2.f * HalfHeight - 2.f * HeadRadius;
	PlaceholderTorso->SetRelativeScale3D(FVector(0.55f, 0.55f, TorsoHeight / 100.f));
	PlaceholderTorso->SetRelativeLocation(FVector(0.f, 0.f, -HeadRadius));
	PlaceholderHead->SetRelativeLocation(FVector(0.f, 0.f, HalfHeight - HeadRadius));
}

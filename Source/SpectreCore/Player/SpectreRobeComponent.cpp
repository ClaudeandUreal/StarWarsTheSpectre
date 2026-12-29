// Star Wars: The Spectre - the skirt of a robe or a coat, which hangs around both legs wherever they go.

#include "Player/SpectreRobeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

USpectreRobeComponent::USpectreRobeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	// The material moves every corner of it.
	SetBoundsScale(2.f);
}

void USpectreRobeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const USkeletalMeshComponent* Body = Cast<USkeletalMeshComponent>(GetAttachParent());
	UMaterialInstanceDynamic* Cloth = Cast<UMaterialInstanceDynamic>(GetMaterial(0));
	if (!Body || !Cloth || (bStarted && !WasRecentlyRendered(0.5f))) { return; }
	static const FName Bones[Joints] = { TEXT("thigh_l"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("calf_r"), TEXT("foot_l"), TEXT("foot_r") };
	static const FName Names[Joints] = { TEXT("HipL"), TEXT("HipR"), TEXT("KneeL"), TEXT("KneeR"), TEXT("FootL"), TEXT("FootR") };
	const FTransform& Space = GetComponentTransform();
	// What the wearer does, the hem does a moment later.
	const FVector Moved = bStarted && DeltaTime > UE_SMALL_NUMBER ? (Space.GetLocation() - LastPlace) / DeltaTime : FVector::ZeroVector;
	LastPlace = Space.GetLocation();
	const FVector Pull = Space.InverseTransformVectorNoScale(-Moved.GetClampedToMaxSize(700.0)) * 0.017;
	Swing = FMath::VInterpTo(Swing, Pull, DeltaTime, 5.f);
	for (int32 Index = 0; Index < Joints; ++Index)
	{
		const FVector Now = Space.InverseTransformPosition(Body->GetBoneLocation(Bones[Index]));
		// Cloth is lighter than a leg, but it does not follow at once.
		Points[Index] = !bStarted || Index < 2 ? Now : FMath::VInterpTo(Points[Index], Now, DeltaTime, 22.f);
		Cloth->SetVectorParameterValue(Names[Index], FLinearColor(Points[Index]));
	}
	Cloth->SetVectorParameterValue(TEXT("Swing"), FLinearColor(Swing));
	bStarted = true;
}

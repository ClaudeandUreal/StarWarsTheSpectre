// Star Wars: The Spectre - finds what the player can use right now.

#include "Interaction/SpectreInteractionComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interaction/SpectreInteractable.h"
#include "TimerManager.h"

USpectreInteractionComponent::USpectreInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USpectreInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetTimerManager().SetTimer(ScanTimer, this, &ThisClass::Refresh, 0.1f, true);
}

void USpectreInteractionComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorld()->GetTimerManager().ClearTimer(ScanTimer);
	Super::EndPlay(Reason);
}

FText USpectreInteractionComponent::GetPrompt() const
{
	const ISpectreInteractable* Target = Cast<ISpectreInteractable>(Focus.Get());
	return Target ? Target->GetInteractionPrompt() : FText::GetEmpty();
}

bool USpectreInteractionComponent::TryInteract()
{
	Refresh();
	APawn* User = Cast<APawn>(GetOwner());
	ISpectreInteractable* Target = Cast<ISpectreInteractable>(Focus.Get());
	if (!User || !Target)
	{
		return false;
	}
	Target->Interact(*User);
	return true;
}

void USpectreInteractionComponent::Refresh()
{
	AActor* Best = FindBestTarget();
	if (Best != Focus.Get() || (!Best && Focus.IsStale()))
	{
		Focus = Best;
		OnFocusChanged.Broadcast();
	}
}

AActor* USpectreInteractionComponent::FindBestTarget() const
{
	const APawn* User = Cast<APawn>(GetOwner());
	if (!User || !bEnabled)
	{
		return nullptr;
	}

	const FVector Origin = User->GetActorLocation();
	const FVector Eyes = User->GetPawnViewLocation();
	const FVector Facing = User->GetControlRotation().Vector().GetSafeNormal2D();

	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Reach), FCollisionQueryParams(NAME_None, false, User));

	AActor* Best = nullptr;
	float BestScore = -MAX_flt;
	TSet<const AActor*> Seen;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		const ISpectreInteractable* Target = Cast<ISpectreInteractable>(Candidate);
		bool bSeen = false;
		Seen.Add(Candidate, &bSeen);
		if (bSeen || !Target || !Target->CanInteract())
		{
			continue;
		}

		const FBox Bounds = Candidate->GetComponentsBoundingBox();
		const FVector Centre = Bounds.GetCenter();
		FCollisionQueryParams Sight(NAME_None, false, User);
		Sight.AddIgnoredActor(Candidate);
		// Nobody else stands between two people who want to talk, and seeing a head is enough.
		for (const FOverlapResult& Other : Overlaps) { if (Cast<APawn>(Other.GetActor())) { Sight.AddIgnoredActor(Other.GetActor()); } }
		const FVector Top(Centre.X, Centre.Y, FMath::Lerp(Centre.Z, Bounds.Max.Z, 0.8));
		if (GetWorld()->LineTraceTestByChannel(Eyes, Centre, ECC_Visibility, Sight) && GetWorld()->LineTraceTestByChannel(Eyes, Top, ECC_Visibility, Sight))
		{
			continue;
		}

		// Prefer what the camera faces, then what is close.
		const FVector ToTarget = Centre - Origin;
		const float Score = FVector::DotProduct(Facing, ToTarget.GetSafeNormal2D()) - ToTarget.Size2D() / Reach;
		if (Score > BestScore)
		{
			Best = Candidate;
			BestScore = Score;
		}
	}
	return Best;
}

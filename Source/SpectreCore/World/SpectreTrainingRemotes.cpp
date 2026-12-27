// Star Wars: The Spectre - training droids that shoot and have to be avoided (GDD 4.3).

#include "World/SpectreTrainingRemotes.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Player/SpectreCharacterBase.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreHUD.h"
#include "UObject/ConstructorHelpers.h"
#include "World/SpectreConditionComponent.h"

#define LOCTEXT_NAMESPACE "SpectreTraining"

ASpectreTrainingRemotes::ASpectreTrainingRemotes()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	for (int32 Index = 0; Index < RemoteCount; ++Index)
	{
		UStaticMeshComponent* Remote = CreateDefaultSubobject<UStaticMeshComponent>(FName(*FString::Printf(TEXT("Remote%d"), Index)));
		Remote->SetupAttachment(RootComponent);
		Remote->SetStaticMesh(Sphere.Object);
		Remote->SetRelativeScale3D(FVector(0.34f));
		Remote->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Remotes.Add(Remote);
	}
}

void ASpectreTrainingRemotes::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (int32 Index = 0; Index < Remotes.Num(); ++Index)
	{
		const float Angle = UE_HALF_PI * (Index + 0.5f);
		Remotes[Index]->SetRelativeLocation(FVector(FMath::Cos(Angle) * RingRadius, FMath::Sin(Angle) * RingRadius, 170.f));
	}
}

void ASpectreTrainingRemotes::BeginPlay()
{
	Super::BeginPlay();
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->OnWorldEvent.AddUObject(this, &ThisClass::HandleWorldEvent);
}

void ASpectreTrainingRemotes::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr)
	{
		Story->OnWorldEvent.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ASpectreTrainingRemotes::HandleWorldEvent(FName Event)
{
	if (!StartEvent.IsNone() && Event == StartEvent)
	{
		bStarted = true;
		bDone = false;
		Elapsed = 0.f;
		Hits = 0;
	}
}

bool ASpectreTrainingRemotes::IsRunning() const
{
	return !bDone && ActiveWhen->ArePassing() && (StartEvent.IsNone() || bStarted);
}

void ASpectreTrainingRemotes::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// They bob, so it is clear that they hang there on purpose.
	const float Time = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < Remotes.Num(); ++Index)
	{
		FVector Where = Remotes[Index]->GetRelativeLocation();
		Where.Z = 170.f + 12.f * FMath::Sin(Time * 1.7f + Index);
		Remotes[Index]->SetRelativeLocation(Where);
	}

	const ASpectrePlayerController* Player = Cast<ASpectrePlayerController>(GetWorld()->GetFirstPlayerController());
	const ACharacter* Target = Player ? Cast<ACharacter>(Player->GetPawn()) : nullptr;
	if (!IsRunning() || !Target || Player->GetControlMode() != ESpectreControlMode::Exploration)
	{
		ClearBolts();
		return;
	}
	if (FVector::Dist2D(Target->GetActorLocation(), GetActorLocation()) > FloorRadius)
	{
		ClearBolts();
		// Nobody passes by waiting outside.
		if (Elapsed > 0.f)
		{
			Elapsed = 0.f;
			Hits = 0;
			Say(LOCTEXT("Left", "You left the floor. The droids wait for you."));
		}
		return;
	}

	Elapsed += DeltaSeconds;
	UntilShot -= DeltaSeconds;
	if (UntilShot <= 0.f)
	{
		UntilShot = FireInterval;
		Fire(*Target);
	}
	MoveBolts(*Target, DeltaSeconds);

	if (Hits >= HitsAllowed)
	{
		Elapsed = 0.f;
		Hits = 0;
		++Restarts;
		ClearBolts();
		UntilShot = 1.5f;
		Say(LOCTEXT("Again", "Three hits. The droids go back to the beginning, and so do you."));
	}
	else if (Elapsed >= Seconds)
	{
		bDone = true;
		bStarted = false;
		ClearBolts();
		Say(LOCTEXT("Done", "The droids fall silent."));
		GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(EventId);
	}
}

void ASpectreTrainingRemotes::Fire(const ACharacter& Target)
{
	const FVector From = Remotes[NextRemote]->GetComponentLocation();
	NextRemote = (NextRemote + 1) % Remotes.Num();

	FBolt& Bolt = Bolts.AddDefaulted_GetRef();
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
	Mesh->SetStaticMesh(Remotes[0]->GetStaticMesh());
	Mesh->SetMaterial(0, BoltMaterial);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	Mesh->SetupAttachment(RootComponent);
	Mesh->RegisterComponent();
	// Where the player is now, not where they are going: moving is the answer.
	const FVector Direction = (Target.GetActorLocation() - From).GetSafeNormal();
	Mesh->SetWorldLocationAndRotation(From, Direction.Rotation());
	Mesh->SetWorldScale3D(FVector(0.42f, 0.09f, 0.09f));
	Bolt.Mesh = Mesh;
	Bolt.Velocity = Direction * BoltSpeed;
	Bolt.Left = 2.f * FloorRadius / FMath::Max(BoltSpeed, 1.f);
}

void ASpectreTrainingRemotes::MoveBolts(const ACharacter& Target, float DeltaSeconds)
{
	float Radius = 0.f;
	float HalfHeight = 0.f;
	Target.GetCapsuleComponent()->GetScaledCapsuleSize(Radius, HalfHeight);
	for (int32 Index = Bolts.Num() - 1; Index >= 0; --Index)
	{
		FBolt& Bolt = Bolts[Index];
		UStaticMeshComponent* Mesh = Bolt.Mesh.Get();
		bool bSpent = !Mesh || (Bolt.Left -= DeltaSeconds) <= 0.f;
		if (!bSpent)
		{
			const FVector From = Mesh->GetComponentLocation();
			const FVector To = From + Bolt.Velocity * DeltaSeconds;
			Mesh->SetWorldLocation(To);
			const FVector Nearest = FMath::ClosestPointOnSegment(Target.GetActorLocation(), From, To);
			if (FVector::Dist2D(Nearest, Target.GetActorLocation()) < Radius + 8.f && FMath::Abs(Nearest.Z - Target.GetActorLocation().Z) < HalfHeight)
			{
				bSpent = true;
				if (IsParried(Target, Bolt.Velocity))
				{
					++Parried;
				}
				else
				{
					++Hits;
					Say(FText::Format(LOCTEXT("Hit", "Hit. That is {0} of {1}."), Hits, HitsAllowed));
				}
			}
		}
		if (bSpent)
		{
			if (Mesh) { Mesh->DestroyComponent(); }
			Bolts.RemoveAt(Index);
		}
	}
}

bool ASpectreTrainingRemotes::IsParried(const ACharacter& Target, const FVector& BoltVelocity)
{
	const ASpectreCharacterBase* Fighter = Cast<ASpectreCharacterBase>(&Target);
	const USpectreCombatComponent* Combat = Fighter ? Fighter->GetCombat() : nullptr;
	if (!Combat || !(Combat->IsActing(ESpectreCombatAction::Blocking) || Combat->IsActing(ESpectreCombatAction::Parrying)))
	{
		return false;
	}
	const float Angle = FMath::FindDeltaAngleDegrees(Target.GetActorRotation().Yaw, (-BoltVelocity).Rotation().Yaw);
	return FMath::Abs(Angle) <= 75.f;
}

void ASpectreTrainingRemotes::ClearBolts()
{
	for (const FBolt& Bolt : Bolts)
	{
		if (Bolt.Mesh.IsValid()) { Bolt.Mesh->DestroyComponent(); }
	}
	Bolts.Reset();
}

void ASpectreTrainingRemotes::Say(const FText& Notice) const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (ASpectreHUD* HUD = Player ? Cast<ASpectreHUD>(Player->GetHUD()) : nullptr)
	{
		HUD->ShowNotice(Notice);
	}
}

#undef LOCTEXT_NAMESPACE

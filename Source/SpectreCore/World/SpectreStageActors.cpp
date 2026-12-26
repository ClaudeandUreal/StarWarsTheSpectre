// Star Wars: The Spectre - level actors for staged missions: lighting, timers, checkpoints, extras and stealth.

#include "World/SpectreStageActors.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreHUD.h"
#include "UObject/ConstructorHelpers.h"
#include "World/SpectreConditionComponent.h"

#define LOCTEXT_NAMESPACE "SpectreStage"

namespace
{
	ASpectrePlayerController* GetPlayer(const AActor& Actor)
	{
		return Cast<ASpectrePlayerController>(Actor.GetWorld()->GetFirstPlayerController());
	}

	bool IsPlaying(const AActor& Actor)
	{
		const ASpectrePlayerController* Player = GetPlayer(Actor);
		return Player && Player->GetPawn() && Player->GetControlMode() == ESpectreControlMode::Exploration;
	}

	void Notify(const AActor& Actor, const FText& Notice)
	{
		const ASpectrePlayerController* Player = GetPlayer(Actor);
		if (ASpectreHUD* HUD = Player ? Cast<ASpectreHUD>(Player->GetHUD()) : nullptr)
		{
			HUD->ShowNotice(Notice);
		}
	}

	void PlacePlayer(const AActor& Actor, const FVector& Location, float Yaw)
	{
		ASpectrePlayerController* Player = GetPlayer(Actor);
		if (APawn* Pawn = Player ? Player->GetPawn() : nullptr)
		{
			Pawn->TeleportTo(Location, FRotator(0.f, Yaw, 0.f), false, true);
			Player->SetControlRotation(FRotator(-8.f, Yaw, 0.f));
		}
	}
}

// --- ASpectreExtra ---

ASpectreExtra::ASpectreExtra(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AutoPossessAI = EAutoPossessAI::Disabled;
}

// --- ASpectreLamp ---

ASpectreLamp::ASpectreLamp()
{
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetSourceRadius(20.f);
	SetRootComponent(Light);
	LitWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("LitWhen"));
}

void ASpectreLamp::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	LitWhen->OnChanged.AddWeakLambda(this, [this](bool bPassing) { Light->SetVisibility(bPassing); });
}

// --- ASpectreMarker ---

ASpectreMarker::ASpectreMarker()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ASpectreMarker::BeginPlay()
{
	Super::BeginPlay();
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->OnWorldEvent.AddUObject(this, &ThisClass::HandleWorldEvent);
}

void ASpectreMarker::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr)
	{
		Story->OnWorldEvent.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ASpectreMarker::HandleWorldEvent(FName Event)
{
	if (Event == EventId)
	{
		PlacePlayer(*this, GetActorLocation(), GetActorRotation().Yaw);
	}
}

// --- ASpectreCountdown ---

ASpectreCountdown::ASpectreCountdown()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RunsWhile = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("RunsWhile"));
}

void ASpectreCountdown::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bSent || !RunsWhile->ArePassing() || !IsPlaying(*this))
	{
		return;
	}
	Elapsed += DeltaSeconds;
	if (!bWarned && GetRemaining() <= WarningSeconds && !Warning.IsEmpty())
	{
		bWarned = true;
		Notify(*this, Warning);
	}
	if (GetRemaining() <= 0.f)
	{
		bSent = true;
		GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(EventId);
	}
}

// --- ASpectreWatcher ---

ASpectreWatcher::ASpectreWatcher()
{
	PrimaryActorTick.bCanEverTick = true;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(Cylinder.Object);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Beam = CreateDefaultSubobject<USpotLightComponent>(TEXT("Beam"));
	Beam->SetupAttachment(RootComponent);
	Beam->SetMobility(EComponentMobility::Movable);
	Beam->SetIntensityUnits(ELightUnits::Candelas);
	Beam->SetIntensity(260.f);

	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));
}

void ASpectreWatcher::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Guards are placed by their feet, cameras by their lens.
	Body->SetRelativeLocation(bCamera ? FVector::ZeroVector : FVector(0.f, 0.f, 92.f));
	Body->SetRelativeScale3D(bCamera ? FVector(0.3f, 0.3f, 0.3f) : FVector(0.6f, 0.6f, 1.84f));
	Beam->SetRelativeLocation(bCamera ? FVector(20.f, 0.f, 0.f) : FVector(35.f, 0.f, 150.f));
	// What is lit is what is watched.
	Beam->SetRelativeRotation(FRotator(bCamera ? -24.f : -9.f, 0.f, 0.f));
	Beam->SetOuterConeAngle(HalfAngle);
	Beam->SetInnerConeAngle(HalfAngle * 0.8f);
	Beam->SetAttenuationRadius(Range * 1.25f);
}

void ASpectreWatcher::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	ActiveWhen->OnChanged.AddUObject(this, &ThisClass::HandleActive);
}

void ASpectreWatcher::BeginPlay()
{
	Home = GetActorLocation();
	HomeYaw = GetActorRotation().Yaw;
	Super::BeginPlay();
}

void ASpectreWatcher::HandleActive(bool bActive)
{
	Alarm = 0.f;
	SetActorTickEnabled(bActive);
	Beam->SetVisibility(bActive);
	// A guard who is not on duty is not there. A camera that is off still hangs on the wall.
	Body->SetVisibility(bActive || bCamera);
}

void ASpectreWatcher::Move()
{
	const float Length = PatrolOffset.Size2D();
	if (Length < 1.f)
	{
		const float Sweep = SweepDegrees * FMath::Sin(UE_TWO_PI * Clock / FMath::Max(SweepSeconds, 0.1f));
		SetActorRotation(FRotator(0.f, HomeYaw + Sweep, 0.f));
		return;
	}

	// Out, turn, back, turn.
	const float Walk = Length / FMath::Max(WalkSpeed, 1.f);
	const float Time = FMath::Fmod(Clock, 2.f * (Walk + PauseSeconds));
	const float Out = PatrolOffset.Rotation().Yaw;
	float Along = 0.f;
	float Yaw = Out;
	if (Time < Walk)
	{
		Along = Time / Walk;
	}
	else if (Time < Walk + PauseSeconds)
	{
		Along = 1.f;
		Yaw = Out + 180.f * FMath::SmoothStep(0.f, 1.f, (Time - Walk) / PauseSeconds);
	}
	else if (Time < 2.f * Walk + PauseSeconds)
	{
		Along = 1.f - (Time - Walk - PauseSeconds) / Walk;
		Yaw = Out + 180.f;
	}
	else
	{
		Yaw = Out + 180.f + 180.f * FMath::SmoothStep(0.f, 1.f, (Time - 2.f * Walk - PauseSeconds) / PauseSeconds);
	}
	SetActorLocationAndRotation(Home + PatrolOffset * Along, FRotator(0.f, Yaw, 0.f));
}

bool ASpectreWatcher::CanSee(const APawn& Target) const
{
	const ACharacter* Character = Cast<ACharacter>(&Target);
	const bool bLow = Character && Character->IsCrouched();
	const FVector Eye = Beam->GetComponentLocation();
	const FVector Offset = Target.GetActorLocation() - Eye;
	const float Distance = Offset.Size2D();

	// Someone who brushes past a guard is noticed whichever way the guard is facing.
	const bool bTouching = !bCamera && Distance < 110.f;
	const float Angle = FMath::Abs(FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, Offset.Rotation().Yaw));
	if (!bTouching && (Distance > (bLow ? Range * 0.6f : Range) || Angle > HalfAngle))
	{
		return false;
	}

	FCollisionQueryParams Sight(NAME_None, false, this);
	Sight.AddIgnoredActor(&Target);
	return !GetWorld()->LineTraceTestByChannel(Eye, Target.GetPawnViewLocation(), ECC_Visibility, Sight);
}

void ASpectreWatcher::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Clock += DeltaSeconds;
	Move();

	const ASpectrePlayerController* Player = GetPlayer(*this);
	const bool bSees = IsPlaying(*this) && CanSee(*Player->GetPawn());
	Alarm = FMath::Clamp(Alarm + (bSees ? DeltaSeconds / FMath::Max(SecondsToNotice, 0.05f) : -DeltaSeconds), 0.f, 1.f);
	Beam->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.72f, 0.35f), FLinearColor(1.f, 0.03f, 0.02f), Alarm));
	if (Alarm >= 1.f)
	{
		Alarm = 0.f;
		++TimesNoticed;
		PlacePlayer(*this, ReturnTo, ReturnYaw);
		Notify(*this, bCamera
			? LOCTEXT("SeenByCamera", "A camera picked you out. You fall back before the patrol arrives.")
			: LOCTEXT("SeenByGuard", "A guard saw you. You fall back into the dark and lose them."));
	}
}

#undef LOCTEXT_NAMESPACE

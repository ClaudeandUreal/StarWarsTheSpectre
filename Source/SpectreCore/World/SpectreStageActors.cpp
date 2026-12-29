// Star Wars: The Spectre - level actors for staged missions: lighting, timers, checkpoints, extras and stealth.

#include "World/SpectreStageActors.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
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
	: Super(ObjectInitializer.SetDefaultSubobjectClass<USpectreStageMovement>(CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void ASpectreExtra::BeginPlay()
{
	Super::BeginPlay();
	LastLocation = GetActorLocation();
}

void ASpectreExtra::Double(const ASpectreCharacterBase& Player)
{
	Borrowed = Player.GetLook();
	PlaceholderColour = Player.PlaceholderColour;
	if (!SkeletalBody.IsNull()) { SkeletalBody = GetDefault<ASpectreCharacterBase>()->SkeletalBody; }
	ApplyBody();
}

void ASpectreExtra::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector Moved = (GetActorLocation() - LastLocation) / FMath::Max(DeltaSeconds, UE_KINDA_SMALL_NUMBER);
	LastLocation = GetActorLocation();
	// A cut puts figures somewhere else at once; that is not running.
	const FVector Motion = !bCarried && Moved.Size() < 4000.0 ? Moved : FVector::ZeroVector;
	const bool bUpright = GetActorUpVector().Z > 0.8;
	CastChecked<USpectreStageMovement>(GetCharacterMovement())->ShowMotion(Motion, !bUpright);
	// Whoever has fallen and stopped lies still.
	GetMesh()->bPauseAnims = !bUpright && Motion.IsNearlyZero(1.0);
}

void USpectreStageMovement::ShowMotion(const FVector& InVelocity, bool bFalling)
{
	Velocity = InVelocity;
	Acceleration = InVelocity;
	MovementMode = bFalling ? MOVE_Falling : MOVE_Walking;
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
		// Whoever is beaten after this comes back here, and not at the other end of a ladder or a lift.
		ASpectrePlayerController* Controller = Cast<ASpectrePlayerController>(GetWorld()->GetFirstPlayerController());
		if (Controller && Controller->GetPawn()) { Controller->SetRetryPoint(Controller->GetPawn()->GetActorTransform()); }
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
		if (bFatal)
		{
			// The clock starts again with the next attempt.
			bSent = bWarned = false;
			Elapsed = 0.f;
			if (const ACharacter* Player = GetWorld()->GetFirstPlayerController()->GetCharacter())
			{
				if (USpectreCombatComponent* Combat = Player->FindComponentByClass<USpectreCombatComponent>()) { Combat->Burn(100000.f); }
			}
			return;
		}
		if (Flag.IsValid()) { GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->SetFlag(Flag); }
		if (!EventId.IsNone()) { GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(EventId); }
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
	// Can be found by the interaction search, but blocks nothing.
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionObjectType(ECC_WorldDynamic);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);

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
	bActive &= !bDown;
	Alarm = 0.f;
	SetActorTickEnabled(bActive);
	Beam->SetVisibility(bActive);
	// A guard who is not on duty is not there. A camera that is off still hangs on the wall.
	Body->SetVisibility(bActive || bCamera);
}

bool ASpectreWatcher::IsActive() const
{
	return !bDown && ActiveWhen->ArePassing();
}

bool ASpectreWatcher::CanInteract() const
{
	const ASpectrePlayerController* Player = GetPlayer(*this);
	return !bCamera && IsActive() && Player && Player->GetPawn() && !CanSee(*Player->GetPawn())
		&& FVector::Dist2D(Player->GetPawn()->GetActorLocation(), GetActorLocation()) < 200.0;
}

FText ASpectreWatcher::GetInteractionPrompt() const
{
	return LOCTEXT("Takedown", "Take down the guard");
}

void ASpectreWatcher::Interact(APawn& User)
{
	if (!CanInteract())
	{
		return;
	}
	bDown = true;
	Alarm = 0.f;
	SetActorTickEnabled(false);
	Beam->SetVisibility(false);
	SetActorRotation(FRotator(-88.f, GetActorRotation().Yaw, 0.f));
	SetActorLocation(GetActorLocation() + FVector(0.f, 0.f, 25.f));
}

FTransform ASpectreWatcher::GetPoseAt(float Time) const
{
	const float Length = PatrolOffset.Size2D();
	if (Length < 1.f)
	{
		const float Sweep = SweepDegrees * FMath::Sin(UE_TWO_PI * Time / FMath::Max(SweepSeconds, 0.1f));
		return FTransform(FRotator(0.f, HomeYaw + Sweep, 0.f), Home);
	}

	// Out, turn, back, turn.
	const float Walk = Length / FMath::Max(WalkSpeed, 1.f);
	const float Phase = FMath::Fmod(Time, 2.f * (Walk + PauseSeconds));
	const float Out = PatrolOffset.Rotation().Yaw;
	float Along = 0.f;
	float Yaw = Out;
	if (Phase < Walk)
	{
		Along = Phase / Walk;
	}
	else if (Phase < Walk + PauseSeconds)
	{
		Along = 1.f;
		Yaw = Out + 180.f * FMath::SmoothStep(0.f, 1.f, (Phase - Walk) / PauseSeconds);
	}
	else if (Phase < 2.f * Walk + PauseSeconds)
	{
		Along = 1.f - (Phase - Walk - PauseSeconds) / Walk;
		Yaw = Out + 180.f;
	}
	else
	{
		Yaw = Out + 180.f + 180.f * FMath::SmoothStep(0.f, 1.f, (Phase - 2.f * Walk - PauseSeconds) / PauseSeconds);
	}
	return FTransform(FRotator(0.f, Yaw, 0.f), Home + PatrolOffset * Along);
}

bool ASpectreWatcher::CanSee(const APawn& Target) const
{
	const ACharacter* Character = Cast<ACharacter>(&Target);
	return WouldSee(Target.GetActorLocation(), Target.BaseEyeHeight, Character && Character->IsCrouched(), 0.f);
}

bool ASpectreWatcher::WouldSee(const FVector& Where, float EyeHeight, bool bLow, float SecondsAhead) const
{
	const FTransform Pose = GetPoseAt(Clock + SecondsAhead);
	const FVector Eye = Pose.TransformPosition(Beam->GetRelativeLocation());
	const FVector Offset = Where - Eye;
	const float Distance = Offset.Size2D();
	const float Angle = FMath::Abs(FMath::FindDeltaAngleDegrees(Pose.Rotator().Yaw, Offset.Rotation().Yaw));

	// A camera cannot look straight down: the way past one is underneath it.
	if (bCamera && Distance < 140.f)
	{
		return false;
	}
	// Someone who brushes past a guard is noticed, except from behind.
	const bool bTouching = !bCamera && Angle <= 100.f && Distance < 110.f;
	if (!bTouching && (Distance > (bLow ? Range * 0.6f : Range) || Angle > HalfAngle))
	{
		return false;
	}

	FCollisionQueryParams Sight(NAME_None, false, this);
	if (const ASpectrePlayerController* Player = GetPlayer(*this))
	{
		Sight.AddIgnoredActor(Player->GetPawn());
	}
	return !GetWorld()->LineTraceTestByChannel(Eye, Where + FVector(0.f, 0.f, EyeHeight), ECC_Visibility, Sight);
}

void ASpectreWatcher::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Clock += DeltaSeconds;
	const FTransform Pose = GetPoseAt(Clock);
	SetActorLocationAndRotation(Pose.GetLocation(), Pose.GetRotation());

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

// --- ASpectreHazard ---

ASpectreHazard::ASpectreHazard()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetCollisionProfileName(TEXT("NoCollision"));
	SetRootComponent(Box);
	Glow = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Box);
	Glow->SetStaticMesh(Cube.Object);
	Glow->SetCollisionProfileName(TEXT("NoCollision"));
	Glow->SetCastShadow(false);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Box);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetLightColor(FLinearColor(1.f, 0.16f, 0.05f));
	Light->SetAttenuationRadius(420.f);
	Light->SetCastShadows(false);
	Light->SetIntensity(0.f);
	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));
	SetExtent(FVector(100.f, 100.f, 60.f));
}

void ASpectreHazard::SetExtent(const FVector& Extent)
{
	Box->SetBoxExtent(Extent);
	Glow->SetRelativeLocation(FVector(0.f, 0.f, -Extent.Z + 1.2f));
	Glow->SetRelativeScale3D(FVector(Extent.X / 50.f, Extent.Y / 50.f, 0.015f));
}

void ASpectreHazard::BeginPlay()
{
	Super::BeginPlay();
	Clock = Offset;
}

bool ASpectreHazard::IsLive() const
{
	return ActiveWhen->ArePassing() && FMath::Fmod(Clock, QuietSeconds + WarningSeconds + LiveSeconds) >= QuietSeconds + WarningSeconds;
}

void ASpectreHazard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Clock += DeltaSeconds;
	const float Moment = FMath::Fmod(Clock, QuietSeconds + WarningSeconds + LiveSeconds);
	const bool bLive = IsLive();
	const bool bWarns = ActiveWhen->ArePassing() && Moment >= QuietSeconds;
	Glow->SetVisibility(bLive || (bWarns && FMath::Frac(Clock * 6.f) < 0.5f));
	Light->SetIntensity(bLive ? 22.f : bWarns ? 5.f : 0.f);
	if (!bLive)
	{
		Burnt.Reset();
		return;
	}
	for (USpectreCombatComponent* Fighter : TArray<USpectreCombatComponent*>(USpectreCombatSubsystem::Get(this)->GetFighters()))
	{
		const FVector Local = GetActorTransform().InverseTransformPosition(Fighter->GetOwner()->GetActorLocation() - FVector(0.f, 0.f, Fighter->GetOwner()->GetSimpleCollisionHalfHeight()));
		const FVector Extent = Box->GetScaledBoxExtent();
		const bool bInside = FMath::Abs(Local.X) < Extent.X + 15.0 && FMath::Abs(Local.Y) < Extent.Y + 15.0 && Local.Z > -Extent.Z - 20.0 && Local.Z < Extent.Z;
		// Companions watch their feet.
		const bool bSpared = Fighter->Team == ESpectreTeam::Enemies ? bSparesEnemies : !Fighter->GetFighter().bPlayer;
		if (bInside && !bSpared && Fighter->IsAlive() && !Burnt.Contains(Fighter->GetUniqueID()))
		{
			Burnt.Add(Fighter->GetUniqueID());
			Fighter->Burn(Damage);
		}
	}
}

#undef LOCTEXT_NAMESPACE


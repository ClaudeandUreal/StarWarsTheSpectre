// Star Wars: The Spectre - what the player's hands are full of in the battles for a path: a gun on a roof, and the wounded (GDD 8.3).

#include "World/SpectreWarActors.h"
#include "Combat/SpectreCombatArt.h"
#include "Camera/CameraComponent.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "UI/SpectreHUD.h"
#include "UObject/ConstructorHelpers.h"
#include "World/SpectreConditionComponent.h"

#define LOCTEXT_NAMESPACE "SpectreWar"

namespace SpectreWarNumbers
{
	constexpr float Horizon = 15000.f;
	/** Seconds from the horizon to the shield. */
	constexpr float Approach = 7.5f;
	constexpr float ShotSpeed = 21000.f;
	constexpr float ShotEvery = 0.13f;
	constexpr float HitRadius = 270.f;
	constexpr float HeatPerShot = 0.055f;
	constexpr float CooledHeatPerShot = 0.036f;
	constexpr float CoolingPerSecond = 0.3f;
	/** A jammed gun has to get this cool first. */
	constexpr float FreeAt = 0.3f;
	constexpr float BombDamage = 0.25f;
	constexpr float SturdyBombDamage = 0.15f;
	constexpr float CarryingPace = 0.55f;
}

// --- ASpectreSkyGun ---

FVector ASpectreSkyGun::FBomber::GetVelocity() const { return (To - From) / SpectreWarNumbers::Approach; }

ASpectreSkyGun::ASpectreSkyGun()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
	Base->SetStaticMesh(Cylinder.Object);
	Base->SetMobility(EComponentMobility::Movable);
	Base->SetRelativeScale3D(FVector(1.5f, 1.5f, 1.1f));
	SetRootComponent(Base);

	Head = CreateDefaultSubobject<USceneComponent>(TEXT("Head"));
	Head->SetupAttachment(Base);
	Head->SetUsingAbsoluteScale(true);
	Head->SetUsingAbsoluteRotation(true);
	Head->SetRelativeLocation(FVector(0.f, 0.f, 90.f));

	struct FShape { FVector At; FVector Size; };
	const FShape Shapes[] = {
		{ FVector(0.f, 0.f, 0.f), FVector(110.f, 90.f, 70.f) },
		{ FVector(150.f, -52.f, 10.f), FVector(300.f, 20.f, 20.f) },
		{ FVector(150.f, 52.f, 10.f), FVector(300.f, 20.f, 20.f) },
		{ FVector(-20.f, 0.f, 60.f), FVector(16.f, 130.f, 70.f) } };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Shapes); ++Index)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Part%d"), Index));
		Part->SetupAttachment(Head);
		Part->SetStaticMesh(Cube.Object);
		Part->SetRelativeLocation(Shapes[Index].At);
		Part->SetRelativeScale3D(Shapes[Index].Size / 100.0);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Parts.Add(Part);
	}

	Sight = CreateDefaultSubobject<UCameraComponent>(TEXT("Sight"));
	Sight->SetupAttachment(Head);
	Sight->SetRelativeLocation(FVector(-330.f, 0.f, 175.f));
	Sight->SetFieldOfView(78.f);

	auto Swarm = [&](const TCHAR* Name, UStaticMesh* Mesh)
	{
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Component->SetupAttachment(Base);
		Component->SetUsingAbsoluteLocation(true);
		Component->SetUsingAbsoluteRotation(true);
		Component->SetUsingAbsoluteScale(true);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		return Component;
	};
	Hulls = Swarm(TEXT("Hulls"), Cube.Object);
	Engines = Swarm(TEXT("Engines"), Cube.Object);
	Bolts = Swarm(TEXT("Bolts"), Cube.Object);

	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));
	CooledWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("CooledWhen"));
	SturdyWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("SturdyWhen"));
}

void ASpectreSkyGun::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	Random.Initialize(GetTypeHash(GetFName()));
	Sounds = USpectreSoundBank::Load();
	if (HullMaterial) { Hulls->SetMaterial(0, HullMaterial); }
	if (GlowMaterial) { Engines->SetMaterial(0, GlowMaterial); }
	if (BoltMaterial) { Bolts->SetMaterial(0, BoltMaterial); }
	Head->SetWorldRotation(GetActorRotation());
	ActiveWhen->OnChanged.AddWeakLambda(this, [this](bool bPassing)
	{
		if (!bPassing) { LetGo(); Bombers.Reset(); Shots.Reset(); Draw(); }
	});
}

void ASpectreSkyGun::EndPlay(const EEndPlayReason::Type Reason)
{
	LetGo();
	Super::EndPlay(Reason);
}

bool ASpectreSkyGun::CanInteract() const { return ActiveWhen->ArePassing() && !bDone; }

FText ASpectreSkyGun::GetInteractionPrompt() const { return IsManned() ? LOCTEXT("LetGo", "Let go of the gun") : LOCTEXT("Man", "Take the gun"); }

void ASpectreSkyGun::Interact(APawn& User)
{
	ASpectreCharacter* Character = Cast<ASpectreCharacter>(&User);
	if (IsManned()) { LetGo(); }
	else if (Character && CanInteract()) { Man(*Character); }
}

void ASpectreSkyGun::Man(ASpectreCharacter& User)
{
	Gunner = &User;
	User.Occupy(this, 0.f);
	if (Downed == 0) { Reset(); }
	if (APlayerController* Controller = Cast<APlayerController>(User.GetController()))
	{
		Controller->SetControlRotation(FRotator(12.f, GetActorRotation().Yaw, 0.f));
		Controller->SetViewTargetWithBlend(this, 0.25f);
	}
	Announce(LOCTEXT("Bombers", "Fire at the bombers, a little ahead of them. Short bursts: a hot gun jams."));
}

void ASpectreSkyGun::LetGo()
{
	ASpectreCharacter* User = Gunner.Get();
	Gunner.Reset();
	if (!User) { return; }
	User->Occupy(nullptr);
	if (APlayerController* Controller = Cast<APlayerController>(User->GetController()))
	{
		Controller->SetViewTargetWithBlend(User, 0.25f);
		Controller->SetControlRotation(FRotator(-8.f, Controller->GetControlRotation().Yaw, 0.f));
	}
}

void ASpectreSkyGun::Reset()
{
	Bombers.Reset();
	Shots.Reset();
	Downed = 0;
	Shield = 1.f;
	Heat = 0.f;
	bJammed = false;
	NextBomber = 0.8f;
}

FVector ASpectreSkyGun::GetEye() const { return Sight->GetComponentLocation(); }

FVector ASpectreSkyGun::GetLead(const FBomber& Bomber) const
{
	const FVector Now = Bomber.GetLocation();
	const float Flight = FVector::Dist(Now, Head->GetComponentLocation()) / SpectreWarNumbers::ShotSpeed;
	return Now + Bomber.GetVelocity() * Flight;
}

void ASpectreSkyGun::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!ActiveWhen->ArePassing() || bDone) { return; }
	ASpectreCharacter* User = Gunner.Get();
	if (User && !User->GetCombat()->IsAlive()) { LetGo(); }
	if (!IsManned())
	{
		// They wait for whoever comes up the stairs. Nobody is bombed while reading a sign.
		Shots.Reset();
		Draw();
		return;
	}
	const AController* Controller = User->GetController();
	FRotator Aim = Controller ? Controller->GetControlRotation().GetNormalized() : GetActorRotation();
	Aim.Pitch = FMath::Clamp(Aim.Pitch, -4.f, 72.f);
	Aim.Roll = 0.f;
	Head->SetWorldRotation(Aim);

	SendBombers(DeltaSeconds);
	Fire(DeltaSeconds);
	MoveShots(DeltaSeconds);
	Draw();
	if (GetLeft() == 0) { Finish(); }
}

void ASpectreSkyGun::SendBombers(float DeltaSeconds)
{
	using namespace SpectreWarNumbers;
	NextBomber -= DeltaSeconds;
	const int32 Together = Downed < 3 ? 1 : Downed < 8 ? 2 : 3;
	const int32 Coming = Bombers.FilterByPredicate([](const FBomber& Bomber) { return !Bomber.bDropped; }).Num();
	if (NextBomber <= 0.f && Coming < FMath::Min(Together, GetLeft()))
	{
		const FVector Target = GetActorLocation() + GetActorRotation().RotateVector(Shielded);
		const FRotator From(0.f, GetActorRotation().Yaw + Random.FRandRange(-48.f, 48.f), 0.f);
		FBomber& Bomber = Bombers.AddDefaulted_GetRef();
		Bomber.To = Target;
		Bomber.From = FVector(FVector2D(Target), 0.0) + From.Vector() * Horizon + FVector(0.f, 0.f, GetActorLocation().Z + Random.FRandRange(1900.f, 4200.f));
		NextBomber = Random.FRandRange(0.9f, 2.2f);
	}

	USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this);
	for (FBomber& Bomber : Bombers)
	{
		Bomber.Way += DeltaSeconds / Approach;
		if (Bomber.bDropped || Bomber.Way < 1.f) { continue; }
		Bomber.bDropped = true;
		Shield -= SturdyWhen->ArePassing() ? SturdyBombDamage : BombDamage;
		if (Fights) { Fights->OnBlast.Broadcast(Bomber.GetLocation() - FVector(0.f, 0.f, 250.f), 900.f); }
		if (Gunner.IsValid()) { Gunner->AddShake(0.8f); }
		if (Shield > 0.01f) { Announce(FText::Format(LOCTEXT("Hit", "The shield holds: {0} left"), FText::AsPercent(Shield))); }
	}
	Bombers.RemoveAll([](const FBomber& Bomber) { return Bomber.Way > 1.7f; });
	if (Shield <= 0.01f)
	{
		++Restarts;
		Announce(LOCTEXT("ShieldGone", "The shield is gone. Once more, from the beginning."));
		Reset();
	}
}

void ASpectreSkyGun::Fire(float DeltaSeconds)
{
	using namespace SpectreWarNumbers;
	Heat = FMath::Max(Heat - CoolingPerSecond * DeltaSeconds, 0.f);
	bJammed = bJammed && Heat > FreeAt;
	NextShot -= DeltaSeconds;
	const bool bTrigger = Gunner.IsValid() && Gunner->IsHoldingTrigger();
	if (!bTrigger || bJammed) { NextShot = FMath::Max(NextShot, 0.f); return; }
	// More than one shot in a slow frame, so that nobody has a slower gun on a slower computer.
	while (NextShot <= 0.f && !bJammed)
	{
		NextShot += ShotEvery;
		Barrel = 1 - Barrel;
		const FVector Muzzle = Head->GetComponentLocation() + Head->GetComponentRotation().RotateVector(FVector(300.f, Barrel ? 52.f : -52.f, 10.f));
		// Both barrels meet where the sight points, far away.
		const FVector Aim = GetEye() + Sight->GetForwardVector() * 9000.0;
		Shots.Add({ Muzzle, (Aim - Muzzle).GetSafeNormal() * ShotSpeed });
		if (Sounds) { Sounds->Play(this, SpectreSounds::Shot, Muzzle, 0.8f, 0.62f); }
		Heat += CooledWhen->ArePassing() ? CooledHeatPerShot : HeatPerShot;
		if (Heat >= 1.f)
		{
			Heat = 1.f;
			bJammed = true;
			Announce(LOCTEXT("Jammed", "Too hot! Let go of the trigger."));
		}
	}
}

void ASpectreSkyGun::MoveShots(float DeltaSeconds)
{
	using namespace SpectreWarNumbers;
	USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this);
	for (FShot& Shot : Shots)
	{
		const FVector From = Shot.Position;
		Shot.Position += Shot.Velocity * DeltaSeconds;
		Shot.Life -= DeltaSeconds;
		for (FBomber& Bomber : Bombers)
		{
			if (Bomber.Health <= 0.f || Bomber.bDropped || FMath::PointDistToSegment(Bomber.GetLocation(), From, Shot.Position) > HitRadius) { continue; }
			Shot.Life = 0.f;
			Bomber.Health -= 1.f;
			if (Bomber.Health <= 0.f)
			{
				++Downed;
				if (Fights) { Fights->OnBlast.Broadcast(Bomber.GetLocation(), 700.f); }
			}
			break;
		}
	}
	Shots.RemoveAll([](const FShot& Shot) { return Shot.Life <= 0.f; });
	Bombers.RemoveAll([](const FBomber& Bomber) { return Bomber.Health <= 0.f; });
}

void ASpectreSkyGun::Draw()
{
	Hulls->ClearInstances();
	Engines->ClearInstances();
	Bolts->ClearInstances();
	for (const FBomber& Bomber : Bombers)
	{
		const FTransform Where(Bomber.GetVelocity().Rotation(), Bomber.GetLocation());
		auto Piece = [&Where](const FVector& At, const FVector& Size) { return FTransform(Where.GetRotation(), Where.TransformPosition(At), Size / 100.0); };
		Hulls->AddInstance(Piece(FVector::ZeroVector, FVector(520.f, 130.f, 110.f)), true);
		Hulls->AddInstance(Piece(FVector(-60.f, 0.f, 0.f), FVector(220.f, 640.f, 30.f)), true);
		Hulls->AddInstance(Piece(FVector(-60.f, -320.f, 20.f), FVector(360.f, 24.f, 190.f)), true);
		Hulls->AddInstance(Piece(FVector(-60.f, 320.f, 20.f), FVector(360.f, 24.f, 190.f)), true);
		Engines->AddInstance(Piece(FVector(-270.f, 0.f, 0.f), FVector(24.f, 90.f, 70.f)), true);
		Engines->AddInstance(Piece(FVector(262.f, 0.f, 20.f), FVector(12.f, 50.f, 24.f)), true);
	}
	for (const FShot& Shot : Shots) { Bolts->AddInstance(FTransform(Shot.Velocity.Rotation(), Shot.Position, FVector(3.6f, 0.13f, 0.13f)), true); }
}

void ASpectreSkyGun::Finish()
{
	bDone = true;
	Bombers.Reset();
	Shots.Reset();
	Draw();
	LetGo();
	Announce(LOCTEXT("SkyClear", "The sky is empty."));
	GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(EventId);
}

void ASpectreSkyGun::Announce(const FText& Notice) const
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (ASpectreHUD* Screen = Viewer ? Cast<ASpectreHUD>(Viewer->GetHUD()) : nullptr) { Screen->ShowNotice(Notice); }
}

// --- ASpectreWounded ---

ASpectreWounded::ASpectreWounded()
{
	PrimaryActorTick.bCanEverTick = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->SetSphereRadius(70.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_Pawn);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	SetRootComponent(Sphere);

	// Sitting against something, legs out.
	struct FShape { FVector At; FVector Size; };
	const FShape Shapes[] = {
		{ FVector(-14.f, 0.f, 34.f), FVector(28.f, 44.f, 62.f) },
		{ FVector(-14.f, 0.f, 78.f), FVector(22.f, 20.f, 24.f) },
		{ FVector(40.f, -13.f, 9.f), FVector(88.f, 16.f, 17.f) },
		{ FVector(40.f, 13.f, 9.f), FVector(88.f, 16.f, 17.f) },
		{ FVector(0.f, 28.f, 30.f), FVector(40.f, 12.f, 14.f) } };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Shapes); ++Index)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Body%d"), Index));
		Part->SetupAttachment(Sphere);
		Part->SetStaticMesh(Cube.Object);
		Part->SetRelativeLocation(Shapes[Index].At);
		Part->SetRelativeScale3D(Shapes[Index].Size / 100.0);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body.Add(Part);
	}
	ActiveWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("ActiveWhen"));
}

void ASpectreWounded::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	ActiveWhen->OnChanged.AddWeakLambda(this, [this](bool bPassing) { if (!bPassing) { PutDown(); } });
}

bool ASpectreWounded::CanInteract() const { return ActiveWhen->ArePassing() && !bSafe; }

FText ASpectreWounded::GetInteractionPrompt() const { return IsCarried() ? LOCTEXT("PutDown", "Put them down") : LOCTEXT("Lift", "Lift the wounded soldier"); }

void ASpectreWounded::Interact(APawn& User)
{
	ASpectreCharacter* Character = Cast<ASpectreCharacter>(&User);
	if (IsCarried()) { PutDown(); return; }
	if (!Character || !CanInteract()) { return; }
	Bearer = Character;
	Character->Occupy(this, SpectreWarNumbers::CarryingPace);
}

void ASpectreWounded::PutDown()
{
	ASpectreCharacter* Character = Bearer.Get();
	Bearer.Reset();
	if (!Character) { return; }
	Character->Occupy(nullptr);
	const FVector Feet = Character->GetActorLocation() - FVector(0.f, 0.f, Character->GetSimpleCollisionHalfHeight());
	SetActorLocationAndRotation(Feet + Character->GetActorForwardVector() * 70.0, Character->GetActorRotation());
}

void ASpectreWounded::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ASpectreCharacter* Character = Bearer.Get();
	if (!Character) { return; }
	if (!Character->GetCombat()->IsAlive()) { PutDown(); return; }
	// Over the shoulder.
	const FTransform Over(FRotator(0.f, 90.f, 70.f), FVector(8.f, 6.f, 52.f));
	SetActorTransform(Over * Character->GetActorTransform());
	if (Safety.IsInsideOrOn(Character->GetActorLocation()))
	{
		bSafe = true;
		PutDown();
		SetActorEnableCollision(false);
		if (ASpectreHUD* Screen = Cast<ASpectreHUD>(GetWorld()->GetFirstPlayerController()->GetHUD())) { Screen->ShowNotice(LOCTEXT("Safe", "Safe on board.")); }
		GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(EventId);
	}
}

#undef LOCTEXT_NAMESPACE

// Star Wars: The Spectre - what is thrown or put down in a fight: grenade, mine and turret (GDD 5.1).

#include "Combat/SpectreGadget.h"
#include "Combat/SpectreCombatArt.h"
#include "Combat/SpectreCombatAssets.h"
#include "Combat/SpectreCombatComponent.h"
#include "Combat/SpectreCombatSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

namespace SpectreGadgets
{
	constexpr float ThrowGravity = -1500.f;
	constexpr float ThrowSeconds = 0.75f;
	constexpr float ThrowDistance = 750.f;
	constexpr float FuseSeconds = 1.3f;
	/** The player gets time to step out of the ring, and nothing goes off in their face. */
	constexpr float HostileFuseSeconds = 2.2f;
	const FName HostileBlast(TEXT("HostileBlast"));
	const FName HostileMine(TEXT("HostileMine"));
	/** Close enough to go off before the fuse has burnt down. */
	constexpr float GrenadeReach = 170.f;
	constexpr float ArmSeconds = 1.f;
	constexpr float MineReach = 170.f;
	constexpr float MineClick = 0.25f;
	/** Long enough to step back out of the ring. */
	constexpr float HostileMineClick = 0.7f;
	constexpr float MineSeconds = 90.f;
	constexpr float UnfoldSeconds = 2.f;
	constexpr float TurretSeconds = 22.f;
	constexpr float TurretRange = 1900.f;
	constexpr float TurretPause = 0.42f;
	constexpr float TurretDamage = 6.f;
	const FVector Muzzle(24.f, 0.f, 78.f);
}

ASpectreGadget::ASpectreGadget()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

ASpectreGadget* ASpectreGadget::Deploy(USpectreCombatComponent& InThrower, ESpectreGadgetKind InKind, const FVector& Direction, const USpectreCombatComponent* Target)
{
	using namespace SpectreGadgets;
	const ACharacter* Hands = InThrower.GetCharacter();
	if (InKind == ESpectreGadgetKind::None || !Hands || !InThrower.GetWorld())
	{
		return nullptr;
	}
	const FVector Ahead = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, Hands->GetActorForwardVector());
	const FVector Floor = Hands->GetActorLocation() - FVector(0.f, 0.f, Hands->GetSimpleCollisionHalfHeight());
	const bool bThrown = InKind == ESpectreGadgetKind::Grenade;
	FVector From = bThrown ? InThrower.GetChestLocation() + Ahead * 30.0 : Floor + Ahead * 70.0 + FVector(0.f, 0.f, 2.f);
	// Never through a wall.
	FHitResult Hit;
	const FCollisionObjectQueryParams Solid(FCollisionObjectQueryParams::AllStaticObjects);
	if (InThrower.GetWorld()->LineTraceSingleByObjectType(Hit, Hands->GetActorLocation(), FVector(From.X, From.Y, Hands->GetActorLocation().Z), Solid)) { From = bThrown ? Hands->GetActorLocation() : Floor + FVector(0.f, 0.f, 2.f); }

	ASpectreGadget* Gadget = InThrower.GetWorld()->SpawnActor<ASpectreGadget>(ASpectreGadget::StaticClass(), From, Ahead.Rotation());
	if (Gadget)
	{
		Gadget->Thrower = &InThrower;
		Gadget->Kind = InKind;
		Gadget->bLanded = !bThrown;
		if (bThrown)
		{
			const FVector Lead = Gadget->IsHostile() || !Target ? FVector::ZeroVector : Target->GetOwner()->GetVelocity() * (ThrowSeconds * 0.8f);
			const FVector Goal = Target ? Target->GetOwner()->GetActorLocation() + Lead - FVector(0.f, 0.f, 80.f) : Floor + Ahead * ThrowDistance;
			Gadget->Velocity = (Goal - From) / ThrowSeconds - FVector(0.f, 0.f, ThrowGravity * ThrowSeconds * 0.5f);
		}
		Gadget->Build();
	}
	return Gadget;
}

void ASpectreGadget::Build()
{
	using namespace SpectreCombatArt;
	auto Add = [this](USceneComponent& Parent, EShape Shape, const FVector& At, const FVector& Size, const FLinearColor& Colour, bool bGlows)
	{
		UStaticMeshComponent* Part = AddPart(Parent, Shape, bGlows ? ELook::Core : ELook::Body, Colour);
		Part->SetRelativeLocation(At);
		Part->SetRelativeScale3D(Size / 100.0);
	};
	const FLinearColor Metal(0.12f, 0.13f, 0.14f);
	const FLinearColor Signal(9.f, 1.2f, 0.3f);
	const FLinearColor Friendly(0.5f, 3.f, 9.f);
	Head = NewObject<USceneComponent>(this, NAME_None, RF_Transient);
	Head->SetupAttachment(RootComponent);
	Head->RegisterComponent();
	if (IsHostile() && Kind != ESpectreGadgetKind::Turret)
	{
		const USpectreCombatLibrary* Library = GetGameInstance()->GetSubsystem<USpectreCombatLibrary>();
		const FSpectreAbilityData* Blast = Library ? Library->GetDatabase().Abilities.Find(Kind == ESpectreGadgetKind::Mine ? SpectreGadgets::HostileMine : SpectreGadgets::HostileBlast) : nullptr;
		const float Width = Blast ? Blast->Range / 50.f : 5.f;
		Warning = AddPart(*RootComponent, EShape::Cylinder, ELook::Halo, FLinearColor(1.f, 0.12f, 0.03f));
		Warning->SetRelativeLocation(FVector(0.f, 0.f, -4.f));
		Warning->SetRelativeScale3D(FVector(Width, Width, 0.012f));
		Warning->SetVisibility(false);
	}
	switch (Kind)
	{
	case ESpectreGadgetKind::Grenade:
		Add(*Head, EShape::Sphere, FVector::ZeroVector, FVector(13.f), Metal, false);
		Add(*Head, EShape::Cylinder, FVector::ZeroVector, FVector(14.f, 14.f, 2.f), Signal, true);
		break;
	case ESpectreGadgetKind::Mine:
		Add(*Head, EShape::Cylinder, FVector(0.f, 0.f, 3.f), FVector(42.f, 42.f, 6.f), Metal, false);
		Add(*Head, EShape::Sphere, FVector(0.f, 0.f, 6.f), FVector(9.f, 9.f, 6.f), Signal, true);
		break;
	default:
		for (int32 Leg = 0; Leg < 3; ++Leg)
		{
			const FVector Out = FRotator(0.f, 60.f + 120.f * Leg, 0.f).Vector();
			Add(*RootComponent, EShape::Cube, Out * 14.0 + FVector(0.f, 0.f, 6.f), FVector(12.f, 12.f, 12.f), Metal, false);
		}
		Add(*RootComponent, EShape::Cylinder, FVector(0.f, 0.f, 34.f), FVector(9.f, 9.f, 68.f), Metal, false);
		Add(*Head, EShape::Cube, FVector(0.f, 0.f, 78.f), FVector(30.f, 22.f, 18.f), Metal, false);
		Add(*Head, EShape::Cube, FVector(24.f, 0.f, 78.f), FVector(22.f, 6.f, 6.f), Metal, false);
		Add(*Head, EShape::Cube, FVector(0.f, 0.f, 88.f), FVector(16.f, 3.f, 3.f), Friendly, true);
		break;
	}
	Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transient);
	Light->SetupAttachment(Head);
	Light->SetRelativeLocation(FVector(0.f, 0.f, Kind == ESpectreGadgetKind::Turret ? 100.f : 16.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetCastShadows(false);
	Light->SetAttenuationRadius(260.f);
	Light->SetIntensity(0.f);
	Light->SetLightColor(Kind == ESpectreGadgetKind::Turret ? FLinearColor(0.1f, 0.5f, 1.f) : FLinearColor(1.f, 0.15f, 0.05f));
	Light->RegisterComponent();
}

bool ASpectreGadget::IsHostile() const
{
	return Thrower.IsValid() && Thrower->Team == ESpectreTeam::Enemies;
}

float ASpectreGadget::GetDangerTo(const USpectreCombatComponent& Fighter) const
{
	if (Kind != ESpectreGadgetKind::Grenade || !Thrower.IsValid() || !Thrower->IsHostileTo(Fighter)) { return 0.f; }
	const USpectreCombatLibrary* Library = GetGameInstance()->GetSubsystem<USpectreCombatLibrary>();
	const FSpectreAbilityData* Blast = Library ? Library->GetDatabase().Abilities.Find(SpectreGadgets::HostileBlast) : nullptr;
	return Blast ? Blast->Range : 0.f;
}

USpectreCombatComponent* ASpectreGadget::FindNearestEnemy(const FVector& From, float Range) const
{
	const USpectreCombatSubsystem* Fights = USpectreCombatSubsystem::Get(this);
	USpectreCombatComponent* Best = nullptr;
	double BestDistance = Range;
	for (USpectreCombatComponent* Other : Fights->GetFighters())
	{
		const double Distance = FVector::Dist(Other->GetOwner()->GetActorLocation(), From);
		if (Other->IsAlive() && Thrower->IsHostileTo(*Other) && Distance < BestDistance && Fights->HasLineOfSight(From + FVector(0.f, 0.f, 12.f), Other->GetChestLocation()))
		{
			Best = Other;
			BestDistance = Distance;
		}
	}
	return Best;
}

void ASpectreGadget::Tick(float DeltaSeconds)
{
	using namespace SpectreGadgets;
	Super::Tick(DeltaSeconds);
	if (!Thrower.IsValid())
	{
		Destroy();
		return;
	}
	Age += DeltaSeconds;
	if (!bLanded) { Fly(DeltaSeconds); }
	// It blinks faster the closer it gets.
	const float Fuse = IsHostile() ? HostileFuseSeconds : FuseSeconds;
	const float Urgency = Kind == ESpectreGadgetKind::Grenade ? Age / Fuse : Triggered >= 0.f ? 1.f : 0.f;
	const bool bBlink = FMath::Frac(Age * FMath::Lerp(1.2f, 9.f, Urgency)) < 0.5f;
	if (Light) { Light->SetIntensity(Kind == ESpectreGadgetKind::Turret ? 3.f : bBlink ? 8.f : 0.f); }

	switch (Kind)
	{
	case ESpectreGadgetKind::Grenade:
		if (Warning) { Warning->SetVisibility(Age >= ThrowSeconds * 0.8f); }
		if (Age >= Fuse) { GoOff(IsHostile() ? HostileBlast : FName(TEXT("FragBlast"))); }
		else if (!IsHostile() && Age >= ThrowSeconds * 0.7f && FindNearestEnemy(GetActorLocation(), GrenadeReach)) { GoOff(TEXT("FragBlast")); }
		break;
	case ESpectreGadgetKind::Mine:
		if (Warning) { Warning->SetVisibility(Age >= ArmSeconds); }
		if (Triggered >= 0.f)
		{
			Triggered += DeltaSeconds;
			if (Triggered >= (IsHostile() ? HostileMineClick : MineClick)) { GoOff(IsHostile() ? HostileMine : FName(TEXT("MineBlast"))); }
		}
		else if (Age >= MineSeconds) { Destroy(); }
		else if (Age >= ArmSeconds) { WatchForFeet(); }
		break;
	default:
		if (Age >= TurretSeconds) { Destroy(); }
		else { Shoot(DeltaSeconds); }
		break;
	}
}

void ASpectreGadget::Fly(float DeltaSeconds)
{
	Velocity.Z += SpectreGadgets::ThrowGravity * DeltaSeconds;
	const FVector From = GetActorLocation();
	const FVector To = From + Velocity * DeltaSeconds;
	FHitResult Hit;
	if (GetWorld()->SweepSingleByObjectType(Hit, From, To, FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllStaticObjects), FCollisionShape::MakeSphere(7.f)))
	{
		SetActorLocation(Hit.Location);
		// Bounces off walls, rolls out on the floor.
		Velocity = Velocity.MirrorByVector(Hit.ImpactNormal) * 0.35;
		bLanded = Hit.ImpactNormal.Z > 0.7f && Velocity.Size() < 160.0;
	}
	else { SetActorLocation(To); }
	Head->AddLocalRotation(FRotator(620.f * DeltaSeconds, 0.f, 0.f));
}

void ASpectreGadget::WatchForFeet()
{
	// It does not know who put it there, but whoever put it there does: only the others are careless enough to be close.
	const FVector Here = GetActorLocation();
	for (const USpectreCombatComponent* Other : USpectreCombatSubsystem::Get(this)->GetFighters())
	{
		if (Other->IsAlive() && Thrower->IsHostileTo(*Other) && FVector::Dist2D(Other->GetOwner()->GetActorLocation(), Here) < SpectreGadgets::MineReach && FMath::Abs(Other->GetOwner()->GetActorLocation().Z - Here.Z) < 180.0)
		{
			Triggered = 0.f;
			return;
		}
	}
}

void ASpectreGadget::Shoot(float DeltaSeconds)
{
	using namespace SpectreGadgets;
	const float Unfolded = FMath::Clamp(Age / UnfoldSeconds, 0.05f, 1.f);
	SetActorScale3D(FVector(1.f, 1.f, Unfolded));
	if (Unfolded < 1.f)
	{
		return;
	}
	const FVector From = GetActorLocation() + FVector(0.f, 0.f, Muzzle.Z);
	const USpectreCombatComponent* Target = FindNearestEnemy(From, TurretRange);
	NextShot -= DeltaSeconds;
	if (!Target)
	{
		return;
	}
	const FVector Direction = (Target->GetChestLocation() - From).GetSafeNormal();
	Head->SetWorldRotation(FRotator(0.f, Direction.Rotation().Yaw, 0.f));
	if (NextShot <= 0.f)
	{
		NextShot = TurretPause;
		FSpectreStrike Strike;
		Strike.bRanged = true;
		Strike.Damage = TurretDamage;
		Strike.PostureDamage = 5.f;
		Strike.Stagger = 12.f;
		USpectreCombatSubsystem::Get(this)->FireBolt(*Thrower, From + Direction * Muzzle.X, FMath::VRandCone(Direction, 0.02f), Strike);
	}
}

void ASpectreGadget::GoOff(FName AbilityId)
{
	const USpectreCombatLibrary* Library = GetGameInstance()->GetSubsystem<USpectreCombatLibrary>();
	if (const FSpectreAbilityData* Ability = Library ? Library->GetDatabase().Abilities.Find(AbilityId) : nullptr)
	{
		USpectreCombatSubsystem::Get(this)->Blast(*Thrower, *Ability, GetActorLocation() + FVector(0.f, 0.f, 25.f));
	}
	Destroy();
}

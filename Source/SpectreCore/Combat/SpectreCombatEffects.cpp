// Star Wars: The Spectre - sparks, flashes, bolts, burn marks and sounds of a fight.

#include "Combat/SpectreCombatEffects.h"
#include "Combat/SpectreCombatArt.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace SpectreCombatArt;

namespace
{
	constexpr int32 MaxSparks = 256;
	constexpr int32 MaxBolts = 48;
	constexpr int32 MaxLights = 4;
	constexpr int32 MaxWaves = 2;
	constexpr int32 MaxBurns = 20;
	constexpr float WaveSeconds = 0.38f;
	constexpr float Gravity = -900.f;

	const FLinearColor Hot(1.f, 0.55f, 0.18f);
	const FLinearColor White(1.f, 0.95f, 0.85f);
	const FLinearColor ForceBlue(0.35f, 0.6f, 1.f);

	FLinearColor WeaponColour(const USpectreCombatComponent* Fighter, const FLinearColor& Otherwise)
	{
		return Fighter && Fighter->IsReady() ? Fighter->GetFighter().Data->WeaponColour : Otherwise;
	}

	bool HasSaber(const USpectreCombatComponent* Fighter)
	{
		return Fighter && Fighter->IsReady() && Fighter->GetFighter().Data->Weapon == ESpectreWeapon::Lightsaber;
	}
}

ASpectreCombatEffects::ASpectreCombatEffects()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	auto MakeInstances = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->bVisibleInRayTracing = false;
		Mesh->SetNumCustomDataFloats(3);
		// Instances move every frame; the bounds of all of them together never cull anything useful.
		Mesh->SetBoundsScale(100.f);
		return Mesh;
	};
	SparkMesh = MakeInstances(TEXT("Sparks"));
	BoltMesh = MakeInstances(TEXT("Bolts"));
}

void ASpectreCombatEffects::BeginPlay()
{
	Super::BeginPlay();
	Sounds = USpectreSoundBank::Load();

	SparkMesh->SetStaticMesh(GetShape(EShape::Cube));
	SparkMesh->SetMaterial(0, GetMaterial(ELook::Spark));
	BoltMesh->SetStaticMesh(GetShape(EShape::Cylinder));
	BoltMesh->SetMaterial(0, GetMaterial(ELook::Spark));
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	SparkMesh->AddInstances(TArray<FTransform>{ Hidden }, false);
	for (int32 Index = 1; Index < MaxSparks; ++Index) { SparkMesh->AddInstance(Hidden); }
	for (int32 Index = 0; Index < MaxBolts; ++Index) { BoltMesh->AddInstance(Hidden); }

	for (int32 Index = 0; Index < MaxLights; ++Index)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetupAttachment(RootComponent);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetCastShadows(false);
		Light->SetAttenuationRadius(500.f);
		Light->SetVisibility(false);
		Light->RegisterComponent();
		Lights.Add(Light);
	}
	Flashes.SetNum(MaxLights);
	for (int32 Index = 0; Index < MaxWaves; ++Index)
	{
		UStaticMeshComponent* Wave = AddPart(*RootComponent, EShape::Sphere, ELook::Shockwave, ForceBlue);
		Wave->SetVisibility(false);
		WaveMeshes.Add(Wave);
	}
	Waves.SetNum(MaxWaves);

	Subsystem = USpectreCombatSubsystem::Get(this);
	Subsystem->OnImpact.AddUObject(this, &ThisClass::HandleImpact);
	Subsystem->OnEvent.AddUObject(this, &ThisClass::HandleEvent);
	Subsystem->OnForce.AddUObject(this, &ThisClass::HandleForce);
	Subsystem->OnDeath.AddUObject(this, &ThisClass::HandleDeath);
	Subsystem->OnBlast.AddUObject(this, &ThisClass::HandleBlast);
}

void ASpectreCombatEffects::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Subsystem)
	{
		Subsystem->OnImpact.RemoveAll(this);
		Subsystem->OnEvent.RemoveAll(this);
		Subsystem->OnForce.RemoveAll(this);
		Subsystem->OnDeath.RemoveAll(this);
		Subsystem->OnBlast.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ASpectreCombatEffects::Play(FName Sound, const FVector& Location, float Volume, float Pitch)
{
	if (Sounds) { Sounds->Play(this, Sound, Location, Volume, Pitch); }
}

// --- What happens in the fight ---

void ASpectreCombatEffects::HandleImpact(const FSpectreImpact& Impact)
{
	const FVector& At = Impact.Location;
	const FLinearColor Blade = WeaponColour(Impact.Attacker, Hot);
	if (!Impact.Defender)
	{
		// The level: a bolt or blade burns a mark into it.
		Sparks(At, Impact.Normal, Hot, 12, 420.f, 0.7f);
		Flash(At, Impact.bRanged ? Blade : Hot, 6.f, 0.12f);
		Scorch(At, Impact.Normal, Impact.bRanged ? 9.f : 14.f);
		Play(SpectreSounds::BoltImpact, At, Impact.bRanged ? 0.8f : 0.5f);
		return;
	}
	if (Impact.bFinisher)
	{
		Sparks(At, Impact.Normal, Hot, 60, 780.f, 0.9f);
		Flash(At, White, 30.f, 0.28f);
		Play(SpectreSounds::Finisher, At);
		return;
	}
	const bool bForce = !Impact.bRanged && Impact.Attacker && Impact.Attacker->GetFighter().FindAbility(Impact.MoveId);
	const bool bFist = !Impact.bRanged && Impact.Attacker && Impact.Attacker->GetFighter().Data->Weapon == ESpectreWeapon::BareHands;
	switch (Impact.Result.Outcome)
	{
	case ESpectreHitOutcome::Avoided:
		break;
	case ESpectreHitOutcome::Parried:
		// The brightest thing in a fight: the reward for the best answer.
		Sparks(At, Impact.Normal + FVector(0.f, 0.f, 0.6f), White, 46, 900.f, 0.95f);
		Flash(At, White, 34.f, 0.2f);
		Play(Impact.bRanged ? SpectreSounds::Deflect : SpectreSounds::Parry, At);
		break;
	case ESpectreHitOutcome::Blocked:
		Sparks(At, Impact.Normal + FVector(0.f, 0.f, 0.3f), Hot, 16, 520.f, 0.8f);
		Flash(At, WeaponColour(Impact.Defender, Hot), 10.f, 0.12f);
		Play(Impact.bDeflected ? SpectreSounds::Deflect : SpectreSounds::Clash, At, 0.75f);
		break;
	case ESpectreHitOutcome::GuardBroken:
		Sparks(At, Impact.Normal, Hot, 40, 760.f, 1.f);
		Flash(At, Hot, 26.f, 0.22f);
		Play(SpectreSounds::GuardBreak, At);
		break;
	case ESpectreHitOutcome::Hit:
	case ESpectreHitOutcome::Killed:
		if (!bForce && !bFist)
		{
			Sparks(At, Impact.Normal + FVector(0.f, 0.f, 0.3f), Hot, 22, 560.f, 0.75f);
			Flash(At, Blade, 12.f, 0.12f);
		}
		Play(HasSaber(Impact.Attacker) && !Impact.bRanged && !bForce ? SpectreSounds::SaberHit : SpectreSounds::BodyHit, At, bForce ? 0.6f : 1.f);
		break;
	}
	if (Impact.Result.bPostureBroken)
	{
		Play(SpectreSounds::Exposed, At);
	}
}

void ASpectreCombatEffects::HandleEvent(USpectreCombatComponent& Fighter, const FSpectreCombatEvent& Event)
{
	const FSpectreMove* Move = Fighter.GetFighter().Moveset->Find(Event.Id);
	FVector Base;
	FVector Tip;
	Fighter.GetBlade(Base, Tip);
	switch (Event.Type)
	{
	case ESpectreCombatEventType::MoveStarted:
		if (Event.Id == SpectreMoves::Dodge) { Play(SpectreSounds::Dodge, Base); }
		else if (Move && Move->IsAttack() && Move->Kind != ESpectreStrikeKind::Normal && Fighter.Team == ESpectreTeam::Enemies)
		{
			// Heard as well as seen (GDD 18). A charge sounds lower than a guard-breaker.
			Play(SpectreSounds::Danger, Base, 1.f, Move->Kind == ESpectreStrikeKind::Unblockable ? 0.72f : 1.f);
		}
		break;
	case ESpectreCombatEventType::StrikeBegan:
		if (Move && Move->Shots == 0)
		{
			const bool bHeavy = Move->Stagger >= 50.f;
			Play(HasSaber(&Fighter) ? (bHeavy ? SpectreSounds::SaberHeavy : SpectreSounds::SaberSwing) : SpectreSounds::Swing, Tip, 0.8f, bHeavy && !HasSaber(&Fighter) ? 0.8f : 1.f);
		}
		break;
	case ESpectreCombatEventType::ShotFired:
		Sparks(Tip, (Tip - Base).GetSafeNormal(), Fighter.GetFighter().Data->WeaponColour, 5, 700.f, 0.3f);
		Flash(Tip, Fighter.GetFighter().Data->WeaponColour, 14.f, 0.09f);
		Play(SpectreSounds::Shot, Tip, 1.f, Move && Move->Shots == 1 ? 0.8f : 1.f);
		break;
	default:
		break;
	}
}

void ASpectreCombatEffects::HandleForce(USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Direction)
{
	FWave& Wave = Waves[NextWave];
	WaveMeshes[NextWave]->SetVisibility(true);
	NextWave = (NextWave + 1) % MaxWaves;
	Wave.Origin = User.GetChestLocation();
	Wave.Direction = Direction;
	Wave.Age = 0.f;
	Wave.bInwards = Ability.Impulse < 0.f;
	Play(Wave.bInwards ? SpectreSounds::ForcePull : SpectreSounds::ForcePush, Wave.Origin);
}

void ASpectreCombatEffects::HandleDeath(USpectreCombatComponent& Fighter)
{
	if (Fighter.IsReady() && Fighter.GetFighter().Data->Figure != ESpectreFigure::Person)
	{
		const FVector At = Fighter.GetChestLocation();
		Sparks(At, FVector::UpVector, Hot, 50, 640.f, 1.f);
		Flash(At, Hot, 24.f, 0.3f);
		Play(SpectreSounds::DroidBreak, At);
	}
}

void ASpectreCombatEffects::HandleBlast(const FVector& Origin, float Range)
{
	Sparks(Origin, FVector::UpVector, Hot, 90, Range * 2.2f, 1.f);
	Flash(Origin, Hot, 90.f, 0.35f);
	Scorch(Origin, FVector::UpVector, 90.f);
	Play(SpectreSounds::GuardBreak, Origin, 1.f, 0.55f);
	Play(SpectreSounds::DroidBreak, Origin, 1.f, 0.7f);
}

// --- Pools ---

void ASpectreCombatEffects::Sparks(const FVector& Location, const FVector& Normal, const FLinearColor& Colour, int32 Count, float Speed, float Spread)
{
	for (int32 Index = 0; Index < Count && LiveSparks.Num() < MaxSparks; ++Index)
	{
		FSpark& Spark = LiveSparks.AddDefaulted_GetRef();
		const FVector Direction = (Normal.GetSafeNormal() + FMath::VRand() * Spread).GetSafeNormal();
		Spark.Position = Location + Direction * 3.0;
		Spark.Velocity = Direction * Speed * FMath::FRandRange(0.3f, 1.f);
		Spark.Colour = Colour * FMath::FRandRange(6.f, 14.f);
		Spark.Life = FMath::FRandRange(0.18f, 0.55f);
		Spark.Length = FMath::FRandRange(0.6f, 1.4f);
	}
}

void ASpectreCombatEffects::Flash(const FVector& Location, const FLinearColor& Colour, float Intensity, float Seconds)
{
	UPointLightComponent* Light = Lights[NextLight];
	const float Brightest = FMath::Max(Colour.GetMax(), 0.01f);
	Light->SetWorldLocation(Location);
	Light->SetLightColor(Colour / Brightest);
	Light->SetIntensity(Intensity);
	Light->SetVisibility(true);
	Flashes[NextLight] = { Seconds, Seconds, Intensity };
	NextLight = (NextLight + 1) % MaxLights;
}

void ASpectreCombatEffects::Scorch(const FVector& Location, const FVector& Normal, float Size)
{
	if (Burns.Num() < MaxBurns)
	{
		UDecalComponent* Burn = NewObject<UDecalComponent>(this);
		Burn->SetupAttachment(RootComponent);
		Burn->SetDecalMaterial(GetMaterial(ELook::Scorch));
		Burn->CreateDynamicMaterialInstance();
		Burn->SetFadeScreenSize(0.004f);
		Burn->RegisterComponent();
		Burns.Add(Burn);
		BurnHeat.AddDefaulted();
	}
	const int32 Index = Burns.Num() < MaxBurns ? Burns.Num() - 1 : NextBurn;
	NextBurn = (Index + 1) % MaxBurns;
	Burns[Index]->DecalSize = FVector(8.f, Size, Size);
	FRotator Rotation = (-Normal).Rotation();
	Rotation.Roll = FMath::FRandRange(0.f, 360.f);
	Burns[Index]->SetWorldLocationAndRotation(Location, Rotation);
	BurnHeat[Index].Heat = 1.f;
}

// --- Time ---

void ASpectreCombatEffects::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateSparks(DeltaTime);
	UpdateBolts();
	UpdateWaves(DeltaTime);

	for (int32 Index = 0; Index < Flashes.Num(); ++Index)
	{
		FFlash& Flash = Flashes[Index];
		if (Flash.Life > 0.f)
		{
			Flash.Life -= DeltaTime;
			const float Left = FMath::Clamp(Flash.Life / Flash.Seconds, 0.f, 1.f);
			Lights[Index]->SetIntensity(Flash.Intensity * Left * Left);
			Lights[Index]->SetVisibility(Left > 0.f);
		}
	}
	for (int32 Index = 0; Index < Burns.Num(); ++Index)
	{
		if (BurnHeat[Index].Heat > 0.f)
		{
			BurnHeat[Index].Heat = FMath::Max(BurnHeat[Index].Heat - DeltaTime * 0.7f, 0.f);
			if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Burns[Index]->GetDecalMaterial())) { Material->SetScalarParameterValue(TEXT("Heat"), BurnHeat[Index].Heat); }
		}
	}
}

void ASpectreCombatEffects::UpdateSparks(float DeltaTime)
{
	for (int32 Index = LiveSparks.Num() - 1; Index >= 0; --Index)
	{
		FSpark& Spark = LiveSparks[Index];
		Spark.Life -= DeltaTime;
		if (Spark.Life <= 0.f)
		{
			LiveSparks.RemoveAtSwap(Index);
			continue;
		}
		Spark.Velocity.Z += Gravity * DeltaTime;
		Spark.Velocity *= 1.f - FMath::Min(DeltaTime * 1.6f, 1.f);
		Spark.Position += Spark.Velocity * DeltaTime;
	}
	const int32 Shown = FMath::Max(LiveSparks.Num(), ShownSparks);
	if (Shown == 0)
	{
		return;
	}
	TArray<FTransform> Transforms;
	Transforms.Reserve(Shown);
	for (int32 Index = 0; Index < Shown; ++Index)
	{
		if (!LiveSparks.IsValidIndex(Index))
		{
			Transforms.Emplace(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
			continue;
		}
		const FSpark& Spark = LiveSparks[Index];
		const float Fade = FMath::Clamp(Spark.Life / 0.2f, 0.f, 1.f);
		const float Length = FMath::Clamp(static_cast<float>(Spark.Velocity.Size()) * 0.022f, 1.f, 14.f) * Spark.Length;
		Transforms.Emplace(FRotationMatrix::MakeFromX(Spark.Velocity).ToQuat(), Spark.Position, FVector(Length, 0.5f * Fade, 0.5f * Fade) / 100.f);
		const float Values[] = { Spark.Colour.R * Fade, Spark.Colour.G * Fade, Spark.Colour.B * Fade };
		SparkMesh->SetCustomData(Index, Values, false);
	}
	SparkMesh->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	ShownSparks = LiveSparks.Num();
}

void ASpectreCombatEffects::UpdateBolts()
{
	const TArray<FSpectreBolt>& Bolts = Subsystem->GetBolts();
	const int32 Live = FMath::Min(Bolts.Num(), MaxBolts);
	const int32 Shown = FMath::Max(Live, ShownBolts);
	if (Shown == 0)
	{
		return;
	}
	TArray<FTransform> Transforms;
	Transforms.Reserve(Shown);
	for (int32 Index = 0; Index < Shown; ++Index)
	{
		if (Index >= Live)
		{
			Transforms.Emplace(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
			continue;
		}
		const FSpectreBolt& Bolt = Bolts[Index];
		Transforms.Emplace(FRotationMatrix::MakeFromZ(Bolt.Velocity).ToQuat(), Bolt.Position, FVector(3.4f, 3.4f, 70.f) / 100.f);
		const FLinearColor Colour = FLinearColor::LerpUsingHSV(Bolt.Colour, FLinearColor::White, 0.15f) * 22.f;
		const float Values[] = { Colour.R, Colour.G, Colour.B };
		BoltMesh->SetCustomData(Index, Values, false);
	}
	BoltMesh->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
	ShownBolts = Live;
}

void ASpectreCombatEffects::UpdateWaves(float DeltaTime)
{
	for (int32 Index = 0; Index < Waves.Num(); ++Index)
	{
		FWave& Wave = Waves[Index];
		if (Wave.Age >= WaveSeconds)
		{
			continue;
		}
		Wave.Age += DeltaTime;
		const float Progress = FMath::Clamp(Wave.Age / WaveSeconds, 0.f, 1.f);
		const float Along = Wave.bInwards ? 1.f - Progress : Progress;
		const float Eased = 1.f - FMath::Square(1.f - Along);
		UStaticMeshComponent* Mesh = WaveMeshes[Index];
		Mesh->SetWorldLocationAndRotation(Wave.Origin + Wave.Direction * (60.f + 620.f * Eased), Wave.Direction.Rotation());
		// Flattened along its path: a front, not a ball.
		Mesh->SetWorldScale3D(FVector(0.5f + 1.2f * Eased, 0.9f + 5.f * Eased, 0.9f + 3.2f * Eased));
		if (UMaterialInstanceDynamic* Material = Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)))
		{
			Material->SetVectorParameterValue(TEXT("Color"), ForceBlue * (1.6f * FMath::Square(1.f - Progress)));
		}
		Mesh->SetVisibility(Progress < 1.f);
	}
}

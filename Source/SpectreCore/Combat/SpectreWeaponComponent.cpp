// Star Wars: The Spectre - the weapon a fighter holds: blade, glow, trail and hum (GDD 5.4).

#include "Combat/SpectreWeaponComponent.h"
#include "Combat/SpectreCombatArt.h"
#include "Combat/SpectreCombatComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"

using namespace SpectreCombatArt;

namespace
{
	const FLinearColor Metal(0.32f, 0.33f, 0.35f);
	const FLinearColor DarkMetal(0.05f, 0.05f, 0.06f);
	constexpr float HiltLength = 14.f;
	constexpr float IgniteSeconds = 0.16f;
	constexpr float SightLength = 2600.f;

	/** A core is nearly white; the colour is in the light around it. */
	FLinearColor CoreColour(const FLinearColor& Colour) { return FLinearColor::LerpUsingHSV(FLinearColor::White, Colour, 0.35f) * 9.f; }
	FLinearColor HaloColour(const FLinearColor& Colour) { return Colour * 7.f; }

	void Tint(UStaticMeshComponent* Part, const FLinearColor& Colour)
	{
		if (UMaterialInstanceDynamic* Material = Part ? Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)) : nullptr)
		{
			Material->SetVectorParameterValue(TEXT("Color"), Colour);
		}
	}
}

USpectreWeaponComponent::USpectreWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	SetUsingAbsoluteLocation(true);
	SetUsingAbsoluteRotation(true);
	SetUsingAbsoluteScale(true);
}

void USpectreWeaponComponent::SetRod(UStaticMeshComponent& Rod, float From, float To, float Radius) const
{
	// The engine cylinder stands along Z, 100 high and 100 wide.
	Rod.SetRelativeLocationAndRotation(FVector((From + To) * 0.5f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f));
	Rod.SetRelativeScale3D(FVector(Radius / 50.f, Radius / 50.f, FMath::Max(To - From, 0.1f) / 100.f));
}

UStaticMeshComponent* USpectreWeaponComponent::AddRod(float From, float To, float Radius, bool bGlows, const FLinearColor& PartColour)
{
	UStaticMeshComponent* Rod = AddPart(*this, EShape::Cylinder, bGlows ? ELook::Core : ELook::Body, PartColour);
	SetRod(*Rod, From, To, Radius);
	return Parts.Add_GetRef(Rod);
}

UStaticMeshComponent* USpectreWeaponComponent::AddBox(const FVector& Min, const FVector& Max, bool bGlows, const FLinearColor& PartColour)
{
	UStaticMeshComponent* Box = AddPart(*this, EShape::Cube, bGlows ? ELook::Core : ELook::Body, PartColour);
	Box->SetRelativeLocation((Min + Max) * 0.5);
	Box->SetRelativeScale3D((Max - Min) / 100.0);
	return Parts.Add_GetRef(Box);
}

void USpectreWeaponComponent::AddGlowingBlade(float From, float To, float Radius)
{
	FBlade& Blade = Blades.AddDefaulted_GetRef();
	Blade.Core = AddRod(From, To, Radius, true, CoreColour(Colour));
	Blade.Halo = AddPart(*this, EShape::Cylinder, ELook::Halo, HaloColour(Colour));
	Parts.Add(Blade.Halo);
	Blade.From = From;
	Blade.To = To;
	Blade.Radius = Radius;
}

void USpectreWeaponComponent::Build(USpectreCombatComponent& InCombat)
{
	Combat = &InCombat;
	AddTickPrerequisiteComponent(Combat);
	const FSpectreFighter& Fighter = Combat->GetFighter();
	Colour = Fighter.Data->WeaponColour;
	Reach = Fighter.Moveset->BladeLength;
	Extension = Combat->GetState().bArmed ? 1.f : 0.f;
	SetWorldScale3D(FVector(Fighter.Data->GetScale()));

	for (UStaticMeshComponent* Part : Parts) { Part->DestroyComponent(); }
	Parts.Reset();
	Blades.Reset();
	Sight = nullptr;
	switch (Fighter.Data->Weapon)
	{
	case ESpectreWeapon::Lightsaber:
		AddRod(-HiltLength, HiltLength * 0.75f, 2.1f, false, Metal);
		AddRod(-6.f, 5.f, 2.5f, false, DarkMetal);
		AddRod(HiltLength * 0.7f, HiltLength, 2.7f, false, Metal);
		AddGlowingBlade(HiltLength, Reach, 1.5f);
		LightIntensity = 7.f;
		break;
	case ESpectreWeapon::Vibroblade:
		AddRod(-11.f, 9.f, 2.f, false, DarkMetal);
		AddBox(FVector(8.f, -1.4f, -6.f), FVector(11.f, 1.4f, 6.f), false, Metal);
		AddBox(FVector(11.f, -0.6f, -2.6f), FVector(Reach, 0.6f, 2.6f), false, Metal);
		AddBox(FVector(11.f, -0.4f, 2.4f), FVector(Reach, 0.4f, 3.4f), true, Colour * 6.f);
		LightIntensity = 0.8f;
		break;
	case ESpectreWeapon::Blaster:
		AddBox(FVector(-2.f, -1.6f, -12.f), FVector(4.f, 1.6f, 0.f), false, DarkMetal);
		AddBox(FVector(-14.f, -2.6f, -2.f), FVector(30.f, 2.6f, 6.f), false, DarkMetal);
		AddBox(FVector(-32.f, -1.8f, -6.f), FVector(-14.f, 1.8f, 4.f), false, Metal);
		AddRod(30.f, Reach, 1.7f, false, Metal);
		AddRod(Reach - 8.f, Reach - 1.f, 2.5f, false, DarkMetal);
		AddBox(FVector(0.f, -1.f, 6.f), FVector(14.f, 1.f, 9.f), false, Metal);
		Sight = AddRod(Reach, Reach + SightLength, 0.35f, true, Colour * 5.f);
		Sight->SetVisibility(false);
		LightIntensity = 0.f;
		break;
	case ESpectreWeapon::Polearm:
		AddRod(-70.f, Reach - 26.f, 1.9f, false, Metal);
		AddRod(-16.f, 16.f, 2.4f, false, DarkMetal);
		AddGlowingBlade(Reach - 26.f, Reach, 2.f);
		AddGlowingBlade(-92.f, -70.f, 2.f);
		LightIntensity = 4.f;
		break;
	case ESpectreWeapon::ShockBaton:
		AddRod(-12.f, 12.f, 2.2f, false, DarkMetal);
		AddRod(12.f, Reach - 24.f, 1.7f, false, Metal);
		AddGlowingBlade(Reach - 24.f, Reach, 1.6f);
		LightIntensity = 2.f;
		break;
	case ESpectreWeapon::BareHands:
		LightIntensity = 0.f;
		break;
	}

	if (LightIntensity > 0.f && !Light)
	{
		// One light per weapon and never a shadow: this is the budget for a crowd of them.
		Light = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
		Light->SetupAttachment(this);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetCastShadows(false);
		Light->SetAttenuationRadius(420.f);
		Light->SetSourceRadius(2.f);
		Light->SetSourceLength(Reach * 0.7f);
		Light->SetVolumetricScatteringIntensity(0.f);
		Light->RegisterComponent();
	}
	if (Light)
	{
		Light->SetRelativeLocationAndRotation(FVector(Reach * 0.55f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f));
	}
	if (!TrailMesh && FApp::CanEverRender())
	{
		TrailMesh = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		TrailMesh->SetupAttachment(this);
		TrailMesh->SetUsingAbsoluteLocation(true);
		TrailMesh->SetUsingAbsoluteRotation(true);
		TrailMesh->SetUsingAbsoluteScale(true);
		TrailMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TrailMesh->SetCastShadow(false);
		TrailMesh->bAffectDynamicIndirectLighting = false;
		TrailMesh->bVisibleInRayTracing = false;
		TrailMesh->RegisterComponent();
	}
	SetColour(Colour);

	if (Fighter.Data->Weapon == ESpectreWeapon::Lightsaber && !Hum)
	{
		const USpectreSoundBank* Bank = USpectreSoundBank::Load();
		if (USoundBase* Loop = Bank ? Bank->FindFirst(SpectreSounds::Hum) : nullptr)
		{
			Hum = NewObject<UAudioComponent>(GetOwner(), NAME_None, RF_Transient);
			Hum->SetupAttachment(this);
			Hum->SetSound(Loop);
			Hum->AttenuationSettings = Bank->Attenuation;
			Hum->bAutoActivate = false;
			Hum->RegisterComponent();
		}
	}
}

void USpectreWeaponComponent::SetColour(const FLinearColor& InColour)
{
	Colour = InColour;
	for (const FBlade& Blade : Blades)
	{
		Tint(Blade.Core, CoreColour(Colour));
		Tint(Blade.Halo, HaloColour(Colour));
	}
	if (Light)
	{
		// Hue only; brightness is the same for every blade colour.
		const float Brightest = FMath::Max(Colour.GetMax(), 0.01f);
		Light->SetLightColor(Colour / Brightest);
	}
	if (TrailMesh)
	{
		TrailMesh->SetMaterial(0, GetMaterial(ELook::Trail));
	}
}

void USpectreWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Combat || !Combat->IsReady())
	{
		return;
	}
	const FSpectreCombatState& State = Combat->GetState();
	const bool bSaber = Combat->GetFighter().Data->Weapon == ESpectreWeapon::Lightsaber;
	const bool bLit = State.bArmed && State.IsAlive();
	if (bLit != bWasLit)
	{
		bWasLit = bLit;
		USpectreSoundBank* Bank = Hum && bSaber ? USpectreSoundBank::Load() : nullptr;
		if (Bank) { Bank->Play(this, bLit ? SpectreSounds::Ignite : SpectreSounds::Retract, GetComponentLocation()); }
	}
	Extension = FMath::FInterpConstantTo(Extension, bLit ? 1.f : 0.f, DeltaTime, 1.f / IgniteSeconds);

	FVector Base;
	FVector Tip;
	Combat->GetBlade(Base, Tip);
	FVector Direction = (Tip - Base).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	if (bSaber && !State.bArmed && Extension <= 0.f)
	{
		// On the belt.
		const FTransform Space = Combat->GetPoseSpace();
		const FVector Hip = SpectrePose::GetPelvis(Combat->GetPose()) + FVector(3.f, -19.f, 4.f);
		Base = USpectreCombatComponent::ToWorld(Space, Combat->GetPose(), Hip);
		Direction = Space.TransformVectorNoScale(FVector(0.15f, 0.f, -1.f)).GetSafeNormal();
	}
	// Edges and sights face the way the weapon moves or stay upright.
	SetWorldLocationAndRotation(Base, FRotationMatrix::MakeFromXZ(Direction, FVector::UpVector).ToQuat());

	const float Flicker = 1.f + 0.05f * FMath::Sin(GetWorld()->GetTimeSeconds() * 61.f) * FMath::Sin(GetWorld()->GetTimeSeconds() * 23.f);
	for (const FBlade& Blade : Blades)
	{
		const float To = FMath::Lerp(Blade.From, Blade.To, Extension);
		SetRod(*Blade.Core, Blade.From, To, Blade.Radius);
		SetRod(*Blade.Halo, Blade.From - 1.f, To + 3.f * Extension, Blade.Radius * 4.2f * Flicker);
		Blade.Core->SetVisibility(Extension > 0.01f);
		Blade.Halo->SetVisibility(Extension > 0.01f);
	}
	if (Light)
	{
		Light->SetIntensity(LightIntensity * Extension * Flicker);
		Light->SetVisibility(Extension > 0.01f);
	}

	const float Speed = DeltaTime > 0.f ? FVector::Dist(Tip, PreviousTip) / DeltaTime : 0.f;
	PreviousTip = Tip;
	TipSpeed = FMath::FInterpTo(TipSpeed, FMath::Min(Speed, 3000.f), DeltaTime, 14.f);
	if (Hum)
	{
		const bool bHums = bSaber && Extension > 0.f;
		if (bHums && !Hum->IsPlaying()) { Hum->Play(FMath::FRand()); }
		if (!bHums && Hum->IsPlaying()) { Hum->Stop(); }
		// Moving air: the blade gets louder and higher the faster it goes.
		Hum->SetPitchMultiplier(0.96f + 0.34f * TipSpeed / 3000.f);
		Hum->SetVolumeMultiplier(Extension * (0.2f + 0.55f * TipSpeed / 3000.f));
	}

	const FSpectreMove* Move = State.Action == ESpectreCombatAction::Attacking ? FSpectreCombatRules::GetMove(State, Combat->GetFighter()) : nullptr;
	UpdateSight(Move, FSpectreCombatRules::GetPhase(State, Combat->GetFighter()));
	UpdateTrail();
}

void USpectreWeaponComponent::UpdateSight(const FSpectreMove* Move, float Phase)
{
	if (!Sight)
	{
		return;
	}
	const bool bAiming = Move && Move->Shots == 1 && Phase > 0.25f && Phase < 1.5f;
	if (bAiming)
	{
		// It thickens towards the shot, so its shape tells the moment as well as its light.
		SetRod(*Sight, Reach, Reach + SightLength, FMath::Lerp(0.2f, 1.1f, FMath::Clamp(Phase, 0.f, 1.f)));
	}
	Sight->SetVisibility(bAiming);
}

void USpectreWeaponComponent::UpdateTrail()
{
	if (!TrailMesh)
	{
		return;
	}
	const TArray<USpectreCombatComponent::FTrailPoint>& Points = Combat->GetTrail();
	if (Points.Num() < 2 || Combat->GetFighter().Data->Weapon == ESpectreWeapon::BareHands)
	{
		if (bTrailShown)
		{
			TrailMesh->ClearMeshSection(0);
			bTrailShown = false;
		}
		return;
	}
	const float Strength = Blades.IsEmpty() ? 0.35f : 1.f;
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FLinearColor> Colours;
	Vertices.Reserve(Points.Num() * 2);
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const USpectreCombatComponent::FTrailPoint& Point = Points[Index];
		// Light lingers near the tip, where the blade is fastest.
		const float Fade = FMath::Square(FMath::Clamp(1.f - Point.Age / 0.13f, 0.f, 1.f)) * Strength;
		Vertices.Add(FMath::Lerp(Point.Base, Point.Tip, 0.3));
		Vertices.Add(Point.Tip);
		Colours.Add(FLinearColor(Colour.R, Colour.G, Colour.B, 0.05f * Fade));
		Colours.Add(FLinearColor(Colour.R, Colour.G, Colour.B, Fade));
		if (Index > 0)
		{
			const int32 At = Index * 2;
			Triangles.Append({ At - 2, At - 1, At, At, At - 1, At + 1 });
		}
	}
	TrailMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, TArray<FVector>(), TArray<FVector2D>(), Colours, TArray<FProcMeshTangent>(), false);
	TrailMesh->SetMaterial(0, GetMaterial(ELook::Trail));
	bTrailShown = true;
}

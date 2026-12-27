// Star Wars: The Spectre - the weapon a fighter holds: blade, glow, trail and hum (GDD 5.4).

#pragma once

#include "Combat/SpectreCombatComponent.h"
#include "Components/SceneComponent.h"
#include "CoreMinimal.h"
#include "SpectreWeaponComponent.generated.h"

class UAudioComponent;
class UPointLightComponent;
class UProceduralMeshComponent;
class USpectreCombatComponent;
class UStaticMeshComponent;

/** Drawn wherever the combat rules say the weapon is. It decides nothing itself. */
UCLASS(ClassGroup = "Spectre")
class SPECTRECORE_API USpectreWeaponComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	USpectreWeaponComponent();

	void Build(USpectreCombatComponent& InCombat);

	/** The blade is a colour customisation of the player's lightsaber (GDD 5.4). */
	void SetColour(const FLinearColor& InColour);
	const FLinearColor& GetColour() const { return Colour; }

	/** 0 is retracted, 1 fully lit. */
	float GetExtension() const { return Extension; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	/** Lies along the weapon: X from the hand to the tip, in centimetres of the reference body. */
	UStaticMeshComponent* AddRod(float From, float To, float Radius, bool bGlows, const FLinearColor& Colour);
	UStaticMeshComponent* AddBox(const FVector& Min, const FVector& Max, bool bGlows, const FLinearColor& Colour);
	void SetRod(UStaticMeshComponent& Rod, float From, float To, float Radius) const;
	void AddGlowingBlade(float From, float To, float Radius);
	/** Everything added while Holder is set belongs to the other hand. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> OtherHand;

	bool bForOtherHand = false;
	void UpdateTrail(int32 Section, const TArray<USpectreCombatComponent::FTrailPoint>& Points, float Strength);
	void UpdateSight(const FSpectreMove* Move, float Phase);

	UPROPERTY(Transient)
	TObjectPtr<USpectreCombatComponent> Combat;

	struct FBlade
	{
		TObjectPtr<UStaticMeshComponent> Core;
		TObjectPtr<UStaticMeshComponent> Halo;
		float From = 0.f;
		float To = 0.f;
		float Radius = 0.f;
	};
	TArray<FBlade> Blades;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	/** The thin line that announces an aimed shot. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Sight;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> TrailMesh;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Hum;

	FLinearColor Colour = FLinearColor::White;
	FVector PreviousTip = FVector::ZeroVector;
	float Extension = 0.f;
	float TipSpeed = 0.f;
	float LightIntensity = 0.f;
	float Reach = 100.f;
	bool bTrailShown[2] = { false, false };
	bool bWasLit = false;
};

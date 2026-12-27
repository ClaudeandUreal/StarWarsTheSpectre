// Star Wars: The Spectre - sparks, flashes, bolts, burn marks and sounds of a fight.

#pragma once

#include "Combat/SpectreCombatSubsystem.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpectreCombatEffects.generated.h"

class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpectreSoundBank;
class UStaticMeshComponent;

/**
 * One per world, created by USpectreCombatSubsystem when there is a renderer. It only listens: nothing in the rules waits
 * for it. Everything is pooled, so the cost of an effect does not depend on how much is going on.
 */
UCLASS(NotPlaceable, Transient)
class SPECTRECORE_API ASpectreCombatEffects : public AActor
{
	GENERATED_BODY()

public:
	ASpectreCombatEffects();

	virtual void Tick(float DeltaTime) override;

	/** Sparks fly along the normal, scattered by Spread from 0 to 1. */
	void Sparks(const FVector& Location, const FVector& Normal, const FLinearColor& Colour, int32 Count, float Speed, float Spread);
	void Flash(const FVector& Location, const FLinearColor& Colour, float Intensity, float Seconds);
	void Scorch(const FVector& Location, const FVector& Normal, float Size);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void HandleImpact(const FSpectreImpact& Impact);
	void HandleEvent(USpectreCombatComponent& Fighter, const FSpectreCombatEvent& Event);
	void HandleForce(USpectreCombatComponent& User, const FSpectreAbilityData& Ability, const FVector& Direction);
	void HandleDeath(USpectreCombatComponent& Fighter);
	void HandleBlast(const FVector& Origin, float Range);
	void Play(FName Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f);
	void UpdateSparks(float DeltaTime);
	void UpdateBolts();
	void UpdateWaves(float DeltaTime);

	struct FSpark
	{
		FVector Position;
		FVector Velocity;
		FLinearColor Colour;
		float Life = 0.f;
		float Length = 1.f;
	};
	struct FFlash
	{
		float Life = 0.f;
		float Seconds = 1.f;
		float Intensity = 0.f;
	};
	struct FWave
	{
		FVector Origin;
		FVector Direction;
		float Age = MAX_flt;
		bool bInwards = false;
	};
	struct FBurn
	{
		float Heat = 0.f;
	};

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> SparkMesh;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> BoltMesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> WaveMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UDecalComponent>> Burns;

	UPROPERTY(Transient)
	TObjectPtr<USpectreSoundBank> Sounds;

	UPROPERTY(Transient)
	TObjectPtr<USpectreCombatSubsystem> Subsystem;

	TArray<FSpark> LiveSparks;
	TArray<FFlash> Flashes;
	TArray<FWave> Waves;
	TArray<FBurn> BurnHeat;
	int32 NextLight = 0;
	int32 NextWave = 0;
	int32 NextBurn = 0;
	int32 ShownSparks = 0;
	int32 ShownBolts = 0;
};

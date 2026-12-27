// Star Wars: The Spectre - what the player throws or puts down in a fight: grenade, mine and turret (GDD 5.1).

#pragma once

#include "Armoury/SpectreArmouryTypes.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpectreGadget.generated.h"

class ACharacter;
class UPointLightComponent;
class UStaticMeshComponent;
class USpectreCombatComponent;

UCLASS()
class SPECTRECORE_API ASpectreGadget : public AActor
{
	GENERATED_BODY()

public:
	ASpectreGadget();

	/** From the hand of the thrower. Direction is horizontal; a target makes a grenade land in front of it. Null if there is nothing to use. */
	static ASpectreGadget* Deploy(USpectreCombatComponent& InThrower, ESpectreGadgetKind Kind, const FVector& Direction, const USpectreCombatComponent* Target = nullptr);

	ESpectreGadgetKind GetKind() const { return Kind; }
	/** Seconds since it left the hand. */
	float GetAge() const { return Age; }
	/** How far to stay away from it, for this fighter. 0 if it is no danger. */
	float GetDangerTo(const USpectreCombatComponent& Fighter) const;

	virtual void Tick(float DeltaSeconds) override;

private:
	void Build();
	void Fly(float DeltaSeconds);
	void WatchForFeet();
	void Shoot(float DeltaSeconds);
	bool IsHostile() const;
	void GoOff(FName AbilityId);
	USpectreCombatComponent* FindNearestEnemy(const FVector& From, float Range) const;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Head;

	/** On the floor under an enemy's grenade: how far to run. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Warning;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Light;

	TWeakObjectPtr<USpectreCombatComponent> Thrower;
	ESpectreGadgetKind Kind = ESpectreGadgetKind::None;
	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;
	float NextShot = 0.f;
	bool bLanded = false;
	/** Set once somebody stepped on the mine: a short click before it goes off. */
	float Triggered = -1.f;
};

// Star Wars: The Spectre - level actors for the investigation: conversations that begin by themselves, and the tracking device.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Interaction/SpectreInteractable.h"
#include "SpectreMissionActors.generated.h"

class ASpectreEnemyCharacter;
class USphereComponent;
class USpectreConditionComponent;

/** A conversation that begins without anybody pressing a key, once each time its conditions come true. */
UCLASS()
class SPECTRECORE_API ASpectreScene : public AActor
{
	GENERATED_BODY()

public:
	ASpectreScene();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> StartsWhen;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName DialogueId;

	/** If set, it waits until the player is in here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FBox Place = FBox(ForceInit);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PostInitializeComponents() override;

private:
	bool bHeld = false;
};

/**
 * The tracking device (GDD 7.2). It goes where its target goes, and can be used in the moments in which the target is off its
 * balance. Pressing it on ends the fight: whoever is left breaks off.
 */
UCLASS()
class SPECTRECORE_API ASpectreTracker : public AActor, public ISpectreInteractable
{
	GENERATED_BODY()

public:
	ASpectreTracker();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> ActiveWhen;

	/** The only character it may be attached to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName TargetId;

	/** Set once it is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre", meta = (Categories = "Story"))
	FGameplayTag Flag;

	bool IsOpen() const { return bOpen; }
	/** How many chances there have been so far. */
	int32 GetWindows() const { return Windows; }

	virtual void Tick(float DeltaSeconds) override;
	virtual bool CanInteract() const override { return bOpen; }
	virtual FText GetInteractionPrompt() const override;
	virtual void Interact(APawn& User) override;

private:
	ASpectreEnemyCharacter* FindTarget() const;
	void BreakOff() const;
	void Announce(const FText& Notice) const;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<USphereComponent> Sphere;

	int32 Windows = 0;
	bool bOpen = false;
};

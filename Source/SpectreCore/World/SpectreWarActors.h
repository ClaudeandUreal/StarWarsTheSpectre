// Star Wars: The Spectre - what the player's hands are full of in the battles for a path: a gun on a roof, and the wounded (GDD 8.3).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SpectreInteractable.h"
#include "SpectreWarActors.generated.h"

class ASpectreCharacter;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USphereComponent;
class UStaticMeshComponent;
class USpectreConditionComponent;
class USpectreSoundBank;

/**
 * A gun against bombers. Standing at it, the player looks through its sight and fires with the attack button. It gets hot, and
 * jams if it gets too hot. Every bomber that comes through costs the shield below; without a shield it all starts over.
 */
UCLASS()
class SPECTRECORE_API ASpectreSkyGun : public AActor, public ISpectreInteractable
{
	GENERATED_BODY()

public:
	ASpectreSkyGun();

	struct FBomber
	{
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		/** 0 at the horizon, 1 above the shield. Goes on beyond that, on the way out. */
		float Way = 0.f;
		float Health = 4.f;
		bool bDropped = false;

		FVector GetLocation() const { return From + (To - From) * Way; }
		FVector GetVelocity() const;
	};

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> ActiveWhen;

	/** If these hold, it takes longer to get hot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> CooledWhen;

	/** If these hold, the shield takes more. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> SturdyWhen;

	/** Reported to the quests once enough of them are down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EventId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	int32 BombersToDown = 16;

	/** What they fly towards, relative to the gun. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FVector Shielded = FVector(-900.f, 0.f, 900.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UMaterialInterface> HullMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UMaterialInterface> GlowMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UMaterialInterface> BoltMaterial;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<UStaticMeshComponent> Base;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TArray<TObjectPtr<UStaticMeshComponent>> Parts;

	virtual void Tick(float DeltaSeconds) override;
	virtual bool CanInteract() const override;
	virtual FText GetInteractionPrompt() const override;
	/** Takes the gun, or lets go of it. */
	virtual void Interact(APawn& User) override;

	bool IsManned() const { return Gunner.IsValid(); }
	float GetHeat() const { return Heat; }
	bool IsJammed() const { return bJammed; }
	/** 1 is whole. */
	float GetShield() const { return Shield; }
	int32 GetLeft() const { return FMath::Max(BombersToDown - Downed, 0); }
	int32 GetRestarts() const { return Restarts; }
	const TArray<FBomber>& GetBombers() const { return Bombers; }
	/** Where to aim so that a shot fired now meets this one. */
	FVector GetLead(const FBomber& Bomber) const;
	FVector GetEye() const;

protected:
	virtual void PostInitializeComponents() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FShot
	{
		FVector Position;
		FVector Velocity;
		float Life = 1.2f;
	};

	void Man(ASpectreCharacter& User);
	void LetGo();
	void Reset();
	void SendBombers(float DeltaSeconds);
	void Fire(float DeltaSeconds);
	void MoveShots(float DeltaSeconds);
	void Draw();
	void Finish();
	void Announce(const FText& Notice) const;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<USceneComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<UCameraComponent> Sight;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<UInstancedStaticMeshComponent> Hulls;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<UInstancedStaticMeshComponent> Engines;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<UInstancedStaticMeshComponent> Bolts;

	UPROPERTY(Transient)
	TObjectPtr<USpectreSoundBank> Sounds;

	TWeakObjectPtr<ASpectreCharacter> Gunner;
	TArray<FBomber> Bombers;
	TArray<FShot> Shots;
	FRandomStream Random;
	float NextShot = 0.f;
	float NextBomber = 0.f;
	float Heat = 0.f;
	float Shield = 1.f;
	int32 Downed = 0;
	int32 Restarts = 0;
	int32 Barrel = 0;
	bool bJammed = false;
	bool bDone = false;
};

/** Somebody who can't walk. The player lifts them, is slow and can't fight with them, and brings them to a place. */
UCLASS()
class SPECTRECORE_API ASpectreWounded : public AActor, public ISpectreInteractable
{
	GENERATED_BODY()

public:
	ASpectreWounded();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> ActiveWhen;

	/** Brought in here, they are safe. In world space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FBox Safety = FBox(ForceInit);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EventId;

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TArray<TObjectPtr<UStaticMeshComponent>> Body;

	bool IsSafe() const { return bSafe; }
	bool IsCarried() const { return Bearer.IsValid(); }

	virtual void Tick(float DeltaSeconds) override;
	virtual bool CanInteract() const override;
	virtual FText GetInteractionPrompt() const override;
	/** Lifts them, or puts them down. */
	virtual void Interact(APawn& User) override;

protected:
	virtual void PostInitializeComponents() override;

private:
	void PutDown();

	UPROPERTY(VisibleAnywhere, Category = "Spectre")
	TObjectPtr<USphereComponent> Sphere;

	TWeakObjectPtr<ASpectreCharacter> Bearer;
	bool bSafe = false;
};

// Star Wars: The Spectre - training droids that shoot and have to be avoided (GDD 4.3).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpectreTrainingRemotes.generated.h"

class ACharacter;
class USpectreConditionComponent;
class UStaticMeshComponent;

/**
 * Four floating droids that fire slow bolts at the player in turn. Whoever lasts the time wins; three hits start the round
 * again. A raised guard stops what comes from in front. Nobody is hurt, and nothing runs while the player is talking, in a menu or away from the floor.
 */
UCLASS()
class SPECTRECORE_API ASpectreTrainingRemotes : public AActor
{
	GENERATED_BODY()

public:
	ASpectreTrainingRemotes();

	static constexpr int32 RemoteCount = 4;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<TObjectPtr<UStaticMeshComponent>> Remotes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> ActiveWhen;

	/** If set, a round begins only when the story broadcasts this world event. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName StartEvent;

	/** Quest event for lasting to the end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EventId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float Seconds = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	int32 HitsAllowed = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float FireInterval = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float BoltSpeed = 850.f;

	/** How far from this actor the floor extends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float FloorRadius = 700.f;

	/** How far from this actor the droids hang. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float RingRadius = 620.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UMaterialInterface> BoltMaterial;

	bool IsRunning() const;
	int32 GetHits() const { return Hits; }
	/** Bolts turned aside with a raised guard, in all rounds. */
	int32 GetParried() const { return Parried; }
	int32 GetRestarts() const { return Restarts; }
	float GetElapsed() const { return Elapsed; }

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FBolt
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		FVector Velocity = FVector::ZeroVector;
		float Left = 0.f;
	};

	void HandleWorldEvent(FName Event);
	void Fire(const ACharacter& Target);
	void MoveBolts(const ACharacter& Target, float DeltaSeconds);
	/** Whether the player's guard is up and towards where this bolt comes from. */
	static bool IsParried(const ACharacter& Target, const FVector& BoltVelocity);
	void ClearBolts();
	void Say(const FText& Notice) const;

	TArray<FBolt> Bolts;
	float Elapsed = 0.f;
	float UntilShot = 1.5f;
	int32 Hits = 0;
	int32 Restarts = 0;
	int32 Parried = 0;
	int32 NextRemote = 0;
	bool bStarted = false;
	bool bDone = false;
};

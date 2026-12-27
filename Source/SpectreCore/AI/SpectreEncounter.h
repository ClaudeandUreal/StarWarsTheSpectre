// Star Wars: The Spectre - a fight placed in a level: who appears, when, and what winning it means.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpectreEncounter.generated.h"

class ASpectreEnemyCharacter;
class ASpectreEncounter;
class USpectreConditionComponent;

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreSpawn
{
	GENERATED_BODY()

	/** A file in Combat/Combatants. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	FName CombatantId;

	/** Where its feet are, relative to the encounter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn", meta = (MakeEditWidget = "true"))
	FVector Location = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	float Yaw = 180.f;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wave", meta = (TitleProperty = "CombatantId"))
	TArray<FSpectreSpawn> Spawns;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreEncounterEvent, ASpectreEncounter&);

UCLASS()
class SPECTRECORE_API ASpectreEncounter : public AActor
{
	GENERATED_BODY()

public:
	ASpectreEncounter();

	/**
	 * For fights that belong to the story: runs for as long as these conditions hold, so it is there again after loading a
	 * save, and gone once the story has moved on. The player gets up where the fight began.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> ActiveWhen;

	/** For exercises: begins when a quest or conversation sends this world event. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName StartEvent;

	/** Ends it early: everyone disappears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName StopEvent;

	/** Reported to the quests after the last wave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName CompletedEvent;

	/** Shown when it is won. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FText VictoryNotice;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FSpectreWave> Waves;

	/** Of the encounters in a group only one runs at a time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName Group;

	/** Enemies know about the player from the start instead of patrolling. Later waves always do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bAlert = true;

	/** If set, nobody minds the player until they set foot in here, or draw blood. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FBox Ground = FBox(ForceInit);

	/** The player begins with full health and focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bRestorePlayer = false;

	/** Lists the combat controls on screen while it runs. For the first fights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bExplainsControls = false;

	UFUNCTION(BlueprintCallable, Category = "Spectre")
	void Start();
	/** Removes everyone who is still standing. */
	UFUNCTION(BlueprintCallable, Category = "Spectre")
	void Stop();

	bool IsRunning() const { return bRunning; }
	int32 GetWave() const { return Wave; }
	bool FollowsStory() const;
	const TArray<TObjectPtr<ASpectreEnemyCharacter>>& GetEnemies() const { return Enemies; }
	const TArray<TObjectPtr<ASpectreEnemyCharacter>>& GetAllies() const { return Allies; }
	/** Of the enemies. */
	int32 CountAlive() const;

	FSpectreEncounterEvent OnWon;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void HandleWorldEvent(FName EventId);
	void HandleStoryMoved(bool bPassing);
	void StartWhenReady();
	void HandleRetry();
	void WatchGround();
	void HandleEnemyDied();
	void SpawnWave();
	void Win();
	/** People of the story who fight here themselves are not standing about at the same time. */
	void SetDoublesAway(FName CharacterId, bool bAway) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASpectreEnemyCharacter>> Enemies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASpectreEnemyCharacter>> Allies;

	FTimerHandle WaveTimer;
	FTimerHandle GroundTimer;
	FTimerHandle StartTimer;
	int32 Wave = 0;
	bool bRunning = false;
};

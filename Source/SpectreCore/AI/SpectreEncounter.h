// Star Wars: The Spectre - a fight placed in a level: who appears, when, and what winning it means.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Narrative/SpectreNarrativeTypes.h"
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

	/** Hangs from a ceiling at this height and drops on the player. 0 stands on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	float Overhead = 0.f;

	/** Begins where the person or animal of the same name is, if they are there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	bool bWhereTheyAre = false;

	/** Only comes if these hold when its wave does: for friends the player has made, and enemies they have not. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spawn")
	TArray<FSpectreCondition> When;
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

	/** Set when it is won, for fights that no quest counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre", meta = (Categories = "Story"))
	FGameplayTag WonFlag;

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

	/** If set, the fight only begins once the player is in here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FBox StartsIn = FBox(ForceInit);

	/** The player begins with full health and focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bRestorePlayer = false;

	/** If set, and if these hold, somebody sees to the player's wounds between two waves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FSpectreCondition> TendedWhen;

	/** Lists the combat controls on screen while it runs. For the first fights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bExplainsControls = false;

	/** A dialogue whose lines are called out during the fight, one after another. Nobody stops to listen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName Banter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float BanterPause = 6.5f;

	/** Something the enemies are after: they run for it and break it unless they are stopped. If it breaks, the fight starts over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<AActor> Protects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FText ProtectsName;

	/** How long a single enemy needs for it, in seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float ProtectsFor = 22.f;

	/** 1 is whole, 0 is broken. */
	float GetIntegrity() const { return Integrity; }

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
	void CallOut();
	void WatchOver();
	void SpawnWave();
	void Win();
	/** People of the story who fight here themselves are not standing about at the same time. */
	void SetDoublesAway(FName CharacterId, bool bAway) const;

	/** Who gets away when beaten. They are gone before the fight is won, and turn up again in the story. */
	TArray<FName> Escaping;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASpectreEnemyCharacter>> Enemies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ASpectreEnemyCharacter>> Allies;

	FTimerHandle WaveTimer;
	FTimerHandle GroundTimer;
	FTimerHandle StartTimer;
	FTimerHandle BanterTimer;
	FTimerHandle ProtectTimer;
	FName NextLine;
	float Integrity = 1.f;
	int32 Wave = 0;
	bool bRunning = false;
};

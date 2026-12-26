// Star Wars: The Spectre - saving, loading and autosaves (GDD 15.3).

#pragma once

#include "CoreMinimal.h"
#include "SaveGame/SpectreSaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SpectreSaveSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreGameSaved, const FSpectreSaveMetadata&);

UCLASS()
class SPECTRECORE_API USpectreSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 AutosaveSlots = 3;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Clears the playthrough and starts its first quest. */
	void StartNewGame(const FString& PlayerName, FName OpeningQuest);

	/** Forgets the running playthrough without saving and reopens the map at the title screen. */
	void AbandonPlaythrough();

	bool SaveToSlot(const FString& SlotName, bool bAutosave = false);

	/**
	 * Autosaves as soon as quests and dialogue are at rest: a save made halfway through either would run its remaining
	 * actions a second time after loading. Does nothing before a playthrough has begun.
	 */
	UFUNCTION(BlueprintCallable, Category = "Spectre|Save")
	void RequestAutosave();

	/** The quest and dialogue subsystems call this whenever they come to rest. Leaves for the next level, or autosaves. */
	void HandleStoryAtRest();

	/**
	 * Opens a level as soon as quests and dialogue are at rest, unless the player is already there. An autosave requested in
	 * the meantime waits for the arrival: made earlier, it would put the player back in a level the quests have left.
	 */
	void RequestTravel(FName LevelPackage);

	/** The player controller calls this when it begins play in a level. */
	void HandleArrival();

	/** The level the story last sent the player to. */
	FName GetDestination() const { return Destination; }

	/** Restores the playthrough and, if bTravel, opens the map it was saved in. */
	bool LoadFromSlot(const FString& SlotName, bool bTravel = true);

	bool DeleteSlot(const FString& SlotName);

	/** Newest first. Unreadable files are skipped. */
	TArray<FSpectreSaveMetadata> ListSaves() const;

	/** The saved player position, once, after LoadFromSlot travelled to the map. */
	bool ConsumePendingTransform(FTransform& OutTransform, FRotator& OutControlRotation);

	float GetPlaytimeSeconds() const;

	/** Prepended to every file name. Tests change it so they never touch real saves. */
	FString SlotPrefix = TEXT("Spectre_");

	FSpectreGameSaved OnGameSaved;

private:
	USpectreSaveGame* ReadSlot(const FString& SlotName) const;
	/** Upgrades older data in place. Returns false for saves made by a newer version of the game. */
	static bool Migrate(USpectreSaveGame& Save);
	/** Overwrites the oldest of the rotating autosaves. */
	bool Autosave();
	void ResetPlaytime(float Seconds);
	/** Drops everything that was waiting for the story to come to rest. */
	void ForgetRequests();
	void OpenLevel(FName LevelPackage);

	TOptional<TPair<FTransform, FRotator>> PendingTransform;
	float PlaytimeAtStart = 0.f;
	double StartedAt = 0.0;
	FName Destination;
	bool bTravelRequested = false;
	/** A level is being opened; the player still stands in the old one. */
	bool bTravelling = false;
	bool bAutosaveRequested = false;
	bool bLoading = false;
};

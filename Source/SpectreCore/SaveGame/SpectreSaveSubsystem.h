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

	/** The quest subsystem calls this whenever it comes to rest. */
	void FlushRequestedAutosave();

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

	TOptional<TPair<FTransform, FRotator>> PendingTransform;
	float PlaytimeAtStart = 0.f;
	double StartedAt = 0.0;
	bool bAutosaveRequested = false;
	bool bLoading = false;
};

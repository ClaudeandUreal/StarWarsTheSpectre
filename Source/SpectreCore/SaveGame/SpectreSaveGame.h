// Star Wars: The Spectre - save file contents (GDD 15.3).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Quests/SpectreQuestLog.h"
#include "Story/SpectreStoryState.h"
#include "SpectreSaveGame.generated.h"

/** What the save/load menu shows. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreSaveMetadata
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString SlotName;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	bool bAutosave = false;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FDateTime SavedAt = FDateTime(0);

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString PlayerName;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FName ChapterId;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FName PlanetId;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FText MissionName;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	ESpectrePath CommittedPath = ESpectrePath::None;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	float PlaytimeSeconds = 0.f;
};

/**
 * New fields can be added freely: they load with their default from older saves. Bump LatestVersion and extend
 * USpectreSaveSubsystem::Migrate only when existing data has to be converted.
 */
UCLASS()
class SPECTRECORE_API USpectreSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 LatestVersion = 1;

	UPROPERTY()
	int32 Version = 0;

	UPROPERTY()
	FSpectreSaveMetadata Metadata;

	UPROPERTY()
	FSpectreStoryState Story;

	UPROPERTY()
	FSpectreQuestLog Quests;

	UPROPERTY()
	FString MapName;

	UPROPERTY()
	bool bHasPlayerTransform = false;

	UPROPERTY()
	FTransform PlayerTransform;

	UPROPERTY()
	FRotator ControlRotation = FRotator::ZeroRotator;
};

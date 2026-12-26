// Star Wars: The Spectre - saved quest progress.

#pragma once

#include "CoreMinimal.h"
#include "SpectreQuestLog.generated.h"

UENUM(BlueprintType)
enum class ESpectreQuestStatus : uint8
{
	Inactive,
	Active,
	Completed,
	Failed
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreQuestProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	ESpectreQuestStatus Status = ESpectreQuestStatus::Inactive;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	FName CurrentStageId;

	/** Progress on the current stage's objectives. */
	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TMap<FName, int32> ObjectiveCounts;

	/** Finished stages in order. Together with the definition this is the journal. */
	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TArray<FName> CompletedStages;

	/** Every objective ever finished, including optional ones, so later dialogue can refer to them. */
	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TArray<FName> CompletedObjectives;

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	FName OutcomeId;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreQuestLog
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TMap<FName, FSpectreQuestProgress> Quests;

	const FSpectreQuestProgress* Find(FName QuestId) const { return Quests.Find(QuestId); }

	ESpectreQuestStatus GetStatus(FName QuestId) const
	{
		const FSpectreQuestProgress* Progress = Quests.Find(QuestId);
		return Progress ? Progress->Status : ESpectreQuestStatus::Inactive;
	}
};

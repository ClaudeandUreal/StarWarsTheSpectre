// Star Wars: The Spectre - quest definition data (GDD 15.2).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Narrative/SpectreNarrativeTypes.h"
#include "SpectreQuestDefinition.generated.h"

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FName ObjectiveId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FText Description;

	/** Quest event that advances this objective. Dialogue sends "Dialogue.<DialogueId>" when it finishes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	FName EventId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	int32 RequiredCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	bool bOptional = false;

	/**
	 * If set, the objective also completes as soon as these all pass. Use it whenever the player could have done the work
	 * before the stage began: it is what stops an early event from leaving the quest stuck.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objective")
	TArray<FSpectreCondition> SatisfiedWhen;
};

/** Where a finished stage leads. The first branch whose conditions pass is taken. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreQuestBranch
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Branch")
	TArray<FSpectreCondition> Conditions;

	/** None completes the quest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Branch")
	FName NextStageId;

	/** Recorded when this branch completes the quest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Branch")
	FName OutcomeId;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreQuestStage
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	FName StageId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage", meta = (MultiLine = true))
	FText JournalText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage", meta = (TitleProperty = "ObjectiveId"))
	TArray<FSpectreQuestObjective> Objectives;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	TArray<FSpectreAction> OnEnter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	TArray<FSpectreAction> OnComplete;

	/** Empty means: go to the next stage in the list, or complete the quest after the last one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	TArray<FSpectreQuestBranch> Branches;

	/** Autosave when the stage begins. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	bool bCheckpoint = false;
};

/** How a recruited companion feels about the way a quest ended. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCompanionReaction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction")
	FName CompanionId;

	/** None reacts to any outcome. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction")
	FName OutcomeId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction")
	int32 LoyaltyDelta = 0;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreQuestData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName QuestId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FText ShortDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (MultiLine = true))
	FText LongDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	FName ChapterId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	bool bMainStory = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Availability")
	TArray<FSpectreCondition> StartConditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Availability", meta = (Categories = "Story"))
	TArray<FGameplayTag> RequiredFlags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Availability", meta = (Categories = "Story"))
	TArray<FGameplayTag> ForbiddenFlags;

	/** Once the player commits, the quest only stays open on these paths. Empty means every path. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Availability")
	TArray<ESpectrePath> CompatiblePaths;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (TitleProperty = "StageId"))
	TArray<FSpectreQuestStage> Stages;

	/** Any one of these passing fails the quest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FSpectreCondition> FailWhenAny;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FSpectreAction> Rewards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FSpectreAction> OnFailed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest")
	TArray<FSpectreCompanionReaction> CompanionReactions;

	int32 FindStageIndex(FName StageId) const
	{
		return Stages.IndexOfByPredicate([StageId](const FSpectreQuestStage& Stage) { return Stage.StageId == StageId; });
	}

	const FSpectreQuestStage* FindStage(FName StageId) const
	{
		const int32 Index = FindStageIndex(StageId);
		return Stages.IsValidIndex(Index) ? &Stages[Index] : nullptr;
	}
};

/** Imported from Narrative/Quests/<QuestId>.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreQuestAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreQuest");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quest", meta = (ShowOnlyInnerProperties))
	FSpectreQuestData Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

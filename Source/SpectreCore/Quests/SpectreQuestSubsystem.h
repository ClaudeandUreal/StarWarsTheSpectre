// Star Wars: The Spectre - event-driven quest progression (GDD 16.6).

#pragma once

#include "CoreMinimal.h"
#include "Quests/SpectreQuestDefinition.h"
#include "Quests/SpectreQuestLog.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SpectreQuestSubsystem.generated.h"

class USpectreStorySubsystem;
struct FSpectreStoryState;

DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreQuestUpdated, FName /*QuestId*/);
DECLARE_MULTICAST_DELEGATE_TwoParams(FSpectreObjectiveCompleted, FName /*QuestId*/, FName /*ObjectiveId*/);

/**
 * Runs quests from their definitions. Progress happens only when something dispatches an event or changes the story;
 * nothing is polled. Quest actions may themselves dispatch events or start quests, so work is queued rather than recursive.
 */
UCLASS()
class SPECTRECORE_API USpectreQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void RegisterQuest(const FSpectreQuestData& Quest) { Definitions.Add(Quest.QuestId, Quest); }
	const FSpectreQuestData* FindDefinition(FName QuestId) const { return Definitions.Find(QuestId); }
	const FSpectreQuestLog& GetLog() const { return Log; }
	/** True while quest actions are still running. */
	bool IsProcessing() const { return bProcessing; }

	UFUNCTION(BlueprintPure, Category = "Spectre|Quests")
	ESpectreQuestStatus GetStatus(FName QuestId) const { return Log.GetStatus(QuestId); }

	bool CanStartQuest(FName QuestId, FString* OutReason = nullptr) const;

	UFUNCTION(BlueprintCallable, Category = "Spectre|Quests")
	bool StartQuest(FName QuestId);

	UFUNCTION(BlueprintCallable, Category = "Spectre|Quests")
	void FailQuest(FName QuestId);

	/** Advances every active objective waiting for this event. */
	UFUNCTION(BlueprintCallable, Category = "Spectre|Quests")
	void DispatchEvent(FName EventId, int32 Count = 1);

	bool IsObjectiveComplete(FName QuestId, const FSpectreQuestObjective& Objective) const;

	/** Active quests, main story first. */
	TArray<FName> GetActiveQuests() const;

	/** The active quests that would fail if the story were like this. */
	TArray<FName> GetQuestsEndedBy(const FSpectreStoryState& Imagined) const;

	void ResetForNewGame();
	/** Restores a saved log, closing quests the committed path no longer allows and recovering from removed stages. */
	void RestoreLog(const FSpectreQuestLog& Loaded);
	/** Starts main missions that a completed main mission leads to but that did not exist yet when it was completed. */
	void ContinueMainStory();

	FSpectreQuestUpdated OnQuestUpdated;
	FSpectreObjectiveCompleted OnObjectiveCompleted;

private:
	struct FPendingEvent
	{
		FName EventId;
		int32 Count;
	};

	void HandleStoryChanged();
	/** Handles everything that is waiting, then lets a requested autosave through. */
	void Process();
	void Settle();
	void ApplyEvent(const FPendingEvent& Event);
	/** Returns true if the quest changed and needs another look. */
	bool EvaluateQuest(FName QuestId);
	void EnterStage(FName QuestId, FName StageId);
	void CompleteStage(FName QuestId, FName StageId);
	void FinishQuest(FName QuestId, ESpectreQuestStatus Status, FName OutcomeId);
	static bool IsClosedByPath(const FSpectreQuestData& Quest, const FSpectreStoryState& State);
	bool Passes(const TArray<FSpectreCondition>& Conditions) const;

	UPROPERTY()
	TMap<FName, FSpectreQuestData> Definitions;

	UPROPERTY()
	FSpectreQuestLog Log;

	UPROPERTY()
	TObjectPtr<USpectreStorySubsystem> Story;

	TArray<FPendingEvent> PendingEvents;
	bool bNeedsEvaluation = false;
	bool bProcessing = false;
};

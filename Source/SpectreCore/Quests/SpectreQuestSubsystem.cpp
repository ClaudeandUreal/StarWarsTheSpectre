// Star Wars: The Spectre - event-driven quest progression (GDD 16.6).

#include "Quests/SpectreQuestSubsystem.h"
#include "Engine/GameInstance.h"
#include "Narrative/SpectreNarrativeAssets.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "SpectreCore.h"
#include "Story/SpectreStorySubsystem.h"

void USpectreQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Story = Collection.InitializeDependency<USpectreStorySubsystem>();
	Story->OnStoryChanged.AddUObject(this, &ThisClass::HandleStoryChanged);

	for (const USpectreQuestAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreQuestAsset>())
	{
		RegisterQuest(Asset->Data);
	}
}

void USpectreQuestSubsystem::Deinitialize()
{
	if (Story)
	{
		Story->OnStoryChanged.RemoveAll(this);
	}
	Super::Deinitialize();
}

bool USpectreQuestSubsystem::CanStartQuest(FName QuestId, FString* OutReason) const
{
	auto Refuse = [OutReason](const TCHAR* Reason)
	{
		if (OutReason)
		{
			*OutReason = Reason;
		}
		return false;
	};

	const FSpectreQuestData* Quest = Definitions.Find(QuestId);
	if (!Quest || Quest->Stages.IsEmpty())
	{
		return Refuse(TEXT("there is no such quest, or it has no stages"));
	}
	if (Log.GetStatus(QuestId) != ESpectreQuestStatus::Inactive)
	{
		return Refuse(TEXT("it was already started"));
	}
	if (IsClosedByPath(*Quest, Story->GetState()))
	{
		return Refuse(TEXT("the committed path closed it"));
	}
	for (const FGameplayTag& Flag : Quest->RequiredFlags)
	{
		if (!Story->HasFlag(Flag))
		{
			return Refuse(TEXT("a required flag is missing"));
		}
	}
	for (const FGameplayTag& Flag : Quest->ForbiddenFlags)
	{
		if (Story->HasFlag(Flag))
		{
			return Refuse(TEXT("a forbidden flag is set"));
		}
	}
	return Passes(Quest->StartConditions) || Refuse(TEXT("its start conditions do not pass"));
}

bool USpectreQuestSubsystem::StartQuest(FName QuestId)
{
	FString Reason;
	if (!CanStartQuest(QuestId, &Reason))
	{
		UE_LOG(LogSpectre, Warning, TEXT("Quest %s did not start: %s."), *QuestId.ToString(), *Reason);
		return false;
	}

	{
		// Entering a stage changes the story, which would otherwise evaluate the quest halfway through.
		TGuardValue<bool> Guard(bProcessing, true);
		Log.Quests.Add(QuestId).Status = ESpectreQuestStatus::Active;
		EnterStage(QuestId, Definitions[QuestId].Stages[0].StageId);
	}
	bNeedsEvaluation = true;
	Process();
	return true;
}

void USpectreQuestSubsystem::FailQuest(FName QuestId)
{
	if (Log.GetStatus(QuestId) == ESpectreQuestStatus::Active)
	{
		TGuardValue<bool> Guard(bProcessing, true);
		FinishQuest(QuestId, ESpectreQuestStatus::Failed, NAME_None);
	}
	Process();
}

void USpectreQuestSubsystem::DispatchEvent(FName EventId, int32 Count)
{
	if (!EventId.IsNone() && Count > 0)
	{
		PendingEvents.Add({ EventId, Count });
		Process();
	}
}

bool USpectreQuestSubsystem::IsObjectiveComplete(FName QuestId, const FSpectreQuestObjective& Objective) const
{
	const FSpectreQuestProgress* Progress = Log.Find(QuestId);
	return Progress && Progress->CompletedObjectives.Contains(Objective.ObjectiveId);
}

TArray<FName> USpectreQuestSubsystem::GetActiveQuests() const
{
	TArray<FName> Active;
	for (const TPair<FName, FSpectreQuestProgress>& Pair : Log.Quests)
	{
		if (Pair.Value.Status == ESpectreQuestStatus::Active && Definitions.Contains(Pair.Key))
		{
			Active.Add(Pair.Key);
		}
	}
	Active.StableSort([this](const FName& A, const FName& B)
	{
		return Definitions[A].bMainStory && !Definitions[B].bMainStory;
	});
	return Active;
}

TArray<FName> USpectreQuestSubsystem::GetQuestsEndedBy(const FSpectreStoryState& Imagined) const
{
	return GetActiveQuests().FilterByPredicate([this, &Imagined](FName QuestId)
	{
		const FSpectreQuestData& Quest = Definitions[QuestId];
		return IsClosedByPath(Quest, Imagined) || Quest.FailWhenAny.ContainsByPredicate([this, &Imagined](const FSpectreCondition& Condition) { return Condition.Evaluate(Imagined, Log); });
	});
}

void USpectreQuestSubsystem::ResetForNewGame()
{
	Log = FSpectreQuestLog();
	PendingEvents.Reset();
	OnQuestUpdated.Broadcast(NAME_None);
}

void USpectreQuestSubsystem::RestoreLog(const FSpectreQuestLog& Loaded)
{
	Log = Loaded;
	PendingEvents.Reset();

	for (TPair<FName, FSpectreQuestProgress>& Pair : Log.Quests)
	{
		FSpectreQuestProgress& Progress = Pair.Value;
		const FSpectreQuestData* Quest = Definitions.Find(Pair.Key);
		if (Progress.Status != ESpectreQuestStatus::Active || !Quest)
		{
			continue;
		}
		if (IsClosedByPath(*Quest, Story->GetState()))
		{
			UE_LOG(LogSpectre, Warning, TEXT("Loaded quest %s is closed by the committed path."), *Pair.Key.ToString());
			Progress.Status = ESpectreQuestStatus::Failed;
		}
		else if (!Quest->FindStage(Progress.CurrentStageId))
		{
			const FSpectreQuestStage* Resume = Quest->Stages.FindByPredicate([&Progress](const FSpectreQuestStage& Stage)
			{
				return !Progress.CompletedStages.Contains(Stage.StageId);
			});
			UE_LOG(LogSpectre, Warning, TEXT("Loaded quest %s was at unknown stage %s; resuming it."), *Pair.Key.ToString(), *Progress.CurrentStageId.ToString());
			Progress.CurrentStageId = Resume ? Resume->StageId : Quest->Stages.Last().StageId;
			Progress.ObjectiveCounts.Reset();
		}
	}

	OnQuestUpdated.Broadcast(NAME_None);
	bNeedsEvaluation = true;
	Process();
}

void USpectreQuestSubsystem::ContinueMainStory()
{
	TArray<FName> Missing;
	for (const TPair<FName, FSpectreQuestProgress>& Pair : Log.Quests)
	{
		const FSpectreQuestData* Quest = Definitions.Find(Pair.Key);
		if (Pair.Value.Status != ESpectreQuestStatus::Completed || !Quest || !Quest->bMainStory)
		{
			continue;
		}
		for (const FSpectreAction& Reward : Quest->Rewards)
		{
			// A mission that only some players are offered counts for those who can take it: the one of their committed path.
			const bool bLeadsOn = Reward.Type == ESpectreActionType::StartQuest || Reward.Type == ESpectreActionType::OfferQuest;
			const FSpectreQuestData* Next = bLeadsOn ? Definitions.Find(Reward.Id) : nullptr;
			if (Next && Next->bMainStory && CanStartQuest(Reward.Id))
			{
				Missing.Add(Reward.Id);
			}
		}
	}
	for (const FName QuestId : Missing)
	{
		StartQuest(QuestId);
	}
}

void USpectreQuestSubsystem::HandleStoryChanged()
{
	bNeedsEvaluation = true;
	Process();
}

void USpectreQuestSubsystem::Process()
{
	if (bProcessing)
	{
		return;
	}
	Settle();
	if (USpectreSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>())
	{
		Saves->HandleStoryAtRest();
	}
}

void USpectreQuestSubsystem::Settle()
{
	TGuardValue<bool> Guard(bProcessing, true);

	// Quest data that feeds itself forever is an authoring error; stop rather than hang the game.
	int32 Budget = 1000;
	while (!PendingEvents.IsEmpty() || bNeedsEvaluation)
	{
		if (--Budget < 0)
		{
			UE_LOG(LogSpectre, Error, TEXT("Quest processing did not settle. Check for quest actions that retrigger each other."));
			PendingEvents.Reset();
			bNeedsEvaluation = false;
			return;
		}
		if (!PendingEvents.IsEmpty())
		{
			const FPendingEvent Event = PendingEvents[0];
			PendingEvents.RemoveAt(0);
			ApplyEvent(Event);
		}
		bNeedsEvaluation = false;
		for (const FName QuestId : GetActiveQuests())
		{
			if (EvaluateQuest(QuestId))
			{
				bNeedsEvaluation = true;
			}
		}
	}
}

void USpectreQuestSubsystem::ApplyEvent(const FPendingEvent& Event)
{
	for (const FName QuestId : GetActiveQuests())
	{
		FSpectreQuestProgress& Progress = Log.Quests[QuestId];
		const FSpectreQuestStage* Stage = Definitions[QuestId].FindStage(Progress.CurrentStageId);
		if (!Stage)
		{
			continue;
		}
		bool bChanged = false;
		for (const FSpectreQuestObjective& Objective : Stage->Objectives)
		{
			if (Objective.EventId == Event.EventId)
			{
				int32& Current = Progress.ObjectiveCounts.FindOrAdd(Objective.ObjectiveId);
				bChanged |= Current < Objective.RequiredCount;
				Current = FMath::Min(Current + Event.Count, Objective.RequiredCount);
			}
		}
		if (bChanged)
		{
			OnQuestUpdated.Broadcast(QuestId);
		}
	}
}

bool USpectreQuestSubsystem::EvaluateQuest(FName QuestId)
{
	// Another quest's actions may have finished this one since the active list was gathered.
	if (Log.GetStatus(QuestId) != ESpectreQuestStatus::Active)
	{
		return false;
	}
	const FSpectreQuestData& Quest = Definitions[QuestId];

	const bool bFailed = IsClosedByPath(Quest, Story->GetState()) || Quest.FailWhenAny.ContainsByPredicate([this](const FSpectreCondition& Condition)
	{
		return Condition.Evaluate(Story->GetState(), Log);
	});
	if (bFailed)
	{
		FinishQuest(QuestId, ESpectreQuestStatus::Failed, NAME_None);
		return true;
	}

	const FName StageId = Log.Quests[QuestId].CurrentStageId;
	const FSpectreQuestStage* Stage = Quest.FindStage(StageId);
	if (!Stage)
	{
		return false;
	}

	bool bStageDone = true;
	bool bProgressed = false;
	for (const FSpectreQuestObjective& Objective : Stage->Objectives)
	{
		FSpectreQuestProgress& Progress = Log.Quests[QuestId];
		if (Progress.CompletedObjectives.Contains(Objective.ObjectiveId))
		{
			continue;
		}
		const bool bDone = Progress.ObjectiveCounts.FindRef(Objective.ObjectiveId) >= Objective.RequiredCount
			|| (!Objective.SatisfiedWhen.IsEmpty() && Passes(Objective.SatisfiedWhen));
		if (bDone)
		{
			Progress.CompletedObjectives.Add(Objective.ObjectiveId);
			bProgressed = true;
			OnObjectiveCompleted.Broadcast(QuestId, Objective.ObjectiveId);
		}
		else if (!Objective.bOptional)
		{
			bStageDone = false;
		}
	}

	if (bStageDone)
	{
		CompleteStage(QuestId, StageId);
	}
	else if (bProgressed)
	{
		OnQuestUpdated.Broadcast(QuestId);
	}
	return bStageDone;
}

void USpectreQuestSubsystem::EnterStage(FName QuestId, FName StageId)
{
	const FSpectreQuestData& Quest = Definitions[QuestId];
	const FSpectreQuestStage* Stage = Quest.FindStage(StageId);
	check(Stage);

	FSpectreQuestProgress& Progress = Log.Quests[QuestId];
	Progress.CurrentStageId = StageId;
	Progress.ObjectiveCounts.Reset();

	if (Quest.bMainStory)
	{
		Story->SetMission(QuestId);
	}
	FSpectreAction::ExecuteAll(Stage->OnEnter, *GetGameInstance());
	OnQuestUpdated.Broadcast(QuestId);

	if (Stage->bCheckpoint)
	{
		if (USpectreSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>())
		{
			Saves->RequestAutosave();
		}
	}
}

void USpectreQuestSubsystem::CompleteStage(FName QuestId, FName StageId)
{
	const FSpectreQuestData& Quest = Definitions[QuestId];
	const int32 StageIndex = Quest.FindStageIndex(StageId);
	const FSpectreQuestStage& Stage = Quest.Stages[StageIndex];

	Log.Quests[QuestId].CompletedStages.Add(StageId);
	FSpectreAction::ExecuteAll(Stage.OnComplete, *GetGameInstance());
	if (Log.GetStatus(QuestId) != ESpectreQuestStatus::Active)
	{
		return;
	}

	if (const FSpectreQuestBranch* Branch = Stage.Branches.FindByPredicate([this](const FSpectreQuestBranch& Candidate) { return Passes(Candidate.Conditions); }))
	{
		if (Branch->NextStageId.IsNone())
		{
			FinishQuest(QuestId, ESpectreQuestStatus::Completed, Branch->OutcomeId);
		}
		else
		{
			EnterStage(QuestId, Branch->NextStageId);
		}
	}
	else if (Quest.Stages.IsValidIndex(StageIndex + 1))
	{
		EnterStage(QuestId, Quest.Stages[StageIndex + 1].StageId);
	}
	else
	{
		FinishQuest(QuestId, ESpectreQuestStatus::Completed, NAME_None);
	}
}

void USpectreQuestSubsystem::FinishQuest(FName QuestId, ESpectreQuestStatus Status, FName OutcomeId)
{
	const FSpectreQuestData& Quest = Definitions[QuestId];
	FSpectreQuestProgress& Progress = Log.Quests[QuestId];
	Progress.Status = Status;
	Progress.OutcomeId = OutcomeId;

	const bool bCompleted = Status == ESpectreQuestStatus::Completed;
	if (bCompleted)
	{
		for (const FSpectreCompanionReaction& Reaction : Quest.CompanionReactions)
		{
			if (Story->GetState().HasCompanion(Reaction.CompanionId) && (Reaction.OutcomeId.IsNone() || Reaction.OutcomeId == OutcomeId))
			{
				Story->ChangeLoyalty(Reaction.CompanionId, Reaction.LoyaltyDelta);
			}
		}
	}
	FSpectreAction::ExecuteAll(bCompleted ? Quest.Rewards : Quest.OnFailed, *GetGameInstance());
	OnQuestUpdated.Broadcast(QuestId);
}

bool USpectreQuestSubsystem::IsClosedByPath(const FSpectreQuestData& Quest, const FSpectreStoryState& State)
{
	const ESpectrePath Path = State.CommittedPath;
	return Path != ESpectrePath::None && !Quest.CompatiblePaths.IsEmpty() && !Quest.CompatiblePaths.Contains(Path);
}

bool USpectreQuestSubsystem::Passes(const TArray<FSpectreCondition>& Conditions) const
{
	return FSpectreCondition::EvaluateAll(Conditions, Story->GetState(), Log);
}

// Star Wars: The Spectre - checks that narrative data cannot leave the player stuck.

#include "Narrative/SpectreNarrativeValidation.h"
#include "Armoury/SpectreArmouryTypes.h"
#include "Dialogue/SpectreDialogueDefinition.h"
#include "Quests/SpectreQuestDefinition.h"
#include "Story/SpectreCast.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	bool NeedsCharacter(ESpectreConditionType Type)
	{
		switch (Type)
		{
		case ESpectreConditionType::CompanionRecruited:
		case ESpectreConditionType::CompanionInParty:
		case ESpectreConditionType::CharacterAlive:
		case ESpectreConditionType::CharacterDead:
		case ESpectreConditionType::CharacterSpared:
		case ESpectreConditionType::LoyaltyAtLeast:
		case ESpectreConditionType::CanRecruit:
		case ESpectreConditionType::VeyrKilledBy:
			return true;
		default:
			return false;
		}
	}

	bool NeedsCharacter(ESpectreActionType Type)
	{
		return Type == ESpectreActionType::RecruitCompanion || Type == ESpectreActionType::ChangeLoyalty
			|| Type == ESpectreActionType::KillCharacter || Type == ESpectreActionType::SpareCharacter;
	}

	bool NeedsQuest(ESpectreConditionType Type)
	{
		return Type >= ESpectreConditionType::QuestActive && Type <= ESpectreConditionType::QuestOutcome;
	}

	/** Walks every condition and action in a definition. */
	struct FNarrativeVisitor
	{
		TFunction<void(const FString& Where, const FSpectreCondition&)> OnCondition;
		TFunction<void(const FString& Where, const FSpectreAction&)> OnAction;

		void Visit(const FString& Where, const TArray<FSpectreCondition>& Conditions) const
		{
			for (const FSpectreCondition& Condition : Conditions) { OnCondition(Where, Condition); }
		}
		void Visit(const FString& Where, const TArray<FSpectreAction>& Actions) const
		{
			for (const FSpectreAction& Action : Actions) { OnAction(Where, Action); }
		}

		void Visit(const FSpectreQuestData& Quest) const
		{
			const FString Name = Quest.QuestId.ToString();
			Visit(Name, Quest.StartConditions);
			Visit(Name, Quest.FailWhenAny);
			Visit(Name, Quest.Rewards);
			Visit(Name, Quest.OnFailed);
			for (const FSpectreQuestStage& Stage : Quest.Stages)
			{
				const FString Where = Name + TEXT("/") + Stage.StageId.ToString();
				Visit(Where, Stage.OnEnter);
				Visit(Where, Stage.OnComplete);
				for (const FSpectreQuestObjective& Objective : Stage.Objectives) { Visit(Where, Objective.SatisfiedWhen); }
				for (const FSpectreQuestBranch& Branch : Stage.Branches) { Visit(Where, Branch.Conditions); }
			}
		}

		void Visit(const FSpectreDialogueData& Dialogue) const
		{
			for (const FSpectreDialogueNode& Node : Dialogue.Nodes)
			{
				const FString Where = Dialogue.DialogueId.ToString() + TEXT("/") + Node.NodeId.ToString();
				Visit(Where, Node.OnEnter);
				for (const FSpectreDialogueRedirect& Redirect : Node.Redirects) { Visit(Where, Redirect.Conditions); }
				for (const FSpectreInterjection& Interjection : Node.Interjections) { Visit(Where, Interjection.Conditions); }
				for (const FSpectreDialogueChoice& Choice : Node.Choices)
				{
					Visit(Where, Choice.Conditions);
					Visit(Where, Choice.ExposedWhen);
					Visit(Where, Choice.Actions);
				}
			}
		}
	};

	/** Fields that a condition or action needs but does not have. */
	void CheckFields(const FString& Where, const FSpectreCondition& Condition, TArray<FString>& Problems)
	{
		if (Condition.Type == ESpectreConditionType::HasFlag && !Condition.Flag.IsValid())
		{
			Problems.Add(Where + TEXT(": a HasFlag condition has no flag."));
		}
		if (Condition.Type == ESpectreConditionType::Ending && StaticEnum<ESpectreEnding>()->GetValueByNameString(Condition.Id.ToString()) == INDEX_NONE)
		{
			Problems.Add(FString::Printf(TEXT("%s: there is no ending called %s."), *Where, *Condition.Id.ToString()));
		}
		if ((NeedsCharacter(Condition.Type) || NeedsQuest(Condition.Type)) && Condition.Id.IsNone())
		{
			Problems.Add(Where + TEXT(": a condition has no Id."));
		}
	}

	void CheckFields(const FString& Where, const FSpectreAction& Action, TArray<FString>& Problems)
	{
		if ((Action.Type == ESpectreActionType::SetFlag || Action.Type == ESpectreActionType::ClearFlag) && !Action.Flag.IsValid())
		{
			Problems.Add(Where + TEXT(": a flag action has no flag."));
		}
		if (Action.Type == ESpectreActionType::RecordDecision && Action.Text.IsEmpty())
		{
			Problems.Add(Where + TEXT(": a RecordDecision action has no text."));
		}
		if (Action.Type == ESpectreActionType::Travel && !Action.Id.ToString().StartsWith(TEXT("/Game/")))
		{
			Problems.Add(Where + TEXT(": a Travel action needs the full path of a level as its Id."));
		}
		if (Action.Type == ESpectreActionType::SetNewOrderTerm && (Action.Id.IsNone() || Action.SubId.IsNone()))
		{
			Problems.Add(Where + TEXT(": a SetNewOrderTerm action needs a topic (Id) and an answer (SubId)."));
		}
		if (NeedsCharacter(Action.Type) && Action.Id.IsNone())
		{
			Problems.Add(Where + TEXT(": a character action has no Id."));
		}
		if (Action.Type == ESpectreActionType::ResolveHarrower && Action.Id != SpectreCharacters::Tovan && Action.Id != SpectreCharacters::Nira)
		{
			Problems.Add(Where + TEXT(": a ResolveHarrower action names Tovan or Nira."));
		}
		if (Action.Type == ESpectreActionType::ResolveVeyr && Action.Id != TEXT("Spare") && Action.Id != TEXT("Kill"))
		{
			Problems.Add(Where + TEXT(": a ResolveVeyr action says Spare or Kill."));
		}
		if (Action.Type == ESpectreActionType::HandInEvidence && Action.Recipient == ESpectreEvidenceRecipient::None)
		{
			Problems.Add(Where + TEXT(": a HandInEvidence action has no recipient."));
		}
		if (Action.Type == ESpectreActionType::Expel && Action.Faction == ESpectreFaction::None)
		{
			Problems.Add(Where + TEXT(": an Expel action has no faction."));
		}
		if (Action.Type == ESpectreActionType::CommitPath && Action.Path == ESpectrePath::None)
		{
			Problems.Add(Where + TEXT(": a CommitPath action has no path."));
		}
	}
}

TArray<FString> SpectreNarrativeValidation::ValidateQuest(const FSpectreQuestData& Quest)
{
	TArray<FString> Problems;
	const FString Name = Quest.QuestId.ToString();
	if (Quest.QuestId.IsNone()) { Problems.Add(TEXT("The quest has no QuestId.")); }
	if (Quest.DisplayName.IsEmpty()) { Problems.Add(Name + TEXT(": no DisplayName.")); }
	if (Quest.Stages.IsEmpty()) { Problems.Add(Name + TEXT(": no stages.")); }

	TSet<FName> StageIds;
	TSet<FName> ObjectiveIds;
	for (const FSpectreQuestStage& Stage : Quest.Stages)
	{
		const FString Where = Name + TEXT("/") + Stage.StageId.ToString();
		bool bDuplicate = false;
		StageIds.Add(Stage.StageId, &bDuplicate);
		if (Stage.StageId.IsNone() || bDuplicate) { Problems.Add(Where + TEXT(": the StageId is empty or repeated.")); }
		if (Stage.JournalText.IsEmpty()) { Problems.Add(Where + TEXT(": no JournalText.")); }

		bool bHasRequired = false;
		for (const FSpectreQuestObjective& Objective : Stage.Objectives)
		{
			bDuplicate = false;
			ObjectiveIds.Add(Objective.ObjectiveId, &bDuplicate);
			if (Objective.ObjectiveId.IsNone() || bDuplicate)
			{
				Problems.Add(FString::Printf(TEXT("%s: objective id %s is empty or repeated within the quest."), *Where, *Objective.ObjectiveId.ToString()));
			}
			if (Objective.EventId.IsNone() && Objective.SatisfiedWhen.IsEmpty())
			{
				Problems.Add(FString::Printf(TEXT("%s: objective %s can never complete."), *Where, *Objective.ObjectiveId.ToString()));
			}
			if (Objective.RequiredCount < 1)
			{
				Problems.Add(FString::Printf(TEXT("%s: objective %s needs a RequiredCount of at least 1."), *Where, *Objective.ObjectiveId.ToString()));
			}
			bHasRequired |= !Objective.bOptional;
		}
		if (!bHasRequired) { Problems.Add(Where + TEXT(": no required objective, so the stage would be skipped.")); }

		if (!Stage.Branches.IsEmpty() && !Stage.Branches.Last().Conditions.IsEmpty())
		{
			Problems.Add(Where + TEXT(": the last branch must be unconditional, or the quest can stall."));
		}
	}

	// Every stage must exist and be reachable from the first one.
	TArray<int32> Open;
	TSet<int32> Reached;
	if (!Quest.Stages.IsEmpty()) { Open.Add(0); }
	while (!Open.IsEmpty())
	{
		const int32 Index = Open.Pop();
		bool bSeen = false;
		Reached.Add(Index, &bSeen);
		if (bSeen) { continue; }
		const FSpectreQuestStage& Stage = Quest.Stages[Index];
		if (Stage.Branches.IsEmpty() && Quest.Stages.IsValidIndex(Index + 1)) { Open.Add(Index + 1); }
		for (const FSpectreQuestBranch& Branch : Stage.Branches)
		{
			if (Branch.NextStageId.IsNone()) { continue; }
			const int32 Next = Quest.FindStageIndex(Branch.NextStageId);
			if (Next == INDEX_NONE)
			{
				Problems.Add(FString::Printf(TEXT("%s/%s: branches to missing stage %s."), *Name, *Stage.StageId.ToString(), *Branch.NextStageId.ToString()));
			}
			else
			{
				Open.Add(Next);
			}
		}
	}
	for (int32 Index = 0; Index < Quest.Stages.Num(); ++Index)
	{
		if (!Reached.Contains(Index)) { Problems.Add(FString::Printf(TEXT("%s/%s: the stage can never be reached."), *Name, *Quest.Stages[Index].StageId.ToString())); }
	}

	const FNarrativeVisitor Visitor{
		[&Problems](const FString& Where, const FSpectreCondition& Condition) { CheckFields(Where, Condition, Problems); },
		[&Problems](const FString& Where, const FSpectreAction& Action) { CheckFields(Where, Action, Problems); } };
	Visitor.Visit(Quest);
	return Problems;
}

TArray<FString> SpectreNarrativeValidation::ValidateDialogue(const FSpectreDialogueData& Dialogue, const FSpectreCastData* Cast)
{
	TArray<FString> Problems;
	const FString Name = Dialogue.DialogueId.ToString();
	if (Dialogue.DialogueId.IsNone()) { Problems.Add(TEXT("The dialogue has no DialogueId.")); }
	if (!Dialogue.FindNode(Dialogue.StartNodeId)) { Problems.Add(Name + TEXT(": StartNodeId does not exist.")); }

	auto CheckTarget = [&](const FString& Where, FName NodeId)
	{
		if (!NodeId.IsNone() && !Dialogue.FindNode(NodeId))
		{
			Problems.Add(FString::Printf(TEXT("%s: leads to missing node %s."), *Where, *NodeId.ToString()));
		}
	};

	TSet<FName> NodeIds;
	for (const FSpectreDialogueNode& Node : Dialogue.Nodes)
	{
		const FString Where = Name + TEXT("/") + Node.NodeId.ToString();
		bool bDuplicate = false;
		NodeIds.Add(Node.NodeId, &bDuplicate);
		if (Node.NodeId.IsNone() || bDuplicate) { Problems.Add(Where + TEXT(": the NodeId is empty or repeated.")); }
		if (Node.Line.IsEmpty()) { Problems.Add(Where + TEXT(": no Line.")); }
		if (Cast && !Cast->Find(Node.SpeakerId)) { Problems.Add(FString::Printf(TEXT("%s: speaker %s is not in the cast."), *Where, *Node.SpeakerId.ToString())); }
		CheckTarget(Where, Node.NextNodeId);
		for (const FSpectreDialogueRedirect& Redirect : Node.Redirects) { CheckTarget(Where, Redirect.NodeId); }

		TSet<FName> ChoiceIds;
		bool bHasUnconditional = Node.Choices.IsEmpty();
		for (const FSpectreDialogueChoice& Choice : Node.Choices)
		{
			const FString ChoiceWhere = Where + TEXT("/") + Choice.ChoiceId.ToString();
			bDuplicate = false;
			ChoiceIds.Add(Choice.ChoiceId, &bDuplicate);
			if (Choice.ChoiceId.IsNone() || bDuplicate) { Problems.Add(ChoiceWhere + TEXT(": the ChoiceId is empty or repeated.")); }
			if (Choice.Text.IsEmpty()) { Problems.Add(ChoiceWhere + TEXT(": no Text.")); }
			if (Choice.bIrreversible && Choice.ConfirmText.IsEmpty()) { Problems.Add(ChoiceWhere + TEXT(": irreversible choices need a ConfirmText (GDD 15.4).")); }
			if (Choice.Statement != ESpectreStatementKind::None && Choice.TopicId.IsNone()) { Problems.Add(ChoiceWhere + TEXT(": a statement needs a TopicId.")); }
			if (!Choice.ExposedWhen.IsEmpty())
			{
				if (Dialogue.bMainStory) { Problems.Add(ChoiceWhere + TEXT(": main-story lies must never be caught (GDD 14.3).")); }
				if (Choice.ExposedNodeId.IsNone()) { Problems.Add(ChoiceWhere + TEXT(": a lie that can be caught needs an ExposedNodeId.")); }
			}
			// Otherwise the player could promise money they do not have, and the story would carry on as if they had paid.
			for (const FSpectreAction& Action : Choice.Actions)
			{
				const bool bPersonal = Action.Type == ESpectreActionType::SpendCredits;
				if (!bPersonal && Action.Type != ESpectreActionType::SpendNewOrderFund) { continue; }
				const ESpectreConditionType Needed = bPersonal ? ESpectreConditionType::CreditsAtLeast : ESpectreConditionType::NewOrderFundAtLeast;
				if (!Choice.Conditions.ContainsByPredicate([&](const FSpectreCondition& Condition) { return Condition.Type == Needed && !Condition.bNot && Condition.Value >= Action.Value; }))
				{
					Problems.Add(FString::Printf(TEXT("%s: spends %d without a condition that the player has it."), *ChoiceWhere, Action.Value));
				}
			}
			CheckTarget(ChoiceWhere, Choice.NextNodeId);
			CheckTarget(ChoiceWhere, Choice.ExposedNodeId);
			bHasUnconditional |= Choice.Conditions.IsEmpty();
		}
		if (!bHasUnconditional) { Problems.Add(Where + TEXT(": every choice is conditional, so the player could be left with none.")); }
	}

	TArray<FName> Open = { Dialogue.StartNodeId };
	TSet<FName> Reached;
	while (!Open.IsEmpty())
	{
		const FName NodeId = Open.Pop();
		const FSpectreDialogueNode* Node = Dialogue.FindNode(NodeId);
		bool bSeen = false;
		Reached.Add(NodeId, &bSeen);
		if (bSeen || !Node) { continue; }
		Open.Add(Node->NextNodeId);
		for (const FSpectreDialogueRedirect& Redirect : Node->Redirects) { Open.Add(Redirect.NodeId); }
		for (const FSpectreDialogueChoice& Choice : Node->Choices)
		{
			Open.Add(Choice.NextNodeId);
			Open.Add(Choice.ExposedNodeId);
		}
	}
	for (const FSpectreDialogueNode& Node : Dialogue.Nodes)
	{
		if (!Reached.Contains(Node.NodeId)) { Problems.Add(FString::Printf(TEXT("%s/%s: the node can never be reached."), *Name, *Node.NodeId.ToString())); }
	}

	const FNarrativeVisitor Visitor{
		[&Problems](const FString& Where, const FSpectreCondition& Condition) { CheckFields(Where, Condition, Problems); },
		[&Problems](const FString& Where, const FSpectreAction& Action) { CheckFields(Where, Action, Problems); } };
	Visitor.Visit(Dialogue);
	return Problems;
}

TArray<FString> SpectreNarrativeValidation::ValidateReferences(const TArray<FSpectreQuestData>& Quests, const TArray<FSpectreDialogueData>& Dialogues, const FSpectreCastData& Cast, const FSpectreEconomyData& Economy)
{
	TArray<FString> Problems;

	auto FindQuest = [&Quests](FName Id) { return Quests.FindByPredicate([Id](const FSpectreQuestData& Quest) { return Quest.QuestId == Id; }); };
	auto CheckCharacter = [&](const FString& Where, FName Id)
	{
		if (!Cast.Find(Id)) { Problems.Add(FString::Printf(TEXT("%s: character %s is not in the cast."), *Where, *Id.ToString())); }
	};

	auto CheckItem = [&](const FString& Where, FName Id)
	{
		if (!Economy.FindItem(Id)) { Problems.Add(FString::Printf(TEXT("%s: item %s is not in Economy.json."), *Where, *Id.ToString())); }
	};

	const FNarrativeVisitor Visitor{
		[&](const FString& Where, const FSpectreCondition& Condition)
		{
			if (Condition.Type == ESpectreConditionType::HasItem) { CheckItem(Where, Condition.Id); }
			if (NeedsCharacter(Condition.Type)) { CheckCharacter(Where, Condition.Id); }
			if (!NeedsQuest(Condition.Type)) { return; }
			const FSpectreQuestData* Quest = FindQuest(Condition.Id);
			if (!Quest)
			{
				Problems.Add(FString::Printf(TEXT("%s: quest %s does not exist."), *Where, *Condition.Id.ToString()));
				return;
			}
			const bool bStage = Condition.Type == ESpectreConditionType::QuestAtStage || Condition.Type == ESpectreConditionType::QuestStageCompleted;
			if (bStage && !Quest->FindStage(Condition.SubId))
			{
				Problems.Add(FString::Printf(TEXT("%s: quest %s has no stage %s."), *Where, *Condition.Id.ToString(), *Condition.SubId.ToString()));
			}
			if (Condition.Type == ESpectreConditionType::ObjectiveCompleted)
			{
				const bool bExists = Quest->Stages.ContainsByPredicate([&Condition](const FSpectreQuestStage& Stage)
				{
					return Stage.Objectives.ContainsByPredicate([&Condition](const FSpectreQuestObjective& Objective) { return Objective.ObjectiveId == Condition.SubId; });
				});
				if (!bExists) { Problems.Add(FString::Printf(TEXT("%s: quest %s has no objective %s."), *Where, *Condition.Id.ToString(), *Condition.SubId.ToString())); }
			}
		},
		[&](const FString& Where, const FSpectreAction& Action)
		{
			if (NeedsCharacter(Action.Type)) { CheckCharacter(Where, Action.Id); }
			if (Action.Type == ESpectreActionType::GrantItem || Action.Type == ESpectreActionType::RemoveItem) { CheckItem(Where, Action.Id); }
			if (Action.Type == ESpectreActionType::OpenPanel && Action.Id == TEXT("Shop") && !Economy.FindShop(Action.SubId))
			{
				Problems.Add(FString::Printf(TEXT("%s: shop %s is not in Economy.json."), *Where, *Action.SubId.ToString()));
			}
			if ((Action.Type == ESpectreActionType::StartQuest || Action.Type == ESpectreActionType::OfferQuest || Action.Type == ESpectreActionType::FailQuest) && !FindQuest(Action.Id))
			{
				Problems.Add(FString::Printf(TEXT("%s: quest %s does not exist."), *Where, *Action.Id.ToString()));
			}
		} };

	for (const FSpectreDialogueData& Dialogue : Dialogues) { Visitor.Visit(Dialogue); }
	for (const FSpectreQuestData& Quest : Quests)
	{
		Visitor.Visit(Quest);
		for (const FSpectreQuestStage& Stage : Quest.Stages)
		{
			for (const FSpectreQuestObjective& Objective : Stage.Objectives)
			{
				FString DialogueId = Objective.EventId.ToString();
				if (DialogueId.RemoveFromStart(TEXT("Dialogue."))
					&& !Dialogues.ContainsByPredicate([&DialogueId](const FSpectreDialogueData& Dialogue) { return Dialogue.DialogueId == FName(DialogueId); }))
				{
					Problems.Add(FString::Printf(TEXT("%s/%s: waits for missing dialogue %s."), *Quest.QuestId.ToString(), *Stage.StageId.ToString(), *DialogueId));
				}
			}
		}
	}
	return Problems;
}

#if WITH_EDITOR
namespace
{
	EDataValidationResult Report(const TArray<FString>& Problems, FDataValidationContext& Context)
	{
		for (const FString& Problem : Problems) { Context.AddError(FText::FromString(Problem)); }
		return Problems.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid;
	}
}

EDataValidationResult USpectreQuestAsset::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), Report(SpectreNarrativeValidation::ValidateQuest(Data), Context));
}

EDataValidationResult USpectreDialogueAsset::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), Report(SpectreNarrativeValidation::ValidateDialogue(Data), Context));
}
#endif

// Star Wars: The Spectre - runs branching conversations (GDD 16.5).

#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Narrative/SpectreNarrativeAssets.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "SpectreCore.h"
#include "Story/SpectreStorySubsystem.h"

void USpectreDialogueSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Story = Collection.InitializeDependency<USpectreStorySubsystem>();
	Quests = Collection.InitializeDependency<USpectreQuestSubsystem>();

	for (const USpectreDialogueAsset* Asset : SpectreNarrativeAssets::LoadAll<USpectreDialogueAsset>())
	{
		RegisterDialogue(Asset->Data);
	}
}

bool USpectreDialogueSubsystem::StartDialogue(FName DialogueId)
{
	const FSpectreDialogueData* Dialogue = Definitions.Find(DialogueId);
	if (!Dialogue || IsActive())
	{
		UE_LOG(LogSpectre, Warning, TEXT("Dialogue %s did not start: %s."), *DialogueId.ToString(), Dialogue ? TEXT("another one is active") : TEXT("it does not exist"));
		return false;
	}
	if (Dialogue->HasIrreversibleChoice())
	{
		// Saved before the conversation rather than before the choice: a loaded game starts the conversation again.
		RequestAutosave();
	}
	CurrentDialogueId = DialogueId;
	GoTo(Dialogue->StartNodeId);
	return true;
}

void USpectreDialogueSubsystem::Abort()
{
	if (IsActive())
	{
		const FName Ended = CurrentDialogueId;
		CurrentDialogueId = NAME_None;
		CurrentNodeId = NAME_None;
		OnDialogueEnded.Broadcast(Ended);
	}
}

const FSpectreDialogueNode* USpectreDialogueSubsystem::GetCurrentNode() const
{
	const FSpectreDialogueData* Dialogue = Definitions.Find(CurrentDialogueId);
	return Dialogue ? Dialogue->FindNode(CurrentNodeId) : nullptr;
}

FText USpectreDialogueSubsystem::GetCurrentLine() const
{
	const FSpectreDialogueNode* Node = GetCurrentNode();
	if (!Node)
	{
		return FText::GetEmpty();
	}
	FFormatNamedArguments Arguments;
	Arguments.Add(TEXT("PlayerName"), FText::FromString(Story->GetState().PlayerName));
	return FText::Format(Node->Line, Arguments);
}

TArray<const FSpectreDialogueChoice*> USpectreDialogueSubsystem::GetAvailableChoices() const
{
	TArray<const FSpectreDialogueChoice*> Available;
	if (const FSpectreDialogueNode* Node = GetCurrentNode())
	{
		for (const FSpectreDialogueChoice& Choice : Node->Choices)
		{
			if (Passes(Choice.Conditions))
			{
				Available.Add(&Choice);
			}
		}
	}
	return Available;
}

TArray<const FSpectreInterjection*> USpectreDialogueSubsystem::GetInterjections() const
{
	TArray<const FSpectreInterjection*> Remarks;
	if (const FSpectreDialogueNode* Node = GetCurrentNode())
	{
		for (const FSpectreInterjection& Interjection : Node->Interjections)
		{
			if (Story->GetState().ActiveParty.Contains(Interjection.CompanionId) && Passes(Interjection.Conditions))
			{
				Remarks.Add(&Interjection);
			}
		}
	}
	return Remarks;
}

bool USpectreDialogueSubsystem::Advance()
{
	const FSpectreDialogueNode* Node = GetCurrentNode();
	if (!Node || !GetAvailableChoices().IsEmpty())
	{
		return false;
	}
	GoTo(Node->NextNodeId);
	return true;
}

ESpectreChoiceResult USpectreDialogueSubsystem::Choose(FName ChoiceId, bool bConfirmed)
{
	const FSpectreDialogueNode* Node = GetCurrentNode();
	const FSpectreDialogueChoice* Choice = Node ? Node->Choices.FindByPredicate([ChoiceId](const FSpectreDialogueChoice& Candidate) { return Candidate.ChoiceId == ChoiceId; }) : nullptr;
	if (!Choice || !Passes(Choice->Conditions))
	{
		return ESpectreChoiceResult::Unavailable;
	}
	if (Choice->bIrreversible && !bConfirmed)
	{
		return ESpectreChoiceResult::NeedsConfirmation;
	}

	// Decide whether a lie is caught before the choice changes the story it is judged against.
	const bool bMainStory = Definitions[CurrentDialogueId].bMainStory;
	const bool bExposed = !bMainStory && Choice->Statement == ESpectreStatementKind::Lie && !Choice->ExposedWhen.IsEmpty() && Passes(Choice->ExposedWhen);

	Story->RecordStatement(CurrentDialogueId, Choice->TopicId, Choice->Statement);
	if (bExposed)
	{
		Story->ExposeLie(Choice->TopicId);
	}
	else
	{
		FSpectreAction::ExecuteAll(Choice->Actions, *GetGameInstance());
	}

	if (Choice->bIrreversible)
	{
		// Takes effect once the conversation has finished and quests have heard about it.
		RequestAutosave();
	}

	GoTo(bExposed ? Choice->ExposedNodeId : Choice->NextNodeId);
	return ESpectreChoiceResult::Taken;
}

void USpectreDialogueSubsystem::GoTo(FName NodeId)
{
	const FSpectreDialogueData& Dialogue = Definitions[CurrentDialogueId];

	const FSpectreDialogueNode* Node = nullptr;
	int32 Hops = 0;
	while (!NodeId.IsNone())
	{
		Node = Dialogue.FindNode(NodeId);
		if (!Node || ++Hops > Dialogue.Nodes.Num())
		{
			UE_LOG(LogSpectre, Error, TEXT("Dialogue %s cannot reach node %s: it is missing or its redirects loop."), *CurrentDialogueId.ToString(), *NodeId.ToString());
			NodeId = NAME_None;
			break;
		}
		const FSpectreDialogueRedirect* Redirect = Node->Redirects.FindByPredicate([this](const FSpectreDialogueRedirect& Candidate) { return Passes(Candidate.Conditions); });
		if (!Redirect)
		{
			break;
		}
		NodeId = Redirect->NodeId;
	}

	if (NodeId.IsNone())
	{
		Finish();
		return;
	}
	CurrentNodeId = NodeId;
	FSpectreAction::ExecuteAll(Node->OnEnter, *GetGameInstance());
	OnDialogueChanged.Broadcast();
}

void USpectreDialogueSubsystem::Finish()
{
	const FName Finished = CurrentDialogueId;
	Abort();
	Quests->DispatchEvent(FName(TEXT("Dialogue.") + Finished.ToString()));
}

void USpectreDialogueSubsystem::RequestAutosave()
{
	if (USpectreSaveSubsystem* Saves = GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>())
	{
		Saves->RequestAutosave();
	}
}

bool USpectreDialogueSubsystem::Passes(const TArray<FSpectreCondition>& Conditions) const
{
	return FSpectreCondition::EvaluateAll(Conditions, Story->GetState(), Quests->GetLog());
}

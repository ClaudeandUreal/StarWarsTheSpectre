// Star Wars: The Spectre - dialogue definition data (GDD 14, 16.5).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Narrative/SpectreNarrativeTypes.h"
#include "SpectreDialogueDefinition.generated.h"

/** Sends the conversation somewhere else when its conditions pass. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreDialogueRedirect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FSpectreCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName NodeId;
};

/** A remark from a companion who is in the party and whose conditions pass. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreInterjection
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName CompanionId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FText Line;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FSpectreCondition> Conditions;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreDialogueChoice
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	FName ChoiceId;

	/** Natural dialogue, never a morality label (GDD 14.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	FText Text;

	/** The choice is hidden unless these pass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	TArray<FSpectreCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	TArray<FSpectreAction> Actions;

	/** None ends the conversation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	FName NextNodeId;

	/** Asks for confirmation. The game autosaves before and after a conversation that contains one (GDD 14.4, 15.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	bool bIrreversible = false;

	/** Says in broad terms what is being locked out, without spoilers (GDD 15.4). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Choice")
	FText ConfirmText;

	/** What the player is claiming, if this choice is a truth or a lie. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Statement")
	FName TopicId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Statement")
	ESpectreStatementKind Statement = ESpectreStatementKind::None;

	/** Side quests only: the lie is caught when these pass. Validation rejects this in main-story dialogue (GDD 14.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Statement")
	TArray<FSpectreCondition> ExposedWhen;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Statement")
	FName ExposedNodeId;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreDialogueNode
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	FName NodeId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	FName SpeakerId;

	/** {PlayerName} is replaced with the player's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node", meta = (MultiLine = true))
	FText Line;

	/** Checked in order before the node is shown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	TArray<FSpectreDialogueRedirect> Redirects;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	TArray<FSpectreAction> OnEnter;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	TArray<FSpectreInterjection> Interjections;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node", meta = (TitleProperty = "ChoiceId"))
	TArray<FSpectreDialogueChoice> Choices;

	/** Where to go when there are no choices. None ends the conversation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	FName NextNodeId;
};

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreDialogueData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName DialogueId;

	/** Main-story lies are recorded but never caught (GDD 14.3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	bool bMainStory = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName StartNodeId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (TitleProperty = "NodeId"))
	TArray<FSpectreDialogueNode> Nodes;

	const FSpectreDialogueNode* FindNode(FName NodeId) const
	{
		return Nodes.FindByPredicate([NodeId](const FSpectreDialogueNode& Node) { return Node.NodeId == NodeId; });
	}

	bool HasIrreversibleChoice() const
	{
		return Nodes.ContainsByPredicate([](const FSpectreDialogueNode& Node)
		{
			return Node.Choices.ContainsByPredicate([](const FSpectreDialogueChoice& Choice) { return Choice.bIrreversible; });
		});
	}
};

/** Imported from Narrative/Dialogue/<DialogueId>.json. */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreDialogueAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	static inline const FPrimaryAssetType AssetType = TEXT("SpectreDialogue");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue", meta = (ShowOnlyInnerProperties))
	FSpectreDialogueData Data;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId(AssetType, GetFName()); }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};

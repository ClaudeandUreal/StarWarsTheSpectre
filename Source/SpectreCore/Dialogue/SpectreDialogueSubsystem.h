// Star Wars: The Spectre - runs branching conversations (GDD 16.5).

#pragma once

#include "CoreMinimal.h"
#include "Dialogue/SpectreDialogueDefinition.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SpectreDialogueSubsystem.generated.h"

class USpectreQuestSubsystem;
class USpectreStorySubsystem;

UENUM(BlueprintType)
enum class ESpectreChoiceResult : uint8
{
	Taken,
	/** Irreversible: show ConfirmText and call Choose again with bConfirmed. */
	NeedsConfirmation,
	Unavailable
};

DECLARE_MULTICAST_DELEGATE(FSpectreDialogueChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FSpectreDialogueEnded, FName /*DialogueId*/);

/** Presentation-free: the UI listens to OnDialogueChanged and calls Advance or Choose. */
UCLASS()
class SPECTRECORE_API USpectreDialogueSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void RegisterDialogue(const FSpectreDialogueData& Dialogue) { Definitions.Add(Dialogue.DialogueId, Dialogue); }
	const FSpectreDialogueData* FindDefinition(FName DialogueId) const { return Definitions.Find(DialogueId); }

	UFUNCTION(BlueprintCallable, Category = "Spectre|Dialogue")
	bool StartDialogue(FName DialogueId);

	/** Leaves without finishing: no completion event is sent. Used when the level goes away. */
	UFUNCTION(BlueprintCallable, Category = "Spectre|Dialogue")
	void Abort();

	UFUNCTION(BlueprintPure, Category = "Spectre|Dialogue")
	bool IsActive() const { return !CurrentDialogueId.IsNone(); }

	FName GetCurrentDialogue() const { return CurrentDialogueId; }
	const FSpectreDialogueNode* GetCurrentNode() const;

	/** The current line with {PlayerName} filled in. */
	FText GetCurrentLine() const;
	TArray<const FSpectreDialogueChoice*> GetAvailableChoices() const;
	TArray<const FSpectreInterjection*> GetInterjections() const;

	/** Moves past a node that has no available choices. */
	UFUNCTION(BlueprintCallable, Category = "Spectre|Dialogue")
	bool Advance();

	UFUNCTION(BlueprintCallable, Category = "Spectre|Dialogue")
	ESpectreChoiceResult Choose(FName ChoiceId, bool bConfirmed = false);

	FSpectreDialogueChanged OnDialogueChanged;
	FSpectreDialogueEnded OnDialogueEnded;

private:
	void GoTo(FName NodeId);
	void Finish();
	void RequestAutosave();
	bool Passes(const TArray<FSpectreCondition>& Conditions) const;

	UPROPERTY()
	TMap<FName, FSpectreDialogueData> Definitions;

	UPROPERTY()
	TObjectPtr<USpectreStorySubsystem> Story;

	UPROPERTY()
	TObjectPtr<USpectreQuestSubsystem> Quests;

	FName CurrentDialogueId;
	FName CurrentNodeId;
};

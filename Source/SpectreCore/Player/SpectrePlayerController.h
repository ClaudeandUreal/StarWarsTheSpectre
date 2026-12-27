// Star Wars: The Spectre - input contexts and the flow between playing, talking and menus.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SpectrePlayerController.generated.h"

class ASpectreCinematic;
class ASpectreHUD;
class USpectreDialogueSubsystem;
class USpectreInputConfig;
struct FInputActionValue;

UENUM()
enum class ESpectreControlMode : uint8
{
	Exploration,
	Dialogue,
	Menu,
	Cinematic
};

UCLASS()
class SPECTRECORE_API ASpectrePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASpectrePlayerController();

	ESpectreControlMode GetControlMode() const { return Mode; }

	// --- Dialogue. The panel draws GetDialogueOptions and reports the index that was picked. ---

	/** The choices, "continue", or the confirmation of an irreversible choice. */
	TArray<FText> GetDialogueOptions() const;
	/** Text to show instead of the current line while confirming, or empty. */
	FText GetConfirmationText() const;
	int32 GetHighlightedOption() const { return HighlightedOption; }
	void SelectDialogueOption(int32 Index);

	// --- Menus ---

	void StartNewGame(const FString& PlayerName);
	void OpenMenu(bool bOnJournal);
	/** Shop, Workshop or Companions. Waits until the conversation is over. */
	void OpenPanel(FName PanelId, FName SubId = NAME_None);
	/** None while no panel is on screen. */
	FName GetOpenPanel() const { return OpenPanelId; }
	void CloseMenu();

	// --- Cinematics ---

	void BeginCinematic(ASpectreCinematic& Cinematic);
	void EndCinematic();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;

private:
	void SetControlMode(ESpectreControlMode NewMode);
	void BindPawnInput();
	void HandleDialogueChanged();
	void HandleDialogueEnded(FName DialogueId);
	void HandleInteract();
	void HandleOpenMenu();
	void HandleOpenJournal();
	void HandleDialogueAdvance();
	void HandleSkip();
	void HandleDialogueNavigate(const FInputActionValue& Value);
	void HandleDialogueSelect(const FInputActionValue& Value);

	USpectreDialogueSubsystem* GetDialogue() const;
	ASpectreHUD* GetSpectreHUD() const;

	UPROPERTY(EditDefaultsOnly, Category = "Spectre")
	TSoftObjectPtr<USpectreInputConfig> InputConfigAsset;

	UPROPERTY()
	TObjectPtr<USpectreInputConfig> InputConfig;

	TWeakObjectPtr<APawn> BoundPawn;
	ESpectreControlMode Mode = ESpectreControlMode::Exploration;
	int32 HighlightedOption = INDEX_NONE;
	void ShowPanel(FName PanelId, FName SubId);

	FName OpenPanelId;
	/** Asked for during a conversation. */
	FName PendingPanelId;
	FName PendingPanelSubId;
	/** The irreversible choice waiting for a yes. */
	FName ChoiceToConfirm;

	TWeakObjectPtr<ASpectreCinematic> Watching;
	/** Real time until which a second press skips the cinematic. */
	double SkipBefore = 0.0;
};

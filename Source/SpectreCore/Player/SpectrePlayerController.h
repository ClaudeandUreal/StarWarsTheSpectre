// Star Wars: The Spectre - input contexts and the flow between playing, talking and menus.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Story/SpectreStoryState.h"
#include "Story/SpectreTypes.h"
#include "SpectrePlayerController.generated.h"

class ACameraActor;
class ASpectreCinematic;
class ASpectreHUD;
class USpectreDialogueSubsystem;
class USpectreInputConfig;
struct FInputActionValue;

/** The player fell. Encounters start over when they hear this. */
DECLARE_MULTICAST_DELEGATE(FSpectrePlayerDefeated);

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

	void StartNewGame(const FString& PlayerName, const FSpectreAppearance& Appearance = FSpectreAppearance());
	/** Weapons, armour and quick items. */
	void OpenLoadout();
	/** Which paths are open, and why the others are not. */
	void OpenPaths();
	void OpenTeachings();
	/** Set while a choice that commits the player waits for its confirmation. None otherwise. */
	ESpectrePath GetPathToConfirm() const;
	/** On the title screen the camera looks the player's character in the face. */
	void ShowPortrait(bool bShow);
	void OpenMenu(bool bOnJournal);
	/** Shop, Workshop or Companions. Waits until the conversation is over. */
	void OpenPanel(FName PanelId, FName SubId = NAME_None);
	/** None while no panel is on screen. */
	FName GetOpenPanel() const { return OpenPanelId; }
	void CloseMenu();

	// --- Defeat ---

	/** Where the player gets up again. Encounters move it to their entrance. */
	void SetRetryPoint(const FTransform& Where) { RetryPoint = Where; }
	bool IsDefeated() const { return bDefeated; }
	/** After the player is back on their feet. */
	FSpectrePlayerDefeated OnRetry;

	/** Seconds between falling and trying again. */
	UPROPERTY(EditDefaultsOnly, Category = "Spectre")
	float RetryDelay = 2.6f;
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
	/** The mapping contexts follow from the mode and from the weapon in the player's hand. */
	void RefreshContexts();
	void HandleDefeat();
	void Retry();
	void HandleDialogueChanged();
	void HandleDialogueEnded(FName DialogueId);
	/** Looks over the player's shoulder at whoever is speaking, with everything behind them out of focus. */
	void FrameSpeaker();
	void EndShot();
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
	FTransform RetryPoint;
	FTimerHandle RetryTimer;
	bool bDefeated = false;
	bool bOnTitle = false;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Portrait;

	/** The camera of a conversation, and whom it shows. */
	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> TalkCamera;
	TWeakObjectPtr<AActor> Shown;

	TWeakObjectPtr<ASpectreCinematic> Watching;
	/** Real time until which a second press skips the cinematic. */
	double SkipBefore = 0.0;
};

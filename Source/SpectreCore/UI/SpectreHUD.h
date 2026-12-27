// Star Wars: The Spectre - owns the on-screen widgets.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SpectreHUD.generated.h"

class SSpectreMenu;
class SSpectreOverlay;
class SSpectrePanel;
class SWidget;
struct FSpectreSaveMetadata;

/**
 * Prototype interface in Slate: it needs no assets, so it works from a fresh clone. The finished screens in GDD 16.9 will
 * replace the widgets; the controller and subsystems they talk to stay.
 */
UCLASS()
class SPECTRECORE_API ASpectreHUD : public AHUD
{
	GENERATED_BODY()

public:
	void ShowTitleScreen();
	void ShowMenu(bool bOnJournal);
	/** A shop, the workshop or the choice of companions. */
	void ShowPanel(FName PanelId, FName SubId);
	void HideMenus();
	void RefreshDialogue();
	void ShowNotice(const FText& Notice);

	/** Hides objectives and prompts, and clears what the last cinematic left on screen. */
	void SetCinematic(bool bPlaying);
	/** An empty line clears it. */
	void ShowSubtitle(const FText& Speaker, const FText& Line);
	/** 0 is off, 1 is the full title on black. */
	void SetTitleCard(float Opacity);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void EnsureOverlay();
	void ShowMenuWidget(bool bTitleScreen, bool bOnJournal);
	void AddMenuRoot(TSharedRef<SWidget> Content);
	/** Matches the DPI scaling that UMG applies on its own. */
	TSharedRef<SWidget> Scaled(TSharedRef<SWidget> Content) const;

	void HandleStoryChanged();
	void HandleQuestUpdated(FName QuestId);
	void HandleObjectiveCompleted(FName QuestId, FName ObjectiveId);
	void HandleGameSaved(const FSpectreSaveMetadata& Metadata);

	TSharedPtr<SSpectreOverlay> Overlay;
	TSharedPtr<SWidget> OverlayRoot;
	TSharedPtr<SWidget> CombatRoot;
	TSharedPtr<SSpectreMenu> Menu;
	TSharedPtr<SWidget> MenuRoot;
};

// Star Wars: The Spectre - objectives, prompts, notices and dialogue.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ASpectrePlayerController;
class SVerticalBox;

class SSpectreOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSpectreOverlay) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, ASpectrePlayerController* InController);

	void RefreshObjectives();
	void RefreshDialogue();
	void ShowNotice(const FText& Notice);
	void SetCinematic(bool bPlaying);
	void ShowSubtitle(const FText& Speaker, const FText& Line);
	void SetTitleCard(float Opacity);

private:
	FText GetPrompt() const;
	EVisibility GetPromptVisibility() const;

	TWeakObjectPtr<ASpectrePlayerController> Controller;
	TSharedPtr<SVerticalBox> Objectives;
	TSharedPtr<SVerticalBox> Notices;
	TSharedPtr<SVerticalBox> Dialogue;
	TSharedPtr<SWidget> DialoguePanel;
	TSharedPtr<SVerticalBox> Subtitle;
	TSharedPtr<SWidget> SubtitlePanel;
	TSharedPtr<SWidget> TitleCard;
};

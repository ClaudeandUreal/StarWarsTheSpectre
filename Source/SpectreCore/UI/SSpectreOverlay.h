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
	/** The name of a place, for a few seconds, while the picture comes up from black. */
	void ShowPlace(const FText& Name, const FText& Where);

	virtual void Tick(const FGeometry& Geometry, const double Now, const float DeltaTime) override;

private:
	FText GetPrompt() const;
	EVisibility GetPromptVisibility() const;
	TSharedRef<SWidget> MakeObjective(const FText& Line, bool bDone, bool bOptional) const;

	TWeakObjectPtr<ASpectrePlayerController> Controller;
	TSharedPtr<SVerticalBox> Objectives;
	TSharedPtr<SVerticalBox> Notices;
	TSharedPtr<SVerticalBox> Dialogue;
	TSharedPtr<SWidget> DialoguePanel;
	TSharedPtr<SVerticalBox> Subtitle;
	TSharedPtr<SWidget> SubtitlePanel;
	TSharedPtr<SWidget> TitleCard;
	TSharedPtr<SVerticalBox> Place;
	TSharedPtr<SWidget> Bars[2];
	TSharedPtr<SWidget> Curtain;

	bool bCinematic = false;
	/** How far the black bars of a film have closed, from 0 to 1. */
	float Letterbox = 0.f;
	/** 1 is black. */
	float Darkness = 0.f;
	/** Since the name of the place came up; negative when it is not shown. */
	float PlaceTime = -1.f;
};

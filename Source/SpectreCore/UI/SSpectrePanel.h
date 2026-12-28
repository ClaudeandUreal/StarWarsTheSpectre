// Star Wars: The Spectre - shops, the lightsaber workshop and the choice of companions.

#pragma once

#include "Armoury/SpectreArmouryTypes.h"
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ASpectrePlayerController;
class SButton;
class SVerticalBox;
class USpectreArmourySubsystem;
class USpectreStorySubsystem;

/** One panel over the game at a time. What it offers comes from the armoury and story rules, which also have the last word. */
class SSpectrePanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSpectrePanel) {}
		/** Shop, Workshop, Companions or Loadout. */
		SLATE_ARGUMENT(FName, PanelId)
		/** For a shop, which one. */
		SLATE_ARGUMENT(FName, SubId)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, ASpectrePlayerController* InController);

	/** What a gamepad or the keyboard starts on. */
	TSharedRef<SWidget> GetInitialFocus();

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	/** Builds the page. */
	void Refresh();
	/** Builds it again after something changed, and keeps the focus where it was: the buttons are new ones. */
	void Update();
	void ShowShop();
	void ShowWorkshop();
	void ShowCompanions();
	void ShowLoadout();
	void ShowPaths();
	void ShowTeachings();
	/** A line with a name, what it does and a button. */
	void AddEntry(const FText& Name, const FText& Description, const FText& Label, TFunction<void()> OnClick, bool bEnabled);
	void AddSection(const FText& Name);

	void SetHeading(const FText& Heading, const FText& Under);
	void AddParagraph(const FText& Paragraph, bool bMuted = false);
	TSharedRef<SWidget> MakeButton(const FText& Label, TFunction<void()> OnClick, bool bEnabled = true);
	/** A name with a previous and a next button around its value. */
	void AddCycle(const FText& Name, const FText& Value, const FText& Description, int32 Count, TFunction<void(int32)> OnStep);
	TSharedRef<SWidget> MakeSaberPreview() const;

	TWeakObjectPtr<ASpectrePlayerController> Controller;
	TWeakObjectPtr<USpectreArmourySubsystem> Armoury;
	TWeakObjectPtr<USpectreStorySubsystem> Story;
	FName PanelId;
	FName SubId;
	/** What is on the bench: not the player's until it is built. */
	FSpectreLightsaber Draft;
	FText Notice;

	/** The buttons of the page from top to bottom, and the one to leave. */
	TArray<TSharedRef<SButton>> Buttons;
	TSharedPtr<SWidget> LeaveButton;
	int32 LastPressed = 0;

	TSharedPtr<SVerticalBox> Header;
	TSharedPtr<SVerticalBox> Page;
};

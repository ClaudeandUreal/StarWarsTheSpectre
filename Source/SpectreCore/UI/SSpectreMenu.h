// Star Wars: The Spectre - title screen, pause menu, saves, journal and decision ledger.

#pragma once

#include "CoreMinimal.h"
#include "Story/SpectreStoryState.h"
#include "Widgets/SCompoundWidget.h"

class ASpectrePlayerController;
class SEditableTextBox;
class SVerticalBox;

class SSpectreMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSpectreMenu) : _TitleScreen(false), _OpenOnJournal(false) {}
		SLATE_ARGUMENT(bool, TitleScreen)
		SLATE_ARGUMENT(bool, OpenOnJournal)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, ASpectrePlayerController* InController);

	TSharedPtr<SWidget> GetInitialFocus();

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	TSharedRef<SWidget> MakeButton(const FText& Label, TFunction<void()> OnClick, TAttribute<bool> IsEnabled = true);
	void ShowTitlePage();
	void ShowSavePage();
	void ShowLoadPage();
	void ShowJournalPage();
	void ShowLedgerPage();
	void AddHeading(const FText& Heading);
	void AddParagraph(const FText& Paragraph, bool bMuted = false);
	bool HasValidName() const;
	void BeginNewGame();
	/** One line of the character sheet: a name, a value and a button on each side. */
	void AddChoice(const FText& Name, TFunction<FText()> Value, TFunction<void(int32)> Step, TFunction<FLinearColor()> Swatch = nullptr);
	/** Shows the choice on whoever stands behind the menu. */
	void PreviewLooks();

	TWeakObjectPtr<ASpectrePlayerController> Controller;
	bool bTitleScreen = false;
	TSharedPtr<SVerticalBox> Page;
	TSharedPtr<SEditableTextBox> NameBox;
	FSpectreAppearance Looks;
	int32 Skin = 1;
	int32 HairStyle = 0;
	int32 HairColour = 0;
	int32 Robe = 0;
};

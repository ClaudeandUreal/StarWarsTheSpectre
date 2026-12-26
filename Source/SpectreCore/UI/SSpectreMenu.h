// Star Wars: The Spectre - title screen, pause menu, saves, journal and decision ledger.

#pragma once

#include "CoreMinimal.h"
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

	TWeakObjectPtr<ASpectrePlayerController> Controller;
	bool bTitleScreen = false;
	TSharedPtr<SVerticalBox> Page;
	TSharedPtr<SEditableTextBox> NameBox;
};

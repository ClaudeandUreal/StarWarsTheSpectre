// Star Wars: The Spectre - title screen, pause menu, saves, journal and decision ledger.

#include "UI/SSpectreMenu.h"
#include "Engine/GameInstance.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SpectreMenu"

namespace
{
	constexpr int32 ManualSlots = 5;
	constexpr int32 MaxNameLength = 24;

	FText DescribeSave(const FSpectreSaveMetadata& Save)
	{
		FFormatNamedArguments Arguments;
		Arguments.Add(TEXT("Kind"), Save.bAutosave ? LOCTEXT("KindAuto", "Autosave") : FText::FromString(Save.SlotName));
		Arguments.Add(TEXT("Player"), FText::FromString(Save.PlayerName));
		Arguments.Add(TEXT("Mission"), Save.MissionName);
		Arguments.Add(TEXT("Planet"), FText::FromName(Save.PlanetId));
		Arguments.Add(TEXT("Path"), Save.CommittedPath == ESpectrePath::None ? LOCTEXT("NoPath", "uncommitted") : UEnum::GetDisplayValueAsText(Save.CommittedPath));
		Arguments.Add(TEXT("Played"), FText::AsTimespan(FTimespan::FromSeconds(FMath::FloorToDouble(Save.PlaytimeSeconds))));
		Arguments.Add(TEXT("When"), FText::AsDateTime(Save.SavedAt));
		return FText::Format(LOCTEXT("SaveLine", "{Kind}: {Player}, {Mission} ({Planet}, {Path})\nPlayed {Played}. Saved {When}"), Arguments);
	}
}

void SSpectreMenu::Construct(const FArguments& Args, ASpectrePlayerController* InController)
{
	Controller = InController;
	bTitleScreen = Args._TitleScreen;

	const TSharedRef<SVerticalBox> Sidebar = SNew(SVerticalBox);
	auto AddItem = [&](const FText& Label, TFunction<void()> OnClick)
	{
		Sidebar->AddSlot().AutoHeight().Padding(0.f, 4.f)[MakeButton(Label, MoveTemp(OnClick))];
	};
	if (bTitleScreen)
	{
		AddItem(LOCTEXT("NewGame", "New game"), [this] { ShowTitlePage(); });
	}
	else
	{
		AddItem(LOCTEXT("Resume", "Resume"), [this] { if (Controller.IsValid()) { Controller->CloseMenu(); } });
		AddItem(LOCTEXT("Journal", "Journal"), [this] { ShowJournalPage(); });
		AddItem(LOCTEXT("Ledger", "Decisions"), [this] { ShowLedgerPage(); });
		// A test level runs without a playthrough: a save from there would be empty, and could replace a real one.
		if (!Controller->GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->GetState().PlayerName.IsEmpty())
		{
			AddItem(LOCTEXT("Save", "Save"), [this] { ShowSavePage(); });
		}
	}
	AddItem(LOCTEXT("Load", "Load"), [this] { ShowLoadPage(); });
	if (!bTitleScreen)
	{
		AddItem(LOCTEXT("ToTitle", "Quit to title"), [this]
		{
			if (Controller.IsValid()) { Controller->GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>()->AbandonPlaythrough(); }
		});
	}
	AddItem(LOCTEXT("Quit", "Quit to desktop"), [this]
	{
		if (Controller.IsValid()) { UKismetSystemLibrary::QuitGame(Controller.Get(), Controller.Get(), EQuitPreference::Quit, false); }
	});

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(SpectreStyle::Solid())
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.72f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(1180.f).HeightOverride(720.f)
			[
				SNew(SBorder)
				.BorderImage(SpectreStyle::Solid())
				.BorderBackgroundColor(SpectreStyle::Panel)
				.Padding(36.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 28.f)
					[
						SNew(STextBlock).Font(SpectreStyle::Bold(30)).ColorAndOpacity(SpectreStyle::Text)
						.Text(LOCTEXT("Title", "STAR WARS: THE SPECTRE"))
					]
					+ SVerticalBox::Slot().FillHeight(1.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 36.f, 0.f)
						[
							SNew(SBox).WidthOverride(230.f)[Sidebar]
						]
						+ SHorizontalBox::Slot().FillWidth(1.f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()[SAssignNew(Page, SVerticalBox)]
						]
					]
				]
			]
		]
	];

	if (bTitleScreen)
	{
		ShowTitlePage();
	}
	else if (Args._OpenOnJournal)
	{
		ShowJournalPage();
	}
	else
	{
		ShowSavePage();
	}
}

TSharedPtr<SWidget> SSpectreMenu::GetInitialFocus()
{
	return bTitleScreen && NameBox ? StaticCastSharedPtr<SWidget>(NameBox) : AsShared().ToSharedPtr();
}

FReply SSpectreMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (!bTitleScreen && Controller.IsValid() && (Key == EKeys::Escape || Key == EKeys::P || Key == EKeys::J || Key == EKeys::Gamepad_FaceButton_Right || Key == EKeys::Gamepad_Special_Right))
	{
		Controller->CloseMenu();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, Event);
}

TSharedRef<SWidget> SSpectreMenu::MakeButton(const FText& Label, TFunction<void()> OnClick, TAttribute<bool> IsEnabled)
{
	return SNew(SButton)
		.ButtonColorAndOpacity(SpectreStyle::PanelLight)
		.ContentPadding(FMargin(14.f, 9.f))
		.IsEnabled(MoveTemp(IsEnabled))
		.OnClicked_Lambda([OnClick = MoveTemp(OnClick)]
		{
			OnClick();
			return FReply::Handled();
		})
		[
			SNew(STextBlock).Font(SpectreStyle::Body(15)).ColorAndOpacity(SpectreStyle::Text).AutoWrapText(true).Text(Label)
		];
}

void SSpectreMenu::AddHeading(const FText& Heading)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Bold(20)).ColorAndOpacity(SpectreStyle::Accent).Text(Heading)
	];
}

void SSpectreMenu::AddParagraph(const FText& Paragraph, bool bMuted)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Body(14)).AutoWrapText(true).ColorAndOpacity(bMuted ? SpectreStyle::Muted : SpectreStyle::Text).Text(Paragraph)
	];
}

void SSpectreMenu::ShowTitlePage()
{
	Page->ClearChildren();
	AddHeading(LOCTEXT("NameHeading", "What is your name, Padawan?"));
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
	[
		SAssignNew(NameBox, SEditableTextBox)
		.Font(SpectreStyle::Body(20))
		.Padding(FMargin(12.f, 10.f))
		.HintText(LOCTEXT("NameHint", "Name"))
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How)
		{
			if (How == ETextCommit::OnEnter) { BeginNewGame(); }
		})
	];
	Page->AddSlot().AutoHeight().HAlign(HAlign_Left)
	[
		MakeButton(LOCTEXT("Begin", "Begin"), [this] { BeginNewGame(); }, TAttribute<bool>::CreateSP(this, &SSpectreMenu::HasValidName))
	];
}

bool SSpectreMenu::HasValidName() const
{
	const FString Name = NameBox ? NameBox->GetText().ToString().TrimStartAndEnd() : FString();
	return !Name.IsEmpty() && Name.Len() <= MaxNameLength;
}

void SSpectreMenu::BeginNewGame()
{
	if (HasValidName() && Controller.IsValid())
	{
		Controller->StartNewGame(NameBox->GetText().ToString().TrimStartAndEnd());
	}
}

void SSpectreMenu::ShowSavePage()
{
	Page->ClearChildren();
	AddHeading(LOCTEXT("SaveHeading", "Save"));
	USpectreSaveSubsystem* Saves = Controller->GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>();
	const TArray<FSpectreSaveMetadata> Existing = Saves->ListSaves();
	for (int32 Index = 1; Index <= ManualSlots; ++Index)
	{
		const FString Slot = FString::Printf(TEXT("Slot %d"), Index);
		const FSpectreSaveMetadata* Found = Existing.FindByPredicate([&Slot](const FSpectreSaveMetadata& Save) { return Save.SlotName == Slot; });
		const FText Label = Found ? DescribeSave(*Found) : FText::Format(LOCTEXT("EmptySlot", "{0}: empty"), FText::FromString(Slot));
		Page->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeButton(Label, [this, Saves, Slot]
			{
				Saves->SaveToSlot(Slot);
				ShowSavePage();
			})
		];
	}
}

void SSpectreMenu::ShowLoadPage()
{
	Page->ClearChildren();
	AddHeading(LOCTEXT("LoadHeading", "Load"));
	USpectreSaveSubsystem* Saves = Controller->GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>();
	const TArray<FSpectreSaveMetadata> Existing = Saves->ListSaves();
	if (Existing.IsEmpty())
	{
		AddParagraph(LOCTEXT("NoSaves", "There are no saved games yet."), true);
	}
	for (const FSpectreSaveMetadata& Save : Existing)
	{
		Page->AddSlot().AutoHeight().Padding(0.f, 4.f)
		[
			MakeButton(DescribeSave(Save), [Saves, Slot = Save.SlotName] { Saves->LoadFromSlot(Slot); })
		];
	}
}

void SSpectreMenu::ShowJournalPage()
{
	Page->ClearChildren();
	const USpectreQuestSubsystem* Quests = Controller->GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>();

	auto AddQuest = [&](FName QuestId, const FSpectreQuestProgress& Progress)
	{
		const FSpectreQuestData* Quest = Quests->FindDefinition(QuestId);
		if (!Quest)
		{
			return;
		}
		AddHeading(Progress.Status == ESpectreQuestStatus::Completed ? FText::Format(LOCTEXT("QuestDone", "{0} (complete)"), Quest->DisplayName)
			: Progress.Status == ESpectreQuestStatus::Failed ? FText::Format(LOCTEXT("QuestFailed", "{0} (closed)"), Quest->DisplayName)
			: Quest->DisplayName);
		AddParagraph(Quest->LongDescription);
		for (const FName StageId : Progress.CompletedStages)
		{
			if (const FSpectreQuestStage* Stage = Quest->FindStage(StageId)) { AddParagraph(Stage->JournalText, true); }
		}
		if (Progress.Status == ESpectreQuestStatus::Active)
		{
			if (const FSpectreQuestStage* Stage = Quest->FindStage(Progress.CurrentStageId)) { AddParagraph(Stage->JournalText); }
		}
	};

	for (const FName QuestId : Quests->GetActiveQuests())
	{
		AddQuest(QuestId, *Quests->GetLog().Find(QuestId));
	}
	for (const TPair<FName, FSpectreQuestProgress>& Pair : Quests->GetLog().Quests)
	{
		if (Pair.Value.Status != ESpectreQuestStatus::Active) { AddQuest(Pair.Key, Pair.Value); }
	}
}

void SSpectreMenu::ShowLedgerPage()
{
	Page->ClearChildren();
	AddHeading(LOCTEXT("LedgerHeading", "Decisions"));
	const TArray<FSpectreDecisionRecord>& Decisions = Controller->GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->GetState().Decisions;
	if (Decisions.IsEmpty())
	{
		AddParagraph(LOCTEXT("NoDecisions", "Nothing you have done has set your course yet."), true);
	}
	for (const FSpectreDecisionRecord& Decision : Decisions)
	{
		AddParagraph(Decision.Description);
	}
}

#undef LOCTEXT_NAMESPACE

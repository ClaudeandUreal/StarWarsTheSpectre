// Star Wars: The Spectre - title screen, pause menu, saves, journal and decision ledger.

#include "UI/SSpectreMenu.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SpectreMenu"

namespace
{
	constexpr int32 ManualSlots = 5;
	constexpr int32 MaxNameLength = 24;

	struct FNamedColour
	{
		FText Name;
		FLinearColor Colour;
	};
	const TArray<FNamedColour>& GetSkins()
	{
		static const TArray<FNamedColour> List = { { LOCTEXT("Skin1", "Fair"), { 0.62f, 0.45f, 0.35f } }, { LOCTEXT("Skin2", "Tan"), { 0.42f, 0.24f, 0.15f } }, { LOCTEXT("Skin3", "Olive"), { 0.33f, 0.21f, 0.11f } }, { LOCTEXT("Skin4", "Brown"), { 0.22f, 0.11f, 0.065f } }, { LOCTEXT("Skin5", "Dark"), { 0.1f, 0.048f, 0.028f } },
			{ LOCTEXT("Skin6", "Blue"), { 0.08f, 0.2f, 0.42f } }, { LOCTEXT("Skin7", "Green"), { 0.12f, 0.3f, 0.12f } }, { LOCTEXT("Skin8", "Red"), { 0.42f, 0.07f, 0.05f } } };
		return List;
	}
	const TArray<FNamedColour>& GetHairColours()
	{
		static const TArray<FNamedColour> List = { { LOCTEXT("Hair1", "Black"), { 0.02f, 0.015f, 0.012f } }, { LOCTEXT("Hair2", "Brown"), { 0.08f, 0.035f, 0.015f } }, { LOCTEXT("Hair3", "Red"), { 0.25f, 0.06f, 0.02f } }, { LOCTEXT("Hair4", "Fair"), { 0.42f, 0.3f, 0.13f } }, { LOCTEXT("Hair5", "Grey"), { 0.35f, 0.34f, 0.33f } }, { LOCTEXT("Hair6", "White"), { 0.75f, 0.74f, 0.72f } } };
		return List;
	}
	const TArray<FNamedColour>& GetRobes()
	{
		static const TArray<FNamedColour> List = { { LOCTEXT("Robe1", "Sand"), { 0.45f, 0.32f, 0.2f } }, { LOCTEXT("Robe2", "Brown"), { 0.17f, 0.1f, 0.055f } }, { LOCTEXT("Robe3", "Grey"), { 0.24f, 0.25f, 0.27f } }, { LOCTEXT("Robe4", "Dark blue"), { 0.06f, 0.09f, 0.18f } }, { LOCTEXT("Robe5", "Moss"), { 0.12f, 0.16f, 0.08f } }, { LOCTEXT("Robe6", "White"), { 0.6f, 0.58f, 0.53f } } };
		return List;
	}
	const TArray<TPair<FName, FText>>& GetHairStyles()
	{
		static const TArray<TPair<FName, FText>> List = { { TEXT("Short"), LOCTEXT("StyleShort", "Short") }, { TEXT("Long"), LOCTEXT("StyleLong", "Long") }, { TEXT("Tied"), LOCTEXT("StyleTied", "Tied back") }, { TEXT("Bald"), LOCTEXT("StyleBald", "None") }, { TEXT("Hood"), LOCTEXT("StyleHood", "Under a hood") } };
		return List;
	}
	int32 Cycle(int32 Now, int32 Step, int32 Count) { return (Now + Step + Count) % Count; }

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
		Sidebar->AddSlot().AutoHeight().Padding(0.f, 3.f)[SpectreStyle::MakeButton(
			SNew(STextBlock).Font(SpectreStyle::Label(16, 130)).ColorAndOpacity(SpectreStyle::Text).TransformPolicy(ETextTransformPolicy::ToUpper).Text(Label), [OnClick = MoveTemp(OnClick)]
			{
				OnClick();
				return FReply::Handled();
			})];
	};
	if (bTitleScreen)
	{
		AddItem(LOCTEXT("NewGame", "New game"), [this] { ShowTitlePage(); });
	}
	else
	{
		AddItem(LOCTEXT("Resume", "Resume"), [this] { if (Controller.IsValid()) { Controller->CloseMenu(); } });
		AddItem(LOCTEXT("Loadout", "Equipment"), [this] { if (Controller.IsValid()) { Controller->CloseMenu(); Controller->OpenLoadout(); } });
		AddItem(LOCTEXT("Journal", "Journal"), [this] { ShowJournalPage(); });
		AddItem(LOCTEXT("Ledger", "Decisions"), [this] { ShowLedgerPage(); });
		AddItem(LOCTEXT("Paths", "Paths"), [this] { if (Controller.IsValid()) { Controller->CloseMenu(); Controller->OpenPaths(); } });
		AddItem(LOCTEXT("Teachings", "Teachings"), [this] { if (Controller.IsValid()) { Controller->CloseMenu(); Controller->OpenTeachings(); } });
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

	const TSharedRef<SWidget> Name = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(3.f, 0.f, 0.f, 0.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Label(bTitleScreen ? 20 : 13, 700)).ColorAndOpacity(SpectreStyle::Warm).Text(LOCTEXT("TitleAbove", "STAR WARS"))
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(STextBlock).Font(SpectreStyle::Display(bTitleScreen ? 66 : 32, bTitleScreen ? 180 : 140)).ColorAndOpacity(SpectreStyle::Text).Text(LOCTEXT("TitleMain", "THE SPECTRE"))
		];
	const TSharedRef<SWidget> Contents = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 40.f, 0.f)
		[
			SNew(SBox).WidthOverride(bTitleScreen ? 250.f : 290.f)[Sidebar]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot().Padding(0.f, 0.f, 14.f, 0.f)[SAssignNew(Page, SVerticalBox)]
		];

	if (bTitleScreen)
	{
		// The Padawan stands on the right, in the light of the hall; the left falls into shadow.
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()[SNew(SSpectreShade)]
			+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(110.f, 0.f, 0.f, 0.f)
			[
				SNew(SBox).WidthOverride(900.f).HeightOverride(790.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 34.f)[Name]
					+ SVerticalBox::Slot().FillHeight(1.f)[Contents]
				]
			]
		];
	}
	else
	{
		ChildSlot
		[
			SNew(SBackgroundBlur).BlurStrength(9.f).HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(0.f)
			[
				SNew(SBorder)
				.BorderImage(SpectreStyle::Solid())
				.BorderBackgroundColor(FLinearColor(0.002f, 0.006f, 0.012f, 0.62f))
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(1480.f).HeightOverride(900.f)
					[
						SNew(SSpectreFrame).Cut(30.f).Padding(FMargin(48.f, 38.f))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 26.f)[Name]
							+ SVerticalBox::Slot().FillHeight(1.f)[Contents]
						]
					]
				]
			]
		];
	}

	if (bTitleScreen)
	{
		ShowTitlePage();
		// Nothing can have the focus before it has been on screen once.
		RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateLambda([this](double, float)
		{
			if (const TSharedPtr<SWidget> Focus = GetInitialFocus(); Focus && !Focus->HasAnyUserFocusOrFocusedDescendants()) { FSlateApplication::Get().SetAllUserFocus(Focus, EFocusCause::SetDirectly); }
			return EActiveTimerReturnType::Stop;
		}));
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
	return SpectreStyle::MakeButton(Label, [OnClick = MoveTemp(OnClick)]
	{
		OnClick();
		return FReply::Handled();
	}, MoveTemp(IsEnabled));
}

void SSpectreMenu::AddHeading(const FText& Heading)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)
	[
		SpectreStyle::Rule(SpectreStyle::Upper(Heading))
	];
}

void SSpectreMenu::AddParagraph(const FText& Paragraph, bool bMuted)
{
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Body(15)).LineHeightPercentage(1.12f).AutoWrapText(true).ColorAndOpacity(bMuted ? SpectreStyle::Muted : SpectreStyle::Text).Text(Paragraph)
	];
}

void SSpectreMenu::ShowTitlePage()
{
	Page->ClearChildren();
	if (Looks.BodyId.IsNone()) { Looks.BodyId = TEXT("Slender"); }
	PreviewLooks();
	AddHeading(LOCTEXT("NameHeading", "What is your name, Padawan?"));
	Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
	[
		SNew(SSpectreFrame).Cut(9.f).Ticks(false).Padding(FMargin(2.f)).Fill(FLinearColor(0.f, 0.004f, 0.01f, 0.85f))
		.Edge_Lambda([this] { return NameBox && NameBox->HasKeyboardFocus() ? SpectreStyle::Accent : SpectreStyle::Line; })
		[
		SAssignNew(NameBox, SEditableTextBox)
		.BackgroundColor(FLinearColor::Transparent)
		.ForegroundColor(SpectreStyle::Text)
		.FocusedForegroundColor(SpectreStyle::Text)
		.Font(SpectreStyle::Body(22))
		.Padding(FMargin(16.f, 10.f))
		.HintText(LOCTEXT("NameHint", "Name"))
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type How)
		{
			if (How == ETextCommit::OnEnter) { BeginNewGame(); }
		})
		]
	];
	AddChoice(LOCTEXT("Build", "Build"), [this] { return Looks.BodyId == TEXT("Broad") ? LOCTEXT("Broad", "Broad") : LOCTEXT("Slender", "Slender"); }, [this](int32) { Looks.BodyId = Looks.BodyId == TEXT("Broad") ? TEXT("Slender") : TEXT("Broad"); });
	AddChoice(LOCTEXT("Skin", "Skin"), [this] { return GetSkins()[Skin].Name; }, [this](int32 Step) { Skin = Cycle(Skin, Step, GetSkins().Num()); }, [this] { return GetSkins()[Skin].Colour; });
	AddChoice(LOCTEXT("Hair", "Hair"), [this] { return GetHairStyles()[HairStyle].Value; }, [this](int32 Step) { HairStyle = Cycle(HairStyle, Step, GetHairStyles().Num()); });
	AddChoice(LOCTEXT("HairColour", "Hair colour"), [this] { return GetHairColours()[HairColour].Name; }, [this](int32 Step) { HairColour = Cycle(HairColour, Step, GetHairColours().Num()); }, [this] { return GetHairColours()[HairColour].Colour; });
	AddChoice(LOCTEXT("Robe", "Robe"), [this] { return GetRobes()[Robe].Name; }, [this](int32 Step) { Robe = Cycle(Robe, Step, GetRobes().Num()); }, [this] { return GetRobes()[Robe].Colour; });
	Page->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 18.f, 0.f, 0.f)
	[
		MakeButton(LOCTEXT("Begin", "Begin"), [this] { BeginNewGame(); }, TAttribute<bool>::CreateSP(this, &SSpectreMenu::HasValidName))
	];
}

void SSpectreMenu::AddChoice(const FText& Name, TFunction<FText()> Value, TFunction<void(int32)> Step, TFunction<FLinearColor()> Swatch)
{
	auto Press = [this, Step](int32 Direction) { return [this, Step, Direction] { Step(Direction); PreviewLooks(); }; };
	Page->AddSlot().AutoHeight().Padding(0.f, 3.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(165.f)[SNew(STextBlock).Font(SpectreStyle::Label(14, 130)).ColorAndOpacity(SpectreStyle::Muted).Text(SpectreStyle::Upper(Name))]
		]
		+ SHorizontalBox::Slot().AutoWidth()[MakeButton(INVTEXT("<"), Press(-1))]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(180.f).HAlign(HAlign_Center)[SNew(STextBlock).Font(SpectreStyle::Bold(16)).ColorAndOpacity(SpectreStyle::Text).Text_Lambda([Value] { return Value(); })]
		]
		+ SHorizontalBox::Slot().AutoWidth()[MakeButton(INVTEXT(">"), Press(1))]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
		[
			SNew(SBox).WidthOverride(34.f).HeightOverride(22.f).Visibility(Swatch ? EVisibility::Visible : EVisibility::Hidden)
			[
				SNew(SSpectreFrame).Cut(6.f).Ticks(false).Padding(FMargin(0.f)).Edge(SpectreStyle::Line.CopyWithNewOpacity(0.8f)).Fill_Lambda([Swatch] { return Swatch ? Swatch() : FLinearColor::Transparent; })
			]
		]
	];
}

void SSpectreMenu::PreviewLooks()
{
	Looks.SkinTone = GetSkins()[Skin].Colour;
	Looks.CosmeticSlots.Add(TEXT("Hair"), GetHairStyles()[HairStyle].Key);
	Looks.HairColour = GetHairColours()[HairColour].Colour;
	Looks.RobeColour = GetRobes()[Robe].Colour;
	if (ASpectreCharacter* Body = Controller.IsValid() ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr) { Body->ApplyAppearance(Looks); }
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
		Controller->StartNewGame(NameBox->GetText().ToString().TrimStartAndEnd(), Looks);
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

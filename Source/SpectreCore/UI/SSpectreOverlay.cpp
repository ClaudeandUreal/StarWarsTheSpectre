// Star Wars: The Spectre - objectives, prompts, notices and dialogue.

#include "UI/SSpectreOverlay.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Interaction/SpectreInteractionComponent.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "Story/SpectreCommitment.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SpectreOverlay"

namespace
{
	constexpr float NoticeSeconds = 4.f;
	constexpr int32 MaxNotices = 5;
	constexpr float BarHeight = 96.f;
	constexpr float PlaceSeconds = 5.5f;
	constexpr float CurtainSeconds = 1.4f;
}

void SSpectreOverlay::Construct(const FArguments& Args, ASpectrePlayerController* InController)
{
	Controller = InController;
	SetVisibility(EVisibility::SelfHitTestInvisible);

	auto MakeBar = [](TSharedPtr<SWidget>& Out)
	{
		return SAssignNew(Out, SBox).HeightOverride(BarHeight).Visibility(EVisibility::Collapsed)
		[
			SNew(SImage).Image(SpectreStyle::Solid()).ColorAndOpacity(FLinearColor::Black)
		];
	};

	ChildSlot
	[
		SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Top)[MakeBar(Bars[0])]
		+ SOverlay::Slot().HAlign(HAlign_Fill).VAlign(VAlign_Bottom)[MakeBar(Bars[1])]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(44.f, 40.f)
		[
			SNew(SBox).WidthOverride(460.f).Visibility(EVisibility::HitTestInvisible)
			[
				SAssignNew(Objectives, SVerticalBox)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(44.f, 40.f)
		[
			SAssignNew(Notices, SVerticalBox).Visibility(EVisibility::HitTestInvisible)
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(96.f, 0.f, 0.f, 0.f)
		[
			SAssignNew(Place, SVerticalBox).Visibility(EVisibility::Collapsed)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 168.f)
		[
			SNew(SSpectreFrame).Cut(10.f).Padding(FMargin(12.f, 9.f, 22.f, 9.f)).Ticks(false)
			.Edge(SpectreStyle::Accent.CopyWithNewOpacity(0.55f))
			.Visibility(this, &SSpectreOverlay::GetPromptVisibility)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SpectreStyle::Key(INVTEXT("E"), 16)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(SpectreStyle::Bold(17)).ColorAndOpacity(SpectreStyle::Text).Text(this, &SSpectreOverlay::GetPrompt)
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 44.f)
		[
			SAssignNew(DialoguePanel, SBox).WidthOverride(1080.f).Visibility(EVisibility::Collapsed)
			[
				SNew(SSpectreFrame).Cut(22.f).Padding(FMargin(38.f, 26.f, 38.f, 24.f))
				[
					SAssignNew(Dialogue, SVerticalBox)
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 104.f)
		[
			SAssignNew(SubtitlePanel, SBox).MaxDesiredWidth(1160.f).Visibility(EVisibility::Collapsed)
			[
				SNew(SSpectreFrame).Cut(14.f).Ticks(false).Edge(FLinearColor::Transparent).Fill(FLinearColor(0.f, 0.f, 0.f, 0.62f)).Padding(FMargin(30.f, 14.f))
				[
					SAssignNew(Subtitle, SVerticalBox)
				]
			]
		]
		+ SOverlay::Slot()
		[
			SAssignNew(Curtain, SImage).Image(SpectreStyle::Solid()).ColorAndOpacity(FLinearColor::Black).Visibility(EVisibility::Collapsed)
		]
		+ SOverlay::Slot()
		[
			SAssignNew(TitleCard, SBorder)
			.BorderImage(SpectreStyle::Solid())
			.BorderBackgroundColor(FLinearColor::Black)
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.Visibility(EVisibility::Collapsed)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Font(SpectreStyle::Label(30, 900)).ColorAndOpacity(SpectreStyle::Warm).Text(NSLOCTEXT("SpectreOverlay", "TitleAbove", "STAR WARS"))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f)
				[
					SNew(STextBlock).Font(SpectreStyle::Display(104, 260)).ColorAndOpacity(SpectreStyle::Text).Text(NSLOCTEXT("SpectreOverlay", "TitleMain", "THE SPECTRE"))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 14.f, 0.f, 0.f)
				[
					SNew(SBox).WidthOverride(620.f).HeightOverride(2.f)[SNew(SImage).Image(SpectreStyle::Solid()).ColorAndOpacity(SpectreStyle::Accent)]
				]
			]
		]
	];

	RefreshObjectives();
	RefreshDialogue();
}

void SSpectreOverlay::RefreshObjectives()
{
	Objectives->ClearChildren();
	if (!Controller.IsValid())
	{
		return;
	}
	const USpectreQuestSubsystem* Quests = Controller->GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>();
	for (const FName QuestId : Quests->GetActiveQuests())
	{
		const FSpectreQuestData* Quest = Quests->FindDefinition(QuestId);
		const FSpectreQuestProgress* Progress = Quests->GetLog().Find(QuestId);
		const FSpectreQuestStage* Stage = Quest->FindStage(Progress->CurrentStageId);
		if (!Stage)
		{
			continue;
		}
		Objectives->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 2.f, 12.f, 2.f)
			[
				SNew(SBox).WidthOverride(3.f)[SNew(SImage).Image(SpectreStyle::Solid()).ColorAndOpacity(SpectreStyle::Accent)]
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(STextBlock).Font(SpectreStyle::Label(16, 110)).ColorAndOpacity(SpectreStyle::Text).ShadowOffset(FVector2D(0.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f))
				.AutoWrapText(true).Text(SpectreStyle::Upper(Quest->DisplayName))
			]
		];
		for (const FSpectreQuestObjective& Objective : Stage->Objectives)
		{
			const bool bDone = Quests->IsObjectiveComplete(QuestId, Objective);
			FText Line = Objective.Description;
			if (Objective.RequiredCount > 1)
			{
				Line = FText::Format(LOCTEXT("Counted", "{0} ({1}/{2})"), Line, Progress->ObjectiveCounts.FindRef(Objective.ObjectiveId), Objective.RequiredCount);
			}
			Objectives->AddSlot().AutoHeight().Padding(0.f, 3.f)[MakeObjective(Line, bDone, Objective.bOptional)];
		}
		Objectives->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(18.f)];
	}
}

TSharedRef<SWidget> SSpectreOverlay::MakeObjective(const FText& Line, bool bDone, bool bOptional) const
{
	// A tick or an open square as well as a colour, so the state never depends on colour alone (GDD 18).
	const FLinearColor Colour = bDone ? SpectreStyle::Muted : SpectreStyle::Text;
	const FText Shown = bOptional ? FText::Format(LOCTEXT("Optional", "{0} (optional)"), Line) : Line;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(15.f, 3.f, 0.f, 0.f)
		[
			SNew(SSpectreFrame).Cut(3.f).Ticks(false).Padding(FMargin(0.f)).Fill(FLinearColor(0.f, 0.f, 0.f, 0.45f)).Edge(bDone ? SpectreStyle::Muted : bOptional ? SpectreStyle::Warm : SpectreStyle::Accent)
			[
				SNew(SBox).WidthOverride(15.f).HeightOverride(15.f).HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(STextBlock).Font(SpectreStyle::Bold(9)).ColorAndOpacity(SpectreStyle::Accent).Text(bDone ? INVTEXT("\u2713") : FText::GetEmpty())
				]
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).Padding(10.f, 0.f, 0.f, 0.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Body(14)).AutoWrapText(true).ShadowOffset(FVector2D(0.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f)).ColorAndOpacity(Colour).Text(Shown)
		];
}

void SSpectreOverlay::RefreshDialogue()
{
	Dialogue->ClearChildren();
	const USpectreDialogueSubsystem* Talk = Controller.IsValid() ? Controller->GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>() : nullptr;
	const FSpectreDialogueNode* Node = Talk ? Talk->GetCurrentNode() : nullptr;
	DialoguePanel->SetVisibility(Node ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed);
	if (!Node)
	{
		return;
	}
	const USpectreStorySubsystem* Story = Controller->GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();

	const FText Confirmation = Controller->GetConfirmationText();
	if (Confirmation.IsEmpty())
	{
		Dialogue->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Label(18, 200)).ColorAndOpacity(SpectreStyle::Warm).Text(SpectreStyle::Upper(Story->GetDisplayName(Node->SpeakerId)))
		];
	}
	Dialogue->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Body(20)).LineHeightPercentage(1.12f).ColorAndOpacity(SpectreStyle::Text).AutoWrapText(true)
		.Text(Confirmation.IsEmpty() ? Talk->GetCurrentLine() : Confirmation)
	];
	// Before a commitment: what it costs, from the missions and companions this player really has (GDD 15.4).
	if (const ESpectrePath Path = Controller->GetPathToConfirm(); Path != ESpectrePath::None)
	{
		for (const FText& Loss : FSpectreCommitment::Preview(*Controller->GetGameInstance(), Path).Describe())
		{
			Dialogue->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
			[
				SNew(STextBlock).Font(SpectreStyle::Body(15)).ColorAndOpacity(SpectreStyle::Accent).AutoWrapText(true).Text(Loss)
			];
		}
	}
	if (Confirmation.IsEmpty())
	{
		for (const FSpectreInterjection* Remark : Talk->GetInterjections())
		{
			Dialogue->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
			[
				SNew(STextBlock).Font(SpectreStyle::Body(15)).ColorAndOpacity(SpectreStyle::Muted).AutoWrapText(true)
				.Text(FText::Format(LOCTEXT("Remark", "{0}: {1}"), Story->GetDisplayName(Remark->CompanionId), Remark->Line))
			];
		}
	}

	const TArray<FText> Options = Controller->GetDialogueOptions();
	for (int32 Index = 0; Index < Options.Num(); ++Index)
	{
		const bool bHighlighted = Index == Controller->GetHighlightedOption();
		Dialogue->AddSlot().AutoHeight().Padding(0.f, 3.f)
		[
			// Keyboard focus stays on the game, which owns the number keys.
			SpectreStyle::MakeButton(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SpectreStyle::Key(FText::AsNumber(Index + 1), 13)]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
				[
					SNew(STextBlock).Font(SpectreStyle::Body(16)).ColorAndOpacity(SpectreStyle::Text).AutoWrapText(true).Text(Options[Index])
				],
				[WeakController = Controller, Index]
				{
					if (WeakController.IsValid()) { WeakController->SelectDialogueOption(Index); }
					return FReply::Handled();
				}, true, bHighlighted, false)
		];
	}
}

void SSpectreOverlay::ShowNotice(const FText& Notice)
{
	while (Notices->NumSlots() >= MaxNotices)
	{
		Notices->RemoveSlot(Notices->GetChildren()->GetChildAt(0));
	}

	const TSharedRef<SWidget> Row = SNew(SSpectreFrame).Cut(8.f).Ticks(false).Bar(3.f).BarColour(SpectreStyle::Warm).Padding(FMargin(20.f, 10.f, 18.f, 10.f))
		[
			SNew(STextBlock).Font(SpectreStyle::Body(14)).ColorAndOpacity(SpectreStyle::Text).Text(Notice)
		];
	// Slides in from the side, and fades away before it goes.
	Row->SetRenderOpacity(0.f);
	Row->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateLambda([Weak = TWeakPtr<SWidget>(Row), Age = 0.f](double, float Delta) mutable
	{
		const TSharedPtr<SWidget> Shown = Weak.Pin();
		if (!Shown) { return EActiveTimerReturnType::Stop; }
		Age += Delta;
		const float In = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Age / 0.35f, 0.f, 1.f), 3.f);
		Shown->SetRenderOpacity(In * FMath::Clamp((NoticeSeconds - Age) / 0.5f, 0.f, 1.f));
		Shown->SetRenderTransform(FSlateRenderTransform(FVector2f((1.f - In) * 60.f, 0.f)));
		return EActiveTimerReturnType::Continue;
	}));
	Notices->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 0.f, 0.f, 8.f)[Row];

	Row->RegisterActiveTimer(NoticeSeconds, FWidgetActiveTimerDelegate::CreateLambda(
		[WeakNotices = TWeakPtr<SVerticalBox>(Notices), WeakRow = TWeakPtr<SWidget>(Row)](double, float)
		{
			const TSharedPtr<SVerticalBox> Box = WeakNotices.Pin();
			const TSharedPtr<SWidget> Expired = WeakRow.Pin();
			if (Box && Expired)
			{
				Box->RemoveSlot(Expired.ToSharedRef());
			}
			return EActiveTimerReturnType::Stop;
		}));
}

void SSpectreOverlay::SetCinematic(bool bPlaying)
{
	bCinematic = bPlaying;
	// Nothing that has just been done may be read out over a film. The journal has it.
	Notices->SetVisibility(bPlaying ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	if (!bPlaying) { Darkness = 1.f; }
	ShowSubtitle(FText::GetEmpty(), FText::GetEmpty());
	SetTitleCard(0.f);
}

void SSpectreOverlay::ShowSubtitle(const FText& Speaker, const FText& Line)
{
	Subtitle->ClearChildren();
	SubtitlePanel->SetVisibility(Line.IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
	if (!Line.IsEmpty())
	{
		Subtitle->AddSlot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 0.f, 0.f, 4.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Label(17, 240)).ColorAndOpacity(SpectreStyle::Warm).Text(SpectreStyle::Upper(Speaker))
		];
		Subtitle->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Font(SpectreStyle::Body(25)).ColorAndOpacity(SpectreStyle::Text).WrapTextAt(1080.f).Justification(ETextJustify::Center).Text(Line)
		];
	}
}

void SSpectreOverlay::SetTitleCard(float Opacity)
{
	TitleCard->SetVisibility(Opacity > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	TitleCard->SetRenderOpacity(Opacity);
}

void SSpectreOverlay::ShowPlace(const FText& Name, const FText& Where)
{
	Darkness = 1.f;
	PlaceTime = 0.f;
	Place->ClearChildren();
	Place->AddSlot().AutoHeight().Padding(4.f, 0.f, 0.f, 6.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Label(17, 420)).ColorAndOpacity(SpectreStyle::Warm).ShadowOffset(FVector2D(0.f, 1.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.7f)).Text(SpectreStyle::Upper(Where))
	];
	Place->AddSlot().AutoHeight()
	[
		SNew(STextBlock).Font(SpectreStyle::Display(54, 160)).ColorAndOpacity(SpectreStyle::Text).ShadowOffset(FVector2D(0.f, 2.f)).ShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f)).Text(SpectreStyle::Upper(Name))
	];
	Place->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(4.f, 12.f, 0.f, 0.f)
	[
		SNew(SBox).HeightOverride(2.f).WidthOverride_Lambda([this] { return FOptionalSize(360.f * FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(PlaceTime / 1.6f, 0.f, 1.f), 3.f)); })
		[
			SNew(SImage).Image(SpectreStyle::Solid()).ColorAndOpacity(SpectreStyle::Accent)
		]
	];
}

void SSpectreOverlay::Tick(const FGeometry& Geometry, const double Now, const float DeltaTime)
{
	SCompoundWidget::Tick(Geometry, Now, DeltaTime);
	// A hitch while a level loads must not swallow the fade.
	const float Step = FMath::Min(DeltaTime, 0.05f);
	const bool bTalking = DialoguePanel->GetVisibility() != EVisibility::Collapsed;
	Letterbox = FMath::FInterpTo(Letterbox, bCinematic || bTalking ? 1.f : 0.f, Step, 5.f);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Bars[Index]->SetVisibility(Letterbox > 0.01f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		Bars[Index]->SetRenderTransform(FSlateRenderTransform(FVector2f(0.f, (Index == 0 ? -1.f : 1.f) * BarHeight * (1.f - Letterbox))));
	}
	Darkness = FMath::Max(Darkness - Step / CurtainSeconds, 0.f);
	Curtain->SetVisibility(Darkness > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	Curtain->SetRenderOpacity(FMath::SmoothStep(0.f, 1.f, Darkness));

	// Nothing competes with a conversation or a film.
	const bool bPlaying = Controller.IsValid() && Controller->GetControlMode() == ESpectreControlMode::Exploration;
	const float Clear = 1.f - Letterbox;
	Objectives->SetVisibility(Clear > 0.01f && bPlaying ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	Objectives->SetRenderOpacity(Clear);

	if (PlaceTime >= 0.f)
	{
		if (bPlaying && !bCinematic) { PlaceTime += Step; }
		const float Shown = FMath::Clamp((PlaceTime - 0.5f) / 0.9f, 0.f, 1.f) * FMath::Clamp((PlaceSeconds - PlaceTime) / 1.f, 0.f, 1.f);
		Place->SetVisibility(Shown > 0.f && bPlaying ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
		Place->SetRenderOpacity(Shown);
		if (PlaceTime > PlaceSeconds)
		{
			PlaceTime = -1.f;
			Place->SetVisibility(EVisibility::Collapsed);
		}
	}
}

FText SSpectreOverlay::GetPrompt() const
{
	const ASpectreCharacter* Character = Controller.IsValid() ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	return Character ? Character->GetInteraction()->GetPrompt() : FText::GetEmpty();
}

EVisibility SSpectreOverlay::GetPromptVisibility() const
{
	const ASpectreCharacter* Character = Controller.IsValid() ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	const bool bShow = Character && Controller->GetControlMode() == ESpectreControlMode::Exploration && Character->GetInteraction()->GetFocus();
	return bShow ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

#undef LOCTEXT_NAMESPACE

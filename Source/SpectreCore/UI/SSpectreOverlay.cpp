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
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SpectreOverlay"

namespace
{
	constexpr float NoticeSeconds = 4.f;
	constexpr int32 MaxNotices = 5;
}

void SSpectreOverlay::Construct(const FArguments& Args, ASpectrePlayerController* InController)
{
	Controller = InController;
	SetVisibility(EVisibility::SelfHitTestInvisible);

	ChildSlot
	[
		SNew(SOverlay)
		.Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(36.f)
		[
			SNew(SBox).WidthOverride(400.f).Visibility(EVisibility::HitTestInvisible)
			[
				SAssignNew(Objectives, SVerticalBox)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(36.f)
		[
			SAssignNew(Notices, SVerticalBox).Visibility(EVisibility::HitTestInvisible)
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 150.f)
		[
			SNew(SBorder)
			.BorderImage(SpectreStyle::Solid())
			.BorderBackgroundColor(SpectreStyle::Panel)
			.Padding(FMargin(18.f, 9.f))
			.Visibility(this, &SSpectreOverlay::GetPromptVisibility)
			[
				SNew(STextBlock).Font(SpectreStyle::Bold(16)).ColorAndOpacity(SpectreStyle::Text).Text(this, &SSpectreOverlay::GetPrompt)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 48.f)
		[
			SAssignNew(DialoguePanel, SBox).WidthOverride(1040.f).Visibility(EVisibility::Collapsed)
			[
				SNew(SBorder)
				.BorderImage(SpectreStyle::Solid())
				.BorderBackgroundColor(SpectreStyle::Panel)
				.Padding(FMargin(28.f, 22.f))
				[
					SAssignNew(Dialogue, SVerticalBox)
				]
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 90.f)
		[
			SAssignNew(SubtitlePanel, SBox).MaxDesiredWidth(1160.f).Visibility(EVisibility::Collapsed)
			[
				SNew(SBorder)
				.BorderImage(SpectreStyle::Solid())
				.BorderBackgroundColor(SpectreStyle::Panel)
				.Padding(FMargin(24.f, 14.f))
				[
					SAssignNew(Subtitle, SVerticalBox)
				]
			]
		]
		+ SOverlay::Slot()
		[
			SAssignNew(TitleCard, SBorder)
			.BorderImage(SpectreStyle::Solid())
			.BorderBackgroundColor(FLinearColor::Black)
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.Visibility(EVisibility::Collapsed)
			[
				SNew(STextBlock).Font(SpectreStyle::Bold(84)).ColorAndOpacity(SpectreStyle::Text)
				.Text(NSLOCTEXT("SpectreOverlay", "GameTitle", "STAR WARS: THE SPECTRE"))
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
		Objectives->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Bold(17)).ColorAndOpacity(SpectreStyle::Accent).ShadowOffset(FVector2D(1.f, 1.f)).Text(Quest->DisplayName)
		];
		for (const FSpectreQuestObjective& Objective : Stage->Objectives)
		{
			const bool bDone = Quests->IsObjectiveComplete(QuestId, Objective);
			FText Line = Objective.Description;
			if (Objective.RequiredCount > 1)
			{
				Line = FText::Format(LOCTEXT("Counted", "{0} ({1}/{2})"), Line, Progress->ObjectiveCounts.FindRef(Objective.ObjectiveId), Objective.RequiredCount);
			}
			if (Objective.bOptional)
			{
				Line = FText::Format(LOCTEXT("Optional", "{0} (optional)"), Line);
			}
			// A tick as well as a colour, so the state never depends on colour alone (GDD 18).
			Line = FText::Format(bDone ? LOCTEXT("Done", "\u2713  {0}") : LOCTEXT("Open", "\u2022  {0}"), Line);
			Objectives->AddSlot().AutoHeight().Padding(6.f, 2.f)
			[
				SNew(STextBlock).Font(SpectreStyle::Body(14)).AutoWrapText(true).ShadowOffset(FVector2D(1.f, 1.f))
				.ColorAndOpacity(bDone ? SpectreStyle::Muted : SpectreStyle::Text).Text(Line)
			];
		}
		Objectives->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(14.f)];
	}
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
		Dialogue->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
		[
			SNew(STextBlock).Font(SpectreStyle::Bold(17)).ColorAndOpacity(SpectreStyle::Accent).Text(Story->GetDisplayName(Node->SpeakerId))
		];
	}
	Dialogue->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
	[
		SNew(STextBlock).Font(SpectreStyle::Body(18)).ColorAndOpacity(SpectreStyle::Text).AutoWrapText(true)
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
			SNew(SButton)
			// Keyboard focus stays on the game, which owns the number keys.
			.IsFocusable(false)
			.ButtonColorAndOpacity(bHighlighted ? SpectreStyle::Accent : SpectreStyle::PanelLight)
			.ContentPadding(FMargin(12.f, 8.f))
			.OnClicked_Lambda([WeakController = Controller, Index]
			{
				if (WeakController.IsValid())
				{
					WeakController->SelectDialogueOption(Index);
				}
				return FReply::Handled();
			})
			[
				SNew(STextBlock).Font(SpectreStyle::Body(15)).ColorAndOpacity(SpectreStyle::Text).AutoWrapText(true)
				.Text(FText::Format(LOCTEXT("OptionLine", "{0}.  {1}"), Index + 1, Options[Index]))
			]
		];
	}
}

void SSpectreOverlay::ShowNotice(const FText& Notice)
{
	while (Notices->NumSlots() >= MaxNotices)
	{
		Notices->RemoveSlot(Notices->GetChildren()->GetChildAt(0));
	}

	const TSharedRef<SWidget> Row = SNew(SBorder)
		.BorderImage(SpectreStyle::Solid())
		.BorderBackgroundColor(SpectreStyle::Panel)
		.Padding(FMargin(14.f, 8.f))
		[
			SNew(STextBlock).Font(SpectreStyle::Body(14)).ColorAndOpacity(SpectreStyle::Text).Text(Notice)
		];
	Notices->AddSlot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 0.f, 0.f, 6.f)[Row];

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
	Objectives->SetVisibility(bPlaying ? EVisibility::Collapsed : EVisibility::HitTestInvisible);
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
			SNew(STextBlock).Font(SpectreStyle::Bold(18)).ColorAndOpacity(SpectreStyle::Accent).Text(Speaker)
		];
		Subtitle->AddSlot().AutoHeight().HAlign(HAlign_Center)
		[
			SNew(STextBlock).Font(SpectreStyle::Body(27)).ColorAndOpacity(SpectreStyle::Text).WrapTextAt(1080.f).Justification(ETextJustify::Center).Text(Line)
		];
	}
}

void SSpectreOverlay::SetTitleCard(float Opacity)
{
	TitleCard->SetVisibility(Opacity > 0.f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
	TitleCard->SetRenderOpacity(Opacity);
}

FText SSpectreOverlay::GetPrompt() const
{
	const ASpectreCharacter* Character = Controller.IsValid() ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	return Character ? FText::Format(LOCTEXT("Prompt", "[E]  {0}"), Character->GetInteraction()->GetPrompt()) : FText::GetEmpty();
}

EVisibility SSpectreOverlay::GetPromptVisibility() const
{
	const ASpectreCharacter* Character = Controller.IsValid() ? Cast<ASpectreCharacter>(Controller->GetPawn()) : nullptr;
	const bool bShow = Character && Controller->GetControlMode() == ESpectreControlMode::Exploration && Character->GetInteraction()->GetFocus();
	return bShow ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
}

#undef LOCTEXT_NAMESPACE

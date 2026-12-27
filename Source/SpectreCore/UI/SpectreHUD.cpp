// Star Wars: The Spectre - owns the on-screen widgets.

#include "UI/SpectreHUD.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/UserInterfaceSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SSpectreCombatHud.h"
#include "UI/SSpectreMenu.h"
#include "UI/SSpectreOverlay.h"
#include "UI/SSpectrePanel.h"
#include "Widgets/Layout/SDPIScaler.h"

#define LOCTEXT_NAMESPACE "SpectreHUD"

namespace
{
	constexpr int32 CombatOrder = -1;
	constexpr int32 OverlayOrder = 0;
	constexpr int32 MenuOrder = 10;
}

void ASpectreHUD::BeginPlay()
{
	Super::BeginPlay();
	EnsureOverlay();
	UGameInstance* Game = GetGameInstance();
	Game->GetSubsystem<USpectreStorySubsystem>()->OnStoryChanged.AddUObject(this, &ThisClass::HandleStoryChanged);
	Game->GetSubsystem<USpectreQuestSubsystem>()->OnQuestUpdated.AddUObject(this, &ThisClass::HandleQuestUpdated);
	Game->GetSubsystem<USpectreQuestSubsystem>()->OnObjectiveCompleted.AddUObject(this, &ThisClass::HandleObjectiveCompleted);
	Game->GetSubsystem<USpectreSaveSubsystem>()->OnGameSaved.AddUObject(this, &ThisClass::HandleGameSaved);
}

void ASpectreHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGameInstance* Game = GetGameInstance())
	{
		if (USpectreStorySubsystem* Story = Game->GetSubsystem<USpectreStorySubsystem>()) { Story->OnStoryChanged.RemoveAll(this); }
		if (USpectreQuestSubsystem* Quests = Game->GetSubsystem<USpectreQuestSubsystem>())
		{
			Quests->OnQuestUpdated.RemoveAll(this);
			Quests->OnObjectiveCompleted.RemoveAll(this);
		}
		if (USpectreSaveSubsystem* Saves = Game->GetSubsystem<USpectreSaveSubsystem>()) { Saves->OnGameSaved.RemoveAll(this); }
	}
	HideMenus();
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && OverlayRoot)
	{
		Viewport->RemoveViewportWidgetContent(CombatRoot.ToSharedRef());
		Viewport->RemoveViewportWidgetContent(OverlayRoot.ToSharedRef());
	}
	Overlay.Reset();
	OverlayRoot.Reset();
	CombatRoot.Reset();
	Super::EndPlay(Reason);
}

void ASpectreHUD::EnsureOverlay()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Overlay || !Viewport)
	{
		return;
	}
	CombatRoot = Scaled(SNew(SSpectreCombatHud, CastChecked<ASpectrePlayerController>(GetOwningPlayerController())));
	CombatRoot->SetVisibility(EVisibility::HitTestInvisible);
	Viewport->AddViewportWidgetContent(CombatRoot.ToSharedRef(), CombatOrder);
	OverlayRoot = Scaled(SAssignNew(Overlay, SSpectreOverlay, CastChecked<ASpectrePlayerController>(GetOwningPlayerController())));
	OverlayRoot->SetVisibility(EVisibility::SelfHitTestInvisible);
	Viewport->AddViewportWidgetContent(OverlayRoot.ToSharedRef(), OverlayOrder);
}

void ASpectreHUD::ShowTitleScreen()
{
	ShowMenuWidget(true, false);
}

void ASpectreHUD::ShowMenu(bool bOnJournal)
{
	ShowMenuWidget(false, bOnJournal);
}

void ASpectreHUD::ShowMenuWidget(bool bTitleScreen, bool bOnJournal)
{
	HideMenus();
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport)
	{
		return;
	}
	AddMenuRoot(SAssignNew(Menu, SSpectreMenu, CastChecked<ASpectrePlayerController>(GetOwningPlayerController()))
		.TitleScreen(bTitleScreen)
		.OpenOnJournal(bOnJournal));
	FSlateApplication::Get().SetAllUserFocus(Menu->GetInitialFocus(), EFocusCause::SetDirectly);
}

void ASpectreHUD::ShowPanel(FName PanelId, FName SubId)
{
	HideMenus();
	if (GetWorld()->GetGameViewport())
	{
		const TSharedRef<SSpectrePanel> Panel = SNew(SSpectrePanel, CastChecked<ASpectrePlayerController>(GetOwningPlayerController())).PanelId(PanelId).SubId(SubId);
		AddMenuRoot(Panel);
		FSlateApplication::Get().SetAllUserFocus(Panel->GetInitialFocus(), EFocusCause::SetDirectly);
	}
}

void ASpectreHUD::AddMenuRoot(TSharedRef<SWidget> Content)
{
	MenuRoot = Scaled(Content);
	GetWorld()->GetGameViewport()->AddViewportWidgetContent(MenuRoot.ToSharedRef(), MenuOrder);
}

void ASpectreHUD::HideMenus()
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && MenuRoot)
	{
		Viewport->RemoveViewportWidgetContent(MenuRoot.ToSharedRef());
	}
	Menu.Reset();
	MenuRoot.Reset();
}

void ASpectreHUD::RefreshDialogue()
{
	EnsureOverlay();
	if (Overlay)
	{
		Overlay->RefreshDialogue();
	}
}

void ASpectreHUD::ShowNotice(const FText& Notice)
{
	EnsureOverlay();
	if (Overlay) { Overlay->ShowNotice(Notice); }
}

void ASpectreHUD::SetCinematic(bool bPlaying)
{
	EnsureOverlay();
	if (Overlay) { Overlay->SetCinematic(bPlaying); }
}

void ASpectreHUD::ShowSubtitle(const FText& Speaker, const FText& Line)
{
	if (Overlay) { Overlay->ShowSubtitle(Speaker, Line); }
}

void ASpectreHUD::SetTitleCard(float Opacity)
{
	if (Overlay) { Overlay->SetTitleCard(Opacity); }
}

TSharedRef<SWidget> ASpectreHUD::Scaled(TSharedRef<SWidget> Content) const
{
	return SNew(SDPIScaler)
		.DPIScale_Lambda([World = TWeakObjectPtr<UWorld>(GetWorld())]
		{
			FVector2D Size(1920.0, 1080.0);
			if (const UGameViewportClient* Viewport = World.IsValid() ? World->GetGameViewport() : nullptr)
			{
				Viewport->GetViewportSize(Size);
			}
			return GetDefault<UUserInterfaceSettings>()->GetDPIScaleBasedOnSize(FIntPoint(FMath::TruncToInt32(Size.X), FMath::TruncToInt32(Size.Y)));
		})
		[
			Content
		];
}

void ASpectreHUD::HandleStoryChanged()
{
	if (Overlay) { Overlay->RefreshObjectives(); }
}

void ASpectreHUD::HandleQuestUpdated(FName QuestId)
{
	if (Overlay) { Overlay->RefreshObjectives(); }
}

void ASpectreHUD::HandleObjectiveCompleted(FName QuestId, FName ObjectiveId)
{
	const FSpectreQuestData* Quest = GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->FindDefinition(QuestId);
	if (!Overlay || !Quest)
	{
		return;
	}
	for (const FSpectreQuestStage& Stage : Quest->Stages)
	{
		for (const FSpectreQuestObjective& Objective : Stage.Objectives)
		{
			if (Objective.ObjectiveId == ObjectiveId)
			{
				Overlay->ShowNotice(FText::Format(LOCTEXT("ObjectiveDone", "Done: {0}"), Objective.Description));
			}
		}
	}
}

void ASpectreHUD::HandleGameSaved(const FSpectreSaveMetadata& Metadata)
{
	if (Overlay)
	{
		Overlay->ShowNotice(Metadata.bAutosave ? LOCTEXT("Autosaved", "Autosaved") : LOCTEXT("Saved", "Game saved"));
	}
}

#undef LOCTEXT_NAMESPACE

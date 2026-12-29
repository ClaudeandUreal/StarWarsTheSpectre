// Star Wars: The Spectre - owns the on-screen widgets.

#include "UI/SpectreHUD.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SSpectreCombatHud.h"
#include "UI/SSpectreMenu.h"
#include "UI/SSpectreOverlay.h"
#include "UI/SSpectrePanel.h"

#define LOCTEXT_NAMESPACE "SpectreHUD"

namespace
{
	constexpr int32 CombatOrder = -1;
	constexpr int32 OverlayOrder = 0;
	constexpr int32 MenuOrder = 10;

	struct FPlace { const TCHAR* Level; FText Name; FText Where; };

	/** What stands on the screen when the player arrives. */
	const FPlace* FindPlace(const FString& Level)
	{
		static const FText Coruscant = LOCTEXT("Coruscant", "Coruscant"), Depths = LOCTEXT("Depths", "Coruscant, lower levels"), Korriban = LOCTEXT("Korriban", "Korriban"), Deep = LOCTEXT("Space", "Deep space");
		static const FPlace Places[] = {
			{ TEXT("L_JediTemple"), LOCTEXT("P1", "The Jedi Temple"), Coruscant }, { TEXT("L_CouncilChamber"), LOCTEXT("P2", "The Council Chamber"), Coruscant }, { TEXT("L_TempleWorkshop"), LOCTEXT("P3", "The Workshop"), Coruscant },
			{ TEXT("L_TempleArchive"), LOCTEXT("P4", "The Archives"), Coruscant }, { TEXT("L_TempleHalls"), LOCTEXT("P5", "The Temple Halls"), Coruscant }, { TEXT("L_Crossroads"), LOCTEXT("P6", "The Crossroads"), Coruscant },
			{ TEXT("L_SithHouse"), LOCTEXT("P7", "The Sith House"), Coruscant }, { TEXT("L_SenateOffices"), LOCTEXT("P8", "The Senate Offices"), Coruscant }, { TEXT("L_StrategicCommand"), LOCTEXT("P9", "Strategic Command"), Coruscant },
			{ TEXT("L_DelegationHall"), LOCTEXT("P10", "The Delegation Hall"), Coruscant }, { TEXT("L_HolocronVault"), LOCTEXT("P11", "The Vault"), Coruscant }, { TEXT("L_FangHouse"), LOCTEXT("P12", "The Gilded Fang"), Depths },
			{ TEXT("L_LowerLevels"), LOCTEXT("P13", "The Lower Levels"), Depths }, { TEXT("L_TransportYard"), LOCTEXT("P14", "The Transport Yard"), Depths }, { TEXT("L_OldQuarter"), LOCTEXT("P15", "The Old Quarter"), Depths },
			{ TEXT("L_Harrower"), LOCTEXT("P16", "The Harrower"), Deep }, { TEXT("L_HarrowerWreck"), LOCTEXT("P17", "The Wreck of the Harrower"), Deep }, { TEXT("L_Meridian"), LOCTEXT("P18", "The Meridian"), Deep }, { TEXT("L_SalvageShip"), LOCTEXT("P19", "The Salvage Ship"), Deep },
			{ TEXT("L_VanguardStation"), LOCTEXT("P20", "Vanguard Station"), Deep }, { TEXT("L_DeadDrop"), LOCTEXT("P21", "The Dead Drop"), Deep }, { TEXT("L_KeizarVolvec"), LOCTEXT("P22", "The Keizar-Volvec"), LOCTEXT("PrisonShip", "The prison ship") },
			{ TEXT("L_Cinderworks"), LOCTEXT("P23", "The Cinderworks"), LOCTEXT("Eriadu", "Eriadu") }, { TEXT("L_Korriban"), LOCTEXT("P24", "The Valley"), Korriban }, { TEXT("L_KorribanWar"), LOCTEXT("P25", "The Assault"), Korriban }, { TEXT("L_KorribanDefence"), LOCTEXT("P26", "The Defence"), Korriban },
			{ TEXT("L_DarkCourt"), LOCTEXT("P27", "The Dark Court"), Korriban }, { TEXT("L_TempleBothawui"), LOCTEXT("P28", "The New Temple"), LOCTEXT("Bothawui", "Bothawui") }, { TEXT("L_TempleRyloth"), LOCTEXT("P29", "The New Temple"), LOCTEXT("Ryloth", "Ryloth") },
			{ TEXT("L_TempleOrdMantell"), LOCTEXT("P30", "The New Temple"), LOCTEXT("OrdMantell", "Ord Mantell") }, { TEXT("L_Mandalore"), LOCTEXT("P31", "The Clan Hall"), LOCTEXT("Mandalore", "Mandalore") }, { TEXT("L_OrvalDam"), LOCTEXT("P32", "The Dam"), LOCTEXT("Orval", "Orval") },
			{ TEXT("L_Scrapyard"), LOCTEXT("P33", "The Scrapyard"), LOCTEXT("Tell", "Tell") },
			{ TEXT("L_ServiceLevels"), LOCTEXT("P34", "The Service Levels"), LOCTEXT("Senate", "Beneath the Senate") }, { TEXT("L_AntiquitiesMarket"), LOCTEXT("P35", "The Antiquities Market"), Depths }, { TEXT("L_ListeningPost"), LOCTEXT("P36", "The Listening Post"), LOCTEXT("Tell", "Tell") }, { TEXT("L_SecondPage"), LOCTEXT("P37", "The Second Page"), Deep } };
		for (const FPlace& Place : Places) { if (Level == Place.Level) { return &Place; } }
		return nullptr;
	}
}

void ASpectreHUD::BeginPlay()
{
	Super::BeginPlay();
	EnsureOverlay();
	if (const FPlace* Place = Overlay ? FindPlace(UGameplayStatics::GetCurrentLevelName(this)) : nullptr) { Overlay->ShowPlace(Place->Name, Place->Where); }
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
	CombatRoot = SNew(SSpectreCombatHud, CastChecked<ASpectrePlayerController>(GetOwningPlayerController()));
	CombatRoot->SetVisibility(EVisibility::HitTestInvisible);
	Viewport->AddViewportWidgetContent(CombatRoot.ToSharedRef(), CombatOrder);
	OverlayRoot = SAssignNew(Overlay, SSpectreOverlay, CastChecked<ASpectrePlayerController>(GetOwningPlayerController()));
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
	MenuRoot = Content;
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

// Star Wars: The Spectre - input contexts and the flow between playing, talking and menus.

#include "Player/SpectrePlayerController.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Combat/SpectreCombatComponent.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Interaction/SpectreInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Interaction/SpectreInteractable.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectreGameMode.h"
#include "Player/SpectreInputConfig.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "SpectreCore.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreHUD.h"
#include "World/SpectreCinematic.h"
#include "World/SpectreWarActors.h"

#define LOCTEXT_NAMESPACE "SpectreController"

ASpectrePlayerController::ASpectrePlayerController()
{
	InputConfigAsset = TSoftObjectPtr<USpectreInputConfig>(FSoftObjectPath(TEXT("/Game/Input/DA_SpectreInput.DA_SpectreInput")));
}

void ASpectrePlayerController::BeginPlay()
{
	Super::BeginPlay();

	GetDialogue()->OnDialogueChanged.AddUObject(this, &ThisClass::HandleDialogueChanged);
	GetDialogue()->OnDialogueEnded.AddUObject(this, &ThisClass::HandleDialogueEnded);
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->OnPanelRequested.AddUObject(this, &ThisClass::OpenPanel);

	const bool bPlaythroughBegun = !GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->GetState().PlayerName.IsEmpty();
	const ASpectreGameMode* GameMode = GetWorld()->GetAuthGameMode<ASpectreGameMode>();
	if (bPlaythroughBegun || (GameMode && !GameMode->bNeedsPlaythrough))
	{
		SetControlMode(ESpectreControlMode::Exploration);
	}
	else
	{
		bOnTitle = true;
		SetControlMode(ESpectreControlMode::Menu);
		if (ASpectreHUD* HUD = GetSpectreHUD())
		{
			HUD->ShowTitleScreen();
		}
		ShowPortrait(true);
	}
	GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>()->HandleArrival();
}

void ASpectrePlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USpectreDialogueSubsystem* Dialogue = GetDialogue())
	{
		Dialogue->OnDialogueChanged.RemoveAll(this);
		Dialogue->OnDialogueEnded.RemoveAll(this);
		Dialogue->Abort();
	}
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr)
	{
		Story->OnPanelRequested.RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ASpectrePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	InputConfig = InputConfigAsset.LoadSynchronous();
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (!InputConfig || !Input)
	{
		UE_LOG(LogSpectre, Error, TEXT("No input: %s is missing, or the project does not use Enhanced Input."), *InputConfigAsset.ToString());
		return;
	}
	Input->BindAction(InputConfig->Interact, ETriggerEvent::Started, this, &ThisClass::HandleInteract);
	Input->BindAction(InputConfig->OpenMenu, ETriggerEvent::Started, this, &ThisClass::HandleOpenMenu);
	Input->BindAction(InputConfig->OpenLoadout, ETriggerEvent::Started, this, &ThisClass::OpenLoadout);
	Input->BindAction(InputConfig->OpenJournal, ETriggerEvent::Started, this, &ThisClass::HandleOpenJournal);
	Input->BindAction(InputConfig->DialogueAdvance, ETriggerEvent::Started, this, &ThisClass::HandleDialogueAdvance);
	Input->BindAction(InputConfig->DialogueNavigate, ETriggerEvent::Started, this, &ThisClass::HandleDialogueNavigate);
	Input->BindAction(InputConfig->DialogueSelect, ETriggerEvent::Started, this, &ThisClass::HandleDialogueSelect);
	BindPawnInput();
}

void ASpectrePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindPawnInput();
}

void ASpectrePlayerController::BindPawnInput()
{
	// Possession and input setup can happen in either order.
	ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn());
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	if (PlayerCharacter && Input && InputConfig && BoundPawn != PlayerCharacter)
	{
		PlayerCharacter->BindMovementInput(*Input, *InputConfig);
		PlayerCharacter->BindCombatInput(*Input, *InputConfig);
		PlayerCharacter->GetCombat()->OnArmedChanged.AddUObject(this, &ThisClass::RefreshContexts);
		PlayerCharacter->GetCombat()->OnDied.AddUObject(this, &ThisClass::HandleDefeat);
		RetryPoint = PlayerCharacter->GetActorTransform();
		BoundPawn = PlayerCharacter;
	}
}

void ASpectrePlayerController::RefreshContexts()
{
	UEnhancedInputLocalPlayerSubsystem* Input = GetLocalPlayer() ? GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!Input || !InputConfig)
	{
		return;
	}
	const ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn());
	const bool bExploring = Mode == ESpectreControlMode::Exploration && !bDefeated;
	// A gun on a roof is a weapon too, although both hands are empty.
	const bool bArmed = PlayerCharacter && (PlayerCharacter->GetCombat()->GetState().bArmed || Cast<ASpectreSkyGun>(PlayerCharacter->GetOccupation()));
	auto Use = [Input](const UInputMappingContext* Context, bool bWanted, int32 Priority)
	{
		if (Context && Input->HasMappingContext(Context) != bWanted)
		{
			if (bWanted) { Input->AddMappingContext(Context, Priority); }
			else { Input->RemoveMappingContext(Context); }
		}
	};
	Use(InputConfig->ExplorationContext, bExploring, 0);
	Use(InputConfig->CombatContext, bExploring && bArmed, 1);
	Use(InputConfig->DialogueContext, Mode == ESpectreControlMode::Dialogue || Mode == ESpectreControlMode::Cinematic, 0);
}

void ASpectrePlayerController::SetControlMode(ESpectreControlMode NewMode)
{
	const ESpectreControlMode OldMode = Mode;
	Mode = NewMode;
	if (const ASpectreCharacter* Body = Cast<ASpectreCharacter>(GetPawn())) { Body->GetCombat()->EditState().bSheltered = Mode == ESpectreControlMode::Dialogue || Mode == ESpectreControlMode::Cinematic; }
	if (ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn()); PlayerCharacter && Mode != ESpectreControlMode::Exploration)
	{
		PlayerCharacter->ReleaseControls();
		// Nobody talks to a lit blade, and nobody should hear it hum through a cinematic.
		if (Mode != ESpectreControlMode::Menu) { PlayerCharacter->SetWeaponDrawn(false); }
	}
	else if (PlayerCharacter && (OldMode == ESpectreControlMode::Dialogue || OldMode == ESpectreControlMode::Cinematic))
	{
		const ASpectreGameMode* GameMode = GetWorld()->GetAuthGameMode<ASpectreGameMode>();
		if (GameMode && GameMode->bStartsArmed) { PlayerCharacter->SetWeaponDrawn(true); }
	}
	RefreshContexts();

	SetShowMouseCursor(Mode == ESpectreControlMode::Dialogue || Mode == ESpectreControlMode::Menu);
	switch (Mode)
	{
	case ESpectreControlMode::Exploration:
	case ESpectreControlMode::Cinematic:
		SetInputMode(FInputModeGameOnly());
		break;
	case ESpectreControlMode::Dialogue:
		SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
		break;
	case ESpectreControlMode::Menu:
		// The HUD focuses the menu itself once it is on screen.
		SetInputMode(FInputModeUIOnly());
		break;
	}
	// The title screen has nothing to pause, and somebody who breathes in front of the camera.
	SetPause(Mode == ESpectreControlMode::Menu && !bOnTitle);
}

// --- Dialogue ---

TArray<FText> ASpectrePlayerController::GetDialogueOptions() const
{
	if (!ChoiceToConfirm.IsNone())
	{
		return { LOCTEXT("ConfirmYes", "Yes. I'm certain."), LOCTEXT("ConfirmNo", "Let me think again.") };
	}
	TArray<FText> Options;
	for (const FSpectreDialogueChoice* Choice : GetDialogue()->GetAvailableChoices())
	{
		Options.Add(Choice->Text);
	}
	if (Options.IsEmpty())
	{
		Options.Add(LOCTEXT("Continue", "Continue"));
	}
	return Options;
}

FText ASpectrePlayerController::GetConfirmationText() const
{
	for (const FSpectreDialogueChoice* Choice : GetDialogue()->GetAvailableChoices())
	{
		if (Choice->ChoiceId == ChoiceToConfirm)
		{
			return Choice->ConfirmText;
		}
	}
	return FText::GetEmpty();
}

ESpectrePath ASpectrePlayerController::GetPathToConfirm() const
{
	for (const FSpectreDialogueChoice* Choice : GetDialogue()->GetAvailableChoices())
	{
		const FSpectreAction* Commitment = Choice->ChoiceId == ChoiceToConfirm ? Choice->Actions.FindByPredicate([](const FSpectreAction& Action) { return Action.Type == ESpectreActionType::CommitPath; }) : nullptr;
		if (Commitment) { return Commitment->Path; }
	}
	return ESpectrePath::None;
}

void ASpectrePlayerController::SelectDialogueOption(int32 Index)
{
	USpectreDialogueSubsystem* Dialogue = GetDialogue();
	if (Mode != ESpectreControlMode::Dialogue || !Dialogue->IsActive())
	{
		return;
	}

	if (!ChoiceToConfirm.IsNone())
	{
		if (Index == 0)
		{
			Dialogue->Choose(ChoiceToConfirm, true);
		}
		else if (Index == 1)
		{
			HandleDialogueChanged();
		}
		return;
	}

	const TArray<const FSpectreDialogueChoice*> Choices = Dialogue->GetAvailableChoices();
	if (Choices.IsEmpty())
	{
		Dialogue->Advance();
	}
	else if (Choices.IsValidIndex(Index))
	{
		const FName ChoiceId = Choices[Index]->ChoiceId;
		if (Dialogue->Choose(ChoiceId) == ESpectreChoiceResult::NeedsConfirmation)
		{
			ChoiceToConfirm = ChoiceId;
			HighlightedOption = INDEX_NONE;
			if (ASpectreHUD* HUD = GetSpectreHUD())
			{
				HUD->RefreshDialogue();
			}
		}
	}
}

void ASpectrePlayerController::HandleDialogueChanged()
{
	ChoiceToConfirm = NAME_None;
	HighlightedOption = INDEX_NONE;
	if (Mode != ESpectreControlMode::Dialogue)
	{
		SetControlMode(ESpectreControlMode::Dialogue);
	}
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->RefreshDialogue();
	}
}

void ASpectrePlayerController::HandleDialogueEnded(FName DialogueId)
{
	ChoiceToConfirm = NAME_None;
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->RefreshDialogue();
	}
	if (Mode == ESpectreControlMode::Dialogue)
	{
		if (PendingPanelId.IsNone())
		{
			SetControlMode(ESpectreControlMode::Exploration);
		}
		else
		{
			// Not by way of exploration: giving the game the focus takes effect a moment later, and would take it from the panel.
			ShowPanel(std::exchange(PendingPanelId, NAME_None), PendingPanelSubId);
		}
	}
}

void ASpectrePlayerController::HandleDialogueAdvance()
{
	if (Mode == ESpectreControlMode::Cinematic)
	{
		HandleSkip();
		return;
	}
	// With several options on screen, confirm only one the player has highlighted: mashing through lines must not choose.
	if (HighlightedOption != INDEX_NONE)
	{
		SelectDialogueOption(HighlightedOption);
	}
	else if (GetDialogueOptions().Num() == 1)
	{
		SelectDialogueOption(0);
	}
}

void ASpectrePlayerController::HandleDialogueNavigate(const FInputActionValue& Value)
{
	if (Mode != ESpectreControlMode::Dialogue)
	{
		return;
	}
	const int32 Count = GetDialogueOptions().Num();
	const int32 Step = Value.Get<float>() > 0.f ? 1 : -1;
	HighlightedOption = HighlightedOption == INDEX_NONE ? (Step > 0 ? 0 : Count - 1) : (HighlightedOption + Step + Count) % Count;
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->RefreshDialogue();
	}
}

void ASpectrePlayerController::HandleDialogueSelect(const FInputActionValue& Value)
{
	SelectDialogueOption(FMath::RoundToInt32(Value.Get<float>()) - 1);
}

// --- Exploration and menus ---

void ASpectrePlayerController::HandleInteract()
{
	ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn());
	if (PlayerCharacter && Mode == ESpectreControlMode::Exploration)
	{
		// Whatever the hands are full of comes first, and lets go of them.
		if (ISpectreInteractable* Held = Cast<ISpectreInteractable>(PlayerCharacter->GetOccupation()))
		{
			Held->Interact(*PlayerCharacter);
			return;
		}
		PlayerCharacter->GetInteraction()->TryInteract();
	}
}

void ASpectrePlayerController::HandleOpenMenu()
{
	OpenMenu(false);
}

void ASpectrePlayerController::HandleOpenJournal()
{
	OpenMenu(true);
}

void ASpectrePlayerController::OpenLoadout()
{
	OpenPanel(TEXT("Loadout"));
}

void ASpectrePlayerController::OpenPaths()
{
	OpenPanel(TEXT("Paths"));
}

void ASpectrePlayerController::OpenTeachings()
{
	OpenPanel(TEXT("Teachings"));
}

void ASpectrePlayerController::OpenMenu(bool bOnJournal)
{
	if (Mode == ESpectreControlMode::Exploration)
	{
		SetControlMode(ESpectreControlMode::Menu);
		if (ASpectreHUD* HUD = GetSpectreHUD())
		{
			HUD->ShowMenu(bOnJournal);
		}
	}
}

void ASpectrePlayerController::OpenPanel(FName PanelId, FName SubId)
{
	if (Mode == ESpectreControlMode::Dialogue)
	{
		PendingPanelId = PanelId;
		PendingPanelSubId = SubId;
	}
	else if (Mode == ESpectreControlMode::Exploration && !PanelId.IsNone())
	{
		ShowPanel(PanelId, SubId);
	}
}

void ASpectrePlayerController::ShowPanel(FName PanelId, FName SubId)
{
	OpenPanelId = PanelId;
	SetControlMode(ESpectreControlMode::Menu);
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->ShowPanel(PanelId, SubId);
	}
}

void ASpectrePlayerController::CloseMenu()
{
	OpenPanelId = NAME_None;
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->HideMenus();
	}
	SetControlMode(ESpectreControlMode::Exploration);
}

// --- Cinematics ---

void ASpectrePlayerController::BeginCinematic(ASpectreCinematic& Cinematic)
{
	Watching = &Cinematic;
	SkipBefore = 0.0;
	SetControlMode(ESpectreControlMode::Cinematic);
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->SetCinematic(true);
	}
}

void ASpectrePlayerController::EndCinematic()
{
	Watching.Reset();
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->SetCinematic(false);
	}
	SetControlMode(ESpectreControlMode::Exploration);
}

void ASpectrePlayerController::HandleSkip()
{
	if (!Watching.IsValid() || !Watching->CanSkip())
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (Now < SkipBefore)
	{
		Watching->Skip();
		return;
	}
	// Asks once, so a key still held from the last conversation does not throw a scene away.
	SkipBefore = Now + 4.0;
	if (ASpectreHUD* HUD = GetSpectreHUD())
	{
		HUD->ShowNotice(LOCTEXT("SkipHint", "Press again to skip"));
	}
}

void ASpectrePlayerController::StartNewGame(const FString& PlayerName, const FSpectreAppearance& Appearance)
{
	const ASpectreGameMode* GameMode = GetWorld()->GetAuthGameMode<ASpectreGameMode>();
	const FName OpeningQuest = GameMode ? GameMode->OpeningQuest : GetDefault<ASpectreGameMode>()->OpeningQuest;
	GetGameInstance()->GetSubsystem<USpectreSaveSubsystem>()->StartNewGame(PlayerName, OpeningQuest);
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->SetAppearance(Appearance);
	if (ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn())) { PlayerCharacter->ApplyAppearance(Appearance); }
	bOnTitle = false;
	ShowPortrait(false);
	CloseMenu();
}

void ASpectrePlayerController::ShowPortrait(bool bShow)
{
	APawn* Body = GetPawn();
	if (Portrait)
	{
		SetViewTarget(Body);
		Portrait->Destroy();
		Portrait = nullptr;
	}
	if (!bShow || !Body)
	{
		return;
	}
	// The menu covers the left of the screen, so the face belongs on the right.
	const FVector Ahead = Body->GetActorForwardVector();
	const FRotator View(-4.f, (-Ahead).Rotation().Yaw - 24.f, 0.f);
	Portrait = GetWorld()->SpawnActor<ACameraActor>(Body->GetActorLocation() + Ahead * 235.0 + FVector(0.f, 0.f, 38.f), View);
	Portrait->GetCameraComponent()->SetFieldOfView(70.f);
	Portrait->GetCameraComponent()->SetConstraintAspectRatio(false);
	SetViewTarget(Portrait);
}

// --- Defeat ---

void ASpectrePlayerController::HandleDefeat()
{
	if (bDefeated)
	{
		return;
	}
	bDefeated = true;
	if (ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn()))
	{
		PlayerCharacter->ReleaseControls();
		PlayerCharacter->GetInteraction()->SetEnabled(false);
	}
	RefreshContexts();
	GetWorldTimerManager().SetTimer(RetryTimer, this, &ThisClass::Retry, RetryDelay);
}

void ASpectrePlayerController::Retry()
{
	bDefeated = false;
	if (ASpectreCharacter* PlayerCharacter = Cast<ASpectreCharacter>(GetPawn()))
	{
		PlayerCharacter->Revive(RetryPoint);
		PlayerCharacter->GetInteraction()->SetEnabled(true);
	}
	RefreshContexts();
	OnRetry.Broadcast();
}

USpectreDialogueSubsystem* ASpectrePlayerController::GetDialogue() const
{
	return GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>() : nullptr;
}

ASpectreHUD* ASpectrePlayerController::GetSpectreHUD() const
{
	return Cast<ASpectreHUD>(GetHUD());
}

#undef LOCTEXT_NAMESPACE

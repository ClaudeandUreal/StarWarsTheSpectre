// Star Wars: The Spectre - default game mode.

#include "Player/SpectreGameMode.h"
#include "Combat/SpectreCombatAssets.h"
#include "Engine/GameInstance.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreHUD.h"

ASpectreGameMode::ASpectreGameMode()
{
	DefaultPawnClass = ASpectreCharacter::StaticClass();
	PlayerControllerClass = ASpectrePlayerController::StaticClass();
	HUDClass = ASpectreHUD::StaticClass();
}

// --- Arena ---

ASpectreArenaGameMode::ASpectreArenaGameMode()
{
	OpeningQuest = NAME_None;
	bNeedsPlaythrough = false;
	bStartsArmed = true;
	bShowsControls = true;
}

void ASpectreArenaGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()) { Story->OnWorldEvent.AddUObject(this, &ThisClass::HandleWorldEvent); }
}

void ASpectreArenaGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (USpectreStorySubsystem* Story = GetGameInstance() ? GetGameInstance()->GetSubsystem<USpectreStorySubsystem>() : nullptr) { Story->OnWorldEvent.RemoveAll(this); }
	Super::EndPlay(Reason);
}

void ASpectreArenaGameMode::HandleWorldEvent(FName EventId)
{
	const TPair<FName, ESpectreDifficulty> Choices[] = {
		{ TEXT("Arena.Difficulty.Story"), ESpectreDifficulty::Story },
		{ TEXT("Arena.Difficulty.Normal"), ESpectreDifficulty::Normal },
		{ TEXT("Arena.Difficulty.Hard"), ESpectreDifficulty::Hard } };
	for (const TPair<FName, ESpectreDifficulty>& Choice : Choices)
	{
		if (Choice.Key == EventId) { GetGameInstance()->GetSubsystem<USpectreCombatLibrary>()->SetDifficulty(Choice.Value); }
	}
}

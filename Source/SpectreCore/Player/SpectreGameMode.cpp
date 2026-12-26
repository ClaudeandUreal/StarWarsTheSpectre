// Star Wars: The Spectre - default game mode.

#include "Player/SpectreGameMode.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "UI/SpectreHUD.h"

ASpectreGameMode::ASpectreGameMode()
{
	DefaultPawnClass = ASpectreCharacter::StaticClass();
	PlayerControllerClass = ASpectrePlayerController::StaticClass();
	HUDClass = ASpectreHUD::StaticClass();
}

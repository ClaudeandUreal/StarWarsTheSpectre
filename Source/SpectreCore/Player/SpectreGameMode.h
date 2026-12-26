// Star Wars: The Spectre - default game mode.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SpectreGameMode.generated.h"

UCLASS()
class SPECTRECORE_API ASpectreGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASpectreGameMode();

	/** Started for every new playthrough. */
	UPROPERTY(EditDefaultsOnly, Category = "Spectre")
	FName OpeningQuest = TEXT("M1_1_NameAndPromise");
};

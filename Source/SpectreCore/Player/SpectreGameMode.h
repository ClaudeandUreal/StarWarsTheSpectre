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

	/** Opens the title screen when no playthrough is running. Test levels start at once. */
	UPROPERTY(EditDefaultsOnly, Category = "Spectre")
	bool bNeedsPlaythrough = true;

	/** The player arrives with the lightsaber in hand. */
	UPROPERTY(EditDefaultsOnly, Category = "Spectre")
	bool bStartsArmed = false;

	/** Lists the combat controls on screen. */
	UPROPERTY(EditDefaultsOnly, Category = "Spectre")
	bool bShowsControls = false;
};

/**
 * For Content/Levels/Testing/L_CombatArena: straight into the fight, without a playthrough or quests. The console in the
 * arena starts encounters and sets the difficulty through world events.
 */
UCLASS()
class SPECTRECORE_API ASpectreArenaGameMode : public ASpectreGameMode
{
	GENERATED_BODY()

public:
	ASpectreArenaGameMode();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void HandleWorldEvent(FName EventId);
};

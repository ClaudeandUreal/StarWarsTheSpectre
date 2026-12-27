// Star Wars: The Spectre - an enemy. Which one is a matter of data: see Combat/Combatants.

#pragma once

#include "CoreMinimal.h"
#include "Player/SpectreCharacterBase.h"
#include "SpectreEnemyCharacter.generated.h"

class USpectreWeaponComponent;

UCLASS()
class SPECTRECORE_API ASpectreEnemyCharacter : public ASpectreCharacterBase
{
	GENERATED_BODY()

public:
	ASpectreEnemyCharacter(const FObjectInitializer& ObjectInitializer);

	/** A file in Combat/Combatants. Set before BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName CombatantId = TEXT("PirateBlade");

	/** Walks between these places while nothing happens. In world space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FVector> PatrolPoints;

	USpectreWeaponComponent* GetWeapon() const { return Weapon; }
	bool IsOutOfPicture() const { return bOutOfPicture; }
	/** After a fight in which they went down: back on their feet, with their weapon. */
	void GetUp();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Not drawn while the camera is inside the body, or while an ally hides the player from it. */
	void StepOutOfPicture();
	void HandleStruck();
	void HandleDied();

	UPROPERTY(VisibleAnywhere, Category = "Spectre|Combat")
	TObjectPtr<USpectreWeaponComponent> Weapon;

	float LastHealth = 0.f;
	bool bOutOfPicture = false;
};

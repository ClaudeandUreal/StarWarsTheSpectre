// Star Wars: The Spectre - input assets used by the player (GDD 16.3).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "SpectreInputConfig.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * Points code at the input assets, so that keys can be remapped in the editor without touching player logic.
 * The Combat, Inventory, Customisation and Ship contexts from GDD 16.3 join this list with the systems that need them.
 */
UCLASS(BlueprintType)
class SPECTRECORE_API USpectreInputConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contexts")
	TObjectPtr<UInputMappingContext> ExplorationContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contexts")
	TObjectPtr<UInputMappingContext> DialogueContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Move;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Look;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Jump;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Sprint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Walk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Crouch;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> Interact;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> OpenMenu;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Exploration")
	TObjectPtr<UInputAction> OpenJournal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UInputAction> DialogueAdvance;

	/** Axis: positive is down the list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UInputAction> DialogueNavigate;

	/** Axis: the number of the option, starting at 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TObjectPtr<UInputAction> DialogueSelect;
};

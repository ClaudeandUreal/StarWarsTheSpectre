// Star Wars: The Spectre - finds what the player can use right now.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SpectreInteractionComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FSpectreFocusChanged);

UCLASS()
class SPECTRECORE_API USpectreInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USpectreInteractionComponent();

	/** The actor the prompt refers to, or null. */
	AActor* GetFocus() const { return Focus.Get(); }
	FText GetPrompt() const;

	/** Uses the focused actor. Returns false if there is nothing to use. */
	bool TryInteract();
	/** Off, nothing is offered. */
	void SetEnabled(bool bNowEnabled) { bEnabled = bNowEnabled; Refresh(); }

	/** Looks for the best target now instead of waiting for the next scan. */
	void Refresh();

	UPROPERTY(EditDefaultsOnly, Category = "Spectre|Interaction")
	float Reach = 260.f;

	FSpectreFocusChanged OnFocusChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	AActor* FindBestTarget() const;

	TWeakObjectPtr<AActor> Focus;
	FTimerHandle ScanTimer;
	bool bEnabled = true;
};

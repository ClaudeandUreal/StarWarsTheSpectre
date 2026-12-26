// Star Wars: The Spectre - things the player can use.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SpectreInteractable.generated.h"

UINTERFACE(meta = (CannotImplementInterfaceInBlueprint))
class SPECTRECORE_API USpectreInteractable : public UInterface
{
	GENERATED_BODY()
};

class SPECTRECORE_API ISpectreInteractable
{
	GENERATED_BODY()

public:
	virtual bool CanInteract() const = 0;
	/** What the prompt says, for example "Talk to Master Talia Renn". */
	virtual FText GetInteractionPrompt() const = 0;
	virtual void Interact(APawn& User) = 0;
};

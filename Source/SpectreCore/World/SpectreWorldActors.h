// Star Wars: The Spectre - level actors that connect a map to quests and dialogue.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/SpectreInteractable.h"
#include "Narrative/SpectreNarrativeTypes.h"
#include "Player/SpectreCharacterBase.h"
#include "SpectreWorldActors.generated.h"

class UBoxComponent;
class USpectreConditionComponent;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreConditionalDialogue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	TArray<FSpectreCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dialogue")
	FName DialogueId;
};

/** Someone to talk to. Present in the level only while its conditions pass. */
UCLASS()
class SPECTRECORE_API ASpectreNPC : public ASpectreCharacterBase, public ISpectreInteractable
{
	GENERATED_BODY()

public:
	ASpectreNPC(const FObjectInitializer& ObjectInitializer);

	/** The first entry whose conditions pass is the conversation on offer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre", meta = (TitleProperty = "DialogueId"))
	TArray<FSpectreConditionalDialogue> Dialogues;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> PresentWhen;

	/** Appears next to this one, wherever they are by then. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName Beside;

	/** Out of the picture while somebody fights in their name. */
	void SetAway(bool bInAway);
	/** Takes over from the fighter, where the fight ended. */
	void TakePlace(const FVector& Feet, float Yaw);

	virtual bool CanInteract() const override;
	virtual FText GetInteractionPrompt() const override;
	virtual void Interact(APawn& User) override;

protected:
	virtual void PostInitializeComponents() override;

	virtual void SetPresent(bool bPresent);

private:
	FName FindDialogue() const;

	bool bAway = false;
};

/** A console, datapad, crate or display the player can use while its conditions pass. */
UCLASS()
class SPECTRECORE_API ASpectreInteractableProp : public AActor, public ISpectreInteractable
{
	GENERATED_BODY()

public:
	ASpectreInteractableProp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> UsableWhen;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FText Prompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName DialogueId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FSpectreAction> Actions;

	/** Can be used once in each visit to the level: one of several clues or crates that a quest counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bOnce = false;

	/** Something to pick up: gone from the level while it cannot be used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bHiddenUnlessUsable = false;

	virtual bool CanInteract() const override;
	virtual FText GetInteractionPrompt() const override { return Prompt; }
	virtual void Interact(APawn& User) override;

protected:
	virtual void PostInitializeComponents() override;

private:
	bool bUsed = false;
};

/** Sends a quest event each time the player walks in. */
UCLASS()
class SPECTRECORE_API ASpectreQuestTrigger : public AActor
{
	GENERATED_BODY()

public:
	ASpectreQuestTrigger();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UBoxComponent> Box;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EventId;

	/** Only counts while the player moves at least this fast inside it. Used to teach sprinting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float MinimumSpeed = 0.f;

	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
};

/** Slides open while its conditions pass. */
UCLASS()
class SPECTRECORE_API ASpectreDoor : public AActor
{
	GENERATED_BODY()

public:
	ASpectreDoor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> OpenWhen;

	/** Where the panel goes when open, relative to where it was placed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FVector OpenOffset = FVector(0.f, 0.f, 390.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float OpenSeconds = 1.2f;

	bool IsOpen() const { return bOpen; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PostInitializeComponents() override;

private:
	void SetOpen(bool bInOpen);

	bool bOpen = false;
	float OpenAmount = 0.f;
};

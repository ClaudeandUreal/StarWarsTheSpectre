// Star Wars: The Spectre - shared body for the player and NPCs.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SpectreCharacterBase.generated.h"

class UAnimInstance;
class UStaticMeshComponent;

/**
 * Uses a skeletal mesh when the project has one at SkeletalBody, and simple shapes otherwise. Epic's mannequins may not be
 * redistributed in a public repository, so a fresh clone runs with shapes until Tools/AddMannequins.ps1 has been run.
 */
UCLASS(Abstract)
class SPECTRECORE_API ASpectreCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	ASpectreCharacterBase(const FObjectInitializer& ObjectInitializer);

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Cast id, for example "Talia". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName CharacterId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	TSoftObjectPtr<USkeletalMesh> SkeletalBody;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	TSoftClassPtr<UAnimInstance> BodyAnimation;

	/** Colour of the placeholder shapes, or of the mannequin's paint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	FLinearColor PlaceholderColour = FLinearColor(0.45f, 0.32f, 0.2f);

protected:
	virtual void BeginPlay() override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

private:
	void ApplyBody();
	void UpdatePlaceholderHeight(float HalfHeight);

	UPROPERTY(VisibleAnywhere, Category = "Spectre|Body")
	TObjectPtr<UStaticMeshComponent> PlaceholderTorso;

	UPROPERTY(VisibleAnywhere, Category = "Spectre|Body")
	TObjectPtr<UStaticMeshComponent> PlaceholderHead;
};

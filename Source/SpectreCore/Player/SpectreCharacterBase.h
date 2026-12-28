// Star Wars: The Spectre - shared body for the player, NPCs and enemies.

#pragma once

#include "Combat/SpectreCombatTypes.h"
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SpectreCharacterBase.generated.h"

class UAnimInstance;
class USpectreCombatComponent;
class USpectreFigureComponent;
struct FSpectreBodyMotion;
struct FSpectreLook;

/**
 * Uses a skeletal mesh when the project has one at SkeletalBody, and a figure made of simple shapes otherwise. Epic's
 * mannequins may not be redistributed in a public repository, so a fresh clone runs with figures until
 * Tools/AddMannequins.ps1 has been run.
 */
UCLASS(Abstract)
class SPECTRECORE_API ASpectreCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	ASpectreCharacterBase(const FObjectInitializer& ObjectInitializer);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void MoveBlockedBy(const FHitResult& Impact) override;
	virtual void Landed(const FHitResult& Hit) override;

	/** Cast id, for example "Talia". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName CharacterId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	TSoftObjectPtr<USkeletalMesh> SkeletalBody;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	TSoftClassPtr<UAnimInstance> BodyAnimation;

	/** The stand-in without a skeletal mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	ESpectreFigure FigureKind = ESpectreFigure::Person;

	/** Colour of the stand-in's clothes or armour, or of the mannequin's paint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	FLinearColor PlaceholderColour = FLinearColor(0.45f, 0.32f, 0.2f);

	USpectreFigureComponent* GetFigure() const { return Figure; }
	/** Null for characters that never fight. */
	USpectreCombatComponent* GetCombat() const { return Combat; }

	/** Where the body is and what it does, for whatever draws it. */
	void DescribeBody(FTransform& OutSpace, FSpectrePose& OutPose, FSpectreBodyMotion& OutMotion) const;

protected:
	virtual void BeginPlay() override;
	void ApplyBody();
	/** Skin and hair of the stand-in. */
	virtual FSpectreLook GetLook() const;

	/** Created by the classes that fight. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Combat")
	TObjectPtr<USpectreCombatComponent> Combat;

private:
	/** Whoever has fallen out of the world is put back where they last stood. Otherwise a fight could never end. */
	void KeepInWorld(float DeltaSeconds);

	UPROPERTY(VisibleAnywhere, Category = "Spectre|Body")
	TObjectPtr<USpectreFigureComponent> Figure;

	/** Two of them, because the last one may be the very edge. The first is the older one. */
	FVector Footing[2] = { FVector::ZeroVector, FVector::ZeroVector };
	int32 Footings = 0;
	float FootingTimer = 0.f;
};

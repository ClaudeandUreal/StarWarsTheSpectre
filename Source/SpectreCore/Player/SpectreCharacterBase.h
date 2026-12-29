// Star Wars: The Spectre - shared body for the player, NPCs and enemies.

#pragma once

#include "Combat/SpectreCombatTypes.h"
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SpectreCharacterBase.generated.h"

class UAnimInstance;
class USpectreCombatComponent;
class USpectreFaceComponent;
class USpectreRobeComponent;
class ASpectreExtra;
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

	/** For animals that do not fight. Fighters have their size from their data. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	float BodyScale = 1.f;

	/** An animal that is down and stays down. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	bool bKneels = false;

	/** Who stands on its shoulders, if anybody does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	FName RiderId;

	/** Colour of the stand-in's clothes or armour, or of the mannequin's paint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre|Body")
	FLinearColor PlaceholderColour = FLinearColor(0.45f, 0.32f, 0.2f);

	ASpectreExtra* GetRider() const { return Rider; }
	/** Null for machines, helmets and figures. */
	USpectreFaceComponent* GetFace() const { return Face; }
	USpectreFigureComponent* GetFigure() const { return Figure; }
	/** Null for characters that never fight. */
	USpectreCombatComponent* GetCombat() const { return Combat; }

	/** Skin and hair of the stand-in. */
	virtual FSpectreLook GetLook() const;

	/** Where the body is and what it does, for whatever draws it. */
	void DescribeBody(FTransform& OutSpace, FSpectrePose& OutPose, FSpectreBodyMotion& OutMotion) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void ApplyBody();
	/** Dresses the skeletal body according to who it is. */
	void Dress();
	/** Puts a real head on the body, and a real body into the clothes. Both come with the engine; without them nothing changes. */
	bool TakeShape(const FSpectreLook& Look, bool bBroad, bool bPlates, bool bHooded);
	/** The person, or the kind of fighter for those without a name. */
	FString GetCastName() const;

	/** Created by the classes that fight. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre|Combat")
	TObjectPtr<USpectreCombatComponent> Combat;

private:
	/** Whoever has fallen out of the world is put back where they last stood. Otherwise a fight could never end. */
	void KeepInWorld(float DeltaSeconds);

	UPROPERTY(Transient)
	TObjectPtr<ASpectreExtra> Rider;

	UPROPERTY(VisibleAnywhere, Category = "Spectre|Body")
	TObjectPtr<USpectreFigureComponent> Figure;

	UPROPERTY(Transient)
	TObjectPtr<USpectreFaceComponent> Face;
	/** Flesh in the clothes. The body above still does all the moving, unseen. */
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Flesh;
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Hairs;
	UPROPERTY(Transient)
	TObjectPtr<USpectreRobeComponent> Robe;

	/** Two of them, because the last one may be the very edge. The first is the older one. */
	FVector Footing[2] = { FVector::ZeroVector, FVector::ZeroVector };
	int32 Footings = 0;
	float FootingTimer = 0.f;
};

// Star Wars: The Spectre - level actors for staged missions: lighting, timers, checkpoints, extras and stealth.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/SpectreInteractable.h"
#include "World/SpectreWorldActors.h"
#include "SpectreStageActors.generated.h"

class UPointLightComponent;
class USpectreConditionComponent;
class USpotLightComponent;
class UStaticMeshComponent;

/** Moves nothing by itself. It tells the animation how fast a cinematic is moving the figure. */
UCLASS()
class SPECTRECORE_API USpectreStageMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	USpectreStageMovement() { PrimaryComponentTick.bStartWithTickEnabled = false; }

	void ShowMotion(const FVector& InVelocity, bool bFalling);
};

/** A figure without lines or behaviour: crowds and cinematic doubles. It walks when something moves it. */
UCLASS()
class SPECTRECORE_API ASpectreExtra : public ASpectreCharacterBase
{
	GENERATED_BODY()

public:
	ASpectreExtra(const FObjectInitializer& ObjectInitializer);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	FVector LastLocation = FVector::ZeroVector;
};

/**
 * An opponent until real enemies exist (GDD 19, phase 2): the player walks up and strikes it down. It sends its encounter event
 * once, which is all the quests wait for, so the combat system can replace it without touching the missions.
 */
UCLASS()
class SPECTRECORE_API ASpectreStandInFoe : public ASpectreNPC
{
	GENERATED_BODY()

public:
	ASpectreStandInFoe(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EncounterEvent;

	/** The event is sent once, by the last of a group to fall, as a real encounter does it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bGroup = false;

	bool IsDown() const { return bDown; }

	virtual bool CanInteract() const override;
	virtual FText GetInteractionPrompt() const override;
	virtual void Interact(APawn& User) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** The fallen stay where they fell, although the quest has moved on. */
	virtual void SetPresent(bool bPresent) override;

private:
	bool bDown = false;
	float Fallen = 0.f;
};

/** A lamp that burns while its conditions pass, for example emergency lighting. */
UCLASS()
class SPECTRECORE_API ASpectreLamp : public AActor
{
	GENERATED_BODY()

public:
	ASpectreLamp();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> LitWhen;

protected:
	virtual void PostInitializeComponents() override;
};

/** Brings the player here when the story broadcasts its world event. */
UCLASS()
class SPECTRECORE_API ASpectreMarker : public AActor
{
	GENERATED_BODY()

public:
	ASpectreMarker();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EventId;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void HandleWorldEvent(FName Event);
};

/** Sends a quest event after a time spent playing while its conditions pass. Conversations and menus do not count. */
UCLASS()
class SPECTRECORE_API ASpectreCountdown : public AActor
{
	GENERATED_BODY()

public:
	ASpectreCountdown();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> RunsWhile;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float Seconds = 240.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName EventId;

	/** Shown when this much time is left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float WarningSeconds = 45.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FText Warning;

	float GetRemaining() const { return Seconds - Elapsed; }

	virtual void Tick(float DeltaSeconds) override;

private:
	float Elapsed = 0.f;
	bool bWarned = false;
	bool bSent = false;
};

/**
 * A guard or camera the player has to get past unseen. Being noticed sends the player back to ReturnTo; it never ends the
 * game, so the solo escape is demanding without costing progress. Crouching shortens the distance at which it sees. A guard who
 * has not noticed the player can be taken down from behind.
 */
UCLASS()
class SPECTRECORE_API ASpectreWatcher : public AActor, public ISpectreInteractable
{
	GENERATED_BODY()

public:
	ASpectreWatcher();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpotLightComponent> Beam;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> ActiveWhen;

	/** A camera: small, fixed high up, and silent. Otherwise a guard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	bool bCamera = false;

	/** Walks this far from where it was placed and back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FVector PatrolOffset = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float WalkSpeed = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float PauseSeconds = 1.6f;

	/** Turns this far to either side when it does not walk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float SweepDegrees = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float SweepSeconds = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float Range = 850.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float HalfAngle = 26.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float SecondsToNotice = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FVector ReturnTo = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float ReturnYaw = 0.f;

	/** How often the player has been noticed by this one. */
	int32 GetTimesNoticed() const { return TimesNoticed; }
	bool CanSee(const APawn& Target) const;
	/** Whether someone standing or crouching there will be in view after this many seconds, if nothing disturbs the patrol. */
	bool WouldSee(const FVector& Where, float EyeHeight, bool bLow, float SecondsAhead) const;

	FTransform GetPoseAt(float Time) const;
	/** How long the patrol has been running. */
	float GetClock() const { return Clock; }
	bool IsDown() const { return bDown; }
	bool IsActive() const;

	virtual bool CanInteract() const override;
	virtual FText GetInteractionPrompt() const override;
	virtual void Interact(APawn& User) override;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

private:
	void HandleActive(bool bActive);

	FVector Home = FVector::ZeroVector;
	float HomeYaw = 0.f;
	float Clock = 0.f;
	/** 0 is unaware, 1 is found. */
	float Alarm = 0.f;
	int32 TimesNoticed = 0;
	bool bDown = false;
};

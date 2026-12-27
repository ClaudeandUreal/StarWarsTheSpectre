// Star Wars: The Spectre - plays a Level Sequence as part of the story (GDD 16.8).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SpectreCinematic.generated.h"

class ALevelSequenceActor;
class ASpectrePlayerController;
class ULevelSequence;
class ULevelSequencePlayer;
class USpectreConditionComponent;

/** One spoken line. The words live in a dialogue asset, so they are written, checked and translated like all others. */
USTRUCT(BlueprintType)
struct SPECTRECORE_API FSpectreCinematicCue
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic")
	float Time = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic")
	float Duration = 3.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cinematic")
	FName NodeId;
};

/**
 * Plays once when its conditions pass, then sends FinishedEvent, also when the player skips it. The sequence moves cameras
 * and actors; lines and the title card are timed here.
 */
UCLASS()
class SPECTRECORE_API ASpectreCinematic : public AActor
{
	GENERATED_BODY()

public:
	ASpectreCinematic();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<USpectreConditionComponent> PlayWhen;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TObjectPtr<ULevelSequence> Sequence;

	/** Actors that exist only for the cinematic: hidden before and after it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<TObjectPtr<AActor>> StageActors;

	/** The dialogue asset that holds the lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName ScriptId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	TArray<FSpectreCinematicCue> Cues;

	/** Fades to the game's title from this moment on. Negative for none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float TitleTime = -1.f;

	/** The player cannot skip before this moment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	float SkippableFrom = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spectre")
	FName FinishedEvent;

	bool IsPlaying() const { return bPlaying; }
	float GetTime() const;
	bool CanSkip() const { return bPlaying && GetTime() >= SkippableFrom; }
	void Skip();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;

private:
	void HandleConditions(bool bPassing);
	void Start(ASpectrePlayerController& Viewer);
	void ShowStage(bool bShow);
	void UpdateLines();
	void Finish();

	UFUNCTION()
	void HandleSequenceFinished();

	UPROPERTY()
	TObjectPtr<ULevelSequencePlayer> Player;

	UPROPERTY()
	TObjectPtr<ALevelSequenceActor> SequenceActor;

	int32 ShownCue = INDEX_NONE;
	bool bPlaying = false;
	bool bPlayed = false;
};

// Star Wars: The Spectre - plays a Level Sequence as part of the story (GDD 16.8).

#include "World/SpectreCinematic.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Player/SpectrePlayerController.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SpectreCore.h"
#include "Story/SpectreStorySubsystem.h"
#include "UI/SpectreHUD.h"
#include "World/SpectreConditionComponent.h"

ASpectreCinematic::ASpectreCinematic()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	PlayWhen = CreateDefaultSubobject<USpectreConditionComponent>(TEXT("PlayWhen"));
}

void ASpectreCinematic::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	PlayWhen->OnChanged.AddUObject(this, &ThisClass::HandleConditions);
}

void ASpectreCinematic::BeginPlay()
{
	Super::BeginPlay();
	ShowStage(false);
}

void ASpectreCinematic::HandleConditions(bool bPassing)
{
	// The tick waits until there is a player to watch it.
	if (!bPlaying)
	{
		SetActorTickEnabled(bPassing && !bPlayed);
	}
}

float ASpectreCinematic::GetTime() const
{
	return Player ? static_cast<float>(Player->GetCurrentTime().AsSeconds()) : 0.f;
}

void ASpectreCinematic::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ASpectrePlayerController* Viewer = Cast<ASpectrePlayerController>(GetWorld()->GetFirstPlayerController());
	if (bPlaying)
	{
		UpdateLines();
	}
	else if (Viewer && Viewer->HasActorBegunPlay() && Viewer->GetPawn() && Viewer->GetControlMode() == ESpectreControlMode::Exploration)
	{
		Start(*Viewer);
	}
}

void ASpectreCinematic::Start(ASpectrePlayerController& Viewer)
{
	bPlaying = true;
	bPlayed = true;
	ShownCue = INDEX_NONE;
	ShowStage(true);
	Viewer.BeginCinematic(*this);

	if (Sequence)
	{
		FMovieSceneSequencePlaybackSettings Settings;
		Settings.bHidePlayer = true;
		Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;
		ALevelSequenceActor* NewActor = nullptr;
		Player = ULevelSequencePlayer::CreateLevelSequencePlayer(this, Sequence, Settings, NewActor);
		SequenceActor = NewActor;
	}
	if (!Player)
	{
		// The story must go on without its pictures.
		UE_LOG(LogSpectre, Error, TEXT("Cinematic %s has no sequence to play."), *GetName());
		Finish();
		return;
	}
	for (const TPair<FName, TObjectPtr<AActor>>& Binding : Bindings)
	{
		SequenceActor->SetBindingByTag(Binding.Key, { Binding.Value.Get() });
	}
	Player->OnFinished.AddDynamic(this, &ThisClass::HandleSequenceFinished);
	Player->Play();
}

void ASpectreCinematic::ShowStage(bool bShow)
{
	for (AActor* Actor : StageActors)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(!bShow);
		}
	}
}

void ASpectreCinematic::UpdateLines()
{
	const float Time = GetTime();
	const int32 Cue = Cues.IndexOfByPredicate([Time](const FSpectreCinematicCue& Candidate)
	{
		return Time >= Candidate.Time && Time < Candidate.Time + Candidate.Duration;
	});
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	ASpectreHUD* HUD = Viewer ? Cast<ASpectreHUD>(Viewer->GetHUD()) : nullptr;
	if (!HUD)
	{
		return;
	}
	if (Cue != ShownCue)
	{
		ShownCue = Cue;
		const FSpectreDialogueData* Script = GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->FindDefinition(ScriptId);
		const FSpectreDialogueNode* Node = Script && Cues.IsValidIndex(Cue) ? Script->FindNode(Cues[Cue].NodeId) : nullptr;
		const USpectreStorySubsystem* Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>();
		if (Node)
		{
			HUD->ShowSubtitle(Story->GetDisplayName(Node->SpeakerId), Story->FillIn(Node->Line));
		}
		else
		{
			HUD->ShowSubtitle(FText::GetEmpty(), FText::GetEmpty());
		}
	}
	HUD->SetTitleCard(TitleTime >= 0.f ? FMath::Clamp((Time - TitleTime) / 1.5f, 0.f, 1.f) : 0.f);
}

void ASpectreCinematic::Skip()
{
	Finish();
}

void ASpectreCinematic::HandleSequenceFinished()
{
	Finish();
}

void ASpectreCinematic::Finish()
{
	if (!bPlaying)
	{
		return;
	}
	bPlaying = false;
	SetActorTickEnabled(false);
	if (Player)
	{
		Player->OnFinished.RemoveAll(this);
		Player->Stop();
		Player = nullptr;
	}
	if (SequenceActor)
	{
		SequenceActor->Destroy();
		SequenceActor = nullptr;
	}
	ShowStage(false);
	if (ASpectrePlayerController* Viewer = Cast<ASpectrePlayerController>(GetWorld()->GetFirstPlayerController()))
	{
		Viewer->EndCinematic();
	}
	GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->DispatchEvent(FinishedEvent);
}

// Star Wars: The Spectre - saving, loading and autosaves (GDD 15.3).

#include "SaveGame/SpectreSaveSubsystem.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameMapsSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PlatformFeatures.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGameSystem.h"
#include "SpectreCore.h"
#include "Story/SpectreStorySubsystem.h"

namespace
{
	constexpr int32 SaveUser = 0;
}

void USpectreSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<USpectreStorySubsystem>();
	Collection.InitializeDependency<USpectreQuestSubsystem>();
	Collection.InitializeDependency<USpectreDialogueSubsystem>();
	ResetPlaytime(0.f);
}

void USpectreSaveSubsystem::StartNewGame(const FString& PlayerName, FName OpeningQuest)
{
	USpectreQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>();
	GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->Abort();
	ForgetRequests();

	// Quests first: they react to story changes, and the old log must not run against the new story.
	Quests->ResetForNewGame();
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->ResetForNewGame(PlayerName);
	ResetPlaytime(0.f);
	if (!OpeningQuest.IsNone())
	{
		Quests->StartQuest(OpeningQuest);
	}
}

void USpectreSaveSubsystem::AbandonPlaythrough()
{
	GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->Abort();
	ForgetRequests();
	GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->ResetForNewGame();
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->ResetForNewGame(FString());
	PendingTransform.Reset();
	OpenLevel(FName(UGameMapsSettings::GetGameDefaultMap()));
}

bool USpectreSaveSubsystem::SaveToSlot(const FString& SlotName, bool bAutosave)
{
	const FSpectreStoryState& Story = GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->GetState();
	const USpectreQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>();

	if (bTravelling)
	{
		UE_LOG(LogSpectre, Warning, TEXT("Not saved to %s: the player is between levels."), *SlotName);
		return false;
	}

	USpectreSaveGame* Save = NewObject<USpectreSaveGame>(this);
	Save->Version = USpectreSaveGame::LatestVersion;
	Save->Story = Story;
	Save->Quests = Quests->GetLog();

	FSpectreSaveMetadata& Metadata = Save->Metadata;
	Metadata.SlotName = SlotName;
	Metadata.bAutosave = bAutosave;
	Metadata.SavedAt = FDateTime::UtcNow();
	Metadata.PlayerName = Story.PlayerName;
	Metadata.ChapterId = Story.CurrentChapter;
	Metadata.PlanetId = Story.CurrentPlanet;
	Metadata.CommittedPath = Story.CommittedPath;
	Metadata.PlaytimeSeconds = GetPlaytimeSeconds();
	if (const FSpectreQuestData* Mission = Quests->FindDefinition(Story.CurrentMission))
	{
		Metadata.MissionName = Mission->DisplayName;
	}

	if (const UWorld* World = GetWorld())
	{
		Save->MapName = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
		const APlayerController* Controller = World->GetFirstPlayerController();
		if (const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr)
		{
			Save->bHasPlayerTransform = true;
			Save->PlayerTransform = Pawn->GetActorTransform();
			Save->ControlRotation = Controller->GetControlRotation();
		}
	}

	if (!UGameplayStatics::SaveGameToSlot(Save, SlotPrefix + SlotName, SaveUser))
	{
		UE_LOG(LogSpectre, Error, TEXT("Could not write save slot %s."), *SlotName);
		return false;
	}
	OnGameSaved.Broadcast(Metadata);
	return true;
}

void USpectreSaveSubsystem::RequestAutosave()
{
	bAutosaveRequested = true;
	HandleStoryAtRest();
}

void USpectreSaveSubsystem::RequestTravel(FName LevelPackage)
{
	Destination = LevelPackage;
	bTravelRequested = true;
	HandleStoryAtRest();
}

void USpectreSaveSubsystem::HandleStoryAtRest()
{
	if (bLoading || bTravelling
		|| GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>()->IsProcessing()
		|| GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->IsActive())
	{
		return;
	}
	if (bTravelRequested)
	{
		bTravelRequested = false;
		const UWorld* World = GetWorld();
		if (!World || UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) != Destination.ToString())
		{
			PendingTransform.Reset();
			OpenLevel(Destination);
		}
	}
	if (bAutosaveRequested && !bTravelling)
	{
		bAutosaveRequested = false;
		Autosave();
	}
}

void USpectreSaveSubsystem::HandleArrival()
{
	bTravelling = false;
	HandleStoryAtRest();
}

void USpectreSaveSubsystem::OpenLevel(FName LevelPackage)
{
	// Without a level being played, as in automated tests, there is nothing to leave and nobody to arrive.
	UWorld* World = GetWorld();
	if (World && World->HasBegunPlay())
	{
		bTravelling = true;
		UGameplayStatics::OpenLevel(World, LevelPackage);
	}
}

void USpectreSaveSubsystem::ForgetRequests()
{
	Destination = NAME_None;
	bTravelRequested = false;
	bTravelling = false;
	bAutosaveRequested = false;
}

bool USpectreSaveSubsystem::Autosave()
{
	if (GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->GetState().PlayerName.IsEmpty())
	{
		return false;
	}

	FString Oldest;
	FDateTime OldestTime = FDateTime::MaxValue();
	for (int32 Index = 1; Index <= AutosaveSlots; ++Index)
	{
		const FString Slot = FString::Printf(TEXT("Autosave%d"), Index);
		const USpectreSaveGame* Existing = ReadSlot(Slot);
		const FDateTime Time = Existing ? Existing->Metadata.SavedAt : FDateTime::MinValue();
		if (Time < OldestTime)
		{
			Oldest = Slot;
			OldestTime = Time;
		}
	}
	return SaveToSlot(Oldest, true);
}

bool USpectreSaveSubsystem::LoadFromSlot(const FString& SlotName, bool bTravel)
{
	const USpectreSaveGame* Save = ReadSlot(SlotName);
	if (!Save)
	{
		UE_LOG(LogSpectre, Error, TEXT("Save slot %s is missing, damaged, or from a newer version of the game."), *SlotName);
		return false;
	}

	USpectreQuestSubsystem* Quests = GetGameInstance()->GetSubsystem<USpectreQuestSubsystem>();
	GetGameInstance()->GetSubsystem<USpectreDialogueSubsystem>()->Abort();
	ForgetRequests();

	// The player is still standing in the old map, so nothing may be saved until the restore is complete.
	TGuardValue<bool> Loading(bLoading, true);

	// Same order as StartNewGame, for the same reason.
	Quests->ResetForNewGame();
	GetGameInstance()->GetSubsystem<USpectreStorySubsystem>()->RestoreState(Save->Story);
	Quests->RestoreLog(Save->Quests);
	bAutosaveRequested = false;
	// Chapters may have been added since the save was made.
	Quests->ContinueMainStory();
	ResetPlaytime(Save->Metadata.PlaytimeSeconds);

	PendingTransform.Reset();
	if (Save->bHasPlayerTransform && !bTravelRequested)
	{
		PendingTransform.Emplace(Save->PlayerTransform, Save->ControlRotation);
	}
	if (bTravel)
	{
		const FName Level = bTravelRequested ? Destination : FName(Save->MapName);
		bTravelRequested = false;
		if (!Level.IsNone())
		{
			OpenLevel(Level);
		}
	}
	return true;
}

bool USpectreSaveSubsystem::DeleteSlot(const FString& SlotName)
{
	return UGameplayStatics::DeleteGameInSlot(SlotPrefix + SlotName, SaveUser);
}

TArray<FSpectreSaveMetadata> USpectreSaveSubsystem::ListSaves() const
{
	TArray<FSpectreSaveMetadata> Saves;
	TArray<FString> Names;
	if (ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem())
	{
		System->GetSaveGameNames(Names, SaveUser);
	}
	for (const FString& Name : Names)
	{
		if (Name.StartsWith(SlotPrefix, ESearchCase::CaseSensitive))
		{
			if (const USpectreSaveGame* Save = ReadSlot(Name.RightChop(SlotPrefix.Len())))
			{
				Saves.Add(Save->Metadata);
			}
		}
	}
	Saves.Sort([](const FSpectreSaveMetadata& A, const FSpectreSaveMetadata& B) { return A.SavedAt > B.SavedAt; });
	return Saves;
}

bool USpectreSaveSubsystem::ConsumePendingTransform(FTransform& OutTransform, FRotator& OutControlRotation)
{
	if (!PendingTransform.IsSet())
	{
		return false;
	}
	OutTransform = PendingTransform->Key;
	OutControlRotation = PendingTransform->Value;
	PendingTransform.Reset();
	return true;
}

float USpectreSaveSubsystem::GetPlaytimeSeconds() const
{
	return PlaytimeAtStart + static_cast<float>(FPlatformTime::Seconds() - StartedAt);
}

USpectreSaveGame* USpectreSaveSubsystem::ReadSlot(const FString& SlotName) const
{
	const FString FileName = SlotPrefix + SlotName;
	if (!UGameplayStatics::DoesSaveGameExist(FileName, SaveUser))
	{
		return nullptr;
	}
	USpectreSaveGame* Save = Cast<USpectreSaveGame>(UGameplayStatics::LoadGameFromSlot(FileName, SaveUser));
	return Save && Migrate(*Save) ? Save : nullptr;
}

bool USpectreSaveSubsystem::Migrate(USpectreSaveGame& Save)
{
	if (Save.Version < 1 || Save.Version > USpectreSaveGame::LatestVersion)
	{
		return false;
	}
	// Convert one version at a time here, for example: if (Save.Version == 1) { ...; Save.Version = 2; }
	return true;
}

void USpectreSaveSubsystem::ResetPlaytime(float Seconds)
{
	PlaytimeAtStart = Seconds;
	StartedAt = FPlatformTime::Seconds();
}

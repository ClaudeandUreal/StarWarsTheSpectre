// Star Wars: The Spectre - shared helpers for automated tests.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreStorySubsystem.h"

#define SPECTRE_TEST(ClassName, PrettyName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, "Spectre." PrettyName, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** A running game without a level: its own game instance and subsystems, and save files that are deleted afterwards. */
class FSpectreTestGame
{
public:
	/** Different in every process, so test runs can happen side by side. */
	static FString GetSlotPrefix() { return FString::Printf(TEXT("SpectreAutomationTest_%u_"), FPlatformProcess::GetCurrentProcessId()); }

	FSpectreTestGame()
		: Instance(NewObject<UGameInstance>(GEngine))
	{
		Instance->InitializeStandalone();
		Story = Instance->GetSubsystem<USpectreStorySubsystem>();
		Quests = Instance->GetSubsystem<USpectreQuestSubsystem>();
		Dialogue = Instance->GetSubsystem<USpectreDialogueSubsystem>();
		Saves = Instance->GetSubsystem<USpectreSaveSubsystem>();
		Saves->SlotPrefix = GetSlotPrefix();
		DeleteSaves();
	}

	~FSpectreTestGame()
	{
		DeleteSaves();
		UWorld* World = Instance->GetWorld();
		Instance->Shutdown();
		if (World)
		{
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}
	}

	FSpectreTestGame(const FSpectreTestGame&) = delete;
	FSpectreTestGame& operator=(const FSpectreTestGame&) = delete;

	const FSpectreStoryState& State() const { return Story->GetState(); }
	FName Stage(FName QuestId) const
	{
		const FSpectreQuestProgress* Progress = Quests->GetLog().Find(QuestId);
		return Progress ? Progress->CurrentStageId : NAME_None;
	}
	FName Node() const { return Dialogue->GetCurrentNode() ? Dialogue->GetCurrentNode()->NodeId : NAME_None; }

	USpectreStorySubsystem* Story = nullptr;
	USpectreQuestSubsystem* Quests = nullptr;
	USpectreDialogueSubsystem* Dialogue = nullptr;
	USpectreSaveSubsystem* Saves = nullptr;

private:
	void DeleteSaves()
	{
		for (const FSpectreSaveMetadata& Save : Saves->ListSaves())
		{
			Saves->DeleteSlot(Save.SlotName);
		}
	}

	TStrongObjectPtr<UGameInstance> Instance;
};

#endif

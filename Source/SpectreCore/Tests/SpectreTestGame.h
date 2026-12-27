// Star Wars: The Spectre - shared helpers for automated tests.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Armoury/SpectreArmourySubsystem.h"
#include "Dialogue/SpectreDialogueSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Quests/SpectreQuestSubsystem.h"
#include "SaveGame/SpectreSaveSubsystem.h"
#include "Story/SpectreStorySubsystem.h"

#define SPECTRE_TEST(ClassName, PrettyName) \
	IMPLEMENT_SIMPLE_AUTOMATION_TEST(ClassName, "Spectre." PrettyName, EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

/** Quests that more than one test file refers to. In one place, because Unreal compiles several source files as one. */
namespace SpectreTestQuests
{
	inline const FName GhostShip(TEXT("M0_1_GhostShip"));
	inline const FName SupplyRun(TEXT("M2_1_SupplyRun"));
	inline const FName NoSignal(TEXT("M2_2_NoSignal"));
	inline const FName Rescued(TEXT("M3_1_RescuedByScavengers"));
	inline const FName Questioned(TEXT("M3_2_Interrogation"));
	inline const FName PrisonBreak(TEXT("M3_3_PrisonBreak"));
	inline const FName Council(TEXT("M4_1_CouncilsQuestions"));
}

/** A running game without a level: its own game instance and subsystems, and save files that are deleted afterwards. */
class FSpectreTestGame
{
public:
	/** Different in every process, so test runs can happen side by side. */
	static FString GetSlotPrefix() { return FString::Printf(TEXT("SpectreAutomationTest_%u_"), FPlatformProcess::GetCurrentProcessId()); }

	FSpectreTestGame()
		: Instance(NewObject<UGameInstance>(GEngine))
		, bOwned(true)
	{
		Instance->InitializeStandalone();
		FindSubsystems();
		Saves->SlotPrefix = GetSlotPrefix();
		DeleteSaves();
	}

	/** The game that is being played in a level right now, to get further on in the story. It is left as it is afterwards. */
	explicit FSpectreTestGame(UGameInstance& Running)
		: Instance(&Running)
	{
		FindSubsystems();
	}

	~FSpectreTestGame()
	{
		if (!bOwned) { return; }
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
	USpectreArmourySubsystem* Armoury = nullptr;

private:
	void FindSubsystems()
	{
		Story = Instance->GetSubsystem<USpectreStorySubsystem>();
		Quests = Instance->GetSubsystem<USpectreQuestSubsystem>();
		Dialogue = Instance->GetSubsystem<USpectreDialogueSubsystem>();
		Saves = Instance->GetSubsystem<USpectreSaveSubsystem>();
		Armoury = Instance->GetSubsystem<USpectreArmourySubsystem>();
	}

	void DeleteSaves()
	{
		for (const FSpectreSaveMetadata& Save : Saves->ListSaves())
		{
			Saves->DeleteSlot(Save.SlotName);
		}
	}

	TStrongObjectPtr<UGameInstance> Instance;
	bool bOwned = false;
};

/** Plays a conversation to its end: the first of the preferred choices that is on offer, or else the first choice. */
inline bool Talk(FSpectreTestGame& Game, FName DialogueId, const TArray<FName>& Preferred = {})
{
	if (!Game.Dialogue->StartDialogue(DialogueId))
	{
		return false;
	}
	for (int32 Steps = 0; Game.Dialogue->IsActive() && Steps < 100; ++Steps)
	{
		const TArray<const FSpectreDialogueChoice*> Choices = Game.Dialogue->GetAvailableChoices();
		if (Choices.IsEmpty())
		{
			Game.Dialogue->Advance();
			continue;
		}
		const FSpectreDialogueChoice* const* Pick = Choices.FindByPredicate([&Preferred](const FSpectreDialogueChoice* Choice) { return Preferred.Contains(Choice->ChoiceId); });
		Game.Dialogue->Choose(Pick ? (*Pick)->ChoiceId : Choices[0]->ChoiceId, true);
	}
	return !Game.Dialogue->IsActive();
}

inline void SaveAndReload(FSpectreTestGame& Game)
{
	Game.Saves->SaveToSlot(TEXT("Midway"));
	Game.Saves->StartNewGame(TEXT("Somebody else"), NAME_None);
	Game.Saves->LoadFromSlot(TEXT("Midway"), false);
}

#endif

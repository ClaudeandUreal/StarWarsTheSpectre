// Star Wars: The Spectre - plays Chapter 1 in its level, by pressing keys.

#include "Tests/SpectreAutopilot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Story/SpectreGameplayTags.h"

SPECTRE_TEST(FSpectrePlayChapterOneTest, "Play.ChapterOneInTheTemple")
bool FSpectrePlayChapterOneTest::RunTest(const FString&)
{
	const FName Promise(TEXT("M1_1_NameAndPromise"));
	const FName Doubt(TEXT("M1_2_DisillusionedJedi"));
	const FName Briefing(TEXT("M1_3_WarBriefing"));

	if (!TestTrue("The Temple opens", AutomationOpenMap(TEXT("/Game/Levels/Coruscant/L_JediTemple"))))
	{
		return false;
	}

	TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(*this);
	FSpectreAutopilot* P = &Pilot.Get();
	const TSharedRef<FString> PlayersPrefix = MakeShared<FString>();

	P->Wait(0.5f);
	P->Shot(TEXT("Title"));
	P->Do(TEXT("start a new game"), [P, Promise, PlayersPrefix]
	{
		*PlayersPrefix = P->Saves().SlotPrefix;
		P->Saves().SlotPrefix = FSpectreTestGame::GetSlotPrefix();
		P->Controller().StartNewGame(TEXT("Autopilot"));
	});
	P->Check(TEXT("The first mission begins"), [P, Promise] { return P->AtStage(Promise, TEXT("MeetTalia")); });
	P->Wait(0.5f);
	P->Shot(TEXT("TrainingHall"));

	// Training hall. The way to the gallery is shut until Talia has explained it.
	P->WalkTo(-190.f, 0.f);
	P->TalkTo(TEXT("Talia"), TEXT("TaliaWelcome"), { TEXT("HearHim") });
	P->Check(TEXT("Talia opens the course"), [P, Promise] { return P->AtStage(Promise, TEXT("Course")); });
	P->WalkTo(-190.f, 260.f);
	P->WalkTo(950.f, 260.f);
	P->WalkTo(1080.f, 0.f);
	P->WalkTo(1400.f, 0.f);
	P->Shot(TEXT("Gallery"));

	// The gallery: jump, crouch, sprint.
	P->WalkTo(2060.f, 0.f);
	P->WalkTo(2640.f, 0.f, 2140.f);
	P->Check(TEXT("The player cleared the channel"), [P] { return P->Player().GetActorLocation().Z > 0.0; });
	P->WalkTo(2900.f, 0.f);
	P->Tap(EKeys::C);
	P->Check(TEXT("C crouches"), [P] { return P->Player().IsCrouched(); });
	P->WalkTo(3340.f, 0.f);
	P->Tap(EKeys::C);
	P->Check(TEXT("C stands up again"), [P] { return !P->Player().IsCrouched(); });
	P->Hold(EKeys::LeftShift);
	P->WalkTo(4700.f, 0.f);
	P->Release(EKeys::LeftShift);
	P->Check(TEXT("The course is finished"), [P, Doubt] { return P->AtStage(Doubt, TEXT("Question")); });
	P->Shot(TEXT("Atrium"));

	// Jorad is there because the player asked to hear him.
	P->WalkTo(5200.f, 300.f);
	P->TalkTo(TEXT("Jorad"), TEXT("JoradAtrium"), { TEXT("AskAlternative") });

	// Save, walk away, load.
	const TSharedRef<FVector> SavedAt = MakeShared<FVector>(FVector::ZeroVector);
	const TSharedRef<TWeakObjectPtr<UWorld>> SavedWorld = MakeShared<TWeakObjectPtr<UWorld>>();
	P->Do(TEXT("save"), [P, SavedAt] { *SavedAt = P->Player().GetActorLocation(); P->Saves().SaveToSlot(TEXT("Play")); });
	P->WalkTo(4950.f, 100.f);
	P->Do(TEXT("load"), [P, SavedWorld] { *SavedWorld = &P->World(); P->Saves().LoadFromSlot(TEXT("Play")); });
	P->Add(TEXT("the map reloads"), [P, SavedWorld](float) { return SavedWorld->Get() != &P->World(); });
	P->Wait(0.5f);
	P->Check(TEXT("Loading puts the player back"), [P, SavedAt] { return FVector::Dist2D(P->Player().GetActorLocation(), *SavedAt) < 60.0; });
	P->Check(TEXT("Loading keeps the quest"), [P, Doubt] { return P->AtStage(Doubt, TEXT("Droid")); });
	P->Check(TEXT("Loading keeps the story"), [P] { return P->Subsystem<USpectreStorySubsystem>().HasFlag(SpectreTags::Jorad_In_Temple); });
	P->Check(TEXT("Loading goes straight back to playing"), [P] { return P->Controller().GetControlMode() == ESpectreControlMode::Exploration; });

	P->WalkTo(5500.f, 280.f);
	P->WalkTo(5600.f, 550.f);
	P->WalkTo(6500.f, 550.f);
	P->TalkTo(TEXT("JuniorPadawan"), TEXT("DamagedDroid"), { TEXT("Help") });
	P->Check(TEXT("The briefing is called"), [P, Briefing] { return P->AtStage(Briefing, TEXT("Assemble")); });

	// Two of the optional visits.
	P->WalkTo(6900.f, 620.f);
	P->WalkTo(6950.f, 860.f);
	P->UseProp(TEXT("SupplyManifest"));
	P->WalkTo(6900.f, 620.f);
	P->WalkTo(6500.f, 580.f);
	P->WalkTo(5600.f, 500.f);
	P->WalkTo(5450.f, -400.f);
	P->WalkTo(5400.f, -1000.f);
	P->WalkTo(5400.f, -1740.f);
	P->TalkTo(TEXT("Mira"), TEXT("HealersWing"));
	P->WalkTo(5400.f, -1000.f);
	P->WalkTo(5450.f, -400.f);
	P->WalkTo(5600.f, 500.f);

	// The briefing room.
	P->WalkTo(6000.f, 650.f);
	P->WalkTo(6000.f, 1050.f);
	P->WalkTo(6000.f, 1550.f);
	P->Shot(TEXT("BriefingRoom"));
	P->WalkTo(5700.f, 1650.f);
	P->WalkTo(5700.f, 2130.f);
	P->WalkTo(5800.f, 2150.f);
	P->TalkTo(TEXT("Talia"), TEXT("BriefingArrival"));
	P->WalkTo(5900.f, 2060.f);
	P->UseProp(TEXT("ResolutePlans"));
	P->TalkTo(TEXT("Talia"), TEXT("BriefingEnd"), { TEXT("Shipment") });
	P->Check(TEXT("Chapter 1 is finished"), [P, Briefing] { return P->Quests().GetStatus(Briefing) == ESpectreQuestStatus::Completed; });

	P->Tap(EKeys::J);
	P->Check(TEXT("J opens the journal"), [P] { return P->Controller().GetControlMode() == ESpectreControlMode::Menu; });
	P->Shot(TEXT("Journal"));
	P->Do(TEXT("tidy up"), [P, PlayersPrefix]
	{
		P->Controller().CloseMenu();
		for (const FSpectreSaveMetadata& Save : P->Saves().ListSaves())
		{
			P->Saves().DeleteSlot(Save.SlotName);
		}
		P->Saves().SlotPrefix = *PlayersPrefix;
	});

	FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
	return true;
}

#endif

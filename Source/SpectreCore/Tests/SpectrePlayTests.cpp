// Star Wars: The Spectre - plays Chapter 1 in its level, by pressing keys.

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Interaction/SpectreInteractionComponent.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectrePlayerController.h"
#include "Story/SpectreGameplayTags.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "World/SpectreWorldActors.h"

/** Runs a list of steps, one after the other, against whatever world is being played. A step that takes too long fails the test. */
class FSpectreAutopilot : public IAutomationLatentCommand
{
public:
	/** Called every frame until it returns true. Elapsed is the time since the step began. */
	using FStep = TFunction<bool(float Elapsed)>;

	explicit FSpectreAutopilot(FAutomationTestBase& InTest)
		: Test(InTest)
	{
	}

	// --- Building blocks ---

	void Do(const FString& Name, TFunction<void()> Action)
	{
		Add(Name, [Action](float) { Action(); return true; });
	}

	void Check(const FString& What, TFunction<bool()> Condition)
	{
		Do(What, [this, What, Condition] { Test.TestTrue(What, Condition()); });
	}

	void Wait(float Seconds)
	{
		Add(TEXT("wait"), [Seconds](float Elapsed) { return Elapsed >= Seconds; });
	}

	void Hold(FKey Key) { Do(TEXT("hold ") + Key.ToString(), [this, Key] { Send(Key, IE_Pressed); }); }
	void Release(FKey Key) { Do(TEXT("release ") + Key.ToString(), [this, Key] { Send(Key, IE_Released); }); }
	void Tap(FKey Key)
	{
		Hold(Key);
		Wait(0.1f);
		Release(Key);
		Wait(0.1f);
	}

	/** Faces a point and holds W until the player is there. Presses jump on the way if JumpBeyondX is passed. */
	void WalkTo(float X, float Y, float JumpBeyondX = MAX_flt)
	{
		TSharedRef<bool> Jumped = MakeShared<bool>(false);
		Add(FString::Printf(TEXT("walk to (%.0f, %.0f)"), X, Y), [this, X, Y, JumpBeyondX, Jumped](float)
		{
			const FVector2D Position(Player().GetActorLocation());
			const FVector2D Offset = FVector2D(X, Y) - Position;
			if (Offset.Size() < 45.0)
			{
				Send(EKeys::W, IE_Released);
				Send(EKeys::SpaceBar, IE_Released);
				return true;
			}
			Controller().SetControlRotation(FRotator(-8.0, FMath::RadiansToDegrees(FMath::Atan2(Offset.Y, Offset.X)), 0.0));
			Send(EKeys::W, IE_Pressed);
			if (!*Jumped && Position.X > JumpBeyondX)
			{
				*Jumped = true;
				Send(EKeys::SpaceBar, IE_Pressed);
			}
			return false;
		});
	}

	/** Looks at someone or something, uses it, and answers with the number keys until the conversation is over. */
	void Talk(FName DialogueId, TFunction<AActor*()> FindTarget, TArray<FName> Preferred = {})
	{
		Add(TEXT("focus for ") + DialogueId.ToString(), [this, FindTarget](float)
		{
			AActor* Target = FindTarget();
			if (!Target)
			{
				return false;
			}
			const FVector Offset = Target->GetActorLocation() - Player().GetActorLocation();
			Controller().SetControlRotation(FRotator(-8.0, Offset.Rotation().Yaw, 0.0));
			return Player().GetInteraction()->GetFocus() == Target;
		});
		Hold(EKeys::E);
		Wait(0.25f);
		Check(DialogueId.ToString() + TEXT(" starts at its first line, although E is still held"), [this, DialogueId]
		{
			const FSpectreDialogueData* Data = Dialogue().FindDefinition(DialogueId);
			return Dialogue().GetCurrentDialogue() == DialogueId && Data && Dialogue().GetCurrentNode()
				&& (Dialogue().GetCurrentNode()->NodeId == Data->StartNodeId || !Data->FindNode(Data->StartNodeId)->Redirects.IsEmpty());
		});
		Release(EKeys::E);
		Wait(0.1f);
		Shot(DialogueId.ToString());

		TSharedRef<FKey> Held = MakeShared<FKey>();
		TSharedRef<float> NextPress = MakeShared<float>(0.f);
		Add(TEXT("conversation ") + DialogueId.ToString(), [this, Preferred, Held, NextPress](float Elapsed)
		{
			if (Held->IsValid())
			{
				Send(*Held, IE_Released);
				*Held = FKey();
				*NextPress = Elapsed + 0.1f;
			}
			else if (!Dialogue().IsActive())
			{
				return true;
			}
			else if (Elapsed >= *NextPress)
			{
				static const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
				const TArray<const FSpectreDialogueChoice*> Choices = Dialogue().GetAvailableChoices();
				int32 Pick = Choices.IndexOfByPredicate([&Preferred](const FSpectreDialogueChoice* Choice) { return Preferred.Contains(Choice->ChoiceId); });
				Pick = FMath::Max(Pick, 0);
				*Held = Choices.IsEmpty() ? EKeys::E : Numbers[Pick];
				Send(*Held, IE_Pressed);
			}
			return false;
		});
		Wait(0.3f);
		Check(DialogueId.ToString() + TEXT(" returns control to the player"), [this]
		{
			return !Dialogue().IsActive() && Controller().GetControlMode() == ESpectreControlMode::Exploration;
		});
	}

	void TalkTo(FName CharacterId, FName DialogueId, TArray<FName> Preferred = {})
	{
		Talk(DialogueId, [this, CharacterId]() -> AActor*
		{
			for (TActorIterator<ASpectreNPC> It(&World()); It; ++It)
			{
				if (It->CharacterId == CharacterId && It->CanInteract()) { return *It; }
			}
			return nullptr;
		}, Preferred);
	}

	void UseProp(FName DialogueId)
	{
		Talk(DialogueId, [this, DialogueId]() -> AActor*
		{
			for (TActorIterator<ASpectreInteractableProp> It(&World()); It; ++It)
			{
				if (It->DialogueId == DialogueId) { return *It; }
			}
			return nullptr;
		});
	}

	/** Pictures for a person to look at. Only taken with -SpectreScreenshots, because they need a renderer. */
	void Shot(const FString& Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("SpectreScreenshots")))
		{
			Wait(0.7f);
			Do(TEXT("screenshot ") + Name, [Name] { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("SpectreScreenshots") / Name + TEXT(".png"), true, false); });
			Wait(0.3f);
		}
	}

	// --- What is being played ---

	UWorld& World() const { return *AutomationCommon::GetAnyGameWorld(); }
	ASpectrePlayerController& Controller() const { return *CastChecked<ASpectrePlayerController>(World().GetFirstPlayerController()); }
	ASpectreCharacter& Player() const { return *CastChecked<ASpectreCharacter>(Controller().GetPawn()); }
	template <typename SubsystemClass> SubsystemClass& Subsystem() const { return *World().GetGameInstance()->GetSubsystem<SubsystemClass>(); }
	USpectreDialogueSubsystem& Dialogue() const { return Subsystem<USpectreDialogueSubsystem>(); }
	USpectreQuestSubsystem& Quests() const { return Subsystem<USpectreQuestSubsystem>(); }
	USpectreSaveSubsystem& Saves() const { return Subsystem<USpectreSaveSubsystem>(); }

	bool AtStage(FName QuestId, FName StageId) const
	{
		const FSpectreQuestProgress* Progress = Quests().GetLog().Find(QuestId);
		return Progress && Progress->Status == ESpectreQuestStatus::Active && Progress->CurrentStageId == StageId;
	}

	virtual bool Update() override
	{
		if (!IsPlayable())
		{
			// Between maps.
			StepTime += FApp::GetDeltaTime();
			return StepTime > StepTimeout ? Fail(TEXT("no level became playable")) : false;
		}
		if (!Steps.IsValidIndex(Current))
		{
			return true;
		}
		if (Steps[Current].Value(StepTime))
		{
			++Current;
			StepTime = 0.f;
			return !Steps.IsValidIndex(Current);
		}
		StepTime += FApp::GetDeltaTime();
		return StepTime > StepTimeout ? Fail(FString::Printf(TEXT("stuck at step %d (%s), standing at %s"), Current, *Steps[Current].Key, *Player().GetActorLocation().ToCompactString())) : false;
	}

	void Add(const FString& Name, FStep Step) { Steps.Emplace(Name, MoveTemp(Step)); }

private:
	static constexpr float StepTimeout = 25.f;

	bool IsPlayable() const
	{
		const UWorld* Playing = AutomationCommon::GetAnyGameWorld();
		const ASpectrePlayerController* Owner = Playing ? Cast<ASpectrePlayerController>(Playing->GetFirstPlayerController()) : nullptr;
		return Owner && Owner->HasActorBegunPlay() && Cast<ASpectreCharacter>(Owner->GetPawn());
	}

	bool Fail(const FString& Reason)
	{
		Test.AddError(TEXT("Autopilot: ") + Reason);
		return true;
	}

	void Send(FKey Key, EInputEvent Event) const
	{
		Controller().InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Pressed ? 1.f : 0.f));
	}

	FAutomationTestBase& Test;
	TArray<TPair<FString, FStep>> Steps;
	int32 Current = 0;
	float StepTime = 0.f;
};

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

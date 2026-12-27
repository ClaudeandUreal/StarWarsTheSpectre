// Star Wars: The Spectre - plays a level by pressing keys, for automated tests.

#pragma once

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

	/** For fights: presses a key now and lets go shortly after, without holding up anything else. */
	void Click(FKey Key, float Seconds = 0.06f)
	{
		if (!IsDown(Key))
		{
			Send(Key, IE_Pressed);
			PressedKeys.Add(Key, Seconds);
		}
	}

	/** For fights: keeps a key down or up. Costs nothing if it already is. */
	void SetHeld(FKey Key, bool bHeld)
	{
		if (bHeld == HeldKeys.Contains(Key))
		{
			return;
		}
		Send(Key, bHeld ? IE_Pressed : IE_Released);
		if (bHeld) { HeldKeys.Add(Key); }
		else { HeldKeys.Remove(Key); }
	}

	void ReleaseAll()
	{
		for (const FKey& Key : HeldKeys) { Send(Key, IE_Released); }
		for (const auto& Entry : PressedKeys) { Send(Entry.Key, IE_Released); }
		HeldKeys.Reset();
		PressedKeys.Reset();
	}

	bool IsDown(FKey Key) const { return HeldKeys.Contains(Key) || PressedKeys.Contains(Key); }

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

	/** The same, but of this very frame. For moments that are over too quickly to plan. */
	static void Snap(const FString& Name)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("SpectreScreenshots")) && !FScreenshotRequest::IsScreenshotRequested())
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("SpectreScreenshots") / Name + TEXT(".png"), true, false);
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
		for (auto It = PressedKeys.CreateIterator(); It; ++It)
		{
			It.Value() -= FApp::GetDeltaTime();
			if (It.Value() <= 0.f)
			{
				Send(It.Key(), IE_Released);
				It.RemoveCurrent();
			}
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

	FAutomationTestBase& GetTest() const { return Test; }

	/** Seconds a step may take. */
	float StepTimeout = 25.f;

private:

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
	TMap<FKey, float> PressedKeys;
	TSet<FKey> HeldKeys;
	int32 Current = 0;
	float StepTime = 0.f;
};

#endif

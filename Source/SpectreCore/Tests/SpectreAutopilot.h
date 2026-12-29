// Star Wars: The Spectre - plays the game in its levels by pressing keys, for automated tests.

#pragma once

#include "Tests/SpectreTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraActor.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputKeyEventArgs.h"
#include "Interaction/SpectreInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "NavigationSystem.h"
#include "Player/SpectreCharacter.h"
#include "Player/SpectreGameMode.h"
#include "Player/SpectrePlayerController.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "World/SpectreCinematic.h"
#include "World/SpectreStageActors.h"
#include "World/SpectreTrainingRemotes.h"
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

	// --- Starting and ending a game ---

	/** Starts a new game at a quest, in save slots of its own. */
	void Begin(FName QuestId)
	{
		Do(TEXT("begin ") + QuestId.ToString(), [this, QuestId]
		{
			PlayersPrefix = Saves().SlotPrefix;
			Saves().SlotPrefix = FSpectreTestGame::GetSlotPrefix();
			World().GetAuthGameMode<ASpectreGameMode>()->OpeningQuest = QuestId;
			Controller().StartNewGame(TEXT("Autopilot"));
		});
	}

	/** For tests that start a game the way a player does. The player's own saves stay out of it. */
	void UseOwnSaves()
	{
		Do(TEXT("use other save slots"), [this]
		{
			PlayersPrefix = Saves().SlotPrefix;
			Saves().SlotPrefix = FSpectreTestGame::GetSlotPrefix();
		});
	}

	void End()
	{
		Do(TEXT("tidy up"), [this] { Controller().CloseMenu(); CleanUp(); });
	}

	/** Waits until the story has brought the player to a level. */
	void AwaitMap(const FString& Name)
	{
		Add(TEXT("travel to ") + Name, [this, Name](float) { return GetMap() == Name; });
		Wait(0.5f);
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
		Add(TEXT("wait"), [Seconds](float Elapsed) { return Elapsed >= Seconds; }, Seconds + 5.f);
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

	void WalkPath(const TArray<FVector2D>& Points)
	{
		for (const FVector2D& Point : Points) { WalkTo(Point.X, Point.Y); }
	}

	/** A place to wait has to stay out of sight for good, not only for as long as this run happens to stand there. */
	void CheckSafeToWait()
	{
		Do(TEXT("safe to wait"), [this]
		{
			const FVector Here = Player().GetActorLocation();
			Test.TestTrue(FString::Printf(TEXT("Nobody ever looks at (%.0f, %.0f)"), Here.X, Here.Y), IsNeverSeenAt(Here));
		});
	}

	/** Whoever is caught must not be put back in somebody's sight. */
	void CheckReturnPoints()
	{
		Do(TEXT("return points"), [this]
		{
			int32 Checked = 0;
			for (TActorIterator<ASpectreWatcher> It(&World()); It; ++It)
			{
				if (!It->IsActive()) { continue; }
				const FVector Where = It->ReturnTo;
				Test.TestTrue(FString::Printf(TEXT("%s puts the player back out of sight at (%.0f, %.0f)"), *It->GetName(), Where.X, Where.Y), IsNeverSeenAt(Where));
				++Checked;
			}
			Test.TestTrue(TEXT("Somebody is on duty"), Checked > 0);
		});
	}

	/** Waits for a moment in which nobody will see the player walk this path, then walks it. */
	void Sneak(const TArray<FVector2D>& Points)
	{
		CheckSafeToWait();
		Add(TEXT("wait for a gap in the patrols"), [this, Points](float) { return IsUnseenAlong(Points); }, 90.f);
		WalkPath(Points);
	}

	/** Creeps up on the nearest guard from behind. */
	void TakeDownGuard()
	{
		const TSharedRef<TWeakObjectPtr<ASpectreWatcher>> Guard = MakeShared<TWeakObjectPtr<ASpectreWatcher>>();
		Add(TEXT("wait for a guard's back"), [this, Guard](float)
		{
			for (TActorIterator<ASpectreWatcher> It(&World()); It; ++It)
			{
				if (!It->bCamera && It->IsActive() && (!Guard->IsValid() || DistanceTo(**It) < DistanceTo(**Guard))) { *Guard = *It; }
			}
			return Guard->IsValid() && IsUnseenAlong({ FVector2D((*Guard)->GetActorLocation()) + FVector2D((*Guard)->GetActorForwardVector()) * 120.0 }, true);
		}, 60.f);
		Add(TEXT("reach the guard"), [this, Guard](float)
		{
			Face((*Guard)->GetActorLocation());
			const bool bThere = Player().GetInteraction()->GetFocus() == Guard->Get();
			Send(EKeys::W, bThere ? IE_Released : IE_Pressed);
			return bThere;
		});
		Tap(EKeys::E);
		Check(TEXT("The guard is down"), [Guard] { return Guard->IsValid() && (*Guard)->IsDown(); });
	}

	/** Uses the thing in the level that sends this quest event. */
	void UseSwitch(FName EventId)
	{
		const TSharedRef<TWeakObjectPtr<ASpectreInteractableProp>> Prop = MakeShared<TWeakObjectPtr<ASpectreInteractableProp>>();
		Add(TEXT("focus for ") + EventId.ToString(), [this, EventId, Prop](float)
		{
			for (TActorIterator<ASpectreInteractableProp> It(&World()); It; ++It)
			{
				const bool bMatches = It->CanInteract() && It->Actions.ContainsByPredicate([EventId](const FSpectreAction& Action) { return Action.Id == EventId; });
				if (bMatches && (!Prop->IsValid() || DistanceTo(**It) < DistanceTo(**Prop))) { *Prop = *It; }
			}
			if (Prop->IsValid()) { Face((*Prop)->GetComponentsBoundingBox(true).GetCenter()); }
			return Prop->IsValid() && Player().GetInteraction()->GetFocus() == Prop->Get();
		});
		Tap(EKeys::E);
	}

	/** Types into whatever has the keyboard focus. */
	void TypeOnPanel(const FString& Text)
	{
		Do(TEXT("type ") + Text, [Text]
		{
			for (const TCHAR Letter : Text) { FSlateApplication::Get().ProcessKeyCharEvent(FCharacterEvent(Letter, FModifierKeysState(), 0, false)); }
		});
		Wait(0.2f);
	}

	/** Clicks a button on the screen by the beginning of its label, the first one or a later one. */
	void ClickButton(const FString& Label, int32 Skip = 0)
	{
		Add(TEXT("click ") + Label, [this, Label, Skip](float)
		{
			const TSharedPtr<SWindow> Window = World().GetGameViewport() ? World().GetGameViewport()->GetWindow() : nullptr;
			int32 Left = Skip;
			const TSharedPtr<SButton> Button = Window ? FindButton(Window.ToSharedRef(), Label, Left) : nullptr;
			if (Button) { Button->SimulateClick(); }
			return Button.IsValid();
		});
		Wait(0.2f);
	}

	void CheckPanel(FName PanelId)
	{
		Check(PanelId.ToString() + TEXT(" is open, and the game waits"), [this, PanelId]
		{
			return Controller().GetOpenPanel() == PanelId && Controller().GetControlMode() == ESpectreControlMode::Menu && World().IsPaused();
		});
		Shot(TEXT("Panel_") + PanelId.ToString());
	}

	/** A key for whatever has the keyboard focus on the screen. */
	void PressOnPanel(FKey Key)
	{
		Do(TEXT("press ") + Key.ToString(), [Key]
		{
			const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
			FSlateApplication::Get().ProcessKeyDownEvent(Event);
			FSlateApplication::Get().ProcessKeyUpEvent(Event);
		});
		Wait(0.2f);
	}

	/** With the button, or with a key that reaches the panel only if it has the keyboard focus. */
	void LeavePanel(FKey Key = FKey())
	{
		if (Key.IsValid())
		{
			PressOnPanel(Key);
		}
		else
		{
			ClickButton(TEXT("Leave"));
		}
		Check(TEXT("The panel closes and the player can move"), [this] { return Controller().GetOpenPanel().IsNone() && Controller().GetControlMode() == ESpectreControlMode::Exploration && !World().IsPaused(); });
	}

	/** Runs in a circle until the training droids fall silent. */
	void OutlastDroids(const FVector2D& Centre, float Radius)
	{
		const TSharedRef<bool> Began = MakeShared<bool>(false);
		Add(TEXT("outlast the droids"), [this, Centre, Radius, Began](float)
		{
			const ASpectreTrainingRemotes* Droids = nullptr;
			for (TActorIterator<ASpectreTrainingRemotes> It(&World()); It; ++It) { Droids = *It; }
			const bool bRunning = Droids && Droids->IsRunning();
			*Began |= bRunning;
			if (*Began && !bRunning)
			{
				Send(EKeys::W, IE_Released);
				Test.AddInfo(FString::Printf(TEXT("Autopilot: the droids started again %d times"), Droids->GetRestarts()));
				return true;
			}
			const FVector2D Out = FVector2D(Player().GetActorLocation()) - Centre;
			const double Ahead = FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X)) + 35.0;
			const FVector2D Next = Centre + FVector2D(FMath::Cos(FMath::DegreesToRadians(Ahead)), FMath::Sin(FMath::DegreesToRadians(Ahead))) * Radius;
			Face(FVector(Next, Player().GetActorLocation().Z));
			Send(EKeys::W, IE_Pressed);
			return false;
		}, 100.f);
	}

	ASpectreTrainingRemotes* FindDroids() const
	{
		TActorIterator<ASpectreTrainingRemotes> It(&World());
		return It ? *It : nullptr;
	}

	/** Goes straight to another level, for journeys that begin there. The folder can be left out on Coruscant. */
	void Jump(const FString& Name)
	{
		const FString Path = Name.Contains(TEXT("/")) ? Name : TEXT("Coruscant/") + Name;
		Do(TEXT("jump to ") + Name, [this, Path] { UGameplayStatics::OpenLevel(&World(), FName(TEXT("/Game/Levels/") + Path)); });
		AwaitMap(FPaths::GetBaseFilename(Path));
	}

	/** Takes part in a conversation that begins by itself. */
	void Hear(FName DialogueId, TArray<FName> Preferred = {})
	{
		Add(TEXT("wait for ") + DialogueId.ToString(), [this, DialogueId](float) { return Dialogue().GetCurrentDialogue() == DialogueId; });
		Shot(DialogueId.ToString());
		Answer(DialogueId, MoveTemp(Preferred));
	}

	/** Watches a cinematic to its end without touching anything, with pictures at the given times. */
	void Watch(const FString& Name, const TArray<float>& Times, float Length)
	{
		AwaitCinematic(Name);
		for (const float Time : Times)
		{
			Add(FString::Printf(TEXT("%s at %.1f s"), *Name, Time), [this, Time](float) { const ASpectreCinematic* Playing = FindCinematic(); return Playing && Playing->GetTime() >= Time; }, 60.f);
			if (WantsPictures())
			{
				Do(TEXT("picture"), [Name, Time] { RequestPicture(FString::Printf(TEXT("%s_%04.1f"), *Name, Time)); });
			}
		}
		const TSharedRef<float> Reached = MakeShared<float>(0.f);
		Add(Name + TEXT(" ends"), [this, Reached](float)
		{
			const ASpectreCinematic* Playing = FindCinematic();
			*Reached = Playing ? Playing->GetTime() : *Reached;
			return !Playing;
		}, 60.f);
		Check(Name + TEXT(" plays to its end"), [Reached, Length] { return FMath::IsNearlyEqual(*Reached, Length, 0.25f); });
	}

	void AwaitCinematic(const FString& Name)
	{
		Add(Name + TEXT(" starts"), [this](float) { return FindCinematic() != nullptr; });
		Wait(0.2f);
		Check(Name + TEXT(" is shown through its own cameras"), [this] { return Controller().GetControlMode() == ESpectreControlMode::Cinematic && Cast<ACameraActor>(Controller().GetViewTarget()); });
	}

	void Skip(const FString& Name)
	{
		AwaitCinematic(Name);
		Tap(EKeys::E);
		Check(Name + TEXT(" is not skipped by one press"), [this] { return FindCinematic() != nullptr; });
		Tap(EKeys::E);
		Check(Name + TEXT(" is skipped by the second"), [this] { return FindCinematic() == nullptr; });
	}

	void CheckStage(FName QuestId, FName StageId)
	{
		Check(FString::Printf(TEXT("%s is at %s"), *QuestId.ToString(), *StageId.ToString()), [this, QuestId, StageId] { return AtStage(QuestId, StageId); });
	}

	void CheckNeverNoticed()
	{
		Check(TEXT("Nobody noticed the player"), [this] { return CountNoticed() == 0; });
	}

	/** Looks at someone or something, uses it, and answers with the number keys until the conversation is over. */
	void Talk(FName DialogueId, TFunction<AActor*()> FindTarget, TArray<FName> Preferred = {})
	{
		Add(TEXT("focus for ") + DialogueId.ToString(), [this, FindTarget](float Elapsed)
		{
			AActor* Target = FindTarget();
			if (!Target)
			{
				return false;
			}
			const FVector Offset = Target->GetActorLocation() - Player().GetActorLocation();
			Controller().SetControlRotation(FRotator(-8.0, Offset.Rotation().Yaw, 0.0));
			const AActor* Focus = Player().GetInteraction()->GetFocus();
			// Says what is in the way, if this step gets stuck.
			if (Focus != Target && Elapsed > 1.f && Elapsed - FApp::GetDeltaTime() <= 1.f)
			{
				FHitResult Hit;
				World().LineTraceSingleByChannel(Hit, Player().GetPawnViewLocation(), Target->GetComponentsBoundingBox().GetCenter(), ECC_Visibility, FCollisionQueryParams(NAME_None, false, &Player()));
				UE_LOG(LogTemp, Display, TEXT("[SPECTRE] %s is at %s, focus is on %s, and the way there hits %s of %s"), *Target->GetName(), *Target->GetActorLocation().ToCompactString(), *GetNameSafe(Focus), *GetNameSafe(Hit.GetComponent()), *GetNameSafe(Hit.GetActor()));
			}
			return Focus == Target;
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
		Answer(DialogueId, MoveTemp(Preferred));
	}

	/** Holds a conversation without walking up to anybody. For reaching the point in the story at which a journey begins. */
	void Converse(FName DialogueId, TArray<FName> Preferred = {})
	{
		Do(TEXT("start ") + DialogueId.ToString(), [this, DialogueId] { Dialogue().StartDialogue(DialogueId); });
		Answer(DialogueId, MoveTemp(Preferred));
	}

	/** Answers with the number keys until the conversation is over. */
	void Answer(FName DialogueId, TArray<FName> Preferred)
	{
		TSharedRef<FKey> Held = MakeShared<FKey>();
		TSharedRef<float> NextPress = MakeShared<float>(0.f);
		Add(TEXT("conversation ") + DialogueId.ToString(), [this, DialogueId, Preferred, Held, NextPress](float Elapsed)
		{
			if (Held->IsValid())
			{
				Send(*Held, IE_Released);
				*Held = FKey();
				*NextPress = Elapsed + 0.1f;
			}
			else if (Dialogue().GetCurrentDialogue() != DialogueId)
			{
				// Over, or already another one: some begin by themselves.
				return true;
			}
			else if (Elapsed >= *NextPress)
			{
				static const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
				const TArray<const FSpectreDialogueChoice*> Choices = Dialogue().GetAvailableChoices();
				int32 Pick = Choices.IndexOfByPredicate([&Preferred](const FSpectreDialogueChoice* Choice) { return Preferred.Contains(Choice->ChoiceId); });
				// An irreversible choice asks once more, and the first answer is yes.
				Pick = Controller().GetConfirmationText().IsEmpty() ? FMath::Max(Pick, 0) : 0;
				*Held = Choices.IsEmpty() ? EKeys::E : Numbers[Pick];
				Send(*Held, IE_Pressed);
			}
			return false;
		});
		Wait(0.3f);
		Check(DialogueId.ToString() + TEXT(" returns control to the player"), [this, DialogueId]
		{
			if (Dialogue().IsActive()) { return Dialogue().GetCurrentDialogue() != DialogueId; }
			return (FindCinematic() || Controller().GetControlMode() == ESpectreControlMode::Exploration || !Controller().GetOpenPanel().IsNone());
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

	void UseProp(FName DialogueId, TArray<FName> Preferred = {})
	{
		Talk(DialogueId, [this, DialogueId]() -> AActor*
		{
			AActor* Nearest = nullptr;
			for (TActorIterator<ASpectreInteractableProp> It(&World()); It; ++It)
			{
				if (It->DialogueId == DialogueId && (!Nearest || DistanceTo(**It) < DistanceTo(*Nearest))) { Nearest = *It; }
			}
			return Nearest;
		}, Preferred);
	}

	// --- Fights: keys that go down and up while other things happen ---

	/**
	 * Presses a key now and lets go shortly after, without holding up anything else. The key stays up for a moment before it can
	 * go down again: let go and pressed within one frame, it would count as held.
	 */
	void Click(FKey Key, float Seconds = 0.06f)
	{
		if (!IsDown(Key) && !RestingKeys.Contains(Key))
		{
			Send(Key, IE_Pressed);
			PressedKeys.Add(Key, Seconds);
		}
	}

	/** Keeps a key down or up. Costs nothing if it already is. */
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

	// --- Pictures ---

	/** Pictures for a person to look at. Only taken with -SpectreScreenshots, because they need a renderer. */
	void Shot(const FString& Name)
	{
		if (WantsPictures())
		{
			Wait(0.7f);
			Do(TEXT("screenshot ") + Name, [Name] { RequestPicture(Name); });
			Wait(0.3f);
		}
	}

	/** The same, but of this very frame. For moments that are over too quickly to plan. */
	static void Snap(const FString& Name)
	{
		if (WantsPictures() && !FScreenshotRequest::IsScreenshotRequested()) { RequestPicture(Name); }
	}

	static bool WantsPictures() { return FParse::Param(FCommandLine::Get(), TEXT("SpectreScreenshots")); }
	static void RequestPicture(const FString& Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("SpectreScreenshots") / Name + TEXT(".png"), true, false);
	}

	// --- What is being played ---

	UWorld& World() const { return *AutomationCommon::GetAnyGameWorld(); }
	ASpectrePlayerController& Controller() const { return *CastChecked<ASpectrePlayerController>(World().GetFirstPlayerController()); }
	ASpectreCharacter& Player() const { return *CastChecked<ASpectreCharacter>(Controller().GetPawn()); }
	template <typename SubsystemClass> SubsystemClass& Subsystem() const { return *World().GetGameInstance()->GetSubsystem<SubsystemClass>(); }
	USpectreDialogueSubsystem& Dialogue() const { return Subsystem<USpectreDialogueSubsystem>(); }
	USpectreQuestSubsystem& Quests() const { return Subsystem<USpectreQuestSubsystem>(); }
	USpectreSaveSubsystem& Saves() const { return Subsystem<USpectreSaveSubsystem>(); }

	FString GetMap() const { return UWorld::RemovePIEPrefix(World().GetMapName()); }

	ASpectreCinematic* FindCinematic() const
	{
		for (TActorIterator<ASpectreCinematic> It(&World()); It; ++It)
		{
			if (It->IsPlaying()) { return *It; }
		}
		return nullptr;
	}

	int32 CountNoticed() const
	{
		int32 Total = 0;
		for (TActorIterator<ASpectreWatcher> It(&World()); It; ++It) { Total += It->GetTimesNoticed(); }
		return Total;
	}

	/** Whether somebody standing upright here would stay unnoticed through every patrol and sweep. */
	bool IsNeverSeenAt(const FVector& Where) const
	{
		constexpr float Step = 0.1f;
		const float EyeHeight = Player().BaseEyeHeight;
		for (TActorIterator<ASpectreWatcher> It(&World()); It; ++It)
		{
			float Seen = 0.f;
			for (float Ahead = 0.f; It->IsActive() && Ahead < 60.f; Ahead += Step)
			{
				Seen = It->WouldSee(Where, EyeHeight, false, Ahead) ? Seen + Step : 0.f;
				if (Seen > 0.25f)
				{
					Test.AddInfo(FString::Printf(TEXT("Autopilot: %s at %s would see (%.0f, %.0f) in %.1f s"), *It->GetName(), *It->GetPoseAt(It->GetClock() + Ahead).GetLocation().ToCompactString(), Where.X, Where.Y, Ahead));
					return false;
				}
			}
		}
		return true;
	}

	/** Whether this path can be walked unseen now, with time to spare for starting, turning and bumping into things. */
	bool IsUnseenAlong(const TArray<FVector2D>& Points, bool bIgnoreTouch = false) const
	{
		return IsUnseenAlong(Points, bIgnoreTouch, 1.f) && IsUnseenAlong(Points, bIgnoreTouch, 0.8f);
	}

	/** Walks the path in the mind, a tenth of a second at a time, and asks every guard and camera on duty what it would see. */
	bool IsUnseenAlong(TArray<FVector2D> Points, bool bIgnoreTouch, float Pace) const
	{
		const ASpectreCharacter& Walker = Player();
		const float Speed = Pace * (Walker.IsCrouched() ? Walker.GetCharacterMovement()->MaxWalkSpeedCrouched : Walker.GetCharacterMovement()->MaxWalkSpeed);
		constexpr float Step = 0.1f;
		constexpr float Allowed = 0.25f;
		TMap<const ASpectreWatcher*, float> Seen;
		FVector Where = Walker.GetActorLocation();
		float Ahead = 0.f;
		// Stay a moment at the end, to stop and look around.
		int32 Lingering = 8;
		while (Lingering > 0)
		{
			for (TActorIterator<ASpectreWatcher> It(&World()); It; ++It)
			{
				if (!It->IsActive()) { continue; }
				float& Time = Seen.FindOrAdd(*It);
				Time = It->WouldSee(Where, Walker.BaseEyeHeight, Walker.IsCrouched(), Ahead) ? Time + Step : 0.f;
				if (Time > Allowed) { return false; }
			}
			Ahead += Step;
			if (Points.IsEmpty())
			{
				Lingering = bIgnoreTouch ? 0 : Lingering - 1;
				continue;
			}
			const FVector2D Offset = Points[0] - FVector2D(Where);
			const double Stride = Speed * Step;
			Where += FVector(Offset.GetSafeNormal() * FMath::Min(Stride, Offset.Size()), 0.0);
			if (Offset.Size() <= Stride) { Points.RemoveAt(0); }
		}
		return true;
	}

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
			return StepTime > 25.f ? Fail(TEXT("no level became playable")) : false;
		}
		if (!Steps.IsValidIndex(Current))
		{
			return true;
		}
		WaitForNavigation();
		for (auto It = RestingKeys.CreateIterator(); It; ++It)
		{
			It.Value() -= FApp::GetDeltaTime();
			if (It.Value() <= 0.f) { It.RemoveCurrent(); }
		}
		for (auto It = PressedKeys.CreateIterator(); It; ++It)
		{
			It.Value() -= FApp::GetDeltaTime();
			if (It.Value() <= 0.f)
			{
				Send(It.Key(), IE_Released);
				RestingKeys.Add(It.Key(), RestSeconds);
				It.RemoveCurrent();
			}
		}
		if (const int32 Noticed = CountNoticed(); Noticed != LastNoticed)
		{
			if (Noticed > LastNoticed) { Test.AddInfo(FString::Printf(TEXT("Autopilot: noticed during step %d (%s) at %s"), Current, *Steps[Current].Name, *Player().GetActorLocation().ToCompactString())); }
			LastNoticed = Noticed;
		}
		if (Steps[Current].Run(StepTime))
		{
			Trail.Add(FString::Printf(TEXT("%s at %s after %.1f s"), *Steps[Current].Name, *Player().GetActorLocation().ToCompactString(), StepTime));
			++Current;
			StepTime = 0.f;
			return !Steps.IsValidIndex(Current);
		}
		StepTime += FApp::GetDeltaTime();
		if (StepTime < 4.f && FMath::Fmod(StepTime, 0.2f) < FApp::GetDeltaTime()) { Trail.Add(FString::Printf(TEXT("%.1f s into %s at %s, moving %s"), StepTime, *Steps[Current].Name, *Player().GetActorLocation().ToCompactString(), *Player().GetVelocity().ToCompactString())); }
		return StepTime > Steps[Current].Timeout ? Fail(FString::Printf(TEXT("stuck at step %d (%s) in %s, standing at %s"), Current, *Steps[Current].Name, *GetMap(), *Player().GetActorLocation().ToCompactString())) : false;
	}

	/** Timeout is how many seconds the step may take. */
	void Add(const FString& Name, FStep Step, float Timeout = 25.f) { Steps.Add({ Name, MoveTemp(Step), Timeout }); }

	FAutomationTestBase& GetTest() const { return Test; }

private:
	/** What went well before something went wrong. */
	TArray<FString> Trail;

	struct FEntry
	{
		FString Name;
		FStep Run;
		float Timeout;
	};

	static TSharedPtr<SButton> FindButton(const TSharedRef<SWidget>& Root, const FString& Label, int32& Skip, TSharedPtr<SButton> Within = nullptr)
	{
		if (Root->GetVisibility() == EVisibility::Collapsed) { return nullptr; }
		if (Root->GetType() == TEXT("SButton")) { Within = StaticCastSharedRef<SButton>(Root); }
		if (Within && Within->IsEnabled() && Root->GetType() == TEXT("STextBlock") && StaticCastSharedRef<STextBlock>(Root)->GetText().ToString().StartsWith(Label) && Skip-- == 0) { return Within; }
		FChildren* Children = Root->GetAllChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			if (const TSharedPtr<SButton> Found = FindButton(Children->GetChildAt(Index), Label, Skip, Within)) { return Found; }
		}
		return nullptr;
	}

	/**
	 * The navigation mesh is built by other threads, in real time. On the fast clock of a run without a renderer it would be
	 * late by minutes, so while it is being built the clock runs at its normal speed.
	 */
	void WaitForNavigation() const
	{
		const UNavigationSystemV1* Navigation = FApp::UseFixedTimeStep() ? FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World()) : nullptr;
		if (Navigation && UNavigationSystemV1::IsNavigationBeingBuilt(&World())) { FPlatformProcess::Sleep(FApp::GetFixedDeltaTime()); }
	}

	void Face(const FVector& Target) const
	{
		Controller().SetControlRotation(FRotator(-8.0, (Target - Player().GetActorLocation()).Rotation().Yaw, 0.0));
	}

	double DistanceTo(const AActor& Target) const { return FVector::Dist2D(Target.GetActorLocation(), Player().GetActorLocation()); }

	/** Deletes the saves of this test and gives the player their own back. */
	void CleanUp()
	{
		for (const FSpectreSaveMetadata& Save : Saves().ListSaves())
		{
			Saves().DeleteSlot(Save.SlotName);
		}
		Saves().SlotPrefix = PlayersPrefix;
	}

	bool IsPlayable() const
	{
		const UWorld* Playing = AutomationCommon::GetAnyGameWorld();
		const ASpectrePlayerController* Owner = Playing ? Cast<ASpectrePlayerController>(Playing->GetFirstPlayerController()) : nullptr;
		return Owner && Owner->HasActorBegunPlay() && Cast<ASpectreCharacter>(Owner->GetPawn());
	}

	bool Fail(const FString& Reason)
	{
		for (int32 Index = FMath::Max(Trail.Num() - 24, 0); Index < Trail.Num(); ++Index) { Test.AddInfo(TEXT("Autopilot: before that: ") + Trail[Index]); }
		Test.AddError(TEXT("Autopilot: ") + Reason);
		if (IsPlayable() && !PlayersPrefix.IsEmpty())
		{
			CleanUp();
		}
		return true;
	}

	void Send(FKey Key, EInputEvent Event) const
	{
		Controller().InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Pressed ? 1.f : 0.f));
	}

	FAutomationTestBase& Test;
	TArray<FEntry> Steps;
	static constexpr float RestSeconds = 0.05f;
	TMap<FKey, float> PressedKeys;
	TMap<FKey, float> RestingKeys;
	TSet<FKey> HeldKeys;
	int32 Current = 0;
	float StepTime = 0.f;
	int32 LastNoticed = 0;
	FString PlayersPrefix;
};

/** Opens a level and plays a plan in it. Any level will do: every journey begins with a new game, which travels by itself. */
inline bool LaunchJourney(FAutomationTestBase& Test, TFunctionRef<void(FSpectreAutopilot&)> Plan)
{
	if (!Test.TestTrue("The Temple opens", AutomationOpenMap(TEXT("/Game/Levels/Coruscant/L_JediTemple"))))
	{
		return false;
	}
	TSharedRef<FSpectreAutopilot> Pilot = MakeShared<FSpectreAutopilot>(Test);
	Pilot->Wait(0.5f);
	Plan(*Pilot);
	Pilot->End();
	FAutomationTestFramework::Get().EnqueueLatentCommand(Pilot);
	return true;
}

#endif

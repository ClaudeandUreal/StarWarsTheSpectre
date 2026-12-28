// Star Wars: The Spectre - what the journeys through the chosen paths have in common.

#pragma once

#include "Tests/SpectreCommitmentStory.h"
#include "Tests/SpectreFighterBot.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "World/SpectreWarActors.h"

namespace SpectreCommitmentJourneys
{
	namespace Paths = SpectreCommitmentTests;

	/** Gets the story to where a journey begins, then goes to its level. */
	inline void StartAt(FSpectreAutopilot& P, const FString& Level, TFunction<void(FSpectreTestGame&)> Before)
	{
		P.Begin(SpectreTestQuests::Council);
		P.AwaitMap(TEXT("L_CouncilChamber"));
		P.Do(TEXT("the story so far"), [&P, Before]
		{
			FSpectreTestGame Game(*P.World().GetGameInstance());
			Before(Game);
		});
		P.Jump(Level);
	}

	inline void ExpectFlag(FSpectreAutopilot& P, const FString& Name, bool bExpected = true)
	{
		P.Check(Name + (bExpected ? TEXT(" is remembered") : TEXT(" is not set")), [&P, Name, bExpected]
		{
			return P.Subsystem<USpectreStorySubsystem>().HasFlag(FGameplayTag::RequestGameplayTag(FName(TEXT("Story.") + Name))) == bExpected;
		});
	}

	inline void ExpectDone(FSpectreAutopilot& P, FName QuestId)
	{
		P.Check(QuestId.ToString() + TEXT(" is completed"), [&P, QuestId] { return P.Quests().GetStatus(QuestId) == ESpectreQuestStatus::Completed; });
	}

	inline void ExpectPath(FSpectreAutopilot& P, ESpectrePath Path)
	{
		P.Check(TEXT("the player has chosen"), [&P, Path] { return P.Subsystem<USpectreStorySubsystem>().GetState().CommittedPath == Path; });
	}

	/** Stands at the gun, aims ahead of the bombers and fires in bursts until the sky is empty. */
	inline void ClearTheSky(FSpectreAutopilot& Pilot)
	{
		FSpectreAutopilot* P = &Pilot;
		const TSharedRef<int32> Restarts = MakeShared<int32>(0);
		const TSharedRef<bool> bCooling = MakeShared<bool>(false);
		Pilot.Add(TEXT("reach the gun"), [P](float)
		{
			TActorIterator<ASpectreSkyGun> Gun(&P->World());
			if (!Gun) { return false; }
			P->Controller().SetControlRotation(FRotator(-8.0, (Gun->GetActorLocation() - P->Player().GetActorLocation()).Rotation().Yaw, 0.0));
			return P->Player().GetInteraction()->GetFocus() == *Gun;
		});
		Pilot.Tap(EKeys::E);
		Pilot.Check(TEXT("The player looks through the sight"), [P] { return Cast<ASpectreSkyGun>(P->Controller().GetViewTarget()) != nullptr; });
		Pilot.Add(TEXT("clear the sky"), [P, Restarts, bCooling](float Elapsed)
		{
			TActorIterator<ASpectreSkyGun> Gun(&P->World());
			if (!Gun || !Gun->IsManned())
			{
				P->SetHeld(EKeys::LeftMouseButton, false);
				P->GetTest().AddInfo(FString::Printf(TEXT("[SPECTRE] The gun: %.1f s, started over %d times, shield %.0f%%"), Elapsed, *Restarts, Gun ? Gun->GetShield() * 100.f : 0.f));
				return true;
			}
			*Restarts = Gun->GetRestarts();
			const ASpectreSkyGun::FBomber* Nearest = nullptr;
			for (const ASpectreSkyGun::FBomber& Bomber : Gun->GetBombers())
			{
				if (!Bomber.bDropped && (!Nearest || Bomber.Way > Nearest->Way)) { Nearest = &Bomber; }
			}
			if (Gun->GetHeat() > 0.8f) { *bCooling = true; }
			if (Gun->GetHeat() < 0.35f) { *bCooling = false; }
			bool bFire = false;
			if (Nearest)
			{
				const FRotator Aim = (Gun->GetLead(*Nearest) - Gun->GetEye()).Rotation();
				const FRotator Now = P->Controller().GetControlRotation();
				// A steady hand, not a machine.
				P->Controller().SetControlRotation(FMath::RInterpConstantTo(Now, Aim, FApp::GetDeltaTime(), 55.f));
				bFire = FMath::Abs((Aim - P->Controller().GetControlRotation()).GetNormalized().Yaw) < 1.2 && FMath::Abs((Aim - P->Controller().GetControlRotation()).GetNormalized().Pitch) < 1.2;
			}
			if (Elapsed > 9.f && Elapsed < 9.1f) { FSpectreAutopilot::Snap(TEXT("Roof_Bombers")); }
			P->SetHeld(EKeys::LeftMouseButton, bFire && !*bCooling);
			return false;
		}, 150.f);
		Pilot.Check(TEXT("The shield held at the first attempt"), [Restarts] { return *Restarts == 0; });
		Pilot.Check(TEXT("The player is back in their own body"), [P] { return P->Controller().GetViewTarget() == &P->Player() && !P->Player().GetOccupation(); });
	}

	/** Lifts whoever is nearest, and brings them along this path. */
	inline void Rescue(FSpectreAutopilot& Pilot, const TArray<FVector2D>& Way)
	{
		FSpectreAutopilot* P = &Pilot;
		Pilot.Add(TEXT("focus on somebody wounded"), [P](float)
		{
			ASpectreWounded* Found = nullptr;
			for (TActorIterator<ASpectreWounded> It(&P->World()); It; ++It)
			{
				if (It->CanInteract() && (!Found || It->GetDistanceTo(&P->Player()) < Found->GetDistanceTo(&P->Player()))) { Found = *It; }
			}
			if (Found) { P->Controller().SetControlRotation(FRotator(-20.0, (Found->GetActorLocation() - P->Player().GetActorLocation()).Rotation().Yaw, 0.0)); }
			return Found && P->Player().GetInteraction()->GetFocus() == Found;
		});
		Pilot.Tap(EKeys::E);
		Pilot.Check(TEXT("Somebody is carried"), [P] { return Cast<ASpectreWounded>(P->Player().GetOccupation()) != nullptr; });
		for (const FVector2D& Point : Way) { Travel(Pilot, Point.X, Point.Y); }
		Pilot.Check(TEXT("They are safe, and the hands are free"), [P] { return !P->Player().GetOccupation(); });
	}

	/** Walks towards a place where somebody will begin to speak. */
	inline void WalkInto(FSpectreAutopilot& Pilot, float X, float Y, FName DialogueId, const TArray<FName>& Preferred = {})
	{
		FSpectreAutopilot* P = &Pilot;
		const TSharedRef<FSpectreFighterBot> Bot = MakeShared<FSpectreFighterBot>(Pilot);
		Pilot.Add(TEXT("walk into ") + DialogueId.ToString(), [P, Bot, X, Y](float)
		{
			const bool bThere = P->Dialogue().IsActive() || Bot->Travel(FVector2D(X, Y), FApp::GetDeltaTime());
			if (bThere) { Bot->Stand(); }
			return bThere;
		}, 40.f);
		Pilot.Hear(DialogueId, Preferred);
	}

	/** Uses the thing that sends an event, after walking up to it from wherever a fight has ended. */
	inline void GoAndUse(FSpectreAutopilot& P, float X, float Y, FName EventId)
	{
		Travel(P, X, Y);
		P.UseSwitch(EventId);
	}
}

#endif

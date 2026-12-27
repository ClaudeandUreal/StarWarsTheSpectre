// Star Wars: The Spectre - checks that combat data plays the way it reads.

#include "Combat/SpectreCombatValidation.h"
#include "Combat/SpectreCombatAssets.h"

namespace
{
	/** Shorter than this, a wind-up cannot be read and answered (GDD 5.6). */
	constexpr float ShortestReadableWindup = 0.35f;
	constexpr float BodyRadius = 38.f;

	struct FReport
	{
		TArray<FString>& Problems;
		FString Where;

		void Check(bool bSound, const FString& Problem) const
		{
			if (!bSound) { Problems.Add(Where + TEXT(": ") + Problem); }
		}
	};

	void CheckMove(const FSpectreMoveset& Moveset, const FSpectreMove& Move, const FReport& Report)
	{
		Report.Check(Move.Windup > 0.f && Move.Active > 0.f && Move.Recovery >= 0.f, TEXT("wind-up and strike need a duration."));
		Report.Check(Move.CancelUntil <= 1.f, TEXT("CancelUntil must end before the strike."));
		Report.Check(Move.CancelFrom >= 2.f, TEXT("CancelFrom must begin after the strike, or the hit could be skipped."));
		Report.Check(Move.NextLight.IsNone() || Moveset.Find(Move.NextLight), FString::Printf(TEXT("NextLight %s does not exist."), *Move.NextLight.ToString()));
		Report.Check(Move.NextHeavy.IsNone() || Moveset.Find(Move.NextHeavy), FString::Printf(TEXT("NextHeavy %s does not exist."), *Move.NextHeavy.ToString()));
		Report.Check(!Move.Keys.IsEmpty(), TEXT("has no poses, so it would be invisible."));

		float Previous = -1.f;
		for (const FSpectrePoseKey& Key : Move.Keys)
		{
			Report.Check(Key.At > Previous && Key.At > 0.f && Key.At < 3.f, FString::Printf(TEXT("pose at %.2f is out of order or outside 0 to 3."), Key.At));
			Report.Check(!Key.Pose.Blade.IsNearlyZero(), FString::Printf(TEXT("pose at %.2f has no blade direction."), Key.At));
			const float Stretch = FVector::Dist(Key.Pose.Grip, SpectrePose::GetShoulder(Key.Pose, 1.f)) - SpectreBody::ArmReach;
			Report.Check(Stretch <= 0.f, FString::Printf(TEXT("pose at %.2f holds the weapon %.0f cm out of arm's reach."), Key.At, Stretch));
			if (Moveset.OffBladeLength > 0.f)
			{
				const float Left = FVector::Dist(Key.Pose.OffHand, SpectrePose::GetShoulder(Key.Pose, -1.f)) - SpectreBody::ArmReach;
				Report.Check(Left <= 0.f || !Move.IsAttack(), FString::Printf(TEXT("pose at %.2f holds the second blade %.0f cm out of arm's reach."), Key.At, Left));
			}
			Previous = Key.At;
		}
		if (Move.IsAttack())
		{
			auto HasKey = [&Move](float At) { return Move.Keys.ContainsByPredicate([At](const FSpectrePoseKey& Key) { return FMath::IsNearlyEqual(Key.At, At); }); };
			Report.Check(HasKey(1.f) && HasKey(2.f), TEXT("an attack needs poses at 1 and 2, where its strike begins and ends."));
		}
	}

	void CheckMoveset(const FSpectreCombatDatabase& Database, const FSpectreMoveset& Moveset, TArray<FString>& Problems)
	{
		const FString Name = TEXT("Moveset ") + Moveset.MovesetId.ToString();
		const FReport Report{ Problems, Name };
		Report.Check(Moveset.BasedOn.IsNone() || Database.Movesets.Contains(Moveset.BasedOn), FString::Printf(TEXT("is based on %s, which does not exist."), *Moveset.BasedOn.ToString()));
		using namespace SpectreMoves;
		for (const FName Required : { ParryLeft, ParryRight, ParryHigh, Flinch, Recoil, GuardBroken, Broken, Airborne, Down, Finished, Death, Yield })
		{
			Report.Check(Moveset.Find(Required) != nullptr, FString::Printf(TEXT("the reaction %s is missing."), *Required.ToString()));
		}
		for (const FName Opener : { Moveset.Light, Moveset.Heavy, Moveset.Sprint, Moveset.Riposte })
		{
			const FSpectreMove* Move = Moveset.Find(Opener);
			Report.Check(Opener.IsNone() || (Move && Move->IsAttack()), FString::Printf(TEXT("the opener %s is not an attack."), *Opener.ToString()));
		}
		for (const FName Finisher : { Moveset.Finisher, Moveset.EliteFinisher })
		{
			Report.Check(Finisher.IsNone() || Moveset.Find(Finisher), FString::Printf(TEXT("the finisher %s does not exist."), *Finisher.ToString()));
		}
		TSet<FName> Seen;
		for (const FSpectreMove& Move : Moveset.Moves)
		{
			const FReport MoveReport{ Problems, Name + TEXT(", ") + Move.MoveId.ToString() };
			bool bDuplicate = false;
			Seen.Add(Move.MoveId, &bDuplicate);
			MoveReport.Check(!bDuplicate, TEXT("exists twice."));
			CheckMove(Moveset, Move, MoveReport);
		}
	}

	void CheckCombatant(const FSpectreCombatDatabase& Database, const FSpectreCombatantData& Combatant, TArray<FString>& Problems)
	{
		const FReport Report{ Problems, TEXT("Combatant ") + Combatant.CombatantId.ToString() };
		const bool bPlayer = SpectreCombatants::IsPlayer(Combatant.CombatantId);
		const FSpectreAttributes& Attributes = Combatant.Attributes;
		const FSpectreMoveset* Moveset = Database.Movesets.Find(Combatant.MovesetId);
		Report.Check(Moveset != nullptr, FString::Printf(TEXT("the moveset %s does not exist."), *Combatant.MovesetId.ToString()));
		if (!Moveset)
		{
			return;
		}

		Report.Check(!Combatant.DisplayName.IsEmpty(), TEXT("has no name."));
		Report.Check(!Combatant.bEscapes || Combatant.bYields, TEXT("escapes, but does not yield."));
		Report.Check(Attributes.MaxHealth > 0.f, TEXT("has no health."));
		Report.Check(Attributes.ParrySkill <= 0.f || Attributes.MaxGuard > 0.f, TEXT("can parry but not raise a guard."));
		Report.Check(bPlayer || Attributes.MaxPosture > 0.f, TEXT("has no posture, so nothing can expose it to a finisher."));
		Report.Check(Attributes.FinisherDamage > 0.f, TEXT("a finisher would do nothing."));
		if (Combatant.Behaviour.BlockChance > 0.f)
		{
			Report.Check(Attributes.MaxGuard > 0.f, TEXT("wants to block but has no guard."));
		}

		for (const FName AbilityId : Combatant.Abilities)
		{
			const FSpectreAbilityData* Ability = Database.Abilities.Find(AbilityId);
			Report.Check(Ability != nullptr, FString::Printf(TEXT("the ability %s does not exist."), *AbilityId.ToString()));
			if (Ability)
			{
				Report.Check(Moveset->Find(Ability->MoveId) != nullptr, FString::Printf(TEXT("its moveset has no gesture %s."), *Ability->MoveId.ToString()));
				Report.Check(Ability->FocusCost <= Attributes.MaxFocus, FString::Printf(TEXT("can never pay for %s."), *AbilityId.ToString()));
			}
		}

		if (bPlayer)
		{
			for (const FName Needed : { Moveset->Light, Moveset->Heavy, Moveset->Sprint, Moveset->Riposte, Moveset->Finisher })
			{
				Report.Check(!Needed.IsNone(), TEXT("the player's moveset needs every opener and a finisher."));
			}
			Report.Check(Moveset->Find(SpectreMoves::Dodge) != nullptr, TEXT("the player cannot dodge."));
			return;
		}

		const FSpectreBehaviour& Behaviour = Combatant.Behaviour;
		Report.Check(!Behaviour.Attacks.IsEmpty(), TEXT("has no attacks."));
		Report.Check(Behaviour.MinDistance <= Behaviour.MaxDistance && Behaviour.MinPause <= Behaviour.MaxPause, TEXT("a minimum is larger than its maximum."));
		const FSpectreMove* Counter = Moveset->Find(Behaviour.CounterMove);
		Report.Check(Behaviour.CounterAfterBlocks <= 0 || (Counter && Counter->IsAttack()), TEXT("its counter-attack does not exist."));
		for (const FSpectreAttackOption& Option : Behaviour.Attacks)
		{
			const FSpectreMove* Move = Moveset->Find(Option.MoveId);
			const FReport AttackReport{ Problems, Report.Where + TEXT(", ") + Option.MoveId.ToString() };
			AttackReport.Check(Move && Move->IsAttack(), TEXT("is not an attack of its moveset."));
			if (!Move)
			{
				continue;
			}
			// Nobody has to answer the blows of an ally.
			AttackReport.Check(Combatant.bAlly || Move->Windup / Behaviour.WoundedSpeed >= ShortestReadableWindup, TEXT("comes too fast to be read."));
			if (Move->Shots == 0)
			{
				// The lunge closes the distance; what is left is up to the blade.
				const float Remaining = FMath::Max(Option.MaxRange - Move->Lunge, 100.f);
				const float Pass = SpectreCombatValidation::GetClosestPass(*Moveset, *Move, Combatant.GetScale(), Remaining);
				AttackReport.Check(Pass <= BodyRadius + Moveset->BladeRadius, FString::Printf(TEXT("misses by %.0f cm at its longest range."), Pass - BodyRadius - Moveset->BladeRadius));
			}
			else
			{
				AttackReport.Check(Combatant.Attributes.RangedDamage > 0.f, TEXT("shoots, but without ranged damage."));
			}
		}
	}
}

float SpectreCombatValidation::GetClosestPass(const FSpectreMoveset& Moveset, const FSpectreMove& Move, float Scale, float Distance)
{
	constexpr int32 Samples = 24;
	float Closest = MAX_flt;
	// Feet to head of the opponent, in the attacker's frame. A taller attacker's middle is higher off the ground.
	const float Ground = -92.f * Scale;
	const FVector Feet(Distance, 0.f, Ground);
	const FVector Head(Distance, 0.f, Ground + FSpectreCombatantData::ReferenceHeight);
	for (int32 Index = 0; Index <= Samples; ++Index)
	{
		const FSpectrePose Pose = SpectrePose::Sample(Move.Keys, 1.f + static_cast<float>(Index) / Samples, Moveset.Ready, Moveset.Ready);
		const FVector Grip = Pose.Grip * Scale;
		FVector OnBlade;
		FVector OnBody;
		FMath::SegmentDistToSegmentSafe(Grip, Grip + Pose.GetBladeDirection() * Moveset.BladeLength * Scale, Feet, Head, OnBlade, OnBody);
		Closest = FMath::Min(Closest, static_cast<float>(FVector::Dist(OnBlade, OnBody)));
	}
	return Closest;
}

TArray<FString> SpectreCombatValidation::Validate(const FSpectreCombatDatabase& Database)
{
	TArray<FString> Problems;
	for (const auto& Entry : Database.Movesets) { CheckMoveset(Database, Entry.Value, Problems); }
	for (const auto& Entry : Database.Combatants) { CheckCombatant(Database, Entry.Value, Problems); }
	for (const ESpectreDifficulty Difficulty : { ESpectreDifficulty::Story, ESpectreDifficulty::Normal, ESpectreDifficulty::Hard })
	{
		const FSpectreDifficultyData& Data = Database.Tuning.GetDifficulty(Difficulty);
		const FReport Report{ Problems, FString::Printf(TEXT("Difficulty %s"), *UEnum::GetValueAsString(Difficulty)) };
		Report.Check(Data.Difficulty == Difficulty, TEXT("is missing."));
		Report.Check(Data.ParryWindow > 0.f && Data.Aggression > 0.f && Data.MeleeAttackers > 0 && Data.RangedAttackers > 0, TEXT("has a value that must be above zero."));
	}
	const FReport Report{ Problems, TEXT("Combatants") };
	Report.Check(Database.Combatants.Contains(SpectreCombatants::Player) && Database.Combatants.Contains(SpectreCombatants::PlayerUnarmed), TEXT("the player is missing."));
	return Problems;
}
